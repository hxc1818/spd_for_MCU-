// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.quest.
// MetalShard (SPN v4.0.3), implementation. MetalShard.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/MetalShard.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace quest {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.MetalShard";

}  // namespace

// Java's instance initializer (:29-32). image is an unported asset id.
MetalShard::MetalShard() {
	image_ = sprites::ItemSpriteSheet::SHARD;
	stackable = true;
}

// Java (:34-37).
bool MetalShard::isUpgradable() {
	return false;
}

// Java (:39-42).
bool MetalShard::isIdentified() {
	return true;
}

// Java (:44-47).
int MetalShard::value() {
	return quantity() * 50;
}

// Java (:49-52).
int MetalShard::energyVal() {
	return quantity() * 3;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* MetalShard::javaClassName() const {
	return kName;
}

const messages::MessageClass* MetalShard::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kMetalShardClass{kName, &kItemClass};
	return &kMetalShardClass;
}

const messages::MessageClass* MetalShard::messageClass() const {
	return staticMessageClass();
}

bool MetalShard::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredMetalShard = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.MetalShard",
	MetalShard);

}  // namespace

}  // namespace quest
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
