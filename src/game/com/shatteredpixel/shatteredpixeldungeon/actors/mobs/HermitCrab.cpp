// SPD-MCU -- port of ...actors.mobs.HermitCrab. See HermitCrab.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/HermitCrab.h"

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.HermitCrab";

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.HermitCrab",
	HermitCrab);

[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

levels::Level& levelOrThrow(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

}  // namespace

// Java's instance initializer (:30-38).
HermitCrab::HermitCrab() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.HermitCrabSprite";

	HP = HT = 25;    // +67% HP
	baseSpeed = 1.0f;  // -50% speed

	// 3x more likely to drop meat, and drops a guaranteed armor
	lootChance_ = 0.5f;
}

const char* HermitCrab::javaClassName() const {
	return kName;
}

// Java: @Override public void rollToDropLoot() (:40-47)
void HermitCrab::rollToDropLoot() {
	Mob::rollToDropLoot();

	if (!Dungeon::hero) {
		spd::throwJavaException(
			"NullPointerException",
			"HermitCrab::rollToDropLoot(): Dungeon.hero is null (Java "
			"NPEs at Dungeon.hero.lvl, HermitCrab.java:44)");
	}
	if (Dungeon::hero->lvl <= maxLvl + 2) {
		levels::Level& level = levelOrThrow("HermitCrab::rollToDropLoot()");
		// Java draws the armor BEFORE dropping it; the draw order matters to
		// the shared RNG stream, so it is kept even though Level::drop refuses.
		const spd::Ref<items::Item> armor = items::Generator::randomArmor();
		const spd::Ref<items::Heap> heap = level.drop(armor, pos);
		if (heap == nullptr) {
			// Java would NPE at heap.sprite; Level::drop is a loud stub, so
			// this guard only matters once a real drop exists.
			spd::throwJavaException(
				"NullPointerException",
				"HermitCrab::rollToDropLoot(): Level::drop returned null "
				"(HermitCrab.java:45)");
		}
		if (heap->sprite != nullptr) {
			unportedMethod("HermitCrab::rollToDropLoot()",
			               "Heap.sprite.drop (HermitCrab.java:45)");
		}
	}
}

// Java: @Override public int drRoll() (:49-52) -- super.drRoll() + 2.
int32_t HermitCrab::drRoll() {
	return Crab::drRoll() + 2;
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
