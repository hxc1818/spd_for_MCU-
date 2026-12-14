// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.food.Food
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/food/
//   Food.java (143 lines)
// for the family base the generated food items build on:
//
//   * the stackable identity, the default EAT action and `bones` (:53-60);
//   * energy, Java's `public float energy = Hunger.HUNGRY` (:51). Hunger is
//     not ported, so its two constants are carried here as data with their
//     Java values (HUNGRY = 300f, STARVING = 450f, Hunger.java:40-41); the
//     generated food classes read them through this base.
//   * actions() (:62-67), eatingTime() (:101-112, over the ported Talent
//     table), isUpgradable()/isIdentified() (:129-137) and value() (:139-142);
//   * the virtual hooks a generated subclass may inherit: eatSFX() (:97-99)
//     and satisfy() (:114-127).
//
// WHAT IS A LOUD STUB:
//   * execute(EAT) (:69-95) -- the first statement detaches from
//     hero.belongings.backpack (Bag unported); the tail also needs Catalog,
//     GLog, HeroSprite, SpellSprite, Sample, Talent.onFoodEaten (ported, but
//     reached only after the detach), Statistics and Badges.
//   * satisfy() (:114-127) -- the challenge divisor is real, but the last
//     statement needs the unported Hunger buff (and HornOfPlenty's recharge
//     buff). It aborts after computing the value it cannot apply.
//   * eatSFX() -- Sample/Assets.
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

	// Java Hunger's food magnitudes (:40-41), carried as data because Hunger
	// itself is unported.
	static constexpr float HUNGRY = 300.0f;
	static constexpr float STARVING = 450.0f;

	// Java (:51): public float energy = Hunger.HUNGRY;
	float energy = HUNGRY;

	Food();
	~Food() override = default;

	// Java (:62-67).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:69-95). LOUD STUB -- see the header note.
	void execute(actors::hero::Hero* hero, const spd::String& action) override;

	// Java (:97-99). LOUD STUB: Sample and Assets.Sounds.EAT.
	virtual void eatSFX();

	// Java (:101-112). Fully ported: the talent table is the ported one.
	virtual float eatingTime();

	// Java (:114-127). LOUD STUB at the Hunger application; the challenge
	// divisor is computed first, exactly like Java.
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
