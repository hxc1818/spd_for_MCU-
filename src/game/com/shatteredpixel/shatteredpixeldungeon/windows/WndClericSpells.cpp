// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndClericSpells.
// See WndClericSpells.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndClericSpells.h"

#include <string>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/GuidingLight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/IconTitle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"
#include "game/com/watabou/noosa/ColorBlock.h"
#include "game/com/watabou/utils/DeviceCompat.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

// Messages.get(this, ...) chain: WndClericSpells -> Window -> Object.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kWindowClass{
    "com.shatteredpixel.shatteredpixeldungeon.ui.Window", &kObjectClass};
const messages::MessageClass kWndClericSpellsClass{
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndClericSpells",
    &kWindowClass};

// Java's anonymous IconButton that toggles cast/info mode.
class ClericInfoButton : public ui::IconButton {
public:
	ClericInfoButton(WndClericSpells* parent, items::artifacts::HolyTome* tome,
	                 actors::hero::Hero* cleric, bool info)
	    : IconButton(info ? spd::makeRef<sprites::ItemSprite>(tome)
	                      : ui::get(ui::Icons::INFO)),
	      parent_(parent),
	      tome_(tome),
	      cleric_(cleric),
	      info_(info) {
		init();
	}

protected:
	void onClick() override {
		ui::IconButton::onClick();
		// Java: GameScene.show(new WndClericSpells(tome, cleric, !info));
		//       hide();
		if (tome_ != nullptr && cleric_ != nullptr) {
			scenes::GameScene::show(spd::makeRef<WndClericSpells>(
			    *tome_, *cleric_, !info_));
		}
		parent_->hide();
	}

private:
	WndClericSpells* parent_;
	items::artifacts::HolyTome* tome_;
	actors::hero::Hero* cleric_;
	bool info_;
};

}  // namespace

// Java: public WndClericSpells(HolyTome tome, Hero cleric, boolean info)
WndClericSpells::WndClericSpells(items::artifacts::HolyTome& tome,
                                 actors::hero::Hero& cleric, bool info)
    : Window() {
	// Java: IconTitle title;
	//       if (!info) title = new IconTitle(new ItemSprite(tome),
	//           Messages.titleCase(Messages.get(this, "cast_title")));
	//       else title = new IconTitle(Icons.INFO.get(),
	//           Messages.titleCase(Messages.get(this, "info_title")));
	//       title.setRect(0, 0, WIDTH, 0);
	//       add(title);
	spd::Ref<IconTitle> title;
	if (!info) {
		title = spd::makeRef<IconTitle>(
		    spd::makeRef<sprites::ItemSprite>(&tome),
		    messages::Messages::titleCase(
		        messages::Messages::get(&kWndClericSpellsClass, "cast_title"))
		        .str());
	} else {
		title = spd::makeRef<IconTitle>(
		    ui::get(ui::Icons::INFO),
		    messages::Messages::titleCase(
		        messages::Messages::get(&kWndClericSpellsClass, "info_title"))
		        .str());
	}
	title->setRect(0.0f, 0.0f, static_cast<float>(WIDTH), 0.0f);
	add(title);

	// Java: IconButton btnInfo = new IconButton(
	//           info ? new ItemSprite(tome) : Icons.INFO.get()) {...};
	//       btnInfo.setRect(WIDTH-16, 0, 16, 16);
	//       add(btnInfo);
	spd::Ref<ClericInfoButton> btnInfo =
	    spd::makeRef<ClericInfoButton>(this, &tome, &cleric, info);
	btnInfo->setRect(static_cast<float>(WIDTH - 16), 0.0f, 16.0f, 16.0f);
	add(btnInfo);

	// Java: RenderedTextBlock msg;
	//       if (info) msg = ... "info_desc";
	//       else if (DeviceCompat.isDesktop()) ... "cast_desc_desktop";
	//       else ... "cast_desc_mobile";
	//       msg.maxWidth(WIDTH);
	//       msg.setPos(0, title.bottom()+4);
	//       add(msg);
	spd::Ref<ui::RenderedTextBlock> msg;
	if (info) {
		msg = spd::makeRef<ui::RenderedTextBlock>(
		    messages::Messages::get(&kWndClericSpellsClass, "info_desc")
		        .str(),
		    6);
	} else if (watabou::utils::DeviceCompat::isDesktop()) {
		msg = spd::makeRef<ui::RenderedTextBlock>(
		    messages::Messages::get(&kWndClericSpellsClass,
		                            "cast_desc_desktop")
		        .str(),
		    6);
	} else {
		msg = spd::makeRef<ui::RenderedTextBlock>(
		    messages::Messages::get(&kWndClericSpellsClass,
		                            "cast_desc_mobile")
		        .str(),
		    6);
	}
	msg->maxWidth(WIDTH);
	msg->setPos(0.0f, title->bottom() + 4.0f);
	add(msg);

	// Java: int top = (int)msg.bottom()+4;
	int top = static_cast<int>(msg->bottom()) + 4;

	// Java: for (int i = 1; i <= Talent.MAX_TALENT_TIERS; i++)
	for (int i = 1; i <= actors::hero::talent::MAX_TALENT_TIERS; ++i) {
		// Java: ArrayList<ClericSpell> spells =
		//           ClericSpell.getSpellList(cleric, i);
		spd::ArrayList<actors::hero::spells::ClericSpell*> spells =
		    actors::hero::spells::ClericSpell::getSpellList(cleric, i);

		// Java: if (!spells.isEmpty() && i != 1) { top += BTN_SIZE + 2;
		//           ColorBlock sep = new ColorBlock(WIDTH, 1, 0xFF000000);
		//           sep.y = top; add(sep); top += 3; }
		if (spells.size() != 0 && i != 1) {
			top += BTN_SIZE + 2;
			spd::Ref<watabou::noosa::ColorBlock> sep =
			    spd::makeRef<watabou::noosa::ColorBlock>(
			        static_cast<float>(WIDTH), 1.0f,
			        static_cast<int>(0xFF000000u));
			sep->y = static_cast<float>(top);
			add(sep);
			top += 3;
		}

		// Java: ArrayList<IconButton> spellBtns = new ArrayList<>();
		std::vector<spd::Ref<SpellButton>> spellBtns;

		// Java: for (ClericSpell spell : spells) {
		//           IconButton spellBtn = new SpellButton(spell, tome, info);
		//           add(spellBtn); spellBtns.add(spellBtn); }
		for (actors::hero::spells::ClericSpell* spell : spells) {
			if (spell == nullptr) continue;
			spd::Ref<SpellButton> spellBtn =
			    spd::makeRef<SpellButton>(this, *spell, tome, info);
			add(spellBtn);
			spellBtns.push_back(spellBtn);
		}

		// Java: int left = 2 + (WIDTH - spellBtns.size() * (BTN_SIZE + 4)) / 2;
		//       for (IconButton btn : spellBtns) {
		//           btn.setRect(left, top, BTN_SIZE, BTN_SIZE);
		//           left += btn.width() + 4; }
		int left =
		    2 + (WIDTH - static_cast<int>(spellBtns.size()) *
		                   (BTN_SIZE + 4)) /
		            2;
		for (const spd::Ref<SpellButton>& btn : spellBtns) {
			btn->setRect(static_cast<float>(left), static_cast<float>(top),
			             static_cast<float>(BTN_SIZE),
			             static_cast<float>(BTN_SIZE));
			left += static_cast<int>(btn->width()) + 4;
		}
	}

	// Java: resize(WIDTH, top + BTN_SIZE);
	resize(WIDTH, top + BTN_SIZE);

	// Java: if (SPDSettings.interfaceSize() != 2)
	//           offset(0, (int)(GameScene.uiCamera.height/2 - 30 - height/2));
	if (SPDSettings::interfaceSize() != 2 &&
	    scenes::PixelScene::uiCamera != nullptr) {
		offset(0, static_cast<int>(
		               static_cast<float>(scenes::PixelScene::uiCamera->height) /
		                       2.0f -
		                   30.0f - static_cast<float>(height()) / 2.0f));
	}
}

// Java: public SpellButton(ClericSpell spell, HolyTome tome, boolean info)
WndClericSpells::SpellButton::SpellButton(
    WndClericSpells* parent, actors::hero::spells::ClericSpell& spell,
    items::artifacts::HolyTome& tome, bool info)
    : IconButton(spd::makeRef<ui::HeroIcon>(spell.icon())),
      parent_(parent),
      spell_(&spell),
      tome_(&tome),
      info_(info) {
	// Java's super(new HeroIcon(spell)) runs createChildren through the
	// chain; C++ needs the explicit init (see Component.h).
	init();

	actors::hero::Hero* hero = Dungeon::hero.get();
	// Java: if (!tome.canCast(Dungeon.hero, spell)) icon.alpha( 0.3f );
	//       else if (spell == GuidingLight.INSTANCE
	//                && spell.chargeUse(Dungeon.hero) == 0)
	//           icon.brightness(3);
	if (hero != nullptr && !tome_->canCast(hero, spell_)) {
		if (icon() != nullptr) icon()->alpha(0.3f);
	} else if (&spell == &actors::hero::spells::GuidingLight::INSTANCE &&
	           hero != nullptr && spell.chargeUse(*hero) == 0) {
		if (icon() != nullptr) icon()->brightness(3.0f);
	}

	// Java: bg = Chrome.get(Chrome.Type.TOAST); addToBack(bg);
	bg_ = Chrome::get(Chrome::Type::TOAST);
	addToBack(bg_);
}

// Java: @Override protected void onPointerDown()
void WndClericSpells::SpellButton::onPointerDown() {
	IconButton::onPointerDown();
	actors::hero::Hero* hero = Dungeon::hero.get();
	// Java: if (spell == GuidingLight.INSTANCE
	//           && spell.chargeUse(Dungeon.hero) == 0) icon.brightness(4);
	if (&*spell_ == &actors::hero::spells::GuidingLight::INSTANCE &&
	    hero != nullptr && spell_->chargeUse(*hero) == 0) {
		if (icon() != nullptr) icon()->brightness(4.0f);
	}
}

// Java: @Override protected void onPointerUp()
void WndClericSpells::SpellButton::onPointerUp() {
	IconButton::onPointerUp();
	actors::hero::Hero* hero = Dungeon::hero.get();
	// Java: if (!tome.canCast(Dungeon.hero, spell)) icon.alpha( 0.3f );
	//       else if (spell == GuidingLight.INSTANCE
	//                && spell.chargeUse(Dungeon.hero) == 0)
	//           icon.brightness(3);
	if (hero != nullptr && !tome_->canCast(hero, spell_)) {
		if (icon() != nullptr) icon()->alpha(0.3f);
	} else if (&*spell_ == &actors::hero::spells::GuidingLight::INSTANCE &&
	           hero != nullptr && spell_->chargeUse(*hero) == 0) {
		if (icon() != nullptr) icon()->brightness(3.0f);
	}
}

// Java: @Override protected void layout()
void WndClericSpells::SpellButton::layout() {
	IconButton::layout();

	// Java: if (bg != null) { bg.size(width, height);
	//                        bg.x = x; bg.y = y; }
	if (bg_ != nullptr) {
		bg_->size(width_, height_);
		bg_->x = x_;
		bg_->y = y_;
	}
}

// Java: @Override protected void onClick()
void WndClericSpells::SpellButton::onClick() {
	actors::hero::Hero* hero = Dungeon::hero.get();

	if (info_) {
		// Java: GameScene.show(new WndTitledMessage(
		//           new HeroIcon(spell), Messages.titleCase(spell.name()),
		//           spell.desc()));
		scenes::GameScene::show(spd::makeRef<WndTitledMessage>(
		    spd::makeRef<ui::HeroIcon>(spell_->icon()),
		    messages::Messages::titleCase(spell_->name()).str(),
		    spell_->desc().str()));
	} else {
		// See the header: act first, hide last.
		if (hero == nullptr) {
			spd::throwJavaException(
			    "NullPointerException",
			    "WndClericSpells::SpellButton::onClick: Dungeon.hero is null");
		}
		if (!tome_->canCast(hero, spell_)) {
			// TODO(GLog): GLog.w(Messages.get(HolyTome.class, "no_spell"));
		} else {
			// Java: spell.onCast(tome, Dungeon.hero);
			spell_->onCast(*tome_, *hero);

			// Java: if (spell.targetingFlags() != -1
			//           && Dungeon.quickslot.contains(tome)) {
			//           tome.targetingSpell = spell;
			//           QuickSlotButton.useTargeting(
			//               Dungeon.quickslot.getSlot(tome)); }
			if (spell_->targetingFlags() != -1) {
				spd::Ref<items::Item> tomeRef = tome_->shared_from_this();
				if (Dungeon::quickslot.contains(tomeRef)) {
					tome_->targetingSpell = spell_;
					// TODO(QuickSlotButton): useTargeting(
					//     Dungeon.quickslot.getSlot(tomeRef));
					(void)Dungeon::quickslot.getSlot(tomeRef);
				}
			}
		}
		parent_->hide();
	}
}

// Java: @Override protected boolean onLongClick()
bool WndClericSpells::SpellButton::onLongClick() {
	// Java: hide(); tome.setQuickSpell(spell); return true;
	// Act first, hide last (see the header).
	tome_->setQuickSpell(spell_);
	parent_->hide();
	return true;
}

// Java: @Override protected void onRightClick()
void WndClericSpells::SpellButton::onRightClick() {
	IconButton::onRightClick();
	// TODO(RightClickMenu): Java opens the cast/info/quick-cast menu here;
	// RightClickMenu is not ported.
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
