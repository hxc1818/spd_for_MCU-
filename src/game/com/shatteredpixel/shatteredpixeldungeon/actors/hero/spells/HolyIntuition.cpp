// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. HolyIntuition (SPN v4.0.3), implementation. HolyIntuition.h owns
// the port's scope and its TODOs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/HolyIntuition.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"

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
	"HolyIntuition";
// Java: `item instanceof EquipableItem || item instanceof Wand`. Both base
// classes exist; their binary names drive the -fno-rtti test.
const char* const kEquipableItem =
	"com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem";
const char* const kWand =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";

// Java: HeroIcon.HOLY_INTUITION (:44). HeroIcon is UI-only.
constexpr int32_t HERO_ICON_HOLY_INTUITION = 43;

HolyIntuition& holyIntuitionInstance() {
	static HolyIntuition instance;
	return instance;
}

}  // namespace

HolyIntuition& HolyIntuition::INSTANCE = holyIntuitionInstance();

// Java (:42-45).
int32_t HolyIntuition::icon() {
	return HERO_ICON_HOLY_INTUITION;
}

// Java (:47-50).
bool HolyIntuition::usableOnItem(items::Item& item) {
	return (item.isInstanceOf(kEquipableItem) || item.isInstanceOf(kWand)) &&
	       !item.isIdentified() && !item.cursedKnown;
}

// Java (:52-55).
float HolyIntuition::chargeUse(Hero& hero) {
	return 4.0f - hero.pointsInTalent(Talent::HOLY_INTUITION);
}

// Java (:57-60).
bool HolyIntuition::canCast(Hero& hero) {
	return ClericSpell::canCast(hero) &&
	       hero.hasTalent(Talent::HOLY_INTUITION);
}

// Java (:62-84).
void HolyIntuition::onItemSelected(items::artifacts::HolyTome& tome,
                                  Hero& hero, items::Item* item) {
	if (item == nullptr) {
		return;
	}

	item->cursedKnown = true;

	if (item->cursed) {
		utils::GLog::w(messages::Messages::get(messageClass(), "cursed"));
	} else {
		utils::GLog::i(messages::Messages::get(messageClass(), "uncursed"));
	}

	hero.spend(1.0f);
	hero.busy();
	// hero.sprite.operate(hero.pos) -- the sprite layer.
	// hero.sprite.parent.add(new Identification(hero.sprite.center()
	//     .offset(0, -16))) -- VFX only, and Identification is unported.

	// Sample.INSTANCE.play(Assets.Sounds.READ) -- audio only.
	onSpellCast(tome, hero);
}

const messages::MessageClass* HolyIntuition::messageClass() const {
	static const messages::MessageClass kChain{
		kName, InventoryClericSpell::messageClass()};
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
