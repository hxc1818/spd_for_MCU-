// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.
// PotionOfCleansing (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/potions/
//   exotic/PotionOfCleansing.java (101 lines)
//
// PORTED:
//   * apply(Hero) (:46-52): identify(), then cleanse(hero).
//   * shatter(int cell) (:55-69): the char branch -- identify() when the cell
//     is in the hero's FOV and cleanse() on the char standing there. With no
//     char the Java body calls super.shatter(), which is Potion's loud stub.
//   * cleanse(Char) / cleanse(Char, float) (:71-86): detach every NEGATIVE
//     buff except AllyBuff/LostInventory, satisfy Hunger to STARVING, then
//     Buff.prolong(ch, Cleanse.class, duration).
//   * the nested Cleanse buff (:88-100): a POSITIVE FlavourBuff with
//     DURATION = 5f, icon IMMUNITY and the remaining-time fade.
//
// NOT PORTED -- skipped with a comment, never faked (see the .cpp):
//   * the icon (:42) -- an unported asset id;
//   * splash(cell) in the shatter char branch (:59) -- Potion::splash is
//     itself a loud stub;
//   * new Flare(...).show(curUser.sprite, 2f) (:51) -- VFX only;
//   * the Sample sound call (:62) -- audio only.
//
// BUNDLE: PotionOfCleansing adds no save keys (Item's format is the whole
// item). Cleanse is a plain FlavourBuff and saves like any other buff.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/ExoticPotion.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {
namespace exotic {

class PotionOfCleansing : public ExoticPotion {
public:
	PotionOfCleansing();
	const char* javaClassName() const override;

	// Java (:46-52).
	void apply(actors::hero::Hero* hero) override;

	// Java (:55-69).
	void shatter(int32_t cell) override;

	// Java: public static void cleanse(Char ch) (:71-73) and
	// cleanse(Char ch, float duration) (:75-86).
	static void cleanse(actors::Char& ch);
	static void cleanse(actors::Char& ch, float duration);

	// Java: public static class Cleanse extends FlavourBuff (:88-100).
	class Cleanse : public actors::buffs::FlavourBuff {
	public:
		// Java: public static final float DURATION = 5f; (:90).
		static constexpr float DURATION = 5.0f;

		// Java's instance initializer (:92-94): POSITIVE only.
		Cleanse();

		int32_t icon() override;
		void tintIcon(watabou::noosa::Image& icon) override;
		float iconFadePercent() override;

		const char* javaClassName() const override;
		bool isInstanceOf(const char* javaClassName) const override;
		const messages::MessageClass* messageClass() const override;
	};

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace exotic
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
