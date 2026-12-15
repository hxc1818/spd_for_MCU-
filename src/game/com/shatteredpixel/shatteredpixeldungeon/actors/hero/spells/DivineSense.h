// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. DivineSense (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   spells/DivineSense.java (109 lines)
//
// PORTED:
//   * INSTANCE, icon() (:44-47), chargeUse() = 2 (:49-52), canCast()'s talent
//     gate (:54-57) and onCast() (:59-77): the tracker on the hero (and on a
//     Life-Linked powered ally), Dungeon.observe(), hero.next() and
//     onSpellCast();
//   * desc() (:79-81);
//   * the nested DivineSenseTracker (:83-107): DURATION = 50f, POSITIVE, the
//     remaining-time fade and detach()'s observe().
//
// REPRESENTATION DECISIONS:
//   * HeroIcon is UI-only; icon() returns the Java id 47 with a comment.
//   * PowerOfMany is unported, so its getPoweredAlly() is the Java body
//     itself: a scan for PowerOfMany$PowerBuff, which is a Buff and can be
//     queried by name. LifeLinkSpell$LifeLinkSpellBuff is likewise a name.
//
// UNPORTED DEPENDENCIES / TODOs (named at the call site):
//   * Sample/Assets audio, SpellSprite.show() and hero.sprite.operate();
//   * GameScene.updateFog() in the tracker's detach().
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/ClericSpell.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace spells {

// Java: public class DivineSense extends ClericSpell (:40).
class DivineSense : public ClericSpell {
public:
	// Java (:83-107): public static class DivineSenseTracker extends
	// FlavourBuff.
	class DivineSenseTracker : public buffs::FlavourBuff {
	public:
		// Java: public static final float DURATION = 50f; (:85).
		static constexpr float DURATION = 50.0f;

		// Java's instance initializer (:87-89): POSITIVE.
		DivineSenseTracker();

		// Java (:91-94): BuffIndicator.HOLY_SIGHT.
		int32_t icon() override;

		// Java (:96-99).
		float iconFadePercent() override;

		// Java (:101-106).
		void detach() override;

		const char* javaClassName() const override;
		bool isInstanceOf(const char* javaClassName) const override;
		const messages::MessageClass* messageClass() const override;
	};

	// Java: public static final DivineSense INSTANCE (:42).
	static DivineSense& INSTANCE;

	DivineSense() = default;
	~DivineSense() override = default;

	// Java (:44-47).
	int32_t icon() override;

	// Java (:49-52).
	float chargeUse(Hero& hero) override;

	// Java (:54-57).
	bool canCast(Hero& hero) override;

	// Java (:59-77).
	void onCast(items::artifacts::HolyTome& tome, Hero& hero) override;

	// Java (:79-81).
	spd::String desc() override;

	const messages::MessageClass* messageClass() const override;
};

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
