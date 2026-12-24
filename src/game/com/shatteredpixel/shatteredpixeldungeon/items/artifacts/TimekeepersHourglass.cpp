// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.artifacts.
// TimekeepersHourglass (SPN v4.0.3), implementation. TimekeepersHourglass.h
// owns the port's scope, its refusals and its reductions.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/TimekeepersHourglass.h"

#include <cstring>
#include <limits>
#include <vector>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Hunger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Regeneration.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/GuidingLight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace artifacts {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TimekeepersHourglass";
const char* const kHourglassRechargeName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TimekeepersHourglass$hourglassRecharge";
const char* const kTimeStasisName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TimekeepersHourglass$timeStasis";
const char* const kTimeFreezeName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TimekeepersHourglass$timeFreeze";
const char* const kSandBagName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TimekeepersHourglass$sandBag";

// The anonymous Actor triggerPresses() schedules (JVM binary name).
const char* const kPressActorName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TimekeepersHourglass$timeFreeze$1";

// Classes the ported bodies name. MagicImmune, Rotberry, Tengu etc. are only
// ever queried by dotted name; Hunger, Plant and Trap are ported.
const char* const kMagicImmune =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";
const char* const kHunger =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hunger";
const char* const kRotberry =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Rotberry";
const char* const kSearingLightCooldown =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"SearingLightCooldown";
const char* const kIlluminated =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"GuidingLight$Illuminated";
const char* const kBlindnessName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";

// Java (:221-222): private static final String SANDBAGS = "sandbags";
// BUFF = "buff".
const char* const SANDBAGS = "sandbags";
const char* const BUFF = "buff";

// Java: `target.next()` dispatches to Hero.next() for a Hero (an isAlive
// guard) and to Actor.next() otherwise. Hero::next is a C++ SHADOW of the
// non-virtual Actor::next, so the dynamic dispatch is reproduced explicitly.
void javaNext(actors::Char& ch) {
	if (actors::hero::Hero* const hero = ch.asHero()) {
		hero->next();
	} else {
		ch.next();
	}
}

// Artifact.artifactProc(Char, int, int) (Artifact.java:158-180). The ported
// Artifact base does not carry it, so this is an exact file-local copy:
// GuidingLight$Illuminated and Talent$SearingLightCooldown are ported, so
// every branch runs for real.
void artifactProc(actors::Char& target, int32_t artifLevel,
                  int32_t chargesUsed) {
	(void)artifLevel;
	(void)chargesUsed;

	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"artifactProc: Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero.subClass, Artifact.java:159)");
	}

	if (Dungeon::hero->subClass == actors::hero::HeroSubClass::PRIEST &&
	    target.buff(kIlluminated) != nullptr) {
		target.buff(kIlluminated)->detach();
		target.damage(
			5 + Dungeon::hero->lvl,
			actors::Char::DamageSource(
				actors::hero::spells::GuidingLight::INSTANCE.messageClass()
					->name));
	}

	if (target.alignment != actors::Char::Alignment::ALLY &&
	    Dungeon::hero->heroClass != actors::hero::HeroClass::CLERIC &&
	    Dungeon::hero->hasTalent(actors::hero::Talent::SEARING_LIGHT) &&
	    Dungeon::hero->buff(kSearingLightCooldown) == nullptr) {
		actors::buffs::Buff::affect<
			actors::hero::spells::GuidingLight::Illuminated>(
			target.shared_from_this(), kIlluminated);
		actors::buffs::Buff::affect<
			actors::hero::talent::SearingLightCooldown>(
			Dungeon::hero->shared_from_this(), kSearingLightCooldown, 20.0f);
	}

	if (target.alignment != actors::Char::Alignment::ALLY &&
	    Dungeon::hero->heroClass != actors::hero::HeroClass::CLERIC &&
	    Dungeon::hero->hasTalent(actors::hero::Talent::SUNRAY)) {
		// 15/25% chance
		if (com::watabou::utils::Random::Int(20) <
		    1 + 2 * Dungeon::hero->pointsInTalent(
		            actors::hero::Talent::SUNRAY)) {
			actors::buffs::Buff::prolong<actors::buffs::Blindness>(
				target.shared_from_this(), kBlindnessName, 4.0f);
		}
	}
}

// Java's anonymous WndOptions in execute(ACTIVATE) (:113-151). Kept as a
// named local class because C++ has no anonymous subclasses.
class ActivateOptions : public windows::WndOptions {
public:
	explicit ActivateOptions(spd::Ref<TimekeepersHourglass> hourglass)
	    : WndOptions(
	          spd::makeRef<sprites::ItemSprite>(
	              sprites::ItemSpriteSheet::ARTIFACT_HOURGLASS),
	          messages::Messages::titleCase(hourglass->name()).str(),
	          messages::Messages::get(hourglass->messageClass(), "prompt")
	              .str(),
	          {messages::Messages::get(hourglass->messageClass(), "stasis")
	               .str(),
	           messages::Messages::get(hourglass->messageClass(), "freeze")
	               .str()}),
	      hourglass_(std::move(hourglass)) {}

protected:
	void onSelect(int index) override {
		WndOptions::onSelect(index);
		hourglass_->onSelectActivateOption(index);
	}

private:
	spd::Ref<TimekeepersHourglass> hourglass_;
};

}  // namespace

// Java (:60-70).
TimekeepersHourglass::TimekeepersHourglass() {
	image_ = sprites::ItemSpriteSheet::ARTIFACT_HOURGLASS;

	levelCap = 5;

	charge_ = 5 + level();
	partialCharge = 0.0f;
	chargeCap = 5 + level();

	defaultAction_ = spd::String(AC_ACTIVATE);
}

// Java (:72-76). Artifact.resetForTrinity (Artifact.java:151-156) is not
// declared by this build's Artifact.h, so its exact body runs here.
void TimekeepersHourglass::resetForTrinity(int32_t visibleLevel) {
	level(spd::Math::round(
		static_cast<float>(visibleLevel * levelCap) / 10.0f));
	exp = std::numeric_limits<int32_t>::min();  // ensures no levelling
	charge_ = chargeCap;
	cooldown = 0;
	charge_ = visibleLevel / 2 - 1;  // grants 4-10 turns of time freeze
}

// ---------------------------------------------------------------------------
// Actions (:83-172).
// ---------------------------------------------------------------------------

// Java (:83-93).
spd::ArrayList<spd::String> TimekeepersHourglass::actions(
	actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = EquipableItem::actions(hero);

	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"TimekeepersHourglass::actions: hero is null (Java NPE'd at "
			"isEquipped(hero), TimekeepersHourglass.java:86)");
	}

	if (isEquipped(hero) && !cursed &&
	    hero->buff(kMagicImmune) == nullptr &&
	    (charge_ > 0 || activeBuff_ != nullptr)) {
		actions.add(spd::String(AC_ACTIVATE));
	}
	return actions;
}

// Java (:95-153). super.execute is EquipableItem's.
void TimekeepersHourglass::execute(actors::hero::Hero* hero,
                                   const spd::String& action) {
	EquipableItem::execute(hero, action);

	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"TimekeepersHourglass::execute: hero is null (Java NPE'd at "
			"hero.buff, TimekeepersHourglass.java:100)");
	}
	if (hero->buff(kMagicImmune) != nullptr) return;

	if (action.equals(AC_ACTIVATE)) {
		if (!isEquipped(hero)) {
			// Java (:104): GLog.i(Messages.get(Artifact.class, "need_to_equip")).
			utils::GLog::i(messages::Messages::get(
				Artifact::staticMessageClass(), "need_to_equip"));
		} else if (activeBuff_ != nullptr) {
			if (!activeBuff_->isInstanceOf(kTimeStasisName)) {
				// do nothing for stasis; otherwise deactivate
				const spd::Ref<ArtifactBuff> buff = activeBuff_;
				buff->detach();
				// Java (:109): GLog.i(Messages.get(this, "deactivate")).
				utils::GLog::i(messages::Messages::get(messageClass(),
				                                      "deactivate"));
			}
		} else if (charge_ <= 0) {
			// Java (:111): GLog.i(Messages.get(this, "no_charge")).
			utils::GLog::i(
				messages::Messages::get(messageClass(), "no_charge"));
		} else if (cursed) {
			// Java (:112): GLog.i(Messages.get(this, "cursed")).
			utils::GLog::i(messages::Messages::get(messageClass(), "cursed"));
		} else {
			// Java (:113-151): GameScene.show(new WndOptions(...)).
			scenes::GameScene::show(spd::makeRef<ActivateOptions>(
				std::static_pointer_cast<TimekeepersHourglass>(
					selfRef())));
		}
	}
}

// Java (:155-160).
void TimekeepersHourglass::activate(actors::Char* ch) {
	Artifact::activate(ch);
	if (activeBuff_ != nullptr) {
		if (ch == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"TimekeepersHourglass::activate: ch is null (Java NPE'd at "
				"activeBuff.attachTo, TimekeepersHourglass.java:159)");
		}
		activeBuff_->attachTo(*ch);
	}
}

// Java (:162-172). super.doUnequip is Artifact's, which reaches the ported
// EquipableItem::doUnequip (Wave 58), so the success branch runs.
bool TimekeepersHourglass::doUnequip(actors::hero::Hero* hero, bool collect,
                                     bool single) {
	if (Artifact::doUnequip(hero, collect, single)) {
		if (activeBuff_ != nullptr) {
			const spd::Ref<ArtifactBuff> buff = activeBuff_;
			buff->detach();
			activeBuff_ = nullptr;
		}
		return true;
	}
	return false;
}

// The WndOptions choice body (:120-149). index 0 = stasis, 1 = freeze.
void TimekeepersHourglass::onSelectActivateOption(int32_t index) {
	if (index == 0) {
		// Java (:122): GLog.i(Messages.get(TimekeepersHourglass.class, "onstasis")).
		utils::GLog::i(messages::Messages::get(messageClass(), "onstasis"));
		scenes::GameScene::flash(static_cast<int32_t>(0x80FFFFFFu));
		// Java (:124): Sample.INSTANCE.play(Assets.Sounds.TELEPORT).
		watabou::noosa::Sample::instance().play(Assets::Sounds::TELEPORT);

		const spd::Ref<timeStasis> stasis = spd::makeRef<timeStasis>();
		stasis->hourglass_ = this;
		activeBuff_ = stasis;
		actors::hero::talent::onArtifactUsed();
		if (Dungeon::hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"TimekeepersHourglass::onSelectActivateOption: Dungeon.hero "
				"is null (Java NPE'd at Dungeon.hero, "
				"TimekeepersHourglass.java:128)");
		}
		activeBuff_->attachTo(*Dungeon::hero);
	} else if (index == 1) {
		// This might be really good...
		if (Dungeon::level == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"TimekeepersHourglass::onSelectActivateOption: Dungeon.level "
				"is null (Java NPE'd at Dungeon.level.mobs, "
				"TimekeepersHourglass.java:132)");
		}
		for (const spd::Ref<actors::mobs::Mob>& mob :
		     Dungeon::level->mobs) {
			if (Dungeon::level->heroFOV[static_cast<size_t>(mob->pos)]) {
				artifactProc(*mob, visiblyUpgraded(), 1);
			}
		}

		// Java (:138): GLog.i(Messages.get(TimekeepersHourglass.class, "onfreeze")).
		utils::GLog::i(messages::Messages::get(messageClass(), "onfreeze"));
		scenes::GameScene::flash(static_cast<int32_t>(0x80FFFFFFu));
		// Java (:140): Sample.INSTANCE.play(Assets.Sounds.TELEPORT).
		watabou::noosa::Sample::instance().play(Assets::Sounds::TELEPORT);

		if (Dungeon::hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"TimekeepersHourglass::onSelectActivateOption: Dungeon.hero "
				"is null (Java NPE'd at Dungeon.hero, "
				"TimekeepersHourglass.java:142)");
		}
		actors::buffs::Invisibility::dispel(*Dungeon::hero);
		const spd::Ref<timeFreeze> freeze = spd::makeRef<timeFreeze>();
		freeze->hourglass_ = this;
		activeBuff_ = freeze;
		actors::hero::talent::onArtifactUsed();
		activeBuff_->attachTo(*Dungeon::hero);
		charge_--;
		static_cast<timeFreeze*>(activeBuff_.get())->processTime(0.0f);
	}
}

// ---------------------------------------------------------------------------
// Charge, level and description (:174-218).
// ---------------------------------------------------------------------------

// Java (:174-177). The Java inner class captures the outer instance; the port
// sets it explicitly.
spd::Ref<Artifact::ArtifactBuff> TimekeepersHourglass::passiveBuff() {
	const spd::Ref<hourglassRecharge> buff =
		spd::makeRef<hourglassRecharge>();
	buff->hourglass_ = this;
	return buff;
}

// Java (:179-192).
void TimekeepersHourglass::charge(actors::hero::Hero* target, float amount) {
	if (charge_ < chargeCap && !cursed) {
		if (target == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"TimekeepersHourglass::charge: target is null (Java NPE'd at "
				"target.buff, TimekeepersHourglass.java:181)");
		}
		if (target->buff(kMagicImmune) == nullptr) {
			partialCharge += 0.25f * amount;
			while (partialCharge >= 1.0f) {
				partialCharge -= 1.0f;
				charge_++;
			}
			if (charge_ >= chargeCap) {
				partialCharge = 0.0f;
			}
			Item::updateQuickslot();
		}
	}
}

// Java (:194-203).
Item& TimekeepersHourglass::upgrade() {
	chargeCap += 1;

	// for artifact transmutation.
	while (level() + 1 > sandBags) {
		sandBags++;
	}

	return Item::upgrade();
}

// Java (:205-218).
spd::String TimekeepersHourglass::desc() {
	spd::String result = Item::desc();

	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"TimekeepersHourglass::desc: Dungeon.hero is null (Java NPE'd at "
			"isEquipped(Dungeon.hero), TimekeepersHourglass.java:209)");
	}

	if (isEquipped(Dungeon::hero.get())) {
		if (!cursed) {
			if (level() < levelCap) {
				result = result + "\n\n" +
				         messages::Messages::get(messageClass(),
				                                 "desc_hint");
			}
		} else {
			result = result + "\n\n" +
			         messages::Messages::get(messageClass(), "desc_cursed");
		}
	}
	return result;
}

// ---------------------------------------------------------------------------
// Save (:221-249).
// ---------------------------------------------------------------------------

// Java (:224-231).
void TimekeepersHourglass::storeInBundle(spd::Bundle& bundle) const {
	Artifact::storeInBundle(bundle);
	bundle.putInt(SANDBAGS, sandBags);

	if (activeBuff_ != nullptr) {
		bundle.putBundlable(BUFF, activeBuff_.get());
	}
}

// Java (:233-249). The two buffs belong to the hourglass, so Java unbundles
// them within this class instead of through the registry.
void TimekeepersHourglass::restoreFromBundle(spd::Bundle& bundle) {
	Artifact::restoreFromBundle(bundle);
	sandBags = bundle.getInt(SANDBAGS);

	if (bundle.contains(BUFF)) {
		spd::Bundle buffBundle = bundle.getBundle(BUFF);

		if (buffBundle.contains(timeFreeze::PRESSES)) {
			const spd::Ref<timeFreeze> buff = spd::makeRef<timeFreeze>();
			buff->hourglass_ = this;
			activeBuff_ = buff;
		} else {
			const spd::Ref<timeStasis> buff = spd::makeRef<timeStasis>();
			buff->hourglass_ = this;
			activeBuff_ = buff;
		}

		activeBuff_->restoreFromBundle(buffBundle);
	}
}

// ---------------------------------------------------------------------------
// hourglassRecharge (:251-281).
// ---------------------------------------------------------------------------

// Java (:253-279).
bool TimekeepersHourglass::hourglassRecharge::act() {
	if (hourglass_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"hourglassRecharge::act on a buff with no TimekeepersHourglass "
			"owner");
	}

	if (hourglass_->charge_ < hourglass_->chargeCap && !hourglass_->cursed) {
		if (target == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"hourglassRecharge::act: target is null (Java NPE'd at "
				"target.buff, TimekeepersHourglass.java:257)");
		}
		if (target->buff(kMagicImmune) == nullptr &&
		    actors::buffs::Regeneration::regenOn()) {
			// 90 turns to charge at full, 60 turns to charge at 0/10
			float chargeGain =
				1.0f / (90.0f -
				        static_cast<float>(hourglass_->chargeCap -
				                           hourglass_->charge_) *
				            3.0f);
			chargeGain *= Artifact::rechargeSpeedMultiplier(*target);
			hourglass_->partialCharge += chargeGain;

			while (hourglass_->partialCharge >= 1.0f) {
				hourglass_->partialCharge -= 1.0f;
				hourglass_->charge_++;

				if (hourglass_->charge_ == hourglass_->chargeCap) {
					hourglass_->partialCharge = 0.0f;
				}
			}
		}
	} else if (hourglass_->cursed &&
	           com::watabou::utils::Random::Int(10) == 0) {
		if (target == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"hourglassRecharge::act: target is null (Java NPE'd at "
				"(Hero) target, TimekeepersHourglass.java:273)");
		}
		actors::hero::Hero* const hero = target->asHero();
		if (hero == nullptr) {
			spd::throwJavaException(
				"ClassCastException",
				"hourglassRecharge::act: target is not a Hero (Java cast "
				"(Hero) target, TimekeepersHourglass.java:273)");
		}
		hero->spend(TICK);
	}

	Item::updateQuickslot();

	spend(TICK);

	return true;
}

// ---------------------------------------------------------------------------
// timeStasis (:283-348).
// ---------------------------------------------------------------------------

// Java's instance initializer (:285-288).
TimekeepersHourglass::timeStasis::timeStasis() {
	type = buffType::POSITIVE;
	// acts after all other buffs, so they are prevented
	actPriority_ = Actor::BUFF_PRIO - 3;
}

// Java (:290-323).
bool TimekeepersHourglass::timeStasis::attachTo(actors::Char& ch) {
	if (hourglass_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"timeStasis::attachTo on a buff with no TimekeepersHourglass "
			"owner");
	}

	if (Artifact::ArtifactBuff::attachTo(ch)) {
		actors::buffs::Invisibility::dispel();

		const int32_t usedCharge = spd::Math::min(hourglass_->charge_, 2);
		// buffs always act last, so the stasis buff should end a turn early.
		spend(static_cast<float>(5 * usedCharge));

		// shouldn't punish the player for going into stasis frequently
		const spd::Ref<actors::buffs::Hunger> hunger =
			actors::buffs::Buff::affect<actors::buffs::Hunger>(
				ch.shared_from_this(), kHunger);
		if (hunger != nullptr && !hunger->isStarving()) {
			hunger->satisfy(static_cast<float>(5 * usedCharge));
		}

		hourglass_->charge_ -= usedCharge;

		ch.invisible++;
		ch.paralysed++;
		javaNext(ch);

		Item::updateQuickslot();

		if (Dungeon::hero != nullptr) {
			Dungeon::observe();
		}

		return true;
	}
	return false;
}

// Java (:325-329).
bool TimekeepersHourglass::timeStasis::act() {
	detach();
	return true;
}

// Java (:331-338).
void TimekeepersHourglass::timeStasis::detach() {
	if (hourglass_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"timeStasis::detach on a buff with no TimekeepersHourglass "
			"owner");
	}
	// activeBuff_ = null below may drop the last Ref to this buff.
	const spd::Ref<timeStasis> keepAlive =
		std::static_pointer_cast<timeStasis>(shared_from_this());

	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"timeStasis::detach: target is null (Java NPE'd at "
			"target.invisible, TimekeepersHourglass.java:333)");
	}
	if (target->invisible > 0) target->invisible--;
	if (target->paralysed > 0) target->paralysed--;
	actors::buffs::Buff::detach();
	hourglass_->activeBuff_ = nullptr;
	Dungeon::observe();
}

// Java (:340-347).
void TimekeepersHourglass::timeStasis::fx(bool on) {
	if (target == nullptr || target->sprite == nullptr) {
		return;
	}
	if (on) {
		target->sprite->add(actors::sprites::CharSprite::State::PARALYSED);
	} else {
		if (target->paralysed == 0) {
			target->sprite->remove(actors::sprites::CharSprite::State::PARALYSED);
		}
		if (target->invisible == 0) {
			target->sprite->remove(actors::sprites::CharSprite::State::INVISIBLE);
		}
	}
}

// ---------------------------------------------------------------------------
// timeFreeze (:350-498).
// ---------------------------------------------------------------------------

// Java's instance initializer (:352-355).
TimekeepersHourglass::timeFreeze::timeFreeze() {
	type = buffType::POSITIVE;
}

// Java (:360-376).
void TimekeepersHourglass::timeFreeze::processTime(float time) {
	if (hourglass_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"timeFreeze::processTime on a buff with no TimekeepersHourglass "
			"owner");
	}
	// detach() below may drop the last Ref to this buff.
	const spd::Ref<timeFreeze> keepAlive =
		std::static_pointer_cast<timeFreeze>(shared_from_this());

	turnsToCost -= time;

	// use 1/1,000 to account for rounding errors
	while (turnsToCost < -0.001f) {
		turnsToCost += 2.0f;
		hourglass_->charge_--;
	}

	Item::updateQuickslot();

	if (hourglass_->charge_ < 0 ||
	    (hourglass_->charge_ == 0 && turnsToCost <= 0.0f)) {
		hourglass_->charge_ = 0;
		detach();
	}
}

// Java (:378-381).
void TimekeepersHourglass::timeFreeze::setDelayedPress(int32_t cell) {
	if (!presses.contains(cell)) {
		presses.add(cell);
	}
}

// Java (:383-407). The anonymous Actor is a local class with Java's VFX
// priority; it runs the queued plant/trap triggers and removes itself.
void TimekeepersHourglass::timeFreeze::triggerPresses() {
	if (hourglass_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"timeFreeze::triggerPresses on a buff with no "
			"TimekeepersHourglass owner");
	}

	const spd::ArrayList<int32_t> toTrigger = presses;
	presses = spd::ArrayList<int32_t>();

	class PressActor : public actors::Actor {
	public:
		explicit PressActor(const spd::ArrayList<int32_t>& cells)
			: cells_(cells) {
			actPriority_ = VFX_PRIO;
		}

		const char* javaClassName() const override { return kPressActorName; }

		spd::Ref<actors::Actor> self_;

	protected:
		bool act() override {
			for (const int32_t cell : cells_) {
				if (Dungeon::level == nullptr) {
					spd::throwJavaException(
						"NullPointerException",
						"timeFreeze$1::act: Dungeon.level is null (Java NPE'd "
						"at Dungeon.level.plants, "
						"TimekeepersHourglass.java:394)");
				}
				const spd::Ref<plants::Plant>& plant =
					Dungeon::level->plants.get(cell);
				if (plant != nullptr) {
					plant->trigger();
				}
				const spd::Ref<levels::traps::Trap>& trap =
					Dungeon::level->traps.get(cell);
				if (trap != nullptr) {
					trap->trigger();
				}
			}
			actors::Actor::remove(self_);
			self_ = nullptr;
			return true;
		}

	private:
		spd::ArrayList<int32_t> cells_;
	};

	const spd::Ref<PressActor> pressActor = spd::makeRef<PressActor>(toTrigger);
	pressActor->self_ = pressActor;
	actors::Actor::add(pressActor);
}

// Java (:409-422).
void TimekeepersHourglass::timeFreeze::disarmPresses() {
	if (hourglass_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"timeFreeze::disarmPresses on a buff with no "
			"TimekeepersHourglass owner");
	}
	for (const int32_t cell : presses) {
		if (Dungeon::level == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"timeFreeze::disarmPresses: Dungeon.level is null (Java NPE'd "
				"at Dungeon.level.plants, TimekeepersHourglass.java:411)");
		}
		const spd::Ref<plants::Plant>& plant =
			Dungeon::level->plants.get(cell);
		// Rotberry is unported, so no object can answer true today; the test
		// is kept exact for when it lands.
		if (plant != nullptr && !plant->isInstanceOf(kRotberry)) {
			Dungeon::level->uproot(cell);
		}
		const spd::Ref<levels::traps::Trap>& trap =
			Dungeon::level->traps.get(cell);
		if (trap != nullptr && trap->disarmedByActivation) {
			trap->disarm();
		}
	}

	presses = spd::ArrayList<int32_t>();
}

// Java (:424-431).
void TimekeepersHourglass::timeFreeze::detach() {
	if (hourglass_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"timeFreeze::detach on a buff with no TimekeepersHourglass "
			"owner");
	}
	// activeBuff_ = null below may drop the last Ref to this buff.
	const spd::Ref<timeFreeze> keepAlive =
		std::static_pointer_cast<timeFreeze>(shared_from_this());

	Item::updateQuickslot();
	actors::buffs::Buff::detach();
	hourglass_->activeBuff_ = nullptr;
	triggerPresses();
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"timeFreeze::detach: target is null (Java NPE'd at target.next, "
			"TimekeepersHourglass.java:430)");
	}
	javaNext(*target);
}

// Java (:433-446).
void TimekeepersHourglass::timeFreeze::fx(bool on) {
	if (target == nullptr || target->asHero() == nullptr) return;

	watabou::noosa::particles::Emitter::freezeEmitters = on;
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"timeFreeze::fx: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.mobs, TimekeepersHourglass.java:438)");
	}
	for (const spd::Ref<actors::mobs::Mob>& mob : Dungeon::level->mobs) {
		// Mob hides Char's sprite FIELD with Java's sprite() method; a
		// base-qualified read spells the field (Mob.h).
		if (static_cast<actors::Char&>(*mob).sprite != nullptr) {
			if (on) {
				static_cast<actors::Char&>(*mob).sprite->add(
				    actors::sprites::CharSprite::State::PARALYSED);
			} else if (mob->paralysed <= 0) {
				static_cast<actors::Char&>(*mob).sprite->remove(
				    actors::sprites::CharSprite::State::PARALYSED);
			}
		}
	}
}

// Java (:448-451).
int32_t TimekeepersHourglass::timeFreeze::icon() {
	return ui::BuffIndicator::TIME;
}

// Java (:453-456): icon.hardlight(1f, 0.5f, 0) -- the Image layer.
// tintIcon stays Buff's no-op; the tint is UI-only and unported.

// Java (:458-461).
float TimekeepersHourglass::timeFreeze::iconFadePercent() {
	return spd::Math::max(0.0f, (2.0f - turnsToCost) / 2.0f);
}

// Java (:463-466): Integer.toString((int)(turnsToCost + 0.001f)).
spd::String TimekeepersHourglass::timeFreeze::iconTextDisplay() {
	return spd::String(
		std::to_string(spd::Math::toInt(turnsToCost + 0.001f)));
}

// Java (:468-471).
spd::String TimekeepersHourglass::timeFreeze::desc() {
	return messages::Messages::get(
		messageClass(), "desc",
		messages::Messages::decimalFormat(
			"#.##",
			static_cast<double>(spd::Math::max(0.0f, turnsToCost))));
}

// Java (:476-486).
void TimekeepersHourglass::timeFreeze::storeInBundle(
	spd::Bundle& bundle) const {
	actors::buffs::Buff::storeInBundle(bundle);

	std::vector<int> values;
	values.reserve(static_cast<size_t>(presses.size()));
	for (int32_t i = 0; i < presses.size(); i++) {
		values.push_back(presses.get(i));
	}
	bundle.putIntArray(PRESSES, values);

	bundle.putFloat(TURNSTOCOST, turnsToCost);
}

// Java (:488-497).
void TimekeepersHourglass::timeFreeze::restoreFromBundle(
	spd::Bundle& bundle) {
	actors::buffs::Buff::restoreFromBundle(bundle);

	const std::vector<int> values = bundle.getIntArray(PRESSES);
	for (const int value : values) {
		presses.add(value);
	}

	turnsToCost = bundle.getFloat(TURNSTOCOST);
}

// ---------------------------------------------------------------------------
// sandBag (:500-542).
// ---------------------------------------------------------------------------

// Java (:502-504).
TimekeepersHourglass::sandBag::sandBag() {
	image_ = sprites::ItemSpriteSheet::SANDBAG;
}

// Java (:506-526).
bool TimekeepersHourglass::sandBag::doPickUp(actors::hero::Hero* hero,
                                             int32_t pos) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"sandBag::doPickUp: hero is null (Java NPE'd at "
			"hero.belongings, TimekeepersHourglass.java:510)");
	}

	// Java (:508-509): Catalog.setSeen(getClass());
	// Statistics.itemTypesDiscovered.add(getClass());
	const spd::Class* const cls = spd::findClass(javaClassName());
	if (cls != nullptr) {
		journal::Catalog::setSeen(cls);
		Statistics::itemTypesDiscovered.add(cls);
	}

	const spd::Ref<Item> hourglassItem =
		hero->belongings.getItem(kName);
	TimekeepersHourglass* const hourglass =
		hourglassItem != nullptr
			? static_cast<TimekeepersHourglass*>(hourglassItem.get())
			: nullptr;
	if (hourglass != nullptr && !hourglass->cursed) {
		hourglass->upgrade();
		// Java (:513): Catalog.countUses(hourglass.getClass(), 2).
		const spd::Class* const hourglassCls =
			spd::findClass(hourglass->javaClassName());
		if (hourglassCls != nullptr) {
			journal::Catalog::countUses(hourglassCls, 2);
		}
		// Java (:514): Sample.INSTANCE.play(Assets.Sounds.DEWDROP).
		watabou::noosa::Sample::instance().play(Assets::Sounds::DEWDROP);
		if (hourglass->level() == hourglass->levelCap) {
			// Java (:516): GLog.p(Messages.get(this, "maxlevel")).
			utils::GLog::p(
				messages::Messages::get(messageClass(), "maxlevel"));
		} else {
			// Java (:518): GLog.i(Messages.get(this, "levelup")).
			utils::GLog::i(
				messages::Messages::get(messageClass(), "levelup"));
		}
		// Java (:519): GameScene.pickUp(this, pos).
		scenes::GameScene::pickUp(selfRef(), pos);
		hero->spendAndNext(pickupDelay());
		return true;
	} else {
		// Java (:523): GLog.w(Messages.get(this, "no_hourglass")).
		utils::GLog::w(
			messages::Messages::get(messageClass(), "no_hourglass"));
		return false;
	}
}

// Java (:528-531).
int TimekeepersHourglass::sandBag::value() {
	return 30;
}

// Java (:533-536).
bool TimekeepersHourglass::sandBag::isUpgradable() {
	return false;
}

// Java (:538-541).
bool TimekeepersHourglass::sandBag::isIdentified() {
	return true;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* TimekeepersHourglass::hourglassRecharge::javaClassName() const {
	return kHourglassRechargeName;
}

bool TimekeepersHourglass::hourglassRecharge::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kHourglassRechargeName) == 0 ||
	       Artifact::ArtifactBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass*
TimekeepersHourglass::hourglassRecharge::messageClass() const {
	static const messages::MessageClass kChain{
		kHourglassRechargeName, Artifact::ArtifactBuff::messageClass()};
	return &kChain;
}

const char* TimekeepersHourglass::timeStasis::javaClassName() const {
	return kTimeStasisName;
}

bool TimekeepersHourglass::timeStasis::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kTimeStasisName) == 0 ||
	       Artifact::ArtifactBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* TimekeepersHourglass::timeStasis::messageClass()
	const {
	static const messages::MessageClass kChain{
		kTimeStasisName, Artifact::ArtifactBuff::messageClass()};
	return &kChain;
}

const char* TimekeepersHourglass::timeFreeze::javaClassName() const {
	return kTimeFreezeName;
}

bool TimekeepersHourglass::timeFreeze::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kTimeFreezeName) == 0 ||
	       Artifact::ArtifactBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* TimekeepersHourglass::timeFreeze::messageClass()
	const {
	static const messages::MessageClass kChain{
		kTimeFreezeName, Artifact::ArtifactBuff::messageClass()};
	return &kChain;
}

const char* TimekeepersHourglass::sandBag::javaClassName() const {
	return kSandBagName;
}

const messages::MessageClass* TimekeepersHourglass::sandBag::staticMessageClass() {
	static const messages::MessageClass kChain{
		kSandBagName, Item::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* TimekeepersHourglass::sandBag::messageClass()
	const {
	return staticMessageClass();
}

bool TimekeepersHourglass::sandBag::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kSandBagName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

const char* TimekeepersHourglass::javaClassName() const {
	return kName;
}

const messages::MessageClass* TimekeepersHourglass::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Artifact::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* TimekeepersHourglass::messageClass() const {
	return staticMessageClass();
}

bool TimekeepersHourglass::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Artifact::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for each name when a
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TimekeepersHourglass",
	TimekeepersHourglass);
const bool kRegisteredRecharge = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TimekeepersHourglass$hourglassRecharge",
	TimekeepersHourglass::hourglassRecharge);
const bool kRegisteredStasis = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TimekeepersHourglass$timeStasis",
	TimekeepersHourglass::timeStasis);
const bool kRegisteredFreeze = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TimekeepersHourglass$timeFreeze",
	TimekeepersHourglass::timeFreeze);
const bool kRegisteredSandBag = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TimekeepersHourglass$sandBag",
	TimekeepersHourglass::sandBag);

}  // namespace

}  // namespace artifacts
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
