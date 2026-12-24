// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.plants.Blindweed
// (SPN v4.0.3), implementation. Blindweed.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Blindweed.h"

#include <cstddef>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Cripple.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/noosa/particles/Emitter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace plants {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Blindweed";
// Nested classes use Java's BINARY name ('$') everywhere (see Plant.cpp).
const char* const kSeedName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Blindweed$Seed";

const char* const kInvisibility =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Invisibility";
const char* const kBlindness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
const char* const kCripple =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple";
const char* const kHazardAssistTracker =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$"
	"HazardAssistTracker";

// Java dereferences Dungeon.level directly (randomDestination and heroFOV):
// a null level is its NullPointerException.
levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java: `ch instanceof Mob`. Hero and Mob are the only direct Char
// subclasses in the Java tree and Hero has none, so on a non-null Char this
// is exactly "not a Hero" -- Char::asHero() is the port's hierarchy seam.
bool isMob(actors::Char& ch) {
	return ch.asHero() == nullptr;
}

// The `(Mob)c` cast that follows `c instanceof Mob`. Sound for the same
// hierarchy reason: a non-Hero Char is a Mob.
actors::mobs::Mob& asMob(actors::Char& ch) {
	return static_cast<actors::mobs::Mob&>(ch);
}

// Buff::affect/prolong take a Ref<Char> because Char is Ref-owned. A Char
// without a shared owner cannot yield one (shared_from_this would hit
// bad_weak_ptr and terminate), so refuse first -- the Guard.cpp convention.
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Blindweed::activate: %s has no shared owner, so Buff::affect "
			"cannot take a Ref<Char>", ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java (:40-43).
Blindweed::Blindweed() {
	image = 11;
	seedClassName = kSeedName;
}

// Java (:46-65).
void Blindweed::activate(actors::Char* ch) {
	if (ch != nullptr) {
		const spd::Ref<actors::Char> target = refOf(*ch);
		actors::hero::Hero* const hero = ch->asHero();

		// Java: if (ch instanceof Hero && subClass == WARDEN)
		//           Buff.affect(ch, Invisibility.class, DURATION/2f);
		if (hero != nullptr &&
		    hero->subClass == actors::hero::HeroSubClass::WARDEN) {
			actors::buffs::Buff::affect<actors::buffs::Invisibility>(
				target, kInvisibility,
				actors::buffs::Invisibility::DURATION / 2.0f);
		} else {
			// Java: Buff.prolong(ch, Blindness.class, Blindness.DURATION);
			actors::buffs::Buff::prolong<actors::buffs::Blindness>(
				target, kBlindness, actors::buffs::Blindness::DURATION);
			// Java: Buff.prolong(ch, Cripple.class, Cripple.DURATION);
			actors::buffs::Buff::prolong<actors::buffs::Cripple>(
				target, kCripple, actors::buffs::Cripple::DURATION);

			if (isMob(*ch)) {
				// Java: Buff.prolong(ch, HazardAssistTracker.class,
				//                    HazardAssistTracker.DURATION);
				actors::buffs::Buff::prolong<
					levels::traps::Trap::HazardAssistTracker>(
					target, kHazardAssistTracker,
					levels::traps::Trap::HazardAssistTracker::DURATION);

				actors::mobs::Mob& mob = asMob(*ch);
				// Java: if (state == HUNTING) state = WANDERING;
				if (mob.state == mob.HUNTING) {
					mob.state = mob.WANDERING;
				}
				// Java: beckon(Dungeon.level.randomDestination(ch));
				mob.beckon(
					requireLevel("Blindweed::activate").randomDestination(ch));
			}
		}
	}

	// Java: if (Dungeon.level.heroFOV[pos])
	//           CellEmitter.get(pos).burst(Speck.factory(Speck.LIGHT), 4);
	if (requireLevel("Blindweed::activate")
	        .heroFOV[static_cast<size_t>(pos)]) {
		// CellEmitter::get is null without an active GameScene (Java's
		// emitter() would NPE there); the headless port skips the burst.
		watabou::noosa::particles::Emitter* const emitter =
			effects::CellEmitter::get(pos);
		if (emitter != nullptr) {
			emitter->burst(effects::Speck::factory(effects::Speck::LIGHT),
			               4);
		}
	}
}

const char* Blindweed::javaClassName() const {
	return kName;
}

const messages::MessageClass* Blindweed::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Plant::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* Blindweed::messageClass() const {
	return staticMessageClass();
}

bool Blindweed::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Plant::isInstanceOf(javaClassName);
}

// Java (:67-73).
Blindweed::Seed::Seed() {
	image_ = sprites::ItemSpriteSheet::SEED_BLINDWEED;
	// image = ItemSpriteSheet.SEED_BLINDWEED -- unported asset id.
	plantClassName = kName;
	plantMessageClass = Blindweed::staticMessageClass();
}

const char* Blindweed::Seed::javaClassName() const {
	return kSeedName;
}

const messages::MessageClass* Blindweed::Seed::staticMessageClass() {
	static const messages::MessageClass kChain{
		kSeedName, Plant::Seed::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* Blindweed::Seed::messageClass() const {
	return staticMessageClass();
}

bool Blindweed::Seed::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kSeedName) == 0 ||
	       Plant::Seed::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegisteredPlant = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.Blindweed", Blindweed);
const bool kRegisteredSeed = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.Blindweed$Seed",
	Blindweed::Seed);

}  // namespace

}  // namespace plants
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
