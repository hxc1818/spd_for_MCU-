// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.journal.
// Guidebook (SPN v4.0.3), implementation. Guidebook.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/journal/Guidebook.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace journal {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.journal.Guidebook";

}  // namespace

// Java's instance initialiser (:41-43): image = ItemSpriteSheet.MASTERY, an
// unported asset id (see the header).
Guidebook::Guidebook() {}

// Java (:45-68).
bool Guidebook::doPickUp(actors::hero::Hero* hero, int32_t pos) {
	(void)hero;
	(void)pos;
	// Java (:47-53) first marks seven pages found through Document; then
	// (:55-66) GameScene, GameLog/GLog, SPDSettings, KeyBindings, Sample and
	// hero.spendAndNext. journal.Document alone is enough to stop here.
	unportedMethod("Guidebook::doPickUp",
	               "journal.Document, GameScene, GameLog/GLog, SPDSettings, "
	               "KeyBindings and Sample");
}

// Java (:70-73).
bool Guidebook::isUpgradable() {
	return false;
}

// Java (:75-78).
bool Guidebook::isIdentified() {
	return true;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Guidebook::javaClassName() const {
	return kName;
}

const messages::MessageClass* Guidebook::staticMessageClass() {
	static const messages::MessageClass kGuidebookClass{
		kName, Item::staticMessageClass()};
	return &kGuidebookClass;
}

const messages::MessageClass* Guidebook::messageClass() const {
	return staticMessageClass();
}

bool Guidebook::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredGuidebook = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.journal.Guidebook",
	Guidebook);

}  // namespace

}  // namespace journal
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
