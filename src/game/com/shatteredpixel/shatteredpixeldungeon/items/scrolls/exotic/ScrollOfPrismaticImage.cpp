// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// exotic.ScrollOfPrismaticImage (SPN v4.0.3), implementation.
// ScrollOfPrismaticImage.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfPrismaticImage.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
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
	"ScrollOfPrismaticImage";
// Named only, never required: neither class is ported, so no header exists.
const char* const kPrismaticImageMob =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs."
	"PrismaticImage";

}  // namespace

// Java's implicit constructor (:38-40 sets only the icon).
ScrollOfPrismaticImage::ScrollOfPrismaticImage() {
	// icon = ItemSpriteSheet.Icons.SCROLL_PRISIMG -- unported asset id.
}

// Java (:43-71).
void ScrollOfPrismaticImage::doRead() {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfPrismaticImage::doRead: curUser is null (Java NPE'd at "
			"curUser.belongings, ScrollOfPrismaticImage.java:45)");
	}
	// detach(curUser.belongings.backpack) -- no Backpack Bag in the port.

	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfPrismaticImage::doRead: Dungeon.level is null (Java "
			"NPE'd at Dungeon.level.mobs, ScrollOfPrismaticImage.java:47)");
	}
	levels::Level& level = *Dungeon::level;

	bool found = false;
	const spd::ArrayList<spd::Ref<actors::mobs::Mob>> mobArray =
		level.mobs.toArray();
	for (const spd::Ref<actors::mobs::Mob>& mob : mobArray) {
		// Java: m instanceof PrismaticImage. The port's class identity for a
		// Char is javaClassName() (Char.h), an exact-name compare.
		if (std::strcmp(mob->javaClassName(), kPrismaticImageMob) == 0) {
			found = true;
			mob->HP = mob->HT;
			// mob.sprite.showStatusWithIcon(POSITIVE, HT, HEALING) -- VFX.
			// Mob hides Char's sprite field with its sprite() factory, so the
			// field read is base-qualified.
			if (mob->Char::sprite != nullptr) {
				spd::throwJavaException(
					"UnsupportedOperationException",
					"ScrollOfPrismaticImage::doRead: CharSprite is not ported "
					"(Java: showStatusWithIcon, ScrollOfPrismaticImage.java:50)");
			}
		}
	}

	if (!found) {
		// Java: if (Stasis.getStasisAlly() instanceof PrismaticImage) {
		//           found = true;
		//           Stasis.getStasisAlly().HP = Stasis.getStasisAlly().HT;
		//       }
		// Stasis and the PrismaticImage mob are unported, so the branch
		// cannot be evaluated. The next Java statement creates a
		// PrismaticGuard buff, also unported: refuse once, naming all three.
		spd::throwJavaException(
			"UnsupportedOperationException",
			"ScrollOfPrismaticImage::doRead() is not implemented yet: "
			"Stasis::getStasisAlly, the PrismaticImage mob and "
			"PrismaticGuard are unported (ScrollOfPrismaticImage.java:54-63)");
	}

	// Unreachable until the refusal above is removed, but kept so the rest of
	// Java's body is visible: identify + readAnimation.
	Item::identify();
	if (curUser->sprite != nullptr) {
		readAnimation();
	}
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ScrollOfPrismaticImage::javaClassName() const {
	return kName;
}

const messages::MessageClass* ScrollOfPrismaticImage::staticMessageClass() {
	static const messages::MessageClass kScrollOfPrismaticImageClass{
		kName, ExoticScroll::staticMessageClass()};
	return &kScrollOfPrismaticImageClass;
}

const messages::MessageClass* ScrollOfPrismaticImage::messageClass() const {
	return staticMessageClass();
}

bool ScrollOfPrismaticImage::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       ExoticScroll::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredScrollOfPrismaticImage = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfPrismaticImage",
	ScrollOfPrismaticImage);

}  // namespace

}  // namespace exotic
}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
