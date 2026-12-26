// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. LayOnHands (SPN v4.0.3), implementation. LayOnHands.h owns the
// port's scope and its TODOs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/LayOnHands.h"

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace spells {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.LayOnHands";
const char* const kBarrier =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Barrier";
const char* const kPowerBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"PowerOfMany$PowerBuff";
const char* const kLifeLinkSpellBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"LifeLinkSpell$LifeLinkSpellBuff";

// Java: HeroIcon.LAY_ON_HANDS (:47). HeroIcon is UI-only.
constexpr int32_t HERO_ICON_LAY_ON_HANDS = 55;

LayOnHands& layOnHandsInstance() {
	static LayOnHands instance;
	return instance;
}

Hero& requireHero(const char* where) {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.hero is null", where);
	}
	return *Dungeon::hero;
}

levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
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

// Java: PowerOfMany.getPoweredAlly() (PowerOfMany.java:192-199), reproduced
// because PowerOfMany is unported and the body only needs the PowerBuff name.
spd::Ref<Char> poweredAlly(const char* where) {
	for (const spd::Ref<Actor>& a : Actor::chars()) {
		Char* const ch = a->asChar();
		if (ch != nullptr && ch->buff(kPowerBuff) != nullptr) {
			return charRef(*ch, where);
		}
	}
	return nullptr;
}

}  // namespace

LayOnHands& LayOnHands::INSTANCE = layOnHandsInstance();

// Java (:45-48).
int32_t LayOnHands::icon() {
	return HERO_ICON_LAY_ON_HANDS;
}

// Java (:50-53).
spd::String LayOnHands::desc() {
	Hero& hero = requireHero("LayOnHands::desc");
	return messages::Messages::get(
		       messageClass(), "desc",
		       10 + 5 * hero.pointsInTalent(Talent::LAY_ON_HANDS)) +
	       "\n\n" +
	       messages::Messages::get(
		       messageClass(), "charge_cost",
		       static_cast<int32_t>(chargeUse(hero)));
}

// Java (:55-58): auto-targeting behaviour is often wrong, so it is off.
int32_t LayOnHands::targetingFlags() {
	return -1;
}

// Java (:60-63).
bool LayOnHands::canCast(Hero& hero) {
	return ClericSpell::canCast(hero) && hero.hasTalent(Talent::LAY_ON_HANDS);
}

// Java (:65-105).
void LayOnHands::onTargetSelected(items::artifacts::HolyTome& tome, Hero& hero,
                                 std::optional<int32_t> target) {
	if (!target.has_value()) {
		return;
	}
	const int32_t cell = *target;

	if (requireLevel("LayOnHands::onTargetSelected").distance(hero.pos, cell) >
	    1) {
		utils::GLog::w(
			messages::Messages::get(messageClass(), "invalid_target"));
		return;
	}

	Char* const ch = Actor::findChar(cell);
	if (ch == nullptr) {
		utils::GLog::w(messages::Messages::get(messageClass(), "no_target"));
		return;
	}

	// Sample.INSTANCE.play(Assets.Sounds.TELEPORT) -- audio only.

	affectChar(hero, *ch);

	if (ch == &hero) {
		// hero.sprite.operate(ch.pos) -- the sprite layer.
		hero.next();
	} else {
		// hero.sprite.zap(ch.pos) -- the sprite layer.
		hero.next();
	}

	const spd::Ref<Char> ally =
		poweredAlly("LayOnHands::onTargetSelected(PowerOfMany)");
	if (ally != nullptr && ally->buff(kLifeLinkSpellBuff) != nullptr) {
		if (ch == &hero) {
			affectChar(hero, *ally);  // if cast on hero, duplicate to ally
		} else if (ally.get() == ch) {
			affectChar(hero, hero);  // if cast on ally, duplicate to hero
		}
	}

	onSpellCast(tome, hero);
}

// Java (:107-138).
void LayOnHands::affectChar(Hero& hero, Char& ch) {
	const int32_t totalHeal = 10 + 5 * hero.pointsInTalent(Talent::LAY_ON_HANDS);
	int32_t totalBarrier = 0;
	if (&ch == &hero) {
		const spd::Ref<buffs::Barrier> barrier = buffs::Buff::affect<buffs::Barrier>(
			charRef(ch, "LayOnHands::affectChar"), kBarrier);
		totalBarrier = totalHeal;
		totalBarrier = spd::Math::min(3 * totalHeal - barrier->shielding(),
		                              totalBarrier);
		totalBarrier = spd::Math::max(0, totalBarrier);
		buffs::Buff::affect<buffs::Barrier>(
			charRef(ch, "LayOnHands::affectChar"), kBarrier)
			->incShield(totalBarrier);
		// ch.sprite.showStatusWithIcon(...) -- floating text.
	} else {
		if (ch.HT - ch.HP < totalHeal) {
			totalBarrier = totalHeal - (ch.HT - ch.HP);
			if (ch.HP != ch.HT) {
				ch.HP = ch.HT;
				// ch.sprite.showStatusWithIcon(...) -- floating text.
			}
			if (totalBarrier > 0) {
				const spd::Ref<buffs::Barrier> barrier =
					buffs::Buff::affect<buffs::Barrier>(
						charRef(ch, "LayOnHands::affectChar"), kBarrier);
				totalBarrier = spd::Math::min(
					3 * totalHeal - barrier->shielding(), totalBarrier);
				totalBarrier = spd::Math::max(0, totalBarrier);
				if (totalBarrier > 0) {
					barrier->incShield(totalBarrier);
					// ch.sprite.showStatusWithIcon(...) -- floating text.
				}
			}
		} else {
			ch.HP = ch.HP + totalHeal;
			// ch.sprite.showStatusWithIcon(...) -- floating text.
		}
	}
}

const messages::MessageClass* LayOnHands::messageClass() const {
	static const messages::MessageClass kChain{
		kName, TargetedClericSpell::messageClass()};
	return &kChain;
}

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
