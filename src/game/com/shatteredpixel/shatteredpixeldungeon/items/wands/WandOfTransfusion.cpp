// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.wands.
// WandOfTransfusion (SPN v4.0.3), implementation. WandOfTransfusion.h owns the
// port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfTransfusion.h"

#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Charm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace wands {

using items::unportedMethod;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfTransfusion";
const char* const kBarrierName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Barrier";
const char* const kCharmName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Charm";
const char* const kMimicName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mimic";
const char* const kGoldenMimicName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GoldenMimic";
const char* const kCrystalMimicName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalMimic";

// Java (:216): private static final String FREECHARGE = "freecharge";
const char* const kFreeCharge = "freecharge";

// Static-archive linkage: Barrier and Charm are reached from this file only
// through Buff::affect's template and dotted class names, so their TUs must be
// kept in the link. The volatile reads in onHit()/zapTarget() stop the
// optimiser from discarding these (a plain `(void)` is dropped at -O2).
spd::Ref<actors::buffs::Barrier> (*volatile const kLinkBarrier)() = []() {
	return spd::makeRef<actors::buffs::Barrier>();
};
spd::Ref<actors::buffs::Charm> (*volatile const kLinkCharm)() = []() {
	return spd::makeRef<actors::buffs::Charm>();
};

// Java: `ch instanceof Mob`. Hero and Mob are the only direct Char subclasses
// in the Java tree and Hero has none, so on a non-null Char this is exactly
// "not a Hero" -- Char::asHero() is the port's hierarchy seam (OozeTrap).
bool isMob(actors::Char& ch) {
	return ch.asHero() == nullptr;
}

// Java: `ch instanceof Mimic`. Mimic, GoldenMimic and CrystalMimic are the
// ported Mimic subclasses (EbonyMimic is not ported); Char has no
// isInstanceOf seam, so the binary class names are compared, the same way
// Wand.cpp tests Hero by its class name.
bool isMimic(actors::Char& ch) {
	const char* const name = ch.javaClassName();
	return std::strcmp(name, kMimicName) == 0 ||
	       std::strcmp(name, kGoldenMimicName) == 0 ||
	       std::strcmp(name, kCrystalMimicName) == 0;
}

// Buff::affect takes a Ref<Char> because Char is Ref-owned. A Char without a
// shared owner cannot yield one (shared_from_this would hit bad_weak_ptr and
// terminate), so refuse first -- the OozeTrap/WandOfBlastWave convention.
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"WandOfTransfusion: %s has no shared owner, so Buff::affect "
			"cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java's instance initializer (:55-59). image is an unported asset id; the
// collision property is real.
WandOfTransfusion::WandOfTransfusion() {
	image_ = sprites::ItemSpriteSheet::WAND_TRANSFUSION;
	collisionProperties_ = mechanics::Ballistica::PROJECTILE;
}

// Java (:61-63).
int WandOfTransfusion::min(int32_t lvl) {
	return 3 + lvl;
}

// Java (:66-68).
int WandOfTransfusion::max(int32_t lvl) {
	return 6 + 2 * lvl;
}

// Java (:73-146).
void WandOfTransfusion::onZap(const mechanics::Ballistica& beam) {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"WandOfTransfusion::onZap: curUser is null (Java NPE'd at "
			"curUser.HT, WandOfTransfusion.java:93)");
	}

	// Java: for (int c : beam.subPath(0, beam.dist))
	//           CellEmitter.center(c).burst(BloodParticle.BURST, 1);
	// CellEmitter and BloodParticle are unported and this is purely visual.
	// The subPath() range check is still exercised exactly like Java's.
	for (const int32_t c : beam.subPath(0, beam.dist)) {
		(void)c;
	}

	if (!beam.collisionPos.has_value()) {
		// Java unboxes the Integer collisionPos: null is its NPE.
		spd::throwJavaException(
			"NullPointerException",
			"WandOfTransfusion::onZap: Ballistica.collisionPos is null");
	}
	const int32_t cell = *beam.collisionPos;

	actors::Char* const ch = actors::Actor::findChar(cell);

	if (ch != nullptr && isMob(*ch)) {
		wandProc(*ch, chargesPerCast());
		zapTarget(*ch);
	}
}

// Java (:83-142): the per-target effect of onZap, after wandProc. Extracted
// from onZap so the tests can drive it (see the header).
void WandOfTransfusion::zapTarget(actors::Char& ch) {
	(void)kLinkCharm;
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"WandOfTransfusion::zapTarget: curUser is null (Java NPE'd at "
			"curUser.HT, WandOfTransfusion.java:93)");
	}

	// Heals/shields an ally or a charmed enemy while damaging self.
	if (ch.alignment == actors::Char::Alignment::ALLY ||
	    ch.buff(kCharmName) != nullptr) {
		// 5% of max hp.
		const int32_t selfDmg = Math::round(
			static_cast<float>(curUser->HT) * 0.05f);

		int32_t healing = selfDmg + 3 * buffedLvl();
		int32_t shielding = (ch.HP + healing) - ch.HT;
		if (shielding > 0) {
			healing -= shielding;
			actors::buffs::Buff::affect<actors::buffs::Barrier>(
				refOf(ch), kBarrierName)
				->setShield(shielding);
		} else {
			shielding = 0;
		}

		ch.HP += healing;

		// Java: ch.sprite.emitter().burst(Speck.factory(Speck.HEALING),
		//                               2 + buffedLvl() / 2);
		if (ch.sprite != nullptr) {
			if (healing > 0) {
				ch.sprite->showStatusWithIcon(
					actors::sprites::CharSprite::POSITIVE,
					std::to_string(healing).c_str(),
					effects::FloatingText::HEALING);
			}
			if (shielding > 0) {
				ch.sprite->showStatusWithIcon(
					actors::sprites::CharSprite::POSITIVE,
					std::to_string(shielding).c_str(),
					effects::FloatingText::SHIELDING);
			}
		}

		if (!freeCharge) {
			damageHero(selfDmg);
		} else {
			freeCharge = false;
		}

	// For enemies... (or for mimics which are hiding, special case)
	} else if (ch.alignment == actors::Char::Alignment::ENEMY ||
	           isMimic(ch)) {
		// Grant a self-shield, and...
		actors::buffs::Buff::affect<actors::buffs::Barrier>(
			refOf(*curUser), kBarrierName)
			->setShield(5 + buffedLvl());
		if (curUser->sprite != nullptr) {
			curUser->sprite->showStatusWithIcon(
				actors::sprites::CharSprite::POSITIVE,
				std::to_string(5 + buffedLvl()).c_str(),
				effects::FloatingText::SHIELDING);
		}

		// Charms living enemies.
		if (!ch.properties().contains(actors::Char::Property::UNDEAD)) {
			const spd::Ref<actors::buffs::Charm> charm =
				actors::buffs::Buff::affect<actors::buffs::Charm>(
					refOf(ch), kCharmName,
					actors::buffs::Charm::DURATION / 2.0f);
			charm->object = curUser->id();
			charm->ignoreHeroAllies = true;
			// Java: ch.sprite.centerEmitter().start(Speck.factory(
			//           Speck.HEART), 0.2f, 3); -- unported visual.

		// Harms the undead.
		} else {
			ch.damage(damageRoll(),
			          actors::Char::DamageSource(javaClassName()));
			// Java: ch.sprite.emitter().start(ShadowParticle.UP, 0.05f,
			//           10 + buffedLvl());
			//       Sample.INSTANCE.play(Assets.Sounds.BURNING);
			// -- unported visual/audio.
		}
	}
}

// Java (:149-158): this wand costs health too.
void WandOfTransfusion::damageHero(int32_t damage) {
	curUser->damage(damage, actors::Char::DamageSource(javaClassName()));

	if (!curUser->isAlive()) {
		Badges::validateDeathFromFriendlyMagic();
		Dungeon::fail(spd::findClass(kName));
		utils::GLog::n(messages::Messages::get(messageClass(), "ondeath"));
	}
}

// Java (:160-171).
void WandOfTransfusion::onHit(actors::Char* attacker,
                              actors::Char* defender, int32_t damage) {
	(void)damage;
	(void)kLinkBarrier;
	if (attacker == nullptr || defender == nullptr) {
		// Java NPEs at defender.buff / attacker.id; callers (MagesStaff)
		// never pass null.
		spd::throwJavaException(
			"NullPointerException",
			"WandOfTransfusion::onHit: %s is null (WandOfTransfusion.java:162)",
			attacker == nullptr ? "attacker" : "defender");
	}
	const spd::Ref<actors::buffs::Buff> charm = defender->buff(kCharmName);
	if (charm != nullptr && charm->buffObject() == attacker->id()) {
		// Grants a free use of the staff and shields self.
		freeCharge = true;
		const int32_t shieldToGive = Math::round(
			static_cast<float>(2 * (5 + buffedLvl())) *
			procChanceMultiplier(*attacker));
		actors::buffs::Buff::affect<actors::buffs::Barrier>(
			refOf(*attacker), kBarrierName)
			->setShield(shieldToGive);
		// Java: attacker.sprite.showStatusWithIcon(...); -- visual.
		//       GLog.p(Messages.get(this, "charged")); -- message log.
		//       attacker.sprite.emitter().burst(BloodParticle.BURST, 20);
	}
}

// Java (:173-179).
void WandOfTransfusion::fx(
	const mechanics::Ballistica& bolt,
	const spd::Ref<com::watabou::utils::Callback>& callback) {
	(void)bolt;
	// Java adds a Beam.HealthRay from the hero sprite to the collision cell;
	// the beam is VFX. The sound and the callback are real.
	watabou::noosa::Sample::instance().play(Assets::Sounds::RAY);
	if (callback != nullptr) {
		callback->call();
	}
}

// Java (:181-189).
void WandOfTransfusion::staffFx(
	weapon::melee::MagesStaff::StaffParticle& particle) {
	particle.color(0xCC0000);
	particle.am = 0.6f;
	particle.setLifespan(1.0f);
	particle.speed.polar(
		watabou::utils::Random::Float(watabou::utils::PointF::PI2), 2.0f);
	particle.setSize(1.0f, 2.0f);
	particle.radiateXY(0.5f);
}

// Java (:191-198).
spd::String WandOfTransfusion::statsDesc() {
	const int32_t selfDMG = Dungeon::hero != nullptr
		? Math::round(static_cast<float>(Dungeon::hero->HT) * 0.05f)
		: 1;
	if (levelKnown) {
		return messages::Messages::get(messageClass(), "stats_desc", selfDMG,
		                               selfDMG + 3 * buffedLvl(), 5 + buffedLvl(),
		                               min(), max());
	}
	return messages::Messages::get(messageClass(), "stats_desc", selfDMG,
	                               selfDMG, 5, min(0), max(0));
}

// Java (:200-204).
spd::String WandOfTransfusion::upgradeStat1(int32_t level) {
	const int32_t selfDMG = Dungeon::hero != nullptr
		? Math::round(static_cast<float>(Dungeon::hero->HT) * 0.05f)
		: 1;
	return spd::String(std::to_string(selfDMG + 3 * level));
}

// Java (:206-209).
spd::String WandOfTransfusion::upgradeStat2(int32_t level) {
	return spd::String(std::to_string(5 + level));
}

// Java (:211-214): super.upgradeStat1(level) -- DamageWand's min-max string
// (the damage stat).
spd::String WandOfTransfusion::upgradeStat3(int32_t level) {
	return DamageWand::upgradeStat1(level);
}

// Java (:218-222).
void WandOfTransfusion::restoreFromBundle(spd::Bundle& bundle) {
	Wand::restoreFromBundle(bundle);
	freeCharge = bundle.getBoolean(kFreeCharge);
}

// Java (:224-228).
void WandOfTransfusion::storeInBundle(spd::Bundle& bundle) const {
	Wand::storeInBundle(bundle);
	bundle.putBool(kFreeCharge, freeCharge);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* WandOfTransfusion::javaClassName() const {
	return kName;
}

const messages::MessageClass* WandOfTransfusion::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, DamageWand::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* WandOfTransfusion::messageClass() const {
	return staticMessageClass();
}

bool WandOfTransfusion::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       DamageWand::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredWandOfTransfusion = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfTransfusion",
	WandOfTransfusion);

}  // namespace

}  // namespace wands
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
