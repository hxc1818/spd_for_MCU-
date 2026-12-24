// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.keys.WornKey
// (SPN v4.0.3), implementation. WornKey.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/WornKey.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.keys.WornKey";

}  // namespace

// Java (:35-42): `image = ItemSpriteSheet.WORN_KEY` is an unported asset id;
// the no-arg constructor delegates with depth 0.
WornKey::WornKey() : WornKey(0) {
	image_ = sprites::ItemSpriteSheet::WORN_KEY;
}

WornKey::WornKey(int32_t depth) {
	this->depth = depth;
}

// Java (:44-58).
bool WornKey::doPickUp(actors::hero::Hero* hero, int32_t pos) {
	// Java (:45-55):
	//   if (!SPDSettings.supportNagged()) {
	//       try { Dungeon.saveAll(); Game.runOnRenderThread(... show
	//             WndSupportPrompt ...); }
	//       catch (IOException e) { ShatteredPixelDungeon.reportException(e); }
	//   }
	// SPDSettings, WndSupportPrompt and the render thread are unported, and
	// Dungeon::saveAll is a loud stub -- the whole block is UI/settings work
	// that cannot be evaluated here.
	return Key::doPickUp(hero, pos);
}

const char* WornKey::javaClassName() const {
	return kName;
}

const messages::MessageClass* WornKey::staticMessageClass() {
	static const messages::MessageClass kWornKeyClass{
		kName, Key::staticMessageClass()};
	return &kWornKeyClass;
}

const messages::MessageClass* WornKey::messageClass() const {
	return staticMessageClass();
}

bool WornKey::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Key::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredWornKey = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.keys.WornKey", WornKey);

}  // namespace

}  // namespace keys
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
