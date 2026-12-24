// SPD C++17 port -- com.watabou.noosa.Group. See Group.h.
#include "game/com/watabou/noosa/Group.h"

#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

void Group::destroy() {
	Gizmo::destroy();
	for (int i = 0; i < length; i++) {
		spd::Ref<Gizmo>& g = members_[static_cast<size_t>(i)];
		if (g) {
			g->destroy();
		}
	}
	members_.clear();
	memberTypes_.clear();
	length = 0;
}

void Group::update() {
	for (int i = 0; i < length && i < static_cast<int>(members_.size()); i++) {
		spd::Ref<Gizmo> g = members_[static_cast<size_t>(i)];
		if (g && g->exists && g->active) {
			g->update();
		}
	}
}

void Group::draw() {
	for (int i = 0; i < length && i < static_cast<int>(members_.size()); i++) {
		spd::Ref<Gizmo> g = members_[static_cast<size_t>(i)];
		if (g && g->exists && g->isVisible()) {
			g->draw();
		}
	}
}

void Group::kill() {
	// A killed group keeps all its members, but they get killed too.
	for (int i = 0; i < length && i < static_cast<int>(members_.size()); i++) {
		spd::Ref<Gizmo> g = members_[static_cast<size_t>(i)];
		if (g && g->exists) {
			g->kill();
		}
	}
	Gizmo::kill();
}

int Group::indexOf(const Gizmo* g) const {
	for (size_t i = 0; i < members_.size(); i++) {
		if (members_[i].get() == g) return static_cast<int>(i);
	}
	return -1;
}

spd::Ref<Gizmo> Group::add(const spd::Ref<Gizmo>& g) {
	if (!g) return nullptr;

	if (g->parent == this) {
		return g;
	}

	if (g->parent != nullptr) {
		g->parent->remove(g);
	}

	// Find an empty slot for the new member.
	for (int i = 0; i < length; i++) {
		if (members_[static_cast<size_t>(i)] == nullptr) {
			members_[static_cast<size_t>(i)] = g;
			g->parent = this;
			return g;
		}
	}

	members_.push_back(g);
	g->parent = this;
	length++;
	return g;
}

spd::Ref<Gizmo> Group::addToFront(const spd::Ref<Gizmo>& g) {
	if (!g) return nullptr;

	if (g->parent == this) {
		return g;
	}

	if (g->parent != nullptr) {
		g->parent->remove(g);
	}

	// Faithful to Java: scan from the end for a run of holes and take the
	// first hole that is at index 0 or directly after a non-null slot.
	for (int i = length - 1; i >= 0; i--) {
		if (members_[static_cast<size_t>(i)] == nullptr) {
			if (i == 0 || members_[static_cast<size_t>(i - 1)] != nullptr) {
				members_[static_cast<size_t>(i)] = g;
				g->parent = this;
				return g;
			}
		} else {
			break;
		}
	}

	members_.push_back(g);
	g->parent = this;
	length++;
	return g;
}

spd::Ref<Gizmo> Group::addToBack(const spd::Ref<Gizmo>& g) {
	if (!g) return nullptr;

	if (g->parent == this) {
		sendToBack(g.get());
		return g;
	}

	if (g->parent != nullptr) {
		g->parent->remove(g);
	}

	if (!members_.empty() && members_[0] == nullptr) {
		members_[0] = g;
		g->parent = this;
		return g;
	}

	members_.insert(members_.begin(), g);
	g->parent = this;
	length++;
	return g;
}

spd::Ref<Gizmo> Group::recycle() {
	return getFirstAvailable();
}

spd::Ref<Gizmo> Group::getFirstAvailable() {
	for (int i = 0; i < length; i++) {
		spd::Ref<Gizmo>& g = members_[static_cast<size_t>(i)];
		if (g && !g->exists) {
			return g;
		}
	}
	return nullptr;
}

spd::Ref<Gizmo> Group::erase(Gizmo* g) {
	const int index = indexOf(g);
	if (index != -1) {
		spd::Ref<Gizmo> removed = members_[static_cast<size_t>(index)];
		members_[static_cast<size_t>(index)] = nullptr;
		memberTypes_.erase(g);
		g->parent = nullptr;
		return removed;
	}
	return nullptr;
}

spd::Ref<Gizmo> Group::remove(Gizmo* g) {
	const int index = indexOf(g);
	if (index != -1) {
		spd::Ref<Gizmo> removed = members_[static_cast<size_t>(index)];
		members_.erase(members_.begin() + index);
		memberTypes_.erase(g);
		length--;
		g->parent = nullptr;
		return removed;
	}
	return nullptr;
}

spd::Ref<Gizmo> Group::replace(Gizmo* oldOne, const spd::Ref<Gizmo>& newOne) {
	const int index = indexOf(oldOne);
	if (index != -1) {
		members_[static_cast<size_t>(index)] = newOne;
		// The replacement arrives untyped (Java keeps its real class; the
		// port only tags members created by recycle<T>), so drop the old
		// tag instead of carrying it over to a possibly different type.
		memberTypes_.erase(oldOne);
		if (newOne) newOne->parent = this;
		oldOne->parent = nullptr;
		return newOne;
	}
	return nullptr;
}

int Group::countLiving() const {
	int count = 0;
	for (int i = 0; i < length; i++) {
		const spd::Ref<Gizmo>& g = members_[static_cast<size_t>(i)];
		if (g && g->exists && g->alive) count++;
	}
	return count;
}

int Group::countDead() const {
	int count = 0;
	for (int i = 0; i < length; i++) {
		const spd::Ref<Gizmo>& g = members_[static_cast<size_t>(i)];
		if (g && !g->alive) count++;
	}
	return count;
}

spd::Ref<Gizmo> Group::random() {
	if (length > 0) {
		return members_[static_cast<size_t>(utils::Random::Int(length))];
	}
	return nullptr;
}

void Group::clear() {
	if (length == 0) return;
	for (int i = 0; i < length; i++) {
		spd::Ref<Gizmo>& g = members_[static_cast<size_t>(i)];
		if (g) g->parent = nullptr;
	}
	members_.clear();
	memberTypes_.clear();
	length = 0;
}

spd::Ref<Gizmo> Group::bringToFront(Gizmo* g) {
	const int index = indexOf(g);
	if (index == -1) return nullptr;
	spd::Ref<Gizmo> kept = members_[static_cast<size_t>(index)];
	members_.erase(members_.begin() + index);
	members_.push_back(kept);
	return kept;
}

spd::Ref<Gizmo> Group::sendToBack(Gizmo* g) {
	const int index = indexOf(g);
	if (index == -1) return nullptr;
	spd::Ref<Gizmo> kept = members_[static_cast<size_t>(index)];
	members_.erase(members_.begin() + index);
	members_.insert(members_.begin(), kept);
	return kept;
}

spd::Ref<Gizmo> Group::get(int index) const {
	if (index < 0 || index >= static_cast<int>(members_.size())) return nullptr;
	return members_[static_cast<size_t>(index)];
}

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
