// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. MnemonicPrayer (SPN v4.0.3), implementation. MnemonicPrayer.h owns
// the port's scope and its TODOs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/MnemonicPrayer.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/AdrenalineSurge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ArcaneArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ArtifactRecharge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barkskin.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Bleeding.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Corrosion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Dread.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FireImbue.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/GreaterHaste.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Healing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Ooze.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Poison.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ShieldBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ToxicImbue.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/WellFed.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/GuidingLight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Viscosity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/elixirs/ElixirOfAquaticRejuvenation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfChallenge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Kinetic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Sungrass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"MnemonicPrayer";
const char* const kFlavourBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.FlavourBuff";
const char* const kAdrenalineSurge =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AdrenalineSurge";
const char* const kArcaneArmor =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ArcaneArmor";
const char* const kArtifactRecharge =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ArtifactRecharge";
const char* const kBarkskin =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Barkskin";
const char* const kFireImbue =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.FireImbue";
const char* const kGreaterHaste =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.GreaterHaste";
const char* const kHealing =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Healing";
const char* const kToxicImbue =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ToxicImbue";
const char* const kWellFed =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.WellFed";
const char* const kShieldBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ShieldBuff";
const char* const kAquaHealing =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs."
	"ElixirOfAquaticRejuvenation$AquaHealing";
const char* const kChallengeArena =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfChallenge$ChallengeArena";
const char* const kConservedDamage =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Kinetic$ConservedDamage";
const char* const kSungrassHealth =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Sungrass$Health";
const char* const kBleeding =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bleeding";
const char* const kBurning =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
const char* const kCorrosion =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Corrosion";
const char* const kDread =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Dread";
const char* const kOoze =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Ooze";
const char* const kPoison =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Poison";
const char* const kDeferredDamage =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs."
	"Viscosity$DeferedDamage";
const char* const kAscendBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"AscendedForm$AscendBuff";
const char* const kBodyFormBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"BodyForm$BodyFormBuff";
const char* const kSpiritFormBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"SpiritForm$SpiritFormBuff";
const char* const kPowerBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"PowerOfMany$PowerBuff";
const char* const kBeamingRayBoost =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"BeamingRay$BeamingRayBoost";
const char* const kLifeLink =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LifeLink";
const char* const kLifeLinkSpellBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"LifeLinkSpell$LifeLinkSpellBuff";
const char* const kIlluminated =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"GuidingLight$Illuminated";

// Java: HeroIcon.MNEMONIC_PRAYER (:72). HeroIcon is UI-only.
constexpr int32_t HERO_ICON_MNEMONIC_PRAYER = 53;

MnemonicPrayer& mnemonicPrayerInstance() {
	static MnemonicPrayer instance;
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

bool boolAt(const spd::game::com::watabou::utils::BoolArray& a, int32_t i,
            const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)] != 0;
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

// Java (:136-141): buffs from armor abilities or T4 spells are not boosted.
bool isExcluded(const buffs::Buff& b) {
	return b.isInstanceOf(kAscendBuff) || b.isInstanceOf(kBodyFormBuff) ||
	       b.isInstanceOf(kSpiritFormBuff) || b.isInstanceOf(kPowerBuff) ||
	       b.isInstanceOf(kBeamingRayBoost) || b.isInstanceOf(kLifeLink) ||
	       b.isInstanceOf(kLifeLinkSpellBuff);
}

}  // namespace

MnemonicPrayer& MnemonicPrayer::INSTANCE = mnemonicPrayerInstance();

// Java (:70-73).
int32_t MnemonicPrayer::icon() {
	return HERO_ICON_MNEMONIC_PRAYER;
}

// Java (:75-78).
int32_t MnemonicPrayer::targetingFlags() {
	return mechanics::Ballistica::STOP_TARGET;
}

// Java (:80-83).
bool MnemonicPrayer::canCast(Hero& hero) {
	return ClericSpell::canCast(hero) &&
	       hero.hasTalent(Talent::MNEMONIC_PRAYER);
}

// Java (:85-123).
void MnemonicPrayer::onTargetSelected(items::artifacts::HolyTome& tome,
                                     Hero& hero,
                                     std::optional<int32_t> target) {
	if (!target.has_value()) {
		return;
	}
	const int32_t cell = *target;

	Char* const ch = Actor::findChar(cell);
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MnemonicPrayer::onTargetSelected: Dungeon.level is null (Java "
			"NPE'd at Dungeon.level.heroFOV, MnemonicPrayer.java:94)");
	}
	if (ch == nullptr ||
	    !boolAt(Dungeon::level->heroFOV, cell,
	            "MnemonicPrayer::onTargetSelected")) {
		utils::GLog::w(messages::Messages::get(messageClass(), "no_target"));
		return;
	}

	// QuickSlotButton.target(ch) -- UI-only.

	const float extension =
		2.0f + static_cast<float>(hero.pointsInTalent(Talent::MNEMONIC_PRAYER));
	affectChar(*ch, extension);

	const spd::Ref<Char> ally =
		poweredAlly("MnemonicPrayer::onTargetSelected(PowerOfMany)");
	if (ally != nullptr && ally->buff(kLifeLinkSpellBuff) != nullptr) {
		if (ch == &hero) {
			affectChar(*ally, extension);  // if cast on hero, duplicate to ally
		} else if (ch == ally.get()) {
			affectChar(hero, extension);  // if cast on ally, duplicate to hero
		}
	}

	if (ch == &hero) {
		// hero.sprite.operate(ch.pos) -- the sprite layer.
		// BuffIndicator.refreshHero() -- UI-only.
	} else {
		// hero.sprite.zap(ch.pos) -- the sprite layer.
		hero.next();
	}

	onSpellCast(tome, hero);
}

// Java (:125-191).
void MnemonicPrayer::affectChar(Char& ch, float extension) {
	if (ch.alignment == Char::Alignment::ALLY) {
		// Sample.INSTANCE.play(Assets.Sounds.CHARGEUP) -- audio only.
		// ch.sprite.emitter().start(Speck.factory(Speck.UP), ...) -- VFX.

		const spd::LinkedHashSet<spd::Ref<buffs::Buff>> buffs = ch.buffs();
		for (const spd::Ref<buffs::Buff>& b : buffs) {
			if (b->type != buffs::Buff::buffType::POSITIVE ||
			    b->mnemonicExtended ||
			    b->icon() == ui::BuffIndicator::NONE) {
				continue;
			}
			if (isExcluded(*b)) {
				continue;
			}

			if (b->isInstanceOf(kFlavourBuff)) {
				buffs::Buff::affect<buffs::FlavourBuff>(
					charRef(ch, "MnemonicPrayer::affectChar"),
					b->javaClassName(), extension);
			} else if (b->isInstanceOf(kAdrenalineSurge)) {
				std::static_pointer_cast<buffs::AdrenalineSurge>(b)->delay(
					extension);
			} else if (b->isInstanceOf(kArcaneArmor)) {
				std::static_pointer_cast<buffs::ArcaneArmor>(b)->delay(
					extension);
			} else if (b->isInstanceOf(kArtifactRecharge)) {
				std::static_pointer_cast<buffs::ArtifactRecharge>(b)->extend(
					extension);
			} else if (b->isInstanceOf(kBarkskin)) {
				std::static_pointer_cast<buffs::Barkskin>(b)->delay(extension);
			} else if (b->isInstanceOf(kFireImbue)) {
				std::static_pointer_cast<buffs::FireImbue>(b)->extend(
					extension);
			} else if (b->isInstanceOf(kGreaterHaste)) {
				std::static_pointer_cast<buffs::GreaterHaste>(b)->extend(
					extension);
			} else if (b->isInstanceOf(kHealing)) {
				std::static_pointer_cast<buffs::Healing>(b)->increaseHeal(
					static_cast<int32_t>(extension));
			} else if (b->isInstanceOf(kToxicImbue)) {
				std::static_pointer_cast<buffs::ToxicImbue>(b)->extend(
					extension);
			} else if (b->isInstanceOf(kWellFed)) {
				std::static_pointer_cast<buffs::WellFed>(b)->extend(extension);
			} else if (b->isInstanceOf(kAquaHealing)) {
				std::static_pointer_cast<
					items::potions::elixirs::ElixirOfAquaticRejuvenation::
						AquaHealing>(b)
					->extend(extension);
			} else if (b->isInstanceOf(kChallengeArena)) {
				std::static_pointer_cast<
					items::scrolls::exotic::ScrollOfChallenge::
						ChallengeArena>(b)
					->extend(extension);
			} else if (b->isInstanceOf(kShieldBuff)) {
				std::static_pointer_cast<buffs::ShieldBuff>(b)->delay(
					extension);
			} else if (b->isInstanceOf(kConservedDamage)) {
				std::static_pointer_cast<
					items::weapon::enchantments::Kinetic::ConservedDamage>(b)
					->delay(extension);
			} else if (b->isInstanceOf(kSungrassHealth)) {
				std::static_pointer_cast<plants::Sungrass::Health>(b)->boost(
					static_cast<int32_t>(extension));
			}

			b->mnemonicExtended = true;
		}

	} else {
		// Sample.INSTANCE.play(Assets.Sounds.DEBUFF) -- audio only.
		// ch.sprite.emitter().start(Speck.factory(Speck.DOWN), ...) -- VFX.

		buffs::Buff::affect<GuidingLight::Illuminated>(
			charRef(ch, "MnemonicPrayer::affectChar"), kIlluminated);

		const spd::LinkedHashSet<spd::Ref<buffs::Buff>> buffs = ch.buffs();
		for (const spd::Ref<buffs::Buff>& b : buffs) {
			if (b->type != buffs::Buff::buffType::NEGATIVE ||
			    b->mnemonicExtended) {
				continue;
			}

			if (b->isInstanceOf(kFlavourBuff)) {
				buffs::Buff::affect<buffs::FlavourBuff>(
					charRef(ch, "MnemonicPrayer::affectChar"),
					b->javaClassName(), extension);
			} else if (b->isInstanceOf(kBleeding)) {
				std::static_pointer_cast<buffs::Bleeding>(b)->extend(extension);
			} else if (b->isInstanceOf(kBurning)) {
				std::static_pointer_cast<buffs::Burning>(b)->extend(extension);
			} else if (b->isInstanceOf(kCorrosion)) {
				std::static_pointer_cast<buffs::Corrosion>(b)->extend(
					extension);
			} else if (b->isInstanceOf(kDread)) {
				std::static_pointer_cast<buffs::Dread>(b)->extend(extension);
			} else if (b->isInstanceOf(kOoze)) {
				std::static_pointer_cast<buffs::Ooze>(b)->extend(extension);
			} else if (b->isInstanceOf(kPoison)) {
				std::static_pointer_cast<buffs::Poison>(b)->extend(extension);
			} else if (b->isInstanceOf(kDeferredDamage)) {
				std::static_pointer_cast<
					items::armor::glyphs::Viscosity::DeferedDamage>(b)
					->extend(extension);
			}

			b->mnemonicExtended = true;
		}
	}
}

// Java (:193-195).
spd::String MnemonicPrayer::desc() {
	Hero& hero = requireHero("MnemonicPrayer::desc");
	return messages::Messages::get(
		       messageClass(), "desc",
		       2 + hero.pointsInTalent(Talent::MNEMONIC_PRAYER)) +
	       "\n\n" +
	       messages::Messages::get(
		       messageClass(), "charge_cost",
		       static_cast<int32_t>(chargeUse(hero)));
}

const messages::MessageClass* MnemonicPrayer::messageClass() const {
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
