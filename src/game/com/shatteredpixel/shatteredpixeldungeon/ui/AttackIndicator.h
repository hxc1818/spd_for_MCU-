// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.AttackIndicator
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   AttackIndicator.java
//
// WHAT THIS IS: the red tag that previews and attacks the nearest visible
// enemy. It collects the enemies the hero can attack, picks one, shows its
// sprite and dims itself while the hero is not ready.
//
// PORT NOTES
//   * Java's constructor runs createChildren() through Component. C++ cannot
//     dispatch to a virtual from a constructor, so makeRef + init() (or the
//     create() factory) is the pattern here, exactly like Tag.
//   * updateImage()'s Reflection.newInstance(spriteClass) is Mob::newSprite()
//     (the registry-backed sprite factory); the preview sprite is owned by
//     this tag's member list once added, and stays null for a mob whose
//     spriteClass has no C++ sprite.
//   * QuickSlotButton is ported (ui/QuickSlotButton.h), so target() forwards
//     to QuickSlotButton::target(target) like Java, and Hero::handle(int) is
//     ported, so onClick() confirms the attack and advances the hero.
//   * hoverText() resolves WndKeyBindings' message class directly and feeds
//     Button's Tooltip hook.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/DangerIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Tag.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors {
class Char;
namespace mobs {
class Mob;
}
namespace sprites {
class CharSprite;
}
}  // namespace actors

namespace ui {

class AttackIndicator : public Tag {
public:
	// Java: private static final float ENABLED = 1.0f; DISABLED = 0.3f;
	// (:42-43)
	static constexpr float ENABLED = 1.0f;
	static constexpr float DISABLED = 0.3f;

	AttackIndicator();
	~AttackIndicator() override;

	// makeRef + init().
	static spd::Ref<AttackIndicator> create();

	// Clear static instance / raw mob & sprite views when destroyed.
	void destroy() override;

	// Java: @Override public synchronized void update() (:89-112)
	void update() override;

	// Java: public static void target( Char target ) (:205-213)
	static void target(actors::Char* target);
	// Java: public static void updateState() (:215-217)
	static void updateState();
	// Port-only: drop raw Mob* reference when a mob dies or leaves the level.
	static void clearTarget(const actors::Char* targetChar);

protected:
	// Java: @Override public GameAction keyAction() (:67-70)
	watabou::input::GameAction keyAction() override;

	// Java: @Override protected void createChildren() (:72-75)
	void createChildren() override;
	// Java: @Override protected synchronized void layout() (:77-87)
	void layout() override;

	// Java: @Override protected void onPointerDown() (:180-183)
	void onPointerDown() override;
	// Java: @Override protected void onPointerUp() (:185-188)
	void onPointerUp() override;
	// Java: @Override protected void onClick() (:190-198)
	void onClick() override;

	// Java: @Override protected String hoverText() (:200-203).
	std::string hoverText() override;

private:
	// Java: private static float delay; (:45)
	inline static float delay = 0.0f;

	// Java: private static AttackIndicator instance; (:47)
	static AttackIndicator* instance;

	// Java: private CharSprite sprite = null; (:49). Non-owning view: the
	// sprite created by Mob::newSprite() is owned by this tag's member list
	// after add(), exactly like Java's child reference.
	actors::sprites::CharSprite* sprite = nullptr;

	// Java: private Mob lastTarget; (:51)
	actors::mobs::Mob* lastTarget = nullptr;
	// Java: private ArrayList<Mob> candidates = new ArrayList<>(); (:52).
	// Non-owning pointers: the level owns the mobs.
	std::vector<actors::mobs::Mob*> candidates;

	// Java: private boolean enabled = true; (:168)
	bool enabled = true;

	// Java: private synchronized void checkEnemies() (:114-143)
	void checkEnemies();
	// Java: private synchronized void updateImage() (:145-166)
	void updateImage();
	// Java: private synchronized void enable( boolean value ) (:169-174)
	void enable(bool value);
	// Java: private synchronized void visible( boolean value ) (:176-178).
	// NAME DEVIATION: Gizmo already has the field `visible`, so the method is
	// tagVisible() here.
	void tagVisible(bool value);
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
