// SPD-MCU -- port of ...actors.mobs.FungalCore. See FungalCore.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/FungalCore.h"

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Blacksmith.h"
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
	// Java: Blacksmith.Quest.beatBoss(); (:54)
	npcs::Blacksmith::Quest::beatBoss();
}

// Java: Char.throwItems() (Char.java:211-226), called from Char::act()
// because this mob is IMMOVABLE. Delegates to the fully ported Char version.
void FungalCore::throwItems() {
	Char::throwItems();
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
