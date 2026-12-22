// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.MirrorImage
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   npcs/MirrorImage.java (233 lines): the duplicate the Scroll of Mirror Image
//   spawns. It fights for the hero with half the hero's damage and a shared
//   evasion, and carries a private MirrorInvis buff.
//
// PORTED:
//   * the instance initializer (:52-63) and the immunity block (:215-220):
//     ToxicGas, CorrosiveGas, Burning and AllyBuff;
//   * act() (:69-87) -- the hero lookup by saved id and the die() when it is
//     gone;
//   * the "hero_id" save key (:89-101);
//   * duplicate(Hero) (:103-107) -- including MirrorInvis for
//     Short.MAX_VALUE;
//   * damageRoll() (:109-118), canAttack() (:150-153), attackProc()'s
//     representable branches (:165-199) and drRoll() (:155-163);
//   * attackSkill() (:120-129) and defenseSkill() (:131-143): RingOfAccuracy/
//     RingOfEvasion are unported, but no ring instance can exist in this
//     build, so their multiplier is Java's no-ring value 1 exactly (the
//     documented "no gear" branch -- a hero carrying one would be impossible,
//     not silently weakened);
//   * MirrorInvis (:222-232): announced = false and BuffIndicator.NONE.
//
// GUARDED (loud, never a silent state change):
//   * the armTier/sprite update in act() (:81-84): the update is VFX-only and
//     the sprite push is not wired (MirrorSprite::link reads no armTier).
//     armTier stays at its initial/saved value, documented at the site.
//   * sprite() (:201-213): the whole body is the sprite factory + armour
//     update; not overridden, Mob::sprite()'s refusal is the base behaviour.
//   * attackProc()'s weapon-proc tail (Dungeon.fail/GLog) and the unarmed
//     BodyForm/HolyWeapon branches refuse only when their buffs exist (they
//     cannot in this build).
//   * attackDelay() forwards to Hero::attackDelay(), which is itself a loud
//     stub in the hero port.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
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

class MirrorImage : public NPC {
public:
	// Java: public static class MirrorInvis extends Invisibility (:222-232).
	class MirrorInvis : public buffs::Invisibility {
	public:
		// Java's instance initializer (:224-226): announced = false.
		MirrorInvis();

		// Java: @Override public int icon() (:228-231)
		int32_t icon() override;

		const char* javaClassName() const override;
		bool isInstanceOf(const char* javaClassName) const override;
		const messages::MessageClass* messageClass() const override;
	};

	MirrorImage();
	~MirrorImage() override = default;

	// Java: @Override protected boolean act() (:69-87).
	bool act() override;

	// Java: @Override public void storeInBundle(Bundle) (:91-95) /
	// restoreFromBundle(Bundle) (:97-101).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: public void duplicate( Hero hero ) (:103-107)
	void duplicate(hero::Hero& hero);

	// Java: @Override public int damageRoll() (:109-118).
	int32_t damageRoll() override;

	// Java: @Override public int attackSkill( Char target ) (:120-129).
	int32_t attackSkill(Char* target) override;

	// Java: @Override public int defenseSkill(Char enemy) (:131-143).
	int32_t defenseSkill(Char* enemy) override;

	// Java: @Override public float attackDelay() (:145-148).
	float attackDelay() override;

	// Java: @Override protected boolean canAttack(Char enemy) (:150-153).
	bool canAttack(Char* enemy) override;

	// Java: @Override public int drRoll() (:155-163).
	int32_t drRoll() override;

	// Java: @Override public int attackProc( Char enemy, int damage )
	// (:165-199).
	int32_t attackProc(Char* enemy, int32_t damage) override;

	// Java: @Override public CharSprite sprite() (:201-213).
	actors::sprites::CharSprite* sprite() override;

	const char* javaClassName() const override;

	// Java: public int armTier; (:67).
	int32_t armTier = 0;

private:
	// Java: private Hero hero; (:65) -- non-owning: Dungeon owns the hero.
	hero::Hero* hero = nullptr;
	// Java: private int heroID; (:66)
	int32_t heroID = 0;
};

}  // namespace npcs
}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
