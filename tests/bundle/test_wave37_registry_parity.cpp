// SPD-MCU -- Wave 37 registry parity test.
//
// WHAT THIS PINS, and why each section would fail if the port drifted:
//
//  1. The generated save registry (src/compat/bundle_class_registry.generated.cpp)
//     emits an aborting unportedClass() stub for every restorable Java class
//     that no C++ TU has registered by hand. A stub is a real porting gap: a
//     save referencing that class cannot load. This test collects every stub
//     name from the generated file and requires each one to be listed in
//     kExclusions below with a category and a written justification. A NEW
//     stub that nobody documented fails the test, which is the point: the
//     registry cannot quietly grow gaps.
//
//  2. The exclusion table itself must stay honest bookkeeping: unique names,
//     fully-qualified 'com.*' names, no whitespace, and a non-empty reason for
//     every entry. A copy-pasted entry with an empty justification fails.
//
//  3. Documented relocations. The Java tree has framework classes whose C++
//     port lives somewhere else (the GL layer was replaced by the software
//     renderer, Bundle/Reflection live in src/compat, glwrap.Texture moved to
//     noosa). kRelocations records each of them with the C++ home, and the
//     test verifies that home actually exists in the source tree -- so the
//     documentation cannot rot silently when a file is renamed.
//     Entries with a null home are genuinely unported (the rendering-only
//     tilemaps) and their note says so instead of pretending.
//
//  4. The registry is actually linked into this binary (registeredClassCount),
//     the precondition for every check above being meaningful.
//
// The test reads the generated file and the relocated homes from
// SPD_SOURCE_DIR, which cmake/spd_tests.cmake defines for every test target
// (the golden-file convention). It is deterministic, headless and
// self-contained: no network, no game state, no RNG.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdio>
#include <cstring>
#include <fstream>
#include <set>
#include <string>
#include <vector>

#include "compat/Bundle.h"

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

// check() with the offending name appended, for the per-stub loop.
void checkNamed(bool ok, const char* what, const std::string& name) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s: %s\n", what, name.c_str());
		++g_failures;
	}
}

// ---------------------------------------------------------------------------
// 1. Registry stub exclusions
// ---------------------------------------------------------------------------
//
// Categories, so the reader can tell a permanent language/design exclusion
// from a backlog item:
//
//   "abstract-in-java"  Java's own `newInstance()` cannot construct it: the
//                       class is abstract. It appears in the registry only
//                       because tools/gen_class_registry.py decides
//                       abstractness from the identifier run directly before
//                       `class`, which misses `abstract public class X`
//                       (modifier order). Nothing to port.
//   "no-no-arg-ctor"    Concrete in Java, but no no-arg constructor exists,
//                       so Bundle.newInstance() cannot restore it either.
//                       The C++ header documents the same exclusion.
//   "other-worker-lane" Owned by another Wave 37 worker, not this one.
//   "regen-pending"     Ported and registered by hand in C++; the generated
//                       file still lists the stub until the coordinator runs
//                       `python tools/gen_class_registry.py`.
//   "rendering-seam"    Rendering-only helper whose assets/GL layer is not
//                       ported; tracked with the rendering work, not the
//                       gameplay core.
//   "port-backlog"      Genuinely unported at the end of Wave 37. Kept
//                       explicit and counted rather than hidden.
struct Exclusion {
	const char* name;
	const char* category;
	const char* reason;
};

const Exclusion kExclusions[] = {
	// -- abstract in Java (registry generator modifier-order limitation) ----
	{"com.shatteredpixel.shatteredpixeldungeon.items.KindOfWeapon",
	 "abstract-in-java",
	 "Java: abstract public class KindOfWeapon (min/max are abstract)."},
	{"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon",
	 "abstract-in-java",
	 "Java: abstract public class Weapon (STRReq is abstract)."},
	{"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.MissileWeapon",
	 "abstract-in-java",
	 "Java: abstract public class MissileWeapon. Subclasses register."},
	{"com.shatteredpixel.shatteredpixeldungeon.items.armor.ClassArmor",
	 "abstract-in-java",
	 "Java: abstract public class ClassArmor. ClassArmor$Charger is "
	 "registered separately."},

	// -- no no-arg constructor: unrestorable by Java's own Bundle.newInstance
	{"com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor",
	 "no-no-arg-ctor",
	 "Only Armor(int tier) exists; a save holds concrete subclasses. "
	 "Documented in Armor.cpp."},
	{"com.shatteredpixel.shatteredpixeldungeon.effects.Pushing",
	 "no-no-arg-ctor",
	 "Transient visual actor; ctors take Char/from/to/callback. "
	 "Documented in Pushing.h."},
	{"com.shatteredpixel.shatteredpixeldungeon.effects.Swap",
	 "no-no-arg-ctor",
	 "Transient visual actor; ctor takes two Chars. Documented in Swap.h."},

	// -- another Wave 37 worker's lane --------------------------------------
	{"com.shatteredpixel.shatteredpixeldungeon.windows.WndBag$Placeholder",
	 "other-worker-lane",
	 "UI class owned by the ui-unify worker (WndBag is in windows/)."},

	// -- ported by hand, generated file awaiting regeneration ---------------
	{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	 "WeakFloorRoom$HiddenWell",
	 "regen-pending",
	 "Registered in WeakFloorRoom.cpp; CustomTilemap implements Bundlable."},

	// -- Wave 37 nested level visuals (registered in their owner .cpp) ------
	// Every one is a concrete static CustomTilemap subclass, hence Bundlable
	// and restorable. They are registered by hand in the owning .cpp, so
	// regeneration drops the stub.
	{"com.shatteredpixel.shatteredpixeldungeon.levels.CavesBossLevel$ArenaVisuals",
	 "regen-pending", "Registered in CavesBossLevel.cpp."},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.CavesBossLevel$CityEntrance",
	 "regen-pending", "Registered in CavesBossLevel.cpp."},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.CavesBossLevel$EntranceOverhang",
	 "regen-pending", "Registered in CavesBossLevel.cpp."},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.CavesBossLevel$EntranceTerrain",
	 "regen-pending", "Registered in CavesBossLevel.cpp."},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.CityBossLevel$CustomGroundVisuals",
	 "regen-pending", "Registered in CityBossLevel.cpp."},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.CityBossLevel$CustomTerrainVisuals",
	 "regen-pending", "Registered in CityBossLevel.cpp."},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.CityBossLevel$CustomWallVisuals",
	 "regen-pending", "Registered in CityBossLevel.cpp."},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.HallsBossLevel$CenterPieceVisuals",
	 "regen-pending", "Registered in HallsBossLevel.cpp."},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.HallsBossLevel$CenterPieceWalls",
	 "regen-pending", "Registered in HallsBossLevel.cpp."},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.LastLevel$CenterPieceVisuals",
	 "regen-pending", "Registered in LastLevel.cpp."},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.LastLevel$CenterPieceWalls",
	 "regen-pending", "Registered in LastLevel.cpp."},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.LastLevel$CustomFloor",
	 "regen-pending", "Registered in LastLevel.cpp."},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.MiningLevel$BorderTopDarken",
	 "regen-pending", "Registered in MiningLevel.cpp."},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.MiningLevel$BorderWallsDarken",
	 "regen-pending", "Registered in MiningLevel.cpp."},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.PrisonBossLevel$ExitVisual",
	 "regen-pending", "Registered in PrisonBossLevel.cpp."},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.PrisonBossLevel$ExitVisualWalls",
	 "regen-pending", "Registered in PrisonBossLevel.cpp."},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.PrisonBossLevel$FadingTraps",
	 "regen-pending", "Registered in PrisonBossLevel.cpp."},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	 "VaultEntranceRoom$QuestEntranceInternal",
	 "regen-pending", "Registered in VaultEntranceRoom.cpp."},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	 "VaultFinalRoom$FinalRoomDoor",
	 "regen-pending", "Registered in VaultFinalRoom.cpp."},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	 "VaultFinalRoom$FinalRoomDoorOverhang",
	 "regen-pending", "Registered in VaultFinalRoom.cpp."},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	 "VaultFinalRoom$MarkerTiles",
	 "regen-pending", "Registered in VaultFinalRoom.cpp."},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	 "VaultFinalRoom$VaultTreasure",
	 "regen-pending", "Registered in VaultFinalRoom.cpp."},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	 "VaultTokensRoom$TokenDoorFloor",
	 "regen-pending", "Registered in VaultTokensRoom.cpp."},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss."
	 "GooBossRoom$GooNest",
	 "regen-pending", "Registered in GooBossRoom.cpp."},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss."
	 "SewerBossExitRoom$SewerExit",
	 "regen-pending", "Registered in SewerBossExitRoom.cpp."},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss."
	 "SewerBossExitRoom$SewerExitOverhang",
	 "regen-pending", "Registered in SewerBossExitRoom.cpp."},

	// -- remaining Buff trackers -------------------------------------------
	{"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	 "MeleeWeapon$Charger",
	 "port-backlog",
	 "Buff needs ActionIndicator, Talent, RingOfForce and Hero sub-class "
	 "wiring; not ported in Wave 37."},
	{"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	 "Sai$ComboStrikeTracker",
	 "port-backlog",
	 "Buff needs the duelist combo pipeline (Gloves/Gauntlet, BuffIndicator, "
	 "GLog); not ported in Wave 37."},
	{"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	 "MissileWeapon$UpgradedSetTracker",
	 "port-backlog",
	 "Buff needs enchantment class identity and the missile-set pipeline; "
	 "not ported in Wave 37."},
};

// ---------------------------------------------------------------------------
// 2. Documented relocations for Java framework classes
// ---------------------------------------------------------------------------
//
// The Wave 37 audit lists Java classes with no exact same-path C++ header.
// Each is either relocated (cxxHome names the file that carries it) or
// genuinely unported (cxxHome == nullptr, and the note says why).
struct Relocation {
	const char* javaClass;
	const char* cxxHome;  // relative to SPD_SOURCE_DIR, or nullptr
	const char* note;
};

const Relocation kRelocations[] = {
	// -- relocated / absorbed by the C++ layer -----------------------------
	{"com.watabou.utils.Bundlable", "src/compat/Bundle.h",
	 "Bundlable interface lives in the save layer."},
	{"com.watabou.utils.Bundle", "src/compat/Bundle.h",
	 "Bundle class lives in the save layer (Bundle.cpp)."},
	{"com.watabou.utils.Reflection", "src/compat/Bundle.h",
	 "Replaced by the generated class registry (findClass)."},
	{"com.watabou.glwrap.Texture", "src/game/com/watabou/noosa/Texture.h",
	 "Moved from glwrap to noosa."},
	{"com.watabou.glwrap.Matrix", "src/game/com/watabou/noosa/Transform2D.h",
	 "16-float GL matrix replaced by the 2D affine Transform2D."},
	{"com.watabou.glscripts.Script", "src/game/com/watabou/noosa/NoosaScript.h",
	 "GL shader scripts replaced by NoosaScript + the software Renderer."},
	{"com.watabou.gltextures.Atlas", "src/game/com/watabou/noosa/Texture.h",
	 "Atlas/UV bookkeeping absorbed into Texture."},
	{"com.watabou.gltextures.SmartTexture", "src/game/com/watabou/noosa/Texture.h",
	 "SmartTexture absorbed into Texture."},
	{"com.watabou.gltextures.TextureCache", "src/compat/asset_manifest.h",
	 "Texture cache replaced by the asset manifest."},
	{"com.watabou.glwrap.Attribute", "src/game/com/watabou/noosa/Renderer.h",
	 "GL vertex attributes absorbed by the software Renderer."},
	{"com.watabou.glwrap.Blending", "src/game/com/watabou/noosa/Renderer.h",
	 "Only fixed source-over blending is implemented."},
	{"com.watabou.glwrap.Framebuffer", "src/hal/hal.h",
	 "No GL framebuffer: the HAL owns the display surface."},
	{"com.watabou.glwrap.Program", "src/game/com/watabou/noosa/NoosaScript.h",
	 "GL programs replaced by NoosaScript."},
	{"com.watabou.glwrap.Quad", "src/game/com/watabou/noosa/Renderer.h",
	 "Quad indices absorbed by Renderer::drawQuad."},
	{"com.watabou.glwrap.Renderbuffer", "src/hal/hal.h",
	 "No GL renderbuffers: the HAL owns the display surface."},
	{"com.watabou.glwrap.Shader", "src/game/com/watabou/noosa/NoosaScript.h",
	 "GL shaders replaced by NoosaScript + the software Renderer."},
	{"com.watabou.glwrap.Uniform", "src/game/com/watabou/noosa/Visual.h",
	 "The eight lighting uniforms are Visual's lighting floats."},
	{"com.watabou.glwrap.Vertexbuffer", "src/game/com/watabou/noosa/Renderer.h",
	 "Vertex buffers absorbed by the software Renderer."},

	// -- genuinely unported (rendering-only tilemaps) ----------------------
	{"com.shatteredpixel.shatteredpixeldungeon.tiles.GridTileMap", nullptr,
	 "Rendering-only DungeonTilemap subclass (visual grid); needs Assets and "
	 "the live render loop. Seam noted by WndSettings."},
	{"com.shatteredpixel.shatteredpixeldungeon.tiles.TerrainFeaturesTilemap",
	 nullptr,
	 "Rendering-only DungeonTilemap subclass (plants/traps); referenced as a "
	 "seam by WndInfoTrap/WndInfoPlant/JournalScene."},
	{"com.shatteredpixel.shatteredpixeldungeon.tiles.WallBlockingTilemap", nullptr,
	 "Rendering-only wall-blocking overlay; needs Assets and the live render "
	 "loop."},
};

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

std::string readFile(const std::string& path) {
	std::ifstream in(path, std::ios::binary);
	if (!in) return {};
	std::string text((std::istreambuf_iterator<char>(in)),
	                 std::istreambuf_iterator<char>());
	return text;
}

// Every `unportedClass("name")` occurrence in the generated registry text.
// The name also appears as registerClassWithFactory's first argument, so the
// helper-function spelling is the unambiguous one to key on.
std::vector<std::string> parseStubNames(const std::string& text) {
	static const char* const kNeedle = "unportedClass(\"";
	const size_t needleLen = std::strlen(kNeedle);
	std::vector<std::string> out;
	size_t pos = 0;
	while ((pos = text.find(kNeedle, pos)) != std::string::npos) {
		const size_t start = pos + needleLen;
		const size_t end = text.find('"', start);
		if (end == std::string::npos) break;
		out.push_back(text.substr(start, end - start));
		pos = end + 1;
	}
	return out;
}

const Exclusion* findExclusion(const std::string& name) {
	for (const Exclusion& e : kExclusions) {
		if (name == e.name) return &e;
	}
	return nullptr;
}

bool fileExists(const std::string& path) {
	std::ifstream in(path, std::ios::binary);
	return static_cast<bool>(in);
}

// A registry name is a JVM binary name: dotted package, '$' for nesting,
// no whitespace.
bool isPlausibleRegistryName(const std::string& name) {
	if (name.rfind("com.", 0) != 0) return false;
	if (name.find_first_of(" \t\r\n") != std::string::npos) return false;
	if (name.find('$') == 0 || name.back() == '$') return false;
	return true;
}

}  // namespace

int main() {
	// 0. Precondition: the generated registry is linked into this binary.
	check(spd::registeredClassCount() > 0,
	      "the generated class registry is linked (registeredClassCount)");

	// 1. Read the generated registry and collect the stubs.
	const std::string srcDir = SPD_SOURCE_DIR;
	const std::string registryPath =
		srcDir + "/src/compat/bundle_class_registry.generated.cpp";
	const std::string registryText = readFile(registryPath);
	check(!registryText.empty(),
	      "read src/compat/bundle_class_registry.generated.cpp");
	if (registryText.empty()) {
		std::fprintf(stderr, "%d checks, %d failures\n", g_checks, g_failures);
		return 1;
	}

	const std::vector<std::string> stubs = parseStubNames(registryText);
	check(!stubs.empty(), "the generated registry still has stub factories");

	// 2. Every stub must be a documented exclusion.
	for (const std::string& name : stubs) {
		const Exclusion* e = findExclusion(name);
		checkNamed(e != nullptr,
		           "registry stub is documented in kExclusions", name);
		if (e != nullptr) {
			checkNamed(e->category != nullptr && e->category[0] != '\0',
			           "exclusion has a category", name);
			checkNamed(e->reason != nullptr && e->reason[0] != '\0',
			           "exclusion has a justification", name);
		}
	}

	// 3. The exclusion table is well-formed bookkeeping.
	std::set<std::string> seen;
	for (const Exclusion& e : kExclusions) {
		const std::string name = e.name;
		checkNamed(isPlausibleRegistryName(name),
		           "exclusion name is a JVM binary name", name);
		checkNamed(seen.insert(name).second,
		           "exclusion names are unique", name);
		checkNamed(e.category != nullptr && e.category[0] != '\0',
		           "exclusion has a category", name);
		checkNamed(e.reason != nullptr && e.reason[0] != '\0',
		           "exclusion has a justification", name);
	}

	// 4. Documented relocations: each C++ home must still exist.
	for (const Relocation& r : kRelocations) {
		const std::string javaClass = r.javaClass;
		checkNamed(javaClass.rfind("com.", 0) == 0,
		           "relocation names a Java class", javaClass);
		checkNamed(r.note != nullptr && r.note[0] != '\0',
		           "relocation has a note", javaClass);
		if (r.cxxHome != nullptr) {
			const std::string home = srcDir + "/" + r.cxxHome;
			checkNamed(fileExists(home),
			           "relocation C++ home exists", javaClass + " -> " + home);
		}
	}

	std::printf("registry parity: %d stubs checked, %zu exclusions documented, "
	            "%zu relocations documented\n",
	            static_cast<int>(stubs.size()),
	            sizeof(kExclusions) / sizeof(kExclusions[0]),
	            sizeof(kRelocations) / sizeof(kRelocations[0]));
	std::printf("%d checks, %d failures\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
