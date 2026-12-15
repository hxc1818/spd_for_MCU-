// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. Cleanse (SPN v4.0.3), implementation. Cleanse.h owns the port's
// scope and its TODOs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/Cleanse.h"

#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/PotionOfCleansing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.Cleanse";
const char* const kBarrier =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Barrier";
const char* const kAllyBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AllyBuff";
const char* const kLostInventory =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LostInventory";
const char* const kCleansing =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
	"PotionOfCleansing$Cleanse";
const char* const kPowerBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"PowerOfMany$PowerBuff";
const char* const kLifeLinkSpellBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"LifeLinkSpell$LifeLinkSpellBuff";

// Java: HeroIcon.CLEANSE (:50). HeroIcon is UI-only.
constexpr int32_t HERO_ICON_CLEANSE = 49;

Cleanse& cleanseInstance() {
	static Cleanse instance;
	return instance;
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

// Java: PowerOfMany.getPoweredAlly() (PowerOfMany.java:192-199), reproduced
// because PowerOfMany is unported and the body only needs the PowerBuff name.
spd::Ref<Char> poweredAlly() {
	for (const spd::Ref<Actor>& a : Actor::chars()) {
		Char* const ch = a->asChar();
		if (ch != nullptr && ch->buff(kPowerBuff) != nullptr) {
			return charRef(*ch, "Cleanse::onCast(PowerOfMany)");
		}
	}
	return nullptr;
}

}  // namespace

Cleanse& Cleanse::INSTANCE = cleanseInstance();

// Java (:48-51).
int32_t Cleanse::icon() {
	return HERO_ICON_CLEANSE;
}

// Java (:53-56).
float Cleanse::chargeUse(Hero& hero) {
	(void)hero;
	return 2.0f;
}

// Java (:58-63).
spd::String Cleanse::desc() {
	Hero& hero = requireHero("Cleanse::desc");
	int32_t immunity = 2 * (hero.pointsInTalent(Talent::CLEANSE) - 1);
	if (immunity > 0) {
		immunity++;
	}
	const int32_t shield = 10 * hero.pointsInTalent(Talent::CLEANSE);
	return messages::Messages::get(messageClass(), "desc", immunity, shield) +
	       "\n\n" +
	       messages::Messages::get(
		       messageClass(), "charge_cost",
		       static_cast<int32_t>(chargeUse(hero)));
}

// Java (:65-68).
bool Cleanse::canCast(Hero& hero) {
	return ClericSpell::canCast(hero) && hero.hasTalent(Talent::CLEANSE);
}

// Java (:70-113).
void Cleanse::onCast(items::artifacts::HolyTome& tome, Hero& hero) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Cleanse::onCast: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.mobs, Cleanse.java:76)");
	}
	levels::Level& level = *Dungeon::level;

	spd::ArrayList<spd::Ref<Char>> affected;
	affected.add(charRef(hero, "Cleanse::onCast"));

	// Java: Dungeon.level.mobs.toArray(new Mob[0]) -- a snapshot.
	std::vector<spd::Ref<mobs::Mob>> mobs;
	for (const spd::Ref<mobs::Mob>& mob : level.mobs) {
		mobs.push_back(mob);
	}
	for (const spd::Ref<mobs::Mob>& mob : mobs) {
		const int32_t pos = mob->pos;
		if (pos < 0 || static_cast<size_t>(pos) >= level.heroFOV.size()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"Cleanse::onCast: heroFOV[%d], length %d", pos,
				static_cast<int>(level.heroFOV.size()));
		}
		if (level.heroFOV[static_cast<size_t>(pos)] != 0 &&
		    mob->alignment == Char::Alignment::ALLY) {
			affected.add(charRef(*mob, "Cleanse::onCast"));
		}
	}

	const spd::Ref<Char> ally = poweredAlly();
	// hero is always affected, to just check for a life-linked ally.
	if (ally != nullptr && ally->buff(kLifeLinkSpellBuff) != nullptr &&
	    !affected.contains(ally)) {
		affected.add(ally);
	}

	const int32_t points = hero.pointsInTalent(Talent::CLEANSE);
	for (const spd::Ref<Char>& ch : affected) {
		for (const spd::Ref<buffs::Buff>& b : ch->buffs()) {
			if (b->type == buffs::Buff::buffType::NEGATIVE &&
			    !b->isInstanceOf(kAllyBuff) && !b->isInstanceOf(kLostInventory)) {
				b->detach();
			}
		}

		if (points > 1) {
			// 0, 2, or 4. 1 less than displayed as spell is instant.
			buffs::Buff::prolong<items::potions::exotic::PotionOfCleansing::
			                         Cleanse>(
				ch, kCleansing, 2 * (points - 1));
		}
		buffs::Buff::affect<buffs::Barrier>(ch, kBarrier)->setShield(
			10 * points);
		// new Flare(6, 32).color(0xFF4CD2, true).show(ch.sprite, 2f) -- VFX.
	}

	hero.spend(1.0f);
	hero.busy();
	// hero.sprite.operate(hero.pos) -- the sprite layer.
	// Sample.INSTANCE.play(Assets.Sounds.READ) -- audio only.

	onSpellCast(tome, hero);
}

const messages::MessageClass* Cleanse::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                           ClericSpell::messageClass()};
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
