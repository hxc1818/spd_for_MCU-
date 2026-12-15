// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.keys.Key
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/keys/
//   Key.java (100 lines)
//
// PORTED:
//   * the instance initializer (:43-46): stackable + unique;
//   * the public int depth field (:50-51) and isSimilar() (:53-56), which is
//     Item's class identity plus the same depth;
//   * isUpgradable() = false / isIdentified() = true (:89-97);
//   * the Bundlable pair (:71-87) with Java's exact "depth" key.
//
// doPickUp (:58-69) is PARTIAL: the Statistics bookkeeping, the hero time
// spend and the SkeletonKey tracker lookup are real; Catalog, the journal
// (GameScene.pickUpJournal/WndJournal/Notes), the sound and the key display
// are unported UI/journal state and are skipped with comments at their Java
// call sites.
//
// ASSETS: `image = ItemSpriteSheet.*_KEY` in the subclasses is an unported
// asset id; image_ keeps Item's default of 0 (the Dagger policy).
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace keys {

// Java: public abstract class Key extends Item (:41).
class Key : public Item {
public:
	// Java: public static final float TIME_TO_UNLOCK = 1f; (:43)
	static constexpr float TIME_TO_UNLOCK = 1.0f;

	Key();
	~Key() override = default;

	// Java declares `public abstract class Key`, so the class stays abstract
	// here: every concrete key spells its own binary name.
	const char* javaClassName() const override = 0;

	// Java: public int depth; (:50-51). A save field (see storeInBundle).
	int32_t depth = 0;

	// Java: @Override public boolean isSimilar( Item item ) (:53-56)
	bool isSimilar(const Item& item) const override;

	// Java: @Override public boolean doPickUp(Hero hero, int pos) (:58-69).
	// PARTIAL -- see the header note.
	bool doPickUp(actors::hero::Hero* hero, int32_t pos) override;
	// C++ hides the one-argument base overload; Java keeps both.
	using Item::doPickUp;

	// Java: @Override public boolean isUpgradable() (:89-92) /
	// public boolean isIdentified() (:94-97)
	bool isUpgradable() override;
	bool isIdentified() override;

	// Java (:71-87).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// -fno-rtti seams (see Item.h). Concrete keys chain onto this.
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace keys
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
