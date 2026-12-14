// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.KindofMisc
// (SPN v4.0.3), implementation. KindofMisc.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KindofMisc.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

using items::unportedMethod;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.KindofMisc";
const char* const kRingName =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring";
const char* const kArtifactName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.Artifact";

}  // namespace

KindofMisc::KindofMisc() = default;

// Java (:40-170). PARTIAL -- see KindofMisc.h.
bool KindofMisc::doEquip(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"KindofMisc::doEquip: hero is null (Java NPE'd at "
			"hero.belongings, KindofMisc.java:44)");
	}

	bool equipFull = false;
	if (isInstanceOf(kArtifactName) &&
	    hero->belongings.artifact_ != nullptr &&
	    hero->belongings.misc_ != nullptr) {
		// Java (:44-54): re-arrange a ring out of the misc slot, or swap.
		unportedMethod("KindofMisc::doEquip(artifact)", "Artifact");
	} else if (isInstanceOf(kRingName) &&
	           hero->belongings.misc_ != nullptr &&
	           hero->belongings.ring_ != nullptr) {
		// Java (:55-66): re-arrange an artifact out of misc, or swap.
		if (hero->belongings.misc_->isInstanceOf(kArtifactName) &&
		    hero->belongings.artifact_ == nullptr) {
			unportedMethod("KindofMisc::doEquip(artifact rearrange)",
			               "Artifact");
		} else {
			equipFull = true;
		}
	}

	if (equipFull) {
		// Java (:68-133): the three-slot swap window.
		unportedMethod("KindofMisc::doEquip(swap window)",
		               "GameScene, WndOptions, the quickslot and the Bag");
	}

	// Java (:137-144): Holy Intuition. The talent table is ported; the
	// GLog message is not (it is the only unported piece of this branch).
	if (hero->heroClass != actors::hero::HeroClass::CLERIC &&
	    hero->hasTalent(actors::hero::Talent::HOLY_INTUITION) &&
	    cursed && !cursedKnown &&
	    com::watabou::utils::Random::Int(20) <
	        1 + 2 * hero->pointsInTalent(
	                actors::hero::Talent::HOLY_INTUITION)) {
		cursedKnown = true;
		// GLog.p(Messages.get(this, "curse_detected")) -- unported message log.
		return false;
	}

	// Java (:146-152): slot assignment. Artifact is unported; Ring is the
	// one ported subclass.
	if (isInstanceOf(kArtifactName)) {
		unportedMethod("KindofMisc::doEquip(artifact slot)", "Artifact");
	} else if (isInstanceOf(kRingName)) {
		const spd::Ref<KindofMisc> self =
			std::static_pointer_cast<KindofMisc>(selfRef());
		if (hero->belongings.ring_ == nullptr) {
			hero->belongings.ring_ = std::static_pointer_cast<rings::Ring>(self);
		} else {
			hero->belongings.misc_ = self;
		}
	}

	// Java (:154-166): detach(backpack), Talent.onItemEquipped, activate,
	// cursedKnown, equipCursed, spendAndNext.
	unportedMethod("KindofMisc::doEquip(detach and activate)",
	               "Bag (belongings.backpack), Talent's item hooks, GLog and "
	               "EquipableItem::equipCursed");
}

// Java (:172-191).
bool KindofMisc::doUnequip(actors::hero::Hero* hero, bool collect,
                          bool single) {
	if (EquipableItem::doUnequip(hero, collect, single)) {
		if (hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"KindofMisc::doUnequip: hero is null (Java NPE'd at "
				"hero.belongings, KindofMisc.java:176)");
		}
		if (hero->belongings.artifact_ != nullptr) {
			unportedMethod("KindofMisc::doUnequip(artifact)", "Artifact");
		} else if (hero->belongings.misc_ != nullptr &&
		           hero->belongings.misc_.get() == this) {
			hero->belongings.misc_ = nullptr;
		} else if (hero->belongings.ring_ != nullptr &&
		           hero->belongings.ring_.get() == this) {
			hero->belongings.ring_ = nullptr;
		}
		return true;
	}
	return false;
}

// Java (:193-198). The artifact slot is compared through a refusal: Artifact
// is unported and its type is incomplete here.
bool KindofMisc::isEquipped(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		return false;
	}
	if (hero->belongings.artifact_ != nullptr) {
		unportedMethod("KindofMisc::isEquipped(artifact)", "Artifact");
	}
	return (hero->belongings.misc_ != nullptr &&
	        hero->belongings.misc_.get() == this) ||
	       (hero->belongings.ring_ != nullptr &&
	        hero->belongings.ring_.get() == this);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* KindofMisc::javaClassName() const {
	return kName;
}

const messages::MessageClass* KindofMisc::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kEquipableClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem",
		&kItemClass};
	static const messages::MessageClass kKindofMiscClass{
		kName, &kEquipableClass};
	return &kKindofMiscClass;
}

const messages::MessageClass* KindofMisc::messageClass() const {
	return staticMessageClass();
}

bool KindofMisc::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       EquipableItem::isInstanceOf(javaClassName);
}

// Deliberately NOT registered: Java's KindofMisc is abstract and is never
// instantiated or saved. doEquip() is implemented here (with stubs) only
// because Ring inherits it; Ring itself is the registered class.

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
