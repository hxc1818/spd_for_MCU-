// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.Honeypot
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   Honeypot.java (257 lines)
//
// PORTED:
//   * the instance initializer (:46-53): THROW as the default action,
//     usesTargeting and stackable. `image = ItemSpriteSheet.HONEYPOT` is an
//     unported asset id, so image_ keeps its base default (the Dagger policy);
//   * actions() (:55-60), adding AC_SHATTER to Item's DROP/THROW;
//   * shatter(Char, int) (:97-136): the free-neighbour search over
//     PathFinder.NEIGHBOURS4 and Level.solid/Actor.findChar, the Bee spawn
//     (spawn(scalingDepth), setPotInfo, HP = HT, pos), the GameScene.add body
//     and the ShatteredPot return. Returns the Honeypot itself when no cell is
//     available, exactly like Java's `return this`;
//   * isUpgradable()/isIdentified()/value() (:138-151) for both classes;
//   * the nested ShatteredPot (:154-256): doPickUp/doDrop/onThrow, the
//     pickupPot/dropPot/movePot/destroyPot bee bookkeeping, updateBee and both
//     findBees overloads (pot position or pot holder, capped at quantity()).
//
// SEAMS / LOUD STUBS (they abort naming the missing classes, never a silent
// no-op):
//   * execute(SHATTER) (:62-85) -- hero.sprite.zap, the backpack detach,
//     Catalog, Item.collect and Level.drop are unported. Item.execute() runs
//     first, exactly like Java's super call;
//   * onThrow() (:87-95) -- Catalog and Level.drop are unported, so the
//     non-pit branch refuses before spawning the bee (the port's
//     refuse-before-mutating rule). The pit branch reaches Item::onThrow,
//     which itself ends at Level::drop;
//   * ShatteredPot.doPickUp/doDrop/onThrow go through Item's own loud stubs
//     for the Hero backpack and Level.drop before their bee bookkeeping could
//     run -- Java's order is kept.
//
// SKIPPED (rendering/audio only, no headless state): Sample/Splash in
// shatter(), the sprite alpha tween, and the Pushing effect actor Java adds
// when the bee is displaced (effects/Pushing.java animates the sprite and
// schedules no gameplay state).
//
// -fno-rtti: `c instanceof Bee` is the exact JVM binary class name (Bee has no
// subclasses in the game), and the casts are static_pointer_cast.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors {
namespace mobs {
class Bee;
}  // namespace mobs
}  // namespace actors

namespace items {

class Honeypot : public Item {
public:
	// Java (:44): public static final String AC_SHATTER = "SHATTER";
	static constexpr const char* AC_SHATTER = "SHATTER";

	Honeypot();
	~Honeypot() override = default;

	// Java (:55-60).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:62-85). LOUD STUB for the SHATTER branch.
	void execute(actors::hero::Hero* hero, const spd::String& action) override;
	// C++ hides the base overload of the same name; Java keeps both.
	using Item::execute;

	// Java (:87-95).
	void onThrow(int32_t cell) override;

	// Java (:97-136). Public in Java. Spawns the bee into Dungeon.level.mobs
	// (the scheduler is only fed when a GameScene exists, the GameScene.add
	// rule) and returns a new ShatteredPot, or this when no cell is free.
	spd::Ref<Item> shatter(actors::Char* owner, int32_t pos);

	// Java (:138-146).
	bool isUpgradable() override;
	bool isIdentified() override;

	// Java (:148-151).
	int value() override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

	// -----------------------------------------------------------------
	// Java (:153-256): public static class ShatteredPot extends Item.
	//
	// "The bee's broken 'home'": it lets its bee know where the pot is and
	// who owns it. It extends Item, NOT Honeypot (Java says so too), so
	// isInstanceOf(Honeypot) is false for it.
	// -----------------------------------------------------------------
	class ShatteredPot : public Item {
	public:
		ShatteredPot();
		~ShatteredPot() override = default;

		// Java (:161-181).
		bool doPickUp(actors::hero::Hero* hero, int32_t pos) override;
		// C++ hides the base overload of the same name; Java keeps both.
		using Item::doPickUp;
		void doDrop(actors::hero::Hero* hero) override;
		void onThrow(int32_t cell) override;

		// Java (:183-205). Public in Java.
		void pickupPot(actors::Char* holder);
		void dropPot(actors::Char* holder, int32_t dropPos);
		void movePot(int32_t oldpos, int32_t movePos);
		void destroyPot(int32_t potPos);

		// Java (:242-255).
		bool isUpgradable() override;
		bool isIdentified() override;
		int value() override;

		const char* javaClassName() const override;
		static const messages::MessageClass* staticMessageClass();
		const messages::MessageClass* messageClass() const override;
		bool isInstanceOf(const char* javaClassName) const override;

	private:
		// Java (:207-210): only an ENEMY bee is re-pointed.
		void updateBee(const spd::Ref<actors::mobs::Bee>& bee, int32_t cell,
		               actors::Char* holder);

		// Java (:212-240): up to quantity() bees matching the pot position,
		// or the pot holder.
		spd::ArrayList<spd::Ref<actors::mobs::Bee>> findBees(int32_t potPos);
		spd::ArrayList<spd::Ref<actors::mobs::Bee>> findBees(
			actors::Char* potHolder);
	};
};

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
