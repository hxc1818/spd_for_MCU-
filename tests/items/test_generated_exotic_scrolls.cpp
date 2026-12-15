// Test for the migrated exotic-scroll family
// (src/game/.../items/scrolls/exotic/generated_exotic_scrolls.generated.h).
//
// WHAT THIS PINS after Wave 30B:
//   * the umbrella header on disk is a `#pragma once` header that includes all
//     twelve hand-ported ScrollOf*.h and declares no classes of its own;
//   * the generated translation unit is empty: no generated stubs and no
//     SPD_REGISTER_CLASS (the twelve ports register themselves);
//   * for every one of the twelve scrolls: registry resolution by JVM BINARY
//     name, newInstance(), javaClassName(), the isExotic chain
//     ExoticScroll -> Scroll -> Item and the Messages chain up to
//     java.lang.Object;
//   * the inherited data: stackable, the READ action;
//   * a Bundle round trip on ScrollOfAntiMagic (the family adds no save keys).
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/Scroll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ExoticScroll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/generated_exotic_scrolls.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace exotic = spdn::items::scrolls::exotic;

const char* const kExoticScroll =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ExoticScroll";
const char* const kScroll =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll";
const char* const kItem =
	"com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kPrefix =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.";

// The twelve concrete exotic scrolls, Java declaration order is irrelevant
// here; the menu order of the property keys is not affected.
const char* const kExpected[] = {
	"ScrollOfAntiMagic",   "ScrollOfChallenge",    "ScrollOfDivination",
	"ScrollOfDread",       "ScrollOfEnchantment",  "ScrollOfForesight",
	"ScrollOfMetamorphosis", "ScrollOfMysticalEnergy", "ScrollOfPassage",
	"ScrollOfPrismaticImage", "ScrollOfPsionicBlast", "ScrollOfSirensSong",
};
const int kExpectedCount =
	static_cast<int>(sizeof(kExpected) / sizeof(kExpected[0]));

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const std::string& what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what.c_str());
		++g_failures;
	}
}

void checkEq(long long got, long long want, const std::string& what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what.c_str(),
		             got, want);
		++g_failures;
	}
}

std::string readFile(const std::string& path) {
	std::ifstream in(path.c_str(), std::ios::binary);
	std::ostringstream ss;
	ss << in.rdbuf();
	return ss.str();
}

std::string sourcePath(const char* relative) {
	return std::string(SPD_SOURCE_DIR) + "/" + relative;
}

// ---------------------------------------------------------------------------
// The umbrella header and the empty generated TU, read from disk.
// ---------------------------------------------------------------------------
void testUmbrellaHeader() {
	const std::string path = sourcePath(
		"src/game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/"
		"exotic/generated_exotic_scrolls.generated.h");
	const std::string text = readFile(path);
	check(!text.empty(), "umbrella header exists and is non-empty");
	check(text.find("#pragma once") != std::string::npos,
	      "umbrella header has #pragma once");

	for (const char* name : kExpected) {
		const std::string include =
			std::string("#include \"game/com/shatteredpixel/"
			            "shatteredpixeldungeon/items/scrolls/exotic/") +
			name + ".h\"";
		check(text.find(include) != std::string::npos,
		      std::string("umbrella includes ") + name + ".h");
	}

	// No class definitions: no line starts a class/struct declaration.
	std::istringstream in(text);
	std::string line;
	int classLines = 0;
	while (std::getline(in, line)) {
		std::size_t at = line.find_first_not_of(" \t");
		if (at == std::string::npos) continue;
		const std::string trimmed = line.substr(at);
		if (trimmed.rfind("class ", 0) == 0 ||
		    trimmed.rfind("struct ", 0) == 0) {
			++classLines;
		}
	}
	checkEq(classLines, 0, "umbrella defines no classes");

	// The migrated TU: no generated stubs, no duplicate registration.
	const std::string cppPath = sourcePath(
		"src/game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/"
		"exotic/generated_exotic_scrolls.generated.cpp");
	const std::string cpp = readFile(cppPath);
	check(!cpp.empty(), "generated TU exists and is non-empty");
	check(cpp.find("REGISTER") == std::string::npos,
	      "generated TU has no class registration");
	check(cpp.find("doRead") == std::string::npos,
	      "generated TU has no generated stub bodies");
}

// ---------------------------------------------------------------------------
// Every scroll: registry identity, isInstanceOf and Messages chains.
// ---------------------------------------------------------------------------
void testOne(const char* name) {
	const std::string binary = std::string(kPrefix) + name;
	const std::string ctx = binary;

	check(spd::findClass(binary.c_str()) != nullptr,
	      ctx + ": registry resolves the binary name");
	spd::Bundlable* const raw = spd::newInstance(binary.c_str());
	check(raw != nullptr, ctx + ": newInstance");
	if (raw == nullptr) return;
	const spd::Ref<exotic::ExoticScroll> scroll(
		static_cast<exotic::ExoticScroll*>(raw));

	check(std::string(scroll->javaClassName()) == binary,
	      ctx + ": javaClassName");
	check(scroll->isInstanceOf(binary.c_str()),
	      ctx + ": isInstanceOf itself");
	check(scroll->isInstanceOf(kExoticScroll),
	      ctx + ": isInstanceOf(ExoticScroll)");
	check(scroll->isInstanceOf(kScroll), ctx + ": isInstanceOf(Scroll)");
	check(scroll->isInstanceOf(kItem), ctx + ": isInstanceOf(Item)");

	const spdn::messages::MessageClass* c = scroll->messageClass();
	check(c != nullptr, ctx + ": messageClass non-null");
	if (c != nullptr) {
		check(std::string(c->name) == binary, ctx + ": chain starts here");
		c = c->superclass;
	}
	if (c != nullptr) {
		check(std::string(c->name) == kExoticScroll,
		      ctx + ": chain reaches ExoticScroll");
		c = c->superclass;
	}
	if (c != nullptr) {
		check(std::string(c->name) == kScroll,
		      ctx + ": chain reaches Scroll");
		c = c->superclass;
	}
	if (c != nullptr) {
		check(std::string(c->name) == kItem, ctx + ": chain reaches Item");
		c = c->superclass;
	}
	if (c != nullptr) {
		check(std::string(c->name) == "java.lang.Object",
		      ctx + ": chain reaches Object");
		check(c->superclass == nullptr,
		      ctx + ": Object has no superclass");
	}

	check(scroll->stackable, ctx + ": stackable");
	const spd::ArrayList<spd::String> actions = scroll->actions(nullptr);
	checkEq(actions.size(), 3, ctx + ": actions() has 3 entries");
	if (actions.size() == 3) {
		check(actions.get(2).equals("READ"), ctx + ": actions() adds READ");
	}
	check(scroll->defaultAction().equals("READ"), ctx + ": default action");
}

// ---------------------------------------------------------------------------
// Save format: Item's keys only, registry restore.
// ---------------------------------------------------------------------------
void testBundleRoundTrip() {
	const std::string binary = kPrefix + std::string("ScrollOfAntiMagic");
	spd::Bundle saved;
	exotic::ScrollOfAntiMagic scroll;
	scroll.storeInBundle(saved);
	const std::vector<std::string> wantKeys = {
		"quantity", "level", "levelKnown", "cursed", "cursedKnown",
		"kept_lost"};
	check(saved.getKeys() == wantKeys,
	      "ScrollOfAntiMagic: save key order is Item's (family adds none)");

	saved.putString("__className", binary.c_str());
	spd::Bundle parent;
	parent.putBundle("it", saved);
	spd::Bundlable* const raw = parent.get("it");
	check(raw != nullptr,
	      "ScrollOfAntiMagic: Bundle.get restores through the registry");
	if (raw == nullptr) return;
	const spd::Ref<exotic::ExoticScroll> restored(
		static_cast<exotic::ExoticScroll*>(raw));
	check(std::string(restored->javaClassName()) == binary,
	      "ScrollOfAntiMagic: restored class");
	check(restored->stackable, "ScrollOfAntiMagic: restored stackable");
}

}  // namespace

int main() {
	// spd_core is a STATIC library: a TU whose only symbols are static
	// registration objects is dropped unless something references it.
	// Constructing one object of each of the twelve ports pulls every TU (and
	// every SPD_REGISTER_CLASS) into the link.
	{
		exotic::ScrollOfAntiMagic antiMagic;
		exotic::ScrollOfChallenge challenge;
		exotic::ScrollOfDivination divination;
		exotic::ScrollOfDread dread;
		exotic::ScrollOfEnchantment enchantment;
		exotic::ScrollOfForesight foresight;
		exotic::ScrollOfMetamorphosis metamorphosis;
		exotic::ScrollOfMysticalEnergy mysticalEnergy;
		exotic::ScrollOfPassage passage;
		exotic::ScrollOfPrismaticImage prismaticImage;
		exotic::ScrollOfPsionicBlast psionicBlast;
		exotic::ScrollOfSirensSong sirensSong;
		(void)antiMagic;
		(void)challenge;
		(void)divination;
		(void)dread;
		(void)enchantment;
		(void)foresight;
		(void)metamorphosis;
		(void)mysticalEnergy;
		(void)passage;
		(void)prismaticImage;
		(void)psionicBlast;
		(void)sirensSong;
	}

	checkEq(kExpectedCount, 12, "the family has twelve scrolls");
	testUmbrellaHeader();
	for (const char* name : kExpected) testOne(name);
	testBundleRoundTrip();

	if (g_failures == 0) {
		std::printf("test_generated_exotic_scrolls: all %d checks passed\n",
		            g_checks);
		return 0;
	}
	std::fprintf(stderr,
	             "test_generated_exotic_scrolls: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
