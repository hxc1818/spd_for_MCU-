// SPD-MCU -- port of ...items.stones.StoneOfBlink. See StoneOfBlink.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfBlink.h"

#include <cstring>
#include <optional>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace stones {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfBlink";

// Java: private static Ballistica throwPath; (:36). Only throwPos()/onThrow()
// touch it, so it is file-local; an empty optional is Java's null.
std::optional<mechanics::Ballistica> throwPath;

}  // namespace

// Java (:39-42).
StoneOfBlink::StoneOfBlink() {
	image_ = sprites::ItemSpriteSheet::STONE_BLINK;
}

int32_t StoneOfBlink::throwPos(actors::hero::Hero* user, int32_t dst) {
	if (user == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"StoneOfBlink::throwPos: user is null (Java NPE'd at user.pos, "
			"StoneOfBlink.java:40)");
	}
	// Java: throwPath = new Ballistica(user.pos, dst, PROJECTILE);
	throwPath.emplace(user->pos, dst, mechanics::Ballistica::PROJECTILE);
	// Java unboxes collisionPos; a null Integer would be its NPE.
	if (!throwPath->collisionPos.has_value()) {
		spd::throwJavaException(
			"NullPointerException",
			"StoneOfBlink::throwPos: Ballistica has no collisionPos (Java "
			"NPE'd unboxing it, StoneOfBlink.java:41)");
	}
	return *throwPath->collisionPos;
}

// Java (:45-51).
void StoneOfBlink::onThrow(int32_t cell) {
	// Java: if (Actor.findChar(cell) != null && throwPath.dist >= 1)
	//           cell = throwPath.path.get(throwPath.dist-1);
	if (actors::Actor::findChar(cell) != nullptr) {
		if (!throwPath.has_value()) {
			spd::throwJavaException(
				"NullPointerException",
				"StoneOfBlink::onThrow: throwPath is null (Java NPE'd at "
				"throwPath.dist, StoneOfBlink.java:46); throwPos() must run "
				"first");
		}
		if (throwPath->dist >= 1) {
			cell = throwPath->path.get(throwPath->dist - 1);
		}
	}
	// Java: throwPath = null; super.onThrow(cell);
	throwPath.reset();
	Runestone::onThrow(cell);
}

// Java (:54-56).
void StoneOfBlink::activate(int32_t cell) {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"StoneOfBlink::activate: curUser is null (Java NPE'd at "
			"curUser.pos, StoneOfBlink.java:55)");
	}
	scrolls::ScrollOfTeleportation::teleportToLocation(*curUser, cell);
}

// -fno-rtti / Messages seams.

const char* StoneOfBlink::javaClassName() const {
	return kName;
}

const messages::MessageClass* StoneOfBlink::staticMessageClass() {
	static const messages::MessageClass kStoneOfBlinkClass{
		kName, Runestone::staticMessageClass()};
	return &kStoneOfBlinkClass;
}

const messages::MessageClass* StoneOfBlink::messageClass() const {
	return staticMessageClass();
}

bool StoneOfBlink::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Runestone::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredStoneOfBlink = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfBlink",
	StoneOfBlink);

}  // namespace

}  // namespace stones
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
