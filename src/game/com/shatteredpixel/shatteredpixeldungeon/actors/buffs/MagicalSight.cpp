// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// MagicalSight (SPN v4.0.3), implementation. MagicalSight.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/MagicalSight.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicalSight";

const char* const kBlindness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";

// Java's `this` for a Char is a GC reference; the port's ownership contract
// makes it a Ref (Burning.cpp's requireCharRef, same shape).
spd::Ref<Char> requireCharRef(Char& ch, const char* where) {
	spd::Ref<Char> ref = ch.weak_from_this().lock();
	if (!ref) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: unmanaged Char (%s); Buff::detach needs the shared "
			"reference Java's GC always had",
			where, ch.javaClassName());
	}
	return ref;
}

// Linker anchor: MagicalSight names Blindness only through a dotted string,
// so a static archive could drop Blindness.cpp and its registration. The
// never-invoked thunk keeps it; the volatile read in the constructor keeps
// the thunk.
spd::Ref<Blindness> (*volatile const kLinkBlindness)() = []() {
	return spd::makeRef<Blindness>();
};

}  // namespace

// Java's two instance initializers (:36-38 POSITIVE, :71-74 the Blindness
// immunity).
MagicalSight::MagicalSight() {
	type = buffType::POSITIVE;
	immunities_.add(spd::String(kBlindness));
	(void)kLinkBlindness;
}

// Java (:41-43).
int32_t MagicalSight::icon() {
	return ui::BuffIndicator::MIND_VISION;
}

// Java (:46-48): icon.hardlight(1f, 1.67f, 1f).
void MagicalSight::tintIcon(watabou::noosa::Image& icon) {
	icon.hardlight(1.0f, 1.67f, 1.0f);
}

// Java (:51-53).
float MagicalSight::iconFadePercent() {
	return spd::Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

// Java (:56-62): on a successful attach, Blindness is removed.
bool MagicalSight::attachTo(Char& target) {
	if (FlavourBuff::attachTo(target)) {
		Buff::detach(requireCharRef(target, "MagicalSight::attachTo"),
		             kBlindness);
		return true;
	}
	return false;
}

// Java (:65-69): super.detach(), Dungeon.observe(), GameScene.updateFog().
// The observe() call keeps Java's null-hero NPE (Dungeon.java:898); updateFog
// is rendering only and is skipped.
void MagicalSight::detach() {
	FlavourBuff::detach();
	if (Dungeon::heroChar() == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MagicalSight::detach: Dungeon.hero is null (Java NPE'd at "
			"hero.viewDistance, Dungeon.java:898)");
	}
	Dungeon::observe();
	scenes::GameScene::updateFog();
}

const char* MagicalSight::javaClassName() const {
	return kName;
}

bool MagicalSight::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* MagicalSight::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicalSight",
	MagicalSight);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
