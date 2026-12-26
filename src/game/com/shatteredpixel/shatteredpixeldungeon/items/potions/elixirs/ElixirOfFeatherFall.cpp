// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// elixirs.ElixirOfFeatherFall (SPN v4.0.3), implementation.
// ElixirOfFeatherFall.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/elixirs/ElixirOfFeatherFall.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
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
	"ElixirOfFeatherFall";
const char* const kFeatherBuff =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs."
	"ElixirOfFeatherFall$FeatherBuff";

// Buff statics take a Ref<Char> because Char is Ref-owned; an unmanaged Char
// refuses first (the PotionOfHealing.cpp convention).
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"ElixirOfFeatherFall: %s has no shared owner, so the Buff statics "
			"cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java's instance initializer (:37-41).
ElixirOfFeatherFall::ElixirOfFeatherFall() {
	image_ = sprites::ItemSpriteSheet::ELIXIR_FEATHER;
	// image = ItemSpriteSheet.ELIXIR_FEATHER -- unported asset id.
	// Java: talentChance = 1/(float)Recipe.OUT_QUANTITY; the Recipe subtree is
	// skipped (items.Recipe unported) and OUT_QUANTITY is 1, so this is 1f --
	// also Potion's default, assigned anyway so the Java line stays visible.
	talentChance = 1.0f;
}

// Java (:43-49).
void ElixirOfFeatherFall::apply(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ElixirOfFeatherFall::apply: hero is null (Java NPE'd at hero.pos, "
			"ElixirOfFeatherFall.java:47)");
	}
	actors::buffs::Buff::append<FeatherBuff>(refOf(*hero), kFeatherBuff,
	                                         FeatherBuff::DURATION);

	// Java (:47): hero.sprite.emitter().burst( Speck.factory(Speck.JET), 20 )
	// -- particles.
	// Java (:48).
	utils::GLog::p(messages::Messages::get(messageClass(), "light"));
}

const char* ElixirOfFeatherFall::javaClassName() const {
	return kName;
}

const messages::MessageClass* ElixirOfFeatherFall::staticMessageClass() {
	static const messages::MessageClass kElixirClass{
		kName, Elixir::staticMessageClass()};
	return &kElixirClass;
}

const messages::MessageClass* ElixirOfFeatherFall::messageClass() const {
	return staticMessageClass();
}

bool ElixirOfFeatherFall::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Elixir::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// FeatherBuff (:51-80).
// ---------------------------------------------------------------------------

// Java's instance initializer (:53-55).
ElixirOfFeatherFall::FeatherBuff::FeatherBuff() {
	type = buffType::POSITIVE;
}

// Java (:57-62).
void ElixirOfFeatherFall::FeatherBuff::processFall() {
	spend(-10.0f);
	if (cooldown() <= 0.0f) {
		detach();
	}
}

// Java (:66-69).
int32_t ElixirOfFeatherFall::FeatherBuff::icon() {
	return ui::BuffIndicator::LEVITATION;
}

// Java (:71-74): icon.hardlight(1f, 2f, 1.25f). noosa Image is ported.
void ElixirOfFeatherFall::FeatherBuff::tintIcon(watabou::noosa::Image& icon) {
	icon.hardlight(1.0f, 2.0f, 1.25f);
}

// Java (:76-79).
float ElixirOfFeatherFall::FeatherBuff::iconFadePercent() {
	return spd::Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

const char* ElixirOfFeatherFall::FeatherBuff::javaClassName() const {
	return kFeatherBuff;
}

const messages::MessageClass*
ElixirOfFeatherFall::FeatherBuff::messageClass() const {
	// Own binary name first, then the parent's chain -- the Haste.cpp idiom.
	static const messages::MessageClass kFeatherBuffClass{
		kFeatherBuff, actors::buffs::FlavourBuff::messageClass()};
	return &kFeatherBuffClass;
}

bool ElixirOfFeatherFall::FeatherBuff::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kFeatherBuff) == 0 ||
	       actors::buffs::FlavourBuff::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegisteredElixir = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs."
	"ElixirOfFeatherFall",
	ElixirOfFeatherFall);
const bool kRegisteredFeatherBuff = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs."
	"ElixirOfFeatherFall$FeatherBuff",
	ElixirOfFeatherFall::FeatherBuff);

}  // namespace

}  // namespace elixirs
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
