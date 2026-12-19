// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.KindofMisc
// (SPN v4.0.3), implementation. KindofMisc.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KindofMisc.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/Artifact.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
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
		if (hero->belongings.misc_->isInstanceOf(kRingName) &&
		    hero->belongings.ring_ == nullptr) {
			hero->belongings.ring_ = std::static_pointer_cast<rings::Ring>(
				hero->belongings.misc_);
			hero->belongings.misc_ = nullptr;
		} else {
			equipFull = true;
		}
	} else if (isInstanceOf(kRingName) &&
	           hero->belongings.misc_ != nullptr &&
	           hero->belongings.ring_ != nullptr) {
		// Java (:55-66): re-arrange an artifact out of misc, or swap.
		if (hero->belongings.misc_->isInstanceOf(kArtifactName) &&
		    hero->belongings.artifact_ == nullptr) {
			hero->belongings.artifact_ =
				std::static_pointer_cast<artifacts::Artifact>(
					hero->belongings.misc_);
			hero->belongings.misc_ = nullptr;
		} else {
			equipFull = true;
		}
	}

	if (equipFull) {
		// Java (:68-133): the three-slot swap window.
		// TODO(Wave 60 lane C): the window needs an ItemSprite icon and the
		// quickslot dance around WndOptions; the slot bookkeeping above is
		// real. See KindofMisc.h.
		unportedMethod("KindofMisc::doEquip(swap window)",
		               "the WndOptions three-slot swap window");
	}

	// Java (:137-144): Holy Intuition. 15/25% chance.
	if (hero->heroClass != actors::hero::HeroClass::CLERIC &&
	    hero->hasTalent(actors::hero::Talent::HOLY_INTUITION) &&
	    cursed && !cursedKnown &&
	    com::watabou::utils::Random::Int(20) <
	        1 + 2 * hero->pointsInTalent(
	                actors::hero::Talent::HOLY_INTUITION)) {
		cursedKnown = true;
		utils::GLog::p(
			messages::Messages::get(messageClass(), "curse_detected"));
		return false;
	}

	// Java (:146-152): slot assignment.
	const spd::Ref<KindofMisc> self =
		std::static_pointer_cast<KindofMisc>(selfRef());
	if (isInstanceOf(kArtifactName)) {
		if (hero->belongings.artifact_ == nullptr) {
			hero->belongings.artifact_ =
				std::static_pointer_cast<artifacts::Artifact>(self);
		} else {
			hero->belongings.misc_ = self;
		}
	} else if (isInstanceOf(kRingName)) {
		if (hero->belongings.ring_ == nullptr) {
			hero->belongings.ring_ = std::static_pointer_cast<rings::Ring>(self);
		} else {
			hero->belongings.misc_ = self;
		}
	}

	// Java (:154-166).
	detach(&hero->belongings.backpack);
	actors::hero::talent::onItemEquipped(*hero, *this);
	activate(hero);

	cursedKnown = true;
	if (cursed) {
		equipCursed(hero);
		utils::GLog::n(
			messages::Messages::get(messageClass(), "equip_cursed"));
	}

	hero->spendAndNext(timeToEquip(hero));
	return true;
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
		if (hero->belongings.artifact_.get() == this) {
			hero->belongings.artifact_ = nullptr;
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

// Java (:193-198): the lost-inventory filtered accessors, in Java's order.
bool KindofMisc::isEquipped(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		return false;
	}
	return hero->belongings.artifact().get() == this ||
	       hero->belongings.misc().get() == this ||
	       hero->belongings.ring().get() == this;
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
// instantiated or saved. doEquip() is implemented here (only the swap window
// still refuses) because Ring and Artifact inherit it; those are the
// registered classes.

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
