// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndImpOld.
// See WndImpOld.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndImpOld.h"

#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/IconTitle.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

// Messages.get(this, ...) chain: WndImpOld -> Window -> Object.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kWindowClass{
    "com.shatteredpixel.shatteredpixeldungeon.ui.Window", &kObjectClass};
const messages::MessageClass kWndImpOldClass{
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndImpOld",
    &kWindowClass};
// Messages.get(Dungeon.hero, ...) chain: Hero -> Char -> Object.
const messages::MessageClass kCharClass{
    "com.shatteredpixel.shatteredpixeldungeon.actors.Char", &kObjectClass};
const messages::MessageClass kHeroClass{
    "com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero", &kCharClass};

}  // namespace

// Java: public WndImpOld( final Imp imp, final DwarfToken tokens )
WndImpOld::WndImpOld(actors::mobs::npcs::Imp& imp,
                     spd::Ref<items::quest::DwarfToken> tokens)
    : Window() {
	// Java: IconTitle titlebar = new IconTitle();
	//       titlebar.icon( new ItemSprite( tokens.image(), null ) );
	//       titlebar.label( Messages.titleCase( tokens.name() ) );
	//       titlebar.setRect( 0, 0, WIDTH, 0 );
	//       add( titlebar );
	spd::Ref<IconTitle> titlebar = spd::makeRef<IconTitle>();
	titlebar->icon(spd::makeRef<sprites::ItemSprite>(tokens->image(), nullptr));
	titlebar->label(messages::Messages::titleCase(tokens->name()).str());
	titlebar->setRect(0.0f, 0.0f, static_cast<float>(WIDTH), 0.0f);
	add(titlebar);

	// Java: RenderedTextBlock message = PixelScene.renderTextBlock(
	//           Messages.get(this, "message"), 6 );
	//       message.maxWidth(WIDTH);
	//       message.setPos(0, titlebar.bottom() + GAP);
	//       add( message );
	spd::Ref<ui::RenderedTextBlock> message =
	    spd::makeRef<ui::RenderedTextBlock>(
	        messages::Messages::get(&kWndImpOldClass, "message").str(), 6);
	message->maxWidth(WIDTH);
	message->setPos(0.0f, titlebar->bottom() + static_cast<float>(GAP));
	add(message);

	// Java: RedButton btnReward = new RedButton(
	//           Messages.get(this, "reward") ) { onClick() {
	//               takeReward( imp, tokens, Imp.Quest.reward ); } };
	actors::mobs::npcs::Imp* impPtr = &imp;
	spd::Ref<ui::RedButton> btnReward = ui::RedButton::create(
	    messages::Messages::get(&kWndImpOldClass, "reward").str());
	btnReward->setOnClick([this, impPtr, tokens]() {
		takeReward(*impPtr, tokens,
		           actors::mobs::npcs::Imp::Quest::reward);
	});

	// Java: btnReward.setRect( 0, message.top() + message.height() + GAP,
	//                          WIDTH, BTN_HEIGHT );
	btnReward->setRect(0.0f,
	                   message->top() + message->height() +
	                       static_cast<float>(GAP),
	                   static_cast<float>(WIDTH),
	                   static_cast<float>(BTN_HEIGHT));
	add(btnReward);

	// Java: resize( WIDTH, (int)btnReward.bottom() );
	resize(WIDTH, static_cast<int>(btnReward->bottom()));
}

// Java: private void takeReward( Imp imp, DwarfToken tokens, Item reward )
void WndImpOld::takeReward(actors::mobs::npcs::Imp& imp,
                           spd::Ref<items::quest::DwarfToken> tokens,
                           spd::Ref<items::Item> reward) {
	// Java: hide();
	hide();

	actors::hero::Hero* hero = Dungeon::hero.get();
	if (hero == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "WndImpOld::takeReward: Dungeon.hero is null");
	}

	// Java: tokens.detachAll( Dungeon.hero.belongings.backpack );
	tokens->detachAll(&hero->belongings.backpack);
	// Java: if (reward == null) return;
	if (reward == nullptr) return;

	// Java: reward.identify(false);
	reward->identify(false);
	// Java: if (reward.doPickUp( Dungeon.hero )) {
	//           GLog.i( Messages.capitalize(Messages.get(
	//               Dungeon.hero, "you_now_have", reward.name())) );
	//       } else {
	//           Dungeon.level.drop( reward, imp.pos ).sprite.drop();
	//       }
	if (reward->doPickUp(hero)) {
		// Java: GLog.i( Messages.capitalize(Messages.get(
		//     Dungeon.hero, "you_now_have", reward.name())) );
		utils::GLog::i(
		    messages::Messages::capitalize(
		        messages::Messages::get(&kHeroClass, "you_now_have",
		                                reward->name()))
		        .str());
	} else {
		if (Dungeon::level != nullptr) {
			spd::Ref<items::Heap> dropped =
			    Dungeon::level->drop(reward, imp.pos);
			if (dropped != nullptr && dropped->sprite != nullptr) {
				dropped->sprite->drop();
			}
		}
	}

	// Java: imp.flee();
	imp.flee();

	// Java: Imp.Quest.oldComplete();
	actors::mobs::npcs::Imp::Quest::oldComplete();
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
