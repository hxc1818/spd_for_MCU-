// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.keys.CrystalKey
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/keys/
//   CrystalKey.java (38 lines)
//
// The whole class is the two constructors (:31-39) -- the no-arg one delegates
// with depth 0, exactly like Java's `this(0)` -- plus the unported sprite asset
// id from the instance initializer, which keeps image_'s default (the Dagger
// policy). Everything else (depth, stacking, uniqueness, save format) is Key's.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/Key.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace keys {

class CrystalKey : public Key {
public:
	CrystalKey();
	explicit CrystalKey(int32_t depth);
	~CrystalKey() override = default;

	const char* javaClassName() const override;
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
