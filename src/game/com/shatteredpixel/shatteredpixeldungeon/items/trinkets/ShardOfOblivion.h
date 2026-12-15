// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// ShardOfOblivion (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   trinkets/ShardOfOblivion.java (226 lines) on Trinket.h.
//
// PORTED:
//   * the sprite-image initializer is an unported asset id (image_ stays at
//     Item's default);
//   * AC_IDENTIFY (:53), upgradeEnergyCost() (:55-59) = 6 + 2*level;
//   * statsDesc() (:61-68);
//   * actions() (:70-75) and the AC_IDENTIFY branch of execute() (:77-86);
//   * passiveIDDisabled() (:138-140);
//   * lootChanceMultiplier(int) (:196-225): the five equipped slots, both
//     use trackers and Java's min(level+1) cap;
//   * the nested WandUseTracker (:142-165) and ThrownUseTracker (:167-190),
//     both registered under their exact $-qualified JVM names.
//
// SEAMS:
//   * identifySelector (:88-136) is a WndBag.ItemSelector anonymous class.
//     WndBag and the selector UI are unported, so it cannot be declared and
//     GameScene has no selectItem(). Its item predicate is
//     `!item.isIdentified() && item.isUpgradable()`, and onSelect works
//     through Weapon/Armor/Ring/Wand::readyToIdentify(), Talent, Badges,
//     Sample and the sprite -- none of it changes save state.
//   * tintIcon() is the ported Image::hardlight call.
//   * ThrownUseTracker's icon id 85 (BuffIndicator.THROWN_WEP) is not in the
//     ported BuffIndicator surface yet; it is kept as the exact Java value
//     with a local constant (the BarkSkin/FrostImbue precedent).
//
// -fno-rtti: the Messages chain is ShardOfOblivion -> Trinket -> Item ->
// java.lang.Object; each tracker chains to FlavourBuff -> Buff.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/Trinket.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace trinkets {

class ShardOfOblivion : public Trinket {
public:
	// Java (:53): public static final String AC_IDENTIFY = "IDENTIFY";
	static constexpr const char* AC_IDENTIFY = "IDENTIFY";

	// Java (:142) / (:167). Declared first so the registry uses below name
	// the nested types; defined after the class.
	class WandUseTracker;
	class ThrownUseTracker;

	ShardOfOblivion();
	~ShardOfOblivion() override = default;

	// Java (:61-68).
	spd::String statsDesc() override;

	// Java (:70-75).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:77-86). PARTIAL: the selector is the seam.
	void execute(actors::hero::Hero* hero, const spd::String& action) override;
	// C++ hides the base overload of the same name; Java keeps both.
	using Item::execute;

	// Java (:138-140).
	static bool passiveIDDisabled();

	// Java (:192-194).
	static float lootChanceMultiplier();
	// Java (:196-225).
	static float lootChanceMultiplier(int32_t level);

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:55-59).
	int32_t upgradeEnergyCost() override;
};

// Java (:142-165), out of line.
class ShardOfOblivion::WandUseTracker : public actors::buffs::FlavourBuff {
public:
	WandUseTracker();

	// Java (:148): public static float DURATION = 50f;
	static float DURATION;

	// Java (:150-153).
	int32_t icon() override;
	// Java (:155-158).
	void tintIcon(watabou::noosa::Image& icon) override;
	// Java (:160-163).
	float iconFadePercent() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java (:167-190), out of line.
class ShardOfOblivion::ThrownUseTracker : public actors::buffs::FlavourBuff {
public:
	ThrownUseTracker();

	// Java (:173): public static float DURATION = 50f;
	static float DURATION;

	// Java (:175-178).
	int32_t icon() override;
	// Java (:180-183).
	void tintIcon(watabou::noosa::Image& icon) override;
	// Java (:185-188).
	float iconFadePercent() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace trinkets
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
