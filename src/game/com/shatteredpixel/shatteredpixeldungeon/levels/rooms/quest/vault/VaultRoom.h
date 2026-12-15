// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.VaultRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   quest/vault/VaultRoom.java (95 lines)
//
// WHAT THIS IS: the abstract base of the dwarven-vault rooms. It pins the size
// policy (always LARGE, 11x11 internally, no merging, size factor 1) and owns
// the weighted table createRoom() picks from.
//
// CONSTRUCTOR: sizeCatProbs() is overridden, so the constructor uses
// StandardRoom's DeferSizeCat tag and calls setSizeCat() once -- Java's virtual
// instance initialiser consumes exactly one draw (StandardRoom.h).
//
// createRoom(): Java instantiates through Reflection. The C++ port keeps the
// exact dotted JVM names and goes through the class registry, so every
// concrete vault room registers itself in its own .cpp. A name whose registry
// entry is still the generated unportedClass() stub aborts loudly instead of
// returning a fake room.
//
// SHADOW, NOT OVERRIDE: StandardRoom::sizeFactor() is non-virtual in the frozen
// base, so VaultRoom::sizeFactor() (and VaultLongRoom's) HIDES it rather than
// overriding it. Direct calls on a VaultRoom resolve here exactly like Java; a
// call through StandardRoom (mobSpawnWeight/connectionWeight do that) binds the
// base, which is the documented limitation of the frozen base.
#pragma once

#include <array>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace quest {
namespace vault {

class VaultRoom : public standard::StandardRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"VaultRoom";

	VaultRoom();

	// Java: @Override public float[] sizeCatProbs() (:38-40)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public int minHeight()/maxHeight()/minWidth()/maxWidth()
	// (:43-48)
	int minHeight() const override;
	int maxHeight() const override;
	int minWidth() const override;
	int maxWidth() const override;

	// Java: @Override public boolean canMerge(Level l, Room other, Point p,
	//                                          int mergeTerrain) (:52-54)
	bool canMerge(Level& l, Room& other,
	              const spd::game::com::watabou::utils::Point& p,
	              int mergeTerrain) override;

	// Java: @Override public int sizeFactor() (:57-59). SHADOW, NOT OVERRIDE --
	// see the header note.
	int sizeFactor() const;

	// Java: public static void setupChances() (:81-83)
	static void setupChances();

	// Java: public static VaultRoom createRoom() (:85-93)
	static VaultRoom* createRoom();

	// -fno-rtti type test: true for VaultRoom, StandardRoom and Room.
	bool isInstanceOf(const char* javaClassName) const override;

	// Registry identity.
	const char* javaClassName() const override;
};

}  // namespace vault
}  // namespace quest
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
