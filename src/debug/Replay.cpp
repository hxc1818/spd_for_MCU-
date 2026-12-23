// SPD-MCU -- scriptable replay driver. See Replay.h for the grammar.
#include "debug/Replay.h"

#include <cctype>
#include <cstdint>
#include <cstdio>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "hal/hal.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KindOfWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/watabou/input/KeyEvent.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Game.h"

// Cross-lane contract (Wave 78 lane A): src/compat/png_write.h declares this
// ARGB -> PNG encoder. That header is not in this worktree yet, so the exact
// contract signature is repeated here; the merged header declares the same
// function and the linker resolves it to png_write.cpp. Keep the two in sync.
namespace spd {
namespace compat {
bool writePng(const char* path, const std::uint32_t* argb, int width, int height);
}  // namespace compat
}  // namespace spd

namespace spd {
namespace debug {

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero::Hero;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::items::Item;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::items::KindOfWeapon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::items::armor::Armor;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Level;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::GameScene;
using spd::game::com::watabou::input::KeyEvent;
using spd::game::com::watabou::input::PointerEvent;
using spd::game::com::watabou::noosa::Game;

namespace {

using Command = Replay::Command;
using CommandKind = Replay::CommandKind;
using CaptureFn = Replay::CaptureFn;

struct State {
	bool loaded = false;
	std::string shotsDir;
	std::map<int, std::vector<Command>> byFrame;
	std::vector<Command> flat;  // file order, for the parser test seams
	int lastFrame = -1;
	int shotEvery = 0;
	bool godMode = false;
	int lastErrorLine = 0;
	CaptureFn capture = nullptr;
};

State& state() {
	static State s;
	return s;
}

// ---------------------------------------------------------------------------
// Parsing
// ---------------------------------------------------------------------------

std::string lower(const std::string& in) {
	std::string out = in;
	for (char& c : out) {
		c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	}
	return out;
}

std::string trim(const std::string& in) {
	size_t begin = 0;
	size_t end = in.size();
	while (begin < end && std::isspace(static_cast<unsigned char>(in[begin]))) {
		++begin;
	}
	while (end > begin &&
	       std::isspace(static_cast<unsigned char>(in[end - 1]))) {
		--end;
	}
	return in.substr(begin, end - begin);
}

std::vector<std::string> splitTokens(const std::string& line) {
	std::vector<std::string> out;
	size_t i = 0;
	while (i < line.size()) {
		while (i < line.size() &&
		       std::isspace(static_cast<unsigned char>(line[i]))) {
			++i;
		}
		const size_t start = i;
		while (i < line.size() &&
		       !std::isspace(static_cast<unsigned char>(line[i]))) {
			++i;
		}
		if (i > start) {
			out.push_back(line.substr(start, i - start));
		}
	}
	return out;
}

// Strict non-negative decimal int: no sign, no garbage, fits in int.
bool parseInt(const std::string& token, int& out) {
	if (token.empty()) {
		return false;
	}
	long long value = 0;
	for (const char c : token) {
		if (c < '0' || c > '9') {
			return false;
		}
		value = value * 10 + (c - '0');
		if (value > 0x7fffffffLL) {
			return false;
		}
	}
	out = static_cast<int>(value);
	return true;
}

// Key name -> HAL semantic action. Friendly aliases first (a replay author
// thinks in keys), then every canonical hal_action_name() case-insensitively
// (the HAL owns that table, so the names never drift from the game's logs).
bool actionForName(const std::string& raw, int& out) {
	const std::string name = lower(raw);

	struct Alias {
		const char* name;
		int action;
	};
	static const Alias kAliases[] = {
	    {"enter", HAL_ACT_CONFIRM}, {"return", HAL_ACT_CONFIRM},
	    {"esc", HAL_ACT_BACK},      {"escape", HAL_ACT_BACK},
	    {"tab", HAL_ACT_CYCLE},     {"space", HAL_ACT_WAIT_OR_PICKUP},
	    {"up", HAL_ACT_N},          {"down", HAL_ACT_S},
	    {"left", HAL_ACT_W},        {"right", HAL_ACT_E},
	    {"i", HAL_ACT_INVENTORY},   {"inv", HAL_ACT_INVENTORY},
	    {"r", HAL_ACT_REST},        {"j", HAL_ACT_JOURNAL},
	    {"h", HAL_ACT_HERO_INFO},   {"m", HAL_ACT_MENU},
	};
	for (const Alias& alias : kAliases) {
		if (name == alias.name) {
			out = alias.action;
			return true;
		}
	}

	for (int action = HAL_ACT_NONE + 1; action < HAL_ACT_COUNT; ++action) {
		if (name == lower(hal_action_name(action))) {
			out = action;
			return true;
		}
	}
	return false;
}

bool parseCommand(const std::vector<std::string>& tok, Command& cmd,
                  std::string& error) {
	if (tok.size() < 2) {
		error = "expected '<frame> <command> [args]'";
		return false;
	}
	if (!parseInt(tok[0], cmd.frame)) {
		error = "bad frame stamp '" + tok[0] + "'";
		return false;
	}
	const std::string& name = tok[1];

	if (name == "click") {
		if (tok.size() != 4 || !parseInt(tok[2], cmd.a) ||
		    !parseInt(tok[3], cmd.b)) {
			error = "click needs: click X Y";
			return false;
		}
		cmd.kind = CommandKind::Click;
	} else if (name == "key") {
		if (tok.size() != 4) {
			error = "key needs: key NAME down|up";
			return false;
		}
		if (!actionForName(tok[2], cmd.a)) {
			error = "unknown key '" + tok[2] + "'";
			return false;
		}
		if (tok[3] == "down") {
			cmd.pressed = true;
		} else if (tok[3] == "up") {
			cmd.pressed = false;
		} else {
			error = "key state must be 'down' or 'up'";
			return false;
		}
		cmd.kind = CommandKind::Key;
	} else if (name == "shot") {
		if (tok.size() != 3) {
			error = "shot needs: shot NAME";
			return false;
		}
		cmd.text = tok[2];
		cmd.kind = CommandKind::Shot;
	} else if (name == "give") {
		if (tok.size() != 3) {
			error = "give needs: give <dotted java class name>";
			return false;
		}
		cmd.text = tok[2];
		cmd.kind = CommandKind::Give;
	} else if (name == "upgrade") {
		if (tok.size() != 3 || !parseInt(tok[2], cmd.a)) {
			error = "upgrade needs: upgrade N";
			return false;
		}
		cmd.kind = CommandKind::Upgrade;
	} else if (name == "heal") {
		if (tok.size() != 2) {
			error = "heal takes no arguments";
			return false;
		}
		cmd.kind = CommandKind::Heal;
	} else if (name == "god") {
		if (tok.size() != 3 || (tok[2] != "on" && tok[2] != "off")) {
			error = "god needs: god on|off";
			return false;
		}
		cmd.on = tok[2] == "on";
		cmd.kind = CommandKind::God;
	} else if (name == "reveal") {
		if (tok.size() != 2) {
			error = "reveal takes no arguments";
			return false;
		}
		cmd.kind = CommandKind::Reveal;
	} else if (name == "teleport") {
		if (tok.size() != 4 || !parseInt(tok[2], cmd.a) ||
		    !parseInt(tok[3], cmd.b)) {
			error = "teleport needs: teleport X Y";
			return false;
		}
		cmd.kind = CommandKind::Teleport;
	} else if (name == "dump") {
		// The rest of the line, whitespace collapsed, is the marker text.
		for (size_t i = 2; i < tok.size(); ++i) {
			if (i > 2) {
				cmd.text += ' ';
			}
			cmd.text += tok[i];
		}
		cmd.kind = CommandKind::Dump;
	} else {
		error = "unknown command '" + name + "'";
		return false;
	}
	return true;
}

// ---------------------------------------------------------------------------
// Cheats and input injection
// ---------------------------------------------------------------------------

Hero* liveHero() {
	return Dungeon::hero.get();
}

void keepHeroAlive() {
	Hero* const hero = liveHero();
	if (hero == nullptr) {
		return;
	}
	hero->HP = hero->HT;
}

void injectClick(int x, int y) {
	// The same pair InputHandler::pollHal queues for a tap: DOWN, then UP.
	PointerEvent::addPointerEvent(spd::makeRef<PointerEvent>(
	    x, y, 0, PointerEvent::Type::DOWN, PointerEvent::LEFT));
	PointerEvent::addPointerEvent(spd::makeRef<PointerEvent>(
	    x, y, 0, PointerEvent::Type::UP, PointerEvent::LEFT));
}

void giveItem(const std::string& javaName) {
	// Registry factories return a raw Bundlable*; adopting it into a Ref is
	// the same pattern Item::split() uses.
	spd::Bundlable* const raw = spd::newInstance(javaName.c_str());
	if (raw == nullptr) {
		std::printf("[replay] give %s: class not registered\n", javaName.c_str());
		return;
	}
	const spd::Ref<Item> item(static_cast<Item*>(raw));
	Hero* const hero = liveHero();
	if (hero == nullptr) {
		std::printf("[replay] give %s: no hero\n", javaName.c_str());
		return;
	}
	if (!item->collect(&hero->belongings.backpack)) {
		std::printf("[replay] give %s: backpack refused it\n", javaName.c_str());
		return;
	}
	std::printf("[replay] give %s: collected (%s)\n", javaName.c_str(),
	            item->javaClassName());
}

void upgradeEquipped(int levels) {
	Hero* const hero = liveHero();
	if (hero == nullptr) {
		std::printf("[replay] upgrade %d: no hero\n", levels);
		return;
	}
	int upgraded = 0;
	if (const spd::Ref<KindOfWeapon> weapon = hero->belongings.weapon()) {
		static_cast<Item&>(*weapon).upgrade(levels);
		++upgraded;
	}
	if (const spd::Ref<Armor> armor = hero->belongings.armor()) {
		// Armor::upgrade(bool) hides Item::upgrade(int), so qualify the call.
		static_cast<Item&>(*armor).upgrade(levels);
		++upgraded;
	}
	std::printf("[replay] upgrade %d: %d equipped item(s)\n", levels, upgraded);
}

void healHero() {
	Hero* const hero = liveHero();
	if (hero == nullptr) {
		std::printf("[replay] heal: no hero\n");
		return;
	}
	hero->HP = hero->HT;
	std::printf("[replay] heal: hp %d/%d\n", static_cast<int>(hero->HP),
	            static_cast<int>(hero->HT));
}

void setGodMode(bool on) {
	state().godMode = on;
	if (on) {
		keepHeroAlive();
	}
	std::printf("[replay] god %s\n", on ? "on" : "off");
}

void revealLevel() {
	Level* const level = Dungeon::level.get();
	if (level == nullptr) {
		std::printf("[replay] reveal: no level\n");
		return;
	}
	for (size_t i = 0; i < level->mapped.size(); ++i) {
		level->mapped[i] = 1;
		if (i < level->visited.size()) {
			level->visited[i] = 1;
		}
	}
	// Remaps every terrain layer and refreshes the fog, like Java's
	// GameScene.updateMap().
	GameScene::updateMap();
	std::printf("[replay] reveal: mapped %d cell(s)\n",
	            static_cast<int>(level->mapped.size()));
}

void teleportHero(int x, int y) {
	Hero* const hero = liveHero();
	Level* const level = Dungeon::level.get();
	if (hero == nullptr || level == nullptr) {
		std::printf("[replay] teleport %d %d: no hero/level\n", x, y);
		return;
	}
	if (x < 0 || y < 0 || x >= level->width() || y >= level->height()) {
		std::printf("[replay] teleport %d %d: outside %dx%d\n", x, y,
		            level->width(), level->height());
		return;
	}
	const int cell = y * level->width() + x;
	hero->pos = cell;
	if (hero->sprite != nullptr) {
		hero->sprite->place(cell);
	}
	Dungeon::observe();
	std::printf("[replay] teleport: hero to cell %d (%d,%d)\n", cell, x, y);
}

void captureTo(const std::string& name) {
	State& s = state();
	if (s.capture == nullptr) {
		std::printf("[replay] shot %s: no capture function\n", name.c_str());
		return;
	}
	int width = Game::width;
	int height = Game::height;
	if (width <= 0) {
		width = HAL_DISPLAY_W;
	}
	if (height <= 0) {
		height = HAL_DISPLAY_H;
	}
	std::vector<std::uint32_t> pixels(static_cast<size_t>(width) *
	                                  static_cast<size_t>(height));
	const int rc = s.capture(pixels.data(), width, height);
	if (rc != HAL_OK) {
		std::printf("[replay] shot %s: capture failed (%d)\n", name.c_str(), rc);
		return;
	}
	std::string path = name;
	if (!s.shotsDir.empty()) {
		(void)hal_files_mkdirs(s.shotsDir.c_str());
		path = s.shotsDir + "/" + path;
	}
	path += ".png";
	const bool written =
	    spd::compat::writePng(path.c_str(), pixels.data(), width, height);
	std::printf("[replay] shot %s -> %s (%dx%d)%s\n", name.c_str(),
	            path.c_str(), width, height,
	            written ? "" : " [writePng failed]");
}

void runStartCommand(const Command& cmd) {
	switch (cmd.kind) {
	case CommandKind::Click:
		injectClick(cmd.a, cmd.b);
		break;
	case CommandKind::Key:
		KeyEvent::addKeyEvent(cmd.a, cmd.pressed);
		break;
	case CommandKind::Shot:
		break;  // end of frame
	case CommandKind::Give:
		giveItem(cmd.text);
		break;
	case CommandKind::Upgrade:
		upgradeEquipped(cmd.a);
		break;
	case CommandKind::Heal:
		healHero();
		break;
	case CommandKind::God:
		setGodMode(cmd.on);
		break;
	case CommandKind::Reveal:
		revealLevel();
		break;
	case CommandKind::Teleport:
		teleportHero(cmd.a, cmd.b);
		break;
	case CommandKind::Dump:
		std::printf("[replay] dump %s\n", cmd.text.c_str());
		break;
	}
}

}  // namespace

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------

void Replay::setCapture(CaptureFn fn) {
	state().capture = fn;
}

void Replay::setShotEvery(int frames) {
	state().shotEvery = frames > 0 ? frames : 0;
}

bool Replay::load(const char* scriptPath, const char* shotsDir) {
	State& s = state();

	// A load replaces the whole script timeline; the capture hook and
	// --shot-every stay (they are CLI/platform state, not script state).
	s.loaded = false;
	s.byFrame.clear();
	s.flat.clear();
	s.lastFrame = -1;
	s.godMode = false;
	s.lastErrorLine = 0;
	s.shotsDir = shotsDir != nullptr ? shotsDir : "";

	if (scriptPath == nullptr || scriptPath[0] == '\0') {
		std::printf("[replay] load: empty script path\n");
		return false;
	}

	const int32_t size = hal_files_size(scriptPath);
	if (size < 0) {
		std::printf("[replay] %s: cannot read the script\n", scriptPath);
		return false;
	}
	std::vector<char> bytes(static_cast<size_t>(size));
	if (size > 0 && hal_files_read(scriptPath, bytes.data(), size) != size) {
		std::printf("[replay] %s: short read\n", scriptPath);
		return false;
	}
	const std::string text(bytes.begin(), bytes.end());

	std::map<int, std::vector<Command>> byFrame;
	std::vector<Command> flat;
	int lastFrame = -1;

	int lineNo = 0;
	size_t start = 0;
	while (start < text.size()) {
		size_t end = text.find('\n', start);
		if (end == std::string::npos) {
			end = text.size();
		}
		std::string line = text.substr(start, end - start);
		start = end + 1;
		++lineNo;

		const size_t hash = line.find('#');
		if (hash != std::string::npos) {
			line.erase(hash);
		}
		line = trim(line);
		if (line.empty()) {
			continue;
		}

		Command cmd;
		std::string error;
		if (!parseCommand(splitTokens(line), cmd, error)) {
			std::printf("[replay] %s:%d: %s\n", scriptPath, lineNo,
			            error.c_str());
			s.lastErrorLine = lineNo;
			return false;
		}
		flat.push_back(cmd);
		byFrame[cmd.frame].push_back(cmd);
		if (cmd.frame > lastFrame) {
			lastFrame = cmd.frame;
		}
	}

	s.byFrame = std::move(byFrame);
	s.flat = std::move(flat);
	s.lastFrame = lastFrame;
	s.loaded = true;
	std::printf("[replay] %s: %d command(s), last frame %d, shots -> %s\n",
	            scriptPath, static_cast<int>(s.flat.size()), s.lastFrame,
	            s.shotsDir.empty() ? "." : s.shotsDir.c_str());
	return true;
}

bool Replay::active() {
	const State& s = state();
	return s.loaded && !s.flat.empty();
}

int Replay::lastFrame() {
	return state().lastFrame;
}

void Replay::onFrameStart(int frame) {
	State& s = state();
	if (!s.loaded) {
		return;
	}
	const auto it = s.byFrame.find(frame);
	if (it != s.byFrame.end()) {
		for (const Command& cmd : it->second) {
			runStartCommand(cmd);
		}
	}
	if (s.godMode) {
		keepHeroAlive();
	}
}

void Replay::onFrameEnd(int frame) {
	State& s = state();
	if (!s.loaded) {
		return;
	}
	const auto it = s.byFrame.find(frame);
	if (it != s.byFrame.end()) {
		for (const Command& cmd : it->second) {
			if (cmd.kind == CommandKind::Shot) {
				captureTo(cmd.text);
			}
		}
	}
	if (s.shotEvery > 0 && frame % s.shotEvery == 0) {
		captureTo("frame_" + std::to_string(frame));
	}
	if (s.godMode) {
		keepHeroAlive();
	}
}

void Replay::clear() {
	State& s = state();
	s.loaded = false;
	s.shotsDir.clear();
	s.byFrame.clear();
	s.flat.clear();
	s.lastFrame = -1;
	s.shotEvery = 0;
	s.godMode = false;
	s.lastErrorLine = 0;
	// capture stays installed: it is a platform hook, not script state.
}

int Replay::commandCount() {
	return static_cast<int>(state().flat.size());
}

const Replay::Command& Replay::commandAt(int index) {
	static const Command empty;
	const State& s = state();
	if (index < 0 || index >= static_cast<int>(s.flat.size())) {
		return empty;
	}
	return s.flat[static_cast<size_t>(index)];
}

int Replay::lastErrorLine() {
	return state().lastErrorLine;
}

}  // namespace debug
}  // namespace spd
