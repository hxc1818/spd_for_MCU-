// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.mage.ElementalBlast (SPN v4.0.3), implementation. ElementalBlast.h
// owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/mage/ElementalBlast.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Electricity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Freezing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClassArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfMagicMapping.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MagesStaff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/ConeAOE.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"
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
namespace abilities {
namespace mage {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.mage."
	"ElementalBlast";

const char* const kMagesStaff =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MagesStaff";

// The Wand classes the factor table is keyed by (Java's damageFactors map).
const char* const kWandMagicMissile =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfMagicMissile";
const char* const kWandLightning =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfLightning";
const char* const kWandDisintegration =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfDisintegration";
const char* const kWandFireblast =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfFireblast";
const char* const kWandCorrosion =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfCorrosion";
const char* const kWandBlastWave =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfBlastWave";
const char* const kWandLivingEarth =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfLivingEarth";
const char* const kWandFrost =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfFrost";
const char* const kWandPrismaticLight =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfPrismaticLight";
const char* const kWandWarding =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfWarding";
const char* const kWandTransfusion =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfTransfusion";
const char* const kWandCorruption =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfCorruption";
const char* const kWandRegrowth =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfRegrowth";

// Blob classes the cell effects consult.
const char* const kFireName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";
const char* const kFreezingName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Freezing";
const char* const kElectricityName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Electricity";

// Java: private static final HashMap<Class<?extends Wand>, Float>
// damageFactors (:109-124). The Class keys are the dotted names; the
// visual-only effectTypes map (:92-107) has no headless state and is omitted.
struct WandDamageFactor {
	const char* name;
	float factor;
};

const WandDamageFactor kDamageFactors[] = {
	{kWandMagicMissile, 0.5f},  {kWandLightning, 1.0f},
	{kWandDisintegration, 1.0f}, {kWandFireblast, 1.0f},
	{kWandCorrosion, 0.0f},     {kWandBlastWave, 0.67f},
	{kWandLivingEarth, 0.5f},   {kWandFrost, 1.0f},
	{kWandPrismaticLight, 0.67f}, {kWandWarding, 0.0f},
	{kWandTransfusion, 0.0f},   {kWandCorruption, 0.0f},
	{kWandRegrowth, 0.0f},
};

float damageFactorFor(const messages::MessageClass* wandCls) {
	for (const WandDamageFactor& entry : kDamageFactors) {
		if (std::strcmp(wandCls->name, entry.name) == 0) {
			return entry.factor;
		}
	}
	// Java's HashMap.get returns null for an unknown wand, and the caller
	// unboxes it: an NPE.
	spd::throwJavaException(
		"NullPointerException",
		"ElementalBlast: no damage factor for wand %s", wandCls->name);
}

bool wandIs(const messages::MessageClass* wandCls, const char* javaName) {
	return std::strcmp(wandCls->name, javaName) == 0;
}

levels::Level& requireLevel(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

Hero& requireHero(const char* where) {
	if (!Dungeon::hero) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.hero is null", where);
	}
	return *Dungeon::hero;
}

bool flagAt(const watabou::utils::BoolArray& a, int32_t pos,
            const char* where) {
	if (pos < 0 || static_cast<size_t>(pos) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, pos,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(pos)] != 0;
}

int32_t terrainAt(const levels::Level& level, int32_t cell,
                  const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

// Java: the aim only matters when it goes outside the map, so aim in the
// cardinal direction with the most space (:132-150).
mechanics::Ballistica chooseAim(int32_t heroPos, levels::Level& level) {
	using mechanics::Ballistica;
	const int32_t x = heroPos % level.width();
	const int32_t y = heroPos / level.width();

	if (spd::Math::max(x, level.width() - x) >=
	    spd::Math::max(y, level.height() - y)) {
		if (x > level.width() / 2) {
			return Ballistica(heroPos, heroPos - 1, Ballistica::WONT_STOP);
		}
		return Ballistica(heroPos, heroPos + 1, Ballistica::WONT_STOP);
	}
	if (y > level.height() / 2) {
		return Ballistica(heroPos, heroPos - level.width(),
		                  Ballistica::WONT_STOP);
	}
	return Ballistica(heroPos, heroPos + level.width(),
	                  Ballistica::WONT_STOP);
}

const spd::Class* requireRegistered(const char* javaName,
                                    const char* where) {
	const spd::Class* const cls = spd::findClass(javaName);
	if (cls == nullptr) {
		spd::throwJavaException("IllegalStateException",
		                        "%s: %s is not registered", where, javaName);
	}
	return cls;
}

// GameScene.add(Blob) is Actor.add plus the blob sprite; the actor half is
// ported and the sprite half is guarded when a scene exists (Burning.cpp's
// rule -- the headless build has none).
void addBlob(const spd::Ref<blobs::Blob>& gas) {
	Actor::add(gas);
	if (scenes::GameScene::scene != nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"ElementalBlast::activate: GameScene::addBlobSprite is not ported "
			"(GameScene.java:1147-1152)");
	}
}

// Linker anchors, not calls: this TU names Fire/Freezing/Electricity only
// through the registry (findClass) and Blob::seed, so a static library could
// drop their .cpp.obj and their SPD_REGISTER_CLASS initializer would never
// run. Constructing one in a never-called thunk supplies the reference; the
// volatile reads in activate() keep the thunks (GrippingTrap's kLinkCripple
// pattern).
spd::Ref<blobs::Fire> (*volatile const kLinkFire)() = []() {
	return spd::makeRef<blobs::Fire>();
};
spd::Ref<blobs::Freezing> (*volatile const kLinkFreezing)() = []() {
	return spd::makeRef<blobs::Freezing>();
};
spd::Ref<blobs::Electricity> (*volatile const kLinkElectricity)() = []() {
	return spd::makeRef<blobs::Electricity>();
};

}  // namespace

// Java's instance initializer (:126-128).
ElementalBlast::ElementalBlast() {
	baseChargeUse = 35.0f;
}

// Java (:443-458).
spd::String ElementalBlast::desc() {
	spd::String desc = messages::Messages::get(messageClass(), "desc");
	// Java: if (Game.scene() instanceof GameScene) -- -fno-rtti: the active
	// GameScene (if any) is the static the scene sets.
	if (scenes::GameScene::scene != nullptr) {
		Hero& hero = requireHero("ElementalBlast::desc");
		const spd::Ref<items::Item> staffItem =
			hero.belongings.getItem(kMagesStaff);
		if (staffItem != nullptr) {
			items::weapon::melee::MagesStaff& staff =
				static_cast<items::weapon::melee::MagesStaff&>(*staffItem);
			if (staff.wandClass() != nullptr) {
				desc = desc + "\n\n" +
				       messages::Messages::get(staff.wandClass(),
				                               "eleblast_desc");
			} else {
				desc = desc + "\n\n" +
				       messages::Messages::get(messageClass(),
				                               "generic_desc");
			}
		} else {
			desc = desc + "\n\n" +
			       messages::Messages::get(messageClass(), "generic_desc");
		}
	} else {
		desc = desc + "\n\n" +
		       messages::Messages::get(messageClass(), "generic_desc");
	}
	desc = desc + "\n\n" +
	       messages::Messages::get(messageClass(), "cost",
	                               static_cast<int32_t>(baseChargeUse));
	return desc;
}

// Java (:130-441).
//
// TIMING NOTE: the MagicMissile animation is unported, so its callback body
// runs inline (WandOfBlastWave's Pushing precedent) after the armor charge,
// exactly where Java queues it.
void ElementalBlast::activate(items::armor::ClassArmor& armor, Hero& hero,
                              int32_t target) {
	(void)target; // Java ignores the target: the aim is chosen by direction.

	levels::Level& level = requireLevel("ElementalBlast::activate");

	// Keep the blob registrations linked in (see the anchors above).
	(void)kLinkFire;
	(void)kLinkFreezing;
	(void)kLinkElectricity;

	const mechanics::Ballistica aim = chooseAim(hero.pos, level);

	const messages::MessageClass* wandCls = nullptr;
	const spd::Ref<items::Item> staffItem =
		hero.belongings.getItem(kMagesStaff);
	if (staffItem != nullptr) {
		wandCls = static_cast<items::weapon::melee::MagesStaff&>(*staffItem)
		              .wandClass();
	}

	if (wandCls == nullptr) {
		// Java: GLog.w(Messages.get(this, "no_staff")); -- unported log.
		return;
	}

	const int32_t aoeSize = 4 + hero.pointsInTalent(Talent::BLAST_RADIUS);

	int32_t projectileProps = mechanics::Ballistica::STOP_SOLID |
	                          mechanics::Ballistica::STOP_TARGET;

	// Special projectile properties.
	if (wandIs(wandCls, kWandDisintegration)) {
		projectileProps = mechanics::Ballistica::STOP_TARGET;
	} else if (wandIs(wandCls, kWandFireblast)) {
		projectileProps =
			projectileProps | mechanics::Ballistica::IGNORE_SOFT_SOLID;
	} else if (wandIs(wandCls, kWandWarding)) {
		projectileProps = mechanics::Ballistica::STOP_TARGET;
	}

	mechanics::ConeAOE aoe(aim, static_cast<float>(aoeSize), 360.0f,
	                       projectileProps);

	// Java: the outer-ray MagicMissile visuals and the 2/3-distance bolt are
	// unported (CharSprite/MagicMissile); their callback body is inlined.

	const float effectMulti =
		1.0f + 0.25f * hero.pointsInTalent(Talent::ELEMENTAL_POWER);

	// Java: hero.sprite.operate(hero.pos); -- sprite only, skipped.
	buffs::Invisibility::dispel();
	hero.busy();

	armor.charge -= chargeUse(hero);
	items::Item::updateQuickslot();

	// Java: Sample.INSTANCE.play(Assets.Sounds.CHARGEUP); -- audio only.

	// The inline callback body (:202-429).
	{
		spd::Ref<blobs::Blob> freeze;
		if (const spd::Class* const freezingClass =
			    spd::findClass(kFreezingName)) {
			freeze = level.blobs.get(freezingClass);
		}
		spd::Ref<blobs::Blob> fire;
		if (const spd::Class* const fireClass = spd::findClass(kFireName)) {
			fire = level.blobs.get(fireClass);
		}

		for (int32_t cell : aoe.cells) {
			// Cell effects.
			if (wandIs(wandCls, kWandLightning)) {
				if (flagAt(level.water, cell,
				           "ElementalBlast::activate(water)")) {
					addBlob(blobs::Blob::seed(
						cell, 4,
						requireRegistered(kElectricityName,
						                  "ElementalBlast::activate")));
				}
			} else if (wandIs(wandCls, kWandFireblast)) {
				if (terrainAt(level, cell,
				              "ElementalBlast::activate(map)") ==
				    levels::Terrain::DOOR) {
					levels::Level::set(cell, levels::Terrain::OPEN_DOOR);
					scenes::GameScene::updateMap(cell);
				}
				if (freeze != nullptr) {
					freeze->clear(cell);
				}
				if (flagAt(level.flamable, cell,
				           "ElementalBlast::activate(flamable)")) {
					addBlob(blobs::Blob::seed(
						cell, 4,
						requireRegistered(kFireName,
						                  "ElementalBlast::activate")));
				}
			} else if (wandIs(wandCls, kWandFrost)) {
				if (fire != nullptr) {
					fire->clear(cell);
				}
			} else if (wandIs(wandCls, kWandPrismaticLight)) {
				for (int32_t n : watabou::utils::PathFinder::NEIGHBOURS9) {
					const int32_t c = cell + n;
					if (flagAt(level.discoverable, c,
					           "ElementalBlast::activate(discoverable)")) {
						if (c < 0 || static_cast<size_t>(c) >=
						                 level.mapped.size()) {
							spd::throwJavaException(
								"ArrayIndexOutOfBoundsException",
								"ElementalBlast::activate(mapped): index %d",
								c);
						}
						level.mapped[static_cast<size_t>(c)] = 1;
					}

					const int32_t terr =
						terrainAt(level, c,
						          "ElementalBlast::activate(terr)");
					if (terr >= 0 && terr < 256 &&
					    (levels::Terrain::flags[static_cast<size_t>(terr)] &
					     levels::Terrain::SECRET) != 0) {
						level.discover(c);
						// Java: GameScene.discoverTile(c, terr); --
						// rendering only, skipped.
						items::scrolls::ScrollOfMagicMapping::discover(c);
					}
				}
			} else if (wandIs(wandCls, kWandRegrowth)) {
				// TODO: spend 3 charges worth of regrowth energy from staff?
				const int32_t t =
					terrainAt(level, cell,
					          "ElementalBlast::activate(regrowth)");
				if (watabou::utils::Random::Float() <
				    0.33f * effectMulti) {
					if ((t == levels::Terrain::EMPTY ||
					     t == levels::Terrain::EMPTY_DECO ||
					     t == levels::Terrain::EMBERS ||
					     t == levels::Terrain::GRASS ||
					     t == levels::Terrain::FURROWED_GRASS) &&
					    level.plants.get(cell) == nullptr) {
						levels::Level::set(cell,
						                   levels::Terrain::HIGH_GRASS);
						scenes::GameScene::updateMap(cell);
					}
				}
			}

			// Deal damage.
			// Java: Char mob = Actor.findChar(cell);
			// int damage = Math.round(Hero.heroDamageIntRange(15, 25)
			//     * effectMulti * damageFactors.get(finalWandCls));
			// if (mob != null && damage > 0
			//     && mob.alignment != Char.Alignment.ALLY) {
			//   mob.damage(damage, Reflection.newInstance(finalWandCls));
			//   charsHit++;
			// }
			// ... then the per-wand char effects, self effects,
			// Reactive Barrier shielding and hero.spendAndNext(TICK).
			(void)damageFactorFor(wandCls);
			items::unportedMethod("ElementalBlast::activate(damage)",
			                      "Hero::heroDamageIntRange");
		}
	}
}

// Java (:465-468).
// Java (:461): HeroIcon::ELEMENTAL_BLAST.
int32_t ElementalBlast::icon() {
	return ui::HeroIcon::ELEMENTAL_BLAST;
}

std::vector<Talent> ElementalBlast::talents() {
	return {Talent::BLAST_RADIUS, Talent::ELEMENTAL_POWER,
	        Talent::REACTIVE_BARRIER, Talent::HEROIC_ENERGY};
}

const char* ElementalBlast::javaClassName() const {
	return kName;
}

const messages::MessageClass* ElementalBlast::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            ArmorAbility::messageClass()};
	return &kChain;
}

namespace {

const bool kRegisteredElementalBlast = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.mage."
	"ElementalBlast",
	ElementalBlast);

}  // namespace

}  // namespace mage
}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
