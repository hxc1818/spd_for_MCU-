// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.HeavyBoomerang (SPN v4.0.3), implementation. HeavyBoomerang.h owns
// the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/HeavyBoomerang.h"

#include <cstring>
#include <memory>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace missiles {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"HeavyBoomerang";
const char* const kCircleBackName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"HeavyBoomerang$CircleBack";

// Java (:168-172) save keys, private in Java.
const char* const BOOMERANG = "boomerang";
const char* const THROWN_POS = "thrown_pos";
const char* const RETURN_POS = "return_pos";
const char* const RETURN_DEPTH = "return_depth";
const char* const RETURN_BRANCH = "return_branch";

}  // namespace

// Java (:38-46). image_/hitSound_ are unported asset ids (see
// HeavyBoomerang.h); the rest of the block is real data.
HeavyBoomerang::HeavyBoomerang() {
	image_ = sprites::ItemSpriteSheet::BOOMERANG;
	hitSoundPitch = 1.0f;
	tier = 4;
	sticky = false;
	baseUses = 5.0f;
}

// Java (:48-52): 16 base, down from 20; 3 scaling, down from 4.
int HeavyBoomerang::max(int32_t lvl) {
	return 4 * tier + (tier - 1) * lvl;
}

// Java (:56-62): while circling back it is always treated as adjacent.
float HeavyBoomerang::adjacentAccFactor(actors::Char* owner,
                                        actors::Char* target) {
	if (circlingBack) {
		return 1.5f;
	}
	return MissileWeapon::adjacentAccFactor(owner, target);
}

// Java (:64-68): pickup is instant when circling back.
float HeavyBoomerang::pickupDelay() {
	return circlingBack ? 0.0f : MissileWeapon::pickupDelay();
}

// Java (:70-76).
void HeavyBoomerang::rangedHit(actors::Char* enemy, int32_t cell) {
	(void)enemy;
	decrementDurability();
	if (durability > 0) {
		if (Dungeon::hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"HeavyBoomerang::rangedHit: Dungeon.hero is null (Java NPE'd "
				"at Dungeon.hero.pos, HeavyBoomerang.java:74)");
		}
		const spd::Ref<HeavyBoomerang> self =
			std::static_pointer_cast<HeavyBoomerang>(selfRef());
		actors::buffs::Buff::append<CircleBack>(Dungeon::hero, kCircleBackName)
			->setup(self, cell, Dungeon::hero->pos, Dungeon::depth,
			        Dungeon::branch);
	}
}

// Java (:78-82).
void HeavyBoomerang::rangedMiss(int32_t cell) {
	parent = nullptr;
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"HeavyBoomerang::rangedMiss: Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero.pos, HeavyBoomerang.java:81)");
	}
	const spd::Ref<HeavyBoomerang> self =
		std::static_pointer_cast<HeavyBoomerang>(selfRef());
	actors::buffs::Buff::append<CircleBack>(Dungeon::hero, kCircleBackName)
		->setup(self, cell, Dungeon::hero->pos, Dungeon::depth, Dungeon::branch);
}

// ---------------------------------------------------------------------------
// HeavyBoomerang$CircleBack (:84-193).
// ---------------------------------------------------------------------------

// Java's instance initializer (:86-88).
HeavyBoomerang::CircleBack::CircleBack() {
	revivePersists = true;
}

// Java (:98-105).
void HeavyBoomerang::CircleBack::setup(
	const spd::Ref<HeavyBoomerang>& boomerang, int32_t thrownPos,
	int32_t returnPos, int32_t returnDepth, int32_t returnBranch) {
	boomerang_ = boomerang;
	thrownPos_ = thrownPos;
	returnPos_ = returnPos;
	returnDepth_ = returnDepth;
	returnBranch_ = returnBranch;
	left_ = 5;
}

// Java (:107-109).
int32_t HeavyBoomerang::CircleBack::returnPos() {
	return returnPos_;
}

// Java (:111-114). Java returns the GC-kept MissileWeapon; the port returns
// the owning Ref so it cannot die together with the detached buff.
spd::Ref<MissileWeapon> HeavyBoomerang::CircleBack::cancel() {
	detach();
	return boomerang_;
}

// Java (:116-118).
int32_t HeavyBoomerang::CircleBack::activeDepth() {
	return returnDepth_;
}

// Java (:120-166).
bool HeavyBoomerang::CircleBack::act() {
	if (returnDepth_ == Dungeon::depth && returnBranch_ == Dungeon::branch) {
		left_--;
		if (left_ <= 0) {
			if (Dungeon::level == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"HeavyBoomerang$CircleBack::act: Dungeon.level is null "
					"(Java NPE'd at Dungeon.level.trueDistance, "
					"HeavyBoomerang.java:159)");
			}
			actors::Char* const returnTarget =
				actors::Actor::findChar(returnPos_);
			actors::Char* const targetChar = target;

			// Java recycles a MissileSprite and fades it in with an
			// AlphaTweener; both are VFX. The callback body runs inline (the
			// Sword::cleaveAbility precedent).
			detach();
			boomerang_->circlingBack = true;
			if (returnTarget == targetChar) {
				if (!boomerang_->spawnedForEffect) {
					actors::hero::Hero* const heroTarget =
						targetChar != nullptr ? targetChar->asHero()
						                      : nullptr;
					if (heroTarget == nullptr ||
					    !boomerang_->doPickUp(heroTarget, heroTarget->pos)) {
						Dungeon::level->drop(boomerang_, returnPos_);
					}
				}
			} else if (returnTarget != nullptr) {
				if (targetChar == nullptr) {
					// Java: ((Hero)target).shoot(...) with target null.
					spd::throwJavaException(
						"NullPointerException",
						"HeavyBoomerang$CircleBack::act: target is null "
						"(Java NPE'd at ((Hero)target).shoot, "
						"HeavyBoomerang.java:144)");
				}
				actors::hero::Hero* const heroTarget = targetChar->asHero();
				if (heroTarget == nullptr) {
					// Java's blind (Hero) cast.
					spd::throwJavaException(
						"ClassCastException",
						"HeavyBoomerang$CircleBack::act: %s cannot be cast "
						"to Hero",
						targetChar->javaClassName());
				}
				if (heroTarget->shoot(returnTarget, boomerang_.get())) {
					boomerang_->decrementDurability();
				}
				if (!boomerang_->spawnedForEffect &&
				    boomerang_->durability > 0) {
					Dungeon::level->drop(boomerang_, returnPos_);
				}
			} else if (!boomerang_->spawnedForEffect) {
				Dungeon::level->drop(boomerang_, returnPos_);
			}
			boomerang_->circlingBack = false;
			next();
			return false;
		}
	}
	spend(TICK);
	return true;
}

// Java (:174-182). Key order verbatim.
void HeavyBoomerang::CircleBack::storeInBundle(spd::Bundle& bundle) const {
	actors::buffs::Buff::storeInBundle(bundle);
	bundle.putBundlable(BOOMERANG, boomerang_.get());
	bundle.putInt(THROWN_POS, thrownPos_);
	bundle.putInt(RETURN_POS, returnPos_);
	bundle.putInt(RETURN_DEPTH, returnDepth_);
	bundle.putInt(RETURN_BRANCH, returnBranch_);
}

// Java (:184-192).
void HeavyBoomerang::CircleBack::restoreFromBundle(spd::Bundle& bundle) {
	actors::buffs::Buff::restoreFromBundle(bundle);

	spd::Bundlable* const raw = bundle.get(BOOMERANG);
	if (raw == nullptr) {
		// A missing key is Java's null.
		boomerang_ = nullptr;
	} else if (std::strcmp(raw->javaClassName(), kName) != 0) {
		// Java's blind (HeavyBoomerang) cast; HeavyBoomerang has no
		// subclasses in the Java tree, so the exact-name check is the cast.
		spd::throwJavaException(
			"ClassCastException",
			"HeavyBoomerang$CircleBack::restoreFromBundle: %s cannot be cast "
			"to HeavyBoomerang",
			raw->javaClassName());
	} else {
		items::Item* const asItem = static_cast<items::Item*>(raw);
		boomerang_ = spd::Ref<HeavyBoomerang>(
			static_cast<HeavyBoomerang*>(asItem));
	}

	thrownPos_ = bundle.getInt(THROWN_POS);
	returnPos_ = bundle.getInt(RETURN_POS);
	returnDepth_ = bundle.getInt(RETURN_DEPTH);
	returnBranch_ =
		bundle.contains(RETURN_BRANCH) ? bundle.getInt(RETURN_BRANCH) : 0;
}

const char* HeavyBoomerang::CircleBack::javaClassName() const {
	return kCircleBackName;
}

bool HeavyBoomerang::CircleBack::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kCircleBackName) == 0 ||
	       actors::buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* HeavyBoomerang::CircleBack::messageClass() const {
	static const messages::MessageClass kChain{
		kCircleBackName, actors::buffs::Buff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* HeavyBoomerang::javaClassName() const {
	return kName;
}

const messages::MessageClass* HeavyBoomerang::staticMessageClass() {
	static const messages::MessageClass kHeavyBoomerangClass{
		kName, MissileWeapon::staticMessageClass()};
	return &kHeavyBoomerangClass;
}

const messages::MessageClass* HeavyBoomerang::messageClass() const {
	return staticMessageClass();
}

bool HeavyBoomerang::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MissileWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"HeavyBoomerang",
	HeavyBoomerang);
const bool kCircleBackRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"HeavyBoomerang$CircleBack",
	HeavyBoomerang::CircleBack);

}  // namespace

}  // namespace missiles
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
