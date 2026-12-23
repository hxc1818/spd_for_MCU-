// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// DisarmingTrap (SPN v4.0.3), implementation. DisarmingTrap.h owns the scope
// and the guard notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/DisarmingTrap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Statue.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Honeypot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KindOfWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/PathFinder.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace traps {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.DisarmingTrap";
const char* const kStatue =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Statue";
const char* const kShatteredPot =
	"com.shatteredpixel.shatteredpixeldungeon.items.Honeypot$ShatteredPot";

// Java dereferences Dungeon.level directly (heaps, passable): a null level is
// its NullPointerException.
Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java indexes boolean[] unchecked; out of range is
// ArrayIndexOutOfBoundsException, never undefined behaviour.
void setFlagAt(spd::game::com::watabou::utils::BoolArray& flags, int cell,
               const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= flags.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: cell %d, length %d", where,
			cell, static_cast<int>(flags.size()));
	}
	flags[static_cast<size_t>(cell)] = 1;
}

}  // namespace

// Java's instance initializer (:43-46).
DisarmingTrap::DisarmingTrap() {
	color = RED;
	shape = LARGE_DOT;
}

// Java: @Override public void activate() (:48-116)
void DisarmingTrap::activate() {
	Level& level = requireLevel("DisarmingTrap::activate");

	// Java: Heap heap = Dungeon.level.heaps.get( pos ); (:50)
	const spd::Ref<items::Heap> heap = level.heaps.get(pos);

	// Java: if (heap != null && heap.type == Heap.Type.HEAP) { (:52)
	if (heap != nullptr && heap->type == items::Heap::Type::HEAP) {
		// Java: int cell;
		//       do {
		//           cell = Dungeon.level.randomRespawnCell(null);
		//       } while (cell != -1 && Dungeon.level.heaps.get( pos ) != null
		//                   && Dungeon.level.heaps.get( pos ).type != Heap.Type.HEAP);
		// (:54-58)
		int cell;
		do {
			cell = level.randomRespawnCell(nullptr);
		} while (cell != -1 && level.heaps.get(pos) != nullptr &&
		         level.heaps.get(pos)->type != items::Heap::Type::HEAP);

		// Java: if (cell != -1) {
		//           Item item = heap.pickUp();
		//           Heap dropped = Dungeon.level.drop( item, cell );
		//           dropped.seen = true;
		//           if (item instanceof Honeypot.ShatteredPot) ...
		//           for (int i : PathFinder.NEIGHBOURS9)
		//               Dungeon.level.visited[cell+i] = true;
		//           GameScene.updateFog(); Sample...; CellEmitter...; }
		// (:60-71)
		if (cell != -1) {
			// Java: Item item = heap.pickUp();
			//       Heap dropped = Dungeon.level.drop( item, cell );
			//       dropped.seen = true;
			//       if (item instanceof Honeypot.ShatteredPot) ...
			//       for (int i : PathFinder.NEIGHBOURS9)
			//           Dungeon.level.visited[cell+i] = true;
			//       GameScene.updateFog(); Sample...; CellEmitter...;
			const spd::Ref<items::Item> item = heap->pickUp();
			const spd::Ref<items::Heap> dropped = level.drop(item, cell);
			dropped->seen = true;
			if (item->isInstanceOf(kShatteredPot)) {
				static_cast<items::Honeypot::ShatteredPot*>(item.get())
					->movePot(pos, cell);
			}
			for (const int32_t offset :
			     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS9) {
				setFlagAt(level.visited, cell + offset,
				          "DisarmingTrap::activate");
			}
			scenes::GameScene::updateFog();
			watabou::noosa::Sample::instance().play(Assets::Sounds::TELEPORT);
			watabou::noosa::particles::Emitter* const emitter =
				effects::CellEmitter::get(pos);
			if (emitter != nullptr) {
				emitter->burst(effects::Speck::factory(effects::Speck::LIGHT), 4);
			}
		}
	}

	// Java: if (Actor.findChar(pos) instanceof Statue){
	//           Actor.findChar(pos).die(this); Sample...; CellEmitter...; }
	// (:74-78)
	actors::Char* const ch = actors::Actor::findChar(pos);
	if (ch != nullptr && std::strcmp(ch->javaClassName(), kStatue) == 0) {
		ch->die();
		// Audio/particles only.
	}

	// Java: if (Dungeon.hero.pos == pos && !Dungeon.hero.flying) { (:80)
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"DisarmingTrap::activate: Dungeon.hero is null "
			"(DisarmingTrap.java:80)");
	}
	if (Dungeon::hero->pos == pos && !Dungeon::hero->flying) {
		actors::hero::Hero& hero = *Dungeon::hero;
		// Java: KindOfWeapon weapon = hero.belongings.weapon; (:82)
		// The FIELD is read, exactly like Java (the accessor applies the
		// lost-inventory filter).
		const spd::Ref<items::KindOfWeapon> weapon = hero.belongings.weapon_;

		// Java: if (weapon != null && !weapon.cursed) { (:84)
		if (weapon != nullptr && !weapon->cursed) {
			// Java: int cell; int tries = 50;
			//       do {
			//           cell = Dungeon.level.randomRespawnCell( null );
			//           if (tries-- < 0 && cell != -1) break;
			//           PathFinder.buildDistanceMap(pos, Dungeon.level.passable);
			//       } while (cell == -1 || PathFinder.distance[cell] < 10
			//                || PathFinder.distance[cell] > 20); (:86-93)
			int cell;
			int tries = 50;
			do {
				cell = level.randomRespawnCell(nullptr);
				if (tries-- < 0 && cell != -1) {
					break;
				}
				spd::game::com::watabou::utils::PathFinder::buildDistanceMap(
					pos, level.passable);
			} while (cell == -1 ||
			         spd::game::com::watabou::utils::PathFinder::distance
				         [static_cast<size_t>(cell)] < 10 ||
			         spd::game::com::watabou::utils::PathFinder::distance
				         [static_cast<size_t>(cell)] > 20);

			// Java: if (tries < 0){ return; } (:95-97)
			if (tries < 0) {
				return;
			}

			// Java: hero.belongings.weapon = null;
			//       Dungeon.quickslot.clearItem(weapon);
			//       weapon.updateQuickslot();
			//       Dungeon.level.drop(weapon, cell).seen = true;
			//       for (int i : PathFinder.NEIGHBOURS9)
			//           Dungeon.level.mapped[cell + i] = true;
			//       GameScene.updateFog(cell, 1);
			//       GLog.w( Messages.get(this, "disarm") );
			//       Sample...; CellEmitter...; (:99-112)
			hero.belongings.weapon_ = nullptr;
			Dungeon::quickslot.clearItem(weapon);
			weapon->updateQuickslot();
			level.drop(weapon, cell)->seen = true;
			for (const int32_t offset :
			     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS9) {
				setFlagAt(level.mapped, cell + offset,
				          "DisarmingTrap::activate");
			}
			scenes::GameScene::updateFog(cell, 1);
			utils::GLog::w(messages::Messages::get(messageClass(), "disarm"));
			watabou::noosa::Sample::instance().play(Assets::Sounds::TELEPORT);
			watabou::noosa::particles::Emitter* const emitter =
				effects::CellEmitter::get(pos);
			if (emitter != nullptr) {
				emitter->burst(effects::Speck::factory(effects::Speck::LIGHT), 4);
			}
		}
	}
}

const char* DisarmingTrap::javaClassName() const {
	return kName;
}

bool DisarmingTrap::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trap::isInstanceOf(javaClassName);
}

const messages::MessageClass* DisarmingTrap::messageClass() const {
	static const messages::MessageClass kChain{kName, Trap::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.DisarmingTrap",
	DisarmingTrap);

}  // namespace

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
