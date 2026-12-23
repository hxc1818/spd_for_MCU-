// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.features.Chasm
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/
//   features/Chasm.java (177 lines)
//
// WHAT THIS IS: the fall helpers. heroFall starts the interlevel fall,
// heroLand applies the landing consequences (Cripple + Bleeding + damage),
// mobFall kills a mob that dropped into a chasm, and the nested Falling buff
// is the deferred hero landing (the fall-bleed buff: its act() calls
// heroLand() and detaches).
//
// PORTED:
//   * heroJump(): heroPos capture and the WndOptions confirmation (the
//     render-thread callback runs inline; the window ignores clicks for its
//     first 0.2s, and "yes" resumes the hero only if it is still on heroPos);
//   * heroFall(): jumpConfirmed reset, the falling SFX, Level::beforeTransition,
//     the alive/dead split, Hero::interrupt, InterlevelScene mode/fallIntoPit,
//     the WeakFloorRoom check with Notes DISTANT_WELL removal, the
//     InterlevelScene switch, and the dead-hero sprite hiding;
//   * heroLand(): the Cripple prolong, the Bleeding level formula
//     round(HT / (6 + 6*HP/HT)), and the fall damage
//     max(HP/2, NormalIntRange(HP/2, HT/4)) with Chasm as the damage source;
//   * mobFall(): HazardAssistTracker prolong + Mob::die();
//   * Falling: actPriority = VFX_PRIO and act() = heroLand(); detach(); true.
//
// GUARDED (unported dependencies; the Java lines are named in the .cpp):
//   * heroLand(): ElixirOfFeatherFall.FeatherBuff is unported, so Java's
//     `b != null` branch can never be taken here. PixelScene::shake IS
//     ported and is called for real. The hero's damage() remains the
//     partial Hero port;
//   * mobFall(): MobSprite::fall is unported; a non-null sprite refuses.
//   * onDeath(): complete (Badges, Dungeon.fail with the Chasm class token,
//     GLog with the Chasm message chain).
//
// The nested Falling buff registers itself by hand in Chasm.cpp, so the
// generated save registry drops its stub.
#pragma once

#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors {
namespace hero {
class Hero;
}
namespace mobs {
class Mob;
}
}  // namespace actors

namespace levels {
namespace features {

class Chasm : public actors::hero::Hero::Doom {
public:
	// The dotted Java name, used for messages and for the damage source.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.features.Chasm";

	// Java: public static boolean jumpConfirmed = false; (:54)
	static bool jumpConfirmed;

	// Java's fall damage passes `new Chasm()` as the cause; the port has no
	// cause object, so this stateless shared instance stands in.
	static Chasm& doomCause();

	// Java: @Override public void onDeath() (:123-129).
	void onDeath() override;

	// Java: public static void heroJump(final Hero hero) (:57-97).
	// LOUD REFUSAL: the WndOptions confirmation window is unported.
	static void heroJump(const spd::Ref<actors::hero::Hero>& hero);

	// Java: public static void heroFall(int pos) (:99-121).
	static void heroFall(int pos);

	// Java: public static void heroLand() (:131-152).
	static void heroLand();

	// Java: public static void mobFall(Mob mob) (:154-161).
	static void mobFall(const spd::Ref<actors::mobs::Mob>& mob);

	// Java: public static class Falling extends Buff (:163-175). The
	// fall-bleed buff: a VFX-priority one-shot that lands the hero.
	class Falling : public actors::buffs::Buff {
	public:
		Falling();

		bool act() override;

		const char* javaClassName() const override;
		bool isInstanceOf(const char* javaClassName) const override;
		const messages::MessageClass* messageClass() const override;
	};
};

}  // namespace features
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
