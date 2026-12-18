// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. SpiritForm (SPN v4.0.3), implementation. SpiritForm.h owns the
// port's scope, its representation decisions and its TODOs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/SpiritForm.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Corruption.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Wraith.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClassArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/AlchemistsToolkit.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/Artifact.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/DriedRose.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/EtherealChains.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HornOfPlenty.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/MasterThievesArmband.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/SandalsOfNature.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/SkeletonKey.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/TalismanOfForesight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/TimekeepersHourglass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/UnstableSpellbook.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfMight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Blindweed.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Fadeleaf.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Firebloom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Icecap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Sorrowmoss.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Stormvine.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Swiftthistle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/AlchemyScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/CellSelector.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/QuickSlotButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndItemtypeSelect.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace spells {

namespace {

namespace wu = spd::game::com::watabou::utils;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.SpiritForm";
const char* const kBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"SpiritForm$SpiritFormBuff";
const char* const kEffectKey = "effect";
const char* const kRingOfMight =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfMight";
const char* const kRing =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring";
const char* const kArtifact =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.Artifact";
const char* const kCorruption =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Corruption";
const char* const kTimeBubble =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Swiftthistle$TimeBubble";
const char* const kWraith =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Wraith";
const char* const kAlchemistsToolkit =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"AlchemistsToolkit";
const char* const kDriedRose =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.DriedRose";
const char* const kEtherealChains =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.EtherealChains";
const char* const kHornOfPlenty =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.HornOfPlenty";
const char* const kMasterThievesArmband =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"MasterThievesArmband";
const char* const kSandalsOfNature =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"SandalsOfNature";
const char* const kTalismanOfForesight =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TalismanOfForesight";
const char* const kTimekeepersHourglass =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TimekeepersHourglass";
const char* const kUnstableSpellbook =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"UnstableSpellbook";
const char* const kSkeletonKey =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.SkeletonKey";

// Java: HeroIcon.SPIRIT_FORM (:76) and BuffIndicator.TRINITY_FORM (:121).
// Both UIs are ported, so the constants are named rather than copied.
SpiritForm& spiritFormInstance() {
	static SpiritForm instance;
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

bool boolAt(const spd::game::com::watabou::utils::BoolArray& a, int32_t i,
            const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)] != 0;
}

// The Ref for an artifact the caller holds by reference (Java's anonymous
// listeners capture the outer instance; the port's adapters below capture the
// same object as a Ref so it cannot die under the selector).
spd::Ref<items::artifacts::Artifact> artifactRef(
	items::artifacts::Artifact& artifact) {
	const spd::Ref<items::artifacts::Artifact> ref =
		std::static_pointer_cast<items::artifacts::Artifact>(
			artifact.weak_from_this().lock());
	if (ref == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"SpiritForm::applyActiveArtifactEffect: %s has no shared "
			"owner, so the selector cannot hold it",
			artifact.javaClassName());
	}
	return ref;
}

// Java: if (Dungeon.quickslot.contains(armor))
//           QuickSlotButton.useTargeting(Dungeon.quickslot.getSlot(armor));
// Repeated in the EtherealChains/Armband/Sandals branches.
void targetQuickslotArmor(items::armor::ClassArmor& armor) {
	if (armor.weak_from_this().expired()) {
		// A stack-allocated armor can never be in the quickslot (the
		// Item::storeInBundle rule).
		return;
	}
	const spd::Ref<items::Item> armorRef =
		std::static_pointer_cast<items::Item>(armor.weak_from_this().lock());
	if (Dungeon::quickslot.contains(armorRef)) {
		ui::QuickSlotButton::useTargeting(
			Dungeon::quickslot.getSlot(armorRef));
	}
}

// Java's anonymous CellSelector.Listener fields in applyActiveArtifactEffect
// (EtherealChains.caster, MasterThievesArmband.targeter,
// SandalsOfNature.cellSelector, TalismanOfForesight.scry,
// SkeletonKey.targeter). Each artifact's decision body is ported as the
// onSelect* method its header documents, so this adapter restores the
// selectCell call shape without the window.
class ArtifactSelector : public scenes::CellSelector::Listener {
public:
	enum class Kind {
		ETHEREAL_CHAINS,
		MASTER_THIEVES_ARMBAND,
		SANDALS_OF_NATURE,
		TALISMAN_OF_FORESIGHT,
		SKELETON_KEY,
	};

	ArtifactSelector(Kind kind,
	                 spd::Ref<items::artifacts::Artifact> artifact)
	    : kind_(kind), artifact_(std::move(artifact)) {}

	void onSelect(std::optional<int32_t> cell) override {
		switch (kind_) {
		case Kind::ETHEREAL_CHAINS:
			// Java's onSelect checks `target != null` first (EtherealChains
			// :125-126); castAt() takes the non-null cell.
			if (cell.has_value()) {
				static_cast<items::artifacts::EtherealChains&>(*artifact_)
					.castAt(*cell);
			}
			break;
		case Kind::MASTER_THIEVES_ARMBAND:
			static_cast<items::artifacts::MasterThievesArmband&>(*artifact_)
				.onSelectTarget(cell);
			break;
		case Kind::SANDALS_OF_NATURE:
			static_cast<items::artifacts::SandalsOfNature&>(*artifact_)
				.onSelectCell(cell);
			break;
		case Kind::TALISMAN_OF_FORESIGHT:
			static_cast<items::artifacts::TalismanOfForesight&>(*artifact_)
				.onSelectScry(cell);
			break;
		case Kind::SKELETON_KEY:
			static_cast<items::artifacts::SkeletonKey&>(*artifact_)
				.onSelectTarget(cell);
			break;
		}
	}

	std::string prompt() override {
		switch (kind_) {
		case Kind::ETHEREAL_CHAINS:
			return static_cast<items::artifacts::EtherealChains&>(
			           *artifact_)
				.prompt()
				.str();
		case Kind::MASTER_THIEVES_ARMBAND:
			return static_cast<items::artifacts::MasterThievesArmband&>(
			           *artifact_)
				.prompt()
				.str();
		case Kind::SANDALS_OF_NATURE:
			// SandalsOfNature's listener prompt (Java :369-371); the port
			// keeps the decision body, so the message is looked up here.
			return messages::Messages::get(
				items::artifacts::SandalsOfNature::staticMessageClass(),
				"prompt_target")
				.str();
		case Kind::TALISMAN_OF_FORESIGHT:
			return static_cast<items::artifacts::TalismanOfForesight&>(
			           *artifact_)
				.scryPrompt()
				.str();
		case Kind::SKELETON_KEY:
			return static_cast<items::artifacts::SkeletonKey&>(*artifact_)
				.prompt()
				.str();
		}
		return std::string();
	}

private:
	Kind kind_;
	spd::Ref<items::artifacts::Artifact> artifact_;
};

}  // namespace

SpiritForm& SpiritForm::INSTANCE = spiritFormInstance();

// ---------------------------------------------------------------------------
// SpiritForm$SpiritFormBuff (:109-192).
// ---------------------------------------------------------------------------

// Java's instance initializer (:111-113).
SpiritForm::SpiritFormBuff::SpiritFormBuff() {
	type = buffType::POSITIVE;
}

// Java (:119-122).
int32_t SpiritForm::SpiritFormBuff::icon() {
	return ui::BuffIndicator::TRINITY_FORM;
}

// Java (:124-127).
void SpiritForm::SpiritFormBuff::tintIcon(watabou::noosa::Image& icon) {
	icon.hardlight(0.0f, 1.0f, 0.0f);
}

// Java (:129-132).
float SpiritForm::SpiritFormBuff::iconFadePercent() {
	return spd::Math::max(0.0f,
	                      (DURATION - visualcooldown()) / DURATION);
}

// Java (:134-140).
void SpiritForm::SpiritFormBuff::setEffect(spd::Ref<items::Item> newEffect) {
	effect = newEffect;
	if (effect != nullptr && effect->isInstanceOf(kRingOfMight)) {
		std::static_pointer_cast<items::rings::Ring>(effect)->level(
			ringLevel());
		requireHero("SpiritForm$SpiritFormBuff::setEffect")
			.updateHT(false);
	}
}

// Java (:142-148).
void SpiritForm::SpiritFormBuff::detach() {
	buffs::FlavourBuff::detach();
	if (effect != nullptr && effect->isInstanceOf(kRingOfMight)) {
		requireHero("SpiritForm$SpiritFormBuff::detach").updateHT(false);
	}
}

// Java (:150-156).
items::rings::Ring* SpiritForm::SpiritFormBuff::ring() {
	if (effect != nullptr && effect->isInstanceOf(kRing)) {
		const spd::Ref<items::rings::Ring> r =
			std::static_pointer_cast<items::rings::Ring>(effect);
		r->level(ringLevel());
		return r.get();
	}
	return nullptr;
}

// Java (:158-166).
items::artifacts::Artifact* SpiritForm::SpiritFormBuff::artifact() {
	if (effect != nullptr && effect->isInstanceOf(kArtifact)) {
		const spd::Ref<items::artifacts::Artifact> a =
			std::static_pointer_cast<items::artifacts::Artifact>(effect);
		if (a->visiblyUpgraded() < artifactLevel()) {
			// Java (:160-162): transferUpgrade(artifactLevel() -
			// visiblyUpgraded()).
			a->transferUpgrade(artifactLevel() - a->visiblyUpgraded());
		}
		return a.get();
	}
	return nullptr;
}

// Java (:168-176).
spd::String SpiritForm::SpiritFormBuff::desc() {
	items::rings::Ring* const r = ring();
	if (r != nullptr) {
		return messages::Messages::get(
			messageClass(), "desc",
			messages::Messages::titleCase(r->name()), dispTurns());
	}
	items::artifacts::Artifact* const a = artifact();
	if (a != nullptr) {
		return messages::Messages::get(
			messageClass(), "desc",
			messages::Messages::titleCase(a->name()), dispTurns());
	}
	return buffs::FlavourBuff::desc();
}

// Java (:178-190).
void SpiritForm::SpiritFormBuff::storeInBundle(spd::Bundle& bundle) const {
	buffs::FlavourBuff::storeInBundle(bundle);
	bundle.putBundlable(kEffectKey, effect.get());
}

void SpiritForm::SpiritFormBuff::restoreFromBundle(spd::Bundle& bundle) {
	buffs::FlavourBuff::restoreFromBundle(bundle);
	spd::Bundlable* const raw = bundle.get(kEffectKey);
	// Java: effect = bundle.get(EFFECT); -- a blind cast to the field type.
	effect = raw != nullptr ? spd::Ref<items::Item>(
	                              static_cast<items::Item*>(raw))
	                        : nullptr;
}

const char* SpiritForm::SpiritFormBuff::javaClassName() const {
	return kBuffName;
}

bool SpiritForm::SpiritFormBuff::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kBuffName) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* SpiritForm::SpiritFormBuff::messageClass()
	const {
	static const messages::MessageClass kChain{
		kBuffName, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// The spell (:70-258).
// ---------------------------------------------------------------------------

// Java (:74-77).
int32_t SpiritForm::icon() {
	return ui::HeroIcon::SPIRIT_FORM;
}

// Java (:79-82).
spd::String SpiritForm::desc() {
	Hero& hero = requireHero("SpiritForm::desc");
	return messages::Messages::get(messageClass(), "desc", ringLevel(),
	                               artifactLevel()) +
	       "\n\n" +
	       messages::Messages::get(
		       messageClass(), "charge_cost",
		       static_cast<int32_t>(chargeUse(hero)));
}

// Java (:84-87).
float SpiritForm::chargeUse(Hero& hero) {
	(void)hero;
	return 4.0f;
}

// Java (:89-92).
bool SpiritForm::canCast(Hero& hero) {
	return ClericSpell::canCast(hero) && hero.hasTalent(Talent::SPIRIT_FORM);
}

// Java (:94-99).
void SpiritForm::onCast(items::artifacts::HolyTome& tome, Hero& hero) {
	(void)hero;
	// Java: GameScene.show(new Trinity.WndItemtypeSelect(tome, this));
	scenes::GameScene::show(
		spd::makeRef<windows::WndItemtypeSelect>(tome, *this));
}

// Java (:101-103).
int32_t SpiritForm::ringLevel() {
	return requireHero("SpiritForm::ringLevel")
		.pointsInTalent(Talent::SPIRIT_FORM);
}

// Java (:105-107).
int32_t SpiritForm::artifactLevel() {
	return 2 + 2 * requireHero("SpiritForm::artifactLevel")
	                .pointsInTalent(Talent::SPIRIT_FORM);
}

// Java (:194-256).
void SpiritForm::applyActiveArtifactEffect(items::armor::ClassArmor& armor,
                                           items::artifacts::Artifact& effect) {
	Hero& hero = requireHero("SpiritForm::applyActiveArtifactEffect");

	if (effect.isInstanceOf(kAlchemistsToolkit)) {
		talent::onArtifactUsed();
		// Java: AlchemyScene.assignToolkit((AlchemistsToolkit) effect);
		//       Game.switchScene(AlchemyScene.class);
		scenes::AlchemyScene::assignToolkit(
			std::static_pointer_cast<items::artifacts::AlchemistsToolkit>(
				artifactRef(effect)));
		watabou::noosa::Game::switchScene(
			&scenes::AlchemyScene::createScene);
		// GameScene.selectCell + QuickSlotButton: Java has no quickslot
		// targeting in this branch.
	} else if (effect.isInstanceOf(kDriedRose)) {
		spd::ArrayList<int32_t> spawnPoints;
		const std::vector<int32_t>& neighbours =
			wu::PathFinder::NEIGHBOURS8;
		for (size_t i = 0; i < neighbours.size(); i++) {
			const int32_t p = hero.pos + neighbours[i];
			if (Actor::findChar(p) == nullptr &&
			    !boolAt(requireLevel("SpiritForm::applyActiveArtifactEffect")
			                .solid,
			            p, "SpiritForm::applyActiveArtifactEffect")) {
				spawnPoints.add(p);
			}
		}
		if (!spawnPoints.isEmpty()) {
			// Java: Random.element(spawnPoints) -- one Random.Int(size) draw.
			const int32_t cell =
				spawnPoints.get(wu::Random::Int(spawnPoints.size()));
			const spd::Ref<mobs::Wraith> w = mobs::Wraith::spawnAt(cell, kWraith);
			w->HP = w->HT = 20 + 8 * artifactLevel();
			buffs::Buff::affect<buffs::Corruption>(w, kCorruption);
		}
		talent::onArtifactUsed();
		hero.spendAndNext(1.0f);
	} else if (effect.isInstanceOf(kEtherealChains)) {
		// Java: GameScene.selectCell(((EtherealChains) effect).caster);
		scenes::GameScene::selectCell(spd::makeRef<ArtifactSelector>(
			ArtifactSelector::Kind::ETHEREAL_CHAINS, artifactRef(effect)));
		targetQuickslotArmor(armor);
	} else if (effect.isInstanceOf(kHornOfPlenty)) {
		static_cast<items::artifacts::HornOfPlenty&>(effect)
			.doEatEffect(&hero, 1);
	} else if (effect.isInstanceOf(kMasterThievesArmband)) {
		// Java: GameScene.selectCell(
		//     ((MasterThievesArmband) effect).targeter);
		scenes::GameScene::selectCell(spd::makeRef<ArtifactSelector>(
			ArtifactSelector::Kind::MASTER_THIEVES_ARMBAND,
			artifactRef(effect)));
		targetQuickslotArmor(armor);
	} else if (effect.isInstanceOf(kSandalsOfNature)) {
		items::artifacts::SandalsOfNature& sandals =
			static_cast<items::artifacts::SandalsOfNature&>(effect);
		// Java: curSeedEffect = Random.oneOf(Blindweed.Seed.class,
		//     Fadeleaf.Seed.class, Firebloom.Seed.class, Icecap.Seed.class,
		//     Sorrowmoss.Seed.class, Stormvine.Seed.class); -- one draw.
		const spd::Class* seedOptions[] = {
			spd::findClass(
				"com.shatteredpixel.shatteredpixeldungeon.plants."
				"Blindweed$Seed"),
			spd::findClass(
				"com.shatteredpixel.shatteredpixeldungeon.plants."
				"Fadeleaf$Seed"),
			spd::findClass(
				"com.shatteredpixel.shatteredpixeldungeon.plants."
				"Firebloom$Seed"),
			spd::findClass(
				"com.shatteredpixel.shatteredpixeldungeon.plants."
				"Icecap$Seed"),
			spd::findClass(
				"com.shatteredpixel.shatteredpixeldungeon.plants."
				"Sorrowmoss$Seed"),
			spd::findClass(
				"com.shatteredpixel.shatteredpixeldungeon.plants."
				"Stormvine$Seed"),
		};
		sandals.curSeedEffect = wu::Random::oneOf(seedOptions, 6);
		// Java: GameScene.selectCell(((SandalsOfNature) effect)
		//     .cellSelector);
		scenes::GameScene::selectCell(spd::makeRef<ArtifactSelector>(
			ArtifactSelector::Kind::SANDALS_OF_NATURE, artifactRef(effect)));
		targetQuickslotArmor(armor);
	} else if (effect.isInstanceOf(kTalismanOfForesight)) {
		// Java: GameScene.selectCell(((TalismanOfForesight) effect).scry);
		scenes::GameScene::selectCell(spd::makeRef<ArtifactSelector>(
			ArtifactSelector::Kind::TALISMAN_OF_FORESIGHT,
			artifactRef(effect)));
	} else if (effect.isInstanceOf(kTimekeepersHourglass)) {
		buffs::Buff::affect<plants::Swiftthistle::TimeBubble>(
			charRef(hero, "SpiritForm::applyActiveArtifactEffect"),
			kTimeBubble)
			->reset(artifactLevel());
		hero.spendAndNext(1.0f);
	} else if (effect.isInstanceOf(kUnstableSpellbook)) {
		static_cast<items::artifacts::UnstableSpellbook&>(effect)
			.doReadEffect(&hero);
	} else if (effect.isInstanceOf(kSkeletonKey)) {
		// Java: GameScene.selectCell(((SkeletonKey) effect).targeter);
		scenes::GameScene::selectCell(spd::makeRef<ArtifactSelector>(
			ArtifactSelector::Kind::SKELETON_KEY, artifactRef(effect)));
	}
}

const messages::MessageClass* SpiritForm::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                           ClericSpell::messageClass()};
	return &kChain;
}

namespace {

const bool kRegisteredSpiritFormBuff = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"SpiritForm$SpiritFormBuff",
	SpiritForm::SpiritFormBuff);

}  // namespace

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
