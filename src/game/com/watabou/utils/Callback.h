// SPD C++17 port -- com.watabou.utils.Callback (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/utils/Callback.java
//
//   public interface Callback { void call(); }
//
// Java call sites do `new Callback() { public void call() { ... } }`, i.e. an
// anonymous inner class. In C++ that is a local subclass of this abstract base,
// so `call()` is a pure virtual and there is a virtual destructor.
//
// OWNERSHIP: a Callback is passed around and outlives the call that created it
// (see `sprite.attack(target, new Callback() {...})` -- the animation holds it
// until it finishes). That is exactly the case compat.h describes for identity
// objects, so call sites hold `spd::Ref<Callback>` and pass it along. The virtual
// destructor is what makes `Ref<Callback>` deleting a derived object safe.
#pragma once

#include "compat/compat.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

class Callback {
public:
	// Required: call sites hand out `Ref<Callback>` pointing at a derived type.
	virtual ~Callback() = default;

	// Java: void call();
	virtual void call() = 0;
};

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
