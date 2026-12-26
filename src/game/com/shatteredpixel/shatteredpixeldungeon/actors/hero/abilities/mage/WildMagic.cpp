// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.mage.WildMagic (SPN v4.0.3), implementation. WildMagic.h owns the
// port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/mage/WildMagic.h"

#include <cstring>
#include <memory>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClassArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/WondrousResin.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/CursedWand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"
#include "game/com/watabou/utils/Callback.h"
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
void WildMagic::activate(items::armor::ClassArmor& armor, Hero& hero,
                         int32_t target) {
	// Java's `Integer target` is null or a cell; negative is the port's null.
	if (target < 0) {
		return;
	}
	if (target == hero.pos) {
		utils::GLog::w(messages::Messages::get(messageClass(), "self_target"));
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
		utils::GLog::w(messages::Messages::get(messageClass(), "no_wands"));
		return;
	}

	hero.busy();

	watabou::utils::Random::shuffle(wands.vec());

	buffs::Buff::affect<WildMagicTracker>(
		requireCharRef(hero, "WildMagic::activate"), kWildMagicTracker, 0.0f);

	armor.charge -= chargeUse(hero);
	items::Item::updateQuickslot();

	zapWand(wands, hero, target);
}

// Java's anonymous Callback in the WondrousResin branch (:161-167,
// :179-185): forcePositive = false, then the next wand's turn.
class WildMagic::ResinAfterZapCallback
    : public com::watabou::utils::Callback {
public:
	ResinAfterZapCallback(WildMagic& owner, spd::Ref<items::wands::Wand> cur,
	                      spd::ArrayList<spd::Ref<items::wands::Wand>> wands,
	                      Hero& hero, int32_t cell)
		: owner_(&owner), cur_(cur), wands_(wands), hero_(&hero),
		  cell_(cell) {}

	void call() override {
		items::trinkets::WondrousResin::forcePositive = false;
		owner_->afterZap(cur_, wands_, *hero_, cell_);
	}

private:
	WildMagic* owner_;
	spd::Ref<items::wands::Wand> cur_;
	spd::ArrayList<spd::Ref<items::wands::Wand>> wands_;
	Hero* hero_;
	int32_t cell_;
};

// Java's anonymous Callback passed to cur.fx(aim, ...) in the non-cursed
// branch (:147-191): onZap, then the WondrousResin extra-curse roll, then
// either a cursed zap (whose callback runs afterZap) or afterZap directly.
//
// Java wraps the tail in a Delayer when the bolt animation took less than
// 0.33s. The port has no live sprite parent in the headless path, so the
// completion body runs synchronously; Wand$Zapper's ZapCallback is the same
// precedent. RNG draw order is Java's: onZap's draws first, then the resin
// roll.
class WildMagic::ZapFxCallback : public com::watabou::utils::Callback {
public:
	ZapFxCallback(WildMagic& owner, spd::Ref<items::wands::Wand> cur,
	              spd::ArrayList<spd::Ref<items::wands::Wand>> wands,
	              Hero& hero, int32_t cell,
	              const mechanics::Ballistica& aim)
		: owner_(&owner), cur_(cur), wands_(wands), hero_(&hero),
		  cell_(cell), aim_(aim) {}

	void call() override {
		cur_->onZap(aim_);
		// Java: boolean alsoCursedZap =
		//   Random.Float() < WondrousResin.extraCurseEffectChance();
		const bool alsoCursedZap =
			watabou::utils::Random::Float() <
			items::trinkets::WondrousResin::extraCurseEffectChance();
		if (alsoCursedZap) {
			items::trinkets::WondrousResin::forcePositive = true;
			items::wands::CursedWand::cursedZap(
				cur_.get(), hero_,
				mechanics::Ballistica(hero_->pos, cell_,
				                      mechanics::Ballistica::MAGIC_BOLT),
				spd::makeRef<ResinAfterZapCallback>(
					*owner_, cur_, wands_, *hero_, cell_));
		} else {
			owner_->afterZap(cur_, wands_, *hero_, cell_);
		}
	}

private:
	WildMagic* owner_;
	spd::Ref<items::wands::Wand> cur_;
	spd::ArrayList<spd::Ref<items::wands::Wand>> wands_;
	Hero* hero_;
	int32_t cell_;
	mechanics::Ballistica aim_;
};

// Java's anonymous Callback passed to CursedWand.cursedZap in the cursed
// branch (:197-211). Its Delayer timing branch is skipped like the one above,
// so it runs afterZap.
class WildMagic::CursedFxCallback : public com::watabou::utils::Callback {
public:
	CursedFxCallback(WildMagic& owner, spd::Ref<items::wands::Wand> cur,
	                 spd::ArrayList<spd::Ref<items::wands::Wand>> wands,
	                 Hero& hero, int32_t cell)
		: owner_(&owner), cur_(cur), wands_(wands), hero_(&hero),
		  cell_(cell) {}

	void call() override { owner_->afterZap(cur_, wands_, *hero_, cell_); }

private:
	WildMagic* owner_;
	spd::Ref<items::wands::Wand> cur_;
	spd::ArrayList<spd::Ref<items::wands::Wand>> wands_;
	Hero* hero_;
	int32_t cell_;
};

// Java's anonymous Actor in afterZap (:231-243): scheduled after the rest of
// the turn's actors (actPriority VFX_PRIO-1), it zaps the next wand and
// removes itself. Its Java binary name is WildMagic$7 (the 7th anonymous
// class in WildMagic.java); it is never saved as itself, exactly like Java's.
class WildMagic::ZapActor : public Actor,
                            public std::enable_shared_from_this<ZapActor> {
public:
	ZapActor(WildMagic& owner,
	         const spd::ArrayList<spd::Ref<items::wands::Wand>>& wands,
	         Hero& hero, Char* ch, int32_t target)
		: owner_(&owner), wands_(wands), hero_(&hero), ch_(ch),
		  target_(target) {
		// Java's instance initializer: { actPriority = VFX_PRIO-1; }
		actPriority_ = VFX_PRIO - 1;
	}
	~ZapActor() override = default;

	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
		       "mage.WildMagic$7";
	}

	bool act() override {
		const spd::Ref<ZapActor> self =
			std::static_pointer_cast<ZapActor>(shared_from_this());
		owner_->wildMagicActor = self;
		// Java: zapWand(wands, hero, ch == null ? target : ch.pos);
		owner_->zapWand(wands_, *hero_,
		                ch_ == nullptr ? target_ : ch_->pos);
		Actor::remove(self);
		return false;
	}

private:
	WildMagic* owner_;
	spd::ArrayList<spd::Ref<items::wands::Wand>> wands_;
	Hero* hero_;
	Char* ch_;
	int32_t target_;
};

// Java (:137-216).
void WildMagic::zapWand(spd::ArrayList<spd::Ref<items::wands::Wand>> wands,
                        Hero& hero, int32_t cell) {
	const spd::Ref<items::wands::Wand> cur = wands.remove(0);

	const mechanics::Ballistica aim(hero.pos, cell,
	                                cur->collisionProperties(cell));

	// Java: hero.sprite.zap(cell); -- CharSprite is unported, skipped.

	if (cur->tryToZap(&hero, cell)) {
		if (!cur->cursed) {
			cur->fx(aim, spd::makeRef<ZapFxCallback>(*this, cur, wands, hero,
			                                        cell, aim));
		} else {
			items::wands::CursedWand::cursedZap(
				cur.get(), &hero,
				mechanics::Ballistica(hero.pos, cell,
				                      mechanics::Ballistica::MAGIC_BOLT),
				spd::makeRef<CursedFxCallback>(*this, cur, wands, hero,
				                              cell));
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

	// Java: Char ch = Actor.findChar(target);
	Char* const ch = Actor::findChar(target);
	if (!wands.isEmpty() && hero.isAlive()) {
		// Java: Actor.add(new Actor(){ { actPriority = VFX_PRIO-1; }
		//   protected boolean act() { wildMagicActor = this;
		//     zapWand(wands, hero, ch == null ? target : ch.pos);
		//     Actor.remove(this); return false; } });
		Actor::add(spd::makeRef<ZapActor>(*this, wands, hero, ch, target));
		hero.next();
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
// Java (:260): HeroIcon::WILD_MAGIC.
int32_t WildMagic::icon() {
	return ui::HeroIcon::WILD_MAGIC;
}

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
