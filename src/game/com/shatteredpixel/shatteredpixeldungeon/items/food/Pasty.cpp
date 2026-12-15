// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.food.Pasty
// (SPN v4.0.3), implementation. Pasty.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/Pasty.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace food {

using items::unportedMethod;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.Pasty";
const char* const kFishLeftoverName =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.Pasty$FishLeftover";

}  // namespace

// Java (:47-53). reset() only picks a Holiday sprite id; energy and bones are
// the real initializer data.
Pasty::Pasty() {
	reset();
	energy = Food::STARVING;
	bones = true;
}

// Java (:55-90). The switch is over Holiday.getCurrentHoliday() and every
// branch assigns an image id. Holiday and the sprite ids are unported, so the
// port keeps Food's base behaviour (the Dagger asset policy).
void Pasty::reset() {
	Food::reset();
}

// Java (:92-101). PRIDE/NEW_YEARS play Assets.Sounds.DRINK, otherwise super.
// Both are unported sound assets, so Food's stub is the whole port.
void Pasty::eatSFX() {
	Food::eatSFX();
}

// Java (:103-172). The Holiday switch has real effects (energy adjustment,
// FishLeftover, artifact recharge, charm, exp, healing, barrier). Holiday is
// unported and the first branch changes state BEFORE super.satisfy, so the
// method refuses rather than silently applying the NONE branch.
void Pasty::satisfy(actors::hero::Hero* hero) {
	(void)hero;
	unportedMethod("Pasty::satisfy",
	               "Holiday and its effects (energy, FishLeftover, "
	               "ArtifactRecharge, Charm, Barrier, ScrollOfRecharging)");
}

// Java (:174-198). Holiday is unported; NONE/default is Java's own
// super.name() branch, which is the only one the port can represent.
spd::String Pasty::name() {
	return Food::name();
}

// Java (:200-224). Same NONE/default branch.
spd::String Pasty::desc() {
	return Food::desc();
}

// Java (:226-229).
int Pasty::value() {
	return 20 * quantity();
}

// ---------------------------------------------------------------------------
// Pasty.FishLeftover (Java :231-242).
// ---------------------------------------------------------------------------

// Java (:233-236). image is an unported asset id (see the header).
Pasty::FishLeftover::FishLeftover() {
	energy = Food::HUNGRY / 2.0f;
}

// Java (:238-241).
int Pasty::FishLeftover::value() {
	return 10 * quantity();
}

const char* Pasty::FishLeftover::javaClassName() const {
	return kFishLeftoverName;
}

const messages::MessageClass* Pasty::FishLeftover::staticMessageClass() {
	static const messages::MessageClass kFishLeftoverClass{
		kFishLeftoverName, Food::staticMessageClass()};
	return &kFishLeftoverClass;
}

const messages::MessageClass* Pasty::FishLeftover::messageClass() const {
	return staticMessageClass();
}

bool Pasty::FishLeftover::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kFishLeftoverName) == 0 ||
	       Food::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Pasty::javaClassName() const {
	return kName;
}

const messages::MessageClass* Pasty::staticMessageClass() {
	static const messages::MessageClass kPastyClass{
		kName, Food::staticMessageClass()};
	return &kPastyClass;
}

const messages::MessageClass* Pasty::messageClass() const {
	return staticMessageClass();
}

bool Pasty::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Food::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegisteredPasty = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.food.Pasty", Pasty);

const bool kRegisteredFishLeftover = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.food.Pasty$FishLeftover",
	Pasty::FishLeftover);

}  // namespace

}  // namespace food
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
