// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// PotionOfPurity (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/potions/
//   PotionOfPurity.java (104 lines)
//
// PORTED:
//   * the class identity chain PotionOfPurity -> Potion -> Item and its
//     registration (SPD_REGISTER_CLASS), so a save restores it by binary name;
//   * value() (:100-103): 40 * quantity once known, Potion's price otherwise;
//   * apply()'s headless effect (:92-98): identify(). Java's last statement.
//
// NOT PORTED -- guarded, never faked (see the .cpp for each site):
//   * the instance initializer's icon (:49) -- an unported asset id -- and its
//     static affectedBlobs list (:51), which is BlobImmunity.immunities();
//     BlobImmunity is not ported.
//   * shatter() (:54-90) -- the blob sweep needs BlobImmunity, Blob::clear()
//     and Level.blobs, the FOV burst needs CellEmitter/Speck, the sound needs
//     Sample, and Potion::splash() is itself a loud stub. Refuses loudly.
//   * apply()'s BlobImmunity buff, GLog line and SpellSprite VFX
//     (:94-96) -- BlobImmunity, GLog and SpellSprite are unported. No Blob can
//     exist in this build (Level::restoreFromBundle refuses blobs), so the
//     immunity has nothing to act on; attaching a stand-in buff would be
//     worse than skipping it.
//
// BUNDLE: PotionOfPurity adds no save keys (Item's format is the whole item).
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/Potion.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {

class PotionOfPurity : public Potion {
public:
	const char* javaClassName() const override;

	// Java's instance initializer (:48-52). Only the unported icon/blob list
	// is in it; Potion's constructor does the rest.
	PotionOfPurity();
	~PotionOfPurity() override = default;

	// Java (:54-90). LOUD STUB (see the header note).
	void shatter(int32_t cell) override;

	// Java (:92-98). PARTIAL: identify() is real, the unported hooks are
	// documented in the .cpp.
	void apply(actors::hero::Hero* hero) override;

	// Java (:100-103).
	int value() override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

private:
	// Java (:44): private static final int DISTANCE = 3. The blob sweep that
	// uses it is unported (shatter() above), but the value is part of the
	// class's data.
	static constexpr int32_t DISTANCE = 3;
};

}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
