// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Statue (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   Statue.java (224 lines)
//
// An animated statue that stands PASSIVE until something wakes it: a hit, a
// negative buff, or (once awake) a beckon from a swarm ally. It fights with the
// melee weapon it was generated with -- damage, accuracy, delay, reach and
// defense all come from that weapon -- and drops it on death. ArmoredStatue
// (see ArmoredStatue.h) doubles its health and adds an armor.
//
// PORTED: both instance initializers (:43-50, :198-200), the constructor
// (:56-61), createWeapon (:63-72), the weapon accessor (:74-76), the save key
// and bundle round-trip (:78-90), damageRoll/attackSkill/attackDelay/canAttack/
// drRoll (:92-115), add (:117-126), damage (:128-136), attackProc (:138-147),
// beckon (:149-154), die (:156-164), landmark (:166-169), destroy (:171-177),
// spawningWeight (:179-182), reset (:184-187) and description (:189-196).
//
// SEAMS / LIMITATIONS (unported dependencies, documented at each site in the
// .cpp):
//   * Weapon::proc() is a loud stub in this build (enchantments are
//     unported), so attackProc() refuses once the weapon reaches it. Tests
//     drive the delegation with a test weapon that overrides proc().
//   * Enchantment::random() in createWeapon() is a loud stub; Generator
//     itself is ported.
//   * RatSkull.exoticChanceMultiplier() in random(): RatSkull is unported.
//     With no RatSkull equipped Java returns 1f, the only representable
//     state, so the factor is written as 1f with a TODO (the Elemental
//     convention).
//   * Level::drop() is a loud stub (Item/Heap), so die()'s drop refuses after
//     identifying the weapon; Heap.sprite.drop is part of the same refusal.
//     Corrupting.CorruptingTracker is unported and name-tested.
//   * Notes.Landmark is unported: landmark() returns the dotted enum constant
//     name, and destroy() skips the journal removal (the DemonSpawner
//     convention).
//   * GLog and Dungeon.fail in attackProc()'s hero-kill tail are unported, so
//     that tail is a loud refusal.
//   * beckon(int) is a C++ SHADOW, not an override: Mob::beckon is non-virtual
//     in the frozen base (the Monk::spend rule).
//   * spriteClass is the dotted Java name (sprites are unported).
//
// NAME DEVIATION: the field `weapon` becomes weapon_ because Java also has a
// weapon() method (the Mob::lootChance_ precedent).
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class Statue : public Mob {
public:
	Statue();

	const char* javaClassName() const override;

	// Java: protected Weapon weapon; (:52). Trailing underscore: Java also
	// has a weapon() method.
	spd::Ref<items::weapon::Weapon> weapon_;

	// Java: public boolean levelGenStatue = true; (:54). NOT saved by Java,
	// so a restored statue always has true.
	bool levelGenStatue = true;

	// Java: public void createWeapon( boolean useDecks ) (:63-72). Virtual:
	// ArmoredStatue overrides it (:51-57).
	virtual void createWeapon(bool useDecks);

	// Java: public Weapon weapon() (:74-76)
	items::weapon::Weapon* weapon();

	// Java: storeInBundle (:80-84) / restoreFromBundle (:86-90).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: @Override public int damageRoll() (:92-95)
	int32_t damageRoll() override;

	// Java: @Override public int attackSkill( Char target ) (:97-100)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public float attackDelay() (:102-105)
	float attackDelay() override;

	// Java: @Override protected boolean canAttack(Char enemy) (:107-110)
	bool canAttack(Char* enemy) override;

	// Java: @Override public int drRoll() (:112-115)
	int32_t drRoll() override;

	// Java: @Override public boolean add(Buff buff) (:117-126)
	bool add(const spd::Ref<buffs::Buff>& buff) override;

	// Java: @Override public void damage( int dmg, Object src ) (:128-136).
	// The port takes Char's DamageSource token (-fno-rtti).
	void damage(int32_t dmg, const Char::DamageSource& src) override;

	// Java: @Override public int attackProc( Char enemy, int damage )
	// (:138-147)
	int32_t attackProc(Char* enemy, int32_t damage) override;

	// Java: @Override public void beckon( int cell ) (:149-154).
	// C++ SHADOW, NOT AN OVERRIDE -- see the header note.
	void beckon(int cell);

	// Java: @Override public void die( Object cause ) (:156-164). The cause
	// is gone with Char's signature (Char.h documents the same drop).
	void die() override;

	// Java: @Override public Notes.Landmark landmark() (:166-169). The port
	// returns the dotted enum constant name, or nullptr for Java's null.
	const char* landmark() override;

	// Java: @Override public void destroy() (:171-177)
	void destroy() override;

	// Java: @Override public float spawningWeight() (:179-182)
	float spawningWeight() override;

	// Java: @Override public boolean reset() (:184-187)
	bool reset() override;

	// Java: @Override public String description() (:189-196)
	spd::String description() override;

	// Port seam (not in Java): Messages.get(this, ...) resolves from the
	// RUNTIME class in Java. -fno-rtti has no class object, so each mob class
	// answers with its MessageClass chain; ArmoredStatue overrides this and
	// links onto Statue's (the Monk convention).
	virtual const messages::MessageClass* messageClass() const;

	// Java: public static Statue random() (:202-204)
	static spd::Ref<Statue> random();

	// Java: public static Statue random( boolean useDecks ) (:206-222)
	static spd::Ref<Statue> random(bool useDecks);

protected:
	// Java NPEs when the weapon is null; the port refuses loudly instead.
	items::weapon::Weapon& requireWeapon();
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
