// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.artifacts.
// CloakOfShadows (SPN v4.0.3), implementation. CloakOfShadows.h owns the
// port's scope, its refusals and its reductions.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/CloakOfShadows.h"

#include <algorithm>
#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LockedFloor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Preparation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/Bag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/audio/Sample.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace artifacts {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.CloakOfShadows";
const char* const kCloakRechargeName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"CloakOfShadows$cloakRecharge";
const char* const kCloakStealthName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"CloakOfShadows$cloakStealth";

// Buffs the ported bodies name. MagicImmune and Preparation are ported;
// LockedFloor and the Protective Shadows tracker are ported too.
const char* const kMagicImmune =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";
const char* const kPreparation =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Preparation";
const char* const kLockedFloor =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LockedFloor";
const char* const kProtectiveShadowsTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"ProtectiveShadowsTracker";

// Java (:206-207): private save keys.
const char* const BUFF = "buff";
const char* const TURNSTOCOST = "turnsToCost";

// Regeneration.regenOn() (Regeneration.java:115-121), reproduced exactly:
// Regeneration itself is unported, but its whole static body is one
// LockedFloor consult, and LockedFloor IS ported. Nothing else of Regeneration
// is invented.
bool regenerationOn() {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Regeneration.regenOn(): Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero.buff, Regeneration.java:116)");
	}
	const spd::Ref<actors::buffs::Buff> lock =
		Dungeon::hero->buff(kLockedFloor);
	if (lock != nullptr &&
	    !static_cast<actors::buffs::LockedFloor*>(lock.get())->regenOn()) {
		return false;
	}
	return true;
}

}  // namespace

// Java (:51-65).
CloakOfShadows::CloakOfShadows() {
	image_ = sprites::ItemSpriteSheet::ARTIFACT_CLOAK;
	// image = ItemSpriteSheet.ARTIFACT_CLOAK -- an asset id, omitted like
	// every other image in the headless port.
	exp = 0;
	levelCap = 10;

	charge_ = std::min<int32_t>(level() + 3, 10);
	partialCharge = 0.0f;
	chargeCap = std::min<int32_t>(level() + 3, 10);

	defaultAction_ = spd::String(AC_STEALTH);

	unique = true;
	bones = false;
}

// ---------------------------------------------------------------------------
// Actions (:69-113).
// ---------------------------------------------------------------------------

// Java (:69-79).
spd::ArrayList<spd::String> CloakOfShadows::actions(
	actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = EquipableItem::actions(hero);

	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"CloakOfShadows::actions: hero is null (Java NPE'd at "
			"hero.hasTalent, CloakOfShadows.java:72)");
	}

	// MagicImmune suppresses the action when present.
	const bool magicImmune = hero->buff(kMagicImmune) != nullptr;

	if ((isEquipped(hero) ||
	     hero->hasTalent(actors::hero::Talent::LIGHT_CLOAK)) &&
	    !cursed && !magicImmune &&
	    (charge_ > 0 || activeBuff_ != nullptr)) {
		actions.add(spd::String(AC_STEALTH));
	}
	return actions;
}

// Java (:81-113). super.execute is EquipableItem's (Artifact and KindofMisc do
// not override it).
void CloakOfShadows::execute(actors::hero::Hero* hero,
                            const spd::String& action) {
	EquipableItem::execute(hero, action);

	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"CloakOfShadows::execute: hero is null (Java NPE'd at "
			"hero.buff, CloakOfShadows.java:86)");
	}

	// Java (:86): MagicImmune suppresses the whole action.
	if (hero->buff(kMagicImmune) != nullptr) return;

	if (!action.equals(AC_STEALTH)) return;

	if (activeBuff_ == nullptr) {
		if (!isEquipped(hero) &&
		    !hero->hasTalent(actors::hero::Talent::LIGHT_CLOAK)) {
			// Java (:91): GLog.i(Messages.get(Artifact.class,
			// "need_to_equip")).
			utils::GLog::i(messages::Messages::get(
				Artifact::staticMessageClass(), "need_to_equip"));
		} else if (cursed) {
			// Java (:92): GLog.i(Messages.get(this, "cursed")).
			utils::GLog::i(messages::Messages::get(messageClass(), "cursed"));
		} else if (charge_ <= 0) {
			// Java (:93): GLog.i(Messages.get(this, "no_charge")).
			utils::GLog::i(
				messages::Messages::get(messageClass(), "no_charge"));
		} else {
			hero->spend(1.0f);
			hero->busy();
			// Java (:97): Sample.INSTANCE.play(Assets.Sounds.MELD).
			watabou::noosa::Sample::instance().play(Assets::Sounds::MELD);
			activeBuff_ = activeBuff();
			activeBuff_->attachTo(*hero);
			actors::hero::talent::onArtifactUsed();
			if (hero->sprite != nullptr) {
				// Java (:101): hero.sprite.operate(hero.pos).
				hero->sprite->operate(hero->pos);
			}
		}
	} else {
		// Keep the buff alive across detach(): detach() clears the outer
		// activeBuff_, and the local is Java's GC guarantee.
		const spd::Ref<ArtifactBuff> buff = activeBuff_;
		buff->detach();
		activeBuff_ = nullptr;
		if (hero->invisible <= 0) {
			if (const spd::Ref<actors::buffs::Buff> prep =
			        hero->buff(kPreparation)) {
				// Java (:106-107): hero.buff(Preparation.class).detach().
				prep->detach();
			}
		}
		if (hero->sprite != nullptr) {
			// Java (:109): hero.sprite.operate( hero.pos ).
			hero->sprite->operate(hero->pos);
		}
	}
}

// ---------------------------------------------------------------------------
// Equip/collect/detach (:115-164).
// ---------------------------------------------------------------------------

// Java (:115-121).
void CloakOfShadows::activate(actors::Char* ch) {
	Artifact::activate(ch);
	if (activeBuff_ != nullptr && activeBuff_->target == nullptr) {
		if (ch == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"CloakOfShadows::activate: ch is null (Java NPE'd at "
				"activeBuff.attachTo, CloakOfShadows.java:119)");
		}
		activeBuff_->attachTo(*ch);
	}
}

// Java (:123-138). super.doUnequip is Artifact's, which reaches the ported
// EquipableItem::doUnequip (Wave 58).
bool CloakOfShadows::doUnequip(actors::hero::Hero* hero, bool collect,
                              bool single) {
	if (Artifact::doUnequip(hero, collect, single)) {
		bool lightCloak = false;
		if (collect) {
			if (hero == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"CloakOfShadows::doUnequip: hero is null (Java NPE'd at "
					"hero.hasTalent, CloakOfShadows.java:126)");
			}
			lightCloak =
				hero->hasTalent(actors::hero::Talent::LIGHT_CLOAK);
		}
		if (!collect || !lightCloak) {
			if (activeBuff_ != nullptr) {
				const spd::Ref<ArtifactBuff> buff = activeBuff_;
				buff->detach();
				activeBuff_ = nullptr;
			}
		} else {
			activate(hero);
		}
		return true;
	}
	return false;
}

// Java (:140-152). super.collect is the ported Item::collect, so the body
// below runs with a real container.
bool CloakOfShadows::collect(bags::Bag* container) {
	if (Item::collect(container)) {
		if (container == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"CloakOfShadows::collect: container is null (Java NPE'd at "
				"container.owner, CloakOfShadows.java:143)");
		}
		if (container->owner != nullptr) {
			actors::hero::Hero* const hero = container->owner->asHero();
			if (hero != nullptr && passiveBuff_ == nullptr &&
			    hero->hasTalent(actors::hero::Talent::LIGHT_CLOAK)) {
				activate(hero);
			}
		}
		return true;
	}
	return false;
}

// Java (:154-164). Note the Java override does NOT call super.onDetach().
void CloakOfShadows::onDetach() {
	if (passiveBuff_ != nullptr) {
		const spd::Ref<ArtifactBuff> buff = passiveBuff_;
		buff->detach();
		passiveBuff_ = nullptr;
	}
	if (activeBuff_ != nullptr) {
		actors::Char* const target = activeBuff_->target;
		if (target == nullptr) {
			// Java: (Hero) activeBuff.target is null, then isEquipped(null)
			// NPEs at hero.belongings (KindofMisc.java:194).
			spd::throwJavaException(
				"NullPointerException",
				"CloakOfShadows::onDetach: active buff has no target (Java "
				"NPE'd at hero.belongings in isEquipped, "
				"CloakOfShadows.java:160)");
		}
		actors::hero::Hero* const hero = target->asHero();
		if (hero == nullptr) {
			spd::throwJavaException(
				"ClassCastException",
				"CloakOfShadows::onDetach: active buff target is not a "
				"Hero (Java cast (Hero) activeBuff.target, "
				"CloakOfShadows.java:160)");
		}
		if (!isEquipped(hero)) {
			const spd::Ref<ArtifactBuff> buff = activeBuff_;
			buff->detach();
			activeBuff_ = nullptr;
		}
	}
}

// ---------------------------------------------------------------------------
// Buff factories and charge (:166-204).
// ---------------------------------------------------------------------------

// Java (:166-169). The Java inner class captures the outer instance; the port
// sets it explicitly.
spd::Ref<Artifact::ArtifactBuff> CloakOfShadows::passiveBuff() {
	const spd::Ref<cloakRecharge> buff = spd::makeRef<cloakRecharge>();
	buff->cloak_ = this;
	return buff;
}

// Java (:171-174).
spd::Ref<Artifact::ArtifactBuff> CloakOfShadows::activeBuff() {
	const spd::Ref<cloakStealth> buff = spd::makeRef<cloakStealth>();
	buff->cloak_ = this;
	return buff;
}

// Java (:176-193).
void CloakOfShadows::charge(actors::hero::Hero* target, float amount) {
	if (cursed) return;
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"CloakOfShadows::charge: target is null (Java NPE'd at "
			"target.buff, CloakOfShadows.java:178)");
	}
	if (target->buff(kMagicImmune) != nullptr) return;

	if (charge_ < chargeCap) {
		if (!isEquipped(target)) {
			amount *= 0.75f *
			          target->pointsInTalent(actors::hero::Talent::LIGHT_CLOAK) /
			          3.0f;
		}
		partialCharge += 0.25f * amount;
		while (partialCharge >= 1.0f) {
			charge_++;
			partialCharge -= 1.0f;
		}
		if (charge_ >= chargeCap) {
			partialCharge = 0.0f;
			charge_ = chargeCap;
		}
		updateQuickslot();
	}
}

// Java (:195-198).
void CloakOfShadows::directCharge(int32_t amount) {
	charge_ = std::min(charge_ + amount, chargeCap);
	updateQuickslot();
}

// Java (:200-204): super.upgrade() is Item's (Artifact does not override it).
Item& CloakOfShadows::upgrade() {
	chargeCap = std::min<int32_t>(chargeCap + 1, 10);
	return Item::upgrade();
}

// ---------------------------------------------------------------------------
// Save (:206-222).
// ---------------------------------------------------------------------------

// Java (:209-213).
void CloakOfShadows::storeInBundle(spd::Bundle& bundle) const {
	Artifact::storeInBundle(bundle);
	if (activeBuff_ != nullptr) {
		bundle.putBundlable(BUFF, activeBuff_.get());
	}
}

// Java (:215-222). The nested buff is a non-static inner class, so Java also
// constructs it by hand instead of going through the class registry.
void CloakOfShadows::restoreFromBundle(spd::Bundle& bundle) {
	Artifact::restoreFromBundle(bundle);
	if (bundle.contains(BUFF)) {
		const spd::Ref<cloakStealth> buff = spd::makeRef<cloakStealth>();
		buff->cloak_ = this;
		spd::Bundle buffBundle = bundle.getBundle(BUFF);
		buff->restoreFromBundle(buffBundle);
		activeBuff_ = buff;
	}
}

// Java (:224-227).
int CloakOfShadows::value() {
	return 0;
}

// ---------------------------------------------------------------------------
// cloakRecharge (:229-267).
// ---------------------------------------------------------------------------

bool CloakOfShadows::cloakRecharge::act() {
	if (cloak_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"cloakRecharge::act on a buff with no CloakOfShadows owner");
	}
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"cloakRecharge::act: target is null (Java NPE'd at target.buff, "
			"CloakOfShadows.java:232)");
	}

	if (cloak_->charge_ < cloak_->chargeCap && !cloak_->cursed &&
	    target->buff(kMagicImmune) == nullptr) {
		if (cloak_->activeBuff_ == nullptr && regenerationOn()) {
			float missing =
				static_cast<float>(cloak_->chargeCap - cloak_->charge_);
			if (cloak_->level() > 7) {
				missing += 5.0f * (cloak_->level() - 7) / 3.0f;
			}
			float turnsToCharge = (45.0f - missing);
			turnsToCharge /= Artifact::rechargeSpeedMultiplier(*target);
			float chargeToGain = (1.0f / turnsToCharge);
			if (!cloak_->isEquipped(Dungeon::hero.get())) {
				if (Dungeon::hero == nullptr) {
					spd::throwJavaException(
						"NullPointerException",
						"cloakRecharge::act: Dungeon.hero is null (Java "
						"NPE'd at Dungeon.hero.pointsInTalent, "
						"CloakOfShadows.java:240)");
				}
				chargeToGain *=
					0.75f *
					Dungeon::hero->pointsInTalent(
						actors::hero::Talent::LIGHT_CLOAK) /
					3.0f;
			}
			cloak_->partialCharge += chargeToGain;
		}

		while (cloak_->partialCharge >= 1.0f) {
			cloak_->charge_++;
			cloak_->partialCharge -= 1.0f;
			if (cloak_->charge_ == cloak_->chargeCap) {
				cloak_->partialCharge = 0.0f;
			}
		}
	} else {
		cloak_->partialCharge = 0.0f;
	}

	if (cloak_->cooldown > 0) cloak_->cooldown--;

	Item::updateQuickslot();

	spend(TICK);

	return true;
}

const char* CloakOfShadows::cloakRecharge::javaClassName() const {
	return kCloakRechargeName;
}

bool CloakOfShadows::cloakRecharge::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kCloakRechargeName) == 0 ||
	       Artifact::ArtifactBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* CloakOfShadows::cloakRecharge::messageClass()
	const {
	static const messages::MessageClass kChain{
		kCloakRechargeName, Artifact::ArtifactBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// cloakStealth (:269-399).
// ---------------------------------------------------------------------------

// Java's instance initializer (:271-273): { type = buffType.POSITIVE; }.
CloakOfShadows::cloakStealth::cloakStealth() {
	type = buffType::POSITIVE;
}

// Java (:278-280).
int32_t CloakOfShadows::cloakStealth::icon() {
	return ui::BuffIndicator::INVISIBLE;
}

// Java (:282-285).
void CloakOfShadows::cloakStealth::tintIcon(watabou::noosa::Image& icon) {
	icon.brightness(0.6f);
}

// Java (:287-290).
float CloakOfShadows::cloakStealth::iconFadePercent() {
	return (4.0f - static_cast<float>(turnsToCost)) / 4.0f;
}

// Java (:292-295): Integer.toString(turnsToCost).
spd::String CloakOfShadows::cloakStealth::iconTextDisplay() {
	return spd::String(std::to_string(turnsToCost));
}

// Java (:297-300).
spd::String CloakOfShadows::cloakStealth::desc() {
	return messages::Messages::get(messageClass(), "desc", turnsToCost);
}

// Java (:302-316): count the invisibility, then the two hero hooks.
bool CloakOfShadows::cloakStealth::attachTo(actors::Char& target) {
	if (Artifact::ArtifactBuff::attachTo(target)) {
		target.invisible++;
		if (target.asHero() != nullptr) {
			actors::hero::Hero& hero = *target.asHero();
			if (hero.subClass == actors::hero::HeroSubClass::ASSASSIN) {
				// Java (:306-308): Buff.affect(target, Preparation.class).
				const spd::Ref<actors::Char> targetRef =
					target.shared_from_this();
				actors::buffs::Buff::affect<actors::buffs::Preparation>(
					targetRef, kPreparation);
			}
			if (hero.hasTalent(
			        actors::hero::Talent::PROTECTIVE_SHADOWS)) {
				// The tracker IS ported (Talent.h); Java passes `target`.
				const spd::Ref<actors::Char> targetRef =
					target.shared_from_this();
				actors::buffs::Buff::affect<
					actors::hero::talent::ProtectiveShadowsTracker>(
					targetRef, kProtectiveShadowsTracker);
			}
		}
		return true;
	}
	return false;
}

// Java (:318-357): one charge every four turns, plus the exp/level math.
bool CloakOfShadows::cloakStealth::act() {
	// detach() clears the outer activeBuff_ and can drop the last Ref to this
	// buff; hold one for the whole body, like Java's GC did.
	const spd::Ref<cloakStealth> keepAlive =
		std::static_pointer_cast<cloakStealth>(shared_from_this());
	if (cloak_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"cloakStealth::act on a buff with no CloakOfShadows owner");
	}

	turnsToCost--;

	if (turnsToCost <= 0) {
		cloak_->charge_--;
		if (cloak_->charge_ < 0) {
			cloak_->charge_ = 0;
			detach();
			// Java (:327): GLog.w(Messages.get(this, "no_charge")).
			utils::GLog::w(
				messages::Messages::get(messageClass(), "no_charge"));
			if (target == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"cloakStealth::act: target is null (Java NPE'd at "
					"(Hero) target, CloakOfShadows.java:328)");
			}
			actors::hero::Hero* const hero = target->asHero();
			if (hero == nullptr) {
				spd::throwJavaException(
					"ClassCastException",
					"cloakStealth::act: target is not a Hero (Java cast "
					"(Hero) target, CloakOfShadows.java:328)");
			}
			hero->interrupt();
		} else {
			if (target == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"cloakStealth::act: target is null (Java NPE'd at "
					"(Hero) target, CloakOfShadows.java:331)");
			}
			actors::hero::Hero* const hero = target->asHero();
			if (hero == nullptr) {
				spd::throwJavaException(
					"ClassCastException",
					"cloakStealth::act: target is not a Hero (Java cast "
					"(Hero) target, CloakOfShadows.java:331)");
			}

			// target hero level is 1 + 2*cloak level
			int lvlDiffFromTarget =
				hero->lvl - (1 + cloak_->level() * 2);
			// plus an extra one for each level after 6
			if (cloak_->level() >= 7) {
				lvlDiffFromTarget -= cloak_->level() - 6;
			}
			if (lvlDiffFromTarget >= 0) {
				cloak_->exp += static_cast<int32_t>(spd::Math::round(
					10.0f *
					spd::Math::pow(static_cast<double>(1.1f),
					               static_cast<double>(lvlDiffFromTarget))));
			} else {
				cloak_->exp += static_cast<int32_t>(spd::Math::round(
					10.0f *
					spd::Math::pow(static_cast<double>(0.75f),
					               static_cast<double>(-lvlDiffFromTarget))));
			}

			if (cloak_->exp >= (cloak_->level() + 1) * 50 &&
			    cloak_->level() < cloak_->levelCap) {
				cloak_->upgrade();
				// Java (:344): Catalog.countUse(CloakOfShadows.class).
				const spd::Class* const cls =
					spd::findClass(cloak_->javaClassName());
				if (cls != nullptr) {
					journal::Catalog::countUse(cls);
				}
				cloak_->exp -= cloak_->level() * 50;
				// Java (:346): GLog.p(Messages.get(this, "levelup")).
				utils::GLog::p(
					messages::Messages::get(messageClass(), "levelup"));
			}
			turnsToCost = 4;
		}
		Item::updateQuickslot();
	}

	spend(TICK);

	return true;
}

// Java (:359-365).
void CloakOfShadows::cloakStealth::dispel() {
	if (cloak_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"cloakStealth::dispel on a buff with no CloakOfShadows owner");
	}
	if (turnsToCost <= 0 && cloak_->charge_ > 0) {
		cloak_->charge_--;
	}
	Item::updateQuickslot();
	detach();
}

// Java (:367-371).
void CloakOfShadows::cloakStealth::fx(bool on) {
	if (target == nullptr || target->sprite == nullptr) {
		return;
	}
	if (on) {
		target->sprite->add(actors::sprites::CharSprite::State::INVISIBLE);
	} else if (target->invisible == 0) {
		target->sprite->remove(actors::sprites::CharSprite::State::INVISIBLE);
	}
}

// Java (:373-381).
void CloakOfShadows::cloakStealth::detach() {
	// activeBuff_ = null below may drop the last Ref to this buff.
	const spd::Ref<cloakStealth> keepAlive =
		std::static_pointer_cast<cloakStealth>(shared_from_this());
	if (cloak_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"cloakStealth::detach on a buff with no CloakOfShadows owner");
	}

	cloak_->activeBuff_ = nullptr;

	if (target != nullptr && target->invisible > 0) target->invisible--;

	Item::updateQuickslot();
	actors::buffs::Buff::detach();
}

// Java (:386-398).
void CloakOfShadows::cloakStealth::storeInBundle(spd::Bundle& bundle) const {
	actors::buffs::Buff::storeInBundle(bundle);
	bundle.putInt(TURNSTOCOST, turnsToCost);
}

void CloakOfShadows::cloakStealth::restoreFromBundle(spd::Bundle& bundle) {
	actors::buffs::Buff::restoreFromBundle(bundle);
	turnsToCost = bundle.getInt(TURNSTOCOST);
}

const char* CloakOfShadows::cloakStealth::javaClassName() const {
	return kCloakStealthName;
}

bool CloakOfShadows::cloakStealth::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kCloakStealthName) == 0 ||
	       Artifact::ArtifactBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* CloakOfShadows::cloakStealth::messageClass()
	const {
	static const messages::MessageClass kChain{
		kCloakStealthName, Artifact::ArtifactBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* CloakOfShadows::javaClassName() const {
	return kName;
}

const messages::MessageClass* CloakOfShadows::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Artifact::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* CloakOfShadows::messageClass() const {
	return staticMessageClass();
}

bool CloakOfShadows::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Artifact::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py). The two inner buff
// classes are non-static member classes in Java, so Java's registry skips
// them too; they are restored by CloakOfShadows::restoreFromBundle().
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.CloakOfShadows",
	CloakOfShadows);

}  // namespace

}  // namespace artifacts
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
