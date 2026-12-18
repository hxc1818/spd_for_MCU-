// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.quest.CeremonialCandle
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/quest/
//   CeremonialCandle.java (191 lines)
//
// PORTED:
//   * the instance initializer (:45-55): THROW as default action, unique and
//     stackable, and the aflame flag;
//   * isUpgradable() = false / isIdentified() = true (:58-66);
//   * doDrop()/onThrow()/doPickUp() (:68-88) keep Java's order (super first,
//     then aflame = false and checkCandles());
//   * the Bundlable pair (:92-104) with Java's exact "aflame" key;
//   * checkCandles() (:113-190): the RegularLevel/RitualSiteRoom guards, the
//     four neighbour heaps, the all-candles test, the NewbornFireElemental
//     placement and the PrisonLevel music hook;
//   * emitter() (:112-120): while aflame, a fresh Emitter at (6, 0) pouring
//     ElmoParticle.FACTORY; otherwise Item's null.
//
// SKIPPED, AT THEIR JAVA CALL SITES:
//   * the heap sprite refresh in checkCandles() and the CellEmitter bursts /
//     Sample sound -- rendering and audio only.
//
// UNPORTED DEPENDENCY: RitualSiteRoom is not ported, so no room object can
// answer to its class name and checkCandles() returns at the room guard in
// this build -- exactly Java's result when the ritual cell is in another room
// type. The rest of the body is written so the port works unchanged once the
// room lands.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace quest {

class CeremonialCandle : public Item {
public:
	// Java: public static int ritualPos; (:44) -- set by the wandmaker quest.
	static int32_t ritualPos;

	// Java: public static String AFLAME = "aflame"; (:90)
	static constexpr const char* AFLAME = "aflame";

	CeremonialCandle();
	~CeremonialCandle() override = default;

	// Java: public boolean aflame = false; (:90)
	bool aflame = false;

	// Java (:58-61) / (:63-66).
	bool isUpgradable() override;
	bool isIdentified() override;

	// Java: @Override public void doDrop(Hero hero) (:68-73)
	void doDrop(actors::hero::Hero* hero) override;

	// Java: @Override protected void onThrow(int cell) (:75-80)
	void onThrow(int32_t cell) override;

	// Java: @Override public boolean doPickUp(Hero hero, int pos) (:82-88)
	bool doPickUp(actors::hero::Hero* hero, int32_t pos) override;
	using Item::doPickUp;

	// Java (:92-104).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java (:112-120).
	watabou::noosa::particles::Emitter* emitter() override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

private:
	// Java: private static void checkCandles() (:113-190)
	static void checkCandles();
};

}  // namespace quest
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
