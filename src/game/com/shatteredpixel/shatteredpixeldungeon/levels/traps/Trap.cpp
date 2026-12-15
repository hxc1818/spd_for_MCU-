// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap
// (SPN v4.0.3), implementation. Trap.h owns the scope and the guard notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"

#include <cstddef>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace traps {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap";
const char* const kHazardAssistTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$HazardAssistTracker";

// Java: private static final String POS/VISIBLE/ACTIVE (:134-136). These
// spellings are the save format.
const char* const kPos = "pos";
const char* const kVisible = "visible";
const char* const kActive = "active";

// Java: Messages.get(WndInfoTrap.class, "inactive"). WndInfoTrap is a window
// class and is not ported; only its binary name is needed for the text lookup.
// The baked bundle defines the key on WndInfoTrap itself, so the chain ends
// there (no superclass walk is ever taken for this key).
const messages::MessageClass kWndInfoTrap = {
	"com.shatteredpixel.shatteredpixeldungeon.windows.WndInfoTrap", nullptr};

// Loud refusal for a dependency that has no port yet. Same policy as
// Level.cpp's file-local helper and the registry's unportedClass(): a silent
// skip would act on missing state, which is the undiagnosable failure mode.
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

}  // namespace

// Java: public Trap set(int pos) (:73-76)
Trap& Trap::set(int pos) {
	this->pos = pos;
	return *this;
}

// Java: public Trap reveal() (:78-82)
Trap& Trap::reveal() {
	visible = true;
	// Java: GameScene.updateMap(pos) -- ported; the placeholder tilemap just
	// marks itself dirty when a GameScene exists.
	scenes::GameScene::updateMap(pos);
	return *this;
}

// Java: public Trap hide() (:84-92)
Trap& Trap::hide() {
	if (canBeHidden) {
		visible = false;
		scenes::GameScene::updateMap(pos);
		return *this;
	}
	return reveal();
}

// Java: public void trigger() (:94-105)
void Trap::trigger() {
	if (!active) {
		return;
	}

	Level* const level = Dungeon::level.get();
	if (level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "Trap::trigger: Dungeon.level is null");
	}
	// Java reads Dungeon.level.heroFOV[pos] -- an out-of-range pos is Java's
	// ArrayIndexOutOfBoundsException.
	if (pos < 0 || pos >= level->length()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "Trap::trigger: pos %d, level length %d", pos,
		                        level->length());
	}

	if (level->heroFOV[static_cast<size_t>(pos)] != 0) {
		// Java: Sample.INSTANCE.play(Assets.Sounds.TRAP). Audio only: the
		// sound layer is not ported and carries no headless game state.
	}

	if (disarmedByActivation) {
		disarm();
	}

	// Ported. NOTE: Level::discover() still refuses at its `traps.containsKey`
	// branch (Level.cpp, "Trap::reveal()"), because this batch is forbidden to
	// change Level.cpp. Triggering a trap that is registered in Level::traps
	// therefore aborts there until the Level trap-reveal branch lands.
	level->discover(pos);

	if (Dungeon::hero != nullptr) {
		// Java: Bestiary.setSeen(getClass()); Bestiary.countEncounter(getClass()).
		// The bestiary is the hero's journal and is not ported. With no hero
		// there is no journal to update (the hero-gated policy Mob::destroy
		// documents); with one, the update is real state and refuses loudly.
		unportedMethod("Trap::trigger", "Bestiary");
	}

	activate();
}

// Java: public void disarm() (:109-112)
void Trap::disarm() {
	active = false;
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "Trap::disarm: Dungeon.level is null");
	}
	// Java: Dungeon.level.disarmTrap(pos) -- sets Terrain.INACTIVE_TRAP. It
	// deliberately does NOT remove the trap from Level::traps (Java keeps it).
	Dungeon::level->disarmTrap(pos);
}

// Java: protected int scalingDepth() (:114-119)
int Trap::scalingDepth() {
	// Java: (reclaimed || Dungeon.level.traps.get(pos) != this) ? ...
	// The || SHORT-CIRCUITS: a reclaimed trap never dereferences
	// Dungeon.level. Keeping that exact order matters -- an unconditional null
	// guard would NPE where Java returns Dungeon.scalingDepth().
	if (reclaimed) {
		return Dungeon::scalingDepth();
	}
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Trap::scalingDepth: Dungeon.level is null");
	}
	if (Dungeon::level->traps.get(pos).get() != this) {
		return Dungeon::scalingDepth();
	}
	return Dungeon::depth;
}

// Java: public String name() (:121-123)
spd::String Trap::name() {
	return messages::Messages::get(messageClass(), "name");
}

// Java: public String desc() (:125-132)
spd::String Trap::desc() {
	spd::String desc;
	if (!active) {
		// Java: Messages.get(WndInfoTrap.class, "inactive") + "\n\n".
		desc = desc + messages::Messages::get(&kWndInfoTrap, "inactive") +
		       "\n\n";
	}
	desc = desc + messages::Messages::get(messageClass(), "desc");
	return desc;
}

// Java: restoreFromBundle(Bundle) (:138-145). `active` is restored only when
// the key is present, exactly like Java's bundle.contains guard.
void Trap::restoreFromBundle(spd::Bundle& bundle) {
	pos = bundle.getInt(kPos);
	visible = bundle.getBoolean(kVisible);
	if (bundle.contains(kActive)) {
		active = bundle.getBoolean(kActive);
	}
}

// Java: storeInBundle(Bundle) (:147-152)
void Trap::storeInBundle(spd::Bundle& bundle) const {
	bundle.putInt(kPos, pos);
	bundle.putBool(kVisible, visible);
	bundle.putBool(kActive, active);
}

const char* Trap::javaClassName() const {
	return kName;
}

// The Buff.h idiom: own name first, then the chain. Trap is the root of the
// trap hierarchy (it implements Bundlable directly), so the chain ends here.
bool Trap::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0;
}

const messages::MessageClass* Trap::messageClass() const {
	static const messages::MessageClass kChain{kName, nullptr};
	return &kChain;
}

const char* Trap::HazardAssistTracker::javaClassName() const {
	return kHazardAssistTrackerName;
}

bool Trap::HazardAssistTracker::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kHazardAssistTrackerName) == 0 ||
	       actors::buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Trap::HazardAssistTracker::messageClass()
	const {
	static const messages::MessageClass kChain{
		kHazardAssistTrackerName,
		actors::buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py). Trap itself is abstract
// in Java and has no registry entry at all.
namespace {

const bool kHazardAssistTrackerRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$HazardAssistTracker",
	Trap::HazardAssistTracker);

}  // namespace

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
