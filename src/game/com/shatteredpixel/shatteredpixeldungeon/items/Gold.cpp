// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.Gold
// (SPN v4.0.3), implementation. Gold.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Gold";

}  // namespace

// Java (:41-44). image is an unported asset id (see Gold.h).
Gold::Gold() : Gold(1) {}

// Java (:50-52): this.quantity = value;
Gold::Gold(int32_t value) {
	stackable = true;
	quantity_ = value;
}

// Java (:54-57).
spd::ArrayList<spd::String> Gold::actions(actors::hero::Hero* hero) {
	(void)hero;
	return spd::ArrayList<spd::String>();
}

// Java (:59-77). LOUD STUB -- see Gold.h.
bool Gold::doPickUp(actors::hero::Hero* hero, int32_t pos) {
	(void)hero;
	(void)pos;
	unportedMethod("Gold::doPickUp",
	               "Catalog, Statistics.itemTypesDiscovered, Badges, "
	               "GameScene.pickUp, HeroSprite/FloatingText and Sample");
}

// Java (:79-82).
bool Gold::isUpgradable() {
	return false;
}

// Java (:84-87).
bool Gold::isIdentified() {
	return true;
}

// Java (:89-93).
Item& Gold::random() {
	quantity_ = com::watabou::utils::Random::IntRange(
		30 + Dungeon::depth * 10, 60 + Dungeon::depth * 20);
	return *this;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Gold::javaClassName() const {
	return kName;
}

const messages::MessageClass* Gold::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kGoldClass{kName, &kItemClass};
	return &kGoldClass;
}

const messages::MessageClass* Gold::messageClass() const {
	return staticMessageClass();
}

bool Gold::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredGold = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.Gold", Gold);

}  // namespace

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
