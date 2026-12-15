// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.Amulet
// (SPN v4.0.3), implementation. Amulet.h owns the port's scope and the stub
// policy; the bodies cite the Java lines that could drift.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Amulet.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Amulet";
const char* const kAscensionChallenge =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"AscensionChallenge";

}  // namespace

// Java's instance initializer (:44-48). `image = ItemSpriteSheet.AMULET` is an
// unported asset id (the Dagger policy).
Amulet::Amulet() {
	unique = true;
}

// Java (:50-59).
spd::ArrayList<spd::String> Amulet::actions(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Amulet::actions: hero is null (Java NPE'd at hero.buff, "
			"Amulet.java:53)");
	}
	spd::ArrayList<spd::String> actions = Item::actions(hero);
	// AscensionChallenge is unported; the exact-class lookup can never match
	// in this build, which is Java's behaviour with no such buff attached.
	if (hero->buff(kAscensionChallenge) != nullptr) {
		actions.clear();
	} else {
		actions.add(spd::String(AC_END));
	}
	return actions;
}

// Java (:61-69).
void Amulet::execute(actors::hero::Hero* hero, const spd::String& action) {
	Item::execute(hero, action);
	if (action.equals(AC_END)) {
		showAmuletScene(false);
	}
}

// Java (:71-99).
bool Amulet::doPickUp(actors::hero::Hero* hero, int32_t pos) {
	if (Item::doPickUp(hero, pos)) {
		if (!Statistics::amuletObtained) {
			Statistics::amuletObtained = true;
			if (hero != nullptr) {
				hero->spend(-hero->cooldown());
			}
			// Java: Actor.add(new Actor() { ... showAmuletScene(true) ... });
			// The delayed actor exists to let the pickup finish before the
			// scene changes; the scene is unported, so it refuses.
			unportedMethod("Amulet::doPickUp", "AmuletScene");
		}
		return true;
	} else {
		return false;
	}
}

// Java (:101-121).
void Amulet::showAmuletScene(bool showText) {
	// Java: AmuletScene.noText = !showText;
	//       Game.switchScene(AmuletScene.class, callback);
	// The callback validates victory/champion badges and saves the game; the
	// scene and the badge/global-save layers are unported.
	(void)showText;
	unportedMethod("Amulet::showAmuletScene",
	               "AmuletScene, Game::switchScene, Badges and "
	               "Dungeon::saveAll");
}

// Java (:123-126).
bool Amulet::isIdentified() {
	return true;
}

// Java (:128-131).
bool Amulet::isUpgradable() {
	return false;
}

// Java (:133-144).
spd::String Amulet::desc() {
	spd::String desc = Item::desc();
	if (Dungeon::hero == nullptr ||
	    Dungeon::hero->buff(kAscensionChallenge) == nullptr) {
		desc = desc + "\n\n" +
		       messages::Messages::get(messageClass(), "desc_origins");
	} else {
		desc = desc + "\n\n" +
		       messages::Messages::get(messageClass(), "desc_ascent");
	}
	return desc;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Amulet::javaClassName() const {
	return kName;
}

const messages::MessageClass* Amulet::staticMessageClass() {
	static const messages::MessageClass kAmuletClass{
		kName, Item::staticMessageClass()};
	return &kAmuletClass;
}

const messages::MessageClass* Amulet::messageClass() const {
	return staticMessageClass();
}

bool Amulet::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredAmulet = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.Amulet", Amulet);

}  // namespace

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
