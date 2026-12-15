// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.sprites.SentrySprite (SPN v4.0.3)
//
// Faithful port of sprites/SentrySprite.java (162 lines): the abstract sentry
// NPC sprite -- one idle cell per variant, a static float bob and shadow
// offset, a charge emitter and its death-ray zap -- plus the Red, VaultScan
// and VaultLaser variants.
//
// PORTED: the constructor's per-variant frame (texOffset), every clone
// (run/attack/charging/die/zap), zap()'s idle + flash + WardParticle burst +
// DeathRay branch (Actor.findChar vs tile centre), link()/update()'s emitter
// bookkeeping, die()/kill(), charge(), play()'s charging gate, place()'s baseY
// capture, turnTo()'s no-op, update()'s sine bob/shadow offset, and each
// variant's texOffset().
// REPRESENTATION: texture( Assets.Sprites.SENTRY ) is omitted (Assets
// unported). Java slices `texture.uvRect(ofs*8, 0, (ofs+1)*8, 15)` directly;
// the headless film of 8x15 cells has exactly that cell for id ofs, so frame
// ids and the 8x15 frame size are exact and only the UVs are placeholders.
//   * Java's virtual texOffset() is read from the constructor, where C++ cannot
//     dispatch to a subclass override, so the constructor takes the offset.
//     texOffset() stays pure virtual for the variants (ElementalSprite's
//     pattern).
//   * SentryRoom.Sentry is unported: zap() keeps everything up to the final
//     ((SentryRoom.Sentry)ch).onZapComplete() and omits only that call.
//   * The emitter pool is unported, so chargeParticles is null without a scene
//     and the pour/burst are skipped. Sample is unported too.
//   * zap(int)/die()/link(Char)/play/place/turnTo SHADOW CharSprite members
//     (non-virtual here).
// UNPORTED DEPENDENCIES: Assets (texture/sounds), SentryRoom, emitter pool,
// Sample.
#pragma once

#include <limits>

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"
#include "game/com/watabou/noosa/particles/Emitter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class SentrySprite : public MobSprite {
public:
	// Java: @Override public void zap( int pos ) (:60-72). SHADOW.
	using CharSprite::zap;
	void zap(int pos);

	// Java: @Override public void link(Char ch) (:74-83). SHADOW.
	void link(Char& ch);

	// Java: @Override public void die() (:85-91). SHADOW.
	void die();

	// Java: @Override public void kill() (:93-99).
	void kill() override;

	// Java: public void charge() (:101-104).
	void charge();

	// Java: @Override public void play(Animation anim) (:106-110). SHADOW.
	void play(const spd::Ref<Animation>& anim);

	// Java: @Override public void place(int cell) (:114-118). SHADOW.
	void place(int cell);

	// Java: @Override public void turnTo(int from, int to) (:120-123). SHADOW.
	void turnTo(int from, int to);

	// Java: @Override public void update() (:125-138).
	void update() override;

	// Java: public static class Red (:140-145), VaultScan (:147-153),
	// VaultLaser (:155-160).
	class Red;
	class VaultScan;
	class VaultLaser;

protected:
	// C++ stand-in for Java's constructor calling the virtual texOffset().
	explicit SentrySprite(int texOffset);

	// Java: protected abstract int texOffset() (:42).
	virtual int texOffset() = 0;

private:
	// Java: private final Animation charging; (:39)
	spd::Ref<Animation> charging;
	// Java: private Emitter chargeParticles; (:40) -- borrowed from the scene.
	watabou::noosa::particles::Emitter* chargeParticles = nullptr;
	// Java: private float baseY = Float.NaN; (:112)
	float baseY = std::numeric_limits<float>::quiet_NaN();
};

// Java: public static class Red extends SentrySprite (:140-145).
class SentrySprite::Red : public SentrySprite {
public:
	Red();

protected:
	int texOffset() override;
};

// Java: public static class VaultScan extends SentrySprite (:147-153).
class SentrySprite::VaultScan : public SentrySprite {
public:
	VaultScan();

protected:
	int texOffset() override;
};

// Java: public static class VaultLaser extends SentrySprite (:155-160).
class SentrySprite::VaultLaser : public SentrySprite {
public:
	VaultLaser();

protected:
	int texOffset() override;
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
