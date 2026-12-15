// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.artifacts.
// SkeletonKey (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   artifacts/SkeletonKey.java (686 lines)
// on the minimal Artifact base (Artifact.h).
//
// PORTED:
//   * the instance initializer (:65-75): levelCap 10, charge/cap
//     3 + level()/2, INSERT default action;
//   * actions() (:79-88) and execute() (:90-111): the MagicImmune gate, the
//     equip/curse gates and curUser;
//   * gainExp() (:113-127): the level cap, the exp rollover and the upgrade;
//   * the targeter's decision body (:129-393) as onSelectTarget(): the
//     visited/mapped gate, the self-target rejection, every adjacent lock
//     branch (LOCKED_EXIT, LOCKED_DOOR, HERO_LKD_DR, CRYSTAL_DOOR, DOOR,
//     LOCKED_CHEST, CRYSTAL_CHEST), the character knock-back, the wall
//     placement direction search and the charge/exp spends;
//   * placeWall() (:466-477): the solid/blob check, Blob.seed, and the enemy
//     knock-back with the artifact proc;
//   * passiveBuff() (:395-398), charge() (:400-413), desc() (:415-428) and
//     upgrade() (:460-464);
//   * keyRecharge::act() (:430-458): the recharge curve, the Regeneration
//     gate, the multiplier, the rollover and the full reset;
//   * KeyWall (:479-567): alwaysVisible, evolve(), the seed/clear/fullyClear
//     flag hooks, onBuildFlagMaps/onUpdateCellFlags, use() and tileDesc();
//   * KeyReplacementTracker (:569-685): revivePersists, the three 26-entry
//     key-count arrays, setupKeysForDepth(), clearDepth(), the three
//     process*LockOpened() bookkeepers, processExcessKeys()'s guards and the
//     Bundle pair with Java's exact "iron_needed"/"golden_needed"/
//     "crystal_needed" keys.
//
// The CellSelector.Listener is UI; its decision is onSelectTarget(), and its
// prompt() is prompt(). The targeter runs synchronously here: headless there
// is no operate animation, so the Callback bodies execute inline after
// curUser.busy(), exactly the shape MasterThievesArmband established.
//
// FIELD NAME MAP: no Java field is renamed. The port adds one owner
// backpointer per non-static inner class (Java's implicit outer reference):
//
//   Java (implicit outer)      C++ field
//   keyRecharge.this$0         keyRecharge::key_ (SkeletonKey*)
//
// KeyWall and KeyReplacementTracker are static nested classes in Java and
// need none.
//
// REFUSALS AND REPRESENTABLE REDUCTIONS (each guarded, never silently dropped):
//   * isEquipped(hero) is KindofMisc's, which refuses when the ARTIFACT slot is
//     non-null; tests place the key in the misc slot.
//   * GameScene.selectCell, updateMap/updateFog, the sprite operate/idle
//     animations, Sample audio, CellEmitter particles and GLog lines are
//     UI/audio: execute() refuses when a GameScene exists, and the headless
//     callback runs without them.
//   * Notes is not ported: the crystal-door landmark removal and
//     processExcessKeys()'s keyCount/remove reach a loud refusal.
//   * Heap::open() and Level::drop() are loud stubs in this build, so the
//     chest-open and door-item-relocation callbacks abort at those calls.
//   * Blob.seed(KeyWall.class) goes through the class registry, whose
//     checked-in entry is still an unportedClass() stub (integration
//     regenerates it); a KeyWall already present in level.blobs is reused.
//   * GameScene.add(Blob) is not in the M1 GameScene port: with a scene the
//     call refuses, headless it is skipped (level.blobs already has the blob).
//   * Artifact.artifactProc() is not in the ported Artifact base; a file-local
//     exact copy runs the representable branches and refuses the GuidingLight
//     ones (that spell class is unported).
//   -fno-rtti identity: every nested class spells its JVM binary name.
#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/Artifact.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace artifacts {

class SkeletonKey : public Artifact {
public:
	// Java (:77): public static final String AC_INSERT = "INSERT";
	static constexpr const char* AC_INSERT = "INSERT";

	SkeletonKey();
	~SkeletonKey() override = default;

	// Java (:430-458), (:479-567), (:569-685). Declared first so the members
	// below name the nested types; defined after the class.
	class keyRecharge;
	class KeyWall;
	class KeyReplacementTracker;

	// Java (:79-88).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:90-111).
	void execute(actors::hero::Hero* hero, const spd::String& action) override;

	// Java (:113-127).
	void gainExp(int32_t xpGain);

	// Java (:129-393): the CellSelector.Listener body. Java's nullable Integer
	// target is std::optional; a null selection returns immediately.
	void onSelectTarget(std::optional<int32_t> target);

	// Java (:395-398).
	spd::Ref<ArtifactBuff> passiveBuff() override;

	// Java (:400-413).
	void charge(actors::hero::Hero* target, float amount) override;

	// Java (:415-428).
	spd::String desc() override;

	// Java (:460-464).
	Item& upgrade() override;

	// Java (:390-392): the targeter prompt.
	spd::String prompt();

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

private:
	// Java (:466-477).
	void placeWall(int32_t pos, int32_t knockbackDIR);
};

// Java (:430-458), out of line. The Java inner class has an implicit outer
// reference; the port keeps it explicitly (`key_`), set by
// SkeletonKey::passiveBuff().
class SkeletonKey::keyRecharge : public Artifact::ArtifactBuff {
public:
	SkeletonKey* key_ = nullptr;

	// Java (:432-457).
	bool act() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java (:479-567): a Blob of spectral wall, always visible, which marks its
// cells solid/los-blocking while it lives.
class SkeletonKey::KeyWall : public actors::blobs::Blob {
public:
	// Java's instance initializer (:481-483): alwaysVisible = true.
	KeyWall();

	// Java (:518-521).
	void seed(levels::Level& level, int32_t cell, int32_t amount) override;

	// Java (:524-528).
	void clear(int32_t cell) override;

	// Java (:531-534).
	void fullyClear() override;

	// Java (:537-543).
	void onBuildFlagMaps(levels::Level& l) override;

	// Java (:546-554).
	void onUpdateCellFlags(levels::Level& l, int32_t cell) override;

	// Java (:557-560): the particle pour is UI; the emitter pointer is kept.
	void use(effects::BlobEmitter* emitter) override;

	// Java (:563-565).
	spd::String tileDesc() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	// Blob has no messageClass in the port (its Java class only needs it for
	// tileDesc), so this is a new method rather than an override.
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const;

protected:
	// Java (:486-515).
	void evolve() override;
};

// Java (:569-685): survives revival, tracks how many keys each depth still
// needs so the skeleton key can discard the ones it replaces.
class SkeletonKey::KeyReplacementTracker : public actors::buffs::Buff {
public:
	// Java (:665-667): public static String save keys (not final in Java).
	static constexpr const char* IRON_NEEDED = "iron_needed";
	static constexpr const char* GOLDEN_NEEDED = "golden_needed";
	static constexpr const char* CRYSTAL_NEEDED = "crystal_needed";

	// Java (:571-581): three int[26] arrays, every entry -1 ("unknown").
	std::vector<int> ironKeysNeeded;
	std::vector<int> goldenKeysNeeded;
	std::vector<int> crystalKeysNeeded;

	KeyReplacementTracker();

	// Java (:583-603).
	void setupKeysForDepth();

	// Java (:606-610).
	void clearDepth();

	// Java (:612-618).
	void processIronLockOpened();

	// Java (:620-626).
	void processGoldLockOpened();

	// Java (:628-634).
	void processCrystalLockOpened();

	// Java (:636-663). PARTIAL: the Notes bookkeeping refuses (see header).
	void processExcessKeys();

	// Java (:669-683).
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
