// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.artifacts.
// ChaliceOfBlood (SPN v4.0.3), implementation. ChaliceOfBlood.h owns the
// port's scope, its guarded dependencies and the test-visibility note.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/ChaliceOfBlood.h"

#include <cmath>
#include <cstdint>
#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Hunger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace artifacts {

using items::unportedMethod;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.ChaliceOfBlood";
const char* const kChaliceRegenName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"ChaliceOfBlood$chaliceRegen";

// Buffs the ported bodies name. MagicImmune is unported, so only its name can
// be queried; Hunger IS ported (Wave 28A) and the starving check uses it.
const char* const kMagicImmune =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";
const char* const kHunger =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hunger";

// Unported classes the ported bodies name (dotted Java names).
const char* const kEarthrootArmor =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Earthroot$Armor";
const char* const kHolyArmBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"HolyWard$HolyArmBuff";
const char* const kRockArmor =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfLivingEarth$RockArmor";

// Static-archive linkage anchor: Hunger is only named through a template and
// a dotted string here, so without a real reference its .cpp.obj (and its
// SPD_REGISTER_CLASS initialiser) could be dropped from a static link. The
// lambda is never invoked; the volatile read at the use site keeps it alive.
spd::Ref<actors::buffs::Hunger> (*volatile const kLinkHunger)() = []() {
	return spd::makeRef<actors::buffs::Hunger>();
};

// Hero.isStarving() (Hero.java:2130-2132) is not declared in Hero.h, but its
// whole body is Buff.affect(this, Hunger.class).isStarving() and Hunger IS
// ported, so the exact body runs here (nothing else of Hero is invented).
bool heroIsStarving(actors::hero::Hero& hero) {
	const spd::Ref<actors::buffs::Hunger> hunger =
		actors::buffs::Buff::affect<actors::buffs::Hunger>(
			hero.shared_from_this(), kHunger);
	(void)kLinkHunger;
	return hunger->isStarving();
}

}  // namespace

// Java (:53-57).
ChaliceOfBlood::ChaliceOfBlood() {
	// image = ItemSpriteSheet.ARTIFACT_CHALICE1 -- an asset id, omitted like
	// every other image in the headless port.
	levelCap = 10;
}

// Java (:61-71).
spd::ArrayList<spd::String> ChaliceOfBlood::actions(
	actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = EquipableItem::actions(hero);
	if (isEquipped(hero) && level() < levelCap && !cursed &&
	    !hero->isInvulnerable(javaClassName()) &&
	    hero->buff(kMagicImmune) == nullptr) {
		actions.add(spd::String(AC_PRICK));
	}
	return actions;
}

// Java (:73-117). The death-chance math is real; the window it feeds is not.
void ChaliceOfBlood::execute(actors::hero::Hero* hero,
                             const spd::String& action) {
	EquipableItem::execute(hero, action);

	if (action.equals(AC_PRICK)) {
		if (hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"ChaliceOfBlood::execute: hero is null (Java NPE'd at "
				"hero.HP, ChaliceOfBlood.java:82)");
		}

		const int32_t minDmg = minPrickDmg();
		const int32_t maxDmg = maxPrickDmg();

		const int32_t totalHeroHP = hero->HP + hero->shielding();

		float deathChance = 0.0f;

		if (totalHeroHP <= maxDmg) {
			// initial death chance is the number of results that will kill
			// you divided by total possible results; subtract 1 from hero HP
			// as we want to include dmg == hp as a kill
			deathChance =
				static_cast<float>(maxDmg - (totalHeroHP - 1)) /
				static_cast<float>((maxDmg - minDmg) + 1);
			if (deathChance < 0.5f) {
				deathChance = static_cast<float>(spd::Math::pow(
					               static_cast<double>(2.0f * deathChance),
					               2.0)) /
				              2.0f;
			} else if (deathChance < 1.0f) {
				deathChance = 1.0f - deathChance;
				deathChance = static_cast<float>(spd::Math::pow(
					               static_cast<double>(2.0f * deathChance),
					               2.0)) /
				              2.0f;
				deathChance = 1.0f - deathChance;
			} else {
				deathChance = 1.0f;
			}
		}

		// Java: GameScene.show(new WndOptions(...) { onSelect -> prick(...) })
		// (:101-114). WndOptions is UI-only and unported. Headless there is no
		// scene to show it on, so nothing happens; with a real scene the
		// confirmation refuses (prick() itself is exercised by the unit test).
		(void)minDmg;
		(void)maxDmg;
		(void)deathChance;
		if (scenes::GameScene::scene != nullptr) {
			unportedMethod("ChaliceOfBlood::execute(AC_PRICK)",
			               "WndOptions");
		}
	}
}

// Java (:119-121).
int32_t ChaliceOfBlood::minPrickDmg() {
	// Java: (int)Math.ceil(3 + 2.5f*(level()*level()));
	const float raw = 3.0f + 2.5f * static_cast<float>(level() * level());
	return static_cast<int32_t>(spd::Math::ceil(static_cast<double>(raw)));
}

// Java (:123-125).
int32_t ChaliceOfBlood::maxPrickDmg() {
	// Java: (int)Math.floor(7 + 3.5f*(level()*level()));
	const float raw = 7.0f + 3.5f * static_cast<float>(level() * level());
	return static_cast<int32_t>(spd::Math::floor(static_cast<double>(raw)));
}

// Java (:127-168). The random damage, the representable reduction hooks, the
// hero spend/damage and the upgrade on survival are real; the unported UI and
// meta branches refuse.
void ChaliceOfBlood::prick(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ChaliceOfBlood::prick: hero is null (Java NPE'd at hero.HP, "
			"ChaliceOfBlood.java:128)");
	}

	int32_t damage = com::watabou::utils::Random::NormalIntRange(
		minPrickDmg(), maxPrickDmg());

	// need to process on-hit effects manually
	if (hero->buff(kEarthrootArmor) != nullptr) {
		unportedMethod("ChaliceOfBlood::prick(Earthroot)",
		               "Earthroot$Armor::absorb");
	}

	if (hero->buff(kMagicImmune) != nullptr &&
	    hero->buff(kHolyArmBuff) != nullptr) {
		// MagicImmune is unported (so its buff can only be absent today), but
		// the reduction itself is plain state and is exactly Java's.
		damage -= hero->subClass == actors::hero::HeroSubClass::PALADIN ? 3
		                                                               : 1;
	}

	if (hero->buff(kRockArmor) != nullptr) {
		unportedMethod("ChaliceOfBlood::prick(RockArmor)",
		               "WandOfLivingEarth$RockArmor::absorb");
	}

	damage -= hero->drRoll();

	if (hero->sprite != nullptr) {
		// Java: hero.sprite.operate(hero.pos); -- CharSprite is unported.
		unportedMethod("ChaliceOfBlood::prick(sprite)", "CharSprite::operate");
	}
	hero->busy();
	hero->spend(actors::Actor::TICK);
	// GLog.w(Messages.get(this, "onprick")) -- unported message log.
	if (damage <= 0) {
		damage = 1;
	} else if (hero->sprite != nullptr) {
		// Java: Sample.INSTANCE.play(Assets.Sounds.CURSED);
		//       hero.sprite.emitter().burst(ShadowParticle.CURSE, ...);
		unportedMethod("ChaliceOfBlood::prick(effects)",
		               "Sample, Assets and ShadowParticle");
	}

	// Java passes `this` (an Item) as the source object; the port's
	// DamageSource token is the dotted class name for non-Char/non-Buff
	// sources (Char.h).
	hero->damage(damage, actors::Char::DamageSource(javaClassName()));

	if (!hero->isAlive()) {
		// Java: Badges.validateDeathFromFriendlyMagic();
		//       Dungeon.fail(this);
		//       GLog.n(Messages.get(this, "ondeath"));
		unportedMethod("ChaliceOfBlood::prick(ondeath)",
		               "Badges, Dungeon::fail and GLog");
	} else {
		upgrade();
		// Catalog.countUse(getClass()) -- statistics, unported.
	}
}

// Java (:186-189). The Java inner class captures the outer instance; the
// marker port needs no pointer because its Java body is empty.
spd::Ref<Artifact::ArtifactBuff> ChaliceOfBlood::passiveBuff() {
	return spd::makeRef<chaliceRegen>();
}

// Java (:191-213). Grants five turns of healing up-front, if not starving.
void ChaliceOfBlood::charge(actors::hero::Hero* target, float amount) {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ChaliceOfBlood::charge: target is null (Java NPE'd at "
			"target.buff, ChaliceOfBlood.java:193)");
	}
	if (cursed || target->buff(kMagicImmune) != nullptr) return;

	if (heroIsStarving(*target)) return;

	const float healDelay = (10.0f - (1.33f + level() * 0.667f)) / amount;
	float heal = 5.0f / healDelay;
	// Java: if (Random.Float() < heal%1) heal++;
	if (com::watabou::utils::Random::Float() < std::fmod(heal, 1.0f)) {
		heal++;
	}
	if (heal >= 1.0f && target->HP < target->HT) {
		target->HP = spd::Math::min(
			target->HT, target->HP + static_cast<int32_t>(heal));
		if (target->sprite != nullptr) {
			// Java: target.sprite.showStatusWithIcon(CharSprite.POSITIVE,
			//       Integer.toString((int)heal), FloatingText.HEALING);
			unportedMethod("ChaliceOfBlood::charge(status)",
			               "CharSprite and FloatingText");
		}

		if (target->HP == target->HT) {
			// Java: && target instanceof Hero -- the parameter IS a Hero.
			target->resting = false;
		}
	}
}

// Java (:215-232).
spd::String ChaliceOfBlood::desc() {
	spd::String result = Item::desc();

	if (isEquipped(Dungeon::hero.get())) {
		result = result + "\n\n";
		if (cursed) {
			result = result +
			         messages::Messages::get(messageClass(), "desc_cursed");
		} else if (level() == 0) {
			result = result +
			         messages::Messages::get(messageClass(), "desc_1");
		} else if (level() < levelCap) {
			result = result +
			         messages::Messages::get(messageClass(), "desc_2");
		} else {
			result = result +
			         messages::Messages::get(messageClass(), "desc_3");
		}
	}

	return result;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ChaliceOfBlood::chaliceRegen::javaClassName() const {
	return kChaliceRegenName;
}

bool ChaliceOfBlood::chaliceRegen::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kChaliceRegenName) == 0 ||
	       Artifact::ArtifactBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* ChaliceOfBlood::chaliceRegen::messageClass()
	const {
	static const messages::MessageClass kChain{
		kChaliceRegenName, Artifact::ArtifactBuff::messageClass()};
	return &kChain;
}

const char* ChaliceOfBlood::javaClassName() const {
	return kName;
}

const messages::MessageClass* ChaliceOfBlood::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Artifact::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* ChaliceOfBlood::messageClass() const {
	return staticMessageClass();
}

bool ChaliceOfBlood::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Artifact::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py). chaliceRegen is a
// non-static member class in Java, so Java's registry skips it; it is
// registered here like every other concrete Bundlable in this batch.
namespace {

const bool kRegisteredChalice = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.ChaliceOfBlood",
	ChaliceOfBlood);
const bool kRegisteredRegen = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.ChaliceOfBlood$chaliceRegen", ChaliceOfBlood::chaliceRegen);

}  // namespace

}  // namespace artifacts
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
