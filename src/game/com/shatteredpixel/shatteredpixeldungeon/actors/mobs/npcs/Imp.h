// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Imp (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   npcs/Imp.java (401 lines): the ambitious imp and its quest state.
//
// PORTED:
//   * the instance initializer (:57-61), landmark() (:65-68), the act() state
//     machine (:70-97) up to its UI/text tails, defenseSkill/damage/add/reset
//     (:99-117), interact()'s branch structure (:119-185);
//   * the nested Quest state class (:204-400): every field and Java default,
//     reset(), the exact "demon" save node and its keys, store/restore,
//     given()/isOld()/oldProcess()/oldComplete()/complete()/isCompleted()/
//     earnedShop();
//   * Quest.spawn()'s spawn gate (:305-307) -- it draws Random.Int exactly
//     like Java and then refuses at the first unported class.
//
// GUARDED (loud, never a silent state change):
//   * AscensionChallenge (:72, :91): the buff is unported; a hero carrying it
//     is detected by its dotted name and refuses, no hero means Java's
//     "hero has nothing" branch (the Mob.cpp headless policy).
//   * yell() (:89, :198), GLog, WndQuest/WndImpOld and the sprite calls:
//     text/UI/visual layers, refused (Mob::yell itself refuses).
//   * Notes.remove(landmark()) (:193, :382, :390): journal bookkeeping,
//     skipped like Statue::destroy.
//   * Level::drop / Char::throwItems (:79-80): loud stubs in this build.
//   * Badges/Statistics tails: Statistics.questScores is ported with Java's
//     unchecked index made loud.
//
// -fno-rtti: Mob family tests use exact-name lists (see the .cpp); `Hero` is
// ch.asHero().
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/NPC.h"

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

class Imp : public NPC {
public:
	// Java: public static class Quest (:204-400). A static state holder, not
	// an actor -- Java does not register it with the save registry either.
	class Quest {
	public:
		static void reset();

		// Java: public static void storeInBundle( Bundle bundle ) (:251-272)
		static void storeInBundle(spd::Bundle& bundle);
		// Java: public static void restoreFromBundle( Bundle bundle )
		// (:274-303)
		static void restoreFromBundle(spd::Bundle& bundle);

		// Java: public static ArrayList<Room> spawn( ArrayList<Room> rooms )
		// (:305-357). The gate is ported; the room/artifact generation refuses.
		// Java mutates the list and returns the same object: a reference keeps
		// that aliasing exact.
		static spd::ArrayList<spd::Ref<levels::rooms::Room>>& spawn(
			spd::ArrayList<spd::Ref<levels::rooms::Room>>& rooms);

		// Java: public static boolean given() (:359-361)
		static bool given();
		// Java: public static boolean isOld() (:363-365)
		static bool isOld();
		// Java: public static void oldProcess( Mob mob ) (:367-375)
		static void oldProcess(mobs::Mob& mob);
		// Java: public static void oldComplete() (:377-383)
		static void oldComplete();
		// Java: public static void complete( int score ) (:385-391)
		static void complete(int32_t score);
		// Java: public static boolean isCompleted() (:393-395)
		static bool isCompleted();
		// Java: public static boolean earnedShop() (:397-399)
		static bool earnedShop();

		// The fields Java leaves package-private/public. Private ones are
		// exposed here because the port's tests and the quest rooms read them
		// exactly like Java's package members did (SacrificialFire reads
		// hazardFreebies).
		static bool spawned;
		static bool oldQuest;
		static bool alternative;
		static bool given_;
		static bool completed;
		static spd::Ref<items::Item> reward;
		static spd::ArrayList<spd::Ref<items::Item>> rewardOptions;
		static int32_t hazardFreebies;
		static bool mirrorUsed;
		static int32_t score;

	private:
		// Java: public static void given()... -- the field is `given`; the
		// method is given(). C++ cannot have both, so the field is given_.
	};

	Imp();
	~Imp() override = default;

	// Java: @Override public Notes.Landmark landmark() (:65-68).
	const char* landmark() override;

	// Java: @Override protected boolean act() (:70-97).
	bool act() override;

	// Java: @Override public int defenseSkill( Char enemy ) (:99-102).
	int32_t defenseSkill(Char* enemy) override;
	// Java: @Override public void damage( int dmg, Object src ) (:104-107).
	void damage(int32_t dmg, const Char::DamageSource& src) override;
	// Java: @Override public boolean add( Buff buff ) (:109-112).
	bool add(const spd::Ref<buffs::Buff>& buff) override;
	// Java: @Override public boolean reset() (:114-117).
	bool reset() override;
	// Java: @Override public boolean interact(Char c) (:119-185).
	bool interact(Char* c) override;

	// Java: public void flee() (:196-202).
	void flee();

	// Java: private void tell( String text ) (:187-194). Private in Java;
	// public here because the file-local quest-intro window calls it (the
	// Sheep::lifespan rule).
	void tell(const spd::String& text);

	const char* javaClassName() const override;

private:
	// Java: private boolean seenBefore = false; (:63)
	bool seenBefore = false;
};

}  // namespace npcs
}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
