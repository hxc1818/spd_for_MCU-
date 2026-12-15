// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Wandmaker
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   npcs/Wandmaker.java (462 lines): the wandmaker and its quest state.
//
// PORTED:
//   * the instance initializer (:63-67), landmark() (:69-72), act()'s
//     ascension gate (:74-81), defenseSkill/damage/add/reset (:83-101);
//   * interact()'s branch structure (:103-215) up to each window;
//   * the nested Quest state class (:217-461): fields/defaults, reset(), the
//     "wandmaker" save node and every key, store/restore, spawnRoom()'s gate,
//     spawnWandmaker()'s full placement/wand-generation loop, active()'s
//     full -fno-rtti translation (room/class names, buff and mob family
//     checks, candle counting) and complete().
//
// GUARDED (loud, never a silent state change):
//   * AscensionChallenge (:76): detected by dotted name when a hero exists;
//     no hero is Java's "hero has nothing" branch.
//   * WndWandmaker/WndQuest and Game.runOnRenderThread: UI unported; every
//     interact path refuses at the window.
//   * Notes.remove(Notes.Landmark.WANDMAKER) (:455): journal bookkeeping.
//   * sprite.turnTo, CellEmitter, Sample: VFX/audio, refused or skipped.
//   -fno-rtti: `instanceof` on rooms/mobs/buffs is an exact class-name test
//   against the dotted Java name (every class in the chain is either ported or
//   can only exist as a registry stub), documented at each helper.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/NPC.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace levels {
class Level;
namespace rooms {
class Room;
}
}

namespace actors {
namespace mobs {
namespace npcs {

class Wandmaker : public NPC {
public:
	// Java: public static class Quest (:217-461).
	class Quest {
	public:
		static void reset();

		// Java: public static void storeInBundle( Bundle bundle ) (:249-271)
		static void storeInBundle(spd::Bundle& bundle);
		// Java: public static void restoreFromBundle( Bundle bundle )
		// (:273-293)
		static void restoreFromBundle(spd::Bundle& bundle);

		// Java: public static void spawnWandmaker( Level level, Room room )
		// (:297-351)
		static void spawnWandmaker(levels::Level& level,
		                           levels::rooms::Room& room);

		// Java: public static ArrayList<Room> spawnRoom( ArrayList<Room> rooms)
		// (:353-376). Mutates and returns the same list, like Java.
		static spd::ArrayList<spd::Ref<levels::rooms::Room>>& spawnRoom(
			spd::ArrayList<spd::Ref<levels::rooms::Room>>& rooms);

		// Java: public static boolean active() (:378-449)
		static bool active();

		// Java: public static void complete() (:451-460)
		static void complete();

		// The Java fields (:219-229, :295).
		static int32_t type;
		static bool spawned;
		static bool given;
		static spd::Ref<items::wands::Wand> wand1;
		static spd::Ref<items::wands::Wand> wand2;

	private:
		// Java: private static boolean questRoomSpawned; (:295)
		static bool questRoomSpawned;
	};

	Wandmaker();
	~Wandmaker() override = default;

	// Java: @Override public Notes.Landmark landmark() (:69-72).
	const char* landmark() override;
	// Java: @Override protected boolean act() (:74-81).
	bool act() override;
	// Java: @Override public int defenseSkill( Char enemy ) (:83-86).
	int32_t defenseSkill(Char* enemy) override;
	// Java: @Override public void damage( int dmg, Object src ) (:88-91).
	void damage(int32_t dmg, const Char::DamageSource& src) override;
	// Java: @Override public boolean add( Buff buff ) (:93-96).
	bool add(const spd::Ref<buffs::Buff>& buff) override;
	// Java: @Override public boolean reset() (:98-101).
	bool reset() override;
	// Java: @Override public boolean interact(Char c) (:103-215).
	bool interact(Char* c) override;

	const char* javaClassName() const override;
};

}  // namespace npcs
}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
