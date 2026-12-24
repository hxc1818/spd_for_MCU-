// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.ThrowingClub (SPN v4.0.3), implementation. ThrowingClub.h owns the
// port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/ThrowingClub.h"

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
	"ThrowingClub";

}  // namespace

// Java (:29-37). image_ and hitSound_ are unported asset ids (see the header).
ThrowingClub::ThrowingClub() {
	image_ = sprites::ItemSpriteSheet::THROWING_CLUB;
	hitSoundPitch = 1.1f;
	tier = 2;
	baseUses = 12.0f;
	sticky = false;
}

// Java (:39-42): picked up instantly.
float ThrowingClub::pickupDelay() {
	return 0.0f;
}

// Java (:44-48): 8 base (down from 10), scaling unchanged.
int ThrowingClub::max(int32_t lvl) {
	return 4 * tier +       // 8 base, down from 10
	       (tier) * lvl;    // scaling unchanged
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ThrowingClub::javaClassName() const {
	return kName;
}

const messages::MessageClass* ThrowingClub::staticMessageClass() {
	static const messages::MessageClass kThrowingClubClass{
		kName, MissileWeapon::staticMessageClass()};
	return &kThrowingClubClass;
}

const messages::MessageClass* ThrowingClub::messageClass() const {
	return staticMessageClass();
}

bool ThrowingClub::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MissileWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"ThrowingClub",
	ThrowingClub);

}  // namespace

}  // namespace missiles
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
