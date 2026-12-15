// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// BlobImmunity (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/BlobImmunity.java (84 lines): a POSITIVE FlavourBuff with a 20-turn
//   DURATION that makes its target immune to every harmful blob, draws
//   BuffIndicator.IMMUNITY and fades with the remaining time.
//
// The Java class fills `immunities` from a second instance initializer with
// one Class per blob (:61-82). The port's HashSet<Class> replacement is an
// ArrayList of dotted Java names (Buff.h's representation decision), so each
// entry below is Blob's own javaClassName() string.
//
// ONLY PORTED BLOBS ARE LISTED. MagicalFireRoom.EternalFire,
// Tengu.FireAbility.FireBlob and VaultFlameTraps have no C++ class in this
// tree; adding a name no object can ever answer to would be dead data, so
// they are documented here instead (see BlobImmunity.cpp).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class BlobImmunity : public FlavourBuff {
public:
	// Java: public static final float DURATION = 20f; (:49).
	static constexpr float DURATION = 20.0f;

	// Java's instance initializers (:45-47 POSITIVE, :61-82 the immunity set).
	BlobImmunity();

	int32_t icon() override;
	float iconFadePercent() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
