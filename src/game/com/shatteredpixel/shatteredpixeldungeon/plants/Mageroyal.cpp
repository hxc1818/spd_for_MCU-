// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.plants.Mageroyal
// (SPN v4.0.3), implementation. Mageroyal.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Mageroyal.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/BlobImmunity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHealing.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.plants.Mageroyal";
const char* const kSeedName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Mageroyal$Seed";

const char* const kBlobImmunity =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.BlobImmunity";

// See Sorrowmoss.cpp: keep BlobImmunity's registry TU in the link.
spd::Ref<actors::buffs::BlobImmunity> (*volatile const kLinkBlobImmunity)() =
	[]() { return spd::makeRef<actors::buffs::BlobImmunity>(); };

spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Mageroyal::activate: %s has no shared owner, so Buff::affect "
			"cannot take a Ref<Char>", ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java (:36-39).
Mageroyal::Mageroyal() {
	image = 7;
	seedClassName = kSeedName;
}

// Java (:42-55).
void Mageroyal::activate(actors::Char* ch) {
	if (ch != nullptr) {
		// Java: PotionOfHealing.cure(ch);
		items::potions::PotionOfHealing::cure(*ch);

		actors::hero::Hero* const hero = ch->asHero();
		if (hero != nullptr) {
			// Java: GLog.i( Messages.get(this, "refreshed") ); -- message
			// only, not wired here.

			// Java: if (subClass == WARDEN)
			//           Buff.affect(ch, BlobImmunity.class, DURATION/2f);
			if (hero->subClass == actors::hero::HeroSubClass::WARDEN) {
				actors::buffs::Buff::affect<actors::buffs::BlobImmunity>(
					refOf(*ch), kBlobImmunity,
					actors::buffs::BlobImmunity::DURATION / 2.0f);
			}
		}
	}

	(void)kLinkBlobImmunity;
}

const char* Mageroyal::javaClassName() const {
	return kName;
}

const messages::MessageClass* Mageroyal::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Plant::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* Mageroyal::messageClass() const {
	return staticMessageClass();
}

bool Mageroyal::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Plant::isInstanceOf(javaClassName);
}

// Java (:57-62).
Mageroyal::Seed::Seed() {
	image_ = sprites::ItemSpriteSheet::SEED_MAGEROYAL;
	// image = ItemSpriteSheet.SEED_MAGEROYAL -- unported asset id.
	plantClassName = kName;
	plantMessageClass = Mageroyal::staticMessageClass();
}

const char* Mageroyal::Seed::javaClassName() const {
	return kSeedName;
}

const messages::MessageClass* Mageroyal::Seed::staticMessageClass() {
	static const messages::MessageClass kChain{
		kSeedName, Plant::Seed::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* Mageroyal::Seed::messageClass() const {
	return staticMessageClass();
}

bool Mageroyal::Seed::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kSeedName) == 0 ||
	       Plant::Seed::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredPlant = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.Mageroyal", Mageroyal);
const bool kRegisteredSeed = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.Mageroyal$Seed",
	Mageroyal::Seed);

}  // namespace

}  // namespace plants
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
