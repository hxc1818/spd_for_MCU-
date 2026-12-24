// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.ThrowingSpear (SPN v4.0.3), implementation. ThrowingSpear.h owns
// the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/ThrowingSpear.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace missiles {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"ThrowingSpear";

}  // namespace

// Java (:29-35). image_ and hitSound_ are unported asset ids (see the header).
ThrowingSpear::ThrowingSpear() {
	image_ = sprites::ItemSpriteSheet::THROWING_SPEAR;
	hitSoundPitch = 1.0f;
	tier = 3;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ThrowingSpear::javaClassName() const {
	return kName;
}

const messages::MessageClass* ThrowingSpear::staticMessageClass() {
	static const messages::MessageClass kThrowingSpearClass{
		kName, MissileWeapon::staticMessageClass()};
	return &kThrowingSpearClass;
}

const messages::MessageClass* ThrowingSpear::messageClass() const {
	return staticMessageClass();
}

bool ThrowingSpear::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MissileWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"ThrowingSpear",
	ThrowingSpear);

}  // namespace

}  // namespace missiles
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
