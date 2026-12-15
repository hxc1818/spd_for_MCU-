// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// elixirs.ElixirOfMight (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/potions/
//   elixirs/ElixirOfMight.java (150 lines)
//
// PORTED:
//   * the instance initializer's data (:40-46): unique = true and
//     talentFactor = 2f;
//   * apply() (:48-64): identify(true), hero.STR++, the HTBoost buff (Java
//     affects and resets it twice, verbatim), the HT/HP update and the
//     desc()'s HTBoost.boost(Dungeon.hero != null ? Dungeon.hero.HT : 20);
//   * HTBoost (:84-149): reset(), boost() and the static boost(int HT),
//     onLevelUp(), icon()/tintIcon()/iconFadePercent()/iconTextDisplay()/
//     desc(), and the "left" save key.
//
// REFUSALS AND REPRESENTABLE REDUCTIONS:
//   * the image initializer (:41) -- an unported asset id;
//   * hero.sprite.showStatusWithIcon (:53) -- CharSprite is unported;
//   * GLog.p (:60) and Badges.validateStrengthAttained()/validateDuelistUnlock()
//     (:62-63) -- GLog and Badges are unported;
//   * identify(true) (:50) runs Item's ported branch only while Dungeon.hero is
//     null; the unported Catalog/Statistics branch refuses when a hero exists;
//   * hero.updateHT(true) (:59): the frozen Hero.cpp refuses while a HTBoost
//     buff is attached (its guard predates this port), so apply() reproduces
//     updateHT's exact arithmetic in place: with no RingOfMight equipped the
//     multiplier is 1, so HT = 20 + 5*(lvl-1) + HTBoost + buff boost, then
//     HP += max(HT - curHT, 0) and HP = min(HP, HT). A non-null ring still
//     refuses;
//   * Hero::earnExp still refuses at level-up while HTBoost is attached
//     (Hero.cpp), so HTBoost::onLevelUp() has no Hero-side caller yet;
//   * the nested Recipe (:70-82) -- items.Recipe is unported (alchemy UI).
//
// BUNDLE: HTBoost writes Actor's "time"/"id" then "left".
#pragma once

#include "compat/Bundle.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/elixirs/Elixir.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {
namespace elixirs {

class ElixirOfMight : public Elixir {
public:
	// Java's instance initializer (:40-46).
	ElixirOfMight();
	~ElixirOfMight() override = default;

	// Java (:48-64). PARTIAL: the guard list is in the header note.
	void apply(actors::hero::Hero* hero) override;

	// Java (:66-68).
	spd::String desc() override;

	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

	// Java (:84-149): public static class HTBoost extends Buff.
	class HTBoost;
};

// Out of line after the enclosing class (the C++ nested-class rule).
class ElixirOfMight::HTBoost : public actors::buffs::Buff {
public:
	// Java's instance initializer (:86-88): POSITIVE only.
	HTBoost();
	~HTBoost() override = default;

	// Java (:92-94).
	void reset();

	// Java (:96-98): rounds left * boost(15 + 5*hero.lvl) / 5f.
	int32_t boost();

	// Java (:100-102): Math.round(4 + HT/20f).
	static int32_t boost(int32_t HT);

	// Java (:104-109).
	void onLevelUp();

	// Java (:111-114).
	int32_t icon() override;
	// Java (:116-119): icon.hardlight(1f, 0.5f, 0f).
	void tintIcon(watabou::noosa::Image& icon) override;
	// Java (:121-124).
	float iconFadePercent() override;
	// Java (:126-129).
	spd::String iconTextDisplay() override;

	// Java (:131-134).
	spd::String desc() override;

	// Java (:136-148): the "left" key.
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	// Buff has only the instance Messages seam (no static form), so the
	// nested class declares messageClass() alone.
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

private:
	// Java: private int left; (:90)
	int32_t left = 0;
};

}  // namespace elixirs
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
