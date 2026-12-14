// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.BrokenSeal
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   BrokenSeal.java (407 lines)
//
// PORTED:
//   * the instance initializer (:60-68): unique, bones = false, both known
//     flags true and INFO_WINDOW as the default action; the sprite id is an
//     unported asset constant, so image_ keeps its base default (the Dagger
//     policy);
//   * the glyph field and its accessors (:70-93). canTransferGlyph() reads
//     Armor.Glyph's class lists by JVM binary name -- the -fno-rtti form of
//     Java's Arrays.asList(Class[]).contains(getClass());
//   * maxShield() (:95-98), actions() (:105-110), name()/info() (:185-198)
//     and isUpgradable() (:200-204);
//   * the Bundlable pair (:232-244) with Java's exact "glyph" key;
//   * WarriorShield, the nested shield buff (:246-406): the shield/cooldown
//     bookkeeping, the icon math and the save format. Its act() refuses only
//     when it actually needs an unported buff (see the class note).
//
// LOUD STUBS (they abort naming the missing classes, never a silent no-op):
//   * execute(AFFIX / INFO_WINDOW) (:112-123) -- GameScene, WndBag and
//     WndUseItem are UI;
//   * affixToArmor()'s glyph-choice window (:134-167) and the Bag detach
//     (:170-174) plus the sprite/sound tail. The seal attachment itself is
//     real: it goes through Armor::affixSeal.
//
// NOT PORTED: glowing() (:100-103) -- ItemSprite.Glowing belongs to the
// sprite layer, which Item.h does not model at all; and the static
// armorSelector (:206-230), a WndBag.ItemSelector that only the UI uses.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ShieldBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

class BrokenSeal : public Item {
public:
	// Java (:55): public static final String AC_AFFIX = "AFFIX";
	static constexpr const char* AC_AFFIX = "AFFIX";
	// Java (:58): the quickslot/tutorial info window.
	static constexpr const char* AC_INFO = "INFO_WINDOW";

	BrokenSeal();
	~BrokenSeal() override = default;

	// Java (:70): private Armor.Glyph glyph; -- public here so tests can read
	// the state without a hero, the same rule Waterskin::volume follows.
	spd::Ref<armor::Armor::Glyph> glyph;

	// Java (:72-85). NPEs like Java when a glyph is set but Dungeon.hero is
	// null (the method reads Dungeon.hero.pointsInTalent unconditionally).
	bool canTransferGlyph();

	// Java (:87-93).
	spd::Ref<armor::Armor::Glyph> getGlyph();
	void setGlyph(spd::Ref<armor::Armor::Glyph> glyph);

	// Java (:95-98): 5-15, based on equip tier and iron will. The armor level
	// parameter is unused by Java too.
	int maxShield(int armTier, int armLvl);

	// Java (:105-110).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:112-123). LOUD STUB: the two UI branches.
	void execute(actors::hero::Hero* hero, const spd::String& action) override;
	// C++ hides the base overload of the same name; Java keeps both.
	using Item::execute;

	// Java (:125-183). PARTIAL: the armor checks and the final attach are
	// real; the window, the Bag detach, GLog, the sprite and the sound are
	// unported and refuse at their exact Java call sites.
	void affixToArmor(armor::Armor* armor, Item* outgoing);

	// Java (:185-198).
	spd::String name() override;
	spd::String info() override;

	// Java (:200-204): a scroll of upgrade can be used directly once, the same
	// as upgrading the armor the seal is affixed to and then removing it.
	bool isUpgradable() override;

	// Java (:232-244).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

	// -----------------------------------------------------------------
	// Java (:246-406): public static class WarriorShield extends ShieldBuff.
	//
	// The shield pool, cooldown, icon math and save format are Java's.
	// act() evaluates Regeneration.regenOn() from the one buff it reads
	// (LockedFloor, ported) and refuses for Combo/HoldFast, which are not
	// ported and are only consulted when attached. tintIcon() is real:
	// noosa::Image's Visual base has resetColor/brightness/invert.
	// -----------------------------------------------------------------
	class WarriorShield : public actors::buffs::ShieldBuff {
	public:
		WarriorShield();

		// Java (:261): private static int COOLDOWN_START = 150; -- public
		// constexpr so tests can pin the number without a hero.
		static constexpr int32_t COOLDOWN_START = 150;

		// Java (:263-315): the BuffIndicator surface.
		int32_t icon() override;
		void tintIcon(watabou::noosa::Image& icon) override;
		float iconFadePercent() override;
		spd::String iconTextDisplay() override;
		spd::String desc() override;

		// Java (:317-345).
		bool act() override;

		// Java (:347-365).
		void activate();
		bool coolingDown() const;
		void reduceCooldown(float percentage);
		void setArmor(armor::Armor* arm);

		// Java (:367-378).
		int maxShield();

		// Java (:380-405).
		void storeInBundle(spd::Bundle& bundle) const override;
		void restoreFromBundle(spd::Bundle& bundle) override;

		const char* javaClassName() const override;
		bool isInstanceOf(const char* javaClassName) const override;
		const messages::MessageClass* messageClass() const override;

	private:
		// Java (:255): private Armor armor; -- a non-owning borrow: the
		// hero's Belongings owns the armor, the buff only points at it (the
		// Buff::target ownership rule). Not saved in Java either.
		armor::Armor* armor = nullptr;

		// Java (:257-259).
		int32_t cooldown = 0;
		float turnsSinceEnemies = 0.0f;
		int32_t initialShield = 0;
	};
};

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
