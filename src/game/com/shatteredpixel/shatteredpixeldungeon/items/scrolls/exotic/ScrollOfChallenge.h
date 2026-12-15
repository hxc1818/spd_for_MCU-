// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// exotic.ScrollOfChallenge (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/
//   exotic/ScrollOfChallenge.java (174 lines):
//
//   * doRead() (:45-64): every mob on the level is beckoned to the reader,
//     the reader gets a ChallengeArena buff whose setup() builds the arena,
//     then the scroll identifies itself.
//   * ChallengeArena (:70-172), the nested POSITIVE Buff:
//       - setup() (:99-137): the boss-arena sizes (depth 5/10/20 -> 1) or the
//         ShadowCaster visibility count (<30 -> 1, >=100 -> 3, else 2), the
//         PathFinder flood over passable|avoid, the arena cell list, and
//         left = DURATION;
//       - extend()/act() (:139-157): the arena membership check, the
//         countdown and the detach at 0;
//       - icon()/tintIcon()/iconFadePercent()/iconTextDisplay()/desc()
//         (:82-97);
//       - the "arena_positions"/"left" save keys (:159-172).
//   * the instance initializer (:40-42) only sets the icon.
//
// fx() (:159-171) is a documented NO-OP: it only starts/stops CellEmitter
// particle emitters, pure VFX with no game state. BuffIndicator.refreshHero()
// in act() is the same (UI refresh only).
//
// NOT PORTED (no headless state): detach(curUser.belongings.backpack) (no
// Backpack Bag), Sample (audio), the Speck emitter in doRead (VFX),
// readAnimation() (Scroll's loud stub, only with a real sprite).
//
// BUNDLE: ChallengeArena saves arena_positions + left; ScrollOfChallenge adds
// no save keys of its own.
#pragma once

#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ExoticScroll.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {
namespace exotic {

class ScrollOfChallenge : public ExoticScroll {
public:
	// Java: public static class ChallengeArena extends Buff (:70).
	class ChallengeArena;

	const char* javaClassName() const override;

	ScrollOfChallenge();
	~ScrollOfChallenge() override = default;

	// Java (:45-64).
	void doRead() override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

// Defined out of line: a nested class cannot be completed while its enclosing
// class is still being defined (docs/HANDOVER.md's rule).
class ScrollOfChallenge::ChallengeArena : public actors::buffs::Buff {
public:
	// Java: private static final float DURATION = 100; (:76).
	static constexpr float DURATION = 100.0f;

	// Java: int left = 0; (:77) -- package-private there, public here so tests
	// and the UI seam can read it.
	int32_t left = 0;
	// Java: private ArrayList<Integer> arenaPositions (:72) -- public here for
	// the same reason (the port has no package-private).
	spd::ArrayList<int32_t> arenaPositions;

	// Java's instance initializer (:79-81): type = POSITIVE.
	ChallengeArena();

	// Java (:99-137).
	void setup(int32_t pos);

	// Java (:139-141): left += duration -- Java's int += float narrowing.
	void extend(float duration);

	// Java (:143-157).
	bool act() override;

	// Java (:159-171). NO-OP: particle emitters only (see the header note).
	void fx(bool on) override;

	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	float iconFadePercent() override;
	spd::String iconTextDisplay() override;
	spd::String desc() override;

	// Java (:174-197): the "arena_positions"/"left" save keys.
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace exotic
}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
