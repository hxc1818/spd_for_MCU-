// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// SpiritBow (SPN v4.0.3), implementation. SpiritBow.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/SpiritBow.h"

#include <cstddef>
#include <cstring>
#include <utility>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/RevealedArea.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/huntress/NaturesPower.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Blindweed.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Firebloom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Icecap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Sorrowmoss.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Stormvine.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Splash.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/LeafParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfSharpshooting.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/EnchantmentProc.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/CellSelector.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MissileSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/QuickSlotButton.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/utils/Callback.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.SpiritBow";
const char* const kArrowName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon."
	"SpiritBow$SpiritArrow";
const char* const kHeroName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";
// NaturesPower and its tracker are unported; the tracker's binary name is what
// Char::buff (an exact-class test) compares against.
const char* const kNaturesPowerTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.huntress."
	"NaturesPower$naturesPowerTracker";
// Talent.SeerShotCooldown's binary name.
const char* const kSeerShotCooldownName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero."
	"Talent$SeerShotCooldown";
const char* const kRevealedAreaName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.RevealedArea";
// Java's anonymous VFX-priority Actor in proc() (:106-130).
const char* const kNaturesWrathActorName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.SpiritBow$1";
// Java's anonymous Actor in the flurry callback (:439-454).
const char* const kFlurryActorName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.SpiritBow$2";
// Talent.LethalMomentumTracker's binary name.
const char* const kLethalMomentumTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero."
	"Talent$LethalMomentumTracker";

// Java's harmfulPlants array (:97-99), in declaration order: the random draw
// is Random.element over these five entries, i.e. exactly Random.Int(5).
typedef spd::Ref<plants::Plant> (*PlantFactory)();
spd::Ref<plants::Plant> makeBlindweed() {
	return spd::makeRef<plants::Blindweed>();
}
spd::Ref<plants::Plant> makeFirebloom() {
	return spd::makeRef<plants::Firebloom>();
}
spd::Ref<plants::Plant> makeIcecap() {
	return spd::makeRef<plants::Icecap>();
}
spd::Ref<plants::Plant> makeSorrowmoss() {
	return spd::makeRef<plants::Sorrowmoss>();
}
spd::Ref<plants::Plant> makeStormvine() {
	return spd::makeRef<plants::Stormvine>();
}
PlantFactory const kHarmfulPlants[5] = {&makeBlindweed, &makeFirebloom,
                                       &makeIcecap,    &makeSorrowmoss,
                                       &makeStormvine};

// Java: owner instanceof Hero. Hero has no subclasses in the Java tree, so the
// exact-name compare is the same test (an instanceof stand-in, documented).
bool isHero(const actors::Char* ch) {
	return ch != nullptr &&
	       std::strcmp(ch->javaClassName(), kHeroName) == 0;
}

}  // namespace

// ---------------------------------------------------------------------------
// SpiritBow (:58-291).
// ---------------------------------------------------------------------------

// Java (:62-70). image_ is an unported asset id, so it keeps Item's default
// (the Dagger policy).
SpiritBow::SpiritBow() {
	image_ = sprites::ItemSpriteSheet::SPIRIT_BOW;
	defaultAction_ = AC_SHOOT;
	usesTargeting = true;
	unique = true;
	bones = false;
}

// Java (:75-81).
spd::ArrayList<spd::String> SpiritBow::actions(actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = Weapon::actions(hero);
	actions.remove(spd::String(EquipableItem::AC_EQUIP));
	actions.add(spd::String(AC_SHOOT));
	return actions;
}

// Java (:83-95).
void SpiritBow::execute(actors::hero::Hero* hero,
                        const spd::String& action) {
	KindOfWeapon::execute(hero, action);
	if (action.equals(AC_SHOOT)) {
		setCurrent(hero);
		// Java's anonymous CellSelector.Listener (:97-99): casts the knocked
		// arrow at the chosen cell.
		class Shooter : public scenes::CellSelector::Listener {
		public:
			Shooter(spd::Ref<SpiritBow> bow,
			        spd::Ref<actors::hero::Hero> user)
			    : bow_(std::move(bow)), user_(std::move(user)) {}

			void onSelect(std::optional<int32_t> cell) override {
				if (cell.has_value()) {
					bow_->knockArrow().cast(user_.get(), *cell);
				}
			}

			std::string prompt() override {
				return messages::Messages::get(
					SpiritBow::staticMessageClass(), "prompt").str();
			}

		private:
			spd::Ref<SpiritBow> bow_;
			spd::Ref<actors::hero::Hero> user_;
		};

		if (hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"SpiritBow::execute(SHOOT): hero is null (Java NPE'd at "
				"curUser, SpiritBow.java:87)");
		}
		const spd::Ref<actors::hero::Hero> userRef =
			std::static_pointer_cast<actors::hero::Hero>(
				enchantments::refOf(*hero));
		scenes::GameScene::selectCell(spd::makeRef<Shooter>(
			std::static_pointer_cast<SpiritBow>(selfRef()), userRef));
	}
}

// Java (:101-135).
int SpiritBow::proc(actors::Char* attacker, actors::Char* defender,
                    int damage) {
	if (attacker == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SpiritBow::proc: attacker is null (Java NPE'd at attacker.buff, "
			"SpiritBow.java:104)");
	}
	if (attacker->buff(kNaturesPowerTrackerName) != nullptr &&
	    !sniperSpecial) {
		// Java's anonymous VFX-priority Actor (:106-130): on the next frame it
		// may plant a harmful plant on the defender and extend the Natures
		// Power tracker on a kill.
		if (defender == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"SpiritBow::proc: defender is null (Java NPE'd at "
				"defender.pos, SpiritBow.java:116)");
		}
		class NaturesWrathActor : public actors::Actor {
		public:
			NaturesWrathActor(const spd::Ref<actors::Char>& attacker,
			                  const spd::Ref<actors::Char>& defender)
			    : attacker_(attacker), defender_(defender) {
				actPriority_ = VFX_PRIO;
			}

			const char* javaClassName() const override {
				return kNaturesWrathActorName;
			}

			spd::Ref<actors::Actor> self_;

		protected:
			bool act() override {
				actors::hero::Hero* const hero = attacker_->asHero();
				if (hero == nullptr) {
					spd::throwJavaException(
						"ClassCastException",
						"SpiritBow::proc: (Hero)attacker on %s",
						attacker_->javaClassName());
				}

				// Java: if (Random.Int(12) < hero.pointsInTalent(
				//           Talent.NATURES_WRATH)) { Plant plant =
				//           (Plant)Reflection.newInstance(
				//           Random.element(harmfulPlants)); ... }
				// One Int draw always happens; the plant draw only inside.
				if (watabou::utils::Random::Int(12) <
				    hero->pointsInTalent(
				        actors::hero::Talent::NATURES_WRATH)) {
					const PlantFactory factory =
						watabou::utils::Random::element(
							kHarmfulPlants,
							static_cast<size_t>(5));
					const spd::Ref<plants::Plant> plant = factory();
					plant->pos = defender_->pos;
					plant->activate(defender_->isAlive()
					                    ? defender_.get()
					                    : nullptr);
				}

				// Java: if (!defender.isAlive()) { tracker.extend(
				//           hero.pointsInTalent(Talent.WILD_MOMENTUM)); }
				if (!defender_->isAlive()) {
					const spd::Ref<actors::buffs::Buff> buff =
						attacker_->buff(kNaturesPowerTrackerName);
					const spd::Ref<
						actors::hero::abilities::huntress::
							naturesPowerTracker>
						tracker = std::static_pointer_cast<
							actors::hero::abilities::huntress::
								naturesPowerTracker>(buff);
					if (tracker != nullptr) {
						tracker->extend(hero->pointsInTalent(
							actors::hero::Talent::WILD_MOMENTUM));
					}
				}

				actors::Actor::remove(self_);
				self_ = nullptr;
				return true;
			}

		private:
			spd::Ref<actors::Char> attacker_;
			spd::Ref<actors::Char> defender_;
		};

		if (attacker->weak_from_this().expired() ||
		    defender->weak_from_this().expired()) {
			spd::throwJavaException(
				"IllegalStateException",
				"SpiritBow::proc: a combatant has no shared owner, so "
				"Java's actor reference cannot be held");
		}
		const spd::Ref<NaturesWrathActor> actor =
			spd::makeRef<NaturesWrathActor>(attacker->shared_from_this(),
			                               defender->shared_from_this());
		actor->self_ = actor;
		actors::Actor::add(actor);
	}
	return Weapon::proc(attacker, defender, damage);
}

// Java (:137-181).
spd::String SpiritBow::info() {
	spd::String info = Weapon::info();

	info = info + "\n\n" +
	       messages::Messages::get(
	           messageClass(), "stats",
	           spd::Math::round(
	               static_cast<float>(augment.damageFactor(min()))),
	           spd::Math::round(
	               static_cast<float>(augment.damageFactor(max()))),
	           STRReq());

	// Java dereferences Dungeon.hero here; it is null in this build.
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SpiritBow::info: Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero.STR(), SpiritBow.java:146)");
	}
	if (STRReq() > Dungeon::hero->STR()) {
		info = info + " " +
		       messages::Messages::get(Weapon::staticMessageClass(),
		                               "too_heavy");
	} else if (Dungeon::hero->STR() > STRReq()) {
		info = info + " " +
		       messages::Messages::get(Weapon::staticMessageClass(),
		                               "excess_str",
		                               Dungeon::hero->STR() - STRReq());
	}

	if (augment == Augment::SPEED) {
		info = info + "\n\n" +
		       messages::Messages::get(Weapon::staticMessageClass(),
		                               "faster");
	} else if (augment == Augment::DAMAGE) {
		info = info + "\n\n" +
		       messages::Messages::get(Weapon::staticMessageClass(),
		                               "stronger");
	}

	if (enchantment != nullptr && (cursedKnown || !enchantment->curse())) {
		info = info + "\n\n" +
		       messages::Messages::capitalize(messages::Messages::get(
		           Weapon::staticMessageClass(), "enchanted",
		           enchantment->name()));
		if (enchantHardened) {
			info = info + " " +
			       messages::Messages::get(Weapon::staticMessageClass(),
			                               "enchant_hardened");
		}
		info = info + " " + enchantment->desc();
	} else if (enchantHardened) {
		info = info + "\n\n" +
		       messages::Messages::get(Weapon::staticMessageClass(),
		                               "hardened_no_enchant");
	}

	if (cursed && isEquipped(Dungeon::hero.get())) {
		info = info + "\n\n" +
		       messages::Messages::get(Weapon::staticMessageClass(),
		                               "cursed_worn");
	} else if (cursedKnown && cursed) {
		info = info + "\n\n" +
		       messages::Messages::get(Weapon::staticMessageClass(),
		                               "cursed");
	} else if (!isIdentified() && cursedKnown) {
		info = info + "\n\n" +
		       messages::Messages::get(Weapon::staticMessageClass(),
		                               "not_cursed");
	}

	info = info + "\n\n" +
	       messages::Messages::get(
	           missiles::MissileWeapon::staticMessageClass(), "distance");

	return info;
}

// Java (:183-186): tier 1, the Spirit Bow's level drives the strength
// requirement.
int SpiritBow::STRReq(int32_t lvl) {
	return STRReq(1, lvl);
}

// Java (:188-194).
int SpiritBow::min(int32_t lvl) {
	(void)lvl;
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SpiritBow::min: Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero.lvl, SpiritBow.java:190)");
	}
	const int dmg =
		1 + Dungeon::hero->lvl / 5 +
		rings::RingOfSharpshooting::levelDamageBonus(*Dungeon::hero) +
		(curseInfusionBonus ? 1 + Dungeon::hero->lvl / 30 : 0);
	return spd::Math::max(0, dmg);
}

// Java (:196-202).
int SpiritBow::max(int32_t lvl) {
	(void)lvl;
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SpiritBow::max: Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero.lvl, SpiritBow.java:198)");
	}
	const int dmg =
		6 + static_cast<int>(static_cast<float>(Dungeon::hero->lvl) / 2.5f) +
		2 * rings::RingOfSharpshooting::levelDamageBonus(*Dungeon::hero) +
		(curseInfusionBonus ? 2 + Dungeon::hero->lvl / 15 : 0);
	return spd::Math::max(0, dmg);
}

// Java (:204-207).
int32_t SpiritBow::targetingPos(actors::hero::Hero* user, int32_t dst) {
	return knockArrow().targetingPos(user, dst);
}

// Java (:211-243).
int SpiritBow::damageRoll(actors::Char* owner) {
	int damage = augment.damageFactor(KindOfWeapon::damageRoll(owner));

	if (isHero(owner)) {
		actors::hero::Hero* const hero =
			static_cast<actors::hero::Hero*>(owner);
		const int exStr = hero->STR() - STRReq();
		if (exStr > 0) {
			damage += actors::hero::Hero::heroDamageIntRange(0, exStr);
		}
	}

	if (sniperSpecial) {
		damage = spd::Math::round(
			static_cast<float>(damage) * (1.0f + sniperSpecialBonusDamage));

		if (augment == Augment::NONE) {
			damage =
				spd::Math::round(static_cast<float>(damage) * 0.667f);
		} else if (augment == Augment::SPEED) {
			damage = spd::Math::round(static_cast<float>(damage) * 0.5f);
		} else if (augment == Augment::DAMAGE) {
			// as distance increases so does damage, capping at 3x:
			// 1.20x|1.35x|1.52x|1.71x|1.92x|2.16x|2.43x|2.74x|3.00x
			if (owner == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"SpiritBow::damageRoll: owner is null (Java NPE'd at "
					"owner.pos, SpiritBow.java:235)");
			}
			if (Dungeon::level == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"SpiritBow::damageRoll: Dungeon.level is null (Java NPE'd "
					"at Dungeon.level.distance, SpiritBow.java:235)");
			}
			const int distance =
				Dungeon::level->distance(owner->pos, targetPos) - 1;
			const float multiplier = spd::Math::min(
				3.0f, 1.2f * static_cast<float>(spd::Math::pow(
				                 1.125, static_cast<double>(distance))));
			damage = spd::Math::round(
				static_cast<float>(damage) * multiplier);
		}
	}

	return damage;
}

// Java (:245-259). Fully real: the sniper-special table is pure arithmetic.
float SpiritBow::baseDelay(actors::Char* owner) {
	if (sniperSpecial) {
		if (augment == Augment::SPEED) return 1.0f;
		if (augment == Augment::DAMAGE) return 2.0f;
		return 0.0f;  // NONE, and Java's default
	}
	return Weapon::baseDelay(owner);
}

// Java (:261-269).
float SpiritBow::speedMultiplier(actors::Char* owner) {
	float speed = Weapon::speedMultiplier(owner);
	if (owner == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SpiritBow::speedMultiplier: owner is null (Java NPE'd at "
			"owner.buff, SpiritBow.java:264)");
	}
	if (owner->buff(kNaturesPowerTrackerName) != nullptr) {
		// +33% speed to +50% speed, depending on talent points.
		if (!isHero(owner)) {
			spd::throwJavaException(
				"ClassCastException",
				"SpiritBow::speedMultiplier: (Hero)owner on %s",
				owner->javaClassName());
		}
		speed += static_cast<float>(
		             8 + static_cast<actors::hero::Hero*>(owner)
		                     ->pointsInTalent(
		                         actors::hero::Talent::GROWING_POWER)) /
		         24.0f;
	}
	return speed;
}

// Java (:271-276). Fully real: hero level / 5, plus the curse-infusion bonus.
int SpiritBow::level() const {
	int lvl = Dungeon::hero == nullptr ? 0 : Dungeon::hero->lvl / 5;
	if (curseInfusionBonus) lvl += 1 + lvl / 6;
	return lvl;
}

// Java (:278-282): level isn't affected by buffs/debuffs.
int SpiritBow::buffedLvl() {
	return level();
}

// Java (:284-287).
bool SpiritBow::isUpgradable() {
	return false;
}

// Java (:289-291).
SpiritBow::SpiritArrow SpiritBow::knockArrow() {
	return SpiritArrow(this);
}

// ---------------------------------------------------------------------------
// SpiritBow.SpiritArrow (:293-491).
// ---------------------------------------------------------------------------

SpiritBow::SpiritArrow::SpiritArrow(SpiritBow* bow) : bow_(bow) {
	image_ = sprites::ItemSpriteSheet::SPIRIT_ARROW;
	setID = 0;
	// MissileWeapon's Java initialiser calls defaultQuantity() virtually, so
	// Java ends with quantity 1 (this class's override). A C++ base constructor
	// cannot dispatch to a derived override and stored MissileWeapon's 3;
	// re-apply here (the same fix MissileWeapon's constructor documents for
	// usesToID()).
	quantity(defaultQuantity());
}

// Java (:303-306): no actions at all.
spd::ArrayList<spd::String> SpiritBow::SpiritArrow::actions(
	actors::hero::Hero* hero) {
	(void)hero;
	return spd::ArrayList<spd::String>();
}

// Java (:308-311). Java returns null; the empty string is the port's null.
spd::String SpiritBow::SpiritArrow::defaultAction() {
	return spd::String();
}

// Java (:313-316).
int32_t SpiritBow::SpiritArrow::defaultQuantity() {
	return 1;
}

// Java (:318-329). Java reads Dungeon.hero.buff(...); with no hero object the
// port reads "no such buff" (the same no-hero rule as SpiritBow::level()).
watabou::noosa::particles::Emitter* SpiritBow::SpiritArrow::emitter() {
	if (Dungeon::hero != nullptr &&
	    Dungeon::hero->buff(kNaturesPowerTrackerName) != nullptr &&
	    !bow_->sniperSpecial) {
		watabou::noosa::particles::Emitter* const e =
			new watabou::noosa::particles::Emitter();
		e->pos(5, 5);
		e->fillTarget = false;
		e->pour(effects::particles::LeafParticle::GENERAL, 0.01f);
		return e;
	}
	return missiles::MissileWeapon::emitter();
}

// Java (:331-334).
int SpiritBow::SpiritArrow::damageRoll(actors::Char* owner) {
	return bow_->damageRoll(owner);
}

// Java (:336-339). C++ SHADOW of the non-virtual Weapon::hasEnchant: calls
// written through MissileWeapon* skip this. In this build no Enchantment
// exists, so both spellings answer false for every reachable owner.
bool SpiritBow::SpiritArrow::hasEnchant(const char* type,
                                        actors::Char* owner) {
	return bow_->hasEnchant(type, owner);
}

// Java (:341-344).
int SpiritBow::SpiritArrow::proc(actors::Char* attacker,
                                 actors::Char* defender, int damage) {
	return bow_->proc(attacker, defender, damage);
}

// Java (:346-349).
float SpiritBow::SpiritArrow::delayFactor(actors::Char* user) {
	return bow_->delayFactor(user);
}

// Java (:351-358).
float SpiritBow::SpiritArrow::accuracyFactor(actors::Char* owner,
                                             actors::Char* target) {
	if (bow_->sniperSpecial && bow_->augment == Augment::DAMAGE) {
		return spd::Float::POSITIVE_INFINITY;
	}
	return MissileWeapon::accuracyFactor(owner, target);
}

// Java (:360-363).
int SpiritBow::SpiritArrow::STRReq(int32_t lvl) {
	(void)lvl;
	return bow_->STRReq();
}

// Java (:365-377).
void SpiritBow::SpiritArrow::onThrow(int32_t cell) {
	actors::Char* const enemy = actors::Actor::findChar(cell);
	if (enemy == nullptr || enemy == curUser) {
		parent = nullptr;
		// Java: Splash.at( cell, 0xCC99FFFF, 1 );
		effects::Splash::at(cell, 0xCC99FFFF, 1);
	} else {
		if (curUser == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"SpiritBow$SpiritArrow::onThrow: curUser is null (Java NPE'd "
				"at curUser.shoot, SpiritBow.java:372)");
		}
		if (!curUser->shoot(enemy, this)) {
			// Java: Splash.at( cell, 0xCC99FFFF, 1 );
			effects::Splash::at(cell, 0xCC99FFFF, 1);
		}
		if (bow_->sniperSpecial && bow_->augment != Augment::SPEED) {
			bow_->sniperSpecial = false;
		}
	}
}

// Java (:379-382).
spd::Ref<Item> SpiritBow::SpiritArrow::split(int32_t amount) {
	(void)amount;
	return nullptr;
}

// Java (:384-387).
void SpiritBow::SpiritArrow::throwSound() {
	// Java: Sample.INSTANCE.play( Assets.Sounds.ATK_SPIRITBOW, 1,
	//       Random.Float(0.87f, 1.15f) );
	watabou::noosa::Sample::instance().play(
		Assets::Sounds::ATK_SPIRITBOW, 1.0f,
		watabou::utils::Random::Float(0.87f, 1.15f));
}

// Java (:392-490). LOUD STUB -- see SpiritBow.h. The targetPos bookkeeping
// happens before the branch that needs the unported classes.
void SpiritBow::SpiritArrow::cast(actors::hero::Hero* user, int32_t dst) {
	if (user == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SpiritBow$SpiritArrow::cast: user is null (Java NPE'd at "
			"user.sprite, SpiritBow.java:424)");
	}
	const int32_t cell = throwPos(user, dst);
	bow_->targetPos = cell;

	if (bow_->sniperSpecial && bow_->augment == Augment::SPEED) {
		if (flurryCount == -1) flurryCount = 3;

		actors::Char* const enemy = actors::Actor::findChar(cell);

		if (enemy == nullptr) {
			// Java (:401-416).
			if (user->buff(kLethalMomentumTrackerName) != nullptr) {
				user->buff(kLethalMomentumTrackerName)->detach();
				user->next();
			} else {
				user->spendAndNext(castDelay(user, cell));
			}
			bow_->sniperSpecial = false;
			flurryCount = -1;

			if (flurryActor != nullptr) {
				flurryActor->next();
				flurryActor = nullptr;
			}
			return;
		}

		// Java (:418-424).
		ui::QuickSlotButton::target(enemy);
		user->busy();
		throwSound();

		// Java's Callback handed to MissileSprite (:429-472).
		class FlurryCallback : public com::watabou::utils::Callback {
		public:
			FlurryCallback(spd::Ref<SpiritArrow> arrow,
			               spd::Ref<actors::hero::Hero> user,
			               spd::Ref<actors::Char> enemy, int32_t cell)
			    : arrow_(std::move(arrow)),
			      user_(std::move(user)),
			      enemy_(std::move(enemy)),
			      cell_(cell) {}

			void call() override {
				if (enemy_->isAlive()) {
					curUser = user_.get();
					arrow_->onThrow(cell_);
				}

				arrow_->flurryCount--;
				if (arrow_->flurryCount > 0) {
					// Java's anonymous Actor (:439-454).
					class FlurryActor : public actors::Actor {
					public:
						FlurryActor(spd::Ref<SpiritArrow> arrow,
						            spd::Ref<actors::hero::Hero> user,
						            spd::Ref<actors::Char> enemy,
						            int32_t cell)
						    : arrow_(std::move(arrow)),
						      user_(std::move(user)),
						      enemy_(std::move(enemy)),
						      cell_(cell) {
							actPriority_ = VFX_PRIO - 1;
						}

						const char* javaClassName() const override {
							return kFlurryActorName;
						}

						spd::Ref<actors::Actor> self_;

					protected:
						bool act() override {
							arrow_->flurryActor = self_;
							int target = ui::QuickSlotButton::autoAim(
								enemy_.get(), arrow_);
							if (target == -1) target = cell_;
							arrow_->cast(user_.get(), target);
							actors::Actor::remove(self_);
							return false;
						}

					private:
						spd::Ref<SpiritArrow> arrow_;
						spd::Ref<actors::hero::Hero> user_;
						spd::Ref<actors::Char> enemy_;
						int32_t cell_;
					};

					const spd::Ref<FlurryActor> actor =
						spd::makeRef<FlurryActor>(arrow_, user_, enemy_, cell_);
					actor->self_ = actor;
					actors::Actor::add(actor);
					// Java: curUser.next();
					if (curUser == nullptr) {
						spd::throwJavaException(
							"NullPointerException",
							"SpiritBow$SpiritArrow flurry: curUser is null "
							"(Java NPE'd at curUser.next, SpiritBow.java:455)");
					}
					curUser->next();
				} else {
					// Java (:456-465).
					if (user_->buff(kLethalMomentumTrackerName) != nullptr) {
						user_->buff(kLethalMomentumTrackerName)->detach();
						user_->next();
					} else {
						user_->spendAndNext(
							arrow_->castDelay(user_.get(), cell_));
					}
					arrow_->bow_->sniperSpecial = false;
					arrow_->flurryCount = -1;
				}

				// Java (:467-470).
				if (arrow_->flurryActor != nullptr) {
					arrow_->flurryActor->next();
					arrow_->flurryActor = nullptr;
				}
			}

		private:
			spd::Ref<SpiritArrow> arrow_;
			spd::Ref<actors::hero::Hero> user_;
			spd::Ref<actors::Char> enemy_;
			int32_t cell_;
		};

		const spd::Ref<SpiritArrow> arrow =
			std::static_pointer_cast<SpiritArrow>(selfRef());
		const spd::Ref<actors::hero::Hero> userRef =
			std::static_pointer_cast<actors::hero::Hero>(
				user->shared_from_this());
		const spd::Ref<actors::Char> enemyRef = enemy->shared_from_this();

		// Java: user.sprite.zap(cell);
		//         ((MissileSprite) user.sprite.parent.recycle(...)).reset(...)
		if (user->sprite != nullptr) {
			user->sprite->zap(cell);
			if (user->sprite->parent != nullptr) {
				actors::sprites::MissileSprite& missile =
					actors::sprites::MissileSprite::obtain(
						*user->sprite->parent);
				missile.reset(
					user->sprite, cell, this,
					spd::makeRef<FlurryCallback>(arrow, userRef, enemyRef,
					                             cell));
			}
		} else {
			// Headless: the animation is instantaneous, so the callback body
			// runs directly (the MasterThievesArmband convention).
			FlurryCallback(arrow, userRef, enemyRef, cell).call();
		}
	} else {
		if (user->hasTalent(actors::hero::Talent::SEER_SHOT) &&
		    user->buff(kSeerShotCooldownName) == nullptr) {
			const int32_t shotPos = throwPos(user, dst);
			if (actors::Actor::findChar(shotPos) == nullptr) {
				// Java (:479-485).
				const spd::Ref<actors::Char> userRef =
					enchantments::refOf(*user);
				const spd::Ref<actors::buffs::RevealedArea> a =
					actors::buffs::Buff::affect<actors::buffs::RevealedArea>(
						userRef, kRevealedAreaName,
						5.0f * static_cast<float>(user->pointsInTalent(
						           actors::hero::Talent::SEER_SHOT)));
				a->depth = Dungeon::depth;
				a->branch = Dungeon::branch;
				a->pos = shotPos;
				actors::buffs::Buff::affect<actors::hero::talent::SeerShotCooldown>(
					userRef, kSeerShotCooldownName, 20.0f);
			}
		}
		MissileWeapon::cast(user, dst);
	}
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* SpiritBow::javaClassName() const {
	return kName;
}

const messages::MessageClass* SpiritBow::staticMessageClass() {
	static const messages::MessageClass kSpiritBowClass{
		kName, Weapon::staticMessageClass()};
	return &kSpiritBowClass;
}

const messages::MessageClass* SpiritBow::messageClass() const {
	return staticMessageClass();
}

bool SpiritBow::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Weapon::isInstanceOf(javaClassName);
}

const char* SpiritBow::SpiritArrow::javaClassName() const {
	return kArrowName;
}

const messages::MessageClass* SpiritBow::SpiritArrow::staticMessageClass() {
	static const messages::MessageClass kSpiritArrowClass{
		kArrowName, missiles::MissileWeapon::staticMessageClass()};
	return &kSpiritArrowClass;
}

const messages::MessageClass* SpiritBow::SpiritArrow::messageClass() const {
	return staticMessageClass();
}

bool SpiritBow::SpiritArrow::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kArrowName) == 0 ||
	       missiles::MissileWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py). SpiritArrow is a
// non-static inner class, which Java's own Bundle refuses to restore, so it is
// deliberately not registered.
namespace {

const bool kRegisteredSpiritBow = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.SpiritBow",
	SpiritBow);

}  // namespace

}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
