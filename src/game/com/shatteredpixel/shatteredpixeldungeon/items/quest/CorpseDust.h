// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.quest.CorpseDust
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/quest/
//   CorpseDust.java (194 lines)
//
// PORTED:
//   * the instance initializer (:41-48): cursed + cursedKnown + unique;
//   * actions() returning an empty list (:50-53) -- "yup, no dropping this
//     one";
//   * isUpgradable() = false / isIdentified() = true (:55-63);
//   * doPickUp() (:65-73): the base pickup then Buff.affect(hero,
//     DustGhostSpawner.class) (GLog.n is unported text output);
//   * onDetach() (:75-81): the attached spawner's dispel();
//   * DustGhostSpawner (:83-163): the revivePersists initializer, act()'s
//     wraith-summoning power model, dispel(), and the "spawnpower" save key;
//   * DustWraith (:165-192): the atkCount attack-score penalty and the
//     "atk_count" save key.
//
// SKIPPED, AT THEIR JAVA CALL SITES:
//   * Sample/Music and the render-thread music fade in dispel() -- audio and
//     UI only;
//   * Dungeon.level.playLevelMusic() inside that callback.
//
// C++ SHADOW, NOT AN OVERRIDE: DustWraith::attack(Char, float, float, float)
// shadows Char's non-virtual four-argument attack (the frozen base, same as
// Goo/DM300 in this tree); calls through Char* bind Char's body. Documented at
// the definition in the .cpp.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Wraith.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace quest {

class CorpseDust : public Item {
public:
	CorpseDust();
	~CorpseDust() override = default;

	// Java: @Override public ArrayList<String> actions(Hero hero) (:50-53)
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:55-58) / (:60-63).
	bool isUpgradable() override;
	bool isIdentified() override;

	// Java: @Override public boolean doPickUp(Hero hero, int pos) (:65-73)
	bool doPickUp(actors::hero::Hero* hero, int32_t pos) override;
	using Item::doPickUp;

	// Java: @Override protected void onDetach() (:75-81)
	void onDetach() override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

	// Forward declarations; the nested classes are defined after this class,
	// as C++ requires (see the definitions below).
	class DustGhostSpawner;
	class DustWraith;
};

// Java: public static class DustGhostSpawner extends Buff (:83-163).
class CorpseDust::DustGhostSpawner : public actors::buffs::Buff {
public:
	DustGhostSpawner();
	~DustGhostSpawner() override = default;

	// Java (:85): int spawnPower = 0; -- package-private in Java, public here
	// so tests can pin the save round-trip.
	int32_t spawnPower = 0;

	// Java: @Override public boolean act() (:94-146)
	bool act() override;

	// Java: public void dispel() (:148-161)
	void dispel();

	// Java (:150-156): private static final String SPAWNPOWER.
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java: public static class DustWraith extends Wraith (:165-192).
class CorpseDust::DustWraith : public actors::mobs::Wraith {
public:
	DustWraith();
	~DustWraith() override = default;

	// Java: private int atkCount = 0; (:167). Public here so tests can pin the
	// save round-trip.
	int32_t atkCount = 0;

	// Java: @Override public boolean attack(Char enemy, float dmgMulti,
	// float dmgBonus, float accMulti) (:170-181).
	// C++ SHADOW, NOT AN OVERRIDE -- see the header note.
	bool attack(actors::Char* enemy, float dmgMulti, float dmgBonus,
	            float accMulti);

	// Java (:183-190).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
};

}  // namespace quest
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
