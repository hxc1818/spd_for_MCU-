// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// WaterOfHealth (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/
//   WaterOfHealth.java (116 lines): the well of health.
//
// PORTED:
//   * affectHero() (:50-77): the alive check, cure() (see below), the
//     equipped-item uncurse, the full heal and the hero interrupt.
//   * affectItem() (:79-99): filling a non-full Waterskin and uncursing an
//     item through ScrollOfRemoveCurse's ported helpers.
//   * landmark() (:101-104) -- the dotted Notes.Landmark name (Foliage.h).
//   * use(BlobEmitter) (:106-110) is GUARDED: BlobEmitter/Speck unported.
//   * tileDesc() (:112-115) -- the "desc" message.
//
// CURE: PotionOfHealing::cure(Char) is NOT ported (only the generated potion
// class exists, without the static helpers). Its whole body is Buff.detach()
// calls, so affectHero() detaches the same buffs by name here; Drowsy is
// unported and gets a comment instead. The eight buff classes are named only
// as strings, hence the volatile thunks in the .cpp.
//
// UNCURSE EQUIPPED: Belongings::uncurseEquipped() is not ported either. Java's
// whole body is ScrollOfRemoveCurse.uncurse( owner, armor(), weapon(),
// artifact(), misc(), ring(), secondWep() ), which IS ported, so the exact
// delegation is inlined in affectHero().
//
// HUNGER: Hunger is unported, so `hero.buff(Hunger.class).satisfy(...)` is
// skipped with a comment (no representable state).
// VIAL OF BLOOD: unported; delayBurstHealing() is taken as its no-trinket
// default false, so Java's direct `hero.HP = hero.HT` branch runs. The delayed
// Healing branch is not representable anyway (Healing::setHeal with
// applyVialEffect=true refuses loudly).
// ANKH: unported; a stand-in claiming its name refuses loudly.
// VFX/audio/GLog (Sample, Speck, CellEmitter, ShaftParticle, showStatusWithIcon,
// GLog) are skipped with comments -- rendering/log only.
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

class WaterOfHealth : public WellWater {
public:
	WaterOfHealth();

	// Java: @Override public Notes.Landmark landmark() (:101-104)
	const char* landmark() override;

	// Java: @Override public void use( BlobEmitter emitter ) (:106-110)
	void use(effects::BlobEmitter* emitter) override;

	// Java: @Override public String tileDesc() (:112-115)
	spd::String tileDesc() override;

	// -fno-rtti seams (see Blob.h).
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java: @Override protected boolean affectHero( Hero hero ) (:50-77)
	bool affectHero(const spd::Ref<hero::Hero>& hero) override;

	// Java: @Override protected Item affectItem( Item item, int pos ) (:79-99)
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
