// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.artifacts.
// MasterThievesArmband (SPN v4.0.3), implementation. MasterThievesArmband.h
// owns the port's scope, its refusals and its reductions.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/MasterThievesArmband.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/CounterBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Cripple.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Weakness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/GuidingLight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/CrystalMimic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/GoldenMimic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mimic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Surprise.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/CellSelector.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/Callback.h"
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
	"MasterThievesArmband";
const char* const kThieveryName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"MasterThievesArmband$Thievery";
const char* const kStolenTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"MasterThievesArmband$StolenTracker";

// Classes the ported bodies name. MagicImmune and Shopkeeper are unported, so
// only their names can be queried.
const char* const kMagicImmune =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";
const char* const kShopkeeper =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Shopkeeper";
const char* const kMimic =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mimic";
const char* const kGoldenMimic =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GoldenMimic";
const char* const kCrystalMimic =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalMimic";
const char* const kDewdrop =
	"com.shatteredpixel.shatteredpixeldungeon.items.Dewdrop";
const char* const kBlindness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
const char* const kCripple =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple";
const char* const kWeakness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Weakness";
const char* const kStolenTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"MasterThievesArmband$StolenTracker";
const char* const kSearingLightCooldown =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"SearingLightCooldown";
const char* const kIlluminated =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"GuidingLight$Illuminated";

// Linker anchors: the Mimic family and the three prolonged buffs are named only
// through dotted strings + templates here, so a static archive could drop their
// TUs (and registry entries). The volatile reads below keep the thunks.
spd::Ref<actors::mobs::Mimic> (*volatile const kLinkMimic)() = []() {
	return spd::makeRef<actors::mobs::Mimic>();
};
spd::Ref<actors::mobs::GoldenMimic> (*volatile const kLinkGoldenMimic)() = []() {
	return spd::makeRef<actors::mobs::GoldenMimic>();
};
spd::Ref<actors::mobs::CrystalMimic> (*volatile const kLinkCrystalMimic)() =
	[]() { return spd::makeRef<actors::mobs::CrystalMimic>(); };
spd::Ref<actors::buffs::Blindness> (*volatile const kLinkBlindness)() = []() {
	return spd::makeRef<actors::buffs::Blindness>();
};
spd::Ref<actors::buffs::Cripple> (*volatile const kLinkCripple)() = []() {
	return spd::makeRef<actors::buffs::Cripple>();
};
spd::Ref<actors::buffs::Weakness> (*volatile const kLinkWeakness)() = []() {
	return spd::makeRef<actors::buffs::Weakness>();
};

// Java: `ch instanceof Mimic`. Mimic, GoldenMimic and CrystalMimic are the
// ported Mimic subclasses (the same seam Vampiric::isMimic uses); Char has no
// isInstanceOf. The anchors above keep the family linked.
bool isMimic(actors::Char& ch) {
	(void)kLinkMimic;
	(void)kLinkGoldenMimic;
	(void)kLinkCrystalMimic;
	const char* const name = ch.javaClassName();
	return std::strcmp(name, kMimic) == 0 ||
	       std::strcmp(name, kGoldenMimic) == 0 ||
	       std::strcmp(name, kCrystalMimic) == 0;
}

// Java: `ch instanceof Mob`. Hero and Mob are the only direct Char subclasses
// in the Java tree and Hero has none, so on a non-null Char this is exactly
// "not a Hero" -- Char::asHero() is the port's hierarchy seam (the same helper
// FlashingTrap.cpp uses).
bool isMob(actors::Char& ch) {
	return ch.asHero() == nullptr;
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
				target.shared_from_this(), kBlindness, 4.0f);
		}
	}
}

// Java's anonymous CellSelector.Listener targeter (:113-211). Kept as a named
// local class because C++ has no anonymous subclasses.
class StealListener : public scenes::CellSelector::Listener {
public:
	explicit StealListener(spd::Ref<MasterThievesArmband> armband)
	    : armband_(std::move(armband)) {}

	void onSelect(std::optional<int32_t> cell) override {
		armband_->onSelectTarget(cell);
	}

	std::string prompt() override { return armband_->prompt().c_str(); }

private:
	spd::Ref<MasterThievesArmband> armband_;
};

// Java's anonymous Callback around stealFromMob(ch) (:127-130): the attack
// animation calls it. Holds Refs so the armband and the mob survive the
// animation, like Java's captured references.
class StealCallback : public watabou::utils::Callback {
public:
	StealCallback(spd::Ref<MasterThievesArmband> armband,
	              spd::Ref<actors::mobs::Mob> ch)
	    : armband_(std::move(armband)), ch_(std::move(ch)) {}

	void call() override { armband_->stealFromMob(*ch_); }

private:
	spd::Ref<MasterThievesArmband> armband_;
	spd::Ref<actors::mobs::Mob> ch_;
};

}  // namespace

// Java (:57-67).
MasterThievesArmband::MasterThievesArmband() {
	image_ = sprites::ItemSpriteSheet::ARTIFACT_ARMBAND;
	// image = ItemSpriteSheet.ARTIFACT_ARMBAND -- an asset id, omitted.

	exp = 0;
	levelCap = 10;

	charge_ = 0;
	partialCharge = 0.0f;
	chargeCap = 5 + level() / 2;

	defaultAction_ = spd::String(AC_STEAL);
}

// ---------------------------------------------------------------------------
// Actions (:71-111).
// ---------------------------------------------------------------------------

// Java (:71-81).
spd::ArrayList<spd::String> MasterThievesArmband::actions(
	actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = EquipableItem::actions(hero);

	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MasterThievesArmband::actions: hero is null (Java NPE'd at "
			"isEquipped(hero), MasterThievesArmband.java:74)");
	}

	if (isEquipped(hero) && charge_ > 0 &&
	    hero->buff(kMagicImmune) == nullptr && !cursed) {
		actions.add(spd::String(AC_STEAL));
	}
	return actions;
}

// Java (:83-111). super.execute is EquipableItem's.
void MasterThievesArmband::execute(actors::hero::Hero* hero,
                                  const spd::String& action) {
	EquipableItem::execute(hero, action);

	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MasterThievesArmband::execute: hero is null (Java NPE'd at "
			"hero.buff, MasterThievesArmband.java:87)");
	}
	if (hero->buff(kMagicImmune) != nullptr) return;

	if (action.equals(AC_STEAL)) {
		curUser = hero;

		if (!isEquipped(hero)) {
			// Java: GLog.i(Messages.get(Artifact.class, "need_to_equip")).
			utils::GLog::i(messages::Messages::get(
				Artifact::staticMessageClass(), "need_to_equip"));
			usesTargeting = false;
		} else if (charge_ < 1) {
			// Java: GLog.i(Messages.get(this, "no_charge")).
			utils::GLog::i(
				messages::Messages::get(messageClass(), "no_charge"));
			usesTargeting = false;
		} else if (cursed) {
			// Java: GLog.w(Messages.get(this, "cursed")).
			utils::GLog::w(messages::Messages::get(messageClass(), "cursed"));
			usesTargeting = false;
		} else {
			usesTargeting = true;
			// Java (:107): GameScene.selectCell(targeter).
			scenes::GameScene::selectCell(spd::makeRef<StealListener>(
				std::static_pointer_cast<MasterThievesArmband>(selfRef())));
		}
	}
}

// Java (:113-211), the targeter body.
void MasterThievesArmband::onSelectTarget(std::optional<int32_t> target) {
	if (!target.has_value()) {
		return;
	}
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MasterThievesArmband::onSelectTarget: curUser is null (Java "
			"NPE'd at curUser.pos, MasterThievesArmband.java:120)");
	}
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"MasterThievesArmband::onSelectTarget: Dungeon.level is null "
			"(Java NPE'd at Dungeon.level.adjacent, "
			"MasterThievesArmband.java:120)");
	}

	if (!Dungeon::level->adjacent(curUser->pos, *target) ||
	    actors::Actor::findChar(*target) == nullptr) {
		// Java: GLog.w(Messages.get(this, "no_target")).
		utils::GLog::w(messages::Messages::get(messageClass(), "no_target"));
	} else {
		actors::Char* const ch = actors::Actor::findChar(*target);
		if (ch == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"MasterThievesArmband::onSelectTarget: target char "
				"vanished between the two lookups (Java NPE'd at ch, "
				"MasterThievesArmband.java:123)");
		}
		if (std::strcmp(ch->javaClassName(), kShopkeeper) == 0) {
			// Java: GLog.w(Messages.get(this, "steal_shopkeeper")).
			utils::GLog::w(
				messages::Messages::get(messageClass(), "steal_shopkeeper"));
		} else if (ch->alignment != actors::Char::Alignment::ENEMY &&
		           !(isMimic(*ch) &&
		             ch->alignment == actors::Char::Alignment::NEUTRAL)) {
			// Java: GLog.w(Messages.get(this, "no_target")).
			utils::GLog::w(
				messages::Messages::get(messageClass(), "no_target"));
		} else if (isMob(*ch)) {
			curUser->busy();
			// Java (:127-130): curUser.sprite.attack(target, new Callback()
			// { call() { stealFromMob(ch); } }). Headless (null sprite) the
			// animation is instantaneous, so the callback body runs directly.
			if (curUser->sprite != nullptr) {
				curUser->sprite->attack(
					*target,
					spd::makeRef<StealCallback>(
						std::static_pointer_cast<MasterThievesArmband>(
							selfRef()),
						std::static_pointer_cast<actors::mobs::Mob>(
							ch->shared_from_this())));
			} else {
				stealFromMob(static_cast<actors::mobs::Mob&>(*ch));
			}
		}
	}
}

// Java (:131-200), the attack callback.
void MasterThievesArmband::stealFromMob(actors::mobs::Mob& ch) {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MasterThievesArmband::stealFromMob: curUser is null (Java NPE'd "
			"at curUser, MasterThievesArmband.java:136)");
	}

	// Java (:134): Sample.INSTANCE.play(Assets.Sounds.HIT).
	watabou::noosa::Sample::instance().play(Assets::Sounds::HIT);

	const bool surprised = ch.surprisedBy(curUser, false);
	float lootMultiplier = 1.0f + 0.1f * level();
	int32_t debuffDuration = 3 + level() / 2;

	actors::buffs::Invisibility::dispel(*curUser);

	if (surprised) {
		lootMultiplier += 0.5f;
		// Java (:144-145): Surprise.hit(ch); Sample.play(HIT_STRONG).
		effects::Surprise::hit(ch);
		watabou::noosa::Sample::instance().play(Assets::Sounds::HIT_STRONG);
		debuffDuration += 2;
		exp += 2;
	}

	float lootChance = ch.lootChance() * lootMultiplier;

	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MasterThievesArmband::stealFromMob: Dungeon.hero is null (Java "
			"NPE'd at Dungeon.hero.lvl, MasterThievesArmband.java:152)");
	}
	if (Dungeon::hero->lvl > ch.maxLvl + 2) {
		lootChance = 0.0f;
	} else if (ch.buff(kStolenTracker) != nullptr) {
		lootChance = 0.0f;
	}

	const spd::Ref<actors::Char> chRef = ch.shared_from_this();

	if (lootChance == 0.0f) {
		// Java (:159): GLog.w(Messages.get(MasterThievesArmband.class,
		//                              "no_steal")).
		utils::GLog::w(
			messages::Messages::get(staticMessageClass(), "no_steal"));
	} else if (com::watabou::utils::Random::Float() <= lootChance) {
		const spd::Ref<items::Item> loot = ch.createLoot();
		if (loot == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"MasterThievesArmband::stealFromMob: createLoot() returned "
				"null (Java NPE'd at Challenges.isItemBlocked(loot), "
				"MasterThievesArmband.java:162)");
		}
		if (Challenges::isItemBlocked(loot->isInstanceOf(kDewdrop))) {
			// Java (:163): GLog.i(Messages.get(MasterThievesArmband.class,
			//                              "failed_steal")).
			utils::GLog::i(messages::Messages::get(staticMessageClass(),
			                                       "failed_steal"));
			actors::buffs::Buff::affect<StolenTracker>(chRef, kStolenTracker)
				->setItemStolen(false);
		} else {
			if (loot->doPickUp(curUser)) {
				// item collection happens instantly
				curUser->spend(-loot->pickupDelay());
			} else {
				if (!Dungeon::level) {
					spd::throwJavaException(
						"NullPointerException",
						"MasterThievesArmband::stealFromMob: Dungeon.level is "
						"null (Java NPE'd at Dungeon.level.drop, "
						"MasterThievesArmband.java:170)");
				}
				const spd::Ref<items::Heap> heap =
					Dungeon::level->drop(loot, curUser->pos);
				// Java (:170): ...drop(loot, curUser.pos).sprite.drop().
				if (heap != nullptr && heap->sprite != nullptr) {
					heap->sprite->drop();
				}
			}
			// Java (:172): GLog.i(Messages.get(MasterThievesArmband.class,
			//                               "stole_item", loot.name())).
			utils::GLog::i(messages::Messages::get(
				staticMessageClass(), "stole_item", loot->name()));
			actors::buffs::Buff::affect<StolenTracker>(chRef, kStolenTracker)
				->setItemStolen(true);
		}
	} else {
		// Java (:176): GLog.i(Messages.get(MasterThievesArmband.class,
		//                               "failed_steal")).
		utils::GLog::i(
			messages::Messages::get(staticMessageClass(), "failed_steal"));
		actors::buffs::Buff::affect<StolenTracker>(chRef, kStolenTracker)
			->setItemStolen(false);
	}

	(void)kLinkBlindness;
	(void)kLinkCripple;
	(void)kLinkWeakness;
	actors::buffs::Buff::prolong<actors::buffs::Blindness>(
		chRef, kBlindness, static_cast<float>(debuffDuration));
	actors::buffs::Buff::prolong<actors::buffs::Cripple>(
		chRef, kCripple, static_cast<float>(debuffDuration));
	if (surprised) {
		actors::buffs::Buff::prolong<actors::buffs::Weakness>(
			chRef, kWeakness, static_cast<float>(debuffDuration));
	}

	artifactProc(ch, visiblyUpgraded(), 1);

	charge_--;
	exp += 3;
	actors::hero::talent::onArtifactUsed();
	while (exp >= (10 + spd::Math::round(3.33f * level())) &&
	       level() < levelCap) {
		exp -= 10 + spd::Math::round(3.33f * level());
		// Java (:193): Catalog.countUse(MasterThievesArmband.class).
		const spd::Class* const cls = spd::findClass(javaClassName());
		if (cls != nullptr) {
			journal::Catalog::countUse(cls);
		}
		// Java (:194): GLog.p(Messages.get(MasterThievesArmband.class,
		//                               "level_up")).
		utils::GLog::p(
			messages::Messages::get(staticMessageClass(), "level_up"));
		upgrade();
	}
	Item::updateQuickslot();
	curUser->next();
}

// ---------------------------------------------------------------------------
// Charge and level (:220-262).
// ---------------------------------------------------------------------------

// Java (:220-223). The Java inner class captures the outer instance; the port
// sets it explicitly.
spd::Ref<Artifact::ArtifactBuff> MasterThievesArmband::passiveBuff() {
	const spd::Ref<Thievery> buff = spd::makeRef<Thievery>();
	buff->armband_ = this;
	return buff;
}

// Java (:225-241).
void MasterThievesArmband::charge(actors::hero::Hero* target, float amount) {
	if (cursed) return;
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MasterThievesArmband::charge: target is null (Java NPE'd at "
			"target.buff, MasterThievesArmband.java:227)");
	}
	if (target->buff(kMagicImmune) != nullptr) return;

	if (charge_ < chargeCap) {
		partialCharge += 0.1f * amount;
		while (partialCharge >= 1.0f) {
			charge_++;
			partialCharge -= 1.0f;
		}
		if (charge_ >= chargeCap) {
			// Java: GLog.p(Messages.get(this, "full")).
			utils::GLog::p(messages::Messages::get(messageClass(), "full"));
			partialCharge = 0.0f;
			charge_ = chargeCap;
		}
		Item::updateQuickslot();
	}
}

// Java (:243-247): the cap is computed from the level BEFORE super.upgrade()
// raises it.
Item& MasterThievesArmband::upgrade() {
	chargeCap = 5 + (level() + 1) / 2;
	return Item::upgrade();
}

// Java (:249-262).
spd::String MasterThievesArmband::desc() {
	spd::String result = Item::desc();

	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MasterThievesArmband::desc: Dungeon.hero is null (Java NPE'd at "
			"isEquipped(Dungeon.hero), MasterThievesArmband.java:253)");
	}

	if (isEquipped(Dungeon::hero.get())) {
		if (cursed) {
			result = result + "\n\n" +
			         messages::Messages::get(messageClass(), "desc_cursed");
		} else {
			result = result + "\n\n" +
			         messages::Messages::get(messageClass(), "desc_worn");
		}
	}
	return result;
}

// Java (:207-210).
spd::String MasterThievesArmband::prompt() {
	return messages::Messages::get(staticMessageClass(), "prompt");
}

// ---------------------------------------------------------------------------
// Thievery (:264-340).
// ---------------------------------------------------------------------------

// Java (:266-275).
bool MasterThievesArmband::Thievery::act() {
	if (armband_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"Thievery::act on a buff with no MasterThievesArmband owner");
	}
	if (armband_->cursed && Dungeon::gold > 0 &&
	    com::watabou::utils::Random::Int(5) == 0) {
		Dungeon::gold--;
		Item::updateQuickslot();
	}

	spend(TICK);
	return true;
}

// Java (:277-300).
void MasterThievesArmband::Thievery::gainCharge(float levelPortion) {
	if (armband_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"Thievery::gainCharge on a buff with no MasterThievesArmband "
			"owner");
	}

	if (armband_->cursed) return;
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Thievery::gainCharge: target is null (Java NPE'd at target.buff, "
			"MasterThievesArmband.java:278)");
	}
	if (target->buff(kMagicImmune) != nullptr) return;

	if (armband_->charge_ < armband_->chargeCap) {
		// 3 charges per hero lvl at +0, scaling to 4.5 per lvl at +10
		float chargeGain =
			(3.0f + 0.15f * armband_->level()) * levelPortion;
		chargeGain *= Artifact::rechargeSpeedMultiplier(*target);

		armband_->partialCharge += chargeGain;
		// Java's loop is strict here (`while (partialCharge > 1f)`), unlike
		// the other artifacts' >=.
		while (armband_->partialCharge > 1.0f) {
			armband_->partialCharge -= 1.0f;
			armband_->charge_++;
			Item::updateQuickslot();

			if (armband_->charge_ == armband_->chargeCap) {
				// Java: GLog.p(Messages.get(this, "full")).
				utils::GLog::p(
					messages::Messages::get(messageClass(), "full"));
				armband_->partialCharge = 0.0f;
			}
		}
	} else {
		armband_->partialCharge = 0.0f;
	}
}

// Java (:302-322).
bool MasterThievesArmband::Thievery::steal(items::Item& item) {
	if (armband_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"Thievery::steal on a buff with no MasterThievesArmband owner");
	}

	const int32_t chargesUsed = chargesToUse(item);
	const float chance = stealChance(item);
	if (com::watabou::utils::Random::Float() > chance) {
		return false;
	}

	armband_->charge_ -= chargesUsed;
	armband_->exp += 4 * chargesUsed;
	// Java: GLog.i(Messages.get(this, "stole_item", item.name())).
	utils::GLog::i(messages::Messages::get(messageClass(), "stole_item",
	                                     item.name()));

	actors::hero::talent::onArtifactUsed();
	while (armband_->exp >=
	           (10 + spd::Math::round(3.33f * armband_->level())) &&
	       armband_->level() < armband_->levelCap) {
		armband_->exp -=
			10 + spd::Math::round(3.33f * armband_->level());
		// Java: Catalog.countUse(MasterThievesArmband.class).
		const spd::Class* const cls =
			spd::findClass(armband_->javaClassName());
		if (cls != nullptr) {
			journal::Catalog::countUse(cls);
		}
		// Java: GLog.p(Messages.get(this, "level_up")).
		utils::GLog::p(
			messages::Messages::get(messageClass(), "level_up"));
		armband_->upgrade();
	}
	Item::updateQuickslot();
	return true;
}

// Java (:324-328).
float MasterThievesArmband::Thievery::stealChance(items::Item& item) {
	const int32_t chargesUsed = chargesToUse(item);
	const float val =
		static_cast<float>(chargesUsed) *
		(10 + static_cast<float>(armband_->level()) / 2.0f);
	return spd::Math::min(1.0f, val / static_cast<float>(item.value()));
}

// Java (:330-339).
int32_t MasterThievesArmband::Thievery::chargesToUse(items::Item& item) {
	if (armband_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"Thievery::chargesToUse on a buff with no MasterThievesArmband "
			"owner");
	}
	const int32_t value = item.value();
	float valUsing = 0.0f;
	int32_t chargesUsed = 0;
	while (valUsing < value && chargesUsed < armband_->charge_) {
		valUsing += 10 + static_cast<float>(armband_->level()) / 2.0f;
		chargesUsed++;
	}
	return chargesUsed;
}

const char* MasterThievesArmband::Thievery::javaClassName() const {
	return kThieveryName;
}

bool MasterThievesArmband::Thievery::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kThieveryName) == 0 ||
	       Artifact::ArtifactBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* MasterThievesArmband::Thievery::messageClass()
	const {
	static const messages::MessageClass kChain{
		kThieveryName, Artifact::ArtifactBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// StolenTracker (:214-218).
// ---------------------------------------------------------------------------

MasterThievesArmband::StolenTracker::StolenTracker() {
	revivePersists = true;
}

void MasterThievesArmband::StolenTracker::setItemStolen(bool stolen) {
	if (stolen) countUp(1);
}

bool MasterThievesArmband::StolenTracker::itemWasStolen() {
	return count() > 0;
}

const char* MasterThievesArmband::StolenTracker::javaClassName() const {
	return kStolenTrackerName;
}

bool MasterThievesArmband::StolenTracker::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kStolenTrackerName) == 0 ||
	       actors::buffs::CounterBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* MasterThievesArmband::StolenTracker::messageClass()
	const {
	static const messages::MessageClass kChain{
		kStolenTrackerName, actors::buffs::CounterBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* MasterThievesArmband::javaClassName() const {
	return kName;
}

const messages::MessageClass* MasterThievesArmband::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Artifact::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* MasterThievesArmband::messageClass() const {
	return staticMessageClass();
}

bool MasterThievesArmband::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Artifact::isInstanceOf(javaClassName);
}

// Every concrete Bundlable is registered (wave-29 policy): the artifact, the
// non-static member Thievery (registry-built instances have armband_ == null
// and refuse loudly) and the static nested StolenTracker.
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"MasterThievesArmband",
	MasterThievesArmband);
const bool kRegisteredThievery = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"MasterThievesArmband$Thievery",
	MasterThievesArmband::Thievery);
const bool kRegisteredStolenTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"MasterThievesArmband$StolenTracker",
	MasterThievesArmband::StolenTracker);

}  // namespace

}  // namespace artifacts
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
