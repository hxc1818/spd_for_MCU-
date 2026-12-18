// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// curses.Explosive (SPN v4.0.3), implementation. Explosive.h owns the port's
// scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Explosive.h"

#include <cstdint>
#include <cstring>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/Bomb.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace curses {

namespace {

namespace wutils = spd::game::com::watabou::utils;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Explosive";
const char* const kExplosiveBombName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses."
	"Explosive$ExplosiveCurseBomb";
const char* const kMissileWeaponName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"MissileWeapon";

// Java: private static final String DURABILITY = "durability"; (:125).
const char* const DURABILITY = "durability";

// Java dereferences Dungeon.level directly (solid, trueDistance).
levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java indexes boolean[] unchecked; out of range is
// ArrayIndexOutOfBoundsException, never undefined behaviour.
bool boolAt(const spd::game::com::watabou::utils::BoolArray& array, int cell,
            const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= array.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: cell %d, length %d", where,
			cell, static_cast<int>(array.size()));
	}
	return array[static_cast<size_t>(cell)] != 0;
}

}  // namespace

// Java: public static class ExplosiveCurseBomb extends Bomb.ConjuredBomb {}
// (:144). Defined out of line: a nested class cannot derive from a base that
// is only forward-declared in its enclosing header.
class Explosive::ExplosiveCurseBomb : public bombs::Bomb::ConjuredBomb {
public:
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java (:56-95).
int Explosive::proc(Weapon& weapon, actors::Char& attacker,
                    actors::Char& defender, int damage) {
	// Java: if (weapon instanceof MissileWeapon && ...parent != null &&
	//           parent.enchantment instanceof Explosive)
	//           durability = ((Explosive) parent.enchantment).durability;
	missiles::MissileWeapon* missile = nullptr;
	if (weapon.isInstanceOf(kMissileWeaponName)) {
		// Sound: isInstanceOf proved the runtime class.
		missile = static_cast<missiles::MissileWeapon*>(&weapon);
	}
	if (missile != nullptr && missile->parent != nullptr &&
	    missile->parent->enchantment != nullptr &&
	    missile->parent->enchantment->isInstanceOf(kName)) {
		durability =
			static_cast<Explosive*>(missile->parent->enchantment.get())
				->durability;
	}

	// Java: int durToReduce = Math.round(Random.IntRange(0, 10) *
	//                                    procChanceMultiplier(attacker));
	const int durToReduce = spd::Math::round(
		static_cast<float>(wutils::Random::IntRange(0, 10)) *
		procChanceMultiplier(attacker));
	const int currentDurability = durability;
	durability -= durToReduce;

	if (currentDurability > 50 && durability <= 50) {
		// Java: attacker.sprite.showStatus(CharSprite.WARNING,
		//                                    Messages.get(this, "warm"));
		//       GLog.w(Messages.get(this, "desc_warm"));
		//       attacker.sprite.emitter().burst(SmokeParticle.FACTORY, 4);
		// Sprite/particle effects are unported and the GLog lines are
		// skipped; the text lookups and the quickslot refresh are kept.
		(void)messages::Messages::get(messageClass(), "warm");
		(void)messages::Messages::get(messageClass(), "desc_warm");
		Item::updateQuickslot();
	} else if (currentDurability > 10 && durability <= 10) {
		// Java: attacker.sprite.showStatus(CharSprite.WARNING,
		//                                    Messages.get(this, "hot"));
		//       GLog.n(Messages.get(this, "desc_hot"));
		//       attacker.sprite.emitter().burst(BlastParticle.FACTORY, 5);
		(void)messages::Messages::get(messageClass(), "hot");
		(void)messages::Messages::get(messageClass(), "desc_hot");
		Item::updateQuickslot();
	} else if (durability <= 0) {
		levels::Level& level = requireLevel("Explosive::proc");

		// Java: the explosion position is the closest adjacent free cell to
		// the defender, which is the attacker's cell when they are adjacent.
		int explosionPos = -1;
		for (const int32_t offset : wutils::PathFinder::NEIGHBOURS8) {
			const int cell = defender.pos + offset;
			if (!boolAt(level.solid, cell, "Explosive::proc") &&
			    (explosionPos == -1 ||
			     level.trueDistance(attacker.pos, cell) <
			         level.trueDistance(attacker.pos, explosionPos))) {
				explosionPos = cell;
			}
		}
		if (explosionPos == -1) {
			explosionPos = defender.pos;
		}

		// Java: new ExplosiveCurseBomb().explode(explosionPos);
		const spd::Ref<ExplosiveCurseBomb> bomb =
			spd::makeRef<ExplosiveCurseBomb>();
		bomb->explode(explosionPos);

		durability += 100;
		Item::updateQuickslot();

		if (missile != nullptr) {
			// Java: the explosion damages thrown weapons.
			missile->damage(9 * missile->durabilityPerUse());
		}
	}

	// Java: if (weapon instanceof MissileWeapon && parent != null &&
	//           parent.enchantment instanceof Explosive) {
	//           parent.enchantment.durability = durability;
	//           durability = 100; }
	if (missile != nullptr && missile->parent != nullptr &&
	    missile->parent->enchantment != nullptr &&
	    missile->parent->enchantment->isInstanceOf(kName)) {
		static_cast<Explosive*>(missile->parent->enchantment.get())
			->durability = durability;
		durability = 100;
	}

	return damage;
}

// Java (:97-101).
void Explosive::merge(const Explosive& other) {
	const int diff = 100 - other.durability;
	durability -= diff;
	// This can make durability negative, in which case many explosions can
	// happen in succession (Java's own comment).
}

// Java (:103-105).
void Explosive::clear() {
	durability = 100;
}

// Java (:139-141).
bool Explosive::curse() {
	return true;
}

// Java (:107-123).
spd::String Explosive::desc() {
	spd::String text = Weapon::Enchantment::desc();
	if (durability > 50) {
		text = text + " " + messages::Messages::get(messageClass(), "desc_cool");
	} else if (durability > 10) {
		text = text + " " + messages::Messages::get(messageClass(), "desc_warm");
	} else {
		text = text + " _" +
		       messages::Messages::get(messageClass(), "desc_hot") + "_";
	}
	return text;
}

// Java (:125-137).
void Explosive::restoreFromBundle(spd::Bundle& bundle) {
	Weapon::Enchantment::restoreFromBundle(bundle);
	durability = bundle.getInt(DURABILITY);
}

void Explosive::storeInBundle(spd::Bundle& bundle) const {
	Weapon::Enchantment::storeInBundle(bundle);
	bundle.putInt(DURABILITY, durability);
}

const char* Explosive::javaClassName() const {
	return kName;
}

bool Explosive::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Weapon::Enchantment::isInstanceOf(javaClassName);
}

const messages::MessageClass* Explosive::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Weapon::Enchantment::messageClass()};
	return &kChain;
}

const char* Explosive::ExplosiveCurseBomb::javaClassName() const {
	return kExplosiveBombName;
}

bool Explosive::ExplosiveCurseBomb::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kExplosiveBombName) == 0 ||
	       bombs::Bomb::ConjuredBomb::isInstanceOf(javaClassName);
}

const messages::MessageClass*
Explosive::ExplosiveCurseBomb::messageClass() const {
	static const messages::MessageClass kChain{
		kExplosiveBombName, bombs::Bomb::ConjuredBomb::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Explosive",
	Explosive);
const bool kRegisteredBomb = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses."
	"Explosive$ExplosiveCurseBomb",
	Explosive::ExplosiveCurseBomb);

}  // namespace

}  // namespace curses
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
