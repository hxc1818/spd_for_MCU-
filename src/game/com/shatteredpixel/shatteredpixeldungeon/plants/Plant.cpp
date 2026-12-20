// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.plants.Plant
// (SPN v4.0.3), implementation. Plant.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"

#include <cstdint>
#include <cstring>
#include <memory>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barkskin.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/LeafParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfRegrowth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Bestiary.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/BlandfruitBush.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Blindweed.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Earthroot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Fadeleaf.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Firebloom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Icecap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Mageroyal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Rotberry.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Sorrowmoss.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Starflower.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Stormvine.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Sungrass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Swiftthistle.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace plants {

using items::unportedMethod;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Plant";
// Nested classes use Java's BINARY name ('$') everywhere: it is what
// Class.getName() returns, what a save file stores as __className, and what
// the Messages properties keys use (plants.plant$seed.*).
const char* const kSeedName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Plant$Seed";
const char* const kPlaceHolderName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Plant$Seed$PlaceHolder";
const char* const kLotusName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfRegrowth$Lotus";
const char* const kRotberrySeedName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Rotberry$Seed";

// Java (:109): the only save key Plant adds.
const char* const POS = "pos";

// Java (:137): private static final float TIME_TO_PLANT = 1f;
constexpr float TIME_TO_PLANT = 1.0f;

// Java int arithmetic wraps; C++ signed overflow is UB.
int32_t javaMul(int32_t a, int32_t b) {
	return static_cast<int32_t>(static_cast<uint32_t>(a) *
	                            static_cast<uint32_t>(b));
}

}  // namespace

// ---------------------------------------------------------------------------
// Link anchors for the hand-ported plant TUs
// ---------------------------------------------------------------------------
// spd_core is a STATIC library: a TU holding only static registration objects
// is dropped by the linker unless something references it. Each anchor below
// constructs one concrete plant or seed, and linkConcretePlants() -- called
// from Plant::trigger(), which the vtable always keeps -- reads every anchor.
// The volatile read is what stops the optimiser from discarding the reference
// at -O2 (the GrippingTrap precedent).
namespace {

spd::Ref<BlandfruitBush> (*volatile const kLinkBlandfruitBush)() = []() {
	return spd::Ref<BlandfruitBush>(new BlandfruitBush());
};
spd::Ref<BlandfruitBush::Seed> (*volatile const kLinkBlandfruitBushSeed)() =
	[]() { return spd::Ref<BlandfruitBush::Seed>(new BlandfruitBush::Seed()); };

spd::Ref<Blindweed> (*volatile const kLinkBlindweed)() = []() {
	return spd::Ref<Blindweed>(new Blindweed());
};
spd::Ref<Blindweed::Seed> (*volatile const kLinkBlindweedSeed)() = []() {
	return spd::Ref<Blindweed::Seed>(new Blindweed::Seed());
};

spd::Ref<Earthroot> (*volatile const kLinkEarthroot)() = []() {
	return spd::Ref<Earthroot>(new Earthroot());
};
spd::Ref<Earthroot::Seed> (*volatile const kLinkEarthrootSeed)() = []() {
	return spd::Ref<Earthroot::Seed>(new Earthroot::Seed());
};

spd::Ref<Fadeleaf> (*volatile const kLinkFadeleaf)() = []() {
	return spd::Ref<Fadeleaf>(new Fadeleaf());
};
spd::Ref<Fadeleaf::Seed> (*volatile const kLinkFadeleafSeed)() = []() {
	return spd::Ref<Fadeleaf::Seed>(new Fadeleaf::Seed());
};

spd::Ref<Firebloom> (*volatile const kLinkFirebloom)() = []() {
	return spd::Ref<Firebloom>(new Firebloom());
};
spd::Ref<Firebloom::Seed> (*volatile const kLinkFirebloomSeed)() = []() {
	return spd::Ref<Firebloom::Seed>(new Firebloom::Seed());
};

spd::Ref<Icecap> (*volatile const kLinkIcecap)() = []() {
	return spd::Ref<Icecap>(new Icecap());
};
spd::Ref<Icecap::Seed> (*volatile const kLinkIcecapSeed)() = []() {
	return spd::Ref<Icecap::Seed>(new Icecap::Seed());
};

spd::Ref<Mageroyal> (*volatile const kLinkMageroyal)() = []() {
	return spd::Ref<Mageroyal>(new Mageroyal());
};
spd::Ref<Mageroyal::Seed> (*volatile const kLinkMageroyalSeed)() = []() {
	return spd::Ref<Mageroyal::Seed>(new Mageroyal::Seed());
};

spd::Ref<Rotberry> (*volatile const kLinkRotberry)() = []() {
	return spd::Ref<Rotberry>(new Rotberry());
};
spd::Ref<Rotberry::Seed> (*volatile const kLinkRotberrySeed)() = []() {
	return spd::Ref<Rotberry::Seed>(new Rotberry::Seed());
};

spd::Ref<Sorrowmoss> (*volatile const kLinkSorrowmoss)() = []() {
	return spd::Ref<Sorrowmoss>(new Sorrowmoss());
};
spd::Ref<Sorrowmoss::Seed> (*volatile const kLinkSorrowmossSeed)() = []() {
	return spd::Ref<Sorrowmoss::Seed>(new Sorrowmoss::Seed());
};

spd::Ref<Starflower> (*volatile const kLinkStarflower)() = []() {
	return spd::Ref<Starflower>(new Starflower());
};
spd::Ref<Starflower::Seed> (*volatile const kLinkStarflowerSeed)() = []() {
	return spd::Ref<Starflower::Seed>(new Starflower::Seed());
};

spd::Ref<Stormvine> (*volatile const kLinkStormvine)() = []() {
	return spd::Ref<Stormvine>(new Stormvine());
};
spd::Ref<Stormvine::Seed> (*volatile const kLinkStormvineSeed)() = []() {
	return spd::Ref<Stormvine::Seed>(new Stormvine::Seed());
};

spd::Ref<Swiftthistle> (*volatile const kLinkSwiftthistle)() = []() {
	return spd::Ref<Swiftthistle>(new Swiftthistle());
};
spd::Ref<Swiftthistle::Seed> (*volatile const kLinkSwiftthistleSeed)() = []() {
	return spd::Ref<Swiftthistle::Seed>(new Swiftthistle::Seed());
};

// The nested types each plant TU also registers: the anchor keeps the TU (and
// with it those static registrations) in the link even when only the plant or
// seed constructor is referenced.
spd::Ref<Plant::Seed::PlaceHolder> (*volatile const kLinkPlantSeedPlaceHolder)() =
	[]() { return spd::Ref<Plant::Seed::PlaceHolder>(new Plant::Seed::PlaceHolder()); };
spd::Ref<Earthroot::Armor> (*volatile const kLinkEarthrootArmor)() = []() {
	return spd::Ref<Earthroot::Armor>(new Earthroot::Armor());
};
spd::Ref<Sungrass::Health> (*volatile const kLinkSungrassHealth)() = []() {
	return spd::Ref<Sungrass::Health>(new Sungrass::Health());
};
spd::Ref<Swiftthistle::TimeBubble> (*volatile const kLinkSwiftthistleTimeBubble)() =
	[]() { return spd::Ref<Swiftthistle::TimeBubble>(new Swiftthistle::TimeBubble()); };

void linkConcretePlants() {
	(void)kLinkBlandfruitBush;
	(void)kLinkBlandfruitBushSeed;
	(void)kLinkBlindweed;
	(void)kLinkBlindweedSeed;
	(void)kLinkEarthroot;
	(void)kLinkEarthrootSeed;
	(void)kLinkFadeleaf;
	(void)kLinkFadeleafSeed;
	(void)kLinkFirebloom;
	(void)kLinkFirebloomSeed;
	(void)kLinkIcecap;
	(void)kLinkIcecapSeed;
	(void)kLinkMageroyal;
	(void)kLinkMageroyalSeed;
	(void)kLinkRotberry;
	(void)kLinkRotberrySeed;
	(void)kLinkSorrowmoss;
	(void)kLinkSorrowmossSeed;
	(void)kLinkStarflower;
	(void)kLinkStarflowerSeed;
	(void)kLinkStormvine;
	(void)kLinkStormvineSeed;
	(void)kLinkSwiftthistle;
	(void)kLinkSwiftthistleSeed;
	(void)kLinkPlantSeedPlaceHolder;
	(void)kLinkEarthrootArmor;
	(void)kLinkSungrassHealth;
	(void)kLinkSwiftthistleTimeBubble;
}

}  // namespace

// ---------------------------------------------------------------------------
// Plant
// ---------------------------------------------------------------------------

// Java (:82): public abstract void activate(Char ch). The concrete plants are
// generated (generated_plants.generated.*) and inherit this loud stub; a plant
// whose effect is not ported aborts with its Java name instead of doing
// nothing.
void Plant::activate(actors::Char* ch) {
	(void)ch;
	unportedMethod("Plant::activate", "the plant effect");
}

// Java (:60-80).
void Plant::trigger() {
	// Keep every hand-ported plant TU in the link (see the anchor block).
	linkConcretePlants();

	actors::Char* const ch = actors::Actor::findChar(pos);

	// Java: if (ch instanceof Hero){ ((Hero) ch).interrupt();
	//             if (((Hero) ch).hasTalent(Talent.BARKSKIN)) { ... } }
	if (actors::hero::Hero* const hero =
	        ch == nullptr ? nullptr : ch->asHero()) {
		hero->interrupt();
		if (hero->hasTalent(actors::hero::Talent::BARKSKIN)) {
			// Java: Barkskin.conditionallyAppend(ch,
			//   (((Hero) ch).lvl * ((Hero) ch).pointsInTalent(BARKSKIN))/3, 1);
			actors::buffs::Barkskin::conditionallyAppend(
				*ch,
				javaMul(hero->lvl,
				        hero->pointsInTalent(actors::hero::Talent::BARKSKIN)) /
					3,
				1);
		}
	}

	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Plant::trigger: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.heroFOV, Plant.java:71)");
	}
	// Java: if (Dungeon.level.heroFOV[pos] && Dungeon.hero.hasTalent(NATURES_AID))
	if (Dungeon::level->heroFOV[static_cast<size_t>(pos)]) {
		if (Dungeon::hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Plant::trigger: Dungeon.hero is null (Java NPE'd at "
				"Dungeon.hero.hasTalent, Plant.java:71)");
		}
		if (Dungeon::hero->hasTalent(actors::hero::Talent::NATURES_AID)) {
			// Java: Barkskin.conditionallyAppend(Dungeon.hero, 2,
			//           1 + 2*(Dungeon.hero.pointsInTalent(NATURES_AID)));
			actors::buffs::Barkskin::conditionallyAppend(
				*Dungeon::hero, 2,
				1 + 2 * Dungeon::hero->pointsInTalent(
				        actors::hero::Talent::NATURES_AID));
		}
	}

	wither();
	activate(ch);

	// Java: Bestiary.setSeen(getClass()); Bestiary.countEncounter(getClass());
	// getClass() is the runtime class; with -fno-rtti the virtual Java name is
	// looked up in the class registry (the GameScene examine path does the
	// same and skips an unregistered name).
	const spd::Class* const cls = spd::findClass(javaClassName());
	if (cls != nullptr) {
		journal::Bestiary::setSeen(cls);
		journal::Bestiary::countEncounter(cls);
	}
}

// Java (:84-107).
void Plant::wither() {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Plant::wither: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.uproot, Plant.java:85)");
	}
	Dungeon::level->uproot(pos);

	// Java: if (Dungeon.level.heroFOV[pos])
	//           CellEmitter.get(pos).burst(LeafParticle.GENERAL, 6);
	if (Dungeon::level->heroFOV[static_cast<size_t>(pos)]) {
		watabou::noosa::particles::Emitter* const emitter =
			effects::CellEmitter::get(pos);
		if (emitter != nullptr) {
			emitter->burst(effects::particles::LeafParticle::GENERAL, 6);
		}
	}

	float seedChance = 0.0f;
	for (const spd::Ref<actors::Actor>& actor : actors::Actor::chars()) {
		actors::Char* const c = actor->asChar();
		if (c != nullptr &&
		    std::strcmp(c->javaClassName(), kLotusName) == 0) {
			items::wands::WandOfRegrowth::Lotus* const lotus =
				static_cast<items::wands::WandOfRegrowth::Lotus*>(c);
			if (lotus->inRange(pos)) {
				seedChance = spd::Math::max(seedChance,
				                            lotus->seedPreservation());
			}
		}
	}

	if (watabou::utils::Random::Float() < seedChance) {
		// Java: if (seedClass != null && seedClass != Rotberry.Seed.class)
		if (seedClassName != nullptr &&
		    std::strcmp(seedClassName, kRotberrySeedName) != 0) {
			// Java: Dungeon.level.drop(
			//     Reflection.newInstance(seedClass), pos).sprite.drop();
			spd::Bundlable* const raw = spd::newInstance(seedClassName);
			if (raw == nullptr) {
				// A save would hold this seed class, so a missing entry is a
				// port wiring bug (Bundle::getBundlable aborts the same way).
				spd::throwJavaException(
					"NullPointerException",
					"Plant::wither: no C++ class is registered for \"%s\" "
					"(Java's Reflection.newInstance returned null and "
					"drop(null).sprite NPE'd, Plant.java:103)",
					seedClassName);
			}
			const spd::Ref<items::Item> seed(static_cast<items::Item*>(raw));
			const spd::Ref<items::Heap> heap = Dungeon::level->drop(seed, pos);
			// The heap sprite is the scene layer; it is null headless.
			if (heap->sprite != nullptr) {
				heap->sprite->drop();
			}
		}
	}
}

// Java (:109-119).
void Plant::restoreFromBundle(spd::Bundle& bundle) {
	pos = bundle.getInt(POS);
}

void Plant::storeInBundle(spd::Bundle& bundle) const {
	bundle.putInt(POS, pos);
}

// Java (:121-123).
spd::String Plant::name() {
	return messages::Messages::get(messageClass(), "name");
}

// Java (:125-131).
spd::String Plant::desc() {
	spd::String desc = messages::Messages::get(messageClass(), "desc");
	// Java: if (Dungeon.hero != null &&
	//           Dungeon.hero.subClass == HeroSubClass.WARDEN)
	//           desc += "\n\n" + Messages.get(this, "warden_desc");
	if (Dungeon::hero != nullptr &&
	    Dungeon::hero->subClass == actors::hero::HeroSubClass::WARDEN) {
		desc = desc + spd::String("\n\n") +
		       messages::Messages::get(messageClass(), "warden_desc");
	}
	return desc;
}

const messages::MessageClass* Plant::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kPlantClass{kName, &kObjectClass};
	return &kPlantClass;
}

const messages::MessageClass* Plant::messageClass() const {
	return staticMessageClass();
}

bool Plant::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0;
}

// ---------------------------------------------------------------------------
// Plant::Seed (:133-252)
// ---------------------------------------------------------------------------

// Java's initializer (:139-142).
Plant::Seed::Seed() {
	// Keep every hand-ported plant TU in the link (see the anchor block).
	linkConcretePlants();

	stackable = true;
	defaultAction_ = spd::String(AC_THROW);
}

// Java (:146-151).
spd::ArrayList<spd::String> Plant::Seed::actions(
	actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = Item::actions(hero);
	actions.add(spd::String(AC_PLANT));
	return actions;
}

// Java (:153-175).
void Plant::Seed::onThrow(int32_t cell) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Plant::Seed::onThrow: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.map, Plant.java:155)");
	}
	if (Dungeon::level->map[static_cast<size_t>(cell)] ==
	        levels::Terrain::ALCHEMY ||
	    Dungeon::level->pit[static_cast<size_t>(cell)] != 0 ||
	    Dungeon::level->traps.get(cell) != nullptr ||
	    Dungeon::isChallenged(Challenges::NO_HERBALISM)) {
		Item::onThrow(cell);
	} else {
		// Java: Catalog.countUse(getClass());
		const spd::Class* const cls = spd::findClass(javaClassName());
		if (cls != nullptr) {
			journal::Catalog::countUse(cls);
		}

		// Java: Dungeon.level.plant( this, cell );
		Dungeon::level->plant(*this, cell);

		// Java: if (Dungeon.hero.subClass == HeroSubClass.WARDEN) { ... }
		if (Dungeon::hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Plant::Seed::onThrow: Dungeon.hero is null (Java NPE'd at "
				"Dungeon.hero.subClass, Plant.java:163)");
		}
		if (Dungeon::hero->subClass ==
		    actors::hero::HeroSubClass::WARDEN) {
			// Java: for (int i : PathFinder.NEIGHBOURS8) {
			//           int c = Dungeon.level.map[cell + i];
			//           if ( c == EMPTY || c == EMPTY_DECO
			//                   || c == EMBERS || c == GRASS){
			//               Level.set(cell + i, FURROWED_GRASS);
			//               GameScene.updateMap(cell + i);
			//               CellEmitter.get( cell + i ).burst(
			//                   LeafParticle.LEVEL_SPECIFIC, 4 );
			//           }
			//       }
			for (const int32_t i :
			     watabou::utils::PathFinder::NEIGHBOURS8) {
				const int c = cell + i;
				if (c < 0 ||
				    static_cast<size_t>(c) >= Dungeon::level->map.size()) {
					// Java indexes map unchecked.
					spd::throwJavaException(
						"ArrayIndexOutOfBoundsException",
						"Plant::Seed::onThrow: map[%d], length %d", c,
						static_cast<int>(Dungeon::level->map.size()));
				}
				const int32_t terrain =
					Dungeon::level->map[static_cast<size_t>(c)];
				if (terrain == levels::Terrain::EMPTY ||
				    terrain == levels::Terrain::EMPTY_DECO ||
				    terrain == levels::Terrain::EMBERS ||
				    terrain == levels::Terrain::GRASS) {
					levels::Level::set(c, levels::Terrain::FURROWED_GRASS);
					scenes::GameScene::updateMap(c);
					watabou::noosa::particles::Emitter* const emitter =
						effects::CellEmitter::get(c);
					if (emitter != nullptr) {
						emitter->burst(
							effects::particles::LeafParticle::LEVEL_SPECIFIC,
							4);
					}
				}
			}
		}
	}
}

// Java (:177-191).
void Plant::Seed::execute(actors::hero::Hero* hero,
                          const spd::String& action) {
	Item::execute(hero, action);
	if (action.equals(AC_PLANT)) {
		if (hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Plant::Seed::execute(PLANT): hero is null (Java NPE'd at "
				"hero.busy, Plant.java:184)");
		}

		hero->busy();

		// Java: ((Seed)detach( hero.belongings.backpack )).onThrow( hero.pos );
		const spd::Ref<items::Item> detached =
			detach(&hero->belongings.backpack);
		if (detached == nullptr) {
			// Java casts null and NPEs at the onThrow call (:185).
			spd::throwJavaException(
				"NullPointerException",
				"Plant::Seed::execute(PLANT): detach returned null (Java "
				"NPE'd at onThrow, Plant.java:185)");
		}
		if (!detached->isInstanceOf(kSeedName)) {
			// Java's cast would throw ClassCastException.
			spd::throwJavaException(
				"ClassCastException",
				"Plant::Seed::execute(PLANT): detached %s is not a Seed",
				detached->javaClassName());
		}
		const spd::Ref<Plant::Seed> seed =
			std::static_pointer_cast<Plant::Seed>(detached);
		seed->onThrow(hero->pos);

		hero->spend(TIME_TO_PLANT);

		// Java: hero.sprite.operate( hero.pos );
		if (hero->sprite != nullptr) {
			hero->sprite->operate(hero->pos);
		}
	}
}

// Java (:193-200).
spd::Ref<Plant> Plant::Seed::couch(int32_t pos, levels::Level* level) {
	// Java: if (level != null && level.heroFOV != null && level.heroFOV[pos])
	// The port's heroFOV is a value (never null), so only the level check is
	// needed.
	if (level != nullptr &&
	    level->heroFOV[static_cast<size_t>(pos)]) {
		watabou::noosa::Sample::instance().play(Assets::Sounds::PLANT);
	}
	if (plantClassName == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Plant::Seed::couch: plantClassName is null (Java NPE'd at "
			"Reflection.newInstance(null), Plant.java:197)");
	}
	spd::Bundlable* const raw = spd::newInstance(plantClassName);
	if (raw == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Plant::Seed::couch: no C++ class for \"%s\" (Java's "
			"Reflection.newInstance returned null and plant.pos NPE'd, "
			"Plant.java:198)", plantClassName);
	}
	const spd::Ref<Plant> plant(static_cast<Plant*>(raw));
	plant->pos = pos;
	return plant;
}

// Java (:202-205).
bool Plant::Seed::isUpgradable() {
	return false;
}

// Java (:207-210).
bool Plant::Seed::isIdentified() {
	return true;
}

// Java (:212-215).
int Plant::Seed::value() {
	return 10 * quantity_;
}

// Java (:217-220).
int Plant::Seed::energyVal() {
	return 2 * quantity_;
}

// Java (:222-229).
spd::String Plant::Seed::desc() {
	if (plantMessageClass == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Plant::Seed::desc: plantMessageClass is null (the seed's "
			"initializer did not set it; Java had plantClass)");
	}
	spd::String desc = messages::Messages::get(plantMessageClass, "desc");
	// Java: if (Dungeon.hero != null &&
	//           Dungeon.hero.subClass == HeroSubClass.WARDEN)
	//           desc += "\n\n" + Messages.get(plantClass, "warden_desc");
	if (Dungeon::hero != nullptr &&
	    Dungeon::hero->subClass == actors::hero::HeroSubClass::WARDEN) {
		desc = desc + spd::String("\n\n") +
		       messages::Messages::get(plantMessageClass, "warden_desc");
	}
	return desc;
}

// Java (:231-234).
spd::String Plant::Seed::info() {
	return messages::Messages::get(staticMessageClass(), "info",
	                               Item::info());
}

const char* Plant::Seed::javaClassName() const {
	return kSeedName;
}

const messages::MessageClass* Plant::Seed::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kSeedClass{kSeedName,
	                                                   &kItemClass};
	return &kSeedClass;
}

const messages::MessageClass* Plant::Seed::messageClass() const {
	return staticMessageClass();
}

bool Plant::Seed::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kSeedName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// Plant::Seed::PlaceHolder (:236-251)
// ---------------------------------------------------------------------------

// Java (:238-240): `{ image = ItemSpriteSheet.SEED_HOLDER; }`.
Plant::Seed::PlaceHolder::PlaceHolder() {
	// image = ItemSpriteSheet.SEED_HOLDER -- unported asset id.
}

// Java (:242-245).
bool Plant::Seed::PlaceHolder::isSimilar(const Item& item) const {
	return item.isInstanceOf(kSeedName);
}

// Java (:247-250).
spd::String Plant::Seed::PlaceHolder::info() {
	return spd::String();
}

const char* Plant::Seed::PlaceHolder::javaClassName() const {
	return kPlaceHolderName;
}

const messages::MessageClass*
Plant::Seed::PlaceHolder::staticMessageClass() {
	static const messages::MessageClass kChain{
		kPlaceHolderName, Plant::Seed::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* Plant::Seed::PlaceHolder::messageClass() const {
	return staticMessageClass();
}

bool Plant::Seed::PlaceHolder::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kPlaceHolderName) == 0 ||
	       Seed::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for each name when a
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.Plant$Seed",
	Plant::Seed);
const bool kRegisteredPlaceHolder = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.Plant$Seed$PlaceHolder",
	Plant::Seed::PlaceHolder);

}  // namespace

}  // namespace plants
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
