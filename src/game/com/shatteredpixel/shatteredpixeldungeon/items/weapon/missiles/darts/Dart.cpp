// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.darts.Dart (SPN v4.0.3), implementation. Dart.h owns the port's
// scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/Dart.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace missiles {
namespace darts {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts."
	"Dart";
const char* const kCrossbowName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Crossbow";
const char* const kChargedShotName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"Crossbow$ChargedShot";

}  // namespace

// Java (:117): protected static Crossbow bow;
//
// Crossbow is not ported, so no Crossbow instance can exist in this tree and
// this Ref stays empty (the registry's stub for Crossbow aborts at
// construction). It is a Ref<Item> so updateCrossbow() can type-check the
// (impossible) instanceof branches; every reader guards on it and aborts if it
// is ever non-null, which keeps a future Crossbow port from silently taking a
// wrong branch.
spd::Ref<Item> Dart::bow;

// Java (:50-64). image and hitSound are unported asset ids (see Dart.h); the
// rest is real data.
Dart::Dart() {
	levelKnown = true;
	hitSoundPitch = 1.3f;
	tier = 1;
	// infinite, even with penalties
	baseUses = 1000.0f;
	// all darts share a set ID
	setID = 0;

	// MissileWeapon's constructor ran defaultQuantity() before Dart existed
	// as a dynamic type; C++ dispatches that to MissileWeapon (3), Java to
	// Dart (2). Re-apply Java's value, exactly like the usesToID note in
	// MissileWeapon's constructor.
	quantity(defaultQuantity());
}

// Java (:68-73).
spd::ArrayList<spd::String> Dart::actions(actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = MissileWeapon::actions(hero);
	actions.add(spd::String(AC_TIP));
	return actions;
}

// Java (:75-81). super.execute is Item's (neither MissileWeapon nor Dart's
// ancestors override it); the TIP branch opens the seed selector, which is UI
// and unported.
void Dart::execute(actors::hero::Hero* hero, const spd::String& action) {
	MissileWeapon::execute(hero, action);
	if (action.equals(AC_TIP)) {
		// Java: GameScene.selectItem(itemSelector); itemSelector is a
		// WndBag.ItemSelector filtering Plant.Seed. WndBag and most seed
		// classes are unported.
		unportedMethod("Dart::execute(TIP)",
		               "GameScene::selectItem, WndBag and the Plant.Seed "
		               "selector");
	}
}

// Java (:83-98).
int Dart::min(int32_t lvl) {
	if (bow != nullptr) {
		// Java: bow.dartMin() (+4+bow.buffedLvl() for a charged non-tipped
		// shot) -- Crossbow is unported.
		unportedMethod("Dart::min", "Crossbow");
	}
	// 1 base, down from 2; scaling unchanged.
	return 1 + lvl;
}

// Java (:100-115).
int Dart::max(int32_t lvl) {
	if (bow != nullptr) {
		unportedMethod("Dart::max", "Crossbow");
	}
	// 2 base, down from 5; scaling unchanged.
	return 2 + 2 * lvl;
}

// Java (:119-130). The hero's weapon slots exist in the port, so the shape is
// real; Crossbow can never be the runtime class while it is unported (the
// header note on bow).
void Dart::updateCrossbow() {
	if (Dungeon::hero == nullptr) {
		bow = nullptr;
	} else if (Dungeon::hero->belongings.weapon() != nullptr &&
	           Dungeon::hero->belongings.weapon()->isInstanceOf(kCrossbowName)) {
		unportedMethod("Dart::updateCrossbow", "Crossbow");
	} else if (Dungeon::hero->belongings.secondWep() != nullptr &&
	           Dungeon::hero->belongings.secondWep()->isInstanceOf(
	               kCrossbowName)) {
		// player can instant swap anyway, so this is just QoL
		unportedMethod("Dart::updateCrossbow", "Crossbow");
	} else {
		bow = nullptr;
	}
}

// Java (:132-134). With bow null the Java expression short-circuits to false
// before it touches the owner.
bool Dart::crossbowHasEnchant(actors::Char& owner) {
	if (bow != nullptr) {
		unportedMethod("Dart::crossbowHasEnchant", "Crossbow");
	}
	(void)owner;
	return false;
}

// Java (:136-143). SHADOW: Weapon::hasEnchant is not virtual, so a call
// through a MissileWeapon* binds the base (Dart.h documents it).
bool Dart::hasEnchant(const char* type, actors::Char* owner) {
	if (bow != nullptr) {
		// Java: if (bow.hasEnchant(type, owner)) return true;
		unportedMethod("Dart::hasEnchant", "Crossbow");
	}
	return MissileWeapon::hasEnchant(type, owner);
}

// Java (:145-153).
float Dart::accuracyFactor(actors::Char* owner, actors::Char* target) {
	if (bow != nullptr) {
		if (owner == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Dart::accuracyFactor: owner is null (Java NPE'd at "
				"owner.buff, Dart.java:148)");
		}
		if (owner->buff(kChargedShotName) != nullptr) {
			return static_cast<float>(actors::Char::INFINITE_ACCURACY);
		}
	}
	return MissileWeapon::accuracyFactor(owner, target);
}

// Java (:155-166).
int Dart::proc(actors::Char* attacker, actors::Char* defender,
               int damage) {
	if (bow != nullptr && !processingChargedShot) {
		// Java: damage = bow.proc(attacker, defender, damage);
		unportedMethod("Dart::proc", "Crossbow");
	}
	const int dmg = MissileWeapon::proc(attacker, defender, damage);
	if (!processingChargedShot) {
		processChargedShot(defender, damage);
	}
	return dmg;
}

// Java (:168-172).
int32_t Dart::throwPos(actors::hero::Hero* user, int32_t dst) {
	updateCrossbow();
	return MissileWeapon::throwPos(user, dst);
}

// Java (:174-180).
void Dart::onThrow(int32_t cell) {
	updateCrossbow();
	// we have to set this here, as on-hit effects can move the target we aim
	// at
	chargedShotPos = cell;
	MissileWeapon::onThrow(cell);
}

// Java (:184-211). The whole body is gated on a non-null bow (and a
// Crossbow$ChargedShot buff); Crossbow is unported, so the guard aborts instead
// of pretending. The flag bookkeeping is Java's.
void Dart::processChargedShot(actors::Char* target, int dmg) {
	processingChargedShot = true;
	if (chargedShotPos != -1 && bow != nullptr &&
	    Dungeon::hero != nullptr &&
	    Dungeon::hero->buff(kChargedShotName) != nullptr) {
		// Java builds a PathFinder distance map, clones it, walks
		// Actor.chars(), schedules a VFX-priority Actor that calls
		// bow.onAbilityKill(), and recursively procs every char in range.
		(void)target;
		(void)dmg;
		unportedMethod("Dart::processChargedShot",
		               "Crossbow$ChargedShot, the cloned PathFinder distance "
		               "map, the VFX Actor and Crossbow::onAbilityKill");
	}
	chargedShotPos = -1;
	processingChargedShot = false;
}

// Java (:213-219). SHADOW: MissileWeapon::decrementDurability is not virtual
// (Dart.h documents it).
void Dart::decrementDurability() {
	MissileWeapon::decrementDurability();
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Dart::decrementDurability: Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero.buff, Dart.java:216)");
	}
	if (Dungeon::hero->buff(kChargedShotName) != nullptr) {
		// Java: Dungeon.hero.buff(ChargedShot.class).detach();
		unportedMethod("Dart::decrementDurability", "Crossbow$ChargedShot");
	}
}

// Java (:221-229).
void Dart::throwSound() {
	updateCrossbow();
	if (bow != nullptr) {
		// Java: Sample.INSTANCE.play(Assets.Sounds.ATK_CROSSBOW, 1,
		//     Random.Float(0.87f, 1.15f));
		unportedMethod("Dart::throwSound", "Sample and Assets.Sounds");
	}
	MissileWeapon::throwSound();
}

// Java (:231-244).
spd::String Dart::info() {
	updateCrossbow();
	if (bow != nullptr) {
		// Java: while the bow is unidentified, temporarily swap in a fresh
		// Crossbow so the text cannot leak its identity.
		unportedMethod("Dart::info", "Crossbow");
	}
	return MissileWeapon::info();
}

// Java (:246-249).
bool Dart::isUpgradable() {
	return false;
}

// Java (:251-254).
bool Dart::isIdentified() {
	return true;
}

// Java (:256-259).
int32_t Dart::defaultQuantity() {
	return 2;
}

// Java (:261-264): half normal value.
int Dart::value() {
	return spd::Math::round(static_cast<float>(MissileWeapon::value()) / 2.0f);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Dart::javaClassName() const {
	return kName;
}

const messages::MessageClass* Dart::staticMessageClass() {
	static const messages::MessageClass kDartClass{
		kName, MissileWeapon::staticMessageClass()};
	return &kDartClass;
}

const messages::MessageClass* Dart::messageClass() const {
	return staticMessageClass();
}

bool Dart::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MissileWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered =
	SPD_REGISTER_CLASS(
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts."
		"Dart",
		Dart);

}  // namespace

}  // namespace darts
}  // namespace missiles
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
