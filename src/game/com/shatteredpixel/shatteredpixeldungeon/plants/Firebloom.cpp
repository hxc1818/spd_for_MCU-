// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.plants.Firebloom
// (SPN v4.0.3), implementation. Firebloom.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Firebloom.h"

#include <cstddef>
#include <cstring>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FireImbue.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/FlameParticle.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.plants.Firebloom";
const char* const kSeedName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Firebloom$Seed";

const char* const kFireImbue =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.FireImbue";
const char* const kHazardAssistTracker =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$"
	"HazardAssistTracker";
const char* const kFire =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";

// See Sorrowmoss.cpp: keep FireImbue's and Fire's registry TUs in the link.
spd::Ref<actors::buffs::FireImbue> (*volatile const kLinkFireImbue)() = []() {
	return spd::makeRef<actors::buffs::FireImbue>();
};
spd::Ref<actors::blobs::Fire> (*volatile const kLinkFire)() = []() {
	return spd::makeRef<actors::blobs::Fire>();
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
			"Firebloom::activate: %s has no shared owner, so Buff::affect "
			"cannot take a Ref<Char>", ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java (:41-44).
Firebloom::Firebloom() {
	image = 1;
	seedClassName = kSeedName;
}

// Java (:47-62).
void Firebloom::activate(actors::Char* ch) {
	if (ch != nullptr) {
		const spd::Ref<actors::Char> target = refOf(*ch);
		actors::hero::Hero* const hero = ch->asHero();

		// Java: if (ch instanceof Hero && subClass == WARDEN)
		//           Buff.affect(ch, FireImbue.class).set(DURATION*0.3f);
		if (hero != nullptr &&
		    hero->subClass == actors::hero::HeroSubClass::WARDEN) {
			actors::buffs::Buff::affect<actors::buffs::FireImbue>(
				target, kFireImbue)
				->set(actors::buffs::FireImbue::DURATION * 0.3f);
		}

		// Java: if (ch instanceof Mob)
		//           Buff.prolong(ch, HazardAssistTracker.class, DURATION);
		if (isMob(*ch)) {
			actors::buffs::Buff::prolong<
				levels::traps::Trap::HazardAssistTracker>(
				target, kHazardAssistTracker,
				levels::traps::Trap::HazardAssistTracker::DURATION);
		}
	}

	// Java: GameScene.add( Blob.seed( pos, 2, Fire.class ) );
	const spd::Class* const fire = spd::findClass(kFire);
	if (fire == nullptr) {
		spd::throwJavaException(
			"ClassNotFoundException",
			"Firebloom::activate: no C++ class is registered under \"%s\"",
			kFire);
	}
	const spd::Ref<actors::blobs::Blob> flame =
		actors::blobs::Blob::seed(pos, 2, fire);
	if (!flame) {
		// Java's GameScene.add(null) NPE'd at Actor.add(actor.id()).
		spd::throwJavaException(
			"NullPointerException",
			"Firebloom::activate: Blob.seed returned null");
	}
	// Java: GameScene.add(flame) -> Actor.add(flame) plus a blob sprite.
	// The sprite is VFX and skipped; scheduling the blob is real state.
	actors::Actor::add(flame);

	// Java: if (Dungeon.level.heroFOV[pos])
	//           CellEmitter.get(pos).burst(FlameParticle.FACTORY, 5);
	if (requireLevel("Firebloom::activate")
	        .heroFOV[static_cast<size_t>(pos)]) {
		// CellEmitter::get is null without an active GameScene (Java's
		// emitter() would NPE there); the headless port skips the burst.
		watabou::noosa::particles::Emitter* const emitter =
			effects::CellEmitter::get(pos);
		if (emitter != nullptr) {
			emitter->burst(effects::particles::FlameParticle::FACTORY, 5);
		}
	}

	(void)kLinkFireImbue;
	(void)kLinkFire;
}

const char* Firebloom::javaClassName() const {
	return kName;
}

const messages::MessageClass* Firebloom::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Plant::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* Firebloom::messageClass() const {
	return staticMessageClass();
}

bool Firebloom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Plant::isInstanceOf(javaClassName);
}

// Java (:64-69).
Firebloom::Seed::Seed() {
	image_ = sprites::ItemSpriteSheet::SEED_FIREBLOOM;
	// image = ItemSpriteSheet.SEED_FIREBLOOM -- unported asset id.
	plantClassName = kName;
	plantMessageClass = Firebloom::staticMessageClass();
}

const char* Firebloom::Seed::javaClassName() const {
	return kSeedName;
}

const messages::MessageClass* Firebloom::Seed::staticMessageClass() {
	static const messages::MessageClass kChain{
		kSeedName, Plant::Seed::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* Firebloom::Seed::messageClass() const {
	return staticMessageClass();
}

bool Firebloom::Seed::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kSeedName) == 0 ||
	       Plant::Seed::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredPlant = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.Firebloom", Firebloom);
const bool kRegisteredSeed = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.Firebloom$Seed",
	Firebloom::Seed);

}  // namespace

}  // namespace plants
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
