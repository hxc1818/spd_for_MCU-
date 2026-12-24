// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.wands.
// WandOfWarding (SPN v4.0.3), implementation. WandOfWarding.h owns the port's
// scope, its seams and its loud stubs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfWarding.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/MagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/AllyBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Dread.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Sleep.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Terror.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Vertigo.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/MagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Bestiary.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/WardSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace wands {

namespace {

namespace wu = ::spd::game::com::watabou::utils;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfWarding";
const char* const kWardName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfWarding$Ward";
const char* const kWardSentryName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfWarding$Ward$WardSentry";
const char* const kChargerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand$Charger";

const char* const kSleepName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Sleep";
const char* const kTerrorName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Terror";
const char* const kDreadName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Dread";
const char* const kVertigoName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Vertigo";
const char* const kAllyBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AllyBuff";

// Java (:499-501): the Ward save keys.
const char* const kTier = "tier";
const char* const kWandLevel = "wand_level";
const char* const kTotalZaps = "total_zaps";

// Static-archive linkage anchors (the mandatory-rule thunks). The four
// concrete immunity buffs are named only through dotted strings, so without an
// out-of-line reference the linker could drop their .obj files and their
// SPD_REGISTER_CLASS initializers. AllyBuff is abstract and has no registry
// entry of its own, so it needs no anchor.
spd::Ref<actors::buffs::Sleep> (*volatile const kLinkSleep)() = []() {
	return spd::makeRef<actors::buffs::Sleep>();
};
spd::Ref<actors::buffs::Terror> (*volatile const kLinkTerror)() = []() {
	return spd::makeRef<actors::buffs::Terror>();
};
spd::Ref<actors::buffs::Dread> (*volatile const kLinkDread)() = []() {
	return spd::makeRef<actors::buffs::Dread>();
};
spd::Ref<actors::buffs::Vertigo> (*volatile const kLinkVertigo)() = []() {
	return spd::makeRef<actors::buffs::Vertigo>();
};

// Dungeon.level for Java's direct dereference: a null level is its
// NullPointerException.
levels::Level& levelOrThrow(const char* method) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", method);
	}
	return *Dungeon::level;
}

// Java auto-unboxes Integer collisionPos; a null is its NPE.
int32_t collisionPosOrThrow(const mechanics::Ballistica& bolt,
                            const char* method) {
	if (!bolt.collisionPos.has_value()) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: bolt.collisionPos is null (Java NPE'd on unboxing)",
			method);
	}
	return *bolt.collisionPos;
}

// Java: `ch instanceof Ward` -- true for Ward and its WardSentry subclass.
// Char has no isInstanceOf seam (-fno-rtti), so the exact binary names are
// compared (the WandOfLivingEarth::isMimic convention).
bool isWard(const actors::Char& ch) {
	const char* const name = ch.javaClassName();
	return std::strcmp(name, kWardName) == 0 ||
	       std::strcmp(name, kWardSentryName) == 0;
}

// Java: Hero.heroDamageIntRange(min, max) (Hero.java:711-717). The first
// branch is the ThirteenLeafClover trinket, which is unported -- no instance
// can exist in this build, so its alterHeroDamageChance() is the no-branch and
// Random.NormalIntRange is exact.
int32_t heroDamageIntRange(int32_t min, int32_t max) {
	return wu::Random::NormalIntRange(min, max);
}

}  // namespace

// Java's instance initializer (:59-62): usesTargeting = false.
WandOfWarding::WandOfWarding() {
	image_ = sprites::ItemSpriteSheet::WAND_WARDING;
	// image = ItemSpriteSheet.WAND_WARDING -- unported asset id.
	usesTargeting = false;
}

// Java (:64-69).
int WandOfWarding::collisionProperties(int32_t target) {
	if (cursed) {
		return Wand::collisionProperties(target);
	}
	levels::Level& level =
		levelOrThrow("WandOfWarding::collisionProperties");
	if (target < 0 ||
	    static_cast<size_t>(target) >= level.heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"WandOfWarding::collisionProperties: heroFOV[%d], length %d",
			target, static_cast<int>(level.heroFOV.size()));
	}
	if (level.heroFOV[static_cast<size_t>(target)] == 0) {
		return mechanics::Ballistica::PROJECTILE;
	}
	return mechanics::Ballistica::STOP_TARGET;
}

// Java (:71-76).
void WandOfWarding::execute(actors::hero::Hero* hero,
                            const spd::String& action) {
	usesTargeting = cursed && cursedKnown;
	Wand::execute(hero, action);
}

// Java (:80-123).
bool WandOfWarding::tryToZap(actors::hero::Hero* owner, int32_t target) {
	if (cursed) {
		// Not spawning a ward/sentry while cursed: skip the special logic.
		return Wand::tryToZap(owner, target);
	}
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"WandOfWarding::tryToZap: curUser is null (Java NPE'd at "
			"curUser.buffs, WandOfWarding.java:99)");
	}

	int32_t currentWardEnergy = 0;
	for (const spd::Ref<actors::Actor>& a : actors::Actor::chars()) {
		actors::Char* const ch = a->asChar();
		if (ch != nullptr && isWard(*ch)) {
			currentWardEnergy += static_cast<Ward*>(ch)->tier;
		}
	}

	// Java: if (Stasis.getStasisAlly() instanceof Ward) currentWardEnergy +=
	// ((Ward) Stasis.getStasisAlly()).tier; (:94-96). Stasis is a hero spell
	// with no ported instance, so no stasis ally can be a Ward in this build.

	// Java (:98-105): every Wand.Charger attached to the hero counts 2+level
	// when its wand is a WandOfWarding. Charger carries its identity now.
	int32_t maxWardEnergy = 0;
	for (const spd::Ref<actors::buffs::Buff>& buff :
	     curUser->buffs(kChargerName)) {
		Wand::Charger* const c = static_cast<Wand::Charger*>(buff.get());
		if (c->wand().isInstanceOf(kName)) {
			maxWardEnergy += 2 + c->wand().level();
		}
	}

	wardAvailable = currentWardEnergy < maxWardEnergy;

	actors::Char* const ch = actors::Actor::findChar(target);
	if (ch != nullptr && isWard(*ch)) {
		if (!wardAvailable && static_cast<Ward*>(ch)->tier <= 3) {
			// GLog.w(Messages.get(this, "no_more_wards")) -- the message log
			// is unported.
			return false;
		}
	} else {
		if ((currentWardEnergy + 1) > maxWardEnergy) {
			// GLog.w(Messages.get(this, "no_more_wards")) -- unported.
			return false;
		}
	}

	return Wand::tryToZap(owner, target);
}

// Java (:125-168). Base seam -- the bolt parameter was dropped.
// Java (:125-168), the full body.
void WandOfWarding::onZap(const mechanics::Ballistica& bolt) {
	levels::Level& level = levelOrThrow("WandOfWarding::onZap");

	const int32_t boltCollision =
		collisionPosOrThrow(bolt, "WandOfWarding::onZap");
	int32_t target = boltCollision;
	actors::Char* ch = actors::Actor::findChar(target);
	if (ch != nullptr && !isWard(*ch)) {
		if (bolt.dist > 1) {
			target = bolt.path.get(bolt.dist - 1);
		}
		ch = actors::Actor::findChar(target);
		if (ch != nullptr && !isWard(*ch)) {
			utils::GLog::w(messages::Messages::get(messageClass(), "bad_location"));
			level.pressCell(boltCollision);
			return;
		}
	}

	if (ch != nullptr) {
		if (isWard(*ch)) {
			Ward* const ward = static_cast<Ward*>(ch);
			const int32_t lvl = buffedLvl();
			if (wardAvailable) {
				ward->upgrade(lvl);
			} else {
				ward->wandHeal(lvl);
			}
			// Java: ch.sprite.emitter().burst(MagicMissile.WardParticle.UP,
			//       ((Ward) ch).tier);
			if (ch->sprite != nullptr) {
				watabou::noosa::particles::Emitter* const emitter =
					ch->sprite->emitter();
				if (emitter != nullptr) {
					emitter->burst(effects::MagicMissile::WardParticle::UP,
					               ward->tier);
				}
			}
		} else {
			utils::GLog::w(messages::Messages::get(messageClass(), "bad_location"));
			level.pressCell(target);
		}
	} else if (target < 0 ||
	           static_cast<size_t>(target) >= level.passable.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "WandOfWarding::onZap: passable[%d]", target);
	} else if (level.passable[static_cast<size_t>(target)] == 0) {
		utils::GLog::w(messages::Messages::get(messageClass(), "bad_location"));
		level.pressCell(target);
	} else {
		const spd::Ref<Ward> ward = spd::makeRef<Ward>();
		ward->pos = target;
		ward->wandLevel = buffedLvl();
		addWard(ward);
		level.occupyCell(*ward);
		// Java: ward.sprite.emitter().burst(MagicMissile.WardParticle.UP,
		//       ward.tier);
		if (static_cast<actors::Char&>(*ward).sprite != nullptr) {
			watabou::noosa::particles::Emitter* const emitter =
				static_cast<actors::Char&>(*ward).sprite->emitter();
			if (emitter != nullptr) {
				emitter->burst(effects::MagicMissile::WardParticle::UP,
				               ward->tier);
			}
		}
		level.pressCell(target);
	}
}

// Java (:170-182).
void WandOfWarding::fx(
	const mechanics::Ballistica& bolt,
	const spd::Ref<com::watabou::utils::Callback>& callback) {
	// Java slows the bolt past 10 cells (m.setSpeed(bolt.dist*20)): VFX only.
	fxBolt(effects::MagicMissile::WARD, bolt, callback, Assets::Sounds::ZAP);
}

// Java (:184-203). The MagesStaff parameter is reduced away by the seam;
// buffedLvl() stands in for staff.buffedLvl() (the WandOfPrismaticLight
// convention). The sprite emitter bursts are visual-only.
void WandOfWarding::onHit(actors::Char* attacker, actors::Char* defender,
                          int32_t damage) {
	(void)defender;
	(void)damage;
	if (attacker == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"WandOfWarding::onHit: attacker is null (Java NPE'd at "
			"procChanceMultiplier, WandOfWarding.java:191)");
	}

	const int32_t level = Math::max(0, buffedLvl());

	// lvl 0 - 20%, lvl 1 - 33%, lvl 2 - 43%.
	const float procChance =
		(static_cast<float>(level) + 1.0f) /
		(static_cast<float>(level) + 5.0f) *
		Wand::procChanceMultiplier(*attacker);
	if (wu::Random::Float() < procChance) {
		const float powerMulti = Math::max(1.0f, procChance);

		for (const spd::Ref<actors::Actor>& a : actors::Actor::chars()) {
			actors::Char* const ch = a->asChar();
			if (ch != nullptr && isWard(*ch)) {
				Ward* const ward = static_cast<Ward*>(ch);
				ward->wandHeal(buffedLvl(), powerMulti);
				// Java: ch.sprite.emitter().burst(
				//     MagicMissile.WardParticle.UP, ward.tier); -- visual.
			}
		}
	}
}

// Java (:205-213).
void WandOfWarding::staffFx(
	weapon::melee::MagesStaff::StaffParticle& particle) {
	particle.color(0x8822FF);
	particle.am = 0.3f;
	particle.setLifespan(3.0f);
	particle.speed.polar(
		watabou::utils::Random::Float(watabou::utils::PointF::PI2), 0.3f);
	particle.setSize(1.0f, 2.0f);
	particle.radiateXY(2.5f);
}

// Java (:215-221).
spd::String WandOfWarding::statsDesc() {
	if (levelKnown) {
		return messages::Messages::get(messageClass(), "stats_desc",
		                               level() + 2);
	}
	return messages::Messages::get(messageClass(), "stats_desc", 2);
}

// Java (:223-226).
spd::String WandOfWarding::upgradeStat1(int32_t level) {
	return spd::String(std::to_string(2 + level)) + "-" +
	       spd::String(std::to_string(8 + 4 * level));
}

// Java (:228-231).
spd::String WandOfWarding::upgradeStat2(int32_t level) {
	return spd::String(std::to_string(level + 2));
}

// Java: GameScene.add(ward, 1f) (:162) + Dungeon.level.occupyCell(ward)
// (:163). GameScene::add(Mob) is not in the M1 scene port, so its body is
// reproduced here (the WandOfRegrowth::addLotus convention).
void WandOfWarding::addWard(const spd::Ref<Ward>& ward) {
	levels::Level& level = levelOrThrow("WandOfWarding::addWard");
	level.mobs.add(ward);
	const float delay =
		static_cast<float>(std::ceil(
			static_cast<double>(actors::Actor::now()))) -
		actors::Actor::now();
	if (scenes::GameScene::scene != nullptr) {
		// scene.addMobSprite(ward) -- rendering only.
		actors::Actor::addDelayed(ward, delay);
		ward->spendToWhole();
	}
}

// ---------------------------------------------------------------------------
// Ward (:233-519)
// ---------------------------------------------------------------------------

// Java's instance initializer (:240-250) and the immunity block (:491-497).
WandOfWarding::Ward::Ward() {
	// Linker anchors, not calls: see kLinkSleep.
	(void)kLinkSleep;
	(void)kLinkTerror;
	(void)kLinkDread;
	(void)kLinkVertigo;

	// Java: spriteClass = WardSprite.class; -- the sprite package is unported;
	// Mob keeps the dotted Java name.
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.WardSprite";

	alignment = Alignment::ALLY;

	properties_.add(Char::Property::IMMOVABLE);
	properties_.add(Char::Property::INORGANIC);

	viewDistance = 4;
	state = WANDERING;

	immunities.add(spd::String(kSleepName));
	immunities.add(spd::String(kTerrorName));
	immunities.add(spd::String(kDreadName));
	immunities.add(spd::String(kVertigoName));
	immunities.add(spd::String(kAllyBuffName));
}

// Java (:252-255).
spd::String WandOfWarding::Ward::name() {
	return messages::Messages::get(
		messageClass(),
		spd::String(std::string("name_") + std::to_string(tier)));
}

// Java (:257-296). The parameter is lvl (the field is wandLevel).
void WandOfWarding::Ward::upgrade(int32_t lvl) {
	if (wandLevel < lvl) {
		wandLevel = lvl;
	}

	switch (tier) {
		case 3:
			HT = 35;
			HP = 15 + (5 - totalZaps) * 4;
			break;
		case 4:
			HT = 54;
			HP += 19;
			break;
		case 5:
			HT = 84;
			HP += 30;
			break;
		case 6:
			wandHeal(lvl);
			break;
		case 1:
		case 2:
		default:
			break;  // do nothing
	}

	// Java: if (Actor.chars().contains(this) && tier >= 3)
	//           Bestiary.setSeen(WardSentry.class); (:282-284).
	// Bestiary is ported; the -fno-rtti Class is the registry entry for the
	// WardSentry name.
	if (tier >= 3) {
		bool inActorChars = false;
		for (const spd::Ref<actors::Actor>& a : actors::Actor::chars()) {
			if (a.get() == this) {
				inActorChars = true;
				break;
			}
		}
		if (inActorChars) {
			journal::Bestiary::setSeen(spd::findClass(kWardSentryName));
		}
	}

	if (tier < 6) {
		tier++;
		viewDistance++;
		if (static_cast<Char&>(*this).sprite != nullptr) {
			// Java: ((WardSprite)sprite).updateTier(tier); sprite.place(pos);
			static_cast<actors::sprites::WardSprite*>(
				static_cast<Char&>(*this).sprite)
				->updateTier(tier);
			static_cast<Char&>(*this).sprite->place(pos);
		}
		// Java: GameScene.updateFog(pos, viewDistance+1); -- rendering only.
	}
}

// Java (:301-303).
void WandOfWarding::Ward::wandHeal(int32_t lvl) {
	wandHeal(lvl, 1.0f);
}

// Java (:305-338). The parameter is lvl (the field is wandLevel).
void WandOfWarding::Ward::wandHeal(int32_t lvl, float healFactor) {
	if (wandLevel < lvl) {
		wandLevel = lvl;
	}

	int heal = 0;
	switch (tier) {
		default:
			return;
		case 2:
			heal = Math::round(1.0f * healFactor);
			break;
		case 3:
			heal = Math::round(
				static_cast<float>(wu::Random::IntRange(1, 2)) * healFactor);
			break;
		case 4:
			heal = Math::round(9.0f * healFactor);
			break;
		case 5:
			heal = Math::round(12.0f * healFactor);
			break;
		case 6:
			heal = Math::round(16.0f * healFactor);
			break;
	}

	if (tier <= 3) {
		totalZaps = std::max(0, totalZaps - heal);
	} else {
		HP = std::min(HT, HP + heal);
	}
	// Java: if (sprite != null) sprite.showStatusWithIcon(
	//     CharSprite.POSITIVE, Integer.toString(heal), FloatingText.HEALING);
	if (static_cast<Char&>(*this).sprite != nullptr) {
		static_cast<Char&>(*this).sprite->showStatusWithIcon(
			actors::sprites::CharSprite::POSITIVE,
			spd::String(std::to_string(heal).c_str()),
			effects::FloatingText::HEALING);
	}
}

// Java (:340-346).
int32_t WandOfWarding::Ward::defenseSkill(actors::Char* attacker) {
	if (tier > 3) {
		defenseSkill_ = 4 + Dungeon::scalingDepth();
	}
	return NPC::defenseSkill(attacker);
}

// Java (:348-356).
int32_t WandOfWarding::Ward::drRoll() {
	const int32_t dr = NPC::drRoll();
	if (tier > 3) {
		return dr +
		       Math::round(
			       static_cast<float>(wu::Random::NormalIntRange(
				       0, 3 + Dungeon::scalingDepth() / 2)) /
			       static_cast<float>(7 - tier));
	}
	return dr;
}

// Java (:358-361).
bool WandOfWarding::Ward::canAttack(actors::Char* attacker) {
	if (attacker == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Ward::canAttack: attacker is null (Java NPE'd at enemy.pos, "
			"WandOfWarding.java:360)");
	}
	const mechanics::Ballistica bolt(
		pos, attacker->pos, mechanics::Ballistica::MAGIC_BOLT);
	return bolt.collisionPos.has_value() &&
	       *bolt.collisionPos == attacker->pos;
}

// Java (:363-373). SHADOW: Mob::doAttack is non-virtual (Mob.h).
bool WandOfWarding::Ward::doAttack(actors::Char* attacker) {
	if (attacker == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Ward::doAttack: attacker is null (Java NPE'd at enemy.pos, "
			"WandOfWarding.java:365)");
	}
	const bool visible = fieldOfViewAt(pos) ||
	                     fieldOfViewAt(attacker->pos);
	if (visible) {
		if (static_cast<Char&>(*this).sprite != nullptr) {
			static_cast<Char&>(*this).sprite->zap(attacker->pos);
			return false;
		}
		// Headless: no sprite animation can ever fire onZapComplete(), so its
		// body (zap(); next();) runs synchronously. Java returns false here
		// because the animation owns the turn.
		zap();
		next();
		return false;
	}
	zap();
	return true;
}

// Java: private void zap() (:375-409). Public here for the unit test.
void WandOfWarding::Ward::zap() {
	spend(1.0f);

	// Always hits.
	const int32_t dmg = heroDamageIntRange(2 + wandLevel, 8 + 4 * wandLevel);
	actors::Char* const foe = this->enemy;
	if (foe == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Ward::zap: enemy is null (Java NPE'd at enemy.damage, "
			"WandOfWarding.java:381)");
	}
	foe->damage(dmg, actors::Char::DamageSource(*this));
	if (foe->isAlive()) {
		Wand::wandProc(*foe, wandLevel, 1);
	}

	if (!foe->isAlive() && foe == Dungeon::heroChar()) {
		Badges::validateDeathFromFriendlyMagic();
		utils::GLog::n(messages::Messages::capitalize(
			messages::Messages::get(messageClass(), "kill", name())));
		Dungeon::fail(spd::findClass(kName));
	}

	totalZaps++;
	switch (tier) {
		case 4:
			damage(5, actors::Char::DamageSource(*this));
			break;
		case 5:
			damage(6, actors::Char::DamageSource(*this));
			break;
		case 6:
			damage(7, actors::Char::DamageSource(*this));
			break;
		case 1:
		case 2:
		case 3:
		default:
			if (totalZaps >= (2 * tier - 1)) {
				die();
			}
			break;
	}
}

// Java (:411-414).
void WandOfWarding::Ward::onZapComplete() {
	zap();
	next();
}

// Java (:416-419). SHADOW: Mob::getCloser is non-virtual.
bool WandOfWarding::Ward::getCloser(int32_t target) {
	(void)target;
	return false;
}

// Java (:421-424). SHADOW: Mob::getFurther is non-virtual.
bool WandOfWarding::Ward::getFurther(int32_t target) {
	(void)target;
	return false;
}

// The effective half of the two shadows above: Mob's wandering state calls the
// virtual move(), so a ward never changes cell (Java's getCloser/getFurther
// overrides are what stopped it there).
void WandOfWarding::Ward::move(int step, bool travelling) {
	(void)step;
	(void)travelling;
}

// Java's Char.throwItems() drops an IMMOVABLE char's belongings. A Ward never
// owns an item, so the loop is empty; the base port's stub refuses for every
// immovable char, and this override restores Java's no-op (the
// WandOfRegrowth::Lotus::throwItems precedent).
void WandOfWarding::Ward::throwItems() {}

// Java (:433-438).
void WandOfWarding::Ward::updateSpriteState() {
	NPC::updateSpriteState();
	if (static_cast<Char&>(*this).sprite != nullptr) {
		static_cast<actors::sprites::WardSprite*>(
			static_cast<Char&>(*this).sprite)
			->updateTier(tier);
		static_cast<Char&>(*this).sprite->place(pos);
	}
}

// Java (:440-445).
void WandOfWarding::Ward::destroy() {
	NPC::destroy();
	Dungeon::observe();
	// Java: GameScene.updateFog(pos, viewDistance+1); -- rendering only.
}

// Java (:447-450). Char::canInteract is not ported: a fresh seam.
bool WandOfWarding::Ward::canInteract(actors::Char* c) {
	(void)c;
	return true;
}

// Java (:452-475). NPC::interact is the port's seam.
bool WandOfWarding::Ward::interact(actors::Char* c) {
	if (Dungeon::hero == nullptr || c != Dungeon::hero.get()) {
		return true;
	}
	// Java: Game.runOnRenderThread(new Callback() { ... GameScene.show(
	//           new WndOptions( sprite(), title, body, confirm, cancel ){
	//             onSelect(index) { if (index == 0) die(null); }
	//             hide() { super.hide(); Dungeon.hero.next(); } }) });
	// The port is single-threaded and runs the UI call directly when a scene
	// is live (the Hero::actBuy rule).
	if (scenes::GameScene::scene != nullptr) {
		class DismissOptions : public windows::WndOptions {
		public:
			explicit DismissOptions(const spd::Ref<Ward>& ward)
			    : windows::WndOptions(
			          messages::Messages::get(ward->messageClass(),
			                                  "dismiss_title")
			              .str(),
			          messages::Messages::get(ward->messageClass(),
			                                  "dismiss_body")
			              .str(),
			          {messages::Messages::get(ward->messageClass(),
			                                   "dismiss_confirm")
			               .str(),
			           messages::Messages::get(ward->messageClass(),
			                                   "dismiss_cancel")
			               .str()}),
			      ward_(ward) {}

			void hide() override {
				windows::WndOptions::hide();
				if (Dungeon::hero != nullptr) {
					Dungeon::hero->next();
				}
			}

		protected:
			void onSelect(int index) override {
				if (index == 0) {
					ward_->die();
				}
			}

		private:
			spd::Ref<Ward> ward_;
		};

		const spd::Ref<Ward> self =
			std::static_pointer_cast<Ward>(weak_from_this().lock());
		if (self == nullptr) {
			spd::throwJavaException(
				"IllegalStateException",
				"Ward::interact: the Ward has no shared owner, so the "
				"dismiss window cannot hold Java's strong reference");
		}
		scenes::GameScene::show(spd::makeRef<DismissOptions>(self));
	}
	return true;
}

// Java (:477-489).
spd::String WandOfWarding::Ward::description() {
	bool inActorChars = false;
	for (const spd::Ref<actors::Actor>& a : actors::Actor::chars()) {
		if (a.get() == this) {
			inActorChars = true;
			break;
		}
	}

	if (!inActorChars) {
		// For viewing in the journal.
		if (tier < 4) {
			return messages::Messages::get(messageClass(),
			                               "desc_generic_ward");
		}
		return messages::Messages::get(messageClass(),
		                               "desc_generic_sentry");
	}
	return messages::Messages::get(
		messageClass(),
		spd::String(std::string("desc_") + std::to_string(tier)),
		2 + wandLevel, 8 + 4 * wandLevel, tier);
}

// Java (:503-518).
void WandOfWarding::Ward::storeInBundle(spd::Bundle& bundle) const {
	NPC::storeInBundle(bundle);
	bundle.putInt(kTier, tier);
	bundle.putInt(kWandLevel, wandLevel);
	bundle.putInt(kTotalZaps, totalZaps);
}

void WandOfWarding::Ward::restoreFromBundle(spd::Bundle& bundle) {
	NPC::restoreFromBundle(bundle);
	tier = bundle.getInt(kTier);
	viewDistance = 3 + tier;
	wandLevel = bundle.getInt(kWandLevel);
	totalZaps = bundle.getInt(kTotalZaps);
}

// Java indexes boolean[] fieldOfView unchecked; out of range is
// ArrayIndexOutOfBoundsException, never undefined behaviour.
bool WandOfWarding::Ward::fieldOfViewAt(int32_t cell) const {
	if (cell < 0 || static_cast<size_t>(cell) >= fieldOfView.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Ward: fieldOfView[%d], length %d", cell,
			static_cast<int>(fieldOfView.size()));
	}
	return fieldOfView[static_cast<size_t>(cell)] != 0;
}

const char* WandOfWarding::Ward::javaClassName() const {
	return kWardName;
}

const messages::MessageClass*
WandOfWarding::Ward::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kActorClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Actor",
		&kObjectClass};
	static const messages::MessageClass kCharClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Char", &kActorClass};
	static const messages::MessageClass kMobClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mob",
		&kCharClass};
	static const messages::MessageClass kNPCClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.NPC",
		&kMobClass};
	static const messages::MessageClass kWardClass{kWardName, &kNPCClass};
	return &kWardClass;
}

const messages::MessageClass* WandOfWarding::Ward::messageClass() const {
	return staticMessageClass();
}

// ---------------------------------------------------------------------------
// Ward.WardSentry (:298-299)
// ---------------------------------------------------------------------------

WandOfWarding::Ward::WardSentry::WardSentry() = default;

const char* WandOfWarding::Ward::WardSentry::javaClassName() const {
	return kWardSentryName;
}

const messages::MessageClass*
WandOfWarding::Ward::WardSentry::staticMessageClass() {
	static const messages::MessageClass kSentryClass{
		kWardSentryName, WandOfWarding::Ward::staticMessageClass()};
	return &kSentryClass;
}

const messages::MessageClass*
WandOfWarding::Ward::WardSentry::messageClass() const {
	return staticMessageClass();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* WandOfWarding::javaClassName() const {
	return kName;
}

const messages::MessageClass* WandOfWarding::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Wand::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* WandOfWarding::messageClass() const {
	return staticMessageClass();
}

bool WandOfWarding::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Wand::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stubs for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegisteredWandOfWarding = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfWarding",
	WandOfWarding);

const bool kRegisteredWard = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfWarding$Ward",
	WandOfWarding::Ward);

const bool kRegisteredWardSentry = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfWarding$Ward$WardSentry",
	WandOfWarding::Ward::WardSentry);

}  // namespace

}  // namespace wands
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
