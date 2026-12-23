// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.
// KindOfWeapon (SPN v4.0.3), implementation. KindOfWeapon.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KindOfWeapon.h"

#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/QuickSlot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"
#include "game/com/watabou/noosa/audio/Sample.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.KindOfWeapon";
const char* const kHeroName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";
// Talent.SwiftEquipCooldown's binary name (Talent.cpp keeps the same string
// file-local; a buff query is by name in this build).
const char* const kSwiftEquipCooldown =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"SwiftEquipCooldown";

// Java: owner instanceof Hero. Hero has no subclasses in the Java tree, so
// the exact-name compare is the same test; documented here because it is an
// instanceof stand-in, not a class equality the Java source spells.
bool isHero(const actors::Char* ch) {
	return ch != nullptr &&
	       std::strcmp(ch->javaClassName(), kHeroName) == 0;
}

// The shared reference Java passed around freely. Char is Ref-owned (see
// Char.h); an unmanaged char refuses loudly rather than fabricate a dangling
// reference (Buff::selfRef's rule).
spd::Ref<actors::Char> charRef(actors::Char& c) {
	if (c.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"KindOfWeapon: an unmanaged Char (%s) cannot be passed where "
			"Java passed the hero reference; construct it with spd::makeRef",
			c.javaClassName());
	}
	return c.shared_from_this();
}

// The swift-equip tail shared by doEquip() and equipSecondary()
// (KindOfWeapon.java:142-151 / :189-198). Only called when the static flag
// was set by the head of those methods.
void applySwiftEquip(actors::hero::Hero& hero, bool& isSwiftEquipping,
                     const messages::MessageClass* messageClass) {
	// Java: Messages.get(this, "swift_equip") -- the runtime class chain.
	utils::GLog::i(messages::Messages::get(messageClass, "swift_equip"));
	const spd::Ref<actors::hero::talent::SwiftEquipCooldown> cooldown =
		std::static_pointer_cast<actors::hero::talent::SwiftEquipCooldown>(
			hero.buff(kSwiftEquipCooldown));
	if (cooldown == nullptr) {
		actors::buffs::Buff::affect<actors::hero::talent::SwiftEquipCooldown>(
			charRef(hero), kSwiftEquipCooldown, 19.0f)
			->secondUse =
			hero.pointsInTalent(actors::hero::Talent::SWIFT_EQUIP) == 2;
	} else if (cooldown->hasSecondUse()) {
		cooldown->secondUse = false;
	}
	isSwiftEquipping = false;
}

}  // namespace

bool KindOfWeapon::isSwiftEquipping = false;

// Java (:49-92). The Champion's primary/secondary selection window is the
// ported WndOptions; every other hero falls through to
// EquipableItem::execute() like Java.
void KindOfWeapon::execute(actors::hero::Hero* hero,
                           const spd::String& action) {
	if (hero != nullptr &&
	    hero->subClass == actors::hero::HeroSubClass::CHAMPION &&
	    action.equals(AC_EQUIP)) {
		usesTargeting = false;

		const spd::String emptyMsg = messages::Messages::get(
			staticMessageClass(), "empty");
		spd::String primaryName = messages::Messages::titleCase(
			hero->belongings.weapon() != nullptr
				? hero->belongings.weapon()->trueName()
				: emptyMsg);
		spd::String secondaryName = messages::Messages::titleCase(
			hero->belongings.secondWep() != nullptr
				? hero->belongings.secondWep()->trueName()
				: emptyMsg);
		if (primaryName.length() > 18) {
			primaryName = primaryName.substring(0, 15) + spd::String("...");
		}
		if (secondaryName.length() > 18) {
			secondaryName =
				secondaryName.substring(0, 15) + spd::String("...");
		}

		const spd::Ref<KindOfWeapon> weapon =
			std::static_pointer_cast<KindOfWeapon>(selfRef());

		// Java's anonymous WndOptions (:57-88).
		class ChampionEquipOptions : public windows::WndOptions {
		public:
			ChampionEquipOptions(spd::Ref<KindOfWeapon> weapon,
			                     actors::hero::Hero* hero,
			                     const std::string& title,
			                     const std::string& message,
			                     const std::vector<std::string>& options)
			    : WndOptions(spd::makeRef<sprites::ItemSprite>(weapon.get()),
			                 title, message, options),
			      weapon_(std::move(weapon)),
			      hero_(hero) {}

		protected:
			void onSelect(int index) override {
				windows::WndOptions::onSelect(index);
				if (index == 0 || index == 1) {
					// In addition to equipping itself, the item reassigns
					// itself to the quickslot: it leaves the inventory but
					// stays with the hero.
					const int slot = Dungeon::quickslot.getSlot(weapon_);
					EquipableItem::slotOfUnequipped = -1;
					if (index == 0) {
						weapon_->doEquip(hero_);
					} else {
						weapon_->equipSecondary(hero_);
					}
					if (slot != -1) {
						Dungeon::quickslot.setSlot(slot, weapon_);
						Item::updateQuickslot();
					} else if (EquipableItem::slotOfUnequipped != -1 &&
					           !weapon_->defaultAction().empty()) {
						// If this item was not quickslotted, but the item it
						// replaces as equipped was, occupy that slot.
						Dungeon::quickslot.setSlot(
							EquipableItem::slotOfUnequipped, weapon_);
						Item::updateQuickslot();
					}
				}
			}

		private:
			spd::Ref<KindOfWeapon> weapon_;
			actors::hero::Hero* hero_;
		};

		scenes::GameScene::show(spd::makeRef<ChampionEquipOptions>(
			weapon, hero, messages::Messages::titleCase(name()).str(),
			messages::Messages::get(staticMessageClass(), "which_equip_msg")
				.str(),
			std::vector<std::string>{
				messages::Messages::get(staticMessageClass(),
				                        "which_equip_primary", primaryName)
					.str(),
				messages::Messages::get(staticMessageClass(),
				                        "which_equip_secondary",
				                        secondaryName)
					.str()}));
	} else {
		EquipableItem::execute(hero, action);
	}
}

// Java (:94-97).
bool KindOfWeapon::isEquipped(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		return false;
	}
	return hero->belongings.weapon().get() == this ||
	       hero->belongings.secondWep().get() == this;
}

// Java (:101-103).
float KindOfWeapon::timeToEquip(actors::hero::Hero* hero) {
	return isSwiftEquipping ? 0.0f : EquipableItem::timeToEquip(hero);
}

// Java (:105-159).
bool KindOfWeapon::doEquip(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"KindOfWeapon::doEquip: hero is null (Java NPE'd at "
			"hero.belongings, KindOfWeapon.java:109)");
	}

	isSwiftEquipping = false;
	if (hero->belongings.contains(this) &&
	    hero->hasTalent(actors::hero::Talent::SWIFT_EQUIP)) {
		const spd::Ref<actors::buffs::Buff> cooldown =
			hero->buff(kSwiftEquipCooldown);
		if (cooldown == nullptr ||
		    static_cast<actors::hero::talent::SwiftEquipCooldown*>(cooldown.get())
		        ->hasSecondUse()) {
			isSwiftEquipping = true;
		}
	}

	// 15/25% chance.
	if (hero->heroClass != actors::hero::HeroClass::CLERIC &&
	    hero->hasTalent(actors::hero::Talent::HOLY_INTUITION) && cursed &&
	    !cursedKnown &&
	    watabou::utils::Random::Int(20) <
	        1 + 2 * hero->pointsInTalent(
	                actors::hero::Talent::HOLY_INTUITION)) {
		cursedKnown = true;
		utils::GLog::p(messages::Messages::get(messageClass(),
		                                     "curse_detected"));
		return false;
	}

	detachAll(&hero->belongings.backpack);

	const spd::Ref<KindOfWeapon> self =
		std::static_pointer_cast<KindOfWeapon>(selfRef());
	if (hero->belongings.weapon_ == nullptr ||
	    hero->belongings.weapon_->doUnequip(hero, true)) {
		hero->belongings.weapon_ = self;
		activate(hero);
		actors::hero::talent::onItemEquipped(*hero, *this);
		Badges::validateDuelistUnlock();
		updateQuickslot();

		cursedKnown = true;
		if (cursed) {
			equipCursed(hero);
			utils::GLog::n(
				messages::Messages::get(staticMessageClass(), "equip_cursed"));
		}

		hero->spendAndNext(timeToEquip(hero));
		if (isSwiftEquipping) {
			applySwiftEquip(*hero, isSwiftEquipping, messageClass());
		}
		return true;
	} else {
		isSwiftEquipping = false;
		collect(&hero->belongings.backpack);
		return false;
	}
}

// Java (:161-206).
bool KindOfWeapon::equipSecondary(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"KindOfWeapon::equipSecondary: hero is null (Java NPE'd at "
			"hero.belongings, KindOfWeapon.java:164)");
	}

	isSwiftEquipping = false;
	if (hero->belongings.contains(this) &&
	    hero->hasTalent(actors::hero::Talent::SWIFT_EQUIP)) {
		const spd::Ref<actors::buffs::Buff> cooldown =
			hero->buff(kSwiftEquipCooldown);
		if (cooldown == nullptr ||
		    static_cast<actors::hero::talent::SwiftEquipCooldown*>(cooldown.get())
		        ->hasSecondUse()) {
			isSwiftEquipping = true;
		}
	}

	// Java reads it and never uses it: kept so the statement order (and the
	// belongs-check side effect, none today) stays Java's.
	const bool wasInInv = hero->belongings.contains(this);
	(void)wasInInv;
	detachAll(&hero->belongings.backpack);

	const spd::Ref<KindOfWeapon> self =
		std::static_pointer_cast<KindOfWeapon>(selfRef());
	if (hero->belongings.secondWep_ == nullptr ||
	    hero->belongings.secondWep_->doUnequip(hero, true)) {
		hero->belongings.secondWep_ = self;
		activate(hero);
		actors::hero::talent::onItemEquipped(*hero, *this);
		Badges::validateDuelistUnlock();
		updateQuickslot();

		cursedKnown = true;
		if (cursed) {
			equipCursed(hero);
			utils::GLog::n(
				messages::Messages::get(staticMessageClass(), "equip_cursed"));
		}

		hero->spendAndNext(timeToEquip(hero));
		if (isSwiftEquipping) {
			applySwiftEquip(*hero, isSwiftEquipping, messageClass());
		}
		return true;
	} else {
		isSwiftEquipping = false;
		collect(&hero->belongings.backpack);
		return false;
	}
}

// Java (:208-232).
bool KindOfWeapon::doUnequip(actors::hero::Hero* hero, bool collect,
                             bool single) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"KindOfWeapon::doUnequip: hero is null (Java NPE'd at "
			"hero.belongings, KindOfWeapon.java:210)");
	}

	const bool second = hero->belongings.secondWep_.get() == this;

	const spd::Ref<KindOfWeapon> secondRef =
		second ? hero->belongings.secondWep_ : nullptr;
	if (second) {
		// Do this first so the item can go to a full inventory.
		hero->belongings.secondWep_ = nullptr;
	}

	if (EquipableItem::doUnequip(hero, collect, single)) {
		if (!second) {
			hero->belongings.weapon_ = nullptr;
		}
		return true;
	} else {
		if (second) {
			hero->belongings.secondWep_ = secondRef;
		}
		return false;
	}
}

// Java (:234-243).
int KindOfWeapon::min() {
	return min(buffedLvl());
}

int KindOfWeapon::max() {
	return max(buffedLvl());
}

// Java (:245-251).
int KindOfWeapon::damageRoll(actors::Char* owner) {
	if (isHero(owner)) {
		// Hero.heroDamageIntRange still draws Random.Float() for the clover
		// before its NormalIntRange, so the RNG order is Hero.cpp's.
		return actors::hero::Hero::heroDamageIntRange(min(), max());
	}
	return watabou::utils::Random::NormalIntRange(min(), max());
}

// Java (:253-263).
float KindOfWeapon::accuracyFactor(actors::Char* owner,
                                   actors::Char* target) {
	(void)owner;
	(void)target;
	return 1.0f;
}

float KindOfWeapon::delayFactor(actors::Char* owner) {
	(void)owner;
	return 1.0f;
}

int KindOfWeapon::reachFactor(actors::Char* owner) {
	(void)owner;
	return 1;
}

// Java (:265-279): distance test, then a PathFinder distance map over
// non-solid cells with every other char blocking.
bool KindOfWeapon::canReach(actors::Char* owner, int32_t target) {
	if (owner == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"KindOfWeapon::canReach: owner is null (Java NPE'd at owner.pos, "
			"KindOfWeapon.java:267)");
	}
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"KindOfWeapon::canReach: Dungeon.level is null "
			"(KindOfWeapon.java:267)");
	}
	const int reach = reachFactor(owner);
	if (Dungeon::level->distance(owner->pos, target) > reach) {
		return false;
	}
	watabou::utils::BoolArray passable = watabou::utils::BArray::not_(Dungeon::level->solid);
	for (const spd::Ref<actors::Actor>& actor : actors::Actor::chars()) {
		actors::Char* const ch = actor->asChar();
		if (ch != nullptr && ch != owner) {
			passable[static_cast<size_t>(ch->pos)] = 0;
		}
	}
	watabou::utils::PathFinder::buildDistanceMap(target, passable, reach);
	return watabou::utils::PathFinder::distance[static_cast<size_t>(owner->pos)] <=
	       reach;
}

// Java (:281-287).
int KindOfWeapon::defenseFactor(actors::Char* owner) {
	(void)owner;
	return 0;
}

int KindOfWeapon::proc(actors::Char* attacker, actors::Char* defender,
                       int damage) {
	(void)attacker;
	(void)defender;
	return damage;
}

// Java (:289-291): Sample.INSTANCE.play(hitSound, 1, pitch * hitSoundPitch).
void KindOfWeapon::hitSound(float pitch) {
	const char* const asset =
		hitSound_.empty() ? Assets::Sounds::HIT : hitSound_.c_str();
	watabou::noosa::Sample::instance().play(asset, 1.0f,
	                                       pitch * hitSoundPitch);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const messages::MessageClass* KindOfWeapon::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kEquipableClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem",
		&kItemClass};
	static const messages::MessageClass kKindOfWeaponClass{kName,
	                                                       &kEquipableClass};
	return &kKindOfWeaponClass;
}

const messages::MessageClass* KindOfWeapon::messageClass() const {
	return staticMessageClass();
}

bool KindOfWeapon::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       EquipableItem::isInstanceOf(javaClassName);
}

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
