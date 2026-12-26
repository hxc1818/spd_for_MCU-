// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// PotionOfHealing (SPN v4.0.3), implementation. PotionOfHealing.h owns the
// port's scope and the stub policy.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHealing.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Bleeding.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Cripple.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Drowsy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Healing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Poison.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Slow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Vertigo.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Vulnerable.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Weakness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfHealing";
const char* const kHealing =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Healing";
const char* const kPoison =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Poison";
const char* const kCripple =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple";
const char* const kWeakness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Weakness";
const char* const kVulnerable =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Vulnerable";
const char* const kBleeding =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bleeding";
const char* const kBlindness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
const char* const kDrowsy =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Drowsy";
const char* const kSlow =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Slow";
const char* const kVertigo =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Vertigo";

// Every buff above is reached only through the registry (Buff::affect /
// Buff::detach) and a template, so these never-invoked thunks keep their
// translation units (and registrations) in the link. The volatile reads below
// stop the optimiser from dropping them.
spd::Ref<actors::buffs::Healing> (*volatile const kLinkHealing)() = []() {
	return spd::makeRef<actors::buffs::Healing>();
};
spd::Ref<actors::buffs::Poison> (*volatile const kLinkPoison)() = []() {
	return spd::makeRef<actors::buffs::Poison>();
};
spd::Ref<actors::buffs::Cripple> (*volatile const kLinkCripple)() = []() {
	return spd::makeRef<actors::buffs::Cripple>();
};
spd::Ref<actors::buffs::Weakness> (*volatile const kLinkWeakness)() = []() {
	return spd::makeRef<actors::buffs::Weakness>();
};
spd::Ref<actors::buffs::Vulnerable> (*volatile const kLinkVulnerable)() = []() {
	return spd::makeRef<actors::buffs::Vulnerable>();
};
spd::Ref<actors::buffs::Bleeding> (*volatile const kLinkBleeding)() = []() {
	return spd::makeRef<actors::buffs::Bleeding>();
};
spd::Ref<actors::buffs::Blindness> (*volatile const kLinkBlindness)() = []() {
	return spd::makeRef<actors::buffs::Blindness>();
};
spd::Ref<actors::buffs::Drowsy> (*volatile const kLinkDrowsy)() = []() {
	return spd::makeRef<actors::buffs::Drowsy>();
};
spd::Ref<actors::buffs::Slow> (*volatile const kLinkSlow)() = []() {
	return spd::makeRef<actors::buffs::Slow>();
};
spd::Ref<actors::buffs::Vertigo> (*volatile const kLinkVertigo)() = []() {
	return spd::makeRef<actors::buffs::Vertigo>();
};

// Buff statics take a Ref<Char> because Char is Ref-owned. A Char without a
// shared owner cannot yield one (shared_from_this would terminate), so refuse
// first -- the FrostBomb.cpp convention.
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"PotionOfHealing: %s has no shared owner, so the Buff statics "
			"cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java (:45-49): icon = ItemSpriteSheet.Icons.POTION_HEALING -- an unported
// asset id, so image keeps its base default (the Dagger policy).
PotionOfHealing::PotionOfHealing() {
	icon = sprites::ItemSpriteSheet::Icons::POTION_HEALING;
	bones = true;
}

// Java (:52-56).
void PotionOfHealing::apply(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"PotionOfHealing::apply: hero is null (Java NPE'd at hero.HT, "
			"PotionOfHealing.java:64)");
	}
	identify(true);
	cure(*hero);
	heal(*hero);
}

// Java (:58-69).
void PotionOfHealing::heal(actors::Char& ch) {
	if (Dungeon::hero.get() == &ch &&
	    Dungeon::isChallenged(Challenges::NO_HEALING)) {
		pharmacophobiaProc(static_cast<actors::hero::Hero&>(ch));
	} else {
		// starts out healing 30 hp, equalizes with hero health total at
		// level 11
		(void)kLinkHealing;
		const spd::Ref<actors::buffs::Healing> healing =
			actors::buffs::Buff::affect<actors::buffs::Healing>(refOf(ch),
			                                                   kHealing);
		// Java passes applyVialEffect=true (:64). That branch only reads
		// VialOfBlood, the unported trinket: with no vial its multiplier is 1
		// and its limiting level is -1, so `false` is Java's exact result in
		// this build (see Healing::setHeal).
		healing->setHeal(
			static_cast<int>(0.8f * static_cast<float>(ch.HT) + 14.0f), 0.25f,
			0, false);
		if (Dungeon::hero.get() == &ch) {
			utils::GLog::p(
				messages::Messages::get(staticMessageClass(), "heal"));
		}
	}
}

// Java (:71-74): harms the hero for ~40% of their max HP in poison.
void PotionOfHealing::pharmacophobiaProc(actors::hero::Hero& hero) {
	(void)kLinkPoison;
	const spd::Ref<actors::buffs::Poison> poison =
		actors::buffs::Buff::affect<actors::buffs::Poison>(refOf(hero),
		                                                  kPoison);
	poison->set(static_cast<float>(4 + hero.lvl / 2));
}

// Java (:76-86).
void PotionOfHealing::cure(actors::Char& ch) {
	const spd::Ref<actors::Char> target = refOf(ch);
	(void)kLinkPoison;
	(void)kLinkCripple;
	(void)kLinkWeakness;
	(void)kLinkVulnerable;
	(void)kLinkBleeding;
	(void)kLinkBlindness;
	(void)kLinkDrowsy;
	(void)kLinkSlow;
	(void)kLinkVertigo;
	actors::buffs::Buff::detach(target, kPoison);
	actors::buffs::Buff::detach(target, kCripple);
	actors::buffs::Buff::detach(target, kWeakness);
	actors::buffs::Buff::detach(target, kVulnerable);
	actors::buffs::Buff::detach(target, kBleeding);
	actors::buffs::Buff::detach(target, kBlindness);
	actors::buffs::Buff::detach(target, kDrowsy);
	actors::buffs::Buff::detach(target, kSlow);
	actors::buffs::Buff::detach(target, kVertigo);
}

// Java (:89-91).
int PotionOfHealing::value() {
	return isKnown() ? 30 * quantity() : Potion::value();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* PotionOfHealing::javaClassName() const {
	return kName;
}

const messages::MessageClass* PotionOfHealing::staticMessageClass() {
	static const messages::MessageClass kPotionOfHealingClass{
		kName, Potion::staticMessageClass()};
	return &kPotionOfHealingClass;
}

const messages::MessageClass* PotionOfHealing::messageClass() const {
	return staticMessageClass();
}

bool PotionOfHealing::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Potion::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredPotionOfHealing = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfHealing",
	PotionOfHealing);

}  // namespace

}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
