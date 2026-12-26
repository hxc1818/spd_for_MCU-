// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. HallowedGround (SPN v4.0.3), implementation. HallowedGround.h owns
// the port's scope, its representation decisions and its TODOs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/HallowedGround.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Cripple.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Regeneration.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Roots.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/GuidingLight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace spells {

namespace {

namespace wu = spd::game::com::watabou::utils;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"HallowedGround";
const char* const kTerrainName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"HallowedGround$HallowedTerrain";
const char* const kFurrowTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"HallowedGround$HallowedFurrowTracker";
const char* const kFireName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";
const char* const kBarrier =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Barrier";
const char* const kRoots =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Roots";
const char* const kCripple =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple";
const char* const kIlluminated =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"GuidingLight$Illuminated";
const char* const kPowerBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"PowerOfMany$PowerBuff";
const char* const kLifeLinkSpellBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"LifeLinkSpell$LifeLinkSpellBuff";

// Java: HeroIcon.HALLOWED_GROUND (:66). HeroIcon is UI-only.
constexpr int32_t HERO_ICON_HALLOWED_GROUND = 52;

HallowedGround& hallowedGroundInstance() {
	static HallowedGround instance;
	return instance;
}

levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

Hero& requireHero(const char* where) {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.hero is null", where);
	}
	return *Dungeon::hero;
}

spd::Ref<Char> charRef(Char& ch, const char* where) {
	spd::Ref<Char> ref = ch.weak_from_this().lock();
	if (!ref) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: %s has no shared owner, so Buff cannot take a Ref<Char>",
			where, ch.javaClassName());
	}
	return ref;
}

// Java array accesses are unchecked; the port refuses out of range instead of
// reading out of bounds.
int32_t javaGet(const std::vector<int32_t>& a, int32_t i, const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)];
}

void javaSet(std::vector<int32_t>& a, int32_t i, int32_t value,
             const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	a[static_cast<size_t>(i)] = value;
}

bool boolAt(const wu::BoolArray& a, int32_t i, const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)] != 0;
}

int32_t distanceAt(int32_t i, const char* where) {
	const std::vector<int32_t>& d = wu::PathFinder::distance;
	if (i < 0 || static_cast<size_t>(i) >= d.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(d.size()));
	}
	return d[static_cast<size_t>(i)];
}

// Java: PowerOfMany.getPoweredAlly() (PowerOfMany.java:192-199), reproduced
// because PowerOfMany is unported and the body only needs the PowerBuff name.
spd::Ref<Char> poweredAlly(const char* where) {
	for (const spd::Ref<Actor>& a : Actor::chars()) {
		Char* const ch = a->asChar();
		if (ch != nullptr && ch->buff(kPowerBuff) != nullptr) {
			return charRef(*ch, where);
		}
	}
	return nullptr;
}

bool containsChar(const spd::ArrayList<spd::Ref<Char>>& list, Char* ch) {
	for (const spd::Ref<Char>& e : list) {
		if (e.get() == ch) {
			return true;
		}
	}
	return false;
}

const spd::Class* hallowedTerrainClass() {
	const spd::Class* const cls = spd::findClass(kTerrainName);
	if (cls == nullptr) {
		spd::throwJavaException("ClassNotFoundException",
		                        "HallowedGround: no class is registered as "
		                        "\"%s\"",
		                        kTerrainName);
	}
	return cls;
}

}  // namespace

HallowedGround& HallowedGround::INSTANCE = hallowedGroundInstance();

// ---------------------------------------------------------------------------
// HallowedGround$HallowedFurrowTracker (:268).
// ---------------------------------------------------------------------------

// Java's instance initializer: { revivePersists = true; }.
HallowedGround::HallowedFurrowTracker::HallowedFurrowTracker() {
	revivePersists = true;
}

const char* HallowedGround::HallowedFurrowTracker::javaClassName() const {
	return kFurrowTrackerName;
}

bool HallowedGround::HallowedFurrowTracker::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kFurrowTrackerName) == 0 ||
	       buffs::CounterBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass*
HallowedGround::HallowedFurrowTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kFurrowTrackerName, buffs::CounterBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// HallowedGround$HallowedTerrain (:166-266).
// ---------------------------------------------------------------------------

// Java (:168-240).
void HallowedGround::HallowedTerrain::evolve() {
	levels::Level& level =
		requireLevel("HallowedGround$HallowedTerrain::evolve");

	blobs::Fire* fire = nullptr;
	const spd::Class* const fireClass = spd::findClass(kFireName);
	if (fireClass != nullptr) {
		const spd::Ref<blobs::Blob> fireBlob = level.blobs.get(fireClass);
		if (fireBlob != nullptr) {
			// Java's blind (Fire) cast: the map key guarantees the type.
			if (!fireBlob->isInstanceOf(kFireName)) {
				spd::throwJavaException(
					"ClassCastException",
					"HallowedGround$HallowedTerrain::evolve: %s cannot be "
					"cast to Fire",
					fireBlob->javaClassName());
			}
			fire = static_cast<blobs::Fire*>(fireBlob.get());
		}
	}

	spd::ArrayList<spd::Ref<Char>> affected;

	// on avg, hallowed ground produces 9/17/25 tiles of grass, 100/67/50% of
	// total tiles. Java reads Dungeon.hero here (NPE if null).
	Hero& hero = requireHero("HallowedGround$HallowedTerrain::evolve");
	const int32_t chance =
		10 + 10 * hero.pointsInTalent(Talent::HALLOWED_GROUND);

	for (int32_t i = area.left - 1; i <= area.right; i++) {
		for (int32_t j = area.top - 1; j <= area.bottom; j++) {
			const int32_t cell = i + j * level.width();
			if (javaGet(cur, cell, "HallowedTerrain::evolve") > 0) {

				// fire destroys hallowed terrain
				if (fire != nullptr && fire->volume > 0 &&
				    javaGet(fire->cur, cell, "HallowedTerrain::evolve") > 0) {
					javaSet(off, cell, 0, "HallowedTerrain::evolve");
					javaSet(cur, cell, 0, "HallowedTerrain::evolve");
					continue;
				}

				const int32_t c =
					javaGet(level.map, cell, "HallowedTerrain::evolve");
				if (c == levels::Terrain::GRASS &&
				    level.plants.get(c) == nullptr) {
					if (wu::Random::Int(chance) == 0) {
						const spd::Ref<buffs::Buff> furrow =
							Dungeon::hero->buff(kFurrowTrackerName);
						if (!buffs::Regeneration::regenOn() ||
						    (furrow != nullptr &&
						     std::static_pointer_cast<
							     HallowedFurrowTracker>(furrow)
								     ->count() > 100)) {
							levels::Level::set(
								cell, levels::Terrain::FURROWED_GRASS);
						} else {
							levels::Level::set(
								cell, levels::Terrain::HIGH_GRASS);
						}
						scenes::GameScene::updateMap(cell);
						// CellEmitter.get(cell).burst(LeafParticle
						//     .LEVEL_SPECIFIC, 5) -- VFX only.
					}
				} else if (c == levels::Terrain::EMPTY ||
				           c == levels::Terrain::EMBERS ||
				           c == levels::Terrain::EMPTY_DECO) {
					levels::Level::set(cell, levels::Terrain::GRASS);
					scenes::GameScene::updateMap(cell);
					// CellEmitter.get(cell).burst(LeafParticle
					//     .LEVEL_SPECIFIC, 2) -- VFX only.
				}

				Char* const ch = Actor::findChar(cell);
				if (ch != nullptr) {
					affected.add(charRef(
						*ch, "HallowedGround$HallowedTerrain::evolve"));
				}

				javaSet(off, cell,
				        javaGet(cur, cell, "HallowedTerrain::evolve") - 1,
				        "HallowedTerrain::evolve");
				volume += javaGet(off, cell, "HallowedTerrain::evolve");
			} else {
				javaSet(off, cell, 0, "HallowedTerrain::evolve");
			}
		}
	}

	// max of 100 turns of grass per hero level before it starts to furrow
	if (volume > 0) {
		buffs::Buff::count<HallowedFurrowTracker>(
			charRef(hero, "HallowedGround$HallowedTerrain::evolve"),
			kFurrowTrackerName, 1.0f);
	}

	const spd::Ref<Char> ally = poweredAlly(
		"HallowedGround$HallowedTerrain::evolve(PowerOfMany)");
	if (ally != nullptr && ally->buff(kLifeLinkSpellBuff) != nullptr) {
		const bool heroIn = containsChar(affected, &hero);
		const bool allyIn = containsChar(affected, ally.get());
		if (heroIn && !allyIn) {
			affected.add(ally);
		} else if (!heroIn && allyIn) {
			affected.add(charRef(hero,
			                     "HallowedGround$HallowedTerrain::evolve"));
		}
	}

	for (const spd::Ref<Char>& ch : affected) {
		affectChar(*ch);
	}
}

// Java (:242-254).
void HallowedGround::HallowedTerrain::affectChar(Char& ch) {
	if (ch.alignment == Char::Alignment::ALLY) {
		if (&ch == Dungeon::hero.get() || ch.HP == ch.HT) {
			buffs::Buff::affect<buffs::Barrier>(
				charRef(ch, "HallowedGround$HallowedTerrain::affectChar"),
				kBarrier)
				->incShield(1);
			// ch.sprite.showStatusWithIcon(...) -- floating text.
		} else {
			ch.HP++;
			// ch.sprite.showStatusWithIcon(...) -- floating text.
		}
	} else if (!ch.flying && ch.buff(kRoots) == nullptr) {
		buffs::Buff::prolong<buffs::Cripple>(
			charRef(ch, "HallowedGround$HallowedTerrain::affectChar"),
			kCripple, 1.0f);
	}
}

// Java (:256-260).
void HallowedGround::HallowedTerrain::use(effects::BlobEmitter* emitter) {
	blobs::Blob::use(emitter);
	// TODO(BlobEmitter): not ported at this commit -- emitter.pour(
	// ShaftParticle.FACTORY, 1f);
}

// Java (:262-265).
spd::String HallowedGround::HallowedTerrain::tileDesc() {
	return messages::Messages::get(messageClass(), "desc");
}

const char* HallowedGround::HallowedTerrain::javaClassName() const {
	return kTerrainName;
}

bool HallowedGround::HallowedTerrain::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kTerrainName) == 0 ||
	       blobs::Blob::isInstanceOf(javaClassName);
}

// Java chain: HallowedTerrain -> Blob -> Actor -> java.lang.Object.
const messages::MessageClass* HallowedGround::HallowedTerrain::messageClass()
	const {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kActorClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Actor",
		&kObjectClass};
	static const messages::MessageClass kBlobClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob",
		&kActorClass};
	static const messages::MessageClass kChain{kTerrainName, &kBlobClass};
	return &kChain;
}

// ---------------------------------------------------------------------------
// The spell (:60-270).
// ---------------------------------------------------------------------------

// Java (:64-67).
int32_t HallowedGround::icon() {
	return HERO_ICON_HALLOWED_GROUND;
}

// Java (:69-72).
float HallowedGround::chargeUse(Hero& hero) {
	(void)hero;
	return 2.0f;
}

// Java (:74-77).
int32_t HallowedGround::targetingFlags() {
	return mechanics::Ballistica::STOP_TARGET;
}

// Java (:79-82).
bool HallowedGround::canCast(Hero& hero) {
	return ClericSpell::canCast(hero) &&
	       hero.hasTalent(Talent::HALLOWED_GROUND);
}

// Java (:84-136).
void HallowedGround::onTargetSelected(items::artifacts::HolyTome& tome,
                                     Hero& hero,
                                     std::optional<int32_t> target) {
	if (!target.has_value()) {
		return;
	}
	const int32_t cell = *target;

	levels::Level& level = requireLevel("HallowedGround::onTargetSelected");

	if (boolAt(level.solid, cell, "HallowedGround::onTargetSelected") ||
	    !boolAt(level.heroFOV, cell, "HallowedGround::onTargetSelected")) {
		utils::GLog::w(
			messages::Messages::get(messageClass(), "invalid_target"));
		return;
	}

	spd::ArrayList<spd::Ref<Char>> affected;

	const int32_t points = hero.pointsInTalent(Talent::HALLOWED_GROUND);
	wu::PathFinder::buildDistanceMap(
		cell, wu::BArray::not_(level.solid, nullptr), points);
	for (int32_t i = 0; i < level.length(); i++) {
		if (distanceAt(i, "HallowedGround::onTargetSelected") != INT32_MAX) {
			const int32_t c =
				javaGet(level.map, i, "HallowedGround::onTargetSelected");
			if (c == levels::Terrain::EMPTY ||
			    c == levels::Terrain::EMBERS ||
			    c == levels::Terrain::EMPTY_DECO) {
				levels::Level::set(i, levels::Terrain::GRASS);
				scenes::GameScene::updateMap(i);
				// CellEmitter.get(i).burst(LeafParticle.LEVEL_SPECIFIC, 2)
				// -- VFX only.
			}
			const spd::Ref<blobs::Blob> gas =
				blobs::Blob::seed(i, 20, hallowedTerrainClass(), level);
			if (gas != nullptr) {
				scenes::GameScene::add(gas);
			}
			// CellEmitter.get(i).burst(ShaftParticle.FACTORY, 2) -- VFX only.

			Char* const ch = Actor::findChar(i);
			if (ch != nullptr) {
				affected.add(charRef(*ch, "HallowedGround::onTargetSelected"));
			}
		}
	}

	const spd::Ref<Char> ally =
		poweredAlly("HallowedGround::onTargetSelected(PowerOfMany)");
	if (ally != nullptr && ally->buff(kLifeLinkSpellBuff) != nullptr) {
		const bool heroIn = containsChar(affected, &hero);
		const bool allyIn = containsChar(affected, ally.get());
		if (heroIn && !allyIn) {
			affected.add(ally);
		} else if (!heroIn && allyIn) {
			affected.add(charRef(hero, "HallowedGround::onTargetSelected"));
		}
	}

	for (const spd::Ref<Char>& ch : affected) {
		affectChar(*ch);
	}

	// Sample.INSTANCE.play(Assets.Sounds.MELD) -- audio only.
	// hero.sprite.zap(target) -- the sprite layer.
	hero.spendAndNext(1.0f);

	onSpellCast(tome, hero);
}

// Java (:138-159).
void HallowedGround::affectChar(Char& ch) {
	if (ch.alignment == Char::Alignment::ALLY) {
		if (&ch == Dungeon::hero.get() || ch.HP == ch.HT) {
			const int32_t barrierToGive = spd::Math::min(15, 30 - ch.shielding());
			buffs::Buff::affect<buffs::Barrier>(
				charRef(ch, "HallowedGround::affectChar"), kBarrier)
				->incShield(barrierToGive);
			// ch.sprite.showStatusWithIcon(...) -- floating text.
		} else {
			int32_t barrier = 15 - (ch.HT - ch.HP);
			barrier = spd::Math::max(barrier, 0);
			ch.HP += 15 - barrier;
			// ch.sprite.showStatusWithIcon(...) -- floating text.
			if (barrier > 0) {
				buffs::Buff::affect<buffs::Barrier>(
					charRef(ch, "HallowedGround::affectChar"), kBarrier)
					->incShield(barrier);
				// ch.sprite.showStatusWithIcon(...) -- floating text.
			}
		}
	} else if (!ch.flying) {
		buffs::Buff::affect<GuidingLight::Illuminated>(
			charRef(ch, "HallowedGround::affectChar"), kIlluminated);
		buffs::Buff::affect<buffs::Roots>(
			charRef(ch, "HallowedGround::affectChar"), kRoots, 2.0f);
	}
}

// Java (:161-164).
spd::String HallowedGround::desc() {
	Hero& hero = requireHero("HallowedGround::desc");
	const int32_t area = 1 + 2 * hero.pointsInTalent(Talent::HALLOWED_GROUND);
	return messages::Messages::get(messageClass(), "desc", area) + "\n\n" +
	       messages::Messages::get(
		       messageClass(), "charge_cost",
		       static_cast<int32_t>(chargeUse(hero)));
}

const messages::MessageClass* HallowedGround::messageClass() const {
	static const messages::MessageClass kChain{
		kName, TargetedClericSpell::messageClass()};
	return &kChain;
}

namespace {

const bool kRegisteredTerrain = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"HallowedGround$HallowedTerrain",
	HallowedGround::HallowedTerrain);
const bool kRegisteredFurrowTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"HallowedGround$HallowedFurrowTracker",
	HallowedGround::HallowedFurrowTracker);

}  // namespace

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
