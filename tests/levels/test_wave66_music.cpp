// Tests for Wave 66 lane A: level music wiring.
//
// WHAT THIS PINS
//  1. Entering each region level (Sewer/Prison/Caves/City/Halls) requests its
//     playlist: Music::playTracks is reached with Java's six-track table, the
//     first track (chance 1) starts, and the HAL stream is opened for it.
//  2. The tense overrides: sewers keeps THEME_FINALE at depth 1 once the amulet
//     is obtained (SEWERS_TENSE otherwise), and caves/city/halls switch to
//     their tense track.
//  3. A boss level requests its own track: SewerBossLevel while locked plays
//     SEWERS_BOSS, and unsealed with no Goo it falls back to the sewers
//     playlist. PrisonBossLevel in START ends the music.
//  4. LastLevel plays THEME_FINALE, or ends the music once the amulet is
//     obtained.
//  5. MiningLevel and VaultLevel play their fixed tense tracks.
//
// The headless HAL stub records the open music stream; there is no audio
// device anywhere in this test.

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/CavesLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/CityLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/HallsLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/LastLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/MiningLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/PrisonBossLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/PrisonLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/SewerBossLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/SewerLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/VaultLevel.h"
#include "game/com/watabou/noosa/audio/Music.h"

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;

using spd::game::com::watabou::noosa::Music;
using spdn::Assets;
using spdn::Dungeon;
using spdn::Statistics;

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

void checkStr(const char* got, const char* want, const char* what) {
	++g_checks;
	if (std::strcmp(got, want) != 0) {
		std::fprintf(stderr, "FAIL: %s (got '%s', want '%s')\n",
		             what, got, want);
		++g_failures;
	}
}

// Each "level entry" starts from a clean facade, like a fresh GameScene.
void freshMusic() {
	Music& music = Music::instance();
	music.reset();
	music.enable(true);
	music.volume(1.0f);
}

// A playlist entry: six Java tracks requested, the first one (chance 1) is
// the current track and the HAL opened its stream.
void checkPlaylist(const char* firstTrack, const char* what) {
	Music& music = Music::instance();
	check(music.hasTrackList(), what);
	checkEq(music.trackCount(), 6, "the playlist has Java's six tracks");
	checkStr(music.currentTrack().c_str(), firstTrack,
	         "the first track (chance 1) starts");
	checkStr(hal_stub_music_path(), firstTrack,
	         "the HAL opens the first track's stream");
}

}  // namespace

int main() {
	const bool savedAmulet = Statistics::amuletObtained;
	const int32_t savedDepth = Dungeon::depth;

	freshMusic();
	Statistics::amuletObtained = false;
	Dungeon::depth = 2;

	// ------------------------------------------------- 1. region playlists
	{
		levels::SewerLevel level;
		freshMusic();
		level.playLevelMusic();
		checkPlaylist(Assets::Music::SEWERS_1, "SewerLevel enters its playlist");
	}
	{
		levels::PrisonLevel level;
		freshMusic();
		level.playLevelMusic();
		checkPlaylist(Assets::Music::PRISON_1, "PrisonLevel enters its playlist");
	}
	{
		levels::CavesLevel level;
		freshMusic();
		level.playLevelMusic();
		checkPlaylist(Assets::Music::CAVES_1, "CavesLevel enters its playlist");
	}
	{
		levels::CityLevel level;
		freshMusic();
		level.playLevelMusic();
		checkPlaylist(Assets::Music::CITY_1, "CityLevel enters its playlist");
	}
	{
		Dungeon::depth = 22;
		levels::HallsLevel level;
		freshMusic();
		level.playLevelMusic();
		checkPlaylist(Assets::Music::HALLS_1, "HallsLevel enters its playlist");
		Dungeon::depth = 2;
	}

	// ------------------------------------------------- 2. tense overrides
	{
		levels::SewerLevel level;
		Statistics::amuletObtained = true;
		Dungeon::depth = 1;
		freshMusic();
		level.playLevelMusic();
		checkStr(Music::instance().currentTrack().c_str(),
		         Assets::Music::THEME_FINALE,
		         "depth-1 sewers with the amulet plays the finale");

		Dungeon::depth = 4;
		freshMusic();
		level.playLevelMusic();
		checkStr(Music::instance().currentTrack().c_str(),
		         Assets::Music::SEWERS_TENSE,
		         "deeper sewers with the amulet play the tense track");
	}
	{
		levels::CavesLevel level;
		Statistics::amuletObtained = true;
		freshMusic();
		level.playLevelMusic();
		checkStr(Music::instance().currentTrack().c_str(),
		         Assets::Music::CAVES_TENSE,
		         "caves with the amulet play the tense track");
	}
	{
		levels::CityLevel level;
		Statistics::amuletObtained = true;
		freshMusic();
		level.playLevelMusic();
		checkStr(Music::instance().currentTrack().c_str(),
		         Assets::Music::CITY_TENSE,
		         "city with the amulet plays the tense track");
	}
	{
		levels::HallsLevel level;
		Statistics::amuletObtained = true;
		freshMusic();
		level.playLevelMusic();
		checkStr(Music::instance().currentTrack().c_str(),
		         Assets::Music::HALLS_TENSE,
		         "halls with the amulet play the tense track");
	}
	Statistics::amuletObtained = false;

	// ------------------------------------------------- 3. boss levels
	{
		levels::SewerBossLevel boss;
		boss.locked = true;
		freshMusic();
		boss.playLevelMusic();
		checkStr(Music::instance().currentTrack().c_str(),
		         Assets::Music::SEWERS_BOSS,
		         "a locked SewerBossLevel plays its boss track");

		boss.locked = false;
		freshMusic();
		boss.playLevelMusic();
		checkPlaylist(Assets::Music::SEWERS_1,
		              "an unsealed SewerBossLevel falls back to the sewers");
	}
	{
		levels::PrisonBossLevel boss;
		freshMusic();
		Music::instance().play(Assets::Music::PRISON_BOSS, true);
		boss.playLevelMusic();  // state START
		checkStr(Music::instance().currentTrack().c_str(), "",
		         "PrisonBossLevel in START ends the music");
	}

	// ------------------------------------------------- 4. LastLevel
	{
		levels::LastLevel level;
		Statistics::amuletObtained = false;
		freshMusic();
		level.playLevelMusic();
		checkStr(Music::instance().currentTrack().c_str(),
		         Assets::Music::THEME_FINALE,
		         "LastLevel plays the finale theme");

		Statistics::amuletObtained = true;
		freshMusic();
		level.playLevelMusic();
		checkStr(Music::instance().currentTrack().c_str(), "",
		         "LastLevel ends the music once the amulet is obtained");
		Statistics::amuletObtained = false;
	}

	// ------------------------------------------------- 5. fixed tracks
	{
		levels::MiningLevel level;
		freshMusic();
		level.playLevelMusic();
		checkStr(Music::instance().currentTrack().c_str(),
		         Assets::Music::CAVES_TENSE,
		         "MiningLevel plays the caves tense track");
	}
	{
		levels::VaultLevel level;
		freshMusic();
		level.playLevelMusic();
		checkStr(Music::instance().currentTrack().c_str(),
		         Assets::Music::CITY_TENSE,
		         "VaultLevel plays the city tense track");
	}

	Statistics::amuletObtained = savedAmulet;
	Dungeon::depth = savedDepth;
	Music::instance().reset();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave66 music: all %d checks passed\n", g_checks);
	return 0;
}
