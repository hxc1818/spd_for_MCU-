// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndHeroInfo.
// See WndHeroInfo.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndHeroInfo.h"

#include <algorithm>
#include <array>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/IconButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TalentsPane.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoArmorAbility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoSubclass.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/utils/DeviceCompat.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

const messages::MessageClass WND_HERO_INFO = {
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndHeroInfo",
    nullptr};

class LambdaIconTab : public WndTabbed::IconTab {
public:
	LambdaIconTab(WndTabbed* owner, spd::Ref<watabou::noosa::Image> icon,
	              std::function<void(bool)> callback)
	    : IconTab(owner, std::move(icon)), callback_(std::move(callback)) {}

	void select(bool value) override {
		IconTab::select(value);
		if (callback_) callback_(value);
	}

private:
	std::function<void(bool)> callback_;
};

// The return type is Ref<Tab> so WndTabbed::add(Tab) is an exact match.
spd::Ref<WndTabbed::Tab> lambdaTab(WndTabbed* owner,
                                 spd::Ref<watabou::noosa::Image> icon,
                                 std::function<void(bool)> callback) {
	return spd::makeRef<LambdaIconTab>(owner, std::move(icon),
	                                  std::move(callback));
}

void addToWindow(const spd::Ref<ui::Window>& w) {
	if (watabou::noosa::Game::scene() != nullptr) {
		watabou::noosa::Game::scene()->addToFront(w);
	}
}

}  // namespace

class WndHeroInfo::HeroInfoTab : public watabou::noosa::ui::Component {
public:
	explicit HeroInfoTab(actors::hero::HeroClass cls) : cls_(cls) {}

protected:
	void createChildren() override {
		watabou::noosa::ui::Component::createChildren();

		title = scenes::PixelScene::renderTextBlock(
		    messages::Messages::titleCase(
		        actors::hero::heroClassTitle(cls_))
		        .str(),
		    9);
		title->hardlight(ui::Window::TITLE_COLOR);
		add(title);

		const spd::StringArray descEntries =
		    actors::hero::heroClassDesc(cls_).split("\n\n");

		for (const spd::String& entry : descEntries) {
			spd::Ref<watabou::noosa::BitmapText> block =
			    scenes::PixelScene::renderTextBlock(entry.str(), 6);
			info.push_back(block);
			add(block);
		}

		switch (cls_) {
			case actors::hero::HeroClass::WARRIOR:
			default:
				icons = {
				    spd::makeRef<sprites::ItemSprite>(
				        sprites::ItemSpriteSheet::SEAL, nullptr),
				    spd::makeRef<sprites::ItemSprite>(
				        sprites::ItemSpriteSheet::WORN_SHORTSWORD, nullptr),
				    spd::makeRef<sprites::ItemSprite>(
				        sprites::ItemSpriteSheet::SCROLL_ISAZ, nullptr)};
				break;
			case actors::hero::HeroClass::MAGE:
				icons = {
				    spd::makeRef<sprites::ItemSprite>(
				        sprites::ItemSpriteSheet::MAGES_STAFF, nullptr),
				    spd::makeRef<sprites::ItemSprite>(
				        sprites::ItemSpriteSheet::WAND_MAGIC_MISSILE,
				        nullptr),
				    spd::makeRef<sprites::ItemSprite>(
				        sprites::ItemSpriteSheet::SCROLL_ISAZ, nullptr)};
				break;
			case actors::hero::HeroClass::ROGUE:
				icons = {
				    spd::makeRef<sprites::ItemSprite>(
				        sprites::ItemSpriteSheet::ARTIFACT_CLOAK, nullptr),
				    ui::get(ui::Icons::STAIRS),
				    spd::makeRef<sprites::ItemSprite>(
				        sprites::ItemSpriteSheet::DAGGER, nullptr),
				    spd::makeRef<sprites::ItemSprite>(
				        sprites::ItemSpriteSheet::SCROLL_ISAZ, nullptr)};
				break;
			case actors::hero::HeroClass::HUNTRESS:
				icons = {
				    spd::makeRef<sprites::ItemSprite>(
				        sprites::ItemSpriteSheet::SPIRIT_BOW, nullptr),
				    ui::get(ui::Icons::GRASS),
				    spd::makeRef<sprites::ItemSprite>(
				        sprites::ItemSpriteSheet::GLOVES, nullptr),
				    spd::makeRef<sprites::ItemSprite>(
				        sprites::ItemSpriteSheet::SCROLL_ISAZ, nullptr)};
				break;
			case actors::hero::HeroClass::DUELIST:
				icons = {
				    spd::makeRef<sprites::ItemSprite>(
				        sprites::ItemSpriteSheet::RAPIER, nullptr),
				    spd::makeRef<sprites::ItemSprite>(
				        sprites::ItemSpriteSheet::WAR_HAMMER, nullptr),
				    spd::makeRef<sprites::ItemSprite>(
				        sprites::ItemSpriteSheet::THROWING_SPIKE,
				        nullptr),
				    spd::makeRef<sprites::ItemSprite>(
				        sprites::ItemSpriteSheet::SCROLL_ISAZ, nullptr)};
				break;
			case actors::hero::HeroClass::CLERIC:
				icons = {
				    spd::makeRef<sprites::ItemSprite>(
				        sprites::ItemSpriteSheet::ARTIFACT_TOME, nullptr),
				    ui::get(ui::Icons::TALENT),
				    spd::makeRef<sprites::ItemSprite>(
				        sprites::ItemSpriteSheet::CUDGEL, nullptr),
				    spd::makeRef<sprites::ItemSprite>(
				        sprites::ItemSpriteSheet::SCROLL_ISAZ, nullptr)};
				break;
		}

		for (const spd::Ref<watabou::noosa::Image>& im : icons) {
			add(im);
		}
	}

	void layout() override {
		watabou::noosa::ui::Component::layout();

		title->x =
		    (width_ - title->widthScaled()) / 2.0f;
		title->y = static_cast<float>(MARGIN);

		float pos = title->y + title->heightScaled() +
		            4.0f * static_cast<float>(MARGIN);

		for (size_t i = 0; i < info.size(); ++i) {
			info[i]->maxWidth(scenes::PixelScene::wrapWidth(
			    *info[i], static_cast<int>(width_) - 20));
			info[i]->x = 20.0f;
			info[i]->y = pos;

			if (i < icons.size() && icons[i]) {
				icons[i]->x = (20.0f - icons[i]->width) / 2.0f;
				icons[i]->y =
				    info[i]->y +
				    (info[i]->heightScaled() - icons[i]->height) / 2.0f;
				scenes::PixelScene::align(icons[i].get());
			}

			pos = info[i]->y + info[i]->heightScaled() +
			      4.0f * static_cast<float>(MARGIN);
		}

		height_ = std::max(height_, pos - 4.0f * static_cast<float>(MARGIN));
	}

private:
	actors::hero::HeroClass cls_;
	spd::Ref<watabou::noosa::BitmapText> title;
	std::vector<spd::Ref<watabou::noosa::BitmapText>> info;
	std::vector<spd::Ref<watabou::noosa::Image>> icons;
};

class WndHeroInfo::TalentInfoTab : public watabou::noosa::ui::Component {
public:
	explicit TalentInfoTab(actors::hero::HeroClass cls) : cls_(cls) {}

	// Java: @Override protected void layout() -- public wrapper for offset().
	void relayout() { layout(); }

protected:
	void createChildren() override {
		watabou::noosa::ui::Component::createChildren();

		title = scenes::PixelScene::renderTextBlock(
		    messages::Messages::titleCase(
		        messages::Messages::get(&WND_HERO_INFO, "talents"))
		        .str(),
		    9);
		title->hardlight(ui::Window::TITLE_COLOR);
		add(title);

		message = scenes::PixelScene::renderTextBlock(
		    messages::Messages::get(&WND_HERO_INFO, "talents_msg").str(), 6);
		add(message);

		// Java: ArrayList<LinkedHashMap<Talent, Integer>> talents;
		//       Talent.initClassTalents(cls, talents);
		//       talents.get(2).clear(); // T3 talents are shown with subclasses
		//       talentPane = new TalentsPane(TalentButton.Mode.INFO, talents);
		spd::ArrayList<spd::LinkedHashMap<actors::hero::Talent, int32_t>>
		    talents;
		actors::hero::talent::initClassTalents(cls_, talents);
		if (talents.size() > 2) talents.get(2).clear();
		talentPane = spd::makeRef<ui::TalentsPane>(
		    ui::TalentButton::Mode::INFO, talents);
		talentPane->init();
		add(talentPane);
	}

	void layout() override {
		watabou::noosa::ui::Component::layout();

		title->x = (width_ - title->widthScaled()) / 2.0f;
		title->y = static_cast<float>(MARGIN);
		message->maxWidth(scenes::PixelScene::wrapWidth(
		    *message, static_cast<int>(width_)));
		message->x = 0.0f;
		message->y = title->y + title->heightScaled() +
		             4.0f * static_cast<float>(MARGIN);

		// Java: talentPane.setRect(0, message.bottom() + 3*MARGIN, width, 85);
		//       height = Math.max(height, talentPane.bottom());
		if (talentPane != nullptr) {
			talentPane->setRect(
			    0.0f,
			    message->y + message->heightScaled() +
			        3.0f * static_cast<float>(MARGIN),
			    width_, 85.0f);
			height_ = std::max(height_, talentPane->bottom());
		} else {
			height_ = std::max(height_, message->y + message->heightScaled());
		}
	}

private:
	actors::hero::HeroClass cls_;
	spd::Ref<watabou::noosa::BitmapText> title;
	spd::Ref<watabou::noosa::BitmapText> message;
	spd::Ref<ui::TalentsPane> talentPane;
};

class WndHeroInfo::SubclassInfoTab : public watabou::noosa::ui::Component {
public:
	explicit SubclassInfoTab(actors::hero::HeroClass cls) : cls_(cls) {}

protected:
	void createChildren() override {
		watabou::noosa::ui::Component::createChildren();

		title = scenes::PixelScene::renderTextBlock(
		    messages::Messages::titleCase(
		        messages::Messages::get(&WND_HERO_INFO, "subclasses"))
		        .str(),
		    9);
		title->hardlight(ui::Window::TITLE_COLOR);
		add(title);

		message = scenes::PixelScene::renderTextBlock(
		    messages::Messages::get(&WND_HERO_INFO, "subclasses_msg").str(),
		    6);
		add(message);

		const std::array<actors::hero::HeroSubClass, 2> subClasses =
		    actors::hero::subClasses(cls_);

		for (const actors::hero::HeroSubClass& subCls : subClasses) {
			spd::Ref<watabou::noosa::BitmapText> desc =
			    scenes::PixelScene::renderTextBlock(
			        actors::hero::heroSubClassShortDesc(subCls).str(), 6);
			subClsDescs.push_back(desc);

			spd::Ref<InfoIconButton> info = spd::makeRef<InfoIconButton>(
			    ui::get(ui::Icons::INFO), cls_, subCls);
			info->init();
			subClsInfos.push_back(info);

			add(desc);
			add(info);
		}
	}

	void layout() override {
		watabou::noosa::ui::Component::layout();

		title->x = (width_ - title->widthScaled()) / 2.0f;
		title->y = static_cast<float>(MARGIN);
		message->maxWidth(scenes::PixelScene::wrapWidth(
		    *message, static_cast<int>(width_)));
		message->x = 0.0f;
		message->y = title->y + title->heightScaled() +
		             4.0f * static_cast<float>(MARGIN);

		float pos = message->y + message->heightScaled() +
		            4.0f * static_cast<float>(MARGIN);

		for (size_t i = 0; i < subClsDescs.size(); ++i) {
			subClsDescs[i]->maxWidth(scenes::PixelScene::wrapWidth(
			    *subClsDescs[i], static_cast<int>(width_) - 20));
			subClsDescs[i]->x = 0.0f;
			subClsDescs[i]->y = pos;

			subClsInfos[i]->setRect(
			    width_ - 20.0f,
			    subClsDescs[i]->y +
			        (subClsDescs[i]->heightScaled() - 20.0f) / 2.0f,
			    20.0f, 20.0f);

			pos = subClsDescs[i]->y + subClsDescs[i]->heightScaled() +
			      4.0f * static_cast<float>(MARGIN);
		}

		height_ = std::max(height_, pos - 4.0f * static_cast<float>(MARGIN));
	}

private:
	// Java's anonymous IconButton: on click show WndInfoSubclass.
	class InfoIconButton : public ui::IconButton {
	public:
		InfoIconButton(spd::Ref<watabou::noosa::Image> img,
		               actors::hero::HeroClass cls,
		               actors::hero::HeroSubClass subCls)
		    : IconButton(std::move(img)), cls_(cls), subCls_(subCls) {}

	protected:
		void onClick() override {
			addToWindow(spd::makeRef<WndInfoSubclass>(cls_, subCls_));
		}

	private:
		actors::hero::HeroClass cls_;
		actors::hero::HeroSubClass subCls_;
	};

	actors::hero::HeroClass cls_;
	spd::Ref<watabou::noosa::BitmapText> title;
	spd::Ref<watabou::noosa::BitmapText> message;
	std::vector<spd::Ref<watabou::noosa::BitmapText>> subClsDescs;
	std::vector<spd::Ref<InfoIconButton>> subClsInfos;
};

class WndHeroInfo::ArmorAbilityInfoTab : public watabou::noosa::ui::Component {
public:
	explicit ArmorAbilityInfoTab(actors::hero::HeroClass cls) : cls_(cls) {}

protected:
	void createChildren() override {
		watabou::noosa::ui::Component::createChildren();

		title = scenes::PixelScene::renderTextBlock(
		    messages::Messages::titleCase(
		        messages::Messages::get(&WND_HERO_INFO, "abilities"))
		        .str(),
		    9);
		title->hardlight(ui::Window::TITLE_COLOR);
		add(title);

		message = scenes::PixelScene::renderTextBlock(
		    messages::Messages::get(&WND_HERO_INFO, "abilities_msg").str(),
		    6);
		add(message);

		// Java: ArmorAbility[] abilities = cls.armorAbilities();
		const std::array<spd::Ref<actors::hero::abilities::ArmorAbility>, 3>
		    abilities = actors::hero::armorAbilities(cls_);

		for (size_t i = 0; i < abilities.size(); i++) {
			// Java: abilityDescs[i] = renderTextBlock(abilities[i].shortDesc(), 6).
			abilityDescs.push_back(scenes::PixelScene::renderTextBlock(
			    abilities[i]->shortDesc().str(), 6));
			// Java's anonymous IconButton opens WndInfoArmorAbility(cls, ab).
			auto infoBtn = spd::makeRef<AbilityInfoButton>(
			    ui::get(ui::Icons::INFO), cls_, abilities[i]);
			infoBtn->init();
			abilityInfos.push_back(infoBtn);
			add(abilityDescs.back());
			add(infoBtn);
		}
	}

	void layout() override {
		watabou::noosa::ui::Component::layout();

		title->x = (width_ - title->widthScaled()) / 2.0f;
		title->y = static_cast<float>(MARGIN);
		message->maxWidth(scenes::PixelScene::wrapWidth(
		    *message, static_cast<int>(width_)));
		message->x = 0.0f;
		message->y = title->y + title->heightScaled() +
		             4.0f * static_cast<float>(MARGIN);

		float pos = message->y + message->heightScaled() +
		            4.0f * static_cast<float>(MARGIN);

		for (size_t i = 0; i < abilityDescs.size(); i++) {
			abilityDescs[i]->maxWidth(scenes::PixelScene::wrapWidth(
			    *abilityDescs[i], static_cast<int>(width_) - 20));
			abilityDescs[i]->x = 0.0f;
			abilityDescs[i]->y = pos;

			abilityInfos[i]->setRect(
			    width_ - 20.0f,
			    abilityDescs[i]->y +
			        (abilityDescs[i]->heightScaled() - 20.0f) / 2.0f,
			    20.0f, 20.0f);

			pos = abilityDescs[i]->y + abilityDescs[i]->heightScaled() +
			      4.0f * static_cast<float>(MARGIN);
		}

		height_ = std::max(height_, pos - 4.0f * static_cast<float>(MARGIN));
	}

private:
	// Java's anonymous IconButton: on click show WndInfoArmorAbility.
	class AbilityInfoButton : public ui::IconButton {
	public:
		AbilityInfoButton(
		    spd::Ref<watabou::noosa::Image> img,
		    actors::hero::HeroClass cls,
		    spd::Ref<actors::hero::abilities::ArmorAbility> ability)
		    : IconButton(std::move(img)), cls_(cls), ability_(std::move(ability)) {
		}

	protected:
		void onClick() override {
			addToWindow(
			    spd::makeRef<WndInfoArmorAbility>(cls_, *ability_));
		}

	private:
		actors::hero::HeroClass cls_;
		spd::Ref<actors::hero::abilities::ArmorAbility> ability_;
	};

	actors::hero::HeroClass cls_;
	spd::Ref<watabou::noosa::BitmapText> title;
	spd::Ref<watabou::noosa::BitmapText> message;
	std::vector<spd::Ref<watabou::noosa::BitmapText>> abilityDescs;
	std::vector<spd::Ref<AbilityInfoButton>> abilityInfos;
};

WndHeroInfo::WndHeroInfo(actors::hero::HeroClass cl) : WndTabbed() {
	spd::Ref<watabou::noosa::Image> tabIcon;
	switch (cl) {
		case actors::hero::HeroClass::WARRIOR:
		default:
			tabIcon = spd::makeRef<sprites::ItemSprite>(
			    sprites::ItemSpriteSheet::SEAL, nullptr);
			break;
		case actors::hero::HeroClass::MAGE:
			tabIcon = spd::makeRef<sprites::ItemSprite>(
			    sprites::ItemSpriteSheet::MAGES_STAFF, nullptr);
			break;
		case actors::hero::HeroClass::ROGUE:
			tabIcon = spd::makeRef<sprites::ItemSprite>(
			    sprites::ItemSpriteSheet::ARTIFACT_CLOAK, nullptr);
			break;
		case actors::hero::HeroClass::HUNTRESS:
			tabIcon = spd::makeRef<sprites::ItemSprite>(
			    sprites::ItemSpriteSheet::SPIRIT_BOW, nullptr);
			break;
		case actors::hero::HeroClass::DUELIST:
			tabIcon = spd::makeRef<sprites::ItemSprite>(
			    sprites::ItemSpriteSheet::RAPIER, nullptr);
			break;
		case actors::hero::HeroClass::CLERIC:
			tabIcon = spd::makeRef<sprites::ItemSprite>(
			    sprites::ItemSpriteSheet::ARTIFACT_TOME, nullptr);
			break;
	}

	int finalHeight = MIN_HEIGHT;

	heroInfo = spd::makeRef<HeroInfoTab>(cl);
	heroInfo->init();
	add(heroInfo);
	heroInfo->setSize(static_cast<float>(WIDTH),
	                  static_cast<float>(MIN_HEIGHT));
	finalHeight = std::max(finalHeight, static_cast<int>(heroInfo->height()));

	add(lambdaTab(
	    this, tabIcon, [this](bool value) {
		    heroInfo->visible = heroInfo->active = value;
	    }));

	talentInfo = spd::makeRef<TalentInfoTab>(cl);
	talentInfo->init();
	add(talentInfo);
	talentInfo->setSize(static_cast<float>(WIDTH),
	                    static_cast<float>(MIN_HEIGHT));
	finalHeight = std::max(finalHeight, static_cast<int>(talentInfo->height()));

	add(lambdaTab(
	    this, ui::get(ui::Icons::TALENT), [this](bool value) {
		    talentInfo->visible = talentInfo->active = value;
	    }));

	if (Badges::isUnlocked(Badges::Badge::BOSS_SLAIN_2) ||
	    watabou::utils::DeviceCompat::isDebug()) {
		subclassInfo = spd::makeRef<SubclassInfoTab>(cl);
		subclassInfo->init();
		add(subclassInfo);
		subclassInfo->setSize(static_cast<float>(WIDTH),
		                      static_cast<float>(MIN_HEIGHT));
		finalHeight =
		    std::max(finalHeight, static_cast<int>(subclassInfo->height()));

		add(lambdaTab(
		    this,
		    spd::makeRef<sprites::ItemSprite>(
		        sprites::ItemSpriteSheet::MASK, nullptr),
		    [this](bool value) {
			    subclassInfo->visible = subclassInfo->active = value;
		    }));
	}

	if (Badges::isUnlocked(Badges::Badge::BOSS_SLAIN_4) ||
	    watabou::utils::DeviceCompat::isDebug()) {
		abilityInfo = spd::makeRef<ArmorAbilityInfoTab>(cl);
		abilityInfo->init();
		add(abilityInfo);
		abilityInfo->setSize(static_cast<float>(WIDTH),
		                     static_cast<float>(MIN_HEIGHT));
		finalHeight =
		    std::max(finalHeight, static_cast<int>(abilityInfo->height()));

		add(lambdaTab(
		    this,
		    spd::makeRef<sprites::ItemSprite>(
		        sprites::ItemSpriteSheet::CROWN, nullptr),
		    [this](bool value) {
			    abilityInfo->visible = abilityInfo->active = value;
		    }));
	}

	resize(WIDTH, finalHeight);

	layoutTabs();
	talentInfo->relayout();

	select(0);
}

void WndHeroInfo::offset(int xOffset, int yOffset) {
	ui::Window::offset(xOffset, yOffset);
	if (talentInfo) talentInfo->relayout();
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
