// Java-golden test for the Generator tables and the seeded draw order.
//
// The golden (tests/levelgen/generator_golden.txt) is dumped by the REAL
// upstream Generator.java running on the real com.watabou.utils.Random -- see
// tests/levelgen/java/GenGeneratorGolden.java and gen_generator_golden.py.
// This test replays every category table and every trace line on the C++ port.
//
// Traces use Generator's test-only selection observer: it reports which class
// was selected and stops before constructing it, so the RNG stream can be
// compared without each item constructor's own draws.
//
// No gtest: plain checks and a nonzero exit.

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Sungrass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/generated_plants.generated.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace items = spd::game::com::shatteredpixel::shatteredpixeldungeon::items;
namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace plants = spdn::plants;
namespace watabou = spd::game::com::watabou::utils;

using items::Generator;

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const std::string& what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what.c_str());
		++g_failures;
	}
}

int32_t floatBits(float f) {
	int32_t bits = 0;
	std::memcpy(&bits, &f, sizeof bits);
	return bits;
}

std::string selectedName;

void selectionObserver(Generator::Category, const char* javaClassName,
                       int index) {
	(void)index;
	selectedName = javaClassName;
}

std::vector<std::string> split(const std::string& line) {
	std::vector<std::string> out;
	size_t i = 0;
	while (i < line.size()) {
		while (i < line.size() && line[i] == ' ') i++;
		size_t j = i;
		while (j < line.size() && line[j] != ' ') j++;
		if (j > i) out.push_back(line.substr(i, j - i));
		i = j;
	}
	return out;
}

std::vector<float> parseFloats(const std::vector<std::string>& tok,
                               size_t from) {
	std::vector<float> out;
	if (from < tok.size() && tok[from] == "null") return out;
	for (size_t i = from; i < tok.size(); i++) {
		const int32_t bits = static_cast<int32_t>(std::stol(tok[i]));
		float f = 0.0f;
		std::memcpy(&f, &bits, sizeof f);
		out.push_back(f);
	}
	return out;
}

void checkFloatVector(const std::vector<float>& got,
                      const std::vector<float>& want, const std::string& what) {
	bool ok = got.size() == want.size();
	if (ok) {
		for (size_t i = 0; i < got.size(); i++) {
			if (floatBits(got[i]) != floatBits(want[i])) ok = false;
		}
	}
	if (!ok) {
		std::fprintf(stderr,
		             "FAIL: %s (got %d entries, want %d)\n", what.c_str(),
		             static_cast<int>(got.size()),
		             static_cast<int>(want.size()));
		for (size_t i = 0; i < got.size() && i < want.size(); i++) {
			if (floatBits(got[i]) != floatBits(want[i])) {
				std::fprintf(stderr, "  first diff at %d: got %d want %d\n",
				             static_cast<int>(i), floatBits(got[i]),
				             floatBits(want[i]));
				break;
			}
		}
	}
	++g_checks;
	if (!ok) ++g_failures;
}

void runTraceOp(const std::string& trace, int i) {
	if (trace == "TRACE_RANDOM") {
		Generator::random();
	} else if (trace == "TRACE_DEFAULTS") {
		Generator::randomUsingDefaults();
	} else if (trace == "TRACE_MIXED") {
		switch (i % 5) {
		case 0: Generator::randomArmor(); break;
		case 1: Generator::randomWeapon(); break;
		case 2: Generator::randomMissile(); break;
		case 3: Generator::randomUsingDefaults(); break;
		default: Generator::random(Generator::Category::POTION); break;
		}
	} else {
		std::fprintf(stderr, "FAIL: unknown trace %s\n", trace.c_str());
		++g_failures;
	}
}

}  // namespace

int main() {
	std::ifstream in(SPD_SOURCE_DIR "/tests/levelgen/generator_golden.txt");
	if (!in) {
		std::fprintf(stderr, "FAIL: cannot open generator golden\n");
		return 1;
	}

	Generator::setSelectionObserverForTest(&selectionObserver);

	// Per-category cursor while the golden walks CLASS lines.
	Generator::CategoryInfo* current = nullptr;
	size_t classIndex = 0;

	std::string trace;
	std::string line;
	while (std::getline(in, line)) {
		if (!line.empty() && line.back() == '\r') line.pop_back();
		if (line.empty() || line[0] == '#') continue;
		const std::vector<std::string> tok = split(line);
		const std::string& tag = tok[0];

		if (tag == "CATEGORY") {
			const int ordinal = std::stoi(tok[1]);
			Generator::CategoryInfo& info =
				Generator::info(Generator::values()[static_cast<size_t>(ordinal)]);
			current = &info;
			classIndex = 0;
			check(info.name == tok[2], "category name " + tok[2]);
			check(floatBits(info.firstProb) == std::stol(tok[3]),
			      "category firstProb " + tok[2]);
			check(floatBits(info.secondProb) == std::stol(tok[4]),
			      "category secondProb " + tok[2]);
			check(info.superClassName == tok[5],
			      "category superClass " + tok[2]);
		} else if (tag == "CLASSCOUNT") {
			check(current != nullptr, "CLASSCOUNT outside a category");
			if (current != nullptr) {
				check(current->classes.size() ==
				          static_cast<size_t>(std::stoi(tok[1])),
				      std::string("class count ") + current->name);
			}
		} else if (tag == "CLASS") {
			check(current != nullptr && classIndex < current->classes.size(),
			      "CLASS out of range");
			if (current != nullptr && classIndex < current->classes.size()) {
				check(std::strcmp(current->classes[classIndex], tok[1].c_str()) ==
				          0,
				      std::string("class name ") + tok[1]);
			}
			classIndex++;
		} else if (tag == "PROBS" || tag == "DEFAULTS" || tag == "DEFAULTS2" ||
		           tag == "TOTAL") {
			check(current != nullptr, tag + " outside a category");
			if (current == nullptr) continue;
			const std::vector<float> want = parseFloats(tok, 1);
			if (tag == "PROBS") {
				checkFloatVector(current->probs, want,
				                 std::string("probs ") + current->name);
			} else if (tag == "DEFAULTS") {
				checkFloatVector(current->defaultProbs, want,
				                 std::string("defaults ") + current->name);
			} else if (tag == "DEFAULTS2") {
				checkFloatVector(current->defaultProbs2, want,
				                 std::string("defaults2 ") + current->name);
			} else {
				checkFloatVector(current->defaultProbsTotal, want,
				                 std::string("total ") + current->name);
			}
		} else if (tag.rfind("TRACE_", 0) == 0) {
			trace = tag;
			const int depth = std::stoi(tok[2]);
			watabou::Random::resetGenerators();
			watabou::Random::pushGenerator(static_cast<int64_t>(0x5EED));
			spdn::Dungeon::depth = depth;
			Generator::fullReset();
		} else if (tag == "DRAW") {
			const int i = std::stoi(tok[1]);
			selectedName.clear();
			runTraceOp(trace, i);
			const int64_t probe = watabou::Random::Long();
			check(selectedName == tok[2],
			      "trace " + trace + " draw " + tok[1] + " class (got '" +
			          selectedName + "')");
			check(probe == std::stoll(tok[3]),
			      "trace " + trace + " draw " + tok[1] + " probe");
		} else {
			std::fprintf(stderr, "FAIL: unknown golden tag %s\n", tag.c_str());
			++g_failures;
		}
	}

	// Bundle round-trip: the deck state after a few draws must come back
	// exactly. The observer keeps the draws from constructing unported items.
	{
		watabou::Random::resetGenerators();
		watabou::Random::pushGenerator(static_cast<int64_t>(0x5EED));
		spdn::Dungeon::depth = 6;
		Generator::fullReset();
		for (int i = 0; i < 7; i++) Generator::random();

		spd::Bundle saved;
		Generator::storeInBundle(saved);

		std::array<std::vector<float>, Generator::CATEGORY_COUNT> probs;
		std::array<bool, Generator::CATEGORY_COUNT> using2;
		std::array<bool, Generator::CATEGORY_COUNT> hasSeed;
		std::array<int64_t, Generator::CATEGORY_COUNT> seed;
		std::array<int, Generator::CATEGORY_COUNT> dropped;
		for (int i = 0; i < Generator::CATEGORY_COUNT; i++) {
			const Generator::CategoryInfo& c =
				Generator::info(Generator::values()[static_cast<size_t>(i)]);
			probs[static_cast<size_t>(i)] = c.probs;
			using2[static_cast<size_t>(i)] = c.using2ndProbs;
			hasSeed[static_cast<size_t>(i)] = c.hasSeed;
			seed[static_cast<size_t>(i)] = c.seed;
			dropped[static_cast<size_t>(i)] = c.dropped;
		}

		// Move to a different state, then restore.
		watabou::Random::resetGenerators();
		watabou::Random::pushGenerator(static_cast<int64_t>(0xBEEF));
		spdn::Dungeon::depth = 1;
		Generator::fullReset();
		for (int i = 0; i < 3; i++) Generator::random();

		Generator::restoreFromBundle(saved);

		for (int i = 0; i < Generator::CATEGORY_COUNT; i++) {
			const Generator::CategoryInfo& c =
				Generator::info(Generator::values()[static_cast<size_t>(i)]);
			check(c.probs == probs[static_cast<size_t>(i)],
			      std::string("restore probs ") + c.name);
			check(c.using2ndProbs == using2[static_cast<size_t>(i)],
			      std::string("restore using2ndProbs ") + c.name);
			check(c.hasSeed == hasSeed[static_cast<size_t>(i)],
			      std::string("restore hasSeed ") + c.name);
			check(c.seed == seed[static_cast<size_t>(i)],
			      std::string("restore seed ") + c.name);
			check(c.dropped == dropped[static_cast<size_t>(i)],
			      std::string("restore dropped ") + c.name);
		}
	}

	Generator::setSelectionObserverForTest(nullptr);

	// Production path (no observer): SEED's production path is safe -- every
	// plant seed class is ported and Seed::random() is implemented -- so a
	// real draw can be asserted. Constructing one anchor forces the generated
	// plants TU into the link, where all their SPD_REGISTER_CLASS entries live.
	{
		// One hand-ported seed (Sungrass) and one generated seed force both
		// registration TUs into the link.
		plants::Sungrass::Seed anchor;
		plants::Fadeleaf::Seed anchorGenerated;
		(void)anchor;
		(void)anchorGenerated;

		auto drawSeed = []() {
			watabou::Random::resetGenerators();
			watabou::Random::pushGenerator(static_cast<int64_t>(0x5EED));
			spdn::Dungeon::depth = 1;
			Generator::fullReset();
			return Generator::randomUsingDefaults(Generator::Category::SEED);
		};
		const spd::Ref<items::Item> s1 = drawSeed();
		const spd::Ref<items::Item> s2 = drawSeed();
		check(s1 != nullptr, "SEED selects a ported seed");
		check(s2 != nullptr, "SEED selects a ported seed (repeat)");
		check(s1 != nullptr && s2 != nullptr &&
		          std::strcmp(s1->javaClassName(), s2->javaClassName()) == 0,
		      "SEED selection is seed-deterministic");
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("generator golden: %d checks passed\n", g_checks);
	return 0;
}
