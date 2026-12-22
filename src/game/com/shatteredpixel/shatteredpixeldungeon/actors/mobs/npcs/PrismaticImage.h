// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.PrismaticImage
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   npcs/PrismaticImage.java (263 lines): the summon of the Prismatic Guard
//   armor ability. It shares the hero's accuracy/evasion and fades out over
//   five turns when defeated.
//
// PORTED:
//   * the instance initializer (:49-63) and the immunity block (:238-243);
//   * act() (:71-108) -- the death fade (timer, TICK spends), the timer reset,
//     the hero lookup and the destroy when the hero is gone;
//   * isActive() (:122-125);
//   * the "hero_id"/"timer" save keys (:127-142);
//   * damageRoll() (:151-158), attackSkill() (:160-168), defenseSkill()
//     (:170-185), drRoll() (:187-195), defenseProc() (:197-203),
//     glyphLevel() (:205-212) and attackProc() (:214-222), with the no-gear
//     branches exact (RingOfAccuracy/RingOfEvasion are unported but no ring
//     instance can exist, so their multiplier is 1).
//
// GUARDED (loud, never a silent state change):
//   * die() (:110-120): Java branches on `cause == Chasm.class`; Char::die()
//     is parameterless in the port (Mob.h documents the same drop), so the
//     cause cannot be inspected. The port runs the non-Chasm branch (the
//     common case) and documents the Chasm difference here and in the .cpp.
//   * the sprite calls (alpha/add/remove/resetColor/die/updateArmor) and the
//     CellEmitter bursts: CharSprite and effects are unported; a null sprite
//     is the headless state, a real one refuses.
//   * Wandering (:245-261): the PrismaticGuard buff re-summon is real state
//     and refuses (the buff is unported).
//   * duplicate() (:144-149): HT = PrismaticGuard.maxHP(hero) refuses after
//     the hero id and HP are assigned.
//   * the armTier update is a documented VFX-only skip (the sprite push is
//     not wired).
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/NPC.h"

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
namespace npcs {

class PrismaticImage : public NPC {
public:
	PrismaticImage();
	~PrismaticImage() override = default;

	// Java: @Override protected boolean act() (:71-108).
	bool act() override;

	// Java: @Override public void die(Object cause) (:110-120). See the
	// header note for the cause reduction.
	void die() override;

	// Java: @Override public boolean isActive() (:122-125). C++ SHADOW:
	// Char::isActive is not virtual in the port.
	bool isActive() const;

	// Java: @Override public void storeInBundle(Bundle) (:130-135) /
	// restoreFromBundle(Bundle) (:137-142).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: public void duplicate( Hero hero, int HP ) (:144-149). The
	// parameter is renamed `hp`: Java's `HP` shadows the field and C++ forbids
	// the shadowing.
	void duplicate(hero::Hero& hero, int hp);

	// Java: @Override public int damageRoll() (:151-158).
	int32_t damageRoll() override;
	// Java: @Override public int attackSkill( Char target ) (:160-168).
	int32_t attackSkill(Char* target) override;
	// Java: @Override public int defenseSkill(Char enemy) (:170-185).
	int32_t defenseSkill(Char* enemy) override;
	// Java: @Override public int drRoll() (:187-195).
	int32_t drRoll() override;
	// Java: @Override public int defenseProc(Char enemy, int damage)
	// (:197-203).
	int32_t defenseProc(Char* enemy, int32_t damage) override;
	// Java: @Override public int glyphLevel(Class<? extends Armor.Glyph> cls)
	// (:205-212).
	int32_t glyphLevel(const char* glyphClassName) override;
	// Java: @Override public int attackProc( Char enemy, int damage )
	// (:214-222).
	int32_t attackProc(Char* enemy, int32_t damage) override;

	// Java: @Override public CharSprite sprite() (:224-236).
	actors::sprites::CharSprite* sprite() override;

	const char* javaClassName() const override;

	// Java: public int armTier; (:67)
	int32_t armTier = 0;

private:
	// Java: private Hero hero; (:65) -- non-owning, Dungeon owns the hero.
	hero::Hero* hero = nullptr;
	// Java: private int heroID; (:66)
	int32_t heroID = 0;
	// Java: private int deathTimer = -1; (:69)
	int32_t deathTimer = -1;

	// Java: private class Wandering extends Mob.Wandering (:245-261).
	class Wandering : public Mob::Wandering {
	public:
		explicit Wandering(PrismaticImage& image);
		bool act(bool enemyInFOV, bool justAlerted) override;

	private:
		PrismaticImage& image_;
	};
};

}  // namespace npcs
}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
