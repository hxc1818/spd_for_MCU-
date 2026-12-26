// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// PotionOfLevitation (SPN v4.0.3), implementation. PotionOfLevitation.h owns
// the port's scope and the stub policy.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfLevitation.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/ConfusionGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Levitation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfLevitation";
const char* const kConfusionGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ConfusionGas";
const char* const kLevitation =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Levitation";

// ConfusionGas and Levitation are reached only through the registry
// (Blob::seed / Buff::prolong) and a template, so these never-invoked thunks
// keep their translation units (and registrations) in the link. The volatile
// reads below stop the optimiser from dropping them.
spd::Ref<actors::blobs::ConfusionGas> (*volatile const kLinkConfusionGas)() =
	[]() { return spd::makeRef<actors::blobs::ConfusionGas>(); };
spd::Ref<actors::buffs::Levitation> (*volatile const kLinkLevitation)() =
	[]() { return spd::makeRef<actors::buffs::Levitation>(); };

// Java dereferences Dungeon.level directly (PotionOfLevitation.java:47).
levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java indexes boolean[] unchecked; the port refuses out of range instead of
// reading out of bounds.
bool heroFovAt(levels::Level& level, int32_t cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: cell %d, heroFOV length %d", where, cell,
			static_cast<int>(level.heroFOV.size()));
	}
	return level.heroFOV[static_cast<size_t>(cell)] != 0;
}

// Buff::prolong takes a Ref<Char> because Char is Ref-owned. A Char without a
// shared owner cannot yield one (shared_from_this would terminate), so refuse
// first -- the FrostBomb.cpp convention.
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"PotionOfLevitation::apply: %s has no shared owner, so "
			"Buff::prolong cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

PotionOfLevitation::PotionOfLevitation() {
	icon = sprites::ItemSpriteSheet::Icons::POTION_LEVITATE;
}

// Java (:44-55).
void PotionOfLevitation::shatter(int32_t cell) {
	splash(cell);
	levels::Level& level = requireLevel("PotionOfLevitation::shatter");

	if (heroFovAt(level, cell, "PotionOfLevitation::shatter")) {
		// Java (:48): identify() is real.
		identify(true);
		// Java (:50-51): Sample.INSTANCE.play(SHATTER/GAS) -- audio only.
	}

	const spd::Class* const confusionGas = spd::findClass(kConfusionGas);
	if (confusionGas == nullptr) {
		spd::throwJavaException(
			"ClassNotFoundException",
			"PotionOfLevitation::shatter: no C++ class is registered under "
			"\"%s\"",
			kConfusionGas);
	}
	// Linker anchor, not a call: see kLinkConfusionGas.
	(void)kLinkConfusionGas;

	// Java: GameScene.add( Blob.seed( cell, 1000, ConfusionGas.class ) ); (:54)
	const spd::Ref<actors::blobs::Blob> gas =
		actors::blobs::Blob::seed(cell, 1000, confusionGas);
	if (!gas) {
		spd::throwJavaException(
			"NullPointerException",
			"PotionOfLevitation::shatter: Blob.seed returned null");
	}
	scenes::GameScene::add(gas);
}

// Java (:58-62).
void PotionOfLevitation::apply(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"PotionOfLevitation::apply: hero is null (Java NPE'd at "
			"hero.buff, Buff.java:176)");
	}

	// Java (:59).
	identify(true);

	// Java (:60): Buff.prolong( hero, Levitation.class, Levitation.DURATION ).
	(void)kLinkLevitation;
	actors::buffs::Buff::prolong<actors::buffs::Levitation>(
		refOf(*hero), kLevitation, actors::buffs::Levitation::DURATION);

	// Java (:61).
	utils::GLog::i(messages::Messages::get(messageClass(), "float"));
}

// Java (:65-67).
int PotionOfLevitation::value() {
	return isKnown() ? 40 * quantity() : Potion::value();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* PotionOfLevitation::javaClassName() const {
	return kName;
}

const messages::MessageClass* PotionOfLevitation::staticMessageClass() {
	static const messages::MessageClass kPotionOfLevitationClass{
		kName, Potion::staticMessageClass()};
	return &kPotionOfLevitationClass;
}

const messages::MessageClass* PotionOfLevitation::messageClass() const {
	return staticMessageClass();
}

bool PotionOfLevitation::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Potion::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredPotionOfLevitation = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfLevitation",
	PotionOfLevitation);

}  // namespace

}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
