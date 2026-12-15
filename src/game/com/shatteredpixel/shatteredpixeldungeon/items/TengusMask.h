// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.TengusMask
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   TengusMask.java (118 lines)
//
// PORTED:
//   * the instance initializer (:48-55): not stackable, WEAR as the default
//     action and unique. `image = ItemSpriteSheet.MASK` is an unported asset
//     id, so image_ keeps Item's default (the Dagger policy);
//   * actions() (:57-62), adding AC_WEAR to Item's DROP/THROW;
//   * execute(WEAR)'s curUser assignment (:65-76). The subclass window is UI;
//   * doPickUp() (:78-82): Badges.validateMastery() is an achievement hook with
//     no headless state and is skipped; the base pickup is a loud stub;
//   * isUpgradable()/isIdentified() (:84-92);
//   * choose(HeroSubClass) (:94-117) up to the first unported dependency:
//     detach (a loud stub in Item), then the Catalog hook (skipped, journal),
//     spend/busy, the subclass assignment and Talent.initSubclassTalents are
//     real, and the Preparation buff (Assassin + invisible) refuses when that
//     branch is reached. The sprite/Sample/Emitter/GLog tail is rendering and
//     audio only.
//
// -fno-rtti: the Messages chain is TengusMask -> Item -> java.lang.Object and
// javaClassName() is the JVM binary name.
#pragma once

#include <cstdint>

#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

class TengusMask : public Item {
public:
	// Java (:46): private static final String AC_WEAR = "WEAR";
	static constexpr const char* AC_WEAR = "WEAR";

	TengusMask();
	~TengusMask() override = default;

	// Java (:57-62).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:64-76). PARTIAL: curUser is set like Java; the subclass window is
	// unported UI and refuses.
	void execute(actors::hero::Hero* hero, const spd::String& action) override;
	// C++ hides the base overload of the same name; Java keeps both.
	using Item::execute;

	// Java (:78-82). Badges is unported (skipped); the base is a loud stub.
	bool doPickUp(actors::hero::Hero* hero, int32_t pos) override;
	// C++ hides the base overload of the same name; Java keeps both.
	using Item::doPickUp;

	// Java (:84-92).
	bool isUpgradable() override;
	bool isIdentified() override;

	// Java (:94-117). PARTIAL: see the header note. Reads Item::curUser, the
	// hero that execute(WEAR) stored (Java's protected static field).
	void choose(actors::hero::HeroSubClass way);

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
