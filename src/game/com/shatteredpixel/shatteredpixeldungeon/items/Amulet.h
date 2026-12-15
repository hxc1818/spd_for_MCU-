// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.Amulet
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   Amulet.java (145 lines)
//
// PORTED:
//   * the instance initializer (:44-48): unique. `image =
//     ItemSpriteSheet.AMULET` is an unported asset id (the Dagger policy);
//   * actions() (:50-59): END is offered unless the hero carries the
//     AscensionChallenge buff. That buff is unported, so the check is the
//     exact-class name lookup -- it can never match in this build, exactly
//     like Java with no such buff attached;
//   * execute(END) (:61-69) and the showAmuletScene() routing (:101-121): the
//     scene switch, Badges and the global save are unported UI/meta state and
//     refuse;
//   * doPickUp() (:71-99): the base pickup is a loud stub; the statistics /
//     delayed-scene block after it is written faithfully but unreachable until
//     the base lands;
//   * desc() (:133-144) with the origins/ascent split, isIdentified() and
//     isUpgradable() (:123-131).
//
// -fno-rtti: the Messages chain is Amulet -> Item -> java.lang.Object and
// javaClassName() is the JVM binary name.
#pragma once

#include <cstdint>

#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

class Amulet : public Item {
public:
	// Java (:42): private static final String AC_END = "END";
	static constexpr const char* AC_END = "END";

	Amulet();
	~Amulet() override = default;

	// Java (:50-59). NPEs like Java when hero is null.
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:61-69).
	void execute(actors::hero::Hero* hero, const spd::String& action) override;
	// C++ hides the base overload of the same name; Java keeps both.
	using Item::execute;

	// Java (:71-99). The base is a loud stub; see the header note.
	bool doPickUp(actors::hero::Hero* hero, int32_t pos) override;
	// C++ hides the base overload of the same name; Java keeps both.
	using Item::doPickUp;

	// Java (:123-131).
	bool isIdentified() override;
	bool isUpgradable() override;

	// Java (:133-144).
	spd::String desc() override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

private:
	// Java (:101-121) -- LOUD STUB: AmuletScene and the scene switch.
	void showAmuletScene(bool showText);
};

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
