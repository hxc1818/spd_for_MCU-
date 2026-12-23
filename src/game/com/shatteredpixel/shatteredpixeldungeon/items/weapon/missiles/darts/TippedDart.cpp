// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.darts.TippedDart (SPN v4.0.3), implementation. TippedDart.h owns
// the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/TippedDart.h"

#include <cstring>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/PinCushion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfRegrowth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/AdrenalineDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/BlindingDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/ChillingDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/CleansingDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/DisplacingDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/HealingDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/HolyDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/IncendiaryDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/ParalyticDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/PoisonDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/RotDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/ShockingDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace missiles {
namespace darts {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts."
	"TippedDart";
const char* const kChargedShotName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"Crossbow$ChargedShot";
const char* const kLotusName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfRegrowth$Lotus";
const char* const kPinCushionName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.PinCushion";
const char* const kPlants =
	"com.shatteredpixel.shatteredpixeldungeon.plants.";
const char* const kDarts =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts.";

// Static-archive linkage anchors (Armor.cpp/Food.cpp/MeleeWeapon.cpp's kLink*
// pattern): getTipped() names the tipped dart classes only as registry strings,
// and each dart lives in its own TU whose only global effect is its
// SPD_REGISTER_CLASS initializer. A static library drops an archive member that
// no one references, and the registry then refuses the class by name. These
// never-called thunks supply the missing constructor references; the volatile
// reads in keepDartLinkersAlive() stop the optimiser from discarding them (a
// plain (void) is dropped at -O2).
spd::Ref<AdrenalineDart> (*volatile const kLinkAdrenalineDart)() = []() {
	return spd::makeRef<AdrenalineDart>();
};
spd::Ref<BlindingDart> (*volatile const kLinkBlindingDart)() = []() {
	return spd::makeRef<BlindingDart>();
};
spd::Ref<ChillingDart> (*volatile const kLinkChillingDart)() = []() {
	return spd::makeRef<ChillingDart>();
};
spd::Ref<CleansingDart> (*volatile const kLinkCleansingDart)() = []() {
	return spd::makeRef<CleansingDart>();
};
spd::Ref<DisplacingDart> (*volatile const kLinkDisplacingDart)() = []() {
	return spd::makeRef<DisplacingDart>();
};
spd::Ref<HealingDart> (*volatile const kLinkHealingDart)() = []() {
	return spd::makeRef<HealingDart>();
};
spd::Ref<HolyDart> (*volatile const kLinkHolyDart)() = []() {
	return spd::makeRef<HolyDart>();
};
spd::Ref<IncendiaryDart> (*volatile const kLinkIncendiaryDart)() = []() {
	return spd::makeRef<IncendiaryDart>();
};
spd::Ref<ParalyticDart> (*volatile const kLinkParalyticDart)() = []() {
	return spd::makeRef<ParalyticDart>();
};
spd::Ref<PoisonDart> (*volatile const kLinkPoisonDart)() = []() {
	return spd::makeRef<PoisonDart>();
};
spd::Ref<RotDart> (*volatile const kLinkRotDart)() = []() {
	return spd::makeRef<RotDart>();
};
spd::Ref<ShockingDart> (*volatile const kLinkShockingDart)() = []() {
	return spd::makeRef<ShockingDart>();
};

// Volatile reads: the anchors above must not be dropped as unused.
void keepDartLinkersAlive() {
	(void)kLinkAdrenalineDart;
	(void)kLinkBlindingDart;
	(void)kLinkChillingDart;
	(void)kLinkCleansingDart;
	(void)kLinkDisplacingDart;
	(void)kLinkHealingDart;
	(void)kLinkHolyDart;
	(void)kLinkIncendiaryDart;
	(void)kLinkParalyticDart;
	(void)kLinkPoisonDart;
	(void)kLinkRotDart;
	(void)kLinkShockingDart;
}

// Java (:223-237): the static block, in declaration order. Class objects
// become JVM binary names (-fno-rtti).
spd::ArrayList<std::pair<spd::String, spd::String>> makeTypes() {
	spd::ArrayList<std::pair<spd::String, spd::String>> list;
	list.add(std::make_pair(spd::String(kPlants) + "Rotberry$Seed",
	                        spd::String(kDarts) + "RotDart"));
	list.add(std::make_pair(spd::String(kPlants) + "Sungrass$Seed",
	                        spd::String(kDarts) + "HealingDart"));
	list.add(std::make_pair(spd::String(kPlants) + "Fadeleaf$Seed",
	                        spd::String(kDarts) + "DisplacingDart"));
	list.add(std::make_pair(spd::String(kPlants) + "Icecap$Seed",
	                        spd::String(kDarts) + "ChillingDart"));
	list.add(std::make_pair(spd::String(kPlants) + "Firebloom$Seed",
	                        spd::String(kDarts) + "IncendiaryDart"));
	list.add(std::make_pair(spd::String(kPlants) + "Sorrowmoss$Seed",
	                        spd::String(kDarts) + "PoisonDart"));
	list.add(std::make_pair(spd::String(kPlants) + "Swiftthistle$Seed",
	                        spd::String(kDarts) + "AdrenalineDart"));
	list.add(std::make_pair(spd::String(kPlants) + "Blindweed$Seed",
	                        spd::String(kDarts) + "BlindingDart"));
	list.add(std::make_pair(spd::String(kPlants) + "Stormvine$Seed",
	                        spd::String(kDarts) + "ShockingDart"));
	list.add(std::make_pair(spd::String(kPlants) + "Earthroot$Seed",
	                        spd::String(kDarts) + "ParalyticDart"));
	list.add(std::make_pair(spd::String(kPlants) + "Mageroyal$Seed",
	                        spd::String(kDarts) + "CleansingDart"));
	list.add(std::make_pair(spd::String(kPlants) + "Starflower$Seed",
	                        spd::String(kDarts) + "HolyDart"));
	return list;
}

// Java's types.get(key) / types.containsKey(key): the mapped dart class name,
// or null when the seed is not in the table.
const spd::String* dartForSeed(const spd::String& seedName) {
	for (const std::pair<spd::String, spd::String>& entry :
	     TippedDart::types) {
		if (entry.first.equals(seedName)) {
			return &entry.second;
		}
	}
	return nullptr;
}

}  // namespace

// Java (:150): public static int lostDarts = 0;
int TippedDart::lostDarts = 0;

// Java (:165): private static int targetPos = -1;
int TippedDart::targetPos = -1;

// Java (:223): public static final LinkedHashMap<...> types; filled by the
// static block above.
spd::ArrayList<std::pair<spd::String, spd::String>> TippedDart::types =
	makeTypes();

// Java (:60-64) and (:167-169): both instance initialisers. The subclass
// constructor runs after Dart's, so tier/baseUses replace the plain dart's.
TippedDart::TippedDart() {
	tier = 2;
	baseUses = 1.0f;
	useRoundingInDurabilityCalc = false;
}

// Java (:68-74).
spd::ArrayList<spd::String> TippedDart::actions(actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = Dart::actions(hero);
	actions.remove(spd::String(Dart::AC_TIP));
	actions.add(spd::String(AC_CLEAN));
	return actions;
}

// Java (:76-123).
void TippedDart::execute(actors::hero::Hero* hero,
                         const spd::String& action) {
	Dart::execute(hero, action);
	if (action.equals(AC_CLEAN)) {
		std::vector<std::string> options;
		if (quantity() > 1) {
			options = {
				messages::Messages::get(messageClass(), "clean_all").str(),
				messages::Messages::get(messageClass(), "clean_one").str(),
				messages::Messages::get(messageClass(), "cancel").str()};
		} else {
			options = {
				messages::Messages::get(messageClass(), "clean_one").str(),
				messages::Messages::get(messageClass(), "cancel").str()};
		}

		class CleanOptions : public windows::WndOptions {
		public:
			CleanOptions(const spd::Ref<TippedDart>& dart,
			             const spd::Ref<actors::hero::Hero>& hero,
			             float& durability,
			             const std::vector<std::string>& options)
			    : windows::WndOptions(
			          spd::makeRef<sprites::ItemSprite>(dart.get()),
			          messages::Messages::titleCase(dart->name()).str(),
			          messages::Messages::get(dart->messageClass(),
			                                  "clean_desc")
			              .str(),
			          options),
			      dart_(dart), hero_(hero), durability_(durability) {}

		protected:
			void onSelect(int index) override {
				if (hero_ == nullptr) {
					spd::throwJavaException(
						"NullPointerException",
						"TippedDart::execute(CLEAN): hero is null (Java "
						"NPE'd at hero.belongings, TippedDart.java:102)");
				}
				if (index == 0) {
					dart_->detachAll(&hero_->belongings.backpack);
					const spd::Ref<Dart> plain = spd::makeRef<Dart>();
					plain->quantity(dart_->quantity());
					plain->collect(&hero_->belongings.backpack);

					hero_->spend(1.0f);
					hero_->busy();
					if (hero_->sprite != nullptr) {
						hero_->sprite->operate(hero_->pos);
					}
				} else if (index == 1 && dart_->quantity() > 1) {
					dart_->detach(&hero_->belongings.backpack);
					const spd::Ref<Dart> one = spd::makeRef<Dart>();
					one->quantity(1);
					if (!one->collect(&hero_->belongings.backpack)) {
						if (Dungeon::level == nullptr) {
							spd::throwJavaException(
								"NullPointerException",
								"TippedDart::execute(CLEAN): Dungeon.level "
								"is null (Java NPE'd at Dungeon.level.drop, "
								"TippedDart.java:110)");
						}
						const spd::Ref<items::Heap> heap =
							Dungeon::level->drop(one, hero_->pos);
						if (heap->sprite != nullptr) {
							heap->sprite->drop();
						}
					}

					// reset durability if there are darts left in the stack
					durability_ = MissileWeapon::MAX_DURABILITY;

					hero_->spend(1.0f);
					hero_->busy();
					if (hero_->sprite != nullptr) {
						hero_->sprite->operate(hero_->pos);
					}
				}
			}

		private:
			spd::Ref<TippedDart> dart_;
			spd::Ref<actors::hero::Hero> hero_;
			float& durability_;
		};

		spd::Ref<actors::hero::Hero> heroRef;
		if (hero != nullptr) {
			if (hero->weak_from_this().expired()) {
				spd::throwJavaException(
					"IllegalStateException",
					"TippedDart::execute(CLEAN): the hero has no shared "
					"owner, so Java's inner-class reference cannot be held");
			}
			heroRef =
				std::static_pointer_cast<actors::hero::Hero>(
					hero->shared_from_this());
		}
		if (scenes::GameScene::scene != nullptr) {
			scenes::GameScene::show(spd::makeRef<CleanOptions>(
				std::static_pointer_cast<TippedDart>(selfRef()), heroRef,
				durability, options));
		}
	}
}

// Java (:152-163).
Item& TippedDart::merge(Item& other) {
	const int total = quantity() + other.quantity();
	MissileWeapon::merge(other);
	const int extra = total - quantity();

	// need to spawn waste tipped darts as regular darts
	if (extra > 0) {
		lostDarts += extra;
	}
	return *this;
}

// Java (:171-215).
float TippedDart::durabilityPerUse(int32_t level) {
	float use = MissileWeapon::durabilityPerUse(level);

	if (Dungeon::hero != nullptr) {
		use /= static_cast<float>(
			1 + Dungeon::hero->pointsInTalent(
			        actors::hero::Talent::DURABLE_TIPS));

		// checks both destination and source position
		float lotusPreserve = 0.0f;
		if (targetPos != -1) {
			for (const spd::Ref<actors::Actor>& a : actors::Actor::chars()) {
				actors::Char* const ch = a->asChar();
				if (ch == nullptr ||
				    std::strcmp(ch->javaClassName(), kLotusName) != 0) {
					continue;
				}
				wands::WandOfRegrowth::Lotus& lotus =
					static_cast<wands::WandOfRegrowth::Lotus&>(*ch);
				if (lotus.inRange(targetPos)) {
					lotusPreserve = spd::Math::max(lotusPreserve,
					                              lotus.seedPreservation());
				}
			}
			targetPos = -1;
		}
		const int32_t p =
			curUser == nullptr ? Dungeon::hero->pos : curUser->pos;
		for (const spd::Ref<actors::Actor>& a : actors::Actor::chars()) {
			actors::Char* const ch = a->asChar();
			if (ch == nullptr ||
			    std::strcmp(ch->javaClassName(), kLotusName) != 0) {
				continue;
			}
			wands::WandOfRegrowth::Lotus& lotus =
				static_cast<wands::WandOfRegrowth::Lotus&>(*ch);
			if (lotus.inRange(p)) {
				lotusPreserve = spd::Math::max(lotusPreserve,
				                              lotus.seedPreservation());
			}
		}
		use *= (1.0f - lotusPreserve);
	}

	// Java: float usages = Math.round(MAX_DURABILITY/use);
	//
	// When the base capped at 100 uses it returned 0, and Java's
	// Math.round(+infinity) saturates to Integer.MAX_VALUE -- the >= 100
	// check below then returns 0. C++'s float-to-int cast of infinity is
	// undefined, so handle that Java case explicitly.
	if (use <= 0.0f) {
		return 0.0f;
	}
	float usages = static_cast<float>(spd::Math::round(MAX_DURABILITY / use));

	// grants 3+lvl extra uses with charged shot (:206-208)
	if (bow != nullptr && Dungeon::hero != nullptr &&
	    Dungeon::hero->buff(kChargedShotName) != nullptr) {
		usages += static_cast<float>(3 + bow->buffedLvl());
	}

	// at 100 uses, items just last forever.
	if (usages >= 100.0f) {
		return 0.0f;
	}

	// add a tiny amount to account for rounding error for calculations like
	// 1/3
	return (MAX_DURABILITY / usages) + 0.001f;
}

// Java (:217-221): value of a regular dart plus half of the seed.
int TippedDart::value() {
	return spd::Math::round(7.5f * static_cast<float>(quantity()));
}

// Java (:239-241). Reflection.newInstance(types.get(s.getClass())) becomes a
// registry lookup of the mapped JVM name; the (TippedDart) cast is Java's
// unchecked cast, safe because the table only maps to TippedDart subclasses.
spd::Ref<TippedDart> TippedDart::getTipped(plants::Plant::Seed& s,
                                          int quantity) {
	keepDartLinkersAlive();
	const spd::String* const dartName =
		dartForSeed(spd::String(s.javaClassName()));
	if (dartName == nullptr) {
		// Java: types.get(...) is null -> Reflection.newInstance(null) NPEs.
		spd::throwJavaException(
			"NullPointerException",
			"TippedDart::getTipped: no dart is mapped to seed class \"%s\" "
			"(Java NPE'd in Reflection.newInstance, TippedDart.java:240)",
			s.javaClassName());
	}
	spd::Bundlable* const raw = spd::newInstance(dartName->c_str());
	if (raw == nullptr) {
		spd::throwJavaException(
			"ClassNotFoundException",
			"TippedDart::getTipped: no C++ class is registered under \"%s\"",
			dartName->c_str());
	}
	const spd::Ref<TippedDart> dart(static_cast<TippedDart*>(raw));
	dart->quantity(quantity);
	return dart;
}

// Java (:243-251).
spd::Ref<TippedDart> TippedDart::randomTipped(int quantity) {
	spd::Ref<Item> s;
	do {
		s = Generator::randomUsingDefaults(Generator::Category::SEED);
	} while (dartForSeed(spd::String(s->javaClassName())) == nullptr);

	return getTipped(static_cast<plants::Plant::Seed&>(*s), quantity);
}

// Java (:127-147).
void TippedDart::rangedHit(actors::Char* enemy, int32_t cell) {
	targetPos = cell;
	MissileWeapon::rangedHit(enemy, cell);

	// need to spawn a dart
	if (durability <= 0 && !spawnedForEffect) {
		// attempt to stick the dart to the enemy, just drop it if we can't.
		const spd::Ref<Dart> d = spd::makeRef<Dart>();
		d->quantity(1);
		const spd::Class* const cls = spd::findClass(javaClassName());
		if (cls != nullptr) {
			journal::Catalog::countUse(cls);
		}
		if (sticky && enemy != nullptr && enemy->isAlive() &&
		    enemy->alignment != actors::Char::Alignment::ALLY) {
			if (enemy->weak_from_this().expired()) {
				spd::throwJavaException(
					"IllegalStateException",
					"TippedDart::rangedHit: %s has no shared owner, so "
					"Buff::affect cannot take a Ref<Char>",
					enemy->javaClassName());
			}
			const spd::Ref<actors::buffs::PinCushion> p =
				actors::buffs::Buff::affect<actors::buffs::PinCushion>(
					enemy->shared_from_this(), kPinCushionName);
			if (p->target == enemy) {
				p->stick(d);
				return;
			}
		}
		if (Dungeon::level == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"TippedDart::rangedHit: Dungeon.level is null (Java NPE'd at "
				"Dungeon.level.drop, TippedDart.java:145)");
		}
		if (enemy == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"TippedDart::rangedHit: enemy is null (Java NPE'd at "
				"enemy.pos, TippedDart.java:145)");
		}
		const spd::Ref<items::Heap> heap =
			Dungeon::level->drop(d, enemy->pos);
		if (heap->sprite != nullptr) {
			heap->sprite->drop();
		}
	}
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const messages::MessageClass* TippedDart::staticMessageClass() {
	static const messages::MessageClass kTippedDartClass{
		kName, Dart::staticMessageClass()};
	return &kTippedDartClass;
}

const messages::MessageClass* TippedDart::messageClass() const {
	return staticMessageClass();
}

bool TippedDart::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Dart::isInstanceOf(javaClassName);
}

}  // namespace darts
}  // namespace missiles
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
