// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// elixirs.ElixirOfToxicEssence (SPN v4.0.3), implementation.
// ElixirOfToxicEssence.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/elixirs/ElixirOfToxicEssence.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ToxicImbue.h"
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
	"ElixirOfToxicEssence";
const char* const kToxicImbue =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ToxicImbue";

// Buff statics take a Ref<Char> because Char is Ref-owned; an unmanaged Char
// refuses first (the PotionOfHealing.cpp convention).
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"ElixirOfToxicEssence: %s has no shared owner, so the Buff statics "
			"cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java (:37-41).
ElixirOfToxicEssence::ElixirOfToxicEssence() {
	image_ = sprites::ItemSpriteSheet::ELIXIR_TOXIC;
}

void ElixirOfToxicEssence::apply(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ElixirOfToxicEssence::apply: hero is null (Java NPE'd at hero.pos, "
			"ElixirOfToxicEssence.java:40)");
	}
	actors::buffs::Buff::affect<actors::buffs::ToxicImbue>(refOf(*hero),
	                                                      kToxicImbue)
		->set(actors::buffs::ToxicImbue::DURATION);
	// Java (:40): hero.sprite.emitter().burst( PoisonParticle.SPLASH, 10 ) --
	// particles.
}

const char* ElixirOfToxicEssence::javaClassName() const {
	return kName;
}

const messages::MessageClass* ElixirOfToxicEssence::staticMessageClass() {
	static const messages::MessageClass kElixirClass{
		kName, Elixir::staticMessageClass()};
	return &kElixirClass;
}

const messages::MessageClass* ElixirOfToxicEssence::messageClass() const {
	return staticMessageClass();
}

bool ElixirOfToxicEssence::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Elixir::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs."
	"ElixirOfToxicEssence",
	ElixirOfToxicEssence);

}  // namespace

}  // namespace elixirs
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
