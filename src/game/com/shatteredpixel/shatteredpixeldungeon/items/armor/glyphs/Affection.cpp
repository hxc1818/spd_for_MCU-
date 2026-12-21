// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Affection
// (SPN v4.0.3), implementation. Affection.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Affection.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Charm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace armor {
namespace glyphs {

namespace {

using Random = spd::game::com::watabou::utils::Random;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Affection";
const char* const kCharm =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Charm";

// Java's `attacker` is a GC reference; the port's ownership contract makes it
// a Ref (the same helper shape as Burning.cpp/Chill.cpp).
spd::Ref<actors::Char> requireCharRef(actors::Char& ch, const char* where) {
	spd::Ref<actors::Char> ref = ch.weak_from_this().lock();
	if (!ref) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: unmanaged Char (%s); the Java flow needs the shared "
			"reference Java's GC always had",
			where, ch.javaClassName());
	}
	return ref;
}

// Charm is referenced only through the Buff::affect template and its dotted
// name, so this TU would name no out-of-line Charm symbol and a static library
// could drop Charm.cpp.obj (and its SPD_REGISTER_CLASS initializer). The
// never-called thunk keeps it in the link; (void)kLinkCharm in proc() stops
// the optimiser from discarding it. Burning.cpp's kLinkFire pattern.
spd::Ref<actors::buffs::Charm> (*volatile const kLinkCharm)() = []() {
	return spd::makeRef<actors::buffs::Charm>();
};

}  // namespace

// Java (:42-63).
int Affection::proc(Armor& armor, actors::Char& attacker,
                    actors::Char& defender, int damage) {
	const int level = spd::Math::max(0, armor.buffedLvl());

	// lvl 0 - 20%, lvl 1 ~ 27%, lvl 2 ~ 33%.
	const float procChance =
		static_cast<float>(level + 2) / static_cast<float>(level + 10) *
		procChanceMultiplier(defender);
	if (Random::Float() < procChance) {
		(void)kLinkCharm;
		const float powerMulti = spd::Math::max(1.0f, procChance);

		const spd::Ref<actors::buffs::Charm> charm =
			actors::buffs::Buff::affect<actors::buffs::Charm>(
				requireCharRef(attacker, "Affection::proc"), kCharm,
				static_cast<float>(spd::Math::round(
					actors::buffs::Charm::DURATION * powerMulti)));
		charm->object = defender.id();

		// Java: attacker.sprite.centerEmitter().start(
		//           Speck.factory( Speck.HEART ), 0.2f, 5 );
		// sprite is a nullable C++ pointer (Java would NPE); centerEmitter()
		// is null without a live GameScene emitter pool, so the burst is
		// skipped instead of dereferencing it.
		if (attacker.sprite != nullptr) {
			if (watabou::noosa::particles::Emitter* const emitter =
			        attacker.sprite->centerEmitter()) {
				emitter->start(effects::Speck::factory(effects::Speck::HEART),
				               0.2f, 5);
			}
		}
	}

	return damage;
}

const char* Affection::javaClassName() const {
	return kName;
}

bool Affection::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Armor::Glyph::isInstanceOf(javaClassName);
}

const messages::MessageClass* Affection::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Armor::Glyph::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Affection",
	Affection);

}  // namespace

}  // namespace glyphs
}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
