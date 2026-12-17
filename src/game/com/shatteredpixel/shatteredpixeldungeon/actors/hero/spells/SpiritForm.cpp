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
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Swiftthistle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndItemtypeSelect.h"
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

// Java: HeroIcon.SPIRIT_FORM (:76). HeroIcon is UI-only.
constexpr int32_t HERO_ICON_SPIRIT_FORM = 63;
// Java: BuffIndicator.TRINITY_FORM (:121). The UI layer is unported; the id is
// Java's verbatim.
constexpr int32_t BUFF_INDICATOR_TRINITY_FORM = 82;

SpiritForm& spiritFormInstance() {
	static SpiritForm instance;
	return instance;
}

[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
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
	return BUFF_INDICATOR_TRINITY_FORM;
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
			// TODO(Wave 40 lane C): Artifact::transferUpgrade() lives in
			// items/artifacts/Artifact.h, which lane B owns in this wave;
			// call a->transferUpgrade(artifactLevel() - a->visiblyUpgraded())
			// here once it lands.
			unportedMethod("SpiritForm$SpiritFormBuff::artifact",
			               "Artifact::transferUpgrade()");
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
	return HERO_ICON_SPIRIT_FORM;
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
	(void)armor;
	Hero& hero = requireHero("SpiritForm::applyActiveArtifactEffect");

	if (effect.isInstanceOf(kAlchemistsToolkit)) {
		talent::onArtifactUsed();
		// AlchemyScene.assignToolkit(...) + Game.switchScene(...) -- scene.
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
		// GameScene.selectCell(caster) + QuickSlotButton.useTargeting -- UI.
	} else if (effect.isInstanceOf(kHornOfPlenty)) {
		static_cast<items::artifacts::HornOfPlenty&>(effect)
			.doEatEffect(&hero, 1);
	} else if (effect.isInstanceOf(kMasterThievesArmband)) {
		// GameScene.selectCell(targeter) + QuickSlotButton.useTargeting -- UI.
	} else if (effect.isInstanceOf(kSandalsOfNature)) {
		// The seed roll + GameScene.selectCell(cellSelector) + quickslot are
		// UI/scene work; SandalsOfNature's selector is unported.
	} else if (effect.isInstanceOf(kTalismanOfForesight)) {
		// GameScene.selectCell(scry) -- UI.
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
		// GameScene.selectCell(targeter) -- UI.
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
