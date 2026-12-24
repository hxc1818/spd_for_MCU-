// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.food.Pasty
// (SPN v4.0.3), implementation. Pasty.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/Pasty.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ArtifactRecharge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Charm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRecharging.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TargetHealthIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/Holiday.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace food {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.Pasty";
const char* const kFishLeftoverName =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.Pasty$FishLeftover";
const char* const kCharmName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Charm";
const char* const kBarrierName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Barrier";
const char* const kPotionOfExperience =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfExperience";
const char* const kWandCharger =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand$Charger";

}  // namespace

// Java (:47-53). reset() only picks a Holiday sprite id; energy and bones are
// the real initializer data.
Pasty::Pasty() {
	reset();
	energy = Food::STARVING;
	bones = true;
}

// Java (:55-90).
void Pasty::reset() {
	Food::reset();
	switch (utils::Holiday::getCurrentHoliday()) {
		case utils::Holiday::Type::NONE:
		default:
			image_ = sprites::ItemSpriteSheet::PASTY;
			break;
		case utils::Holiday::Type::LUNAR_NEW_YEAR:
			image_ = sprites::ItemSpriteSheet::STEAMED_FISH;
			break;
		case utils::Holiday::Type::APRIL_FOOLS:
			image_ = sprites::ItemSpriteSheet::CHOC_AMULET;
			break;
		case utils::Holiday::Type::EASTER:
			image_ = sprites::ItemSpriteSheet::EASTER_EGG;
			break;
		case utils::Holiday::Type::PRIDE:
			image_ = sprites::ItemSpriteSheet::RAINBOW_POTION;
			break;
		case utils::Holiday::Type::SHATTEREDPD_BIRTHDAY:
			image_ = sprites::ItemSpriteSheet::SHATTERED_CAKE;
			break;
		case utils::Holiday::Type::HALLOWEEN:
			image_ = sprites::ItemSpriteSheet::PUMPKIN_PIE;
			break;
		case utils::Holiday::Type::PD_BIRTHDAY:
			image_ = sprites::ItemSpriteSheet::VANILLA_CAKE;
			break;
		case utils::Holiday::Type::WINTER_HOLIDAYS:
			image_ = sprites::ItemSpriteSheet::CANDY_CANE;
			break;
		case utils::Holiday::Type::NEW_YEARS:
			image_ = sprites::ItemSpriteSheet::SPARKLING_POTION;
			break;
	}
}

// Java (:92-101). PRIDE/NEW_YEARS play Assets.Sounds.DRINK, otherwise super.
// Both are unported sound assets, so Food's stub is the whole port.
void Pasty::eatSFX() {
	Food::eatSFX();
}

// Java (:103-172).
void Pasty::satisfy(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Pasty::satisfy: hero is null (Java NPE'd at hero.belongings, "
			"Pasty.java:110)");
	}

	if (utils::Holiday::getCurrentHoliday() ==
	    utils::Holiday::Type::LUNAR_NEW_YEAR) {
		// Main item only clears 300 hunger on lunar new year...
		energy = Food::HUNGRY;
	}

	Food::satisfy(hero);

	switch (utils::Holiday::getCurrentHoliday()) {
		default:
			break;  // do nothing extra
		case utils::Holiday::Type::LUNAR_NEW_YEAR: {
			// ...but it also awards an extra item that restores 150 hunger.
			const spd::Ref<FishLeftover> left = spd::makeRef<FishLeftover>();
			if (!left->collect()) {
				if (Dungeon::level == nullptr) {
					spd::throwJavaException(
						"NullPointerException",
						"Pasty::satisfy: Dungeon.level is null (Java NPE'd "
						"at Dungeon.level.drop, Pasty.java:119)");
				}
				// Java: Dungeon.level.drop(left, hero.pos).sprite.drop();
				// -- the heap is real, the sprite drop is visual.
				Dungeon::level->drop(left, hero->pos);
			}
			break;
		}
		case utils::Holiday::Type::APRIL_FOOLS:
			// Java: Sample.INSTANCE.play(Assets.Sounds.MIMIC); -- audio, then
			// FALLS THROUGH to EASTER (no break in Java).
			[[fallthrough]];
		case utils::Holiday::Type::EASTER:
			actors::buffs::ArtifactRecharge::chargeArtifacts(*hero, 2.0f);
			items::scrolls::ScrollOfRecharging::charge(*hero);
			break;
		case utils::Holiday::Type::PRIDE: {
			actors::Char* target = nullptr;

			// Charms an adjacent non-boss enemy, prioritizing the one the
			// hero is focusing on.
			for (const spd::Ref<actors::Actor>& a :
			     actors::Actor::chars()) {
				actors::Char* const ch = a->asChar();
				if (ch != nullptr &&
				    !ch->properties().contains(
				        actors::Char::Property::BOSS) &&
				    !ch->properties().contains(
				        actors::Char::Property::MINIBOSS) &&
				    ch->alignment == actors::Char::Alignment::ENEMY &&
				    Dungeon::level != nullptr &&
				    Dungeon::level->adjacent(hero->pos, ch->pos)) {
					if (target == nullptr ||
					    (ui::TargetHealthIndicator::instance != nullptr &&
					     ch == ui::TargetHealthIndicator::instance
					              ->target())) {
						target = ch;
					}
				}
			}

			if (target != nullptr) {
				const spd::Ref<actors::Char> targetRef =
					target->weak_from_this().lock();
				if (!targetRef) {
					spd::throwJavaException(
						"IllegalStateException",
						"Pasty::satisfy: %s has no shared owner, so "
						"Buff::affect cannot take it (Java's GC reference "
						"always existed)",
						target->javaClassName());
				}
				actors::buffs::Buff::affect<actors::buffs::Charm>(
					targetRef, kCharmName, 5.0f)
					->object = hero->id();
			}
			// Java: hero.sprite.emitter().burst(RainbowParticle.BURST, 15);
			// -- visual.
			break;
		}
		case utils::Holiday::Type::SHATTEREDPD_BIRTHDAY:
		case utils::Holiday::Type::PD_BIRTHDAY: {
			// Gives 10% of level in exp, min of 2.
			const int32_t expToGive = Math::max(2, hero->maxExp() / 10);
			// Java: hero.sprite.showStatusWithIcon(...) -- visual.
			hero->earnExp(expToGive, kPotionOfExperience);
			break;
		}
		case utils::Holiday::Type::HALLOWEEN: {
			// Heals for 5% max hp, min of 3.
			const int32_t toHeal = Math::max(3, hero->HT / 20);
			hero->HP = Math::min(hero->HP + toHeal, hero->HT);
			// Java: hero.sprite.showStatusWithIcon(...) -- visual.
			break;
		}
		case utils::Holiday::Type::WINTER_HOLIDAYS:
			// Java (:161-164): hero.belongings.charge(0.5f) -- 2 turns worth --
			// then ScrollOfRecharging.charge(hero). Belongings' Java body only
			// calls gainCharge() on every attached Wand.Charger.
			for (const spd::Ref<actors::buffs::Buff>& buff :
			     hero->buffs(kWandCharger)) {
				static_cast<wands::Wand::Charger&>(*buff).gainCharge(0.5f);
			}
			scrolls::ScrollOfRecharging::charge(*hero);
			break;
		case utils::Holiday::Type::NEW_YEARS: {
			// Shields for 10% of max hp, min of 5.
			const int32_t toShield = Math::max(5, hero->HT / 10);
			const spd::Ref<actors::Char> heroRef =
				hero->weak_from_this().lock();
			if (!heroRef) {
				spd::throwJavaException(
					"IllegalStateException",
					"Pasty::satisfy: the hero has no shared owner, so "
					"Buff::affect cannot take it");
			}
			actors::buffs::Buff::affect<actors::buffs::Barrier>(
				heroRef, kBarrierName)
				->setShield(toShield);
			// Java: hero.sprite.showStatusWithIcon(...) -- visual.
			break;
		}
	}
}

// Java (:174-198).
spd::String Pasty::name() {
	switch (utils::Holiday::getCurrentHoliday()) {
		case utils::Holiday::Type::NONE:
		default:
			return Food::name();
		case utils::Holiday::Type::LUNAR_NEW_YEAR:
			return messages::Messages::get(messageClass(), "fish_name");
		case utils::Holiday::Type::APRIL_FOOLS:
			return messages::Messages::get(messageClass(), "amulet_name");
		case utils::Holiday::Type::EASTER:
			return messages::Messages::get(messageClass(), "egg_name");
		case utils::Holiday::Type::PRIDE:
			return messages::Messages::get(messageClass(), "rainbow_name");
		case utils::Holiday::Type::SHATTEREDPD_BIRTHDAY:
			return messages::Messages::get(messageClass(),
			                               "shattered_name");
		case utils::Holiday::Type::HALLOWEEN:
			return messages::Messages::get(messageClass(), "pie_name");
		case utils::Holiday::Type::PD_BIRTHDAY:
			return messages::Messages::get(messageClass(), "vanilla_name");
		case utils::Holiday::Type::WINTER_HOLIDAYS:
			return messages::Messages::get(messageClass(), "cane_name");
		case utils::Holiday::Type::NEW_YEARS:
			return messages::Messages::get(messageClass(),
			                               "sparkling_name");
	}
}

// Java (:200-224).
spd::String Pasty::desc() {
	switch (utils::Holiday::getCurrentHoliday()) {
		case utils::Holiday::Type::NONE:
		default:
			return Food::desc();
		case utils::Holiday::Type::LUNAR_NEW_YEAR:
			return messages::Messages::get(messageClass(), "fish_desc");
		case utils::Holiday::Type::APRIL_FOOLS:
			return messages::Messages::get(messageClass(), "amulet_desc");
		case utils::Holiday::Type::EASTER:
			return messages::Messages::get(messageClass(), "egg_desc");
		case utils::Holiday::Type::PRIDE:
			return messages::Messages::get(messageClass(), "rainbow_desc");
		case utils::Holiday::Type::SHATTEREDPD_BIRTHDAY:
			return messages::Messages::get(messageClass(),
			                               "shattered_desc");
		case utils::Holiday::Type::HALLOWEEN:
			return messages::Messages::get(messageClass(), "pie_desc");
		case utils::Holiday::Type::PD_BIRTHDAY:
			return messages::Messages::get(messageClass(), "vanilla_desc");
		case utils::Holiday::Type::WINTER_HOLIDAYS:
			return messages::Messages::get(messageClass(), "cane_desc");
		case utils::Holiday::Type::NEW_YEARS:
			return messages::Messages::get(messageClass(),
			                               "sparkling_desc");
	}
}

// Java (:226-229).
int Pasty::value() {
	return 20 * quantity();
}

// ---------------------------------------------------------------------------
// Pasty.FishLeftover (Java :231-242).
// ---------------------------------------------------------------------------

// Java (:233-236). image is an unported asset id (see the header).
Pasty::FishLeftover::FishLeftover() {
	image_ = sprites::ItemSpriteSheet::FISH_LEFTOVER;
	energy = Food::HUNGRY / 2.0f;
}

// Java (:238-241).
int Pasty::FishLeftover::value() {
	return 10 * quantity();
}

const char* Pasty::FishLeftover::javaClassName() const {
	return kFishLeftoverName;
}

const messages::MessageClass* Pasty::FishLeftover::staticMessageClass() {
	static const messages::MessageClass kFishLeftoverClass{
		kFishLeftoverName, Food::staticMessageClass()};
	return &kFishLeftoverClass;
}

const messages::MessageClass* Pasty::FishLeftover::messageClass() const {
	return staticMessageClass();
}

bool Pasty::FishLeftover::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kFishLeftoverName) == 0 ||
	       Food::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Pasty::javaClassName() const {
	return kName;
}

const messages::MessageClass* Pasty::staticMessageClass() {
	static const messages::MessageClass kPastyClass{
		kName, Food::staticMessageClass()};
	return &kPastyClass;
}

const messages::MessageClass* Pasty::messageClass() const {
	return staticMessageClass();
}

bool Pasty::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Food::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegisteredPasty = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.food.Pasty", Pasty);

const bool kRegisteredFishLeftover = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.food.Pasty$FishLeftover",
	Pasty::FishLeftover);

}  // namespace

}  // namespace food
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
