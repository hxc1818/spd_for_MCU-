// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.TargetedCell
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   TargetedCell.java
//
// WHAT THIS IS: the red targeting reticle drawn on a cell for a fixed time.
// A static SparseArray keeps the live reticles by cell so Actor's time fix can
// shift them all; update() fades and shrinks the reticle and removes it from
// the table when it dies. It is Bundlable (pos/time survive a save).
//
// PORT NOTES
//   * The reticle texture is Icons.get( Icons.TARGET ): reset() copies it from
//     ui::get( ui::Icons::TARGET ) exactly like Java, or from an injected
//     texture when setTexture() was called first (host seam).
//   * `camera = null` is `camera_ = nullptr` here: Gizmo's Java field `camera`
//     is the private `camera_` in the port (Gizmo.h).
//   * Java's `private float alpha` conflicts with Visual's alpha(float)
//     method, so the field is `alpha_` (documented deviation).
//   * `cells` stores TargetedCell POINTERS: Java's SparseArray pinned its
//     entries, but the C++ reticle is owned by the scene Group
//     (spd::Ref<Gizmo>); the table is a non-owning index, exactly like
//     Dungeon's actor tables that hold raw pointers.
//   * GameScene::targetedCell( int pos, float delay ) and its targetedCells
//     group are ported (Wave 64): the group owns the reticles and this table
//     indexes them by cell. Because the table does not own, it can only hold
//     cells owned elsewhere - the scene group, or the Level between a restore
//     and the next GameScene; GameScene::destroy() drops their entries.
//   * Java's save round-trip is ported too (Wave 65): Level stores this
//     table's value list under `targeted_cells`, restore re-indexes the saved
//     cells as Level-owned Refs, and GameScene::create() adopts them into its
//     group before they expire.
#pragma once

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/utils/SparseArray.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

class TargetedCell : public watabou::noosa::Image, public spd::Bundlable {
public:
	// Java: public int pos; public float time; (:29-30)
	int pos = 0;
	float time = 0;

	// Java: public static SparseArray<TargetedCell> cells = new SparseArray<>();
	// (:34)
	inline static watabou::utils::SparseArray<TargetedCell*> cells;

	~TargetedCell() override;

	// Java: public void reset( int pos, float time ) (:36-53)
	void reset(int cellPos, float timeValue);

	// Java: @Override public void update() (:55-72)
	void update() override;

	void destroy() override;

	// Java: public static void fixTime(float min) (:74-80)
	static void fixTime(float min);

	// Java: @Override public void storeInBundle(Bundle bundle) (:86-89)
	void storeInBundle(spd::Bundle& bundle) const override;
	// Java: @Override public void restoreFromBundle(Bundle bundle) (:91-94)
	void restoreFromBundle(spd::Bundle& bundle) override;
	const char* javaClassName() const override;

	// Host seam: the target icon (Java: Icons.get( Icons.TARGET )).
	static void setTexture(const spd::Ref<watabou::noosa::Texture>& targetIcon);

private:
	// Java: private float alpha; (:32) -- renamed, see the header note.
	float alpha_ = 0;

	inline static spd::Ref<watabou::noosa::Texture> targetIcon_;
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
