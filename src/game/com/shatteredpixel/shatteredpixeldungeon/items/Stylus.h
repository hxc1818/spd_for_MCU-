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
// LOUD STUBS / SEAMS (each names its missing dependency):
//   * execute(INSCRIBE) -- GameScene.selectItem and the WndBag item selector
//     are unported UI. inscribe() is public so the effect stays reachable.
//   * GLog (the identify/cursed/inscribed messages) is unported; the three
//     refusals still return without touching the armor.
//   * Catalog.countUse(), Enchanting.show(), PurpleParticle and the hero
//     sprite operate/centerEmitter are unported. The sprite tail is guarded:
//     a headless hero (null sprite) skips it, a real sprite refuses.
//   * detach(curUser.belongings.backpack) -- Item::detachAll() is fully
//     ported, but the .cpp still skips the call, so the stylus is not
//     consumed here.
//   * Armor::inscribe() is itself a loud stub (it needs Glyph::random), so the
//     port splits the tail into inscribeGlyph(): the default calls
//     Armor::inscribe(), and a test can override it to observe the flow
//     without changing Armor.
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

	// Java (:64-75). LOUD STUB at the item selector.
	void execute(actors::hero::Hero* hero, const spd::String& action) override;

	// Java (:77-80).
	bool isUpgradable() override;

	// Java (:82-85).
	bool isIdentified() override;

	// Java: private void inscribe(Armor armor) (:87-111). Public here so the
	// effect is reachable without the unported selector.
	void inscribe(armor::Armor& armor);

	// The pre-check half of inscribe(): cursed-known, not cursed, no curse
	// glyph. A port helper (not in Java) so the branches are testable.
	bool canInscribe(armor::Armor& armor) const;

	// The unported glyph-roll tail of inscribe(). Default: Armor::inscribe()
	// (a loud stub that needs Glyph::random). Virtual so a test can observe
	// that inscribe() reached it without touching Armor.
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
