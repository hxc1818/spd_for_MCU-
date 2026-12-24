// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.wands.
// WandOfLivingEarth (SPN v4.0.3), implementation. WandOfLivingEarth.h owns
// the port's scope and its seam notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfLivingEarth.h"

#include <cmath>
#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/cleric/PowerOfMany.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/MagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/utils/ColorMath.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace wands {

namespace {

using actors::buffs::Buff;
namespace wu = ::spd::game::com::watabou::utils;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfLivingEarth";
const char* const kRockArmor =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfLivingEarth$RockArmor";
const char* const kEarthGuardian =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfLivingEarth$EarthGuardian";
const char* const kAllyBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AllyBuff";
const char* const kAmok =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Amok";
const char* const kPowerBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"PowerOfMany$PowerBuff";
const char* const kMimic =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mimic";
const char* const kGoldenMimic =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GoldenMimic";
const char* const kCrystalMimic =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalMimic";

// --- save keys --------------------------------------------------------------
// RockArmor (:343-346).
const char* const kWandLevel = "wand_level";
const char* const kArmor = "armor";
const char* const kPowerTurns = "power_turns";
// EarthGuardian (:446-447).
const char* const kDefense = "defense";

// Java: `ch instanceof Mimic` (Mimic, GoldenMimic and CrystalMimic are the
// ported subclasses; Char has no isInstanceOf seam, the WandOfTransfusion
// rule).
bool isMimic(actors::Char& ch) {
	const char* const name = ch.javaClassName();
	return std::strcmp(name, kMimic) == 0 ||
	       std::strcmp(name, kGoldenMimic) == 0 ||
	       std::strcmp(name, kCrystalMimic) == 0;
}

// Buff::affect takes a Ref<Char> because Char is Ref-owned (Buff.h's ownership
// note); a Char without a shared owner cannot yield one.
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"WandOfLivingEarth: %s has no shared owner, so Buff::affect "
			"cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

// Dungeon.level for Java's direct dereferences.
levels::Level& levelOrThrow(const char* method) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", method);
	}
	return *Dungeon::level;
}

}  // namespace

WandOfLivingEarth::WandOfLivingEarth() {
	image_ = sprites::ItemSpriteSheet::WAND_LIVING_EARTH;
}

// Java (:63-65).
int WandOfLivingEarth::min(int32_t lvl) {
	(void)lvl;
	return 4;
}

// Java (:67-69).
int WandOfLivingEarth::max(int32_t lvl) {
	return 6 + 2 * lvl;
}

// Java (:72-198).
void WandOfLivingEarth::onZap(const mechanics::Ballistica& bolt) {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"WandOfLivingEarth::onZap: curUser is null (Java NPE'd at "
			"curUser.buff, WandOfLivingEarth.java:90)");
	}
	if (!bolt.collisionPos.has_value()) {
		// Java unboxes the Integer collisionPos: null is its NPE.
		spd::throwJavaException(
			"NullPointerException",
			"WandOfLivingEarth::onZap: Ballistica.collisionPos is null");
	}
	const int32_t cell = *bolt.collisionPos;

	actors::Char* const ch = actors::Actor::findChar(cell);
	const int32_t damage = damageRoll();
	int32_t armorToAdd = damage;

	EarthGuardian* guardian = findGuardian();

	// Java: if (Stasis.getStasisAlly() instanceof EarthGuardian) ... --
	// Stasis is unported; an ally held in stasis cannot exist in this build,
	// so the scan above is the whole answer.

	spd::Ref<RockArmor> buff = std::static_pointer_cast<RockArmor>(
		curUser->buff(kRockArmor));

	// Only grant armor if we are shooting at an enemy, a hiding mimic, or the
	// guardian.
	armorToAdd = applyArmorGain(ch, buff, guardian, damage);

	// Shooting at the guardian.
	if (guardian != nullptr && guardian == ch) {
		// Java: guardian.sprite.centerEmitter().burst(...) -- visual.
		guardian->setInfo(*curUser, buffedLvl(), armorToAdd);
		wandProc(*guardian, chargesPerCast());
		// Java: Sample.INSTANCE.play(Assets.Sounds.HIT_MAGIC, ...) -- audio.

	// Shooting the guardian at a location: spawn it.
	} else if (guardian == nullptr && buff != nullptr &&
	           buff->armor >= buff->armorToGuardian()) {

		const spd::Ref<EarthGuardian> newGuardian =
			spd::makeRef<EarthGuardian>();
		newGuardian->setInfo(*curUser, buffedLvl(), buff->armor);

		if (buff->powerOfManyTurns > 0) {
			// Java: Buff.affect(guardian, PowerOfMany.PowerBuff.class,
			//                   buff.powerOfManyTurns);
			Buff::affect<actors::hero::abilities::cleric::PowerBuff>(
				newGuardian, kPowerBuff, buff->powerOfManyTurns);
		}

		if (ch != nullptr) {
			// Java: ch.sprite.centerEmitter().burst(...) -- visual.
			wandProc(*ch, chargesPerCast());
			// Java passes `this`; the token has no class hierarchy, so the
			// base Wand name preserves `src instanceof Wand` for
			// Mob::damage()'s hero-sourced branch.
			ch->damage(damage, actors::Char::DamageSource(
			                       Wand::javaClassName()));

			if (!placeGuardian(bolt, ch, newGuardian)) {
				// Java: return; -- do not spawn the guardian or detach the
				// buff. The armor-attract burst is visual only.
				return;
			}
		} else {
			placeGuardian(bolt, nullptr, newGuardian);
		}

		// Java: guardian.sprite.centerEmitter().burst(...) -- visual.
		buff->detach();
		// Java: Sample.INSTANCE.play(...) -- audio.

	// Shooting at a location/enemy with no guardian being shot.
	} else {
		if (ch != nullptr) {
			// Java: ch.sprite.centerEmitter().burst(...) -- visual.
			wandProc(*ch, chargesPerCast());
			ch->damage(damage,
			           actors::Char::DamageSource(Wand::javaClassName()));
			// Java: Sample.INSTANCE.play(...) -- audio.

			if (guardian == nullptr) {
				// Java: the armor-attract burst on curUser -- visual only.
			} else {
				// Java: if (guardian.sprite != null) burst -- visual only.
				guardian->setInfo(*curUser, buffedLvl(), armorToAdd);
				if (ch->alignment == actors::Char::Alignment::ENEMY ||
				    ch->buff(kAmok) != nullptr) {
					guardian->aggro(ch);
				}
			}
		} else {
			levelOrThrow("WandOfLivingEarth::onZap").pressCell(cell);
		}
	}
}

// Java (:79-84).
WandOfLivingEarth::EarthGuardian* WandOfLivingEarth::findGuardian() {
	levels::Level& level = levelOrThrow("WandOfLivingEarth::findGuardian");
	for (const spd::Ref<actors::mobs::Mob>& m : level.mobs) {
		if (std::strcmp(m->javaClassName(), kEarthGuardian) == 0) {
			return static_cast<EarthGuardian*>(m.get());
		}
	}
	return nullptr;
}

// Java (:90-103).
int32_t WandOfLivingEarth::applyArmorGain(actors::Char* ch,
                                         spd::Ref<RockArmor>& buff,
                                         EarthGuardian* guardian,
                                         int32_t damage) {
	int32_t armorToAdd = damage;

	if ((guardian == nullptr || ch != guardian) &&
	    (ch == nullptr || ch->alignment == actors::Char::Alignment::ALLY ||
	     (ch->alignment == actors::Char::Alignment::NEUTRAL &&
	      !isMimic(*ch)))) {
		armorToAdd = 0;
	} else {
		if (buff == nullptr && guardian == nullptr) {
			if (curUser == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"WandOfLivingEarth::applyArmorGain: curUser is null "
					"(Java NPE'd at Buff.affect, "
					"WandOfLivingEarth.java:98)");
			}
			buff = Buff::affect<RockArmor>(refOf(*curUser), kRockArmor);
		}
		if (buff != nullptr) {
			buff->addArmor(buffedLvl(), armorToAdd);
		}
	}
	return armorToAdd;
}

// Java (:123-162): the placement half of the spawn branch. Returns false in
// Java's `closest == -1` case (the caller returns without detaching the buff).
bool WandOfLivingEarth::placeGuardian(
	const mechanics::Ballistica& bolt, actors::Char* ch,
	const spd::Ref<EarthGuardian>& guardian) {
	levels::Level& level = levelOrThrow("WandOfLivingEarth::placeGuardian");
	if (!bolt.collisionPos.has_value()) {
		spd::throwJavaException(
			"NullPointerException",
			"WandOfLivingEarth::placeGuardian: collisionPos is null");
	}
	const int32_t cell = *bolt.collisionPos;

	if (ch != nullptr) {
		if (curUser == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"WandOfLivingEarth::placeGuardian: curUser is null (Java "
				"NPE'd at curUser.pos, WandOfLivingEarth.java:138)");
		}
		int32_t closest = -1;
		for (const int32_t n : wu::PathFinder::NEIGHBOURS9) {
			const int32_t c = cell + n;
			if (c < 0 || c >= level.length()) {
				// Java indexes passable[c] unchecked -> AIOOBE at the edge.
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"WandOfLivingEarth::placeGuardian: passable[%d], length "
					"%d",
					c, level.length());
			}
			if (level.passable[static_cast<size_t>(c)] != 0 &&
			    actors::Actor::findChar(c) == nullptr &&
			    (closest == -1 ||
			     level.trueDistance(c, curUser->pos) <
			         level.trueDistance(closest, curUser->pos))) {
				closest = c;
			}
		}

		if (closest == -1) {
			return false;
		}
		guardian->pos = closest;
		addGuardian(guardian);
		if (ch->alignment == actors::Char::Alignment::ENEMY ||
		    ch->buff(kAmok) != nullptr) {
			guardian->aggro(ch);
		}
	} else {
		guardian->pos = cell;
		addGuardian(guardian);
	}
	return true;
}

// Java: GameScene.add(guardian, 1) (GameScene.java:1176-1185). GameScene::add
// (Mob) is not in the M1 scene port, so its body is reproduced here (the
// WandOfRegrowth::addLotus convention).
void WandOfLivingEarth::addGuardian(const spd::Ref<EarthGuardian>& guardian) {
	levels::Level& level = levelOrThrow("WandOfLivingEarth::addGuardian");
	level.mobs.add(guardian);

	// Java: delay = (float)Math.ceil(Actor.now() + delay) - Actor.now() with
	// delay = 1.
	const float delay =
		static_cast<float>(std::ceil(static_cast<double>(actors::Actor::now()) +
		                             1.0)) -
		actors::Actor::now();
	if (scenes::GameScene::scene != nullptr) {
		actors::Actor::addDelayed(guardian, delay);
		guardian->spendToWhole();
	}

	level.occupyCell(*guardian);
}

// Java (:200-204).
spd::String WandOfLivingEarth::upgradeStat2(int32_t level) {
	return spd::String(std::to_string(16 + 8 * level));
}

// Java (:206-212).
spd::String WandOfLivingEarth::upgradeStat3(int32_t level) {
	if (Dungeon::isChallenged(Challenges::NO_ARMOR)) {
		return spd::String(std::to_string(level)) + "-" +
		       spd::String(std::to_string(2 + level));
	}
	return spd::String(std::to_string(level)) + "-" +
	       spd::String(std::to_string(3 + 3 * level));
}

// Java (:214-222).
void WandOfLivingEarth::fx(
	const mechanics::Ballistica& bolt,
	const spd::Ref<com::watabou::utils::Callback>& callback) {
	fxBolt(effects::MagicMissile::EARTH, bolt, callback, Assets::Sounds::ZAP);
}

// Java (:224-243).
void WandOfLivingEarth::onHit(actors::Char* attacker,
                              actors::Char* defender, int32_t damage) {
	(void)defender;  // Java never reads it either.

	if (attacker == nullptr) {
		// Java NPEs at attacker.sprite / Buff.affect; callers (MagesStaff)
		// never pass null.
		spd::throwJavaException(
			"NullPointerException",
			"WandOfLivingEarth::onHit: attacker is null "
			"(WandOfLivingEarth.java:240)");
	}

	EarthGuardian* const guardian = findGuardian();

	const int32_t armor = Math::round(static_cast<float>(damage) * 0.33f *
	                                procChanceMultiplier(*attacker));

	if (guardian != nullptr) {
		// Java: guardian.sprite.centerEmitter().burst(...) -- visual.
		if (Dungeon::hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"WandOfLivingEarth::onHit: Dungeon.hero is null (Java NPE'd "
				"at guardian.setInfo, WandOfLivingEarth.java:238)");
		}
		guardian->setInfo(*Dungeon::hero, buffedLvl(), armor);
	} else {
		// Java: attacker.sprite.centerEmitter().burst(...) -- visual.
		Buff::affect<RockArmor>(refOf(*attacker), kRockArmor)
			->addArmor(buffedLvl(), armor);
	}
}

// Java (:245-259).
void WandOfLivingEarth::staffFx(
	weapon::melee::MagesStaff::StaffParticle& particle) {
	if (watabou::utils::Random::Int(10) == 0) {
		particle.color(watabou::utils::ColorMath::random(0xFFF568, 0x80791A));
	} else {
		particle.color(watabou::utils::ColorMath::random(0x805500, 0x332500));
	}
	particle.am = 1.0f;
	particle.setLifespan(2.0f);
	particle.setSize(1.0f, 2.0f);
	particle.shuffleXY(0.5f);
	const float dst = watabou::utils::Random::Float(11.0f);
	particle.x -= dst;
	particle.y += dst;
}

// ---------------------------------------------------------------------------
// RockArmor (:261-363)
// ---------------------------------------------------------------------------

// Java's instance initializer (:263-265).
WandOfLivingEarth::RockArmor::RockArmor() {
	type = buffType::POSITIVE;
}

// Java (:272-283).
bool WandOfLivingEarth::RockArmor::act() {
	if (powerOfManyTurns > 0) {
		powerOfManyTurns--;
		if (powerOfManyTurns <= 0) {
			powerOfManyTurns = 0;
			// Java: BuffIndicator.refreshHero(); -- UI only; the port's
			// BuffIndicator holds just the icon constants.
		}
	}
	spend(TICK);
	return true;
}

// Java (:285-289).
void WandOfLivingEarth::RockArmor::addArmor(int lvl, int toAdd) {
	wandLevel = Math::max(wandLevel, lvl);
	armor += toAdd;
	armor = Math::min(armor, 2 * armorToGuardian());
}

// Java (:291-293).
int WandOfLivingEarth::RockArmor::armorToGuardian() {
	return 8 + wandLevel * 4;
}

// Java (:295-304). Java's Char.damage()/Hero.defenseProc() call it; those
// sites are unported or refuse on this class, so it is reachable from tests
// and from a future port.
int WandOfLivingEarth::RockArmor::absorb(int damage) {
	const int block = damage - damage / 2;
	if (armor <= block) {
		detach();
		return damage - armor;
	}
	armor -= block;
	return damage - block;
}

// Java (:306-308).
bool WandOfLivingEarth::RockArmor::isEmpowered() {
	return powerOfManyTurns > 0;
}

// Java (:310-313).
int32_t WandOfLivingEarth::RockArmor::icon() {
	return ui::BuffIndicator::ARMOR;
}

// Java (:315-322).
void WandOfLivingEarth::RockArmor::tintIcon(watabou::noosa::Image& icon) {
	if (isEmpowered()) {
		icon.hardlight(1.8f, 1.8f, 0.6f);
	} else {
		icon.brightness(0.6f);
	}
}

// Java (:324-327).
float WandOfLivingEarth::RockArmor::iconFadePercent() {
	return Math::max(
		0.0f, static_cast<float>(armorToGuardian() - armor) /
		          static_cast<float>(armorToGuardian()));
}

// Java (:329-332).
spd::String WandOfLivingEarth::RockArmor::iconTextDisplay() {
	return spd::String(std::to_string(armor));
}

// Java (:334-341).
spd::String WandOfLivingEarth::RockArmor::desc() {
	spd::String desc =
		messages::Messages::get(messageClass(), "desc", armor,
		                        armorToGuardian());
	if (isEmpowered()) {
		desc = desc + spd::String("\n\n") +
		       messages::Messages::get(messageClass(), "desc_many",
		                               static_cast<int32_t>(powerOfManyTurns));
	}
	return desc;
}

// Java (:348-354).
void WandOfLivingEarth::RockArmor::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putInt(kWandLevel, wandLevel);
	bundle.putInt(kArmor, armor);
	bundle.putFloat(kPowerTurns, powerOfManyTurns);
}

void WandOfLivingEarth::RockArmor::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	wandLevel = bundle.getInt(kWandLevel);
	armor = bundle.getInt(kArmor);
	powerOfManyTurns = bundle.getFloat(kPowerTurns);
}

const char* WandOfLivingEarth::RockArmor::javaClassName() const {
	return kRockArmor;
}

bool WandOfLivingEarth::RockArmor::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kRockArmor) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* WandOfLivingEarth::RockArmor::messageClass()
	const {
	static const messages::MessageClass kChain{kRockArmor,
	                                            Buff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// EarthGuardian (:365-483)
// ---------------------------------------------------------------------------

// Java's instance initializer (:367-382) and the AllyBuff immunity block
// (:442-444).
WandOfLivingEarth::EarthGuardian::EarthGuardian() {
	// Java: spriteClass = EarthGuardianSprite.class; -- sprites unported.
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.EarthGuardianSprite";

	alignment = Alignment::ALLY;
	state = HUNTING;
	intelligentAlly = true;

	properties_.add(Char::Property::INORGANIC);

	WANDERING = spd::makeRef<Wandering>(*this);

	// Before other mobs.
	actPriority_ = actors::Actor::MOB_PRIO + 1;

	HP = HT = 0;

	// Java: immunities.add( AllyBuff.class );
	immunities.add(spd::String(kAllyBuff));
}

// Java (:386-397).
void WandOfLivingEarth::EarthGuardian::setInfo(
	actors::hero::Hero& hero, int32_t lvl, int32_t healthToAdd) {
	if (lvl > wandLevel) {
		wandLevel = lvl;
		HT = 16 + 8 * wandLevel;
	}
	if (HP != 0 && static_cast<Char&>(*this).sprite != nullptr) {
		static_cast<Char&>(*this).sprite->showStatusWithIcon(
			actors::sprites::CharSprite::POSITIVE,
			spd::String(std::to_string(healthToAdd).c_str()),
			effects::FloatingText::HEALING);
	}
	HP = Math::min(HT, HP + healthToAdd);
	// Half of the hero's evasion.
	defenseSkill_ = (hero.lvl + 4) / 2;
}

// Java (:399-403).
int32_t WandOfLivingEarth::EarthGuardian::attackSkill(Char* target) {
	(void)target;
	return 2 * defenseSkill_ + 5;
}

// Java (:405-409).
int32_t WandOfLivingEarth::EarthGuardian::attackProc(Char* enemy,
                                                     int32_t damage) {
	// Java: if (enemy instanceof Mob) ((Mob)enemy).aggro(this); -- Hero is the
	// only other direct Char subclass (the Amok/Dread convention).
	if (enemy != nullptr && enemy->asHero() == nullptr) {
		static_cast<actors::mobs::Mob*>(enemy)->aggro(this);
	}
	return Mob::attackProc(enemy, damage);
}

// Java (:411-414).
int32_t WandOfLivingEarth::EarthGuardian::damageRoll() {
	return wu::Random::NormalIntRange(2, 4 + Dungeon::scalingDepth() / 2);
}

// Java (:416-424).
int32_t WandOfLivingEarth::EarthGuardian::drRoll() {
	const int32_t dr = Mob::drRoll();
	if (Dungeon::isChallenged(Challenges::NO_ARMOR)) {
		return dr + wu::Random::NormalIntRange(wandLevel, 2 + wandLevel);
	}
	return dr + wu::Random::NormalIntRange(wandLevel, 3 + 3 * wandLevel);
}

// Java (:426-440).
spd::String WandOfLivingEarth::EarthGuardian::description() {
	spd::String desc = messages::Messages::get(messageClass(), "desc");

	// Java: Actor.chars().contains(this).
	bool inActorChars = false;
	for (const spd::Ref<actors::Actor>& a : actors::Actor::chars()) {
		if (a.get() == this) {
			inActorChars = true;
			break;
		}
	}

	if (inActorChars) {
		if (Dungeon::isChallenged(Challenges::NO_ARMOR)) {
			desc = desc + spd::String("\n\n") +
			       messages::Messages::get(messageClass(), "wand_info",
			                               wandLevel, 2 + wandLevel);
		} else {
			desc = desc + spd::String("\n\n") +
			       messages::Messages::get(messageClass(), "wand_info",
			                               wandLevel, 3 + 3 * wandLevel);
		}
	}
	return desc;
}

// Java (:449-461).
void WandOfLivingEarth::EarthGuardian::storeInBundle(
	spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	bundle.putInt(kDefense, defenseSkill_);
	bundle.putInt(kWandLevel, wandLevel);
}

void WandOfLivingEarth::EarthGuardian::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	defenseSkill_ = bundle.getInt(kDefense);
	wandLevel = bundle.getInt(kWandLevel);
}

const char* WandOfLivingEarth::EarthGuardian::javaClassName() const {
	return kEarthGuardian;
}

const messages::MessageClass* WandOfLivingEarth::EarthGuardian::messageClass()
	const {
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
	static const messages::MessageClass kGuardianClass{kEarthGuardian,
	                                                    &kNPCClass};
	return &kGuardianClass;
}

// Java (:463-481): the Wandering state that dissolves the guardian into hero
// armor when no enemy is in sight.
bool WandOfLivingEarth::EarthGuardian::Wandering::act(bool enemyInFOV,
                                                      bool justAlerted) {
	if (!enemyInFOV) {
		if (Dungeon::hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"EarthGuardian::Wandering::act: Dungeon.hero is null (Java "
				"NPE'd at Dungeon.hero.sprite, WandOfLivingEarth.java:472)");
		}

		Buff::affect<RockArmor>(Dungeon::hero, kRockArmor)
			->addArmor(guardian_.wandLevel, guardian_.HP);

		if (guardian_.buff(kPowerBuff) != nullptr) {
			// Java (:469-470): Buff.affect(Dungeon.hero, RockArmor.class)
			//   .powerOfManyTurns = buff(PowerBuff.class).cooldown()+1;
			Buff::affect<RockArmor>(Dungeon::hero, kRockArmor)
				->powerOfManyTurns =
				guardian_.buff(kPowerBuff)->cooldown() + 1.0f;
		}

		// Java: Dungeon.hero.sprite.centerEmitter().burst(...) -- visual.
		guardian_.destroy();
		// Java: sprite.die(); -- the sprite is null only in the headless
		// world; CharSprite::die() is ported.
		if (static_cast<Char&>(guardian_).sprite != nullptr) {
			static_cast<Char&>(guardian_).sprite->die();
		}
		return true;
	}
	return Mob::Wandering::act(enemyInFOV, justAlerted);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* WandOfLivingEarth::javaClassName() const {
	return kName;
}

const messages::MessageClass* WandOfLivingEarth::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, DamageWand::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* WandOfLivingEarth::messageClass() const {
	return staticMessageClass();
}

bool WandOfLivingEarth::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       DamageWand::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stubs for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegisteredWandOfLivingEarth = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfLivingEarth",
	WandOfLivingEarth);

const bool kRegisteredRockArmor = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfLivingEarth$RockArmor",
	WandOfLivingEarth::RockArmor);

const bool kRegisteredEarthGuardian = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfLivingEarth$EarthGuardian",
	WandOfLivingEarth::EarthGuardian);

}  // namespace

}  // namespace wands
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
