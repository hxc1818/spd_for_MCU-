// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.quest.
// EscapeCrystal (SPN v4.0.3). See EscapeCrystal.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/EscapeCrystal.h"

#include <cstring>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/QuickSlot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Imp.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/BrokenSeal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/EquipableItem.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MagesStaff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/VaultLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultFinalRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/InterlevelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ImpSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndError.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/audio/Sample.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace quest {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.EscapeCrystal";

// The classes execute()/leaveVault() test or name.
const char* const kImpStatueName =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.ImpStatue";
const char* const kDwarfTokenName =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.DwarfToken";
const char* const kVaultTokenDoorName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.VaultTokenDoor";
const char* const kVaultBossElementalName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
	"VaultBossElemental";
const char* const kEquipableItemName =
	"com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem";
const char* const kWandName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kMagesStaffName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MagesStaff";
const char* const kArmorName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor";

// Messages.get(Imp.class, ...) with -fno-rtti: the exact Java class chain.
const messages::MessageClass* impMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kActorClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Actor",
		&kObjectClass};
	static const messages::MessageClass kCharClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Char", &kActorClass};
	static const messages::MessageClass kMobClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mob",
		&kCharClass};
	static const messages::MessageClass kNpcClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.NPC",
		&kMobClass};
	static const messages::MessageClass kImpClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Imp",
		&kNpcClass};
	return &kImpClass;
}

spd::String getEscapeText(const char* key) {
	return messages::Messages::get(EscapeCrystal::staticMessageClass(), key);
}

// Java's anonymous WndOptions subclasses (:164-249, :226-239): one callback
// slot is all they add, so a single helper replaces all three (the
// WndBlacksmith LambdaOptions pattern).
class EscapeOptions : public windows::WndOptions {
public:
	EscapeOptions(spd::Ref<watabou::noosa::Image> icon,
	              const std::string& title, const std::string& message,
	              const std::vector<std::string>& options,
	              std::function<void(int)> onSelect)
	    : WndOptions(std::move(icon), title, message, options),
	      onSelect_(std::move(onSelect)) {}

protected:
	void onSelect(int index) override {
		WndOptions::onSelect(index);
		if (onSelect_) onSelect_(index);
	}

private:
	std::function<void(int)> onSelect_;
};

// Java's anonymous WndBag.ItemSelector (:173-243). It lists the hero's
// inventory and lets a run leave the vault with one reward item whose level
// the score caps.
class VaultItemSelector : public windows::WndBag::ItemSelector {
public:
	VaultItemSelector(
	    int finalScore,
	    std::function<void(spd::Ref<items::Item>, int)> leaveVault)
	    : finalScore_(finalScore), leaveVault_(std::move(leaveVault)) {}

	std::string textPrompt() override {
		return getEscapeText("prompt").str();
	}

	// Java: public boolean itemSelectable(Item item) (:181-208).
	bool itemSelectable(spd::Ref<items::Item> item) override {
		if (item == nullptr) {
			spd::throwJavaException("NullPointerException",
			                        "EscapeCrystal itemSelectable(null)");
		}
		if (item->isInstanceOf(kName)) {
			return false;
		}
		// lowest reward, just a consumable
		if (finalScore_ < 500) {
			return !item->unique &&
			       !(item->isInstanceOf(kEquipableItemName) ||
			         item->isInstanceOf(kWandName));
			// mid rewards, consumable or equipment at a max of +0/+1/+2
		} else if (finalScore_ < 4000) {
			int maxLevel = 0;
			if (finalScore_ >= 1000) maxLevel++;
			if (finalScore_ >= 2000) maxLevel++;
			if (item->isInstanceOf(kMagesStaffName)) {
				return static_cast<weapon::melee::MagesStaff*>(item.get())
				           ->wandClass() != nullptr &&
				       item->level() <= maxLevel + 1;  // +1 for the staff
			} else if (item->isInstanceOf(kArmorName) &&
			           static_cast<armor::Armor*>(item.get())->checkSeal() !=
			               nullptr) {
				return item->level() <= maxLevel + 1;  // +1 for the seal
			} else {
				return item->level() <= maxLevel && !item->unique;
			}
			// full reward, any item that isn't unique
		} else {
			if (item->isInstanceOf(kMagesStaffName)) {
				return static_cast<weapon::melee::MagesStaff*>(item.get())
				           ->wandClass() != nullptr;
			}
			return !item->unique;
		}
	}

	// Java: public void onSelect(Item item) (:211-242). item is null on cancel.
	void onSelect(spd::Ref<items::Item> item) override {
		if (item == nullptr) {
			return;
		}

		std::string desc = getEscapeText("leaving_item").str();

		if (item->isInstanceOf(kArmorName) &&
		    static_cast<armor::Armor*>(item.get())->checkSeal() != nullptr) {
			desc += "\n\n" + getEscapeText("leaving_seal").str();
		} else if (item->isInstanceOf(kMagesStaffName)) {
			desc += "\n\n" + getEscapeText("leaving_staff").str();
		}
		// can only take 1 of a consumable item
		if (item->quantity() > 0 && !item->isInstanceOf(kEquipableItemName)) {
			item = item->duplicate();
			if (item == nullptr) {
				// Java: item.duplicate().quantity(1) NPEs when the class
				// cannot be reflected.
				spd::throwJavaException(
					"NullPointerException",
					"EscapeCrystal item onSelect: duplicate() returned null");
			}
			item->quantity(1);
		}

		const spd::Ref<items::Item> finalItem = item;
		const int finalScore = finalScore_;
		const std::function<void(spd::Ref<items::Item>, int)> leave =
			leaveVault_;
		scenes::GameScene::show(spd::makeRef<EscapeOptions>(
		    spd::makeRef<sprites::ItemSprite>(finalItem.get()),
		    messages::Messages::titleCase(finalItem->title()).str(), desc,
		    std::vector<std::string>{getEscapeText("leaving_yes").str(),
		                             getEscapeText("leaving_no").str()},
		    [finalItem, finalScore, leave](int index) {
			    if (index == 0) {
				    leave(finalItem, finalScore);
			    }
		    }));

	}

private:
	int finalScore_;
	std::function<void(spd::Ref<items::Item>, int)> leaveVault_;
};

}  // namespace

// Java (:60-67). image is an unported asset id.
EscapeCrystal::EscapeCrystal() {
	image_ = sprites::ItemSpriteSheet::ESCAPE;
	unique = true;
	defaultAction_ = AC_USE;
}

// Java (:69-74): a fresh list, no drop or throw.
spd::ArrayList<spd::String> EscapeCrystal::actions(
	actors::hero::Hero* hero) {
	(void)hero;
	spd::ArrayList<spd::String> actions;
	actions.add(spd::String(AC_USE));
	return actions;
}

// Java (:76-257). The whole body is ported: the vault score, its message
// windows and the reward selector. GameScene::show/selectItem are real; a
// headless scene (none) makes them no-ops exactly like Java's missing UI.
void EscapeCrystal::execute(actors::hero::Hero* hero,
                            const spd::String& action) {
	Item::execute(hero, action);
	if (!action.equals(AC_USE)) {
		return;
	}
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"EscapeCrystal::execute: hero is null (Java NPE'd at "
			"hero.belongings, EscapeCrystal.java:95)");
	}
	// Java's `Dungeon.level instanceof VaultLevel` is false for a null level.
	const bool inVault =
		Dungeon::level != nullptr &&
		std::strcmp(Dungeon::level->javaClassName(),
		            levels::VaultLevel::JAVA_CLASS_NAME) == 0;

	if (inVault) {
		// pre-v4.0.0 saves still in the vault tester area
		if (actors::mobs::npcs::Imp::Quest::isOld()) {
			leaveVault(nullptr, 0);
			return;
		}

		int score = 0;

		// firstly, score is always a full 4k if the hero has the statue
		if (hero->belongings.getItem(kImpStatueName) != nullptr) {
			score = 4000;
		} else {
			// otherwise there is partial score, to a max of 3k:
			// 1,000 for exploring up to 80% of the level
			score += spd::Math::toInt(
			    1000 * Dungeon::level->levelExplorePercent(Dungeon::depth));

			// 1,000 for collecting tokens (100 each), plus a 250 bonus for
			// opening the door
			bool doorOpened = true;
			for (const spd::Ref<actors::mobs::Mob>& ch :
			     Dungeon::level->mobs) {
				if (std::strcmp(ch->javaClassName(),
				                kVaultTokenDoorName) == 0) {
					doorOpened = false;
					break;
				}
			}
			if (doorOpened) {
				score += 1250;  // 1000 for tokens, 250 for door
			} else {
				const spd::Ref<items::Item> tokens =
					hero->belongings.getItem(kDwarfTokenName);
				if (tokens != nullptr) {
					score += spd::Math::min(1000, 100 * tokens->quantity());
				}
			}

			// up to 750 for damaging/killing the boss elemental
			levels::RegularLevel::RoomRef room =
				static_cast<levels::VaultLevel*>(Dungeon::level.get())
					->room(levels::rooms::quest::vault::VaultFinalRoom::
					           JAVA_CLASS_NAME);
			if (room == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"EscapeCrystal::execute: vault has no VaultFinalRoom "
					"(Java NPE'd at r.elementalWasSummoned, "
					"EscapeCrystal.java:122)");
			}
			levels::rooms::quest::vault::VaultFinalRoom* const r =
				static_cast<
					levels::rooms::quest::vault::VaultFinalRoom*>(
					room.get());
			if (r->elementalWasSummoned()) {
				bool elementalFound = false;
				for (const spd::Ref<actors::mobs::Mob>& ch :
				     Dungeon::level->mobs) {
					if (std::strcmp(ch->javaClassName(),
					                kVaultBossElementalName) == 0) {
						elementalFound = true;
						score += spd::Math::toInt(
						    750 * (static_cast<float>(ch->HP) /
						           static_cast<float>(ch->HT)));
						break;
					}
				}
				if (!elementalFound) {
					// some poor sucker is absolutely going to kill the boss,
					// not take the statue, and then be forced to leave by a
					// golem or something
					score += 750;
				}
			}

			// finally, score is rounded down to the nearest 50 points
			score = (score / 50) * 50;
		}

		// at least 50 score needed to leave (leaving entrance, basically)
		if (score < 50) {
			scenes::GameScene::show(spd::makeRef<
				windows::WndTitledMessage>(
				spd::makeRef<actors::sprites::ImpSprite>(),
				messages::Messages::titleCase(
					messages::Messages::get(impMessageClass(), "name"))
					.str(),
				getEscapeText("leaving_start").str()));
		} else {
			std::string message;
			// 50-249: no loot
			if (score < 250) {
				message = getEscapeText("leaving_early").str();
				// 250-499: can take a consumable
			} else if (score < 500) {
				message = getEscapeText("leaving_minimal_explored").str();
				// 500-999: can take consumable or equipment, no higher than +0
			} else if (score < 1000) {
				message = getEscapeText("leaving_partly_explored").str();
				// 1000-1999: gets shop, can take consumable or equipment, no
				// higher than +1
			} else if (score < 2000) {
				message = getEscapeText("leaving_mostly_explored").str();
				// 2000-3999: gets shop, can take consumable or equipment, no
				// higher than +2
			} else if (score < 4000) {
				message = getEscapeText("leaving_partial_victory").str();
				// 4000: gets shop, can take any item they like
			} else {
				message = getEscapeText("leaving_victory").str();
			}

			const int finalScore = score;
			scenes::GameScene::show(spd::makeRef<EscapeOptions>(
				spd::makeRef<actors::sprites::ImpSprite>(),
				messages::Messages::titleCase(
					messages::Messages::get(impMessageClass(), "name"))
					.str(),
				message,
				std::vector<std::string>{
					getEscapeText("leaving_yes").str(),
					getEscapeText("leaving_no").str()},
				[this, finalScore](int index) {
					if (index != 0) {
						return;
					}
					if (finalScore >= 250) {
						scenes::GameScene::selectItem(
							spd::makeRef<VaultItemSelector>(
								finalScore,
								[this](spd::Ref<items::Item> preserve,
								       int score) {
									leaveVault(preserve, score);
								}));
					} else {
						leaveVault(nullptr, finalScore);
					}
				}));
		}
	} else {
		if (!storedItems.has_value() ||
		    !storedItems->contains(BELONGINGS)) {
			scenes::GameScene::show(spd::makeRef<windows::WndError>(
				getEscapeText("error_start").str() + "\n\n" +
				getEscapeText("error_no_items").str()));
			detachAll(&hero->belongings.backpack);
		} else {
			scenes::GameScene::show(spd::makeRef<windows::WndError>(
				getEscapeText("error_start").str() + "\n\n" +
				getEscapeText("error_with_items").str()));
		}
	}
}

// Java (:268-304).
void EscapeCrystal::leaveVault(spd::Ref<Item> preserve, int score) {
	watabou::noosa::Sample::instance().play(Assets::Sounds::TELEPORT);

	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"EscapeCrystal::leaveVault: Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero.live, EscapeCrystal.java:271)");
	}
	Dungeon::hero->live();  // clears all non-persist buffs, resets hunger
	Dungeon::hero->HP = Dungeon::hero->HT;  // full heal

	// logic for removing Warrior's Seal or Mage's staff
	if (preserve != nullptr && preserve->isInstanceOf(kArmorName)) {
		armor::Armor* const armor =
			static_cast<armor::Armor*>(preserve.get());
		if (armor->checkSeal() != nullptr) {
			const spd::Ref<BrokenSeal> seal = armor->checkSeal();
			const spd::Ref<armor::Armor::Glyph> attached = seal->getGlyph();
			armor->detachSeal();
			// glyph always gets preserved
			if (armor->glyph == nullptr && attached != nullptr) {
				armor->inscribe(attached);
			}
		}
	} else if (preserve != nullptr &&
	           preserve->isInstanceOf(kMagesStaffName)) {
		weapon::melee::MagesStaff* const staff =
			static_cast<weapon::melee::MagesStaff*>(preserve.get());
		const messages::MessageClass* const wandClass = staff->wandClass();
		if (wandClass == nullptr || wandClass->name == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"EscapeCrystal::leaveVault: MagesStaff has no wand class "
				"(Java NPE'd at Reflection.newInstance, "
				"EscapeCrystal.java:284)");
		}
		spd::Bundlable* const raw = spd::newInstance(wandClass->name);
		if (raw == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"EscapeCrystal::leaveVault: could not build wand %s",
				wandClass->name);
		}
		const spd::Ref<wands::Wand> w(static_cast<wands::Wand*>(raw));
		w->identify(false);
		// Wand::upgrade() hides the final Item::upgrade(int) in C++ name
		// lookup (Java keeps both overloads); the qualified call is Java's.
		w->Item::upgrade(preserve->level() - 1);
		preserve = w;
	}

	restoreHeroBelongings(*Dungeon::hero, preserve);
	Dungeon::hero->updateHT(false);
	detachAll(&Dungeon::hero->belongings.backpack);
	if (!actors::mobs::npcs::Imp::Quest::isOld()) {
		actors::mobs::npcs::Imp::Quest::complete(score);
	}

	levels::Level::beforeTransition();
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"EscapeCrystal::leaveVault: Dungeon.level is null (Java NPE'd at "
			"new LevelTransition, EscapeCrystal.java:296)");
	}
	scenes::InterlevelScene::curTransition =
		spd::makeRef<levels::features::LevelTransition>(
			*Dungeon::level, Dungeon::hero->pos,
			levels::features::LevelTransition::Type::BRANCH_ENTRANCE,
			Dungeon::depth, 0,
			levels::features::LevelTransition::Type::BRANCH_EXIT);
	scenes::InterlevelScene::mode =
		scenes::InterlevelScene::Mode::ASCEND;
	watabou::noosa::Game::switchScene(
		&scenes::InterlevelScene::createScene);
}

// Java (:264-286).
void EscapeCrystal::storeHeroBelongings(actors::hero::Hero& hero) {
	storedItems = spd::Bundle();

	spd::Bundle belongings;
	hero.belongings.storeInBundle(belongings);
	storedItems->putBundle(BELONGINGS, belongings);

	spd::Bundle quickslots;
	Dungeon::quickslot.storePlaceholders(quickslots);
	storedItems->putBundle(QUICKSLOTS, quickslots);

	storedItems->putInt(GOLD, Dungeon::gold);
	storedItems->putInt(ENERGY, Dungeon::energy);

	Dungeon::quickslot.reset();
	// Java: updateQuickslot(); -- a UI refresh of the quickslot button, with no
	// game-state effect; there is no GameScene here to refresh.
	Dungeon::gold = 0;
	Dungeon::energy = 0;
	hero.belongings.clear();
}

// Java (:288-337).
void EscapeCrystal::restoreHeroBelongings(actors::hero::Hero& hero,
                                          spd::Ref<Item> preserve) {
	if (!storedItems.has_value()) {
		// Java dereferences storedItems here; a null is an NPE.
		spd::throwJavaException(
			"NullPointerException",
			"EscapeCrystal::restoreHeroBelongings: no stored_items");
	}

	// We detach the item being preserved first, to cancel any equip-based
	// buffs (e.g. wand charging). detachAll() is ported (quickslot-aware).
	if (preserve != nullptr) {
		preserve->detachAll(&hero.belongings.backpack);
	}

	hero.belongings.clear();

	Dungeon::quickslot.reset();
	// C++ cannot bind the temporary Bundle to the non-const reference Java's
	// object handle makes unnecessary; the local copies are semantically
	// identical (Bundle copies deep-copy).
	spd::Bundle quickslots = storedItems->getBundle(QUICKSLOTS);
	Dungeon::quickslot.restorePlaceholders(quickslots);
	// Java: updateQuickslot(); -- UI refresh, see storeHeroBelongings().

	spd::Bundle belongings = storedItems->getBundle(BELONGINGS);
	Dungeon::hero->belongings.restoreFromBundle(belongings);

	Dungeon::gold = storedItems->getInt(GOLD);
	Dungeon::energy = storedItems->getInt(ENERGY);

	if (preserve != nullptr) {
		if (!preserve->collect()) {
			// If the hero's inventory is full, the Imp drops the reward.
			actors::mobs::npcs::Imp::Quest::reward = preserve;
		}
	}

	storedItems.reset();
}

// Java (:339-342).
bool EscapeCrystal::isUpgradable() {
	return false;
}

// Java (:344-347).
bool EscapeCrystal::isIdentified() {
	return true;
}

// Java (:349-355).
void EscapeCrystal::storeInBundle(spd::Bundle& bundle) const {
	Item::storeInBundle(bundle);
	if (storedItems.has_value()) {
		bundle.putBundle(STORED_ITEMS, *storedItems);
	}
}

// Java (:357-362).
void EscapeCrystal::restoreFromBundle(spd::Bundle& bundle) {
	Item::restoreFromBundle(bundle);
	if (bundle.contains(STORED_ITEMS)) {
		storedItems = bundle.getBundle(STORED_ITEMS);
	} else {
		storedItems.reset();
	}
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* EscapeCrystal::javaClassName() const {
	return kName;
}

const messages::MessageClass* EscapeCrystal::staticMessageClass() {
	static const messages::MessageClass kEscapeCrystalClass{
		kName, Item::staticMessageClass()};
	return &kEscapeCrystalClass;
}

const messages::MessageClass* EscapeCrystal::messageClass() const {
	return staticMessageClass();
}

bool EscapeCrystal::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.EscapeCrystal",
	EscapeCrystal);

}  // namespace

}  // namespace quest
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
