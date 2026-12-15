// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// ToxicImbue (SPN v4.0.3), implementation. ToxicImbue.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ToxicImbue.h"

#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/ToxicGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Poison.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/utils/PathFinder.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ToxicImbue";
const char* const kToxicGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas";
const char* const kPoison =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Poison";

const char* const LEFT = "left";

// BuffIndicator.IMBUE = 55 (BuffIndicator.java:108). File-local, like
// FireImbue's copy.
constexpr int32_t kImbue = 55;  // BuffIndicator::IMBUE

// ToxicGas and Poison are named here only through dotted strings and a
// Class* lookup, so a static library could drop their object files (and
// registrations). These never-called thunks supply the missing references --
// Frost.cpp's kLinkChill pattern -- and act() reads them back.
spd::Ref<actors::blobs::ToxicGas> (*volatile const kLinkToxicGas)() = []() {
	return spd::makeRef<actors::blobs::ToxicGas>();
};
spd::Ref<Poison> (*volatile const kLinkPoison)() = []() {
	return spd::makeRef<Poison>();
};

levels::Level& requireLevel(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

bool solidAt(const levels::Level& level, int32_t pos, const char* where) {
	if (pos < 0 || static_cast<size_t>(pos) >= level.solid.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, pos,
		                        static_cast<int>(level.solid.size()));
	}
	return level.solid[static_cast<size_t>(pos)] != 0;
}

const spd::Class* toxicGasClass() {
	const spd::Class* const cls = spd::findClass(kToxicGas);
	if (cls == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"ToxicImbue::act: ToxicGas is not registered; cannot seed the "
			"gas blob");
	}
	return cls;
}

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

// GameScene.add(Blob) is Actor.add plus the blob sprite; the actor half is
// ported and the sprite half is guarded when a scene exists (Burning.cpp's
// rule -- the headless build has none).
void addGas(const spd::Ref<blobs::Blob>& gas) {
	Actor::add(gas);
	if (scenes::GameScene::scene != nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"ToxicImbue::act: GameScene::addBlobSprite is not ported "
			"(ToxicImbue.java:76/81, GameScene.java:1147-1152)");
	}
}

}  // namespace

// Java's instance initializers (:37-40 and :118-121).
ToxicImbue::ToxicImbue() {
	type = buffType::POSITIVE;
	announced = true;
	immunities_.add(spd::String(kToxicGas));
	immunities_.add(spd::String(kPoison));
}

// Java (:48-59).
void ToxicImbue::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putFloat(LEFT, left);
}

void ToxicImbue::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	left = bundle.getFloat(LEFT);
}

// Java (:61-63).
void ToxicImbue::set(float duration) {
	left = duration;
}

// Java (:65-67).
void ToxicImbue::extend(float duration) {
	left += duration;
}

// Java (:69-91).
bool ToxicImbue::act() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ToxicImbue::act: target is null (Java NPE'd at target.pos, "
			"ToxicImbue.java:75)");
	}
	if (left > 0.0f) {
		const levels::Level& level = requireLevel("ToxicImbue::act");
		// spreads 54 units of gas total
		int centerVolume = 6;
		for (const int32_t i :
		     watabou::utils::PathFinder::NEIGHBOURS8) {
			const int32_t cell = target->pos + i;
			if (!solidAt(level, cell, "ToxicImbue::act")) {
				addGas(blobs::Blob::seed(cell, 6, toxicGasClass()));
			} else {
				centerVolume += 6;
			}
		}
		addGas(blobs::Blob::seed(target->pos, centerVolume,
		                        toxicGasClass()));
		(void)kLinkToxicGas;
	}

	spend(TICK);
	left -= TICK;
	if (left <= -5.0f) {
		detach();
	}
	return true;
}

// Java (:93-96): the icon disappears once the gas stops spreading.
int32_t ToxicImbue::icon() {
	return left > 0.0f ? kImbue : ui::BuffIndicator::NONE;
}

// Java (:98-101): icon.hardlight(1f, 1.5f, 0f).
void ToxicImbue::tintIcon(watabou::noosa::Image& icon) {
	icon.hardlight(1.0f, 1.5f, 0.0f);
}

// Java (:103-106).
float ToxicImbue::iconFadePercent() {
	return spd::Math::max(0.0f, (DURATION - left) / DURATION);
}

// Java (:108-111): Integer.toString((int)left).
spd::String ToxicImbue::iconTextDisplay() {
	return spd::String(std::to_string(spd::Math::toInt(left)));
}

// Java (:113-116).
spd::String ToxicImbue::desc() {
	return messages::Messages::get(messageClass(), "desc", dispTurns(left));
}

// Java (:123-131): attach first, then strip Poison.
bool ToxicImbue::attachTo(Char& target) {
	if (Buff::attachTo(target)) {
		Buff::detach(requireCharRef(target, "ToxicImbue::attachTo"),
		             kPoison);
		(void)kLinkPoison;
		return true;
	}
	return false;
}

const char* ToxicImbue::javaClassName() const {
	return kName;
}

bool ToxicImbue::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* ToxicImbue::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ToxicImbue",
	ToxicImbue);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
