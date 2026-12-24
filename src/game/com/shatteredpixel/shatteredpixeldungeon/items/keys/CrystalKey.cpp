// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.keys.CrystalKey
// (SPN v4.0.3), implementation. CrystalKey.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/CrystalKey.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace keys {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.keys.CrystalKey";

}  // namespace

// Java (:31-39): `image = ItemSpriteSheet.CRYSTAL_KEY` is an unported asset
// id; the no-arg constructor delegates with depth 0.
CrystalKey::CrystalKey() : CrystalKey(0) {
	image_ = sprites::ItemSpriteSheet::CRYSTAL_KEY;
}

CrystalKey::CrystalKey(int32_t depth) {
	this->depth = depth;
}

const char* CrystalKey::javaClassName() const {
	return kName;
}

const messages::MessageClass* CrystalKey::staticMessageClass() {
	static const messages::MessageClass kCrystalKeyClass{
		kName, Key::staticMessageClass()};
	return &kCrystalKeyClass;
}

const messages::MessageClass* CrystalKey::messageClass() const {
	return staticMessageClass();
}

bool CrystalKey::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Key::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredCrystalKey = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.keys.CrystalKey",
	CrystalKey);

}  // namespace

}  // namespace keys
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
