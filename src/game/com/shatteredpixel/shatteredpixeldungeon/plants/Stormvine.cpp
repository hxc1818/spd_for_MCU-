// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.plants.Stormvine
// (SPN v4.0.3), implementation. Stormvine.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Stormvine.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Levitation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Vertigo.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace plants {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Stormvine";
const char* const kSeedName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Stormvine$Seed";

const char* const kLevitation =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Levitation";
const char* const kVertigo =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Vertigo";
const char* const kHazardAssistTracker =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$"
	"HazardAssistTracker";

// See Sorrowmoss.cpp: keep the named buffs' registry TUs in the link.
spd::Ref<actors::buffs::Levitation> (*volatile const kLinkLevitation)() = []() {
	return spd::makeRef<actors::buffs::Levitation>();
};
spd::Ref<actors::buffs::Vertigo> (*volatile const kLinkVertigo)() = []() {
	return spd::makeRef<actors::buffs::Vertigo>();
};

bool isMob(actors::Char& ch) {
	return ch.asHero() == nullptr;
}

spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Stormvine::activate: %s has no shared owner, so Buff::affect "
			"cannot take a Ref<Char>", ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java (:36-39).
Stormvine::Stormvine() {
	image = 5;
	seedClassName = kSeedName;
}

// Java (:42-54).
void Stormvine::activate(actors::Char* ch) {
	if (ch != nullptr) {
		const spd::Ref<actors::Char> target = refOf(*ch);
		actors::hero::Hero* const hero = ch->asHero();

		// Java: if (ch instanceof Hero && subClass == WARDEN)
		//           Buff.affect(ch, Levitation.class, DURATION/2f);
		if (hero != nullptr &&
		    hero->subClass == actors::hero::HeroSubClass::WARDEN) {
			actors::buffs::Buff::affect<actors::buffs::Levitation>(
				target, kLevitation,
				actors::buffs::Levitation::DURATION / 2.0f);
		} else {
			// Java: if (ch instanceof Mob)
			//           Buff.prolong(ch, HazardAssistTracker.class,
			//                        DURATION);
			if (isMob(*ch)) {
				actors::buffs::Buff::prolong<
					levels::traps::Trap::HazardAssistTracker>(
					target, kHazardAssistTracker,
					levels::traps::Trap::HazardAssistTracker::DURATION);
			}
			// Java: Buff.affect(ch, Vertigo.class, Vertigo.DURATION);
			actors::buffs::Buff::affect<actors::buffs::Vertigo>(
				target, kVertigo, actors::buffs::Vertigo::DURATION);
		}
	}

	(void)kLinkLevitation;
	(void)kLinkVertigo;
}

const char* Stormvine::javaClassName() const {
	return kName;
}

const messages::MessageClass* Stormvine::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Plant::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* Stormvine::messageClass() const {
	return staticMessageClass();
}

bool Stormvine::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Plant::isInstanceOf(javaClassName);
}

// Java (:56-61).
Stormvine::Seed::Seed() {
	image_ = sprites::ItemSpriteSheet::SEED_STORMVINE;
	// image = ItemSpriteSheet.SEED_STORMVINE -- unported asset id.
	plantClassName = kName;
	plantMessageClass = Stormvine::staticMessageClass();
}

const char* Stormvine::Seed::javaClassName() const {
	return kSeedName;
}

const messages::MessageClass* Stormvine::Seed::staticMessageClass() {
	static const messages::MessageClass kChain{
		kSeedName, Plant::Seed::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* Stormvine::Seed::messageClass() const {
	return staticMessageClass();
}

bool Stormvine::Seed::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kSeedName) == 0 ||
	       Plant::Seed::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredPlant = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.Stormvine", Stormvine);
const bool kRegisteredSeed = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.Stormvine$Seed",
	Stormvine::Seed);

}  // namespace

}  // namespace plants
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
