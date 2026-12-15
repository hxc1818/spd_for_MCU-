// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. Smite (SPN v4.0.3), implementation. Smite.h owns the port's scope
// and its TODOs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/Smite.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KindOfWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace spells {

namespace {

namespace wu = spd::game::com::watabou::utils;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.Smite";
const char* const kTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"Smite$SmiteTracker";
const char* const kWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon";

// Java: HeroIcon.SMITE (:50). HeroIcon is UI-only.
constexpr int32_t HERO_ICON_SMITE = 54;

Smite& smiteInstance() {
	static Smite instance;
	return instance;
}

[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

Hero& requireHero(const char* where) {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.hero is null", where);
	}
	return *Dungeon::hero;
}

spd::Ref<Char> charRef(Char& ch, const char* where) {
	spd::Ref<Char> ref = ch.weak_from_this().lock();
	if (!ref) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: %s has no shared owner, so Buff cannot take a Ref<Char>",
			where, ch.javaClassName());
	}
	return ref;
}

bool boolAt(const spd::game::com::watabou::utils::BoolArray& a, int32_t i,
            const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)] != 0;
}

// Java: Hero.heroDamageIntRange(min, max) (Hero.java:713-719). The
// ThirteenLeafClover branch is unported, but alterHeroDamageChance() is 0
// without the trinket, so the Random.Float() draw is kept and the branch is
// unreachable in this build.
int32_t heroDamageIntRange(int32_t min, int32_t max) {
	const float roll = wu::Random::Float();
	if (roll < 0.0f) {
		unportedMethod("Smite::bonusDmg(damage)", "ThirteenLeafClover");
	}
	return wu::Random::NormalIntRange(min, max);
}

}  // namespace

Smite& Smite::INSTANCE = smiteInstance();

// ---------------------------------------------------------------------------
// Smite$SmiteTracker (:130).
// ---------------------------------------------------------------------------

const char* Smite::SmiteTracker::javaClassName() const {
	return kTrackerName;
}

bool Smite::SmiteTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kTrackerName) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Smite::SmiteTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kTrackerName, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// The spell (:44-132).
// ---------------------------------------------------------------------------

// Java (:48-51).
int32_t Smite::icon() {
	return HERO_ICON_SMITE;
}

// Java (:53-56): no auto-aim.
int32_t Smite::targetingFlags() {
	return mechanics::Ballistica::STOP_TARGET;
}

// Java (:58-63).
spd::String Smite::desc() {
	Hero& hero = requireHero("Smite::desc");
	const int32_t min = 5 + hero.lvl / 2;
	const int32_t max = 10 + hero.lvl;
	return messages::Messages::get(messageClass(), "desc", min, max) +
	       "\n\n" +
	       messages::Messages::get(
		       messageClass(), "charge_cost",
		       static_cast<int32_t>(chargeUse(hero)));
}

// Java (:65-68).
float Smite::chargeUse(Hero& hero) {
	(void)hero;
	return 2.0f;
}

// Java (:70-73).
bool Smite::canCast(Hero& hero) {
	return ClericSpell::canCast(hero) && hero.subClass == HeroSubClass::PALADIN;
}

// Java (:75-118).
void Smite::onTargetSelected(items::artifacts::HolyTome& tome, Hero& hero,
                             std::optional<int32_t> target) {
	if (!target.has_value()) {
		return;
	}
	const int32_t cell = *target;

	Char* const enemy = Actor::findChar(cell);
	if (enemy == nullptr || enemy == &hero) {
		// GLog.w(Messages.get(this, "no_target")) -- the message log.
		return;
	}

	// Applied here because of projecting.
	const spd::Ref<SmiteTracker> tracker =
		buffs::Buff::affect<SmiteTracker>(charRef(hero, "Smite::onTargetSelected"),
		                                  kTrackerName);
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Smite::onTargetSelected: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.heroFOV, Smite.java:89)");
	}
	if (hero.isCharmedBy(*enemy) ||
	    !boolAt(Dungeon::level->heroFOV, cell, "Smite::onTargetSelected") ||
	    !hero.canAttack(enemy)) {
		// GLog.w(Messages.get(this, "invalid_enemy")) -- the message log.
		tracker->detach();
		return;
	}

	// hero.sprite.attack(enemy.pos, callback) is VFX; the callback body below
	// runs immediately.
	// AttackIndicator.target(enemy) -- UI-only.

	float accMult = 1.0f;
	const spd::Ref<items::KindOfWeapon> attackWeapon =
		hero.belongings.attackingWeapon();
	if (attackWeapon == nullptr ||
	    !attackWeapon->isInstanceOf(kWeapon) ||
	    std::static_pointer_cast<items::weapon::Weapon>(attackWeapon)
	            ->STRReq() <= hero.STR()) {
		accMult = static_cast<float>(Char::INFINITE_ACCURACY);
	}
	if (hero.attack(enemy, 1.0f, 0.0f, accMult)) {
		// Sample.INSTANCE.play(Assets.Sounds.HIT_STRONG) -- audio only.
		// enemy.sprite.burst(0xFFFFFFFF, 10) -- VFX only.
	}
	tracker->detach();

	buffs::Invisibility::dispel();

	hero.spendAndNext(hero.attackDelay());
	onSpellCast(tome, hero);
}

// Java (:120-128).
int32_t Smite::bonusDmg(Hero& attacker, Char& defender) {
	const int32_t min = 5 + attacker.lvl / 2;
	const int32_t max = 10 + attacker.lvl;
	if (Char::hasProp(&defender, Char::Property::UNDEAD) ||
	    Char::hasProp(&defender, Char::Property::DEMONIC)) {
		return max;
	}
	return heroDamageIntRange(min, max);
}

const messages::MessageClass* Smite::messageClass() const {
	static const messages::MessageClass kChain{
		kName, TargetedClericSpell::messageClass()};
	return &kChain;
}

namespace {

const bool kRegisteredSmiteTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"Smite$SmiteTracker",
	Smite::SmiteTracker);

}  // namespace

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
