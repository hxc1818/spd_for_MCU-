// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Camouflage
// (SPN v4.0.3), implementation. Camouflage.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Camouflage.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace armor {
namespace glyphs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Camouflage";
const char* const kInvisibility =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Invisibility";

// Java dereferences Dungeon.level directly (NPE when null); keep that failure
// loud instead of an out-of-bounds read.
levels::Level& levelOrThrow(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java array access throws ArrayIndexOutOfBoundsException; C++ would be UB.
bool flagAt(const watabou::utils::BoolArray& a, int32_t pos,
            const char* where) {
	if (pos < 0 || static_cast<size_t>(pos) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, pos,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(pos)] != 0;
}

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

// Invisibility is referenced only through the Buff::prolong template and its
// dotted name; the thunk keeps Invisibility.cpp.obj (and its registration) in
// the link. Burning.cpp's kLinkFire pattern.
spd::Ref<actors::buffs::Invisibility> (*volatile const kLinkInvisibility)() =
	[]() { return spd::makeRef<actors::buffs::Invisibility>(); };

}  // namespace

// Java (:36-40): no proc effect, triggers in HighGrass.trample.
int Camouflage::proc(Armor& armor, actors::Char& attacker,
                     actors::Char& defender, int damage) {
	(void)armor;
	(void)attacker;
	(void)defender;
	return damage;
}

// Java (:42-50).
void Camouflage::activate(actors::Char& ch, int level) {
	if (level == -1) {
		return;
	}

	(void)kLinkInvisibility;
	const float duration = static_cast<float>(spd::Math::round(
		(3.0f + static_cast<float>(level) / 2.0f) *
		genericProcChanceMultiplier(ch)));
	actors::buffs::Buff::prolong<actors::buffs::Invisibility>(
		requireCharRef(ch, "Camouflage::activate"), kInvisibility, duration);

	levels::Level& lvl = levelOrThrow("Camouflage::activate");
	// Java: if (Dungeon.level.heroFOV[ch.pos]) Sample.INSTANCE.play(
	//     Assets.Sounds.MELD); -- the read is Java's, the sound is audio-only
	// and Sample is unported.
	const bool inHeroFov = flagAt(lvl.heroFOV, ch.pos, "Camouflage::activate");
	(void)inHeroFov;
}

const char* Camouflage::javaClassName() const {
	return kName;
}

bool Camouflage::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Armor::Glyph::isInstanceOf(javaClassName);
}

const messages::MessageClass* Camouflage::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Armor::Glyph::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Camouflage",
	Camouflage);

}  // namespace

}  // namespace glyphs
}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
