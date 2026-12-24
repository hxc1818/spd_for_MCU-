// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.keys.IronKey
// (SPN v4.0.3), implementation. IronKey.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/IronKey.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.keys.IronKey";

}  // namespace

// Java (:31-38): `image = ItemSpriteSheet.IRON_KEY` is an unported asset id;
// the no-arg constructor delegates with depth 0.
IronKey::IronKey() : IronKey(0) {
	image_ = sprites::ItemSpriteSheet::IRON_KEY;
}

IronKey::IronKey(int32_t depth) {
	this->depth = depth;
}

const char* IronKey::javaClassName() const {
	return kName;
}

const messages::MessageClass* IronKey::staticMessageClass() {
	static const messages::MessageClass kIronKeyClass{
		kName, Key::staticMessageClass()};
	return &kIronKeyClass;
}

const messages::MessageClass* IronKey::messageClass() const {
	return staticMessageClass();
}

bool IronKey::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Key::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredIronKey = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.keys.IronKey", IronKey);

}  // namespace

}  // namespace keys
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
