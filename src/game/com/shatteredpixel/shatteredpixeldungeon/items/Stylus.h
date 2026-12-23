// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.Stylus
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   Stylus.java (142 lines):
//
//   * the initializer (:47-55): stackable, default action INSCRIBE, bones;
//   * actions() (:57-62): the base actions plus INSCRIBE;
//   * execute() (:64-75): the INSCRIBE branch selects an armor item;
//   * isUpgradable()/isIdentified() (:77-85) and value() (:113-116);
//   * inscribe(Armor) (:87-111): the cursed-known / cursed / curse-glyph
//     refusals, then the glyph inscription, the hero feedback and the 2-turn
//     spend.
//
// WHAT IS PORTED:
//   * execute(INSCRIBE) opens the real WndBag selector through
//     GameScene.selectItem (the InventoryScroll pattern: the anonymous
//     selector is kept as plain methods and selectItem() builds the adapter);
//   * inscribe(Armor) is the full Java body: the GLog messages, the detach,
//     Catalog.countUse, the glyph roll, the hero feedback (operate,
//     centerEmitter + PurpleParticle.BURST, Enchanting.show, Sample) and the
//     2-turn spend.
//
// SEAMS:
//   * Armor::inscribe() is real since Wave 68, so inscribeGlyph()'s default
//     calls it; the method stays virtual so a test can observe the flow
//     without rolling a glyph.
//   * The sprite feedback is guarded: a headless hero (null sprite) skips it,
//     a real sprite runs it.
#pragma once

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

namespace armor {
class Armor;
}  // namespace armor

// Java: public class Stylus extends Item (:41).
class Stylus : public Item {
public:
	// Java (:45): private static final String AC_INSCRIBE = "INSCRIBE".
	static constexpr const char* AC_INSCRIBE = "INSCRIBE";

	Stylus();
	~Stylus() override = default;

	// Java (:57-62).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:64-75).
	void execute(actors::hero::Hero* hero, const spd::String& action) override;

	// Java's anonymous WndBag.ItemSelector (:118-141), kept as plain methods.
	spd::String textPrompt();
	bool itemSelectable(Item& item);
	void onSelect(Item* item);

	// Java: GameScene.selectItem(itemSelector).
	void selectItem();

	// Java (:77-80).
	bool isUpgradable() override;

	// Java (:82-85).
	bool isIdentified() override;

	// Java: private void inscribe(Armor armor) (:87-111).
	void inscribe(armor::Armor& armor);

	// The pre-check half of inscribe(): cursed-known, not cursed, no curse
	// glyph. It logs Java's identify/cursed warnings and returns false.
	bool canInscribe(armor::Armor& armor) const;

	// The glyph-roll tail of inscribe(). Default: Armor::inscribe(). Virtual
	// so a test can observe that inscribe() reached it without rolling a
	// glyph.
	virtual void inscribeGlyph(armor::Armor& armor);

	// Java (:113-116).
	int value() override;

	const char* javaClassName() const override;

	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

private:
	// Java (:43): private static final float TIME_TO_INSCRIBE = 2.
	static constexpr float TIME_TO_INSCRIBE = 2.0f;
};

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
