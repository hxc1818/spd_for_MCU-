// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.plants.Rotberry
// (SPN v4.0.3), implementation. Rotberry.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Rotberry.h"

#include <cstddef>
#include <cstring>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/ToxicGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/AdrenalineSurge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/LeafParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.plants.Rotberry";
const char* const kSeedName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Rotberry$Seed";

const char* const kAdrenalineSurge =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AdrenalineSurge";
const char* const kToxicGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas";

// See Sorrowmoss.cpp: keep AdrenalineSurge's and ToxicGas's registry TUs in
// the link.
spd::Ref<actors::buffs::AdrenalineSurge> (*volatile const
	kLinkAdrenalineSurge)() = []() {
	return spd::makeRef<actors::buffs::AdrenalineSurge>();
};
spd::Ref<actors::blobs::ToxicGas> (*volatile const kLinkToxicGas)() = []() {
	return spd::makeRef<actors::blobs::ToxicGas>();
};

levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Rotberry::activate: %s has no shared owner, so Buff::affect "
			"cannot take a Ref<Char>", ch.javaClassName());
	}
	return ch.shared_from_this();
}

// Java: GameScene.add( Blob.seed( pos, amount, ToxicGas.class ) );
void seedToxicGas(int32_t cell, int32_t amount) {
	const spd::Class* const toxicGas = spd::findClass(kToxicGas);
	if (toxicGas == nullptr) {
		spd::throwJavaException(
			"ClassNotFoundException",
			"Rotberry: no C++ class is registered under \"%s\"", kToxicGas);
	}
	const spd::Ref<actors::blobs::Blob> gas =
		actors::blobs::Blob::seed(cell, amount, toxicGas);
	if (!gas) {
		spd::throwJavaException("NullPointerException",
		                        "Rotberry: Blob.seed returned null");
	}
	scenes::GameScene::add(gas);
}

}  // namespace

// Java (:39-42).
Rotberry::Rotberry() {
	image = 0;
	seedClassName = kSeedName;
}

// Java (:45-51).
void Rotberry::activate(actors::Char* ch) {
	actors::hero::Hero* const hero = ch == nullptr ? nullptr : ch->asHero();

	// Java: if (ch instanceof Hero && subClass == WARDEN)
	//           Buff.affect(ch, AdrenalineSurge.class).reset(
	//               1, AdrenalineSurge.DURATION);
	if (hero != nullptr &&
	    hero->subClass == actors::hero::HeroSubClass::WARDEN) {
		actors::buffs::Buff::affect<actors::buffs::AdrenalineSurge>(
			refOf(*ch), kAdrenalineSurge)
			->reset(1, actors::buffs::AdrenalineSurge::DURATION);
	} else {
		// Java: else GameScene.add(Blob.seed(pos, 100, ToxicGas.class));
		seedToxicGas(pos, 100);
	}

	(void)kLinkAdrenalineSurge;
	(void)kLinkToxicGas;
}

// Java (:54-63).
void Rotberry::wither() {
	levels::Level& level = requireLevel("Rotberry::wither");

	// Java: Dungeon.level.uproot(pos);
	level.uproot(pos);

	// Java: if (Dungeon.level.heroFOV[pos])
	//           CellEmitter.get(pos).burst(LeafParticle.GENERAL, 6);
	if (level.heroFOV[static_cast<size_t>(pos)]) {
		// CellEmitter::get is null without an active GameScene (Java's
		// emitter() would NPE there); the headless port skips the burst.
		watabou::noosa::particles::Emitter* const emitter =
			effects::CellEmitter::get(pos);
		if (emitter != nullptr) {
			emitter->burst(effects::particles::LeafParticle::GENERAL, 6);
		}
	}

	// Java: Dungeon.level.drop( new Seed(), pos ).sprite.drop(); -- the seed
	// always drops and gets no Lotus benefit. Level::drop is a loud stub in
	// the port; the heap sprite drop is VFX.
	const spd::Ref<items::Heap> heap =
		level.drop(spd::makeRef<Rotberry::Seed>(), pos);
	(void)heap;
}

const char* Rotberry::javaClassName() const {
	return kName;
}

const messages::MessageClass* Rotberry::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Plant::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* Rotberry::messageClass() const {
	return staticMessageClass();
}

bool Rotberry::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Plant::isInstanceOf(javaClassName);
}

// Java (:65-72).
Rotberry::Seed::Seed() {
	image_ = sprites::ItemSpriteSheet::SEED_ROTBERRY;
	// image = ItemSpriteSheet.SEED_ROTBERRY -- unported asset id.
	plantClassName = kName;
	plantMessageClass = Rotberry::staticMessageClass();
	unique = true;
}

// Java (:74-77).
int Rotberry::Seed::value() {
	return 30 * quantity();
}

// Java (:79-82).
int Rotberry::Seed::energyVal() {
	return 3 * quantity();
}

const char* Rotberry::Seed::javaClassName() const {
	return kSeedName;
}

const messages::MessageClass* Rotberry::Seed::staticMessageClass() {
	static const messages::MessageClass kChain{
		kSeedName, Plant::Seed::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* Rotberry::Seed::messageClass() const {
	return staticMessageClass();
}

bool Rotberry::Seed::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kSeedName) == 0 ||
	       Plant::Seed::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredPlant = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.Rotberry", Rotberry);
const bool kRegisteredSeed = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.Rotberry$Seed",
	Rotberry::Seed);

}  // namespace

}  // namespace plants
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
