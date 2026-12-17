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
#include <map>
#include <memory>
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

	// Java: public synchronized Gizmo recycle( Class<? extends Gizmo> c )
	// without the class argument (Java's recycle(null)): reuse the first dead
	// member of any type, never create.
	spd::Ref<Gizmo> recycle();
	spd::Ref<Gizmo> getFirstAvailable();

	// Java: recycle( Class ) for a concrete type T. C++ has no reflection
	// (-fno-rtti), so the "new instance" branch is spd::makeRef<T>() and the
	// exact-class filter (`g.getClass() == c`) is a type token recorded when
	// this path creates a member: a dead member is reused only if it was
	// created as exactly T. Members added through the untyped add() are never
	// reused by the typed path (documented limitation, see Group.cpp).
	template <class T>
	spd::Ref<T> recycle() {
		const void* token = typeToken<T>();
		for (int i = 0; i < length; i++) {
			spd::Ref<Gizmo>& g = members_[static_cast<size_t>(i)];
			if (g && !g->exists) {
				const auto it = memberTypes_.find(g.get());
				if (it != memberTypes_.end() && it->second == token) {
					// The token proves the dynamic type, so the downcast is
					// checked-by-construction.
					return std::static_pointer_cast<T>(g);
				}
			}
		}

		spd::Ref<T> fresh = spd::makeRef<T>();
		add(fresh);
		memberTypes_[fresh.get()] = token;
		return fresh;
	}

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

private:
	// One unique address per T: the reflection-free stand-in for Java's
	// `g.getClass() == c`.
	template <class T>
	static const void* typeToken() {
		static const char token = 0;
		return &token;
	}

	// Type tokens of the members created through recycle<T>(), keyed by
	// member address so reordering (bringToFront, sendToBack, ...) cannot
	// invalidate them. Java keeps no such table: it asks the object.
	std::map<const Gizmo*, const void*> memberTypes_;
};

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
