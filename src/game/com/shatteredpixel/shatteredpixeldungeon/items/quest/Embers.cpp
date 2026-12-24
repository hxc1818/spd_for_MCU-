// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.quest.Embers
// (SPN v4.0.3), implementation. Embers.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/Embers.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.Embers";

}  // namespace

// Java's instance initializer (:28-33). image is an unported asset id.
Embers::Embers() {
	image_ = sprites::ItemSpriteSheet::EMBER;
	unique = true;
}

// Java (:35-38).
bool Embers::isUpgradable() {
	return false;
}

// Java (:40-43).
bool Embers::isIdentified() {
	return true;
}

// Java's glowing() (:45-48) is a sprite-layer hook; Item.h does not model it
// (see the header note).

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Embers::javaClassName() const {
	return kName;
}

const messages::MessageClass* Embers::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kEmbersClass{kName, &kItemClass};
	return &kEmbersClass;
}

const messages::MessageClass* Embers::messageClass() const {
	return staticMessageClass();
}

bool Embers::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredEmbers = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.Embers", Embers);

}  // namespace

}  // namespace quest
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
