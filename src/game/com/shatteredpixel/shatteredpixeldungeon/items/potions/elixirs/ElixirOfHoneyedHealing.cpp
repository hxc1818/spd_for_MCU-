// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// elixirs.ElixirOfHoneyedHealing (SPN v4.0.3), implementation.
// ElixirOfHoneyedHealing.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/elixirs/ElixirOfHoneyedHealing.h"

#include <cstddef>
#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Hunger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Bee.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHealing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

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
	"ElixirOfHoneyedHealing";
const char* const kHunger =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hunger";
const char* const kBee =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Bee";

// Buff statics take a Ref<Char> because Char is Ref-owned; an unmanaged Char
// refuses first (the PotionOfHealing.cpp convention).
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"ElixirOfHoneyedHealing: %s has no shared owner, so the Buff "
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

// Java indexes boolean[] unchecked; the port refuses out of range.
bool heroFovAt(levels::Level& level, int32_t cell, const char* where) {
	if (cell < 0 || static_cast<std::size_t>(cell) >= level.heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: cell %d, heroFOV length %d", where, cell,
			static_cast<int>(level.heroFOV.size()));
	}
	return level.heroFOV[static_cast<std::size_t>(cell)] != 0;
}

}  // namespace

// Java (:44-50).
ElixirOfHoneyedHealing::ElixirOfHoneyedHealing() {
	image_ = sprites::ItemSpriteSheet::ELIXIR_HONEY;
}

void ElixirOfHoneyedHealing::apply(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ElixirOfHoneyedHealing::apply: hero is null (Java NPE'd at "
			"hero.HT, ElixirOfHoneyedHealing.java:46)");
	}
	PotionOfHealing::cure(*hero);
	PotionOfHealing::heal(*hero);
	// Java (:48): Buff.affect(hero, Hunger.class).satisfy(Hunger.HUNGRY/2f);
	actors::buffs::Buff::affect<actors::buffs::Hunger>(refOf(*hero), kHunger)
		->satisfy(actors::buffs::Hunger::HUNGRY / 2.0f);
	// Java (:49): Talent.onFoodEaten(hero, Hunger.HUNGRY/2f, this);
	actors::hero::talent::onFoodEaten(*hero,
	                                 actors::buffs::Hunger::HUNGRY / 2.0f,
	                                 *this);
}

// Java (:52-68).
void ElixirOfHoneyedHealing::shatter(int32_t cell) {
	splash(cell);

	levels::Level& level = requireLevel("ElixirOfHoneyedHealing::shatter");

	if (heroFovAt(level, cell, "ElixirOfHoneyedHealing::shatter")) {
		// Java (:56): Sample.INSTANCE.play( Assets.Sounds.SHATTER ) -- audio.
	}

	// Java (:59-67).
	actors::Char* const ch = actors::Actor::findChar(cell);
	if (ch != nullptr) {
		PotionOfHealing::cure(*ch);
		PotionOfHealing::heal(*ch);
		// Java: if (ch instanceof Bee && ch.alignment != curUser.alignment)
		// -- the curUser dereference happens only for a Bee, exactly as Java's
		// short-circuit does.
		if (std::strcmp(ch->javaClassName(), kBee) == 0) {
			if (curUser == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"ElixirOfHoneyedHealing::shatter: curUser is null (Java "
					"NPE'd at curUser.alignment, "
					"ElixirOfHoneyedHealing.java:63)");
			}
			if (ch->alignment != curUser->alignment) {
				ch->alignment = actors::Char::Alignment::ALLY;
				static_cast<actors::mobs::Bee*>(ch)->setPotInfo(-1, nullptr);
			}
		}
	}
}

// Java (:70-74): lower than Elixir's, as it is cheaper to make.
int ElixirOfHoneyedHealing::value() {
	return quantity() * 40;
}

// Java (:76-79).
int ElixirOfHoneyedHealing::energyVal() {
	return quantity() * 8;
}

const char* ElixirOfHoneyedHealing::javaClassName() const {
	return kName;
}

const messages::MessageClass* ElixirOfHoneyedHealing::staticMessageClass() {
	static const messages::MessageClass kElixirClass{
		kName, Elixir::staticMessageClass()};
	return &kElixirClass;
}

const messages::MessageClass* ElixirOfHoneyedHealing::messageClass() const {
	return staticMessageClass();
}

bool ElixirOfHoneyedHealing::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Elixir::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs."
	"ElixirOfHoneyedHealing",
	ElixirOfHoneyedHealing);

}  // namespace

}  // namespace elixirs
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
