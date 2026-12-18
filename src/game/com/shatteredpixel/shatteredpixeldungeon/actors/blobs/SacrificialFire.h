// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// SacrificialFire (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/
//   SacrificialFire.java (232 lines): the sacrificial-fire field and its
//   Marked buff.
//
// PORTED:
//   * the instance initializer (:56-59): actPriority = MOB_PRIO - 1 (acts
//     after mobs so they can be marked as they move);
//   * landmark() (:67-70) -- Notes.Landmark.SACRIFICIAL_FIRE as the dotted
//     enum name (Notes is unported);
//   * evolve() (:72-110) -- the field copy/volume sum, the Marked prolong
//     around every neighbour cell, and the bonus-mob spawn gate;
//   * sacrifice(Char) (:148-214) -- the fire lookup, the exp table for mobs
//     and the hero, the volume split and the reward tail up to the first
//     unported drop;
//   * setPrize(Item) (:144-146);
//   * the "bonus_spawns"/"prize" save keys (:127-142);
//   * Marked (:216-230): DURATION = 2f and detach(), which sacrifices the
//     target when it died while marked.
//
// GUARDED (loud, never a silent state change):
//   * use() (:112-120) and evolve()'s emitter tail: effects.BlobEmitter and
//     SacrificialParticle are NOT ported. Blob::use still stores the pointer;
//     a null emitter is Java's NPE, a non-null one refuses the pour. With no
//     emitter (the headless state) evolve() skips the VFX tail.
//   * CellEmitter bursts, Sample audio and GLog lines: VFX/audio/text only,
//     skipped with a comment at each site.
//   * Notes.remove(landmark()) (:193): the journal is unported; skipped like
//     Statue::destroy's landmark removal (bookkeeping, not gameplay state).
//   * Dungeon.level.spawnMob(4) (:97) and Dungeon.level.drop(...) (:203,
//     :205) are the real Level bodies (spawnMob since Wave 54); the
//     SacrificeRoom::prize fallback still refuses at its call site in the
//     .cpp.
//   * Badges.validateDeathFromSacrifice() (:178) is unported, so a hero
//     sacrifice refuses at that call.
//
// -fno-rtti notes: `ch instanceof Mob` is `ch.asHero() == nullptr` (Hero and
// Mob are the only Char subclasses, the Dread.cpp convention), and the family
// tests (Statue/Mimic/Piranha/Bee/Wraith/Swarm) are exact-name lists covering
// every Java subclass at the pinned version -- documented in the .cpp.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors {
class Char;
}
namespace items {
class Item;
}

namespace actors {
namespace blobs {

class SacrificialFire : public Blob {
public:
	// Java: public static class Marked extends FlavourBuff (:216-230).
	class Marked : public buffs::FlavourBuff {
	public:
		// Java: public static final float DURATION = 2f; (:218)
		static constexpr float DURATION = 2.0f;

		// Java: @Override public void detach() (:220-228) -- sacrifices the
		// target if it died while marked, then super.detach().
		void detach() override;

		const char* javaClassName() const override;
		bool isInstanceOf(const char* javaClassName) const override;
		const messages::MessageClass* messageClass() const override;
	};

	// Java's instance initializer (:56-59).
	SacrificialFire();

	// Java: BlobEmitter curEmitter; (:54). Non-owning like Blob::emitter.
	effects::BlobEmitter* curEmitter = nullptr;

	// Java: @Override public Notes.Landmark landmark() (:67-70).
	const char* landmark() override;

	// Java: @Override public void use( BlobEmitter emitter ) (:112-120).
	void use(effects::BlobEmitter* emitter) override;

	// Java: @Override public String tileDesc() (:122-125).
	spd::String tileDesc() override;

	// Java: public void setPrize( Item prize ) (:144-146).
	void setPrize(spd::Ref<items::Item> prize);

	// Java: public void sacrifice( Char ch ) (:148-214).
	void sacrifice(Char& ch);

	// Java: @Override public void storeInBundle(Bundle) (:130-135) /
	// restoreFromBundle(Bundle) (:137-142).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java: @Override protected void evolve() (:72-110).
	void evolve() override;

private:
	// Java: private int bonusSpawns = 3; (:63)
	int32_t bonusSpawns = 3;
	// Java: private Item prize; (:65) -- Java's null is the empty Ref.
	spd::Ref<items::Item> prize;
};

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
