// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// WaterOfHealth (SPN v4.0.3), implementation. WaterOfHealth.h owns the scope
// and the guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/WaterOfHealth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BlobEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Bleeding.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Cripple.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Hunger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Poison.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Slow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Vertigo.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Vulnerable.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Weakness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Ankh.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KindofMisc.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Waterskin.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRemoveCurse.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.WaterOfHealth";
const char* const kWellWaterName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.WellWater";
const char* const kBlobName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob";
const char* const kActorName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.Actor";
const char* const kObjectName = "java.lang.Object";

const char* const kWaterskinName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Waterskin";
const char* const kAnkhName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Ankh";
const char* const kHungerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hunger";

// PotionOfHealing.cure() detaches these; named only as strings, so each class
// gets a never-invoked thunk to stay in a static archive (Hard C++ rule 6).
const char* const kPoisonName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Poison";
const char* const kCrippleName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple";
const char* const kWeaknessName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Weakness";
const char* const kVulnerableName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Vulnerable";
const char* const kBleedingName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bleeding";
const char* const kBlindnessName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
const char* const kSlowName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Slow";
const char* const kVertigoName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Vertigo";

spd::Ref<buffs::Poison> (*volatile const kLinkPoison)() = []() {
	return spd::makeRef<buffs::Poison>();
};
spd::Ref<buffs::Cripple> (*volatile const kLinkCripple)() = []() {
	return spd::makeRef<buffs::Cripple>();
};
spd::Ref<buffs::Weakness> (*volatile const kLinkWeakness)() = []() {
	return spd::makeRef<buffs::Weakness>();
};
spd::Ref<buffs::Vulnerable> (*volatile const kLinkVulnerable)() = []() {
	return spd::makeRef<buffs::Vulnerable>();
};
spd::Ref<buffs::Bleeding> (*volatile const kLinkBleeding)() = []() {
	return spd::makeRef<buffs::Bleeding>();
};
spd::Ref<buffs::Blindness> (*volatile const kLinkBlindness)() = []() {
	return spd::makeRef<buffs::Blindness>();
};
spd::Ref<buffs::Slow> (*volatile const kLinkSlow)() = []() {
	return spd::makeRef<buffs::Slow>();
};
spd::Ref<buffs::Vertigo> (*volatile const kLinkVertigo)() = []() {
	return spd::makeRef<buffs::Vertigo>();
};

// Messages class chain: WaterOfHealth -> WellWater -> Blob -> Actor -> Object.
const messages::MessageClass kObjectClass{kObjectName, nullptr};
const messages::MessageClass kActorClass{kActorName, &kObjectClass};
const messages::MessageClass kBlobClass{kBlobName, &kActorClass};
const messages::MessageClass kWellWaterClass{kWellWaterName, &kBlobClass};
const messages::MessageClass kWaterOfHealthClass{kName, &kWellWaterClass};

}  // namespace

WaterOfHealth::WaterOfHealth() = default;

// Java: @Override protected boolean affectHero( Hero hero ) (:50-77)
bool WaterOfHealth::affectHero(const spd::Ref<hero::Hero>& hero) {
	if (!hero->isAlive()) {
		return false;
	}

	// Sample.INSTANCE.play( Assets.Sounds.DRINK ) -- audio is unported.

	// Java: PotionOfHealing.cure( hero ); -- the static helper is not ported.
	// Its body is exactly these detaches; Drowsy is unported.
	buffs::Buff::detach(hero, kPoisonName);
	buffs::Buff::detach(hero, kCrippleName);
	buffs::Buff::detach(hero, kWeaknessName);
	buffs::Buff::detach(hero, kVulnerableName);
	buffs::Buff::detach(hero, kBleedingName);
	buffs::Buff::detach(hero, kBlindnessName);
	// Buff.detach( ch, Drowsy.class ) -- Drowsy is unported.
	buffs::Buff::detach(hero, kSlowName);
	buffs::Buff::detach(hero, kVertigoName);

	// Linker anchors, not calls: see the kLink* thunks above.
	(void)kLinkPoison;
	(void)kLinkCripple;
	(void)kLinkWeakness;
	(void)kLinkVulnerable;
	(void)kLinkBleeding;
	(void)kLinkBlindness;
	(void)kLinkSlow;
	(void)kLinkVertigo;

	// Java: hero.belongings.uncurseEquipped();
	// Belongings::uncurseEquipped is not ported; its whole body is this
	// delegation to the ported ScrollOfRemoveCurse::uncurse (Belongings.java).
	items::scrolls::ScrollOfRemoveCurse::uncurse(
		hero.get(),
		{hero->belongings.armor().get(), hero->belongings.weapon().get(),
		 hero->belongings.artifact().get(), hero->belongings.misc().get(),
		 hero->belongings.ring().get(), hero->belongings.secondWep().get()});

	// Java: hero.buff( Hunger.class ).satisfy( Hunger.STARVING ); -- Java NPEs
	// when no Hunger buff is attached; a headless hero may have none, so a
	// missing buff is a no-op.
	if (spd::Ref<buffs::Buff> hunger = hero->buff(kHungerName)) {
		static_cast<buffs::Hunger*>(hunger.get())
			->satisfy(buffs::Hunger::STARVING);
	}

	// Java: if (VialOfBlood.delayBurstHealing()) { Healing ... }
	// else { hero.HP = hero.HT; ... }
	// VialOfBlood is unported: delayBurstHealing() takes its no-trinket
	// default false, so the direct heal branch is the representable one. The
	// delayed branch needs Healing::setHeal(..., applyVialEffect=true), which
	// refuses loudly.
	hero->HP = hero->HT;
	// hero.sprite.emitter().start( Speck.HEALING, ... ) and
	// hero.sprite.showStatusWithIcon( ... ) -- sprite/VFX layer, unported.

	// CellEmitter.get( hero.pos ).start( ShaftParticle.FACTORY, 0.2f, 3 ) --
	// particle layer, unported.

	hero->interrupt();

	static const messages::MessageClass kWaterOfHealthMsg{
		"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.WaterOfHealth",
		nullptr};
	utils::GLog::p(messages::Messages::get(&kWaterOfHealthMsg, "procced"));

	return true;
}

// Java: @Override protected Item affectItem( Item item, int pos ) (:79-99)
spd::Ref<items::Item> WaterOfHealth::affectItem(spd::Ref<items::Item> item,
                                               int32_t pos) {
	(void)pos;  // only the skipped VFX use it
	if (item != nullptr && item->isInstanceOf(kWaterskinName) &&
	    !static_cast<items::Waterskin&>(*item).isFull()) {
		static_cast<items::Waterskin&>(*item).fill();
		// CellEmitter.get( pos ).start( Speck.HEALING, ... ) -- VFX unported.
		// Sample.INSTANCE.play( Assets.Sounds.DRINK ) -- audio unported.
		return item;
	}

	if (item != nullptr && item->isInstanceOf(kAnkhName)) {
		// Java: else if ( item instanceof Ankh && !isBlessed() ) { bless... }
		items::Ankh& ankh = static_cast<items::Ankh&>(*item);
		if (!ankh.isBlessed()) {
			ankh.bless();
			return item;
		}
	}

	if (item == nullptr) {
		// Java: ScrollOfRemoveCurse.uncursable( item ) NPEs on null.
		spd::throwJavaException(
			"NullPointerException",
			"WaterOfHealth::affectItem: item is null (WaterOfHealth.java:91)");
	}

	if (items::scrolls::ScrollOfRemoveCurse::uncursable(*item)) {
		if (items::scrolls::ScrollOfRemoveCurse::uncurse(nullptr, *item)) {
			// CellEmitter.get( pos ).start( ShadowParticle.UP, ... ) -- VFX.
		}
		// Sample.INSTANCE.play( Assets.Sounds.DRINK ) -- audio unported.
		return item;
	}

	return spd::Ref<items::Item>();
}

// Java: @Override public Notes.Landmark landmark() (:101-104)
const char* WaterOfHealth::landmark() {
	return "com.shatteredpixel.shatteredpixeldungeon.journal.Notes$Landmark"
	       ".WELL_OF_HEALTH";
}

// Java: @Override public void use( BlobEmitter emitter ) (:106-110)
void WaterOfHealth::use(effects::BlobEmitter* emitter) {
	// Java: super.use( emitter ); -- WellWater does not override use, so this
	// is Blob.use.
	Blob::use(emitter);
	if (emitter == nullptr) {
		// Java: emitter.start(...) on null -- NPE.
		spd::throwJavaException(
			"NullPointerException",
			"WaterOfHealth::use: emitter is null (Java NPE'd at emitter.start, "
			"WaterOfHealth.java:109)");
	}
	// Java: emitter.start( Speck.factory( Speck.HEALING ), 0.5f, 0 );
	emitter->start(effects::Speck::factory(effects::Speck::HEALING), 0.5f, 0);
}

// Java: @Override public String tileDesc() (:112-115)
spd::String WaterOfHealth::tileDesc() {
	return messages::Messages::get(&kWaterOfHealthClass, "desc");
}

const char* WaterOfHealth::javaClassName() const {
	return kName;
}

bool WaterOfHealth::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       WellWater::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredWaterOfHealth = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.WaterOfHealth",
	WaterOfHealth);

}  // namespace

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
