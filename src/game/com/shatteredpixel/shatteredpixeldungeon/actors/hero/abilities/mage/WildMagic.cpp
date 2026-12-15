// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.mage.WildMagic (SPN v4.0.3), implementation. WildMagic.h owns the
// port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/mage/WildMagic.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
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
namespace abilities {
namespace mage {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.mage."
	"WildMagic";
const char* const kWildMagicTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.mage."
	"WildMagic$WildMagicTracker";
const char* const kWand =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";

// Buff::affect needs the shared reference Java's GC always had.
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

// Java: 0.5f * (float)Math.pow(0.67f, points). The float literal is widened
// to double for Math.pow, and the result is narrowed back to float.
float chargeUsePerShot(int32_t points) {
	return 0.5f *
	       static_cast<float>(spd::Math::pow(static_cast<double>(0.67f),
	                                         static_cast<double>(points)));
}

spd::ArrayList<spd::Ref<items::wands::Wand>> collectWands(Hero& hero) {
	spd::ArrayList<spd::Ref<items::wands::Wand>> wands;
	for (auto it = hero.belongings.iterator(); it.hasNext();) {
		const spd::Ref<items::Item> item = it.next();
		if (item != nullptr && item->isInstanceOf(kWand)) {
			// Java's unchecked (Wand) cast; isInstanceOf just established it.
			wands.add(std::static_pointer_cast<items::wands::Wand>(item));
		}
	}
	return wands;
}

}  // namespace

const char* WildMagicTracker::javaClassName() const {
	return kWildMagicTracker;
}

bool WildMagicTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kWildMagicTracker) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* WildMagicTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kWildMagicTracker, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// Java's instance initializer (:51-53).
WildMagic::WildMagic() {
	baseChargeUse = 25.0f;
}

// Java (:55-58).
spd::String WildMagic::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:60-131).
//
// ORDER NOTE: Java charges the armor after the selection and before the zaps.
// ClassArmor is unported, so the armor statements are a loud refusal; it is
// emitted at the end of the method so the representable selection still runs
// (WildMagic.h).
void WildMagic::activate(items::armor::ClassArmor& armor, Hero& hero,
                         int32_t target) {
	(void)armor;  // only the loud refusal below would touch it.

	// Java's `Integer target` is null or a cell; negative is the port's null.
	if (target < 0) {
		return;
	}
	if (target == hero.pos) {
		// Java: GLog.w(Messages.get(this, "self_target")); -- unported log.
		return;
	}

	spd::ArrayList<spd::Ref<items::wands::Wand>> wands = collectWands(hero);
	watabou::utils::Random::shuffle(wands.vec());

	const int32_t conservedMagic =
		hero.pointsInTalent(Talent::CONSERVED_MAGIC);
	// Java's local is also named chargeUsePerShot; renamed so it does not
	// shadow the helper above.
	const float chargePerShot = chargeUsePerShot(conservedMagic);

	// Java iterates a snapshot of wands and only mutates the list afterwards;
	// the erase-in-loop version would skip elements, so walk by index and
	// collect the ones to drop, exactly like the Java for-each.
	{
		spd::ArrayList<spd::Ref<items::wands::Wand>> kept;
		for (const spd::Ref<items::wands::Wand>& w : wands) {
			if (w->curCharges < 1 && w->partialCharge < chargePerShot) {
				continue;
			}
			kept.add(w);
		}
		wands = kept;
	}

	const int32_t maxWands =
		4 + requireHero("WildMagic::activate").pointsInTalent(
			    Talent::FIRE_EVERYTHING);

	// second and third shots
	if (wands.size() < maxWands) {
		spd::ArrayList<spd::Ref<items::wands::Wand>> seconds;
		spd::ArrayList<spd::Ref<items::wands::Wand>> thirds;
		for (const spd::Ref<items::wands::Wand>& w : wands) {
			seconds.add(w);
			thirds.add(w);
		}

		for (const spd::Ref<items::wands::Wand>& w : wands) {
			const float totalCharge = w->curCharges + w->partialCharge;
			if (totalCharge < 2 * chargePerShot) {
				seconds.remove(w);
			}
			if (totalCharge < 3 * chargePerShot ||
			    watabou::utils::Random::Int(4) >=
				    hero.pointsInTalent(Talent::FIRE_EVERYTHING)) {
				thirds.remove(w);
			}
		}

		watabou::utils::Random::shuffle(seconds.vec());
		while (!seconds.isEmpty() && wands.size() < maxWands) {
			wands.add(seconds.remove(0));
		}

		watabou::utils::Random::shuffle(thirds.vec());
		while (!thirds.isEmpty() && wands.size() < maxWands) {
			wands.add(thirds.remove(0));
		}
	} else {
		while (wands.size() > maxWands) {
			wands.remove(0);
		}
	}

	if (wands.size() == 0) {
		// Java: GLog.w(Messages.get(this, "no_wands")); -- unported log.
		return;
	}

	hero.busy();

	watabou::utils::Random::shuffle(wands.vec());

	buffs::Buff::affect<WildMagicTracker>(
		requireCharRef(hero, "WildMagic::activate"), kWildMagicTracker, 0.0f);

	zapWand(wands, hero, target);

	// LOUD STUB: armor.charge -= chargeUse(hero); armor.updateQuickslot();
	items::unportedMethod("WildMagic::activate(armor)",
	                      "ClassArmor::charge and ClassArmor::updateQuickslot");
}

// Java (:137-216).
void WildMagic::zapWand(spd::ArrayList<spd::Ref<items::wands::Wand>> wands,
                        Hero& hero, int32_t cell) {
	const spd::Ref<items::wands::Wand> cur = wands.remove(0);

	mechanics::Ballistica aim(hero.pos, cell, cur->collisionProperties(cell));

	// Java: hero.sprite.zap(cell); -- CharSprite is unported, skipped.

	if (cur->tryToZap(&hero, cell)) {
		if (!cur->cursed) {
			// Java: cur.fx(aim, new Callback() { call() { cur.onZap(aim);
			// WondrousResin ... CursedWand ... afterZap(...); }});
			// Wand::fx is the port's loud stub (MagicMissile/Sample/Callback),
			// so the callback body is unreachable until the wand effect layer
			// lands.
			cur->fx();
		} else {
			// Java: CursedWand.cursedZap(cur, hero, new Ballistica(...),
			// callback).
			items::unportedMethod("WildMagic::zapWand(cursed)",
			                      "CursedWand::cursedZap");
		}
	} else {
		afterZap(cur, wands, hero, cell);
	}
}

// Java (:218-257).
void WildMagic::afterZap(spd::Ref<items::wands::Wand> cur,
                         spd::ArrayList<spd::Ref<items::wands::Wand>>& wands,
                         Hero& hero, int32_t target) {
	cur->partialCharge -=
		0.5f * static_cast<float>(spd::Math::pow(
			        static_cast<double>(0.67f),
			        static_cast<double>(
				        hero.pointsInTalent(Talent::CONSERVED_MAGIC))));
	if (cur->partialCharge < 0) {
		cur->partialCharge++;
		cur->curCharges--;
	}
	if (wildMagicActor != nullptr) {
		wildMagicActor->next();
		wildMagicActor = nullptr;
	}

	// Java: Char ch = Actor.findChar(target); -- only used by the VFX actor
	// below, which is unported.
	if (!wands.isEmpty() && hero.isAlive()) {
		// Java: Actor.add(new Actor(){ { actPriority = VFX_PRIO-1; }
		//   protected boolean act() { wildMagicActor = this;
		//     zapWand(wands, hero, ch == null ? target : ch.pos);
		//     Actor.remove(this); return false; } });
		// hero.next();
		items::unportedMethod("WildMagic::afterZap",
		                      "the wand VFX actor scheduling (Delayer and "
		                      "MagicMissile)");
	} else {
		if (hero.buff(kWildMagicTracker) != nullptr) {
			hero.buff(kWildMagicTracker)->detach();
		}
		items::Item::updateQuickslot();
		buffs::Invisibility::dispel();
		if (watabou::utils::Random::Int(4) >=
		    hero.pointsInTalent(Talent::CONSERVED_MAGIC)) {
			hero.spendAndNext(Actor::TICK);
		} else {
			hero.next();
		}
	}
}

// Java (:264-267).
std::vector<Talent> WildMagic::talents() {
	return {Talent::WILD_POWER, Talent::FIRE_EVERYTHING,
	        Talent::CONSERVED_MAGIC, Talent::HEROIC_ENERGY};
}

const char* WildMagic::javaClassName() const {
	return kName;
}

const messages::MessageClass* WildMagic::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            ArmorAbility::messageClass()};
	return &kChain;
}

namespace {

const bool kRegisteredWildMagic = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.mage."
	"WildMagic",
	WildMagic);
const bool kRegisteredWildMagicTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.mage."
	"WildMagic$WildMagicTracker",
	WildMagicTracker);

}  // namespace

}  // namespace mage
}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
