// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.
// PotionOfShielding (SPN v4.0.3), implementation. PotionOfShielding.h owns the
// scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/PotionOfShielding.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHealing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {
namespace exotic {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
	"PotionOfShielding";
const char* const kBarrier =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Barrier";

// Barrier is reached only through the registry (Buff::affect) and this
// template, so the never-invoked thunk keeps its translation unit (and its
// registration) in the link. The volatile read in apply() stops the optimiser
// from dropping it (see Acidic.cpp's kLinkOoze).
spd::Ref<actors::buffs::Barrier> (*volatile const kLinkBarrier)() = []() {
	return spd::makeRef<actors::buffs::Barrier>();
};

// Buff::affect takes a Ref<Char> because Char is Ref-owned. A Char without a
// shared owner cannot yield one (shared_from_this would terminate), so refuse
// first -- the FrostBomb.cpp convention.
spd::Ref<actors::Char> refOf(actors::Char& ch, const char* where) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: %s has no shared owner, so Buff::affect cannot take a "
			"Ref<Char>",
			where, ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java (:41-51).
PotionOfShielding::PotionOfShielding() {
	icon = sprites::ItemSpriteSheet::Icons::POTION_SHIELDING;
}

void PotionOfShielding::apply(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"PotionOfShielding::apply: hero is null (Java NPE'd at hero.HT, "
			"PotionOfShielding.java:49)");
	}

	// Java (:43).
	identify(true);

	if (Dungeon::isChallenged(Challenges::NO_HEALING)) {
		// Java (:46): PotionOfHealing.pharmacophobiaProc(hero).
		PotionOfHealing::pharmacophobiaProc(*hero);
	} else {
		// Java (:48-50): ~75% of a potion of healing.
		(void)kLinkBarrier;
		actors::buffs::Buff::affect<actors::buffs::Barrier>(
			refOf(*hero, "PotionOfShielding::apply"), kBarrier)
			->setShield(static_cast<int>(0.6f * static_cast<float>(hero->HT) +
			                             10.0f));
		// Java (:49): hero.sprite.showStatusWithIcon(CharSprite.POSITIVE, ...,
		// FloatingText.SHIELDING) -- VFX only, and the sprite classes are
		// unported.
	}
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* PotionOfShielding::javaClassName() const {
	return kName;
}

const messages::MessageClass* PotionOfShielding::staticMessageClass() {
	static const messages::MessageClass kPotionOfShieldingClass{
		kName, ExoticPotion::staticMessageClass()};
	return &kPotionOfShieldingClass;
}

const messages::MessageClass* PotionOfShielding::messageClass() const {
	return staticMessageClass();
}

bool PotionOfShielding::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       ExoticPotion::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredPotionOfShielding = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
	"PotionOfShielding",
	PotionOfShielding);

}  // namespace

}  // namespace exotic
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
