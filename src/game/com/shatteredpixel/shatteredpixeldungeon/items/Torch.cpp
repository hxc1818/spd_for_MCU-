// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.Torch
// (SPN v4.0.3), implementation. Torch.h owns the port's scope and the stub
// policy; the bodies cite the Java lines that could drift.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Torch.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Light.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/FlameParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/noosa/particles/Emitter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Torch";
const char* const kLightName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Light";

// Buff::affect takes a Ref<Char> because Char is Ref-owned. A Char without a
// shared owner cannot yield one (shared_from_this would hit bad_weak_ptr and
// terminate), so refuse first -- the GlyphCurseSupport.h/Guard.cpp convention.
spd::Ref<actors::Char> refOf(actors::Char& ch, const char* where) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: %s has no shared owner, so Buff::affect cannot take a "
			"Ref<Char>",
			where, ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java's instance initialiser (:42-48). `image = ItemSpriteSheet.TORCH` is an
// unported asset id (the Dagger policy).
Torch::Torch() {
	image_ = sprites::ItemSpriteSheet::TORCH;
	stackable = true;
	defaultAction_ = spd::String(AC_LIGHT);
}

// Java (:50-55).
spd::ArrayList<spd::String> Torch::actions(actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = Item::actions(hero);
	actions.add(spd::String(AC_LIGHT));
	return actions;
}

// Java (:57-79).
void Torch::execute(actors::hero::Hero* hero, const spd::String& action) {
	Item::execute(hero, action);

	if (action.equals(AC_LIGHT)) {
		if (hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Torch::execute(LIGHT): hero is null (Java NPE'd at "
				"hero.spend, Torch.java:64)");
		}

		hero->spend(TIME_TO_LIGHT);
		hero->busy();

		// Java: hero.sprite.operate(hero.pos); -- the sprite is null only in
		// the headless world.
		if (hero->sprite != nullptr) {
			hero->sprite->operate(hero->pos);
		}

		detach(&hero->belongings.backpack);

		// Java: Catalog.countUse(getClass());
		journal::Catalog::countUse(spd::findClass(javaClassName()));

		actors::buffs::Buff::affect<actors::buffs::Light>(
			refOf(*hero, "Torch::execute"), kLightName,
			actors::buffs::Light::DURATION);

		// Java: Sample.INSTANCE.play(Assets.Sounds.BURNING);
		watabou::noosa::Sample::instance().play(Assets::Sounds::BURNING);
		// Java: Emitter emitter = hero.sprite.centerEmitter();
		//       emitter.start(FlameParticle.FACTORY, 0.2f, 3);
		if (hero->sprite != nullptr) {
			watabou::noosa::particles::Emitter* const emitter =
				hero->sprite->centerEmitter();
			if (emitter != nullptr) {
				emitter->start(effects::particles::FlameParticle::FACTORY, 0.2f,
				               3);
			}
		}
	}
}

// Java (:81-84).
bool Torch::isUpgradable() {
	return false;
}

// Java (:86-89).
bool Torch::isIdentified() {
	return true;
}

// Java (:91-94).
int Torch::value() {
	return 8 * quantity();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Torch::javaClassName() const {
	return kName;
}

const messages::MessageClass* Torch::staticMessageClass() {
	static const messages::MessageClass kTorchClass{
		kName, Item::staticMessageClass()};
	return &kTorchClass;
}

const messages::MessageClass* Torch::messageClass() const {
	return staticMessageClass();
}

bool Torch::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredTorch = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.Torch", Torch);

}  // namespace

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
