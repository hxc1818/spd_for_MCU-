// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.cleric.AscendedForm (SPN v4.0.3), implementation. The header owns
// the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/cleric/AscendedForm.h"

#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClassArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace abilities {
namespace cleric {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"AscendedForm";
const char* const kAscendBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"AscendedForm$AscendBuff";

// The unported spell buff whose detach sweep AscendBuff::act reproduces by
// name (Buff.h's -fno-rtti rule). DivineIntervention has no C++ class, so only
// a test double can ever answer to it.
const char* const kDivineShield =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"DivineIntervention$DivineShield";

// AscendBuff's save keys, Java's verbatim (AscendedForm.java:142-145).
const char* const LEFT = "left";
const char* const SPELL_CASTS = "spell_casts";
const char* const FLASH_CASTS = "flash_casts";
const char* const DIVINE_INTERVENTION_CAST = "divine_intervention_cast";

// Buff::affect takes a Ref<Char> because Char is Ref-owned (the
// NaturesPower.cpp convention): a Char without a shared owner refuses instead
// of letting shared_from_this terminate.
spd::Ref<Char> refOf(Char& ch, const char* where) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: %s has no shared owner, so Buff::affect cannot take a "
			"Ref<Char>", where, ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java: public static float DURATION = 10f; (:83).
float AscendBuff::DURATION = 10.0f;

// ---------------------------------------------------------------------------
// AscendedForm$AscendBuff (:74-164)
// ---------------------------------------------------------------------------

// Java's instance initializer (:76-81).
AscendBuff::AscendBuff() {
	type = buffs::Buff::buffType::POSITIVE;
	detachesAtZero = false;
	shieldUsePriority = 1;
}

// Java (:111-114): the shield refill and the turn reset. (int)DURATION is a
// Java float->int cast, hence spd::Math::toInt (java_math.h's rule).
void AscendBuff::reset() {
	setShield(30);
	left = spd::Math::toInt(DURATION);
}

// Java (:116-118).
void AscendBuff::extend(int32_t amt) {
	left += amt;
}

// Java (:120-135): one turn off the timer; at zero detach and sweep every
// char for a DivineShield buff (DivineIntervention is unported, so the sweep's
// class query is the port's name seam).
bool AscendBuff::act() {
	left--;
	if (left <= 0) {
		detach();
		for (const spd::Ref<Actor>& a : Actor::chars()) {
			Char* const ch = a->asChar();
			if (ch == nullptr) {
				continue;
			}
			// Java: ch.buff(DivineIntervention.DivineShield.class) != null ->
			// detach().
			const spd::Ref<buffs::Buff> divineShield = ch->buff(kDivineShield);
			if (divineShield != nullptr) {
				divineShield->detach();
			}
		}
		return true;
	}

	spend(TICK);
	return true;
}

// Java (:85-88): BuffIndicator.ASCEND. The constant has no ported value in
// ui/BuffIndicator.h, which is outside this batch's owned files.
int32_t AscendBuff::icon() {
	items::unportedMethod(
		"AscendBuff::icon",
		"BuffIndicator.ASCEND (AscendedForm.java:87)");
}

// Java (:90-93): Math.max(0, (DURATION - left) / DURATION), float arithmetic.
float AscendBuff::iconFadePercent() {
	return spd::Math::max(0.0f,
	                      (DURATION - static_cast<float>(left)) / DURATION);
}

// Java (:95-98): Integer.toString((int)left) -- left is already an int.
spd::String AscendBuff::iconTextDisplay() {
	return spd::String(std::to_string(left));
}

// Java (:100-104): CharSprite add/remove(GLOWING). CharSprite is unported; a
// null sprite is a no-op (Java would NPE), a real one refuses loudly.
void AscendBuff::fx(bool on) {
	if (target == nullptr || target->sprite == nullptr) {
		return;
	}
	spd::throwJavaException(
		"UnsupportedOperationException",
		"AscendBuff::fx(%s): com.shatteredpixel.shatteredpixeldungeon.sprites."
		"CharSprite is not ported (Java: sprite.%s(State.GLOWING), "
		"AscendedForm.java:102-103)",
		on ? "true" : "false", on ? "add" : "remove");
}

// Java (:137-140).
spd::String AscendBuff::desc() {
	return messages::Messages::get(messageClass(), "desc", shielding(), left);
}

// Java (:147-154).
void AscendBuff::storeInBundle(spd::Bundle& bundle) const {
	ShieldBuff::storeInBundle(bundle);
	bundle.putInt(LEFT, left);
	bundle.putInt(SPELL_CASTS, spellCasts);
	bundle.putInt(FLASH_CASTS, flashCasts);
	bundle.putBool(DIVINE_INTERVENTION_CAST, divineInverventionCast);
}

void AscendBuff::restoreFromBundle(spd::Bundle& bundle) {
	ShieldBuff::restoreFromBundle(bundle);
	left = bundle.getInt(LEFT);
	spellCasts = bundle.getInt(SPELL_CASTS);
	flashCasts = bundle.getInt(FLASH_CASTS);
	divineInverventionCast = bundle.getBoolean(DIVINE_INTERVENTION_CAST);
}

const char* AscendBuff::javaClassName() const {
	return kAscendBuffName;
}

bool AscendBuff::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kAscendBuffName) == 0 ||
	       ShieldBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* AscendBuff::messageClass() const {
	static const messages::MessageClass kChain{kAscendBuffName,
	                                            ShieldBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// AscendedForm (:43-166)
// ---------------------------------------------------------------------------

// Java's instance initializer (:45-47).
AscendedForm::AscendedForm() {
	baseChargeUse = 50.0f;
}

// Java (:49-62). The hero-side buff grant and the armor charge are real; the
// visuals are skipped.
void AscendedForm::activate(items::armor::ClassArmor& armor, Hero& hero,
                            int32_t target) {
	// Java: Integer target -- unused by this ability's body.
	(void)target;

	// Java: Buff.affect(hero, AscendBuff.class).reset();
	buffs::Buff::affect<AscendBuff>(refOf(hero, "AscendedForm::activate"),
	                                kAscendBuffName)
		->reset();

	// Java (:53-55): hero.sprite.operate, Sample CHARGEUP and the Flare burst
	// -- rendering/audio only, skipped (the Awareness precedent).

	// Java (:57-58).
	armor.charge -= chargeUse(hero);
	items::Item::updateQuickslot();

	// Java (:59-60).
	buffs::Invisibility::dispel();
	hero.spendAndNext(Actor::TICK);
}

// Java (:69-72), declaration order.
// Java (:65): HeroIcon::ASCENDED_FORM.
int32_t AscendedForm::icon() {
	return ui::HeroIcon::ASCENDED_FORM;
}

std::vector<Talent> AscendedForm::talents() {
	return {Talent::DIVINE_INTERVENTION, Talent::JUDGEMENT, Talent::FLASH,
	        Talent::HEROIC_ENERGY};
}

// Java's getClass().getName() for this concrete ability.
const char* AscendedForm::javaClassName() const {
	return kName;
}

const messages::MessageClass* AscendedForm::messageClass() const {
	static const messages::MessageClass kChain{
		kName, ArmorAbility::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// Registry: the ability and its nested helper, under their JVM binary names.
// ---------------------------------------------------------------------------

namespace {

const bool kRegisteredAscendedForm = SPD_REGISTER_CLASS(kName, AscendedForm);
const bool kRegisteredAscendBuff =
	SPD_REGISTER_CLASS(kAscendBuffName, AscendBuff);

}  // namespace

}  // namespace cleric
}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
