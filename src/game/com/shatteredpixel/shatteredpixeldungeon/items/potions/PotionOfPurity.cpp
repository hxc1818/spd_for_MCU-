// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// PotionOfPurity (SPN v4.0.3), implementation. PotionOfPurity.h owns the
// port's scope and the stub policy.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfPurity.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/audio/Sample.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {

using items::unportedMethod;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfPurity";
const char* const kPotionName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion";

}  // namespace

// Java (:48-52): icon = ItemSpriteSheet.Icons.POTION_PURITY -- an unported
// asset id, so image_ keeps its base default (the Dagger policy) -- and the
// static affectedBlobs list from BlobImmunity.immunities(), which is unported
// (see shatter()).
PotionOfPurity::PotionOfPurity() = default;

// Java (:54-90). The blob sweep (:57-79) needs BlobImmunity's class list,
// which the port's BlobImmunity does not expose, and the FOV burst is
// CellEmitter/Speck VFX. The splash, shatter sound, identify and freshness
// message (:82-88) are real.
void PotionOfPurity::shatter(int32_t cell) {
	// TODO(Wave 56 lane A): the blob sweep needs a public
	// BlobImmunity::immunities() accessor (actors/buffs/BlobImmunity.h) plus
	// PathFinder::buildDistanceMap over Dungeon.level.solid.
	splash(cell);
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"PotionOfPurity::shatter: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.heroFOV, PotionOfPurity.java:83)");
	}
	if (static_cast<size_t>(cell) >= Dungeon::level->heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"PotionOfPurity::shatter: cell %d, heroFOV length %d", cell,
			static_cast<int>(Dungeon::level->heroFOV.size()));
	}
	if (Dungeon::level->heroFOV[static_cast<size_t>(cell)] != 0) {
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
	// GLog.w(Messages.get(this, "protected")) -- GLog is unported; log only,
	// so it is skipped, not faked.
	// Buff.prolong(hero, BlobImmunity.class, BlobImmunity.DURATION) --
	// BlobImmunity is unported. No Blob can exist in this build
	// (Level::restoreFromBundle refuses blobs), so the immunity would have
	// nothing to act on; attaching a stand-in buff would be worse than
	// skipping it.
	// SpellSprite.show(hero, SpellSprite.PURITY) -- unported VFX.
	// Java's last statement is the only headless effect:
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
