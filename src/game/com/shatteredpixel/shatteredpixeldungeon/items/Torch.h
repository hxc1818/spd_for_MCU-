// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.Torch
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   Torch.java (96 lines):
//
//   * the instance initialiser (:42-48): stackable, defaultAction = LIGHT.
//     `image = ItemSpriteSheet.TORCH` is an unported asset id, so image_
//     keeps Item's default (the Dagger policy);
//   * actions() (:50-55): DROP, THROW, LIGHT;
//   * isUpgradable()/isIdentified() (:81-89) and value() (:91-94), 8 per torch;
//   * execute(LIGHT) (:57-79) as far as the headless world can carry it:
//     hero.spend(TIME_TO_LIGHT), hero.busy(), the detach from the backpack
//     (Item::detach) and Buff.affect(Light, DURATION) are real.
//
// LOUD STUB: the sprite operation (hero.sprite.operate) refuses when a sprite
// exists -- CharSprite is unported and a headless hero has none, which is
// Java's own no-op state. detach() itself reaches Item::detachAll for the last
// torch, which is Item's documented loud stub.
//
// SKIPPED (presentation or unported bookkeeping, each at its Java line):
// Catalog.countUse(getClass()) (journal, Catalog unported), the burning sound
// (Sample/Assets unported) and the flame emitter (particles unported).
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

class Torch : public Item {
public:
	const char* javaClassName() const override;

	// Java (:38, :40).
	static constexpr const char* AC_LIGHT = "LIGHT";
	static constexpr float TIME_TO_LIGHT = 1.0f;

	// Java's instance initialiser (:42-48).
	Torch();
	~Torch() override = default;

	// Java (:50-55).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:57-79). PARTIAL: see the header note.
	void execute(actors::hero::Hero* hero,
	             const spd::String& action) override;
	// C++ hides the base overload of the same name; Java keeps both.
	using Item::execute;

	// Java (:81-84).
	bool isUpgradable() override;

	// Java (:86-89).
	bool isIdentified() override;

	// Java (:91-94).
	int value() override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
