// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Blacksmith
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   npcs/Blacksmith.java (479 lines): the troll smith and its quest state.
//
// PORTED:
//   * the instance initializer (:55-59), landmark() (:61-64), act()'s
//     ascension/completion state (:66-76), defenseSkill/damage/add/reset
//     (:180-198);
//   * interact()'s full branch structure (:78-169) up to each window;
//   * the nested Quest state class (:200-478): every field and Java default,
//     reset() up to the unported Pickaxe, the exact "blacksmith" save node and
//     every key, store/restore, generateRewards() up to the first unported
//     factory, spawn()'s gate, and the whole accessor/state surface
//     (Type/given/started/start/beatBoss/bossBeaten/completed/complete/
//     rewardsAvailable).
//
// GUARDED (loud, never a silent state change):
//   * AscensionChallenge (:68, :91): detected by dotted name when a hero
//     exists; no hero is Java's "hero has nothing" branch (Mob.cpp policy).
//   * WndQuest/WndBlacksmith and Game.runOnRenderThread: UI unported; every
//     interact/tell path refuses at the window.
//   * Notes.remove(landmark()) (:70, :73): journal bookkeeping, skipped.
//   * sprite.turnTo, CellEmitter, Sample, GLog: visual/audio/text layers,
//     refused or skipped at their sites.
//   * DarkGold and Pickaxe: DarkGold is ported; Pickaxe is not, so Quest's
//     pickaxe field stays null and every branch that needs the real item
//     refuses (documented at each site).
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/NPC.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace items {
class Item;
}
namespace levels {
namespace rooms {
class Room;
}
}

namespace actors {
namespace mobs {
namespace npcs {

class Blacksmith : public NPC {
public:
	// Java: public static class Quest (:200-478).
	class Quest {
	public:
		// Java: public static final int CRYSTAL = 1; GNOLL = 2; FUNGI = 3;
		// (:203-205)
		static constexpr int32_t CRYSTAL = 1;
		static constexpr int32_t GNOLL = 2;
		static constexpr int32_t FUNGI = 3;

		static void reset();

		// Java: public static void storeInBundle( Bundle bundle ) (:272-304)
		static void storeInBundle(spd::Bundle& bundle);
		// Java: public static void restoreFromBundle( Bundle bundle )
		// (:306-345)
		static void restoreFromBundle(spd::Bundle& bundle);

		// Java: public static ArrayList<Room> spawn( ArrayList<Room> rooms )
		// (:347-361). Mutates and returns the same list, like Java.
		static spd::ArrayList<spd::Ref<levels::rooms::Room>>& spawn(
			spd::ArrayList<spd::Ref<levels::rooms::Room>>& rooms);

		// Java: public static void generateRewards( boolean useDecks )
		// (:363-413)
		static void generateRewards(bool useDecks);

		// Java (:415-476).
		static int32_t Type();
		static bool given();
		static bool started();
		static void start();
		static bool beatBoss();
		static bool bossBeaten();
		static bool completed();
		static void complete();
		static bool rewardsAvailable();

		// The Java fields. Private ones are exposed with the same note Imp's
		// Quest carries: the port's tests and quest code need them, and Java's
		// package access made them reachable inside the game package anyway.
		static int32_t type;
		static bool spawned;
		static bool given_;
		static bool started_;
		static bool bossBeaten_;
		static bool completed_;
		static int32_t favor;
		static spd::Ref<items::Item> pickaxe;
		static bool freePickaxe;
		static int32_t reforges;
		static int32_t hardens;
		static int32_t upgrades;
		static int32_t smiths;
		// Java's null is the empty list here (the port's ArrayList convention,
		// Blob.h): store skips it and restore clears it exactly like Java's
		// null assignment.
		static spd::ArrayList<spd::Ref<items::Item>> smithRewards;
		static spd::Ref<items::weapon::Weapon::Enchantment> smithEnchant;
		static spd::Ref<items::armor::Armor::Glyph> smithGlyph;
	};

	Blacksmith();
	~Blacksmith() override = default;

	// Java: @Override public Notes.Landmark landmark() (:61-64).
	const char* landmark() override;
	// Java: @Override protected boolean act() (:66-76).
	bool act() override;
	// Java: @Override public boolean interact(Char c) (:78-169).
	bool interact(Char* c) override;
	// Java: @Override public int defenseSkill( Char enemy ) (:180-183).
	int32_t defenseSkill(Char* enemy) override;
	// Java: @Override public void damage( int dmg, Object src ) (:185-188).
	void damage(int32_t dmg, const Char::DamageSource& src) override;
	// Java: @Override public boolean add( Buff buff ) (:190-193).
	bool add(const spd::Ref<buffs::Buff>& buff) override;
	// Java: @Override public boolean reset() (:195-198).
	bool reset() override;

	const char* javaClassName() const override;

private:
	// Java: private void tell( String text ) (:171-178)
	void tell(const spd::String& text);
};

}  // namespace npcs
}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
