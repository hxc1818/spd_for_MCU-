// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. RecallInscription (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   spells/RecallInscription.java (176 lines)
//
// PORTED:
//   * INSTANCE, icon() (:52-55), desc() (:57-60), canCast()'s talent and
//     tracker gate (:130-135);
//   * chargeUse() (:103-128): the tracker's item class decides 0/2/3/4/6/8,
//     through the same ExoticScroll/Scroll/Runestone assignability tests;
//   * onCast() (:62-101): the registry reconstruction, setCurrent(), the
//     Scroll read path, the Runestone activate/throw split and the tracker
//     detach;
//   * the nested UsedItemTracker (:137-174): POSITIVE, GLYPH_RECALL icon, the
//     fade, the description and the "item" save key.
//
// REPRESENTATION DECISIONS:
//   * HeroIcon is UI-only; icon() returns the Java id 45 with a comment.
//   * Java's `Class<? extends Item> item` is `const spd::Class*` -- the
//     registry entry, so identity comparisons keep Java's Class semantics and
//     Bundle::putClass/getClass round-trip the exact Java save shape.
//   * `X.class.isAssignableFrom(item)` has no hierarchy table on spd::Class.
//     The port instantiates the class through the registry and asks the
//     instance's isInstanceOf() instead -- the same question Java's
//     reflection answered. An unregistered class refuses loudly.
//   * ShatteredPixelDungeon.runOnRenderThread(item.doThrow) is a thread
//     deferral; the port is single-threaded, so doThrow() runs directly at the
//     same point of the flow (documented at the call site).
//
// UNPORTED DEPENDENCIES / TODOs (named at the call site):
//   * hero.sprite.operate(), Enchanting.show() and the render-thread
//     deferral.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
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

// Java: public class RecallInscription extends ClericSpell (:48).
class RecallInscription : public ClericSpell {
public:
	// Java (:137-174): public static class UsedItemTracker extends FlavourBuff.
	class UsedItemTracker;

	// Java: public static RecallInscription INSTANCE =
	// new RecallInscription(); (:50).
	static RecallInscription& INSTANCE;

	RecallInscription() = default;
	~RecallInscription() override = default;

	// Java (:52-55).
	int32_t icon() override;

	// Java (:57-60).
	spd::String desc() override;

	// Java (:62-101).
	void onCast(items::artifacts::HolyTome& tome, Hero& hero) override;

	// Java (:103-128).
	float chargeUse(Hero& hero) override;

	// Java (:130-135).
	bool canCast(Hero& hero) override;

	const messages::MessageClass* messageClass() const override;
};

// Java (:137-174).
class RecallInscription::UsedItemTracker : public buffs::FlavourBuff {
public:
	// Java: public Class<?extends Item> item; (:143) -- the registry entry.
	const spd::Class* item = nullptr;

	// Java's instance initializer (:139-141): POSITIVE.
	UsedItemTracker();

	// Java (:145-148): BuffIndicator.GLYPH_RECALL.
	int32_t icon() override;

	// Java (:150-154).
	float iconFadePercent() override;

	// Java (:156-159).
	spd::String desc() override;

	// Java (:163-173).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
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
