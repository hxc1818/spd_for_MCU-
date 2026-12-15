// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. GuidingLight (SPN v4.0.3), implementation. GuidingLight.h owns the
// port's scope and its TODOs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/GuidingLight.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.GuidingLight";
const char* const kCooldownName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"GuidingLight$GuidingLightPriestCooldown";
const char* const kIlluminatedName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"GuidingLight$Illuminated";
const char* const kWasIlluminatedName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"GuidingLight$WasIlluminatedTracker";

// Java: HeroIcon.GUIDING_LIGHT (:55). HeroIcon is UI-only.
constexpr int32_t HERO_ICON_GUIDING_LIGHT = 40;
// Java: BuffIndicator.ILLUMINATED (:131, :157). The UI layer is unported; the
// id is Java's verbatim.
constexpr int32_t BUFF_INDICATOR_ILLUMINATED = 81;

GuidingLight& guidingLightInstance() {
	static GuidingLight instance;
	return instance;
}

[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

Hero& requireHero(const char* where) {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.hero is null", where);
	}
	return *Dungeon::hero;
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

// Java unboxes aim.collisionPos (an Integer) when passing it to findChar.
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
		unportedMethod("GuidingLight::onTargetSelected(damage)",
		               "ThirteenLeafClover");
	}
	return wu::Random::NormalIntRange(min, max);
}

}  // namespace

GuidingLight& GuidingLight::INSTANCE = guidingLightInstance();

// ---------------------------------------------------------------------------
// Nested buffs (:128-180).
// ---------------------------------------------------------------------------

// Java (:135-138): icon.brightness(0.5f).
void GuidingLight::GuidingLightPriestCooldown::tintIcon(
	watabou::noosa::Image& icon) {
	icon.brightness(0.5f);
}

// Java (:130-133).
int32_t GuidingLight::GuidingLightPriestCooldown::icon() {
	return BUFF_INDICATOR_ILLUMINATED;
}

// Java (:140).
float GuidingLight::GuidingLightPriestCooldown::iconFadePercent() {
	return spd::Math::max(0.0f, visualcooldown() / 50.0f);
}

// Java (:142-146).
void GuidingLight::GuidingLightPriestCooldown::detach() {
	buffs::Buff::detach();
	// ActionIndicator.refresh() -- UI-only.
}

const char* GuidingLight::GuidingLightPriestCooldown::javaClassName() const {
	return kCooldownName;
}

bool GuidingLight::GuidingLightPriestCooldown::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kCooldownName) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass*
GuidingLight::GuidingLightPriestCooldown::messageClass() const {
	static const messages::MessageClass kChain{
		kCooldownName, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// Java's instance initializer (:151-153).
GuidingLight::Illuminated::Illuminated() {
	type = buffType::NEGATIVE;
}

// Java (:155-158).
int32_t GuidingLight::Illuminated::icon() {
	return BUFF_INDICATOR_ILLUMINATED;
}

// Java (:166-177).
spd::String GuidingLight::Illuminated::desc() {
	Hero& hero = requireHero("GuidingLight$Illuminated::desc");
	spd::String desc = buffs::Buff::desc();
	if (hero.subClass == HeroSubClass::PRIEST) {
		desc = desc + "\n\n" +
		       messages::Messages::get(messageClass(), "desc_priest");
	} else if (hero.heroClass != HeroClass::CLERIC) {
		desc = desc + "\n\n" +
		       messages::Messages::get(messageClass(), "desc_generic");
	}
	return desc;
}

const char* GuidingLight::Illuminated::javaClassName() const {
	return kIlluminatedName;
}

bool GuidingLight::Illuminated::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kIlluminatedName) == 0 ||
	       buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* GuidingLight::Illuminated::messageClass() const {
	static const messages::MessageClass kChain{
		kIlluminatedName, buffs::Buff::messageClass()};
	return &kChain;
}

const char* GuidingLight::WasIlluminatedTracker::javaClassName() const {
	return kWasIlluminatedName;
}

bool GuidingLight::WasIlluminatedTracker::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kWasIlluminatedName) == 0 ||
	       buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass*
GuidingLight::WasIlluminatedTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kWasIlluminatedName, buffs::Buff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// The spell (:49-181).
// ---------------------------------------------------------------------------

// Java (:53-56).
int32_t GuidingLight::icon() {
	return HERO_ICON_GUIDING_LIGHT;
}

// Java (:59-108).
void GuidingLight::onTargetSelected(items::artifacts::HolyTome& tome,
                                   Hero& hero, std::optional<int32_t> target) {
	if (!target.has_value()) {
		return;
	}

	const mechanics::Ballistica aim(hero.pos, *target, targetingFlags());
	const int32_t aimCell =
		collisionCell(aim, "GuidingLight::onTargetSelected");

	if (Actor::findChar(aimCell) == &hero) {
		// GLog.i(Messages.get(Wand.class, "self_target")) -- the message log.
		return;
	}

	// QuickSlotButton.target(...) -- UI-only.

	hero.busy();
	// Sample.INSTANCE.play(Assets.Sounds.ZAP) -- audio only.
	// hero.sprite.zap(target) -- the sprite layer.

	// MagicMissile.boltFromChar(..., new Callback() { call() { ... } }) is
	// VFX; the callback body below is the real effect and runs right after.
	Char* ch = Actor::findChar(aimCell);
	if (ch != nullptr) {
		ch->damage(heroDamageIntRange(2, 8),
		           Char::DamageSource(kName));
		// Sample.INSTANCE.play(Assets.Sounds.HIT_MAGIC, 1,
		//     Random.Float(0.87f, 1.15f)) is audio only, but the pitch
		// argument is an RNG draw, kept so the stream stays aligned.
		(void)wu::Random::Float(0.87f, 1.15f);
		// ch.sprite.burst(...) -- VFX only.
		if (ch->isAlive()) {
			buffs::Buff::affect<Illuminated>(
				charRef(*ch, "GuidingLight::onTargetSelected"),
				kIlluminatedName);
			buffs::Buff::affect<WasIlluminatedTracker>(
				charRef(*ch, "GuidingLight::onTargetSelected"),
				kWasIlluminatedName);
		}
	} else {
		if (Dungeon::level == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"GuidingLight::onTargetSelected: Dungeon.level is null (Java "
				"NPE'd at Dungeon.level.pressCell, GuidingLight.java:94)");
		}
		Dungeon::level->pressCell(aimCell);
	}

	hero.spend(1.0f);
	hero.next();

	onSpellCast(tome, hero);
	if (hero.subClass == HeroSubClass::PRIEST &&
	    hero.buff(kCooldownName) == nullptr) {
		buffs::Buff::prolong<GuidingLightPriestCooldown>(
			charRef(hero, "GuidingLight::onTargetSelected"), kCooldownName,
			50.0f);
		// ActionIndicator.refresh() -- UI-only.
	}
}

// Java (:110-118).
float GuidingLight::chargeUse(Hero& hero) {
	if (hero.subClass == HeroSubClass::PRIEST &&
	    hero.buff(kCooldownName) == nullptr) {
		return 0.0f;
	}
	return 1.0f;
}

// Java (:120-126).
spd::String GuidingLight::desc() {
	Hero& hero = requireHero("GuidingLight::desc");
	spd::String desc = messages::Messages::get(messageClass(), "desc");
	if (hero.subClass == HeroSubClass::PRIEST) {
		desc = desc + "\n\n" +
		       messages::Messages::get(messageClass(), "desc_priest");
	}
	return desc + "\n\n" +
	       messages::Messages::get(
		       messageClass(), "charge_cost",
		       static_cast<int32_t>(chargeUse(hero)));
}

const messages::MessageClass* GuidingLight::messageClass() const {
	static const messages::MessageClass kChain{
		kName, TargetedClericSpell::messageClass()};
	return &kChain;
}

namespace {

const bool kRegisteredCooldown = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"GuidingLight$GuidingLightPriestCooldown",
	GuidingLight::GuidingLightPriestCooldown);
const bool kRegisteredIlluminated = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"GuidingLight$Illuminated",
	GuidingLight::Illuminated);
const bool kRegisteredWasIlluminated = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"GuidingLight$WasIlluminatedTracker",
	GuidingLight::WasIlluminatedTracker);

}  // namespace

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
