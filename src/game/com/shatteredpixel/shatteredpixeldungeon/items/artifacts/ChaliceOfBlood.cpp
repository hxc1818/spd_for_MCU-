// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.artifacts.
// ChaliceOfBlood (SPN v4.0.3), implementation. ChaliceOfBlood.h owns the
// port's scope, its guarded dependencies and the test-visibility note.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/ChaliceOfBlood.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Hunger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ShadowParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfLivingEarth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Earthroot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"
#include "game/com/watabou/noosa/audio/Sample.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.ChaliceOfBlood";
const char* const kChaliceRegenName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"ChaliceOfBlood$chaliceRegen";

// Buffs the ported bodies name. MagicImmune and Hunger IS ported; the
// Earthroot/RockArmor buffs are cast from the ported registry objects.
const char* const kMagicImmune =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";
const char* const kHunger =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hunger";

// Dotted Java names the ported bodies name for the absorb hooks.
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

// Java's anonymous WndOptions in execute(AC_PRICK) (:101-114). Kept as a
// named local class because C++ has no anonymous subclasses; onSelect is the
// callback execute() builds, so the protected prick() stays reachable.
class PrickOptions : public windows::WndOptions {
public:
	PrickOptions(ChaliceOfBlood& chalice, int32_t minDmg, int32_t maxDmg,
	             float deathChance, std::function<void(int)> onSelect)
	    : WndOptions(
	          spd::makeRef<sprites::ItemSprite>(
	              sprites::ItemSpriteSheet::ARTIFACT_CHALICE1),
	          messages::Messages::titleCase(chalice.name()).str(),
	          messages::Messages::get(
	              chalice.messageClass(), "prick_warn", minDmg, maxDmg,
	              messages::Messages::decimalFormat("#.##",
	                                                 100 * deathChance))
	              .str(),
	          {messages::Messages::get(chalice.messageClass(), "yes").str(),
	           messages::Messages::get(chalice.messageClass(), "no").str()}),
	      onSelect_(std::move(onSelect)) {}

protected:
	void onSelect(int index) override {
		WndOptions::onSelect(index);
		if (onSelect_) onSelect_(index);
	}

private:
	std::function<void(int)> onSelect_;
};

}  // namespace

// Java (:53-57).
ChaliceOfBlood::ChaliceOfBlood() {
	image_ = sprites::ItemSpriteSheet::ARTIFACT_CHALICE1;
	levelCap = 10;
}

// Java (:171-177).
Item& ChaliceOfBlood::upgrade() {
	if (level() >= 6) {
		image_ = sprites::ItemSpriteSheet::ARTIFACT_CHALICE3;
	} else if (level() >= 2) {
		image_ = sprites::ItemSpriteSheet::ARTIFACT_CHALICE2;
	}
	return Artifact::upgrade();
}

// Java (:180-184).
void ChaliceOfBlood::restoreFromBundle(spd::Bundle& bundle) {
	Artifact::restoreFromBundle(bundle);
	if (level() >= 7) {
		image_ = sprites::ItemSpriteSheet::ARTIFACT_CHALICE3;
	} else if (level() >= 3) {
		image_ = sprites::ItemSpriteSheet::ARTIFACT_CHALICE2;
	}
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

		// Java (:101-114): GameScene.show(new WndOptions(...) { onSelect ->
		// prick(Dungeon.hero) }).
		scenes::GameScene::show(spd::makeRef<PrickOptions>(
			*this, minDmg, maxDmg, deathChance, [this](int index) {
				if (index == 0) {
					prick(Dungeon::hero.get());
				}
			}));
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
	if (const spd::Ref<actors::buffs::Buff> armor =
	        hero->buff(kEarthrootArmor)) {
		// Java (:131-134): Earthroot.Armor armor = ...; damage =
		// armor.absorb(damage).
		damage = static_cast<plants::Earthroot::Armor*>(armor.get())
		             ->absorb(damage);
	}

	if (hero->buff(kMagicImmune) != nullptr &&
	    hero->buff(kHolyArmBuff) != nullptr) {
		damage -= hero->subClass == actors::hero::HeroSubClass::PALADIN ? 3
		                                                               : 1;
	}

	if (const spd::Ref<actors::buffs::Buff> rockArmor =
	        hero->buff(kRockArmor)) {
		// Java (:140-143): RockArmor rockArmor = ...; damage =
		// rockArmor.absorb(damage).
		damage = static_cast<items::wands::WandOfLivingEarth::RockArmor*>(
		             rockArmor.get())
		             ->absorb(damage);
	}

	damage -= hero->drRoll();

	if (hero->sprite != nullptr) {
		// Java (:147): hero.sprite.operate( hero.pos ).
		hero->sprite->operate(hero->pos);
	}
	hero->busy();
	hero->spend(actors::Actor::TICK);
	// Java (:150): GLog.w( Messages.get(this, "onprick") ).
	utils::GLog::w(messages::Messages::get(messageClass(), "onprick"));
	if (damage <= 0) {
		damage = 1;
	} else if (hero->sprite != nullptr) {
		// Java (:154-155): Sample.INSTANCE.play(Assets.Sounds.CURSED);
		//                  hero.sprite.emitter().burst( ShadowParticle.CURSE,
		//                                               4+(damage/10) );
		watabou::noosa::Sample::instance().play(Assets::Sounds::CURSED);
		if (watabou::noosa::particles::Emitter* const emitter =
		        hero->sprite->emitter()) {
			emitter->burst(effects::particles::ShadowParticle::CURSE,
			               4 + (damage / 10));
		}
	}

	// Java passes `this` (an Item) as the source object; the port's
	// DamageSource token is the dotted class name for non-Char/non-Buff
	// sources (Char.h).
	hero->damage(damage, actors::Char::DamageSource(javaClassName()));

	if (!hero->isAlive()) {
		// Java (:161-163): Badges.validateDeathFromFriendlyMagic();
		//                  Dungeon.fail( this );
		//                  GLog.n( Messages.get(this, "ondeath") );
		Badges::validateDeathFromFriendlyMagic();
		Dungeon::fail(spd::findClass(javaClassName()));
		utils::GLog::n(messages::Messages::get(messageClass(), "ondeath"));
	} else {
		upgrade();
		// Java (:166): Catalog.countUse(getClass()).
		const spd::Class* const cls = spd::findClass(javaClassName());
		if (cls != nullptr) {
			journal::Catalog::countUse(cls);
		}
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
			// Java (:207): target.sprite.showStatusWithIcon(CharSprite.POSITIVE,
			// Integer.toString((int)heal), FloatingText.HEALING).
			target->sprite->showStatusWithIcon(
				actors::sprites::CharSprite::POSITIVE,
				spd::String(std::to_string(static_cast<int32_t>(heal))),
				effects::FloatingText::HEALING);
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
