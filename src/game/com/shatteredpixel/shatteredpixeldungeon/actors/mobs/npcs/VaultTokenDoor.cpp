// SPD-MCU -- port of ...actors.mobs.npcs.VaultTokenDoor (SPN v4.0.3),
// implementation. VaultTokenDoor.h owns the scope and the seam notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/VaultTokenDoor.h"

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {
namespace npcs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.VaultTokenDoor";

// Loud refusal for a dependency that has no port yet (the Mob.cpp policy).
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// Dungeon.level for Java's direct dereference. Named levelOrThrow, never
// requireLevel: Mob's private requireLevel() would hide a same-named helper.
levels::Level& levelOrThrow(const char* method) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", method);
	}
	return *Dungeon::level;
}

}  // namespace

// Java's instance initialiser (:47-52). NPC's initializer ran first.
VaultTokenDoor::VaultTokenDoor() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.VaultTokenDoorSprite";
	properties_.add(Char::Property::IMMOVABLE);
	properties_.add(Char::Property::OBJECT);
}

// Java: @Override protected void throwItems() (:54-60)
//   Heap heap = Dungeon.level.heaps.get( pos );
//   if (heap != null) {
//       Dungeon.level.drop( heap.pickUp(), pos+Dungeon.level.width() )
//               .sprite.drop( pos );
//   }
void VaultTokenDoor::throwItems() {
	levels::Level& level = levelOrThrow("VaultTokenDoor::throwItems()");
	const spd::Ref<items::Heap> heap = level.heaps.get(pos);
	if (heap == nullptr) {
		return;  // Java: heap == null
	}
	// Level::drop is a loud stub in this build, so the call below is the
	// documented refusal. The chained Heap.sprite.drop(pos) is skipped:
	// ItemSprite is unported and can only be null.
	level.drop(heap->pickUp(), pos + level.width());
}

// Java: @Override public boolean interact(Char c) (:62-117)
//   if (c instanceof Hero){
//       Hero h = (Hero) c;
//       Item tokens = h.belongings.getItem(DwarfToken.class);
//       ...
//       ShatteredPixelDungeon.runOnRenderThread(new Callback() { ... });
//   }
//   return false;
bool VaultTokenDoor::interact(Char* c) {
	// `c instanceof Hero`: with -fno-rtti this is the exact-name cast seam.
	// Hero has no subclasses in the Java tree, so asHero() is exact.
	if (c != nullptr && c->asHero() != nullptr) {
		// The dialog needs WndOptions/WndTitledMessage, the hero belongings
		// token lookup, GLog, Sample, the render-thread callback, and on
		// select Level::set + GameScene.updateMap + ScrollOfMagicMapping
		// plus the door destroy flow. None of them is ported, so the whole
		// body refuses rather than half-implementing the dialog.
		unportedMethod("VaultTokenDoor::interact()",
		               "WndOptions/WndTitledMessage and the hero belongings "
		               "item flows (VaultTokenDoor.java:64-113)");
	}
	return false;
}

// Java: @Override public int defenseSkill( Char enemy ) (:119-122)
int32_t VaultTokenDoor::defenseSkill(Char* enemy) {
	(void)enemy;
	return INFINITE_EVASION;
}

// Java: @Override public void damage( int dmg, Object src ) (:124-127) -- the
// empty body: the door takes no damage.
void VaultTokenDoor::damage(int32_t dmg, const Char::DamageSource& src) {
	(void)dmg;
	(void)src;
}

// Java: @Override public boolean add( Buff buff ) (:129-132)
bool VaultTokenDoor::add(const spd::Ref<buffs::Buff>& buff) {
	(void)buff;
	return false;
}

// Java: @Override public boolean reset() (:134-137)
bool VaultTokenDoor::reset() {
	return true;
}

const char* VaultTokenDoor::javaClassName() const {
	return kName;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.VaultTokenDoor",
	VaultTokenDoor);

}  // namespace

}  // namespace npcs
}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
