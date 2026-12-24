// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.keys.GoldenKey
// (SPN v4.0.3), implementation. GoldenKey.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/GoldenKey.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.keys.GoldenKey";

}  // namespace

// Java (:31-38): `image = ItemSpriteSheet.GOLDEN_KEY` is an unported asset id;
// the no-arg constructor delegates with depth 0.
GoldenKey::GoldenKey() : GoldenKey(0) {
	image_ = sprites::ItemSpriteSheet::GOLDEN_KEY;
}

GoldenKey::GoldenKey(int32_t depth) {
	this->depth = depth;
}

const char* GoldenKey::javaClassName() const {
	return kName;
}

const messages::MessageClass* GoldenKey::staticMessageClass() {
	static const messages::MessageClass kGoldenKeyClass{
		kName, Key::staticMessageClass()};
	return &kGoldenKeyClass;
}

const messages::MessageClass* GoldenKey::messageClass() const {
	return staticMessageClass();
}

bool GoldenKey::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Key::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredGoldenKey = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.keys.GoldenKey",
	GoldenKey);

}  // namespace

}  // namespace keys
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
