// SPD-MCU -- port of ...items.stones.StoneOfShock. See StoneOfShock.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfShock.h"

#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Paralysis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/EnergyParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace stones {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfShock";

const char* const kParalysisName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis";
const char* const kWandCharger =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand$Charger";

// Static-archive linkage: Paralysis is named here only as a string, so
// without this never-called thunk Paralysis.cpp.obj (and its
// SPD_REGISTER_CLASS) could be dropped. The volatile read in activate() stops
// the optimiser from discarding it.
spd::Ref<actors::buffs::Paralysis> (*volatile const kLinkParalysis)() = []() {
	return spd::makeRef<actors::buffs::Paralysis>();
};

// Dungeon.level for Java's direct dereference (a null level is its NPE).
levels::Level& levelOrThrow(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Buff::prolong takes a Ref<Char> because Char is Ref-owned; a char without a
// shared owner cannot yield one (shared_from_this would terminate), so refuse
// first -- the Acidic/FlockTrap convention.
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"StoneOfShock::activate: %s has no shared owner, so "
			"Buff::prolong cannot take a Ref<Char> (StoneOfShock.java:61)",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

StoneOfShock::StoneOfShock() {
	image_ = sprites::ItemSpriteSheet::STONE_SHOCK;
}

// Java (:48-77).
void StoneOfShock::activate(int32_t cell) {
	using spd::game::com::watabou::utils::BArray;
	using spd::game::com::watabou::utils::PathFinder;

	// Java: Sample.INSTANCE.play(Assets.Sounds.LIGHTNING) (:50).
	watabou::noosa::Sample::instance().play(Assets::Sounds::LIGHTNING);
	// Java: ArrayList<Lightning.Arc> arcs = new ArrayList<>() (:52) -- VFX.

	int hits = 0;

	levels::Level& level = levelOrThrow("StoneOfShock::activate");

	// Java: PathFinder.buildDistanceMap(cell, BArray.not(Dungeon.level.solid,
	//         null), 2); (:55)
	PathFinder::buildDistanceMap(cell, BArray::not_(level.solid), 2);

	// Java: for (int i = 0; i < PathFinder.distance.length; i++)
	//         if (PathFinder.distance[i] < Integer.MAX_VALUE) { ... } (:56-65)
	for (int i = 0; i < static_cast<int>(PathFinder::distance.size()); i++) {
		if (PathFinder::distance[static_cast<size_t>(i)] >= INT32_MAX) {
			continue;
		}
		actors::Char* const n = actors::Actor::findChar(i);
		if (n != nullptr) {
			// Java: arcs.add(new Lightning.Arc(cell, n.sprite.center()));
			// (:60) -- sprite VFX.
			// Linker anchor, not a call: see kLinkParalysis.
			(void)kLinkParalysis;
			actors::buffs::Buff::prolong<actors::buffs::Paralysis>(
				refOf(*n), kParalysisName, 1.0f);
			hits++;
		}
	}

	// Java: CellEmitter.center(cell).burst(SparkParticle.FACTORY, 3)
	// (:67) -- particle VFX.

	if (hits > 0) {
		// Java: curUser.sprite.parent.addToFront(new Lightning(arcs, null));
		// -- the Lightning arc layer is VFX (unported). Java dereferences
		// curUser first, so a null curUser is its NPE.
		if (curUser == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"StoneOfShock::activate: curUser is null (Java NPE'd at "
				"curUser.sprite, StoneOfShock.java:70)");
		}
		// Java: curUser.sprite.centerEmitter().burst(EnergyParticle.FACTORY,
		//       10);
		if (curUser->sprite != nullptr) {
			watabou::noosa::particles::Emitter* const emitter =
				curUser->sprite->centerEmitter();
			if (emitter != nullptr) {
				emitter->burst(
					effects::particles::EnergyParticle::FACTORY, 10);
			}
		}
		// Java: Sample.INSTANCE.play(Assets.Sounds.LIGHTNING);
		watabou::noosa::Sample::instance().play(Assets::Sounds::LIGHTNING);
		// Java: curUser.belongings.charge(1f + hits); -- Belongings' Java body
		// only calls gainCharge() on every attached Wand.Charger.
		for (const spd::Ref<actors::buffs::Buff>& buff :
		     curUser->buffs(kWandCharger)) {
			static_cast<wands::Wand::Charger&>(*buff)
				.gainCharge(1.0f + static_cast<float>(hits));
		}
	}
}

// -fno-rtti / Messages seams.

const char* StoneOfShock::javaClassName() const {
	return kName;
}

const messages::MessageClass* StoneOfShock::staticMessageClass() {
	static const messages::MessageClass kStoneOfShockClass{
		kName, Runestone::staticMessageClass()};
	return &kStoneOfShockClass;
}

const messages::MessageClass* StoneOfShock::messageClass() const {
	return staticMessageClass();
}

bool StoneOfShock::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Runestone::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredStoneOfShock = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfShock",
	StoneOfShock);

}  // namespace

}  // namespace stones
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
