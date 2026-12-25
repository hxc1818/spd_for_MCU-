// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// GatewayTrap (SPN v4.0.3), implementation. GatewayTrap.h owns the scope and
// the guard notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/GatewayTrap.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Honeypot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace traps {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.GatewayTrap";
const char* const kHazardAssistTracker =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$"
	"HazardAssistTracker";
const char* const kShatteredPotName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Honeypot$ShatteredPot";

// Java: private static final String TELE_POS = "tele_pos"; (:151) -- the save
// spelling.
const char* const kTelePos = "tele_pos";

// Java: `ch instanceof Mob` (Hero has no subclasses in the Java tree).
bool isMob(actors::Char& ch) {
	return ch.asHero() == nullptr;
}

// Buff::prolong takes a Ref<Char>; refuse a Char without a shared owner first
// (the GeyserTrap convention).
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"GatewayTrap::activate: %s has no shared owner, so Buff::prolong "
			"cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

// Java's `telePositions.remove((Integer)newPos)`: List.remove(Object) removes
// the FIRST occurrence of the value (not the index).
void removeValue(std::vector<int32_t>& list, int32_t value) {
	const std::vector<int32_t>::iterator it =
		std::find(list.begin(), list.end(), value);
	if (it != list.end()) {
		list.erase(it);
	}
}

// Java dereferences Dungeon.level directly (heaps, passable, openSpace): a null
// level is its NullPointerException.
Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java indexes boolean[] unchecked; out of range is
// ArrayIndexOutOfBoundsException, never undefined behaviour.
bool boolAt(const spd::game::com::watabou::utils::BoolArray& array, int cell,
            const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= array.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: cell %d, length %d", where,
			cell, static_cast<int>(array.size()));
	}
	return array[static_cast<size_t>(cell)] != 0;
}

}  // namespace

// Java's instance initializer (:45-51).
GatewayTrap::GatewayTrap() {
	color = TEAL;
	shape = CROSSHAIR;

	disarmedByActivation = false;
	avoidsClosedSpaces = true;
}

// Java: @Override public void activate() (:55-149)
void GatewayTrap::activate() {
	Level& level = requireLevel("GatewayTrap::activate");

	// Java: if (telePos == -1) { ... } (:58-84)
	if (telePos == -1) {
		// Java: for (int i : PathFinder.NEIGHBOURS9) (:59)
		for (const int32_t offset :
		     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS9) {
			const int cell = pos + offset;

			// Java: Char ch = Actor.findChar(pos + i); (:60)
			actors::Char* const ch = actors::Actor::findChar(cell);
			if (ch != nullptr) {
				// Java: if (ScrollOfTeleportation.teleportChar(ch)) {
				//           if (ch instanceof Mob && state == HUNTING) {
				//               state = WANDERING;
				//               Buff.prolong(ch, HazardAssistTracker...); }
				//           telePos = ch.pos; break; } (:62-69)
				if (items::scrolls::ScrollOfTeleportation::teleportChar(*ch)) {
					if (isMob(*ch)) {
						actors::mobs::Mob& mob =
							static_cast<actors::mobs::Mob&>(*ch);
						if (mob.state == mob.HUNTING) {
							mob.state = mob.WANDERING;
							actors::buffs::Buff::prolong<
								Trap::HazardAssistTracker>(
								refOf(*ch), kHazardAssistTracker,
								Trap::HazardAssistTracker::DURATION);
						}
					}
					telePos = ch->pos;
					break;
				}
			}

			// Java: Heap heap = Dungeon.level.heaps.get(pos + i); (:71)
			const spd::Ref<items::Heap> heap = level.heaps.get(cell);

			// Java: if (heap != null && heap.type == Heap.Type.HEAP) (:72)
			if (heap != nullptr && heap->type == items::Heap::Type::HEAP) {
				// Java: int cell = Dungeon.level.randomRespawnCell(null);
				//       Item item = heap.pickUp();
				//       if (cell != -1) { Dungeon.level.drop(item, cell);
				//                        telePos = cell; break; } (:73-81)
				// The local shadows the loop's `cell` in Java too; the port
				// names it respawnCell. Note the pickup happens even when
				// respawnCell is -1, exactly like Java (the item is lost).
				const int respawnCell = level.randomRespawnCell(nullptr);
				const spd::Ref<items::Item> item = heap->pickUp();
				if (respawnCell != -1 && item != nullptr) {
					level.drop(item, respawnCell);
					telePos = respawnCell;
					break;
				}
			}
		}
	}

	// Java: if (telePos != -1) { ... } (:86-147)
	if (telePos != -1) {
		// Java: ArrayList<Integer> telePositions = new ArrayList<>(); (:88)
		std::vector<int32_t> telePositions;

		// Java: for (int i : PathFinder.NEIGHBOURS8)
		//   if (Dungeon.level.passable[telePos+i]
		//       && Actor.findChar(telePos+i) == null)
		//       telePositions.add(telePos+i); (:89-94)
		for (const int32_t offset :
		     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS8) {
			const int cell = telePos + offset;
			if (boolAt(level.passable, cell, "GatewayTrap::activate") &&
			    actors::Actor::findChar(cell) == nullptr) {
				telePositions.push_back(cell);
			}
		}

		// Java: Random.shuffle(telePositions); (:95)
		spd::game::com::watabou::utils::Random::shuffle(telePositions);

		// Java: if (Dungeon.level.passable[telePos]
		//           && Actor.findChar(telePos) == null)
		//           telePositions.add(0, telePos); (:97-100)
		if (boolAt(level.passable, telePos, "GatewayTrap::activate") &&
		    actors::Actor::findChar(telePos) == nullptr) {
			telePositions.insert(telePositions.begin(), telePos);
		}

		// Java: ArrayList<Integer> largeCharPositions = new ArrayList<>();
		//       for (int pos : telePositions)
		//           if (Dungeon.level.openSpace[pos])
		//               largeCharPositions.add(pos); (:102-107)
		std::vector<int32_t> largeCharPositions;
		for (const int32_t candidate : telePositions) {
			if (boolAt(level.openSpace, candidate, "GatewayTrap::activate")) {
				largeCharPositions.push_back(candidate);
			}
		}

		// Java: for (int i : PathFinder.NEIGHBOURS9) (:109)
		for (const int32_t offset :
		     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS9) {
			const int cell = pos + offset;

			// Java: Char ch = Actor.findChar(pos + i); (:111)
			actors::Char* const ch = actors::Actor::findChar(cell);
			if (ch != nullptr &&
			    !actors::Char::hasProp(ch, actors::Char::Property::IMMOVABLE)) {
				// Java: int newPos = -1;
				//       if (hasProp(ch, LARGE)) {
				//           if (!largeCharPositions.isEmpty())
				//               newPos = largeCharPositions.get(0);
				//       } else if (!telePositions.isEmpty())
				//           newPos = telePositions.get(0); (:113-123)
				int newPos = -1;
				if (actors::Char::hasProp(ch, actors::Char::Property::LARGE)) {
					if (!largeCharPositions.empty()) {
						newPos = largeCharPositions.front();
					}
				} else if (!telePositions.empty()) {
					newPos = telePositions.front();
				}

				if (newPos != -1) {
					// Java: telePositions.remove((Integer)newPos);
					//       largeCharPositions.remove((Integer)newPos);
					//       if (ScrollOfTeleportation.teleportToLocation(ch, newPos)) {
					//           if (ch instanceof Mob && state == HUNTING)
					//               state = WANDERING; } (:124-133)
					removeValue(telePositions, newPos);
					removeValue(largeCharPositions, newPos);
					if (items::scrolls::ScrollOfTeleportation::
						    teleportToLocation(*ch, newPos)) {
						if (isMob(*ch)) {
							actors::mobs::Mob& mob =
								static_cast<actors::mobs::Mob&>(*ch);
							if (mob.state == mob.HUNTING) {
								mob.state = mob.WANDERING;
							}
						}
					}
				}
			}

			// Java: Heap heap = Dungeon.level.heaps.get(pos + i); (:136)
			const spd::Ref<items::Heap> heap = level.heaps.get(cell);

			// Java: if (heap != null && heap.type == Heap.Type.HEAP) {
			//           Item item = heap.pickUp();
			//           Dungeon.level.drop(item, telePos);
			//           if (item instanceof Honeypot.ShatteredPot) ...
			//           Sample...; CellEmitter...; } (:137-145)
			if (heap != nullptr && heap->type == items::Heap::Type::HEAP) {
				const spd::Ref<items::Item> item = heap->pickUp();
				if (item != nullptr) {
					level.drop(item, telePos);
					// Java: if (item instanceof Honeypot.ShatteredPot)
					//           ((Honeypot.ShatteredPot)item).movePot(pos, telePos);
					if (item->isInstanceOf(kShatteredPotName)) {
						static_cast<items::Honeypot::ShatteredPot*>(item.get())
							->movePot(pos, telePos);
					}
					// Java: Sample.INSTANCE.play(Assets.Sounds.TELEPORT);
					watabou::noosa::Sample::instance().play(
						Assets::Sounds::TELEPORT);
					// Java: CellEmitter.get(pos).burst(Speck.factory(Speck.LIGHT), 4);
					watabou::noosa::particles::Emitter* const emitter =
						effects::CellEmitter::get(pos);
					if (emitter != nullptr) {
						emitter->burst(
							effects::Speck::factory(effects::Speck::LIGHT),
							4);
					}
				}
			}
		}
	}
}

// Java: storeInBundle(Bundle) (:153-157)
void GatewayTrap::storeInBundle(spd::Bundle& bundle) const {
	Trap::storeInBundle(bundle);
	bundle.putInt(kTelePos, telePos);
}

// Java: restoreFromBundle(Bundle) (:159-163)
void GatewayTrap::restoreFromBundle(spd::Bundle& bundle) {
	Trap::restoreFromBundle(bundle);
	telePos = bundle.getInt(kTelePos);
}

const char* GatewayTrap::javaClassName() const {
	return kName;
}

bool GatewayTrap::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trap::isInstanceOf(javaClassName);
}

const messages::MessageClass* GatewayTrap::messageClass() const {
	static const messages::MessageClass kChain{kName, Trap::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.GatewayTrap",
	GatewayTrap);

}  // namespace

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
