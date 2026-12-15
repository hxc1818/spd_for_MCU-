// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.huntress.NaturesPower (SPN v4.0.3), implementation. The header
// owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/huntress/NaturesPower.h"

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace abilities {
namespace huntress {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.huntress."
	"NaturesPower";
const char* const kTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.huntress."
	"NaturesPower$naturesPowerTracker";

// Buff::prolong/affect take a Ref<Char> because Char is Ref-owned (the
// Guard.cpp convention): a Char without a shared owner refuses instead of
// letting shared_from_this terminate.
spd::Ref<Char> refOf(Char& ch, const char* where) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: %s has no shared owner, so Buff::prolong cannot take a "
			"Ref<Char>", where, ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// ---------------------------------------------------------------------------
// NaturesPower$naturesPowerTracker (:70-97)
// ---------------------------------------------------------------------------

// Java's instance initializer (:72-74).
naturesPowerTracker::naturesPowerTracker() {
	type = buffs::Buff::buffType::POSITIVE;
}

// Java (:80-85).
void naturesPowerTracker::extend(int32_t turns) {
	if (extensionsLeft > 0 && turns > 0) {
		spend(static_cast<float>(turns));
		extensionsLeft--;
	}
}

// Java (:87-90): BuffIndicator.NATURE_POWER. The constant has no ported
// reader and BuffIndicator.h is not owned by this batch.
int32_t naturesPowerTracker::icon() {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"naturesPowerTracker::icon: BuffIndicator.NATURE_POWER is not ported "
		"(NaturesPower.java:89)");
}

// Java (:92-95), float arithmetic end to end.
float naturesPowerTracker::iconFadePercent() {
	return Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

const char* naturesPowerTracker::javaClassName() const {
	return kTrackerName;
}

bool naturesPowerTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kTrackerName) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* naturesPowerTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kTrackerName, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// NaturesPower (:38-80)
// ---------------------------------------------------------------------------

// Java (:40-42).
NaturesPower::NaturesPower() {
	baseChargeUse = 35.0f;
}

// Java (:45-58). The buff prolong and the extensionsLeft reset are hero-side
// state and real; the visuals are skipped; the armor lines refuse.
void NaturesPower::activate(items::armor::ClassArmor& armor, Hero& hero,
                            int32_t target) {
	(void)target;
	// Java: Buff.prolong(hero, naturesPowerTracker.class,
	//                     naturesPowerTracker.DURATION);
	buffs::Buff::prolong<naturesPowerTracker>(
		refOf(hero, "NaturesPower::activate"), kTrackerName,
		naturesPowerTracker::DURATION);

	// Java: hero.buff(naturesPowerTracker.class).extensionsLeft = 2; (:48).
	const spd::Ref<naturesPowerTracker> tracker =
		std::static_pointer_cast<naturesPowerTracker>(hero.buff(kTrackerName));
	if (tracker == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"NaturesPower::activate: hero.buff(naturesPowerTracker) is null "
			"(NaturesPower.java:48)");
	}
	tracker->extensionsLeft = 2;

	// Java (:49-51): hero.sprite.operate, Sample.INSTANCE.play and the
	// LeafParticle burst -- rendering/audio only, skipped (the Awareness
	// precedent: a visual-only call is not game state).

	// Java (:53-54): armor.charge -= chargeUse(hero); armor.updateQuickslot();
	// LOUD STUB: ClassArmor is unported and is never dereferenced here.
	(void)armor;
	items::unportedMethod("NaturesPower::activate", "ClassArmor");

	// Java (:55-56): Invisibility.dispel(); hero.spendAndNext(Actor.TICK);
	// unreachable after the armor refusal above (documented, not dropped).
}

// Java (:66-68), declaration order.
std::vector<Talent> NaturesPower::talents() {
	return {Talent::GROWING_POWER, Talent::NATURES_WRATH,
	        Talent::WILD_MOMENTUM, Talent::HEROIC_ENERGY};
}

// Java's getClass().getName() for this concrete ability; ArmorAbility is
// abstract in Java, so the base's own name is never a save name.
const char* NaturesPower::javaClassName() const {
	return kName;
}

const messages::MessageClass* NaturesPower::messageClass() const {
	static const messages::MessageClass kChain{
		kName, ArmorAbility::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// Registry: the ability and its nested helper, under their JVM binary names.
// ---------------------------------------------------------------------------

namespace {

const bool kRegisteredNaturesPower =
	SPD_REGISTER_CLASS(kName, NaturesPower);
const bool kRegisteredTracker =
	SPD_REGISTER_CLASS(kTrackerName, naturesPowerTracker);

}  // namespace

}  // namespace huntress
}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
