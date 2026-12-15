// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// exotic.ScrollOfPassage (SPN v4.0.3), implementation.
// ScrollOfPassage.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfPassage.h"

#include <cstring>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {
namespace exotic {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfPassage";

}  // namespace

// Java's implicit constructor (:35-37 sets only the icon).
ScrollOfPassage::ScrollOfPassage() {
	// icon = ItemSpriteSheet.Icons.SCROLL_PASSAGE -- unported asset id.
}

// Java (:40-59).
void ScrollOfPassage::doRead() {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfPassage::doRead: curUser is null (Java NPE'd at "
			"curUser.belongings, ScrollOfPassage.java:42)");
	}
	// detach(curUser.belongings.backpack) -- no Backpack Bag in the port.

	// Java's identify() is Item's final no-arg form; Scroll only overrides
	// identify(boolean), which would otherwise hide it here.
	Item::identify();

	if (curUser->sprite != nullptr) {
		readAnimation();
	}

	if (!Dungeon::interfloorTeleportAllowed()) {
		// GLog.w(Messages.get(ScrollOfTeleportation.class, "no_tele")) --
		// the message log is unported. The text stays reachable through
		// Messages by the class chain.
		return;
	}

	// Java:
	//   Level.beforeTransition();
	//   InterlevelScene.mode = InterlevelScene.Mode.RETURN;
	//   InterlevelScene.returnDepth =
	//       Math.max(1, (Dungeon.depth - 1 - (Dungeon.depth-2)%5));
	//   InterlevelScene.returnBranch = 0;
	//   InterlevelScene.returnPos = -1;
	//   Game.switchScene( InterlevelScene.class );
	const int32_t returnDepth =
		spd::Math::max(1, Dungeon::depth - 1 - (Dungeon::depth - 2) % 5);

	spd::throwJavaException(
		"UnsupportedOperationException",
		"ScrollOfPassage::doRead() is not implemented yet: Level::"
		"beforeTransition, InterlevelScene (mode RETURN, returnDepth %d, "
		"returnBranch 0, returnPos -1) and Game::switchScene are unported "
		"(ScrollOfPassage.java:50-58)",
		returnDepth);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ScrollOfPassage::javaClassName() const {
	return kName;
}

const messages::MessageClass* ScrollOfPassage::staticMessageClass() {
	static const messages::MessageClass kScrollOfPassageClass{
		kName, ExoticScroll::staticMessageClass()};
	return &kScrollOfPassageClass;
}

const messages::MessageClass* ScrollOfPassage::messageClass() const {
	return staticMessageClass();
}

bool ScrollOfPassage::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       ExoticScroll::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredScrollOfPassage = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfPassage",
	ScrollOfPassage);

}  // namespace

}  // namespace exotic
}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
