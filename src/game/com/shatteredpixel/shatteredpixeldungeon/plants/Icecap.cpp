// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.plants.Icecap
// (SPN v4.0.3), implementation. Icecap.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Icecap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Freezing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FrostImbue.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/utils/PathFinder.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace plants {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Icecap";
const char* const kSeedName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Icecap$Seed";

const char* const kFrostImbue =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.FrostImbue";
const char* const kHazardAssistTracker =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$"
	"HazardAssistTracker";

// See Sorrowmoss.cpp: keep FrostImbue's registry TU in the link.
spd::Ref<actors::buffs::FrostImbue> (*volatile const kLinkFrostImbue)() = []() {
	return spd::makeRef<actors::buffs::FrostImbue>();
};

levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

bool isMob(actors::Char& ch) {
	return ch.asHero() == nullptr;
}

spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Icecap::activate: %s has no shared owner, so Buff::affect "
			"cannot take a Ref<Char>", ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java (:39-42).
Icecap::Icecap() {
	image = 4;
	seedClassName = kSeedName;
}

// Java (:45-59).
void Icecap::activate(actors::Char* ch) {
	if (ch != nullptr) {
		actors::hero::Hero* const hero = ch->asHero();
		// Java: if (ch instanceof Hero && subClass == WARDEN)
		//           Buff.affect(ch, FrostImbue.class, DURATION*0.3f);
		if (hero != nullptr &&
		    hero->subClass == actors::hero::HeroSubClass::WARDEN) {
			actors::buffs::Buff::affect<actors::buffs::FrostImbue>(
				refOf(*ch), kFrostImbue,
				actors::buffs::FrostImbue::DURATION * 0.3f);
		}
	}

	// Java: for (int i : PathFinder.NEIGHBOURS9) { ... } (:50-58)
	levels::Level& level = requireLevel("Icecap::activate");
	for (const int32_t offset :
	     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS9) {
		const int cell = pos + offset;
		if (!level.solid[static_cast<size_t>(cell)]) {
			// Java: Freezing.affect(pos+i);
			actors::blobs::Freezing::affect(cell);
			// Java: if (Actor.findChar(pos+i) instanceof Mob)
			//           Buff.prolong(Actor.findChar(pos+i), ...);
			actors::Char* const c = actors::Actor::findChar(cell);
			if (c != nullptr && isMob(*c)) {
				actors::buffs::Buff::prolong<
					levels::traps::Trap::HazardAssistTracker>(
					refOf(*c), kHazardAssistTracker,
					levels::traps::Trap::HazardAssistTracker::DURATION);
			}
		}
	}

	(void)kLinkFrostImbue;
}

const char* Icecap::javaClassName() const {
	return kName;
}

const messages::MessageClass* Icecap::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Plant::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* Icecap::messageClass() const {
	return staticMessageClass();
}

bool Icecap::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Plant::isInstanceOf(javaClassName);
}

// Java (:61-66).
Icecap::Seed::Seed() {
	image_ = sprites::ItemSpriteSheet::SEED_ICECAP;
	// image = ItemSpriteSheet.SEED_ICECAP -- unported asset id.
	plantClassName = kName;
	plantMessageClass = Icecap::staticMessageClass();
}

const char* Icecap::Seed::javaClassName() const {
	return kSeedName;
}

const messages::MessageClass* Icecap::Seed::staticMessageClass() {
	static const messages::MessageClass kChain{
		kSeedName, Plant::Seed::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* Icecap::Seed::messageClass() const {
	return staticMessageClass();
}

bool Icecap::Seed::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kSeedName) == 0 ||
	       Plant::Seed::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredPlant = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.Icecap", Icecap);
const bool kRegisteredSeed = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.Icecap$Seed",
	Icecap::Seed);

}  // namespace

}  // namespace plants
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
