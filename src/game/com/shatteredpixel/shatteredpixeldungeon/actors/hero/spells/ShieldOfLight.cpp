// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. ShieldOfLight (SPN v4.0.3), implementation. ShieldOfLight.h owns the
// port's scope and its TODOs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/ShieldOfLight.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/GuidingLight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace spells {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"ShieldOfLight";
const char* const kTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"ShieldOfLight$ShieldOfLightTracker";
const char* const kIlluminated =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"GuidingLight$Illuminated";
const char* const kPowerBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"PowerOfMany$PowerBuff";
const char* const kLifeLinkSpellBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"LifeLinkSpell$LifeLinkSpellBuff";

// Java: HeroIcon.SHIELD_OF_LIGHT (:51). HeroIcon is UI-only.
constexpr int32_t HERO_ICON_SHIELD_OF_LIGHT = 44;
// Java: BuffIndicator.LIGHT_SHIELD (:122). The UI layer is unported; the id is
// Java's verbatim.
constexpr int32_t BUFF_INDICATOR_LIGHT_SHIELD = 76;

ShieldOfLight& shieldOfLightInstance() {
	static ShieldOfLight instance;
	return instance;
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

bool boolAt(const spd::game::com::watabou::utils::BoolArray& a, int32_t i,
            const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)] != 0;
}

// Java: PowerOfMany.getPoweredAlly() (PowerOfMany.java:192-199), reproduced
// because PowerOfMany is unported and the body only needs the PowerBuff name.
spd::Ref<Char> poweredAlly(const char* where) {
	for (const spd::Ref<Actor>& a : Actor::chars()) {
		Char* const ch = a->asChar();
		if (ch != nullptr && ch->buff(kPowerBuff) != nullptr) {
			return charRef(*ch, where);
		}
	}
	return nullptr;
}

}  // namespace

ShieldOfLight& ShieldOfLight::INSTANCE = shieldOfLightInstance();

// ---------------------------------------------------------------------------
// ShieldOfLight$ShieldOfLightTracker (:110-144).
// ---------------------------------------------------------------------------

// Java's instance initializer (:116-118).
ShieldOfLight::ShieldOfLightTracker::ShieldOfLightTracker() {
	type = buffType::POSITIVE;
}

// Java (:120-123).
int32_t ShieldOfLight::ShieldOfLightTracker::icon() {
	return BUFF_INDICATOR_LIGHT_SHIELD;
}

// Java (:125-128).
float ShieldOfLight::ShieldOfLightTracker::iconFadePercent() {
	return spd::Math::max(0.0f,
	                      (DURATION - visualcooldown()) / DURATION);
}

// Java (:130-142).
void ShieldOfLight::ShieldOfLightTracker::storeInBundle(
	spd::Bundle& bundle) const {
	buffs::FlavourBuff::storeInBundle(bundle);
	bundle.putInt("object", object);
}

void ShieldOfLight::ShieldOfLightTracker::restoreFromBundle(
	spd::Bundle& bundle) {
	buffs::FlavourBuff::restoreFromBundle(bundle);
	object = bundle.getInt("object");
}

// The Buff.h seam for Java's public `object` field.
int32_t ShieldOfLight::ShieldOfLightTracker::buffObject() const {
	return object;
}

const char* ShieldOfLight::ShieldOfLightTracker::javaClassName() const {
	return kTrackerName;
}

bool ShieldOfLight::ShieldOfLightTracker::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kTrackerName) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass*
ShieldOfLight::ShieldOfLightTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kTrackerName, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// The spell (:45-146).
// ---------------------------------------------------------------------------

// Java (:49-52).
int32_t ShieldOfLight::icon() {
	return HERO_ICON_SHIELD_OF_LIGHT;
}

// Java (:54-57).
int32_t ShieldOfLight::targetingFlags() {
	return mechanics::Ballistica::STOP_TARGET;
}

// Java (:59-62).
bool ShieldOfLight::canCast(Hero& hero) {
	return ClericSpell::canCast(hero) &&
	       hero.hasTalent(Talent::SHIELD_OF_LIGHT);
}

// Java (:64-101).
void ShieldOfLight::onTargetSelected(items::artifacts::HolyTome& tome,
                                     Hero& hero,
                                     std::optional<int32_t> target) {
	if (!target.has_value()) {
		return;
	}
	const int32_t cell = *target;

	Char* const ch = Actor::findChar(cell);
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ShieldOfLight::onTargetSelected: Dungeon.level is null (Java "
			"NPE'd at Dungeon.level.heroFOV, ShieldOfLight.java:72)");
	}
	if (ch == nullptr || ch->alignment == Char::Alignment::ALLY ||
	    !boolAt(Dungeon::level->heroFOV, cell,
	            "ShieldOfLight::onTargetSelected")) {
		utils::GLog::w(messages::Messages::get(messageClass(), "no_target"));
		return;
	}

	// QuickSlotButton.target(ch) -- UI-only.
	// Sample.INSTANCE.play(Assets.Sounds.READ) -- audio only.
	// hero.sprite.operate(hero.pos) -- the sprite layer.

	// 1 turn less as the casting is instant.
	buffs::Buff::prolong<ShieldOfLightTracker>(
		charRef(hero, "ShieldOfLight::onTargetSelected"), kTrackerName, 4.0f)
		->object = ch->id();

	if (hero.subClass == HeroSubClass::PRIEST) {
		buffs::Buff::affect<GuidingLight::Illuminated>(
			charRef(*ch, "ShieldOfLight::onTargetSelected"), kIlluminated);
	}

	hero.busy();
	// hero.sprite.operate(hero.pos) -- the sprite layer.
	// hero.sprite.emitter().start(Speck.factory(Speck.LIGHT), ...) -- VFX.

	const spd::Ref<Char> ally =
		poweredAlly("ShieldOfLight::onTargetSelected(PowerOfMany)");
	if (ally != nullptr && ally->buff(kLifeLinkSpellBuff) != nullptr) {
		buffs::Buff::prolong<ShieldOfLightTracker>(
			charRef(*ally, "ShieldOfLight::onTargetSelected"), kTrackerName,
			3.0f)
			->object = ch->id();
		// ally.sprite.emitter().start(Speck.factory(Speck.LIGHT), ...) -- VFX.
	}

	onSpellCast(tome, hero);
}

// Java (:103-108).
spd::String ShieldOfLight::desc() {
	Hero& hero = requireHero("ShieldOfLight::desc");
	const int32_t min = 1 + hero.pointsInTalent(Talent::SHIELD_OF_LIGHT);
	const int32_t max = 2 * min;
	return messages::Messages::get(messageClass(), "desc", min, max) +
	       "\n\n" +
	       messages::Messages::get(
		       messageClass(), "charge_cost",
		       static_cast<int32_t>(chargeUse(hero)));
}

const messages::MessageClass* ShieldOfLight::messageClass() const {
	static const messages::MessageClass kChain{
		kName, TargetedClericSpell::messageClass()};
	return &kChain;
}

namespace {

const bool kRegisteredShieldOfLightTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"ShieldOfLight$ShieldOfLightTracker",
	ShieldOfLight::ShieldOfLightTracker);

}  // namespace

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
