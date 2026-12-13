// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// HeroAction (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   HeroAction.java (91 lines)
//
// WHAT THIS IS: the hero's queued intent. Java's outer class holds `dst` and
// ten static nested subclasses; Interact and Attack add an object reference
// (a Char). The port keeps the same shape and the same field defaults
// (int dst = 0).
//
// -fno-rtti SEAM: Java dispatches on `curAction instanceof HeroAction.Move`
// and then casts. C++ has no RTTI here, so every subclass reports a Type tag
// from the sealed hierarchy (type()). A caller switches on the tag and then
// static_casts -- exactly the Java cast, with the tag proving it. The tag
// order is Java's declaration order.
//
// OWNERSHIP: HeroAction instances are plain objects; the Hero owns them
// through spd::Ref<HeroAction> curAction/lastAction (Java's GC did). The Char
// references inside Interact/Attack are non-owning, exactly like Java's --
// the level/scheduler owns every Char.
#pragma once

#include <cstdint>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {

// Ported in actors/Char.h; only a pointer is stored here.
class Char;

namespace hero {

class HeroAction {
public:
	// Java's `instanceof`/cast chain, as a tag. Declaration order follows
	// HeroAction.java so a switch reads like the Java if-chain.
	enum class Type : int32_t {
		BASE,
		MOVE,
		PICKUP,
		OPEN_CHEST,
		BUY,
		INTERACT,
		UNLOCK,
		LVL_TRANSITION,
		MINE,
		ALCHEMY,
		ATTACK,
	};

	HeroAction() = default;
	virtual ~HeroAction() = default;

	// Java: the outer class has no type method; this is the -fno-rtti tag.
	virtual Type type() const;

	// Java: public int dst; (:28).
	int32_t dst = 0;

	// The ten nested classes, declared here and defined below the outer class
	// (a nested class cannot derive from its own incomplete enclosing class).
	class Move;
	class PickUp;
	class OpenChest;
	class Buy;
	class Interact;
	class Unlock;
	class LvlTransition;
	class Mine;
	class Alchemy;
	class Attack;
};

class HeroAction::Move : public HeroAction {
public:
	explicit Move(int32_t dst);
	Type type() const override;
};

class HeroAction::PickUp : public HeroAction {
public:
	explicit PickUp(int32_t dst);
	Type type() const override;
};

class HeroAction::OpenChest : public HeroAction {
public:
	explicit OpenChest(int32_t dst);
	Type type() const override;
};

class HeroAction::Buy : public HeroAction {
public:
	explicit Buy(int32_t dst);
	Type type() const override;
};

class HeroAction::Interact : public HeroAction {
public:
	// Java: public Char ch; (:55). Non-owning, see the header.
	Char* ch = nullptr;
	explicit Interact(Char* ch);
	Type type() const override;
};

class HeroAction::Unlock : public HeroAction {
public:
	explicit Unlock(int32_t door);
	Type type() const override;
};

class HeroAction::LvlTransition : public HeroAction {
public:
	explicit LvlTransition(int32_t stairs);
	Type type() const override;
};

class HeroAction::Mine : public HeroAction {
public:
	explicit Mine(int32_t wall);
	Type type() const override;
};

class HeroAction::Alchemy : public HeroAction {
public:
	explicit Alchemy(int32_t pot);
	Type type() const override;
};

class HeroAction::Attack : public HeroAction {
public:
	// Java: public Char target; (:86). Non-owning, see the header.
	Char* target = nullptr;
	explicit Attack(Char* target);
	Type type() const override;
};

}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
