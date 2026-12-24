// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.plants.Sorrowmoss
// (SPN v4.0.3), implementation. Sorrowmoss.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Sorrowmoss.h"

#include <cstddef>
#include <cstring>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Poison.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ToxicImbue.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/PoisonParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/noosa/particles/Emitter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace plants {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Sorrowmoss";
const char* const kSeedName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Sorrowmoss$Seed";

const char* const kToxicImbue =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ToxicImbue";
const char* const kPoison =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Poison";
const char* const kHazardAssistTracker =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$"
	"HazardAssistTracker";

// Buff::affect takes the dotted class name; the buff's own TU holds its
// SPD_REGISTER_CLASS. A static library drops an archive member nobody
// references, so construct one here and keep the anchor alive with the
// volatile read in activate() (the GrippingTrap precedent).
spd::Ref<actors::buffs::ToxicImbue> (*volatile const kLinkToxicImbue)() = []() {
	return spd::makeRef<actors::buffs::ToxicImbue>();
};
spd::Ref<actors::buffs::Poison> (*volatile const kLinkPoison)() = []() {
	return spd::makeRef<actors::buffs::Poison>();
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
			"Sorrowmoss::activate: %s has no shared owner, so Buff::affect "
			"cannot take a Ref<Char>", ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java (:39-42).
Sorrowmoss::Sorrowmoss() {
	image = 6;
	seedClassName = kSeedName;
}

// Java (:45-60).
void Sorrowmoss::activate(actors::Char* ch) {
	if (ch != nullptr) {
		const spd::Ref<actors::Char> target = refOf(*ch);
		actors::hero::Hero* const hero = ch->asHero();

		// Java: if (ch instanceof Hero && subClass == WARDEN)
		//           Buff.affect(ch, ToxicImbue.class).set(DURATION*0.3f);
		if (hero != nullptr &&
		    hero->subClass == actors::hero::HeroSubClass::WARDEN) {
			actors::buffs::Buff::affect<actors::buffs::ToxicImbue>(
				target, kToxicImbue)
				->set(actors::buffs::ToxicImbue::DURATION * 0.3f);
		}

		// Java: if (ch instanceof Mob)
		//           Buff.prolong(ch, HazardAssistTracker.class, DURATION);
		if (isMob(*ch)) {
			actors::buffs::Buff::prolong<
				levels::traps::Trap::HazardAssistTracker>(
				target, kHazardAssistTracker,
				levels::traps::Trap::HazardAssistTracker::DURATION);
		}

		// Java: Buff.affect(ch, Poison.class).set(
		//           6 + Math.round(2*Dungeon.scalingDepth() / 3f));
		actors::buffs::Buff::affect<actors::buffs::Poison>(target, kPoison)
			->set(6.0f +
			      static_cast<float>(spd::Math::round(
				      2 * Dungeon::scalingDepth() / 3.0f)));
	}

	// Java: if (Dungeon.level.heroFOV[pos])
	//           CellEmitter.center(pos).burst(PoisonParticle.SPLASH, 3);
	if (requireLevel("Sorrowmoss::activate")
	        .heroFOV[static_cast<size_t>(pos)]) {
		// CellEmitter::center is null without an active GameScene (Java's
		// emitter() would NPE there); the headless port skips the burst.
		watabou::noosa::particles::Emitter* const emitter =
			effects::CellEmitter::center(pos);
		if (emitter != nullptr) {
			emitter->burst(effects::particles::PoisonParticle::SPLASH, 3);
		}
	}

	(void)kLinkToxicImbue;
	(void)kLinkPoison;
}

const char* Sorrowmoss::javaClassName() const {
	return kName;
}

const messages::MessageClass* Sorrowmoss::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Plant::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* Sorrowmoss::messageClass() const {
	return staticMessageClass();
}

bool Sorrowmoss::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Plant::isInstanceOf(javaClassName);
}

// Java (:62-67).
Sorrowmoss::Seed::Seed() {
	image_ = sprites::ItemSpriteSheet::SEED_SORROWMOSS;
	// image = ItemSpriteSheet.SEED_SORROWMOSS -- unported asset id.
	plantClassName = kName;
	plantMessageClass = Sorrowmoss::staticMessageClass();
}

const char* Sorrowmoss::Seed::javaClassName() const {
	return kSeedName;
}

const messages::MessageClass* Sorrowmoss::Seed::staticMessageClass() {
	static const messages::MessageClass kChain{
		kSeedName, Plant::Seed::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* Sorrowmoss::Seed::messageClass() const {
	return staticMessageClass();
}

bool Sorrowmoss::Seed::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kSeedName) == 0 ||
	       Plant::Seed::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredPlant = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.Sorrowmoss",
	Sorrowmoss);
const bool kRegisteredSeed = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.Sorrowmoss$Seed",
	Sorrowmoss::Seed);

}  // namespace

}  // namespace plants
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
