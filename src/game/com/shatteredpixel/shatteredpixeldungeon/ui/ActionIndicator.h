// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.ActionIndicator (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   ActionIndicator.java
//
// WHAT THIS IS: the left tag that shows the hero's current contextual action
// (the "do the obvious thing" button). A pluggable Action supplies the name,
// the primary/secondary visuals, the indicator colour and the effect; the tag
// refreshes when setAction()/clearAction()/refresh() run and dims while the
// hero is not ready.
//
// PORT NOTES
//   * Java's constructor runs createChildren() through Component. C++ cannot
//     dispatch to a virtual from a constructor, so makeRef + init() (or the
//     create() factory) is the pattern here, exactly like Tag.
//   * Java's Action.primaryVisual() returns `new HeroIcon(this)`. The
//     HeroIcon(Action) constructor is blocked in this port (see HeroIcon.h),
//     so the default returns HeroIcon(actionIcon()), which is the same frame
//     the Java constructor would pick.
//   * layout()'s BitmapText baseline special case cannot be reproduced
//     without RTTI; the generic Visual height is used (TODO in the .cpp).
//   * Dungeon.hero is null outside a run; Java would NPE, the port treats it as
//     "not ready" (alpha 1, clicks ignored).
//
// NAME NOTE: Java has the static field `action` and no method of that name in
// this class, so the field keeps its Java spelling.
#pragma once

#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Tag.h"
#include "game/com/watabou/noosa/Visual.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

class ActionIndicator : public Tag {
public:
	// Java: public interface Action (:191-213)
	class Action {
	public:
		virtual ~Action() = default;

		virtual std::string actionName() = 0;

		// Java: default int actionIcon() { return HeroIcon.NONE; }
		virtual int actionIcon();
		// Java: default Visual primaryVisual() { return new HeroIcon(this); }
		virtual spd::Ref<watabou::noosa::Visual> primaryVisual();
		// Java: default Visual secondaryVisual() { return null; }
		virtual spd::Ref<watabou::noosa::Visual> secondaryVisual();

		virtual int indicatorColor() = 0;
		virtual void doAction() = 0;
	};

	// Java: public static Action action; (:37)
	inline static spd::Ref<Action> action;
	// Java: public static ActionIndicator instance; (:38)
	inline static ActionIndicator* instance = nullptr;

	ActionIndicator();

	// makeRef + init().
	static spd::Ref<ActionIndicator> create();

	// Java: @Override public void destroy() (:54-58)
	void destroy() override;
	// Java: @Override public void update() (:85-134)
	void update() override;

	// Java: public static void setAction( Action action ) (:164-169)
	static void setAction(const spd::Ref<Action>& action);
	// Java: public static void clearAction() (:171-173)
	static void clearAction();
	// Java: public static void clearAction( Action action ) (:175-181)
	static void clearAction(const spd::Ref<Action>& action);
	// Java: public static void refresh() (:183-189)
	static void refresh();

protected:
	// Java: @Override public GameAction keyAction() (:49-52)
	watabou::input::GameAction keyAction() override;
	// Java: @Override protected synchronized void layout() (:60-81)
	void layout() override;

	// Java: @Override protected void onPointerDown() (:136-139)
	void onPointerDown() override;
	// Java: @Override protected void onPointerUp() (:141-144)
	void onPointerUp() override;
	// Java: @Override protected void onClick() (:146-152)
	void onClick() override;

	// Java: @Override protected String hoverText() (:154-162). Port-only
	// declaration: Button has no hover hook in this build.
	std::string hoverText() override;

private:
	// Java: Visual primaryVis; Visual secondVis; (:34-35)
	spd::Ref<watabou::noosa::Visual> primaryVis;
	spd::Ref<watabou::noosa::Visual> secondVis;

	// Java: private boolean needsRefresh = false; (:83)
	bool needsRefresh = false;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
