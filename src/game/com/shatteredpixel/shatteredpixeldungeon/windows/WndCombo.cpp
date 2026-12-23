// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndCombo.
// See WndCombo.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndCombo.h"

#include <array>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

// Messages.get(this, ...) chain: WndCombo -> Window -> Object.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kWindowClass{
    "com.shatteredpixel.shatteredpixeldungeon.ui.Window", &kObjectClass};
const messages::MessageClass kWndComboClass{
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndCombo",
    &kWindowClass};
// Messages.get(this, ...) chain for a ComboMove: the nested enum's binary
// name, then Enum, then Object (Messages.java walks getSuperclass()).
const messages::MessageClass kEnumClass{"java.lang.Enum", &kObjectClass};
const messages::MessageClass kComboMoveClass{
    "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Combo$ComboMove",
    &kEnumClass};

// Java iterates Combo.ComboMove.values(). C++ has no enum reflection; the
// constants in declaration order (Combo.h).
constexpr std::array<actors::buffs::Combo::ComboMove, 5> kComboMoves{
    actors::buffs::Combo::ComboMove::CLOBBER,
    actors::buffs::Combo::ComboMove::SLAM,
    actors::buffs::Combo::ComboMove::PARRY,
    actors::buffs::Combo::ComboMove::CRUSH,
    actors::buffs::Combo::ComboMove::FURY};

// Java: ComboMove.name() -- the enum constant's uppercase spelling.
const char* comboMoveName(actors::buffs::Combo::ComboMove move) {
	return actors::buffs::Combo::COMBO_MOVE_NAMES[static_cast<int>(move)];
}

// Java: ComboMove.title() -- Messages.get(this, name() + ".name").
spd::String comboMoveTitle(actors::buffs::Combo::ComboMove move) {
	return messages::Messages::get(
	    &kComboMoveClass, spd::String(comboMoveName(move)) + ".name");
}

// Java: ComboMove.desc(int count) (Combo.java:315-345). The talent branch
// mirrors Dungeon.hero.pointsInTalent(Talent.ENHANCED_COMBO); a missing hero
// is guarded instead of Java's NPE (this window only opens from the hero).
spd::String comboMoveDesc(actors::buffs::Combo::ComboMove move, int count) {
	using Move = actors::buffs::Combo::ComboMove;
	const int talent =
	    Dungeon::hero != nullptr
	        ? Dungeon::hero->pointsInTalent(actors::hero::Talent::ENHANCED_COMBO)
	        : 0;
	const spd::String key(comboMoveName(move));
	switch (move) {
	case Move::CLOBBER:
	default:
		if (count >= 7 && talent >= 1) {
			return messages::Messages::get(&kComboMoveClass,
			                               key + ".empower_desc");
		}
		return messages::Messages::get(&kComboMoveClass, key + ".desc");
	case Move::SLAM:
		if (count >= 3 && talent >= 3) {
			return messages::Messages::get(&kComboMoveClass,
			                               key + ".empower_desc", count / 3,
			                               count * 20);
		}
		return messages::Messages::get(&kComboMoveClass, key + ".desc",
		                               count * 20);
	case Move::PARRY:
		if (count >= 9 && talent >= 2) {
			return messages::Messages::get(&kComboMoveClass,
			                               key + ".empower_desc");
		}
		return messages::Messages::get(&kComboMoveClass, key + ".desc");
	case Move::CRUSH:
		if (count >= 3 && talent >= 3) {
			return messages::Messages::get(&kComboMoveClass,
			                               key + ".empower_desc", count / 3,
			                               count * 25);
		}
		return messages::Messages::get(&kComboMoveClass, key + ".desc",
		                               count * 25);
	case Move::FURY:
		if (count >= 3 && talent >= 3) {
			return messages::Messages::get(&kComboMoveClass,
			                               key + ".empower_desc", count / 3);
		}
		return messages::Messages::get(&kComboMoveClass, key + ".desc");
	}
}

}  // namespace

// Java: public WndCombo( Combo combo )
WndCombo::WndCombo(actors::buffs::Combo& combo) : Window() {
	// Java: int width = PixelScene.landscape() ? WIDTH_L : WIDTH_P;
	const int width =
	    scenes::PixelScene::landscape() ? WIDTH_L : WIDTH_P;

	// Java: float pos = MARGIN;
	float pos = static_cast<float>(MARGIN);

	// Java: RenderedTextBlock title = PixelScene.renderTextBlock(
	//           Messages.titleCase(Messages.get(this, "title")), 9 );
	//       title.hardlight(TITLE_COLOR);
	//       title.setPos((width-title.width())/2, pos);
	//       title.maxWidth(width - MARGIN * 2);
	//       add(title);
	spd::Ref<ui::RenderedTextBlock> title =
	    spd::makeRef<ui::RenderedTextBlock>(
	        messages::Messages::titleCase(
	            messages::Messages::get(&kWndComboClass, "title"))
	            .str(),
	        9);
	title->hardlight(TITLE_COLOR);
	title->setPos((static_cast<float>(width) - title->width()) / 2.0f, pos);
	title->maxWidth(width - MARGIN * 2);
	add(title);

	// Java: pos = title.bottom() + 3*MARGIN;
	pos = title->bottom() + 3.0f * static_cast<float>(MARGIN);

	// Java: Image icon;
	//       if (Dungeon.hero.belongings.weapon() != null)
	//           icon = new ItemSprite(Dungeon.hero.belongings.weapon().image,
	//                                 null);
	//       else
	//           icon = new ItemSprite(new Item(){ {image = WEAPON_HOLDER;}});
	// The sprite is never added to the window in Java; the port keeps the
	// same read and discards the result (documented in the header).
	if (Dungeon::hero != nullptr &&
	    Dungeon::hero->belongings.weapon() != nullptr) {
		spd::Ref<watabou::noosa::Image> icon =
		    spd::makeRef<sprites::ItemSprite>(
		        Dungeon::hero->belongings.weapon()->image(), nullptr);
		(void)icon;
	} else {
		spd::Ref<watabou::noosa::Image> icon =
		    spd::makeRef<sprites::ItemSprite>(
		        sprites::ItemSpriteSheet::WEAPON_HOLDER);
		(void)icon;
	}

	// Java: for (Combo.ComboMove move : Combo.ComboMove.values())
	for (const actors::buffs::Combo::ComboMove move : kComboMoves) {
		// Java: String text = "_" + Messages.titleCase(move.title()) + " "
		//       + Messages.get(this, "combo_req", move.comboReq) + ":_ "
		//       + move.desc(combo.getComboCount());
		const std::string text =
		    ("_" + messages::Messages::titleCase(comboMoveTitle(move)) + " " +
		     messages::Messages::get(&kWndComboClass, "combo_req",
		                             actors::buffs::Combo::comboReq(move)) +
		     ":_ " + comboMoveDesc(move, combo.getComboCount()))
		        .str();

		// Java: RedButton moveBtn = new RedButton(text, 6) {
		//           onClick() { super.onClick(); hide();
		//                       combo.useMove(move); } };
		spd::Ref<ui::RedButton> moveBtn = ui::RedButton::create(text, 6);
		moveBtn->setOnClick([this, &combo, move]() {
			// See the header: useMove first, hide last.
			combo.useMove(move);
			hide();
		});

		// Java: moveBtn.leftJustify = true;
		//       moveBtn.multiline = true;
		moveBtn->leftJustify = true;
		moveBtn->multiline = true;

		// Java: moveBtn.setSize(width, moveBtn.reqHeight());
		//       moveBtn.setRect(0, pos, width, moveBtn.reqHeight());
		moveBtn->setSize(static_cast<float>(width), moveBtn->reqHeight());
		moveBtn->setRect(0.0f, pos, static_cast<float>(width),
		                 moveBtn->reqHeight());

		// Java: moveBtn.enable(combo.canUseMove(move));
		moveBtn->enable(combo.canUseMove(move));

		// Java: add(moveBtn);
		add(moveBtn);

		// Java: pos = moveBtn.bottom() + MARGIN;
		pos = moveBtn->bottom() + static_cast<float>(MARGIN);
	}

	// Java: resize(width, (int)pos);
	resize(width, static_cast<int>(pos));
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
