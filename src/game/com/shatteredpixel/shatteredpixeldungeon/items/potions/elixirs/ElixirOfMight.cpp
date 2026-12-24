// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// elixirs.ElixirOfMight (SPN v4.0.3), implementation. ElixirOfMight.h owns the
// port's scope and the reduction list.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/elixirs/ElixirOfMight.h"

#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {
namespace elixirs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs."
	"ElixirOfMight";
const char* const kHTBoost =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs."
	"ElixirOfMight$HTBoost";

// Java: private static String LEFT = "left"; (:136)
const char* const LEFT = "left";

// Buff statics take a Ref<Char> because Char is Ref-owned; an unmanaged Char
// refuses first (the PotionOfHealing.cpp convention).
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"ElixirOfMight: %s has no shared owner, so the Buff statics "
			"cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java's instance initializer (:40-46).
ElixirOfMight::ElixirOfMight() {
	image_ = sprites::ItemSpriteSheet::ELIXIR_MIGHT;
	// image = ItemSpriteSheet.ELIXIR_MIGHT -- unported asset id.
	unique = true;
	talentFactor = 2.0f;
}

// Java (:48-64).
void ElixirOfMight::apply(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ElixirOfMight::apply: hero is null (Java NPE'd at hero.STR, "
			"ElixirOfMight.java:52)");
	}

	// Java (:50): identify();
	identify(true);

	// Java (:52): hero.STR++; (the port's field is STR_, Hero.h).
	hero->STR_++;

	// Java (:53): hero.sprite.showStatusWithIcon(CharSprite.POSITIVE, "1",
	// FloatingText.STRENGTH);
	if (hero->sprite != nullptr) {
		hero->sprite->showStatusWithIcon(
			actors::sprites::CharSprite::POSITIVE, spd::String("1"),
			effects::FloatingText::STRENGTH);
	}

	// Java (:55-57), verbatim: affect().reset(), then affect again and reset.
	actors::buffs::Buff::affect<HTBoost>(refOf(*hero), kHTBoost)->reset();
	const spd::Ref<HTBoost> boost =
		actors::buffs::Buff::affect<HTBoost>(refOf(*hero), kHTBoost);
	boost->reset();

	// Java (:59): hero.updateHT(true). Hero::updateHT is ported (RingOfMight's
	// multiplier and the HTBoost buff are real classes).
	hero->updateHT(true);

	// Java (:60): GLog.p( Messages.get(this, "msg", hero.STR()) ).
	utils::GLog::p(messages::Messages::get(messageClass(), "msg",
	                                     hero->STR()));

	// Java (:62-63).
	Badges::validateStrengthAttained();
	Badges::validateDuelistUnlock();
}

// Java (:66-68).
spd::String ElixirOfMight::desc() {
	const int32_t ht = Dungeon::hero != nullptr ? Dungeon::hero->HT : 20;
	return messages::Messages::get(messageClass(), "desc",
	                               HTBoost::boost(ht));
}

const char* ElixirOfMight::javaClassName() const {
	return kName;
}

const messages::MessageClass* ElixirOfMight::staticMessageClass() {
	static const messages::MessageClass kElixirClass{
		kName, Elixir::staticMessageClass()};
	return &kElixirClass;
}

const messages::MessageClass* ElixirOfMight::messageClass() const {
	return staticMessageClass();
}

bool ElixirOfMight::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Elixir::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// HTBoost (:84-149).
// ---------------------------------------------------------------------------

// Java's instance initializer (:86-88).
ElixirOfMight::HTBoost::HTBoost() {
	type = buffType::POSITIVE;
}

// Java (:92-94).
void ElixirOfMight::HTBoost::reset() {
	left = 5;
}

// Java (:96-98).
int32_t ElixirOfMight::HTBoost::boost() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"HTBoost::boost: target is null (Java NPE'd at ((Hero)target).lvl, "
			"ElixirOfMight.java:97)");
	}
	actors::hero::Hero* const hero = target->asHero();
	if (hero == nullptr) {
		spd::throwJavaException(
			"ClassCastException",
			"HTBoost::boost: target is not a Hero (Java cast (Hero)target, "
			"ElixirOfMight.java:97)");
	}
	return spd::Math::round(
		static_cast<float>(left * boost(15 + 5 * hero->lvl)) / 5.0f);
}

// Java (:100-102).
int32_t ElixirOfMight::HTBoost::boost(int32_t HT) {
	return spd::Math::round(4.0f + static_cast<float>(HT) / 20.0f);
}

// Java (:104-109).
void ElixirOfMight::HTBoost::onLevelUp() {
	left--;
	if (left <= 0) {
		detach();
	}
}

// Java (:111-114).
int32_t ElixirOfMight::HTBoost::icon() {
	return ui::BuffIndicator::HEALING;
}

// Java (:116-119): icon.hardlight(1f, 0.5f, 0f). noosa Image is ported.
void ElixirOfMight::HTBoost::tintIcon(watabou::noosa::Image& icon) {
	icon.hardlight(1.0f, 0.5f, 0.0f);
}

// Java (:121-124).
float ElixirOfMight::HTBoost::iconFadePercent() {
	return (5.0f - static_cast<float>(left)) / 5.0f;
}

// Java (:126-129).
spd::String ElixirOfMight::HTBoost::iconTextDisplay() {
	return spd::String(std::to_string(left));
}

// Java (:131-134).
spd::String ElixirOfMight::HTBoost::desc() {
	return messages::Messages::get(messageClass(), "desc", boost(), left);
}

// Java (:138-142).
void ElixirOfMight::HTBoost::storeInBundle(spd::Bundle& bundle) const {
	actors::buffs::Buff::storeInBundle(bundle);
	bundle.putInt(LEFT, left);
}

// Java (:144-148).
void ElixirOfMight::HTBoost::restoreFromBundle(spd::Bundle& bundle) {
	actors::buffs::Buff::restoreFromBundle(bundle);
	left = bundle.getInt(LEFT);
}

const char* ElixirOfMight::HTBoost::javaClassName() const {
	return kHTBoost;
}

const messages::MessageClass* ElixirOfMight::HTBoost::messageClass() const {
	// Own binary name first, then the parent's chain -- the Haste.cpp idiom.
	static const messages::MessageClass kHTBoostClass{
		kHTBoost, actors::buffs::Buff::messageClass()};
	return &kHTBoostClass;
}

bool ElixirOfMight::HTBoost::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kHTBoost) == 0 ||
	       actors::buffs::Buff::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegisteredElixir = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs."
	"ElixirOfMight",
	ElixirOfMight);
const bool kRegisteredHTBoost = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs."
	"ElixirOfMight$HTBoost",
	ElixirOfMight::HTBoost);

}  // namespace

}  // namespace elixirs
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
