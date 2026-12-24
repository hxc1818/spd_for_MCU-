// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.
// PotionOfCleansing (SPN v4.0.3), implementation. PotionOfCleansing.h owns
// the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/PotionOfCleansing.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/AllyBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Hunger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LostInventory.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {
namespace exotic {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
	"PotionOfCleansing";
const char* const kCleanse =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
	"PotionOfCleansing$Cleanse";
const char* const kAllyBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AllyBuff";
const char* const kLostInventory =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LostInventory";
const char* const kHunger =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hunger";

// Hunger and LostInventory are named here for instanceof-style queries and
// through templates, so these never-invoked thunks keep their translation
// units (and registrations) in a static archive. The volatile reads in
// cleanse() stop the optimiser from dropping them (see Acidic.cpp's
// kLinkOoze). AllyBuff is abstract (protected constructor, no registry entry),
// so it has no thunk; the isInstanceOf query is a virtual call on the buff
// itself and never resolves the class through the registry.
spd::Ref<actors::buffs::Hunger> (*volatile const kLinkHunger)() = []() {
	return spd::makeRef<actors::buffs::Hunger>();
};
spd::Ref<actors::buffs::LostInventory> (*volatile const kLinkLostInventory)() =
	[]() { return spd::makeRef<actors::buffs::LostInventory>(); };

// Buff::prolong takes a Ref<Char> because Char is Ref-owned. A Char without a
// shared owner cannot yield one (shared_from_this would terminate), so refuse
// first -- the FrostBomb.cpp convention.
spd::Ref<actors::Char> refOf(actors::Char& ch, const char* where) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: %s has no shared owner, so Buff::prolong cannot take a "
			"Ref<Char>",
			where, ch.javaClassName());
	}
	return ch.shared_from_this();
}

// Java dereferences Dungeon.level directly (PotionOfCleansing.java:61).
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

}  // namespace

// Java (:46-52).
PotionOfCleansing::PotionOfCleansing() {
	icon = sprites::ItemSpriteSheet::Icons::POTION_CLEANSE;
}

void PotionOfCleansing::apply(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"PotionOfCleansing::apply: hero is null (Java NPE'd at "
			"PotionOfCleansing.cleanse, PotionOfCleansing.java:49)");
	}

	// Java (:48).
	identify(true);

	// Java (:50).
	cleanse(*hero);

	// Java (:51): new Flare( 6, 32 ).color(0xFF4CD2, true).show(
	// curUser.sprite, 2f ) -- VFX only, and the sprite classes are unported.
}

// Java (:55-69).
void PotionOfCleansing::shatter(int32_t cell) {
	actors::Char* const ch = actors::Actor::findChar(cell);
	if (ch == nullptr) {
		// Java (:57): super.shatter(cell);
		Potion::shatter(cell);
		return;
	}

	// Java (:59): splash( cell );
	splash(cell);
	levels::Level& level = requireLevel("PotionOfCleansing::shatter");

	// Java (:61-64): if (Dungeon.level.heroFOV[cell]) { Sample...; identify(); }
	if (heroFovAt(level, cell, "PotionOfCleansing::shatter")) {
		identify(true);
		// Sample.INSTANCE.play(Assets.Sounds.SHATTER) -- audio only.
	}

	// Java (:66-68): if (Actor.findChar(cell) != null) cleanse(...). The set
	// cannot change in between headless, but the re-query is Java's exact code.
	actors::Char* const again = actors::Actor::findChar(cell);
	if (again != nullptr) {
		cleanse(*again);
	}
}

// Java (:71-73).
void PotionOfCleansing::cleanse(actors::Char& ch) {
	cleanse(ch, Cleanse::DURATION);
}

// Java (:75-86).
void PotionOfCleansing::cleanse(actors::Char& ch, float duration) {
	// Char::buffs() returns a COPY, like Java's `new LinkedHashSet<>(buffs)`,
	// so detaching during the walk is safe and the Refs keep each buff alive.
	for (const spd::Ref<actors::buffs::Buff>& b : ch.buffs()) {
		if (b->type == actors::buffs::Buff::buffType::NEGATIVE &&
		    !b->isInstanceOf(kAllyBuff) &&
		    !b->isInstanceOf(kLostInventory)) {
			b->detach();
		}
		if (b->isInstanceOf(kHunger)) {
			static_cast<actors::buffs::Hunger*>(b.get())
				->satisfy(actors::buffs::Hunger::STARVING);
		}
	}

	(void)kLinkHunger;
	(void)kLinkLostInventory;

	// Java (:85): Buff.prolong(ch, Cleanse.class, duration);
	actors::buffs::Buff::prolong<Cleanse>(refOf(ch, "PotionOfCleansing::cleanse"),
	                                     kCleanse, duration);
}

// ---------------------------------------------------------------------------
// PotionOfCleansing.Cleanse (:88-100)
// ---------------------------------------------------------------------------

// Java's instance initializer (:92-94).
PotionOfCleansing::Cleanse::Cleanse() {
	type = buffType::POSITIVE;
}

// Java (:96-99): BuffIndicator.IMMUNITY.
int32_t PotionOfCleansing::Cleanse::icon() {
	return ui::BuffIndicator::IMMUNITY;
}

// Java (:101-104): icon.hardlight(1f, 0f, 2f).
void PotionOfCleansing::Cleanse::tintIcon(watabou::noosa::Image& icon) {
	icon.hardlight(1.0f, 0.0f, 2.0f);
}

// Java (:106-109): Math.max(0, (DURATION - visualcooldown()) / DURATION).
float PotionOfCleansing::Cleanse::iconFadePercent() {
	return spd::Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

const char* PotionOfCleansing::Cleanse::javaClassName() const {
	return kCleanse;
}

bool PotionOfCleansing::Cleanse::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kCleanse) == 0 ||
	       actors::buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* PotionOfCleansing::Cleanse::messageClass() const {
	static const messages::MessageClass kChain{
		kCleanse, actors::buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* PotionOfCleansing::javaClassName() const {
	return kName;
}

const messages::MessageClass* PotionOfCleansing::staticMessageClass() {
	static const messages::MessageClass kPotionOfCleansingClass{
		kName, ExoticPotion::staticMessageClass()};
	return &kPotionOfCleansingClass;
}

const messages::MessageClass* PotionOfCleansing::messageClass() const {
	return staticMessageClass();
}

bool PotionOfCleansing::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       ExoticPotion::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stubs for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegisteredPotionOfCleansing = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
	"PotionOfCleansing",
	PotionOfCleansing);
const bool kRegisteredCleanse = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
	"PotionOfCleansing$Cleanse",
	PotionOfCleansing::Cleanse);

}  // namespace

}  // namespace exotic
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
