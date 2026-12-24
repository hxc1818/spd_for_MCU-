// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.plants.Starflower
// (SPN v4.0.3), implementation. Starflower.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Starflower.h"

#include <cstddef>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Bless.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Recharging.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Flare.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/SpellSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace plants {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Starflower";
const char* const kSeedName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Starflower$Seed";

const char* const kBless =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bless";
const char* const kRecharging =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Recharging";

// See Sorrowmoss.cpp: keep the named buffs' registry TUs in the link.
spd::Ref<actors::buffs::Bless> (*volatile const kLinkBless)() = []() {
	return spd::makeRef<actors::buffs::Bless>();
};
spd::Ref<actors::buffs::Recharging> (*volatile const kLinkRecharging)() = []() {
	return spd::makeRef<actors::buffs::Recharging>();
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
			"Starflower::activate: %s has no shared owner, so Buff::affect "
			"cannot take a Ref<Char>", ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java (:37-40).
Starflower::Starflower() {
	image = 9;
	seedClassName = kSeedName;
}

// Java (:43-56).
void Starflower::activate(actors::Char* ch) {
	if (ch != nullptr) {
		const spd::Ref<actors::Char> target = refOf(*ch);

		// Java: Buff.prolong(ch, Bless.class, Bless.DURATION);
		actors::buffs::Buff::prolong<actors::buffs::Bless>(
			target, kBless, actors::buffs::Bless::DURATION);

		// Java: if (Dungeon.level.heroFOV[ch.pos])
		//           new Flare(6, 32).color(0xFFFF00, true).show(ch.sprite, 2f);
		if (requireLevel("Starflower::activate")
		        .heroFOV[static_cast<size_t>(ch->pos)]) {
			// A null sprite is the headless world and a detached sprite has
			// no parent group to add the Flare to (Java NPEs on either);
			// skipped, exactly like Wand::onZap (Wand.cpp).
			if (ch->sprite != nullptr && ch->sprite->parent != nullptr) {
				spd::makeRef<effects::Flare>(6, 32)
					->color(0xFFFF00, true)
					.show(*ch->sprite->parent, *ch->sprite, 2.0f);
			}
		}

		actors::hero::Hero* const hero = ch->asHero();
		// Java: if (ch instanceof Hero && subClass == WARDEN)
		if (hero != nullptr &&
		    hero->subClass == actors::hero::HeroSubClass::WARDEN) {
			// Java: Buff.prolong(ch, Recharging.class, DURATION);
			actors::buffs::Buff::prolong<actors::buffs::Recharging>(
				target, kRecharging, actors::buffs::Recharging::DURATION);
			// Java: SpellSprite.show(ch, SpellSprite.CHARGE);
			// show() itself skips a null/invisible sprite and a scene-less
			// run (SpellSprite.cpp), so it is called unconditionally.
			effects::SpellSprite::show(*ch, effects::SpellSprite::CHARGE);
		}
	}

	(void)kLinkBless;
	(void)kLinkRecharging;
}

const char* Starflower::javaClassName() const {
	return kName;
}

const messages::MessageClass* Starflower::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Plant::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* Starflower::messageClass() const {
	return staticMessageClass();
}

bool Starflower::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Plant::isInstanceOf(javaClassName);
}

// Java (:58-64).
Starflower::Seed::Seed() {
	image_ = sprites::ItemSpriteSheet::SEED_STARFLOWER;
	// image = ItemSpriteSheet.SEED_STARFLOWER -- unported asset id.
	plantClassName = kName;
	plantMessageClass = Starflower::staticMessageClass();
}

// Java (:67-69).
int Starflower::Seed::value() {
	return 30 * quantity();
}

// Java (:72-74).
int Starflower::Seed::energyVal() {
	return 3 * quantity();
}

const char* Starflower::Seed::javaClassName() const {
	return kSeedName;
}

const messages::MessageClass* Starflower::Seed::staticMessageClass() {
	static const messages::MessageClass kChain{
		kSeedName, Plant::Seed::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* Starflower::Seed::messageClass() const {
	return staticMessageClass();
}

bool Starflower::Seed::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kSeedName) == 0 ||
	       Plant::Seed::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredPlant = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.Starflower",
	Starflower);
const bool kRegisteredSeed = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.Starflower$Seed",
	Starflower::Seed);

}  // namespace

}  // namespace plants
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
