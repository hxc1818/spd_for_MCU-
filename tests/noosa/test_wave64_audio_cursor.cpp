// Wave 64 lane C tests: Music's playlist/fade API over the HAL Audio group,
// the LINEAR texture filters, and noosa::ui::Cursor state.
//
// WHAT THIS PINS
//  1. Music's Java playlist: playTracks rolls each track's chance into the
//     queue, plays the first, and a track completion advances it; an empty
//     queue refills from trackList; a merely shifted list is "the same" and
//     does not restart; enable(false)/enable(true) stops and replays it.
//  2. The fade envelope: fadeOut() ticks in game time, volumeWithFade()
//     follows it, the callback fires exactly at the end, and a completion
//     during a fade is ignored (Music.java:190).
//  3. update() polls the completion probe (the HAL completion seam) and
//     advances the playlist through it.
//  4. Texture filtering: FogOfWar's cached texture is LINEAR (Java's
//     TextureCache.create), while createSolid stays NEAREST.
//  5. Cursor state: the power-of-two rounding, the recorded type/zoom, the
//     capture flag and the hover-position delta.
//
// The headless HAL stub supplies the audio counters; no display or audio
// device is involved.

#include <cstdio>
#include <cstring>
#include <string>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/FogOfWar.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/audio/Music.h"
#include "game/com/watabou/noosa/ui/Cursor.h"
#include "game/com/watabou/utils/Callback.h"
#include "game/com/watabou/utils/PointF.h"

namespace {

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void checkEq(int got, int want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what, got, want);
		++g_failures;
	}
}

void checkNear(float got, float want, const char* what) {
	++g_checks;
	float diff = got - want;
	if (diff < 0.0f) diff = -diff;
	if (diff > 1e-4f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what, got, want);
		++g_failures;
	}
}

void checkStr(const std::string& got, const char* want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got '%s', want '%s')\n",
		             what, got.c_str(), want);
		++g_failures;
	}
}

// Java's anonymous `new Callback() { public void call() {...} }` in
// Music.fadeOut.
class CountingCallback : public spd::game::com::watabou::utils::Callback {
public:
	explicit CountingCallback(int& calls) : calls_(calls) {}
	void call() override { ++calls_; }

private:
	int& calls_;
};

// Port-only completion source standing in for libGDX's
// Music.OnCompletionListener: reports one finished track, then goes idle.
bool g_completionPending = false;

bool completionProbe() {
	if (!g_completionPending) return false;
	g_completionPending = false;
	return true;
}

}  // namespace

int main() {
	using spd::game::com::shatteredpixel::shatteredpixeldungeon::tiles::
	    FogOfWar;
	using spd::game::com::watabou::input::PointerEvent;
	using spd::game::com::watabou::noosa::Game;
	using spd::game::com::watabou::noosa::Music;
	using spd::game::com::watabou::noosa::Texture;
	using spd::game::com::watabou::noosa::ui::Cursor;
	using spd::game::com::watabou::utils::PointF;

	Music& music = Music::instance();

	// ---------------------------------------------------------------- 1
	music.reset();
	music.enable(true);
	music.volume(1.0f);
	Game::elapsed = 0.0f;

	const char* tracks[] = {"music/a.ogg", "music/b.ogg"};
	const float all[] = {1.0f, 1.0f};

	music.playTracks(tracks, all, 2, false);
	check(music.hasTrackList(), "playTracks remembers the list");
	checkEq(music.trackCount(), 2, "playTracks keeps both tracks");
	checkStr(music.currentTrack(), "music/a.ogg", "the first rolled track plays");
	checkEq(music.trackQueueSize(), 1, "the second track stays queued");
	checkStr(hal_stub_music_path(), "music/a.ogg", "the HAL stream follows");

	// A completion during a fade must not advance (Music.java:190).
	int fadeCalls = 0;
	music.fadeOut(0.5f, spd::makeRef<CountingCallback>(fadeCalls));
	checkNear(music.volumeWithFade(), 1.0f, "the fade starts at full volume");
	music.onTrackCompleted();
	checkStr(music.currentTrack(), "music/a.ogg", "no advance while fading");

	Game::elapsed = 0.25f;
	music.update();
	checkNear(music.volumeWithFade(), 0.5f, "the envelope halves midway");
	checkEq(fadeCalls, 0, "the fade callback waits");

	Game::elapsed = 0.25f;
	music.update();
	checkEq(fadeCalls, 1, "the fade callback fires at the end");
	checkNear(music.volumeWithFade(), 1.0f, "no fade is left after completion");

	music.onTrackCompleted();
	checkStr(music.currentTrack(), "music/b.ogg", "a completion advances the queue");
	checkEq(music.trackQueueSize(), 0, "the queue is drained");

	music.onTrackCompleted();
	checkStr(music.currentTrack(), "music/a.ogg",
	         "an empty queue refills from the list");
	checkEq(music.trackQueueSize(), 1, "the refill queues the other track");

	// Java considers a merely shifted list the same playlist (:100-124).
	const char* shifted[] = {"music/b.ogg", "music/a.ogg"};
	music.playTracks(shifted, all, 2, false);
	checkStr(music.currentTrack(), "music/a.ogg",
	         "a shifted list does not restart the track");

	// Different chances are a different playlist.
	const float certainFirst[] = {1.0f, 0.0f};
	music.playTracks(tracks, certainFirst, 2, false);
	checkStr(music.currentTrack(), "music/a.ogg",
	         "a chance change restarts the playlist");
	checkEq(music.trackQueueSize(), 0, "a zero chance never queues");

	// The completion probe is what update() polls (the HAL completion seam).
	music.playTracks(tracks, all, 2, false);
	Music::setCompletionProbe(&completionProbe);
	Game::elapsed = 0.0f;
	g_completionPending = true;
	music.update();
	checkStr(music.currentTrack(), "music/b.ogg",
	         "update() polls the completion probe");
	music.update();
	checkStr(music.currentTrack(), "music/b.ogg",
	         "an idle probe does not advance");
	Music::setCompletionProbe(nullptr);

	music.end();
	check(!music.hasTrackList(), "end() forgets the playlist");
	check(!music.isPlaying(), "end() stops the stream");
	checkStr(hal_stub_music_path(), "", "end() closes the HAL stream");

	// enable(true) replays the remembered playlist, like Java.
	music.playTracks(tracks, all, 2, false);
	music.enable(false);
	check(!music.isPlaying(), "enable(false) stops playlist music");
	music.enable(true);
	check(music.isPlaying(), "enable(true) replays the remembered playlist");
	checkStr(hal_stub_music_path(), "music/a.ogg", "the replay restarts the list");

	// An empty playlist is a stop.
	music.playTracks(nullptr, nullptr, 0, false);
	check(!music.isPlaying(), "an empty playlist stops the music");

	// Path-based replay: enable(true) -> play(lastPlayed), and play() calls
	// reset() first -- the remembered name must not alias path_'s buffer.
	music.reset();
	music.enable(true);
	music.play("music/single_a.ogg");
	music.enable(false);
	music.play("music/single_b.ogg");  // remembered while disabled
	music.enable(true);
	check(music.isPlaying(), "enable(true) replays a single remembered track");
	checkStr(music.currentTrack(), "music/single_b.ogg",
	         "the last requested path is remembered");
	checkStr(hal_stub_music_path(), "music/single_b.ogg",
	         "the HAL reopens the last path");

	// ---------------------------------------------------------------- 2
	FogOfWar fog(3, 3);
	check(fog.texture != nullptr, "FogOfWar builds a texture");
	check(fog.texture->filter() == Texture::Filter::LINEAR,
	      "FogOfWar filters LINEAR like TextureCache.create");
	const spd::Ref<Texture> solid = Texture::solid(0xFF00FF00u);
	check(solid->filter() == Texture::Filter::NEAREST,
	      "createSolid keeps the NEAREST default");

	// ---------------------------------------------------------------- 3
	checkEq(Cursor::cursorTextureSize(1), 2, "pow2: 1 -> 2");
	checkEq(Cursor::cursorTextureSize(2), 2, "pow2: 2 -> 2");
	checkEq(Cursor::cursorTextureSize(3), 4, "pow2: 3 -> 4");
	checkEq(Cursor::cursorTextureSize(5), 8, "pow2: 5 -> 8");
	checkEq(Cursor::cursorTextureSize(9), 16, "pow2: 9 -> 16");

	checkStr(Cursor::file(Cursor::Type::DEFAULT), "gdx/cursor_mouse.png",
	         "the default cursor asset name");
	checkStr(Cursor::file(Cursor::Type::CONTROLLER), "gdx/cursor_controller.png",
	         "the controller cursor asset name");

	check(!Cursor::hasLastCursor(), "no cursor is recorded yet");
	Cursor::setCustomCursor(Cursor::Type::CONTROLLER, 3);
	check(Cursor::hasLastCursor(), "setCustomCursor records the request");
	check(Cursor::lastType() == Cursor::Type::CONTROLLER,
	      "the cursor type is remembered");
	checkEq(Cursor::lastZoom(), 3, "the cursor zoom is remembered");
	Cursor::setCustomCursor(Cursor::Type::DEFAULT, 2);
	check(Cursor::lastType() == Cursor::Type::DEFAULT,
	      "a new type replaces the old one");
	checkEq(Cursor::lastZoom(), 2, "a new zoom replaces the old one");

	Cursor::captureCursor(true);
	check(Cursor::isCursorCaptured(), "captureCursor(true) captures");
	Cursor::captureCursor(false);
	check(!Cursor::isCursorCaptured(), "captureCursor(false) releases");

	PointerEvent::setHoverPos(PointF(10, 20));
	const PointF firstDelta = Cursor::getCursorDelta();
	checkNear(firstDelta.x, 0.0f, "the first delta primes the baseline (x)");
	checkNear(firstDelta.y, 0.0f, "the first delta primes the baseline (y)");
	PointerEvent::setHoverPos(PointF(14, 25));
	const PointF secondDelta = Cursor::getCursorDelta();
	checkNear(secondDelta.x, 4.0f, "the x delta is the hover movement");
	checkNear(secondDelta.y, 5.0f, "the y delta is the hover movement");

	music.reset();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave64 audio/cursor: all %d checks passed\n", g_checks);
	return 0;
}
