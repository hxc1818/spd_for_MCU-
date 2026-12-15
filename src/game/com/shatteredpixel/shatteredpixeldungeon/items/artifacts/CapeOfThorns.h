// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.artifacts.
// CapeOfThorns (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   artifacts/CapeOfThorns.java (148 lines)
// on the minimal Artifact base (Artifact.h).
//
// PORTED:
//   * the instance initializer (:36-46): levelCap 10, charge 0, chargeCap 100,
//     cooldown 0 and the "NONE" default action (so it can be quickslotted);
//   * passiveBuff() (:48-51);
//   * charge(Hero, float) (:53-62): the cooldown gate, the 4x charge gain and
//     the radiating proc when the cap is reached;
//   * desc() (:64-76) with the equipped inactive/active hint;
//   * CapeOfThorns$Thorns (:78-145): act(), proc(), desc(), icon() and
//     detach(), all operating on the outer artifact's charge/cooldown/exp.
//
// GUARDED STUBS (named, never silently dropped):
//   * GLog lines (inert/radiating/levelup) and Catalog.countUse() are UI and
//     statistics only; skipped with a comment at the call site.
//   * the item sprite asset is omitted like every other image in the
//     headless port.
//
// Thorns is a non-static inner class in Java, so the port keeps an explicit
// `cape_` borrow, set by CapeOfThorns::passiveBuff().
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/Artifact.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace artifacts {

// Java: public class CapeOfThorns extends Artifact (:34).
class CapeOfThorns : public Artifact {
public:
	CapeOfThorns();
	~CapeOfThorns() override = default;

	// Java (:78-145). Declared first so the Ref below names the nested type;
	// defined after the class.
	class Thorns;

	// Java (:48-51).
	spd::Ref<ArtifactBuff> passiveBuff() override;

	// Java (:53-62).
	void charge(actors::hero::Hero* target, float amount) override;

	// Java (:64-76).
	spd::String desc() override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

// Java (:78-145), out of line. The Java inner class has an implicit outer
// reference; the port keeps it explicitly (`cape_`), set by
// CapeOfThorns::passiveBuff().
class CapeOfThorns::Thorns : public Artifact::ArtifactBuff {
public:
	CapeOfThorns* cape_ = nullptr;

	// Java (:80-91).
	bool act() override;

	// Java (:93-123): deflects part of incoming damage while radiating.
	int32_t proc(int32_t damage, actors::Char* attacker,
	             actors::Char* defender);

	// Java (:125-128).
	spd::String desc() override;

	// Java (:130-136).
	int32_t icon() override;

	// Java (:138-143): the cape goes inert and loses its charge.
	void detach() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace artifacts
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
