// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.rogue.DeathMark (SPN v4.0.3), implementation. DeathMark.h owns
// the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/rogue/DeathMark.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Cripple.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Terror.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace abilities {
namespace rogue {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.rogue."
	"DeathMark";
const char* const kDoubleMarkTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.rogue."
	"DeathMark$DoubleMarkTracker";
const char* const kDeathMarkTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.rogue."
	"DeathMark$DeathMarkTracker";

const char* const kBarrier =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Barrier";
const char* const kCripple =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple";
const char* const kTerror =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Terror";

// Java: private static String INITIAL_HP = "initial_hp"; (:227).
const char* const INITIAL_HP = "initial_hp";

spd::Ref<Char> requireCharRef(Char& ch, const char* where) {
	spd::Ref<Char> ref = ch.weak_from_this().lock();
	if (!ref) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: unmanaged Char (%s); the buff factory needs the shared "
			"reference Java's GC always had",
			where, ch.javaClassName());
	}
	return ref;
}

Hero& requireHero(const char* where) {
	if (!Dungeon::hero) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.hero is null", where);
	}
	return *Dungeon::hero;
}

levels::Level& requireLevel(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

bool flagAt(const watabou::utils::BoolArray& a, int32_t pos,
            const char* where) {
	if (pos < 0 || static_cast<size_t>(pos) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, pos,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(pos)] != 0;
}

}  // namespace

const char* DoubleMarkTracker::javaClassName() const {
	return kDoubleMarkTracker;
}

bool DoubleMarkTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kDoubleMarkTracker) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* DoubleMarkTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kDoubleMarkTracker, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// Java's instance initializer (:155-158).
DeathMarkTracker::DeathMarkTracker() {
	type = buffType::NEGATIVE;
	announced = true;
}

// Java (:182-189).
bool DeathMarkTracker::attachTo(Char& target) {
	if (buffs::FlavourBuff::attachTo(target)) {
		target.deathMarked = true;
		return true;
	}
	return false;
}

// Java (:191-207). The sprite flash/blood burst and Sample audio are skipped
// (CharSprite is unported, the only representable sprite is null).
void DeathMarkTracker::detach() {
	buffs::FlavourBuff::detach();
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"DeathMark$DeathMarkTracker::detach: target is null");
	}
	target->deathMarked = false;
	if (!target->isAlive()) {
		target->die();
		Hero& hero = requireHero("DeathMark$DeathMarkTracker::detach");
		const int32_t shld = spd::Math::round(
			initialHP * (0.125f *
			             hero.pointsInTalent(Talent::DEATHLY_DURABILITY)));
		if (shld > 0 && target->alignment != Char::Alignment::ALLY) {
			// Java: Dungeon.hero.sprite.showStatusWithIcon(...); -- skipped.
			buffs::Buff::affect<buffs::Barrier>(
				requireCharRef(hero, "DeathMark$DeathMarkTracker::detach"),
				kBarrier)
				->setShield(shld);
		}
	}
}

// Java (:210-225). Same as detach() minus the second die().
void DeathMarkTracker::detachOnDeath() {
	buffs::FlavourBuff::detach();
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"DeathMark$DeathMarkTracker::detachOnDeath: target is null");
	}
	target->deathMarked = false;
	if (!target->isAlive()) {
		Hero& hero = requireHero("DeathMark$DeathMarkTracker::detachOnDeath");
		const int32_t shld = spd::Math::round(
			initialHP * (0.125f *
			             hero.pointsInTalent(Talent::DEATHLY_DURABILITY)));
		if (shld > 0 && target->alignment != Char::Alignment::ALLY) {
			buffs::Buff::affect<buffs::Barrier>(
				requireCharRef(hero,
				               "DeathMark$DeathMarkTracker::detachOnDeath"),
				kBarrier)
				->setShield(shld);
		}
	}
}

// Java (:160-163).
int32_t DeathMarkTracker::icon() {
	return ui::BuffIndicator::INVERT_MARK;
}

// Java (:165-168): icon.hardlight(1f, 0.2f, 0.2f).
void DeathMarkTracker::tintIcon(watabou::noosa::Image& icon) {
	icon.hardlight(1.0f, 0.2f, 0.2f);
}

// Java (:170-173).
float DeathMarkTracker::iconFadePercent() {
	return spd::Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

// Java (:175-179).
void DeathMarkTracker::setInitialHP(int32_t hp) {
	if (initialHP < hp) {
		initialHP = hp;
	}
}

// Java (:229-239).
void DeathMarkTracker::storeInBundle(spd::Bundle& bundle) const {
	buffs::FlavourBuff::storeInBundle(bundle);
	bundle.putInt(INITIAL_HP, initialHP);
}

void DeathMarkTracker::restoreFromBundle(spd::Bundle& bundle) {
	buffs::FlavourBuff::restoreFromBundle(bundle);
	initialHP = bundle.getInt(INITIAL_HP);
}

const char* DeathMarkTracker::javaClassName() const {
	return kDeathMarkTracker;
}

bool DeathMarkTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kDeathMarkTracker) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* DeathMarkTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kDeathMarkTracker, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// Java's instance initializer (:51-53).
DeathMark::DeathMark() {
	baseChargeUse = 25.0f;
}

// Java (:55-58).
spd::String DeathMark::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:60-63). A SHADOW: ArmorAbility::targetedPos is non-virtual here.
int32_t DeathMark::targetedPos(Char& user, int32_t dst) {
	(void)user;
	return dst;
}

// Java (:65-73). Math.pow is double in Java; the compound assignment narrows.
float DeathMark::chargeUse(Hero& hero) {
	float charge = ArmorAbility::chargeUse(hero);
	if (hero.buff(kDoubleMarkTracker) != nullptr) {
		// reduced charge use by 30%/50%/65%/75%
		charge = static_cast<float>(
			static_cast<double>(charge) *
			spd::Math::pow(
				0.707, static_cast<double>(
				           hero.pointsInTalent(Talent::DOUBLE_MARK))));
	}
	return charge;
}

// Java (:75-107).
//
// ORDER NOTE: Java charges the armor before hero.next() and the Double Mark
// swap. ClassArmor is unported, so the refusal is deferred to the end of the
// method so the representable hero-side statements still run (DeathMark.h).
void DeathMark::activate(items::armor::ClassArmor& armor, Hero& hero,
                         int32_t target) {
	(void)armor;  // only the loud refusal below would touch it.

	// Java's `Integer target` is null or a cell; negative is the port's null.
	if (target < 0) {
		return;
	}

	Char* const ch = Actor::findChar(target);
	levels::Level& level = requireLevel("DeathMark::activate");

	if (ch == nullptr ||
	    !flagAt(level.heroFOV, target, "DeathMark::activate(heroFOV)")) {
		// Java: GLog.w(Messages.get(this, "no_target")); -- unported log.
		return;
	} else if (ch->alignment != Char::Alignment::ENEMY) {
		// Java: GLog.w(Messages.get(this, "ally_target")); -- unported log.
		return;
	}

	buffs::Buff::affect<DeathMarkTracker>(
		requireCharRef(*ch, "DeathMark::activate"), kDeathMarkTracker,
		DeathMarkTracker::DURATION)
		->setInitialHP(ch->HP);

	// Java: hero.sprite.zap(target); -- CharSprite is unported, skipped.

	hero.next();

	if (hero.buff(kDoubleMarkTracker) != nullptr) {
		hero.buff(kDoubleMarkTracker)->detach();
	} else if (hero.hasTalent(Talent::DOUBLE_MARK)) {
		buffs::Buff::affect<DoubleMarkTracker>(
			requireCharRef(hero, "DeathMark::activate"), kDoubleMarkTracker,
			0.01f);
	}

	// LOUD STUB: armor.charge -= chargeUse(hero); armor.updateQuickslot();
	items::unportedMethod("DeathMark::activate(armor)",
	                      "ClassArmor::charge and ClassArmor::updateQuickslot");
}

// Java (:109-135).
void DeathMark::processFearTheReaper(Char& ch) {
	if (ch.HP > 0 || ch.buff(kDeathMarkTracker) == nullptr) {
		return;
	}

	Hero& hero = requireHero("DeathMark::processFearTheReaper");
	if (hero.hasTalent(Talent::FEAR_THE_REAPER)) {
		if (hero.pointsInTalent(Talent::FEAR_THE_REAPER) >= 2) {
			buffs::Buff::prolong<buffs::Terror>(
				requireCharRef(ch, "DeathMark::processFearTheReaper"),
				kTerror, 5.0f)
				->object = hero.id();
		}
		buffs::Buff::prolong<buffs::Cripple>(
			requireCharRef(ch, "DeathMark::processFearTheReaper"), kCripple,
			5.0f);

		if (hero.pointsInTalent(Talent::FEAR_THE_REAPER) >= 3) {
			levels::Level& level =
				requireLevel("DeathMark::processFearTheReaper");
			watabou::utils::BoolArray passable =
				watabou::utils::BArray::not_(level.solid, nullptr);
			watabou::utils::PathFinder::buildDistanceMap(ch.pos, passable, 3);

			for (const spd::Ref<Actor>& near : Actor::chars()) {
				Char* const nearChar = near->asChar();
				if (nearChar == nullptr || nearChar == &ch) {
					continue;
				}
				if (nearChar->alignment != Char::Alignment::ENEMY) {
					continue;
				}
				if (nearChar->pos < 0 ||
				    static_cast<size_t>(nearChar->pos) >=
					    watabou::utils::PathFinder::distance.size() ||
				    watabou::utils::PathFinder::distance
						    [static_cast<size_t>(nearChar->pos)] ==
					    INT32_MAX) {
					continue;
				}
				if (hero.pointsInTalent(Talent::FEAR_THE_REAPER) == 4) {
					buffs::Buff::prolong<buffs::Terror>(
						requireCharRef(*nearChar,
						               "DeathMark::processFearTheReaper"),
						kTerror, 5.0f)
						->object = hero.id();
				}
				buffs::Buff::prolong<buffs::Cripple>(
					requireCharRef(*nearChar,
					               "DeathMark::processFearTheReaper"),
					kCripple, 5.0f);
			}
		}
	}
}

// Java (:144-147).
std::vector<Talent> DeathMark::talents() {
	return {Talent::FEAR_THE_REAPER, Talent::DEATHLY_DURABILITY,
	        Talent::DOUBLE_MARK, Talent::HEROIC_ENERGY};
}

const char* DeathMark::javaClassName() const {
	return kName;
}

const messages::MessageClass* DeathMark::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            ArmorAbility::messageClass()};
	return &kChain;
}

namespace {

const bool kRegisteredDeathMark = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.rogue."
	"DeathMark",
	DeathMark);
const bool kRegisteredDeathMarkTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.rogue."
	"DeathMark$DeathMarkTracker",
	DeathMarkTracker);
const bool kRegisteredDoubleMarkTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.rogue."
	"DeathMark$DoubleMarkTracker",
	DoubleMarkTracker);

}  // namespace

}  // namespace rogue
}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
