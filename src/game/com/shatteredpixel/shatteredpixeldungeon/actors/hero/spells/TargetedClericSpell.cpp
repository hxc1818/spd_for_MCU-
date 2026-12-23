// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. TargetedClericSpell (SPN v4.0.3), implementation.
// TargetedClericSpell.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/TargetedClericSpell.h"

#include <optional>
#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/CellSelector.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace spells {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"TargetedClericSpell";

}  // namespace

TargetedClericSpell::SelectCellHook TargetedClericSpell::selectCellHook =
	nullptr;

// Test seam (see the header).
void TargetedClericSpell::setSelectCellHookForTest(SelectCellHook hook) {
	selectCellHook = hook;
}

// Java (:33-46).
void TargetedClericSpell::onCast(items::artifacts::HolyTome& tome,
                                Hero& hero) {
	if (selectCellHook != nullptr) {
		selectCellHook(*this, tome, hero);
		return;
	}

	// Java's anonymous CellSelector.Listener (:35-45). A local class in a
	// member function keeps the enclosing class's access.
	class Listener : public scenes::CellSelector::Listener {
	public:
		Listener(TargetedClericSpell& spell,
		         items::artifacts::HolyTome& tome, Hero& hero)
			: spell_(spell), tome_(tome), hero_(hero) {}

		void onSelect(std::optional<int32_t> cell) override {
			spell_.onTargetSelected(tome_, hero_, cell);
		}

		std::string prompt() override {
			return spell_.targetingPrompt().str();
		}

	private:
		TargetedClericSpell& spell_;
		items::artifacts::HolyTome& tome_;
		Hero& hero_;
	};

	scenes::GameScene::selectCell(spd::makeRef<Listener>(*this, tome, hero));
}

// Java listener onSelect(Integer target).
void TargetedClericSpell::onCellSelected(items::artifacts::HolyTome& tome,
                                        Hero& hero,
                                        std::optional<int32_t> target) {
	onTargetSelected(tome, hero, target);
}

// Java (:48-51).
int32_t TargetedClericSpell::targetingFlags() {
	return mechanics::Ballistica::MAGIC_BOLT;
}

// Java (:53-55).
spd::String TargetedClericSpell::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

const messages::MessageClass* TargetedClericSpell::messageClass() const {
	static const messages::MessageClass kChain{
		kName, ClericSpell::messageClass()};
	return &kChain;
}

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
