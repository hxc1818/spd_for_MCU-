// SPD-MCU -- port of ...actors.mobs.npcs.Wandmaker (SPN v4.0.3),
// implementation. Wandmaker.h owns the scope and the guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Wandmaker.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/CeremonialCandle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/CorpseDust.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/RegularLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {
namespace npcs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Wandmaker";
const char* const kAscensionChallenge =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"AscensionChallenge";
const char* const kMassGraveRoom =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"MassGraveRoom";
const char* const kRitualSiteRoom =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"RitualSiteRoom";
const char* const kRotGardenRoom =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"RotGardenRoom";
const char* const kDustGhostSpawner =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.CorpseDust$"
	"DustGhostSpawner";
const char* const kNewbornFireElemental =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental$"
	"NewbornFireElemental";
const char* const kAllyNewBornElemental =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental$"
	"AllyNewBornElemental";
const char* const kRotHeart =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.RotHeart";
const char* const kCeremonialCandle =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.CeremonialCandle";

// Java: private static final String NODE = "wandmaker"; and node keys
// (:239-247). Save format, verbatim.
const char* const NODE = "wandmaker";
const char* const SPAWNED = "spawned";
const char* const TYPE = "type";
const char* const GIVEN = "given";
const char* const WAND1 = "wand1";
const char* const WAND2 = "wand2";
const char* const RITUALPOS = "ritualpos";

[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

int32_t& questScoreAt(size_t i) {
	if (i >= Statistics::questScores.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "Statistics.questScores[%d], length %d",
		                        static_cast<int>(i),
		                        static_cast<int>(Statistics::questScores.size()));
	}
	return Statistics::questScores[i];
}

int32_t intAt(const std::vector<int32_t>& a, int32_t i, const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)];
}

bool boolAt(const watabou::utils::BoolArray& a, int32_t i, const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)] != 0;
}

// The Messages class chain Wandmaker.java walks is not needed yet: every
// interact path refuses at its window before a message is ported. It is added
// with the first real Messages.get call (the Fire.cpp pattern).

}  // namespace

// ---------------------------------------------------------------------------
// Wandmaker.Quest
// ---------------------------------------------------------------------------

int32_t Wandmaker::Quest::type = 0;
bool Wandmaker::Quest::spawned = false;
bool Wandmaker::Quest::given = false;
spd::Ref<items::wands::Wand> Wandmaker::Quest::wand1;
spd::Ref<items::wands::Wand> Wandmaker::Quest::wand2;
bool Wandmaker::Quest::questRoomSpawned = false;

// Java: public static void reset() (:231-237).
void Wandmaker::Quest::reset() {
	spawned = false;
	type = 0;

	wand1 = nullptr;
	wand2 = nullptr;
}

// Java: public static void storeInBundle( Bundle bundle ) (:249-271).
void Wandmaker::Quest::storeInBundle(spd::Bundle& bundle) {
	spd::Bundle node;

	node.putBool(SPAWNED, spawned);

	if (spawned) {
		node.putInt(TYPE, type);
		node.putBool(GIVEN, given);
		node.putBundlable(WAND1, wand1.get());
		node.putBundlable(WAND2, wand2.get());

		if (type == 2) {
			node.putInt(RITUALPOS, items::quest::CeremonialCandle::ritualPos);
		}
	}

	bundle.putBundle(NODE, node);
}

// Java: public static void restoreFromBundle( Bundle bundle ) (:273-293).
void Wandmaker::Quest::restoreFromBundle(spd::Bundle& bundle) {
	spd::Bundle node = bundle.getBundle(NODE);

	if (!node.isNull() && (spawned = node.getBoolean(SPAWNED))) {
		type = node.getInt(TYPE);
		given = node.getBoolean(GIVEN);

		if (node.contains(WAND1)) {
			spd::Bundlable* const raw = node.get(WAND1);
			wand1 = raw != nullptr
			            ? spd::Ref<items::wands::Wand>(
			                  static_cast<items::wands::Wand*>(raw))
			            : nullptr;
		} else {
			wand1 = nullptr;
		}
		if (node.contains(WAND2)) {
			spd::Bundlable* const raw = node.get(WAND2);
			wand2 = raw != nullptr
			            ? spd::Ref<items::wands::Wand>(
			                  static_cast<items::wands::Wand*>(raw))
			            : nullptr;
		} else {
			wand2 = nullptr;
		}

		if (type == 2) {
			items::quest::CeremonialCandle::ritualPos = node.getInt(RITUALPOS);
		}
	} else {
		reset();
	}
}

// Java: public static void spawnWandmaker( Level level, Room room )
// (:297-351).
void Wandmaker::Quest::spawnWandmaker(levels::Level& level,
                                      levels::rooms::Room& room) {
	if (questRoomSpawned) {
		questRoomSpawned = false;

		const spd::Ref<Wandmaker> npc = spd::makeRef<Wandmaker>();
		bool validPos;
		// Do not spawn wandmaker on the entrance, in front of a door, or on
		// bad terrain.
		int32_t tries = 0;
		int32_t dist = 2;
		do {
			validPos = true;
			if (tries > 30 && dist > 0) {
				tries = 0;
				dist--;
			}
			npc->pos = level.pointToCell(room.random(dist));
			if (npc->pos == level.entrance() ||
			    boolAt(level.solid, npc->pos,
			           "Wandmaker::Quest::spawnWandmaker(solid)")) {
				validPos = false;
			}
			for (const int32_t i : watabou::utils::PathFinder::NEIGHBOURS4) {
				if (intAt(level.map, npc->pos + i,
				          "Wandmaker::Quest::spawnWandmaker(map)") ==
				    levels::Terrain::DOOR) {
					validPos = false;
				}
			}
			if (level.traps.get(npc->pos) != nullptr ||
			    !boolAt(level.passable, npc->pos,
			            "Wandmaker::Quest::spawnWandmaker(passable)") ||
			    intAt(level.map, npc->pos,
			          "Wandmaker::Quest::spawnWandmaker(map)") ==
			        levels::Terrain::EMPTY_SP) {
				validPos = false;
			}
			tries++;
		} while (!validPos);
		level.mobs.add(npc);

		spawned = true;

		given = false;
		wand1 = std::static_pointer_cast<items::wands::Wand>(
			items::Generator::random(items::Generator::Category::WAND));
		wand1->cursed = false;
		wand1->upgrade();

		wand2 = std::static_pointer_cast<items::wands::Wand>(
			items::Generator::random(items::Generator::Category::WAND));
		spd::ArrayList<spd::Ref<items::Item>> toUndo;
		while (wand2->isSimilar(*wand1)) {
			toUndo.add(wand2);
			wand2 = std::static_pointer_cast<items::wands::Wand>(
				items::Generator::random(items::Generator::Category::WAND));
		}
		for (const spd::Ref<items::Item>& i : toUndo) {
			items::Generator::undoDrop(*i);
		}
		wand2->cursed = false;
		wand2->upgrade();
	}
}

// Java: public static ArrayList<Room> spawnRoom( ArrayList<Room> rooms)
// (:353-376).
spd::ArrayList<spd::Ref<levels::rooms::Room>>& Wandmaker::Quest::spawnRoom(
	spd::ArrayList<spd::Ref<levels::rooms::Room>>& rooms) {
	questRoomSpawned = false;
	if (!spawned &&
	    (type != 0 ||
	     (Dungeon::depth > 6 &&
	      watabou::utils::Random::Int(10 - Dungeon::depth) == 0))) {
		// decide between 1,2, or 3 for quest type.
		if (type == 0) type = watabou::utils::Random::Int(3) + 1;

		// Java: rooms.add(new MassGraveRoom()/RitualSiteRoom()/RotGardenRoom());
		unportedMethod("Wandmaker::Quest::spawnRoom()",
		               "levels.rooms.quest.MassGraveRoom/RitualSiteRoom/"
		               "RotGardenRoom (Wandmaker.java:360-370)");
	}
	return rooms;
}

// Java: public static boolean active() (:378-449).
bool Wandmaker::Quest::active() {
	// it is not completed
	if (wand1 == nullptr || wand2 == nullptr || !Dungeon::level ||
	    Dungeon::level->asRegularLevel() == nullptr || Dungeon::hero == nullptr) {
		return false;
	}
	levels::RegularLevel& regular = *Dungeon::level->asRegularLevel();

	if (type == 1) {
		// hero is in the mass grave room
		const spd::Ref<levels::rooms::Room> room =
			regular.room(Dungeon::hero->pos);
		if (room != nullptr &&
		    std::strcmp(room->javaClassName(), kMassGraveRoom) == 0) {
			return true;
		}

		// or if they are corpse dust cursed
		for (const spd::Ref<buffs::Buff>& b : Dungeon::hero->buffs()) {
			if (b->isInstanceOf(kDustGhostSpawner)) {
				return true;
			}
		}

		return false;
	} else if (type == 2) {
		// hero has summoned the newborn elemental
		for (const spd::Ref<mobs::Mob>& m : Dungeon::level->mobs) {
			if (std::strcmp(m->javaClassName(), kNewbornFireElemental) == 0 ||
			    std::strcmp(m->javaClassName(), kAllyNewBornElemental) == 0) {
				return true;
			}
		}

		// or hero is in the ritual room and all 4 candles are with them
		const spd::Ref<levels::rooms::Room> room =
			regular.room(Dungeon::hero->pos);
		if (room != nullptr &&
		    std::strcmp(room->javaClassName(), kRitualSiteRoom) == 0) {
			int32_t candles = 0;
			const spd::Ref<items::Item> held =
				Dungeon::hero->belongings.getItem(kCeremonialCandle);
			if (held != nullptr) {
				candles += held->quantity();
			}

			if (candles >= 4) {
				return true;
			}

			for (const spd::Ref<items::Heap>& h :
			     Dungeon::level->heaps.valueList()) {
				const spd::Ref<levels::rooms::Room> heapRoom =
					regular.room(h->pos);
				if (heapRoom != nullptr &&
				    std::strcmp(heapRoom->javaClassName(),
				                kRitualSiteRoom) == 0) {
					for (const spd::Ref<items::Item>& i : h->items) {
						if (i->isInstanceOf(kCeremonialCandle)) {
							candles += i->quantity();
						}
					}
				}
			}

			if (candles >= 4) {
				return true;
			}
		}

		return false;
	} else {
		// hero is in the rot garden room and the rot heart is alive
		const spd::Ref<levels::rooms::Room> room =
			regular.room(Dungeon::hero->pos);
		if (room != nullptr &&
		    std::strcmp(room->javaClassName(), kRotGardenRoom) == 0) {
			for (const spd::Ref<mobs::Mob>& m : Dungeon::level->mobs) {
				if (std::strcmp(m->javaClassName(), kRotHeart) == 0) {
					return true;
				}
			}
		}

		return false;
	}
}

// Java: public static void complete() (:451-460).
void Wandmaker::Quest::complete() {
	wand1 = nullptr;
	wand2 = nullptr;

	// Java: Notes.remove( Notes.Landmark.WANDMAKER ); -- journal bookkeeping.
	// other quests award score when their boss is defeated
	if (type == 1) {
		questScoreAt(1) += 2000;
	}
}

// ---------------------------------------------------------------------------
// Wandmaker
// ---------------------------------------------------------------------------

// Java's instance initializer (:63-67).
Wandmaker::Wandmaker() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.WandmakerSprite";

	properties_.add(Char::Property::IMMOVABLE);
}

// Java: @Override public Notes.Landmark landmark() (:69-72)
const char* Wandmaker::landmark() {
	return "com.shatteredpixel.shatteredpixeldungeon.journal.Notes$Landmark"
	       ".WANDMAKER";
}

// Java: @Override protected boolean act() (:74-81).
bool Wandmaker::act() {
	Char* const hero = Dungeon::heroChar();
	// Java: if (Dungeon.hero.buff(AscensionChallenge.class) != null)
	if (hero != nullptr && hero->buff(kAscensionChallenge) != nullptr) {
		die();
		return true;
	}
	return NPC::act();
}

// Java: @Override public int defenseSkill( Char enemy ) (:83-86)
int32_t Wandmaker::defenseSkill(Char* enemy) {
	(void)enemy;
	return INFINITE_EVASION;
}

// Java: @Override public void damage( int dmg, Object src ) (:88-91)
void Wandmaker::damage(int32_t dmg, const Char::DamageSource& src) {
	(void)dmg;
	(void)src;
	// do nothing
}

// Java: @Override public boolean add( Buff buff ) (:93-96)
bool Wandmaker::add(const spd::Ref<buffs::Buff>& buff) {
	(void)buff;
	return false;
}

// Java: @Override public boolean reset() (:98-101)
bool Wandmaker::reset() {
	return true;
}

// Java: @Override public boolean interact(Char c) (:103-215).
bool Wandmaker::interact(Char* c) {
	// Java: sprite.turnTo( pos, Dungeon.hero.pos ); -- VFX only.
	if (static_cast<Char&>(*this).sprite != nullptr) {
		unportedMethod("Wandmaker::interact()",
		               "CharSprite::turnTo (Wandmaker.java:105)");
	}

	if (c != Dungeon::hero.get()) {
		return true;
	}

	if (Quest::given) {
		// Java (:111-153): look the quest item up by type, then show
		// WndWandmaker or WndQuest.
		unportedMethod("Wandmaker::interact()",
		               "WndWandmaker/WndQuest (Wandmaker.java:128-152)");
	} else {
		// Java (:155-212): class-specific intro messages, WndQuest, then
		// Quest.given = true.
		unportedMethod("Wandmaker::interact()",
		               "WndQuest (Wandmaker.java:198-211)");
	}

	return true;
}

const char* Wandmaker::javaClassName() const {
	return kName;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Wandmaker",
	Wandmaker);

}  // namespace

}  // namespace npcs
}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
