// SPD-MCU -- port of ...actors.mobs.npcs.ImpShopkeeper (SPN v4.0.3),
// implementation. ImpShopkeeper.h owns the scope and the seam notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/ImpShopkeeper.h"

#include <cstddef>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"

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

[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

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
			// Java: if (Dungeon.hero.buff(AscensionChallenge.class) == null)
			//           yell(Messages.get(this, "greetings",
			//                Messages.titleCase(Dungeon.hero.name())));
			//       else yell(... "greetings_ascent" ...);
			// Both branches end in yell(), which refuses (GLog unported) and
			// whose text needs Hero::name() (unported). With no hero the gate
			// has no subject, the headless policy NPC::act documents.
			if (Dungeon::heroChar() != nullptr) {
				unportedMethod("ImpShopkeeper::act()",
				               "GLog (yell) and Hero::name() "
				               "(ImpShopkeeper.java:42-44)");
			}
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
