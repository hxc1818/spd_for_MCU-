// SPD-MCU -- port of ...items.armor.curses.Bulk. See Bulk.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Bulk.h"

#include <cstddef>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ShadowParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/GlyphCurseSupport.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/watabou/noosa/particles/Emitter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace armor {
namespace curses {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses.Bulk";

// Java dereferences Dungeon.level directly (map): a null level is its NPE.
levels::Level& levelOrThrow(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

}  // namespace

// Java: @Override public int proc(Armor armor, Char attacker, Char defender,
// int damage) (:36-39) -- no proc effect, triggers in Char.speed().
int Bulk::proc(Armor& armor, actors::Char& attacker, actors::Char& defender,
               int damage) {
	(void)armor;
	(void)attacker;
	(void)defender;
	return damage;
}

// Java: public static float speedBoost(Char owner, int level) (:42-52).
// "more of a reduction really" -- the Java comment.
float Bulk::speedBoost(actors::Char& owner, int level) {
	// Java short-circuits `level == -1 ||` before touching Dungeon.level.
	if (level == -1) {
		return 1.0f;
	}
	levels::Level& lvl = levelOrThrow("Bulk::speedBoost");
	if (lvl.map[static_cast<size_t>(owner.pos)] != levels::Terrain::DOOR &&
	    lvl.map[static_cast<size_t>(owner.pos)] !=
	        levels::Terrain::OPEN_DOOR) {
		return 1.0f;
	}

	// Java: if (owner.sprite != null)
	//           owner.sprite.emitter().startDelayed(ShadowParticle.UP, 0.02f, 5, 0.05f);
	// sprite is a nullable C++ pointer (Java would NPE); emitter() is null
	// without a live GameScene emitter pool, so the start is skipped instead
	// of dereferencing it.
	if (owner.sprite != nullptr) {
		if (watabou::noosa::particles::Emitter* const emitter =
		        owner.sprite->emitter()) {
			emitter->startDelayed(effects::particles::ShadowParticle::UP,
			                      0.02f, 5, 0.05f);
		}
	}

	return (1.0f / 3.0f) * support::procChanceMultiplier(owner);
}

// Java: @Override public boolean curse() (:59-62).
bool Bulk::curse() {
	return true;
}

const char* Bulk::javaClassName() const {
	return kName;
}

const messages::MessageClass* Bulk::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, support::glyphMessageClass()};
	return &kChain;
}

const messages::MessageClass* Bulk::messageClass() const {
	return staticMessageClass();
}

bool Bulk::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Armor::Glyph::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses.Bulk", Bulk);

}  // namespace

}  // namespace curses
}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
