// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndRanking.
// See WndRanking.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndRanking.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/QuickSlot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/EscapeCrystal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/Trinket.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/HeroSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BadgesGrid.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BadgesList.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Button.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/CheckBox.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/IconButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ItemSlot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TalentButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TalentsPane.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/DungeonSeed.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/IconTitle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoItem.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndMessage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndScoreBreakdown.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/ColorBlock.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/DeviceCompat.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

WndRanking* WndRanking::INSTANCE = nullptr;

namespace {

const messages::MessageClass WND_RANKING = {
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndRanking", nullptr};
const messages::MessageClass STATS_TAB = {
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndRanking$StatsTab",
    &WND_RANKING};

// JVM binary names for Java's instanceof-based lookups (no RTTI).
const char* const kTrinket =
    "com.shatteredpixel.shatteredpixeldungeon.items.trinkets.Trinket";
const char* const kEscapeCrystal =
    "com.shatteredpixel.shatteredpixeldungeon.items.quest.EscapeCrystal";
const char* const kEquipableItem =
    "com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem";
const char* const kWand =
    "com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
// Java: NumberFormat.getInstance(Messages.locale()).format(value).
// NumberFormat is not ported; English grouping is used.
std::string formatNumber(long long value) {
	const bool negative = value < 0;
	std::string digits =
	    std::to_string(negative ? -value : value);
	std::string out;
	int count = 0;
	for (auto it = digits.rbegin(); it != digits.rend(); ++it) {
		if (count == 3) {
			out.push_back(',');
			count = 0;
		}
		out.push_back(*it);
		++count;
	}
	if (negative) out.push_back('-');
	return std::string(out.rbegin(), out.rend());
}

void addToWindow(const spd::Ref<ui::Window>& w) {
	if (watabou::noosa::Game::scene() != nullptr) {
		watabou::noosa::Game::scene()->addToFront(w);
	}
}

}  // namespace

// ------------------------------------------------------------ RankingTab

class WndRanking::RankingTab : public IconTab {
public:
	RankingTab(WndRanking* owner, spd::Ref<watabou::noosa::Image> icon,
	           watabou::noosa::Group* page)
	    : IconTab(owner, std::move(icon)), page_(page) {}

	void select(bool value) override {
		IconTab::select(value);
		if (page_ != nullptr) {
			page_->visible = page_->active = selected;
		}
	}

private:
	watabou::noosa::Group* page_;
};

// -------------------------------------------------------------- StatsTab

class WndRanking::StatsTab : public watabou::noosa::Group {
public:
	explicit StatsTab(Rankings::Record& rec) : rec_(&rec) {
		std::string heroClass;
		if (record().heroClass) {
			heroClass = actors::hero::heroClassName(*record().heroClass);
		}
		if (Dungeon::hero) {
			heroClass = Dungeon::hero->className().str();
		}

		spd::Ref<IconTitle> title = spd::makeRef<IconTitle>();
		if (record().heroClass) {
			title->icon(actors::sprites::HeroSprite::avatar(
			    *record().heroClass, record().armorTier));
		}
		title->label(messages::Messages::upperCase(messages::Messages::get(
		                 &STATS_TAB, "title", record().herolevel,
		                 spd::String(heroClass)))
		                 .str());
		title->color(ui::Window::TITLE_COLOR);
		title->setRect(0.0f, 0.0f, static_cast<float>(WIDTH), 0.0f);
		add(title);

		if (Dungeon::hero && Dungeon::seed != -1) {
			GAP--;
		}

		float pos = title->bottom() + 1.0f;

		spd::Ref<watabou::noosa::BitmapText> date =
		    scenes::PixelScene::renderTextBlock(
		        record().date.value_or(spd::String()).str(), 7);
		date->hardlight(0xCCCCCC);
		date->x = 0.0f;
		date->y = pos;
		add(date);

		spd::Ref<watabou::noosa::BitmapText> version =
		    scenes::PixelScene::renderTextBlock(
		        record().version.value_or(spd::String()).str(), 7);
		version->hardlight(0xCCCCCC);
		version->x = static_cast<float>(WIDTH) - version->widthScaled();
		version->y = pos;
		add(version);

		pos = date->y + date->heightScaled() + 5.0f;

		if (Dungeon::hero == nullptr) {
			pos = statSlot(*this,
			               messages::Messages::get(&STATS_TAB, "score").str(),
			               formatNumber(record().score), pos);
			pos += static_cast<float>(GAP);

			spd::Ref<watabou::noosa::Image> errorIcon =
			    ui::get(ui::Icons::WARNING);
			errorIcon->y = pos;
			add(errorIcon);

			spd::Ref<watabou::noosa::BitmapText> errorText =
			    scenes::PixelScene::renderTextBlock(
			        messages::Messages::get(&WND_RANKING, "error").str(),
			        6);
			errorText->maxWidth(scenes::PixelScene::wrapWidth(
			    *errorText,
			    static_cast<int>(static_cast<float>(WIDTH) - errorIcon->width -
			                     static_cast<float>(GAP))));
			errorText->x = errorIcon->width + static_cast<float>(GAP);
			errorText->y =
			    pos + (errorIcon->height - errorText->heightScaled()) / 2.0f;
			add(errorText);
		} else {
			spd::Ref<actors::hero::Hero> hero = Dungeon::hero;

			pos = statSlot(*this,
			               messages::Messages::get(&STATS_TAB, "score").str(),
			               formatNumber(Statistics::totalScore), pos);

			spd::Ref<ui::IconButton> scoreInfo =
			    spd::makeRef<ScoreInfoButton>();
			scoreInfo->init();
			scoreInfo->setSize(16.0f, 16.0f);
			scoreInfo->setPos(static_cast<float>(WIDTH) -
			                      scoreInfo->width(),
			                  pos - 10.0f - static_cast<float>(GAP));
			add(scoreInfo);

			pos += static_cast<float>(GAP);

			const int strBonus = hero->STR() - hero->STR_;
			if (strBonus > 0) {
				pos = statSlot(
				    *this,
				    messages::Messages::get(&STATS_TAB, "str").str(),
				    std::to_string(hero->STR_) + " + " +
				        std::to_string(strBonus),
				    pos);
			} else if (strBonus < 0) {
				pos = statSlot(
				    *this,
				    messages::Messages::get(&STATS_TAB, "str").str(),
				    std::to_string(hero->STR_) + " - " +
				        std::to_string(-strBonus),
				    pos);
			} else {
				pos = statSlot(
				    *this,
				    messages::Messages::get(&STATS_TAB, "str").str(),
				    std::to_string(hero->STR()), pos);
			}

			pos = statSlot(
			    *this,
			    messages::Messages::get(&STATS_TAB, "duration").str(),
			    formatNumber(static_cast<int>(Statistics::duration)), pos);

			if (Statistics::highestAscent == 0) {
				pos = statSlot(
				    *this,
				    messages::Messages::get(&STATS_TAB, "depth").str(),
				    formatNumber(Statistics::deepestFloor), pos);
			} else {
				pos = statSlot(
				    *this,
				    messages::Messages::get(&STATS_TAB, "ascent").str(),
				    formatNumber(Statistics::highestAscent), pos);
			}

			if (Dungeon::seed != -1) {
				if (Dungeon::daily) {
					pos = statSlot(
					    *this,
					    messages::Messages::get(
					        &STATS_TAB,
					        Dungeon::dailyReplay ? "replay_for"
					                             : "daily_for")
					        .str(),
					    "_" + Dungeon::customSeedText.str() + "_", pos);
				} else if (!Dungeon::customSeedText.empty()) {
					pos = statSlot(
					    *this,
					    messages::Messages::get(&STATS_TAB,
					                            "custom_seed")
					        .str(),
					    "_" + Dungeon::customSeedText.str() + "_", pos);
				} else {
					pos = statSlot(
					    *this,
					    messages::Messages::get(&STATS_TAB, "seed").str(),
					    utils::DungeonSeed::convertToCode(Dungeon::seed)
					        .str(),
					    pos);
				}
			} else {
				pos += static_cast<float>(GAP) + 5.0f;
			}

			pos += static_cast<float>(GAP);

			pos = statSlot(
			    *this,
			    messages::Messages::get(&STATS_TAB, "enemies").str(),
			    formatNumber(Statistics::enemiesSlain), pos);
			pos = statSlot(
			    *this,
			    messages::Messages::get(&STATS_TAB, "gold").str(),
			    formatNumber(Statistics::goldCollected), pos);
			pos = statSlot(
			    *this,
			    messages::Messages::get(&STATS_TAB, "food").str(),
			    formatNumber(Statistics::foodEaten), pos);
			pos = statSlot(
			    *this,
			    messages::Messages::get(&STATS_TAB, "alchemy").str(),
			    formatNumber(Statistics::itemsCrafted), pos);
		}

		const int buttontop = HEIGHT - 16;

		if (Dungeon::hero != nullptr && Dungeon::seed != -1 &&
		    !Dungeon::daily &&
		    (watabou::utils::DeviceCompat::isDebug() ||
		     Badges::isUnlocked(Badges::Badge::VICTORY))) {
			spd::Ref<watabou::noosa::Image> icon = ui::get(ui::Icons::SEED);
			spd::Ref<ui::RedButton> btnSeed = ui::RedButton::create(
			    messages::Messages::get(&STATS_TAB, "copy_seed").str());
			btnSeed->setOnClick([icon]() {
				const std::vector<std::string> options{
				    messages::Messages::get(&STATS_TAB, "copy_seed_copy")
				        .str(),
				    messages::Messages::get(&STATS_TAB, "copy_seed_cancel")
				        .str()};
				spd::Ref<SeedOptions> opts = spd::makeRef<SeedOptions>(
				    icon,
				    messages::Messages::get(&STATS_TAB, "copy_seed")
				        .str(),
				    messages::Messages::get(&STATS_TAB,
				                            "copy_seed_desc")
				        .str(),
				    options, icon);
				addToWindow(opts);
			});
			if (utils::DungeonSeed::convertFromText(
			        SPDSettings::customSeed()) == Dungeon::seed) {
				icon->hardlight(1.0f, 1.5f, 0.67f);
			}
			btnSeed->icon(icon);
			btnSeed->setRect(0.0f, static_cast<float>(buttontop),
			                 115.0f, 16.0f);
			add(btnSeed);
		}
	}

private:
	// Java's anonymous WndOptions subclass in the seed button.
	class SeedOptions : public WndOptions {
	public:
		SeedOptions(spd::Ref<watabou::noosa::Image> icon,
		            const std::string& title, const std::string& message,
		            const std::vector<std::string>& options,
		            spd::Ref<watabou::noosa::Image> seedIcon)
		    : WndOptions(icon, title, message, options),
		      seedIcon_(std::move(seedIcon)) {}

	protected:
		void onSelect(int index) override {
			WndOptions::onSelect(index);
			if (index == 0) {
				SPDSettings::customSeed(
				    utils::DungeonSeed::convertToCode(Dungeon::seed).str());
				if (seedIcon_) seedIcon_->hardlight(1.0f, 1.5f, 0.67f);
			}
		}

	private:
		spd::Ref<watabou::noosa::Image> seedIcon_;
	};

	// Java's anonymous IconButton for the score breakdown.
	class ScoreInfoButton : public ui::IconButton {
	public:
		ScoreInfoButton() : IconButton(ui::get(ui::Icons::INFO)) {}

	protected:
		void onClick() override {
			addToWindow(
			    scenes::PixelScene::makeRestorableWindow<WndScoreBreakdown>());
		}
	};

	int GAP = 4;

	Rankings::Record* rec_ = nullptr;

	Rankings::Record& record() { return *rec_; }

	float statSlot(watabou::noosa::Group& parent, const std::string& label,
	               const std::string& value, float pos) {
		int size = 7;
		spd::Ref<watabou::noosa::BitmapText> txt;
		do {
			txt = scenes::PixelScene::renderTextBlock(label, size);
			size--;
		} while (size > 0 &&
		         txt->widthScaled() >= static_cast<float>(WIDTH) * 0.55f);
		txt->x = 0.0f;
		txt->y = pos + (6.0f - txt->heightScaled()) / 2.0f;
		scenes::PixelScene::align(txt.get());
		parent.add(txt);

		size = 7;
		do {
			txt = scenes::PixelScene::renderTextBlock(value, size);
			size--;
		} while (size > 0 &&
		         txt->widthScaled() >= static_cast<float>(WIDTH) * 0.45f);
		txt->x = static_cast<float>(WIDTH) * 0.55f;
		txt->y = pos + (6.0f - txt->heightScaled()) / 2.0f;
		scenes::PixelScene::align(txt.get());
		parent.add(txt);

		return pos + static_cast<float>(GAP) + txt->heightScaled();
	}
};

// ------------------------------------------------------------ TalentsTab

class WndRanking::TalentsTab : public watabou::noosa::Group {
public:
	explicit TalentsTab(WndRanking* owner) {
		// Java: camera = WndRanking.this.camera. The pane below is a
		// ScrollPane and its layout dereferences camera(), so the tab must
		// have one before it is parented (the port's setRect lays out at
		// once).
		camera_ = owner->camera();
		if (!Dungeon::hero) return;

		int tiers = 1;
		if (Dungeon::hero->lvl >= 6) tiers++;
		if (Dungeon::hero->lvl >= 12 &&
		    Dungeon::hero->subClass != actors::hero::HeroSubClass::NONE) {
			tiers++;
		}
		if (Dungeon::hero->lvl >= 20 && Dungeon::hero->armorAbility) {
			tiers++;
		}
		while (Dungeon::hero->talents.size() > tiers) {
			Dungeon::hero->talents.remove(Dungeon::hero->talents.size() - 1);
		}

		spd::Ref<ui::TalentsPane> p =
		    ui::TalentsPane::create(ui::TalentButton::Mode::INFO);
		add(p);
		p->setRect(0.0f, 0.0f, static_cast<float>(WIDTH),
		           static_cast<float>(HEIGHT));
	}
};

// -------------------------------------------------------------- ItemsTab

// Java (:353-433): the equipped items, the quickslot row and the Escape
// Crystal vault button. Java's `width` inside this inner class is the
// enclosing WndRanking Window's field; the port spells the WIDTH constant
// (same 115).
class WndRanking::ItemsTab : public watabou::noosa::Group {
public:
	ItemsTab() {
		if (!Dungeon::hero) return;

		actors::hero::Belongings& stuff = Dungeon::hero->belongings;
		float pos = 0.0f;
		addItem(stuff.weapon_, pos);
		addItem(stuff.armor_, pos);
		addItem(stuff.artifact_, pos);
		addItem(stuff.misc_, pos);
		addItem(stuff.ring_, pos);

		pos = 0.0f;

		// Java: for (i < QuickSlot.SIZE) if
		// (Dungeon.quickslot.isNonePlaceholder(i)) slotsActive++;
		int slotsActive = 0;
		for (int i = 0; i < QuickSlot::SIZE; i++) {
			if (Dungeon::quickslot.isNonePlaceholder(i)) {
				slotsActive++;
			}
		}

		// Java: Trinket trinket = stuff.getItem(Trinket.class);
		const spd::Ref<items::Item> trinket = stuff.getItem(kTrinket);
		if (trinket != nullptr) {
			slotsActive++;
		}

		// Java: Math.min(28, ((WIDTH - slotsActive + 1) / (float)slotsActive)).
		// With no active slots Java divides by zero into infinity and min()
		// picks 28; the loop below then adds nothing.
		const float slotWidth =
		    std::min(28.0f, static_cast<float>(WIDTH - slotsActive + 1) /
		                        static_cast<float>(slotsActive));

		for (int i = -1; i < QuickSlot::SIZE; i++) {
			spd::Ref<items::Item> item;
			if (i == -1) {
				item = trinket;
			} else if (Dungeon::quickslot.isNonePlaceholder(i)) {
				item = Dungeon::quickslot.getItem(i);
			}
			if (item != nullptr) {
				spd::Ref<QuickSlotButton> slot =
				    spd::makeRef<QuickSlotButton>(item);
				slot->init();
				slot->setRect(pos, 120.0f, slotWidth, 23.0f);
				scenes::PixelScene::align(slot.get());
				add(slot);
				pos += slotWidth + 1.0f;
			}
		}

		// Java: EscapeCrystal crystal =
		//     Dungeon.hero.belongings.getItem(EscapeCrystal.class);
		const spd::Ref<items::Item> crystalItem =
		    stuff.getItem(kEscapeCrystal);
		if (crystalItem != nullptr) {
			spd::Ref<VaultButton> vaultInv = spd::makeRef<VaultButton>(
			    std::static_pointer_cast<items::quest::EscapeCrystal>(
			        crystalItem));
			vaultInv->init();
			vaultInv->setRect(static_cast<float>(WIDTH) - 16.0f, 2.0f,
			                  16.0f, 16.0f);
			add(vaultInv);
		}
	}

	// Java (:590-628): an ItemSlot with a background block, tinted for
	// cursed/unknown items.
	class QuickSlotButton : public ui::ItemSlot {
	public:
		explicit QuickSlotButton(spd::Ref<items::Item> item)
		    : ItemSlot(std::move(item)) {}

	protected:
		void createChildren() override {
			bg = spd::makeRef<watabou::noosa::ColorBlock>(1.0f, 1.0f,
			                                             0x9953564D);
			add(bg);
			ItemSlot::createChildren();
			// Java tints bg in the constructor, which runs createChildren()
			// first; C++ runs createChildren() from init(), so the tint is
			// applied here instead (same result, different order).
			if (item_ != nullptr) {
				if (item_->cursed && item_->cursedKnown) {
					bg->ra = 0.2f;
					bg->ga = -0.1f;
				} else if (!item_->isIdentified()) {
					bg->ra = 0.1f;
					bg->ba = 0.1f;
				}
			}
		}

		void layout() override {
			bg->x = x_;
			bg->y = y_;
			bg->size(width_, height_);
			ItemSlot::layout();
		}

		void onPointerDown() override {
			bg->brightness(1.5f);
			watabou::noosa::Sample::instance().play(Assets::Sounds::CLICK,
			                                       0.7f, 0.7f);
		}

		void onPointerUp() override { bg->brightness(1.0f); }

		void onClick() override {
			addToWindow(spd::makeRef<WndInfoItem>(item_));
		}

	private:
		spd::Ref<watabou::noosa::ColorBlock> bg;
	};

	// Java (:415-425): the Escape Crystal vault inventory button.
	class VaultButton : public ui::IconButton {
	public:
		explicit VaultButton(spd::Ref<items::quest::EscapeCrystal> crystal)
		    : IconButton(spd::makeRef<sprites::ItemSprite>(
		          sprites::ItemSpriteSheet::ESCAPE)),
		      crystal_(std::move(crystal)) {}

	protected:
		void onClick() override;

	private:
		spd::Ref<items::quest::EscapeCrystal> crystal_;
	};

private:
	void addItem(const spd::Ref<items::Item>& item, float& pos) {
		if (!item) return;
		spd::Ref<ItemButton> slot = spd::makeRef<ItemButton>(item);
		slot->init();
		slot->setRect(0.0f, pos, static_cast<float>(WIDTH),
		              static_cast<float>(ItemButton::HEIGHT));
		add(slot);
		pos += slot->height() + 1.0f;
	}

	// Java (:516-588): equipped-item row with tinted 28x23 icon box and name.
	class ItemButton : public ui::Button {
	public:
		static constexpr int HEIGHT = 23;

		explicit ItemButton(spd::Ref<items::Item> item)
		    : item_(std::move(item)) {}

	protected:
		void createChildren() override {
			bg_ = spd::makeRef<watabou::noosa::ColorBlock>(
			    28.0f, static_cast<float>(HEIGHT), 0x9953564D);
			add(bg_);

			slot_ = spd::makeRef<ui::ItemSlot>();
			slot_->init();
			// Disable inner PointerArea so clicks on the icon box go to this
			// button, while visible stays true to draw sprite and badges.
			slot_->active = false;
			add(slot_);

			name_ = scenes::PixelScene::renderTextBlock(7);
			add(name_);

			ui::Button::createChildren();

			if (item_ != nullptr) {
				slot_->item(item_);
				if (item_->cursed && item_->cursedKnown) {
					bg_->ra = +0.3f;
					bg_->ga = -0.15f;
					bg_->ba = -0.15f;
				} else if (!item_->isIdentified()) {
					if ((item_->isInstanceOf(kEquipableItem) ||
					     item_->isInstanceOf(kWand)) &&
					    item_->cursedKnown) {
						bg_->ba = +0.3f;
						bg_->ra = -0.1f;
					} else {
						bg_->ra = +0.35f;
						bg_->ba = +0.35f;
					}
				}
			}
		}

		void layout() override {
			bg_->x = x_;
			bg_->y = y_;

			slot_->setRect(x_, y_, 28.0f, static_cast<float>(HEIGHT));
			scenes::PixelScene::align(slot_.get());

			if (item_ != nullptr) {
				const int maxW = std::max(
				    1, static_cast<int>(width_ - slot_->width() - 2.0f));
				name_->maxWidth(scenes::PixelScene::wrapWidth(*name_, maxW));
				name_->text(messages::Messages::titleCase(item_->name()).str());
				name_->measure();
				name_->x = slot_->right() + 2.0f;
				name_->y = y_ + (height_ - name_->heightScaled()) / 2.0f;
				scenes::PixelScene::align(name_.get());
			}

			ui::Button::layout();
		}

		void onPointerDown() override {
			bg_->brightness(1.5f);
			watabou::noosa::Sample::instance().play(Assets::Sounds::CLICK,
			                                       0.7f, 0.7f);
		}

		void onPointerUp() override { bg_->brightness(1.0f); }

		void onClick() override {
			addToWindow(spd::makeRef<WndInfoItem>(item_));
		}

	private:
		spd::Ref<items::Item> item_;
		spd::Ref<ui::ItemSlot> slot_;
		spd::Ref<watabou::noosa::ColorBlock> bg_;
		spd::Ref<watabou::noosa::BitmapText> name_;
	};
};

// Java (:435-442): the vault inventory window -- the same ItemsTab over the
// belongings the Escape Crystal swapped in.
class WndRanking::WndVaultItems : public ui::Window {
public:
	WndVaultItems() {
		resize(WIDTH, HEIGHT);
		add(spd::makeRef<ItemsTab>());
	}
};

// Java (:415-425) onClick: preserve the crystal's stored bundle around the
// belongings swap, then open the vault window.
void WndRanking::ItemsTab::VaultButton::onClick() {
	// Java: Bundle items = crystal.storedItems;
	std::optional<spd::Bundle> items = crystal_->storedItems;
	crystal_->restoreHeroBelongings(*Dungeon::hero, nullptr);
	crystal_->storedItems = items;  // want to preserve this
	// Java: ShatteredPixelDungeon.scene().addToFront(new WndVaultItems());
	if (watabou::noosa::Game::scene() != nullptr) {
		watabou::noosa::Game::scene()->addToFront(
		    spd::makeRef<WndVaultItems>());
	}
}

// Port-only: see WndRanking.h.
spd::Ref<watabou::noosa::Group> WndRanking::createItemsTab() {
	return spd::makeRef<ItemsTab>();
}

// ------------------------------------------------------------- BadgesTab

class WndRanking::BadgesTab : public watabou::noosa::Group {
public:
	explicit BadgesTab(WndRanking* owner) {
		// Java: camera = WndRanking.this.camera.
		camera_ = owner->camera();
		// Java: Badges.filterReplacedBadges(false).size() <= 8 ? new
		// BadgesList(false) : new BadgesGrid(false).
		if (Badges::filterReplacedBadges(false).size() <= 8) {
			spd::Ref<ui::BadgesList> list = ui::BadgesList::create(false);
			add(list);
			list->setRect(0.0f, 0.0f, static_cast<float>(WIDTH),
			              static_cast<float>(HEIGHT));
		} else {
			spd::Ref<ui::BadgesGrid> grid = spd::makeRef<ui::BadgesGrid>(false);
			add(grid);
			grid->setRect(0.0f, 0.0f, static_cast<float>(WIDTH),
			              static_cast<float>(HEIGHT));
		}
	}
};

// --------------------------------------------------------- ChallengesTab

class WndRanking::ChallengesTab : public watabou::noosa::Group {
public:
	explicit ChallengesTab(WndRanking* owner) {
		// Java: camera = WndRanking.this.camera.
		camera_ = owner->camera();
		float pos = 0.0f;

		for (size_t i = 0; i < Challenges::NAME_IDS.size(); ++i) {
			const std::string challenge = Challenges::NAME_IDS[i];

			spd::Ref<ui::CheckBox> cb = ui::CheckBox::create(
			    messages::Messages::titleCase(
			        messages::Messages::get("challenges." +
			                                challenge))
			        .str());
			cb->checked((Dungeon::challenges & Challenges::MASKS[i]) != 0);
			cb->active = false;

			if (i > 0) {
				pos += 1.0f;
			}
			cb->setRect(0.0f, pos, static_cast<float>(WIDTH) - 16.0f, 15.0f);
			add(cb);

			spd::Ref<ChallengeInfoButton> info =
			    spd::makeRef<ChallengeInfoButton>(challenge);
			info->init();
			info->setRect(cb->right(), pos, 16.0f, 15.0f);
			add(info);

			pos = cb->bottom();
		}
	}

private:
	class ChallengeInfoButton : public ui::IconButton {
	public:
		explicit ChallengeInfoButton(const std::string& challenge)
		    : IconButton(ui::get(ui::Icons::INFO)), challenge_(challenge) {}

	protected:
		void onClick() override {
			addToWindow(spd::makeRef<WndMessage>(
			    messages::Messages::get("challenges." + challenge_ +
			                            "_desc")
			        .str()));
		}

	private:
		std::string challenge_;
	};
};

// --------------------------------------------------------------- WndRanking

WndRanking::WndRanking(const Rankings::Record& rec)
    : WndTabbed(), record(rec) {
	resize(WIDTH, HEIGHT);

	if (INSTANCE != nullptr) {
		INSTANCE->hide();
	}
	INSTANCE = this;

	gameID = rec.gameID;

	// Java (:93-101): try { Badges.loadGlobal();
	//   Rankings.INSTANCE.loadGameData( rec ); createControls(); }
	// catch ( Exception e ) { ... Dungeon.hero = null; createControls(); }
	// The no-exceptions port keeps the same effect for a record without game
	// data (loadGameData clears the hero and returns); malformed data aborts
	// loudly instead of being caught (the port's Bundle policy).
	Badges::loadGlobal();
	Rankings::INSTANCE.loadGameData(record);
	createControls();
}

void WndRanking::createControls() {
	if (Dungeon::hero != nullptr) {
		const std::vector<ui::Icons> icons{
		    ui::Icons::RANKINGS, ui::Icons::TALENT, ui::Icons::BACKPACK_LRG,
		    ui::Icons::BADGES, ui::Icons::CHALLENGE_COLOR};

		std::vector<spd::Ref<watabou::noosa::Group>> pages;
		pages.push_back(spd::makeRef<StatsTab>(record));
		pages.push_back(spd::makeRef<TalentsTab>(this));
		pages.push_back(spd::makeRef<ItemsTab>());
		pages.push_back(spd::makeRef<BadgesTab>(this));
		if (Dungeon::challenges != 0) {
			pages.push_back(spd::makeRef<ChallengesTab>(this));
		}

		for (size_t i = 0; i < pages.size(); ++i) {
			add(pages[i]);
			spd::Ref<WndTabbed::Tab> rankingTab = spd::makeRef<RankingTab>(
			    this, ui::get(icons[i]), pages[i].get());
			add(rankingTab);
		}

		layoutTabs();
		select(0);
	} else {
		spd::Ref<StatsTab> tab = spd::makeRef<StatsTab>(record);
		add(tab);
	}
}

void WndRanking::destroy() {
	WndTabbed::destroy();
	if (INSTANCE == this) {
		INSTANCE = nullptr;
	}
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
