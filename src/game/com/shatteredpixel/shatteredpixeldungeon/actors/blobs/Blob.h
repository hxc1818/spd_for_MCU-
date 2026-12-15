// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// Blob (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/
//   Blob.java (283 lines): the base class of every gas/liquid field. A field
//   holds one amount per level cell; each turn evolve() diffuses it one cell
//   outward (averaging with the non-blocking neighbours, then decaying by 1)
//   and act() swaps the freshly computed field into `cur`.
//
// REPRESENTATION
//   * Java `int[]` -> std::vector<int32_t>. Java `null` is the EMPTY vector
//     (compat.h / java_list.h convention); the code always tests `cur == null`
//     as `cur.empty()`. A legitimately zero-length non-null array would be
//     indistinguishable from null, which is unobservable in the game: Blob
//     only ever holds null or a level.length-sized array.
//   * Java `ArrayList<Integer>` -> spd::ArrayList<int32_t>.
//   * Java `Rect` -> com.watabou.utils.Rect (the integer rectangle).
//
// GUARDS for unported dependencies (never a silent state change):
//   * effects.BlobEmitter is NOT ported. It is forward-declared here and only
//     ever held as a pointer: use() stores it exactly like Java, and nothing
//     in Blob.java calls a method on it, so there is nothing else to guard.
//     A future emitter port drops in without touching this file.
//   * journal.Notes.Landmark is NOT ported. landmark() follows Mob.h's
//     convention: it returns the landmark's dotted Java class name, or
//     nullptr for Java's null. The base returns nullptr, exactly like
//     Blob.java.
//   * GameScene VFX and Dungeon.hero: Blob.java never touches them, so there
//     is nothing to guard.
//
// Level.h is deliberately NOT included: the header only names `Level&`
// parameters, so a forward declaration is enough (and keeps the save layer's
// include graph acyclic). Blob.cpp includes Level.h and Dungeon.h.
#pragma once

#include <cstdint>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/watabou/utils/Rect.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace effects {
// Unported dependency (effects/BlobEmitter.java). Pointer-only, see above.
class BlobEmitter;
}  // namespace effects

namespace levels {
class Level;
}  // namespace levels

namespace actors {
namespace blobs {

class Blob : public Actor {
public:
	// Java's instance initializer `{ actPriority = BLOB_PRIO; }` (:37-39).
	Blob();

	// Java: public int volume = 0; (:41)
	int32_t volume = 0;

	// Java: public int[] cur; (:43) -- Java null is an empty vector.
	std::vector<int32_t> cur;

	// Java: public BlobEmitter emitter; (:46) -- see the header comment.
	effects::BlobEmitter* emitter = nullptr;

	// Java: public Rect area = new Rect(); (:48)
	spd::game::com::watabou::utils::Rect area;

	// Java: public boolean alwaysVisible = false; (:50)
	bool alwaysVisible = false;

	// Java: @Override public boolean act() (:112). Public in Java; the port
	// keeps that even though Actor::act() is protected.
	bool act() override;

	// Java: public void setupArea() (:144)
	virtual void setupArea();

	// Java: public void use( BlobEmitter emitter ) (:152)
	virtual void use(effects::BlobEmitter* emitter);

	// Java: public void seed( Level level, int cell, int amount ) (:209)
	virtual void seed(levels::Level& level, int32_t cell, int32_t amount);

	// Java: public void clear( int cell ) (:219)
	virtual void clear(int32_t cell);

	// Java: public void fullyClear() (:225)
	virtual void fullyClear();

	// Java: public void onBuildFlagMaps( Level l ) (:232) -- no-op by default.
	virtual void onBuildFlagMaps(levels::Level& l);

	// Java: public void onUpdateCellFlags( Level l, int cell) (:236) -- no-op.
	virtual void onUpdateCellFlags(levels::Level& l, int32_t cell);

	// Java: public Notes.Landmark landmark() (:242) -- Notes is unported;
	// nullptr is Java's null (see the header comment).
	virtual const char* landmark();

	// Java: public String tileDesc() (:246) -- returns null by default. C++
	// has no null String, so the EMPTY String is Java's null here (the same
	// representation Level::tileDesc uses).
	virtual spd::String tileDesc();

	// Java: @Override public void storeInBundle( Bundle ) (:57) /
	// restoreFromBundle( Bundle ) (:90). Keys are exactly "cur", "start" and
	// "length" (plus Actor's "time"/"id").
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: public static<T extends Blob> T seed( int cell, int amount,
	// Class<T> type ) (:250) / seed( ..., Level level ) (:255).
	// Java's `Class<T>` is the registry entry (spd::Class), and the generic
	// return T is the unchecked (T) cast Java itself performs -- the port
	// returns the base Ref<Blob> and callers downcast exactly where Java
	// relied on the caller's type argument.
	static spd::Ref<Blob> seed(int32_t cell, int32_t amount,
	                          const spd::Class* type);
	static spd::Ref<Blob> seed(int32_t cell, int32_t amount,
	                          const spd::Class* type, levels::Level& level);

	// Java: public static int volumeAt( int cell, Class<? extends Blob> type)
	// (:275)
	static int32_t volumeAt(int32_t cell, const spd::Class* type);

	// Java class identity for -fno-rtti dispatch, Buff.h style.
	const char* javaClassName() const override;
	virtual bool isInstanceOf(const char* javaClassName) const;

protected:
	// Java: protected int[] off; (:44) -- the previous turn's field.
	std::vector<int32_t> off;

	// Java: protected ArrayList<Integer> cellsToFlagUpdate = new
	// ArrayList<>(); (:109) -- cells whose terrain flags act() must refresh.
	spd::ArrayList<int32_t> cellsToFlagUpdate;

	// Java: protected void evolve() (:156)
	virtual void evolve();

private:
	// Java: private int[] trim( int start, int end ) (:82)
	std::vector<int32_t> trim(int32_t start, int32_t end) const;

	// The save keys are file-local in Blob.cpp, exactly like Java's private
	// static final CUR/START/LENGTH (:52-54).
};

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
