// Test for the generated exotic scrolls
// (src/game/.../items/scrolls/exotic/generated_exotic_scrolls.generated.h).
//
// WHAT THIS PINS, for every generated exotic scroll:
//   * registry resolution by JVM BINARY name -- the exact string a save file
//     stores -- plus newInstance(), javaClassName(), the isInstanceOf chain
//     ExoticScroll -> Scroll -> Item and the Messages chain name.
//   * the inherited data: stackable/bones from Scroll, not unique, the default
//     talent factors, and the READ action (Item's DROP/THROW plus Scroll's).
//   * a Bundle round trip on ScrollOfAntiMagic: the generated class adds no
//     save keys and the registry restores it.
//   * the generated header's class list equals the expected set.
//
// isKnown()/value()/energyVal() are deliberately NOT called: ExoticScroll
// resolves them through the regular counterpart, and some regular scrolls
// (ScrollOfRecharging, ScrollOfTeleportation, ...) are still unported, which is
// a loud abort by design. tests/items/test_exotic_scroll.cpp covers that seam.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <set>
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

std::vector<std::string> generatedClassNames() {
    const std::string path = std::string(SPD_SOURCE_DIR) +
        "/src/game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/"
        "exotic/generated_exotic_scrolls.generated.h";
    std::istringstream in(readFile(path));
    std::vector<std::string> out;
    std::string line;
    const std::string prefix = "class ";
    const std::string marker = " : public ExoticScroll {";
    while (std::getline(in, line)) {
        if (line.rfind(prefix, 0) != 0) continue;
        const std::size_t pos = line.find(marker);
        if (pos == std::string::npos) continue;
        out.push_back(line.substr(prefix.size(), pos - prefix.size()));
    }
    return out;
}

// The mechanical subclasses: their Java bodies only override doRead(), which
// ExoticScroll inherits from Scroll's loud stub.
const char* const kExpected[] = {
    "ScrollOfAntiMagic", "ScrollOfDread",         "ScrollOfForesight",
    "ScrollOfMysticalEnergy", "ScrollOfPassage",   "ScrollOfPrismaticImage",
    "ScrollOfPsionicBlast",
};

void testHeaderSet() {
    const std::vector<std::string> fromHeader = generatedClassNames();
    std::set<std::string> header(fromHeader.begin(), fromHeader.end());
    std::set<std::string> expected;
    for (const char* name : kExpected) expected.insert(name);
    checkEq(static_cast<long long>(header.size()), 7,
            "generated header declares 7 exotic scrolls");
    check(header == expected,
          "generated header's class set equals the expected set");
}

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

    check(std::string(scroll->javaClassName()) == binary, ctx + ": javaClassName");
    check(scroll->isInstanceOf(kExoticScroll),
          ctx + ": isInstanceOf(ExoticScroll)");
    check(scroll->isInstanceOf(kScroll), ctx + ": isInstanceOf(Scroll)");
    check(scroll->isInstanceOf(kItem), ctx + ": isInstanceOf(Item)");
    check(scroll->messageClass() != nullptr &&
              std::string(scroll->messageClass()->name) == binary,
          ctx + ": messageClass name");

    check(scroll->stackable, ctx + ": stackable");
    // The exotic scrolls do not set bones, so the Item default stays.
    check(!scroll->bones, ctx + ": bones keeps Item's default");
    check(!scroll->unique, ctx + ": not unique");
    check(scroll->talentFactor == 1.0f, ctx + ": default talentFactor");
    check(scroll->talentChance == 1.0f, ctx + ": default talentChance");
    check(!scroll->isUpgradable(), ctx + ": isUpgradable() is false");

    const spd::ArrayList<spd::String> actions = scroll->actions(nullptr);
    checkEq(actions.size(), 3, ctx + ": actions() has 3 entries");
    if (actions.size() == 3) {
        check(actions.get(2).equals("READ"), ctx + ": actions() adds READ");
    }
    check(scroll->defaultAction().equals("READ"), ctx + ": default action");
}

void testBundleRoundTrip() {
    const std::string binary = kPrefix + std::string("ScrollOfAntiMagic");
    spd::Bundle saved;
    exotic::ScrollOfAntiMagic scroll;
    scroll.storeInBundle(saved);
    const std::vector<std::string> wantKeys = {
        "quantity", "level", "levelKnown", "cursed", "cursedKnown", "kept_lost"};
    check(saved.getKeys() == wantKeys,
          "ScrollOfAntiMagic: save key order is Item's (ExoticScroll adds none)");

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
    // spd_core is a STATIC library: an object file with no referenced symbol
    // is never linked, and the generated TU holds only static registration
    // objects. Constructing one generated class pulls the TU into the link so
    // every SPD_REGISTER_CLASS in it runs.
    {
        exotic::ScrollOfAntiMagic linkAnchor;
        (void)linkAnchor;
    }

    testHeaderSet();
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
