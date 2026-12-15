// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// ArtifactRecharge (SPN v4.0.3), implementation. ArtifactRecharge.h owns the
// scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ArtifactRecharge.h"

#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/Artifact.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ArtifactRecharge";
const char* const kHero =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";
const char* const kArtifactBuff =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"Artifact$ArtifactBuff";
const char* const kHornRecharge =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"HornOfPlenty$hornRecharge";

const char* const LEFT = "left";
const char* const IGNORE_HORN = "ignore_horn";

// ArtifactBuff is named here only through dotted strings, so a static library
// could drop Artifact.cpp (and ArtifactBuff's registration). This
// never-called thunk supplies the missing reference -- Frost.cpp's
// kLinkChill pattern -- and act() reads it back.
spd::Ref<items::artifacts::Artifact::ArtifactBuff> (*volatile const
	kLinkArtifactBuff)() = []() {
	return spd::makeRef<items::artifacts::Artifact::ArtifactBuff>();
};

bool isHero(const Char& ch) {
	return std::strcmp(ch.javaClassName(), kHero) == 0;
}

// ArtifactBuff::isCursed()/charge() are not in the ported Artifact.h
// (Artifact.h's "DELIBERATELY NOT PORTED" list). A present ArtifactBuff is
// therefore a loud refusal; an absent one is Java's exact no-op.
[[noreturn]] void refuseArtifactCharge() {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"ArtifactRecharge: Artifact.ArtifactBuff's isCursed()/charge(Hero,"
		"float) are not ported (Artifact.h); cannot charge the attached "
		"artifact buff (ArtifactRecharge.java:54-55/130-131)");
}

}  // namespace

// Java's instance initializer (:36-38).
ArtifactRecharge::ArtifactRecharge() {
	type = buffType::POSITIVE;
}

// Java (:43-70).
bool ArtifactRecharge::act() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ArtifactRecharge::act: target is null (Java NPE'd at "
			"target.buffs, ArtifactRecharge.java:49)");
	}
	if (isHero(*target)) {
		const float chargeAmount = spd::Math::min(1.0f, left_);
		if (chargeAmount > 0.0f) {
			for (const spd::Ref<Buff>& b : target->buffs()) {
				if (b->isInstanceOf(kArtifactBuff)) {
					if (ignoreHornOfPlenty &&
					    b->isInstanceOf(kHornRecharge)) {
						continue;
					}
					refuseArtifactCharge();
				}
			}
			(void)kLinkArtifactBuff;
		}
	}

	left_--;
	if (left_ < 0.0f) {  // we expire after 0 to be more consistent with
		                 // wand recharging visually
		detach();
	} else {
		spend(TICK);
	}
	return true;
}

// Java (:72-75).
ArtifactRecharge& ArtifactRecharge::set(float amount) {
	if (left_ < amount) left_ = amount;
	return *this;
}

// Java (:77-80).
ArtifactRecharge& ArtifactRecharge::extend(float amount) {
	left_ += amount;
	return *this;
}

// Java (:82-84).
float ArtifactRecharge::left() const {
	return left_;
}

// Java (:86-89).
int32_t ArtifactRecharge::icon() {
	return ui::BuffIndicator::RECHARGING;
}

// Java (:91-94): icon.hardlight(0, 1f, 0).
void ArtifactRecharge::tintIcon(watabou::noosa::Image& icon) {
	icon.hardlight(0.0f, 1.0f, 0.0f);
}

// Java (:96-99).
float ArtifactRecharge::iconFadePercent() {
	return spd::Math::max(0.0f, (DURATION - left_) / DURATION);
}

// Java (:101-104): Integer.toString((int)left+1).
spd::String ArtifactRecharge::iconTextDisplay() {
	return spd::String(
		std::to_string(spd::Math::toInt(left_) + 1));
}

// Java (:106-109).
spd::String ArtifactRecharge::desc() {
	return messages::Messages::get(messageClass(), "desc",
	                               dispTurns(left_ + 1.0f));
}

// Java (:111-126).
void ArtifactRecharge::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putFloat(LEFT, left_);
	bundle.putBool(IGNORE_HORN, ignoreHornOfPlenty);
}

void ArtifactRecharge::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	left_ = bundle.getFloat(LEFT);
	ignoreHornOfPlenty = bundle.getBoolean(IGNORE_HORN);
}

// Java (:128-134).
void ArtifactRecharge::chargeArtifacts(hero::Hero& hero, float turns) {
	(void)turns;
	for (const spd::Ref<Buff>& b : hero.buffs()) {
		if (b->isInstanceOf(kArtifactBuff)) {
			refuseArtifactCharge();
		}
	}
	(void)kLinkArtifactBuff;
}

const char* ArtifactRecharge::javaClassName() const {
	return kName;
}

bool ArtifactRecharge::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* ArtifactRecharge::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ArtifactRecharge",
	ArtifactRecharge);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
