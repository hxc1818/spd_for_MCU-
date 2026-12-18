// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// HeroDisguise (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/HeroDisguise.java (84 lines): the Ring of Wealth's "disguise as
//   another hero class" FlavourBuff. Announced, lasting DURATION = 1000
//   turns, remembering the disguised HeroClass under Java's "class" key.
//
// REPRESENTATION: Java's nullable `HeroClass cls` is std::optional;
// getDisguise() hands it back like Java's getter. Bundle's enum fallback is
// Java's: a missing key restores HeroClass constant 0 (WARRIOR), exactly what
// Enum.valueOf's catch block did.
//
// SEAMS (documented at each site in the .cpp):
//   * fx(on) does the sprite swap (HeroSprite.disguise) and picks the random
//     HeroClass on first use. Java then calls GameScene.updateAvatar(), which
//     is a one-line hook in GameScene (lane C's file this wave): GameScene
//     owns its StatusPane privately and exposes no updateAvatar(). The
//     StatusPane-side call is updateAvatar(StatusPane&) below.
//   * HeroSprite::avatar(Hero&) now forwards getDisguise(), so the HUD avatar
//     shows the disguise once the scene refreshes it.
#pragma once

#include <optional>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace ui {
class StatusPane;
}  // namespace ui

namespace actors {
namespace buffs {

class HeroDisguise : public FlavourBuff {
public:
	// Java's instance initializer (:34-36): announced only.
	HeroDisguise();

	// Java: public static float DURATION = 1000f; (:41) -- not final.
	static float DURATION;

	// Java: public HeroClass getDisguise() (:44-46)
	std::optional<hero::HeroClass> getDisguise() const;

	// Java (:48-51).
	int32_t icon() override;
	// Java (:53-56).
	float iconFadePercent() override;
	// Java (:58-68).
	void fx(bool on) override;

	// Port-only: the StatusPane half of Java's GameScene.updateAvatar()
	// (GameScene.java:1356-1358, called at HeroDisguise.java:67). The scene
	// hook is one line and belongs to scenes/GameScene.* (lane C this wave):
	//   if (scene != nullptr && scene->statusPane_ != nullptr)
	//       HeroDisguise::updateAvatar(*scene->statusPane_);
	static void updateAvatar(ui::StatusPane& status);

	// Java (:70-82).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java: private HeroClass cls = null; (:38)
	std::optional<hero::HeroClass> cls_;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
