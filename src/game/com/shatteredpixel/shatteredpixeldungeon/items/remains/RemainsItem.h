// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.remains.
// RemainsItem (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/remains/
//   RemainsItem.java (98 lines):
//
//   * the instance initialiser (:34-38): bones = false and
//     defaultAction = AC_USE;
//   * actions() (:42-47) -- Item's DROP/THROW plus USE;
//   * execute()'s USE branch (:49-62): doEffect(), the turn cost and the
//     detach from the backpack, in Java's order;
//   * isIdentified() (:66-69) = true, isUpgradable() (:71-74) = false and
//     value() (:76-79) = 50;
//   * get(HeroClass) (:81-96), the one remains reward per hero class.
//
// LOUD STUBS / GAPS (each is a missing dependency, never a silent change):
//   * execute(): hero.sprite.operate(hero.pos) needs CharSprite -- refused
//     only when a sprite exists (the headless build has none, the same guard
//     Char.cpp uses). Catalog.countUse(getClass()) is journal state whose
//     class is unported; it is documented and skipped at its call site, like
//     KingsCrown/Stylus. Item::detach() ends in the loud detachAll() stub, so
//     the backpack removal is the last thing that cannot complete.
//   * doEffect(Hero) is abstract here; every concrete remains item owns its
//     body and documents its own gaps.
//
// ASSETS: every `image = ItemSpriteSheet.X` in this family is an unported
// asset id; image_ keeps Item's default 0 (the Dagger policy).
#pragma once

#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace remains {

class RemainsItem : public Item {
public:
	// Java (:40): public static final String AC_USE = "USE";
	static constexpr const char* AC_USE = "USE";

	// Java's instance initialiser (:34-38).
	RemainsItem();

	// Java (:42-47).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:49-62). The USE branch runs the real effect and turn cost, then
	// stops at the unported sprite/Catalog/detach pieces (see the header).
	void execute(actors::hero::Hero* hero, const spd::String& action) override;
	// C++ hides the one-argument base overload; Java keeps both.
	using Item::execute;

	// Java (:64): protected abstract void doEffect(Hero hero);
	virtual void doEffect(actors::hero::Hero* hero) = 0;

	// Java (:66-69).
	bool isIdentified() override;

	// Java (:71-74).
	bool isUpgradable() override;

	// Java (:76-79).
	int value() override;

	// Java (:81-96). WARRIOR is also the default arm, exactly like Java's
	// `case WARRIOR: default:`.
	static spd::Ref<RemainsItem> get(actors::hero::HeroClass cls);

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// The shared reference Java passed as `hero` to Buff.affect(). Char is
	// Ref-owned in the port (see Char.h); an unmanaged Hero refuses loudly
	// rather than fabricate a reference (Buff::selfRef's rule).
	static spd::Ref<actors::Char> charRef(actors::hero::Hero& hero);
};

}  // namespace remains
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
