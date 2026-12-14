// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// WandEmpower (SPN v4.0.3), implementation. WandEmpower.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/WandEmpower.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.WandEmpower";

// Java: private static final String BOOST = "boost"; LEFT = "left"; (:68-69).
const char* const BOOST = "boost";
const char* const LEFT = "left";

}  // namespace

// Java's instance initializer (:31-33).
WandEmpower::WandEmpower() {
	type = buffType::POSITIVE;
}

// Java (:63-66). `shots` never lowers `left`, exactly like Java's max.
void WandEmpower::set(int32_t dmg, int32_t shots) {
	dmgBoost = dmg;
	left = Math::max(left, shots);
}

// Java (:35-38).
int32_t WandEmpower::icon() {
	return ui::BuffIndicator::WAND;
}

// Java (:40-43): icon.hardlight(1, 1, 0). Image is unported.
void WandEmpower::tintIcon(watabou::noosa::Image& icon) {
	(void)icon;
	spd::throwJavaException(
		"UnsupportedOperationException",
		"WandEmpower::tintIcon: com.watabou.noosa.Image is not ported "
		"(Java: icon.hardlight(1, 1, 0), WandEmpower.java:42)");
}

// Java (:45-48).
float WandEmpower::iconFadePercent() {
	return Math::max(0.0f, (3.0f - static_cast<float>(left)) / 3.0f);
}

// Java (:50-53).
spd::String WandEmpower::iconTextDisplay() {
	return spd::String(std::to_string(left));
}

// Java (:55-58).
spd::String WandEmpower::desc() {
	return messages::Messages::get(messageClass(), "desc", dmgBoost, left);
}

// Java (:71-76): both keys unconditionally.
void WandEmpower::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putInt(BOOST, dmgBoost);
	bundle.putInt(LEFT, left);
}

// Java (:78-83).
void WandEmpower::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	dmgBoost = bundle.getInt(BOOST);
	left = bundle.getInt(LEFT);
}

const char* WandEmpower::javaClassName() const {
	return kName;
}

bool WandEmpower::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* WandEmpower::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.WandEmpower",
	WandEmpower);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
