// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.MagesStaff (SPN v4.0.3), implementation. MagesStaff.h owns the port's
// scope, its refusals and its reductions.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MagesStaff.h"

#include <algorithm>
#include <cmath>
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
#include "game/com/watabou/noosa/Gizmo.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/watabou/utils/Random.h"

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

// The wands StaffParticleFactory::lightMode() tests. Their identity is the JVM
// binary name (Item.h's -fno-rtti rule).
const char* const kWandOfDisintegrationName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfDisintegration";
const char* const kWandOfCorruptionName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfCorruption";
const char* const kWandOfCorrosionName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfCorrosion";
const char* const kWandOfRegrowthName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfRegrowth";
const char* const kWandOfLivingEarthName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfLivingEarth";

// Java (:374): private static final String WAND = "wand";
const char* const WAND = "wand";

}  // namespace

// ---------------------------------------------------------------------------
// Construction (:71-102).
// ---------------------------------------------------------------------------

// Java's instance initializer (:71-83). image = ItemSpriteSheet.MAGES_STAFF
// and hitSound = Assets.Sounds.HIT are unported asset constants; image_ keeps
// Item's default and hitSound_ keeps KindOfWeapon's empty string.
MagesStaff::MagesStaff() : staffParticleFactory(*this) {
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

// Java (:365-372).
watabou::noosa::particles::Emitter* MagesStaff::emitter() {
	if (wand == nullptr) return nullptr;
	watabou::noosa::particles::Emitter* const emitter =
		new watabou::noosa::particles::Emitter();
	emitter->pos(12.5f, 3);
	emitter->fillTarget = false;
	emitter->pour(&staffParticleFactory, 0.1f);
	return emitter;
}

// ---------------------------------------------------------------------------
// StaffParticleFactory and StaffParticle (:488-560)
// ---------------------------------------------------------------------------

using watabou::noosa::PseudoPixel;
using watabou::noosa::particles::Emitter;
using watabou::noosa::particles::PixelParticle;

// Java (:491-498). `getFirstAvailable(StaffParticle.class)` has no Class
// filter in the port (Group.h); the emitter here is the fresh one
// MagesStaff::emitter() builds and this factory is the only thing that adds to
// it, so the first available member is a StaffParticle.
void MagesStaff::StaffParticleFactory::emit(Emitter& emitter, int index,
                                            float x, float y) {
	(void)index;
	const spd::Ref<watabou::noosa::Gizmo> member = emitter.getFirstAvailable();
	StaffParticle* particle = nullptr;
	if (member != nullptr) {
		particle = static_cast<StaffParticle*>(member.get());
	} else {
		const spd::Ref<StaffParticle> fresh = spd::makeRef<StaffParticle>(*staff_);
		emitter.add(fresh);
		particle = fresh.get();
	}
	particle->reset(x, y);
}

// Java (:500-508): some particles need light mode, others don't.
bool MagesStaff::StaffParticleFactory::lightMode() const {
	const wands::Wand* const w = staff_->wand.get();
	if (w == nullptr) {
		// Java: `null instanceof X` is false for every branch -> true.
		return true;
	}
	return !(w->isInstanceOf(kWandOfDisintegrationName) ||
	         w->isInstanceOf(kWandOfCorruptionName) ||
	         w->isInstanceOf(kWandOfCorrosionName) ||
	         w->isInstanceOf(kWandOfRegrowthName) ||
	         w->isInstanceOf(kWandOfLivingEarthName));
}

// Java (:518-520): public StaffParticle(){ super(); }
MagesStaff::StaffParticle::StaffParticle(MagesStaff& staff) : staff_(&staff) {}

// Java (:522-533).
void MagesStaff::StaffParticle::reset(float x, float y) {
	revive();

	speed.set(0);

	this->x = x;
	this->y = y;

	if (staff_->wand != nullptr) {
		staff_->wand->staffFx(*this);
	}
}

// Java (:535-538).
void MagesStaff::StaffParticle::setSize(float minSize, float maxSize) {
	this->minSize = minSize;
	this->maxSize = maxSize;
}

// Java (:540-542).
void MagesStaff::StaffParticle::setLifespan(float life) {
	lifespan = left = life;
}

// Java (:544-547). Java evaluates the arguments left to right; sequence the
// draws.
void MagesStaff::StaffParticle::shuffleXY(float amt) {
	x += watabou::utils::Random::Float(-amt, amt);
	y += watabou::utils::Random::Float(-amt, amt);
}

// Java (:549-553). Math.hypot takes doubles and the Java code narrows the
// result back to float.
void MagesStaff::StaffParticle::radiateXY(float amt) {
	const float hypot = static_cast<float>(std::hypot(
		static_cast<double>(speed.x), static_cast<double>(speed.y)));
	x += speed.x / hypot * amt;
	y += speed.y / hypot * amt;
}

// Java (:555-559).
void MagesStaff::StaffParticle::update() {
	PixelParticle::update();
	PseudoPixel::size(minSize + (left / lifespan) * (maxSize - minSize) +
	                  watabou::utils::Random::Float(sizeJitter));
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
