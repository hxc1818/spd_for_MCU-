// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.Shuriken (SPN v4.0.3), implementation. Shuriken.h owns the port's
// scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/Shuriken.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/noosa/Image.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.Shuriken";
const char* const kTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"Shuriken$ShurikenInstantTracker";

}  // namespace

// Java (:33-40). image_/hitSound_ are unported asset ids (see Shuriken.h);
// the rest of the block is real data.
Shuriken::Shuriken() {
	image_ = sprites::ItemSpriteSheet::SHURIKEN;
	hitSoundPitch = 1.2f;
	tier = 2;
	baseUses = 5.0f;
}

// Java (:42-46): 8 base, down from 10; scaling unchanged.
int Shuriken::max(int32_t lvl) {
	return 4 * tier + (tier == 1 ? 2 * lvl : tier * lvl);
}

// Java (:48-55). super.onThrow() is MissileWeapon::onThrow, a loud stub in
// this build, so the tail below is unreachable today.
void Shuriken::onThrow(int32_t cell) {
	MissileWeapon::onThrow(cell);

	// Java (:51-54), kept for the day the base lands:
	//   if (curUser.buff(ShurikenInstantTracker.class) == null)
	//       FlavourBuff.affect(curUser, ShurikenInstantTracker.class,
	//                          ShurikenInstantTracker.DURATION-1);
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Shuriken::onThrow: curUser is null (Java NPE'd at "
			"curUser.buff, Shuriken.java:51)");
	}
	if (curUser->buff(kTrackerName) == nullptr) {
		actors::buffs::FlavourBuff::affect<ShurikenInstantTracker>(
			curUser->shared_from_this(), kTrackerName,
			static_cast<float>(ShurikenInstantTracker::DURATION - 1));
	}
}

// Java (:57-60): the attack is instant while the tracker is not up.
float Shuriken::castDelay(actors::Char* user, int32_t cell) {
	if (user == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Shuriken::castDelay: user is null (Java NPE'd at user.buff, "
			"Shuriken.java:59)");
	}
	return user->buff(kTrackerName) != nullptr
	           ? MissileWeapon::castDelay(user, cell)
	           : 0.0f;
}

// ---------------------------------------------------------------------------
// Shuriken$ShurikenInstantTracker (:62-81).
// ---------------------------------------------------------------------------

// Java: public static int DURATION = 20; (:64).
int32_t Shuriken::ShurikenInstantTracker::DURATION = 20;

// Java (:66-69). BuffIndicator.THROWN_WEP is 85 (BuffIndicator.java:138);
// ui/BuffIndicator.h has no such constant yet (see Shuriken.h).
int32_t Shuriken::ShurikenInstantTracker::icon() {
	return 85;
}

// Java (:71-74).
void Shuriken::ShurikenInstantTracker::tintIcon(
	watabou::noosa::Image& icon) {
	icon.hardlight(0.6f, 0.6f, 0.6f);
}

// Java (:76-79).
float Shuriken::ShurikenInstantTracker::iconFadePercent() {
	return spd::Math::max(
		0.0f,
		(static_cast<float>(DURATION) - visualcooldown()) /
			static_cast<float>(DURATION));
}

const char* Shuriken::ShurikenInstantTracker::javaClassName() const {
	return kTrackerName;
}

bool Shuriken::ShurikenInstantTracker::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kTrackerName) == 0 ||
	       actors::buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass*
Shuriken::ShurikenInstantTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kTrackerName, actors::buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Shuriken::javaClassName() const {
	return kName;
}

const messages::MessageClass* Shuriken::staticMessageClass() {
	static const messages::MessageClass kShurikenClass{
		kName, MissileWeapon::staticMessageClass()};
	return &kShurikenClass;
}

const messages::MessageClass* Shuriken::messageClass() const {
	return staticMessageClass();
}

bool Shuriken::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MissileWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.Shuriken",
	Shuriken);
const bool kTrackerRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"Shuriken$ShurikenInstantTracker",
	Shuriken::ShurikenInstantTracker);

}  // namespace

}  // namespace missiles
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
