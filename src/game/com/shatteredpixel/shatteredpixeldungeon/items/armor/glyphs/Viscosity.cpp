// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Viscosity
// (SPN v4.0.3), implementation. Viscosity.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Viscosity.h"

#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace armor {
namespace glyphs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Viscosity";
const char* const kTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Viscosity$"
	"ViscosityTracker";
const char* const kDeferedDamage =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Viscosity$"
	"DeferedDamage";
const char* const kWarriorFoodImmunity =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"WarriorFoodImmunity";

// Java: private static final String DAMAGE = "damage"; (:114)
const char* const DAMAGE = "damage";

// The enclosing Viscosity.class message chain, for the tracker's showStatus
// text (Java: Messages.get(Viscosity.class, ...)).
const messages::MessageClass* viscosityMessageClass() {
	static const messages::MessageClass kChain{
		kName, Armor::Glyph::staticMessageClass()};
	return &kChain;
}

spd::Ref<actors::Char> requireCharRef(actors::Char& ch, const char* where) {
	spd::Ref<actors::Char> ref = ch.weak_from_this().lock();
	if (!ref) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: unmanaged Char (%s); the Java flow needs the shared "
			"reference Java's GC always had",
			where, ch.javaClassName());
	}
	return ref;
}

}  // namespace

// ---------------------------------------------------------------------------
// Viscosity (:45-55).
// ---------------------------------------------------------------------------

// Java (:45-55): the tracker carries the armor level; it defers the damage
// later (in Char.attack).
int Viscosity::proc(Armor& armor, actors::Char& attacker,
                    actors::Char& defender, int damage) {
	(void)attacker;
	// We use a tracker so that this glyph can apply after armor.
	actors::buffs::Buff::affect<ViscosityTracker>(
		requireCharRef(defender, "Viscosity::proc"), kTracker)->level =
		armor.buffedLvl();

	return damage;
}

// ---------------------------------------------------------------------------
// ViscosityTracker (:59-104).
// ---------------------------------------------------------------------------

// Java's instance initializer: { actPriority = Actor.VFX_PRIO; }.
Viscosity::ViscosityTracker::ViscosityTracker() {
	actPriority_ = actors::Actor::VFX_PRIO;
}

// Java (:67-96).
int Viscosity::ViscosityTracker::deferDamage(int dmg) {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Viscosity$ViscosityTracker::deferDamage: target is null "
			"(Java NPE'd at target.buff, Viscosity.java:69)");
	}

	// Account for iconic stomach (just skip the glyph). The branch's whole
	// behaviour is `return dmg`, so it is ported in full over the buff's
	// dotted name even though the talent's C++ class does not exist yet.
	if (target->buff(kWarriorFoodImmunity) != nullptr) {
		return dmg;
	}

	const int lvl = spd::Math::max(0, level);

	// lvl 0 - 25%, lvl 1 - 40%, lvl 2 - 50%.
	float percent =
		static_cast<float>(lvl + 1) / static_cast<float>(lvl + 4);
	percent *= Armor::Glyph::genericProcChanceMultiplier(*target);

	int amount;
	if (percent > 1.0f) {
		dmg = spd::Math::round(static_cast<float>(dmg) / percent);
		amount = dmg;
	} else {
		// Java: (int)Math.ceil(dmg * percent) -- int*float is a float
		// product, Math.ceil widens to double, the cast truncates.
		const float product = static_cast<float>(dmg) * percent;
		amount = spd::Math::toInt(
			spd::Math::ceil(static_cast<double>(product)));
	}

	if (amount > 0) {
		const spd::Ref<DeferedDamage> deferred =
			actors::buffs::Buff::affect<DeferedDamage>(
				requireCharRef(*target,
				               "Viscosity$ViscosityTracker::deferDamage"),
				kDeferedDamage);
		deferred->extend(static_cast<float>(amount));

		// Java: target.sprite.showStatus(CharSprite.WARNING,
		//     Messages.get(Viscosity.class, "deferred", amount));
		if (target->sprite != nullptr) {
			target->sprite->showStatus(
				actors::sprites::CharSprite::WARNING,
				messages::Messages::get(viscosityMessageClass(), "deferred",
				                        amount));
		}
	}

	return dmg - amount;
}

// Java (:98-103).
bool Viscosity::ViscosityTracker::act() {
	detach();
	return true;
}

const char* Viscosity::ViscosityTracker::javaClassName() const {
	return kTracker;
}

bool Viscosity::ViscosityTracker::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kTracker) == 0 ||
	       actors::buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Viscosity::ViscosityTracker::messageClass()
	const {
	static const messages::MessageClass kChain{
		kTracker, actors::buffs::Buff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// DeferedDamage (:106-176).
// ---------------------------------------------------------------------------

// Java's instance initializer (:108-110): type = buffType.NEGATIVE.
Viscosity::DeferedDamage::DeferedDamage() {
	type = buffType::NEGATIVE;
}

// Java (:116-125).
void Viscosity::DeferedDamage::storeInBundle(spd::Bundle& bundle) const {
	actors::buffs::Buff::storeInBundle(bundle);
	bundle.putInt(DAMAGE, damage);
}

void Viscosity::DeferedDamage::restoreFromBundle(spd::Bundle& bundle) {
	actors::buffs::Buff::restoreFromBundle(bundle);
	damage = bundle.getInt(DAMAGE);
}

// Java (:127-135). `amount` is Java's parameter `damage`, renamed because the
// member has that name (the C++ shadowing rule).
void Viscosity::DeferedDamage::extend(float amount) {
	if (damage == 0) {
		// Wait 1 turn before damaging if this is freshly applied.
		postpone(TICK);
	}
	damage = spd::Math::toInt(static_cast<float>(damage) + amount);
	if (target != nullptr) {
		target->needsIncomingDOTUpdate = true;
	}
}

// Java (:137-141).
int32_t Viscosity::DeferedDamage::icon() {
	// Java: return BuffIndicator.DEFERRED; -- 28 in BuffIndicator.java:81.
	// BuffIndicator.h has no DEFERRED constant and this branch must not edit
	// it, so the Java value is spelled here.
	return 28;
}

// Java (:143-151).
spd::String Viscosity::DeferedDamage::iconTextDisplay() {
	return spd::String(std::to_string(damage));
}

// Java (:153-175).
bool Viscosity::DeferedDamage::act() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Viscosity$DeferedDamage::act: target is null (Java NPE'd at "
			"target.isAlive, Viscosity.java:154)");
	}

	if (target->isAlive()) {
		const int damageThisTick = spd::Math::max(
			1, spd::Math::toInt(static_cast<float>(damage) * 0.1f));
		target->damage(damageThisTick, *this);
		if (Dungeon::heroChar() == target && !target->isAlive()) {
			// Java (:154-160).
			Badges::validateDeathFromFriendlyMagic();
			Dungeon::fail(spd::findClass(kDeferedDamage));
			utils::GLog::n(messages::Messages::get(messageClass(), "ondeath"));
		}
		spend(TICK);

		damage -= damageThisTick;
		if (damage <= 0) {
			detach();
		}
	} else {
		detach();
	}

	target->needsIncomingDOTUpdate = true;
	return true;
}

// Java (:167-172).
void Viscosity::DeferedDamage::detach() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Viscosity$DeferedDamage::detach: target is null (Java NPE'd at "
			"target.needsIncomingDOTUpdate, Viscosity.java:168)");
	}
	target->needsIncomingDOTUpdate = true;
	actors::buffs::Buff::detach();
}

// Java (:177-180).
spd::String Viscosity::DeferedDamage::desc() {
	return messages::Messages::get(messageClass(), "desc", damage);
}

// Java (:182-185).
int32_t Viscosity::DeferedDamage::totalIncomingDMG() {
	return damage;
}

const char* Viscosity::DeferedDamage::javaClassName() const {
	return kDeferedDamage;
}

bool Viscosity::DeferedDamage::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kDeferedDamage) == 0 ||
	       actors::buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Viscosity::DeferedDamage::messageClass() const {
	static const messages::MessageClass kChain{
		kDeferedDamage, actors::buffs::Buff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// The glyph's own identity.
// ---------------------------------------------------------------------------

const char* Viscosity::javaClassName() const {
	return kName;
}

bool Viscosity::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Armor::Glyph::isInstanceOf(javaClassName);
}

const messages::MessageClass* Viscosity::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Armor::Glyph::messageClass()};
	return &kChain;
}

// The three registrations live in one TU: keeping Viscosity.cpp.obj keeps all
// of them, so no cross-TU linker thunk is needed here.
namespace {

const bool kRegisteredViscosity = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Viscosity",
	Viscosity);

const bool kRegisteredTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Viscosity$"
	"ViscosityTracker",
	Viscosity::ViscosityTracker);

const bool kRegisteredDefered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Viscosity$"
	"DeferedDamage",
	Viscosity::DeferedDamage);

}  // namespace

}  // namespace glyphs
}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
