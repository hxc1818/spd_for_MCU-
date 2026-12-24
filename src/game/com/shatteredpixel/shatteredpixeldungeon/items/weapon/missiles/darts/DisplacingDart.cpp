// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.darts.DisplacingDart (SPN v4.0.3), implementation. DisplacingDart.h
// owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/DisplacingDart.h"

#include <cstring>

#include "compat/compat.h"
#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/TalismanOfForesight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace missiles {
namespace darts {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts."
	"DisplacingDart";
const char* const kCharAwarenessName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TalismanOfForesight$CharAwareness";

}  // namespace

// Java (:43-109).
DisplacingDart::DisplacingDart() {
	image_ = sprites::ItemSpriteSheet::DISPLACING_DART;
}

int DisplacingDart::proc(actors::Char* attacker, actors::Char* defender,
                         int damage) {
	if (attacker == nullptr || defender == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"DisplacingDart::proc: attacker/defender is null (Java NPE'd at "
			"DisplacingDart.java:47)");
	}

	// only display enemies when processing charge shot
	if (processingChargedShot &&
	    attacker->alignment == defender->alignment) {
		return TippedDart::proc(attacker, defender, damage);
	}

	// attempts to teleport the enemy to a position 8-10 cells away from the
	// hero, prioritizing the closest visible cell to the defender, or the
	// closest non-visible one if none are visible; grants vision on the
	// defender if the teleport lands out of sight
	if (!defender->properties().contains(
	        actors::Char::Property::IMMOVABLE)) {
		spd::ArrayList<int32_t> visiblePositions;
		spd::ArrayList<int32_t> nonVisiblePositions;

		if (Dungeon::level == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"DisplacingDart::proc: Dungeon.level is null (Java NPE'd "
				"at Dungeon.level.passable, DisplacingDart.java:59)");
		}

		using spd::game::com::watabou::utils::BArray;
		using spd::game::com::watabou::utils::PathFinder;

		PathFinder::buildDistanceMap(
			attacker->pos,
			BArray::or_(Dungeon::level->passable, Dungeon::level->avoid,
			            nullptr));

		for (int pos = 0; pos < Dungeon::level->length(); ++pos) {
			if (Dungeon::level->passable[pos] &&
			    PathFinder::distance[static_cast<size_t>(pos)] >= 8 &&
			    PathFinder::distance[static_cast<size_t>(pos)] <= 10 &&
			    (!actors::Char::hasProp(defender,
			                            actors::Char::Property::LARGE) ||
			     Dungeon::level->openSpace[pos]) &&
			    actors::Actor::findChar(pos) == nullptr) {
				if (Dungeon::level->heroFOV[pos]) {
					visiblePositions.add(pos);
				} else {
					nonVisiblePositions.add(pos);
				}
			}
		}

		int32_t chosenPos = -1;

		if (!visiblePositions.isEmpty()) {
			for (const int32_t pos : visiblePositions) {
				if (chosenPos == -1 ||
				    Dungeon::level->trueDistance(defender->pos,
				                                chosenPos) >
				        Dungeon::level->trueDistance(defender->pos, pos)) {
					chosenPos = pos;
				}
			}
		} else {
			for (const int32_t pos : nonVisiblePositions) {
				if (chosenPos == -1 ||
				    Dungeon::level->trueDistance(defender->pos,
				                                chosenPos) >
				        Dungeon::level->trueDistance(defender->pos, pos)) {
					chosenPos = pos;
				}
			}
		}

		if (chosenPos != -1) {
			scrolls::ScrollOfTeleportation::appear(*defender, chosenPos);
			Dungeon::level->occupyCell(*defender);
			if (defender == Dungeon::hero.get()) {
				Dungeon::observe();
				// Java: GameScene.updateFog(); -- rendering only, the
				// ported GameScene has updateMap but no fog layer.
			} else if (!Dungeon::level->heroFOV[chosenPos]) {
				// Java: Buff.append(attacker,
				//     TalismanOfForesight.CharAwareness.class, 5f)
				//     .charID = defender.id();
				const spd::Ref<actors::Char> attackerRef =
					attacker->weak_from_this().lock();
				if (!attackerRef) {
					spd::throwJavaException(
						"IllegalStateException",
						"DisplacingDart::proc: %s has no shared owner, so "
						"Buff::append cannot take it (Java's GC reference "
						"always existed)",
						attacker->javaClassName());
				}
				actors::buffs::Buff::append<
					items::artifacts::TalismanOfForesight::CharAwareness>(
					attackerRef, kCharAwarenessName)
					->charID = defender->id();
			}
		}
	}

	return TippedDart::proc(attacker, defender, damage);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* DisplacingDart::javaClassName() const {
	return kName;
}

const messages::MessageClass* DisplacingDart::staticMessageClass() {
	static const messages::MessageClass kDisplacingDartClass{
		kName, TippedDart::staticMessageClass()};
	return &kDisplacingDartClass;
}

const messages::MessageClass* DisplacingDart::messageClass() const {
	return staticMessageClass();
}

bool DisplacingDart::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       TippedDart::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts."
	"DisplacingDart",
	DisplacingDart);

}  // namespace

}  // namespace darts
}  // namespace missiles
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
