// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// AdrenalineSurge (SPN v4.0.3), implementation. The header owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/AdrenalineSurge.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AdrenalineSurge";

// Java: private static final String BOOST = "boost"; INTERVAL = "interval";
// (:90-91).
const char* const BOOST = "boost";
const char* const INTERVAL = "interval";

}  // namespace

// Java: public static float DURATION = 200f; (:31).
float AdrenalineSurge::DURATION = 200.0f;

// Java's instance initializer (:33-35).
AdrenalineSurge::AdrenalineSurge() {
	type = buffType::POSITIVE;
}

// Java (:40-44). The parameter shadows the field in Java too; `this.` is
// what makes the assignment mean the field (C++ needs `this->`).
void AdrenalineSurge::reset(int32_t boost, float interval) {
	boost_ = boost;
	this->interval = interval;
	spend(interval - cooldown());
}

// Java (:46-48).
void AdrenalineSurge::delay(float value) {
	spend(value);
}

// Java (:50-52).
int32_t AdrenalineSurge::boost() {
	return boost_;
}

// Java (:54-63): one boost per act; the last one detaches instead of
// spending.
bool AdrenalineSurge::act() {
	boost_--;
	if (boost_ > 0) {
		spend(interval);
	} else {
		detach();
	}
	return true;
}

// Java (:65-68).
int32_t AdrenalineSurge::icon() {
	return ui::BuffIndicator::UPGRADE;
}

// Java (:70-73): icon.hardlight(1f, 0.5f, 0). Image is unported.
void AdrenalineSurge::tintIcon(watabou::noosa::Image& icon) {
	(void)icon;
	spd::throwJavaException(
		"UnsupportedOperationException",
		"AdrenalineSurge::tintIcon: com.watabou.noosa.Image is not ported "
		"(Java: icon.hardlight(1f, 0.5f, 0), AdrenalineSurge.java:72)");
}

// Java (:75-78).
float AdrenalineSurge::iconFadePercent() {
	return Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

// Java (:80-83).
spd::String AdrenalineSurge::iconTextDisplay() {
	return spd::String(std::to_string(Math::toInt(visualcooldown())));
}

// Java (:85-88).
spd::String AdrenalineSurge::desc() {
	return messages::Messages::get(messageClass(), "desc", boost_,
	                               dispTurns(visualcooldown()));
}

// Java (:93-98).
void AdrenalineSurge::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putInt(BOOST, boost_);
	bundle.putFloat(INTERVAL, interval);
}

// Java (:100-105).
void AdrenalineSurge::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	boost_ = bundle.getInt(BOOST);
	interval = bundle.getFloat(INTERVAL);
}

const char* AdrenalineSurge::javaClassName() const {
	return kName;
}

bool AdrenalineSurge::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* AdrenalineSurge::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AdrenalineSurge",
	AdrenalineSurge);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
