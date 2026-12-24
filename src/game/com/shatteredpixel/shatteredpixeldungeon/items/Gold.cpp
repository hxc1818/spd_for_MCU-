// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.Gold
// (SPN v4.0.3), implementation. Gold.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"

#include <cstring>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/noosa/audio/Sample.h"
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
Gold::Gold() : Gold(1) {
	image_ = sprites::ItemSpriteSheet::GOLD;
}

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

// Java (:59-77).
bool Gold::doPickUp(actors::hero::Hero* hero, int32_t pos) {
	const spd::Class* const cls = spd::findClass(javaClassName());
	if (cls == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"Gold::doPickUp: %s is not registered", javaClassName());
	}
	// Java: Catalog.setSeen(getClass());
	//       Statistics.itemTypesDiscovered.add(getClass());
	journal::Catalog::setSeen(cls);
	Statistics::itemTypesDiscovered.add(cls);

	Dungeon::gold += quantity();
	Statistics::goldCollected += quantity();
	Badges::validateGoldCollected();

	scenes::GameScene::pickUp(selfRef(), pos);

	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Gold::doPickUp: hero is null (Java NPE'd at hero.sprite, "
			"Gold.java:70)");
	}
	if (hero->sprite != nullptr) {
		hero->sprite->showStatusWithIcon(
			actors::sprites::CharSprite::NEUTRAL,
			spd::String(std::to_string(quantity()).c_str()),
			effects::FloatingText::GOLD);
	}
	hero->spendAndNext(pickupDelay());

	// Java: Sample.INSTANCE.play(Assets.Sounds.GOLD, 1, 1,
	//                            Random.Float(0.9f, 1.1f));
	// The pitch draw stays in the RNG order even though audio is optional.
	const float pitch = com::watabou::utils::Random::Float(0.9f, 1.1f);
	watabou::noosa::Sample::instance().play(Assets::Sounds::GOLD, 1.0f, pitch);

	updateQuickslot();
	return true;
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
