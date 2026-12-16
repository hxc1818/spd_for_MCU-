// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndBlacksmith.
// See WndBlacksmith.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBlacksmith.h"

#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Notes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/IconTitle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

// Messages.get(this, ...) chains. WndReforge/WndSmith are Java nested
// classes, so their binary names use '$'.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kWindowClass{
    "com.shatteredpixel.shatteredpixeldungeon.ui.Window", &kObjectClass};
const messages::MessageClass kWndBlacksmithClass{
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndBlacksmith",
    &kWindowClass};
const messages::MessageClass kWndReforgeClass{
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndBlacksmith$WndReforge",
    &kWindowClass};
const messages::MessageClass kWndSmithClass{
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndBlacksmith$WndSmith",
    &kWindowClass};

// Port-only helper replacing Java's anonymous WndOptions subclasses.
class LambdaOptions : public WndOptions {
public:
	LambdaOptions(spd::Ref<watabou::noosa::Image> icon,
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

// Char::name() is not declared in the port; the Messages class chain from the
// exact class name is the no-RTTI replacement (the Mob family convention).
std::string blacksmithName(actors::mobs::npcs::Blacksmith& troll) {
	messages::MessageClass blacksmithClass{troll.javaClassName(), nullptr};
	return messages::Messages::titleCase(
	           messages::Messages::get(&blacksmithClass, "name"))
	    .str();
}

}  // namespace

// Java: public WndBlacksmith( Blacksmith troll, Hero hero )
WndBlacksmith::WndBlacksmith(actors::mobs::npcs::Blacksmith& troll,
                             actors::hero::Hero& hero)
    : Window() {
	// Java: int width = PixelScene.landscape() ? WIDTH_L : WIDTH_P;
	const int width =
	    scenes::PixelScene::landscape() ? WIDTH_L : WIDTH_P;

	actors::hero::Hero* heroPtr = &hero;
	actors::mobs::npcs::Blacksmith* trollPtr = &troll;

	// Java: IconTitle titlebar = new IconTitle();
	//       titlebar.icon( troll.sprite() );
	//       titlebar.label( Messages.titleCase( troll.name() ) );
	//       titlebar.setRect( 0, 0, width, 0 );
	//       add( titlebar );
	// TODO(CharSprite): troll.sprite() is a loud refusal until the concrete
	// mob sprites land; the title keeps the text half.
	spd::Ref<IconTitle> titlebar = spd::makeRef<IconTitle>();
	titlebar->label(blacksmithName(*trollPtr));
	titlebar->setRect(0.0f, 0.0f, static_cast<float>(width), 0.0f);
	add(titlebar);

	// Java: RenderedTextBlock message = PixelScene.renderTextBlock(
	//           Messages.get(this, "prompt", Blacksmith.Quest.favor), 6 );
	//       message.maxWidth( width );
	//       message.setPos(0, titlebar.bottom() + GAP);
	//       add( message );
	spd::Ref<ui::RenderedTextBlock> message =
	    spd::makeRef<ui::RenderedTextBlock>(
	        messages::Messages::get(&kWndBlacksmithClass, "prompt",
	                                actors::mobs::npcs::Blacksmith::Quest::favor)
	            .str(),
	        6);
	message->maxWidth(width);
	message->setPos(0.0f, titlebar->bottom() + static_cast<float>(GAP));
	add(message);

	// Java: ArrayList<RedButton> buttons = new ArrayList<>();
	std::vector<spd::Ref<ui::RedButton>> buttons;

	// ---------------------------------------------------------- pickaxe
	// Java: int pickaxeCost = Blacksmith.Quest.freePickaxe ? 0 : 250;
	const int pickaxeCost =
	    actors::mobs::npcs::Blacksmith::Quest::freePickaxe ? 0 : 250;
	// Java: RedButton pickaxe = new RedButton(
	//           Messages.get(this, "pickaxe", pickaxeCost), 6){...};
	spd::Ref<ui::RedButton> pickaxe = ui::RedButton::create(
	    messages::Messages::get(&kWndBlacksmithClass, "pickaxe", pickaxeCost)
	        .str(),
	    6);
	pickaxe->setOnClick([this, heroPtr, pickaxeCost, trollPtr]() {
		const std::string title = blacksmithName(*trollPtr);
		const std::string verify =
		    messages::Messages::get(&kWndBlacksmithClass, "pickaxe_verify")
		        .str() +
		    (pickaxeCost == 0
		         ? "\n\n" +
		               messages::Messages::get(&kWndBlacksmithClass,
		                                       "pickaxe_free")
		                   .str()
		         : std::string());
		scenes::GameScene::show(spd::makeRef<LambdaOptions>(
		    nullptr, title, verify,
		    std::vector<std::string>{
		        messages::Messages::get(&kWndBlacksmithClass, "pickaxe_yes")
		            .str(),
		        messages::Messages::get(&kWndBlacksmithClass, "pickaxe_no")
		            .str()},
		    [this, heroPtr, pickaxeCost](int index) {
			    if (index != 0) return;
			    spd::Ref<items::Item> questPickaxe =
			        actors::mobs::npcs::Blacksmith::Quest::pickaxe;
			    if (questPickaxe == nullptr) return;
			    if (questPickaxe->doPickUp(heroPtr)) {
				    // TODO(GLog): GLog.i(...you now have...)
			    } else if (Dungeon::level != nullptr) {
				    spd::Ref<items::Heap> dropped = Dungeon::level->drop(
				        questPickaxe, heroPtr->pos);
				    if (dropped != nullptr && dropped->sprite != nullptr) {
					    dropped->sprite->drop();
				    }
			    }
			    actors::mobs::npcs::Blacksmith::Quest::favor -= pickaxeCost;
			    actors::mobs::npcs::Blacksmith::Quest::pickaxe = nullptr;
			    hide();
			    if (!actors::mobs::npcs::Blacksmith::Quest::
			            rewardsAvailable()) {
				    journal::Notes::remove(journal::Notes::Landmark::TROLL);
			    }
		    }));
	});
	// Java: pickaxe.enable(Blacksmith.Quest.pickaxe != null
	//                       && Blacksmith.Quest.favor >= pickaxeCost);
	pickaxe->enable(actors::mobs::npcs::Blacksmith::Quest::pickaxe != nullptr &&
	                actors::mobs::npcs::Blacksmith::Quest::favor >= pickaxeCost);
	buttons.push_back(pickaxe);

	// --------------------------------------------------------- reforge
	// Java: int reforgecost = 500 + 1000*Blacksmith.Quest.reforges;
	const int reforgecost =
	    500 + 1000 * actors::mobs::npcs::Blacksmith::Quest::reforges;
	spd::Ref<ui::RedButton> reforge = ui::RedButton::create(
	    messages::Messages::get(&kWndBlacksmithClass, "reforge", reforgecost)
	        .str(),
	    6);
	reforge->setOnClick([this, trollPtr]() {
		scenes::GameScene::show(spd::makeRef<WndReforge>(*trollPtr, *this));
	});
	reforge->enable(
	    actors::mobs::npcs::Blacksmith::Quest::favor >= reforgecost);
	buttons.push_back(reforge);

	// ----------------------------------------------------------- harden
	// Java: int hardenCost = 500 + 1000*Blacksmith.Quest.hardens;
	const int hardenCost =
	    500 + 1000 * actors::mobs::npcs::Blacksmith::Quest::hardens;
	spd::Ref<ui::RedButton> harden = ui::RedButton::create(
	    messages::Messages::get(&kWndBlacksmithClass, "harden", hardenCost)
	        .str(),
	    6);
	harden->setOnClick([]() {
		// TODO(WndBag, HardenSelector): Java calls
		// GameScene.selectItem(new HardenSelector()); neither the
		// selector nor the bag UI is ported.
	});
	harden->enable(
	    actors::mobs::npcs::Blacksmith::Quest::favor >= hardenCost);
	buttons.push_back(harden);

	// ---------------------------------------------------------- upgrade
	// Java: int upgradeCost = 1000 + 1000*Blacksmith.Quest.upgrades;
	const int upgradeCost =
	    1000 + 1000 * actors::mobs::npcs::Blacksmith::Quest::upgrades;
	spd::Ref<ui::RedButton> upgrade = ui::RedButton::create(
	    messages::Messages::get(&kWndBlacksmithClass, "upgrade", upgradeCost)
	        .str(),
	    6);
	upgrade->setOnClick([]() {
		// TODO(WndBag, UpgradeSelector): GameScene.selectItem(
		//     new UpgradeSelector());
	});
	upgrade->enable(
	    actors::mobs::npcs::Blacksmith::Quest::favor >= upgradeCost);
	buttons.push_back(upgrade);

	// ------------------------------------------------------------ smith
	spd::Ref<ui::RedButton> smith = ui::RedButton::create(
	    messages::Messages::get(&kWndBlacksmithClass, "smith", 2000).str(), 6);
	smith->setOnClick([this, heroPtr, trollPtr]() {
		const std::string title = blacksmithName(*trollPtr);
		scenes::GameScene::show(spd::makeRef<LambdaOptions>(
		    nullptr, title,
		    messages::Messages::get(&kWndBlacksmithClass, "smith_verify").str(),
		    std::vector<std::string>{
		        messages::Messages::get(&kWndBlacksmithClass, "smith_yes")
		            .str(),
		        messages::Messages::get(&kWndBlacksmithClass, "smith_no")
		            .str()},
		    [this, heroPtr, trollPtr](int index) {
			    if (index != 0) return;
			    actors::mobs::npcs::Blacksmith::Quest::favor -= 2000;
			    ++actors::mobs::npcs::Blacksmith::Quest::smiths;
			    hide();
			    scenes::GameScene::show(
			        spd::makeRef<WndSmith>(*trollPtr, *heroPtr));
		    }));
	});
	smith->enable(actors::mobs::npcs::Blacksmith::Quest::favor >= 2000);
	buttons.push_back(smith);

	// --------------------------------------------------------- cash out
	spd::Ref<ui::RedButton> cashOut = ui::RedButton::create(
	    messages::Messages::get(&kWndBlacksmithClass, "cashout").str(), 6);
	cashOut->setOnClick([this, heroPtr, trollPtr]() {
		const std::string title = blacksmithName(*trollPtr);
		scenes::GameScene::show(spd::makeRef<LambdaOptions>(
		    nullptr, title,
		    messages::Messages::get(&kWndBlacksmithClass, "cashout_verify",
		                            actors::mobs::npcs::Blacksmith::Quest::favor)
		        .str(),
		    std::vector<std::string>{
		        messages::Messages::get(&kWndBlacksmithClass, "cashout_yes")
		            .str(),
		        messages::Messages::get(&kWndBlacksmithClass, "cashout_no")
		            .str()},
		    [this, heroPtr](int index) {
			    if (index != 0) return;
			    spd::Ref<items::Gold> gold = spd::makeRef<items::Gold>(
			        actors::mobs::npcs::Blacksmith::Quest::favor);
			    gold->doPickUp(heroPtr, heroPtr->pos);
			    actors::mobs::npcs::Blacksmith::Quest::favor = 0;
			    hide();
		    }));
	});
	cashOut->enable(actors::mobs::npcs::Blacksmith::Quest::favor > 0);
	buttons.push_back(cashOut);

	// Java: float pos = message.bottom() + 3*GAP;
	//       for (RedButton b : buttons) {
	//           b.leftJustify = true; b.multiline = true;
	//           b.setSize(width, b.reqHeight());
	//           b.setRect(0, pos, width, b.reqHeight());
	//           b.enable(b.active);
	//           add(b); pos = b.bottom() + GAP; }
	float pos = message->bottom() + 3.0f * static_cast<float>(GAP);
	for (const spd::Ref<ui::RedButton>& b : buttons) {
		b->leftJustify = true;
		b->multiline = true;
		b->setSize(static_cast<float>(width), b->reqHeight());
		b->setRect(0.0f, pos, static_cast<float>(width), b->reqHeight());
		b->enable(b->active);
		add(b);
		pos = b->bottom() + static_cast<float>(GAP);
	}

	// Java: resize(width, (int)pos);
	resize(width, static_cast<int>(pos));
}

// ---------------------------------------------------------------- WndReforge

// Java: public WndReforge( Blacksmith troll, Window wndParent )
WndBlacksmith::WndReforge::WndReforge(
    actors::mobs::npcs::Blacksmith& troll, WndBlacksmith& wndParent)
    : Window() {
	(void)wndParent;

	// Java: IconTitle titlebar = new IconTitle();
	//       titlebar.icon( troll.sprite() );
	//       titlebar.label( Messages.titleCase( troll.name() ) );
	//       titlebar.setRect( 0, 0, WIDTH, 0 );
	//       add( titlebar );
	spd::Ref<IconTitle> titlebar = spd::makeRef<IconTitle>();
	titlebar->label(blacksmithName(troll));
	titlebar->setRect(0.0f, 0.0f, static_cast<float>(WIDTH), 0.0f);
	add(titlebar);

	// Java: RenderedTextBlock message = PixelScene.renderTextBlock(
	//           Messages.get(this, "message"), 6 );
	//       message.maxWidth( WIDTH);
	//       message.setPos(0, titlebar.bottom() + GAP);
	//       add( message );
	spd::Ref<ui::RenderedTextBlock> message =
	    spd::makeRef<ui::RenderedTextBlock>(
	        messages::Messages::get(&kWndReforgeClass, "message").str(), 6);
	message->maxWidth(WIDTH);
	message->setPos(0.0f, titlebar->bottom() + GAP);
	add(message);

	// TODO(ItemButton, WndBag): Java adds two 32x32 ItemButtons and an
	// item selector here (btnItem1/btnItem2/itemSelector). ItemButton is not
	// ported and WndBag is owned by the other windows batch.

	// Java: btnReforge = new RedButton( Messages.get(this, "reforge") ) {
	//           onClick() { ...upgrade the better item... } };
	//       btnReforge.enable( false );
	//       btnReforge.setRect( 0, btnItem1.bottom() + BTN_GAP, WIDTH, 20 );
	//       add( btnReforge );
	//       resize( WIDTH, (int)btnReforge.bottom() );
	btnReforge = ui::RedButton::create(
	    messages::Messages::get(&kWndReforgeClass, "reforge").str());
	btnReforge->setOnClick([]() {
		// TODO(ItemButton, WndBag): needs the two selected items.
	});
	btnReforge->enable(false);
	btnReforge->setRect(0.0f, message->top() + message->height() + BTN_GAP,
	                    static_cast<float>(WIDTH), 20.0f);
	add(btnReforge);

	resize(WIDTH, static_cast<int>(btnReforge->bottom()));
}

// ------------------------------------------------------------------ WndSmith

// Java: public WndSmith( Blacksmith troll, Hero hero )
WndBlacksmith::WndSmith::WndSmith(actors::mobs::npcs::Blacksmith& troll,
                                 actors::hero::Hero& hero)
    : Window() {
	(void)hero;

	// Java: IconTitle titlebar = new IconTitle();
	//       titlebar.icon(troll.sprite());
	//       titlebar.label(Messages.titleCase(troll.name()));
	//       RenderedTextBlock message =
	//           PixelScene.renderTextBlock( Messages.get(this, "prompt"), 6 );
	//       titlebar.setRect( 0, 0, WIDTH, 0 );
	//       add( titlebar );
	//       message.maxWidth(WIDTH);
	//       message.setPos(0, titlebar.bottom() + GAP);
	//       add( message );
	spd::Ref<IconTitle> titlebar = spd::makeRef<IconTitle>();
	titlebar->label(blacksmithName(troll));
	titlebar->setRect(0.0f, 0.0f, static_cast<float>(WIDTH), 0.0f);
	add(titlebar);

	spd::Ref<ui::RenderedTextBlock> message =
	    spd::makeRef<ui::RenderedTextBlock>(
	        messages::Messages::get(&kWndSmithClass, "prompt").str(), 6);
	message->maxWidth(WIDTH);
	message->setPos(0.0f, titlebar->bottom() + static_cast<float>(GAP));
	add(message);

	// Java: if (Blacksmith.Quest.smithRewards == null
	//           || Blacksmith.Quest.smithRewards.isEmpty())
	//           Blacksmith.Quest.generateRewards(false);
	if (actors::mobs::npcs::Blacksmith::Quest::smithRewards.size() == 0) {
		actors::mobs::npcs::Blacksmith::Quest::generateRewards(false);
	}

	// TODO(ItemButton): Java adds one 28x28 ItemButton per smith reward,
	// each opening WndBlacksmith$WndSmith$RewardWindow (a WndInfoItem with a
	// confirm/cancel pair). ItemButton is not ported.

	// Java: resize(WIDTH, (int)message.bottom() + 2*BTN_GAP + BTN_SIZE);
	resize(WIDTH, static_cast<int>(message->bottom()) + 2 * BTN_GAP +
	                  BTN_SIZE);
}

// Java: @Override public void onBackPressed() { // do nothing }
void WndBlacksmith::WndSmith::onBackPressed() {
	// do nothing
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
