// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.bombs.
// FrostBomb (SPN v4.0.3), implementation. FrostBomb.h owns the port's scope
// and the dispatch note; the bodies cite the Java lines.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/FrostBomb.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Freezing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Frost.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace bombs {

namespace {

namespace wutils = spd::game::com::watabou::utils;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.FrostBomb";
const char* const kFreezing =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Freezing";
const char* const kFrost =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Frost";

// Freezing and Frost are named only through the registry / a template
// argument, so these never-invoked thunks keep their translation units (and
// registrations) in the link. The volatile reads in explode() stop the
// optimiser from dropping them.
spd::Ref<actors::blobs::Freezing> (*volatile const kLinkFreezing)() = []() {
	return spd::makeRef<actors::blobs::Freezing>();
};
spd::Ref<actors::buffs::Frost> (*volatile const kLinkFrost)() = []() {
	return spd::makeRef<actors::buffs::Frost>();
};

// Java dereferences Dungeon.level directly (FrostBomb.java:55).
levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Buff::affect takes a Ref<Char> because Char is Ref-owned. A Char without a
// shared owner cannot yield one (shared_from_this would terminate), so refuse
// first -- the BurningTrap.cpp convention.
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"FrostBomb::explode: %s has no shared owner, so Buff::affect "
			"cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java's instance initializer (:38-40) only assigns the sprite image.
FrostBomb::FrostBomb() {
	image_ = sprites::ItemSpriteSheet::FROST_BOMB;
}

// Java (:43).
int32_t FrostBomb::explosionRange() {
	return 2;
}

// Java (:48).
void FrostBomb::explode(int32_t cell) {
	// Java: super.explode(cell); (:49)
	Bomb::explode(cell);

	levels::Level& level = requireLevel("FrostBomb::explode");

	const spd::Class* const freezing = spd::findClass(kFreezing);
	if (freezing == nullptr) {
		spd::throwJavaException(
			"ClassNotFoundException",
			"FrostBomb::explode: no C++ class is registered under \"%s\"",
			kFreezing);
	}
	// Linker anchors, not calls: see kLinkFreezing/kLinkFrost.
	(void)kLinkFreezing;
	(void)kLinkFrost;

	// Java: PathFinder.buildDistanceMap( cell, BArray.not(
	//           Dungeon.level.solid, null ), explosionRange() ); (:50)
	wutils::BoolArray passable = wutils::BArray::not_(level.solid);
	wutils::PathFinder::buildDistanceMap(cell, passable, explosionRange());

	const std::vector<int32_t>& distance = wutils::PathFinder::distance;
	for (int i = 0; i < static_cast<int>(distance.size()); i++) {
		if (distance[static_cast<size_t>(i)] >= spd::Integer::MAX_VALUE) {
			continue;
		}

		// Java: GameScene.add(Blob.seed(i, 10, Freezing.class)); (:57)
		const spd::Ref<actors::blobs::Blob> gas =
			actors::blobs::Blob::seed(i, 10, freezing);
		if (!gas) {
			spd::throwJavaException(
				"NullPointerException",
				"FrostBomb::explode: Blob.seed returned null");
		}
		scenes::GameScene::add(gas);

		// Java: Char ch = Actor.findChar(i);
		//       if (ch != null) Buff.affect(ch, Frost.class, 2f); (:54-57)
		actors::Char* const ch = actors::Actor::findChar(i);
		if (ch != nullptr) {
			actors::buffs::Buff::affect<actors::buffs::Frost>(
				refOf(*ch), kFrost, 2.0f);
		}
	}
}

// Java (:63).
int FrostBomb::value() {
	// Java: quantity * (20 + 30) -- the prices of ingredients.
	return quantity() * (20 + 30);
}

const char* FrostBomb::javaClassName() const {
	return kName;
}

const messages::MessageClass* FrostBomb::staticMessageClass() {
	static const messages::MessageClass kFrostBombClass{
		kName, Bomb::staticMessageClass()};
	return &kFrostBombClass;
}

const messages::MessageClass* FrostBomb::messageClass() const {
	return staticMessageClass();
}

bool FrostBomb::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Bomb::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredFrostBomb = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.FrostBomb",
	FrostBomb);

}  // namespace

}  // namespace bombs
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
