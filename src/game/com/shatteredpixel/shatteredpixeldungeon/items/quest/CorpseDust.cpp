// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.quest.CorpseDust
// (SPN v4.0.3), implementation. CorpseDust.h owns the port's scope and the
// stub policy; the bodies cite the Java lines that could drift.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/CorpseDust.h"

#include <cstddef>
#include <cstring>
#include <vector>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace quest {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.CorpseDust";
const char* const kDustGhostSpawner =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest."
	"CorpseDust$DustGhostSpawner";
const char* const kDustWraith =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest."
	"CorpseDust$DustWraith";

// Java (:150): private static final String SPAWNPOWER = "spawnpower";
const char* const SPAWNPOWER = "spawnpower";
// Java (:169): private static final String ATK_COUNT = "atk_count";
const char* const ATK_COUNT = "atk_count";

levels::Level& levelOrThrow(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: Dungeon.level is null (Java NPEs on Dungeon.level.mobs)",
			where);
	}
	return *Dungeon::level;
}

// The Ref Java's `this` always is (see FrostBomb's refOf/Bandit's heroRef).
spd::Ref<actors::Char> refOf(actors::Char& ch, const char* where) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: %s has no shared owner, so Buff::affect cannot take a "
			"Ref<Char>",
			where, ch.javaClassName());
	}
	return ch.shared_from_this();
}

// Static-archive anchors: DustGhostSpawner (Buff::affect template) and
// DustWraith (registry name in Wraith::spawnAt) are otherwise referenced only
// by dotted string/template. Never invoked; the reads below keep the symbols.
spd::Ref<CorpseDust::DustGhostSpawner> (*volatile const kLinkDustGhostSpawner)() =
	[]() { return spd::makeRef<CorpseDust::DustGhostSpawner>(); };
spd::Ref<CorpseDust::DustWraith> (*volatile const kLinkDustWraith)() =
	[]() { return spd::makeRef<CorpseDust::DustWraith>(); };

}  // namespace

// Java's instance initializer (:41-48). image is an unported asset id.
CorpseDust::CorpseDust() {
	image_ = sprites::ItemSpriteSheet::DUST;
	cursed = true;
	cursedKnown = true;
	unique = true;
}

// Java (:50-53): an empty list -- this one cannot be dropped.
spd::ArrayList<spd::String> CorpseDust::actions(actors::hero::Hero* hero) {
	(void)hero;
	return spd::ArrayList<spd::String>();
}

// Java (:55-58).
bool CorpseDust::isUpgradable() {
	return false;
}

// Java (:60-63).
bool CorpseDust::isIdentified() {
	return true;
}

// Java (:65-73).
bool CorpseDust::doPickUp(actors::hero::Hero* hero, int32_t pos) {
	if (Item::doPickUp(hero, pos)) {
		utils::GLog::n(messages::Messages::get(messageClass(), "chill"));
		if (hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"CorpseDust::doPickUp: hero is null (Java NPE'd at "
				"Buff.affect, CorpseDust.java:70)");
		}
		(void)kLinkDustGhostSpawner;
		actors::buffs::Buff::affect<CorpseDust::DustGhostSpawner>(
			refOf(*hero, "CorpseDust::doPickUp"), kDustGhostSpawner);
		return true;
	}
	return false;
}

// Java (:75-81).
void CorpseDust::onDetach() {
	if (!Dungeon::hero) {
		spd::throwJavaException(
			"NullPointerException",
			"CorpseDust::onDetach: Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero.buff, CorpseDust.java:76)");
	}
	const spd::Ref<actors::buffs::Buff> spawner =
		Dungeon::hero->buff(kDustGhostSpawner);
	if (spawner != nullptr) {
		std::static_pointer_cast<CorpseDust::DustGhostSpawner>(spawner)
			->dispel();
	}
}

// ---------------------------------------------------------------------------
// DustGhostSpawner (:83-163).
// ---------------------------------------------------------------------------

// Java's instance initializer (:87-90): revivePersists = true.
CorpseDust::DustGhostSpawner::DustGhostSpawner() {
	revivePersists = true;
}

// Java (:94-146).
bool CorpseDust::DustGhostSpawner::act() {
	// Java: if (target instanceof Hero &&
	//             ((Hero) target).belongings.getItem(CorpseDust.class) == null)
	actors::hero::Hero* const heroTarget =
		target != nullptr ? target->asHero() : nullptr;
	if (heroTarget != nullptr &&
	    heroTarget->belongings.getItem(kName) == nullptr) {
		spawnPower = 0;
		spend(TICK);
		return true;
	}

	spawnPower++;
	// Java: int wraiths = 1; // we include the wraith we're trying to spawn
	int32_t wraiths = 1;
	levels::Level& level = levelOrThrow("CorpseDust$DustGhostSpawner::act");
	for (const spd::Ref<actors::mobs::Mob>& mob : level.mobs) {
		if (std::strcmp(mob->javaClassName(), kDustWraith) == 0) {
			wraiths++;
		}
	}

	// Java: int powerNeeded = Math.min(49, wraiths*wraiths);
	const int32_t powerNeeded = spd::Math::min(49, wraiths * wraiths);
	if (powerNeeded <= spawnPower) {
		std::vector<int32_t> candidates;
		// Java: int minDist = Math.round(Dungeon.hero.viewDistance/3f);
		actors::hero::Hero* const hero = Dungeon::hero.get();
		if (hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"CorpseDust$DustGhostSpawner::act: Dungeon.hero is null "
				"(Java NPE'd at Dungeon.hero.viewDistance, "
				"CorpseDust.java:122)");
		}
		const int32_t minDist =
			spd::Math::round(hero->viewDistance / 3.0f);
		for (int32_t i = 0; i < level.length(); i++) {
			const std::size_t cell = static_cast<std::size_t>(i);
			if (level.heroFOV[cell] && !level.solid[cell] &&
			    actors::Actor::findChar(i) == nullptr &&
			    level.distance(i, hero->pos) > minDist) {
				candidates.push_back(i);
			}
		}
		if (!candidates.empty()) {
			(void)kLinkDustWraith;
			actors::mobs::Wraith::spawnAt(
				*spd::game::com::watabou::utils::Random::element(candidates),
				kDustWraith);
			// Java: Sample.INSTANCE.play(Assets.Sounds.CURSED); -- audio.
			spawnPower -= powerNeeded;
		} else {
			// prevents excessive spawn power buildup
			spawnPower = spd::Math::min(spawnPower, 2 * wraiths);
		}
	}

	spend(TICK);
	return true;
}

// Java (:148-161).
void CorpseDust::DustGhostSpawner::dispel() {
	detach();
	levels::Level& level = levelOrThrow("CorpseDust$DustGhostSpawner::dispel");
	for (const spd::Ref<actors::mobs::Mob>& mob : level.mobs.toArray()) {
		if (std::strcmp(mob->javaClassName(), kDustWraith) == 0) {
			mob->die();
		}
	}
	// Java: Game.runOnRenderThread(... Music.INSTANCE.fadeOut(...,
	//       () -> Dungeon.level.playLevelMusic())); -- audio and the render
	// thread are unported.
}

// Java (:150-156).
void CorpseDust::DustGhostSpawner::storeInBundle(spd::Bundle& bundle) const {
	actors::buffs::Buff::storeInBundle(bundle);
	bundle.putInt(SPAWNPOWER, spawnPower);
}

void CorpseDust::DustGhostSpawner::restoreFromBundle(spd::Bundle& bundle) {
	actors::buffs::Buff::restoreFromBundle(bundle);
	spawnPower = bundle.getInt(SPAWNPOWER);
}

const char* CorpseDust::DustGhostSpawner::javaClassName() const {
	return kDustGhostSpawner;
}

bool CorpseDust::DustGhostSpawner::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kDustGhostSpawner) == 0 ||
	       actors::buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* CorpseDust::DustGhostSpawner::messageClass()
	const {
	static const messages::MessageClass kChain{
		kDustGhostSpawner, actors::buffs::Buff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// DustWraith (:165-192).
// ---------------------------------------------------------------------------

CorpseDust::DustWraith::DustWraith() = default;

// Java (:170-181).
//
// C++ SHADOW, NOT AN OVERRIDE: Char::attack(Char, float, float, float) is
// non-virtual in the frozen base (Char.h), so a call through Char* binds
// Char's body and never reaches this one -- the same divergence Goo and DM300
// document. A direct call on a DustWraith still runs Java's atkCount penalty.
bool CorpseDust::DustWraith::attack(actors::Char* enemy, float dmgMulti,
                                   float dmgBonus, float accMulti) {
	if (Dungeon::hero != nullptr && enemy == Dungeon::hero.get()) {
		atkCount++;
		// first attack from each wraith is free, max of -200 point penalty
		// per wraith
		if (atkCount == 2 || atkCount == 3) {
			if (Statistics::questScores.size() <= 1) {
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"CorpseDust$DustWraith::attack: questScores has %d "
					"entries, index 1 is out of bounds (Statistics was not "
					"reset, Statistics.java:179)",
					static_cast<int>(Statistics::questScores.size()));
			}
			Statistics::questScores[1] -= 100;
		}
	}
	return actors::Char::attack(enemy, dmgMulti, dmgBonus, accMulti);
}

// Java (:183-190).
void CorpseDust::DustWraith::storeInBundle(spd::Bundle& bundle) const {
	actors::mobs::Wraith::storeInBundle(bundle);
	bundle.putInt(ATK_COUNT, atkCount);
}

void CorpseDust::DustWraith::restoreFromBundle(spd::Bundle& bundle) {
	actors::mobs::Wraith::restoreFromBundle(bundle);
	atkCount = bundle.getInt(ATK_COUNT);
}

const char* CorpseDust::DustWraith::javaClassName() const {
	return kDustWraith;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* CorpseDust::javaClassName() const {
	return kName;
}

const messages::MessageClass* CorpseDust::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kCorpseDustClass{kName, &kItemClass};
	return &kCorpseDustClass;
}

const messages::MessageClass* CorpseDust::messageClass() const {
	return staticMessageClass();
}

bool CorpseDust::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stubs for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegisteredCorpseDust = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.CorpseDust",
	CorpseDust);

const bool kRegisteredDustGhostSpawner = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.quest."
	"CorpseDust$DustGhostSpawner",
	CorpseDust::DustGhostSpawner);

const bool kRegisteredDustWraith = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.quest."
	"CorpseDust$DustWraith",
	CorpseDust::DustWraith);

}  // namespace

}  // namespace quest
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
