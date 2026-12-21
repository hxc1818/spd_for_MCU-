// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Flow
// (SPN v4.0.3), implementation. Flow.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Flow.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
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

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Flow";
const char* const kFlowTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Flow$"
	"FlowTracker";

levels::Level& levelOrThrow(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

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

}  // namespace

// Java (:38-42): no proc effect, triggers in Char.speed().
int Flow::proc(Armor& armor, actors::Char& attacker, actors::Char& defender,
               int damage) {
	(void)armor;
	(void)attacker;
	(void)defender;
	return damage;
}

// Java (:44-63).
float Flow::speedBoost(actors::Char& owner, int level) {
	if (level == -1) {
		return 1.0f;
	}

	const float duration = static_cast<float>(level + 2) / 4.0f *
	                       genericProcChanceMultiplier(owner);
	levels::Level& lvl = levelOrThrow("Flow::speedBoost");
	// Java reads Dungeon.level.water[owner.pos] in both branches; the array
	// read has no side effects, so one read is the same observation.
	const bool onWater = flagAt(lvl.water, owner.pos, "Flow::speedBoost");
	if (onWater && duration > 0.5f) {
		// Each step is half a turn, so an extra step every 2nd upgrade level
		// essentially, assuming no other speed boosts.
		actors::buffs::Buff::prolong<FlowTracker>(
			requireCharRef(owner, "Flow::speedBoost"), kFlowTracker,
			duration - 0.5f);
	}

	if (onWater || owner.buff(kFlowTracker) != nullptr) {
		// Java: if (owner.sprite != null && owner.sprite.visible){
		//           int particles = 2 + (int) Random.Float(1+level/2f);
		//           owner.sprite.emitter().startDelayed(
		//               Speck.factory(Speck.BLUE_LIGHT), 0.02f, particles, 0.05f);
		//       }
		// The random particle count is drawn exactly when Java draws it --
		// after the visible check, before the emitter lookup -- so an
		// invisible sprite consumes no RNG. emitter() is null without a live
		// GameScene pool.
		if (owner.sprite != nullptr && owner.sprite->visible) {
			const int particles =
				2 + static_cast<int>(watabou::utils::Random::Float(
				        1.0f + static_cast<float>(level) / 2.0f));
			if (watabou::noosa::particles::Emitter* const emitter =
			        owner.sprite->emitter()) {
				emitter->startDelayed(
					effects::Speck::factory(effects::Speck::BLUE_LIGHT), 0.02f,
					particles, 0.05f);
			}
		}
		return 2.0f;
	}

	return 1.0f;
}

const char* Flow::javaClassName() const {
	return kName;
}

bool Flow::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Armor::Glyph::isInstanceOf(javaClassName);
}

const messages::MessageClass* Flow::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Armor::Glyph::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// FlowTracker (:70).
// ---------------------------------------------------------------------------

const char* Flow::FlowTracker::javaClassName() const {
	return kFlowTracker;
}

bool Flow::FlowTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kFlowTracker) == 0 ||
	       actors::buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Flow::FlowTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kFlowTracker, actors::buffs::FlavourBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegisteredFlow = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Flow", Flow);

const bool kRegisteredFlowTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Flow$"
	"FlowTracker",
	Flow::FlowTracker);

}  // namespace

}  // namespace glyphs
}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
