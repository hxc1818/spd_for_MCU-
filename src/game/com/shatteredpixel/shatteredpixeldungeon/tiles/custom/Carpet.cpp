// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.tiles.custom.Carpet (SPN v4.0.3).
// See Carpet.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/custom/Carpet.h"

#include <vector>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace tiles {
namespace custom {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.tiles.custom.Carpet";

// Java's Messages.get(this, key) walks the class chain; CustomTilemap has no
// Messages surface of its own, so the chain is just Carpet.
const messages::MessageClass kCarpetMessageClass{kName, nullptr};

}  // namespace

Carpet::Carpet() {
	textureAsset = Assets::Environment::CARPET;
}

// Java (:80-84): a tile in carpet coordinates.
void Carpet::overrideTile(int x, int y, int override) {
	tileOverrides.put(x + tileW * y, override);
}

// Java (:86-90): a tile in level coordinates.
void Carpet::overrideTile(levels::Level& level, int x, int y, int override) {
	x -= tileX;
	y -= tileY;
	tileOverrides.put(x + tileW * y, override);
}

// Java (:92-97): a tile by level map index.
void Carpet::overrideTile(int tile, levels::Level& level, int override) {
	const int x = tile % level.width() - tileX;
	const int y = tile / level.width() - tileY;
	tileOverrides.put(x + tileW * y, override);
}

// Java (:99-121).
spd::Ref<spd::game::com::watabou::noosa::Tilemap> Carpet::create() {
	// Java: Tilemap v = super.create();
	// The texture (Assets.Environment.CARPET) is not ported; CustomTilemap's
	// create() asserts on it and returns null, which is the loud refusal here.
	spd::Ref<spd::game::com::watabou::noosa::Tilemap> v =
		CustomTilemap::create();
	if (v == nullptr) {
		return nullptr;
	}

	std::vector<int> data(static_cast<size_t>(tileW) *
	                     static_cast<size_t>(tileH));
	const int regionOfs = 16 * ((Dungeon::depth - 1) / 5);
	int i = 0;
	for (int y = 0; y < tileH; y++) {
		for (int x = 0; x < tileW; x++) {
			if (tileOverrides.containsKey(i)) {
				data[static_cast<size_t>(i)] = tileOverrides.get(i, 0);
			} else {
				int value = regionOfs;
				if (y == 0) value += 1;
				if (x == tileW - 1) value += 2;
				if (y == tileH - 1) value += 4;
				if (x == 0) value += 8;
				data[static_cast<size_t>(i)] = value;
			}
			i++;
		}
	}
	v->map(data, tileW);
	return v;
}

// Java (:125-129).
const char* Carpet::name(int x, int y) {
	const int cell = x + tileW * y;
	if (tileOverrides.containsKey(cell)) {
		return nullptr;
	}
	nameText_ = messages::Messages::get(&kCarpetMessageClass, "name");
	return nameText_.c_str();
}

// Java (:131-134).
const char* Carpet::desc(int x, int y) {
	const int cell = x + tileW * y;
	if (tileOverrides.containsKey(cell)) {
		return nullptr;
	}
	descText_ = messages::Messages::get(&kCarpetMessageClass, "desc");
	return descText_.c_str();
}

// Java (:136-148).
void Carpet::storeInBundle(spd::Bundle& bundle) const {
	CustomTilemap::storeInBundle(bundle);
	const std::vector<int> keys = tileOverrides.keyArray();
	std::vector<int> values;
	values.reserve(keys.size());
	for (const int key : keys) {
		values.push_back(tileOverrides.get(key, 0));
	}
	bundle.putIntArray(OVERRIDES_KEYS, keys);
	bundle.putIntArray(OVERRIDES_VALUES, values);
}

// Java (:150-158).
void Carpet::restoreFromBundle(spd::Bundle& bundle) {
	CustomTilemap::restoreFromBundle(bundle);
	tileOverrides.clear();
	const std::vector<int> keys = bundle.getIntArray(OVERRIDES_KEYS);
	const std::vector<int> values = bundle.getIntArray(OVERRIDES_VALUES);
	for (size_t i = 0; i < keys.size(); i++) {
		tileOverrides.put(keys[i], values[i]);
	}
}

const char* Carpet::javaClassName() const {
	return kName;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.tiles.custom.Carpet", Carpet);

}  // namespace

}  // namespace custom
}  // namespace tiles
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
