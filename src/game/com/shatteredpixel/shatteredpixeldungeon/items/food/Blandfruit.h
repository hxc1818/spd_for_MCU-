// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.food.Blandfruit
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/food/
//   Blandfruit.java (311 lines):
//
//   * the instance initializer's data (:61-69): stackable, energy =
//     Hunger.STARVING, bones;
//   * the potionAttrib field (:58) -- a Ref<Potion>, since items are shared;
//   * isSimilar() (:71-83), defaultAction() (:85-94), name() (:122-137),
//     desc() (:139-155), value() (:157-160), imbuePotion() (:166-187),
//     reset() (:212-218) and the "potionattrib" save key (:220-232);
//   * the nested Chunks (:298-309): a plain Food with energy = STARVING.
//
// WHAT IS A LOUD STUB:
//   * execute() (:96-120) -- the CHOOSE branch needs GameScene/WndUseItem and
//     the raw-EAT warning needs GLog; the rest is Food::execute (itself a
//     stub for EAT) plus Potion::apply.
//   * onThrow() (:191-210) -- Dungeon.level's map/pit arrays, Catalog,
//     Potion::shatter and the heap sprite.
//
// NOT PORTED -- sprite layer only: potionGlow (:59), the image assignments in
// imbuePotion (:171-184) and glowing() (:234-237). image ids are unported
// assets, and ItemSprite.Glowing has no headless type.
//
// NOT PORTED -- no C++ base exists: the nested CookFruit recipe (:239-296)
// extends items.Recipe, which is unported (same policy as ExoticPotion's
// nested recipe). cook(Seed) (:162-164) is skipped with it: Potion.SeedToPotion
// is unported.
//
// JVM BINARY NAMES: ...Blandfruit and ...Blandfruit$Chunks.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/Food.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/Potion.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace food {

class Blandfruit : public Food {
public:
	const char* javaClassName() const override;

	// Java (:189): public static final String POTIONATTRIB = "potionattrib";
	static constexpr const char* POTIONATTRIB = "potionattrib";

	// Java (:61-69): the instance initializer.
	Blandfruit();
	~Blandfruit() override = default;

	// Java (:58): public Potion potionAttrib = null;
	spd::Ref<potions::Potion> potionAttrib;

	// Java (:71-83).
	bool isSimilar(const Item& item) const override;

	// Java (:85-94): null when raw (the port's empty String).
	spd::String defaultAction() override;

	// Java (:96-120). The CHOOSE / raw-EAT branches are loud stubs.
	void execute(actors::hero::Hero* hero,
	             const spd::String& action) override;

	// Java (:122-137).
	spd::String name() override;

	// Java (:139-155).
	spd::String desc() override;

	// Java (:157-160).
	int value() override;

	// Java (:166-187). The sprite/glow assignments are not ported.
	Item& imbuePotion(const spd::Ref<potions::Potion>& potion);

	// Java (:191-210). LOUD STUB.
	void onThrow(int32_t cell) override;

	// Java (:212-218).
	void reset() override;

	// Java (:220-232).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java (:298-309): public static class Chunks extends Food.
	class Chunks : public Food {
	public:
		// Java (:300-307): the instance initializer.
		Chunks();
		~Chunks() override = default;

		const char* javaClassName() const override;
		static const messages::MessageClass* staticMessageClass();
		const messages::MessageClass* messageClass() const override;
		bool isInstanceOf(const char* javaClassName) const override;
	};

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
