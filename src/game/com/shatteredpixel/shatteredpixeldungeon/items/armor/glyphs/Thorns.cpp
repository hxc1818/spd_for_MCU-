// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Thorns
// (SPN v4.0.3), implementation. Thorns.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Thorns.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Bleeding.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Thorns";
const char* const kBleeding =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bleeding";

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

// Bleeding is referenced only through the Buff::affect template and its
// dotted name; the thunk keeps Bleeding.cpp.obj (and its registration) in the
// link. Burning.cpp's kLinkFire pattern.
spd::Ref<actors::buffs::Bleeding> (*volatile const kLinkBleeding)() = []() {
	return spd::makeRef<actors::buffs::Bleeding>();
};

}  // namespace

// Java (:33-51).
int Thorns::proc(Armor& armor, actors::Char& attacker,
                 actors::Char& defender, int damage) {
	const int level = spd::Math::max(0, armor.buffedLvl());

	// lvl 0 - 16.7%, lvl 1 - 23.1%, lvl 2 - 28.5%.
	const float procChance =
		static_cast<float>(level + 2) / static_cast<float>(level + 12) *
		procChanceMultiplier(defender);
	if (attacker.alignment != defender.alignment &&
	    Random::Float() < procChance) {

		(void)kLinkBleeding;
		const float powerMulti = spd::Math::max(1.0f, procChance);

		const spd::Ref<actors::buffs::Bleeding> bleeding =
			actors::buffs::Buff::affect<actors::buffs::Bleeding>(
				requireCharRef(attacker, "Thorns::proc"), kBleeding);
		bleeding->set(static_cast<float>(spd::Math::round(
			static_cast<float>(4 + level) * powerMulti)));
	}

	return damage;
}

const char* Thorns::javaClassName() const {
	return kName;
}

bool Thorns::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Armor::Glyph::isInstanceOf(javaClassName);
}

const messages::MessageClass* Thorns::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Armor::Glyph::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Thorns",
	Thorns);

}  // namespace

}  // namespace glyphs
}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
