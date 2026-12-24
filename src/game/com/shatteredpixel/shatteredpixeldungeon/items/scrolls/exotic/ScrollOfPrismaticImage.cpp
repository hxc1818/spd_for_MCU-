// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// exotic.ScrollOfPrismaticImage (SPN v4.0.3), implementation.
// ScrollOfPrismaticImage.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfPrismaticImage.h"

#include <cstring>
#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/PrismaticGuard.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/Stasis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/noosa/audio/Sample.h"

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
const char* const kPrismaticImageMob =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs."
	"PrismaticImage";
const char* const kPrismaticGuardName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.PrismaticGuard";

}  // namespace

// Java's implicit constructor (:38-40 sets only the icon).
ScrollOfPrismaticImage::ScrollOfPrismaticImage() {
	icon = sprites::ItemSpriteSheet::Icons::SCROLL_PRISIMG;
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
	detach(&curUser->belongings.backpack);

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
		// Java: m instanceof PrismaticImage -- Char has no isInstanceOf seam;
		// PrismaticImage has no subclasses, so the exact runtime name is the
		// same test.
		if (std::strcmp(mob->javaClassName(), kPrismaticImageMob) == 0) {
			found = true;
			mob->HP = mob->HT;
			// Java: m.sprite.showStatusWithIcon(CharSprite.POSITIVE,
			//     Integer.toString(m.HT), FloatingText.HEALING);
			// Mob hides Char's sprite field with its sprite() factory, so the
			// field read is base-qualified.
			if (mob->Char::sprite != nullptr) {
				mob->Char::sprite->showStatusWithIcon(
					actors::sprites::CharSprite::POSITIVE,
					spd::String(std::to_string(mob->HT).c_str()),
					effects::FloatingText::HEALING);
			}
		}
	}

	if (!found) {
		// Java: if (Stasis.getStasisAlly() instanceof PrismaticImage) {
		//           found = true;
		//           Stasis.getStasisAlly().HP = Stasis.getStasisAlly().HT;
		//       }
		actors::Char* const stasisAlly = actors::hero::spells::Stasis::getStasisAlly();
		if (stasisAlly != nullptr &&
		    std::strcmp(stasisAlly->javaClassName(), kPrismaticImageMob) == 0) {
			found = true;
			stasisAlly->HP = stasisAlly->HT;
		}
	}

	if (!found) {
		// Java: Buff.affect(curUser, PrismaticGuard.class).set(
		//           PrismaticGuard.maxHP(curUser));
		const spd::Ref<actors::Char> heroRef =
			curUser->weak_from_this().lock();
		if (!heroRef) {
			spd::throwJavaException(
				"IllegalStateException",
				"ScrollOfPrismaticImage::doRead: the hero has no shared "
				"owner, so Buff::affect cannot take a Ref<Char>");
		}
		actors::buffs::Buff::affect<actors::buffs::PrismaticGuard>(
			heroRef, kPrismaticGuardName)
			->set(actors::buffs::PrismaticGuard::maxHP(*curUser));
	}

	// Java's identify() is Item's final no-arg form.
	Item::identify();

	// Java: Sample.INSTANCE.play(Assets.Sounds.READ); readAnimation();
	watabou::noosa::Sample::instance().play(Assets::Sounds::READ);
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
