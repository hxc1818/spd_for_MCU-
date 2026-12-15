// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. Sunray (SPN v4.0.3), implementation. Sunray.h owns the port's scope
// and its TODOs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/Sunray.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Paralysis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/GuidingLight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace spells {

namespace {

namespace wu = spd::game::com::watabou::utils;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.Sunray";
const char* const kUsedTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"Sunray$SunRayUsedTracker";
const char* const kRecentlyBlindedName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"Sunray$SunRayRecentlyBlindedTracker";
const char* const kBlindness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
const char* const kParalysis =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis";
const char* const kIlluminated =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"GuidingLight$Illuminated";

// Java: HeroIcon.SUNRAY (:53). HeroIcon is UI-only.
constexpr int32_t HERO_ICON_SUNRAY = 46;

Sunray& sunrayInstance() {
	static Sunray instance;
	return instance;
}

Hero& requireHero(const char* where) {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.hero is null", where);
	}
	return *Dungeon::hero;
}

[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

spd::Ref<Char> charRef(Char& ch, const char* where) {
	spd::Ref<Char> ref = ch.weak_from_this().lock();
	if (!ref) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: %s has no shared owner, so Buff cannot take a Ref<Char>",
			where, ch.javaClassName());
	}
	return ref;
}

int32_t collisionCell(const mechanics::Ballistica& aim, const char* where) {
	if (!aim.collisionPos.has_value()) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: collisionPos is null (Java unboxed null)", where);
	}
	return *aim.collisionPos;
}

// Java: Hero.heroDamageIntRange(min, max) (Hero.java:713-719). The
// ThirteenLeafClover branch is unported, but alterHeroDamageChance() is 0
// without the trinket, so the Random.Float() draw is kept and the branch is
// unreachable in this build.
int32_t heroDamageIntRange(int32_t min, int32_t max) {
	const float roll = wu::Random::Float();
	if (roll < 0.0f) {
		unportedMethod("Sunray::onTargetSelected(damage)", "ThirteenLeafClover");
	}
	return wu::Random::NormalIntRange(min, max);
}

}  // namespace

Sunray& Sunray::INSTANCE = sunrayInstance();

// ---------------------------------------------------------------------------
// Nested trackers (:136-137).
// ---------------------------------------------------------------------------

const char* Sunray::SunRayUsedTracker::javaClassName() const {
	return kUsedTrackerName;
}

bool Sunray::SunRayUsedTracker::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kUsedTrackerName) == 0 ||
	       buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Sunray::SunRayUsedTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kUsedTrackerName, buffs::Buff::messageClass()};
	return &kChain;
}

const char* Sunray::SunRayRecentlyBlindedTracker::javaClassName() const {
	return kRecentlyBlindedName;
}

bool Sunray::SunRayRecentlyBlindedTracker::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kRecentlyBlindedName) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass*
Sunray::SunRayRecentlyBlindedTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kRecentlyBlindedName, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// The spell (:47-139).
// ---------------------------------------------------------------------------

// Java (:51-54).
int32_t Sunray::icon() {
	return HERO_ICON_SUNRAY;
}

// Java (:56-62).
spd::String Sunray::desc() {
	Hero& hero = requireHero("Sunray::desc");
	const bool maxed = hero.pointsInTalent(Talent::SUNRAY) == 2;
	return messages::Messages::get(messageClass(), "desc", maxed ? 6 : 4,
	                               maxed ? 12 : 8, maxed ? 6 : 4) +
	       "\n\n" +
	       messages::Messages::get(
		       messageClass(), "charge_cost",
		       static_cast<int32_t>(chargeUse(hero)));
}

// Java (:64-67).
bool Sunray::canCast(Hero& hero) {
	return ClericSpell::canCast(hero) && hero.hasTalent(Talent::SUNRAY);
}

// Java (:69-134).
void Sunray::onTargetSelected(items::artifacts::HolyTome& tome, Hero& hero,
                              std::optional<int32_t> target) {
	if (!target.has_value()) {
		return;
	}
	const int32_t cell = *target;

	const mechanics::Ballistica aim(hero.pos, cell, targetingFlags());
	const int32_t aimCell = collisionCell(aim, "Sunray::onTargetSelected");

	if (Actor::findChar(aimCell) == &hero) {
		// GLog.i(Messages.get(Wand.class, "self_target")) -- the message log.
		return;
	}

	// QuickSlotButton.target(...) -- UI-only.

	hero.busy();
	// Sample.INSTANCE.play(Assets.Sounds.RAY) -- audio only.
	// hero.sprite.zap(target) -- the sprite layer.
	// Beam.SunRay(...) -- VFX.
	// Sample.INSTANCE.play(Assets.Sounds.RAY) -- audio only.

	Char* const ch = Actor::findChar(aimCell);
	if (ch != nullptr) {
		// ch.sprite.burst(0xFFFFFF44, 5) -- VFX only.

		const int32_t points = hero.pointsInTalent(Talent::SUNRAY);
		if (Char::hasProp(ch, Char::Property::UNDEAD) ||
		    Char::hasProp(ch, Char::Property::DEMONIC)) {
			ch->damage(points == 2 ? 12 : 8, Char::DamageSource(kName));
		} else {
			ch->damage(points == 2 ? heroDamageIntRange(6, 12)
			                       : heroDamageIntRange(4, 8),
			           Char::DamageSource(kName));
		}

		if (ch->isAlive()) {
			const float blindDuration =
				2.0f + 2.0f * static_cast<float>(points);
			if (ch->buff(kBlindness) != nullptr &&
			    ch->buff(kRecentlyBlindedName) != nullptr) {
				buffs::Buff::prolong<buffs::Paralysis>(
					charRef(*ch, "Sunray::onTargetSelected"), kParalysis,
					blindDuration);
				ch->buff(kRecentlyBlindedName)->detach();
			} else if (ch->buff(kUsedTrackerName) == nullptr) {
				buffs::Buff::prolong<buffs::Blindness>(
					charRef(*ch, "Sunray::onTargetSelected"), kBlindness,
					blindDuration);
				buffs::Buff::prolong<SunRayRecentlyBlindedTracker>(
					charRef(*ch, "Sunray::onTargetSelected"),
					kRecentlyBlindedName, blindDuration);
				buffs::Buff::affect<SunRayUsedTracker>(
					charRef(*ch, "Sunray::onTargetSelected"), kUsedTrackerName);
			}
			if (hero.subClass == HeroSubClass::PRIEST) {
				buffs::Buff::affect<GuidingLight::Illuminated>(
					charRef(*ch, "Sunray::onTargetSelected"), kIlluminated);
			}
		}
	}

	hero.spend(1.0f);
	hero.next();

	onSpellCast(tome, hero);
}

const messages::MessageClass* Sunray::messageClass() const {
	static const messages::MessageClass kChain{
		kName, TargetedClericSpell::messageClass()};
	return &kChain;
}

namespace {

const bool kRegisteredUsedTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"Sunray$SunRayUsedTracker",
	Sunray::SunRayUsedTracker);
const bool kRegisteredRecentlyBlinded = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"Sunray$SunRayRecentlyBlindedTracker",
	Sunray::SunRayRecentlyBlindedTracker);

}  // namespace

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
