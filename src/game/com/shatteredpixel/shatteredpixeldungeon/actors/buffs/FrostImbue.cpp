// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// FrostImbue (SPN v4.0.3), implementation. FrostImbue.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FrostImbue.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Chill.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Frost.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/SnowParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/particles/Emitter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.FrostImbue";
const char* const kChill =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Chill";
const char* const kFrost =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Frost";

// BuffIndicator.IMBUE = 55 (BuffIndicator.java:108). Not in
// ui/BuffIndicator.h yet -- file-local, like FireImbue's copy.
constexpr int32_t kImbue = 55;  // BuffIndicator::IMBUE

// Chill/Frost are named here only through the template factory and dotted
// strings, so this TU would reference no out-of-line symbol of theirs and a
// static library could drop their object files (and registrations). These
// never-called thunks supply the missing references -- Frost.cpp's kLinkChill
// pattern. The volatile reads in attachTo/proc keep them alive.
spd::Ref<Chill> (*volatile const kLinkChill)() = []() {
	return spd::makeRef<Chill>();
};
spd::Ref<Frost> (*volatile const kLinkFrost)() = []() {
	return spd::makeRef<Frost>();
};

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

}  // namespace

// Java's instance initializer (:31-34).
FrostImbue::FrostImbue() {
	type = buffType::POSITIVE;
	announced = true;
	immunities_.add(spd::String(kChill));
	immunities_.add(spd::String(kFrost));
}

// Java (:38-41).
void FrostImbue::proc(Char& enemy) {
	Buff::affect<Chill>(requireCharRef(enemy, "FrostImbue::proc"), kChill,
	                    3.0f);
	(void)kLinkChill;
	(void)kLinkFrost;
	if (enemy.sprite != nullptr) {
		if (watabou::noosa::particles::Emitter* const e =
		        enemy.sprite->emitter()) {
			e->burst(effects::particles::SnowParticle::FACTORY, 3);
		}
	}
}

// Java (:43-46).
int32_t FrostImbue::icon() {
	return kImbue;
}

// Java (:48-51): icon.hardlight(0, 2f, 3f).
void FrostImbue::tintIcon(watabou::noosa::Image& icon) {
	icon.hardlight(0.0f, 2.0f, 3.0f);
}

// Java (:53-56).
float FrostImbue::iconFadePercent() {
	return spd::Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

// Java (:63-72): attach first, then strip Frost and Chill.
bool FrostImbue::attachTo(Char& target) {
	if (FlavourBuff::attachTo(target)) {
		Buff::detach(requireCharRef(target, "FrostImbue::attachTo"),
		             kFrost);
		Buff::detach(requireCharRef(target, "FrostImbue::attachTo"),
		             kChill);
		(void)kLinkFrost;
		(void)kLinkChill;
		return true;
	}
	return false;
}

const char* FrostImbue::javaClassName() const {
	return kName;
}

bool FrostImbue::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* FrostImbue::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.FrostImbue",
	FrostImbue);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
