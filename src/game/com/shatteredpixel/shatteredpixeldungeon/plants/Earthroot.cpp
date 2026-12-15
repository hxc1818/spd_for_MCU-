// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.plants.Earthroot
// (SPN v4.0.3), implementation. Earthroot.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Earthroot.h"

#include <cstddef>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barkskin.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.plants.Earthroot";
const char* const kSeedName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Earthroot$Seed";

levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

}  // namespace

// Java (:40-43).
Earthroot::Earthroot() {
	image = 8;
	seedClassName = kSeedName;
}

// Java (:46-60).
void Earthroot::activate(actors::Char* ch) {
	if (ch != nullptr) {
		actors::hero::Hero* const hero = ch->asHero();

		// Java: if (ch instanceof Hero && subClass == WARDEN)
		//           Barkskin.conditionallyAppend(Dungeon.hero,
		//                                        Dungeon.hero.lvl + 5, 5);
		if (hero != nullptr &&
		    hero->subClass == actors::hero::HeroSubClass::WARDEN) {
			if (Dungeon::hero == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"Earthroot::activate: Dungeon.hero is null (Java NPE'd "
					"at Dungeon.hero.lvl, Earthroot.java:50)");
			}
			actors::buffs::Barkskin::conditionallyAppend(
				*Dungeon::hero, Dungeon::hero->lvl + 5, 5);
		} else {
			// Java: Buff.affect(ch, Armor.class).level(ch.HT);
			unportedMethod("Earthroot::activate(Armor)",
			               "the Earthroot.Armor buff");
		}
	}

	// Java: if (Dungeon.level.heroFOV[pos]) {
	//           CellEmitter.bottom(pos).start(EarthParticle.FACTORY, 0.05f, 8);
	//           PixelScene.shake(1, 0.4f); }
	if (requireLevel("Earthroot::activate")
	        .heroFOV[static_cast<size_t>(pos)]) {
		unportedMethod("Earthroot::activate(fx)",
		               "CellEmitter, EarthParticle and PixelScene");
	}
}

const char* Earthroot::javaClassName() const {
	return kName;
}

const messages::MessageClass* Earthroot::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Plant::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* Earthroot::messageClass() const {
	return staticMessageClass();
}

bool Earthroot::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Plant::isInstanceOf(javaClassName);
}

// Java (:62-70).
Earthroot::Seed::Seed() {
	// image = ItemSpriteSheet.SEED_EARTHROOT -- unported asset id.
	plantClassName = kName;
	plantMessageClass = Earthroot::staticMessageClass();
	bones = true;
}

const char* Earthroot::Seed::javaClassName() const {
	return kSeedName;
}

const messages::MessageClass* Earthroot::Seed::staticMessageClass() {
	static const messages::MessageClass kChain{
		kSeedName, Plant::Seed::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* Earthroot::Seed::messageClass() const {
	return staticMessageClass();
}

bool Earthroot::Seed::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kSeedName) == 0 ||
	       Plant::Seed::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredPlant = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.Earthroot", Earthroot);
const bool kRegisteredSeed = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.Earthroot$Seed",
	Earthroot::Seed);

}  // namespace

}  // namespace plants
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
