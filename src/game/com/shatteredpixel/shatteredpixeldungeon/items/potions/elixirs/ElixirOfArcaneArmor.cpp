// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// elixirs.ElixirOfArcaneArmor (SPN v4.0.3), implementation.
// ElixirOfArcaneArmor.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/elixirs/ElixirOfArcaneArmor.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ArcaneArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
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
	"ElixirOfArcaneArmor";
const char* const kArcaneArmor =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ArcaneArmor";

// Buff statics take a Ref<Char> because Char is Ref-owned; an unmanaged Char
// refuses first (the PotionOfHealing.cpp convention).
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"ElixirOfArcaneArmor: %s has no shared owner, so the Buff statics "
			"cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java (:41-44).
ElixirOfArcaneArmor::ElixirOfArcaneArmor() {
	image_ = sprites::ItemSpriteSheet::ELIXIR_ARCANE;
}

void ElixirOfArcaneArmor::apply(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ElixirOfArcaneArmor::apply: hero is null (Java NPE'd at hero.lvl, "
			"ElixirOfArcaneArmor.java:43)");
	}
	actors::buffs::Buff::affect<actors::buffs::ArcaneArmor>(refOf(*hero),
	                                                        kArcaneArmor)
		->set(5 + hero->lvl / 2, 80);
}

const char* ElixirOfArcaneArmor::javaClassName() const {
	return kName;
}

const messages::MessageClass* ElixirOfArcaneArmor::staticMessageClass() {
	static const messages::MessageClass kElixirClass{
		kName, Elixir::staticMessageClass()};
	return &kElixirClass;
}

const messages::MessageClass* ElixirOfArcaneArmor::messageClass() const {
	return staticMessageClass();
}

bool ElixirOfArcaneArmor::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Elixir::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs."
	"ElixirOfArcaneArmor",
	ElixirOfArcaneArmor);

}  // namespace

}  // namespace elixirs
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
