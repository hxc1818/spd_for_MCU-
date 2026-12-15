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
// WHAT IS A LOUD STUB (aborts naming the missing classes, never a silent
// no-op):
//   * execute()'s TIP branch (:75-81) -- GameScene.selectItem and the
//     WndBag.ItemSelector field have no port; the selector also filters
//     Plant.Seed, and most seed classes are unported.
//   * every bow-dependent branch. Crossbow is NOT ported, so `bow` (Java
//     :117, protected static Crossbow) is a null Ref<Item> placeholder:
//     updateCrossbow() only ever clears it (a Crossbow instance cannot
//     exist), and min/max/info/proc/throwSound/hasEnchant abort if it is
//     ever non-null. `Crossbow$ChargedShot` is likewise unported.
//   * proc() (:155-166): the bow call is stubbed as above, and the remaining
//     body delegates to MissileWeapon::proc(), which is itself a loud stub
//     in this tree; processChargedShot() keeps Java's structure.
//   * onThrow() (:174-180) delegates to MissileWeapon::onThrow(), a loud
//     stub.
//   * decrementDurability() (:213-219): the base is real, the ChargedShot
//     detach is a stub. C++ NOTE: MissileWeapon::decrementDurability is not
//     virtual, so this is a SHADOW, not an override -- a call through
//     MissileWeapon* binds the base and skips this, where Java dispatched.
//     Unobservable today because the only base call site is
//     MissileWeapon::rangedHit, itself a loud stub.
//   * throwSound() (:221-229): the bow branch needs Sample/Assets; the
//     fallback is Item::throwSound(), a loud stub.
//   * info() (:231-244): the temporary-Crossbow identification branch is a
//     stub; the no-bow path is MissileWeapon::info().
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

	// Java (:75-81). The TIP branch is a loud stub (WndBag is unported).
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

	// Java (:184-211). The charged-shot body is a loud stub (bow is null).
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
	// Crossbow is NOT ported, so no instance can exist and this stays null.
	// It is typed Ref<Item> only so updateCrossbow() can hold the result of
	// the (impossible) instanceof branches; every read is guarded by a null
	// test that aborts when it is non-null. See Dart.cpp.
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
