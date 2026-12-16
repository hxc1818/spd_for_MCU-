// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.artifacts.
// HolyTome (SPN v4.0.3), implementation. HolyTome.h owns the port's scope,
// its guarded hooks and its deliberate omissions.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"

#include <algorithm>
#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LockedFloor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/Judgement.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/LayOnHands.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/LifeLinkSpell.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/MindForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/MnemonicPrayer.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/Radiance.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/RecallInscription.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/ShieldOfLight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/Smite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/SpiritForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/Stasis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/Sunray.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/WallOfLight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/Bag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace artifacts {

using items::unportedMethod;

// Static-archive linkage: the wave 34B cleric spells are only listed as TODO
// comments in ClericSpell::getSpellList()/getAllSpells() so far, and nothing
// else names their C++ types, so a static library would drop their translation
// units and SPD_REGISTER_CLASS initialisers -- the nested buff/tracker classes
// would then be missing from the save registry. These never-invoked thunks
// supply the missing references; the volatile reads in setQuickSpell() stop
// the optimiser discarding them (Level.cpp kLinkPiranha pattern). HolyTome is
// the linked cleric-spell hub, so it is the anchor host.
spd::Ref<actors::hero::spells::Judgement> (*volatile const kLinkJudgement)() =
	[]() { return spd::makeRef<actors::hero::spells::Judgement>(); };
spd::Ref<actors::hero::spells::LayOnHands> (*volatile const kLinkLayOnHands)() =
	[]() { return spd::makeRef<actors::hero::spells::LayOnHands>(); };
spd::Ref<actors::hero::spells::LifeLinkSpell> (*volatile const kLinkLifeLinkSpell)() =
	[]() { return spd::makeRef<actors::hero::spells::LifeLinkSpell>(); };
spd::Ref<actors::hero::spells::MindForm> (*volatile const kLinkMindForm)() =
	[]() { return spd::makeRef<actors::hero::spells::MindForm>(); };
spd::Ref<actors::hero::spells::MnemonicPrayer> (*volatile const kLinkMnemonicPrayer)() =
	[]() { return spd::makeRef<actors::hero::spells::MnemonicPrayer>(); };
spd::Ref<actors::hero::spells::Radiance> (*volatile const kLinkRadiance)() =
	[]() { return spd::makeRef<actors::hero::spells::Radiance>(); };
spd::Ref<actors::hero::spells::RecallInscription> (*volatile const kLinkRecallInscription)() =
	[]() { return spd::makeRef<actors::hero::spells::RecallInscription>(); };
spd::Ref<actors::hero::spells::ShieldOfLight> (*volatile const kLinkShieldOfLight)() =
	[]() { return spd::makeRef<actors::hero::spells::ShieldOfLight>(); };
spd::Ref<actors::hero::spells::Smite> (*volatile const kLinkSmite)() =
	[]() { return spd::makeRef<actors::hero::spells::Smite>(); };
spd::Ref<actors::hero::spells::SpiritForm> (*volatile const kLinkSpiritForm)() =
	[]() { return spd::makeRef<actors::hero::spells::SpiritForm>(); };
spd::Ref<actors::hero::spells::Stasis> (*volatile const kLinkStasis)() =
	[]() { return spd::makeRef<actors::hero::spells::Stasis>(); };
spd::Ref<actors::hero::spells::Sunray> (*volatile const kLinkSunray)() =
	[]() { return spd::makeRef<actors::hero::spells::Sunray>(); };
spd::Ref<actors::hero::spells::WallOfLight> (*volatile const kLinkWallOfLight)() =
	[]() { return spd::makeRef<actors::hero::spells::WallOfLight>(); };

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.HolyTome";
const char* const kTomeRechargeName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"HolyTome$TomeRecharge";

// Buffs the ported bodies name. MagicImmune is unported, so only its name can
// be queried; LockedFloor is ported.
const char* const kMagicImmune =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";
const char* const kLockedFloor =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LockedFloor";

// Java (:245): private static final String QUICK_CLS = "quick_cls";
const char* const QUICK_CLS = "quick_cls";

// Java (:331-336): the non-highlighted indicator colour.
constexpr int32_t INDICATOR_COLOR = 0x002157;

// Regeneration.regenOn() (Regeneration.java:115-121), reproduced exactly:
// Regeneration itself is unported, but its whole static body is one
// LockedFloor consult, and LockedFloor IS ported. Nothing else of Regeneration
// is invented (the CloakOfShadows rule).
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

// Java (:50-64).
HolyTome::HolyTome() {
	// image = ItemSpriteSheet.ARTIFACT_TOME -- an asset id, omitted like every
	// other image in the headless port.
	exp = 0;
	levelCap = 10;

	charge_ = std::min(level() + 3, 10);
	partialCharge = 0.0f;
	chargeCap = std::min(level() + 3, 10);

	defaultAction_ = spd::String(AC_CAST);

	unique = true;
	bones = false;
}

// ---------------------------------------------------------------------------
// Actions (:68-109).
// ---------------------------------------------------------------------------

// Java (:68-77).
spd::ArrayList<spd::String> HolyTome::actions(actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = EquipableItem::actions(hero);

	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"HolyTome::actions: hero is null (Java NPE'd at hero.hasTalent, "
			"HolyTome.java:71)");
	}

	// MagicImmune is unported; the check is exact and can only be null today.
	const bool magicImmune = hero->buff(kMagicImmune) != nullptr;

	if ((isEquipped(hero) ||
	     hero->hasTalent(actors::hero::Talent::LIGHT_READING)) &&
	    !cursed && !magicImmune) {
		actions.add(spd::String(AC_CAST));
	}
	return actions;
}

// Java (:79-97). super.execute is EquipableItem's (Artifact and KindofMisc do
// not override it).
void HolyTome::execute(actors::hero::Hero* hero, const spd::String& action) {
	EquipableItem::execute(hero, action);

	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"HolyTome::execute: hero is null (Java NPE'd at hero.buff, "
			"HolyTome.java:84)");
	}

	// Java (:84): MagicImmune suppresses the whole action. The buff is
	// unported, so the name check can only be null in this build.
	if (hero->buff(kMagicImmune) != nullptr) return;

	if (!action.equals(AC_CAST)) return;

	if (!isEquipped(hero) &&
	    !hero->hasTalent(actors::hero::Talent::LIGHT_READING)) {
		// GLog.i(Messages.get(Artifact.class, "need_to_equip")) -- the message
		// log is unported; no game state changes.
	} else if (cursed) {
		// GLog.i(Messages.get(this, "cursed")) -- unported log.
	} else {
		// Java: GameScene.show(new WndClericSpells(this, hero, false));
		// WndClericSpells is UI-only and unported. Headless there is no
		// scene to show it on, so nothing happens; a real scene refuses.
		if (scenes::GameScene::scene != nullptr) {
			unportedMethod("HolyTome::execute(AC_CAST)", "WndClericSpells");
		}
	}
}

// Java (:102-109).
int32_t HolyTome::targetingPos(actors::hero::Hero* user, int32_t dst) {
	if (targetingSpell == nullptr) {
		// Java falls through to super.targetingPos, which is Item's
		// Ballistica loud stub in this build.
		return Item::targetingPos(user, dst);
	}
	// Java: new Ballistica(user.pos, dst, targetingSpell.targetingFlags())
	// .collisionPos -- both Ballistica's trajectory and ClericSpell are
	// unported.
	unportedMethod("HolyTome::targetingPos(targetingSpell)",
	               "ClericSpell and Ballistica");
}

// ---------------------------------------------------------------------------
// Equip/collect/detach (:111-143).
// ---------------------------------------------------------------------------

// Java (:111-121). super.doUnequip is Artifact's, which reaches
// EquipableItem's loud stub, so the success branch cannot run yet.
bool HolyTome::doUnequip(actors::hero::Hero* hero, bool collect, bool single) {
	if (Artifact::doUnequip(hero, collect, single)) {
		bool lightReading = false;
		if (collect) {
			if (hero == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"HolyTome::doUnequip: hero is null (Java NPE'd at "
					"hero.hasTalent, HolyTome.java:114)");
			}
			lightReading =
				hero->hasTalent(actors::hero::Talent::LIGHT_READING);
		}
		if (collect && lightReading) {
			activate(hero);
		}
		return true;
	}
	return false;
}

// Java (:123-135). super.collect is Item's loud stub, so the body below
// cannot run yet; it is kept verbatim for when Bag/Item::collect lands.
bool HolyTome::collect(bags::Bag* container) {
	if (Item::collect(container)) {
		if (container == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"HolyTome::collect: container is null (Java NPE'd at "
				"container.owner, HolyTome.java:126)");
		}
		if (container->owner != nullptr) {
			actors::hero::Hero* const hero = container->owner->asHero();
			if (hero != nullptr && passiveBuff_ == nullptr &&
			    hero->hasTalent(actors::hero::Talent::LIGHT_READING)) {
				activate(hero);
			}
		}
		return true;
	}
	return false;
}

// Java (:137-143). Note the Java override does NOT call super.onDetach().
void HolyTome::onDetach() {
	if (passiveBuff_ != nullptr) {
		const spd::Ref<ArtifactBuff> buff = passiveBuff_;
		buff->detach();
		passiveBuff_ = nullptr;
	}
}

// ---------------------------------------------------------------------------
// Spells and charge (:145-243).
// ---------------------------------------------------------------------------

// Java (:145-150). Java evaluates left to right with short-circuit, so the
// access and MagicImmune checks are ported exactly; only the last two
// operands need the unported ClericSpell.
bool HolyTome::canCast(actors::hero::Hero* hero,
                       actors::hero::spells::ClericSpell* spell) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"HolyTome::canCast: hero is null (Java NPE'd at isEquipped, "
			"HolyTome.java:146)");
	}

	bool hasAccess = isEquipped(hero);
	if (!hasAccess) {
		if (Dungeon::hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"HolyTome::canCast: Dungeon.hero is null (Java NPE'd at "
				"Dungeon.hero.hasTalent, HolyTome.java:146)");
		}
		hasAccess =
			Dungeon::hero->hasTalent(actors::hero::Talent::LIGHT_READING) &&
			hero->belongings.contains(this);
	}
	if (!hasAccess) return false;

	if (hero->buff(kMagicImmune) != nullptr) return false;

	if (spell == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"HolyTome::canCast: spell is null (Java NPE'd at "
			"spell.chargeUse, HolyTome.java:148)");
	}
	unportedMethod("HolyTome::canCast(spell)",
	               "ClericSpell (chargeUse/canCast)");
}

// Java (:152-181).
void HolyTome::spendCharge(float chargesSpent) {
	partialCharge -= chargesSpent;
	while (partialCharge < 0.0f) {
		charge_--;
		partialCharge += 1.0f;
	}

	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"HolyTome::spendCharge: Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero.lvl, HolyTome.java:160)");
	}

	// target hero level is 1 + 2*tome level
	int32_t lvlDiffFromTarget = Dungeon::hero->lvl - (1 + level() * 2);
	// plus an extra one for each level after 6
	if (level() >= 7) {
		lvlDiffFromTarget -= level() - 6;
	}

	// Java Math.round(double) returns long and the compound assignment
	// narrows it back to int. The float product is formed first, exactly
	// like Java's `chargesSpent * 10f`.
	const float base = chargesSpent * 10.0f;
	if (lvlDiffFromTarget >= 0) {
		exp += static_cast<int32_t>(spd::Math::round(
			static_cast<double>(base) *
			spd::Math::pow(static_cast<double>(1.1f),
			               static_cast<double>(lvlDiffFromTarget))));
	} else {
		exp += static_cast<int32_t>(spd::Math::round(
			static_cast<double>(base) *
			spd::Math::pow(static_cast<double>(0.75f),
			               static_cast<double>(-lvlDiffFromTarget))));
	}

	if (exp >= (level() + 1) * 50 && level() < levelCap) {
		upgrade();
		// Catalog.countUse(HolyTome.class) -- Catalog only records
		// statistics, unported.
		exp -= level() * 50;
		// GLog.p(Messages.get(this, "levelup")) -- unported log.
	}

	Item::updateQuickslot();
}

// Java (:183-197).
void HolyTome::directCharge(float amount) {
	if (charge_ < chargeCap) {
		partialCharge += amount;
		while (partialCharge >= 1.0f) {
			charge_++;
			partialCharge -= 1.0f;
		}
		if (charge_ >= chargeCap) {
			partialCharge = 0.0f;
			charge_ = chargeCap;
		}
		Item::updateQuickslot();
	}
	Item::updateQuickslot();
}

// Java (:199-203): super.upgrade() is Item's (Artifact does not override it).
Item& HolyTome::upgrade() {
	chargeCap = std::min(chargeCap + 1, 10);
	return Item::upgrade();
}

// Java (:205-208). The Java inner class captures the outer instance; the port
// sets it explicitly.
spd::Ref<Artifact::ArtifactBuff> HolyTome::passiveBuff() {
	const spd::Ref<TomeRecharge> buff = spd::makeRef<TomeRecharge>();
	buff->tome_ = this;
	return buff;
}

// Java (:210-227).
void HolyTome::charge(actors::hero::Hero* target, float amount) {
	if (cursed) return;
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"HolyTome::charge: target is null (Java NPE'd at target.buff, "
			"HolyTome.java:212)");
	}
	if (target->buff(kMagicImmune) != nullptr) return;

	if (charge_ < chargeCap) {
		if (!isEquipped(target)) {
			amount *= 0.75f *
			          target->pointsInTalent(
			              actors::hero::Talent::LIGHT_READING) /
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
		Item::updateQuickslot();
	}
}

// Java (:231-243). The pointer identity is real; the ActionIndicator refresh
// is UI-only and unported.
void HolyTome::setQuickSpell(actors::hero::spells::ClericSpell* spell) {
	// Keep the hand-registered spell TUs linked (see the thunks above).
	(void)kLinkJudgement;
	(void)kLinkLayOnHands;
	(void)kLinkLifeLinkSpell;
	(void)kLinkMindForm;
	(void)kLinkMnemonicPrayer;
	(void)kLinkRadiance;
	(void)kLinkRecallInscription;
	(void)kLinkShieldOfLight;
	(void)kLinkSmite;
	(void)kLinkSpiritForm;
	(void)kLinkStasis;
	(void)kLinkSunray;
	(void)kLinkWallOfLight;

	if (quickSpell == spell) {
		quickSpell = nullptr;  // re-assigning the same spell clears it
		if (passiveBuff_ != nullptr) {
			// ActionIndicator.clearAction((ActionIndicator.Action)
			// passiveBuff) -- UI-only, unported.
		}
	} else {
		quickSpell = spell;
		if (passiveBuff_ != nullptr) {
			// ActionIndicator.setAction((ActionIndicator.Action)
			// passiveBuff) -- UI-only, unported.
		}
	}
}

// ---------------------------------------------------------------------------
// Save (:245-266).
// ---------------------------------------------------------------------------

// Java (:247-253).
void HolyTome::storeInBundle(spd::Bundle& bundle) const {
	Artifact::storeInBundle(bundle);
	if (quickSpell != nullptr) {
		// Java: bundle.put(QUICK_CLS, quickSpell.getClass()); -- getClass() is
		// RTTI, forbidden here, and ClericSpell's registry-name seam is
		// unported. quickSpell can only be null in this build (setQuickSpell
		// has no ClericSpell to receive), so this guard is honest but unreached.
		unportedMethod("HolyTome::storeInBundle(quickSpell)", "ClericSpell");
	}
}

// Java (:255-266). Java resolves the saved class against
// ClericSpell.getAllSpells(); that class is unported. The quick spell is a UI
// convenience only, so a saved value is ignored with one warning instead of
// making the whole tome unloadable (Item's quickslotpos rule).
void HolyTome::restoreFromBundle(spd::Bundle& bundle) {
	Artifact::restoreFromBundle(bundle);
	if (bundle.contains(QUICK_CLS)) {
		static bool warned = false;
		if (!warned) {
			warned = true;
			spd::javaLog(
				"HolyTome::restoreFromBundle: ignoring \"quick_cls\" -- "
				"ClericSpell is not ported; the tome loads without its "
				"quick spell");
		}
	}
}

// ---------------------------------------------------------------------------
// TomeRecharge (:268-371).
// ---------------------------------------------------------------------------

// Java (:271-278): the super attach, then the ActionIndicator icon refresh
// (UI-only, unported).
bool HolyTome::TomeRecharge::attachTo(actors::Char& target) {
	if (Artifact::ArtifactBuff::attachTo(target)) {
		// Java: if (quickSpell != null) ActionIndicator.setAction(this);
		return true;
	}
	return false;
}

// Java (:280-284).
void HolyTome::TomeRecharge::detach() {
	actors::buffs::Buff::detach();
	// ActionIndicator.clearAction(this) -- UI-only, unported.
}

// Java (:286-318): the recharge curve, cap clamp and TICK.
bool HolyTome::TomeRecharge::act() {
	if (tome_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"TomeRecharge::act on a buff with no HolyTome owner");
	}
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"TomeRecharge::act: target is null (Java NPE'd at target.buff, "
			"HolyTome.java:288)");
	}

	if (tome_->charge_ < tome_->chargeCap && !tome_->cursed &&
	    target->buff(kMagicImmune) == nullptr) {
		if (regenerationOn()) {
			float missing =
				static_cast<float>(tome_->chargeCap - tome_->charge_);
			if (tome_->level() > 7) {
				missing += 5.0f * (tome_->level() - 7) / 3.0f;
			}
			float turnsToCharge = (45.0f - missing);
			turnsToCharge /= Artifact::rechargeSpeedMultiplier(*target);
			float chargeToGain = (1.0f / turnsToCharge);
			if (!tome_->isEquipped(Dungeon::hero.get())) {
				if (Dungeon::hero == nullptr) {
					spd::throwJavaException(
						"NullPointerException",
						"TomeRecharge::act: Dungeon.hero is null (Java "
						"NPE'd at Dungeon.hero.pointsInTalent, "
						"HolyTome.java:296)");
				}
				chargeToGain *=
					0.75f *
					Dungeon::hero->pointsInTalent(
						actors::hero::Talent::LIGHT_READING) /
					3.0f;
			}
			tome_->partialCharge += chargeToGain;
		}

		while (tome_->partialCharge >= 1.0f) {
			tome_->charge_++;
			tome_->partialCharge -= 1.0f;
			if (tome_->charge_ == tome_->chargeCap) {
				tome_->partialCharge = 0.0f;
			}
		}
	} else {
		tome_->partialCharge = 0.0f;
	}

	Item::updateQuickslot();

	spend(TICK);

	return true;
}

// Java (:320-323).
spd::String HolyTome::TomeRecharge::actionName() {
	if (tome_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"TomeRecharge::actionName on a buff with no HolyTome owner");
	}
	if (tome_->quickSpell == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"TomeRecharge::actionName: quickSpell is null (Java NPE'd at "
			"quickSpell.name(), HolyTome.java:322)");
	}
	unportedMethod("HolyTome$TomeRecharge::actionName", "ClericSpell");
}

// Java (:325-328).
int32_t HolyTome::TomeRecharge::actionIcon() {
	if (tome_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"TomeRecharge::actionIcon on a buff with no HolyTome owner");
	}
	if (tome_->quickSpell == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"TomeRecharge::actionIcon: quickSpell is null (Java NPE'd at "
			"quickSpell.icon(), HolyTome.java:327)");
	}
	unportedMethod("HolyTome$TomeRecharge::actionIcon",
	               "ClericSpell and HeroIcon");
}

// Java (:330-337).
int32_t HolyTome::TomeRecharge::indicatorColor() {
	if (tome_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"TomeRecharge::indicatorColor on a buff with no HolyTome owner");
	}
	if (tome_->quickSpell == nullptr) {
		// Java: quickSpell == GuidingLight.INSTANCE is false for null, so
		// the else branch is exact.
		return INDICATOR_COLOR;
	}
	unportedMethod("HolyTome$TomeRecharge::indicatorColor",
	               "ClericSpell and GuidingLight");
}

// Java (:339-370).
void HolyTome::TomeRecharge::doAction() {
	if (tome_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"TomeRecharge::doAction on a buff with no HolyTome owner");
	}

	if (tome_->cursed) {
		// GLog.w(Messages.get(HolyTome.this, "cursed")) -- unported log.
		return;
	}

	if (!tome_->canCast(Dungeon::hero.get(), tome_->quickSpell)) {
		// GLog.w(Messages.get(HolyTome.this, "no_spell")) -- unported log.
		return;
	}

	// Java: QuickSlotButton.targetingSlot / Dungeon.quickslot.getItem /
	// QuickSlotButton.autoAim / GameScene.handleCell / quickSpell.onCast /
	// QuickSlotButton.useTargeting -- QuickSlotButton and GameScene's cell
	// handling are unported, and the spell calls need ClericSpell.
	unportedMethod("HolyTome$TomeRecharge::doAction",
	               "QuickSlotButton, ClericSpell and GameScene");
}

const char* HolyTome::TomeRecharge::javaClassName() const {
	return kTomeRechargeName;
}

bool HolyTome::TomeRecharge::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kTomeRechargeName) == 0 ||
	       Artifact::ArtifactBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* HolyTome::TomeRecharge::messageClass() const {
	static const messages::MessageClass kChain{
		kTomeRechargeName, Artifact::ArtifactBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* HolyTome::javaClassName() const {
	return kName;
}

const messages::MessageClass* HolyTome::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Artifact::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* HolyTome::messageClass() const {
	return staticMessageClass();
}

bool HolyTome::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Artifact::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py). TomeRecharge is a
// non-static member class in Java, so Java's registry skips it too; its
// identity is answered by the seams above.
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.HolyTome",
	HolyTome);

}  // namespace

}  // namespace artifacts
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
