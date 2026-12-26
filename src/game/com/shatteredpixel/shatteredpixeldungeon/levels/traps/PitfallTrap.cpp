// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.traps.PitfallTrap
// (SPN v4.0.3), implementation. PitfallTrap.h owns the scope and the guard
// notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/PitfallTrap.h"

#include <cstdint>
#include <cstring>
#include <memory>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/Chasm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.PitfallTrap";
const char* const kDelayedPitName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.PitfallTrap$"
	"DelayedPit";

// Java's save keys (:150-154), verbatim.
const char* const POSITIONS = "positions";
const char* const DEPTH = "depth";
const char* const BRANCH = "branch";
const char* const IGNORE_ALLIES = "ignore_allies";

// Static-archive linkage: DelayedPit is referenced through the
// Buff::append template and its dotted name only.
spd::Ref<PitfallTrap::DelayedPit> (*volatile const kLinkDelayedPit)() = []() {
	return spd::makeRef<PitfallTrap::DelayedPit>();
};

}  // namespace

// Java's instance initializer (:45-48).
PitfallTrap::PitfallTrap() {
	color = RED;
	shape = DIAMOND;
}

// Java: @Override public void activate() (:50-77)
void PitfallTrap::activate() {
	// Java: if (Dungeon.bossLevel() || Dungeon.depth > 25 ||
	//           Dungeon.branch != 0) { GLog.w(...no_pit...); return; }
	if (Dungeon::bossLevel() || Dungeon::depth > 25 || Dungeon::branch != 0) {
		static const messages::MessageClass kPitfallMsg{
			"com.shatteredpixel.shatteredpixeldungeon.levels.traps."
			"PitfallTrap",
			nullptr};
		utils::GLog::w(messages::Messages::get(&kPitfallMsg, "no_pit"));
		return;
	}

	(void)kLinkDelayedPit;

	// Java: DelayedPit p = Buff.append(Dungeon.hero, DelayedPit.class, 1);
	//       p.depth = Dungeon.depth; p.branch = Dungeon.branch; (:58-60)
	const spd::Ref<PitfallTrap::DelayedPit> p =
		actors::buffs::Buff::append<PitfallTrap::DelayedPit>(
			Dungeon::hero, kDelayedPitName, 1.0f);
	p->depth = Dungeon::depth;
	p->branch = Dungeon::branch;

	Level* const level = Dungeon::level.get();
	if (level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"PitfallTrap::activate: Dungeon.level is null (Java NPEs at "
			"Dungeon.level.solid, PitfallTrap.java:64)");
	}

	// Java: ArrayList<Integer> positions = new ArrayList<>();
	//       for (int i : PathFinder.NEIGHBOURS9)
	//           if (!Dungeon.level.solid[pos+i] ||
	//               Dungeon.level.passable[pos+i]) {
	//               CellEmitter.floor(pos+i).burst(PitfallParticle.FACTORY4, 8);
	//               positions.add(pos+i); } (:62-69)
	spd::ArrayList<int32_t> positions;
	for (const int32_t offset :
	     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS9) {
		const int cell = pos + offset;
		if (!level->solid[static_cast<size_t>(cell)] ||
		    level->passable[static_cast<size_t>(cell)]) {
			// CellEmitter/PitfallParticle are visual-only and unported:
			// documented no-op.
			positions.add(cell);
		}
	}
	p->setPositions(positions);

	// Java: if (pos == Dungeon.hero.pos) GLog.n(...triggered_hero...);
	//       else if (Dungeon.level.heroFOV[pos]) GLog.n(...triggered...);
	// (:71-75) -- GLog is unported, both are UI-only no-ops. Reading
	// heroFOV keeps the state access; a null hero is Java's NPE.
	actors::hero::Hero* const hero = Dungeon::hero.get();
	if (hero != nullptr) {
		static const messages::MessageClass kPitfallMsg{
			"com.shatteredpixel.shatteredpixeldungeon.levels.traps."
			"PitfallTrap",
			nullptr};
		if (pos == hero->pos) {
			utils::GLog::n(
				messages::Messages::get(&kPitfallMsg, "triggered_hero"));
		} else if (pos >= 0 &&
		           static_cast<size_t>(pos) < level->heroFOV.size() &&
		           level->heroFOV[static_cast<size_t>(pos)]) {
			utils::GLog::n(messages::Messages::get(&kPitfallMsg, "triggered"));
		}
	}
}

PitfallTrap::DelayedPit::DelayedPit() {
	// Java's instance initializer: revivePersists = true; (:81-83)
	revivePersists = true;
}

// Java: @Override public boolean act() (:91-141)
bool PitfallTrap::DelayedPit::act() {
	bool herofell = false;

	Level* const level = Dungeon::level.get();
	if (level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"PitfallTrap$DelayedPit::act: Dungeon.level is null (Java NPEs at "
			"Dungeon.level.insideMap, PitfallTrap.java:98)");
	}

	// Java: if (depth == Dungeon.depth && branch == Dungeon.branch &&
	//           positions != null) (:95) -- positions is never null here
	// (Java initialises it to int[0] and restore always assigns a vector).
	if (depth == Dungeon::depth && branch == Dungeon::branch) {
		for (const int cell : positions) {
			// Java: if (!Dungeon.level.insideMap(cell) ||
			//           (Dungeon.level.solid[cell] &&
			//            !Dungeon.level.passable[cell])) continue; (:98-101)
			if (!level->insideMap(cell) ||
			    (level->solid[static_cast<size_t>(cell)] &&
			     !level->passable[static_cast<size_t>(cell)])) {
				continue;
			}

			// Java: CellEmitter.floor(cell).burst(PitfallParticle.FACTORY8, 12);
			// -- visual-only, documented no-op.

			// Java: Char ch = Actor.findChar(cell); (:105)
			actors::Char* const ch = actors::Actor::findChar(cell);
			// Java: don't trigger on flying chars, or immovable neutral chars,
			//       or allies when ignoreAllies (:106-109)
			if (ch != nullptr && !ch->flying &&
			    !(ch->alignment == actors::Char::Alignment::NEUTRAL &&
			      actors::Char::hasProp(ch, actors::Char::Property::IMMOVABLE)) &&
			    !(ch->alignment == actors::Char::Alignment::ALLY &&
			      ignoreAllies)) {
				if (ch == Dungeon::hero.get()) {
					// Java: if (ch == Dungeon.hero) herofell = true; (:110-111)
					herofell = true;
				} else {
					// Java: else Chasm.mobFall((Mob) ch); (:113)
					// The scheduler owns every Char as a Ref; recover it by
					// the id findChar() matched, then apply Java's blind
					// (Mob) cast -- every non-hero Char in SPD is a Mob.
					const spd::Ref<actors::Actor> actor =
						actors::Actor::findById(ch->id());
					if (!actor) {
						spd::throwJavaException(
							"NullPointerException",
							"PitfallTrap$DelayedPit::act: Actor.findChar(%d) "
							"returned a Char with no scheduler entry (Java's "
							"(Mob) cast assumed one)",
							cell);
					}
					features::Chasm::mobFall(
						std::static_pointer_cast<actors::mobs::Mob>(actor));
				}
			}

			// Java: Heap heap = Dungeon.level.heaps.get(cell); (:117)
			const spd::Ref<items::Heap> heap = level->heaps.get(cell);
			// Java: if (heap != null && !ignoreAllies &&
			//           heap.type != FOR_SALE && != LOCKED_CHEST &&
			//           != CRYSTAL_CHEST) (:118-121)
			if (heap != nullptr && !ignoreAllies &&
			    heap->type != items::Heap::Type::FOR_SALE &&
			    heap->type != items::Heap::Type::LOCKED_CHEST &&
			    heap->type != items::Heap::Type::CRYSTAL_CHEST) {
				// Java: for (Item item : heap.items)
				//           Dungeon.dropToChasm(item);
				//       heap.sprite.kill(); GameScene.discard(heap);
				//       heap.sprite.drop();
				//       Dungeon.level.heaps.remove(cell); (:122-128)
				for (const spd::Ref<items::Item>& item : heap->items) {
					Dungeon::dropToChasm(item);
				}
				if (heap->sprite != nullptr) {
					// Java: heap.sprite.kill(); GameScene.discard(heap);
					//       heap.sprite.drop(); (:125-127)
					heap->sprite->kill();
					scenes::GameScene::discard(heap);
					heap->sprite->drop();
				}
				// With no sprite, kill()/drop()/discard() are visual-only:
				// documented no-ops. The heap removal is real state.
				level->heaps.remove(cell);
			}
		}
	}

	// Java: process hero falling last (:134-137)
	if (herofell) {
		if (!Dungeon::hero) {
			spd::throwJavaException(
				"NullPointerException",
				"PitfallTrap$DelayedPit::act: Dungeon.hero is null (Java "
				"NPEs at Dungeon.hero.pos, PitfallTrap.java:136)");
		}
		features::Chasm::heroFall(Dungeon::hero->pos);
	}

	// Java: detach(); return !herofell; (:139-140)
	detach();
	return !herofell;
}

// Java: public void setPositions(ArrayList<Integer> positions) (:143-148)
void PitfallTrap::DelayedPit::setPositions(spd::ArrayList<int32_t> positions) {
	this->positions.resize(static_cast<size_t>(positions.size()));
	for (int i = 0; i < static_cast<int>(this->positions.size()); ++i) {
		this->positions[static_cast<size_t>(i)] = positions.get(i);
	}
}

// Java: @Override public void storeInBundle(Bundle bundle) (:156-163)
void PitfallTrap::DelayedPit::storeInBundle(spd::Bundle& bundle) const {
	actors::buffs::FlavourBuff::storeInBundle(bundle);
	bundle.putIntArray(POSITIONS, positions);
	bundle.putInt(DEPTH, depth);
	bundle.putInt(BRANCH, branch);
	bundle.putBool(IGNORE_ALLIES, ignoreAllies);
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:166-172)
void PitfallTrap::DelayedPit::restoreFromBundle(spd::Bundle& bundle) {
	actors::buffs::FlavourBuff::restoreFromBundle(bundle);
	positions = bundle.getIntArray(POSITIONS);
	depth = bundle.getInt(DEPTH);
	branch = bundle.getInt(BRANCH);
	ignoreAllies = bundle.getBoolean(IGNORE_ALLIES);
}

const char* PitfallTrap::javaClassName() const {
	return kName;
}

bool PitfallTrap::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trap::isInstanceOf(javaClassName);
}

const messages::MessageClass* PitfallTrap::messageClass() const {
	static const messages::MessageClass kChain{kName, Trap::messageClass()};
	return &kChain;
}

const char* PitfallTrap::DelayedPit::javaClassName() const {
	return kDelayedPitName;
}

bool PitfallTrap::DelayedPit::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kDelayedPitName) == 0 ||
	       actors::buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* PitfallTrap::DelayedPit::messageClass() const {
	static const messages::MessageClass kChain{
		kDelayedPitName, actors::buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stubs for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.PitfallTrap",
	PitfallTrap);
const bool kDelayedPitRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.PitfallTrap$"
	"DelayedPit",
	PitfallTrap::DelayedPit);

}  // namespace

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
