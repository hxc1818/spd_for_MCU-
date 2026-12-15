// SPD-MCU -- port of ...actors.mobs.DelayedRockFall. See DelayedRockFall.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/DelayedRockFall.h"

#include <cstring>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DelayedRockFall";

// Java: private static final String POSITIONS = "positions"; (:100)
const char* const POSITIONS = "positions";

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DelayedRockFall",
	DelayedRockFall);

}  // namespace

// Java: public void setRockPositions( List<Integer> rockPositions ) (:46-53)
void DelayedRockFall::setRockPositions(const std::vector<int32_t>& positions) {
	rockPositions = positions;
	fx(true);
}

// Java: @Override public boolean act() (:55-73)
bool DelayedRockFall::act() {
	if (!rockPositions.has_value()) {
		// Java's for-each over a null int[] NPEs.
		spd::throwJavaException(
			"NullPointerException",
			"DelayedRockFall::act(): rockPositions is null "
			"(DelayedRockFall.java:57)");
	}

	for (const int32_t i : *rockPositions) {
		// SEAM: CellEmitter.get(i).start(Speck.factory(Speck.ROCK), ...)
		// (DelayedRockFall.java:58) is unported VFX with no game-state effect.

		Char* const ch = Actor::findChar(i);
		if (ch != nullptr) {
			affectChar(ch);
		} else {
			affectCell(i);
		}
	}

	// Java: PixelScene.shake( 3, 0.7f ); Sample.INSTANCE.play(Assets.Sounds.ROCKS);
	// The shake is ported (a no-op with no camera); the sample is unported SFX.
	scenes::PixelScene::shake(3, 0.7f);

	detach();
	return buffs::FlavourBuff::act();
}

// Java: public void affectChar( Char ch ) (:75-77) -- do nothing by default.
void DelayedRockFall::affectChar(Char* ch) {
	(void)ch;
}

// Java: public void affectCell( int cell ) (:79-81) -- do nothing by default.
void DelayedRockFall::affectCell(int32_t cell) {
	(void)cell;
}

// Java: @Override public void fx(boolean on) (:83-98) -- pours EarthParticle
// emitters over the remembered cells. Both the emitters and the particles are
// unported VFX; the rockEmitters cache only exists to switch them off again.
void DelayedRockFall::fx(bool on) {
	(void)on;
}

// Java: @Override public void storeInBundle(Bundle bundle) (:102-106)
void DelayedRockFall::storeInBundle(spd::Bundle& bundle) const {
	buffs::FlavourBuff::storeInBundle(bundle);
	if (rockPositions.has_value()) {
		// Bundle's int[] adapter is std::vector<int>; int32_t may differ from
		// int on some targets, so convert element-wise.
		const std::vector<int> cells(rockPositions->begin(),
		                             rockPositions->end());
		bundle.putIntArray(POSITIONS, cells);
	}
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:108-112)
void DelayedRockFall::restoreFromBundle(spd::Bundle& bundle) {
	buffs::FlavourBuff::restoreFromBundle(bundle);
	// Java's getIntArray returns null for a missing key; the compat Bundle has
	// no null array (Bundle.h) and returns an empty one instead, which acts
	// the same in act() (the for-each simply runs zero times).
	const std::vector<int> cells = bundle.getIntArray(POSITIONS);
	rockPositions = std::vector<int32_t>(cells.begin(), cells.end());
}

const char* DelayedRockFall::javaClassName() const {
	return kName;
}

bool DelayedRockFall::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* DelayedRockFall::messageClass() const {
	static const messages::MessageClass kChain{
		kName, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
