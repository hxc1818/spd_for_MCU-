// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.plants.Plant
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/plants/
//   Plant.java (253 lines)
// for the plant core and the nested seed item type:
//
//   * image/pos, the Bundlable format (only the "pos" key, :109-119),
//     name()/desc() (:121-131) and the MessageClass surface;
//   * trigger() (:60-80): the Hero interrupt/Barkskin talent, the
//     NATURES_AID branch on a visible cell, wither(), activate() and the
//     Bestiary record;
//   * wither() (:84-107): uproot, the leaf burst, the Lotus seed
//     preservation scan and the seed re-drop (Rotberry's seed excepted);
//   * Seed: stackable/default action (:139-142), actions() (:146-151),
//     onThrow() (:153-175: the terrain/challenge fallback and the Warden
//     grass ring), execute(PLANT) (:177-191), couch() (:193-200),
//     isUpgradable()/isIdentified()/value()/energyVal() (:202-220),
//     desc()/info() (:222-234), and the seed's own save format (inherited
//     from Item -- Seed adds no keys).
//
// WHAT IS A LOUD STUB:
//   * none in this file: activate() is Java-abstract and pure virtual here,
//     so every concrete plant must supply it. Each concrete plant's own
//     header documents the stubs it still has (mostly heroFOV VFX).
//
// SEED'S PLANT CLASS: Java stores `Class<? extends Plant> plantClass` and
// uses it for two different things: Messages.get(plantClass, "desc") and
// Reflection.newInstance(plantClass). C++ has no Class objects, so the seed
// stores both halves explicitly: the JVM binary name (for the registry) and
// the MessageClass chain (for Messages). This mirrors the port's general
// -fno-rtti split and is set once by each concrete seed's initializer.
//
// Seed::PlaceHolder (:236-251) is ported: the UI placeholder that matches any
// seed and renders no info text. Its image id is an unported asset.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace levels {
class Level;
}

namespace plants {

class Plant : public spd::Bundlable {
public:
	// Java (:55-56): public int image; public int pos;
	int32_t image = 0;
	int32_t pos = 0;

	// Java (:60-80).
	virtual void trigger();

	// Java (:82): public abstract void activate(Char ch). Pure virtual like
	// Java's abstract method: every concrete plant overrides it (the family
	// is fully hand-ported, so nothing inherits a stub any more).
	virtual void activate(actors::Char* ch) = 0;

	// Java (:84-107).
	virtual void wither();

	// Java (:109-119): only "pos".
	void restoreFromBundle(spd::Bundle& bundle) override;
	void storeInBundle(spd::Bundle& bundle) const override;

	// Java (:121-131).
	virtual spd::String name();
	virtual spd::String desc();

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	virtual const messages::MessageClass* messageClass() const;
	virtual bool isInstanceOf(const char* javaClassName) const;

	// -------------------------------------------------------------------
	// Java (:133-252): public static class Seed extends Item.
	// -------------------------------------------------------------------
	class Seed : public items::Item {
public:
	const char* javaClassName() const override;
	public:
		// Java (:135): public static final String AC_PLANT = "PLANT";
		static constexpr const char* AC_PLANT = "PLANT";

		// Java (:139-142): stackable, throw by default.
		Seed();

		// Java (:146-151).
		spd::ArrayList<spd::String> actions(
			actors::hero::Hero* hero) override;

		// Java (:153-175).
		void onThrow(int32_t cell) override;

		// Java (:177-191).
		void execute(actors::hero::Hero* hero,
		             const spd::String& action) override;

		// Java (:193-200). Returns the new plant (owned by the caller, Java's
		// GC reference).
		spd::Ref<Plant> couch(int32_t pos, levels::Level* level);

		// Java (:202-220).
		bool isUpgradable() override;
		bool isIdentified() override;
		int value() override;
		int energyVal() override;

		// Java (:222-234).
		spd::String desc() override;
		spd::String info() override;

		// -fno-rtti seams (see Item.h).
		static const messages::MessageClass* staticMessageClass();
		const messages::MessageClass* messageClass() const override;
		bool isInstanceOf(const char* javaClassName) const override;

		// Java (:236-251): public static class PlaceHolder extends Seed. The
		// item-window stand-in: it merges with any seed and has no info text.
		// Declared here and defined after Plant: a nested class cannot derive
		// from its still-incomplete enclosing class.
		class PlaceHolder;

	protected:
		// Java (:144): protected Class<? extends Plant> plantClass; -- split
		// into its two uses, see the header note.
		const char* plantClassName = nullptr;
		const messages::MessageClass* plantMessageClass = nullptr;
	};

protected:
	// Java (:58): protected Class<? extends Plant.Seed> seedClass; -- used by
	// wither() only to re-drop a seed; the binary name is enough.
	const char* seedClassName = nullptr;
};

// Java (:236-251): public static class PlaceHolder extends Seed.
class Plant::Seed::PlaceHolder : public Plant::Seed {
public:
	PlaceHolder();

	// Java (:242-245): item instanceof Plant.Seed.
	bool isSimilar(const Item& item) const override;

	// Java (:247-250).
	spd::String info() override;

	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace plants
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
