// Test for wave 33A's meta/journal port:
//   * root: Badges, Bones, Rankings, GamesInProgress
//   * journal: Bestiary, Catalog, Document, Journal, Notes
//
// WHAT THIS PINS:
//   * the enum tables that are the save format: Document's page tables and
//     states, Bestiary/Catalog category names and class tables, Badge names
//     and images;
//   * the documented data-model behaviour: Document page state transitions,
//     Bestiary seen/encounter counts, Catalog seen/use counts, Badges
//     restore/store (removed badges included), GamesInProgress comparators,
//     Bones' depth/branch loot rule, the randomizedClass -> Statistics seam;
//   * javaClassName()/isInstanceOf for the Notes record hierarchy;
//   * Bundle round trips for every Bundlable class this wave owns
//     (Notes$LandmarkRecord, Notes$KeyRecord, Notes$CustomRecord,
//     Rankings$Record), including the nested-key format of KeyRecord and
//     CustomRecord;
//   * the exact registry literals, with the registry cleared first and the
//     classes re-registered by hand (the checked-in generated registry still
//     has unportedClass() stubs for these names, and static-init order
//     between translation units is unspecified).
//
// No gtest, no RTTI, no exceptions: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <optional>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Bones.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/GamesInProgress.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Rankings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/IronKey.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Bestiary.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Document.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Journal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Notes.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace journal = spdn::journal;

const char* const kRecord =
	"com.shatteredpixel.shatteredpixeldungeon.journal.Notes$Record";
const char* const kLandmarkRecord =
	"com.shatteredpixel.shatteredpixeldungeon.journal.Notes$LandmarkRecord";
const char* const kKeyRecord =
	"com.shatteredpixel.shatteredpixeldungeon.journal.Notes$KeyRecord";
const char* const kCustomRecord =
	"com.shatteredpixel.shatteredpixeldungeon.journal.Notes$CustomRecord";
const char* const kRankingsRecord =
	"com.shatteredpixel.shatteredpixeldungeon.Rankings$Record";
const char* const kIronKey =
	"com.shatteredpixel.shatteredpixeldungeon.items.keys.IronKey";
const char* const kRat =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Rat";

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

void checkStr(const char* got, const char* want, const std::string& what) {
	++g_checks;
	const char* const g = got != nullptr ? got : "<null>";
	if (std::strcmp(g, want) != 0) {
		std::fprintf(stderr, "FAIL: %s (got %s, want %s)\n", what.c_str(), g,
		             want);
		++g_failures;
	}
}

void checkStr(const spd::String& got, const char* want,
              const std::string& what) {
	checkStr(got.c_str(), want, what);
}

// The global badge profile is a prerequisite of Journal's saveNeeded paths.
void loadEmptyBadgeProfile() {
	spdn::Badges::unload();
	spd::Bundle empty;
	spdn::Badges::loadGlobal(empty);
}

// ---------------------------------------------------------------------------
// Document
// ---------------------------------------------------------------------------

void testDocument() {
	using Doc = journal::Document;

	Doc::unload();

	// unload() sets every page to NOT_FOUND in Java too (INTROS "Dungeon"
	// loses its READ).
	check(!Doc::isPageRead(Doc::INTROS, spd::String("Dungeon")),
	      "Document: unload clears INTROS Dungeon");
	checkEq(Doc::pageNames(Doc::INTROS).size(), 6, "Document: INTROS has 6 pages");
	checkEq(Doc::pageIdx(Doc::INTROS, spd::String("Dungeon")), 0,
	      "Document: pageIdx(Dungeon) = 0");
	checkEq(Doc::pageIdx(Doc::INTROS, spd::String("nope")), -1,
	      "Document: pageIdx(unknown) = -1");

	check(Doc::findPage(Doc::INTROS, spd::String("Dungeon")),
	      "Document: findPage returns true once");
	check(!Doc::findPage(Doc::INTROS, spd::String("Dungeon")),
	      "Document: findPage is false when already found");
	check(Doc::isPageFound(Doc::INTROS, spd::String("Dungeon")),
	      "Document: isPageFound after findPage");
	check(Doc::anyPagesFound(Doc::INTROS), "Document: anyPagesFound");
	check(!Doc::allPagesFound(Doc::INTROS), "Document: !allPagesFound");

	check(Doc::readPage(Doc::INTROS, spd::String("Dungeon")),
	      "Document: readPage");
	check(Doc::isPageRead(Doc::INTROS, spd::String("Dungeon")),
	      "Document: isPageRead");
	check(Doc::unreadPage(Doc::INTROS, spd::String("Dungeon")),
	      "Document: unreadPage(String)");
	check(!Doc::isPageRead(Doc::INTROS, spd::String("Dungeon")),
	      "Document: unreadPage leaves FOUND");

	// Java's unreadPage(int) actually calls deletePage(int); keep that.
	Doc::readPage(Doc::INTROS, 0);
	check(Doc::unreadPage(Doc::INTROS, 0),
	      "Document: unreadPage(int) returns true");
	checkEq(static_cast<int>(Doc::isPageFound(Doc::INTROS, 0)), 0,
	      "Document: unreadPage(int) deletes (Java bug preserved)");

	// Save/restore only writes non-NOT_FOUND pages.
	Doc::unload();
	Doc::readPage(Doc::HALLS_KING, spd::String("amulet"));
	spd::Bundle saved;
	Doc::store(saved);
	Doc::unload();
	check(!Doc::isPageRead(Doc::HALLS_KING, spd::String("amulet")),
	      "Document: unload before restore");
	Doc::restore(saved);
	check(Doc::isPageRead(Doc::HALLS_KING, spd::String("amulet")),
	      "Document: restore keeps READ");
	check(!Doc::isPageFound(Doc::INTROS, spd::String("Dungeon")),
	      "Document: NOT_FOUND pages are not restored");

	check(Doc::isLoreDoc(Doc::INTROS), "Document: INTROS is lore");
	check(!Doc::isLoreDoc(Doc::ADVENTURERS_GUIDE),
	      "Document: guide is not lore");
	checkStr(Doc::typeName(Doc::HALLS_KING), "HALLS_KING",
	         "Document: typeName");
	check(Doc::typeValueOf("CAVES_EXPLORER") == Doc::CAVES_EXPLORER,
	      "Document: typeValueOf");

	// Messages are baked for the ported items; only require a non-empty key
	// here (the text depends on the language bundle).
	check(!Doc::title(Doc::INTROS).isEmpty(), "Document: title is non-empty");
}

// ---------------------------------------------------------------------------
// Bestiary / Catalog
// ---------------------------------------------------------------------------

void testBestiaryAndCatalog() {
	using B = journal::Bestiary;
	using C = journal::Catalog;

	B::unload();
	const int expectedEntities[] = {30, 13, 8, 15, 19, 8, 10, 31, 16};
	for (int i = 0; i < B::COUNT; i++) {
		const B::Type cat = static_cast<B::Type>(i);
		checkEq(B::totalEntities(cat), expectedEntities[i],
		        std::string("Bestiary: totalEntities ") + B::typeName(cat));
		checkEq(B::totalSeen(cat), 0,
		        std::string("Bestiary: totalSeen 0 ") + B::typeName(cat));
	}
	checkStr(B::typeName(B::RARE), "RARE", "Bestiary: typeName");
	check(B::typeValueOf("PLANT") == B::PLANT, "Bestiary: typeValueOf");

	const spd::Class rat = {kRat, nullptr};
	check(!B::isSeen(&rat), "Bestiary: Rat unseen initially");
	B::setSeen(&rat);
	check(B::isSeen(&rat), "Bestiary: setSeen(Rat)");
	check(journal::Journal::saveNeeded, "Bestiary: setSeen marks Journal");
	checkEq(B::totalSeen(B::REGIONAL), 1, "Bestiary: REGIONAL seen = 1");
	checkEq(B::encounterCount(&rat), 0, "Bestiary: encounterCount 0");
	B::countEncounter(&rat);
	checkEq(B::encounterCount(&rat), 1, "Bestiary: countEncounter");
	B::countEncounters(&rat, 2);
	checkEq(B::encounterCount(&rat), 3, "Bestiary: countEncounters += 2");

	spd::Bundle bestiarySaved;
	B::store(bestiarySaved);
	B::unload();
	check(!B::isSeen(&rat), "Bestiary: unload clears seen");
	B::restore(bestiarySaved);
	check(B::isSeen(&rat), "Bestiary: restore seen");
	checkEq(B::encounterCount(&rat), 3, "Bestiary: restore encounters");

	B::skipCountingEncounters = true;
	B::countEncounter(&rat);
	checkEq(B::encounterCount(&rat), 3, "Bestiary: skipCountingEncounters");
	B::skipCountingEncounters = false;

	// ------------------------------------------------------------------
	C::unload();
	checkEq(C::totalItems(C::Type::POTIONS) > 0, 1,
	        "Catalog: POTIONS table non-empty");
	checkEq(C::totalSeen(C::Type::POTIONS), 0, "Catalog: POTIONS seen 0");
	checkEq(C::equipmentCatalogs.size(), 10,
	        "Catalog: 10 equipment catalogs");
	checkEq(C::consumableCatalogs.size(), 12,
	        "Catalog: 12 consumable catalogs");
	checkStr(C::typeName(C::Type::MISC_CONSUMABLES), "MISC_CONSUMABLES",
	         "Catalog: typeName");

	const spd::Class potion = {
		"com.shatteredpixel.shatteredpixeldungeon.items.potions."
		"PotionOfHealing",
		nullptr};
	C::setSeen(&potion);
	check(C::isSeen(&potion), "Catalog: setSeen(PotionOfHealing)");
	C::countUse(&potion);
	checkEq(C::useCount(&potion), 1, "Catalog: countUse");
	C::countUses(&potion, 3);
	checkEq(C::useCount(&potion), 4, "Catalog: countUses += 3");

	spd::Bundle catalogSaved;
	C::store(catalogSaved);
	C::unload();
	check(!C::isSeen(&potion), "Catalog: unload clears seen");
	C::restore(catalogSaved);
	check(C::isSeen(&potion), "Catalog: restore seen");
	checkEq(C::useCount(&potion), 4, "Catalog: restore uses");

	// Journal's bundle seam collects all three tables. unload() clears them,
	// so re-seed both entries before the save.
	journal::Journal::unload();
	spd::Bundle journalBundle;
	check(!journal::Journal::saveGlobalToBundle(journalBundle, false),
	      "Journal: saveGlobalToBundle returns false when clean");
	B::setSeen(&rat);
	C::setSeen(&potion);
	C::countUses(&potion, 4);
	check(journal::Journal::saveGlobalToBundle(journalBundle, false),
	      "Journal: saveGlobalToBundle writes when dirty");
	check(!journal::Journal::saveNeeded, "Journal: saveNeeded cleared");
	check(journalBundle.contains("bestiary_classes"),
	      "Journal: bundle has bestiary_classes");
	check(journalBundle.contains("catalog_classes"),
	      "Journal: bundle has catalog_classes");
	journal::Journal::loadGlobal(journalBundle);
	check(B::isSeen(&rat), "Journal: loadGlobal restores Bestiary");
	check(C::isSeen(&potion), "Journal: loadGlobal restores Catalog");
}

// ---------------------------------------------------------------------------
// Badges
// ---------------------------------------------------------------------------

void testBadges() {
	using Badges = spdn::Badges;

	loadEmptyBadgeProfile();

	checkEq(Badges::badgeValues().size(), Badges::BADGE_COUNT,
	        "Badges: badgeValues size");
	checkEq(Badges::BADGE_COUNT, 133, "Badges: 133 badges");
	checkStr(Badges::badgeName(Badges::Badge::MASTERY_WARRIOR),
	         "MASTERY_WARRIOR", "Badges: first badge name");
	checkEq(Badges::badgeImage(Badges::Badge::MASTERY_WARRIOR), -1,
	        "Badges: hidden badge image -1");
	check(Badges::badgeType(Badges::Badge::MASTERY_WARRIOR) ==
	          Badges::BadgeType::HIDDEN,
	      "Badges: MASTERY_WARRIOR is HIDDEN");
	checkEq(Badges::badgeImage(Badges::Badge::UNLOCK_MAGE), 1,
	        "Badges: UNLOCK_MAGE image 1");
	check(Badges::badgeType(Badges::Badge::UNLOCK_MAGE) ==
	          Badges::BadgeType::LOCAL,
	      "Badges: UNLOCK_MAGE is LOCAL");
	check(Badges::badgeType(Badges::Badge::RESEARCHER_1) ==
	          Badges::BadgeType::JOURNAL,
	      "Badges: RESEARCHER_1 is JOURNAL");
	check(Badges::badgeType(Badges::Badge::GAMES_PLAYED_1) ==
	          Badges::BadgeType::GLOBAL,
	      "Badges: GAMES_PLAYED_1 is GLOBAL");

	Badges::Badge b{};
	check(Badges::tryBadgeValueOf("VICTORY", b) && b == Badges::Badge::VICTORY,
	      "Badges: tryBadgeValueOf(VICTORY)");
	check(!Badges::tryBadgeValueOf("NOT_A_BADGE", b),
	      "Badges: tryBadgeValueOf(unknown) is false");

	spd::Bundle saved;
	const std::vector<std::string> names = {
		"VICTORY", "RESEARCHER_2", "ALL_WEAPONS_IDENTIFIED"};
	saved.putStringArray("badges", names);
	Badges::BadgeSet restored = Badges::restore(saved);
	check(restored.contains(Badges::Badge::VICTORY),
	      "Badges: restore VICTORY");
	check(restored.contains(Badges::Badge::RESEARCHER_2),
	      "Badges: restore RESEARCHER_2");
	check(!restored.contains(
	          static_cast<Badges::Badge>(Badges::badgeValues().size())),
	      "Badges: no out-of-range badge");
	check(restored.contains(Badges::Badge::RESEARCHER_1),
	      "Badges: restore adds lower researcher tier");

	spd::Bundle stored;
	Badges::store(stored, restored);
	const std::vector<std::string> roundTrip =
		stored.getStringArray("badges");
	bool hasVictory = false;
	for (const std::string& n : roundTrip) {
		if (n == "VICTORY") hasVictory = true;
	}
	check(hasVictory, "Badges: store keeps VICTORY");

	check(!Badges::isUnlocked(Badges::Badge::VICTORY),
	      "Badges: VICTORY not unlocked yet");
	Badges::unlock(Badges::Badge::VICTORY);
	check(Badges::isUnlocked(Badges::Badge::VICTORY),
	      "Badges: unlock(VICTORY)");
	checkEq(Badges::totalUnlocked(true), 1, "Badges: totalUnlocked(global)");
	Badges::disown(Badges::Badge::VICTORY);
	check(!Badges::isUnlocked(Badges::Badge::VICTORY),
	      "Badges: disown(VICTORY)");

	const std::optional<spd::String> progress =
		Badges::showCompletionProgress(Badges::Badge::VICTORY_ALL_CLASSES);
	check(progress.has_value() && !progress->isEmpty(),
	      "Badges: showCompletionProgress(VICTORY_ALL_CLASSES)");
}

// ---------------------------------------------------------------------------
// GamesInProgress / Bones
// ---------------------------------------------------------------------------

void testGamesInProgressAndBones() {
	using G = spdn::GamesInProgress;

	G::Info a;
	G::Info b;
	a.level = 5;
	a.lastPlayed = 100;
	b.level = 5;
	b.lastPlayed = 200;
	checkEq(G::compareLastPlayed(a, b), 1,
	        "GamesInProgress: lastPlayed descending");
	checkEq(G::compareLevel(a, b), 1,
	        "GamesInProgress: level tie -> lastPlayed");
	b.level = 7;
	checkEq(G::compareLevel(a, b), 1, "GamesInProgress: higher level first");
	a.level = 9;
	checkEq(G::compareLevel(a, b), -1,
	        "GamesInProgress: lower level later");
	a.level = 7;
	checkEq(G::compareLevel(a, b), 1,
	        "GamesInProgress: equal level falls back to lastPlayed");
	b.lastPlayed = a.lastPlayed;
	checkEq(G::compareLevel(a, b), 0, "GamesInProgress: equal");

	checkStr(G::gameFolder(1), "game1", "GamesInProgress: gameFolder");
	checkStr(G::gameFile(1), "game1/game.dat",
	         "GamesInProgress: gameFile");
	checkStr(G::depthFile(1, 3, 0), "game1/depth3.dat",
	         "GamesInProgress: depthFile branch 0");
	checkStr(G::depthFile(2, 7, 1), "game2/depth7-branch1.dat",
	         "GamesInProgress: depthFile branch 1");

	G::deleteSlot(4);
	check(G::slotStates.containsKey(4), "GamesInProgress: delete stores null");
	check(G::slotStates.get(4) == nullptr,
	      "GamesInProgress: stored Info is null");
	G::setUnknown(4);
	check(!G::slotStates.containsKey(4),
	      "GamesInProgress: setUnknown removes the slot");

	// randomizedClass is Statistics' documented provider seam.
	G::randomizedClass = true;
	spdn::Statistics::reset();
	check(spdn::Statistics::qualifiedForRandomVictoryBadge,
	      "GamesInProgress: randomizedClass -> Statistics");
	G::randomizedClass = false;
	spdn::Statistics::reset();
	check(!spdn::Statistics::qualifiedForRandomVictoryBadge,
	      "GamesInProgress: !randomizedClass -> Statistics");

	// Bones' depth/branch rule.
	const int oldDepth = spdn::Dungeon::depth;
	const int oldBranch = spdn::Dungeon::branch;
	spdn::Dungeon::depth = 5;
	spdn::Dungeon::branch = 0;
	spdn::Bones::setLevelForTest(5, 0);
	check(spdn::Bones::lootAtCurLevel(), "Bones: exact depth on main path");
	spdn::Bones::setLevelForTest(6, 0);
	check(!spdn::Bones::lootAtCurLevel(), "Bones: other depth on main path");
	spdn::Dungeon::branch = 1;
	spdn::Dungeon::depth = 7;
	spdn::Bones::setLevelForTest(6, 1);
	check(spdn::Bones::lootAtCurLevel(), "Bones: same region on branch 1");
	spdn::Bones::setLevelForTest(10, 1);
	check(!spdn::Bones::lootAtCurLevel(), "Bones: other region on branch 1");

	// The representable loot path (no item/hero class): writes level 0 and
	// returns Java's null.
	spdn::Dungeon::branch = 0;
	spdn::Dungeon::depth = 5;
	spdn::Dungeon::daily = false;
	spdn::Dungeon::challenges = 0;
	spdn::Dungeon::customSeedText = spd::String();
	spdn::Bones::setLevelForTest(5, 0);
	spd::Bundle bonesOut;
	const auto loot = spdn::Bones::get(bonesOut);
	check(!loot.has_value(), "Bones: empty loot is Java null");
	checkEq(bonesOut.getInt("level"), 0, "Bones: loot clears the saved level");

	spdn::Dungeon::depth = oldDepth;
	spdn::Dungeon::branch = oldBranch;
}

// ---------------------------------------------------------------------------
// Registry and Bundle round trips
// ---------------------------------------------------------------------------

spd::Bundlable* makeLandmarkRecord() {
	return new journal::Notes::LandmarkRecord();
}
spd::Bundlable* makeKeyRecord() { return new journal::Notes::KeyRecord(); }
spd::Bundlable* makeCustomRecord() {
	return new journal::Notes::CustomRecord();
}
spd::Bundlable* makeRankingsRecord() {
	return new spdn::Rankings::Record();
}
spd::Bundlable* makeIronKey() { return new spdn::items::keys::IronKey(); }
spd::Bundlable* makeUnusedRat() { return nullptr; }

void testRegistryAndBundleRoundTrips() {
	spd::clearClassRegistryForTest();

	check(spd::registerClassWithFactory(kLandmarkRecord, makeLandmarkRecord),
	      "registry: LandmarkRecord");
	check(spd::registerClassWithFactory(kKeyRecord, makeKeyRecord),
	      "registry: KeyRecord");
	check(spd::registerClassWithFactory(kCustomRecord, makeCustomRecord),
	      "registry: CustomRecord");
	check(spd::registerClassWithFactory(kRankingsRecord, makeRankingsRecord),
	      "registry: Rankings$Record");
	check(spd::registerClassWithFactory(kIronKey, makeIronKey),
	      "registry: IronKey");
	check(spd::registerClassWithFactory(kRat, makeUnusedRat),
	      "registry: Rat (table entry only)");

	const char* const all[] = {kLandmarkRecord, kKeyRecord, kCustomRecord,
	                           kRankingsRecord};
	for (const char* name : all) {
		check(spd::findClass(name) != nullptr,
		      std::string("registry: findClass ") + name);
		const spd::Ref<spd::Bundlable> instance(spd::newInstance(name));
		check(instance != nullptr,
		      std::string("registry: newInstance ") + name);
		if (instance != nullptr) {
			checkStr(instance->javaClassName(), name,
			         std::string("registry: javaClassName ") + name);
		}
	}

	// ---- Notes record hierarchy -------------------------------------
	journal::Notes::reset();

	spd::Ref<journal::Notes::LandmarkRecord> lm =
		spd::makeRef<journal::Notes::LandmarkRecord>(
			journal::Notes::Landmark::SHOP, 3);
	check(lm->isInstanceOf(kLandmarkRecord),
	      "Notes: LandmarkRecord isInstanceOf itself");
	check(lm->isInstanceOf(kRecord), "Notes: LandmarkRecord isInstanceOf Record");
	check(!lm->isInstanceOf(kKeyRecord),
	      "Notes: LandmarkRecord is not KeyRecord");
	check(lm->depth() == 3, "Notes: LandmarkRecord depth");

	check(journal::Notes::add(journal::Notes::Landmark::SHOP, 3),
	      "Notes: add landmark");
	check(!journal::Notes::add(journal::Notes::Landmark::SHOP, 3),
	      "Notes: duplicate landmark is not added");
	check(journal::Notes::contains(journal::Notes::Landmark::SHOP, 3),
	      "Notes: contains landmark");
	checkEq(journal::Notes::getRecords(3).size(), 1,
	        "Notes: getRecords(depth)");
	check(journal::Notes::remove(journal::Notes::Landmark::SHOP, 3),
	      "Notes: remove landmark");

	// ---- LandmarkRecord bundle --------------------------------------
	{
		spd::Bundle saved;
		lm->storeInBundle(saved);
		saved.putString("__className", kLandmarkRecord);
		spd::Bundle parent;
		parent.putBundle("rec", saved);
		const spd::Ref<spd::Bundlable> restored(parent.get("rec"));
		check(restored != nullptr, "LandmarkRecord: restores");
		if (restored != nullptr) {
			const auto& r =
				static_cast<journal::Notes::LandmarkRecord&>(*restored);
			checkEq(r.depth(), 3, "LandmarkRecord: depth round trip");
			check(r.landmark == journal::Notes::Landmark::SHOP,
			      "LandmarkRecord: landmark round trip");
		}
	}

	// ---- KeyRecord + key bookkeeping --------------------------------
	spd::Ref<spdn::items::keys::IronKey> key =
		spd::makeRef<spdn::items::keys::IronKey>();
	key->depth = 7;
	key->quantity(2);

	check(journal::Notes::add(key), "Notes: add key");
	checkEq(journal::Notes::keyCount(*key), 2, "Notes: keyCount after add");
	checkEq(journal::Notes::add(key), 1, "Notes: add merges duplicates");

	{
		journal::Notes::KeyRecord kr(key);
		spd::Bundle saved;
		kr.storeInBundle(saved);
		saved.putString("__className", kKeyRecord);
		spd::Bundle parent;
		parent.putBundle("rec", saved);
		const spd::Ref<spd::Bundlable> restored(parent.get("rec"));
		check(restored != nullptr, "KeyRecord: restores");
		if (restored != nullptr) {
			const auto& r =
				static_cast<journal::Notes::KeyRecord&>(*restored);
			check(r.key != nullptr, "KeyRecord: key restored");
			if (r.key != nullptr) {
				checkEq(r.key->depth, 7, "KeyRecord: key depth");
				checkEq(r.quantity(), 4, "KeyRecord: merged quantity");
				checkStr(r.key->javaClassName(), kIronKey,
				         "KeyRecord: key class");
			}
		}
	}

	check(journal::Notes::remove(key), "Notes: remove key");
	checkEq(journal::Notes::keyCount(*key), 0, "Notes: keyCount after remove");

	// ---- CustomRecord ---------------------------------------------
	spd::Ref<journal::Notes::CustomRecord> cr =
		spd::makeRef<journal::Notes::CustomRecord>(
			spd::String("hello"), spd::String("world"));
	cr->assignID();
	const int id = cr->id();
	check(id >= 0, "CustomRecord: assignID");
	checkEq(cr->depth(), 0, "CustomRecord: TEXT depth is 0");

	journal::Notes::CustomRecord depthRec(9, spd::String("d"),
	                                      spd::String("body"));
	checkEq(depthRec.depth(), 9, "CustomRecord: DEPTH depth");

	check(journal::Notes::add(cr), "Notes: add custom record");
	check(journal::Notes::findCustomRecord(id) != nullptr,
	      "Notes: findCustomRecord(id)");
	check(journal::Notes::findCustomRecord(id).get() == cr.get(),
	      "Notes: findCustomRecord returns the same record");

	{
		spd::Bundle saved;
		cr->storeInBundle(saved);
		saved.putString("__className", kCustomRecord);
		spd::Bundle parent;
		parent.putBundle("rec", saved);
		const spd::Ref<spd::Bundlable> restored(parent.get("rec"));
		check(restored != nullptr, "CustomRecord: restores");
		if (restored != nullptr) {
			const auto& r =
				static_cast<journal::Notes::CustomRecord&>(*restored);
			checkEq(r.id(), id, "CustomRecord: id round trip");
			checkStr(r.title(), "hello", "CustomRecord: title round trip");
			checkStr(r.desc(), "world", "CustomRecord: body round trip");
		}
	}

	// ---- Rankings::Record -----------------------------------------
	{
		spdn::Rankings::Record rec;
		rec.cause = spd::findClass(kRat);
		rec.win = true;
		rec.heroClass = spdn::actors::hero::HeroClass::MAGE;
		rec.armorTier = 3;
		rec.herolevel = 12;
		rec.depth = 9;
		rec.ascending = true;
		rec.score = 12345;
		rec.customSeed = spd::String("SEED");
		rec.daily = true;
		rec.date = spd::String("2026-12-15");
		rec.version = spd::String("v4.0.3");
		spd::Bundle gameData;
		gameData.putInt("x", 7);
		rec.gameData = gameData;
		rec.gameID = spd::String("game-id");

		spd::Bundle saved;
		rec.storeInBundle(saved);
		saved.putString("__className", kRankingsRecord);
		spd::Bundle parent;
		parent.putBundle("rec", saved);
		const spd::Ref<spd::Bundlable> restored(parent.get("rec"));
		check(restored != nullptr, "Rankings$Record: restores");
		if (restored != nullptr) {
			const auto& r =
				static_cast<spdn::Rankings::Record&>(*restored);
			check(r.win, "Rankings$Record: win");
			checkEq(r.score, 12345, "Rankings$Record: score");
			check(r.heroClass.has_value() &&
			          *r.heroClass == spdn::actors::hero::HeroClass::MAGE,
			      "Rankings$Record: heroClass");
			checkEq(r.armorTier, 3, "Rankings$Record: armorTier");
			checkEq(r.herolevel, 12, "Rankings$Record: herolevel");
			checkEq(r.depth, 9, "Rankings$Record: depth");
			check(r.ascending, "Rankings$Record: ascending");
			checkStr(r.customSeed, "SEED", "Rankings$Record: customSeed");
			check(r.daily, "Rankings$Record: daily");
			check(r.date.has_value() && *r.date == "2026-12-15",
			      "Rankings$Record: date");
			check(r.version.has_value() && *r.version == "v4.0.3",
			      "Rankings$Record: version");
			check(r.gameData.has_value() &&
			          r.gameData->getInt("x") == 7,
			      "Rankings$Record: gameData");
			check(r.cause != nullptr &&
			          std::strcmp(r.cause->name, kRat) == 0,
			      "Rankings$Record: cause");
			checkStr(r.gameID, "game-id", "Rankings$Record: gameID");
		}
	}

	// A fresh Record omits nullable keys, exactly like Java's put(null).
	{
		spdn::Rankings::Record rec;
		spd::Bundle saved;
		rec.storeInBundle(saved);
		check(!saved.contains("cause"),
		      "Rankings$Record: no cause key when null");
		check(!saved.contains("date"),
		      "Rankings$Record: no date key when null");
	}

	// scoreComparator: custom seeds sort after normal runs; then score
	// descending; then gameID hash.
	{
		spdn::Rankings::Record normal;
		normal.customSeed = spd::String();
		normal.score = 10;
		normal.gameID = spd::String("a");
		spdn::Rankings::Record seeded;
		seeded.customSeed = spd::String("SEED");
		seeded.score = 10;
		seeded.gameID = spd::String("b");
		checkEq(spdn::Rankings::compareScore(normal, seeded), -1,
		        "Rankings: normal run sorts before a seeded one");
		checkEq(spdn::Rankings::compareScore(seeded, normal), 1,
		        "Rankings: seeded run sorts after a normal one");

		spdn::Rankings::Record higher = normal;
		higher.score = 20;
		checkEq(spdn::Rankings::compareScore(normal, higher), 1,
		        "Rankings: lower score sorts later");
		checkEq(spdn::Rankings::compareScore(normal, normal), 0,
		        "Rankings: identical records compare equal");
	}
}

}  // namespace

int main() {
	loadEmptyBadgeProfile();

	testDocument();
	testBestiaryAndCatalog();
	testBadges();
	testGamesInProgressAndBones();
	testRegistryAndBundleRoundTrips();

	if (g_failures == 0) {
		std::printf("test_wave33_meta_journal: all %d checks passed\n",
		            g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave33_meta_journal: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
