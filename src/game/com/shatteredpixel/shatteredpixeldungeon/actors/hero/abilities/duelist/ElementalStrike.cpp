// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.duelist.ElementalStrike (SPN v4.0.3), implementation. The header
// owns the port's scope and the per-branch seams.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/duelist/ElementalStrike.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <optional>
#include <vector>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Electricity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Freezing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/AllyBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Amok.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Bleeding.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Charm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Corruption.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Hex.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Poison.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Roots.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Terror.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KindOfWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClassArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/Bomb.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/WondrousResin.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/CursedWand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfBlastWave.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Blocking.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Blooming.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Chilling.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Crystal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Elastic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Eldritch.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Grim.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Kinetic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Lucky.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Projecting.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Shocking.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Unstable.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Vampiric.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Venomous.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Vorpal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/ConeAOE.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace abilities {
namespace duelist {

namespace {

namespace wu = spd::game::com::watabou::utils;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.duelist."
	"ElementalStrike";
const char* const kDirectedPowerTracker = "com.shatteredpixel."
                                          "shatteredpixeldungeon.actors.hero."
                                          "abilities.duelist.ElementalStrike$"
                                          "DirectedPowerTracker";
const char* const kLuckyTracker = "com.shatteredpixel.shatteredpixeldungeon."
                                  "actors.hero.abilities.duelist."
                                  "ElementalStrike$ElementalStrikeLuckyTracker";
const char* const kFurrowCounter = "com.shatteredpixel.shatteredpixeldungeon."
                                   "actors.hero.abilities.duelist."
                                   "ElementalStrike$ElementalStrikeFurrowCounter";

// Java: `w instanceof MeleeWeapon` (ElementalStrike.java:659), decided through
// Item::isInstanceOf (-fno-rtti). Every concrete melee weapon chains up to it.
const char* const kMeleeWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MeleeWeapon";

// The enchantment/curse classes activate() and the effect helpers branch on
// (Java's `ench instanceof X`).
const char* const kBlazing =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Blazing";
const char* const kChilling =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Chilling";
const char* const kKinetic =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Kinetic";
const char* const kShocking =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Shocking";
const char* const kVenomous =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Venomous";
const char* const kBlocking =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Blocking";
const char* const kBlooming =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Blooming";
const char* const kEldritch =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Eldritch";
const char* const kElastic =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Elastic";
const char* const kLucky =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Lucky";
const char* const kProjecting =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Projecting";
const char* const kUnstable =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Unstable";
const char* const kVorpal =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Vorpal";
const char* const kCorrupting =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Corrupting";
const char* const kCrystal =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Crystal";
const char* const kGrim =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.Grim";
const char* const kVampiric =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Vampiric";
const char* const kAnnoying =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Annoying";
const char* const kDisplacing =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Displacing";
const char* const kDazzling =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Dazzling";
const char* const kExplosive =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Explosive";
const char* const kFriendly =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Friendly";
const char* const kPolarized =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Polarized";
const char* const kPressurized =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Pressurized";
const char* const kSacrificial =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Sacrificial";
const char* const kWayward =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Wayward";
const char* const kWondrous =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Wondrous";

// Buffs the helpers attach or query.
const char* const kBarrier =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Barrier";
const char* const kBleeding =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bleeding";
const char* const kPoison =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Poison";
const char* const kRoots =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Roots";
const char* const kTerror =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Terror";
const char* const kCharm =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Charm";
const char* const kBlindness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
const char* const kHex =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hex";
const char* const kAmok =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Amok";
const char* const kCorruption =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Corruption";
const char* const kConservedDamage =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Kinetic$ConservedDamage";

// Blob classes the cell effects seed.
const char* const kFireName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";
const char* const kFreezingName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Freezing";
const char* const kElectricityName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Electricity";

// Java: `ch instanceof Mob` -- Hero and Mob are the only direct Char
// subclasses in the Java tree, so on a non-null Char this is "not a Hero"
// (Feint.cpp's seam).
bool isMob(Char& ch) {
	return ch.asHero() == nullptr;
}

mobs::Mob& asMob(Char& ch) {
	return static_cast<mobs::Mob&>(ch);
}

Hero& requireHero(const char* where) {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.hero is null", where);
	}
	return *Dungeon::hero;
}

levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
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

int32_t unbox(const std::optional<int32_t>& value, const char* what) {
	if (!value.has_value()) {
		spd::throwJavaException("NullPointerException",
		                        "ElementalStrike: %s is null", what);
	}
	return *value;
}

bool flagAt(const wu::BoolArray& a, int32_t i, const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)] != 0;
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

bool enchIs(const items::weapon::Weapon::Enchantment* ench,
            const char* javaName) {
	if (ench == nullptr) {
		return false;
	}
	if (ench->isInstanceOf(javaName)) {
		return true;
	}
	// Some concrete enchantments/curses (e.g. Sacrificial) do not override
	// isInstanceOf, so the base only answers for Weapon$Enchantment itself.
	// Every concrete enchantment and curse in the Java tree extends
	// Weapon.Enchantment directly -- none extends another enchantment -- so
	// Java's `ench instanceof X` on them is exactly this class-name equality.
	return std::strcmp(ench->javaClassName(), javaName) == 0;
}

// GameScene.add(Blob) is Actor.add plus the blob sprite; the actor half is
// ported and the sprite half is guarded when a scene exists (ElementalBlast's
// rule -- the headless build has none).
void addBlob(const spd::Ref<blobs::Blob>& gas) {
	Actor::add(gas);
	if (scenes::GameScene::scene != nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"ElementalStrike: GameScene::addBlobSprite is not ported "
			"(GameScene.java:1147-1152)");
	}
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

// Linker anchors: this TU names Fire/Freezing/Electricity only through the
// registry (findClass) and Blob::seed, so a static library could drop their
// .cpp.obj and their SPD_REGISTER_CLASS initializer would never run
// (ElementalBlast.cpp's pattern).
spd::Ref<blobs::Fire> (*volatile const kLinkFire)() = []() {
	return spd::makeRef<blobs::Fire>();
};
spd::Ref<blobs::Freezing> (*volatile const kLinkFreezing)() = []() {
	return spd::makeRef<blobs::Freezing>();
};
spd::Ref<blobs::Electricity> (*volatile const kLinkElectricity)() = []() {
	return spd::makeRef<blobs::Electricity>();
};

// Java: Math.min(aim.dist, maxDist) over Ballistica.dist.
int32_t coneDistance(int32_t aimDist, int32_t maxDist) {
	return aimDist < maxDist ? aimDist : maxDist;
}

// The shared `targetsHit` count of preAttackEffect/perCellEffect (:248-253,
// :307-312): ENEMY chars inside the cone.
int32_t countTargetsHit(const mechanics::ConeAOE& cone) {
	int32_t targetsHit = 0;
	for (const spd::Ref<Actor>& a : Actor::chars()) {
		Char* const ch = a->asChar();
		if (ch != nullptr && ch->alignment == Char::Alignment::ENEMY &&
		    cone.cells.contains(ch->pos)) {
			++targetsHit;
		}
	}
	return targetsHit;
}

}  // namespace

// ---------------------------------------------------------------------------
// ElementalStrike (:114-681)
// ---------------------------------------------------------------------------

// Java's instance initializer (:151-153).
ElementalStrike::ElementalStrike() {
	baseChargeUse = 25.0f;
}

// Java (:155-158).
spd::String ElementalStrike::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:160-163): the target cell is used as-is.
int32_t ElementalStrike::targetedPos(Char& user, int32_t dst) {
	(void)user;
	return dst;
}

// Java (:165-243). The MagicMissile reset loop and the sprite attack
// animation are visual-only, so the callback body runs inline exactly where
// Java queues it (ElementalBlast/WandOfBlastWave's precedent).
void ElementalStrike::activate(items::armor::ClassArmor& armor, Hero& hero,
                               int32_t target) {
	// int32_t target is Java's Integer; -1 is the port's null sentinel.
	if (target == -1) {
		return;
	}

	// Java (:171-172): armor.charge -= chargeUse(hero); Item.updateQuickslot();
	armor.charge -= chargeUse(hero);
	items::Item::updateQuickslot();

	// Java (:174-182).
	const mechanics::Ballistica aim(hero.pos, target,
	                                mechanics::Ballistica::WONT_STOP);
	const int32_t maxDist =
		4 + hero.pointsInTalent(Talent::ELEMENTAL_REACH);
	const int32_t dist = coneDistance(aim.dist, maxDist);
	mechanics::ConeAOE cone(
	    aim, static_cast<float>(dist),
	    65.0f + 10.0f * static_cast<float>(
	                      hero.pointsInTalent(Talent::ELEMENTAL_REACH)),
	    mechanics::Ballistica::STOP_SOLID | mechanics::Ballistica::STOP_TARGET);

	// Java (:184-192): the equipped MeleeWeapon's enchantment (nullable).
	const spd::Ref<items::KindOfWeapon> w = hero.belongings.weapon();
	items::weapon::Weapon::Enchantment* enchantment = nullptr;
	if (w != nullptr && w->isInstanceOf(kMeleeWeapon)) {
		enchantment =
			static_cast<items::weapon::melee::MeleeWeapon&>(*w)
				.enchantment.get();
	}

	// Java (:194-202): the effectTypes map only picks MagicMissile visuals;
	// MagicMissile is unported, so the reset loop is skipped.

	// Java (:205): hero.sprite.attack(target, callback). The sprite is a
	// visual seam; hero.busy() (:241) runs before the callback in Java, so it
	// runs before the inlined body here.
	hero.busy();

	// The callback body (:207-237).
	Char* enemy = Actor::findChar(target);
	if (enemy != nullptr) {
		if (hero.isCharmedBy(*enemy)) {
			enemy = nullptr;
		} else if (enemy->alignment == hero.alignment) {
			enemy = nullptr;
		} else if (!hero.canAttack(enemy)) {
			enemy = nullptr;
		}
	}

	preAttackEffect(cone, hero, enchantment);

	if (enemy != nullptr) {
		// Java: AttackIndicator.target(enemy); oldEnemyPos = enemy.pos;
		//       if (hero.attack(enemy, 1, 0, Char.INFINITE_ACCURACY))
		//           Sample.INSTANCE.play(Assets.Sounds.HIT_STRONG);
		oldEnemyPos = enemy->pos;
		if (hero.attack(enemy, 1.0f, 0.0f,
		                static_cast<float>(Char::INFINITE_ACCURACY))) {
			// The HIT_STRONG sample is audio-only (unported).
		}
	}

	perCellEffect(cone, enchantment);

	perCharEffect(cone, hero, enemy, enchantment);

	// Java (:235-236).
	buffs::Invisibility::dispel();
	hero.spendAndNext(hero.attackDelay());

	// Java (:240): Sample.INSTANCE.play(Assets.Sounds.CHARGEUP); -- audio.
}

// Java (:246-292): effects that trigger before the attack.
void ElementalStrike::preAttackEffect(mechanics::ConeAOE& cone, Hero& hero,
                                     items::weapon::Weapon::Enchantment* ench) {
	const int32_t targetsHit = countTargetsHit(cone);

	// Java (:255-258).
	if (hero.hasTalent(Talent::DIRECTED_POWER)) {
		const float enchBoost =
			0.30f * static_cast<float>(targetsHit) *
			static_cast<float>(hero.pointsInTalent(Talent::DIRECTED_POWER));
		buffs::Buff::affect<DirectedPowerTracker>(
			charRef(hero, "ElementalStrike::preAttackEffect"),
			kDirectedPowerTracker)
			->enchBoost = enchBoost;
	}

	// Java (:260).
	const float powerMulti =
		1.0f + 0.30f * static_cast<float>(
		                  requireHero("ElementalStrike::preAttackEffect")
		                      .pointsInTalent(Talent::STRIKING_FORCE));

	// *** Kinetic *** (:262-267).
	if (enchIs(ench, kKinetic)) {
		const spd::Ref<buffs::Buff> conserved = hero.buff(kConservedDamage);
		if (conserved != nullptr) {
			storedKineticDamage =
				std::static_pointer_cast<items::weapon::enchantments::
				                            Kinetic::ConservedDamage>(conserved)
					->damageBonus();
		}

		// *** Blocking *** (:268-275).
	} else if (enchIs(ench, kBlocking)) {
		if (targetsHit > 0) {
			// Java: int shield = Math.round(Math.round(6f*targetsHit*
			//                             powerMulti)); setShield(Math.round(
			//                             6f*targetsHit*powerMulti));
			// The outer Math.round(int) is the identity for in-range values.
			const int32_t shield = spd::Math::round(
				6.0f * static_cast<float>(targetsHit) * powerMulti);
			buffs::Buff::affect<buffs::Barrier>(
				charRef(hero, "ElementalStrike::preAttackEffect"),
				kBarrier)
				->setShield(shield);
			// Java: hero.sprite.showStatusWithIcon(POSITIVE, shield,
			// FloatingText.SHIELDING) -- sprite UI.

			// *** Vampiric *** (:276-286).
		}
	} else if (enchIs(ench, kVampiric)) {
		if (targetsHit > 0) {
			int32_t heal = spd::Math::round(
				2.5f * static_cast<float>(targetsHit) * powerMulti);
			heal = spd::Math::min(heal, hero.HT - hero.HP);
			if (heal > 0) {
				hero.HP += heal;
				// Java: hero.sprite.showStatusWithIcon(POSITIVE, heal,
				// FloatingText.HEALING) -- sprite UI.
			}

			// *** Sacrificial *** (:287-290).
		}
	} else if (enchIs(ench, kSacrificial)) {
		buffs::Buff::affect<buffs::Bleeding>(
			charRef(hero, "ElementalStrike::preAttackEffect"), kBleeding)
			->set(10.0f * powerMulti);
	}
}

// Java (:305-380): effects that affect the cells of the environment.
void ElementalStrike::perCellEffect(mechanics::ConeAOE& cone,
                                   items::weapon::Weapon::Enchantment* ench) {
	// Keep the blob registrations linked in (see the anchors above).
	(void)kLinkFire;
	(void)kLinkFreezing;
	(void)kLinkElectricity;

	const int32_t targetsHit = countTargetsHit(cone);

	// Java (:314).
	const float powerMulti =
		1.0f + 0.30f * static_cast<float>(
		                  requireHero("ElementalStrike::perCellEffect")
		                      .pointsInTalent(Talent::STRIKING_FORCE));

	// *** Blazing *** (:316-321).
	if (enchIs(ench, kBlazing)) {
		for (const int32_t cell : cone.cells) {
			addBlob(blobs::Blob::seed(
				cell, spd::Math::round(8.0f * powerMulti),
				requireRegistered(kFireName, "ElementalStrike::perCellEffect")));
		}

		// *** Chilling *** (:322-326).
	} else if (enchIs(ench, kChilling)) {
		for (const int32_t cell : cone.cells) {
			addBlob(blobs::Blob::seed(
				cell, spd::Math::round(8.0f * powerMulti),
				requireRegistered(kFreezingName,
				                  "ElementalStrike::perCellEffect")));
		}

		// *** Shocking *** (:328-332).
	} else if (enchIs(ench, kShocking)) {
		for (const int32_t cell : cone.cells) {
			addBlob(blobs::Blob::seed(
				cell, spd::Math::round(8.0f * powerMulti),
				requireRegistered(kElectricityName,
				                  "ElementalStrike::perCellEffect")));
		}

		// *** Blooming *** (:334-369).
	} else if (enchIs(ench, kBlooming)) {
		std::vector<int32_t> cells(cone.cells.begin(), cone.cells.end());
		wu::Random::shuffle(cells);
		int32_t grassToPlace = spd::Math::round(8.0f * powerMulti);

		// start spawning furrowed grass if exp is not being gained
		// each hero level is worth 20 normal uses, but just 5 if no enemies
		// are present, cap of 40/10 uses.
		int32_t highGrassType = levels::Terrain::HIGH_GRASS;
		Hero& hero = requireHero("ElementalStrike::perCellEffect");
		const spd::Ref<Char> heroRef =
			charRef(hero, "ElementalStrike::perCellEffect");
		if (buffs::Buff::affect<ElementalStrikeFurrowCounter>(heroRef,
		                                                      kFurrowCounter)
		        ->count() >= 40) {
			highGrassType = levels::Terrain::FURROWED_GRASS;
		} else {
			if (hero.visibleEnemies() == 0 && targetsHit == 0) {
				buffs::Buff::count<ElementalStrikeFurrowCounter>(
					heroRef, kFurrowCounter, 4.0f);
			} else {
				buffs::Buff::count<ElementalStrikeFurrowCounter>(
					heroRef, kFurrowCounter, 1.0f);
			}
		}

		levels::Level& level = requireLevel("ElementalStrike::perCellEffect");
		for (const int32_t cell : cells) {
			const int32_t terr =
				terrainAt(level, cell, "ElementalStrike::perCellEffect");
			if (terr == levels::Terrain::EMPTY ||
			    terr == levels::Terrain::EMBERS ||
			    terr == levels::Terrain::EMPTY_DECO ||
			    terr == levels::Terrain::GRASS) {
				if (grassToPlace > 0 &&
				    !Char::hasProp(Actor::findChar(cell),
				                   Char::Property::IMMOVABLE) &&
				    level.plants.get(cell) == nullptr) {
					levels::Level::set(cell, highGrassType);
					--grassToPlace;
				} else {
					levels::Level::set(cell, levels::Terrain::GRASS);
				}
				scenes::GameScene::updateMap(cell);
			}
		}
		Dungeon::observe();

		// *** Pressurized *** (:371-379).
	} else if (enchIs(ench, kPressurized)) {
		levels::Level& level = requireLevel("ElementalStrike::perCellEffect");
		for (const int32_t cell : cone.cells) {
			if (wu::Random::Float() < powerMulti / 2.0f) {
				// Java: Splash.at(cell, 0x5bc1e3, 5) -- visual effect.
				level.setCellToWater(true, cell);
			}
		}
	}
}

// Java (:385-652): effects that affect the characters within the cone AOE.
void ElementalStrike::perCharEffect(mechanics::ConeAOE& cone, Hero& hero,
                                   Char* primaryTarget,
                                   items::weapon::Weapon::Enchantment* ench) {
	// Java (:387).
	const float powerMulti =
		1.0f + 0.30f * static_cast<float>(
		                  requireHero("ElementalStrike::perCharEffect")
		                      .pointsInTalent(Talent::STRIKING_FORCE));

	// Java (:389-395).
	spd::ArrayList<Char*> affected;
	for (const spd::Ref<Actor>& a : Actor::chars()) {
		Char* const ch = a->asChar();
		if (ch != nullptr && ch->alignment != Char::Alignment::ALLY &&
		    cone.cells.contains(ch->pos)) {
			affected.add(ch);
		}
	}

	// *** no enchantment *** (:397-401).
	if (ench == nullptr) {
		for (Char* ch : affected) {
			ch->damage(spd::Math::round(powerMulti * static_cast<float>(
			                                        Hero::heroDamageIntRange(
			                                            6, 12))),
			           Char::DamageSource(kName));
		}

		// *** Kinetic *** (:403-416).
	} else if (enchIs(ench, kKinetic)) {
		if (storedKineticDamage > 0) {
			for (Char* ch : affected) {
				if (ch != primaryTarget) {
					ch->damage(spd::Math::round(
					                   static_cast<float>(storedKineticDamage) *
					                       0.4f * powerMulti),
					           Char::DamageSource(ench->javaClassName()));
				}
			}
			storedKineticDamage = 0;
		}
		// clear stored damage if there was no primary target
		if (primaryTarget == nullptr &&
		    hero.buff(kConservedDamage) != nullptr) {
			hero.buff(kConservedDamage)->detach();
		}

		// *** Venomous *** (:418-430).
	} else if (enchIs(ench, kVenomous)) {
		for (Char* ch : affected) {
			if (ch != primaryTarget) {
				spd::Ref<buffs::Poison> p =
					std::static_pointer_cast<buffs::Poison>(
						ch->buff(kPoison));
				if (p == nullptr) {
					p = buffs::Buff::affect<buffs::Poison>(
						charRef(*ch, "ElementalStrike::perCharEffect"),
						kPoison);
					p->delay(3.0f);
				}
				// 22 total damage at base
				p->extend(powerMulti * 10.0f);
			}
		}

		// *** Blooming *** (:432-436).
	} else if (enchIs(ench, kBlooming)) {
		for (Char* ch : affected) {
			buffs::Buff::affect<buffs::Roots>(
				charRef(*ch, "ElementalStrike::perCharEffect"), kRoots,
				static_cast<float>(spd::Math::round(6.0f * powerMulti)));
		}

		// *** Elastic *** (:438-460).
	} else if (enchIs(ench, kElastic)) {
		levels::Level& level = requireLevel("ElementalStrike::perCharEffect");
		// sorts affected from furthest to closest (Java's comparator is the
		// distance difference; ascending here is closest first, exactly what
		// the Java expression does).
		affected.sort([&level, &hero](Char* a, Char* b) {
			return level.distance(hero.pos, a->pos) <
			       level.distance(hero.pos, b->pos);
		});

		for (Char* ch : affected) {
			if (ch == primaryTarget && oldEnemyPos != primaryTarget->pos) {
				continue;
			}
			const mechanics::Ballistica aim(hero.pos, ch->pos,
			                                mechanics::Ballistica::WONT_STOP);
			const int32_t knockback = spd::Math::round(5.0f * powerMulti);
			items::wands::WandOfBlastWave::throwChar(
				*ch,
				mechanics::Ballistica(
					ch->pos, unbox(aim.collisionPos, "aim.collisionPos"),
					mechanics::Ballistica::MAGIC_BOLT),
				knockback, true, true, this);
		}

		// *** Eldritch *** (:462-466).
	} else if (enchIs(ench, kEldritch)) {
		for (Char* ch : affected) {
			buffs::Buff::affect<buffs::Terror>(
				charRef(*ch, "ElementalStrike::perCharEffect"), kTerror,
				powerMulti * 10.0f)
				->object = hero.id();
		}

		// *** Lucky *** (:468-478).
	} else if (enchIs(ench, kLucky)) {
		for (Char* ch : affected) {
			if (ch->alignment == Char::Alignment::ENEMY &&
			    wu::Random::Float() < 0.125f * powerMulti &&
			    ch->buff(kLuckyTracker) == nullptr) {
				// Java: Dungeon.level.drop(Lucky.genLoot(), ch.pos)
				//           .sprite.drop(); Lucky.showFlare(ch.sprite);
				// genLoot() still refuses: RingOfWealth's drop tables are
				// file-local (see Lucky.h), so the drop and the flare are
				// unreachable until they are exposed.
				items::weapon::enchantments::Lucky::genLoot();
				buffs::Buff::affect<ElementalStrikeLuckyTracker>(
					charRef(*ch, "ElementalStrike::perCharEffect"),
					kLuckyTracker);
			}
		}

		// *** Projecting *** (:480-486).
	} else if (enchIs(ench, kProjecting)) {
		for (Char* ch : affected) {
			if (ch != primaryTarget) {
				ch->damage(spd::Math::round(
					               static_cast<float>(hero.damageRoll()) *
					               0.3f * powerMulti),
				           Char::DamageSource(ench->javaClassName()));
			}
		}

		// *** Unstable *** (:488-497).
	} else if (enchIs(ench, kUnstable)) {
		const spd::Ref<items::KindOfWeapon> w = hero.belongings.weapon();
		if (w != nullptr &&
		    w->isInstanceOf(
		        "com.shatteredpixel.shatteredpixeldungeon.items.weapon."
		        "Weapon")) {
			items::weapon::Weapon& weapon =
				static_cast<items::weapon::Weapon&>(*w);
			for (Char* ch : affected) {
				if (ch != primaryTarget) {
					ench->proc(weapon, hero, *ch,
					           weapon.damageRoll(&hero));
				}
			}
		}

		// *** Vorpal *** (:499-505).
	} else if (enchIs(ench, kVorpal)) {
		for (Char* ch : affected) {
			if (ch != primaryTarget) {
				buffs::Buff::affect<buffs::Bleeding>(
					charRef(*ch, "ElementalStrike::perCharEffect"),
					kBleeding)
					->set(powerMulti * 10.0f);
			}
		}

		// *** Corrupting *** (:507-522).
	} else if (enchIs(ench, kCorrupting)) {
		for (Char* ch : affected) {
			if (ch != primaryTarget &&
			    !ch->isImmune(Char::DamageSource(kCorruption)) &&
			    ch->buff(kCorruption) == nullptr && isMob(*ch) &&
			    ch->isAlive()) {
				const float hpMissing =
					1.0f - static_cast<float>(ch->HP) /
					           static_cast<float>(ch->HT);
				const float chance = 0.05f + 0.2f * hpMissing;  // 5-25%
				if (wu::Random::Float() < chance * powerMulti) {
					buffs::Corruption::corruptionHeal(*ch);
					buffs::AllyBuff::affectAndLoot(asMob(*ch), hero,
					                              kCorruption);
				}
			}
		}

		// *** Crystal *** (:524-531).
	} else if (enchIs(ench, kCrystal)) {
		for (Char* ch : affected) {
			if (ch != primaryTarget) {
				ch->damage(spd::Math::round(
					               powerMulti * static_cast<float>(
					                                Hero::heroDamageIntRange(
					                                    10, 20))),
				           Char::DamageSource(kName));
				// Java: ((Crystal)ench).repair(null, false, 4f*powerMulti);
				// Crystal is the exact class the branch tested (-fno-rtti
				// isInstanceOf), so the downcast is Java's checked cast.
				static_cast<items::weapon::enchantments::Crystal*>(ench)
					->repair(nullptr, false, 4.0f * powerMulti);
			}
		}

		// *** Grim *** (:533-544).
	} else if (enchIs(ench, kGrim)) {
		for (Char* ch : affected) {
			if (ch != primaryTarget) {
				const float hpMissing =
					1.0f - static_cast<float>(ch->HP) /
					           static_cast<float>(ch->HT);
				const float chance = 0.06f + 0.24f * hpMissing;  // 6-30%
				if (wu::Random::Float() < chance * powerMulti) {
					ch->damage(ch->HP, Char::DamageSource(kGrim));
					// Java: ch.sprite.emitter().burst(ShadowParticle.UP, 5)
					// -- sprite effect.
				}
			}
		}

		// *** Annoying *** (:546-553).
	} else if (enchIs(ench, kAnnoying)) {
		for (Char* ch : affected) {
			if (wu::Random::Float() < 0.2f * powerMulti) {
				// TODO totally should add a bit of dialogue here
				buffs::Buff::affect<buffs::Amok>(
					charRef(*ch, "ElementalStrike::perCharEffect"), kAmok,
					6.0f);
			}
		}

		// *** Displacing *** (:555-570).
	} else if (enchIs(ench, kDisplacing)) {
		for (Char* ch : affected) {
			if (wu::Random::Float() < 0.5f * powerMulti) {
				const int32_t oldpos = ch->pos;
				if (items::scrolls::ScrollOfTeleportation::teleportChar(
				        *ch)) {
					if (flagAt(
					        requireLevel("ElementalStrike::perCharEffect")
					            .heroFOV,
					        oldpos,
					        "ElementalStrike::perCharEffect")) {
						// Java: CellEmitter.get(oldpos).start(
						//     Speck.factory(Speck.LIGHT), 0.2f, 3) -- VFX.
					}
					if (isMob(*ch) &&
					    asMob(*ch).state == asMob(*ch).HUNTING) {
						asMob(*ch).state = asMob(*ch).WANDERING;
					}
				}
			}
		}

		// *** Dazzling *** (:572-578).
	} else if (enchIs(ench, kDazzling)) {
		for (Char* ch : affected) {
			if (wu::Random::Float() < 0.5f * powerMulti) {
				buffs::Buff::affect<buffs::Blindness>(
					charRef(*ch, "ElementalStrike::perCharEffect"),
					kBlindness, 6.0f);
			}
		}

		// *** Explosive *** (:580-585).
	} else if (enchIs(ench, kExplosive)) {
		if (wu::Random::Float() < 0.5f * powerMulti) {
			Char* const* const slot = wu::Random::element(affected.vec());
			if (slot != nullptr) {
				Char* const exploding = *slot;
				spd::makeRef<items::bombs::Bomb::ConjuredBomb>()->explode(
					exploding->pos);
			}
		}

		// *** Sacrificial *** (:587-591).
	} else if (enchIs(ench, kSacrificial)) {
		for (Char* ch : affected) {
			buffs::Buff::affect<buffs::Bleeding>(
				charRef(*ch, "ElementalStrike::perCharEffect"), kBleeding)
				->set(12.0f * powerMulti);
		}

		// *** Wayward *** (:593-599).
	} else if (enchIs(ench, kWayward)) {
		for (Char* ch : affected) {
			if (wu::Random::Float() < 0.5f * powerMulti) {
				buffs::Buff::affect<buffs::Hex>(
					charRef(*ch, "ElementalStrike::perCharEffect"), kHex,
					6.0f);
			}
		}

		// *** Polarized *** (:601-607).
	} else if (enchIs(ench, kPolarized)) {
		for (Char* ch : affected) {
			if (wu::Random::Float() < 0.5f * powerMulti) {
				ch->damage(Hero::heroDamageIntRange(24, 36),
				           Char::DamageSource(kName));
			}
		}

		// *** Friendly *** (:609-615).
	} else if (enchIs(ench, kFriendly)) {
		for (Char* ch : affected) {
			if (wu::Random::Float() < 0.5f * powerMulti) {
				buffs::Buff::affect<buffs::Charm>(
					charRef(*ch, "ElementalStrike::perCharEffect"), kCharm,
					6.0f)
					->object = hero.id();
			}
		}

		// *** Wondrous *** (:617-626).
	} else if (enchIs(ench, kWondrous)) {
		const bool positiveOnly =
			wu::Random::Float() <
			items::trinkets::WondrousResin::positiveCurseEffectChance();
		for (Char* ch : affected) {
			if (wu::Random::Float() < powerMulti / 2.0f) {
				const mechanics::Ballistica aim(
					hero.pos, ch->pos, mechanics::Ballistica::STOP_TARGET);
				// Java: ch.sprite.emitter().burst(RainbowParticle.BURST, 25)
				// -- sprite effect.
				items::wands::CursedWand::randomValidEffect(
					nullptr, &hero, aim, positiveOnly)
					.effect(nullptr, &hero, aim, positiveOnly);
			}
		}

		// *** Pressurized *** (:628-650).
	} else if (enchIs(ench, kPressurized)) {
		levels::Level& level = requireLevel("ElementalStrike::perCharEffect");
		// sorts affected from furthest to closest (see the Elastic note).
		affected.sort([&level, &hero](Char* a, Char* b) {
			return level.distance(hero.pos, a->pos) <
			       level.distance(hero.pos, b->pos);
		});

		for (Char* ch : affected) {
			if (ch == primaryTarget && oldEnemyPos != primaryTarget->pos) {
				continue;
			}
			const mechanics::Ballistica aim(hero.pos, ch->pos,
			                                mechanics::Ballistica::WONT_STOP);
			const int32_t knockback = spd::Math::round(2.0f * powerMulti);
			items::wands::WandOfBlastWave::throwChar(
				*ch,
				mechanics::Ballistica(
					ch->pos, unbox(aim.collisionPos, "aim.collisionPos"),
					mechanics::Ballistica::MAGIC_BOLT),
				knockback, true, true, this);
		}
	}
}

// Java (:654-669): the description, the equipped enchantment's own elemental
// strike text when in a game scene, and the charge cost.
spd::String ElementalStrike::desc() {
	spd::String desc = messages::Messages::get(messageClass(), "desc");

	// Java: Game.scene() instanceof GameScene. -fno-rtti has no downcast;
	// GameScene::scene is the active GameScene instance (set in create(),
	// cleared in destroy()), so a non-null value is exactly that test.
	if (scenes::GameScene::scene != nullptr) {
		if (Dungeon::hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"ElementalStrike::desc: Dungeon.hero is null (Java NPEs at "
				"Dungeon.hero.belongings, ElementalStrike.java:658)");
		}
		const spd::Ref<items::KindOfWeapon> w =
			Dungeon::hero->belongings.weapon();
		if (w != nullptr && w->isInstanceOf(kMeleeWeapon)) {
			items::weapon::melee::MeleeWeapon* const mw =
				static_cast<items::weapon::melee::MeleeWeapon*>(w.get());
			if (mw->enchantment != nullptr) {
				desc = desc + "\n\n" +
				       messages::Messages::get(
					           mw->enchantment->messageClass(),
					           "elestrike_desc");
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
	       messages::Messages::get(
	           messageClass(), "cost",
	           static_cast<int32_t>(spd::Math::toInt(baseChargeUse)));
	return desc;
}

// Java (:676-679), declaration order.
std::vector<Talent> ElementalStrike::talents() {
	return {Talent::ELEMENTAL_REACH, Talent::STRIKING_FORCE,
	        Talent::DIRECTED_POWER, Talent::HEROIC_ENERGY};
}

// Java (:671-674): HeroIcon.ELEMENTAL_STRIKE.
int32_t ElementalStrike::icon() {
	return ui::HeroIcon::ELEMENTAL_STRIKE;
}

const messages::MessageClass* ElementalStrike::messageClass() const {
	static const messages::MessageClass kChain{
		kName, ArmorAbility::messageClass()};
	return &kChain;
}

const char* ElementalStrike::javaClassName() const {
	return kName;
}

// ---------------------------------------------------------------------------
// ElementalStrike$DirectedPowerTracker (:294-296)
// ---------------------------------------------------------------------------

const char* DirectedPowerTracker::javaClassName() const {
	return kDirectedPowerTracker;
}

bool DirectedPowerTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kDirectedPowerTracker) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* DirectedPowerTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kDirectedPowerTracker, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// ElementalStrike$ElementalStrikeLuckyTracker (:298)
// ---------------------------------------------------------------------------

const char* ElementalStrikeLuckyTracker::javaClassName() const {
	return kLuckyTracker;
}

bool ElementalStrikeLuckyTracker::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kLuckyTracker) == 0 ||
	       buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* ElementalStrikeLuckyTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kLuckyTracker, buffs::Buff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// ElementalStrike$ElementalStrikeFurrowCounter (:302)
// ---------------------------------------------------------------------------

// Java's instance initializer: { revivePersists = true; }.
ElementalStrikeFurrowCounter::ElementalStrikeFurrowCounter() {
	revivePersists = true;
}

const char* ElementalStrikeFurrowCounter::javaClassName() const {
	return kFurrowCounter;
}

bool ElementalStrikeFurrowCounter::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kFurrowCounter) == 0 ||
	       buffs::CounterBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* ElementalStrikeFurrowCounter::messageClass() const {
	static const messages::MessageClass kChain{
		kFurrowCounter, buffs::CounterBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// Registry: the ability and its nested helpers, under their JVM binary names.
// ---------------------------------------------------------------------------

namespace {

const bool kRegisteredElementalStrike = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.duelist."
	"ElementalStrike",
	ElementalStrike);
const bool kRegisteredDirectedPowerTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.duelist."
	"ElementalStrike$DirectedPowerTracker",
	DirectedPowerTracker);
const bool kRegisteredLuckyTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.duelist."
	"ElementalStrike$ElementalStrikeLuckyTracker",
	ElementalStrikeLuckyTracker);
const bool kRegisteredFurrowCounter = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.duelist."
	"ElementalStrike$ElementalStrikeFurrowCounter",
	ElementalStrikeFurrowCounter);

}  // namespace

}  // namespace duelist
}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
