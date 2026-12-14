// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// ScrollOfMagicMapping (SPN v4.0.3), implementation. ScrollOfMagicMapping.h
// owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfMagicMapping.h"

#include <cstddef>
#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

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
	// icon = ItemSpriteSheet.Icons.SCROLL_MAGICMAP -- unported asset id.
	// bones keeps Java's default (false), unlike ScrollOfIdentify.
}

// Java (:42-86).
void ScrollOfMagicMapping::doRead() {
	// detach(curUser.belongings.backpack) -- Belongings keeps its backpack as
	// a plain item list and has no Backpack Bag, so the scroll cannot be
	// detached or consumed (see the header).

	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfMagicMapping::doRead: curUser is null (Java NPE'd at "
			"curUser.belongings, ScrollOfMagicMapping.java:45)");
	}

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
					// GameScene.discoverTile(i, terr) and discover(i) --
					// tilemap repaint and Speck particles. Sample SECRET is
					// audio. Rendering/audio only; see the header.
					noticed = true;
				}
			}
		}
	}

	// GameScene.updateFog() -- rendering.
	// GLog.i(Messages.get(this, "layout")) -- the message log. The text stays
	// reachable through Messages by the class chain.
	// if (noticed) Sample.INSTANCE.play(Assets.Sounds.SECRET) -- audio.
	// SpellSprite.show(curUser, SpellSprite.MAP) and Sample READ -- VFX/audio.
	(void)noticed;  // only drives the unported SECRET sound

	Item::identify();

	// readAnimation(): Scroll's loud stub for Invisibility.dispel, HeroSprite,
	// Catalog and Talent. Guarded like ScrollOfUpgrade's VFX hooks: a headless
	// hero has no sprite, a real sprite refuses loudly.
	if (curUser->sprite != nullptr) {
		readAnimation();
	}
}

// Java (:88-91).
int ScrollOfMagicMapping::value() {
	return isKnown() ? 40 * quantity() : Scroll::value();
}

// Java (:93-95).
void ScrollOfMagicMapping::discover(int cell) {
	(void)cell;
	// CellEmitter.get(cell).start(Speck.factory(Speck.DISCOVER), 0.1f, 4)
	unportedMethod("ScrollOfMagicMapping::discover", "CellEmitter and Speck");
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
