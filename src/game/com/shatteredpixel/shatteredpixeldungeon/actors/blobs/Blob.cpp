// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// Blob (SPN v4.0.3), implementation. Blob.h owns the scope, the
// representation decisions and the unported-dependency guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"

#include <algorithm>
#include <cstring>
#include <utility>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace blobs {

namespace {

// Java: private static final String CUR/START/LENGTH (:52-54). These three
// spellings are the save format, so they are copied verbatim.
const char* const CUR = "cur";
const char* const START = "start";
const char* const LENGTH = "length";

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob";

// Java array access throws ArrayIndexOutOfBoundsException. The port cannot
// index out of bounds silently (that would be undefined behaviour), so every
// access that Java performed unchecked goes through these two helpers: the
// abort carries the Java exception name and the exact index/len.
int32_t javaGet(const std::vector<int32_t>& a, int32_t i, const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)];
}

void javaSet(std::vector<int32_t>& a, int32_t i, int32_t value,
             const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	a[static_cast<size_t>(i)] = value;
}

// Java dereferences Dungeon.level directly (NPE when null). The port keeps
// that failure loud instead of dereferencing a null Ref.
levels::Level& currentLevel(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

}  // namespace

// Java's instance initializer (:37-39).
Blob::Blob() {
	actPriority_ = BLOB_PRIO;
}

// Java: public void storeInBundle( Bundle bundle ) (:57-80)
void Blob::storeInBundle(spd::Bundle& bundle) const {
	Actor::storeInBundle(bundle);

	if (volume > 0) {
		// Java scans the LEVEL's length, not cur.length (they agree in the
		// game; a mismatch is an AIOOB in Java and aborts here).
		const int32_t levelLength =
			currentLevel("Blob::storeInBundle").length();

		int32_t start;
		for (start = 0; start < levelLength; start++) {
			if (javaGet(cur, start, "Blob::storeInBundle") > 0) {
				break;
			}
		}
		int32_t end;
		for (end = levelLength - 1; end > start; end--) {
			if (javaGet(cur, end, "Blob::storeInBundle") > 0) {
				break;
			}
		}

		bundle.putInt(START, start);
		bundle.putInt(LENGTH, static_cast<int32_t>(cur.size()));
		bundle.putIntArray(CUR, trim(start, end + 1));
	}
}

// Java: private int[] trim( int start, int end ) (:82-87)
std::vector<int32_t> Blob::trim(int32_t start, int32_t end) const {
	const int32_t len = end - start;
	if (len < 0) {
		// Java: new int[negative] throws NegativeArraySizeException.
		spd::throwJavaException("NegativeArraySizeException",
		                        "Blob::trim(%d, %d)", start, end);
	}
	std::vector<int32_t> copy(static_cast<size_t>(len));
	for (int32_t i = 0; i < len; i++) {
		copy[static_cast<size_t>(i)] =
			javaGet(cur, start + i, "Blob::trim");
	}
	return copy;
}

// Java: public void restoreFromBundle( Bundle bundle ) (:90-107)
void Blob::restoreFromBundle(spd::Bundle& bundle) {
	Actor::restoreFromBundle(bundle);

	if (bundle.contains(CUR)) {
		const int32_t length = bundle.getInt(LENGTH);
		if (length < 0) {
			// Java: new int[negative] throws NegativeArraySizeException.
			spd::throwJavaException("NegativeArraySizeException",
			                        "Blob::restoreFromBundle: length %d",
			                        length);
		}
		cur.assign(static_cast<size_t>(length), 0);
		off.assign(cur.size(), 0);

		const std::vector<int> data = bundle.getIntArray(CUR);
		const int32_t start = bundle.getInt(START);
		for (size_t i = 0; i < data.size(); i++) {
			const int32_t cell = static_cast<int32_t>(i) + start;
			javaSet(cur, cell, data[i], "Blob::restoreFromBundle");
			volume += data[i];
		}
	}
}

// Java: @Override public boolean act() (:112-142)
bool Blob::act() {
	spend(TICK);

	if (volume > 0) {
		if (area.isEmpty()) {
			setupArea();
		}

		volume = 0;

		evolve();
		// Java: int[] tmp = off; off = cur; cur = tmp;
		std::swap(off, cur);

		for (int32_t i : cellsToFlagUpdate) {
			currentLevel("Blob::act").updateCellFlags(i);
		}
		cellsToFlagUpdate.clear();
	} else {
		if (!area.isEmpty()) {
			area.setEmpty();
			// Java: System.arraycopy(cur, 0, off, 0, cur.length); -- a shorter
			// off is an AIOOB in Java.
			if (off.size() < cur.size()) {
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"Blob::act: arraycopy of %d into %d",
					static_cast<int>(cur.size()),
					static_cast<int>(off.size()));
			}
			std::copy(cur.begin(), cur.end(), off.begin());
		}
	}

	return true;
}

// Java: public void setupArea() (:144-150)
void Blob::setupArea() {
	const levels::Level& level = currentLevel("Blob::setupArea");
	const int32_t width = level.width();
	if (width == 0) {
		// Java: cell % width throws ArithmeticException.
		spd::throwJavaException("ArithmeticException",
		                        "Blob::setupArea: level width is 0");
	}
	for (int32_t cell = 0; cell < static_cast<int32_t>(cur.size()); cell++) {
		if (cur[static_cast<size_t>(cell)] != 0) {
			// Rect::union is `unionWith` (union is a C++ keyword).
			area.unionWith(cell % width, cell / width);
		}
	}
}

// Java: public void use( BlobEmitter emitter ) (:152-154)
void Blob::use(effects::BlobEmitter* emitter) {
	this->emitter = emitter;
}

// Java: protected void evolve() (:156-207)
void Blob::evolve() {
	levels::Level& level = currentLevel("Blob::evolve");
	const spd::game::com::watabou::utils::BoolArray& blocking = level.solid;
	const int32_t width = level.width();
	if (width == 0) {
		// Java: j + i * width with width 0 is fine, but insideMap() does
		// tile % width; keep the same failure point ahead of the loop.
		spd::throwJavaException("ArithmeticException",
		                        "Blob::evolve: level width is 0");
	}

	int32_t cell;
	// The bounds are re-read every iteration exactly like Java: evolve() must
	// see the area grow under its own feet.
	for (int32_t i = area.top - 1; i <= area.bottom; i++) {
		for (int32_t j = area.left - 1; j <= area.right; j++) {
			cell = j + i * width;
			if (level.insideMap(cell)) {
				if (!blocking[static_cast<size_t>(cell)]) {
					int32_t count = 1;
					int32_t sum = javaGet(cur, cell, "Blob::evolve");

					if (j > area.left &&
					    !blocking[static_cast<size_t>(cell - 1)]) {
						sum += javaGet(cur, cell - 1, "Blob::evolve");
						count++;
					}
					if (j < area.right &&
					    !blocking[static_cast<size_t>(cell + 1)]) {
						sum += javaGet(cur, cell + 1, "Blob::evolve");
						count++;
					}
					if (i > area.top &&
					    !blocking[static_cast<size_t>(cell - width)]) {
						sum += javaGet(cur, cell - width, "Blob::evolve");
						count++;
					}
					if (i < area.bottom &&
					    !blocking[static_cast<size_t>(cell + width)]) {
						sum += javaGet(cur, cell + width, "Blob::evolve");
						count++;
					}

					const int32_t value = sum >= count ? (sum / count) - 1 : 0;
					javaSet(off, cell, value, "Blob::evolve");

					if (value > 0) {
						if (i < area.top) {
							area.top = i;
						} else if (i >= area.bottom) {
							area.bottom = i + 1;
						}
						if (j < area.left) {
							area.left = j;
						} else if (j >= area.right) {
							area.right = j + 1;
						}
					}

					volume += value;
				} else {
					javaSet(off, cell, 0, "Blob::evolve");
				}
			}
		}
	}
}

// Java: public void seed( Level level, int cell, int amount ) (:209-217)
void Blob::seed(levels::Level& level, int32_t cell, int32_t amount) {
	if (cur.empty()) {
		cur.assign(static_cast<size_t>(level.length()), 0);
	}
	if (off.empty()) {
		off.assign(cur.size(), 0);
	}

	const int32_t width = level.width();
	if (width == 0) {
		// Java: cell % width throws ArithmeticException.
		spd::throwJavaException("ArithmeticException",
		                        "Blob::seed: level width is 0");
	}

	// Java: cur[cell] += amount;
	javaSet(cur, cell, javaGet(cur, cell, "Blob::seed") + amount,
	        "Blob::seed");
	volume += amount;

	area.unionWith(cell % width, cell / width);
}

// Java: public void clear( int cell ) (:219-223)
void Blob::clear(int32_t cell) {
	if (volume == 0) {
		return;
	}
	volume -= javaGet(cur, cell, "Blob::clear");
	javaSet(cur, cell, 0, "Blob::clear");
}

// Java: public void fullyClear() (:225-230)
void Blob::fullyClear() {
	volume = 0;
	area.setEmpty();
	const int32_t length = currentLevel("Blob::fullyClear").length();
	cur.assign(static_cast<size_t>(length), 0);
	off.assign(static_cast<size_t>(length), 0);
}

// Java: public void onBuildFlagMaps( Level l ) (:232-234) -- do nothing by
// default, only some blobs affect flags.
void Blob::onBuildFlagMaps(levels::Level& l) {
	(void)l;
}

// Java: public void onUpdateCellFlags( Level l, int cell) (:236-238) --
// applies terrain flags to just one cell (e.g. right after terrain changes).
void Blob::onUpdateCellFlags(levels::Level& l, int32_t cell) {
	(void)l;
	(void)cell;
}

// Java: public Notes.Landmark landmark() (:242-244) -- null by default.
// Notes is unported; the port returns the landmark's dotted class name,
// nullptr being Java's null (Mob.h's convention).
const char* Blob::landmark() {
	return nullptr;
}

// Java: public String tileDesc() (:246-248) -- null by default; the EMPTY
// String is Java's null (there is no null String in the port).
spd::String Blob::tileDesc() {
	return spd::String();
}

// Java: public static<T extends Blob> T seed( int cell, int amount,
// Class<T> type ) (:250-252)
spd::Ref<Blob> Blob::seed(int32_t cell, int32_t amount,
                         const spd::Class* type) {
	return seed(cell, amount, type, currentLevel("Blob::seed"));
}

// Java: public static<T extends Blob> T seed( int cell, int amount,
// Class<T> type, Level level ) (:255-273)
spd::Ref<Blob> Blob::seed(int32_t cell, int32_t amount,
                         const spd::Class* type, levels::Level& level) {
	// Java: T gas = (T)level.blobs.get( type ); -- get() returns the empty Ref
	// for a missing key, exactly Java's null.
	spd::Ref<Blob> gas = level.blobs.get(type);

	if (!gas) {
		if (type == nullptr) {
			// Java: Reflection.newInstance(null) throws NPE.
			spd::throwJavaException("NullPointerException",
			                        "Blob::seed: blob class is null");
		}
		spd::Bundlable* const raw = spd::newInstance(type->name);
		if (raw != nullptr) {
			// Java's unchecked (T) cast: the registry built the object from
			// the same name the caller asserts is a Blob.
			gas = spd::Ref<Blob>(static_cast<Blob*>(raw));
		}
		// this ensures that gasses do not get an 'extra turn' if they are
		// added by a mob or buff
		if (gas != nullptr && Actor::curActorPriority() < gas->actPriority()) {
			gas->spend(1.0f);
		}
	}

	if (gas != nullptr) {
		level.blobs.put(type, gas);
		gas->seed(level, cell, amount);
	}

	return gas;
}

// Java: public static int volumeAt( int cell, Class<? extends Blob> type)
// (:275-282)
int32_t Blob::volumeAt(int32_t cell, const spd::Class* type) {
	spd::Ref<Blob> gas = currentLevel("Blob::volumeAt").blobs.get(type);
	if (gas == nullptr || gas->volume == 0) {
		return 0;
	}
	return javaGet(gas->cur, cell, "Blob::volumeAt");
}

const char* Blob::javaClassName() const {
	return kName;
}

// -fno-rtti stand-in for `Class.forName(name).isInstance(this)`. Blob's only
// superclass Actor has no isInstanceOf, so the chain ends here; subclasses
// override and chain onto Blob::isInstanceOf exactly like Buff's do.
bool Blob::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob", Blob);

}  // namespace

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
