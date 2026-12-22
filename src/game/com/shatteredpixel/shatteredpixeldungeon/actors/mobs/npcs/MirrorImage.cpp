// SPD-MCU -- port of ...actors.mobs.npcs.MirrorImage (SPN v4.0.3),
// implementation. MirrorImage.h owns the scope and the seam notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/MirrorImage.h"

#include <cstdint>
#include <cstring>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/BodyForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/HolyWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KindOfWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/WornShortsword.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MirrorSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {
namespace npcs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.MirrorImage";
const char* const kMirrorInvis =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs."
	"MirrorImage$MirrorInvis";

const char* const kToxicGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas";
const char* const kCorrosiveGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.CorrosiveGas";
const char* const kBurning =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
const char* const kAllyBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AllyBuff";
const char* const kBodyFormBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.BodyForm$"
	"BodyFormBuff";
const char* const kHolyWepBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.HolyWeapon$"
	"HolyWepBuff";

// Java: private static final String HEROID = "hero_id"; (:89)
const char* const HEROID = "hero_id";

// The Messages chain MirrorInvis walks: MirrorInvis -> Invisibility ->
// FlavourBuff -> Buff -> Actor -> java.lang.Object.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kActorClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kObjectClass};
const messages::MessageClass kBuffClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff",
	&kActorClass};
const messages::MessageClass kFlavourBuffClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.FlavourBuff",
	&kBuffClass};
const messages::MessageClass kInvisibilityClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Invisibility",
	&kFlavourBuffClass};
const messages::MessageClass kMirrorInvisClass{kMirrorInvis,
                                               &kInvisibilityClass};

// The Messages class chain MirrorImage.java walks: MirrorImage -> NPC -> Mob
// -> Char -> Actor -> java.lang.Object.
const messages::MessageClass kCharClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Char", &kActorClass};
const messages::MessageClass kMobClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mob", &kCharClass};
const messages::MessageClass kNpcClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.NPC",
	&kMobClass};
const messages::MessageClass kMirrorImageClass{kName, &kNpcClass};

// Java: com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.
// HolyWeapon.INSTANCE is the damage source; -fno-rtti records its class name.
const char* const kHolyWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.HolyWeapon";

}  // namespace

// ---------------------------------------------------------------------------
// MirrorInvis
// ---------------------------------------------------------------------------

// Java's instance initializer (:224-226).
MirrorImage::MirrorInvis::MirrorInvis() {
	announced = false;
}

// Java: @Override public int icon() (:228-231) -- return BuffIndicator.NONE;
int32_t MirrorImage::MirrorInvis::icon() {
	return ui::BuffIndicator::NONE;
}

const char* MirrorImage::MirrorInvis::javaClassName() const {
	return kMirrorInvis;
}

bool MirrorImage::MirrorInvis::isInstanceOf(const char* javaClassName) const {
	// Own name first, then the base chain. Buff::isInstanceOf deliberately
	// stops at Buff (Buff.cpp: no ported query asks above it); MirrorInvis's
	// Java ancestry is MirrorInvis -> Invisibility -> FlavourBuff -> Buff ->
	// Actor -> Object, so the two root links are answered here too, with the
	// names the message chain already pins.
	return std::strcmp(javaClassName, kMirrorInvis) == 0 ||
	       std::strcmp(javaClassName, kActorClass.name) == 0 ||
	       std::strcmp(javaClassName, kObjectClass.name) == 0 ||
	       buffs::Invisibility::isInstanceOf(javaClassName);
}

const messages::MessageClass* MirrorImage::MirrorInvis::messageClass() const {
	return &kMirrorInvisClass;
}

// ---------------------------------------------------------------------------
// MirrorImage
// ---------------------------------------------------------------------------

// Java's instance initializers (:52-63, :215-220).
MirrorImage::MirrorImage() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.MirrorSprite";

	HP = HT = 1;
	defenseSkill_ = 1;

	alignment = Alignment::ALLY;
	state = HUNTING;

	// before other mobs
	actPriority_ = MOB_PRIO + 1;

	immunities.add(spd::String(kToxicGas));
	immunities.add(spd::String(kCorrosiveGas));
	immunities.add(spd::String(kBurning));
	immunities.add(spd::String(kAllyBuff));
}

// Java: @Override protected boolean act() (:69-87).
bool MirrorImage::act() {
	if (hero == nullptr) {
		const spd::Ref<Actor> found = Actor::findById(heroID);
		Char* const foundChar = found != nullptr ? found->asChar() : nullptr;
		hero = foundChar != nullptr ? foundChar->asHero() : nullptr;
		if (hero == nullptr) {
			die();
			// Java: sprite.killAndErase();
			if (static_cast<Char&>(*this).sprite != nullptr) {
				static_cast<Char&>(*this).sprite->killAndErase();
			}
			return true;
		}
	}

	// Java: if (hero.tier() != armTier) { armTier = hero.tier();
	//     ((MirrorSprite)sprite).updateArmor( armTier ); } (:81-84)
	if (hero->tier() != armTier) {
		armTier = hero->tier();
		if (static_cast<Char&>(*this).sprite != nullptr) {
			static_cast<::spd::game::com::shatteredpixel::
			               shatteredpixeldungeon::actors::sprites::
			                   MirrorSprite*>(
				static_cast<Char&>(*this).sprite)
				->updateArmor(armTier);
		}
	}

	return NPC::act();
}

// Java: @Override public void storeInBundle( Bundle bundle ) (:91-95).
void MirrorImage::storeInBundle(spd::Bundle& bundle) const {
	NPC::storeInBundle(bundle);
	bundle.putInt(HEROID, heroID);
}

// Java: @Override public void restoreFromBundle( Bundle bundle ) (:97-101).
void MirrorImage::restoreFromBundle(spd::Bundle& bundle) {
	NPC::restoreFromBundle(bundle);
	heroID = bundle.getInt(HEROID);
}

// Java: public void duplicate( Hero hero ) (:103-107).
void MirrorImage::duplicate(hero::Hero& hero) {
	this->hero = &hero;
	heroID = this->hero->id();
	// Java: Buff.affect(this, MirrorInvis.class, Short.MAX_VALUE);
	buffs::Buff::affect<MirrorInvis>(shared_from_this(), kMirrorInvis,
	                                32767.0f);  // Short.MAX_VALUE
}

// Java: @Override public int damageRoll() (:109-118).
int32_t MirrorImage::damageRoll() {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MirrorImage::damageRoll(): hero is null (Java NPE'd at "
			"hero.belongings, MirrorImage.java:112)");
	}
	int32_t damage;
	if (hero->belongings.weapon() != nullptr) {
		damage = hero->belongings.weapon()->damageRoll(this);
	} else {
		damage = hero->damageRoll();  // handles ring of force
	}
	return (damage + 1) / 2;  // half hero damage, rounded up
}

// Java: @Override public int attackSkill( Char target ) (:120-129).
int32_t MirrorImage::attackSkill(Char* target) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MirrorImage::attackSkill(): hero is null (Java NPE'd at "
			"hero.lvl, MirrorImage.java:123)");
	}
	int32_t attackSkill = 9 + hero->lvl;
	// RingOfAccuracy.accuracyMultiplier(hero) is 1 without a ring; no ring
	// instance can exist in this build, so this is Java's exact no-gear value.
	attackSkill = static_cast<int32_t>(static_cast<float>(attackSkill) * 1.0f);
	if (hero->belongings.attackingWeapon() != nullptr) {
		attackSkill = static_cast<int32_t>(
			static_cast<float>(attackSkill) *
			hero->belongings.attackingWeapon()->accuracyFactor(this, target));
	}
	return attackSkill;
}

// Java: @Override public int defenseSkill(Char enemy) (:131-143).
int32_t MirrorImage::defenseSkill(Char* enemy) {
	if (hero != nullptr) {
		const int32_t baseEvasion = 4 + hero->lvl;
		// RingOfEvasion.evasionMultiplier(hero) is 1 without a ring (the
		// attackSkill note).
		const int32_t heroEvasion =
			static_cast<int32_t>(static_cast<float>(4 + hero->lvl) * 1.0f);

		// if the hero has more/less evasion, 50% of it is applied
		// includes ring of evasion boost
		return Mob::defenseSkill(enemy) * (baseEvasion + heroEvasion) / 2;
	}
	return 0;
}

// Java: @Override public float attackDelay() (:145-148).
float MirrorImage::attackDelay() {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MirrorImage::attackDelay(): hero is null (Java NPE'd at "
			"hero.attackDelay, MirrorImage.java:147)");
	}
	return hero->attackDelay();  // handles ring of furor
}

// Java: @Override protected boolean canAttack(Char enemy) (:150-153).
bool MirrorImage::canAttack(Char* enemy) {
	if (Mob::canAttack(enemy)) {
		return true;
	}
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MirrorImage::canAttack(): hero is null (Java NPE'd at "
			"hero.belongings, MirrorImage.java:152)");
	}
	return hero->belongings.weapon() != nullptr &&
	       hero->belongings.weapon()->canReach(this, enemy->pos);
}

// Java: @Override public int drRoll() (:155-163).
int32_t MirrorImage::drRoll() {
	const int32_t dr = Char::drRoll();
	if (hero != nullptr && hero->belongings.weapon() != nullptr) {
		return dr + watabou::utils::Random::NormalIntRange(
			            0, hero->belongings.weapon()->defenseFactor(this) / 2);
	}
	return dr;
}

// Java: @Override public int attackProc( Char enemy, int damage ) (:165-199).
int32_t MirrorImage::attackProc(Char* enemy, int32_t damage) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MirrorImage::attackProc(): hero is null (Java NPE'd at "
			"hero.belongings, MirrorImage.java:177)");
	}

	int32_t result = Char::attackProc(enemy, damage);

	const spd::Ref<buffs::Buff> mirrorInvisBuff = buff(kMirrorInvis);
	if (mirrorInvisBuff != nullptr) {
		mirrorInvisBuff->detach();
	}

	if (enemy->asHero() == nullptr) {  // enemy instanceof Mob
		static_cast<Mob*>(enemy)->aggro(this);
	}
	if (hero->belongings.weapon() != nullptr) {
		result = hero->belongings.weapon()->proc(this, enemy, result);
		if (!enemy->isAlive() && enemy == Dungeon::hero.get()) {
			// Java: Dungeon.fail(this);
			//       GLog.n( Messages.capitalize(Messages.get(Char.class,
			//           "kill", name())) );
			Dungeon::fail(spd::findClass(javaClassName()));
			utils::GLog::n(messages::Messages::capitalize(
				messages::Messages::get(&kCharClass, "kill",
				                        messages::Messages::get(
				                            &kMirrorImageClass, "name")))
				.str());
		}
		return result;
	} else {
		// hero benefits from holy weapon and body form when unarmed, so do
		// mirror images
		const bool wasEnemy = enemy->alignment == Alignment::ENEMY;
		const spd::Ref<buffs::Buff> bodyForm = hero->buff(kBodyFormBuff);
		if (bodyForm != nullptr &&
		    static_cast<hero::spells::BodyForm::BodyFormBuff*>(bodyForm.get())
		            ->enchant() != nullptr) {
			// Java: damage = hero.buff(BodyFormBuff.class).enchant().proc(
			//     new WornShortsword(), this, enemy, damage);
			items::weapon::melee::WornShortsword sword;
			result = static_cast<hero::spells::BodyForm::BodyFormBuff*>(
			             bodyForm.get())
			             ->enchant()
			             ->proc(sword, *this, *enemy, result);
		}
		if (!wasEnemy || enemy->alignment == Alignment::ENEMY) {
			if (hero->buff(kHolyWepBuff) != nullptr) {
				// Java: int dmg = hero.subClass == HeroSubClass.PALADIN ? 6 : 2;
				//       enemy.damage(Math.round(dmg *
				//           Weapon.Enchantment.genericProcChanceMultiplier(this)),
				//           HolyWeapon.INSTANCE);
				const int32_t dmg =
					hero->subClass == hero::HeroSubClass::PALADIN ? 6 : 2;
				enemy->damage(
					spd::Math::round(
						static_cast<float>(dmg) *
						items::weapon::Weapon::Enchantment::
							genericProcChanceMultiplier(*this)),
					Char::DamageSource(kHolyWeapon));
			}
		}
		return result;
	}
}

const char* MirrorImage::javaClassName() const {
	return kName;
}

// Java: @Override public CharSprite sprite() (:201-213).
actors::sprites::CharSprite* MirrorImage::sprite() {
	actors::sprites::CharSprite* const s = Mob::sprite();

	const spd::Ref<Actor> found = Actor::findById(heroID);
	Char* const foundChar = found != nullptr ? found->asChar() : nullptr;
	hero = foundChar != nullptr ? foundChar->asHero() : nullptr;
	if (hero != nullptr) {
		armTier = hero->tier();
	} else {
		armTier = 1;
	}
	if (s != nullptr) {
		static_cast<::spd::game::com::shatteredpixel::shatteredpixeldungeon::
		                actors::sprites::MirrorSprite*>(s)
			->updateArmor(armTier);
	}
	return s;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.MirrorImage",
	MirrorImage);

const bool kMirrorInvisRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs."
	"MirrorImage$MirrorInvis",
	MirrorImage::MirrorInvis);

}  // namespace

}  // namespace npcs
}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
