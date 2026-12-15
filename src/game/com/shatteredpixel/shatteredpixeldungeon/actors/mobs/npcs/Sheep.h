// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Sheep (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   npcs/Sheep.java (106 lines)
//
// WHAT THIS IS: the temporary neutral sheep spawned by the FlockTrap (and by
// the woolly bomb). It is invulnerable, cannot be buffed, and disappears on
// its next turn.
//
// PORTED:
//   * the instance initializer (:40-42): spriteClass = SheepSprite;
//   * act() (:46-56): the heroFOV Bestiary line, HP = 0, destroy(), then the
//     sprite tail (skipped while headless, refused if a sprite ever exists);
//   * initialize(float) (:58-61): the lifespan field and the randomised
//     spend(lifespan + Random.Float(-2, 2));
//   * defenseSkill() = INFINITE_EVASION (:63-66);
//   * damage() / add() immunities (:68-76);
//   * interact(Char) (:78-91): the Bestiary + status-message lines, the
//     hero spendAndNext and the woolly-bomb dispel (lifespan >= 20).
//   * the "lifespan" save key (:93-105).
//
// SEAMS (documented at each site in the .cpp):
//   * Bestiary is unported: skipped without a hero, refused with one.
//   * sprite.showStatus/die need CharSprite: the headless sprite is null, a
//     real one refuses loudly.
//   * Messages.get(this, ...) is only consumed by the sprite status line, so
//     it is part of the same refusal.
//   * Sample/Assets audio is not ported and carries no headless state.
//
// The class registers itself by hand in Sheep.cpp, so the generated save
// registry drops its stub.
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
namespace mobs {
namespace npcs {

class Sheep : public NPC {
public:
	Sheep();
	~Sheep() override = default;

	// Java: private float lifespan; (:44). Private in Java, public here because
	// the unit test must read it and because FlockTrap's callers have no other
	// way to observe initialize() (compare DemonSpawner::spawnCooldown).
	float lifespan = 0.0f;

	// Java: @Override protected boolean act() (:46-56)
	bool act() override;

	// Java: public void initialize(float lifespan) (:58-61)
	void initialize(float lifespan);

	// Java: @Override public int defenseSkill(Char enemy) (:63-66)
	int32_t defenseSkill(Char* enemy) override;

	// Java: @Override public void damage( int dmg, Object src ) (:68-71) --
	// the empty body: sheep take no damage.
	void damage(int32_t dmg, const Char::DamageSource& src) override;

	// Java: @Override public boolean add( Buff buff ) (:73-76) -- false: no
	// buff can ever attach.
	bool add(const spd::Ref<buffs::Buff>& buff) override;

	// Java: @Override public boolean interact(Char c) (:78-91). Overrides
	// NPC's seam.
	bool interact(Char* c) override;

	// Java: @Override public void storeInBundle(Bundle bundle) (:95-99)
	void storeInBundle(spd::Bundle& bundle) const override;
	// Java: @Override public void restoreFromBundle(Bundle bundle) (:101-105)
	void restoreFromBundle(spd::Bundle& bundle) override;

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
