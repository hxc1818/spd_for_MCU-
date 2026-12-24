// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.plants.Fadeleaf
// (SPN v4.0.3), implementation. Fadeleaf.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Fadeleaf.h"

#include <cstddef>
#include <cstring>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/InterlevelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/noosa/Game.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace plants {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Fadeleaf";
const char* const kSeedName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Fadeleaf$Seed";

const char* const kHazardAssistTracker =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$"
	"HazardAssistTracker";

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

spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Fadeleaf::activate: %s has no shared owner, so Buff::prolong "
			"cannot take a Ref<Char>", ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java (:41-44).
Fadeleaf::Fadeleaf() {
	image = 10;
	seedClassName = kSeedName;
}

// Java (:47-76).
void Fadeleaf::activate(actors::Char* ch) {
	if (ch != nullptr) {
		actors::hero::Hero* const hero = ch->asHero();
		if (hero != nullptr) {
			// Java: ((Hero)ch).curAction = null;
			hero->curAction = nullptr;

			// Java: if (subClass == WARDEN &&
			//           Dungeon.interfloorTeleportAllowed())
			if (hero->subClass == actors::hero::HeroSubClass::WARDEN &&
			    Dungeon::interfloorTeleportAllowed()) {
				// Java: Level.beforeTransition();
				levels::Level::beforeTransition();
				// Java: InterlevelScene.mode = InterlevelScene.Mode.RETURN;
				//       InterlevelScene.returnDepth =
				//           Math.max(1, (Dungeon.depth - 1));
				//       InterlevelScene.returnBranch = 0;
				//       InterlevelScene.returnPos = -2;
				//       Game.switchScene( InterlevelScene.class );
				scenes::InterlevelScene::mode =
					scenes::InterlevelScene::Mode::RETURN;
				scenes::InterlevelScene::returnDepth =
					spd::Math::max(1, Dungeon::depth - 1);
				scenes::InterlevelScene::returnBranch = 0;
				scenes::InterlevelScene::returnPos = -2;
				watabou::noosa::Game::switchScene(
					&scenes::InterlevelScene::createScene);
			} else {
				// Java: ScrollOfTeleportation.teleportChar(ch, Fadeleaf.class);
				items::scrolls::ScrollOfTeleportation::teleportChar(*ch, kName);
			}
		} else if (isMob(*ch) &&
		           !actors::Char::hasProp(
			           ch, actors::Char::Property::IMMOVABLE)) {
			// Java: Buff.prolong(ch, HazardAssistTracker.class, DURATION);
			actors::buffs::Buff::prolong<
				levels::traps::Trap::HazardAssistTracker>(
				refOf(*ch), kHazardAssistTracker,
				levels::traps::Trap::HazardAssistTracker::DURATION);
			// Java: ScrollOfTeleportation.teleportChar(ch, Fadeleaf.class);
			items::scrolls::ScrollOfTeleportation::teleportChar(*ch, kName);
		}
	}

	// Java: if (Dungeon.level.heroFOV[pos])
	//           CellEmitter.get(pos).start(Speck.factory(Speck.LIGHT), 0.2f, 3);
	if (requireLevel("Fadeleaf::activate")
	        .heroFOV[static_cast<size_t>(pos)]) {
		// CellEmitter::get is null without an active GameScene (Java's
		// emitter() would NPE there); the headless port skips the burst.
		watabou::noosa::particles::Emitter* const emitter =
			effects::CellEmitter::get(pos);
		if (emitter != nullptr) {
			emitter->start(effects::Speck::factory(effects::Speck::LIGHT),
			               0.2f, 3);
		}
	}
}

const char* Fadeleaf::javaClassName() const {
	return kName;
}

const messages::MessageClass* Fadeleaf::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Plant::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* Fadeleaf::messageClass() const {
	return staticMessageClass();
}

bool Fadeleaf::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Plant::isInstanceOf(javaClassName);
}

// Java (:78-83).
Fadeleaf::Seed::Seed() {
	image_ = sprites::ItemSpriteSheet::SEED_FADELEAF;
	// image = ItemSpriteSheet.SEED_FADELEAF -- unported asset id.
	plantClassName = kName;
	plantMessageClass = Fadeleaf::staticMessageClass();
}

const char* Fadeleaf::Seed::javaClassName() const {
	return kSeedName;
}

const messages::MessageClass* Fadeleaf::Seed::staticMessageClass() {
	static const messages::MessageClass kChain{
		kSeedName, Plant::Seed::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* Fadeleaf::Seed::messageClass() const {
	return staticMessageClass();
}

bool Fadeleaf::Seed::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kSeedName) == 0 ||
	       Plant::Seed::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredPlant = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.Fadeleaf", Fadeleaf);
const bool kRegisteredSeed = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.Fadeleaf$Seed",
	Fadeleaf::Seed);

}  // namespace

}  // namespace plants
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
