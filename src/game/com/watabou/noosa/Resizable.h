// SPD C++17 port -- com.watabou.noosa.Resizable (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/noosa/Resizable.java
//
// The Java interface becomes a pure-virtual C++ interface. Its three methods
// intentionally keep Java's names, including width()/height(): implementers
// already have those as ordinary methods, and a class only becomes Resizable
// when it opts in with `public Resizable`.
//
// No existing port implements it yet. Like every Java interface, it has no
// state; the .cpp only anchors the out-of-line destructor so the interface has
// one definition unit, matching the one-.h-plus-.cpp rule for this wave.

#pragma once

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

class Resizable {
public:
	virtual ~Resizable();

	// Java: public void size( float width, float height );
	virtual void size(float width, float height) = 0;

	// Java: public float width();
	virtual float width() = 0;

	// Java: public float height();
	virtual float height() = 0;
};

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
