// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.artifacts.
// DriedRose (SPN v4.0.3), implementation. DriedRose.h owns the port's scope,
// its refusals and its reductions.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/DriedRose.h"

#include <cstddef>
#include <cstring>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Regeneration.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/Stasis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Wraith.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Ghost.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/BrokenSeal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/CellSelector.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BossHealthBar.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ItemButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/IconTitle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoItem.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndQuest.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndUseItem.h"
#include "game/com/watabou/noosa/audio/Sample.h"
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
// The nested ghost's binary name (also the GhostHero header's registry key).
const char* const kGhostHeroName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"DriedRose$GhostHero";

const char* const kBackpackClass =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Belongings$Backpack";

const messages::MessageClass kWndGhostHeroObjectClass{"java.lang.Object",
                                                      nullptr};
const messages::MessageClass kWndGhostHeroWindowClass{
	"com.shatteredpixel.shatteredpixeldungeon.ui.Window",
	&kWndGhostHeroObjectClass};
const messages::MessageClass kWndGhostHeroClass{
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"DriedRose$WndGhostHero",
	&kWndGhostHeroWindowClass};

class GhostItemButton : public ui::ItemButton {
public:
	GhostItemButton(std::function<void()> clickCb,
	                std::function<bool()> longClickCb)
	    : clickCb_(std::move(clickCb)),
	      longClickCb_(std::move(longClickCb)) {}

protected:
	void onClick() override {
		ui::ItemButton::onClick();
		if (clickCb_) {
			clickCb_();
		}
	}

	bool onLongClick() override {
		if (longClickCb_) {
			return longClickCb_();
		}
		return false;
	}

private:
	std::function<void()> clickCb_;
	std::function<bool()> longClickCb_;
};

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
	if (ghostQuestProvider != nullptr) {
		return ghostQuestProvider();
	}
	return actors::mobs::npcs::Ghost::Quest::completed();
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

// Java: DriedRose.ghostDirector (:472-488), the CellSelector.Listener that
// reads the outer `ghost` field. The port pins the resolved ghost with a Ref
// for as long as the selector holds the listener; the method bodies are
// defined after GhostHero (the cell prompt needs its message class).
class GhostDirector : public scenes::CellSelector::Listener {
public:
	explicit GhostDirector(const spd::Ref<DriedRose::GhostHero>& ghost)
		: ghost_(ghost) {}

	void onSelect(std::optional<int32_t> cell) override;
	std::string prompt() override;

private:
	spd::Ref<DriedRose::GhostHero> ghost_;
};

}  // namespace

// Java (:874-1051): WndGhostHero -- the ghost weapon/armor outfit window.
class DriedRose::WndGhostHero : public ui::Window {
public:
	explicit WndGhostHero(spd::Ref<DriedRose> roseArg)
	    : Window(), rose_(std::move(roseArg)) {
		spd::Ref<windows::IconTitle> titlebar =
			spd::makeRef<windows::IconTitle>();
		titlebar->icon(spd::makeRef<sprites::ItemSprite>(rose_.get()));
		titlebar->label(
			messages::Messages::get(&kWndGhostHeroClass, "title").str());
		titlebar->setRect(0.0f, 0.0f, static_cast<float>(WIDTH), 0.0f);
		add(titlebar);

		spd::Ref<ui::RenderedTextBlock> message =
			spd::makeRef<ui::RenderedTextBlock>(
				messages::Messages::get(&kWndGhostHeroClass, "desc",
				                        rose_->ghostStrength())
					.str(),
				6);
		message->maxWidth(WIDTH);
		message->setPos(0.0f, titlebar->bottom() + GAP);
		add(message);

		btnWeapon_ = spd::makeRef<GhostItemButton>(
			[this]() {
				if (rose_->weapon != nullptr) {
					btnWeapon_->item(spd::makeRef<windows::WndBag::Placeholder>(
						sprites::ItemSpriteSheet::WEAPON_HOLDER));
					if (Dungeon::hero != nullptr &&
					    !rose_->weapon->doPickUp(Dungeon::hero.get(),
					                             Dungeon::hero->pos)) {
						if (Dungeon::level != nullptr) {
							Dungeon::level->drop(rose_->weapon,
							                     Dungeon::hero->pos);
						}
					}
					rose_->weapon = nullptr;
				} else {
					class WeaponSelector
						: public windows::WndBag::ItemSelector {
					public:
						explicit WeaponSelector(WndGhostHero* wnd)
						    : wnd_(wnd) {}

						std::string textPrompt() override {
							return messages::Messages::get(&kWndGhostHeroClass,
							                               "weapon_prompt")
								.str();
						}

						const spd::Class* preferredBag() override {
							return spd::findClass(kBackpackClass);
						}

						bool itemSelectable(
							spd::Ref<items::Item> candidate) override {
							return candidate != nullptr &&
							       candidate->isInstanceOf(kMeleeWeapon);
						}

						void onSelect(spd::Ref<items::Item> selected) override {
							if (wnd_ == nullptr || selected == nullptr ||
							    !selected->isInstanceOf(kMeleeWeapon)) {
								return;
							}
							const spd::Ref<weapon::melee::MeleeWeapon> mw =
								std::static_pointer_cast<
									weapon::melee::MeleeWeapon>(selected);
							if (mw->unique) {
								utils::GLog::w(messages::Messages::get(
									&kWndGhostHeroClass, "cant_unique"));
								wnd_->hide();
							} else if (mw->cursed || !mw->cursedKnown) {
								utils::GLog::w(messages::Messages::get(
									&kWndGhostHeroClass, "cant_cursed"));
								wnd_->hide();
							} else if (!mw->levelKnown &&
							           mw->STRReq(0) >
							               wnd_->rose_->ghostStrength()) {
								utils::GLog::w(messages::Messages::get(
									&kWndGhostHeroClass,
									"cant_strength_unknown"));
								wnd_->hide();
							} else if (mw->STRReq() >
							           wnd_->rose_->ghostStrength()) {
								utils::GLog::w(messages::Messages::get(
									&kWndGhostHeroClass, "cant_strength"));
								wnd_->hide();
							} else if (Dungeon::hero != nullptr) {
								if (mw->isEquipped(Dungeon::hero.get())) {
									mw->doUnequip(Dungeon::hero.get(), false,
									              false);
								} else {
									mw->detach(
										&Dungeon::hero->belongings.backpack);
								}
								wnd_->rose_->weapon = mw;
								wnd_->btnWeapon_->item(wnd_->rose_->weapon);
							}
						}

					private:
						WndGhostHero* wnd_;
					};
					scenes::GameScene::selectItem(
						spd::makeRef<WeaponSelector>(this));
				}
			},
			[this]() {
				const spd::Ref<items::Item> cur = btnWeapon_->item();
				if (cur != nullptr && !cur->name().empty()) {
					scenes::GameScene::show(
						spd::makeRef<windows::WndInfoItem>(cur));
					return true;
				}
				return false;
			});
		btnWeapon_->init();
		btnWeapon_->setRect(
			(static_cast<float>(WIDTH) - BTN_GAP) / 2.0f -
				static_cast<float>(BTN_SIZE),
			message->top() + message->height() + GAP,
			static_cast<float>(BTN_SIZE), static_cast<float>(BTN_SIZE));
		if (rose_->weapon != nullptr) {
			btnWeapon_->item(rose_->weapon);
		} else {
			btnWeapon_->item(spd::makeRef<windows::WndBag::Placeholder>(
				sprites::ItemSpriteSheet::WEAPON_HOLDER));
		}
		add(btnWeapon_);

		btnArmor_ = spd::makeRef<GhostItemButton>(
			[this]() {
				if (rose_->armor != nullptr) {
					btnArmor_->item(spd::makeRef<windows::WndBag::Placeholder>(
						sprites::ItemSpriteSheet::ARMOR_HOLDER));
					if (Dungeon::hero != nullptr &&
					    !rose_->armor->doPickUp(Dungeon::hero.get(),
					                            Dungeon::hero->pos)) {
						if (Dungeon::level != nullptr) {
							Dungeon::level->drop(rose_->armor,
							                     Dungeon::hero->pos);
						}
					}
					rose_->armor = nullptr;
				} else {
					class ArmorSelector
						: public windows::WndBag::ItemSelector {
					public:
						explicit ArmorSelector(WndGhostHero* wnd)
						    : wnd_(wnd) {}

						std::string textPrompt() override {
							return messages::Messages::get(&kWndGhostHeroClass,
							                               "armor_prompt")
								.str();
						}

						const spd::Class* preferredBag() override {
							return spd::findClass(kBackpackClass);
						}

						bool itemSelectable(
							spd::Ref<items::Item> candidate) override {
							return candidate != nullptr &&
							       candidate->isInstanceOf(kArmor);
						}

						void onSelect(spd::Ref<items::Item> selected) override {
							if (wnd_ == nullptr || selected == nullptr ||
							    !selected->isInstanceOf(kArmor)) {
								return;
							}
							const spd::Ref<armor::Armor> ar =
								std::static_pointer_cast<armor::Armor>(
									selected);
							if (ar->unique || ar->checkSeal() != nullptr) {
								utils::GLog::w(messages::Messages::get(
									&kWndGhostHeroClass, "cant_unique"));
								wnd_->hide();
							} else if (ar->cursed || !ar->cursedKnown) {
								utils::GLog::w(messages::Messages::get(
									&kWndGhostHeroClass, "cant_cursed"));
								wnd_->hide();
							} else if (!ar->levelKnown &&
							           ar->STRReq(0) >
							               wnd_->rose_->ghostStrength()) {
								utils::GLog::w(messages::Messages::get(
									&kWndGhostHeroClass,
									"cant_strength_unknown"));
								wnd_->hide();
							} else if (ar->STRReq() >
							           wnd_->rose_->ghostStrength()) {
								utils::GLog::w(messages::Messages::get(
									&kWndGhostHeroClass, "cant_strength"));
								wnd_->hide();
							} else if (Dungeon::hero != nullptr) {
								if (ar->isEquipped(Dungeon::hero.get())) {
									ar->doUnequip(Dungeon::hero.get(), false,
									              false);
								} else {
									ar->detach(
										&Dungeon::hero->belongings.backpack);
								}
								wnd_->rose_->armor = ar;
								wnd_->btnArmor_->item(wnd_->rose_->armor);
							}
						}

					private:
						WndGhostHero* wnd_;
					};
					scenes::GameScene::selectItem(
						spd::makeRef<ArmorSelector>(this));
				}
			},
			[this]() {
				const spd::Ref<items::Item> cur = btnArmor_->item();
				if (cur != nullptr && !cur->name().empty()) {
					scenes::GameScene::show(
						spd::makeRef<windows::WndInfoItem>(cur));
					return true;
				}
				return false;
			});
		btnArmor_->init();
		btnArmor_->setRect(btnWeapon_->right() + BTN_GAP, btnWeapon_->top(),
		                   static_cast<float>(BTN_SIZE),
		                   static_cast<float>(BTN_SIZE));
		if (rose_->armor != nullptr) {
			btnArmor_->item(rose_->armor);
		} else {
			btnArmor_->item(spd::makeRef<windows::WndBag::Placeholder>(
				sprites::ItemSpriteSheet::ARMOR_HOLDER));
		}
		add(btnArmor_);

		resize(WIDTH, static_cast<int>(btnArmor_->bottom() + GAP));
	}

private:
	static constexpr int BTN_SIZE = 32;
	static constexpr float GAP = 2.0f;
	static constexpr float BTN_GAP = 12.0f;
	static constexpr int WIDTH = 116;

	spd::Ref<DriedRose> rose_;
	spd::Ref<ui::ItemButton> btnWeapon_;
	spd::Ref<ui::ItemButton> btnArmor_;
};

// Java (:87-96).
DriedRose::DriedRose() {
	image_ = sprites::ItemSpriteSheet::ARTIFACT_ROSE1;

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

// Java (:137-144).
spd::String DriedRose::defaultAction() {
	if (ghost_.lock() != nullptr) {
		return spd::String(AC_DIRECT);
	}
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
			// Java (:155): GameScene.show(new WndUseItem(null, this)).
			scenes::GameScene::show(spd::makeRef<windows::WndUseItem>(
				nullptr,
				std::static_pointer_cast<DriedRose>(selfRef())));
		} else if (ghost_.lock() != nullptr) {
			// Java (:156): GLog.i( Messages.get(this, "spawned") ).
			utils::GLog::i(
				messages::Messages::get(messageClass(), "spawned"));
		} else if (!isEquipped(hero)) {
			// Java (:157): GLog.i(Messages.get(Artifact.class,
			// "need_to_equip")).
			utils::GLog::i(messages::Messages::get(
				Artifact::staticMessageClass(), "need_to_equip"));
		} else if (charge_ != chargeCap) {
			// Java (:158): GLog.i(Messages.get(this, "no_charge")).
			utils::GLog::i(
				messages::Messages::get(messageClass(), "no_charge"));
		} else if (cursed) {
			// Java (:159): GLog.i(Messages.get(this, "cursed")).
			utils::GLog::i(
				messages::Messages::get(messageClass(), "cursed"));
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
				// Java (:170-201): ghost = new GhostHero(this);
				//   ghostID = ghost.id(); ghost.pos = Random.element(spawnPoints);
				const spd::Ref<GhostHero> ghost =
					spd::makeRef<GhostHero>(*this);
				ghost_ = ghost;
				ghostID = ghost->id();
				ghost->pos =
					*com::watabou::utils::Random::element(spawnPoints.vec());

				// Java: GameScene.add(ghost, 1f);
				//       Dungeon.level.occupyCell(ghost);
				scenes::GameScene::add(ghost, 1.0f);
				Dungeon::level->occupyCell(*ghost);

				// Java: CellEmitter.get(ghost.pos).start(...) -- VFX.

				// Java: hero.spend(1f); hero.busy();
				//       hero.sprite.operate(hero.pos);
				hero->spend(1.0f);
				hero->busy();
				if (hero->sprite != nullptr) {
					hero->sprite->operate(hero->pos);
				}

				if (!firstSummon) {
					// Java: ghost.yell( Messages.get(GhostHero.class,
					//   "hello", Messages.titleCase(Dungeon.hero.name())) );
					if (Dungeon::hero == nullptr) {
						spd::throwJavaException(
							"NullPointerException",
							"DriedRose::execute: Dungeon.hero is null (Java "
							"NPE'd at Dungeon.hero.name, DriedRose.java:185)");
					}
					ghost->yell(messages::Messages::get(
						GhostHero::staticMessageClass(), "hello",
						messages::Messages::titleCase(Dungeon::hero->name())));
					watabou::noosa::Sample::instance().play(
						Assets::Sounds::GHOST);
					firstSummon = true;
				} else {
					// Java: if (BossHealthBar.isAssigned()) ghost.sayBoss();
					//       else ghost.sayAppeared();
					if (ui::BossHealthBar::isAssigned()) {
						ghost->sayBoss();
					} else {
						ghost->sayAppeared();
					}
				}

				// Java: Invisibility.dispel(hero);
				//       Talent.onArtifactUsed(hero);
				//       charge = 0; partialCharge = 0;
				//       updateQuickslot();
				actors::buffs::Invisibility::dispel(*hero);
				actors::hero::talent::onArtifactUsed();
				charge_ = 0;
				partialCharge = 0.0f;
				Item::updateQuickslot();
			} else {
				// Java (:204): GLog.i(Messages.get(this, "no_space")).
				utils::GLog::i(messages::Messages::get(messageClass(),
				                                      "no_space"));
			}
		}
	} else if (action.equals(AC_DIRECT)) {
		// Java: if (ghost == null && ghostID != 0) findGhost();
		//       if (ghost != null && ghost != Stasis.getStasisAlly())
		//           GameScene.selectCell(ghostDirector);
		spd::Ref<GhostHero> ghost = ghost_.lock();
		if (ghost == nullptr && ghostID != 0) {
			ghost = findGhost();
		}
		if (ghost != nullptr &&
		    static_cast<actors::Char*>(ghost.get()) !=
		        actors::hero::spells::Stasis::getStasisAlly()) {
			scenes::GameScene::selectCell(
				spd::makeRef<GhostDirector>(ghost));
		}
	} else if (action.equals(AC_OUTFIT)) {
		// Java: GameScene.show(new WndGhostHero(this));
		if (scenes::GameScene::scene != nullptr) {
			const spd::Ref<DriedRose> self =
				std::static_pointer_cast<DriedRose>(weak_from_this().lock());
			if (self != nullptr) {
				scenes::GameScene::show(spd::makeRef<WndGhostHero>(self));
			}
		}
	}
}

// Java (:220-232).
spd::Ref<DriedRose::GhostHero> DriedRose::findGhost() {
	// Java: Actor a = Actor.findById(ghostID);
	//       if (a != null) ghost = (GhostHero)a;
	const spd::Ref<actors::Actor> a = actors::Actor::findById(ghostID);
	if (a != nullptr) {
		if (std::strcmp(a->javaClassName(), kGhostHeroName) != 0) {
			// Java's cast throws ClassCastException; status() catches it,
			// the other callers do not.
			spd::throwJavaException(
				"ClassCastException",
				"DriedRose::findGhost: %s cannot be cast to GhostHero",
				a->javaClassName());
		}
		ghost_ = std::static_pointer_cast<GhostHero>(a);
	} else {
		// Java: if (Stasis.getStasisAlly() instanceof GhostHero) {
		//           ghost = (GhostHero) Stasis.getStasisAlly();
		//           ghostID = ghost.id();
		//       } else ghostID = 0;
		actors::Char* const stasisAlly =
			actors::hero::spells::Stasis::getStasisAlly();
		if (stasisAlly != nullptr &&
		    std::strcmp(stasisAlly->javaClassName(), kGhostHeroName) == 0) {
			const spd::Ref<actors::Char> ally =
				stasisAlly->weak_from_this().lock();
			if (ally == nullptr) {
				spd::throwJavaException(
					"IllegalStateException",
					"DriedRose::findGhost: the stasis ally has no shared owner");
			}
			ghost_ = std::static_pointer_cast<GhostHero>(ally);
			ghostID = ghost_.lock()->id();
		} else {
			ghostID = 0;
		}
	}
	return ghost_.lock();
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

// Java (:287-302).
spd::String DriedRose::status() {
	spd::Ref<GhostHero> ghost = ghost_.lock();
	if (ghost == nullptr && ghostID != 0) {
		// Java: try { findGhost(); } catch (ClassCastException e) {
		//   ShatteredPixelDungeon.reportException(e); ghostID = 0; }
		// The port has no exceptions: do the catch's reset when the id names
		// another actor, otherwise resolve normally.
		const spd::Ref<actors::Actor> a = actors::Actor::findById(ghostID);
		if (a != nullptr &&
		    std::strcmp(a->javaClassName(), kGhostHeroName) != 0) {
			ghostID = 0;
		} else {
			ghost = findGhost();
		}
	}
	if (ghost == nullptr) {
		return Artifact::status();
	}
	if (ghost->HT == 0) {
		spd::throwJavaException(
			"ArithmeticException",
			"DriedRose::status: GhostHero HT is 0 (Java divides by zero)");
	}
	return spd::String(std::to_string((ghost->HP * 100) / ghost->HT)) + "%";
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

	const spd::Ref<GhostHero> ghost = ghost_.lock();
	if (ghost == nullptr) {
		if (charge_ < chargeCap) {
			partialCharge += 4 * amount;
			while (partialCharge >= 1.0f) {
				charge_++;
				partialCharge--;
			}
			if (charge_ >= chargeCap) {
				charge_ = chargeCap;
				partialCharge = 0;
				utils::GLog::p(
					messages::Messages::get(staticMessageClass(), "charged"));
			}
			Item::updateQuickslot();
		}
	} else if (ghost->HP < ghost->HT) {
		// Java: int heal = Math.round((1 + level()/3f)*amount);
		//       ghost.HP = Math.min( ghost.HT, ghost.HP + heal);
		//       if (ghost.sprite != null) ghost.sprite.showStatusWithIcon(...)
		const int32_t heal =
			spd::Math::round((1 + level() / 3.0f) * amount);
		ghost->HP = spd::Math::min(ghost->HT, ghost->HP + heal);
		if (static_cast<actors::Char&>(*ghost).sprite != nullptr) {
			static_cast<actors::Char&>(*ghost).sprite->showStatusWithIcon(
				actors::sprites::CharSprite::POSITIVE,
				spd::String(std::to_string(heal)),
				effects::FloatingText::HEALING);
		}
		Item::updateQuickslot();
	}
}

// Java (:337-353).
Item& DriedRose::upgrade() {
	if (level() >= 9) {
		image_ = sprites::ItemSpriteSheet::ARTIFACT_ROSE3;
	} else if (level() >= 4) {
		image_ = sprites::ItemSpriteSheet::ARTIFACT_ROSE2;
	}

	// For upgrade transferring via well of transmutation
	droppedPetals = spd::Math::max(level(), droppedPetals);

	// Java: ghost.updateRose(); ghost.HP = min(ghost.HP+8, ghost.HT);
	if (const spd::Ref<GhostHero> ghost = ghost_.lock()) {
		ghost->updateRose();
		ghost->HP = spd::Math::min(ghost->HP + 8, ghost->HT);
	}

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

	// Java: if (ghost == null && ghostID != 0) findGhost();
	//       if (ghost != null && !ghost.isAlive()) ghost = null;
	spd::Ref<GhostHero> ghost = rose_->ghost_.lock();
	if (ghost == nullptr && rose_->ghostID != 0) {
		ghost = rose_->findGhost();
	}
	if (ghost != nullptr && !ghost->isAlive()) {
		rose_->ghost_.reset();
		ghost = nullptr;
	}

	// rose does not charge while ghost hero is alive
	if (ghost != nullptr && !rose_->cursed) {
		if (target == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"roseRecharge::act: target is null (Java NPE'd at target.buff, "
				"DriedRose.java:413)");
		}
		if (target->buff(kMagicImmune) == nullptr) {
			// heals to full over 500 turns
			if (ghost->HP < ghost->HT &&
			    actors::buffs::Regeneration::regenOn()) {
				rose_->partialCharge +=
					(static_cast<float>(ghost->HT) / 500.0f) *
					Artifact::rechargeSpeedMultiplier(*target);
				Item::updateQuickslot();

				while (rose_->partialCharge > 1.0f) {
					ghost->HP++;
					rose_->partialCharge--;
					if (ghost->HP == ghost->HT) {
						rose_->partialCharge = 0.0f;
					}
				}
			} else {
				rose_->partialCharge = 0.0f;
			}
			return true;
		}
	}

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
					utils::GLog::p(messages::Messages::get(
						DriedRose::staticMessageClass(), "charged"));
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
	image_ = sprites::ItemSpriteSheet::PETAL;
}

// Java (:499-527).
bool DriedRose::Petal::doPickUp(actors::hero::Hero* hero, int32_t pos) {
	// Java (:501): Catalog.setSeen(getClass()).
	const spd::Class* const cls = spd::findClass(javaClassName());
	if (cls != nullptr) {
		journal::Catalog::setSeen(cls);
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
		// Java (:506): GLog.w( Messages.get(this, "no_rose") ).
		utils::GLog::w(messages::Messages::get(messageClass(), "no_rose"));
		return false;
	}

	DriedRose* const rose = static_cast<DriedRose*>(roseItem.get());
	if (rose->level() >= rose->levelCap) {
		// Java (:509): GLog.i( Messages.get(this, "no_room") ).
		utils::GLog::i(messages::Messages::get(messageClass(), "no_room"));
		hero->spendAndNext(pickupDelay());
		return true;
	}

	rose->upgrade();
	// Java (:515): Catalog.countUse(rose.getClass()).
	const spd::Class* const roseCls =
		spd::findClass(rose->javaClassName());
	if (roseCls != nullptr) {
		journal::Catalog::countUse(roseCls);
	}
	if (rose->level() == rose->levelCap) {
		// Java (:517): GLog.p( Messages.get(this, "maxlevel") ).
		utils::GLog::p(messages::Messages::get(messageClass(), "maxlevel"));
	} else {
		// Java (:519): GLog.i( Messages.get(this, "levelup") ).
		utils::GLog::i(messages::Messages::get(messageClass(), "levelup"));
	}

	// Java (:521): Sample.INSTANCE.play( Assets.Sounds.DEWDROP ).
	watabou::noosa::Sample::instance().play(Assets::Sounds::DEWDROP);
	// Java (:522): GameScene.pickUp(this, pos).
	scenes::GameScene::pickUp(selfRef(), pos);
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

// ---------------------------------------------------------------------------
// GhostHero (:541-872)
// ---------------------------------------------------------------------------

namespace {

const char* const kNoRoseDamageName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"DriedRose$GhostHero$NoRoseDamage";

const char* const kGhostSprite =
	"com.shatteredpixel.shatteredpixeldungeon.sprites.GhostSprite";

// The buffs GhostHero is immune to (:864-870). Only names are needed.
const char* const kCorrosiveGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.CorrosiveGas";
const char* const kBurning =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
const char* const kScrollOfRetribution =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
	"ScrollOfRetribution";
const char* const kScrollOfPsionicBlast =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
	"ScrollOfPsionicBlast";
const char* const kAllyBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AllyBuff";

// DirectableAlly's save keys (DirectableAlly.java).
const char* const DEFEND_POS = "defend_pos";
const char* const MOVING_TO_DEFEND = "moving_to_defend";

// Java indexes boolean[] heroFOV unchecked; out of range is
// ArrayIndexOutOfBoundsException, never undefined behaviour.
bool heroFovAt(int32_t cell) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"GhostHero: Dungeon.level is null (Java NPE'd at Dungeon.level."
			"heroFOV)");
	}
	const auto& fov = Dungeon::level->heroFOV;
	if (cell < 0 || static_cast<size_t>(cell) >= fov.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"GhostHero: heroFOV[%d], length %d", cell,
			static_cast<int>(fov.size()));
	}
	return fov[static_cast<size_t>(cell)] != 0;
}

// KindofMisc.isEquipped() is Java's artifact/misc/ring identity test, but the
// port's body refuses whenever ANY artifact is in the slot. The rose is a
// complete type here, so the identity test is reproduced exactly instead.
bool roseEquipped(DriedRose& rose, actors::hero::Hero& hero) {
	items::KindofMisc* const asMisc = &rose;
	return hero.belongings.artifact_.get() == asMisc ||
	       hero.belongings.misc_.get() == asMisc ||
	       static_cast<items::KindofMisc*>(hero.belongings.ring_.get()) ==
	           asMisc;
}

}  // namespace

// GhostHero's initializer (:543-552), preceded by DirectableAlly's.
void DriedRose::GhostHero::init() {
	// DirectableAlly's initializer.
	alignment = Alignment::ALLY;
	intelligentAlly = true;
	WANDERING = spd::makeRef<Wandering>(*this);
	HUNTING = spd::makeRef<Hunting>(*this);
	state = WANDERING;
	// before other mobs
	actPriority_ = MOB_PRIO + 1;

	// GhostHero's own initializer.
	spriteClass = kGhostSprite;
	flying = true;
	state = HUNTING;

	properties_.add(Char::Property::UNDEAD);
	properties_.add(Char::Property::INORGANIC);

	// Java (:864-870): the immunity set.
	immunities.add(spd::String(kCorrosiveGas));
	immunities.add(spd::String(kBurning));
	immunities.add(spd::String(kScrollOfRetribution));
	immunities.add(spd::String(kScrollOfPsionicBlast));
	immunities.add(spd::String(kAllyBuff));
}

// Java (:556-558).
DriedRose::GhostHero::GhostHero() : NPC() {
	init();
}

// Java (:560-565).
DriedRose::GhostHero::GhostHero(DriedRose& rose) : NPC() {
	init();
	if (rose.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"GhostHero: the DriedRose has no shared owner");
	}
	rose_ = std::static_pointer_cast<DriedRose>(rose.shared_from_this());
	updateRose();
	HP = HT;
}

// DirectableAlly's direction API. The yell() lines are GLog + audio in Java;
// both are unported UI, so they are skipped (the same reduction the outer
// DriedRose port applies to its GLog lines).
void DriedRose::GhostHero::defendPos(int32_t cell) {
	defendingPos = cell;
	movingToDefendPos = true;
	aggro(nullptr);
	state = WANDERING;
}

void DriedRose::GhostHero::clearDefensingPos() {
	defendingPos = -1;
	movingToDefendPos = false;
}

void DriedRose::GhostHero::followHero() {
	defendingPos = -1;
	movingToDefendPos = false;
	aggro(nullptr);
	state = WANDERING;
}

void DriedRose::GhostHero::targetChar(actors::Char* ch) {
	if (ch == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"GhostHero::targetChar: ch is null (Java NPE'd at ch.pos, "
			"DirectableAlly.java)");
	}
	defendingPos = -1;
	movingToDefendPos = false;
	aggro(ch);
	target = ch->pos;
}

// Java overrides Mob.aggro; the port's Mob::aggro is non-virtual, so this is a
// C++ SHADOW used by GhostHero's own code (documented in the header).
void DriedRose::GhostHero::aggro(actors::Char* ch) {
	enemy = ch;
	if (!movingToDefendPos && state != PASSIVE) {
		state = HUNTING;
	}
}

void DriedRose::GhostHero::directTocell(int32_t cell) {
	actors::Char* const occupant = actors::Actor::findChar(cell);
	if (!heroFovAt(cell) || occupant == nullptr ||
	    (occupant != Dungeon::hero.get() &&
	     occupant->alignment != Alignment::ENEMY)) {
		defendPos(cell);
		return;
	}

	if (occupant == Dungeon::hero.get()) {
		followHero();
	} else if (occupant->alignment == Alignment::ENEMY) {
		targetChar(occupant);
	}
}

// Java (:585-598).
void DriedRose::GhostHero::updateRose() {
	if (rose_ == nullptr) {
		if (Dungeon::hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"GhostHero::updateRose: Dungeon.hero is null (Java NPE'd at "
				"Dungeon.hero.belongings, DriedRose.java:587)");
		}
		const spd::Ref<items::Item> roseItem =
			Dungeon::hero->belongings.getItem(kDriedRose);
		if (roseItem != nullptr) {
			rose_ = std::static_pointer_cast<DriedRose>(roseItem);
			rose_->ghostID = id();
			// Java: rose.ghost = this. weak_from_this is empty while the
			// constructor runs, so the self-reference is only set once the
			// GhostHero is owned by a Ref (the level's mob list).
			if (!weak_from_this().expired()) {
				rose_->ghost_ = std::static_pointer_cast<GhostHero>(
					weak_from_this().lock());
			}
		}
	}

	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"GhostHero::updateRose: Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero.lvl, DriedRose.java:595)");
	}
	// same dodge as the hero
	defenseSkill_ = Dungeon::hero->lvl + 4;
	if (rose_ == nullptr) return;
	HT = 40 + 10 * rose_->level();
}

// Java (:600-608).
spd::Ref<weapon::Weapon> DriedRose::GhostHero::weapon() {
	if (rose_ != nullptr) return rose_->weapon;
	return nullptr;
}

spd::Ref<armor::Armor> DriedRose::GhostHero::armor() {
	if (rose_ != nullptr) return rose_->armor;
	return nullptr;
}

// Java (:610-623).
bool DriedRose::GhostHero::act() {
	updateRose();

	bool shouldDamage = rose_ == nullptr;
	if (!shouldDamage) {
		if (Dungeon::hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"GhostHero::act: Dungeon.hero is null (Java NPE'd at "
				"Dungeon.hero, DriedRose.java:614)");
		}
		shouldDamage = !roseEquipped(*rose_, *Dungeon::hero) ||
		               Dungeon::hero->buff(kMagicImmune) != nullptr;
	}
	if (shouldDamage) {
		// Java: damage(1, new NoRoseDamage());
		damage(1, Char::DamageSource(kNoRoseDamageName));
	}

	if (!isAlive()) {
		return true;
	}
	return NPC::act();
}

// Java (:627-638).
int32_t DriedRose::GhostHero::attackSkill(actors::Char* target) {
	// same accuracy as the hero.
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"GhostHero::attackSkill: Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero.lvl, DriedRose.java:631)");
	}
	int32_t acc = Dungeon::hero->lvl + 9;
	if (weapon() != nullptr) {
		acc = spd::Math::toInt(
			static_cast<float>(acc) *
			weapon()->accuracyFactor(this, target));
	}
	return acc;
}

// Java (:640-647).
float DriedRose::GhostHero::attackDelay() {
	float delay = Mob::attackDelay();
	if (weapon() != nullptr) {
		delay *= weapon()->delayFactor(this);
	}
	return delay;
}

// Java (:649-652).
bool DriedRose::GhostHero::canAttack(actors::Char* enemy) {
	return Mob::canAttack(enemy) ||
	       (weapon() != nullptr && enemy != nullptr &&
	        weapon()->canReach(this, enemy->pos));
}

// Java (:654-671).
int32_t DriedRose::GhostHero::damageRoll() {
	int32_t dmg = 0;
	if (weapon() != nullptr) {
		dmg += weapon()->damageRoll(this);
		if (rose_ != nullptr) {
			const int32_t excessStr =
				rose_->ghostStrength() - weapon()->STRReq();
			if (excessStr > 0) {
				dmg += com::watabou::utils::Random::NormalIntRange(
					0, excessStr);
			}
		}
	} else if (rose_ != nullptr) {
		// 1-5 to 1-10
		dmg += com::watabou::utils::Random::NormalIntRange(
			1, rose_->ghostStrength() - 8);
	}
	return dmg;
}

// Java (:673-686).
int32_t DriedRose::GhostHero::attackProc(actors::Char* enemy,
                                         int32_t damage) {
	int32_t dmg = Mob::attackProc(enemy, damage);

	if (weapon() != nullptr) {
		dmg = weapon()->proc(this, enemy, dmg);
		if (enemy != nullptr && !enemy->isAlive() &&
		    enemy == Dungeon::hero.get()) {
			// Java: Dungeon.fail(this); GLog.n(...) -- both unported (the
			// failure screen and the message log).
		}
	}

	return dmg;
}

// Java (:688-694).
int32_t DriedRose::GhostHero::defenseProc(actors::Char* enemy,
                                          int32_t damage) {
	int32_t dmg = damage;
	if (armor() != nullptr && enemy != nullptr) {
		dmg = armor()->proc(enemy, this, dmg);
	}
	return Mob::defenseProc(enemy, dmg);
}

// Java (:696-702).
void DriedRose::GhostHero::damage(int32_t dmg,
                                  const Char::DamageSource& src) {
	Mob::damage(dmg, src);

	// for the rose status indicator
	Item::updateQuickslot();
}

// Java (:704-716).
float DriedRose::GhostHero::speed() {
	float speed = Mob::speed();

	// moves 2 tiles at a time when returning to the hero
	if (state == WANDERING && defendingPos == -1) {
		if (Dungeon::level == nullptr || Dungeon::hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"GhostHero::speed: Dungeon.level or Dungeon.hero is null "
				"(Java NPE'd at Dungeon.level.distance, DriedRose.java:711)");
		}
		if (Dungeon::level->distance(pos, Dungeon::hero->pos) > 1) {
			speed *= 2;
		}
	}

	return speed;
}

// Java (:718-727).
int32_t DriedRose::GhostHero::defenseSkill(actors::Char* enemy) {
	int32_t defense = Mob::defenseSkill(enemy);

	if (defense != 0 && armor() != nullptr) {
		defense = spd::Math::round(
			armor()->evasionFactor(*this, static_cast<float>(defense)));
	}

	return defense;
}

// Java (:729-739).
int32_t DriedRose::GhostHero::drRoll() {
	int32_t dr = Mob::drRoll();
	if (armor() != nullptr) {
		dr += com::watabou::utils::Random::NormalIntRange(armor()->DRMin(),
		                                                  armor()->DRMax());
	}
	if (weapon() != nullptr) {
		dr += com::watabou::utils::Random::NormalIntRange(
			0, weapon()->defenseFactor(this));
	}
	return dr;
}

// Java (:741-748).
int32_t DriedRose::GhostHero::glyphLevel(const char* glyphClassName) {
	if (armor() != nullptr && armor()->hasGlyph(glyphClassName, this)) {
		return spd::Math::max(Mob::glyphLevel(glyphClassName),
		                      armor()->buffedLvl());
	}
	return Mob::glyphLevel(glyphClassName);
}

// Java (:750-765).
bool DriedRose::GhostHero::interact(actors::Char* c) {
	updateRose();
	if (c == Dungeon::hero.get() && rose_ != nullptr && !rose_->talkedTo) {
		rose_->talkedTo = true;
		// Java (:755-760): Game.runOnRenderThread(... GameScene.show(new
		// WndQuest(GhostHero.this, Messages.get(GhostHero.this, "introduce")))).
		// Headless the callback runs synchronously (the MasterThievesArmband
		// rule).
		scenes::GameScene::show(spd::makeRef<windows::WndQuest>(
			*this,
			messages::Messages::get(messageClass(), "introduce").str()));
		return true;
	}
	return NPC::interact(c);
}

// Java (:767-771).
void DriedRose::GhostHero::die() {
	sayDefeated();
	Mob::die();
}

// Java (:773-784).
void DriedRose::GhostHero::destroy() {
	updateRose();
	// Java: TODO stasis?
	if (rose_ != nullptr) {
		// Java: rose.ghost = null;
		rose_->ghost_.reset();
		rose_->charge_ = 0;
		rose_->partialCharge = 0.0f;
		rose_->ghostID = -1;
	}
	Mob::destroy();
}

// Java (:786-819). The lines are GLog + audio, both unported UI: the bodies
// pick nothing rather than abort a working ghost.
void DriedRose::GhostHero::sayAppeared() {}

// Java (:821-842).
void DriedRose::GhostHero::sayBoss() {}

// Java (:844-851).
void DriedRose::GhostHero::sayDefeated() {}

// Java (:853-857).
void DriedRose::GhostHero::sayHeroKilled() {}

// Java (:859-862).
void DriedRose::GhostHero::sayAnhk() {}

// DirectableAlly's save keys, on top of Mob's.
void DriedRose::GhostHero::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	bundle.putInt(DEFEND_POS, defendingPos);
	bundle.putBool(MOVING_TO_DEFEND, movingToDefendPos);
}

void DriedRose::GhostHero::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	if (bundle.contains(DEFEND_POS)) {
		defendingPos = bundle.getInt(DEFEND_POS);
	}
	movingToDefendPos = bundle.getBoolean(MOVING_TO_DEFEND);
}

// ---------------------------------------------------------------------------
// GhostHero's AI states (DirectableAlly$Wandering/Hunting).
// ---------------------------------------------------------------------------

bool DriedRose::GhostHero::Wandering::act(bool enemyInFOV,
                                          bool justAlerted) {
	(void)justAlerted;
	GhostHero& ghost = ghost_;

	if (enemyInFOV && ghost.attacksAutomatically &&
	    !ghost.movingToDefendPos &&
	    (ghost.defendingPos == -1 || !heroFovAt(ghost.defendingPos) ||
	     ghost.canAttack(ghost.enemy))) {
		ghost.enemySeen = true;
		ghost.notice();
		ghost.alerted = true;
		ghost.state = ghost.HUNTING;
		if (ghost.enemy == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"GhostHero$Wandering::act: enemy is null (Java NPE'd at "
				"enemy.pos, DirectableAlly.java)");
		}
		ghost.target = ghost.enemy->pos;
	} else {
		ghost.enemySeen = false;

		const int32_t oldPos = ghost.pos;
		if (ghost.defendingPos != -1) {
			ghost.target = ghost.defendingPos;
		} else {
			if (Dungeon::hero == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"GhostHero$Wandering::act: Dungeon.hero is null (Java "
					"NPE'd at Dungeon.hero.pos, DirectableAlly.java)");
			}
			ghost.target = Dungeon::hero->pos;
		}
		// always move towards the hero when wandering
		if (ghost.getCloser(ghost.target)) {
			ghost.spend(1.0f / ghost.speed());
			if (ghost.pos == ghost.defendingPos) {
				ghost.movingToDefendPos = false;
			}
			return ghost.moveSprite(oldPos, ghost.pos);
		} else {
			// if it can't move closer to defending pos, then give up and
			// defend current position
			if (ghost.movingToDefendPos) {
				ghost.defendingPos = ghost.pos;
				ghost.movingToDefendPos = false;
			}
			ghost.spend(actors::Actor::TICK);
		}
	}
	return true;
}

bool DriedRose::GhostHero::Hunting::act(bool enemyInFOV,
                                        bool justAlerted) {
	GhostHero& ghost = ghost_;
	if (enemyInFOV && ghost.defendingPos != -1 &&
	    heroFovAt(ghost.defendingPos) && !ghost.canAttack(ghost.enemy)) {
		ghost.target = ghost.defendingPos;
		ghost.state = ghost.WANDERING;
		return true;
	}
	return actors::mobs::Mob::Hunting::act(enemyInFOV, justAlerted);
}

// ---------------------------------------------------------------------------
// DriedRose::ghostDirector (Java :472-488)
// ---------------------------------------------------------------------------

namespace {

// Java: public void onSelect(Integer cell) (:475-482).
void GhostDirector::onSelect(std::optional<int32_t> cell) {
	if (!cell.has_value()) return;

	watabou::noosa::Sample::instance().play(Assets::Sounds::GHOST);

	ghost_->directTocell(*cell);
}

// Java: public String prompt() (:484-487).
std::string GhostDirector::prompt() {
	return "\"" +
	       messages::Messages::get(DriedRose::GhostHero::staticMessageClass(),
	                               "direct_prompt")
	           .str() +
	       "\"";
}

}  // namespace

// ---------------------------------------------------------------------------
// GhostHero's Messages / -fno-rtti seams.
// ---------------------------------------------------------------------------

const char* DriedRose::GhostHero::javaClassName() const {
	return kGhostHeroName;
}

const messages::MessageClass* DriedRose::GhostHero::staticMessageClass() {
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
	static const messages::MessageClass kNPCClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.NPC",
		&kMobClass};
	static const messages::MessageClass kGhostClass{kGhostHeroName,
	                                                 &kNPCClass};
	return &kGhostClass;
}

const messages::MessageClass* DriedRose::GhostHero::messageClass() const {
	return staticMessageClass();
}

bool DriedRose::GhostHero::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kGhostHeroName) == 0 ||
	       std::strcmp(
		       javaClassName,
		       "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.NPC") ==
	           0 ||
	       std::strcmp(
		       javaClassName,
		       "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mob") == 0 ||
	       std::strcmp(
		       javaClassName,
		       "com.shatteredpixel.shatteredpixeldungeon.actors.Char") == 0 ||
	       std::strcmp(
		       javaClassName,
		       "com.shatteredpixel.shatteredpixeldungeon.actors.Actor") == 0;
}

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
const bool kRegisteredGhostHero = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"DriedRose$GhostHero",
	DriedRose::GhostHero);

}  // namespace

}  // namespace artifacts
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
