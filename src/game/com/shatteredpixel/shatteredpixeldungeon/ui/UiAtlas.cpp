// SPD-MCU -- port-only UI atlas resolver. See UiAtlas.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/UiAtlas.h"

#include <cstring>
#include <map>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/utils/BitmapCache.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

namespace {

using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::Texture;

// The exact asset_manifest.h path plus the real Java atlas dimensions. A
// headless fallback with these dimensions keeps every UV rect and every
// TextureFilm frame valid when the real atlas is loaded later.
constexpr UiAtlasEntry kEntries[] = {
    // HUD / in-game indicators.
    {Assets::Interfaces::STATUS, 128, 128},
    {Assets::Interfaces::TOOLBAR, 256, 32},
    {Assets::Interfaces::ICONS, 256, 128},
    {Assets::Interfaces::BOSSHP, 128, 64},
    {Assets::Interfaces::BUFFS_SMALL, 128, 64},
    {Assets::Interfaces::BUFFS_LARGE, 256, 128},
    {Assets::Interfaces::HERO_ICONS, 128, 256},
    {Assets::Interfaces::SHADOW, 4, 4, UiAtlasFallback::TRANSPARENT_BORDER},
    // Menus / panes / window chrome.
    // Java's Chrome.java slices this 128x64 sheet for every window and button
    // style. Chrome.cpp still calls Texture::get directly (it is outside this
    // lane's files), but registering it here keeps the frontend atlas list
    // complete and gives the window chrome path a retrying, neutral fallback.
    {Assets::Interfaces::CHROME, 128, 64},
    {Assets::Interfaces::MENU, 32, 32},
    {Assets::Interfaces::MENU_BTN, 64, 16},
    {Assets::Interfaces::RADIAL_MENU, 512, 256},
    {Assets::Interfaces::TALENT_BUTTON, 128, 32},
    {Assets::Interfaces::TALENT_ICONS, 512, 128},
    {Assets::Interfaces::CHANGE_ICONS, 128, 1024},
    // Title screen and effects.
    {Assets::Splashes::Title::ARCHS, 1024, 256},
    {Assets::Splashes::Title::BACK_CLUSTERS, 512, 512},
    {Assets::Splashes::Title::FRONT_SMALL, 1024, 512},
    {Assets::Splashes::Title::MID_MIXED, 2048, 1024},
    {Assets::Interfaces::ARCS_BG, 32, 32},
    {Assets::Interfaces::ARCS_FG, 64, 64},
    {Assets::Effects::SPECKS, 128, 8},
    // Item icons drawn inside UI slots.
    {Assets::Sprites::ITEM_ICONS, 128, 64},
};

constexpr int kEntryCount =
    static_cast<int>(sizeof(kEntries) / sizeof(kEntries[0]));

struct Slot {
	// The real atlas once Texture::get() succeeded; a failure is never
	// stored here, so the next call retries.
	spd::Ref<Texture> resolved;
	// The neutral headless stand-in, built once per atlas on first miss.
	spd::Ref<Texture> fallback;
};

std::map<std::string, Slot>& slots() {
	// Function-local: no static-initialisation-order dependency.
	static std::map<std::string, Slot> all;
	return all;
}

const UiAtlasEntry* findEntry(const char* assetName) {
	if (assetName == nullptr) return nullptr;
	for (int i = 0; i < kEntryCount; ++i) {
		if (std::strcmp(kEntries[i].name, assetName) == 0) return &kEntries[i];
	}
	return nullptr;
}

}  // namespace

const UiAtlasEntry* uiAtlasEntries(int* count) {
	if (count != nullptr) *count = kEntryCount;
	return kEntries;
}

const spd::Ref<Texture>& uiAtlas(const char* assetName) {
	// Unknown names are a programming error: return a neutral 1x1 instead of
	// dereferencing a missing entry (there are no exceptions in the port).
	static const spd::Ref<Texture> kUnknown = spd::makeRef<Texture>(
	    spd::makeRef<Bitmap>(1, 1, UI_ATLAS_FALLBACK));

	const UiAtlasEntry* entry = findEntry(assetName);
	SPD_ASSERT(entry != nullptr, "uiAtlas: asset name is not registered");
	if (entry == nullptr) return kUnknown;

	Slot& slot = slots()[assetName];

	// Java: TextureCache.get( assetName ). Retried while unresolved so a
	// loader installed after the first miss still wins. With no loader and
	// nothing cached the lookup can only fail, so it is skipped: a headless
	// frame does not pay a file stat per UI element.
	if (slot.resolved == nullptr &&
	    (watabou::utils::BitmapCache::hasLoader() ||
	     Texture::contains(assetName))) {
		slot.resolved = Texture::get(assetName);
	}
	if (slot.resolved != nullptr) return slot.resolved;

	if (slot.fallback == nullptr) {
		auto bitmap = spd::makeRef<Bitmap>(entry->width, entry->height,
		                                  UI_ATLAS_FALLBACK);
		if (entry->fallback == UiAtlasFallback::TRANSPARENT_BORDER) {
			// Mirror the real atlas's alpha: the 1 px NinePatch margin is
			// transparent, the interior is the neutral stand-in.
			for (int y = 0; y < entry->height; ++y) {
				for (int x = 0; x < entry->width; ++x) {
					if (x == 0 || y == 0 || x == entry->width - 1 ||
					    y == entry->height - 1) {
						bitmap->set(x, y, 0u);
					}
				}
			}
		}
		slot.fallback = spd::makeRef<Texture>(bitmap);
	}
	return slot.fallback;
}

bool uiAtlasIsFallback(const char* assetName,
                       const spd::Ref<Texture>& texture) {
	if (texture == nullptr) return false;
	const auto it = slots().find(assetName != nullptr ? assetName : "");
	if (it == slots().end()) return false;
	return it->second.fallback != nullptr && texture == it->second.fallback;
}

bool uiAtlasIsMagenta(std::uint32_t argb) {
	const std::uint32_t r = (argb >> 16) & 0xFFu;
	const std::uint32_t g = (argb >> 8) & 0xFFu;
	const std::uint32_t b = argb & 0xFFu;
	return r > 200u && g < 60u && b > 200u;
}

void uiAtlasResetForTest() {
	slots().clear();
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
