// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Ghost (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   npcs/Ghost.java (409 lines): the sad ghost and its quest state.
//
// PORTED:
//   * the instance initializer (:60-70): GhostSprite name, flying, the custom
//     Wandering state, WANDERING start and the LARGE property;
//   * the nested Wandering state (:72-82) -- it rejects heaps and the level
//     exit as destinations;
//   * landmark()/act()/defenseSkill()/speed()/chooseEnemy()/damage()/add()/
//     reset() (:84-127), including Notes.remove on the AscensionChallenge path;
//   * interact() (:129-214): the sprite turn, the ghost SFX, WndSadGhost/
//     WndQuest, the quest-boss spawn (GameScene.add) and the music-replay
//     window;
//   * the nested Quest state class (:216-408): fields/defaults, reset(), the
//     "sadGhost" save node and every key, store/restore, spawn()'s gate and
//     placement (the armour/weapon generation runs until an unported factory),
//     process() (GLog, SFX, music), active()/complete()/processed()/completed().
//
// SEAMS (documented at each site in the .cpp):
//   * AscensionChallenge (:91): by dotted name when a hero exists; no hero is
//     Java's "hero has nothing" branch.
//   * Generator/Weapon.Enchantment/Armor.Glyph/ParchmentScrap: the generation
//     is written faithfully until the first unported factory.
//   * the sprite turn runs only with a linked sprite; headless has none.
//   * Hero::name() is not ported; interact() uses className() (equal whenever
//     no disguise buff is active).
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/NPC.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace levels {
class SewerLevel;
namespace rooms {
class Room;
}
}

namespace actors {
namespace mobs {
namespace npcs {

class Ghost : public NPC {
public:
	// Java: public static class Quest (:216-408).
	class Quest {
	public:
		static void reset();

		// Java: public static void storeInBundle( Bundle bundle ) (:253-277)
		static void storeInBundle(spd::Bundle& bundle);
		// Java: public static void restoreFromBundle( Bundle bundle )
		// (:279-301)
		static void restoreFromBundle(spd::Bundle& bundle);

		// Java: public static void spawn( SewerLevel level, Room room )
		// (:303-365)
		static void spawn(levels::SewerLevel& level, levels::rooms::Room& room);

		// Java: public static void process() (:367-388)
		static void process();

		// Java: public static boolean active() (:390-392)
		static bool active();

		// Java: public static void complete() (:394-399)
		static void complete();

		// Java: public static boolean processed() (:401-403)
		static bool processed();
		// Java: public static boolean completed() (:405-407)
		static bool completed();

		// The Java fields (:218-230). `processed` is processed_ because Java
		// also has a processed() method.
		static bool spawned;
		static int32_t type;
		static bool given;
		static bool processed_;
		static int32_t depth;
		static spd::Ref<items::weapon::Weapon> weapon;
		static spd::Ref<items::armor::Armor> armor;
		static spd::Ref<items::weapon::Weapon::Enchantment> enchant;
		static spd::Ref<items::armor::Armor::Glyph> glyph;
	};

	Ghost();
	~Ghost() override = default;

	// Java: protected class Wandering extends Mob.Wandering (:72-82).
	class Wandering : public Mob::Wandering {
	public:
		explicit Wandering(Ghost& ghost);
		int randomDestination() override;
	};

	// Java: @Override public Notes.Landmark landmark() (:84-87).
	const char* landmark() override;
	// Java: @Override protected boolean act() (:89-97).
	bool act() override;
	// Java: @Override public int defenseSkill( Char enemy ) (:99-102).
	int32_t defenseSkill(Char* enemy) override;
	// Java: @Override public float speed() (:104-107).
	float speed() override;
	// Java: @Override protected Char chooseEnemy() (:109-112).
	Char* chooseEnemy() override;
	// Java: @Override public void damage( int dmg, Object src ) (:114-117).
	void damage(int32_t dmg, const Char::DamageSource& src) override;
	// Java: @Override public boolean add( Buff buff ) (:119-122).
	bool add(const spd::Ref<buffs::Buff>& buff) override;
	// Java: @Override public boolean reset() (:124-127).
	bool reset() override;
	// Java: @Override public boolean interact(Char c) (:129-214).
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
