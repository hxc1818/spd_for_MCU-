// SPD-MCU -- port of ...actors.mobs.FungalCore. See FungalCore.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/FungalCore.h"

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.FungalCore";

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.FungalCore",
	FungalCore);

}  // namespace

// Java's instance initializer (:29-39).
FungalCore::FungalCore() {
	HP = HT = 300;
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.FungalCoreSprite";

	EXP = 20;

	state = PASSIVE;

	properties_.add(Char::Property::IMMOVABLE);
	properties_.add(Char::Property::BOSS);
}

const char* FungalCore::javaClassName() const {
	return kName;
}

// Java: @Override public boolean reset() (:41-44) -- return true.
bool FungalCore::reset() {
	return true;
}

// Java: @Override public float spawningWeight() (:46-49) -- return 0.
float FungalCore::spawningWeight() {
	return 0.0f;
}

// Java: @Override public void die(Object cause) (:51-55)
void FungalCore::die() {
	Mob::die();
	// SEAM: Java: Blacksmith.Quest.beatBoss(); (:54). Blacksmith lives in the
	// unported NPC package (another Wave 32A worker owns actors/mobs/npcs).
	spd::throwJavaException(
		"UnsupportedOperationException",
		"FungalCore::die() is not implemented yet: it needs "
		"Blacksmith.Quest.beatBoss (FungalCore.java:54), and Blacksmith is "
		"not ported");
}

// Java: Char.throwItems() (Char.java:211-226), called from Char::act()
// because this mob is IMMOVABLE. The representable state is "no heap on the
// cell" (Java does nothing) and it is passed through; a HEAP-typed heap
// refuses at the unported drop. Same seam as RotHeart::throwItems().
void FungalCore::throwItems() {
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"FungalCore::throwItems(): Dungeon.level is null (Java NPEs at "
			"Dungeon.level.heaps, Char.java:212)");
	}
	const spd::Ref<items::Heap>* const found =
		Dungeon::level->heaps.find(pos);
	if (found == nullptr || *found == nullptr) {
		return;  // Java: heap == null
	}
	if ((*found)->type != items::Heap::Type::HEAP) {
		return;  // Java: heap.type == Heap.Type.HEAP is false
	}
	spd::throwJavaException(
		"UnsupportedOperationException",
		"FungalCore::throwItems() is not implemented yet: it needs "
		"Dungeon.level.drop and Heap.sprite.drop (Char.java:219-224); "
		"Tengu's BombItem/ShockerItem exclusions are unported too");
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
