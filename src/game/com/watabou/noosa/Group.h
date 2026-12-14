// SPD C++17 port -- com.watabou.noosa.Group (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/noosa/Group.java
//
// Group is a Gizmo that owns a list of child Gizmos. The list deliberately
// keeps NULL HOLES (erase() replaces with null, add() reuses the first hole)
// because the Java code relies on that: indices stay stable while sprites are
// recycled, and length counts occupied slots, not vector size.
//
// Ownership: spd::Ref<Gizmo> per child. The child's `parent` back-pointer is
// raw, so there is no reference cycle.
#pragma once

#include <algorithm>
#include <functional>
#include <vector>

#include "compat/compat.h"
#include "game/com/watabou/noosa/Gizmo.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

class Group : public Gizmo {
public:
	Group() = default;

	// Number of OCCUPIED slots, mirroring Java's public int length.
	int length = 0;

	void destroy() override;
	void update() override;
	void draw() override;
	void kill() override;

	int indexOf(const Gizmo* g) const;

	spd::Ref<Gizmo> add(const spd::Ref<Gizmo>& g);
	spd::Ref<Gizmo> addToFront(const spd::Ref<Gizmo>& g);
	spd::Ref<Gizmo> addToBack(const spd::Ref<Gizmo>& g);

	// Reuse the first dead member. Java's recycle(Class) also creates a new
	// instance via reflection; C++ has no reflection, so callers that need a
	// fresh object construct it themselves and add() it.
	spd::Ref<Gizmo> recycle();
	spd::Ref<Gizmo> getFirstAvailable();

	// Fast removal: the slot becomes null, length is unchanged.
	spd::Ref<Gizmo> erase(Gizmo* g);
	spd::Ref<Gizmo> erase(const spd::Ref<Gizmo>& g) { return erase(g.get()); }

	// Real removal: the vector shifts down, length decreases.
	spd::Ref<Gizmo> remove(Gizmo* g);
	spd::Ref<Gizmo> remove(const spd::Ref<Gizmo>& g) { return remove(g.get()); }

	spd::Ref<Gizmo> replace(Gizmo* oldOne, const spd::Ref<Gizmo>& newOne);

	int countLiving() const;
	int countDead() const;

	spd::Ref<Gizmo> random();

	void clear();

	spd::Ref<Gizmo> bringToFront(Gizmo* g);
	spd::Ref<Gizmo> sendToBack(Gizmo* g);

	// Java: public synchronized void sort(Comparator c)
	// Only sorts when the list is not already sorted, exactly like Java.
	template <class Comparator>
	void sort(Comparator c) {
		for (int i = 0; i < length - 1; i++) {
			if (c(members_[static_cast<size_t>(i)].get(),
			      members_[static_cast<size_t>(i + 1)].get()) > 0) {
				std::stable_sort(
				    members_.begin(),
				    members_.begin() + length,
				    [&c](const spd::Ref<Gizmo>& l, const spd::Ref<Gizmo>& r) {
					    return c(l.get(), r.get()) < 0;
				    });
				return;
			}
		}
	}

	spd::Ref<Gizmo> get(int index) const;

protected:
	std::vector<spd::Ref<Gizmo>> members_;
};

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
