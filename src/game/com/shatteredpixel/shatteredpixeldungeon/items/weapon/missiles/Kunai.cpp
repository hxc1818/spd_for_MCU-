// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.Kunai (SPN v4.0.3), implementation. Kunai.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/Kunai.h"

#include <cstring>
#include <memory>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Momentum.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.Kunai";
const char* const kMomentumName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Momentum";

}  // namespace

// Java (:34-41). image_/hitSound_ are unported asset ids (see Kunai.h); the
// rest of the block is real data.
Kunai::Kunai() {
	image_ = sprites::ItemSpriteSheet::KUNAI;
	hitSoundPitch = 1.1f;
	tier = 3;
	baseUses = 8.0f;
}

// Java (:43-47): 12 base, down from 15; scaling unchanged.
int Kunai::max(int32_t lvl) {
	return 4 * tier + tier * lvl;
}

// Java (:49-71).
int Kunai::damageRoll(actors::Char* owner) {
	actors::hero::Hero* const hero =
		owner != nullptr ? owner->asHero() : nullptr;
	if (hero != nullptr) {
		actors::Char* const enemy = hero->attackTarget();
		actors::mobs::Mob* const mob =
			enemy != nullptr ? enemy->asMob() : nullptr;
		if (mob != nullptr && mob->surprisedBy(hero)) {
			// Deals 60% toward max to max on surprise, instead of min to max.
			const int diff = max() - min();
			int damage = augment.damageFactor(
				actors::hero::Hero::heroDamageIntRange(
					min() + spd::Math::round(static_cast<float>(diff) * 0.6f),
					max()));
			const int exStr = hero->STR() - STRReq();
			if (exStr > 0) {
				damage += actors::hero::Hero::heroDamageIntRange(0, exStr);
			}
			const spd::Ref<actors::buffs::Momentum> momentum =
				std::static_pointer_cast<actors::buffs::Momentum>(
					owner->buff(kMomentumName));
			if (momentum != nullptr && momentum->freerunning()) {
				damage = spd::Math::round(
					static_cast<float>(damage) *
					(1.0f + 0.15f *
					         static_cast<float>(hero->pointsInTalent(
					             actors::hero::Talent::PROJECTILE_MOMENTUM))));
			}
			return damage;
		}
	}
	return MissileWeapon::damageRoll(owner);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Kunai::javaClassName() const {
	return kName;
}

const messages::MessageClass* Kunai::staticMessageClass() {
	static const messages::MessageClass kKunaiClass{
		kName, MissileWeapon::staticMessageClass()};
	return &kKunaiClass;
}

const messages::MessageClass* Kunai::messageClass() const {
	return staticMessageClass();
}

bool Kunai::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MissileWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.Kunai",
	Kunai);

}  // namespace

}  // namespace missiles
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
