// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.mage.ElementalBlast (SPN v4.0.3), implementation. ElementalBlast.h
// owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/mage/ElementalBlast.h"

#include <cstring>
#include <string>

#include "compat/java_string.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Electricity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Freezing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Amok.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Charm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Corrosion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Frost.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Light.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Paralysis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Recharging.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Roots.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/MagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/SpellSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ShadowParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClassArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfMagicMapping.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfBlastWave.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfLivingEarth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfWarding.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MagesStaff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/ConeAOE.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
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

// Buff classes the char/self effects attach or query, by binary name.
const char* const kParalysis =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis";
const char* const kBurning =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
const char* const kCorrosion =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Corrosion";
const char* const kFrost =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Frost";
const char* const kBlindness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
const char* const kCharm =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Charm";
const char* const kBarrier =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Barrier";
const char* const kAmok =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Amok";
const char* const kRoots =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Roots";
const char* const kRecharging =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Recharging";
const char* const kLight =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Light";

// Nested mob classes the per-wand effects test with instanceof.
const char* const kWard =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfWarding$Ward";
const char* const kWardSentry =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfWarding$Ward$WardSentry";
const char* const kEarthGuardian =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfLivingEarth$EarthGuardian";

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

// Buff::affect takes a Ref<Char> because Char is Ref-owned. A char without a
// shared owner cannot yield one (shared_from_this would hit bad_weak_ptr and
// terminate), so refuse first -- the RipperDemon/Shaman convention.
spd::Ref<Char> refOf(Char* ch) {
	if (ch == nullptr) {
		return spd::Ref<Char>();
	}
	if (ch->weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"ElementalBlast: %s has no shared owner, so Buff::affect cannot "
			"take a Ref<Char>",
			ch->javaClassName());
	}
	return ch->shared_from_this();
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

		// Java (:204): int charsHit = 0;
		int32_t charsHit = 0;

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

			// ### Deal damage ###
			// Java: Char mob = Actor.findChar(cell);
			Char* const mob = Actor::findChar(cell);
			// Java: int damage = Math.round(Hero.heroDamageIntRange(15, 25)
			//     * effectMulti * damageFactors.get(finalWandCls));
			// One RNG draw (heroDamageIntRange), so no operand-order hazard.
			int32_t damage = spd::Math::round(
				static_cast<float>(Hero::heroDamageIntRange(15, 25)) *
				effectMulti * damageFactorFor(wandCls));

			if (mob != nullptr && damage > 0 &&
			    mob->alignment != Char::Alignment::ALLY) {
				// Java: mob.damage(damage, Reflection.newInstance(finalWandCls));
				// -fno-rtti: the DamageSource carries the wand's class name.
				mob->damage(damage, Char::DamageSource(wandCls->name));
				charsHit++;
			}

			// ### Other Char Effects ###
			if (mob != nullptr && mob != &hero) {
				if (wandIs(wandCls, kWandLightning)) {
					if (mob->isAlive() &&
					    mob->alignment != Char::Alignment::ALLY) {
						buffs::Buff::affect<buffs::Paralysis>(
							refOf(mob), kParalysis,
							effectMulti * buffs::Paralysis::DURATION /
								2.0f);
					}
				} else if (wandIs(wandCls, kWandFireblast)) {
					if (mob->isAlive() &&
					    mob->alignment != Char::Alignment::ALLY) {
						buffs::Buff::affect<buffs::Burning>(refOf(mob),
						                                    kBurning)
							->reignite(*mob);
					}
				} else if (wandIs(wandCls, kWandCorrosion)) {
					if (mob->isAlive() &&
					    mob->alignment != Char::Alignment::ALLY) {
						buffs::Buff::affect<buffs::Corrosion>(refOf(mob),
						                                      kCorrosion)
							->set(4.0f,
							      spd::Math::round(6.0f * effectMulti));
						charsHit++;
					}
				} else if (wandIs(wandCls, kWandBlastWave)) {
					if (mob->alignment != Char::Alignment::ALLY) {
						const mechanics::Ballistica aimFromHero(
							hero.pos, mob->pos,
							mechanics::Ballistica::WONT_STOP);
						int32_t knockback =
							aoeSize + 1 -
							static_cast<int32_t>(level.trueDistance(
								hero.pos, mob->pos));
						knockback = static_cast<int32_t>(
							static_cast<float>(knockback) * effectMulti);
						if (!aimFromHero.collisionPos.has_value()) {
							spd::throwJavaException(
								"NullPointerException",
								"ElementalBlast::activate: "
								"Ballistica.collisionPos is null "
								"(ElementalBlast.java:308)");
						}
						items::wands::WandOfBlastWave::throwChar(
							*mob,
							mechanics::Ballistica(
								mob->pos, *aimFromHero.collisionPos,
								mechanics::Ballistica::MAGIC_BOLT),
							knockback, true, true, this);
					}
				} else if (wandIs(wandCls, kWandFrost)) {
					if (mob->isAlive() &&
					    mob->alignment != Char::Alignment::ALLY) {
						buffs::Buff::affect<buffs::Frost>(
							refOf(mob), kFrost,
							effectMulti * buffs::Frost::DURATION);
					}
				} else if (wandIs(wandCls, kWandPrismaticLight)) {
					if (mob->isAlive() &&
					    mob->alignment != Char::Alignment::ALLY) {
						buffs::Buff::prolong<buffs::Blindness>(
							refOf(mob), kBlindness,
							effectMulti * buffs::Blindness::DURATION /
								2.0f);
						charsHit++;
					}
				} else if (wandIs(wandCls, kWandWarding)) {
					// Java: mob instanceof WandOfWarding.Ward (WardSentry
					// extends Ward, so both binary names count).
					const char* const mobName = mob->javaClassName();
					if (std::strcmp(mobName, kWard) == 0 ||
					    std::strcmp(mobName, kWardSentry) == 0) {
						static_cast<items::wands::WandOfWarding::Ward*>(mob)
							->wandHeal(0, effectMulti);
						charsHit++;
					}
				} else if (wandIs(wandCls, kWandTransfusion)) {
					if (mob->alignment == Char::Alignment::ALLY ||
					    mob->buff(kCharm) != nullptr) {
						int32_t healing =
							spd::Math::round(10.0f * effectMulti);
						int32_t shielding =
							(mob->HP + healing) - mob->HT;
						if (shielding > 0) {
							healing -= shielding;
							buffs::Buff::affect<buffs::Barrier>(
								refOf(mob), kBarrier)
								->setShield(shielding);
						} else {
							shielding = 0;
						}
						mob->HP += healing;

						if (mob->sprite != nullptr) {
							mob->sprite->emitter()->burst(
								effects::Speck::factory(
									effects::Speck::HEALING),
								4);
						}

						if (healing > 0 && mob->sprite != nullptr) {
							mob->sprite->showStatusWithIcon(
								sprites::CharSprite::POSITIVE,
								spd::String(std::to_string(healing)),
								effects::FloatingText::HEALING);
						}
						if (shielding > 0 && mob->sprite != nullptr) {
							mob->sprite->showStatusWithIcon(
								sprites::CharSprite::POSITIVE,
								spd::String(std::to_string(shielding)),
								effects::FloatingText::SHIELDING);
						}
					} else {
						if (!Char::hasProp(
							    mob, Char::Property::UNDEAD)) {
							const spd::Ref<buffs::Charm> charm =
								buffs::Buff::affect<buffs::Charm>(
									refOf(mob), kCharm,
									effectMulti *
										buffs::Charm::DURATION / 2.0f);
							charm->object = hero.id();
							charm->ignoreHeroAllies = true;
							if (mob->sprite != nullptr) {
								mob->sprite->centerEmitter()->start(
									effects::Speck::factory(
										effects::Speck::HEART),
									0.2f, 3);
							}
						} else {
							damage = spd::Math::round(
								static_cast<float>(
									Hero::heroDamageIntRange(15, 25)) *
								effectMulti);
							mob->damage(
								damage,
								Char::DamageSource(wandCls->name));
							if (mob->sprite != nullptr) {
								mob->sprite->emitter()->start(
									effects::particles::ShadowParticle::UP,
									0.05f, 10);
							}
						}
					}
					charsHit++;
				} else if (wandIs(wandCls, kWandCorruption)) {
					if (mob->isAlive() &&
					    mob->alignment != Char::Alignment::ALLY) {
						buffs::Buff::prolong<buffs::Amok>(
							refOf(mob), kAmok, effectMulti * 5.0f);
						charsHit++;
					}
				} else if (wandIs(wandCls, kWandRegrowth)) {
					if (mob->alignment != Char::Alignment::ALLY) {
						buffs::Buff::prolong<buffs::Roots>(
							refOf(mob), kRoots,
							effectMulti * buffs::Roots::DURATION);
						charsHit++;
					}
				}
			}
		}

		// ### Self-Effects ###
		if (wandIs(wandCls, kWandMagicMissile)) {
			buffs::Buff::affect<buffs::Recharging>(
				refOf(&hero), kRecharging,
				effectMulti * buffs::Recharging::DURATION / 2.0f);
			effects::SpellSprite::show(hero, effects::SpellSprite::CHARGE);
		} else if (wandIs(wandCls, kWandLivingEarth) && charsHit > 0) {
			for (const spd::Ref<mobs::Mob>& m : level.mobs) {
				if (std::strcmp(m->javaClassName(), kEarthGuardian) == 0) {
					static_cast<
						items::wands::WandOfLivingEarth::EarthGuardian&>(
						*m)
						.setInfo(hero, 0,
						         spd::Math::round(
							         effectMulti *
							         static_cast<float>(charsHit) *
							         5.0f));
					if (m->sprite() != nullptr) {
						m->sprite()->centerEmitter()->burst(
							effects::MagicMissile::EarthParticle::ATTRACT,
							8 + charsHit);
					}
					break;
				}
			}
		} else if (wandIs(wandCls, kWandFrost)) {
			const spd::Ref<buffs::Buff> burning = hero.buff(kBurning);
			if (burning != nullptr) {
				burning->detach();
			}
		} else if (wandIs(wandCls, kWandPrismaticLight)) {
			if (Dungeon::isChallenged(Challenges::DARKNESS)) {
				buffs::Buff::prolong<buffs::Light>(
					refOf(&hero), kLight, effectMulti * 10.0f);
			} else {
				buffs::Buff::prolong<buffs::Light>(
					refOf(&hero), kLight, effectMulti * 50.0f);
			}
		}

		charsHit = spd::Math::min(
			4 + hero.pointsInTalent(Talent::REACTIVE_BARRIER), charsHit);
		if (charsHit > 0 && hero.hasTalent(Talent::REACTIVE_BARRIER)) {
			const int32_t shielding = spd::Math::round(
				static_cast<float>(charsHit) * 2.5f *
				static_cast<float>(
					hero.pointsInTalent(Talent::REACTIVE_BARRIER)));
			if (static_cast<Char&>(hero).sprite != nullptr) {
				static_cast<Char&>(hero).sprite->showStatusWithIcon(
					sprites::CharSprite::POSITIVE,
					spd::String(std::to_string(shielding)),
					effects::FloatingText::SHIELDING);
			}
			buffs::Buff::affect<buffs::Barrier>(refOf(&hero), kBarrier)
				->setShield(shielding);
		}

		hero.spendAndNext(Actor::TICK);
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
