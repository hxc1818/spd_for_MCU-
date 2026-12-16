// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.changelist.ChangeButton
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/
//   ChangeButton.java
//
// WHAT THIS IS: not actually a Button -- a Component that draws one changelist
// icon, remembers a title and the message pages behind it, and opens them when
// clicked. ChangeInfo owns and lays them out.
//
// PORT NOTES / SEAMS
//   * Java's varargs `String...` becomes std::vector<std::string>.
//   * Java plays Assets.Sounds.CLICK on click. The sound asset pipeline is not
//     ported, so 0 is the placeholder sample id (the StyledButton convention).
//   * Java's protected onClick() is public here: ChangeInfo is a different
//     class and C++ protected access is not package-wide like Java's.
#pragma once

#include <string>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/ChangeIcons.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/ui/Component.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {
namespace changelist {

class ChangeButton : public watabou::noosa::ui::Component {
public:
	// Java: public ChangeButton( ChangeIcons icon, String title,
	//                            String... message )
	ChangeButton(ChangeIcons icon, const std::string& title,
	             const std::vector<std::string>& messages);

	// Java: public ChangeButton( Image icon, String title,
	//                            String... messages )
	ChangeButton(spd::Ref<watabou::noosa::Image> icon,
	             const std::string& title,
	             const std::vector<std::string>& messages);

	// Java: protected void onClick() -- public here; see the header note.
	void onClick();

	// Port-only accessors for the headless test.
	const std::string& title() const { return title_; }
	const std::vector<std::string>& messages() const { return messages_; }
	const spd::Ref<watabou::noosa::Image>& icon() const { return icon_; }

protected:
	// Java: @Override protected void layout()
	void layout() override;

private:
	// Java: protected Image icon;
	spd::Ref<watabou::noosa::Image> icon_;
	// Java: protected String title;
	std::string title_;
	// Java: protected String[] messages;
	std::vector<std::string> messages_;
};

}  // namespace changelist
}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
