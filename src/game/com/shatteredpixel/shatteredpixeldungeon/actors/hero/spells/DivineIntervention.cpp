// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. DivineIntervention (SPN v4.0.3), implementation.
// DivineIntervention.h owns the port's scope and its TODOs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/DivineIntervention.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/cleric/AscendedForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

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
	"DivineIntervention";
const char* const kDivineShieldName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"DivineIntervention$DivineShield";
const char* const kAscendBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"AscendedForm$AscendBuff";

// Java: HeroIcon.DIVINE_INTERVENTION (:46). HeroIcon is UI-only.
constexpr int32_t HERO_ICON_DIVINE_INTERVENTION = 58;

DivineIntervention& divineInterventionInstance() {
	static DivineIntervention instance;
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
			"%s: %s has no shared owner, so Buff::affect cannot take a "
			"Ref<Char>",
			where, ch.javaClassName());
	}
	return ref;
}

}  // namespace

DivineIntervention& DivineIntervention::INSTANCE =
	divineInterventionInstance();

// ---------------------------------------------------------------------------
// DivineIntervention$DivineShield (:94-124).
// ---------------------------------------------------------------------------

// Java's instance initializer (:96-98).
DivineIntervention::DivineShield::DivineShield() {
	shieldUsePriority = 1;
}

// Java (:100-109).
bool DivineIntervention::DivineShield::act() {
	if (Dungeon::hero == nullptr ||
	    Dungeon::hero->buff(kAscendBuff) == nullptr) {
		detach();
	}

	spend(TICK);
	return true;
}

// Java (:111-117).
int DivineIntervention::DivineShield::shielding() {
	if (Dungeon::hero == nullptr ||
	    Dungeon::hero->buff(kAscendBuff) == nullptr) {
		return 0;
	}
	return buffs::ShieldBuff::shielding();
}

const char* DivineIntervention::DivineShield::javaClassName() const {
	return kDivineShieldName;
}

bool DivineIntervention::DivineShield::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kDivineShieldName) == 0 ||
	       buffs::ShieldBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* DivineIntervention::DivineShield::messageClass()
	const {
	static const messages::MessageClass kChain{
		kDivineShieldName, buffs::ShieldBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// The spell (:40-125).
// ---------------------------------------------------------------------------

// Java (:44-47).
int32_t DivineIntervention::icon() {
	return HERO_ICON_DIVINE_INTERVENTION;
}

// Java (:49-52).
float DivineIntervention::chargeUse(Hero& hero) {
	(void)hero;
	return 5.0f;
}

// Java (:54-60).
bool DivineIntervention::canCast(Hero& hero) {
	if (!ClericSpell::canCast(hero) ||
	    !hero.hasTalent(Talent::DIVINE_INTERVENTION)) {
		return false;
	}
	if (hero.buff(kAscendBuff) == nullptr) {
		return false;
	}
	return !std::static_pointer_cast<abilities::cleric::AscendBuff>(
	            hero.buff(kAscendBuff))
	            ->divineInverventionCast;
}

// Java (:62-85).
void DivineIntervention::onCast(items::artifacts::HolyTome& tome, Hero& hero) {
	// Sample.INSTANCE.play(Assets.Sounds.CHARGEUP, 1, 1.2f) -- audio only.
	// hero.sprite.operate(hero.pos) -- the sprite layer.

	const int32_t shield =
		100 + 50 * hero.pointsInTalent(Talent::DIVINE_INTERVENTION);

	for (const spd::Ref<Actor>& a : Actor::chars()) {
		Char* const ch = a->asChar();
		if (ch == nullptr) {
			continue;
		}
		if (ch->alignment == Char::Alignment::ALLY && ch != &hero) {
			buffs::Buff::affect<DivineShield>(
				charRef(*ch, "DivineIntervention::onCast"), kDivineShieldName)
				->setShield(shield);
			// new Flare(...).show(ch.sprite, 2f) -- VFX only.
		}
	}

	hero.spendAndNext(1.0f);
	onSpellCast(tome, hero);

	// Java applies the Ascended Form buffs here so the 5-charge cost and the
	// shield boost do not stack:
	//   hero.buff(AscendBuff.class).setShield(shield);
	//   new Flare(...).show(hero.sprite, 2f);
	//   hero.buff(AscendBuff.class).divineInverventionCast = true;
	//   hero.buff(AscendBuff.class).extend(2 + pointsInTalent);
	if (hero.buff(kAscendBuff) == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"DivineIntervention::onCast: AscendBuff is null (Java NPE'd at "
			"AscendedForm.AscendBuff.setShield, DivineIntervention.java:79)");
	}
	const spd::Ref<abilities::cleric::AscendBuff> ascendBuff =
		std::static_pointer_cast<abilities::cleric::AscendBuff>(
			hero.buff(kAscendBuff));
	ascendBuff->setShield(shield);
	// new Flare(...).show(hero.sprite, 2f) -- VFX only.
	ascendBuff->divineInverventionCast = true;
	ascendBuff->extend(2 + hero.pointsInTalent(
	                           Talent::DIVINE_INTERVENTION));
}

// Java (:87-92).
spd::String DivineIntervention::desc() {
	Hero& hero = requireHero("DivineIntervention::desc");
	const int32_t shield =
		100 + 50 * hero.pointsInTalent(Talent::DIVINE_INTERVENTION);
	const int32_t leftBonus =
		2 + hero.pointsInTalent(Talent::DIVINE_INTERVENTION);
	return messages::Messages::get(messageClass(), "desc", shield, leftBonus) +
	       "\n\n" +
	       messages::Messages::get(
		       messageClass(), "charge_cost",
		       static_cast<int32_t>(chargeUse(hero)));
}

const messages::MessageClass* DivineIntervention::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                           ClericSpell::messageClass()};
	return &kChain;
}

namespace {

const bool kRegisteredDivineShield = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"DivineIntervention$DivineShield",
	DivineIntervention::DivineShield);

}  // namespace

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
