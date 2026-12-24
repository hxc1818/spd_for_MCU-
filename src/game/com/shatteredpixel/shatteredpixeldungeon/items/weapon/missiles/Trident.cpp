// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.Trident (SPN v4.0.3), implementation. Trident.h owns the port's
// scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/Trident.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.Trident";

}  // namespace

// Java (:29-35). image_ and hitSound_ are unported asset ids (see the header).
Trident::Trident() {
	image_ = sprites::ItemSpriteSheet::TRIDENT;
	hitSoundPitch = 0.9f;
	tier = 5;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Trident::javaClassName() const {
	return kName;
}

const messages::MessageClass* Trident::staticMessageClass() {
	static const messages::MessageClass kTridentClass{
		kName, MissileWeapon::staticMessageClass()};
	return &kTridentClass;
}

const messages::MessageClass* Trident::messageClass() const {
	return staticMessageClass();
}

bool Trident::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MissileWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.Trident",
	Trident);

}  // namespace

}  // namespace missiles
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
