// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// brews.Brew (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/potions/
//   brews/Brew.java (67 lines)
// for the family base the six concrete brews build on:
//
// PORTED:
//   * identity: javaClassName(), the MessageClass chain
//     Brew -> Potion -> Item -> Object and the -fno-rtti isInstanceOf chain;
//   * actions() (:32-37): Potion's action list without AC_DRINK;
//   * defaultAction() (:39-42): AC_THROW;
//   * the abstract shatter() (:49-50) -- pure virtual here too, so Brew stays
//     abstract exactly like Java and is never registered;
//   * isKnown() (:52-55): always true;
//   * value()/energyVal() (:57-65): 60 gold / 12 energy per quantity.
//
// REFUSALS AND REPRESENTABLE REDUCTIONS:
//   * doThrow() (:44-47) is GameScene.selectCell(thrower). The CellSelector UI
//     (and Item's static `thrower`) is not ported, so it is a loud
//     unportedMethod() reduction. GameScene has no selectCell in this build.
//   * Brew has no shared shatter/blob-seeding body in Java -- each concrete
//     brew seeds its own blob. The one block Java duplicates verbatim
//     (BlizzardBrew :48-57 and InfernalBrew :49-58) is factored into the
//     protected seedGasAround() helper so the family keeps a single copy.
//   * GameScene.add(Blob) is Actor::add() in the headless port: the blob
//     sprite/emitter half is rendering-only (the PotionOfFrost precedent).
//   * Brew inherits Potion's execute()/drink()/apply(); Brew.java overrides
//     none of them either.
//   * Potion::onThrow's journal/talent tail tests `getClass() == Brew.class`
//     by exact name, so Java's `this instanceof Brew` branch (Catalog and
//     Talent, both unported) is not reached for a concrete brew. Potion.cpp is
//     frozen for this batch; the tail is bookkeeping only, no headless state.
//
// SHADOWING (docs/HANDOVER.md, known risk 3): Java overrides
// Potion.isKnown(). The ported Potion declares it non-virtual, so
// Brew::isKnown is a SHADOW, not an override. Called through a Brew (or a
// concrete brew) it is Java's always-known answer; called through Potion*
// -- e.g. from Potion::name()/desc()/isIdentified() -- it is not. The frozen
// Potion API is not changed (the ExoticPotion precedent).
//
// BUNDLE: Brew adds no save keys (Item's format is the whole item).
#pragma once

#include <cstdint>

#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/Potion.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {
namespace brews {

class Brew : public Potion {
public:
	const char* javaClassName() const override;

	// Brew.java declares no initializer block; Potion's constructor is the
	// whole initialisation.
	Brew() = default;
	~Brew() override = default;

	// Java (:32-37).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:39-42).
	spd::String defaultAction() override;

	// Java (:44-47). LOUD STUB: GameScene.selectCell(thrower) and the
	// CellSelector UI are unported.
	void doThrow(actors::hero::Hero* hero) override;

	// Java (:49-50): abstract in Brew even though Potion is concrete.
	void shatter(int32_t cell) override = 0;

	// Java (:52-55). SHADOW of Potion::isKnown (see the header note).
	bool isKnown() const;

	// Java (:57-60) / (:62-65).
	int value() override;
	int energyVal() override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// The NEIGHBOURS8 block Java duplicates in BlizzardBrew (:48-57) and
	// InfernalBrew (:49-58): seed 120 into every non-solid neighbour, fold
	// every solid neighbour into the centre's volume (120 + 120 each), then
	// seed the centre. GameScene.add(Blob) is Actor::add() here.
	static void seedGasAround(int32_t cell, const char* blobClassName,
	                          const char* where);
};

}  // namespace brews
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
