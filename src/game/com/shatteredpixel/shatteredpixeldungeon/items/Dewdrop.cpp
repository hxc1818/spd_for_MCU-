// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.Dewdrop
// (SPN v4.0.3), implementation. Dewdrop.h owns the port's scope and the stub
// policy; the bodies cite the Java lines that could drift.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Dewdrop.h"

#include <cstddef>
#include <cstring>

#include "compat/Bundle.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Waterskin.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Dewdrop";
const char* const kWaterskin =
	"com.shatteredpixel.shatteredpixeldungeon.items.Waterskin";
const char* const kBarrier =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Barrier";

// Linker anchors (the static-archive rule) for classes named only by their
// dotted string / through a template. Never called.
spd::Ref<Waterskin> (*volatile const kLinkWaterskin)() = []() {
	return spd::makeRef<Waterskin>();
};
spd::Ref<actors::buffs::Barrier> (*volatile const kLinkBarrier)() = []() {
	return spd::makeRef<actors::buffs::Barrier>();
};

// Dungeon.level for direct dereferences: Java NPEs on null, the port refuses
// loudly instead of touching a null Ref.
levels::Level& levelOrThrow(const char* method) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", method);
	}
	return *Dungeon::level;
}

}  // namespace

// Java's instance initializer (:45-50). `image = ItemSpriteSheet.DEWDROP` is
// an unported asset id (the Dagger policy).
Dewdrop::Dewdrop() {
	image_ = sprites::ItemSpriteSheet::DEWDROP;
	stackable = true;
	dropsDownHeap = true;
}

// Java (:52-80).
bool Dewdrop::doPickUp(actors::hero::Hero* hero, int32_t pos) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Dewdrop::doPickUp: hero is null (Java NPE'd at hero.belongings, "
			"Dewdrop.java:55)");
	}

	const spd::Ref<Item> flaskItem = hero->belongings.getItem(kWaterskin);
	(void)kLinkWaterskin;
	Waterskin* const flask = flaskItem != nullptr
	                            ? static_cast<Waterskin*>(flaskItem.get())
	                            : nullptr;

	// Java: Catalog.setSeen(getClass()); -- journal state, Catalog unported.
	// Java: Statistics.itemTypesDiscovered.add(getClass()); -- real state,
	// and the registry entry is exactly Java's Class object.
	const spd::Class* const cls = spd::findClass(javaClassName());
	if (cls != nullptr) {
		Statistics::itemTypesDiscovered.add(cls);
	}

	if (flask != nullptr && !flask->isFull()) {
		flask->collectDew(*this);
		// Java: GameScene.pickUp( this, pos ); -- toolbar/heap UI.
	} else {
		levels::Level& level = levelOrThrow("Dewdrop::doPickUp");
		if (pos < 0 || static_cast<std::size_t>(pos) >= level.map.size()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"Dewdrop::doPickUp: pos %d outside the %d-cell map", pos,
				static_cast<int>(level.map.size()));
		}
		const int32_t terr = level.map[static_cast<std::size_t>(pos)];
		if (!consumeDew(1, hero,
		                terr == levels::Terrain::ENTRANCE ||
		                    terr == levels::Terrain::ENTRANCE_SP ||
		                    terr == levels::Terrain::EXIT ||
		                    terr == levels::Terrain::UNLOCKED_EXIT)) {
			return false;
		}
		// Java: Catalog.countUse(getClass()); -- journal state.
	}

	// Java: Sample.INSTANCE.play( Assets.Sounds.DEWDROP ); -- audio.
	hero->spendAndNext(pickupDelay());

	return true;
}

// Java (:82-128).
bool Dewdrop::consumeDew(int32_t quantity, actors::hero::Hero* hero,
                         bool force) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Dewdrop::consumeDew: hero is null (Java NPE'd at hero.HT, "
			"Dewdrop.java:84)");
	}

	// 20 drops for a full heal.
	const int effect = spd::Math::round(hero->HT * 0.05f * quantity);

	int heal = spd::Math::min(hero->HT - hero->HP, effect);

	int shield = 0;
	if (hero->hasTalent(actors::hero::Talent::SHIELDING_DEW)) {
		// Linker anchor, not a call: see kLinkBarrier.
		(void)kLinkBarrier;
		// VialOfBlood is unported; no trinket can be equipped in this build,
		// so delayBurstHealing() is false and totalHealMultiplier() is 1
		// (their own no-trinket values, the WaterOfHealth reduction). Java's
		// heal adjustment is therefore dead here:
		//   if (quantity > 1 && heal < effect && VialOfBlood.delayBurstHealing())
		//       heal = Math.round(heal/VialOfBlood.totalHealMultiplier());

		shield = effect - heal;

		const int maxShield = spd::Math::round(
			hero->HT * 0.2f *
			hero->pointsInTalent(actors::hero::Talent::SHIELDING_DEW));
		int curShield = 0;
		const spd::Ref<actors::buffs::Buff> barrier = hero->buff(kBarrier);
		if (barrier != nullptr) {
			curShield = static_cast<actors::buffs::Barrier*>(barrier.get())
			                ->shielding();
		}
		shield = spd::Math::min(shield, maxShield - curShield);
	}

	if (heal > 0 || shield > 0) {
		// The delayed-Healing branch needs VialOfBlood.delayBurstHealing()
		// (false here) and Healing::setHeal(..., applyVialEffect=true), which
		// refuses loudly; the direct heal is Java's no-vial path.
		hero->HP += heal;
		// hero.sprite.showStatusWithIcon(...) -- sprite layer.

		if (shield > 0) {
			actors::buffs::Buff::affect<actors::buffs::Barrier>(
				hero->shared_from_this(), kBarrier)
				->incShield(shield);
			// hero.sprite.showStatusWithIcon(...) -- sprite layer.
		}
	} else if (!force) {
		utils::GLog::i(
			messages::Messages::get(staticMessageClass(), "already_full"));
		return false;
	}

	return true;
}

// Java (:130-133).
bool Dewdrop::isUpgradable() {
	return false;
}

// Java (:135-138).
bool Dewdrop::isIdentified() {
	return true;
}

// Java (:142-149): max of one dew in a stack.
Item& Dewdrop::merge(Item& other) {
	if (isSimilar(other)) {
		quantity_ = 1;
		other.quantity(0);
	}
	return *this;
}

// Java (:151-155).
Item& Dewdrop::quantity(int32_t value) {
	quantity_ = spd::Math::min(value, 1);
	return *this;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Dewdrop::javaClassName() const {
	return kName;
}

const messages::MessageClass* Dewdrop::staticMessageClass() {
	static const messages::MessageClass kDewdropClass{
		kName, Item::staticMessageClass()};
	return &kDewdropClass;
}

const messages::MessageClass* Dewdrop::messageClass() const {
	return staticMessageClass();
}

bool Dewdrop::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredDewdrop = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.Dewdrop", Dewdrop);

}  // namespace

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
