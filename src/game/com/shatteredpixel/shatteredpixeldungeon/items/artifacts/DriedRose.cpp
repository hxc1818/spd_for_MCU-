// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.artifacts.
// DriedRose (SPN v4.0.3), implementation. DriedRose.h owns the port's scope,
// its refusals and its reductions.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/DriedRose.h"

#include <cstddef>
#include <cstring>
#include <vector>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Regeneration.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Wraith.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace artifacts {

using items::unportedMethod;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.DriedRose";
const char* const kRoseRechargeName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"DriedRose$roseRecharge";
const char* const kPetalName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"DriedRose$Petal";

const char* const kMagicImmune =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";
const char* const kDriedRose =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.DriedRose";
const char* const kVaultLevel =
	"com.shatteredpixel.shatteredpixeldungeon.levels.VaultLevel";
const char* const kMeleeWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MeleeWeapon";
const char* const kArmor =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor";
const char* const kItemsPrefix =
	"com.shatteredpixel.shatteredpixeldungeon.items.";
const char* const kWraith =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Wraith";

// Java (:363-369): private save keys.
const char* const TALKEDTO = "talkedto";
const char* const FIRSTSUMMON = "firstsummon";
const char* const GHOSTID = "ghostID";
const char* const PETALS = "petals";
const char* const WEAPON = "weapon";
const char* const ARMOR = "armor";

// Ghost.Quest.completed() has no C++ port yet. The default reports false, a
// fresh run's state; Ghost installs the real query when it lands.
DriedRose::GhostQuestCompletedProvider ghostQuestProvider = nullptr;

bool ghostQuestCompleted() {
	return ghostQuestProvider != nullptr && ghostQuestProvider();
}

// Java's boolean[] index throws ArrayIndexOutOfBoundsException; the port's
// BoolArray is a std::vector and an unchecked index would be UB.
bool flagAt(const spd::game::com::watabou::utils::BoolArray& flags, int32_t i,
            const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= flags.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(flags.size()));
	}
	return flags[static_cast<size_t>(i)] != 0;
}

}  // namespace

// Java (:87-96).
DriedRose::DriedRose() {
	// image = ItemSpriteSheet.ARTIFACT_ROSE1 -- an asset id, omitted.

	levelCap = 10;

	charge_ = 100;
	chargeCap = 100;

	defaultAction_ = spd::String(AC_SUMMON);
}

void DriedRose::setGhostQuestCompletedProvider(
	GhostQuestCompletedProvider provider) {
	ghostQuestProvider = provider;
}

// ---------------------------------------------------------------------------
// Actions (:113-218).
// ---------------------------------------------------------------------------

// Java (:113-135).
spd::ArrayList<spd::String> DriedRose::actions(actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = EquipableItem::actions(hero);

	if (!ghostQuestCompleted()) {
		return actions;
	}

	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"DriedRose::actions: hero is null (Java NPE'd at isEquipped(hero), "
			"DriedRose.java:119)");
	}

	if (isEquipped(hero) && charge_ == chargeCap && !cursed &&
	    hero->buff(kMagicImmune) == nullptr && ghostID == 0) {
		actions.add(spd::String(AC_SUMMON));
	}
	if (ghostID != 0) {
		actions.add(spd::String(AC_DIRECT));
	}

	// cannot outfit a rose that's cursed, unIDed, or in the vault to prevent
	// smuggling exploits. `instanceof` on a null level is false in Java.
	const bool inVault =
		Dungeon::level != nullptr &&
		std::strcmp(Dungeon::level->javaClassName(), kVaultLevel) == 0;
	if (isIdentified() && !cursed && !inVault) {
		actions.add(spd::String(AC_OUTFIT));
	}

	return actions;
}

// Java (:137-144). Java tests the `ghost` object, which cannot exist here
// (GhostHero is unported), so the answer is always SUMMON.
spd::String DriedRose::defaultAction() {
	return spd::String(AC_SUMMON);
}

// Java (:146-218). super.execute is EquipableItem's.
void DriedRose::execute(actors::hero::Hero* hero, const spd::String& action) {
	EquipableItem::execute(hero, action);

	if (action.equals(AC_SUMMON)) {
		if (hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"DriedRose::execute: hero is null (Java NPE'd at hero.buff, "
				"DriedRose.java:153)");
		}
		if (hero->buff(kMagicImmune) != nullptr) return;

		if (!ghostQuestCompleted()) {
			// Java: GameScene.show(new WndUseItem(null, this)); -- UI. Skipped
			// headless, refused when a scene exists.
			if (scenes::GameScene::scene != nullptr) {
				unportedMethod("DriedRose::execute(SUMMON)",
				               "WndUseItem");
			}
		} else {
			// Java's `else if (ghost != null)` can never be true: GhostHero
			// is not ported, so this build has no ghost object.
			if (!isEquipped(hero)) {
				// GLog.i(Messages.get(Artifact.class, "need_to_equip")).
			} else if (charge_ != chargeCap) {
				// GLog.i(Messages.get(this, "no_charge")).
			} else if (cursed) {
				// GLog.i(Messages.get(this, "cursed")).
			} else {
				if (Dungeon::level == nullptr) {
					spd::throwJavaException(
						"NullPointerException",
						"DriedRose::execute: Dungeon.level is null (Java NPE'd "
						"at Dungeon.level.passable, DriedRose.java:164)");
				}
				spd::ArrayList<int32_t> spawnPoints;
				for (const int32_t offset : com::watabou::utils::PathFinder::NEIGHBOURS8) {
					const int32_t p = hero->pos + offset;
					if (actors::Actor::findChar(p) == nullptr &&
					    (flagAt(Dungeon::level->passable, p,
					            "DriedRose::execute(passable)") ||
					     flagAt(Dungeon::level->avoid, p,
					            "DriedRose::execute(avoid)"))) {
						spawnPoints.add(p);
					}
				}

				if (!spawnPoints.isEmpty()) {
					// Java: ghost = new GhostHero(this); ... GhostHero extends
					// DirectableAlly, which is not ported. The spawn position
					// is already chosen exactly as Java chooses it.
					unportedMethod(
						"DriedRose::execute(SUMMON)",
						"DriedRose$GhostHero (DirectableAlly is not ported)");
				} else {
					// GLog.i(Messages.get(this, "no_space")).
				}
			}
		}
	} else if (action.equals(AC_DIRECT)) {
		if (ghostID != 0) {
			// Java: if (ghost == null && ghostID != 0) findGhost();
			findGhost();
			// If it resolved, Java would show the ghost director cell
			// selector; that needs GhostHero and is UI.
			unportedMethod("DriedRose::execute(DIRECT)",
			               "DriedRose$GhostHero and CellSelector");
		}
	} else if (action.equals(AC_OUTFIT)) {
		// Java: GameScene.show(new WndGhostHero(this)); -- UI.
		if (scenes::GameScene::scene != nullptr) {
			unportedMethod("DriedRose::execute(OUTFIT)", "WndGhostHero");
		}
	}
}

// Java (:220-232). Both branches need GhostHero; the second also consults
// Stasis, which is unported.
void DriedRose::findGhost() {
	const spd::Ref<actors::Actor> a = actors::Actor::findById(ghostID);
	if (a != nullptr) {
		// Java: ghost = (GhostHero) a;
		unportedMethod("DriedRose::findGhost", "DriedRose$GhostHero");
	}
	// Java: if (Stasis.getStasisAlly() instanceof GhostHero) {...} else
	// ghostID = 0. Refuse rather than silently forget a ghost in stasis.
	unportedMethod("DriedRose::findGhost",
	               "Stasis::getStasisAlly and DriedRose$GhostHero");
}

// Java (:234-236).
int32_t DriedRose::ghostStrength() {
	return 13 + level() / 2;
}

// ---------------------------------------------------------------------------
// Description/value/status (:238-302).
// ---------------------------------------------------------------------------

// Java (:238-274).
spd::String DriedRose::desc() {
	// Java also accepts AlchemyScene; that scene does not exist in the port.
	if (!ghostQuestCompleted() && scenes::GameScene::scene != nullptr) {
		return messages::Messages::get(messageClass(), "desc_no_quest");
	}

	spd::String result = Item::desc();

	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"DriedRose::desc: Dungeon.hero is null (Java NPE'd at "
			"isEquipped(Dungeon.hero), DriedRose.java:247)");
	}

	if (isEquipped(Dungeon::hero.get())) {
		if (!cursed) {
			if (level() < levelCap) {
				result = result + "\n\n" +
				         messages::Messages::get(messageClass(), "desc_hint");
			}
		} else {
			result = result + "\n\n" +
			         messages::Messages::get(messageClass(), "desc_cursed");
		}
	}

	if (weapon != nullptr || armor != nullptr) {
		result = result + "\n";

		if (weapon != nullptr) {
			result = result + "\n" +
			         messages::Messages::get(
			             messageClass(), "desc_weapon",
			             messages::Messages::titleCase(weapon->title()));
		}

		if (armor != nullptr) {
			result = result + "\n" +
			         messages::Messages::get(
			             messageClass(), "desc_armor",
			             messages::Messages::titleCase(armor->title()));
		}

		result = result + "\n" +
		         messages::Messages::get(messageClass(), "desc_strength",
		                                 ghostStrength());
	}

	return result;
}

// Java (:276-285).
int DriedRose::value() {
	if (weapon != nullptr) {
		return -1;
	}
	if (armor != nullptr) {
		return -1;
	}
	return Item::value();
}

// Java (:287-302). The HP-percentage branch needs GhostHero; the null branch
// is Artifact's charge display.
spd::String DriedRose::status() {
	if (ghostID != 0) {
		findGhost();
	}
	return Artifact::status();
}

// ---------------------------------------------------------------------------
// Charge/upgrade (:304-361).
// ---------------------------------------------------------------------------

// Java (:304-307). The Java inner class captures the outer instance; the port
// sets it explicitly.
spd::Ref<Artifact::ArtifactBuff> DriedRose::passiveBuff() {
	const spd::Ref<roseRecharge> buff = spd::makeRef<roseRecharge>();
	buff->rose_ = this;
	return buff;
}

// Java (:309-335).
void DriedRose::charge(actors::hero::Hero* target, float amount) {
	if (cursed) return;
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"DriedRose::charge: target is null (Java NPE'd at target.buff, "
			"DriedRose.java:311)");
	}
	if (target->buff(kMagicImmune) != nullptr) return;

	// Java's `if (ghost == null)` is always true here (GhostHero is not
	// ported); the ghost-healing else branch is documented in the header.
	if (charge_ < chargeCap) {
		partialCharge += 4 * amount;
		while (partialCharge >= 1.0f) {
			charge_++;
			partialCharge--;
		}
		if (charge_ >= chargeCap) {
			charge_ = chargeCap;
			partialCharge = 0;
			// GLog.p(Messages.get(DriedRose.class, "charged")).
		}
		Item::updateQuickslot();
	}
}

// Java (:337-353).
Item& DriedRose::upgrade() {
	// The two artifact image ids (:339-342) -- asset ids, omitted.

	// For upgrade transferring via well of transmutation
	droppedPetals = spd::Math::max(level(), droppedPetals);

	// Java updates the ghost's rose and HP here when a ghost exists; no ghost
	// object can exist in this build.

	return Item::upgrade();
}

// Java (:355-361).
spd::Ref<weapon::Weapon> DriedRose::ghostWeapon() {
	return weapon;
}

spd::Ref<armor::Armor> DriedRose::ghostArmor() {
	return armor;
}

// ---------------------------------------------------------------------------
// Save (:363-395).
// ---------------------------------------------------------------------------

// Java (:371-382).
void DriedRose::storeInBundle(spd::Bundle& bundle) const {
	Artifact::storeInBundle(bundle);

	bundle.putBool(TALKEDTO, talkedTo);
	bundle.putBool(FIRSTSUMMON, firstSummon);
	bundle.putInt(GHOSTID, ghostID);
	bundle.putInt(PETALS, droppedPetals);

	if (weapon != nullptr) bundle.putBundlable(WEAPON, weapon.get());
	if (armor != nullptr) bundle.putBundlable(ARMOR, armor.get());
}

// Java (:384-395).
void DriedRose::restoreFromBundle(spd::Bundle& bundle) {
	Artifact::restoreFromBundle(bundle);

	talkedTo = bundle.getBoolean(TALKEDTO);
	firstSummon = bundle.getBoolean(FIRSTSUMMON);
	ghostID = bundle.getInt(GHOSTID);
	droppedPetals = bundle.getInt(PETALS);

	if (bundle.contains(WEAPON)) {
		spd::Bundlable* const raw = bundle.get(WEAPON);
		if (raw == nullptr) {
			weapon = nullptr;
		} else {
			if (std::strncmp(raw->javaClassName(), kItemsPrefix,
			                 std::strlen(kItemsPrefix)) != 0) {
				spd::throwJavaException(
					"ClassCastException",
					"DriedRose::restoreFromBundle: %s cannot be cast to "
					"MeleeWeapon",
					raw->javaClassName());
			}
			items::Item* const asItem = static_cast<items::Item*>(raw);
			if (!asItem->isInstanceOf(kMeleeWeapon)) {
				spd::throwJavaException(
					"ClassCastException",
					"DriedRose::restoreFromBundle: %s cannot be cast to "
					"MeleeWeapon",
					raw->javaClassName());
			}
			weapon = spd::Ref<weapon::melee::MeleeWeapon>(
				static_cast<weapon::melee::MeleeWeapon*>(asItem));
		}
	}
	if (bundle.contains(ARMOR)) {
		spd::Bundlable* const raw = bundle.get(ARMOR);
		if (raw == nullptr) {
			armor = nullptr;
		} else {
			if (std::strncmp(raw->javaClassName(), kItemsPrefix,
			                 std::strlen(kItemsPrefix)) != 0) {
				spd::throwJavaException(
					"ClassCastException",
					"DriedRose::restoreFromBundle: %s cannot be cast to "
					"Armor",
					raw->javaClassName());
			}
			items::Item* const asItem = static_cast<items::Item*>(raw);
			if (!asItem->isInstanceOf(kArmor)) {
				spd::throwJavaException(
					"ClassCastException",
					"DriedRose::restoreFromBundle: %s cannot be cast to "
					"Armor",
					raw->javaClassName());
			}
			armor = spd::Ref<armor::Armor>(
				static_cast<armor::Armor*>(asItem));
		}
	}
}

// ---------------------------------------------------------------------------
// roseRecharge (:397-470).
// ---------------------------------------------------------------------------

// Java (:399-469).
bool DriedRose::roseRecharge::act() {
	if (rose_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"roseRecharge::act on a buff with no DriedRose owner");
	}

	spend(TICK);

	if (rose_->ghostID != 0) {
		// Java: if (ghost == null && ghostID != 0) findGhost();
		rose_->findGhost();
	}

	// Java's ghost-healing branch needs a live GhostHero; none can exist here.

	if (rose_->charge_ < rose_->chargeCap && !rose_->cursed) {
		if (target == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"roseRecharge::act: target is null (Java NPE'd at target.buff, "
				"DriedRose.java:413)");
		}
		if (target->buff(kMagicImmune) == nullptr &&
		    actors::buffs::Regeneration::regenOn()) {
			// 500 turns to a full charge
			rose_->partialCharge +=
				(1.0f / 5.0f) * Artifact::rechargeSpeedMultiplier(*target);
			while (rose_->partialCharge > 1.0f) {
				rose_->charge_++;
				rose_->partialCharge--;
				if (rose_->charge_ == rose_->chargeCap) {
					rose_->partialCharge = 0.0f;
					// GLog.p(Messages.get(DriedRose.class, "charged")).
				}
			}
		}
	} else if (rose_->cursed &&
	           com::watabou::utils::Random::Int(100) == 0) {
		if (target == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"roseRecharge::act: target is null (Java NPE'd at target.pos, "
				"DriedRose.java:453)");
		}
		if (Dungeon::level == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"roseRecharge::act: Dungeon.level is null (Java NPE'd at "
				"Dungeon.level.passable, DriedRose.java:454)");
		}

		spd::ArrayList<int32_t> spawnPoints;
		for (const int32_t offset : com::watabou::utils::PathFinder::NEIGHBOURS8) {
			const int32_t p = target->pos + offset;
			if (actors::Actor::findChar(p) == nullptr &&
			    (flagAt(Dungeon::level->passable, p,
			            "roseRecharge::act(passable)") ||
			     flagAt(Dungeon::level->avoid, p,
			            "roseRecharge::act(avoid)"))) {
				spawnPoints.add(p);
			}
		}

		if (!spawnPoints.isEmpty()) {
			actors::mobs::Wraith::spawnAt(
				*com::watabou::utils::Random::element(spawnPoints.vec()),
				kWraith);
			// Sample.INSTANCE.play(Assets.Sounds.CURSED) -- audio.
		}
	}

	Item::updateQuickslot();

	return true;
}

const char* DriedRose::roseRecharge::javaClassName() const {
	return kRoseRechargeName;
}

bool DriedRose::roseRecharge::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kRoseRechargeName) == 0 ||
	       Artifact::ArtifactBuff::isInstanceOf(javaClassName);
}

// No staticMessageClass helper here: ArtifactBuff::messageClass() is a
// non-static virtual, so the chain's parent link can only be read from an
// instance (the same shape HornOfPlenty's nested buffs use).
const messages::MessageClass* DriedRose::roseRecharge::messageClass() const {
	static const messages::MessageClass kChain{
		kRoseRechargeName, Artifact::ArtifactBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// Petal (:490-539).
// ---------------------------------------------------------------------------

// Java's instance initializer (:492-497).
DriedRose::Petal::Petal() {
	stackable = true;
	dropsDownHeap = true;
	// image = ItemSpriteSheet.PETAL -- an asset id, omitted.
}

// Java (:499-527).
bool DriedRose::Petal::doPickUp(actors::hero::Hero* hero, int32_t pos) {
	(void)pos;
	// Catalog.setSeen(getClass()) -- journal state, Catalog unported.
	const spd::Class* const cls = spd::findClass(javaClassName());
	if (cls != nullptr) {
		Statistics::itemTypesDiscovered.add(cls);
	}

	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Petal::doPickUp: hero is null (Java NPE'd at hero.belongings, "
			"DriedRose.java:503)");
	}

	const spd::Ref<Item> roseItem =
		hero->belongings.getItem(kDriedRose);

	if (roseItem == nullptr) {
		// GLog.w(Messages.get(this, "no_rose")).
		return false;
	}

	DriedRose* const rose = static_cast<DriedRose*>(roseItem.get());
	if (rose->level() >= rose->levelCap) {
		// GLog.i(Messages.get(this, "no_room")).
		hero->spendAndNext(pickupDelay());
		return true;
	}

	rose->upgrade();
	// Catalog.countUse(rose.getClass()) -- statistics only.
	if (rose->level() == rose->levelCap) {
		// GLog.p(Messages.get(this, "maxlevel")).
	} else {
		// GLog.i(Messages.get(this, "levelup")).
	}

	// Sample.INSTANCE.play(Assets.Sounds.DEWDROP) -- audio.
	// GameScene.pickUp(this, pos) -- UI.
	hero->spendAndNext(pickupDelay());
	return true;
}

// Java (:529-532).
bool DriedRose::Petal::isUpgradable() {
	return false;
}

// Java (:534-537).
bool DriedRose::Petal::isIdentified() {
	return true;
}

const char* DriedRose::Petal::javaClassName() const {
	return kPetalName;
}

const messages::MessageClass* DriedRose::Petal::staticMessageClass() {
	static const messages::MessageClass kChain{
		kPetalName, items::Item::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* DriedRose::Petal::messageClass() const {
	return staticMessageClass();
}

bool DriedRose::Petal::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kPetalName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* DriedRose::javaClassName() const {
	return kName;
}

const messages::MessageClass* DriedRose::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Artifact::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* DriedRose::messageClass() const {
	return staticMessageClass();
}

bool DriedRose::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Artifact::isInstanceOf(javaClassName);
}

// Every concrete Bundlable is registered (wave-29 policy): the artifact, the
// non-static roseRecharge (registry-built instances have rose_ == null and
// refuse loudly) and the static nested Petal.
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.DriedRose",
	DriedRose);
const bool kRegisteredRoseRecharge = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"DriedRose$roseRecharge",
	DriedRose::roseRecharge);
const bool kRegisteredPetal = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"DriedRose$Petal",
	DriedRose::Petal);

}  // namespace

}  // namespace artifacts
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
