// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.spells.
// WildEnergy (SPN v4.0.3), implementation. WildEnergy.h owns the port's
// scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/WildEnergy.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ArtifactRecharge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Recharging.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRecharging.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/CursedWand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/utils/Callback.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace spells {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.WildEnergy";
const char* const kRecharging =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Recharging";
const char* const kArtifactRecharge =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ArtifactRecharge";
const char* const kWandCharger =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand$Charger";

// Linker anchors: affectTarget() names the buffs through affect<T>() and
// dotted strings only, so a static archive could drop their TUs and
// registrations. The never-invoked thunks keep them; the volatile reads in
// affectTarget() keep the thunks.
spd::Ref<actors::buffs::Recharging> (*volatile const kLinkRecharging)() = []() {
	return spd::makeRef<actors::buffs::Recharging>();
};
spd::Ref<actors::buffs::ArtifactRecharge>
	(*volatile const kLinkArtifactRecharge)() = []() {
		return spd::makeRef<actors::buffs::ArtifactRecharge>();
	};

// Java's `this` for a Char is a GC reference; the port passes the shared
// reference (Drowsy.cpp's requireCharRef, same shape).
spd::Ref<actors::Char> requireCharRef(actors::Char& ch, const char* where) {
	spd::Ref<actors::Char> ref = ch.weak_from_this().lock();
	if (!ref) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: unmanaged Char (%s); Buff::affect needs the shared reference "
			"Java's GC always had",
			where, ch.javaClassName());
	}
	return ref;
}

// Java's hero.belongings.charge(1f): Belongings is not a source file of its
// own here, but its Java body only calls gainCharge() on every attached
// Wand.Charger, all of which are ported.
void chargeBelongings(actors::hero::Hero& hero) {
	for (const spd::Ref<actors::buffs::Buff>& buff : hero.buffs(kWandCharger)) {
		static_cast<wands::Wand::Charger&>(*buff).gainCharge(1.0f);
	}
}

}  // namespace

// Java's instance initializer (:33-39).
WildEnergy::WildEnergy() {
	image_ = sprites::ItemSpriteSheet::WILD_ENERGY;
	usesTargeting = true;
	// Recipe.OUT_QUANTITY -- the nested Recipe is unported; its constant is 5.
	talentChance = 1.0f / 5.0f;
}

// Java (:42-45): CursedWand.cursedZap(this, curUser, bolt, callback).
void WildEnergy::fx(mechanics::Ballistica& bolt) {
	// The base seam runs fx() then affectTarget() itself (TargetedSpell), so
	// the callback cursedZap would chain into affectTarget is a no-op here.
	class NoOpCallback : public com::watabou::utils::Callback {
	public:
		void call() override {}
	};
	const spd::Ref<com::watabou::utils::Callback> callback =
		spd::makeRef<NoOpCallback>();
	wands::CursedWand::cursedZap(this, curUser, bolt, callback);
}

// Java (:48-62).
void WildEnergy::affectTarget(mechanics::Ballistica& bolt,
                              actors::hero::Hero& hero) {
	(void)bolt;
	// Sample LIGHTNING/CHARGEUP -- audio.
	scrolls::ScrollOfRecharging::charge(hero);
	// SpellSprite.show(hero, SpellSprite.CHARGE) -- VFX.

	chargeBelongings(hero);
	actors::buffs::ArtifactRecharge::chargeArtifacts(hero, 4.0f);

	(void)kLinkRecharging;
	(void)kLinkArtifactRecharge;
	actors::buffs::Buff::affect<actors::buffs::Recharging>(
		requireCharRef(hero, "WildEnergy::affectTarget"), kRecharging, 8.0f);
	actors::buffs::Buff::affect<actors::buffs::ArtifactRecharge>(
		requireCharRef(hero, "WildEnergy::affectTarget"), kArtifactRecharge)
		->extend(8)
		.ignoreHornOfPlenty = false;

	onSpellused();
}

// Java (:64-68).
int WildEnergy::value() {
	return static_cast<int>(60 * (quantity() / 5.0f));
}

// Java (:70-72).
int WildEnergy::energyVal() {
	return static_cast<int>(12 * (quantity() / 5.0f));
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* WildEnergy::javaClassName() const {
	return kName;
}

const messages::MessageClass* WildEnergy::staticMessageClass() {
	static const messages::MessageClass kWildEnergyClass{
		kName, TargetedSpell::staticMessageClass()};
	return &kWildEnergyClass;
}

const messages::MessageClass* WildEnergy::messageClass() const {
	return staticMessageClass();
}

bool WildEnergy::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       TargetedSpell::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredWildEnergy = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.WildEnergy",
	WildEnergy);

}  // namespace

}  // namespace spells
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
