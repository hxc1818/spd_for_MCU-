// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.wands.
// WandOfRegrowth (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/wands/
//   WandOfRegrowth.java (512 lines):
//
//   * the class identity on Wand and the initializer's
//     collisionProperties = Ballistica.WONT_STOP (:63-68);
//   * tryToZap()'s target capture (:76-84);
//   * onZap(Ballistica) (:86-201): the per-cell filter (the terrain whitelist,
//     IMMOVABLE chars, existing plants, the short-grass upgrade, the per-char
//     wandProc + Roots), the Lotus placement at 3 charges, grass along the bolt
//     path, the seed-popping branches and the charge bookkeeping;
//   * chargeLimit() (:203-216), including Java's INTEGER division in
//     wndLvl/(50 - 5*wndLvl) and the level-10 infinity;
//   * onHit()'s grass detection (:218-242) -- the healing tail needs the
//     MagesStaff parameter the base seam dropped and Sungrass.Health;
//   * fx()'s ConeAOE construction (:244-252), split into buildCone();
//   * chargesPerCast() (:277-285), statsDesc() (:287-295) and
//     upgradeStat1/2 (:297-309);
//   * the save format (:323-338) with Java's two keys;
//   * the nested Dewcatcher (:340-378) and Seedpod (:380-415) plants with
//     their Seed items, and the Lotus NPC (:417-510).
//
// SEAMS / LOUD STUBS (each names its missing dependency):
//   * Wand::onZap() has no Ballistica parameter (Wand.h): onZap() refuses and
//     the Java body is the onZap(Ballistica) overload.
//   * Wand::fx() has no Ballistica/Callback: buildCone() is the non-visual
//     half; fx() refuses at MagicMissile/Sample.
//   * Wand::onHit() has no MagesStaff: the staff's buffed level is
//     unreachable, and Sungrass.Health is not ported; onHit() refuses whenever
//     the grass condition holds.
//   * Wand::staffFx(MagesStaff.StaffParticle&) IS ported (:311-321): green
//     motes drifting down-left.
//   * Wand::wandProc() is a base loud stub. applyRoots() is the factored Roots
//     half of the per-char block (the WandOfFireblast::applyBurnEffects
//     convention), so the Roots interaction stays reachable/testable.
//   * MagicMissile/LotusSprite/Sample/CharSprite are unported: visual tails
//     are refused (a non-null sprite) or omitted (pure VFX), as their owning
//     classes document.
//   * Dewdrop and WildMagic are unported. chargesPerCast() checks the
//     WildMagic tracker by dotted name exactly like Wand.cpp's buffedLvl()
//     (no instance can exist in this build); Dewcatcher::activate() refuses at
//     the first dropped dewdrop.
//   * Level::plant is not ported (Level.h). plantSeed() reproduces its
//     non-visual headless body, the FlockTrap-reproduces-GameScene.add
//     convention. GameScene.add(Mob) is likewise reproduced by addLotus().
//
// FIELD NAME MAP (Item.h's rule): no Java field shares its name with a C++
// method here, so the fields keep their Java spelling. totChrgUsed and
// chargesOverLimit are private in Java and public here so the unit test can
// drive onZap's charge bookkeeping (the WandOfFireblast::cone rule).
#pragma once

#include <cstdint>
#include <optional>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/NPC.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/ConeAOE.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace wands {

// Java: public class WandOfRegrowth extends Wand (:61).
class WandOfRegrowth : public Wand {
public:
	const char* javaClassName() const override;

	WandOfRegrowth();
	~WandOfRegrowth() override = default;

	// Java: ConeAOE cone; (:73) -- package-private in Java, public here so the
	// tests can build one. Java's null is an empty optional.
	std::optional<mechanics::ConeAOE> cone;
	// Java: int target; (:74) -- set by tryToZap().
	int32_t target = 0;

	// Java: private int totChrgUsed = 0; (:70)
	int32_t totChrgUsed = 0;
	// Java: private int chargesOverLimit = 0; (:71)
	int32_t chargesOverLimit = 0;

	// Java (:76-84). SHADOW of the non-virtual Wand::tryToZap (the Mob::beckon
	// rule): a Wand-typed expression binds the base.
	bool tryToZap(actors::hero::Hero* owner, int32_t target);

	// Java (:86-201). Base seam: Wand::onZap() dropped the bolt parameter.
	void onZap() override;
	// The Java body, reachable through the ported Ballistica.
	void onZap(const mechanics::Ballistica& bolt);

	// Java (:218-242). The MagesStaff parameter is reduced away by the seam.
	void onHit(actors::Char* attacker, actors::Char* defender,
	           int32_t damage) override;

	// Java (:244-275). Base seam: the visuals are unported.
	void fx() override;
	// The cone half of fx() (:249-252), split out so it is reachable.
	void buildCone(const mechanics::Ballistica& bolt);

	// Java (:277-285).
	int chargesPerCast() override;

	// Java (:287-295).
	spd::String statsDesc() override;

	// Java (:297-309).
	spd::String upgradeStat1(int32_t level) override;
	spd::String upgradeStat2(int32_t level) override;

	// Java (:311-321). Green motes drifting down-left.
	void staffFx(weapon::melee::MagesStaff::StaffParticle& particle) override;

	// Java (:323-338).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java (:340-378): public static class Dewcatcher extends Plant.
	class Dewcatcher;
	// Java (:380-415): public static class Seedpod extends Plant.
	class Seedpod;
	// Java (:417-510): public static class Lotus extends NPC.
	class Lotus;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:203-216). Private in Java; protected for the unit tests.
	int chargeLimit(int32_t heroLvl);
	int chargeLimit(int32_t heroLvl, int32_t wndLvl);

	// Java (:116-122), the Roots half of the per-char block, factored out.
	void applyRoots(actors::Char& ch, int32_t chrgUsed);

	// Java (:167/:173) -> Dungeon.level.plant(seed, cell). Level::plant is not
	// ported; this reproduces its non-visual body (see the header note).
	void plantSeed(int32_t cell, plants::Plant::Seed& seed);

private:
	// Java: GameScene.add(lotus) (:134/:141). GameScene::add(Mob) is not in the
	// M1 scene port; its body is reproduced here (the FlockTrap convention).
	void addLotus(const spd::Ref<Lotus>& lotus);
};

// Java (:340-378). Out of line: nested classes are defined after the
// enclosing class (the Wand::PlaceHolder rule).
class WandOfRegrowth::Dewcatcher : public plants::Plant {
public:
	Dewcatcher();
	~Dewcatcher() override = default;

	// Java (:346-370). The effect needs Dewdrop, which is not ported.
	void activate(actors::Char* ch) override;

	// Java (:373-377): public static class Seed extends Plant.Seed.
	class Seed;

	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

// Java (:373-377). Nested two levels deep: the binary name carries two '$'.
class WandOfRegrowth::Dewcatcher::Seed : public plants::Plant::Seed {
public:
	Seed();
	~Seed() override = default;

	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

// Java (:380-415).
class WandOfRegrowth::Seedpod : public plants::Plant {
public:
	Seedpod();
	~Seedpod() override = default;

	// Java (:386-406). The effect needs Level::drop (a loud stub) and
	// Generator's seed table.
	void activate(actors::Char* ch) override;

	// Java (:409-413): public static class Seed extends Plant.Seed.
	class Seed;

	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

// Java (:409-413).
class WandOfRegrowth::Seedpod::Seed : public plants::Plant::Seed {
public:
	Seed();
	~Seed() override = default;

	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

// Java (:417-510). A neutral, immovable, static NPC with one hit point per
// turn of life; it enhances plants within wandLvl cells and is immune to Doom.
class WandOfRegrowth::Lotus : public actors::mobs::npcs::NPC {
public:
	Lotus();
	~Lotus() override = default;

	// Java: private void setLevel(int lvl) (:431-434). Private in Java but the
	// enclosing class is its only caller, and C++ gives an enclosing class no
	// access to a nested class's private members -- public here.
	void setLevel(int32_t lvl);

	// Java (:436-438).
	bool inRange(int32_t pos);

	// Java (:440-442).
	float seedPreservation();

	// Java (:444-447). Char::canInteract is not ported; this is the same
	// method shape, not a C++ override.
	bool canInteract(actors::Char* c);

	bool act() override;

	// Java (:461-464): the empty body.
	void damage(int32_t dmg, const Char::DamageSource& src) override;

	// Java (:466-469).
	bool add(const spd::Ref<actors::buffs::Buff>& buff) override;

	void destroy() override;

	// Java (:478-481).
	bool isInvulnerable(const char* effect) override;

	// Char::throwItems() is reached from Char::act() for every IMMOVABLE char
	// and the base port refuses loudly. A Lotus carries no belongings, so
	// Java's drop loop is empty; this override keeps that no-op reachable.
	void throwItems() override;

	// Java (:487-495).
	spd::String description() override;

	// Java (:497-509).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;

	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const;

private:
	// Java: private int wandLvl = 0; (:429)
	int32_t wandLvl = 0;
};

}  // namespace wands
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
