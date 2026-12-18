// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.
// KindOfWeapon (SPN v4.0.3), implementation. KindOfWeapon.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KindOfWeapon.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"
#include "game/com/watabou/noosa/audio/Sample.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.KindOfWeapon";
const char* const kHeroName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";

// Java: owner instanceof Hero. Hero has no subclasses in the Java tree, so
// the exact-name compare is the same test; documented here because it is an
// instanceof stand-in, not a class equality the Java source spells.
bool isHero(const actors::Char* ch) {
	return ch != nullptr &&
	       std::strcmp(ch->javaClassName(), kHeroName) == 0;
}

}  // namespace

bool KindOfWeapon::isSwiftEquipping = false;

// Java (:49-92).
void KindOfWeapon::execute(actors::hero::Hero* hero,
                           const spd::String& action) {
	if (hero != nullptr && action.equals(AC_EQUIP)) {
		unportedMethod("KindOfWeapon::execute(champion equip)",
		               "Hero, HeroSubClass, Belongings and WndOptions");
	}
	EquipableItem::execute(hero, action);
}

// Java (:94-97).
bool KindOfWeapon::isEquipped(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		return false;
	}
	return hero->belongings.weapon().get() == this ||
	       hero->belongings.secondWep().get() == this;
}

// Java (:101-103).
float KindOfWeapon::timeToEquip(actors::hero::Hero* hero) {
	return isSwiftEquipping ? 0.0f : EquipableItem::timeToEquip(hero);
}

// Java (:105-159).
bool KindOfWeapon::doEquip(actors::hero::Hero* hero) {
	(void)hero;
	unportedMethod("KindOfWeapon::doEquip",
	               "Hero, Belongings, Talent, Badges, Buff and GLog");
}

// Java (:161-206).
bool KindOfWeapon::equipSecondary(actors::hero::Hero* hero) {
	(void)hero;
	unportedMethod("KindOfWeapon::equipSecondary",
	               "Hero, Belongings, Talent, Badges, Buff and GLog");
}

// Java (:208-232).
bool KindOfWeapon::doUnequip(actors::hero::Hero* hero, bool collect,
                             bool single) {
	(void)hero;
	(void)collect;
	(void)single;
	unportedMethod("KindOfWeapon::doUnequip", "Hero::belongings");
}

// Java (:234-243).
int KindOfWeapon::min() {
	return min(buffedLvl());
}

int KindOfWeapon::max() {
	return max(buffedLvl());
}

// Java (:245-251).
int KindOfWeapon::damageRoll(actors::Char* owner) {
	if (isHero(owner)) {
		// Hero.heroDamageIntRange still draws Random.Float() for the clover
		// before its NormalIntRange, so the RNG order is Hero.cpp's.
		return actors::hero::Hero::heroDamageIntRange(min(), max());
	}
	return watabou::utils::Random::NormalIntRange(min(), max());
}

// Java (:253-263).
float KindOfWeapon::accuracyFactor(actors::Char* owner,
                                   actors::Char* target) {
	(void)owner;
	(void)target;
	return 1.0f;
}

float KindOfWeapon::delayFactor(actors::Char* owner) {
	(void)owner;
	return 1.0f;
}

int KindOfWeapon::reachFactor(actors::Char* owner) {
	(void)owner;
	return 1;
}

// Java (:265-279): distance test, then a PathFinder distance map over
// non-solid cells with every other char blocking.
bool KindOfWeapon::canReach(actors::Char* owner, int32_t target) {
	if (owner == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"KindOfWeapon::canReach: owner is null (Java NPE'd at owner.pos, "
			"KindOfWeapon.java:267)");
	}
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"KindOfWeapon::canReach: Dungeon.level is null "
			"(KindOfWeapon.java:267)");
	}
	const int reach = reachFactor(owner);
	if (Dungeon::level->distance(owner->pos, target) > reach) {
		return false;
	}
	watabou::utils::BoolArray passable = watabou::utils::BArray::not_(Dungeon::level->solid);
	for (const spd::Ref<actors::Actor>& actor : actors::Actor::chars()) {
		actors::Char* const ch = actor->asChar();
		if (ch != nullptr && ch != owner) {
			passable[static_cast<size_t>(ch->pos)] = 0;
		}
	}
	watabou::utils::PathFinder::buildDistanceMap(target, passable, reach);
	return watabou::utils::PathFinder::distance[static_cast<size_t>(owner->pos)] <=
	       reach;
}

// Java (:281-287).
int KindOfWeapon::defenseFactor(actors::Char* owner) {
	(void)owner;
	return 0;
}

int KindOfWeapon::proc(actors::Char* attacker, actors::Char* defender,
                       int damage) {
	(void)attacker;
	(void)defender;
	return damage;
}

// Java (:289-291): Sample.INSTANCE.play(hitSound, 1, pitch * hitSoundPitch).
void KindOfWeapon::hitSound(float pitch) {
	const char* const asset =
		hitSound_.empty() ? Assets::Sounds::HIT : hitSound_.c_str();
	watabou::noosa::Sample::instance().play(asset, 1.0f,
	                                       pitch * hitSoundPitch);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const messages::MessageClass* KindOfWeapon::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kEquipableClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem",
		&kItemClass};
	static const messages::MessageClass kKindOfWeaponClass{kName,
	                                                       &kEquipableClass};
	return &kKindOfWeaponClass;
}

const messages::MessageClass* KindOfWeapon::messageClass() const {
	return staticMessageClass();
}

bool KindOfWeapon::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       EquipableItem::isInstanceOf(javaClassName);
}

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
