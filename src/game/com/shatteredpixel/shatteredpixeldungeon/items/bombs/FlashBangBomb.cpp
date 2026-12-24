// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.bombs.
// FlashBangBomb (SPN v4.0.3), implementation. FlashBangBomb.h owns the port's
// scope, the dispatch note and the VFX omissions; bodies cite the Java lines.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/FlashBangBomb.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Electricity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Paralysis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace bombs {

namespace {

namespace wutils = spd::game::com::watabou::utils;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.FlashBangBomb";
const char* const kElectricity =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Electricity";
const char* const kParalysis =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis";

// Never-invoked thunks: Electricity is a bare DamageSource class name and
// Paralysis is a template argument, so these keep their translation units in
// the link. The volatile reads in explode() stop the optimiser dropping them.
spd::Ref<actors::blobs::Electricity> (*volatile const kLinkElectricity)() =
	[]() { return spd::makeRef<actors::blobs::Electricity>(); };
spd::Ref<actors::buffs::Paralysis> (*volatile const kLinkParalysis)() = []() {
	return spd::makeRef<actors::buffs::Paralysis>();
};

// Java dereferences Dungeon.level directly (FlashBangBomb.java:61).
levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java: `ch == Dungeon.hero` (FlashBangBomb.java:78/:82).
bool isDungeonHero(actors::Char& ch) {
	actors::hero::Hero* const hero = ch.asHero();
	return hero != nullptr && Dungeon::hero.get() == hero;
}

// Buff::prolong takes a Ref<Char> because Char is Ref-owned; refuse a Char
// without a shared owner first (the BurningTrap.cpp convention).
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"FlashBangBomb::explode: %s has no shared owner, so "
			"Buff::prolong cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java's instance initializer (:49-51) only assigns the sprite image.
FlashBangBomb::FlashBangBomb() {
	image_ = sprites::ItemSpriteSheet::FLASHBANG;
}

// Java (:54).
int32_t FlashBangBomb::explosionRange() {
	return 2;
}

// Java (:59).
void FlashBangBomb::explode(int32_t cell) {
	// Java: super.explode(cell); (:60)
	Bomb::explode(cell);

	levels::Level& level = requireLevel("FlashBangBomb::explode");

	// Java: PathFinder.buildDistanceMap( cell, BArray.not(
	//           Dungeon.level.solid, null ), explosionRange() ); (:63)
	wutils::BoolArray passable = wutils::BArray::not_(level.solid);
	wutils::PathFinder::buildDistanceMap(cell, passable, explosionRange());

	std::vector<actors::Char*> affected;
	const std::vector<int32_t>& distance = wutils::PathFinder::distance;
	for (int i = 0; i < static_cast<int>(distance.size()); i++) {
		// Java: if (PathFinder.distance[i] < Integer.MAX_VALUE &&
		//           Actor.findChar(i) != null) affected.add(...); (:64-67)
		if (distance[static_cast<size_t>(i)] >= spd::Integer::MAX_VALUE) {
			continue;
		}
		actors::Char* const ch = actors::Actor::findChar(i);
		if (ch != nullptr) {
			affected.push_back(ch);
		}
	}

	// Java: ArrayList<Lightning.Arc> arcs = new ArrayList<>(); (:70) -- the
	// arc overlay is pure VFX and omitted.

	for (actors::Char* const ch : affected) {
		// Java: int damage = Math.round(Random.NormalIntRange(
		//           4 + Dungeon.scalingDepth(),
		//           12 + 3*Dungeon.scalingDepth()) / 4f);
		//       ch.damage(damage, new Electricity()); (:73-74)
		const int32_t rolled = wutils::Random::NormalIntRange(
			4 + Dungeon::scalingDepth(), 12 + 3 * Dungeon::scalingDepth());
		const int32_t damage =
			spd::Math::round(static_cast<float>(rolled) / 4.0f);
		ch->damage(damage, actors::Char::DamageSource(kElectricity));
		// Linker anchors, not calls.
		(void)kLinkElectricity;

		// Java: if (ch.isAlive()) Buff.prolong(ch, Paralysis.class,
		//           Paralysis.DURATION); (:75-76)
		if (ch->isAlive()) {
			actors::buffs::Buff::prolong<actors::buffs::Paralysis>(
				refOf(*ch), kParalysis, actors::buffs::Paralysis::DURATION);
			(void)kLinkParalysis;
		}

		// Java: arcs.add(new Lightning.Arc(...)); (:77) -- VFX.

		// Java: if (ch == Dungeon.hero) GameScene.flash(0x80FFFFFF); (:78-80)
		if (isDungeonHero(*ch)) {
			scenes::GameScene::flash(0x80FFFFFF);
		}

		// Java: if (ch == Dungeon.hero && !ch.isAlive()) {
		//           Badges.validateDeathFromFriendlyMagic();
		//           GLog.n(Messages.get(this, "ondeath"));
		//           Dungeon.fail(this); } (:82-86)
		if (isDungeonHero(*ch) && !ch->isAlive()) {
			Badges::validateDeathFromFriendlyMagic();
			utils::GLog::n(
				messages::Messages::get(messageClass(), "ondeath"));
			Dungeon::fail(spd::findClass(javaClassName()));
		}
	}

	// Java: CellEmitter.center(cell).burst(SparkParticle.FACTORY, 20);
	//       Dungeon.hero.sprite.parent.addToFront(new Lightning(arcs, null));
	//       Sample.INSTANCE.play(Assets.Sounds.LIGHTNING); (:88-91)
	// -- pure VFX/audio.
}

// Java (:95).
int FlashBangBomb::value() {
	// Java: quantity * (20 + 30) -- the prices of ingredients.
	return quantity() * (20 + 30);
}

const char* FlashBangBomb::javaClassName() const {
	return kName;
}

const messages::MessageClass* FlashBangBomb::staticMessageClass() {
	static const messages::MessageClass kFlashBangClass{
		kName, Bomb::staticMessageClass()};
	return &kFlashBangClass;
}

const messages::MessageClass* FlashBangBomb::messageClass() const {
	return staticMessageClass();
}

bool FlashBangBomb::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Bomb::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredFlashBangBomb = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.FlashBangBomb",
	FlashBangBomb);

}  // namespace

}  // namespace bombs
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
