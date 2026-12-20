// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.features.HighGrass
// (SPN v4.0.3), implementation. HighGrass.h owns the scope and the guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/HighGrass.h"

#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barkskin.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Dewdrop.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Camouflage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/SandalsOfNature.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/Berry.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/PetrifiedSeed.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/VaultLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace features {

using actors::Char;
using actors::hero::Hero;
using actors::hero::HeroClass;
using actors::hero::Talent;
using spd::game::com::watabou::utils::Random;

namespace {

const char* const kNaturalism =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"SandalsOfNature$Naturalism";
const char* const kMagicImmune =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";
const char* const kNatureBerriesDropped =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"NatureBerriesDropped";
const char* const kCamouflage =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Camouflage";
const char* const kMiningLevel =
	"com.shatteredpixel.shatteredpixeldungeon.levels.MiningLevel";

// Java int arithmetic wraps; C++ signed overflow is UB.
int32_t javaMul(int32_t a, int32_t b) {
	return static_cast<int32_t>(static_cast<uint32_t>(a) *
	                            static_cast<uint32_t>(b));
}

// Loud refusal for a dependency that has no port yet (the Trap.cpp policy).
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// Java indexes level.map[pos] unchecked.
int32_t terrainAt(Level& level, int pos) {
	if (pos < 0 || static_cast<size_t>(pos) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "HighGrass::trample: map[%d], length %d", pos,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(pos)];
}

// The established Ref-of-Char idiom (Firebloom.cpp): Buff::affect takes a
// Ref<Char>, and an object with no shared owner cannot supply one.
spd::Ref<Char> refOf(Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"HighGrass::trample: %s has no shared owner, so Buff::affect "
			"cannot take a Ref<Char>", ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java: private static boolean freezeTrample = false; (:53)
bool HighGrass::freezeTrample = false;

// Java: public static void trample(Level level, int pos) (:55-174)
void HighGrass::trample(Level& level, int pos) {
	if (freezeTrample) return;

	Char* const ch = actors::Actor::findChar(pos);

	if (terrainAt(level, pos) == Terrain::FURROWED_GRASS) {
		Hero* const hero = ch != nullptr ? ch->asHero() : nullptr;
		if (hero != nullptr && hero->heroClass == HeroClass::HUNTRESS) {
			// Do nothing
			freezeTrample = true;
		} else {
			Level::set(pos, Terrain::GRASS);
		}
	} else {
		Hero* const hero = ch != nullptr ? ch->asHero() : nullptr;
		if (hero != nullptr && hero->heroClass == HeroClass::HUNTRESS) {
			if (hero->hasTalent(Talent::BARKSKIN)) {
				actors::buffs::Barkskin::conditionallyAppend(
					*ch,
					javaMul(hero->lvl, hero->pointsInTalent(Talent::BARKSKIN)) /
						3,
					1);
			}
			Level::set(pos, Terrain::FURROWED_GRASS);
			freezeTrample = true;
		} else {
			Level::set(pos, Terrain::GRASS);
		}

		int naturalismLevel = 0;

		if (ch != nullptr) {
			// Java: SandalsOfNature.Naturalism naturalism =
			//           ch.buff( SandalsOfNature.Naturalism.class );
			const spd::Ref<actors::buffs::Buff> buff = ch->buff(kNaturalism);
			if (buff != nullptr) {
				// The exact-name match proves the dynamic type, so the
				// downcast is Java's cast.
				auto* const naturalism =
					static_cast<items::artifacts::SandalsOfNature::Naturalism*>(
						buff.get());
				// Java: if (!naturalism.isCursed()) { naturalismLevel =
				//           naturalism.itemLevel() + 1; naturalism.charge(); }
				//       else naturalismLevel = -1;
				if (naturalism->sandals_ == nullptr) {
					spd::throwJavaException(
						"IllegalStateException",
						"HighGrass::trample: Naturalism has no "
						"SandalsOfNature owner (Java's inner class always "
						"has one)");
				}
				// ArtifactBuff::isCursed() reads artifact_, which only
				// Artifact::activate() sets (a restored buff leaves it null),
				// so evaluate its exact body through sandals_, the same outer
				// artifact passiveBuff() wired.
				if (ch->buff(kMagicImmune) == nullptr &&
				    !naturalism->sandals_->cursed) {
					// ArtifactBuff::itemLevel() is not declared by
					// Artifact.h; its body is exactly the outer artifact's
					// level(), which sandals_ is.
					naturalismLevel = naturalism->sandals_->level() + 1;
					naturalism->charge();
				} else {
					naturalismLevel = -1;
				}
			}

			// berries try to drop on floors 2/3/4/6/7/8, to a max of 4/6
			if (hero != nullptr && hero->hasTalent(Talent::NATURES_BOUNTY)) {
				int berriesAvailable =
					2 + 2 * hero->pointsInTalent(Talent::NATURES_BOUNTY);

				const spd::Ref<actors::hero::talent::NatureBerriesDropped> dropped =
					actors::buffs::Buff::affect<
						actors::hero::talent::NatureBerriesDropped>(
						refOf(*ch), kNatureBerriesDropped);
				berriesAvailable -= dropped->count();

				if (berriesAvailable > 0) {
					int targetFloor =
						2 + 2 * hero->pointsInTalent(Talent::NATURES_BOUNTY);
					targetFloor -= berriesAvailable;
					targetFloor += (targetFloor >= 5) ? 3 : 2;

					// If we're behind: 1/10, if we're on page: 1/30, if we're
					// ahead: 1/90
					bool droppingBerry = false;
					if (Dungeon::depth > targetFloor) {
						droppingBerry = Random::Int(10) == 0;
					} else if (Dungeon::depth == targetFloor) {
						droppingBerry = Random::Int(30) == 0;
					} else if (Dungeon::depth < targetFloor) {
						droppingBerry = Random::Int(90) == 0;
					}

					if (droppingBerry) {
						dropped->countUp(1);
						// Java: level.drop(new Berry(), pos).sprite.drop();
						// Level::drop is a loud stub in this build (Level.h).
						level.drop(spd::makeRef<items::food::Berry>(), pos);
					}
				}
			}
		}

		// grass gives 1/3 the normal amount of loot in fungi level
		if (Dungeon::level != nullptr &&
		    std::strcmp(Dungeon::level->javaClassName(), kMiningLevel) == 0) {
			// Java: ... && Blacksmith.Quest.Type() == Blacksmith.Quest.FUNGI
			//       && Random.Int(3) != 0
			// Blacksmith is not ported (Wave 32A), so the quest type cannot be
			// read; Java's short circuit stops before it on other levels.
			unportedMethod("HighGrass::trample(fungi)",
			               "Blacksmith::Quest::Type");
		}

		if (naturalismLevel >= 0) {
			// Seed, scales from 1/25 to 1/9
			float lootChance = 1 / (25.0f - naturalismLevel * 4.0f);

			// absolute max drop rate is ~1/6.5 with footwear of nature, ~1/18
			// without
			lootChance *=
				items::trinkets::PetrifiedSeed::grassLootMultiplier();

			// vault level spawns significantly fewer seeds from grass
			if (Dungeon::level != nullptr &&
			    std::strcmp(Dungeon::level->javaClassName(),
			                VaultLevel::JAVA_CLASS_NAME) == 0) {
				lootChance /= 3;
			}

			if (Random::Float() < lootChance) {
				if (Random::Float() <
				    items::trinkets::PetrifiedSeed::stoneInsteadOfSeedChance()) {
					// Java: level.drop(Generator.randomUsingDefaults(
					//           Generator.Category.STONE), pos).sprite.drop();
					// -- the sprite drop is VFX.
					level.drop(items::Generator::randomUsingDefaults(
					               items::Generator::Category::STONE),
					           pos);
				} else {
					// Java: level.drop(Generator.random(
					//           Generator.Category.SEED), pos).sprite.drop();
					level.drop(items::Generator::random(
					               items::Generator::Category::SEED),
					           pos);
				}
			}

			// Dew, scales from 1/6 to 1/4
			lootChance = 1 / (6.0f - naturalismLevel / 2.0f);

			// grassy levels spawn half as much dew
			if (Dungeon::level != nullptr &&
			    Dungeon::level->feeling == Level::Feeling::GRASS) {
				lootChance /= 2;
			}

			if (Random::Float() < lootChance) {
				// Java: level.drop(new Dewdrop(), pos).sprite.drop();
				level.drop(spd::makeRef<items::Dewdrop>(), pos);
			}
		}

		if (ch != nullptr) {
			items::armor::glyphs::Camouflage::activate(
				*ch, ch->glyphLevel(kCamouflage));
		}
	}

	freezeTrample = false;

	// Java: if (ShatteredPixelDungeon.scene() instanceof GameScene) { ... }
	// GameScene::scene is the port's single active instance.
	if (scenes::GameScene::scene != nullptr) {
		scenes::GameScene::updateMap(pos);

		// CellEmitter.get(pos).burst(LeafParticle.LEVEL_SPECIFIC, 4) is a pure
		// VFX burst and is skipped (no headless state).
		if (Dungeon::level == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"HighGrass::trample: Dungeon.level is null (Java NPEs at "
				"Dungeon.level.heroFOV, HighGrass.java:172)");
		}
		if (pos < 0 ||
		    static_cast<size_t>(pos) >= Dungeon::level->heroFOV.size()) {
			spd::throwJavaException("ArrayIndexOutOfBoundsException",
			                        "HighGrass::trample: heroFOV[%d]", pos);
		}
		if (Dungeon::level->heroFOV[static_cast<size_t>(pos)]) {
			Dungeon::observe();
		}
	}
}

}  // namespace features
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
