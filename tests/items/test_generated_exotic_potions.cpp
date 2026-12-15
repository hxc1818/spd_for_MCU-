// Test for the migrated exotic-potion umbrella
// (src/game/.../items/potions/exotic/generated_exotic_potions.generated.h).
//
// Wave 30B replaced the generated exotic-potion classes with twelve hand ports.
// The generated header survives only as an umbrella, so this test pins:
//   * the header on disk (via SPD_SOURCE_DIR) is `#pragma once` plus exactly
//     one quoted, repo-relative include per hand-ported PotionOf*.h, and
//     defines no class;
//   * for every one of the twelve names: registry resolution by JVM BINARY
//     name -- the exact string a save file stores -- plus newInstance(),
//     javaClassName(), the isInstanceOf chain ExoticPotion -> Potion -> Item
//     and the Messages chain ExoticPotion -> Potion -> Item -> Object;
//   * one Bundle round trip through the registry;
//   * the ExoticPotion mapping/known/value seam on one ported class.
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/ExoticPotion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/generated_exotic_potions.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace exotic = spdn::items::potions::exotic;

const char* const kExoticPotion =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.ExoticPotion";
const char* const kPotion =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion";
const char* const kItem =
	"com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kPrefix =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.";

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

std::string trim(const std::string& s) {
	const std::size_t first = s.find_first_not_of(" \t\r");
	if (first == std::string::npos) return std::string();
	const std::size_t last = s.find_last_not_of(" \t\r");
	return s.substr(first, last - first + 1);
}

struct PotionCase {
	const char* name;
	spd::Ref<exotic::ExoticPotion> (*make)();
};

const PotionCase kPotions[] = {
	{"PotionOfCleansing",
	 []() -> spd::Ref<exotic::ExoticPotion> {
		 return spd::makeRef<exotic::PotionOfCleansing>();
	 }},
	{"PotionOfCorrosiveGas",
	 []() -> spd::Ref<exotic::ExoticPotion> {
		 return spd::makeRef<exotic::PotionOfCorrosiveGas>();
	 }},
	{"PotionOfDivineInspiration",
	 []() -> spd::Ref<exotic::ExoticPotion> {
		 return spd::makeRef<exotic::PotionOfDivineInspiration>();
	 }},
	{"PotionOfDragonsBreath",
	 []() -> spd::Ref<exotic::ExoticPotion> {
		 return spd::makeRef<exotic::PotionOfDragonsBreath>();
	 }},
	{"PotionOfEarthenArmor",
	 []() -> spd::Ref<exotic::ExoticPotion> {
		 return spd::makeRef<exotic::PotionOfEarthenArmor>();
	 }},
	{"PotionOfMagicalSight",
	 []() -> spd::Ref<exotic::ExoticPotion> {
		 return spd::makeRef<exotic::PotionOfMagicalSight>();
	 }},
	{"PotionOfMastery",
	 []() -> spd::Ref<exotic::ExoticPotion> {
		 return spd::makeRef<exotic::PotionOfMastery>();
	 }},
	{"PotionOfShielding",
	 []() -> spd::Ref<exotic::ExoticPotion> {
		 return spd::makeRef<exotic::PotionOfShielding>();
	 }},
	{"PotionOfShroudingFog",
	 []() -> spd::Ref<exotic::ExoticPotion> {
		 return spd::makeRef<exotic::PotionOfShroudingFog>();
	 }},
	{"PotionOfSnapFreeze",
	 []() -> spd::Ref<exotic::ExoticPotion> {
		 return spd::makeRef<exotic::PotionOfSnapFreeze>();
	 }},
	{"PotionOfStamina",
	 []() -> spd::Ref<exotic::ExoticPotion> {
		 return spd::makeRef<exotic::PotionOfStamina>();
	 }},
	{"PotionOfStormClouds",
	 []() -> spd::Ref<exotic::ExoticPotion> {
		 return spd::makeRef<exotic::PotionOfStormClouds>();
	 }},
};

constexpr int kPotionCount = 12;

void testHeaderIsUmbrella() {
	const std::string path =
		std::string(SPD_SOURCE_DIR) +
		"/src/game/com/shatteredpixel/shatteredpixeldungeon/items/potions/"
		"exotic/generated_exotic_potions.generated.h";
	const std::string text = readFile(path);
	check(!text.empty(), "the umbrella header exists on disk");

	// Strip comments and blank lines: what remains must be exactly the pragma
	// and the twelve quoted includes.
	std::vector<std::string> code;
	std::istringstream in(text);
	std::string line;
	while (std::getline(in, line)) {
		const std::string t = trim(line);
		if (t.empty() || t.rfind("//", 0) == 0) continue;
		code.push_back(t);
	}

	check(!code.empty() && code[0] == "#pragma once",
	      "umbrella starts with #pragma once");
	checkEq(static_cast<long long>(code.size()),
	        kPotionCount + 1,
	        "umbrella has the pragma plus one include per potion");

	for (const PotionCase& c : kPotions) {
		const std::string want =
			"#include \"game/com/shatteredpixel/shatteredpixeldungeon/items/"
			"potions/exotic/" +
			std::string(c.name) + ".h\"";
		bool found = false;
		for (const std::string& l : code) {
			if (l == want) found = true;
		}
		check(found, std::string("umbrella includes ") + c.name + ".h");
	}

	bool definesClass = false;
	for (const std::string& l : code) {
		if (l.rfind("class ", 0) == 0 || l.rfind("struct ", 0) == 0) {
			definesClass = true;
		}
	}
	check(!definesClass, "umbrella defines no class");
	check(text.find("SPD_REGISTER_CLASS") == std::string::npos,
	      "umbrella registers nothing");
}

void testRegistryAndIdentity() {
	checkEq(static_cast<long long>(sizeof(kPotions) / sizeof(kPotions[0])),
	        kPotionCount, "the table has all twelve exotic potions");

	for (const PotionCase& c : kPotions) {
		const std::string binary = std::string(kPrefix) + c.name;
		const std::string ctx = binary;

		// Construct first: this also pulls the potion's TU (and registration)
		// into a static link.
		const spd::Ref<exotic::ExoticPotion> potion = c.make();

		check(spd::findClass(binary.c_str()) != nullptr,
		      ctx + ": registry resolves the binary name");
		spd::Bundlable* const raw = spd::newInstance(binary.c_str());
		check(raw != nullptr, ctx + ": newInstance");
		if (raw != nullptr) {
			const spd::Ref<exotic::ExoticPotion> made(
				static_cast<exotic::ExoticPotion*>(raw));
			check(std::string(made->javaClassName()) == binary,
			      ctx + ": newInstance keeps the class");
		}

		check(std::string(potion->javaClassName()) == binary,
		      ctx + ": javaClassName");
		check(potion->isInstanceOf(binary.c_str()), ctx + ": isInstanceOf itself");
		check(potion->isInstanceOf(kExoticPotion),
		      ctx + ": isInstanceOf(ExoticPotion)");
		check(potion->isInstanceOf(kPotion), ctx + ": isInstanceOf(Potion)");
		check(potion->isInstanceOf(kItem), ctx + ": isInstanceOf(Item)");

		// Messages chain: the class, then ExoticPotion, Potion, Item, Object.
		const spdn::messages::MessageClass* m = potion->messageClass();
		check(m != nullptr && std::string(m->name) == binary,
		      ctx + ": messageClass name");
		if (m != nullptr) m = m->superclass;
		check(m != nullptr && std::string(m->name) == kExoticPotion,
		      ctx + ": Messages chain ExoticPotion");
		if (m != nullptr) m = m->superclass;
		check(m != nullptr && std::string(m->name) == kPotion,
		      ctx + ": Messages chain Potion");
		if (m != nullptr) m = m->superclass;
		check(m != nullptr && std::string(m->name) == kItem,
		      ctx + ": Messages chain Item");
		if (m != nullptr) m = m->superclass;
		check(m != nullptr && std::string(m->name) == "java.lang.Object",
		      ctx + ": Messages chain Object");
		if (m != nullptr) {
			check(m->superclass == nullptr, ctx + ": Object has no superclass");
		}

		check(potion->stackable, ctx + ": stackable (Potion)");
		check(!potion->isUpgradable(), ctx + ": isUpgradable() is false");
	}
}

void testBundleRoundTrip() {
	const std::string binary = kPrefix + std::string("PotionOfShielding");
	spd::Bundle saved;
	exotic::PotionOfShielding potion;
	potion.quantity(2);
	potion.level(1);
	potion.levelKnown = true;
	potion.cursed = true;
	potion.cursedKnown = true;
	potion.storeInBundle(saved);

	const std::vector<std::string> wantKeys = {
		"quantity", "level", "levelKnown", "cursed", "cursedKnown",
		"kept_lost"};
	check(saved.getKeys() == wantKeys,
	      "PotionOfShielding: save key order is Item's (ExoticPotion adds "
	      "none)");

	saved.putString("__className", binary.c_str());
	spd::Bundle parent;
	parent.putBundle("it", saved);
	spd::Bundlable* const raw = parent.get("it");
	check(raw != nullptr,
	      "PotionOfShielding: Bundle.get restores through the registry");
	if (raw == nullptr) return;
	const spd::Ref<exotic::ExoticPotion> restored(
		static_cast<exotic::ExoticPotion*>(raw));
	check(std::string(restored->javaClassName()) == binary,
	      "PotionOfShielding: restored class");
	checkEq(restored->quantity(), 2, "PotionOfShielding: restored quantity");
	checkEq(restored->level(), 1, "PotionOfShielding: restored level");
	check(restored->levelKnown, "PotionOfShielding: restored levelKnown");
	check(restored->cursed, "PotionOfShielding: restored cursed");
	check(restored->cursedKnown, "PotionOfShielding: restored cursedKnown");
}

// The mapping seam on one ported class: Cleansing maps to Purity (40 gold).
void testMappingSeam() {
	const spd::Ref<exotic::PotionOfCleansing> cleansing =
		spd::makeRef<exotic::PotionOfCleansing>();

	check(!cleansing->isKnown(),
	      "Cleansing starts unknown (its regular counterpart is unknown)");
	checkEq(cleansing->value(), 50,
	        "unknown value: (Potion 30 + 20) * quantity");
	checkEq(cleansing->energyVal(), 10,
	        "unknown energy: (Potion 6 + 4) * quantity");

	cleansing->setKnown();
	check(cleansing->isKnown(),
	      "setKnown marks the REGULAR counterpart known");
	checkEq(cleansing->value(), 60,
	        "known value: (Purity 40 + 20) * quantity");
	checkEq(cleansing->energyVal(), 10,
	        "energyVal stays (Potion 6 + 4) * quantity");
}

}  // namespace

int main() {
	testHeaderIsUmbrella();
	testRegistryAndIdentity();
	testBundleRoundTrip();
	// Last: marking the regular potion known is global state, like Java.
	testMappingSeam();

	if (g_failures == 0) {
		std::printf("test_generated_exotic_potions: all %d checks passed\n",
		            g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_generated_exotic_potions: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
