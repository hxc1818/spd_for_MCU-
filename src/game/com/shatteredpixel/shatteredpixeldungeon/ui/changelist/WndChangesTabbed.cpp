// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.changelist.WndChangesTabbed
// (SPN v4.0.3), implementation. WndChangesTabbed.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/WndChangesTabbed.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {
namespace changelist {

// Java: public WndChangesTabbed( Image icon, String title,
//                               String... messages )
//
// SEAM: WndTabbed is ported but not adopted here yet (see the header note).
// The pages are joined with a blank line so no message content is lost.
WndChangesTabbed::WndChangesTabbed(spd::Ref<watabou::noosa::Image> icon,
                                   const std::string& title,
                                   const std::vector<std::string>& messages)
    : WndTitledMessage(icon, title, [&messages]() {
	      std::string joined;
	      for (std::size_t i = 0; i < messages.size(); ++i) {
		      joined += messages[i];
		      if (i + 1 < messages.size()) joined += "\n\n";
	      }
	      return joined;
      }()) {}

// Java: private String numToNumeral( int num )
std::string WndChangesTabbed::numToNumeral(int num) {
	switch (num) {
		case 1: return "I";
		case 2: return "II";
		case 3: return "III";
		case 4: return "IV";
		case 5: return "V";
		case 6: return "VI";
		case 7: return "VII";
		case 8: return "VIII";
		case 9: return "IX";
		case 10: return "X";
		default: return std::to_string(num);
	}
}

}  // namespace changelist
}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
