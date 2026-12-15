// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// Web (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/
//   Web.java (114 lines): the spider-web field. It acts just before the hero
//   (HERO_PRIO + 1) so the terrain flags it changes are in place for the
//   hero's move, decays by one per turn, and marks its cells solid + flamable.
//
// PORTED:
//   * evolve() (:41-59) -- decay by one and volume accounting over the area,
//     queueing cells that just expired for a flag refresh.
//   * seed() (:61-65), clear() (:79-84), fullyClear() (:86-90),
//     onBuildFlagMaps() (:92-99), onUpdateCellFlags() (:101-108).
//   * affectChar() (:67-70) -- Buff.prolong(Roots, DURATION); Roots is ported.
//   * tileDesc() (:110-113) -- the "desc" message.
//
// GUARDED (loud, never a silent state change):
//   * use(BlobEmitter) (:72-77): effects.BlobEmitter and
//     effects.particles.WebParticle are NOT ported. The emitter pointer is
//     still stored by Blob::use; a null emitter keeps Java's NPE, a non-null
//     one refuses the pour (the same policy Fire.h documents).
//   * The LEVEL integration is frozen in this batch: Level.cpp's
//     updateCellFlags()/buildFlagMaps() refuse while any blob is installed
//     (their Blob::onUpdateCellFlags()/onBuildFlagMaps() dispatch is
//     unported), so seed()/clear()/fullyClear() refuse there exactly as
//     Level.cpp documents. The Web methods themselves are faithful for when
//     that dispatch lands.
//
// The Blob.h seam note: Blob has no messageClass() virtual, so the message
// chain Web -> Blob -> Actor -> Object lives file-locally in Web.cpp and
// tileDesc() resolves "desc" through it (the same shape Fire.cpp uses).
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {

class Char;

namespace blobs {

class Web : public Blob {
public:
	// Java's instance initializer (:36-39): actPriority = HERO_PRIO + 1.
	Web();

	// Java: public static void affectChar( Char ch ) (:67-70).
	static void affectChar(Char& ch);

	// Java: @Override public void use( BlobEmitter emitter ) (:72-77).
	void use(effects::BlobEmitter* emitter) override;

	// Java: @Override public void seed( Level level, int cell, int amount )
	// (:61-65).
	void seed(levels::Level& level, int32_t cell, int32_t amount) override;

	// Java: @Override public void clear(int cell) (:79-84).
	void clear(int32_t cell) override;

	// Java: @Override public void fullyClear() (:86-90).
	void fullyClear() override;

	// Java: @Override public void onBuildFlagMaps( Level l ) (:92-99).
	void onBuildFlagMaps(levels::Level& l) override;

	// Java: @Override public void onUpdateCellFlags( Level l, int cell )
	// (:101-108).
	void onUpdateCellFlags(levels::Level& l, int32_t cell) override;

	// Java: @Override public String tileDesc() (:110-113).
	spd::String tileDesc() override;

	// -fno-rtti seams (see Blob.h).
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java: @Override protected void evolve() (:41-59).
	void evolve() override;
};

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
