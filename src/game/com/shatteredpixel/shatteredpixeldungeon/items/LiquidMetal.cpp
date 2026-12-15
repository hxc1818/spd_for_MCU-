// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.
// LiquidMetal (SPN v4.0.3), implementation. LiquidMetal.h owns the port's
// scope and the stub policy.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/LiquidMetal.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.LiquidMetal";

}  // namespace

// Java's instance initialiser (:50-58). `image = ItemSpriteSheet.LIQUID_METAL`
// is an unported asset id (the Dagger policy).
LiquidMetal::LiquidMetal() {
	stackable = true;
	defaultAction_ = spd::String(AC_APPLY);
	bones = true;
}

// Java (:62-67).
spd::ArrayList<spd::String> LiquidMetal::actions(
	actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = Item::actions(hero);
	actions.add(spd::String(AC_APPLY));
	return actions;
}

// Java (:69-80).
void LiquidMetal::execute(actors::hero::Hero* hero,
                          const spd::String& action) {
	Item::execute(hero, action);

	if (action.equals(AC_APPLY)) {
		curUser = hero;
		// Java: GameScene.selectItem(itemSelector); -- the WndBag selector
		// (:115-189) and GameScene are unported.
		unportedMethod("LiquidMetal::execute(APPLY)",
		               "GameScene.selectItem and WndBag.ItemSelector");
	}
}

// Java (:82-98).
void LiquidMetal::onThrow(int32_t cell) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"LiquidMetal::onThrow: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.map, LiquidMetal.java:84)");
	}
	levels::Level& level = *Dungeon::level;
	if (cell < 0 || cell >= static_cast<int32_t>(level.map.size())) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"LiquidMetal::onThrow: cell %d is outside the level map (%d "
			"cells), LiquidMetal.java:84",
			cell, static_cast<int32_t>(level.map.size()));
	}

	if (level.map[static_cast<size_t>(cell)] == levels::Terrain::WELL ||
	    level.pit[cell]) {
		Item::onThrow(cell);
	} else {
		level.pressCell(cell);
		if (level.heroFOV[cell]) {
			// Java: GLog.i(Messages.get(Potion.class, "shatter"));
			//       Sample.INSTANCE.play(Assets.Sounds.SHATTER);
			//       Splash.at(cell, 0xBFBFBF, 5);
			// GLog, Sample and the particle splash are unported.
		}
	}
}

// Java (:100-103).
bool LiquidMetal::isUpgradable() {
	return false;
}

// Java (:105-108).
bool LiquidMetal::isIdentified() {
	return true;
}

// Java (:110-113).
int LiquidMetal::value() {
	return quantity();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* LiquidMetal::javaClassName() const {
	return kName;
}

const messages::MessageClass* LiquidMetal::staticMessageClass() {
	static const messages::MessageClass kLiquidMetalClass{
		kName, Item::staticMessageClass()};
	return &kLiquidMetalClass;
}

const messages::MessageClass* LiquidMetal::messageClass() const {
	return staticMessageClass();
}

bool LiquidMetal::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredLiquidMetal = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.LiquidMetal",
	LiquidMetal);

}  // namespace

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
