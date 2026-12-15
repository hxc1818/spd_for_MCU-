// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// LifeLink (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/LifeLink.java (84 lines): a POSITIVE, announced FlavourBuff that ties
//   two actors together. `object` is the other actor's id; detach() cascades:
//   when the linked char is no longer active, every LifeLink on the partner
//   pointing back at it is detached too. The buff draws HERB_HEALING tinted
//   magenta, and its fade is the remaining time over the talent-scaled
//   duration.
//
// `object` stays a PUBLIC field (not just the buffObject() seam): Java call
// sites set it directly after Buff.append/prolong
// (`...LifeLink.class, duration).object = ally.id()`), so the port keeps the
// same spelling. buffObject() exposes it to the -fno-rtti seam as well.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class LifeLink : public FlavourBuff {
public:
	// Java: public int object = 0; (:34) -- the id of the linked actor.
	int32_t object = 0;

	// Java's instance initializer (:38-41): POSITIVE + announced.
	LifeLink();

	// Java (:43-54): super.detach(), then the partner's back-links.
	void detach() override;

	// Java (:56-66): the "object" save key.
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	int32_t icon() override;

	// Java (:73-76): icon.hardlight(1, 0, 1).
	void tintIcon(watabou::noosa::Image& icon) override;

	// Java (:78-82).
	float iconFadePercent() override;

	// The Buff.h seam for Java's public `object` field.
	int32_t buffObject() const override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
