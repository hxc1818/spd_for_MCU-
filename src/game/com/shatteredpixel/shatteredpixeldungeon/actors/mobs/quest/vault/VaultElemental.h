// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault.
// VaultElemental (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   quest/vault/VaultElemental.java (85 lines)
//
// A dwarven-vault Elemental. The abstract base only adds the weighted
// Fire/Frost/Shock factory; the three concrete nested classes enable stealth
// gameplay and guarantee a DwarfToken drop on top of their Elemental stats.
//
// PORTED IN FULL: random() (:30-39) and the three nested initializers
// (:41-84).
//
// NESTED CLASSES: the concrete subclasses are registered under their JVM
// binary names (with '$'); the abstract base is not restorable and is not
// registered. They are defined after VaultElemental's closing brace because
// C++ regards the enclosing class as incomplete inside its own
// member-specification (the Elemental/Shaman convention).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Elemental.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {
namespace quest {
namespace vault {

class VaultElemental : public Elemental {
public:
	// Java: public static Class<? extends Elemental> random() (:30-39).
	// Java's Class object is the Bundlable registry entry (-fno-rtti). This
	// hides Elemental::random(), exactly like Java's static method.
	static const spd::Class* random();

	// Java's concrete nested subclasses (:41-84), declared here and defined
	// after VaultElemental's closing brace (see the header note).
	class Fire;
	class Frost;
	class Shock;
};

// Java: public static class Fire extends FireElemental (:41-54)
class VaultElemental::Fire : public Elemental::FireElemental {
public:
	Fire();

	const char* javaClassName() const override;
};

// Java: public static class Frost extends FrostElemental (:56-69)
class VaultElemental::Frost : public Elemental::FrostElemental {
public:
	Frost();

	const char* javaClassName() const override;
};

// Java: public static class Shock extends ShockElemental (:71-84)
class VaultElemental::Shock : public Elemental::ShockElemental {
public:
	Shock();

	const char* javaClassName() const override;
};

}  // namespace vault
}  // namespace quest
}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
