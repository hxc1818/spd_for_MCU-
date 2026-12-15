// Unit tests for the Wave 31A food family:
//   * the 11 hand-ported concrete food classes
//     (src/game/.../items/food/*.h);
//   * the portable nested classes they declare:
//     Berry::SeedCounter, Blandfruit::Chunks, MysteryMeat::PlaceHolder and
//     Pasty::FishLeftover.
//
// WHAT THIS PINS:
//   * identity seams: javaClassName(), messageClass()->name and the
//     superclass link, isInstanceOf() for the class and its Java ancestors;
//   * the Java initializer data: energy, bones, stackable, unique;
//   * value() at quantity 1 and 3 (the formula is linear in quantity), and
//     the static cook() helpers;
//   * defaultAction() (raw Blandfruit has none; Food's is EAT);
//   * eatingTime() without a hero (Food's 3 turns; Berry/SupplyRation 1);
//   * the nested classes' own initializer data and behaviour that does not
//     need a Hero (PlaceHolder::isSimilar/info, SeedCounter counting);
//   * Blandfruit's potionAttrib: imbue, isSimilar, defaultAction and the
//     "potionattrib" Bundle round trip.
//
// NOT TESTED THROUGH THE REGISTRY: the checked-in generated registry still
// holds unportedClass() stubs for the seven non-generated classes and the four
// nested classes until tools/gen_class_registry.py is rerun during
// integration, and duplicate registration keeps the FIRST entry, so
// newInstance() could abort. The SPD_REGISTER_CLASS calls are still in the
// .cpp files for that rerun, and this test constructs directly.
//
// NOT CALLED (loud stubs by design): satisfy(), execute(), effect(),
// onThrow(), and Pasty's Holiday-dependent methods.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/CounterBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/generated_food.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfFrost.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHealing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace food = spdn::items::food;
namespace potions = spdn::items::potions;
namespace buffs = spdn::actors::buffs;

const char* const kFood =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.Food";
const char* const kBerry =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.Berry";
const char* const kSeedCounter =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.Berry$SeedCounter";
const char* const kBlandfruit =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.Blandfruit";
const char* const kChunks =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.Blandfruit$Chunks";
const char* const kChargrilledMeat =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.ChargrilledMeat";
const char* const kFrozenCarpaccio =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.FrozenCarpaccio";
const char* const kMeatPie =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.MeatPie";
const char* const kMysteryMeat =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.MysteryMeat";
const char* const kPlaceHolder =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.MysteryMeat$PlaceHolder";
const char* const kPasty =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.Pasty";
const char* const kFishLeftover =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.Pasty$FishLeftover";
const char* const kPhantomMeat =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.PhantomMeat";
const char* const kSmallRation =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.SmallRation";
const char* const kStewedMeat =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.StewedMeat";
const char* const kSupplyRation =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.SupplyRation";
const char* const kCounterBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.CounterBuff";
const char* const kPotionOfHealing =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfHealing";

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

void checkStr(const spd::String& got, const char* want,
              const std::string& what) {
	++g_checks;
	if (!got.equals(want)) {
		std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n",
		             what.c_str(), got.c_str(), want);
		++g_failures;
	}
}

// Common data of every top-level food. `unitValue` is value() at quantity 1.
void testItem(food::Food& item, const char* binary, int energy, int unitValue,
              bool bones) {
	const std::string ctx(binary);
	checkStr(spd::String(item.javaClassName()), binary,
	         ctx + ": javaClassName");
	check(item.isInstanceOf(kFood), ctx + ": isInstanceOf(Food)");
	check(item.messageClass() != nullptr &&
	          std::strcmp(item.messageClass()->name, binary) == 0,
	      ctx + ": messageClass name");
	check(item.messageClass() != nullptr &&
	          item.messageClass()->superclass != nullptr &&
	          std::strcmp(item.messageClass()->superclass->name, kFood) == 0,
	      ctx + ": messageClass superclass is Food");
	check(item.stackable, ctx + ": stackable");
	check(!item.unique, ctx + ": unique is false");
	checkEq(static_cast<long long>(item.energy), energy, ctx + ": energy");
	checkEq(item.value(), unitValue, ctx + ": value() at quantity 1");
	item.quantity(3);
	checkEq(item.value(), unitValue * 3, ctx + ": value() scales with quantity");
	check(item.bones == bones, ctx + ": bones");
	check(item.isIdentified(), ctx + ": isIdentified");
	check(!item.isUpgradable(), ctx + ": isUpgradable is false");
}

void testTopLevel() {
	{
		const spd::Ref<food::Berry> item = spd::makeRef<food::Berry>();
		testItem(*item, kBerry, 100, 5, false);
		check(item->defaultAction().equals("EAT"), "Berry default action");
		if (spdn::Dungeon::hero == nullptr) {
			check(item->eatingTime() == 1.0f,
			      "Berry eating time is 1 without meal talents");
		}
	}
	{
		const spd::Ref<food::Blandfruit> item =
			spd::makeRef<food::Blandfruit>();
		testItem(*item, kBlandfruit, 450, 20, true);
		check(item->defaultAction().isEmpty(),
		      "raw Blandfruit has no default action (Java null)");
	}
	{
		const spd::Ref<food::ChargrilledMeat> item =
			spd::makeRef<food::ChargrilledMeat>();
		testItem(*item, kChargrilledMeat, 150, 8, true);
		check(item->defaultAction().equals("EAT"),
		      "ChargrilledMeat default action");
		if (spdn::Dungeon::hero == nullptr) {
			check(item->eatingTime() == food::Food::TIME_TO_EAT,
			      "ChargrilledMeat eating time is Food's");
		}
	}
	{
		const spd::Ref<food::FrozenCarpaccio> item =
			spd::makeRef<food::FrozenCarpaccio>();
		testItem(*item, kFrozenCarpaccio, 150, 10, true);
	}
	{
		const spd::Ref<food::MeatPie> item = spd::makeRef<food::MeatPie>();
		testItem(*item, kMeatPie, 900, 40, true);
	}
	{
		const spd::Ref<food::MysteryMeat> item =
			spd::makeRef<food::MysteryMeat>();
		testItem(*item, kMysteryMeat, 150, 5, true);
	}
	{
		const spd::Ref<food::Pasty> item = spd::makeRef<food::Pasty>();
		testItem(*item, kPasty, 450, 20, true);
	}
	{
		const spd::Ref<food::PhantomMeat> item =
			spd::makeRef<food::PhantomMeat>();
		testItem(*item, kPhantomMeat, 450, 30, true);
	}
	{
		const spd::Ref<food::SmallRation> item =
			spd::makeRef<food::SmallRation>();
		testItem(*item, kSmallRation, 150, 10, true);
	}
	{
		const spd::Ref<food::StewedMeat> item =
			spd::makeRef<food::StewedMeat>();
		testItem(*item, kStewedMeat, 150, 8, true);
	}
	{
		const spd::Ref<food::SupplyRation> item =
			spd::makeRef<food::SupplyRation>();
		testItem(*item, kSupplyRation, 200, 10, false);
		check(item->defaultAction().equals("EAT"),
		      "SupplyRation default action");
		if (spdn::Dungeon::hero == nullptr) {
			check(item->eatingTime() == 1.0f,
			      "SupplyRation eating time is 1 without meal talents");
		}
	}
}

void testNested() {
	// MysteryMeat.PlaceHolder.
	{
		const spd::Ref<food::MysteryMeat::PlaceHolder> item =
			spd::makeRef<food::MysteryMeat::PlaceHolder>();
		checkStr(spd::String(item->javaClassName()), kPlaceHolder,
		         "PlaceHolder javaClassName");
		check(item->isInstanceOf(kPlaceHolder),
		      "PlaceHolder isInstanceOf itself");
		check(item->isInstanceOf(kMysteryMeat),
		      "PlaceHolder isInstanceOf MysteryMeat");
		check(item->isInstanceOf(kFood), "PlaceHolder isInstanceOf Food");
		check(item->messageClass() != nullptr &&
		          item->messageClass()->superclass != nullptr &&
		          std::strcmp(item->messageClass()->superclass->name,
		                      kMysteryMeat) == 0,
		      "PlaceHolder messageClass extends MysteryMeat");
		checkEq(item->value(), 5, "PlaceHolder inherits MysteryMeat value");

		const spd::Ref<food::MysteryMeat> mystery =
			spd::makeRef<food::MysteryMeat>();
		const spd::Ref<food::StewedMeat> stewed =
			spd::makeRef<food::StewedMeat>();
		const spd::Ref<food::ChargrilledMeat> grilled =
			spd::makeRef<food::ChargrilledMeat>();
		const spd::Ref<food::FrozenCarpaccio> carpaccio =
			spd::makeRef<food::FrozenCarpaccio>();
		const spd::Ref<food::Food> plain = spd::makeRef<food::Food>();

		check(item->isSimilar(*mystery), "PlaceHolder similar to MysteryMeat");
		check(item->isSimilar(*stewed), "PlaceHolder similar to StewedMeat");
		check(item->isSimilar(*grilled),
		      "PlaceHolder similar to ChargrilledMeat");
		check(item->isSimilar(*carpaccio),
		      "PlaceHolder similar to FrozenCarpaccio");
		check(!item->isSimilar(*plain), "PlaceHolder not similar to plain Food");
		check(item->info().isEmpty(), "PlaceHolder info is empty");
	}

	// Blandfruit.Chunks.
	{
		const spd::Ref<food::Blandfruit::Chunks> item =
			spd::makeRef<food::Blandfruit::Chunks>();
		checkStr(spd::String(item->javaClassName()), kChunks,
		         "Chunks javaClassName");
		check(item->isInstanceOf(kFood), "Chunks isInstanceOf Food");
		check(!item->isInstanceOf(kBlandfruit),
		      "Chunks is not a Blandfruit (it extends Food)");
		checkEq(static_cast<long long>(item->energy), 450, "Chunks energy");
		checkEq(item->value(), 10, "Chunks inherits Food value");
		check(item->bones, "Chunks bones");
		check(item->stackable, "Chunks stackable");
	}

	// Pasty.FishLeftover.
	{
		const spd::Ref<food::Pasty::FishLeftover> item =
			spd::makeRef<food::Pasty::FishLeftover>();
		checkStr(spd::String(item->javaClassName()), kFishLeftover,
		         "FishLeftover javaClassName");
		check(item->isInstanceOf(kFood), "FishLeftover isInstanceOf Food");
		check(!item->isInstanceOf(kPasty),
		      "FishLeftover is not a Pasty (it extends Food)");
		checkEq(static_cast<long long>(item->energy), 150,
		        "FishLeftover energy");
		checkEq(item->value(), 10, "FishLeftover value");
	}

	// Berry.SeedCounter.
	{
		const spd::Ref<food::Berry::SeedCounter> item =
			spd::makeRef<food::Berry::SeedCounter>();
		checkStr(spd::String(item->javaClassName()), kSeedCounter,
		         "SeedCounter javaClassName");
		check(item->isInstanceOf(kCounterBuff),
		      "SeedCounter isInstanceOf CounterBuff");
		check(item->revivePersists, "SeedCounter revivePersists");
		check(item->count() == 0.0f, "SeedCounter starts at 0");
		item->countUp(2.0f);
		item->countDown(0.5f);
		check(item->count() == 1.5f, "SeedCounter accumulates 1.5");
		check(item->messageClass() != nullptr &&
		          std::strcmp(item->messageClass()->name, kSeedCounter) == 0,
		      "SeedCounter messageClass name");
	}
}

void testBlandfruitPotion() {
	const spd::Ref<food::Blandfruit> raw =
		spd::makeRef<food::Blandfruit>();
	const spd::Ref<food::Blandfruit> cooked =
		spd::makeRef<food::Blandfruit>();
	const spd::Ref<potions::PotionOfHealing> healing =
		spd::makeRef<potions::PotionOfHealing>();
	cooked->imbuePotion(healing);

	check(cooked->potionAttrib == healing, "imbue stores the potion");
	check(cooked->defaultAction().equals("EAT"),
	      "a cooked healing fruit defaults to EAT (potion says DRINK)");
	check(!raw->isSimilar(*cooked), "raw and cooked Blandfruit differ");
	check(cooked->isSimilar(*cooked),
	      "cooked Blandfruit is similar to itself");

	const spd::Ref<food::Blandfruit> cookedAgain =
		spd::makeRef<food::Blandfruit>();
	cookedAgain->imbuePotion(spd::makeRef<potions::PotionOfHealing>());
	check(cooked->isSimilar(*cookedAgain),
	      "same potion class is similar");

	const spd::Ref<food::Blandfruit> frosted =
		spd::makeRef<food::Blandfruit>();
	frosted->imbuePotion(spd::makeRef<potions::PotionOfFrost>());
	check(!cooked->isSimilar(*frosted), "different potion classes differ");

	// The Java save key is written last, after Item's keys.
	spd::Bundle saved;
	cooked->storeInBundle(saved);
	const std::vector<std::string> keys = saved.getKeys();
	check(!keys.empty() && keys.back() == "potionattrib",
	      "Blandfruit saves potionattrib after Item's keys");

	const spd::Ref<food::Blandfruit> restored =
		spd::makeRef<food::Blandfruit>();
	restored->restoreFromBundle(saved);
	check(restored->potionAttrib != nullptr, "restored potionAttrib");
	check(restored->potionAttrib != nullptr &&
	          restored->potionAttrib->isInstanceOf(kPotionOfHealing),
	      "restored potion class");
	check(restored->defaultAction().equals("EAT"),
	      "restored cooked fruit defaults to EAT");

	spd::Bundle plain;
	raw->storeInBundle(plain);
	const std::vector<std::string> plainKeys = plain.getKeys();
	check(std::find(plainKeys.begin(), plainKeys.end(), "potionattrib") ==
	          plainKeys.end(),
	      "raw Blandfruit writes no potionattrib key");
}

void testCook() {
	{
		const spd::Ref<food::Food> item = food::ChargrilledMeat::cook(3);
		checkEq(item->quantity(), 3, "ChargrilledMeat::cook quantity");
		checkEq(item->value(), 24, "ChargrilledMeat::cook value");
	}
	{
		const spd::Ref<food::MysteryMeat> ingredient =
			spd::makeRef<food::MysteryMeat>();
		ingredient->quantity(2);
		const spd::Ref<food::Food> item =
			food::FrozenCarpaccio::cook(*ingredient);
		checkEq(item->quantity(), 2, "FrozenCarpaccio::cook copies quantity");
		checkEq(item->value(), 20, "FrozenCarpaccio::cook value");
	}
}

}  // namespace

int main() {
	testTopLevel();
	testNested();
	testBlandfruitPotion();
	testCook();

	if (g_failures == 0) {
		std::printf("test_wave31_food: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave31_food: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
