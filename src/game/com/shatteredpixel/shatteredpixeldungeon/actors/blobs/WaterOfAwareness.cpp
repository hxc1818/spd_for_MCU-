// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// WaterOfAwareness (SPN v4.0.3), implementation. WaterOfAwareness.h owns the
// scope and the guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/WaterOfAwareness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BlobEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"

#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Awareness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfIdentify.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace blobs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.WaterOfAwareness";
const char* const kWellWaterName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.WellWater";
const char* const kBlobName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob";
const char* const kActorName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.Actor";
const char* const kObjectName = "java.lang.Object";
const char* const kAwarenessName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Awareness";
const char* const kEquipableItemName =
	"com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem";
const char* const kWandName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";

// Named only through the template argument / registry string, so this
// never-invoked thunk keeps Awareness's SPD_REGISTER_CLASS initializer alive
// in a static archive (Foliage.cpp's kLinkFire pattern).
spd::Ref<buffs::Awareness> (*volatile const kLinkAwareness)() = []() {
	return spd::makeRef<buffs::Awareness>();
};

// Java dereferences Dungeon.level directly (NPE when null); keep it loud.
levels::Level& currentLevel(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java array access throws ArrayIndexOutOfBoundsException; the port cannot
// index out of bounds silently (undefined behaviour).
int32_t javaGet(const std::vector<int32_t>& a, int32_t i, const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)];
}

// The representable core of Belongings.observe() (Belongings.java, see the
// header): identify the six equipped slots, mark the backpack's
// EquipableItem/Wand entries cursed-known, refresh the quickslot.
// ShardOfOblivion.passiveIDDisabled() is false without the trinket, so the
// setIDReady()/GLog branches do not apply; Badges is unported.
void observeBelongings(hero::Hero& h) {
	hero::Belongings& b = h.belongings;

	if (b.weapon() != nullptr) {
		b.weapon()->identify();
	}
	if (b.secondWep() != nullptr) {
		b.secondWep()->identify();
	}
	if (b.armor() != nullptr) {
		// Java: armor.identify() -- Item's final no-arg form. In C++
		// Armor::identify(boolean) hides that overload, so call through the
		// Item interface exactly like ScrollOfIdentify::IDItem.
		static_cast<items::Item&>(*b.armor()).identify();
	}
	if (b.artifact() != nullptr) {
		b.artifact()->identify();
	}
	if (b.misc() != nullptr) {
		b.misc()->identify();
	}
	if (b.ring() != nullptr) {
		b.ring()->identify();
	}
	for (items::bags::Bag::ItemIterator it = b.backpack.iterator();
	     it.hasNext();) {
		const spd::Ref<items::Item> item = it.next();
		if (item->isInstanceOf(kEquipableItemName) ||
		    item->isInstanceOf(kWandName)) {
			item->cursedKnown = true;
		}
	}
	items::Item::updateQuickslot();
}

// Messages class chain: WaterOfAwareness -> WellWater -> Blob -> Actor ->
// Object.
const messages::MessageClass kObjectClass{kObjectName, nullptr};
const messages::MessageClass kActorClass{kActorName, &kObjectClass};
const messages::MessageClass kBlobClass{kBlobName, &kActorClass};
const messages::MessageClass kWellWaterClass{kWellWaterName, &kBlobClass};
const messages::MessageClass kWaterOfAwarenessClass{kName, &kWellWaterClass};

}  // namespace

WaterOfAwareness::WaterOfAwareness() = default;

// Java: @Override protected boolean affectHero( Hero hero ) (:44-73)
bool WaterOfAwareness::affectHero(const spd::Ref<hero::Hero>& hero) {
	// Sample.INSTANCE.play( Assets.Sounds.DRINK ) -- audio is unported.
	// emitter.parent.add( new Identification( hero.sprite.center() ) ) -- the
	// emitter/sprite/particle layers are unported; rendering only.

	// Java: hero.belongings.observe(); -- see observeBelongings().
	observeBelongings(*hero);

	levels::Level& level = currentLevel("WaterOfAwareness::affectHero");
	for (int32_t i = 0; i < level.length(); i++) {
		const int32_t terr = javaGet(level.map, i, "WaterOfAwareness::affectHero");

		if (terr < 0 ||
		    terr >= static_cast<int32_t>(levels::Terrain::flags.size())) {
			// Java: Terrain.flags[terr] on an int[256].
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"WaterOfAwareness::affectHero: terrain id %d is outside "
				"Terrain.flags[256]",
				terr);
		}
		if ((levels::Terrain::flags[static_cast<size_t>(terr)] &
		     levels::Terrain::SECRET) != 0) {
			level.discover(i);

			if (level.heroFOV[static_cast<size_t>(i)] != 0) {
				// GameScene.discoverTile( i, terr ) -- tilemap repaint and
				// particle burst; rendering only.
			}
		}
	}

	// Linker anchor, not a call: see kLinkAwareness.
	(void)kLinkAwareness;

	// Java: Buff.affect( hero, Awareness.class, Awareness.DURATION );
	// prolong instead of a plain affect: an already-active buff's time
	// extends to now+duration, never resets (Buff::prolong's Java contract).
	buffs::Buff::prolong<buffs::Awareness>(hero, kAwarenessName,
	                                       buffs::Awareness::DURATION);

	Dungeon::observe();

	hero->interrupt();

	static const messages::MessageClass kWaterOfAwarenessMsg{
		"com.shatteredpixel.shatteredpixeldungeon.actors.blobs."
		"WaterOfAwareness",
		nullptr};
	utils::GLog::p(messages::Messages::get(&kWaterOfAwarenessMsg, "procced"));

	return true;
}

// Java: @Override protected Item affectItem( Item item, int pos ) (:75-87)
spd::Ref<items::Item> WaterOfAwareness::affectItem(spd::Ref<items::Item> item,
                                                  int32_t pos) {
	(void)pos;  // only the skipped VFX use it
	if (item == nullptr) {
		// Java: item.isIdentified() NPEs on null.
		spd::throwJavaException(
			"NullPointerException",
			"WaterOfAwareness::affectItem: item is null "
			"(WaterOfAwareness.java:77)");
	}

	if (item->isIdentified()) {
		return spd::Ref<items::Item>();
	}

	items::scrolls::ScrollOfIdentify::IDItem(*item);

	// Sample.INSTANCE.play( Assets.Sounds.DRINK ) -- audio is unported.
	// emitter.parent.add( new Identification( tileCenterToWorld( pos ) ) ) --
	// rendering only.

	return item;
}

// Java: @Override public Notes.Landmark landmark() (:89-92)
const char* WaterOfAwareness::landmark() {
	return "com.shatteredpixel.shatteredpixeldungeon.journal.Notes$Landmark"
	       ".WELL_OF_AWARENESS";
}

// Java: @Override public void use( BlobEmitter emitter ) (:94-98)
void WaterOfAwareness::use(effects::BlobEmitter* emitter) {
	// Java: super.use( emitter ); -- WellWater does not override use, so this
	// is Blob.use.
	Blob::use(emitter);
	if (emitter == nullptr) {
		// Java: emitter.pour(...) on null -- NPE.
		spd::throwJavaException(
			"NullPointerException",
			"WaterOfAwareness::use: emitter is null (Java NPE'd at emitter.pour, "
			"WaterOfAwareness.java:97)");
	}
	// Java: emitter.pour( Speck.factory( Speck.QUESTION ), 0.3f );
	emitter->pour(effects::Speck::factory(effects::Speck::QUESTION), 0.3f);
}

// Java: @Override public String tileDesc() (:100-103)
spd::String WaterOfAwareness::tileDesc() {
	return messages::Messages::get(&kWaterOfAwarenessClass, "desc");
}

const char* WaterOfAwareness::javaClassName() const {
	return kName;
}

bool WaterOfAwareness::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       WellWater::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredWaterOfAwareness = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.WaterOfAwareness",
	WaterOfAwareness);

}  // namespace

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
