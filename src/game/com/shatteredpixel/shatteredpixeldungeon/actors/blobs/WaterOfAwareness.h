// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// WaterOfAwareness (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/
//   WaterOfAwareness.java (104 lines): the well of awareness.
//
// PORTED:
//   * affectHero() (:44-73): observing the belongings, revealing every SECRET
//     terrain cell, prolonging the Awareness buff and the Dungeon.observe()
//     refresh. The emitter/Identification VFX and GLog are skipped with
//     comments (rendering/log only).
//   * affectItem() (:75-87): identifying an unidentified item through the
//     ported ScrollOfIdentify::IDItem.
//   * landmark() (:89-92) -- the dotted Notes.Landmark name (Foliage.h).
//   * use(BlobEmitter) (:94-98) is GUARDED: BlobEmitter/Speck unported.
//   * tileDesc() (:100-103) -- the "desc" message.
//
// AWARENESS: delivered by the wave-24 buffs worker, so this worktree cannot
// compile-check the include. Java is Buff.affect( hero, Awareness.class,
// Awareness.DURATION ); the port uses Buff::prolong<Awareness> (the task
// contract) with a volatile kLinkAwareness thunk because the class is named
// only through the template/string.
//
// BELONGINGS.OBSERVE: Belongings::observe() is not ported. Its representable
// core (identify each equipped item, mark backpack EquipableItem/Wand cursed
// known, Item.updateQuickslot()) is reproduced in the .cpp; the
// ShardOfOblivion/GLog branches are unported.
//
// GameScene.discoverTile() is unported (rendering); Level::discover() and the
// heroFOV test ARE ported and run. Dungeon::observe() is a loud stub in this
// build (test hook: Dungeon::setObserveHookForTest).
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/WellWater.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace blobs {

class WaterOfAwareness : public WellWater {
public:
	WaterOfAwareness();

	// Java: @Override public Notes.Landmark landmark() (:89-92)
	const char* landmark() override;

	// Java: @Override public void use( BlobEmitter emitter ) (:94-98)
	void use(effects::BlobEmitter* emitter) override;

	// Java: @Override public String tileDesc() (:100-103)
	spd::String tileDesc() override;

	// -fno-rtti seams (see Blob.h).
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java: @Override protected boolean affectHero( Hero hero ) (:44-73)
	bool affectHero(const spd::Ref<hero::Hero>& hero) override;

	// Java: @Override protected Item affectItem( Item item, int pos ) (:75-87)
	spd::Ref<items::Item> affectItem(spd::Ref<items::Item> item,
	                                int32_t pos) override;
};

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
