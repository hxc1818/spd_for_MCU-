// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// ScrollOfMagicMapping (SPN v4.0.3), implementation. ScrollOfMagicMapping.h
// owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfMagicMapping.h"

#include <cstddef>
#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/audio/Sample.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {

using items::unportedMethod;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfMagicMapping";
const char* const kScrollName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll";

}  // namespace

// Java (:38-40).
ScrollOfMagicMapping::ScrollOfMagicMapping() {
	icon = sprites::ItemSpriteSheet::Icons::SCROLL_MAGICMAP;
	// icon = ItemSpriteSheet.Icons.SCROLL_MAGICMAP -- unported asset id.
	// bones keeps Java's default (false), unlike ScrollOfIdentify.
}

// Java (:42-86).
void ScrollOfMagicMapping::doRead() {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfMagicMapping::doRead: curUser is null (Java NPE'd at "
			"curUser.belongings, ScrollOfMagicMapping.java:45)");
	}
	detach(&curUser->belongings.backpack);

	levels::Level* const levelPtr = Dungeon::level.get();
	if (levelPtr == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfMagicMapping::doRead: Dungeon.level is null (Java NPE'd "
			"at Dungeon.level.length(), ScrollOfMagicMapping.java:46)");
	}
	levels::Level& level = *levelPtr;

	const int length = level.length();
	const size_t n = static_cast<size_t>(length);

	// Java indexes all four arrays for i < length(); a stale array throws.
	if (level.map.size() != n || level.mapped.size() != n ||
	    level.heroFOV.size() != n) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"ScrollOfMagicMapping::doRead: level arrays are stale (map=%d, "
			"mapped=%d, heroFOV=%d, length=%d)",
			static_cast<int>(level.map.size()),
			static_cast<int>(level.mapped.size()),
			static_cast<int>(level.heroFOV.size()), length);
	}
	// discoverable is allocated lazily by cleanWalls(); empty is Java's null.
	if (level.discoverable.size() != n) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfMagicMapping::doRead: Dungeon.level.discoverable is null "
			"or stale (Java NPE'd at discoverable[i], "
			"ScrollOfMagicMapping.java:57)");
	}

	bool noticed = false;

	for (int i = 0; i < length; i++) {
		const size_t at = static_cast<size_t>(i);
		const int32_t terr = level.map[at];

		if (level.discoverable[at] != 0) {
			level.mapped[at] = 1;
			if (terr < 0 ||
			    terr >= static_cast<int32_t>(levels::Terrain::flags.size())) {
				// Java: Terrain.flags[terr] on an int[256].
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"ScrollOfMagicMapping::doRead: terrain id %d is outside "
					"Terrain.flags[256]",
					terr);
			}
			if ((levels::Terrain::flags[static_cast<size_t>(terr)] &
			     levels::Terrain::SECRET) != 0) {
				level.discover(i);

				if (level.heroFOV[at] != 0) {
					// GameScene.discoverTile(i, terr) -- tilemap repaint.
					// Sample SECRET -- audio.
					discover(i);
					noticed = true;
				}
			}
		}
	}

	scenes::GameScene::updateFog();
	// Java: GLog.i( Messages.get(this, "layout") );
	utils::GLog::i(messages::Messages::get(messageClass(), "layout"));
	if (noticed) {
		// Java: Sample.INSTANCE.play( Assets.Sounds.SECRET );
		watabou::noosa::Sample::instance().play(Assets::Sounds::SECRET);
	}
	// SpellSprite.show(curUser, SpellSprite.MAP) -- VFX.
	// Java: Sample.INSTANCE.play( Assets.Sounds.READ );
	watabou::noosa::Sample::instance().play(Assets::Sounds::READ);

	Item::identify();

	readAnimation();
}

// Java (:88-91).
int ScrollOfMagicMapping::value() {
	return isKnown() ? 40 * quantity() : Scroll::value();
}

// Java (:93-95).
void ScrollOfMagicMapping::discover(int cell) {
	// Java: CellEmitter.get(cell).start(Speck.factory(Speck.DISCOVER), 0.1f, 4);
	watabou::noosa::particles::Emitter* const emitter =
		effects::CellEmitter::get(cell);
	if (emitter == nullptr) {
		// No active GameScene: nothing to burst into (headless).
		return;
	}
	emitter->start(effects::Speck::factory(effects::Speck::DISCOVER), 0.1f, 4);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ScrollOfMagicMapping::javaClassName() const {
	return kName;
}

const messages::MessageClass* ScrollOfMagicMapping::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kScrollClass{kScrollName,
	                                                 &kItemClass};
	static const messages::MessageClass kScrollOfMagicMappingClass{
		kName, &kScrollClass};
	return &kScrollOfMagicMappingClass;
}

const messages::MessageClass* ScrollOfMagicMapping::messageClass() const {
	return staticMessageClass();
}

bool ScrollOfMagicMapping::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Scroll::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredScrollOfMagicMapping = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfMagicMapping",
	ScrollOfMagicMapping);

}  // namespace

}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
