// SPD C++17 port -- com.watabou.noosa.ui.Component (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/noosa/ui/Component.java
//
// Component is a Group that owns an axis-aligned rectangle (x, y, width,
// height) plus two hooks: createChildren() builds the child widgets and
// layout() repositions them after the rectangle changes.
//
// Difference from Java: the Java constructor calls the virtual
// createChildren(). C++ must never dispatch to a virtual from a constructor
// (the subclass part does not exist yet), so the constructor here is trivial
// and init() performs that call once the object is fully constructed. A
// factory or subclass calls init() explicitly after construction.
#pragma once

#include "game/com/watabou/noosa/Group.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {
namespace ui {

class Component : public Group {
public:
	Component() = default;

	// Java's constructor called createChildren(); C++ cannot, so callers run
	// this after construction instead.
	void init() { createChildren(); }

	Component* setPos(float px, float py);
	Component* setSize(float w, float h);
	Component* setRect(float px, float py, float w, float h);
	Component* fill(const Component& c);

	bool inside(float px, float py) const;

	float left() const;
	float right() const;
	float centerX() const;
	float top() const;
	float bottom() const;
	float centerY() const;
	float width() const;
	float height() const;

protected:
	float x_ = 0.0f;
	float y_ = 0.0f;
	float width_ = 0.0f;
	float height_ = 0.0f;

	virtual void createChildren() {}
	virtual void layout() {}
};

}  // namespace ui
}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
