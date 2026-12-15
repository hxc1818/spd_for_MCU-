// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Swiftness
// (SPN v4.0.3), implementation. Swiftness.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Swiftness.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/PathFinder.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Swiftness";

levels::Level& levelOrThrow(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java array access throws ArrayIndexOutOfBoundsException; C++ would be UB.
// PathFinder.distance is sized by buildDistanceMap to the passable array.
int32_t distanceAt(int32_t pos, const char* where) {
	const std::vector<int32_t>& dist =
		watabou::utils::PathFinder::distance;
	if (pos < 0 || static_cast<size_t>(pos) >= dist.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, pos,
		                        static_cast<int>(dist.size()));
	}
	return dist[static_cast<size_t>(pos)];
}

}  // namespace

// Java (:38-42): no proc effect, triggers in Char.speed().
int Swiftness::proc(Armor& armor, actors::Char& attacker,
                    actors::Char& defender, int damage) {
	(void)armor;
	(void)attacker;
	(void)defender;
	return damage;
}

// Java (:44-71).
float Swiftness::speedBoost(actors::Char& owner, int level) {
	if (level == -1) {
		return 1.0f;
	}

	bool enemyNear = false;
	// An enemy counts as 'near' if they are within a 3-tile passable path of
	// the hero. Yes this does mean that things like visible trap tiles and
	// chasms count as walls.
	levels::Level& lvl = levelOrThrow("Swiftness::speedBoost");
	watabou::utils::PathFinder::buildDistanceMap(owner.pos, lvl.passable, 3);
	for (const spd::Ref<actors::Actor>& a : actors::Actor::chars()) {
		actors::Char* const ch = a->asChar();
		if (ch == nullptr) {
			continue;
		}
		if (ch->alignment == actors::Char::Alignment::ENEMY &&
		    distanceAt(ch->pos, "Swiftness::speedBoost") !=
		        spd::Integer::MAX_VALUE) {
			enemyNear = true;
		}
	}
	if (enemyNear) {
		return 1.0f;
	}

	// Java: if (owner.sprite != null && owner.sprite.visible) { ...
	// emitter().startDelayed(Speck.YELLOW_LIGHT, ...); } -- the sprite and
	// particle layers are unported; Sprite::visible cannot be read.
	if (owner.sprite != nullptr) {
		unportedMethod("Swiftness::speedBoost", "CharSprite and Speck");
	}
	return (1.2f + 0.04f * static_cast<float>(level)) *
	       genericProcChanceMultiplier(owner);
}

const char* Swiftness::javaClassName() const {
	return kName;
}

bool Swiftness::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Armor::Glyph::isInstanceOf(javaClassName);
}

const messages::MessageClass* Swiftness::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Armor::Glyph::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Swiftness",
	Swiftness);

}  // namespace

}  // namespace glyphs
}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
