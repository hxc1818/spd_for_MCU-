// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.plants.Swiftthistle
// (SPN v4.0.3), implementation. Swiftthistle.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Swiftthistle.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Haste.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace plants {

using items::unportedMethod;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Swiftthistle";
const char* const kSeedName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Swiftthistle$Seed";

const char* const kHaste =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Haste";

// See Sorrowmoss.cpp: keep Haste's registry TU in the link.
spd::Ref<actors::buffs::Haste> (*volatile const kLinkHaste)() = []() {
	return spd::makeRef<actors::buffs::Haste>();
};

spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Swiftthistle::activate: %s has no shared owner, so "
			"Buff::affect cannot take a Ref<Char>", ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java (:43-46).
Swiftthistle::Swiftthistle() {
	image = 2;
	seedClassName = kSeedName;
}

// Java (:49-56).
void Swiftthistle::activate(actors::Char* ch) {
	if (ch != nullptr) {
		// Java: Buff.affect(ch, TimeBubble.class).reset();
		unportedMethod("Swiftthistle::activate(TimeBubble)",
		               "the Swiftthistle.TimeBubble buff");

		// Java (:53-55): if (ch instanceof Hero && subClass == WARDEN)
		//                    Buff.affect(ch, Haste.class, 1f);
		// Kept after the loud stub so the branch is visible; it is
		// unreachable until TimeBubble is ported.
		actors::hero::Hero* const hero = ch->asHero();
		if (hero != nullptr &&
		    hero->subClass == actors::hero::HeroSubClass::WARDEN) {
			actors::buffs::Buff::affect<actors::buffs::Haste>(
				refOf(*ch), kHaste, 1.0f);
		}
	}

	(void)kLinkHaste;
}

const char* Swiftthistle::javaClassName() const {
	return kName;
}

const messages::MessageClass* Swiftthistle::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Plant::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* Swiftthistle::messageClass() const {
	return staticMessageClass();
}

bool Swiftthistle::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Plant::isInstanceOf(javaClassName);
}

// Java (:58-65).
Swiftthistle::Seed::Seed() {
	// image = ItemSpriteSheet.SEED_SWIFTTHISTLE -- unported asset id.
	plantClassName = kName;
	plantMessageClass = Swiftthistle::staticMessageClass();
}

const char* Swiftthistle::Seed::javaClassName() const {
	return kSeedName;
}

const messages::MessageClass* Swiftthistle::Seed::staticMessageClass() {
	static const messages::MessageClass kChain{
		kSeedName, Plant::Seed::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* Swiftthistle::Seed::messageClass() const {
	return staticMessageClass();
}

bool Swiftthistle::Seed::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kSeedName) == 0 ||
	       Plant::Seed::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredPlant = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.Swiftthistle",
	Swiftthistle);
const bool kRegisteredSeed = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.Swiftthistle$Seed",
	Swiftthistle::Seed);

}  // namespace

}  // namespace plants
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
