// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// MindVision (SPN v4.0.3), implementation. MindVision.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/MindVision.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MindVision";

}  // namespace

// Java's instance initializer (:34-36).
MindVision::MindVision() {
	type = buffType::POSITIVE;
}

// Java (:39-41).
int32_t MindVision::icon() {
	return ui::BuffIndicator::MIND_VISION;
}

// Java (:44-46).
float MindVision::iconFadePercent() {
	return spd::Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

// Java (:49-53): super.detach(), Dungeon.observe(), GameScene.updateFog().
// observe() starts by reading Dungeon.hero (Dungeon.java:898), so a null hero
// is Java's NPE; with a hero, the ported observe() is a loud stub. updateFog
// is rendering only and is skipped (the WarpingTrap rule).
void MindVision::detach() {
	FlavourBuff::detach();
	if (Dungeon::heroChar() == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MindVision::detach: Dungeon.hero is null (Java NPE'd at "
			"hero.viewDistance, Dungeon.java:898)");
	}
	Dungeon::observe();
	scenes::GameScene::updateFog();
}

const char* MindVision::javaClassName() const {
	return kName;
}

bool MindVision::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* MindVision::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MindVision",
	MindVision);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
