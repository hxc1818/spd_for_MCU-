// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.food.Food
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/food/
//   Food.java (143 lines)
// for the family base the generated food items build on:
//
//   * the stackable identity, the default EAT action and `bones` (:53-60);
//   * energy, Java's `public float energy = Hunger.HUNGRY` (:51). Hunger IS
//     ported (actors/buffs/Hunger), and the two constants keep their Java
//     values (HUNGRY = 300f, STARVING = 450f); the generated food classes read
//     them through this base.
//   * actions() (:62-67), eatingTime() (:101-112, over the ported Talent
//     table), isUpgradable()/isIdentified() (:129-137) and value() (:139-142);
//   * execute(EAT) (:69-95) -- the backpack detach, Catalog use count, the
//     Hunger feed, the GLog line, the sprite/SpellSprite visuals (guarded
//     headless), the EAT sample, the talent hook, Statistics and Badges;
//   * eatSFX() (:97-99) and satisfy() (:114-127), including the cursed
//     HornOfPlenty penalty.
//
// BUNDLE: Food adds no save keys (Item's format is the whole item).
#pragma once

#include <cstdint>

#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace food {

class Food : public Item {
public:
	const char* javaClassName() const override;

	// Java (:47, :49).
	static constexpr float TIME_TO_EAT = 3.0f;
	static constexpr const char* AC_EAT = "EAT";

	// Java Hunger's food magnitudes (:40-41), mirrored by the ported
	// actors/buffs/Hunger.
	static constexpr float HUNGRY = 300.0f;
	static constexpr float STARVING = 450.0f;

	// Java (:51): public float energy = Hunger.HUNGRY;
	float energy = HUNGRY;

	Food();
	~Food() override = default;

	// Java (:62-67).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:69-95).
	void execute(actors::hero::Hero* hero, const spd::String& action) override;

	// Java (:97-99).
	virtual void eatSFX();

	// Java (:101-112). Fully ported: the talent table is the ported one.
	virtual float eatingTime();

	// Java (:114-127).
	virtual void satisfy(actors::hero::Hero* hero);

	// Java (:129-137).
	bool isUpgradable() override;
	bool isIdentified() override;

	// Java (:139-142).
	int value() override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace food
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
