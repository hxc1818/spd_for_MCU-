// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Corrosion (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Corrosion.java (151 lines): a NEGATIVE, announced DOT buff whose
//   damage grows every turn (by 1 up to depth/2+2, then by 0.5) and whose
//   remaining duration ticks down each act (:103-121).
//     * set(duration, damage) keeps the longest duration and the highest
//       damage; extend() adds duration;
//     * totalIncomingDMG() replays the same growth over ceil(left) turns.
//
// The optional `source` Class (read by onDeath) is the port's registry Class
// pointer: with every source class unported, a save restores it as null,
// exactly like Java's Class.forName finding a class the port has no C++
// counterpart for.
//
// The Hero.Doom hook is ported (Hero.h): onDeath() is an override with
// Java's body. tintIcon(Image&) is ported (noosa Image/Visual exist).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Corrosion : public Buff, public Buff::DOTbuff, public hero::Hero::Doom {
public:
	Corrosion();

	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	void set(float duration, int damage);
	void set(float duration, int damage, const spd::Class* source);
	void extend(float duration);

	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	spd::String iconTextDisplay() override;
	spd::String desc() override;

	bool act() override;
	void detach() override;

	int32_t totalIncomingDMG() override;
	Buff::DOTbuff* asDOTbuff() override { return this; }

	// Java: @Override public void onDeath() (:123-131).
	void onDeath() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

protected:
	// Java: private float damage = 1; (:36) / protected float left; (:37) /
	// private Class source; (:40)
	float damage = 1.0f;
	float left = 0.0f;
	const spd::Class* source = nullptr;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
