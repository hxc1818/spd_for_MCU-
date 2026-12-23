// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndChooseSubclass.
// See WndChooseSubclass.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndChooseSubclass.h"

#include <array>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/IconButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/IconTitle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoSubclass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

constexpr float kPi = 3.14159265358979323846f;

// Messages.get(this, ...) chain: WndChooseSubclass -> Window -> Object.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kWindowClass{
    "com.shatteredpixel.shatteredpixeldungeon.ui.Window", &kObjectClass};
const messages::MessageClass kWndChooseSubclassClass{
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndChooseSubclass",
    &kWindowClass};

// Java's anonymous WndOptions in the shuffle branch.
class RandomSubclassOptions : public WndOptions {
public:
	RandomSubclassOptions(WndChooseSubclass* parent,
	                      actors::hero::Hero* hero,
	                      spd::Ref<items::TengusMask> tome)
	    : WndOptions(ui::get(ui::Icons::SHUFFLE),
	                 messages::Messages::get(&kWndChooseSubclassClass,
	                                         "random_title")
	                     .str(),
	                 messages::Messages::get(&kWndChooseSubclassClass,
	                                         "random_sure")
	                     .str(),
	                 std::vector<std::string>{
	                     messages::Messages::get(&kWndChooseSubclassClass, "yes")
	                         .str(),
	                     messages::Messages::get(&kWndChooseSubclassClass, "no")
	                         .str()}),
	      parent_(parent), hero_(hero), tome_(std::move(tome)) {}

protected:
	void onSelect(int index) override {
		WndOptions::onSelect(index);
		if (index != 0 || parent_ == nullptr || hero_ == nullptr) return;

		// Java: WndChooseSubclass.this.hide();
		parent_->hide();

		// Java: HeroSubClass cls = Random.oneOf(
		//           hero.heroClass.subClasses());
		//       tome.choose(cls);
		//       GameScene.show(new WndInfoSubclass(hero.heroClass, cls));
		std::array<actors::hero::HeroSubClass, 2> subs =
		    actors::hero::subClasses(hero_->heroClass);
		actors::hero::HeroSubClass cls =
		    watabou::utils::Random::oneOf(subs.data(), subs.size());
		if (tome_ != nullptr) tome_->choose(cls);
		// Java: GameScene.show(new WndInfoSubclass(hero.heroClass, cls));
		scenes::GameScene::show(
		    spd::makeRef<WndInfoSubclass>(hero_->heroClass, cls));
	}

private:
	WndChooseSubclass* parent_;
	actors::hero::Hero* hero_;
	spd::Ref<items::TengusMask> tome_;
};

// Java's anonymous WndOptions in the per-subclass branch.
class SubclassConfirmOptions : public WndOptions {
public:
	SubclassConfirmOptions(WndChooseSubclass* parent,
	                       spd::Ref<items::TengusMask> tome,
	                       actors::hero::HeroSubClass subClass)
	    : WndOptions(spd::makeRef<ui::HeroIcon>(subClass),
	                 messages::Messages::titleCase(
	                     actors::hero::heroSubClassTitle(subClass))
	                     .str(),
	                 messages::Messages::get(&kWndChooseSubclassClass,
	                                         "are_you_sure")
	                     .str(),
	                 std::vector<std::string>{
	                     messages::Messages::get(&kWndChooseSubclassClass, "yes")
	                         .str(),
	                     messages::Messages::get(&kWndChooseSubclassClass, "no")
	                         .str()}),
	      parent_(parent), tome_(std::move(tome)), subClass_(subClass) {}

protected:
	void onSelect(int index) override {
		WndOptions::onSelect(index);
		// Java: hide();
		//       if (index == 0 && WndChooseSubclass.this.parent != null) {
		//           WndChooseSubclass.this.hide();
		//           tome.choose( subCls );
		//           Statistics.qualifiedForRandomVictoryBadge = false;
		//       }
		if (index == 0 && parent_ != nullptr && parent_->parent != nullptr) {
			parent_->hide();
			if (tome_ != nullptr) tome_->choose(subClass_);
			Statistics::qualifiedForRandomVictoryBadge = false;
		}
	}

private:
	WndChooseSubclass* parent_;
	spd::Ref<items::TengusMask> tome_;
	actors::hero::HeroSubClass subClass_;
};

// Java's anonymous IconButton for Icons.SHUFFLE.
class RandomSubclassButton : public ui::IconButton {
public:
	RandomSubclassButton(WndChooseSubclass* parent,
	                     actors::hero::Hero* hero,
	                     spd::Ref<items::TengusMask> tome)
	    : IconButton(ui::get(ui::Icons::SHUFFLE)),
	      parent_(parent),
	      hero_(hero),
	      tome_(std::move(tome)) {
		init();
	}

	// Java: @Override public void update()
	void update() override {
		if (Statistics::qualifiedForRandomVictoryBadge && icon() != nullptr) {
			const float pulse =
			    std::fabs(std::cos(1.5f * kPi *
			                       watabou::noosa::Game::timeTotal) /
			              2.0f);
			icon()->tint(1.0f, 1.0f, 1.0f, pulse);
		}
		ui::IconButton::update();
	}

protected:
	void onClick() override {
		ui::IconButton::onClick();
		scenes::GameScene::show(spd::makeRef<RandomSubclassOptions>(
		    parent_, hero_, tome_));
	}

private:
	WndChooseSubclass* parent_;
	actors::hero::Hero* hero_;
	spd::Ref<items::TengusMask> tome_;
};

// Java's anonymous IconButton for Icons.INFO next to a subclass button.
class SubclassInfoButton : public ui::IconButton {
public:
	SubclassInfoButton(actors::hero::HeroClass cls,
	                   actors::hero::HeroSubClass subCls)
	    : IconButton(ui::get(ui::Icons::INFO)), cls_(cls), subCls_(subCls) {
		init();
	}

protected:
	void onClick() override {
		ui::IconButton::onClick();
		// Java: GameScene.show(
		//     new WndInfoSubclass(WndChooseSubclass.this.hero.heroClass,
		//                         subCls));
		scenes::GameScene::show(
		    spd::makeRef<WndInfoSubclass>(cls_, subCls_));
	}

private:
	actors::hero::HeroClass cls_;
	actors::hero::HeroSubClass subCls_;
};

}  // namespace

// Java: public WndChooseSubclass(final TengusMask tome, final Hero hero)
WndChooseSubclass::WndChooseSubclass(items::TengusMask& tome,
                                     actors::hero::Hero& hero)
    : Window() {
	// Java: IconTitle titlebar = new IconTitle();
	//       titlebar.icon( new ItemSprite( tome.image(), null ) );
	//       titlebar.label( tome.name() );
	//       titlebar.setRect( 0, 0, WIDTH-16, 0 );
	//       add( titlebar );
	spd::Ref<IconTitle> titlebar = spd::makeRef<IconTitle>();
	titlebar->icon(
	    spd::makeRef<sprites::ItemSprite>(tome.image(), nullptr));
	titlebar->label(tome.name().str());
	titlebar->setRect(0.0f, 0.0f, static_cast<float>(WIDTH - 16), 0.0f);
	add(titlebar);

	actors::hero::Hero* heroPtr = &hero;
	// TengusMask is a Ref-owned item; recover the shared owner so the
	// callbacks can outlive this constructor (Item derives
	// enable_shared_from_this, see Item.h).
	spd::Ref<items::TengusMask> tomeRef =
	    std::static_pointer_cast<items::TengusMask>(tome.shared_from_this());

	// Java: IconButton random = new IconButton(Icons.SHUFFLE.get()) {...};
	//       random.setRect(WIDTH-16, 0, 16, 16);
	//       add(random);
	spd::Ref<RandomSubclassButton> random =
	    spd::makeRef<RandomSubclassButton>(this, heroPtr, tomeRef);
	random->setRect(static_cast<float>(WIDTH - 16), 0.0f, 16.0f, 16.0f);
	add(random);

	// Java: RenderedTextBlock message = PixelScene.renderTextBlock( 6 );
	//       message.text( Messages.get(this, "message"), WIDTH );
	//       message.setPos( titlebar.left(), titlebar.bottom() + GAP );
	//       add( message );
	spd::Ref<ui::RenderedTextBlock> message =
	    spd::makeRef<ui::RenderedTextBlock>(6);
	message->text(
	    messages::Messages::get(&kWndChooseSubclassClass, "message").str(),
	    WIDTH);
	message->setPos(titlebar->left(), titlebar->bottom() + GAP);
	add(message);

	// Java: float pos = message.bottom() + 3*GAP;
	float pos = message->bottom() + 3.0f * GAP;

	// Java: for (HeroSubClass subCls : hero.heroClass.subClasses()) { ... }
	const std::array<actors::hero::HeroSubClass, 2> subClasses =
	    actors::hero::subClasses(hero.heroClass);
	for (const actors::hero::HeroSubClass subCls : subClasses) {
		// Java: RedButton btnCls = new RedButton(
		//           subCls.shortDesc(), 6 ) { onClick() {
		//             GameScene.show(new WndOptions(new HeroIcon(subCls),
		//                 Messages.titleCase(subCls.title()),
		//                 Messages.get(WndChooseSubclass.this,
		//                               "are_you_sure"),
		//                 Messages.get(WndChooseSubclass.this, "yes"),
		//                 Messages.get(WndChooseSubclass.this, "no")) {
		//               onSelect(int index) { ... } }); } };
		spd::Ref<ui::RedButton> btnCls = ui::RedButton::create(
		    actors::hero::heroSubClassShortDesc(subCls).str(), 6);
		btnCls->setOnClick([this, tomeRef, subCls]() {
			scenes::GameScene::show(
			    spd::makeRef<SubclassConfirmOptions>(this, tomeRef,
			                                         subCls));
		});

		// Java: btnCls.leftJustify = true; btnCls.multiline = true;
		//       btnCls.setSize(WIDTH-20, btnCls.reqHeight()+2);
		//       btnCls.setRect( 0, pos, WIDTH-20, btnCls.reqHeight()+2);
		//       add( btnCls );
		btnCls->leftJustify = true;
		btnCls->multiline = true;
		btnCls->setSize(static_cast<float>(WIDTH - 20),
		                btnCls->reqHeight() + 2.0f);
		btnCls->setRect(0.0f, pos, static_cast<float>(WIDTH - 20),
		                btnCls->reqHeight() + 2.0f);
		add(btnCls);

		// Java: IconButton clsInfo = new IconButton(Icons.get(Icons.INFO)) {
		//           onClick() { GameScene.show(new WndInfoSubclass(...)); } };
		//       clsInfo.setRect(WIDTH-20,
		//           btnCls.top() + (btnCls.height()-20)/2, 20, 20);
		//       add(clsInfo);
		spd::Ref<SubclassInfoButton> clsInfo =
		    spd::makeRef<SubclassInfoButton>(hero.heroClass, subCls);
		clsInfo->setRect(static_cast<float>(WIDTH - 20),
		                 btnCls->top() + (btnCls->height() - 20.0f) / 2.0f,
		                 20.0f, 20.0f);
		add(clsInfo);

		// Java: pos = btnCls.bottom() + GAP;
		pos = btnCls->bottom() + GAP;
	}

	// Java: RedButton btnCancel =
	//           new RedButton( Messages.get(this, "cancel") ) {
	//               onClick() { hide(); } };
	//       btnCancel.setRect( 0, pos, WIDTH, 18 );
	//       add( btnCancel );
	//       resize( WIDTH, (int)btnCancel.bottom() );
	spd::Ref<ui::RedButton> btnCancel = ui::RedButton::create(
	    messages::Messages::get(&kWndChooseSubclassClass, "cancel").str());
	btnCancel->setOnClick([this]() { hide(); });
	btnCancel->setRect(0.0f, pos, static_cast<float>(WIDTH), 18.0f);
	add(btnCancel);

	resize(WIDTH, static_cast<int>(btnCancel->bottom()));
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
