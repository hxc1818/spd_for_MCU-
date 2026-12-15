// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.artifacts.
// TalismanOfForesight (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   artifacts/TalismanOfForesight.java (446 lines)
// on the minimal Artifact base (Artifact.h).
//
// PORTED:
//   * the instance initializer (:56-67): exp 0, levelCap 10, charge 0,
//     partial 0, chargeCap 100, SCRY default action;
//   * actions() (:71-80) and execute(SCRY) (:82-93): the equip / 5% charge
//     gates, with the cell selector itself guarded (see below);
//   * passiveBuff() (:95-98), charge() (:100-116), desc() (:118-132) and
//     maxDist() (:134-136);
//   * the scry listener body (:138-268) as onSelectScry()/scryPrompt():
//     the 2-tile minimum, the two Ballistica distance clamps, the
//     160*0.95^dist cone, the map/secret discovery loop, CharAwareness and
//     HeapAwareness appends, CharDetectTracker affects, the exp/level-up
//     accounting and the charge spend;
//   * the Bundle pair (:272-286) with Java's exact "warn" key;
//   * Foresight::act() (:290-315): the charge curve
//     (0.067 + 0.0067*level, times rechargeSpeedMultiplier), the rollover and
//     the full-charge reset;
//   * Foresight::checkAwareness() (:317-367): the 7x7 scan for a searchable
//     secret trap in the hero's FOV and the warn flag (the hero interrupt is
//     real; the GLog line is UI);
//   * Foresight::charge(int) (:369-374) and icon() (:376-382);
//   * CharDetectTracker (:270) -- an empty Buff marker;
//   * CharAwareness (:385-410) and HeapAwareness (:412-444): durations are
//     Java's (5 + 2*level), the char id / heap pos are recorded, the Bundle
//     keys are "char_id" and "pos"/"depth"/"branch" in Java's order, and
//     detach() refreshes vision through Dungeon.observe().
//
// REFUSALS AND REPRESENTABLE REDUCTIONS (each guarded, never silently
// dropped):
//   * isEquipped(hero) is KindofMisc's, which refuses when the ARTIFACT slot is
//     non-null; tests place the talisman in the misc slot.
//   * CellSelector/GameScene.selectCell is UI and unported: execute(SCRY)
//     refuses when a GameScene exists; the listener body is onSelectScry(),
//     callable directly.
//   * GameScene.checkedCell(), GameScene.discoverTile(), GameScene.updateFog()
//     and ScrollOfMagicMapping.discover() are rendering / particle work (the
//     last is a loud VFX stub). They are skipped with a comment, the
//     WandOfPrismaticLight rule; Dungeon.level.discover() IS called for real.
//   * curUser.sprite.zap(), Sample audio, GLog lines and Catalog.countUse()
//     are sprite/audio/log/statistics work and are skipped with a comment.
//   * Dungeon.observe() is a loud stub unless a test hook is installed;
//     Dungeon.hero.checkVisibleMobs() is called exactly like Java.
//   * CharAwareness/HeapAwareness detach() calls Dungeon.observe(); with no
//     test hook that is the port's loud stub, exactly like the other stubs.
//   * Regeneration IS ported here, so Foresight::act() calls its real
//     regenOn().
//   * Mimic, ScrollOfMagicMapping and TenguDartTrap are all ported; the
//     Mimic family test is the -fno-rtti name check (Char has no
//     isInstanceOf), the same seam MasterThievesArmband uses.
//   * Ballistica, ConeAOE, PathFinder, Heap and Level::discover are ported.
//   * GameScene.updateFog() has no C++ declaration; it is the tilemap layer.
//
// FIELD NAME MAP: no Java field is renamed; the inherited Artifact fields keep
// Artifact.h's map (charge -> charge_, activeBuff -> activeBuff_).
#pragma once

#include <cstdint>
#include <optional>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/Artifact.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace artifacts {

// Java: public class TalismanOfForesight extends Artifact (:54).
class TalismanOfForesight : public Artifact {
public:
	// Java (:69): public static final String AC_SCRY = "SCRY";
	static constexpr const char* AC_SCRY = "SCRY";

	TalismanOfForesight();
	~TalismanOfForesight() override = default;

	// Java (:288-383) / (:270) / (:385-444). Declared first so the members
	// below name the nested types; defined after the class.
	class Foresight;
	class CharDetectTracker;
	class CharAwareness;
	class HeapAwareness;

	// Java (:71-80).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:82-93).
	void execute(actors::hero::Hero* hero, const spd::String& action) override;

	// Java (:95-98).
	spd::Ref<ArtifactBuff> passiveBuff() override;

	// Java (:100-116).
	void charge(actors::hero::Hero* target, float amount) override;

	// Java (:118-132).
	spd::String desc() override;

	// The scry listener body (:138-268). Java's nullable Integer target is
	// std::optional; a null selection returns immediately.
	void onSelectScry(std::optional<int32_t> target);

	// Java (:264-267): the prompt.
	spd::String scryPrompt();

	// Java (:274-286).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

private:
	// Java (:134-136).
	float maxDist();

	// Java (:286): private boolean warn = false;
	bool warn = false;
};

// Java (:288-383), out of line. The Java inner class has an implicit outer
// reference; the port keeps it explicitly (`talisman_`), set by
// TalismanOfForesight::passiveBuff().
class TalismanOfForesight::Foresight : public Artifact::ArtifactBuff {
public:
	TalismanOfForesight* talisman_ = nullptr;

	// Java (:290-315).
	bool act() override;

	// Java (:317-367). Called by Hero in Java; public like Java's.
	void checkAwareness();

	// Java (:369-374). Java's parameter is `boost`.
	void charge(int32_t boost);

	// Java (:376-382).
	int32_t icon() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java (:270): public static class CharDetectTracker extends Buff{}
class TalismanOfForesight::CharDetectTracker : public actors::buffs::Buff {
public:
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java (:385-410): public static class CharAwareness extends FlavourBuff.
class TalismanOfForesight::CharAwareness
	: public actors::buffs::FlavourBuff {
public:
	// Java (:387): public int charID;
	int32_t charID = 0;

	// Java (:391-396).
	void detach() override;

	// Java (:398-408).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java (:412-444): public static class HeapAwareness extends FlavourBuff.
class TalismanOfForesight::HeapAwareness
	: public actors::buffs::FlavourBuff {
public:
	// Java's field initializers read Dungeon.depth/branch, which live in the
	// .cpp (Dungeon.h), so the constructor runs them.
	HeapAwareness();

	// Java (:414-416).
	int32_t pos = 0;
	int32_t depth = 0;
	int32_t branch = 0;

	// Java (:422-427).
	void detach() override;

	// Java (:429-443).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace artifacts
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
