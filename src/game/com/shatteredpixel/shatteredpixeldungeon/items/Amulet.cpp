// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.Amulet
// (SPN v4.0.3), implementation. Amulet.h owns the port's scope and the stub
// policy; the bodies cite the Java lines that could drift.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Amulet.h"

#include <cstring>
#include <memory>
#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/AmuletScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/noosa/Game.h"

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

// Java's SceneChangeCallback in showAmuletScene() (:103-120): once the scene
// is created, validate the victory/champion badges and persist the run and the
// global badge profile.
class AmuletSceneChangeCallback
    : public watabou::noosa::Game::SceneChangeCallback {
public:
	void beforeCreate() override {}
	void afterCreate() override {
		Badges::validateVictory();
		Badges::validateChampion(Challenges::activeChallenges());
		// Java catches IOException around both calls; the port's
		// Dungeon::saveAll()/Badges::saveGlobal() record their own failures
		// (Dungeon::saveLoadError and the Badges log).
		Dungeon::saveAll();
		Badges::saveGlobal();
	}
};

}  // namespace

// Java's anonymous Actor in doPickUp() (:80-92): one turn later, so the pickup
// can finish before the scene switches. The anonymous class references its
// enclosing Amulet in Java; the port keeps the instance alive with a Ref.
class Amulet::SceneDelayer
    : public actors::Actor,
      public std::enable_shared_from_this<SceneDelayer> {
public:
	explicit SceneDelayer(spd::Ref<Amulet> amulet)
	    : amulet_(std::move(amulet)) {
		actPriority_ = VFX_PRIO;
	}

	const char* javaClassName() const override {
		// Java's anonymous class binary name; never saved.
		return "com.shatteredpixel.shatteredpixeldungeon.items.Amulet$1";
	}

protected:
	bool act() override {
		actors::Actor::remove(shared_from_this());
		amulet_->showAmuletScene(true);
		return false;
	}

private:
	spd::Ref<Amulet> amulet_;
};

// Java's instance initializer (:44-48). `image = ItemSpriteSheet.AMULET` is an
// unported asset id (the Dagger policy).
Amulet::Amulet() {
	image_ = sprites::ItemSpriteSheet::AMULET;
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
			// Java: Actor.add( new Actor(){ { actPriority = VFX_PRIO; }
			//   protected boolean act(){ Actor.remove(this);
			//     showAmuletScene(true); return false; } } );
			// selfRef() is the managed `this`; picking up implies the item is
			// owned by a heap or inventory.
			actors::Actor::add(spd::makeRef<SceneDelayer>(
			    std::static_pointer_cast<Amulet>(selfRef())));
		}
		return true;
	} else {
		return false;
	}
}

// Java (:101-121).
void Amulet::showAmuletScene(bool showText) {
	// Java: AmuletScene.noText = !showText;
	scenes::AmuletScene::noText = !showText;
	// Java: Game.switchScene( AmuletScene.class, callback ).
	// The callback is consumed synchronously by the next Game::step(); a
	// function-local static gives it Java's lifetime without Game owning it.
	static AmuletSceneChangeCallback callback;
	watabou::noosa::Game::switchScene(scenes::AmuletScene::createScene,
	                                  &callback);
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
