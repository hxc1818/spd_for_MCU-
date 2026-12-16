// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.KeyDisplay.
// See KeyDisplay.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/KeyDisplay.h"

#include <cmath>
#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Notes.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Renderer.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

namespace {

using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::Texture;

// The JVM binary name of Notes.KeyRecord (registered by Notes.cpp).
constexpr const char* kKeyRecord =
    "com.shatteredpixel.shatteredpixeldungeon.journal.Notes$KeyRecord";

// Java's keyMap: key class -> slot in the keys array. Order is Java's
// LinkedHashMap insertion order (it drives the truncation tie-break).
struct KeySlotEntry {
	const char* className;
	int slot;
};

const KeySlotEntry kKeyMap[] = {
    {"com.shatteredpixel.shatteredpixeldungeon.items.keys.WornKey", 1},
    {"com.shatteredpixel.shatteredpixeldungeon.items.keys.CrystalKey", 2},
    {"com.shatteredpixel.shatteredpixeldungeon.items.keys.GoldenKey", 3},
    {"com.shatteredpixel.shatteredpixeldungeon.items.keys.IronKey", 4},
};

constexpr int kKeySlots =
    static_cast<int>(sizeof(kKeyMap) / sizeof(kKeyMap[0]));

// Java: TextureCache.get( Assets.Interfaces.MENU_BTN ). 64x16; the grey
// placeholder of the same size is the headless fallback.
const spd::Ref<Texture>& menuButtonAtlas() {
	static spd::Ref<Texture> atlas =
	    Texture::get(Assets::Interfaces::MENU_BTN);
	if (atlas != nullptr) return atlas;
	static spd::Ref<Texture> fallback = spd::makeRef<Texture>(
	    spd::makeRef<Bitmap>(64, 16, 0xFF808080u));
	return fallback;
}

}  // namespace

// Java: public KeyDisplay() { super(0, 0, 0, 0); } (:68-70)
KeyDisplay::KeyDisplay()
    : watabou::noosa::Visual(0, 0, 0, 0), tx_(menuButtonAtlas()) {}

// Java: private static final LinkedHashMap... -- exact class match, like
// keyMap.get( rec.type() ).
int KeyDisplay::keySlotFor(const spd::Class* type) {
	if (type == nullptr || type->name == nullptr) return 0;
	for (const KeySlotEntry& entry : kKeyMap) {
		if (std::strcmp(type->name, entry.className) == 0) return entry.slot;
	}
	return 0;
}

// Java: public synchronized void updateKeys() (:72-89)
void KeyDisplay::updateKeys() {
	keys_.assign(static_cast<std::size_t>(kKeySlots + 1), 0);

	const spd::Class* recordClass = spd::findClass(kKeyRecord);
	if (recordClass != nullptr) {
		for (const spd::Ref<journal::Notes::Record>& record :
		     journal::Notes::getRecords(recordClass)) {
			// getRecords filtered by class; no RTTI, so the cast is explicit.
			auto* rec = static_cast<journal::Notes::KeyRecord*>(record.get());
			if (rec->depth() < Dungeon::depth) {
				// Only ever 1 black key.
				keys_[0] = 1;
			} else if (rec->depth() == Dungeon::depth && Dungeon::branch == 0) {
				keys_[static_cast<std::size_t>(keySlotFor(rec->type()))] +=
				    rec->quantity();
			}
		}
	}

	totalKeys = 0;
	for (const int k : keys_) {
		totalKeys += k;
	}
	dirty_ = true;
}

// Java: public int keyCount() (:91-93)
int KeyDisplay::keyCount() const {
	return totalKeys;
}

// Java: @Override public void draw() (:95-121)
void KeyDisplay::draw() {
	watabou::noosa::Visual::draw();

	if (dirty_) {
		updateVertices();
		dirty_ = false;
	}

	watabou::noosa::Camera* cam = camera();
	watabou::noosa::Renderer* renderer = watabou::noosa::Game::renderer();
	if (cam == nullptr || renderer == nullptr || tx_ == nullptr) return;

	const watabou::noosa::Lighting light = lighting();
	for (const Quad& q : quads_) {
		// Java's quads are in local space and the shader applies the Visual
		// matrix; post-multiplying is exactly M = M * T.
		watabou::noosa::Transform2D model = matrix_;
		model.translate(q.x, q.y);
		renderer->drawTexture(*tx_, q.uv, q.w, q.h, model, *cam, false, false,
		                      light);
	}
}

// Java: private synchronized void updateVertices() (:123-215)
void KeyDisplay::updateVertices() {
	// Assumes the shorter key sprite.
	const int maxRows = static_cast<int>(height + 1) / 5;

	// 1 pixel of padding between each key.
	const int maxPerRow = static_cast<int>(width + 1) / 4;

	const int maxKeys = maxPerRow * maxRows;

	while (totalKeys > maxKeys) {
		int mostSlot = 0;
		int mostNum = 0;
		for (int i = 0; i < kKeySlots; i++) {
			const int slot = kKeyMap[i].slot;
			if (keys_[static_cast<std::size_t>(slot)] >= mostNum) {
				mostSlot = slot;
				mostNum = keys_[static_cast<std::size_t>(slot)];
			}
		}
		keys_[static_cast<std::size_t>(mostSlot)]--;
		totalKeys--;
	}

	quads_.clear();
	if (maxPerRow <= 0) return;

	const int rows = static_cast<int>(
	    std::ceil(static_cast<float>(totalKeys) / static_cast<float>(maxPerRow)));

	const bool shortKeys = (rows * 8) > static_cast<int>(height);
	float left;
	if (totalKeys > maxPerRow) {
		left = 0;
	} else {
		left = (width + 1 - (totalKeys * 4)) / 2.0f;
	}
	float top = (height + 1 - (rows * (shortKeys ? 5 : 8))) / 2.0f;

	for (int i = 0; i < totalKeys; i++) {
		int keyIdx = 0;

		if (i == 0 && keys_[0] > 0) {
			// black key
			keyIdx = 0;
		} else {
			for (std::size_t j = 1; j < keys_.size(); j++) {
				if (keys_[j] > 0) {
					keys_[j]--;
					keyIdx = static_cast<int>(j);
					break;
				}
			}
		}

		// Texture coordinates.
		float u0 = 0, v0 = 0, u1 = 0, v1 = 0;
		tx_->uvRect(43 + 3 * keyIdx, shortKeys ? 8 : 0, 46 + 3 * keyIdx,
		            shortKeys ? 12 : 7, u0, v0, u1, v1);

		Quad q;
		q.uv.set(u0, v0, u1, v1);
		// Screen coordinates.
		q.x = left;
		q.y = top;
		q.w = 3;
		q.h = shortKeys ? 4.0f : 7.0f;
		quads_.push_back(q);

		// Move right for more keys, drop down when the row is done.
		left += 4;
		if (left + 3 > width) {
			left = 0;
			top += (shortKeys ? 5 : 8);
		}
	}
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
