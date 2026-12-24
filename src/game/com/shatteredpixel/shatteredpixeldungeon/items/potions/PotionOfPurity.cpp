// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// PotionOfPurity (SPN v4.0.3), implementation. PotionOfPurity.h owns the
// port's scope and the stub policy.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfPurity.h"

#include <cstring>
#include <cstdint>

#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/BlobImmunity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/SpellSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfPurity";
const char* const kPotionName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion";
const char* const kBlobImmunityName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.BlobImmunity";

// Buff statics take a Ref<Char> because Char is Ref-owned. A Char without a
// shared owner cannot yield one (shared_from_this would terminate), so refuse
// first -- the PotionOfHealing.cpp convention. A real hero always has one; a
// stack-built test hero does not, and gets this documented refusal.
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"PotionOfPurity::apply: %s has no shared owner, so Buff::prolong "
			"cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java (:48-52): icon = ItemSpriteSheet.Icons.POTION_PURITY -- an unported
// asset id, so image_ keeps its base default (the Dagger policy). Java's
// static affectedBlobs list is built from BlobImmunity.immunities() in
// shatter(), where it is used.
PotionOfPurity::PotionOfPurity() {
	icon = sprites::ItemSpriteSheet::Icons::POTION_PURITY;
}

// Java (:54-90). The blob sweep (:57-79) is real; the Speck DISCOVER burst is
// rendering-only. The splash, shatter sound, identify and freshness message
// (:82-88) follow.
void PotionOfPurity::shatter(int32_t cell) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"PotionOfPurity::shatter: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.solid, PotionOfPurity.java:57)");
	}
	levels::Level& level = *Dungeon::level;

	// Java (:57): PathFinder.buildDistanceMap( cell, BArray.not(
	// Dungeon.level.solid, null ), DISTANCE );
	watabou::utils::PathFinder::buildDistanceMap(
		cell, watabou::utils::BArray::not_(level.solid, nullptr), DISTANCE);

	// Java (:59-65): every affected blob that exists and has volume.
	spd::ArrayList<spd::Ref<actors::blobs::Blob>> blobs;
	{
		// Java: affectedBlobs = new ArrayList<>(new BlobImmunity()
		// .immunities()).
		actors::buffs::BlobImmunity immunity;
		for (const spd::String& blobName : immunity.immunities()) {
			const spd::Class* const blobClass = spd::findClass(blobName.c_str());
			if (blobClass == nullptr) {
				// An unported class can have no blob instance; Java's map
				// simply has no key for it either.
				continue;
			}
			const spd::Ref<actors::blobs::Blob> blob =
				level.blobs.get(blobClass);
			if (blob != nullptr && blob->volume > 0) {
				blobs.add(blob);
			}
		}
	}

	// Java (:67-79): clear every affected blob on each cell within DISTANCE.
	for (int32_t i = 0; i < level.length(); ++i) {
		if (watabou::utils::PathFinder::distance[static_cast<size_t>(i)] <
		    INT32_MAX) {
			for (const spd::Ref<actors::blobs::Blob>& blob : blobs) {
				blob->clear(i);
			}
			if (level.heroFOV[static_cast<size_t>(i)] != 0) {
				// Java: CellEmitter.get( i ).burst( Speck.factory(
				// Speck.DISCOVER ), 2 ); -- particle VFX, rendering-only.
			}
		}
	}

	splash(cell);
	if (static_cast<size_t>(cell) >= level.heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"PotionOfPurity::shatter: cell %d, heroFOV length %d", cell,
			static_cast<int>(level.heroFOV.size()));
	}
	if (level.heroFOV[static_cast<size_t>(cell)] != 0) {
		// Java: Sample.INSTANCE.play( Assets.Sounds.SHATTER );
		watabou::noosa::Sample::instance().play(Assets::Sounds::SHATTER);
		// Java: identify(); -- Item's final no-arg form (Potion hides it with
		// its identify(boolean) override).
		Item::identify();
		// Java: GLog.i( Messages.get(this, "freshness") );
		utils::GLog::i(messages::Messages::get(messageClass(), "freshness"));
	}
}

// Java (:92-98).
void PotionOfPurity::apply(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"PotionOfPurity::apply: hero is null (Java NPE'd at "
			"Buff.prolong(hero, ...), PotionOfPurity.java:95)");
	}
	// Java (:94): GLog.w( Messages.get(this, "protected") );
	utils::GLog::w(messages::Messages::get(messageClass(), "protected"));
	// Java (:95): Buff.prolong( hero, BlobImmunity.class,
	// BlobImmunity.DURATION );
	actors::buffs::Buff::prolong<actors::buffs::BlobImmunity>(
		refOf(*hero), kBlobImmunityName, actors::buffs::BlobImmunity::DURATION);
	// Java (:96): SpellSprite.show(hero, SpellSprite.PURITY); -- the ported
	// sprite path; headless it is a no-op (no hero sprite or active scene).
	effects::SpellSprite::show(*hero, effects::SpellSprite::PURITY);
	// Java (:97): identify();
	Item::identify();
}

// Java (:100-103).
int PotionOfPurity::value() {
	return isKnown() ? 40 * quantity() : Potion::value();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* PotionOfPurity::javaClassName() const {
	return kName;
}

const messages::MessageClass* PotionOfPurity::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kPotionClass{kPotionName, &kItemClass};
	static const messages::MessageClass kPotionOfPurityClass{kName,
	                                                        &kPotionClass};
	return &kPotionOfPurityClass;
}

const messages::MessageClass* PotionOfPurity::messageClass() const {
	return staticMessageClass();
}

bool PotionOfPurity::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Potion::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredPotionOfPurity = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfPurity",
	PotionOfPurity);

}  // namespace

}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
