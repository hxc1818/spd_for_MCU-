// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.remains.
// CloakScrap (SPN v4.0.3), implementation. CloakScrap.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/remains/CloakScrap.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ArtifactRecharge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRecharging.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace remains {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.remains.CloakScrap";

}  // namespace

// Java's instance initialiser (:33-35): image = ItemSpriteSheet.CLOAK_SCRAP,
// an unported asset id (see the header).
CloakScrap::CloakScrap() {
	image_ = sprites::ItemSpriteSheet::CLOAK_SCRAP;
}

// Java (:37-42).
void CloakScrap::doEffect(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"CloakScrap::doEffect: hero is null (Java NPE'd at "
			"chargeArtifacts, CloakScrap.java:39)");
	}

	// Java (:39).
	actors::buffs::ArtifactRecharge::chargeArtifacts(*hero, 4.0f);

	// Java (:40): the energy-particle burst; the ported helper keeps the
	// sprite guard and skips the particles.
	scrolls::ScrollOfRecharging::charge(*hero);

	// Java (:41): Sample.INSTANCE.play(Assets.Sounds.CHARGEUP) -- audio only;
	// the sound id is an unported Assets constant.
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* CloakScrap::javaClassName() const {
	return kName;
}

const messages::MessageClass* CloakScrap::staticMessageClass() {
	static const messages::MessageClass kCloakScrapClass{
		kName, RemainsItem::staticMessageClass()};
	return &kCloakScrapClass;
}

const messages::MessageClass* CloakScrap::messageClass() const {
	return staticMessageClass();
}

bool CloakScrap::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       RemainsItem::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredCloakScrap = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.remains.CloakScrap",
	CloakScrap);

}  // namespace

}  // namespace remains
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
