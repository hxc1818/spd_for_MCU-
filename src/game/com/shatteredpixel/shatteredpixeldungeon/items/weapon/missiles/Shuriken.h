// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.Shuriken (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   missiles/Shuriken.java (83 lines)
//
// PORTED:
//   * the instance initialiser's data (:33-40): tier = 2, baseUses = 5 and
//     hitSoundPitch = 1.2f;
//   * max(int) (:42-46): 4*tier + (tier == 1 ? 2*lvl : tier*lvl), with the
//     using-declaration that keeps MissileWeapon::max() visible;
//   * castDelay() (:57-60): zero delay while no ShurikenInstantTracker is on
//     the user, MissileWeapon's delay otherwise -- fully real;
//   * the nested ShurikenInstantTracker (:62-81): DURATION = 20, icon(),
//     iconFadePercent() and its identity seams. tintIcon() is a LOUD STUB
//     (com.watabou.noosa.Image is unported).
//
// PARTIAL: onThrow() (:48-55) calls super.onThrow() first, and
// MissileWeapon::onThrow is a loud stub in this build. The tracker tail is
// written out after it for the day the base lands, but is unreachable today.
//
// ASSETS: image = ItemSpriteSheet.SHURIKEN and
// hitSound = Assets.Sounds.HIT_STAB are unported asset constants; image_
// stays 0 and hitSound_ stays empty. hitSoundPitch (1.2f) is kept.
//
// ICON ID: Java's icon() returns BuffIndicator.THROWN_WEP, which is 85
// (BuffIndicator.java:138). ui/BuffIndicator.h does not carry that constant
// yet and is outside this worker's files, so the verbatim id is used.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace missiles {

class Shuriken : public MissileWeapon {
public:
	// Java (:33-40): the instance initialiser.
	Shuriken();

	// Java (:42-46).
	using MissileWeapon::max;
	int max(int32_t lvl) override;

	// Java (:48-55). PARTIAL -- super.onThrow() is the base's loud stub; the
	// tracker tail after it is unreachable today.
	void onThrow(int32_t cell) override;

	// Java (:57-60).
	float castDelay(actors::Char* user, int32_t cell) override;

	// Java (:62-81): a static nested FlavourBuff.
	class ShurikenInstantTracker : public actors::buffs::FlavourBuff {
	public:
		// Java: public static int DURATION = 20; (:64) -- non-final, so a
		// mutable static, exactly like Java.
		static int32_t DURATION;

		// Java (:66-69).
		int32_t icon() override;

		// Java (:71-74). LOUD STUB: com.watabou.noosa.Image is unported.
		void tintIcon(watabou::noosa::Image& icon) override;

		// Java (:76-79).
		float iconFadePercent() override;

		// -fno-rtti seams (see Item.h).
		const char* javaClassName() const override;
		bool isInstanceOf(const char* javaClassName) const override;
		const messages::MessageClass* messageClass() const override;
	};

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace missiles
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
