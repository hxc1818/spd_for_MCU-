// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// RevealedArea (SPN v4.0.3), implementation. RevealedArea.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/RevealedArea.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.RevealedArea";

// Java's private save keys (:71-73), declaration order.
const char* const BRANCH = "branch";
const char* const DEPTH = "depth";
const char* const POS = "pos";

}  // namespace

// Java's instance initializer (:38-40).
RevealedArea::RevealedArea() {
	type = buffType::POSITIVE;
}

// Java (:44-48): GameScene.updateFog(pos, 2) then super.detach(). SEAM: the
// scene fog layer is unported, so the visual refresh is skipped; the detach
// itself is real.
void RevealedArea::detach() {
	scenes::GameScene::updateFog(pos, 2);
	FlavourBuff::detach();
}

// Java (:50-53).
int32_t RevealedArea::icon() {
	return ui::BuffIndicator::MIND_VISION;
}

// Java (:55-58): icon.hardlight(0, 1, 1).
void RevealedArea::tintIcon(watabou::noosa::Image& icon) {
	icon.hardlight(0.0f, 1.0f, 1.0f);
}

// Java (:60-64): the Seer Shot talent scales the maximum duration; the
// division is Java float arithmetic (0 max gives NaN/Inf exactly like Java).
float RevealedArea::iconFadePercent() {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"RevealedArea::iconFadePercent: Dungeon.hero is null (Java NPE'd "
			"at hero.pointsInTalent, RevealedArea.java:61)");
	}
	const float max =
		5.0f * static_cast<float>(
		           Dungeon::hero->pointsInTalent(hero::Talent::SEER_SHOT));
	return spd::Math::max(0.0f, (max - visualcooldown()) / max);
}

// Java (:66-69).
spd::String RevealedArea::desc() {
	return messages::Messages::get(messageClass(), "desc",
	                               spd::Math::toInt(visualcooldown()));
}

// Java (:71-86).
void RevealedArea::storeInBundle(spd::Bundle& bundle) const {
	FlavourBuff::storeInBundle(bundle);
	bundle.putInt(DEPTH, depth);
	bundle.putInt(BRANCH, branch);
	bundle.putInt(POS, pos);
}

void RevealedArea::restoreFromBundle(spd::Bundle& bundle) {
	FlavourBuff::restoreFromBundle(bundle);
	depth = bundle.getInt(DEPTH);
	branch = bundle.getInt(BRANCH);
	pos = bundle.getInt(POS);
}

const char* RevealedArea::javaClassName() const {
	return kName;
}

bool RevealedArea::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* RevealedArea::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.RevealedArea",
	RevealedArea);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
