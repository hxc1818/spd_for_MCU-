// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// ScrollOfTeleportation (SPN v4.0.3), implementation. ScrollOfTeleportation.h
// owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Roots.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/RegularLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/treasure/VaultTreasureRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SpecialRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {

namespace buffs = actors::buffs;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfTeleportation";
const char* const kScrollName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll";
const char* const kRootsName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Roots";

// Static-archive linkage anchor (see the wave brief): Roots is named only by
// its dotted string in detachRoots(), so keep its translation unit alive.
spd::Ref<buffs::Roots> (*volatile const kLinkRoots)() = []() {
	return spd::makeRef<buffs::Roots>();
};

levels::Level& requireLevel() {
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfTeleportation: Dungeon.level is null");
	}
	return *Dungeon::level;
}

// Java indexes these arrays unchecked; the port reports the same
// ArrayIndexOutOfBoundsException instead of reading out of bounds.
uint8_t boolAt(const spd::game::com::watabou::utils::BoolArray& a, int i,
               const char* what) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"ScrollOfTeleportation: %s[%d] is out of range (size %d)", what, i,
			static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)];
}

int32_t terrainAt(const levels::Level& level, int cell, const char* what) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"ScrollOfTeleportation: %s[%d] is out of range (size %d)", what,
			cell, static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

// Java: ch == Dungeon.hero. Dungeon::heroChar() is the Char-level seam.
bool isHero(actors::Char& ch) {
	return Dungeon::heroChar() == &ch;
}

// Java's `Buff.detach(ch, Roots.class)` needs the char as a Ref (Buff.h). Chars
// are Ref-owned in the port; an unmanaged one is a wiring bug, refused like
// Buff::selfRef does.
spd::Ref<actors::Char> managedRef(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"ScrollOfTeleportation: unmanaged Char (%s); construct it with "
			"spd::makeRef or the class registry",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

// Java's `Buff.detach(ch, Roots.class)`: detach every Roots-assignable buff.
// Roots has no ported subclass, so the exact-name check is the whole set; an
// unmanaged char without Roots needs no Ref at all.
void detachRoots(actors::Char& ch) {
	(void)kLinkRoots;
	if (ch.buff(kRootsName) == nullptr) {
		return;
	}
	buffs::Buff::detach(managedRef(ch), kRootsName);
}

}  // namespace

// Java (:55-57): `icon = ItemSpriteSheet.Icons.SCROLL_TELEPORT` -- an unported
// asset id, so nothing survives headless.
ScrollOfTeleportation::ScrollOfTeleportation() {
	icon = sprites::ItemSpriteSheet::Icons::SCROLL_TELEPORT;
}

// Java (:60-70).
void ScrollOfTeleportation::doRead() {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfTeleportation::doRead: curUser is null (Java NPE'd at "
			"curUser.belongings, ScrollOfTeleportation.java:62)");
	}
	detach(&curUser->belongings.backpack);
	// Sample.INSTANCE.play(Assets.Sounds.READ) -- audio.

	const bool teleported = teleportPreferringUnseen(*curUser);
	if (teleported) {
		readAnimation();
	}
	// Java's identify() is Item's final no-arg form; Scroll only overrides
	// identify(boolean), which would otherwise hide it here.
	Item::identify();
}

// Java (:72-92).
bool ScrollOfTeleportation::teleportToLocation(actors::Char& ch, int pos) {
	levels::Level& level = requireLevel();

	if (pos < 0 || pos >= level.length()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"ScrollOfTeleportation::teleportToLocation: pos %d outside the "
			"level (length %d)",
			pos, level.length());
	}
	if (ch.pos < 0 || ch.pos >= level.length()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"ScrollOfTeleportation::teleportToLocation: Char.pos %d outside "
			"the level (length %d)",
			ch.pos, level.length());
	}

	// Java: PathFinder.buildDistanceMap(pos, BArray.or(passable, avoid, null))
	spd::game::com::watabou::utils::PathFinder::buildDistanceMap(
		pos, spd::game::com::watabou::utils::BArray::or_(level.passable,
		                                                  level.avoid));

	actors::Char* const occupant = actors::Actor::findChar(pos);
	const bool badTarget =
		boolAt(level.passable, pos, "passable") == 0 &&
		boolAt(level.avoid, pos, "avoid") == 0;
	if (spd::game::com::watabou::utils::PathFinder::distance[
			static_cast<size_t>(ch.pos)] == INT32_MAX ||
	    badTarget || (occupant != nullptr && occupant != &ch)) {
		if (isHero(ch)) {
			utils::GLog::w(
				messages::Messages::get(staticMessageClass(), "cant_reach"));
		}
		return false;
	}

	appear(ch, pos);
	level.occupyCell(ch);
	detachRoots(ch);

	if (isHero(ch)) {
		Dungeon::observe();
		scenes::GameScene::updateFog();
	}
	return true;
}

// Java (:94-96): teleportChar(ch, ScrollOfTeleportation.class).
bool ScrollOfTeleportation::teleportChar(actors::Char& ch) {
	return teleportChar(ch, kName);
}

// Java (:98-140).
bool ScrollOfTeleportation::teleportChar(actors::Char& ch,
                                         const char* sourceClassName) {
	if (sourceClassName == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfTeleportation::teleportChar: source class is null (Java "
			"NPE'd at ch.isImmune(source))");
	}
	levels::Level& level = requireLevel();

	// Java: in locked levels we must do a pathfind check, so just default to
	// non-regular level logic.
	if (level.asRegularLevel() == nullptr || level.locked) {
		return teleportInNonRegularLevel(ch, false);
	}

	if (actors::Char::hasProp(&ch, actors::Char::Property::IMMOVABLE) ||
	    ch.isImmune(actors::Char::DamageSource(sourceClassName))) {
		utils::GLog::w(
			messages::Messages::get(staticMessageClass(), "no_tele"));
		return false;
	}

	int count = 20;
	int pos;
	do {
		pos = level.randomRespawnCell(&ch);
		if (count-- <= 0) {
			break;
		}
	} while (pos == -1 || boolAt(level.secret, pos, "secret") != 0);

	if (pos == -1) {
		utils::GLog::w(
			messages::Messages::get(staticMessageClass(), "no_tele"));
		return false;
	}

	appear(ch, pos);
	level.occupyCell(ch);
	detachRoots(ch);

	if (isHero(ch)) {
		utils::GLog::i(messages::Messages::get(staticMessageClass(), "tele"));
		Dungeon::observe();
		scenes::GameScene::updateFog();
		if (Dungeon::hero) {
			Dungeon::hero->interrupt();
		}
	}
	return true;
}

// Java (:142-225).
bool ScrollOfTeleportation::teleportPreferringUnseen(
	actors::hero::Hero& hero) {
	levels::Level& baseLevel = requireLevel();

	// Java: in locked levels we must do a pathfind check, so just default to
	// non-regular level logic.
	if (baseLevel.asRegularLevel() == nullptr || baseLevel.locked) {
		return teleportInNonRegularLevel(hero, true);
	}
	levels::RegularLevel& level = *baseLevel.asRegularLevel();

	std::vector<int32_t> candidates;

	// Java: iterate though all rooms.
	const levels::RegularLevel::RoomList roomList = level.rooms();
	for (const levels::RegularLevel::RoomRef& roomRef : roomList) {
		levels::rooms::Room* const r = roomRef.get();
		if (r == nullptr) {
			// Java's list never holds null; nothing to walk.
			continue;
		}

		// Special rooms have extra considerations, as we teleport to their
		// entrance door. VaultTreasureRoom is a SpecialRoom-like prize room
		// with its own cached entrance.
		const bool isSpecial = r->isInstanceOf(
			levels::rooms::special::SpecialRoom::JAVA_CLASS_NAME);
		const bool isVault = r->isInstanceOf(
			levels::rooms::quest::vault::treasure::VaultTreasureRoom::
				JAVA_CLASS_NAME);
		if (isSpecial || isVault) {
			spd::Ref<levels::rooms::Room::Door> entrance;
			if (isSpecial) {
				entrance = static_cast<levels::rooms::special::SpecialRoom*>(r)
				               ->entrance();
			}
			if (isVault) {
				entrance =
					static_cast<
						levels::rooms::quest::vault::treasure::
							VaultTreasureRoom*>(r)
						->entrance();
			}
			if (entrance == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"ScrollOfTeleportation::teleportPreferringUnseen: "
					"level.pointToCell(entrance) with a null entrance "
					"(ScrollOfTeleportation.java:160)");
			}
			const int doorPos = level.pointToCell(*entrance);
			const int32_t terr = terrainAt(level, doorPos, "map");

			// Always skip doors that are locked/blocked.
			if (terr == levels::Terrain::LOCKED_DOOR ||
			    terr == levels::Terrain::CRYSTAL_DOOR ||
			    terr == levels::Terrain::BARRICADE) {
				continue;
				// Also skip open rooms whose door is in hero FOV, except
				// rooms with a hidden door: they are always considered.
			} else if (terr != levels::Terrain::SECRET_DOOR) {
				if (hero.fieldOfView.empty()) {
					spd::throwJavaException(
						"NullPointerException",
						"ScrollOfTeleportation::teleportPreferringUnseen: "
						"hero.fieldOfView is null "
						"(ScrollOfTeleportation.java:168)");
				}
				if (boolAt(hero.fieldOfView, doorPos,
				           "hero.fieldOfView") != 0) {
					continue;
				}
			}
		}

		// Otherwise, add all unseen points as a teleport candidate.
		for (const spd::game::com::watabou::utils::Point& p :
		     r->charPlaceablePoints(level)) {
			const int cell = level.pointToCell(p);
			if (boolAt(level.passable, cell, "passable") != 0 &&
			    boolAt(level.visited, cell, "visited") == 0 &&
			    boolAt(level.secret, cell, "secret") == 0 &&
			    actors::Actor::findChar(cell) == nullptr) {
				candidates.push_back(cell);
			}
		}
	}

	if (candidates.empty()) {
		// No unseen candidates, so revert to teleporting randomly.
		return teleportChar(hero);
	}

	int pos = *spd::game::com::watabou::utils::Random::element(candidates);
	bool secretDoor = false;
	int doorPos = -1;

	const levels::RegularLevel::RoomRef roomRef = level.room(pos);
	if (roomRef != nullptr) {
		levels::rooms::Room* const room = roomRef.get();
		const bool isSpecial = room->isInstanceOf(
			levels::rooms::special::SpecialRoom::JAVA_CLASS_NAME);
		const bool isVault = room->isInstanceOf(
			levels::rooms::quest::vault::treasure::VaultTreasureRoom::
				JAVA_CLASS_NAME);
		if (isSpecial || isVault) {
			spd::Ref<levels::rooms::Room::Door> entrance;
			if (isSpecial) {
				entrance = static_cast<levels::rooms::special::SpecialRoom*>(
				               room)
				               ->entrance();
			}
			if (isVault) {
				entrance =
					static_cast<
						levels::rooms::quest::vault::treasure::
							VaultTreasureRoom*>(room)
						->entrance();
			}
			if (entrance != nullptr) {
				doorPos = level.pointToCell(*entrance);
				for (const int32_t i :
				     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS8) {
					const int n = doorPos + i;
					if (!room->inside(level.cellToPoint(n))) {
						// Java indexes passable[n] here; report its
						// exception instead of reading out of bounds.
						if (n < 0 || n >= level.length()) {
							spd::throwJavaException(
								"ArrayIndexOutOfBoundsException",
								"ScrollOfTeleportation::"
								"teleportPreferringUnseen: passable[%d] "
								"outside the level (length %d)",
								n, level.length());
						}
						if (boolAt(level.passable, n, "passable") != 0 &&
						    actors::Actor::findChar(n) == nullptr) {
							secretDoor = room->isInstanceOf(
								levels::rooms::secret::SecretRoom::JAVA_CLASS_NAME);
							pos = n;
							break;
						}
					}
				}
			}
		}
	}

	utils::GLog::i(messages::Messages::get(staticMessageClass(), "tele"));
	appear(hero, pos);
	level.occupyCell(hero);
	detachRoots(hero);

	if (secretDoor &&
	    terrainAt(level, doorPos, "map") == levels::Terrain::SECRET_DOOR) {
		// Sample.INSTANCE.play(Assets.Sounds.SECRET) -- audio.
		// GameScene.discoverTile(doorPos, oldValue) -- tilemap rendering.
		level.discover(doorPos);
		// ScrollOfMagicMapping.discover(doorPos) -- CellEmitter/Speck VFX
		// only (the real discovery above already ran).
	}
	Dungeon::observe();
	scenes::GameScene::updateFog();
	return true;
}

// Java (:227-290).
bool ScrollOfTeleportation::teleportInNonRegularLevel(actors::Char& ch,
                                                       bool preferNotSeen) {
	levels::Level& level = requireLevel();

	if (actors::Char::hasProp(&ch, actors::Char::Property::IMMOVABLE)) {
		utils::GLog::w(
			messages::Messages::get(staticMessageClass(), "no_tele"));
		return false;
	}

	std::vector<int32_t> visibleValid;
	std::vector<int32_t> notVisibleValid;
	std::vector<int32_t> notSeenValid;

	// Java: boolean[] passable = Dungeon.level.passable;
	//       if LARGE: passable = BArray.and(passable, openSpace, null);
	const spd::game::com::watabou::utils::BoolArray* passable =
		&level.passable;
	spd::game::com::watabou::utils::BoolArray largePassable;
	if (actors::Char::hasProp(&ch, actors::Char::Property::LARGE)) {
		largePassable =
			spd::game::com::watabou::utils::BArray::and_(level.passable,
			                                             level.openSpace);
		passable = &largePassable;
	}

	spd::game::com::watabou::utils::PathFinder::buildDistanceMap(ch.pos,
	                                                             *passable);

	for (int i = 0; i < level.length(); i++) {
		if (spd::game::com::watabou::utils::PathFinder::distance[
				static_cast<size_t>(i)] < INT32_MAX &&
		    boolAt(level.secret, i, "secret") == 0 &&
		    actors::Actor::findChar(i) == nullptr) {
			if (preferNotSeen && boolAt(level.visited, i, "visited") == 0) {
				notSeenValid.push_back(i);
			} else if (boolAt(level.heroFOV, i, "heroFOV") != 0) {
				visibleValid.push_back(i);
			} else {
				notVisibleValid.push_back(i);
			}
		}
	}

	int pos;
	if (!notSeenValid.empty()) {
		pos = *spd::game::com::watabou::utils::Random::element(notSeenValid);
	} else if (!notVisibleValid.empty()) {
		pos =
			*spd::game::com::watabou::utils::Random::element(notVisibleValid);
	} else if (!visibleValid.empty()) {
		pos = *spd::game::com::watabou::utils::Random::element(visibleValid);
	} else {
		utils::GLog::w(
			messages::Messages::get(staticMessageClass(), "no_tele"));
		return false;
	}

	appear(ch, pos);
	level.occupyCell(ch);
	detachRoots(ch);

	if (isHero(ch)) {
		utils::GLog::i(messages::Messages::get(staticMessageClass(), "tele"));
		Dungeon::observe();
		scenes::GameScene::updateFog();
		if (Dungeon::hero) {
			Dungeon::hero->interrupt();
		}
	}
	return true;
}

// Java (:292-323). The sprite/particle/audio/Camera statements are unported;
// Char::move(pos, false) is the state change (it also re-presses the cell,
// exactly like Java).
void ScrollOfTeleportation::appear(actors::Char& ch, int pos) {
	// ch.sprite.interruptMotion() -- CharSprite.
	// heroFOV[pos]/heroFOV[ch.pos]: Sample TELEPORT -- audio.
	// CellEmitter.get(ch.pos).start(Speck.LIGHT) -- particles.
	ch.move(pos, false);
	// if (ch.pos == pos) ch.sprite.place(pos); -- CharSprite.
	// if (ch.invisible == 0) sprite alpha + AlphaTweener -- rendering.
	// heroFOV[pos] emitter / Camera follow -- rendering.
}

// Java (:325-341).
void ScrollOfTeleportation::appearVFX(actors::Char& ch) {
	levels::Level& level = requireLevel();
	// heroFOV[ch.pos]: Sample TELEPORT -- audio.
	level.occupyCell(ch);
	// invisible alpha + AlphaTweener / emitter -- rendering.
}

// Java (:343-346).
int ScrollOfTeleportation::value() {
	return isKnown() ? 30 * quantity() : Scroll::value();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ScrollOfTeleportation::javaClassName() const {
	return kName;
}

const messages::MessageClass* ScrollOfTeleportation::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kScrollClass{kScrollName,
	                                                 &kItemClass};
	static const messages::MessageClass kScrollOfTeleportationClass{
		kName, &kScrollClass};
	return &kScrollOfTeleportationClass;
}

const messages::MessageClass* ScrollOfTeleportation::messageClass() const {
	return staticMessageClass();
}

bool ScrollOfTeleportation::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Scroll::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredScrollOfTeleportation = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfTeleportation",
	ScrollOfTeleportation);

}  // namespace

}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
