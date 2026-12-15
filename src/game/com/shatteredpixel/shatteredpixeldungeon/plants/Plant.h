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
//   * Seed: stackable/default action (:139-142), actions() (:146-151),
//     isUpgradable()/isIdentified()/value()/energyVal() (:202-220),
//     desc()/info() (:222-234), and the seed's own save format (inherited
//     from Item -- Seed adds no keys).
//
// WHAT IS A LOUD STUB:
//   * Plant::trigger() (:60-80) -- Hero interruption/Talent/Barkskin, Warden,
//     Bestiary.
//   * Plant::wither() (:84-107) -- the leaf burst (CellEmitter) and the
//     WandOfRegrowth.Lotus seed-preservation scan; the uproot() itself and
//     the zero-chance default path are real.
//   * Seed::onThrow() (:153-175) -- Level::plant, Catalog, GameScene and the
//     Warden grass loop.
//   * Seed::execute(PLANT) (:177-191) -- Hero::busy, detach, sprite, spend.
//   * Seed::couch() (:193-200) -- Sample, plus the plant instance created
//     through the registry (any unported plant aborts with its Java name).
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

	// Java (:60-80). LOUD STUB at the first unported dependency.
	virtual void trigger();

	// Java (:82): public abstract void activate(Char ch). A loud stub rather
	// than pure virtual: the generated plant tail inherits it (and documents
	// the omission), exactly like the melee weapons inherit MeleeWeapon's
	// duelistAbility() stub.
	virtual void activate(actors::Char* ch);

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

		// Java (:153-175). LOUD STUB past the terrain checks.
		void onThrow(int32_t cell) override;

		// Java (:177-191). LOUD STUB for the PLANT action.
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
