// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// ScrollOfMirrorImage (SPN v4.0.3), implementation. ScrollOfMirrorImage.h
// owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfMirrorImage.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/MirrorImage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {

using items::unportedMethod;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfMirrorImage";
const char* const kScrollName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll";

}  // namespace

// Java (:41-43).
ScrollOfMirrorImage::ScrollOfMirrorImage() {
	icon = sprites::ItemSpriteSheet::Icons::SCROLL_MIRRORIMG;
	// icon = ItemSpriteSheet.Icons.SCROLL_MIRRORIMG -- unported asset id.
	// bones keeps Java's default (false), like most scrolls.
}

// Java (:62-64).
int ScrollOfMirrorImage::spawnImages(actors::hero::Hero* hero, int nImages) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfMirrorImage::spawnImages: hero is null (Java NPE'd at "
			"hero.pos, ScrollOfMirrorImage.java:63)");
	}
	return spawnImages(hero, hero->pos, nImages);
}

// Java (:66-93).
int ScrollOfMirrorImage::spawnImages(actors::hero::Hero* hero, int pos,
                                     int nImages) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfMirrorImage::spawnImages: Dungeon.level is null (Java "
			"NPE'd at Dungeon.level.passable, ScrollOfMirrorImage.java:73)");
	}
	levels::Level& level = *Dungeon::level;

	// Java: ArrayList<Integer> respawnPoints.
	std::vector<int32_t> respawnPoints;
	for (const int32_t offset :
	     com::watabou::utils::PathFinder::NEIGHBOURS9) {
		const int32_t p = pos + offset;
		// Java: Actor.findChar( p ) == null && Dungeon.level.passable[p]
		// (short-circuit: passable is only read when the cell is free).
		if (actors::Actor::findChar(p) == nullptr) {
			// Java int[] access: out of range is
			// ArrayIndexOutOfBoundsException, not undefined behaviour.
			if (p < 0 || static_cast<size_t>(p) >= level.passable.size()) {
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"ScrollOfMirrorImage::spawnImages: passable[%d] with "
					"length %zu",
					p, level.passable.size());
			}
			if (level.passable[static_cast<size_t>(p)] != 0) {
				respawnPoints.push_back(p);
			}
		}
	}

	int spawned = 0;
	while (nImages > 0 && !respawnPoints.empty()) {
		// Java: int index = Random.index( respawnPoints );
		const int index =
			com::watabou::utils::Random::index(respawnPoints.size());
		// Java:
		//   MirrorImage mob = new MirrorImage();
		//   mob.duplicate( hero );
		//   GameScene.add( mob );
		//   ScrollOfTeleportation.appear( mob, respawnPoints.get( index ) );
		const spd::Ref<actors::mobs::npcs::MirrorImage> mob =
			spd::makeRef<actors::mobs::npcs::MirrorImage>();
		mob->duplicate(*hero);
		scenes::GameScene::add(mob);
		ScrollOfTeleportation::appear(
			*mob, respawnPoints[static_cast<size_t>(index)]);
		respawnPoints.erase(respawnPoints.begin() + index);
		nImages--;
		spawned++;
	}
	return spawned;
}

// Java (:47-60).
void ScrollOfMirrorImage::doRead() {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfMirrorImage::doRead: curUser is null (Java NPE'd at "
			"curUser.belongings, ScrollOfMirrorImage.java:49)");
	}

	detach(&curUser->belongings.backpack);

	if (spawnImages(curUser, NIMAGES) > 0) {
		// Java: GLog.i( Messages.get(this, "copies") );
		utils::GLog::i(messages::Messages::get(messageClass(), "copies"));
	} else {
		// Java: GLog.i( Messages.get(this, "no_copies") );
		utils::GLog::i(messages::Messages::get(messageClass(), "no_copies"));
	}

	// Java's identify() is Item's final no-arg form; Scroll only overrides
	// identify(boolean), which would otherwise hide it here (the same call
	// ScrollOfIdentify::doRead makes).
	Item::identify();

	// Sample.INSTANCE.play( Assets.Sounds.READ ) -- audio layer, unported.
	readAnimation();
}

// Java (:95-98).
int ScrollOfMirrorImage::value() {
	return isKnown() ? 30 * quantity() : Scroll::value();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ScrollOfMirrorImage::javaClassName() const {
	return kName;
}

const messages::MessageClass* ScrollOfMirrorImage::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kScrollClass{kScrollName,
	                                                 &kItemClass};
	static const messages::MessageClass kScrollOfMirrorImageClass{
		kName, &kScrollClass};
	return &kScrollOfMirrorImageClass;
}

const messages::MessageClass* ScrollOfMirrorImage::messageClass() const {
	return staticMessageClass();
}

bool ScrollOfMirrorImage::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Scroll::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredScrollOfMirrorImage = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfMirrorImage",
	ScrollOfMirrorImage);

}  // namespace

}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
