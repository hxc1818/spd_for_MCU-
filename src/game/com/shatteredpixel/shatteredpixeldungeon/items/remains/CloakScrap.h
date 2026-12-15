// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.remains.
// CloakScrap (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/remains/
//   CloakScrap.java (43 lines): the instance initialiser (image only -- an
//   unported asset id) and doEffect(Hero) (:37-42):
//
//     ArtifactRecharge.chargeArtifacts(hero, 4f);
//     ScrollOfRecharging.charge(hero);
//     Sample.INSTANCE.play(Assets.Sounds.CHARGEUP);
//
// PORTED: both calls. ArtifactRecharge::chargeArtifacts is the ported helper
// (it refuses only if an artifact buff is actually attached, which Artifact.h
// documents); ScrollOfRecharging::charge is the ported sprite-burst helper.
// SKIPPED (presentation only, documented): the CHARGEUP sound -- Assets.Sounds
// and its id are unported.
//
// ASSETS: image = ItemSpriteSheet.CLOAK_SCRAP is not reproducible; image_
// keeps Item's default 0 (the Dagger policy).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/remains/RemainsItem.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace remains {

class CloakScrap : public RemainsItem {
public:
	CloakScrap();

	// Java (:37-42).
	void doEffect(actors::hero::Hero* hero) override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace remains
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
