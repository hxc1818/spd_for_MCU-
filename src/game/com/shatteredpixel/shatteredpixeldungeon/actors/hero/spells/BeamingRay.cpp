// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. BeamingRay (SPN v4.0.3), implementation. BeamingRay.h owns the
// port's scope and its TODOs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/BeamingRay.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LifeLink.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/Stasis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/GuidingLight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/utils/PathFinder.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.BeamingRay";
const char* const kBoostName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"BeamingRay$BeamingRayBoost";
const char* const kPowerBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"PowerOfMany$PowerBuff";
const char* const kStasisBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"Stasis$StasisBuff";
const char* const kIlluminated =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"GuidingLight$Illuminated";
const char* const kObjectKey = "object";

// Java: HeroIcon.BEAMING_RAY (:57). HeroIcon is UI-only.
constexpr int32_t HERO_ICON_BEAMING_RAY = 64;
// Java: BuffIndicator.HOLY_WEAPON (:212). The UI layer is unported; the id is
// Java's verbatim.
constexpr int32_t BUFF_INDICATOR_HOLY_WEAPON = 73;

BeamingRay& beamingRayInstance() {
	static BeamingRay instance;
	return instance;
}

levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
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

bool boolAt(const wu::BoolArray& a, int32_t i, const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)] != 0;
}

// Java: PowerOfMany.getPoweredAlly() (PowerOfMany.java:192-199), reproduced
// because PowerOfMany is unported and the body only needs the PowerBuff name.
spd::Ref<Char> poweredAlly() {
	for (const spd::Ref<Actor>& a : Actor::chars()) {
		Char* const ch = a->asChar();
		if (ch != nullptr && ch->buff(kPowerBuff) != nullptr) {
			return charRef(*ch, "BeamingRay(PowerOfMany)");
		}
	}
	return nullptr;
}

const char* const kLifeLink =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LifeLink";

}  // namespace

BeamingRay& BeamingRay::INSTANCE = beamingRayInstance();

// ---------------------------------------------------------------------------
// BeamingRay$BeamingRayBoost (:186-220).
// ---------------------------------------------------------------------------

// Java's instance initializer (:188-190).
BeamingRay::BeamingRayBoost::BeamingRayBoost() {
	type = buffType::POSITIVE;
}

// Java (:198-202).
void BeamingRay::BeamingRayBoost::storeInBundle(spd::Bundle& bundle) const {
	buffs::FlavourBuff::storeInBundle(bundle);
	bundle.putInt(kObjectKey, object);
}

// Java (:204-208).
void BeamingRay::BeamingRayBoost::restoreFromBundle(spd::Bundle& bundle) {
	buffs::FlavourBuff::restoreFromBundle(bundle);
	object = bundle.getInt(kObjectKey);
}

// Java (:210-213).
int32_t BeamingRay::BeamingRayBoost::icon() {
	return BUFF_INDICATOR_HOLY_WEAPON;
}

// Java (:215-218).
float BeamingRay::BeamingRayBoost::iconFadePercent() {
	return spd::Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

// The Buff.h seam for Java's public `object` field.
int32_t BeamingRay::BeamingRayBoost::buffObject() const {
	return object;
}

const char* BeamingRay::BeamingRayBoost::javaClassName() const {
	return kBoostName;
}

bool BeamingRay::BeamingRayBoost::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kBoostName) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* BeamingRay::BeamingRayBoost::messageClass()
	const {
	static const messages::MessageClass kChain{
		kBoostName, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// The spell (:51-222).
// ---------------------------------------------------------------------------

// Java (:55-58).
int32_t BeamingRay::icon() {
	return HERO_ICON_BEAMING_RAY;
}

// Java (:60-63).
spd::String BeamingRay::desc() {
	Hero& hero = requireHero("BeamingRay::desc");
	const int32_t points = hero.pointsInTalent(Talent::BEAMING_RAY);
	return messages::Messages::get(messageClass(), "desc", 4 * points,
	                               30 + 5 * points) +
	       "\n\n" +
	       messages::Messages::get(
		       messageClass(), "charge_cost",
		       static_cast<int32_t>(chargeUse(hero)));
}

// Java (:65-68).
int32_t BeamingRay::targetingFlags() {
	return mechanics::Ballistica::STOP_TARGET;
}

// Java (:70-75).
bool BeamingRay::canCast(Hero& hero) {
	if (!ClericSpell::canCast(hero) || !hero.hasTalent(Talent::BEAMING_RAY)) {
		return false;
	}
	return poweredAlly() != nullptr ||
	       spells::Stasis::getStasisAlly() != nullptr;
}

// Java (:77-184).
void BeamingRay::onTargetSelected(items::artifacts::HolyTome& tome, Hero& hero,
                                  std::optional<int32_t> target) {
	if (!target.has_value()) {
		return;
	}
	const int32_t targetCell = *target;

	levels::Level& level = requireLevel("BeamingRay::onTargetSelected");

	spd::Ref<Char> ally = poweredAlly();

	if (ally == nullptr) {
		// Java: ally = Stasis.getStasisAlly(); if (ally == null) return;
		//      ally.pos = Dungeon.hero.pos;
		Char* const stasisAlly = spells::Stasis::getStasisAlly();
		if (stasisAlly == nullptr) {
			return;
		}
		ally = charRef(*stasisAlly, "BeamingRay::onTargetSelected(stasis)");
		ally->pos = requireHero("BeamingRay::onTargetSelected").pos;
	}

	int32_t telePos = targetCell;

	if (!level.insideMap(telePos)) {
		utils::GLog::w(messages::Messages::get(messageClass(), "no_space"));
		return;
	}

	if (boolAt(level.solid, telePos, "BeamingRay::onTargetSelected") ||
	    !boolAt(level.heroFOV, telePos, "BeamingRay::onTargetSelected") ||
	    Actor::findChar(telePos) != nullptr) {
		telePos = -1;
		for (const int32_t i : wu::PathFinder::NEIGHBOURS8) {
			const int32_t cell = targetCell + i;
			if (Actor::findChar(cell) == nullptr &&
			    boolAt(level.heroFOV, cell, "BeamingRay::onTargetSelected") &&
			    (boolAt(level.passable, cell,
			            "BeamingRay::onTargetSelected") ||
			     (ally->flying &&
			      boolAt(level.avoid, cell, "BeamingRay::onTargetSelected")))) {
				if (telePos == -1 ||
				    level.trueDistance(telePos, ally->pos) >
					    level.trueDistance(cell, ally->pos)) {
					telePos = cell;
				}
			}
		}
	}

	if (telePos == -1) {
		utils::GLog::w(messages::Messages::get(messageClass(), "no_space"));
		return;
	}

	int32_t range = 4 * hero.pointsInTalent(Talent::BEAMING_RAY);
	if (Char::hasProp(ally.get(), Char::Property::IMMOVABLE)) {
		range /= 2;
	}
	if (level.distance(ally->pos, telePos) > range) {
		utils::GLog::w(
			messages::Messages::get(messageClass(), "out_of_range"));
		return;
	}

	spd::Ref<Char> chTarget;
	Char* const atTarget = Actor::findChar(targetCell);
	if (atTarget != nullptr &&
	    atTarget->alignment == Char::Alignment::ENEMY) {
		chTarget = charRef(*atTarget, "BeamingRay::onTargetSelected");
		if (hero.subClass == HeroSubClass::PRIEST) {
			buffs::Buff::affect<GuidingLight::Illuminated>(
				chTarget, kIlluminated);
		}
	}

	// Java: if (ally == Stasis.getStasisAlly()) { ... } else { ... }
	if (ally.get() == spells::Stasis::getStasisAlly()) {
		ally->pos = telePos;
		// Java: GameScene.add((Mob) ally) -- headlessly the level's mob list
		// (the PowerOfMany precedent; the sprite half is unported).
		level.mobs.add(std::static_pointer_cast<mobs::Mob>(ally));
		// Java: hero.buff(Stasis.StasisBuff.class).detach();
		if (requireHero("BeamingRay::onTargetSelected(StasisBuff)")
		        .buff(kStasisBuff) == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"BeamingRay::onTargetSelected: hero has no Stasis$StasisBuff "
				"(Java NPE'd at .detach(), BeamingRay.java:135)");
		}
		requireHero("BeamingRay::onTargetSelected(StasisBuff)")
			.buff(kStasisBuff)
			->detach();
		// Java: Beam.SunRay + Sample RAY -- VFX/audio only.

		// Java: if (ally.buff(LifeLink.class) != null) Buff.prolong(
		//   Dungeon.hero, LifeLink.class, ...cooldown()).object = ally.id();
		if (ally->buff(kLifeLink) != nullptr) {
			buffs::Buff::prolong<buffs::LifeLink>(
				charRef(requireHero("BeamingRay::onTargetSelected(LifeLink)"),
				        "BeamingRay::onTargetSelected(LifeLink)"),
				kLifeLink, ally->buff(kLifeLink)->cooldown())
				->object = ally->id();
		}
	} else {
		// Java: Beam.SunRay + Sample RAY -- VFX/audio only.
	}
	// Java: hero.sprite.zap(telePos); -- the sprite layer.
	items::scrolls::ScrollOfTeleportation::appear(*ally, telePos);

	if (chTarget == nullptr) {
		for (const spd::Ref<Actor>& a : Actor::chars()) {
			Char* const ch = a->asChar();
			if (ch == nullptr) {
				continue;
			}
			if (ch->alignment == Char::Alignment::ENEMY &&
			    level.distance(ch->pos, telePos) <= 4) {
				if (chTarget == nullptr ||
				    level.trueDistance(chTarget->pos, ally->pos) <
					    level.trueDistance(ch->pos, ally->pos)) {
					chTarget = charRef(*ch,
					                   "BeamingRay::onTargetSelected");
				}
			}
		}
	}

	if (chTarget != nullptr) {
		// Java: if (ally instanceof DirectableAlly) targetChar(chTarget);
		// DirectableAlly is unported and no ally can be one in this build, so
		// the Mob branch below is Java's else-if.
		if (ally->asHero() == nullptr) {
			static_cast<mobs::Mob*>(ally.get())->aggro(chTarget.get());
		}
		buffs::Buff::prolong<BeamingRayBoost>(
			ally, kBoostName, BeamingRayBoost::DURATION)
			->object = chTarget->id();
	} else {
		// Java: if (ally instanceof DirectableAlly) clearDefensingPos();
		// -- unported, see above.
		// just the buff with no target
		buffs::Buff::prolong<BeamingRayBoost>(
			ally, kBoostName, BeamingRayBoost::DURATION);
	}

	hero.spendAndNext(Actor::TICK);
	Dungeon::observe();
	// GameScene.updateFog() -- rendering only, not ported.

	onSpellCast(tome, hero);
}

const messages::MessageClass* BeamingRay::messageClass() const {
	static const messages::MessageClass kChain{
		kName, TargetedClericSpell::messageClass()};
	return &kChain;
}

namespace {

const bool kRegisteredBoost = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"BeamingRay$BeamingRayBoost",
	BeamingRay::BeamingRayBoost);

}  // namespace

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
