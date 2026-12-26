// SPD-MCU -- port of ...items.weapon.enchantments.Crystal, implementation.
// Crystal.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Crystal.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Regeneration.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/EnchantmentProc.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/WornShortsword.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/utils/GameMath.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace enchantments {

using spd::game::com::watabou::utils::GameMath;
using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Crystal";
const char* const kRepair =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Crystal$CrystalRepair";
const char* const kWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon";
const char* const kMeleeWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"MeleeWeapon";
const char* const kMissileWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"MissileWeapon";
const char* const kGhostHero =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.DriedRose$"
	"GhostHero";

const char* const DURABILITY = "durability";
const char* const VISUAL_DUR = "visual_dur";
const char* const THROWN_WEP = "thrown_wep";

// Static-archive linkage anchors (GrippingTrap.cpp's kLinkCripple pattern):
// the two weapon families are only named by dotted string above. Both bases
// are abstract in Java, so the anchor constructs a concrete subclass; linking
// it pulls the base's object file in.
spd::Ref<items::Item> (*volatile const kLinkMissileWeapon)() = []() {
	return spd::Ref<items::Item>(
		spd::makeRef<missiles::MissileWeapon::PlaceHolder>());
};
spd::Ref<items::Item> (*volatile const kLinkMeleeWeapon)() = []() {
	return spd::Ref<items::Item>(spd::makeRef<melee::WornShortsword>());
};

bool isGhostHero(const actors::Char& ch) {
	return std::strcmp(ch.javaClassName(), kGhostHero) == 0;
}

}  // namespace

// Java (:55-113).
int Crystal::proc(Weapon& weapon, actors::Char& attacker,
                  actors::Char& defender, int damage) {
	// Java: attacker == Dungeon.hero || attacker instanceof GhostHero (:56).
	const bool hero =
		Dungeon::hero != nullptr && attacker.asHero() != nullptr &&
		Dungeon::hero.get() == attacker.asHero();
	if (hero || isGhostHero(attacker)) {
		if (weapon.isInstanceOf(kMissileWeapon)) {
			// We piggyback on thrown weapon durability, don't change our own
			// (:57-58).
			setThrownWep();
		} else {
			thrownWeapon = false;
			// Lasts for an average of 50 attacks at normal speed at +0,
			// scaling down to 30 attacks at +6 (except spirit bow, which is
			// always 50) (:61-66).
			float avgUses = 50.0f;
			if (weapon.isInstanceOf(kMeleeWeapon)) {
				avgUses -= spd::Math::min(
					20.0f, 20.0f * static_cast<float>(weapon.buffedLvl()) /
					           6.0f);
			}
			durability -= Random::NormalFloat(0.5f, 1.5f) *
			              (100.0f / avgUses) *
			              weapon.delayFactor(&attacker);

			// The heuristic lags by up to 10 points while self-repairing
			// (:71-72).
			const float prevHeuristicDur = visualDurability;
			visualDurability =
				GameMath::gate(durability - 10.0f, visualDurability,
			                   durability);

			if (prevHeuristicDur > 50.0f && visualDurability <= 50.0f) {
				if (attacker.asHero() != nullptr) {
					utils::GLog::w(
						messages::Messages::get(messageClass(), "alert_flawed"));
				} else if (isGhostHero(attacker)) {
					utils::GLog::w(messages::Messages::get(
						messageClass(), "alert_flawed_ghost"));
				}
			} else if (prevHeuristicDur > 10.0f &&
			           visualDurability <= 10.0f) {
				// Cannot go from flawed to shattered (:79-89).
				durability = spd::Math::max(durability, 1.0f);
				visualDurability = spd::Math::max(visualDurability, 1.0f);

				// Java: Sample.INSTANCE.play(Assets.Sounds.SHATTER);
				//       Splash.at(attacker.pos, 0x0088FF, 5);
				if (attacker.asHero() != nullptr) {
					utils::GLog::n(messages::Messages::get(
						messageClass(), "alert_cracked"));
				} else if (isGhostHero(attacker)) {
					utils::GLog::n(messages::Messages::get(
						messageClass(), "alert_cracked_ghost"));
				}
			} else if (visualDurability <= 0.0f) {
				// Java: Sample/Splash (:90-97).
				weapon.enchant(spd::Ref<Weapon::Enchantment>());
				if (attacker.asHero() != nullptr) {
					utils::GLog::n(messages::Messages::get(
						messageClass(), "alert_shattered"));
				} else if (isGhostHero(attacker)) {
					utils::GLog::n(messages::Messages::get(
						messageClass(), "alert_shattered_ghost"));
				}
			}
		}
	}

	// Java (:100-106).
	if (attacker.asHero() != nullptr) {
		actors::buffs::Buff::affect<CrystalRepair>(refOf(attacker),
		                                          kRepair);
	} else if (isGhostHero(attacker)) {
		// Java: Buff.affect(Dungeon.hero, CrystalRepair.class).
		if (Dungeon::hero != nullptr) {
			actors::buffs::Buff::affect<CrystalRepair>(
				static_cast<actors::Char*>(Dungeon::hero.get())
					->shared_from_this(),
				kRepair);
		}
	}

	const int magicDmg = static_cast<int>(spd::Math::ceil(
		static_cast<float>(damage) * 0.33f *
		enchantProcChanceMultiplier(attacker)));
	// Java passes `this` as the damage source; DamageSource models it by the
	// class's dotted name (the -fno-rtti `src instanceof Crystal`).
	defender.damage(magicDmg, actors::Char::DamageSource(javaClassName()));

	// Linker anchors, not calls: see kLinkMissileWeapon/kLinkMeleeWeapon.
	(void)kLinkMissileWeapon;
	(void)kLinkMeleeWeapon;

	return damage;
}

// Java (:115-117).
void Crystal::setThrownWep() {
	thrownWeapon = true;
}

// Java (:119-121).
void Crystal::setDurability(float amount) {
	durability = amount;
	visualDurability = amount;
}

// Java (:123-171).
void Crystal::repair(Weapon& w, bool inRose, float amount) {
	if (w.isInstanceOf(kMissileWeapon)) {
		// Crystal thrown weapons repair more slowly (:125-126).
		amount /= 2.0f;
		missiles::MissileWeapon& mw =
			static_cast<missiles::MissileWeapon&>(w);
		if (mw.durabilityLeft() < 100.0f) {
			mw.repair(amount);
			if (mw.durabilityLeft() == 100.0f) {
				utils::GLog::p(
					messages::Messages::get(messageClass(), "alert_fixed"));
			}
		}
	} else {
		repairDurability(inRose, amount);
	}
	// Java: Item.updateQuickslot(); (:169)
	Item::updateQuickslot();
}

// Java's null argument: `null instanceof MissileWeapon` is false, so Java's
// single repair() method runs its else branch.
void Crystal::repair(std::nullptr_t, bool inRose, float amount) {
	repairDurability(inRose, amount);
	// Java: Item.updateQuickslot(); (:169)
	Item::updateQuickslot();
}

// Java (:136-165): the non-missile durability repair.
void Crystal::repairDurability(bool inRose, float amount) {
	durability = spd::Math::min(100.0f, durability + amount);
	const float prevHeuristicDur = visualDurability;
	visualDurability = spd::Math::max(visualDurability, durability - 10.0f);

	if (durability == 100.0f) {
		if (visualDurability == 90.0f) {
			utils::GLog::p(messages::Messages::get(
				messageClass(),
				!inRose ? "alert_fixed" : "alert_fixed_ghost"));
		}
		visualDurability = 100.0f;
	} else if (prevHeuristicDur < 50.0f && visualDurability >= 50.0f) {
		utils::GLog::p(messages::Messages::get(
			messageClass(),
			!inRose ? "alert_noflaw" : "alert_noflaw_ghost"));
	} else if (prevHeuristicDur < 10.0f && visualDurability >= 10.0f) {
		utils::GLog::p(messages::Messages::get(
			messageClass(),
			!inRose ? "alert_nocrack" : "alert_nocrack_ghost"));
	}
}

// Java (:183-195).
spd::String Crystal::desc() {
	spd::String desc = Weapon::Enchantment::desc();
	if (thrownWeapon) {
		desc = desc + " " +
		       messages::Messages::get(messageClass(), "desc_thrown");
	} else if (visualDurability == 100.0f) {
		desc = desc + " " +
		       messages::Messages::get(messageClass(), "desc_perfect");
	} else if (visualDurability > 50.0f) {
		desc = desc + " " +
		       messages::Messages::get(messageClass(), "desc_fine");
	} else if (visualDurability > 10.0f) {
		desc = desc + " " +
		       messages::Messages::get(messageClass(), "desc_flawed");
	} else {
		desc = desc + " _" +
		       messages::Messages::get(messageClass(), "desc_cracked") + "_";
	}
	return desc;
}

// Java (:197-213).
void Crystal::storeInBundle(spd::Bundle& bundle) const {
	bundle.putFloat(DURABILITY, durability);
	bundle.putFloat(VISUAL_DUR, visualDurability);
	bundle.putBool(THROWN_WEP, thrownWeapon);
}

void Crystal::restoreFromBundle(spd::Bundle& bundle) {
	durability = bundle.getFloat(DURABILITY);
	visualDurability = bundle.getFloat(VISUAL_DUR);
	thrownWeapon = bundle.getBoolean(THROWN_WEP);
}

const char* Crystal::javaClassName() const {
	return kName;
}

bool Crystal::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Weapon::Enchantment::isInstanceOf(javaClassName);
}

const messages::MessageClass* Crystal::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Weapon::Enchantment::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// CrystalRepair (:215-240).
// ---------------------------------------------------------------------------

Crystal::CrystalRepair::CrystalRepair() {
	// Java's instance initializer: { revivePersists = true; } (:217-220)
	revivePersists = true;
}

// Java (:222-238).
bool Crystal::CrystalRepair::act() {
	if (actors::buffs::Regeneration::regenOn()) {
		actors::hero::Hero* const hero = target->asHero();
		if (hero != nullptr) {
			// Java: for (Weapon w : hero.belongings.getAllItems(Weapon.class))
			//           if (w.enchantment instanceof Crystal)
			//               ((Crystal)w.enchantment).repair(w, false, 0.2f);
			// getAllItems(Class) is Belongings' filtered iterator; the filter
			// is the dotted-name isInstanceOf here (-fno-rtti).
			for (actors::hero::Belongings::ItemIterator it =
			         hero->belongings.iterator();
			     it.hasNext();) {
				const spd::Ref<Item> item = it.next();
				if (item == nullptr || !item->isInstanceOf(kWeapon)) {
					continue;
				}
				Weapon& w = *static_cast<Weapon*>(item.get());
				if (w.enchantment != nullptr &&
				    w.enchantment->isInstanceOf(kName)) {
					static_cast<Crystal*>(w.enchantment.get())
						->repair(w, false, 0.2f);
				}
			}

			// Java: DriedRose rose = hero.belongings.getItem(DriedRose.class);
			//       if (rose != null && rose.ghostWeapon() != null && ...)
			//           repair(rose.ghostWeapon(), true, 0.2f);
			// DriedRose is not ported, so no item can be one: the whole
			// branch has no reachable state.
		}
	}

	spend(TICK);
	return true;
}

const char* Crystal::CrystalRepair::javaClassName() const {
	return kRepair;
}

bool Crystal::CrystalRepair::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kRepair) == 0 ||
	       actors::buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Crystal::CrystalRepair::messageClass() const {
	static const messages::MessageClass kChain{
		kRepair, actors::buffs::Buff::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Crystal",
	Crystal);
const bool kRegisteredRepair = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Crystal$CrystalRepair",
	Crystal::CrystalRepair);

}  // namespace

}  // namespace enchantments
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
