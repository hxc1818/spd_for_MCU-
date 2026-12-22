// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.darts.Dart (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   missiles/darts/Dart.java (367 lines), the base of every dart.
//
// PORTED:
//   * the instance initialiser's real data (:50-64): levelKnown = true,
//     tier = 1, baseUses = 1000 ("infinite, even with penalties"), setID = 0
//     ("all darts share a set ID") and hitSoundPitch = 1.3f;
//   * actions() (:68-73) -- the TIP action;
//   * min(int)/max(int) (:83-115) in the no-crossbow case: 1+lvl / 2+2*lvl;
//   * crossbowHasEnchant() (:132-134): false while no Crossbow can exist;
//   * accuracyFactor() (:145-153): the ChargedShot branch is real (the buff is
//     queried by name), the rest is MissileWeapon's;
//   * hasEnchant() (:136-143) and throwPos() (:168-172) for the no-crossbow
//     case;
//   * isUpgradable() = false (:246-249), isIdentified() = true (:251-254),
//     defaultQuantity() = 2 (:256-259) and value() = round(super/2)
//     (:261-264).
//
// PORTED IN FULL (logic identical): execute()'s TIP branch (the WndBag seed
// selector and its WndOptions flow), every bow-dependent branch (Crossbow and
// Crossbow$ChargedShot are ported: min/max, hasEnchant, proc, throwSound,
// info's temporary-bow swap), processChargedShot() (:184-211, the cloned
// PathFinder distance map, the VFX-priority ability-kill Actor and the
// recursive proc) and decrementDurability()'s ChargedShot detach.
//
// C++ NOTE: MissileWeapon::decrementDurability is not virtual, so
// decrementDurability() here is a SHADOW, not an override -- a call through
// MissileWeapon* binds the base and skips this, where Java dispatched. The
// only base call site is MissileWeapon::rangedHit.
//
// C++ SHADOW vs VIRTUAL: hasEnchant (Weapon.h, non-virtual) and
// decrementDurability (MissileWeapon.h, non-virtual) are declared again here
// because Java overrides them. They hide the base names instead of overriding
// them, so a call through the base-typed pointer skips them (documented at
// each method).
//
// ASSETS: `image = ItemSpriteSheet.DART` and `hitSound = Assets.Sounds.HIT_ARROW`
// are unported asset ids; image_ and hitSound_ keep their base defaults.
// hitSoundPitch (1.3f) IS real data and is kept.
//
// CONSTRUCTION ORDER: MissileWeapon's constructor calls defaultQuantity()
// while Dart is still under construction. Java dispatches that to Dart's
// override (2); C++ dispatches to MissileWeapon's (3). The Dart constructor
// re-applies quantity(defaultQuantity()) after the base finishes, which is
// the only observable difference and restores Java's value.
#pragma once

#include <cstdint>

#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace missiles {
namespace darts {

class Dart : public MissileWeapon {
public:
	// Java (:50-64): the instance initialiser.
	Dart();
	~Dart() override = default;

	// Java (:68-73).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:75-81).
	void execute(actors::hero::Hero* hero,
	             const spd::String& action) override;

	// Java (:83-98). The using-declaration restores MissileWeapon::min()
	// next to this min(int) (C++ hides base overloads by name).
	using MissileWeapon::min;
	int min(int32_t lvl) override;

	// Java (:100-115).
	using MissileWeapon::max;
	int max(int32_t lvl) override;

	// Java (:132-134).
	bool crossbowHasEnchant(actors::Char& owner);

	// Java (:136-143). SHADOW: Weapon::hasEnchant is not virtual in C++.
	bool hasEnchant(const char* type, actors::Char* owner);

	// Java (:145-153).
	float accuracyFactor(actors::Char* owner,
	                     actors::Char* target) override;

	// Java (:155-166).
	int proc(actors::Char* attacker, actors::Char* defender,
	         int damage) override;

	// Java (:168-172).
	int32_t throwPos(actors::hero::Hero* user, int32_t dst) override;

	// Java (:174-180).
	void onThrow(int32_t cell) override;

	// Java (:184-211).
	void processChargedShot(actors::Char* target, int dmg);

	// Java (:213-219). SHADOW: MissileWeapon::decrementDurability is not
	// virtual in C++.
	void decrementDurability();

	// Java (:221-229).
	void throwSound() override;

	// Java (:231-244).
	spd::String info() override;

	// Java (:246-249).
	bool isUpgradable() override;

	// Java (:251-254).
	bool isIdentified() override;

	// Java (:256-259).
	int32_t defaultQuantity() override;

	// Java (:261-264).
	int value() override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:66): protected static final String AC_TIP = "TIP";
	static constexpr const char* AC_TIP = "TIP";

	// Java (:182): protected boolean processingChargedShot = false;
	bool processingChargedShot = false;

	// Java (:117): protected static Crossbow bow;
	//
	// The hero's equipped/backup Crossbow, or null. Typed Ref<Item> so this
	// header stays free of Crossbow.h; every read proves the dynamic class
	// with isInstanceOf(kCrossbowName) and then static_casts. See Dart.cpp.
	static spd::Ref<Item> bow;

private:
	// Java (:119-130). Sets bow from the hero's weapons; with Crossbow
	// unported the instanceof branches can never match, so it only clears.
	void updateCrossbow();

	// Java (:183): private int chargedShotPos;
	// Java's int default is 0 (not -1); the field is only meaningful between
	// onThrow() and processChargedShot().
	int32_t chargedShotPos = 0;
};

}  // namespace darts
}  // namespace missiles
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
