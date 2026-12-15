// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.TengusMask
// (SPN v4.0.3), implementation. TengusMask.h owns the port's scope and the
// stub policy; the bodies cite the Java lines that could drift.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/TengusMask.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.TengusMask";

}  // namespace

// Java's instance initializer (:48-55). `image = ItemSpriteSheet.MASK` is an
// unported asset id (the Dagger policy).
TengusMask::TengusMask() {
	stackable = false;
	defaultAction_ = spd::String(AC_WEAR);
	unique = true;
}

// Java (:57-62).
spd::ArrayList<spd::String> TengusMask::actions(actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = Item::actions(hero);
	actions.add(spd::String(AC_WEAR));
	return actions;
}

// Java (:64-76). The window is UI; curUser is Java's own assignment.
void TengusMask::execute(actors::hero::Hero* hero, const spd::String& action) {
	Item::execute(hero, action);
	if (action.equals(AC_WEAR)) {
		curUser = hero;
		// Java: GameScene.show(new WndChooseSubclass(this, hero));
		// The window drives choose(); without it the action cannot proceed.
		unportedMethod("TengusMask::execute(WEAR)", "WndChooseSubclass");
	}
}

// Java (:78-82).
bool TengusMask::doPickUp(actors::hero::Hero* hero, int32_t pos) {
	// Java: Badges.validateMastery(); -- an achievement hook with no headless
	// state; Badges is unported, so it is skipped, not faked.
	return Item::doPickUp(hero, pos);
}

// Java (:84-87).
bool TengusMask::isUpgradable() {
	return false;
}

// Java (:89-92).
bool TengusMask::isIdentified() {
	return true;
}

// Java (:94-117).
void TengusMask::choose(actors::hero::HeroSubClass way) {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"TengusMask::choose: curUser is null (Java NPE'd at "
			"curUser.belongings, TengusMask.java:96)");
	}

	detach(&curUser->belongings.backpack);
	// Java: Catalog.countUse(getClass()); -- journal state, Catalog unported.

	curUser->spend(actors::Actor::TICK);
	curUser->busy();

	curUser->subClass = way;
	actors::hero::talent::initSubclassTalents(*curUser);

	if (way == actors::hero::HeroSubClass::ASSASSIN && curUser->invisible > 0) {
		// Java: Buff.affect(curUser, Preparation.class); -- Preparation is
		// unported; a gameplay buff is refused rather than silently skipped.
		unportedMethod("TengusMask::choose", "Preparation");
	}

	// Java: curUser.sprite.operate(curUser.pos);
	//       Sample.INSTANCE.play(Assets.Sounds.MASTERY);
	//       Emitter e = curUser.sprite.centerEmitter(); ...
	//       GLog.p(Messages.get(this, "used"));
	// Sprite, audio, particles and the message log are unported; the "used"
	// text stays reachable through Messages by the class chain.
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* TengusMask::javaClassName() const {
	return kName;
}

const messages::MessageClass* TengusMask::staticMessageClass() {
	static const messages::MessageClass kTengusMaskClass{
		kName, Item::staticMessageClass()};
	return &kTengusMaskClass;
}

const messages::MessageClass* TengusMask::messageClass() const {
	return staticMessageClass();
}

bool TengusMask::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredTengusMask = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.TengusMask", TengusMask);

}  // namespace

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
