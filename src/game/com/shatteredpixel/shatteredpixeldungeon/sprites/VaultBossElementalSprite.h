// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.sprites.VaultBossElementalSprite
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/sprites/
//   VaultBossElementalSprite.java (219 lines)
//
// WHAT THIS IS: the vault boss elemental's three-form animation set (fire,
// frost, shock), its form-driven particle emitters, its zap variants, the
// door-lock emitters and the per-form blood colour.
//
// PORTED: perspectiveRaise, updateAnimations()'s form pick, frame offset and
// complete animation table (idle/run/attack/zap/die/operate), setForm(),
// onComplete()'s zap branch, the zap() switch shape, createEmitter()'s form
// switch, link()/update()/die()/kill()'s particle guards and blood()'s
// per-form colours.
//
// REPRESENTATION DECISIONS: texture( Assets.Sprites.VAULT_BOSS_ELEMENTAL ) is
// omitted -- Assets/TextureCache are unported. The film comes from
// SpritesAMFrames.h, so frame ids and the 31x30 frame size are exact and only
// the UVs are placeholders.
//   * VaultBossElemental is UNPORTED, so its nested ElementalForm is a nested
//     stand-in enum here with the same names and order (FIRE, FROST, SHOCK);
//     Java's null form is std::optional.
//   * linkVisuals()/updateForm()'s `ch instanceof VaultBossElemental` branch
//     is unreachable without the mob (documented at the call site).
//   * createDoorEmitters() needs VaultFinalRoom, which is unported, so it
//     returns null exactly like Java's non-VaultFinalRoom branch.
//   * MagicMissile/Lightning bolts, the ((VaultBossElemental)ch)
//     .onZapComplete() callbacks and Sample are effect/audio wiring the
//     sprites batch does not do; the switch on form is kept.
//   * The emitter pool may be absent (headless), so createEmitter() returns
//     null and every particle guard keeps Java's null check.
//   * link()/die()/zap(int) SHADOW non-virtual CharSprite members.
//
// UNPORTED DEPENDENCIES: Assets (texture/sounds), VaultBossElemental,
// VaultFinalRoom, MagicMissile, Lightning, Sample, emitter pool.
#pragma once

#include <array>
#include <optional>

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"
#include "game/com/watabou/noosa/particles/Emitter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class VaultBossElementalSprite : public MobSprite {
public:
	// Stand-in for the unported VaultBossElemental.ElementalForm (same names
	// and declaration order, so ordinal() == static_cast<int>).
	enum class ElementalForm { FIRE, FROST, SHOCK };

	VaultBossElementalSprite();

	// Java: public void setForm(VaultBossElemental.ElementalForm form)
	// (:63-66).
	void setForm(ElementalForm form);

	// Java: @Override public void linkVisuals(Char ch) (:68-76).
	void linkVisuals(Char& ch) override;

	// Java: public void updateForm() (:78-83).
	void updateForm();

	// Java: @Override public void onComplete( Animation anim ) (:130-136).
	void onComplete(Animation& anim) override;

	// Java: @Override public void zap(int cell) (:138-168). SHADOW.
	using CharSprite::zap;
	void zap(int cell);

	// Java: @Override public void link( Char ch ) (:206-216). SHADOW.
	void link(Char& ch);

	// Java: @Override public void update() (:218-226).
	void update() override;

	// Java: @Override public void die() (:228-237). SHADOW.
	void die();

	// Java: @Override public void kill() (:239-249).
	void kill() override;

	// Java: @Override public int blood() (:251-261). SHADOW.
	int blood();

private:
	// Java: private void updateAnimations() (:85-128).
	void updateAnimations();

	// Java: private Emitter createEmitter() (:170-186).
	watabou::noosa::particles::Emitter* createEmitter();

	// Java: private Emitter[] createDoorEmitters() (:188-204).
	std::optional<std::array<watabou::noosa::particles::Emitter*, 2>>
	createDoorEmitters();

	// Java: private Emitter particles; (:41)
	watabou::noosa::particles::Emitter* particles = nullptr;

	// Java: private Emitter[] doorLockVfx; (:45)
	std::optional<std::array<watabou::noosa::particles::Emitter*, 2>>
	    doorLockVfx;

	// Java: private VaultBossElemental.ElementalForm form; (:53). Nullable in
	// Java, so optional here.
	std::optional<ElementalForm> form;

	// Java's switch(form) throws NPE on a null form.
	ElementalForm currentForm() const;
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
