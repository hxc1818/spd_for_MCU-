// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// elixirs.ElixirOfAquaticRejuvenation (SPN v4.0.3), implementation.
// ElixirOfAquaticRejuvenation.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/elixirs/ElixirOfAquaticRejuvenation.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHealing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/utils/GameMath.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {
namespace elixirs {

using spd::game::com::watabou::utils::GameMath;
using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs."
	"ElixirOfAquaticRejuvenation";
const char* const kAquaHealing =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs."
	"ElixirOfAquaticRejuvenation$AquaHealing";

// Java: private static final String LEFT = "left"; (:136)
const char* const LEFT = "left";

// Buff statics take a Ref<Char> because Char is Ref-owned. A Char without a
// shared owner cannot yield one (shared_from_this would terminate), so refuse
// first -- the PotionOfHealing.cpp convention.
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"ElixirOfAquaticRejuvenation: %s has no shared owner, so the Buff "
			"statics cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

// Java dereferences Dungeon.level directly.
levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java indexes boolean[] unchecked; the port refuses out of range instead of
// reading out of bounds.
bool waterAt(levels::Level& level, int32_t cell, const char* where) {
	if (cell < 0 || static_cast<std::size_t>(cell) >= level.water.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: cell %d, water length %d", where, cell,
			static_cast<int>(level.water.size()));
	}
	return level.water[static_cast<std::size_t>(cell)] != 0;
}

}  // namespace

// Java (:50-57).
ElixirOfAquaticRejuvenation::ElixirOfAquaticRejuvenation() {
	image_ = sprites::ItemSpriteSheet::ELIXIR_AQUA;
}

void ElixirOfAquaticRejuvenation::apply(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ElixirOfAquaticRejuvenation::apply: hero is null (Java NPE'd at "
			"hero.HT, ElixirOfAquaticRejuvenation.java:55)");
	}
	if (Dungeon::isChallenged(Challenges::NO_HEALING)) {
		// Java (:53): harms the hero for ~40% of their max HP in poison.
		PotionOfHealing::pharmacophobiaProc(*hero);
	} else {
		// Java (:55): Buff.affect(hero, AquaHealing.class).set(
		//                  Math.round(hero.HT * 1.5f));
		actors::buffs::Buff::affect<AquaHealing>(refOf(*hero), kAquaHealing)
			->set(spd::Math::round(static_cast<float>(hero->HT) * 1.5f));
	}
}

const char* ElixirOfAquaticRejuvenation::javaClassName() const {
	return kName;
}

const messages::MessageClass*
ElixirOfAquaticRejuvenation::staticMessageClass() {
	static const messages::MessageClass kElixirClass{
		kName, Elixir::staticMessageClass()};
	return &kElixirClass;
}

const messages::MessageClass*
ElixirOfAquaticRejuvenation::messageClass() const {
	return staticMessageClass();
}

bool ElixirOfAquaticRejuvenation::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Elixir::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// AquaHealing (:59-150).
// ---------------------------------------------------------------------------

// Java's instance initializer (:61-64).
ElixirOfAquaticRejuvenation::AquaHealing::AquaHealing() {
	type = buffType::POSITIVE;
	announced = true;
}

// Java (:68-70).
void ElixirOfAquaticRejuvenation::AquaHealing::set(int32_t amount) {
	if (amount > left) left = amount;
}

// Java (:72-74): left += duration -- the int field absorbs the float sum with
// Java's truncating narrowing.
void ElixirOfAquaticRejuvenation::AquaHealing::extend(float duration) {
	left = spd::Math::toInt(static_cast<float>(left) + duration);
}

// Java (:76-108).
bool ElixirOfAquaticRejuvenation::AquaHealing::act() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"AquaHealing::act: target is null (Java NPE'd at target.flying, "
			"ElixirOfAquaticRejuvenation.java:79)");
	}

	// Java short-circuits `!target.flying && Dungeon.level.water[...]`, so the
	// level is dereferenced only when the target is not flying.
	if (!target->flying) {
		levels::Level& level = requireLevel("AquaHealing::act");
		if (waterAt(level, target->pos, "AquaHealing::act") &&
		    target->HP < target->HT) {
			// Java: float healAmt = GameMath.gate( 1, target.HT/50f, left );
			float healAmt = GameMath::gate(
				1.0f, static_cast<float>(target->HT) / 50.0f,
				static_cast<float>(left));
			healAmt = spd::Math::min(
				healAmt, static_cast<float>(target->HT - target->HP));
			// Java: if (Random.Float() < (healAmt % 1)) ceil else floor.
			if (Random::Float() < std::fmod(healAmt, 1.0f)) {
				healAmt = spd::Math::ceil(healAmt);
			} else {
				healAmt = spd::Math::floor(healAmt);
			}
			const int32_t healed = spd::Math::toInt(healAmt);
			target->HP += healed;
			left -= healed;

			// Java (:89): target.sprite.showStatusWithIcon(CharSprite.POSITIVE,
			//     Integer.toString((int)healAmt), FloatingText.HEALING);
			if (target->sprite != nullptr) {
				target->sprite->showStatusWithIcon(
					actors::sprites::CharSprite::POSITIVE,
					spd::String(std::to_string(healed).c_str()),
					effects::FloatingText::HEALING);
			}

			if (target->HP >= target->HT) {
				target->HP = target->HT;
				// Java: if (target instanceof Hero)
				//           ((Hero)target).resting = false;
				actors::hero::Hero* const hero = target->asHero();
				if (hero != nullptr) hero->resting = false;
			}
		}
	}

	if (left <= 0) {
		detach();
		// Java (:101-103).
		actors::hero::Hero* const hero = target->asHero();
		if (hero != nullptr) hero->resting = false;
	} else {
		spend(TICK);
	}
	return true;
}

// Java (:110-113).
int32_t ElixirOfAquaticRejuvenation::AquaHealing::icon() {
	return ui::BuffIndicator::HEALING;
}

// Java (:115-118): icon.hardlight(0, 0.75f, 0.75f). noosa Image is ported.
void ElixirOfAquaticRejuvenation::AquaHealing::tintIcon(
	watabou::noosa::Image& icon) {
	icon.hardlight(0.0f, 0.75f, 0.75f);
}

// Java (:120-124).
float ElixirOfAquaticRejuvenation::AquaHealing::iconFadePercent() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"AquaHealing::iconFadePercent: target is null (Java NPE'd at "
			"target.HT, ElixirOfAquaticRejuvenation.java:122)");
	}
	const float max = static_cast<float>(
		spd::Math::round(static_cast<float>(target->HT) * 1.5f));
	return spd::Math::max(0.0f, (max - static_cast<float>(left)) / max);
}

// Java (:126-129).
spd::String ElixirOfAquaticRejuvenation::AquaHealing::iconTextDisplay() {
	return spd::String(std::to_string(left));
}

// Java (:131-134).
spd::String ElixirOfAquaticRejuvenation::AquaHealing::desc() {
	return messages::Messages::get(messageClass(), "desc", left);
}

// Java (:138-142).
void ElixirOfAquaticRejuvenation::AquaHealing::storeInBundle(
	spd::Bundle& bundle) const {
	actors::buffs::Buff::storeInBundle(bundle);
	bundle.putInt(LEFT, left);
}

// Java (:144-149).
void ElixirOfAquaticRejuvenation::AquaHealing::restoreFromBundle(
	spd::Bundle& bundle) {
	actors::buffs::Buff::restoreFromBundle(bundle);
	left = bundle.getInt(LEFT);
}

const char* ElixirOfAquaticRejuvenation::AquaHealing::javaClassName() const {
	return kAquaHealing;
}

const messages::MessageClass*
ElixirOfAquaticRejuvenation::AquaHealing::messageClass() const {
	// Own binary name first, then the parent's chain -- the Haste.cpp idiom.
	static const messages::MessageClass kAquaHealingClass{
		kAquaHealing, actors::buffs::Buff::messageClass()};
	return &kAquaHealingClass;
}

bool ElixirOfAquaticRejuvenation::AquaHealing::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kAquaHealing) == 0 ||
	       actors::buffs::Buff::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegisteredElixir = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs."
	"ElixirOfAquaticRejuvenation",
	ElixirOfAquaticRejuvenation);
const bool kRegisteredAquaHealing = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs."
	"ElixirOfAquaticRejuvenation$AquaHealing",
	ElixirOfAquaticRejuvenation::AquaHealing);

}  // namespace

}  // namespace elixirs
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
