// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// elixirs.ElixirOfDragonsBlood (SPN v4.0.3), implementation.
// ElixirOfDragonsBlood.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/elixirs/ElixirOfDragonsBlood.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FireImbue.h"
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
	"ElixirOfDragonsBlood";
const char* const kFireImbue =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.FireImbue";

// Buff statics take a Ref<Char> because Char is Ref-owned; an unmanaged Char
// refuses first (the PotionOfHealing.cpp convention).
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"ElixirOfDragonsBlood: %s has no shared owner, so the Buff statics "
			"cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java (:39-44).
ElixirOfDragonsBlood::ElixirOfDragonsBlood() {
	image_ = sprites::ItemSpriteSheet::ELIXIR_DRAGON;
}

void ElixirOfDragonsBlood::apply(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ElixirOfDragonsBlood::apply: hero is null (Java NPE'd at "
			"hero.pos, ElixirOfDragonsBlood.java:43)");
	}
	actors::buffs::Buff::affect<actors::buffs::FireImbue>(refOf(*hero),
	                                                      kFireImbue)
		->set(actors::buffs::FireImbue::DURATION);
	// Java (:42): Sample.INSTANCE.play( Assets.Sounds.BURNING ) -- audio.
	// Java (:43): hero.sprite.emitter().burst( FlameParticle.FACTORY, 10 ) --
	// particles.
}

const char* ElixirOfDragonsBlood::javaClassName() const {
	return kName;
}

const messages::MessageClass* ElixirOfDragonsBlood::staticMessageClass() {
	static const messages::MessageClass kElixirClass{
		kName, Elixir::staticMessageClass()};
	return &kElixirClass;
}

const messages::MessageClass* ElixirOfDragonsBlood::messageClass() const {
	return staticMessageClass();
}

bool ElixirOfDragonsBlood::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Elixir::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs."
	"ElixirOfDragonsBlood",
	ElixirOfDragonsBlood);

}  // namespace

}  // namespace elixirs
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
