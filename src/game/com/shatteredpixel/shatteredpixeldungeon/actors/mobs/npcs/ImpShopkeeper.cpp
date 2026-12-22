// SPD-MCU -- port of ...actors.mobs.npcs.ImpShopkeeper (SPN v4.0.3),
// implementation. ImpShopkeeper.h owns the scope and the seam notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/ImpShopkeeper.h"

#include <cstddef>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.ImpShopkeeper";
const char* const kAscensionChallenge =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"AscensionChallenge";

// The Messages class chain ImpShopkeeper.java walks: ImpShopkeeper ->
// Shopkeeper -> NPC -> Mob -> Char -> Actor -> java.lang.Object.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kActorClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kObjectClass};
const messages::MessageClass kCharClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Char", &kActorClass};
const messages::MessageClass kMobClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mob", &kCharClass};
const messages::MessageClass kNpcClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.NPC",
	&kMobClass};
const messages::MessageClass kShopkeeperClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Shopkeeper",
	&kNpcClass};
const messages::MessageClass kImpShopkeeperClass{kName, &kShopkeeperClass};

bool heroFovAt(levels::Level& level, int cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: heroFOV[%d], length %d",
			where, cell, static_cast<int>(level.heroFOV.size()));
	}
	return level.heroFOV[static_cast<size_t>(cell)] != 0;
}

}  // namespace

// Java's instance initializer (:31-33).
ImpShopkeeper::ImpShopkeeper() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.ImpSprite";
}

// Java: @Override protected boolean act() (:37-50).
bool ImpShopkeeper::act() {
	if (!seenBefore) {
		if (!Dungeon::level) {
			spd::throwJavaException(
				"NullPointerException",
				"ImpShopkeeper::act(): Dungeon.level is null");
		}
		if (heroFovAt(*Dungeon::level, pos, "ImpShopkeeper::act()")) {
			// Java dereferences Dungeon.hero in both yell branches.
			if (!Dungeon::hero) {
				spd::throwJavaException(
					"NullPointerException",
					"ImpShopkeeper::act(): Dungeon.hero is null "
					"(ImpShopkeeper.java:42)");
			}
			// Hero::name() is not ported; className() is Java's name()
			// whenever no disguise buff is active.
			const spd::String heroName = messages::Messages::titleCase(
				Dungeon::hero->className());
			if (Dungeon::hero->buff(kAscensionChallenge) == nullptr) {
				// Java: yell(Messages.get(this, "greetings", ...));
				yell(messages::Messages::get(&kImpShopkeeperClass,
				                             "greetings", heroName));
			} else {
				// Java: yell(Messages.get(this, "greetings_ascent", ...));
				yell(messages::Messages::get(&kImpShopkeeperClass,
				                             "greetings_ascent", heroName));
			}
			seenBefore = true;
		}
	}

	return Shopkeeper::act();
}

const char* ImpShopkeeper::javaClassName() const {
	return kName;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.ImpShopkeeper",
	ImpShopkeeper);

}  // namespace

}  // namespace npcs
}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
