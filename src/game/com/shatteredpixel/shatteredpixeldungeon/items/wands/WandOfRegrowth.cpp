// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.wands.
// WandOfRegrowth (SPN v4.0.3), implementation. WandOfRegrowth.h owns the
// port's scope, its seams and its loud stubs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfRegrowth.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Doom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Roots.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Dewdrop.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Sungrass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/ColorMath.h"
#include "game/com/watabou/utils/GameMath.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace wands {

namespace {

namespace wu = ::spd::game::com::watabou::utils;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfRegrowth";
const char* const kDewcatcherName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfRegrowth$Dewcatcher";
const char* const kDewcatcherSeedName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfRegrowth$Dewcatcher$Seed";
const char* const kSeedpodName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfRegrowth$Seedpod";
const char* const kSeedpodSeedName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfRegrowth$Seedpod$Seed";
const char* const kLotusName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfRegrowth$Lotus";

const char* const kRootsName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Roots";
const char* const kDoomName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Doom";
const char* const kWildMagicTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.mage."
	"WildMagic$WildMagicTracker";
const char* const kDwarfKingName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing";
const char* const kPlantSeedName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Plant$Seed";
const char* const kSungrassHealth =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Sungrass$Health";

const char* const kNPCName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.NPC";
const char* const kMobName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mob";
const char* const kCharName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.Char";
const char* const kActorName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.Actor";

// Java (:323-324): the save keys.
const char* const kTotal = "totChrgUsed";
const char* const kOver = "chargesOverLimit";
// Java (:497): private static final String WAND_LVL = "wand_lvl".
const char* const kWandLvl = "wand_lvl";

// Static-archive linkage anchors (the mandatory-rule thunks). Roots and Doom
// are named only through dotted strings and the Buff template/immunity list,
// so without an out-of-line reference the linker could drop their .obj and
// their SPD_REGISTER_CLASS initializers. Constructing one in a never-called
// thunk names the constructor and vtable; the volatile read in the caller
// keeps it.
spd::Ref<actors::buffs::Roots> (*volatile const kLinkRoots)() = []() {
	return spd::makeRef<actors::buffs::Roots>();
};
spd::Ref<actors::buffs::Doom> (*volatile const kLinkDoom)() = []() {
	return spd::makeRef<actors::buffs::Doom>();
};

// Dungeon.level for Java's direct dereference: a null level is its
// NullPointerException.
levels::Level& levelOrThrow(const char* method) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", method);
	}
	return *Dungeon::level;
}

// Java List<Integer> helpers for the port's std::vector<int> cells.
bool contains(const std::vector<int32_t>& v, int32_t value) {
	return std::find(v.begin(), v.end(), value) != v.end();
}

void removeValue(std::vector<int32_t>& v, int32_t value) {
	const std::vector<int32_t>::iterator it =
		std::find(v.begin(), v.end(), value);
	if (it != v.end()) {
		v.erase(it);
	}
}

}  // namespace

// Java (:63-68) and Wand's field initializers. image = ItemSpriteSheet.
// WAND_REGROWTH is an unported asset id (image_ keeps Item's 0).
WandOfRegrowth::WandOfRegrowth() {
	image_ = sprites::ItemSpriteSheet::WAND_REGROWTH;
	collisionProperties_ = mechanics::Ballistica::WONT_STOP;
}

// Java (:76-84). Shadows the non-virtual Wand::tryToZap; see the header.
bool WandOfRegrowth::tryToZap(actors::hero::Hero* owner, int32_t target) {
	if (Wand::tryToZap(owner, target)) {
		this->target = target;
		return true;
	}
	return false;
}

// Java (:86-201). Base seam -- the bolt parameter was dropped.
// Java (:86-201), the full body.
void WandOfRegrowth::onZap(const mechanics::Ballistica& bolt) {
	if (!cone.has_value()) {
		spd::throwJavaException(
			"NullPointerException",
			"WandOfRegrowth::onZap: cone is null (Java NPE'd at cone.cells, "
			"WandOfRegrowth.java:89)");
	}
	if (!Dungeon::hero) {
		spd::throwJavaException(
			"NullPointerException",
			"WandOfRegrowth::onZap: Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero.lvl, WandOfRegrowth.java:92)");
	}
	levels::Level& level = levelOrThrow("WandOfRegrowth::onZap");

	// Java: ArrayList<Integer> cells = new ArrayList<>(cone.cells); (:89)
	std::vector<int32_t> cells(cone->cells.begin(), cone->cells.end());

	// Java (:91-94).
	float furrowedChance = 0.0f;
	if (totChrgUsed >= chargeLimit(Dungeon::hero->lvl)) {
		furrowedChance = static_cast<float>(chargesOverLimit + 1) / 5.0f;
	}

	const int32_t chrgUsed = chargesPerCast();
	// Java (:96-97): Math.round((3.67f+buffedLvl()/3f)*chrgUsed)
	int32_t grassToPlace = Math::round(
		(3.67f + static_cast<float>(buffedLvl()) / 3.0f) *
		static_cast<float>(chrgUsed));

	// Java (:99-124): ignore cells which can't have anything grow in them.
	for (size_t i = 0; i < cells.size();) {
		const int32_t cell = cells[i];
		const int32_t terr = level.map[static_cast<size_t>(cell)];
		bool remove = false;
		if (!(terr == levels::Terrain::EMPTY ||
		      terr == levels::Terrain::EMBERS ||
		      terr == levels::Terrain::EMPTY_DECO ||
		      terr == levels::Terrain::GRASS ||
		      terr == levels::Terrain::HIGH_GRASS ||
		      terr == levels::Terrain::FURROWED_GRASS)) {
			remove = true;
		} else if (actors::Char::hasProp(actors::Actor::findChar(cell),
		                                actors::Char::Property::IMMOVABLE)) {
			remove = true;
		} else if (level.plants.get(cell) != nullptr) {
			remove = true;
		} else {
			if (terr != levels::Terrain::HIGH_GRASS &&
			    terr != levels::Terrain::FURROWED_GRASS) {
				levels::Level::set(cell, levels::Terrain::GRASS);
				scenes::GameScene::updateMap(cell);
			}
			actors::Char* const ch = actors::Actor::findChar(cell);
			if (ch != nullptr) {
				// Java: if (ch instanceof DwarfKing) Statistics.
				// qualifiedForBossChallengeBadge = false; (:117-119).
				// DwarfKing is not ported, so no instance can exist; the
				// exact-name check stays right once it lands. Statistics IS
				// ported, so a matching char would set the flag for real.
				if (std::strcmp(ch->javaClassName(), kDwarfKingName) == 0) {
					Statistics::qualifiedForBossChallengeBadge = false;
				}
				wandProc(*ch, chargesPerCast());
				applyRoots(*ch, chrgUsed);
			}
		}
		if (remove) {
			cells.erase(cells.begin() +
			            static_cast<std::ptrdiff_t>(i));
		} else {
			++i;
		}
	}

	// Java: Random.shuffle(cells); (:126)
	wu::Random::shuffle(cells);

	// Java (:128-146): at 3 charges, place a Lotus at the target or along the
	// bolt path.
	if (chargesPerCast() >= 3) {
		const spd::Ref<Lotus> lotus = spd::makeRef<Lotus>();
		lotus->setLevel(buffedLvl());
		if (contains(cells, target) &&
		    actors::Actor::findChar(target) == nullptr) {
			removeValue(cells, target);
			lotus->pos = target;
			addLotus(lotus);
		} else {
			for (int i = static_cast<int>(bolt.path.size()) - 1; i >= 0;
			     i--) {
				const int32_t c = bolt.path.get(i);
				if (contains(cells, c) &&
				    actors::Actor::findChar(c) == nullptr) {
					removeValue(cells, c);
					lotus->pos = c;
					addLotus(lotus);
					break;
				}
			}
		}
	}

	// Java (:148-162): places grass along the center of the cone.
	for (const int32_t cell : bolt.path) {
		if (grassToPlace > 0 && contains(cells, cell)) {
			if (wu::Random::Float() > furrowedChance) {
				levels::Level::set(cell, levels::Terrain::HIGH_GRASS);
			} else {
				levels::Level::set(cell, levels::Terrain::FURROWED_GRASS);
			}
			scenes::GameScene::updateMap(cell);
			grassToPlace--;
			// Java: moves the cell to the back.
			removeValue(cells, cell);
			cells.push_back(cell);
		}
	}

	// Java (:164-168): seed pod or dewcatcher.
	if (!cells.empty() && wu::Random::Float() > furrowedChance &&
	    wu::Random::Int(6) < chrgUsed) {
		const int32_t cell = cells.front();
		cells.erase(cells.begin());
		const spd::Ref<plants::Plant::Seed> seed =
			wu::Random::Int(2) == 0
				? spd::Ref<plants::Plant::Seed>(
					  spd::makeRef<Seedpod::Seed>())
				: spd::Ref<plants::Plant::Seed>(
					  spd::makeRef<Dewcatcher::Seed>());
		plantSeed(cell, *seed);
	}

	// Java (:170-174): a random plant.
	if (!cells.empty() && wu::Random::Float() > furrowedChance &&
	    wu::Random::Int(3) < chrgUsed) {
		const int32_t cell = cells.front();
		cells.erase(cells.begin());
		const spd::Ref<items::Item> item =
			Generator::randomUsingDefaults(Generator::Category::SEED);
		// Java's unchecked (Plant.Seed) cast: a non-seed is a
		// ClassCastException.
		if (!item || !item->isInstanceOf(kPlantSeedName)) {
			spd::throwJavaException(
				"ClassCastException",
				"WandOfRegrowth::onZap: Generator returned %s, not a "
				"Plant.Seed",
				item ? item->javaClassName() : "null");
		}
		plantSeed(cell, *static_cast<plants::Plant::Seed*>(item.get()));
	}

	// Java (:176-188): fill the rest of the cone.
	for (const int32_t cell : cells) {
		if (grassToPlace <= 0 || bolt.path.contains(cell)) {
			break;
		}
		if (level.map[static_cast<size_t>(cell)] ==
		    levels::Terrain::HIGH_GRASS) {
			continue;
		}
		if (wu::Random::Float() > furrowedChance) {
			levels::Level::set(cell, levels::Terrain::HIGH_GRASS);
		} else {
			levels::Level::set(cell, levels::Terrain::FURROWED_GRASS);
		}
		scenes::GameScene::updateMap(cell);
		grassToPlace--;
	}

	// Java (:190-199): the charge bookkeeping.
	if (totChrgUsed < chargeLimit(Dungeon::hero->lvl)) {
		chargesOverLimit = 0;
		totChrgUsed += chrgUsed;
		if (totChrgUsed > chargeLimit(Dungeon::hero->lvl)) {
			chargesOverLimit =
				totChrgUsed - chargeLimit(Dungeon::hero->lvl);
			totChrgUsed = chargeLimit(Dungeon::hero->lvl);
		}
	} else {
		chargesOverLimit += chrgUsed;
	}
}

// Java (:203-205).
int WandOfRegrowth::chargeLimit(int32_t heroLvl) {
	return chargeLimit(heroLvl, level());
}

// Java (:207-216). The division wndLvl/(50-5*wndLvl) is INTEGER division in
// Java (both operands are int), so it is integer here too.
int WandOfRegrowth::chargeLimit(int32_t heroLvl, int32_t wndLvl) {
	if (wndLvl >= 10) {
		return INT32_MAX;
	}
	const int32_t ratio = wndLvl / (50 - 5 * wndLvl);
	// Java: heroLvl * (2+wndLvl) is an INT product, widened only for the
	// float multiplication.
	const int32_t base = heroLvl * (2 + wndLvl);
	return Math::round(20.0f + static_cast<float>(base) *
	                              (1.0f + static_cast<float>(ratio)));
}

// Java (:218-242). The grass detection is real; the healing tail uses
// buffedLvl() in place of Java's staff.buffedLvl() (the onHit seam drops the
// MagesStaff parameter, the WandOfPrismaticLight convention).
void WandOfRegrowth::onHit(actors::Char* attacker, actors::Char* defender,
                           int32_t damage) {
	if (attacker == nullptr || defender == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"WandOfRegrowth::onHit: attacker/defender is null (Java NPE'd at "
			"their pos, WandOfRegrowth.java:222)");
	}
	levels::Level& level = levelOrThrow("WandOfRegrowth::onHit");

	bool grass = false;
	int32_t terr = level.map[static_cast<size_t>(attacker->pos)];
	if (terr == levels::Terrain::GRASS ||
	    terr == levels::Terrain::HIGH_GRASS ||
	    terr == levels::Terrain::FURROWED_GRASS) {
		grass = true;
	}
	terr = level.map[static_cast<size_t>(defender->pos)];
	if (terr == levels::Terrain::GRASS ||
	    terr == levels::Terrain::HIGH_GRASS ||
	    terr == levels::Terrain::FURROWED_GRASS) {
		grass = true;
	}

	if (grass) {
		const int level_ = Math::max(0, buffedLvl());

		// lvl 0 - 16%, lvl 1 - 21%, lvl 2 - 25%.
		int healing = Math::round(
			static_cast<float>(damage) * static_cast<float>(level_ + 2) /
			static_cast<float>(level_ + 6) / 2.0f);
		healing = Math::round(static_cast<float>(healing) *
		                      procChanceMultiplier(*attacker));

		const spd::Ref<actors::Char> target = attacker->weak_from_this().lock();
		if (!target) {
			spd::throwJavaException(
				"IllegalStateException",
				"WandOfRegrowth::onHit: %s has no shared owner, so "
				"Buff::affect cannot take it (Java's GC reference always "
				"existed)",
				attacker->javaClassName());
		}
		actors::buffs::Buff::affect<plants::Sungrass::Health>(target,
		                                                     kSungrassHealth)
			->boost(healing);
	}
}

// Java (:244-275).
void WandOfRegrowth::fx(
	const mechanics::Ballistica& bolt,
	const spd::Ref<com::watabou::utils::Callback>& callback) {
	buildCone(bolt);
	// Java also recycles FOLIAGE_CONE MagicMissiles along every cone ray and
	// runs the final bolt to the longest ray's half distance: VFX.
	watabou::noosa::Sample::instance().play(Assets::Sounds::ZAP);
	if (callback != nullptr) {
		callback->call();
	}
}

// Java (:249-252), the cone construction from fx().
void WandOfRegrowth::buildCone(const mechanics::Ballistica& bolt) {
	const int32_t charges = chargesPerCast();
	cone.emplace(bolt, static_cast<float>(2 + 2 * charges),
	             static_cast<float>(20 + 10 * charges),
	             mechanics::Ballistica::STOP_SOLID |
	                 mechanics::Ballistica::STOP_TARGET);
}

// Java (:277-285).
int WandOfRegrowth::chargesPerCast() {
	// WildMagic has no port; its tracker is checked by dotted name, exactly
	// like Wand.cpp's buffedLvl().
	if (cursed ||
	    (charger != nullptr && charger->target != nullptr &&
	     charger->target->buff(kWildMagicTrackerName) != nullptr)) {
		return 1;
	}
	// consumes 30% of current charges, rounded up, min 1, max 3.
	const int fromCharges = static_cast<int>(
		std::ceil(static_cast<float>(curCharges) * 0.3f));
	return static_cast<int>(
		wu::GameMath::gate(1.0f, static_cast<float>(fromCharges), 3.0f));
}

// Java (:287-295).
spd::String WandOfRegrowth::statsDesc() {
	spd::String desc = messages::Messages::get(messageClass(), "stats_desc",
	                                          chargesPerCast());
	if (isIdentified()) {
		if (!Dungeon::hero) {
			spd::throwJavaException(
				"NullPointerException",
				"WandOfRegrowth::statsDesc: Dungeon.hero is null (Java NPE'd "
				"at Dungeon.hero.lvl, WandOfRegrowth.java:291)");
		}
		const int32_t chargeLeft =
			chargeLimit(Dungeon::hero->lvl) - totChrgUsed;
		if (chargeLeft < 10000) {
			desc = desc + spd::String(" ") +
			       messages::Messages::get(messageClass(), "degradation",
			                               Math::max(chargeLeft, 0));
		}
	}
	return desc;
}

// Java (:297-300).
spd::String WandOfRegrowth::upgradeStat1(int32_t level) {
	return messages::Messages::decimalFormat(
		"#.##", static_cast<double>(3.0f +
		                             static_cast<float>(2 + level) / 3.0f));
}

// Java (:302-309).
spd::String WandOfRegrowth::upgradeStat2(int32_t level) {
	if (level >= 10) {
		// Java: "\u221E" (the infinity sign, UTF-8 here).
		return spd::String("\xE2\x88\x9E");
	}
	if (!Dungeon::hero) {
		spd::throwJavaException(
			"NullPointerException",
			"WandOfRegrowth::upgradeStat2: Dungeon.hero is null (Java NPE'd "
			"at Dungeon.hero.lvl, WandOfRegrowth.java:307)");
	}
	return spd::String(
		std::to_string(chargeLimit(Dungeon::hero->lvl, level)));
}

// Java (:311-321).
void WandOfRegrowth::staffFx(
	weapon::melee::MagesStaff::StaffParticle& particle) {
	particle.color(watabou::utils::ColorMath::random(0x004400, 0x88CC44));
	particle.am = 1.0f;
	particle.setLifespan(1.0f);
	particle.setSize(1.0f, 1.5f);
	particle.shuffleXY(0.5f);
	const float dst = watabou::utils::Random::Float(11.0f);
	particle.x -= dst;
	particle.y += dst;
}

// Java (:116-122), the Roots half factored out (see the header).
void WandOfRegrowth::applyRoots(actors::Char& ch, int32_t chrgUsed) {
	// Linker anchor, not a call: see kLinkRoots.
	(void)kLinkRoots;
	const spd::Ref<actors::Char> target = ch.weak_from_this().lock();
	if (!target) {
		spd::throwJavaException(
			"IllegalStateException",
			"WandOfRegrowth::applyRoots: %s has no shared owner, so "
			"Buff::prolong cannot take it (Java's GC reference always "
			"existed)",
			ch.javaClassName());
	}
	actors::buffs::Buff::prolong<actors::buffs::Roots>(
		target, kRootsName, 4.0f * static_cast<float>(chrgUsed));
}

// Java (:167/:173) -> Level.plant(Seed, int) (Level.java:1057-1093).
// Thin wrapper: the ported Level::plant owns the body (wither, grass rewrite,
// NO_HERBALISM, Seed::couch, the GameScene hooks and the Lotus trigger).
void WandOfRegrowth::plantSeed(int32_t cell, plants::Plant::Seed& seed) {
	levelOrThrow("WandOfRegrowth::plantSeed").plant(seed, cell);
}

// Java: GameScene.add(lotus) (:134/:141). GameScene::add(Mob) is not in the M1
// scene port, so its body is reproduced here (GameScene.java:1176-1185, the
// FlockTrap/Ghoul convention).
void WandOfRegrowth::addLotus(const spd::Ref<Lotus>& lotus) {
	levels::Level& level = levelOrThrow("WandOfRegrowth::addLotus");
	level.mobs.add(lotus);
	const float delay =
		static_cast<float>(std::ceil(
			static_cast<double>(actors::Actor::now()))) -
		actors::Actor::now();
	if (scenes::GameScene::scene != nullptr) {
		// scene.addMobSprite(lotus) -- rendering only.
		actors::Actor::addDelayed(lotus, delay);
		lotus->spendToWhole();
	}
}

// Java (:323-338).
void WandOfRegrowth::storeInBundle(spd::Bundle& bundle) const {
	Wand::storeInBundle(bundle);
	bundle.putInt(kTotal, totChrgUsed);
	bundle.putInt(kOver, chargesOverLimit);
}

void WandOfRegrowth::restoreFromBundle(spd::Bundle& bundle) {
	Wand::restoreFromBundle(bundle);
	totChrgUsed = bundle.getInt(kTotal);
	chargesOverLimit = bundle.getInt(kOver);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* WandOfRegrowth::javaClassName() const {
	return kName;
}

const messages::MessageClass* WandOfRegrowth::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Wand::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* WandOfRegrowth::messageClass() const {
	return staticMessageClass();
}

bool WandOfRegrowth::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Wand::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// Dewcatcher (:340-378)
// ---------------------------------------------------------------------------

// Java's initializer (:342-344): image = 13.
WandOfRegrowth::Dewcatcher::Dewcatcher() {
	image = 13;
}

// Java (:346-370). The candidate scan is real; the drops need Dewdrop.
void WandOfRegrowth::Dewcatcher::activate(actors::Char* ch) {
	(void)ch;  // Java never reads the parameter.
	levels::Level& level = levelOrThrow("Dewcatcher::activate");

	const int32_t nDrops = wu::Random::NormalIntRange(3, 6);

	std::vector<int32_t> candidates;
	for (const int32_t i : wu::PathFinder::NEIGHBOURS8) {
		const int32_t cell = pos + i;
		if (cell < 0 || cell >= level.length()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"Dewcatcher::activate: passable[%d], length %d", cell,
				level.length());
		}
		if (level.passable[static_cast<size_t>(cell)] != 0 &&
		    cell != level.entrance() && cell != level.exit()) {
			candidates.push_back(cell);
		}
	}

	for (int32_t i = 0; i < nDrops && !candidates.empty(); i++) {
		const int32_t c = *wu::Random::element(candidates);
		const bool empty = level.heaps.get(c) == nullptr;
		const spd::Ref<items::Heap> heap =
			level.drop(spd::makeRef<items::Dewdrop>(), c);
		// Java: .sprite.drop(...) -- the heap sprite is null headless.
		if (heap->sprite != nullptr) {
			heap->sprite->drop(empty ? pos : c);
		}
		// Java: candidates.remove(c) -- ArrayList.remove(Integer) is by value.
		candidates.erase(
			std::find(candidates.begin(), candidates.end(), c));
	}
}

const char* WandOfRegrowth::Dewcatcher::javaClassName() const {
	return kDewcatcherName;
}

const messages::MessageClass*
WandOfRegrowth::Dewcatcher::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kPlantClass{
		"com.shatteredpixel.shatteredpixeldungeon.plants.Plant",
		&kObjectClass};
	static const messages::MessageClass kDewcatcherClass{
		kDewcatcherName, &kPlantClass};
	return &kDewcatcherClass;
}

const messages::MessageClass*
WandOfRegrowth::Dewcatcher::messageClass() const {
	return staticMessageClass();
}

bool WandOfRegrowth::Dewcatcher::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kDewcatcherName) == 0 ||
	       plants::Plant::isInstanceOf(javaClassName);
}

// Java's Seed initializer (:373-377): plantClass = Dewcatcher.class.
WandOfRegrowth::Dewcatcher::Seed::Seed() {
	plantClassName = kDewcatcherName;
	plantMessageClass = WandOfRegrowth::Dewcatcher::staticMessageClass();
}

const char* WandOfRegrowth::Dewcatcher::Seed::javaClassName() const {
	return kDewcatcherSeedName;
}

const messages::MessageClass*
WandOfRegrowth::Dewcatcher::Seed::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item",
		&kObjectClass};
	static const messages::MessageClass kSeedClass{
		"com.shatteredpixel.shatteredpixeldungeon.plants.Plant$Seed",
		&kItemClass};
	static const messages::MessageClass kDewcatcherSeedClass{
		kDewcatcherSeedName, &kSeedClass};
	return &kDewcatcherSeedClass;
}

const messages::MessageClass*
WandOfRegrowth::Dewcatcher::Seed::messageClass() const {
	return staticMessageClass();
}

bool WandOfRegrowth::Dewcatcher::Seed::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kDewcatcherSeedName) == 0 ||
	       plants::Plant::Seed::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// Seedpod (:380-415)
// ---------------------------------------------------------------------------

// Java's initializer (:382-384): image = 14.
WandOfRegrowth::Seedpod::Seedpod() {
	image = 14;
}

// Java (:386-406). The drops need Generator's seeds and Level::drop.
void WandOfRegrowth::Seedpod::activate(actors::Char* ch) {
	(void)ch;  // Java never reads the parameter.
	levels::Level& level = levelOrThrow("Seedpod::activate");

	const int32_t nSeeds = wu::Random::NormalIntRange(2, 4);

	std::vector<int32_t> candidates;
	for (const int32_t i : wu::PathFinder::NEIGHBOURS8) {
		const int32_t cell = pos + i;
		if (cell < 0 || cell >= level.length()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"Seedpod::activate: passable[%d], length %d", cell,
				level.length());
		}
		if (level.passable[static_cast<size_t>(cell)] != 0 &&
		    cell != level.entrance() && cell != level.exit()) {
			candidates.push_back(cell);
		}
	}

	for (int32_t i = 0; i < nSeeds && !candidates.empty(); i++) {
		const int32_t c = *wu::Random::element(candidates);
		// Java: Dungeon.level.drop(
		//         Generator.randomUsingDefaults(Generator.Category.SEED), c)
		//       .sprite.drop(pos); -- Level::drop is a loud stub.
		level.drop(Generator::randomUsingDefaults(
					   Generator::Category::SEED),
		           c);
		removeValue(candidates, c);
	}
}

const char* WandOfRegrowth::Seedpod::javaClassName() const {
	return kSeedpodName;
}

const messages::MessageClass*
WandOfRegrowth::Seedpod::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kPlantClass{
		"com.shatteredpixel.shatteredpixeldungeon.plants.Plant",
		&kObjectClass};
	static const messages::MessageClass kSeedpodClass{kSeedpodName,
	                                                   &kPlantClass};
	return &kSeedpodClass;
}

const messages::MessageClass*
WandOfRegrowth::Seedpod::messageClass() const {
	return staticMessageClass();
}

bool WandOfRegrowth::Seedpod::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kSeedpodName) == 0 ||
	       plants::Plant::isInstanceOf(javaClassName);
}

// Java's Seed initializer (:409-413): plantClass = Seedpod.class.
WandOfRegrowth::Seedpod::Seed::Seed() {
	plantClassName = kSeedpodName;
	plantMessageClass = WandOfRegrowth::Seedpod::staticMessageClass();
}

const char* WandOfRegrowth::Seedpod::Seed::javaClassName() const {
	return kSeedpodSeedName;
}

const messages::MessageClass*
WandOfRegrowth::Seedpod::Seed::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item",
		&kObjectClass};
	static const messages::MessageClass kSeedClass{
		"com.shatteredpixel.shatteredpixeldungeon.plants.Plant$Seed",
		&kItemClass};
	static const messages::MessageClass kSeedpodSeedClass{kSeedpodSeedName,
	                                                       &kSeedClass};
	return &kSeedpodSeedClass;
}

const messages::MessageClass*
WandOfRegrowth::Seedpod::Seed::messageClass() const {
	return staticMessageClass();
}

bool WandOfRegrowth::Seedpod::Seed::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kSeedpodSeedName) == 0 ||
	       plants::Plant::Seed::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// Lotus (:417-510)
// ---------------------------------------------------------------------------

// Java's instance initializer (:419-427) and the Doom immunity block
// (:483-485).
WandOfRegrowth::Lotus::Lotus() {
	// Linker anchor, not a call: see kLinkDoom.
	(void)kLinkDoom;
	alignment = Alignment::NEUTRAL;
	properties_.add(Char::Property::IMMOVABLE);
	properties_.add(Char::Property::STATIC);
	// Java: spriteClass = LotusSprite.class; -- the sprite package is
	// unported; Mob keeps the dotted Java name.
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.LotusSprite";
	viewDistance = 1;
	immunities.add(spd::String(kDoomName));
}

// Java (:431-434). Private in Java; public here (see the header).
void WandOfRegrowth::Lotus::setLevel(int32_t lvl) {
	wandLvl = lvl;
	HP = HT = 25 + 3 * lvl;
}

// Java (:436-438).
bool WandOfRegrowth::Lotus::inRange(int32_t pos) {
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"Lotus::inRange: Dungeon.level is null (Java NPE'd at "
			"trueDistance, WandOfRegrowth.java:437)");
	}
	return Dungeon::level->trueDistance(this->pos, pos) <=
	       static_cast<float>(wandLvl);
}

// Java (:440-442).
float WandOfRegrowth::Lotus::seedPreservation() {
	return Math::min(1.0f,
	                 0.40f + 0.04f * static_cast<float>(wandLvl));
}

// Java (:444-447).
bool WandOfRegrowth::Lotus::canInteract(actors::Char* c) {
	(void)c;
	return false;
}

// Java (:449-459).
bool WandOfRegrowth::Lotus::act() {
	NPC::act();
	if (--HP <= 0) {
		destroy();
		// Java: sprite.die(); -- the sprite is null only in the headless
		// world; CharSprite::die() is ported.
		if (static_cast<Char&>(*this).sprite != nullptr) {
			static_cast<Char&>(*this).sprite->die();
		}
	}
	return true;
}

// Java (:461-464): the empty body -- the Lotus cannot be damaged.
void WandOfRegrowth::Lotus::damage(int32_t dmg,
                                  const Char::DamageSource& src) {
	(void)dmg;
	(void)src;
}

// Java (:466-469).
bool WandOfRegrowth::Lotus::add(const spd::Ref<actors::buffs::Buff>& buff) {
	(void)buff;
	return false;
}

// Java (:471-476).
void WandOfRegrowth::Lotus::destroy() {
	Mob::destroy();
	Dungeon::observe();
	// Java: GameScene.updateFog(pos, viewDistance+1); -- rendering only; the
	// M1 scene has no fog layer.
}

// Java (:478-481).
bool WandOfRegrowth::Lotus::isInvulnerable(const char* effect) {
	(void)effect;
	return true;
}

// Java's Char.throwItems() drops an IMMOVABLE char's belongings. A Lotus
// never owns an item, so the loop is empty; the base port's stub refuses for
// every immovable char, and this override restores Java's no-op.
void WandOfRegrowth::Lotus::throwItems() {}

// Java (:487-495).
spd::String WandOfRegrowth::Lotus::description() {
	spd::String desc = messages::Messages::get(staticMessageClass(), "desc");

	// Java: Actor.chars().contains(this) (:490).
	bool inActorChars = false;
	for (const spd::Ref<actors::Actor>& a : actors::Actor::chars()) {
		if (a.get() == this) {
			inActorChars = true;
			break;
		}
	}

	if (inActorChars) {
		const int32_t preservation = Math::round(seedPreservation() * 100.0f);
		desc = desc + spd::String("\n\n") +
		       messages::Messages::get(staticMessageClass(), "wand_info",
		                               wandLvl, preservation, preservation);
	}
	return desc;
}

// Java (:497-509).
void WandOfRegrowth::Lotus::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	bundle.putInt(kWandLvl, wandLvl);
}

void WandOfRegrowth::Lotus::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	wandLvl = bundle.getInt(kWandLvl);
}

const char* WandOfRegrowth::Lotus::javaClassName() const {
	return kLotusName;
}

const messages::MessageClass*
WandOfRegrowth::Lotus::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kActorClass{kActorName,
	                                                &kObjectClass};
	static const messages::MessageClass kCharClass{kCharName, &kActorClass};
	static const messages::MessageClass kMobClass{kMobName, &kCharClass};
	static const messages::MessageClass kNPCClass{kNPCName, &kMobClass};
	static const messages::MessageClass kLotusClass{kLotusName, &kNPCClass};
	return &kLotusClass;
}

const messages::MessageClass*
WandOfRegrowth::Lotus::messageClass() const {
	return staticMessageClass();
}

// The registry drops its unportedClass() stubs for these names when these
// registrations exist (tools/gen_class_registry.py). Every nested class has a
// no-arg constructor, so Java's Bundle can restore them and so can the port.
namespace {

const bool kRegisteredWandOfRegrowth = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfRegrowth",
	WandOfRegrowth);

const bool kRegisteredDewcatcher = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfRegrowth$Dewcatcher",
	WandOfRegrowth::Dewcatcher);

const bool kRegisteredDewcatcherSeed = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfRegrowth$Dewcatcher$Seed",
	WandOfRegrowth::Dewcatcher::Seed);

const bool kRegisteredSeedpod = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfRegrowth$Seedpod",
	WandOfRegrowth::Seedpod);

const bool kRegisteredSeedpodSeed = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfRegrowth$Seedpod$Seed",
	WandOfRegrowth::Seedpod::Seed);

const bool kRegisteredLotus = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfRegrowth$Lotus",
	WandOfRegrowth::Lotus);

}  // namespace

}  // namespace wands
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
