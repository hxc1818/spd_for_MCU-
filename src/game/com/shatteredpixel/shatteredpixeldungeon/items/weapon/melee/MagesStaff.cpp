// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.MagesStaff (SPN v4.0.3), implementation. MagesStaff.h owns the port's
// scope, its refusals and its reductions.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MagesStaff.h"

#include <algorithm>
#include <cstring>
#include <memory>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/CounterBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/Bag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/noosa/particles/Emitter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace melee {

using items::unportedMethod;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MagesStaff";

// Buff classes the Java body names. Both trackers ARE ported (Talent.h), so
// the tests below are exact; the names are still the -fno-rtti identity.
const char* const kWandPreservationCounterName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"WandPreservationCounter";
const char* const kEmpoweredStrikeTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"EmpoweredStrikeTracker";

// WandOfDisintegration is a generated, ported wand; its identity is the JVM
// binary name (Item.h's -fno-rtti rule).
const char* const kWandOfDisintegrationName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfDisintegration";

// Java (:374): private static final String WAND = "wand";
const char* const WAND = "wand";

}  // namespace

// ---------------------------------------------------------------------------
// Construction (:71-102).
// ---------------------------------------------------------------------------

// Java's instance initializer (:71-83). image = ItemSpriteSheet.MAGES_STAFF
// and hitSound = Assets.Sounds.HIT are unported asset constants; image_ keeps
// Item's default and hitSound_ keeps KindOfWeapon's empty string.
MagesStaff::MagesStaff() {
	hitSoundPitch = 1.1f;

	tier = 1;

	defaultAction_ = spd::String(AC_ZAP);
	usesTargeting = true;

	unique = true;
	bones = false;
}

// Java (:95-102).
MagesStaff::MagesStaff(spd::Ref<wands::Wand> newWand) : MagesStaff() {
	if (newWand == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MagesStaff::MagesStaff(Wand): wand is null (Java NPE'd at "
			"wand.identify, MagesStaff.java:97)");
	}
	// Java calls the no-arg identify(), which is identify(true) and does the
	// Hero/Catalog/Statistics discovery bookkeeping. Those are unported here,
	// so identify(false) does the fully ported part: it sets levelKnown,
	// cursedKnown and curChargeKnown without touching the hero.
	newWand->identify(false);
	newWand->cursed = false;
	wand = newWand;
	updateWand(false);
	newWand->curCharges = newWand->maxCharges;
}

// Java (:89-93): 6 base damage (down from 10), scaling unaffected.
int MagesStaff::max(int32_t lvl) {
	return spd::Math::round(3.0f * static_cast<float>(tier + 1)) +
	       lvl * (tier + 1);
}

// ---------------------------------------------------------------------------
// Actions and targeting (:104-132).
// ---------------------------------------------------------------------------

// Java (:104-112).
spd::ArrayList<spd::String> MagesStaff::actions(actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = MeleeWeapon::actions(hero);
	actions.add(spd::String(AC_IMBUE));
	if (wand != nullptr && wand->curCharges > 0) {
		actions.add(spd::String(AC_ZAP));
	}
	return actions;
}

// Java (:114-117).
spd::String MagesStaff::defaultAction() {
	return spd::String(AC_ZAP);
}

// Java (:119-123). MeleeWeapon::activate refuses a Hero (its Charger branch is
// unported), so the applyWandChargeBuff tail is only reachable for a non-Hero.
void MagesStaff::activate(actors::Char* ch) {
	MeleeWeapon::activate(ch);
	applyWandChargeBuff(ch);
}

// Java (:125-132). With a wand this dispatches into Wand::targetingPos, which
// is the ported Ballistica stub; without one it is MeleeWeapon's dst.
int32_t MagesStaff::targetingPos(actors::hero::Hero* user, int32_t dst) {
	if (wand != nullptr) {
		return wand->targetingPos(user, dst);
	}
	return MeleeWeapon::targetingPos(user, dst);
}

// Java (:134-155).
void MagesStaff::execute(actors::hero::Hero* hero, const spd::String& action) {
	MeleeWeapon::execute(hero, action);

	if (action.equals(AC_IMBUE)) {
		curUser = hero;
		// GameScene.selectItem(itemSelector) -- the scene selector and the
		// anonymous WndBag.ItemSelector are unported.
		unportedMethod("MagesStaff::execute(IMBUE)",
		               "GameScene.selectItem and WndBag::ItemSelector");

	} else if (action.equals(AC_ZAP)) {
		if (wand == nullptr) {
			// GameScene.show(new WndUseItem(null, this));
			unportedMethod("MagesStaff::execute(ZAP)",
			               "GameScene.show and WndUseItem");
			return;
		}

		if (cursed || hasCurseEnchant()) {
			wand->cursed = true;
		} else {
			wand->cursed = false;
		}
		wand->execute(hero, spd::String(AC_ZAP));
	}
}

// Java (:157-164). HIDES Item::buffedVisiblyUpgraded (non-virtual in the port).
int MagesStaff::buffedVisiblyUpgraded() {
	if (wand != nullptr) {
		return std::max(Item::buffedVisiblyUpgraded(),
		                wand->buffedVisiblyUpgraded());
	}
	return Item::buffedVisiblyUpgraded();
}

// ---------------------------------------------------------------------------
// Combat hooks (:166-220).
// ---------------------------------------------------------------------------

// Java (:166-192). The MagesStaff-specific lines are real; both unported
// effects are loud guards and super.proc() is Weapon's stub.
int MagesStaff::proc(actors::Char* attacker, actors::Char* defender,
                     int damage) {
	if (attacker == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MagesStaff::proc: attacker is null (Java NPE'd at attacker.buff, "
			"MagesStaff.java:173)");
	}

	actors::hero::Hero* const hero = attacker->asHero();
	if (hero != nullptr &&
	    hero->hasTalent(actors::hero::Talent::MYSTICAL_CHARGE)) {
		// ArtifactRecharge.chargeArtifacts(hero,
		//     hero.pointsInTalent(Talent.MYSTICAL_CHARGE)/2f);
		unportedMethod("MagesStaff::proc(MYSTICAL_CHARGE)", "ArtifactRecharge");
	}

	const spd::Ref<actors::buffs::Buff> empoweredBuff =
		attacker->buff(kEmpoweredStrikeTrackerName);
	const spd::Ref<actors::hero::talent::EmpoweredStrikeTracker>
		empoweredStrike =
			empoweredBuff != nullptr
				? std::static_pointer_cast<
					  actors::hero::talent::EmpoweredStrikeTracker>(
					  empoweredBuff)
				: nullptr;
	if (empoweredStrike != nullptr) {
		if (Dungeon::hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"MagesStaff::proc: Dungeon.hero is null (Java NPE'd at "
				"Dungeon.hero.pointsInTalent, MagesStaff.java:175)");
		}
		damage = spd::Math::round(
			static_cast<float>(damage) *
			(1.0f + static_cast<float>(Dungeon::hero->pointsInTalent(
						   actors::hero::Talent::EMPOWERED_STRIKE)) /
						6.0f));
	}

	if (wand != nullptr && hero != nullptr &&
	    hero->subClass == actors::hero::HeroSubClass::BATTLEMAGE) {
		if (wand->curCharges < wand->maxCharges) wand->partialCharge += 0.5f;
		// ScrollOfRecharging.charge(hero) -- unported gameplay effect.
		unportedMethod("MagesStaff::proc(BATTLEMAGE)", "ScrollOfRecharging");
		wand->onHit(attacker, defender, damage);
	}

	if (empoweredStrike != nullptr) {
		if (!empoweredStrike->delayedDetach) empoweredStrike->detach();
		// Sample.INSTANCE.play(Assets.Sounds.HIT_STRONG, ...) -- audio is
		// unported, and `defender instanceof Mob` has no RTTI seam on Char
		// (the gap ThrowingKnife documents); the branch only plays a sound.
	}
	return Weapon::proc(attacker, defender, damage);
}

// Java (:194-203). super.reachFactor() refuses a Hero (RingOfForce/AscendedForm
// are unported), so the Battlemage bonus below is a documented prefix.
int MagesStaff::reachFactor(actors::Char* owner) {
	int reach = Weapon::reachFactor(owner);
	actors::hero::Hero* const hero =
		owner != nullptr ? owner->asHero() : nullptr;
	if (hero != nullptr && wand != nullptr &&
	    wand->isInstanceOf(kWandOfDisintegrationName) &&
	    hero->subClass == actors::hero::HeroSubClass::BATTLEMAGE) {
		reach += spd::Math::round(wands::Wand::procChanceMultiplier(*owner));
	}
	return reach;
}

// Java (:205-215). super.collect() is Weapon's, which reaches Item's loud stub.
bool MagesStaff::collect(bags::Bag* container) {
	if (Weapon::collect(container)) {
		if (container->owner != nullptr) {
			applyWandChargeBuff(container->owner);
		}
		return true;
	}
	return false;
}

// Java (:217-220). Note the Java override does NOT call super.onDetach().
void MagesStaff::onDetach() {
	if (wand != nullptr) wand->stopCharging();
}

// ---------------------------------------------------------------------------
// Wand coupling (:222-329).
// ---------------------------------------------------------------------------

// Java (:222-280).
Item& MagesStaff::imbueWand(spd::Ref<wands::Wand> newWand,
                            actors::Char* owner) {
	const int oldStaffcharges = wand != nullptr ? wand->curCharges : 0;

	if (owner == Dungeon::hero.get() && wand != nullptr) {
		if (Dungeon::hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"MagesStaff::imbueWand: Dungeon.hero is null (Java NPE'd at "
				"Dungeon.hero.hasTalent, MagesStaff.java:226)");
		}
		if (Dungeon::hero->hasTalent(
		        actors::hero::Talent::WAND_PRESERVATION)) {
			const spd::Ref<actors::hero::talent::WandPreservationCounter>
				counter =
					actors::buffs::Buff::affect<
						actors::hero::talent::WandPreservationCounter>(
						Dungeon::hero, kWandPreservationCounterName);
			if (counter->count() == 0) {
				counter->countUp(1);
				wand->level(0);
				// Wand::collect(Bag) hides Item's no-arg collect(); the
				// base-typed call names the Java overload MagesStaff uses.
				if (!static_cast<Item*>(wand.get())->collect()) {
					if (Dungeon::level == nullptr) {
						spd::throwJavaException(
							"NullPointerException",
							"MagesStaff::imbueWand: Dungeon.level is null "
							"(Java NPE'd at Dungeon.level.drop, "
							"MagesStaff.java:232)");
					}
					Dungeon::level->drop(wand, owner->pos);
				}
				// GLog.newLine(); GLog.p(Messages.get(this, "preserved"));
				// -- the message log is unported.
			}
		}
	}

	wand = nullptr;

	newWand->resinBonus = 0;
	newWand->updateLevel();

	// syncs the level of the two items.
	int targetLevel = std::max(trueLevel(), newWand->trueLevel());

	// if the staff's level is being overridden by the wand, preserve 1 upgrade
	if (newWand->trueLevel() >= trueLevel() && trueLevel() > 0) {
		targetLevel++;
	}

	level(targetLevel);
	wand = newWand;
	newWand->levelKnown = newWand->curChargeKnown = true;
	updateWand(false);
	newWand->curCharges =
		std::min(newWand->maxCharges, newWand->curCharges + oldStaffcharges);
	if (owner != nullptr) {
		applyWandChargeBuff(owner);
	} else if (Dungeon::hero != nullptr &&
	           Dungeon::hero->belongings.contains(this)) {
		applyWandChargeBuff(Dungeon::hero.get());
	}

	if (newWand->cursed && (!cursed || !hasCurseEnchant())) {
		EquipableItem::equipCursed(Dungeon::hero.get());
		cursed = cursedKnown = true;
		enchant(Enchantment::randomCurse());
	}

	// This is necessary to reset any particles.
	// FIXME this is gross, should implement a better way to fully reset
	// quickslot visuals
	const int slot = Dungeon::quickslot.getSlot(selfRef());
	if (slot != -1) {
		Dungeon::quickslot.clearSlot(slot);
		updateQuickslot();
		Dungeon::quickslot.setSlot(slot, selfRef());
		updateQuickslot();
	}

	// Badges.validateItemLevelAquired(this) -- Badges is unported; it only
	// records an achievement.

	return *this;
}

// Java (:282-284).
void MagesStaff::gainCharge(float amt) {
	gainCharge(amt, false);
}

// Java (:286-290).
void MagesStaff::gainCharge(float amt, bool overcharge) {
	if (wand != nullptr) {
		wand->gainCharge(amt, overcharge);
	}
}

// Java (:292-296).
void MagesStaff::applyWandChargeBuff(actors::Char* owner) {
	if (wand != nullptr) {
		wand->charge(owner, STAFF_SCALE_FACTOR);
	}
}

// Java (:298-300). Class<? extends Wand> becomes the MessageClass identity;
// see the header's return-type note.
const messages::MessageClass* MagesStaff::wandClass() const {
	return wand != nullptr ? wand->messageClass() : nullptr;
}

// Java (:302-309).
Item& MagesStaff::upgrade(bool enchant) {
	Weapon::upgrade(enchant);
	updateWand(true);
	return *this;
}

// Java (:311-318).
Item& MagesStaff::degrade() {
	Item::degrade();
	updateWand(false);
	return *this;
}

// Java (:320-329).
void MagesStaff::updateWand(bool levelled) {
	if (wand != nullptr) {
		const int curCharges = wand->curCharges;
		wand->level(level());
		// gives the wand one additional max charge
		wand->maxCharges = std::min(wand->maxCharges + 1, 10);
		wand->curCharges =
			std::min(curCharges + (levelled ? 1 : 0), wand->maxCharges);
		updateQuickslot();
	}
}

// ---------------------------------------------------------------------------
// Text and save (:331-394).
// ---------------------------------------------------------------------------

// Java (:331-335).
spd::String MagesStaff::status() {
	if (wand == nullptr) return MeleeWeapon::status();
	return wand->status();
}

// Java (:337-345).
spd::String MagesStaff::name() {
	if (wand == nullptr) {
		return Weapon::name();
	}
	const spd::String name =
		messages::Messages::get(wand->messageClass(), "staff_name");
	if (enchantment != nullptr &&
	    (cursedKnown || !enchantment->curse())) {
		return enchantment->name(name);
	}
	return name;
}

// Java (:347-362). The Battlemage suffix is guarded on Dungeon.hero: the
// headless core usually has none, and the suffix is description-only (Java
// dereferences it unconditionally at :356).
spd::String MagesStaff::info() {
	spd::String info = MeleeWeapon::info();

	if (wand != nullptr) {
		info = info + "\n\n" +
		       messages::Messages::get(
				   messageClass(), "has_wand",
				   messages::Messages::get(wand->messageClass(), "name"));
		if ((!cursed && !hasCurseEnchant()) || !cursedKnown) {
			info = info + " " + wand->statsDesc();
		} else {
			info = info + " " +
			       messages::Messages::get(messageClass(), "cursed_wand");
		}

		if (Dungeon::hero != nullptr &&
		    Dungeon::hero->subClass ==
			    actors::hero::HeroSubClass::BATTLEMAGE) {
			info = info + "\n\n" +
			       messages::Messages::get(wand->messageClass(),
			                               "bmage_desc");
		}
	}

	return info;
}

// Java (:365-372). The Emitter is real and positioned exactly; the factory is
// the seam: StaffParticleFactory spawns StaffParticle, whose reset() calls
// wand.staffFx(this), and Wand::staffFx() takes no particle in the port
// (items/wands/Wand.h is outside this lane).
watabou::noosa::particles::Emitter* MagesStaff::emitter() {
	if (wand == nullptr) return nullptr;
	watabou::noosa::particles::Emitter* const emitter =
		new watabou::noosa::particles::Emitter();
	emitter->pos(12.5f, 3);
	emitter->fillTarget = false;
	// TODO(Wave 50 lane C): emitter->pour(StaffParticleFactory, 0.1f) --
	// needs Wand::staffFx(MagesStaff::StaffParticle) in items/wands/Wand.h.
	return emitter;
}

// Java (:396-403). HIDES Weapon::enchant (non-virtual in the port).
Weapon& MagesStaff::enchant(spd::Ref<Enchantment> ench) {
	if (curseInfusionBonus && (ench == nullptr || !ench->curse())) {
		curseInfusionBonus = false;
		updateWand(false);
	}
	return Weapon::enchant(ench);
}

// Java (:374-389).
void MagesStaff::storeInBundle(spd::Bundle& bundle) const {
	MeleeWeapon::storeInBundle(bundle);
	bundle.putBundlable(WAND, wand.get());
}

void MagesStaff::restoreFromBundle(spd::Bundle& bundle) {
	MeleeWeapon::restoreFromBundle(bundle);
	spd::Bundlable* const raw = bundle.get(WAND);
	if (raw != nullptr) {
		wand = spd::Ref<wands::Wand>(static_cast<wands::Wand*>(raw));
		wand->maxCharges = std::min(wand->maxCharges + 1, 10);
	} else {
		wand = nullptr;
	}
}

// Java (:391-394).
int MagesStaff::value() {
	return 0;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* MagesStaff::javaClassName() const {
	return kName;
}

const messages::MessageClass* MagesStaff::staticMessageClass() {
	static const messages::MessageClass kMagesStaffClass{
		kName, MeleeWeapon::staticMessageClass()};
	return &kMagesStaffClass;
}

const messages::MessageClass* MagesStaff::messageClass() const {
	return staticMessageClass();
}

bool MagesStaff::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MagesStaff",
	MagesStaff);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
