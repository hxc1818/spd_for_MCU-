// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.journal.Bestiary
// (SPN v4.0.3). See Bestiary.h for the scope and the representation decisions.
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Bestiary.h"

#include <cstring>
#include <initializer_list>
#include <limits>
#include <memory>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Journal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace journal {

namespace {

const char* const kBestiaryName =
	"com.shatteredpixel.shatteredpixeldungeon.journal.Bestiary";
const messages::MessageClass kMessageClass = {kBestiaryName, nullptr};

const char* const BESTIARY_CLASSES = "bestiary_classes";
const char* const BESTIARY_SEEN = "bestiary_seen";
const char* const BESTIARY_ENCOUNTERS = "bestiary_encounters";

constexpr int32_t INT_MAX_VALUE = std::numeric_limits<int32_t>::max();

}  // namespace

const std::array<Bestiary::Type, Bestiary::COUNT>& Bestiary::values() {
	static const std::array<Type, COUNT> kValues = {
		Type::REGIONAL,  Type::BOSSES, Type::UNIVERSAL, Type::RARE,
		Type::QUEST,     Type::NEUTRAL, Type::ALLY,     Type::TRAP,
		Type::PLANT,
	};
	return kValues;
}

const char* Bestiary::typeName(Type cat) {
	static const char* const kNames[COUNT] = {
		"REGIONAL", "BOSSES", "UNIVERSAL", "RARE", "QUEST",
		"NEUTRAL",  "ALLY",   "TRAP",      "PLANT",
	};
	return kNames[static_cast<int32_t>(cat)];
}

Bestiary::Type Bestiary::typeValueOf(const char* name) {
	for (Type cat : values()) {
		if (std::strcmp(typeName(cat), name) == 0) return cat;
	}
	spd::throwJavaException("IllegalArgumentException",
	                        "Bestiary.valueOf(%s): no such constant",
	                        name != nullptr ? name : "null");
}

// ---------------------------------------------------------------------------
// The per-category tables (Java's static initialiser :219-268).
//
// REPRESENTATION: every Java Class entry is the JVM binary name; see the
// header note. The table is built on first use so it never depends on
// static-initialisation order across translation units.
// ---------------------------------------------------------------------------

Bestiary::Info& Bestiary::info(Type cat) {
	static std::array<Info, COUNT> table = [] {
		std::array<Info, COUNT> t;
		auto addEntities = [&t](Type c,
		                        std::initializer_list<const char*> names) {
			Info& cat = t[static_cast<int32_t>(c)];
			for (const char* name : names) {
				const std::string key(name);
				if (cat.seen.containsKey(key)) continue;
				cat.seen.put(key, false);
				cat.encounterCount.put(key, 0);
			}
		};
		(void)addEntities;
				addEntities(Type::REGIONAL, {
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Rat", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Snake", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Gnoll",
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Swarm", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Crab", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Slime",
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Skeleton", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Thief", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM100",
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Guard", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Necromancer", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Bat",
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Brute", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Shaman$RedShaman", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Shaman$BlueShaman",
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Shaman$PurpleShaman", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Spinner", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM200",
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Ghoul", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental$FireElemental", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental$FrostElemental",
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental$ShockElemental", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Warlock", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Monk",
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Golem", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.RipperDemon", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DemonSpawner",
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Succubus", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Eye", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Scorpio",
		});
		addEntities(Type::BOSSES, {
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Goo", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Pylon",
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM300", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogDzewa$Larva",
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$BurningFist", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$SoiledFist", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$RottingFist",
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$RustedFist", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$BrightFist", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$DarkFist",
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogDzewa",
		});
		addEntities(Type::UNIVERSAL, {
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Wraith", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Piranha", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mimic",
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GoldenMimic", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.EbonyMimic", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Statue",
			"com.shatteredpixel.shatteredpixeldungeon.levels.traps.GuardianTrap$Guardian", "com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.SentryRoom$Sentry",
		});
		addEntities(Type::RARE, {
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Albino", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollExile", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.HermitCrab",
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CausticSlime", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Bandit", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.SpectralNecromancer",
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.ArmoredBrute", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM201", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental$ChaosElemental",
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Senior", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Acidic", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.TormentedSpirit",
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.PhantomPiranha", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalMimic", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.ArmoredStatue",
		});
		addEntities(Type::QUEST, {
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.FetidRat", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollTrickster", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GreatCrab",
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental$NewbornFireElemental", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.RotLasher", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.RotHeart",
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalWisp", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalGuardian", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalSpire",
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollGuard", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollSapper", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollGeomancer",
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault.VaultSkeleton", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault.VaultDM100", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault.VaultShaman",
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault.VaultDM200", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.VaultSentry", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.VaultLaser",
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault.VaultBossElemental",
		});
		addEntities(Type::NEUTRAL, {
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Ghost", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.RatKing", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Shopkeeper",
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Wandmaker", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Blacksmith", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Imp",
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Sheep", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Bee",
		});
		addEntities(Type::ALLY, {
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.MirrorImage", "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.PrismaticImage", "com.shatteredpixel.shatteredpixeldungeon.items.artifacts.DriedRose$GhostHero",
			"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfWarding$Ward", "com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfWarding$Ward$WardSentry", "com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfLivingEarth$EarthGuardian",
			"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.rogue.ShadowClone$ShadowAlly", "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.rogue.SmokeBomb$NinjaLog", "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.huntress.SpiritHawk$HawkAlly",
			"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric.PowerOfMany$LightAlly",
		});
		addEntities(Type::TRAP, {
			"com.shatteredpixel.shatteredpixeldungeon.levels.traps.WornDartTrap", "com.shatteredpixel.shatteredpixeldungeon.levels.traps.PoisonDartTrap", "com.shatteredpixel.shatteredpixeldungeon.levels.traps.DisintegrationTrap",
			"com.shatteredpixel.shatteredpixeldungeon.levels.traps.GatewayTrap", "com.shatteredpixel.shatteredpixeldungeon.levels.traps.ChillingTrap", "com.shatteredpixel.shatteredpixeldungeon.levels.traps.BurningTrap",
			"com.shatteredpixel.shatteredpixeldungeon.levels.traps.ShockingTrap", "com.shatteredpixel.shatteredpixeldungeon.levels.traps.AlarmTrap", "com.shatteredpixel.shatteredpixeldungeon.levels.traps.GrippingTrap",
			"com.shatteredpixel.shatteredpixeldungeon.levels.traps.TeleportationTrap", "com.shatteredpixel.shatteredpixeldungeon.levels.traps.OozeTrap", "com.shatteredpixel.shatteredpixeldungeon.levels.traps.FrostTrap",
			"com.shatteredpixel.shatteredpixeldungeon.levels.traps.BlazingTrap", "com.shatteredpixel.shatteredpixeldungeon.levels.traps.StormTrap", "com.shatteredpixel.shatteredpixeldungeon.levels.traps.GuardianTrap",
			"com.shatteredpixel.shatteredpixeldungeon.levels.traps.FlashingTrap", "com.shatteredpixel.shatteredpixeldungeon.levels.traps.WarpingTrap", "com.shatteredpixel.shatteredpixeldungeon.levels.traps.ConfusionTrap",
			"com.shatteredpixel.shatteredpixeldungeon.levels.traps.ToxicTrap", "com.shatteredpixel.shatteredpixeldungeon.levels.traps.CorrosionTrap", "com.shatteredpixel.shatteredpixeldungeon.levels.traps.FlockTrap",
			"com.shatteredpixel.shatteredpixeldungeon.levels.traps.SummoningTrap", "com.shatteredpixel.shatteredpixeldungeon.levels.traps.WeakeningTrap", "com.shatteredpixel.shatteredpixeldungeon.levels.traps.CursingTrap",
			"com.shatteredpixel.shatteredpixeldungeon.levels.traps.GeyserTrap", "com.shatteredpixel.shatteredpixeldungeon.levels.traps.ExplosiveTrap", "com.shatteredpixel.shatteredpixeldungeon.levels.traps.RockfallTrap",
			"com.shatteredpixel.shatteredpixeldungeon.levels.traps.PitfallTrap", "com.shatteredpixel.shatteredpixeldungeon.levels.traps.DistortionTrap", "com.shatteredpixel.shatteredpixeldungeon.levels.traps.DisarmingTrap",
			"com.shatteredpixel.shatteredpixeldungeon.levels.traps.GrimTrap",
		});
		addEntities(Type::PLANT, {
			"com.shatteredpixel.shatteredpixeldungeon.plants.Rotberry", "com.shatteredpixel.shatteredpixeldungeon.plants.Sungrass", "com.shatteredpixel.shatteredpixeldungeon.plants.Fadeleaf",
			"com.shatteredpixel.shatteredpixeldungeon.plants.Icecap", "com.shatteredpixel.shatteredpixeldungeon.plants.Firebloom", "com.shatteredpixel.shatteredpixeldungeon.plants.Sorrowmoss",
			"com.shatteredpixel.shatteredpixeldungeon.plants.Swiftthistle", "com.shatteredpixel.shatteredpixeldungeon.plants.Blindweed", "com.shatteredpixel.shatteredpixeldungeon.plants.Stormvine",
			"com.shatteredpixel.shatteredpixeldungeon.plants.Earthroot", "com.shatteredpixel.shatteredpixeldungeon.plants.Mageroyal", "com.shatteredpixel.shatteredpixeldungeon.plants.Starflower",
			"com.shatteredpixel.shatteredpixeldungeon.plants.BlandfruitBush", "com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfRegrowth$Dewcatcher", "com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfRegrowth$Seedpod",
			"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfRegrowth$Lotus",
		});
		return t;
	}();
	return table[static_cast<int32_t>(cat)];
}

// ---------------------------------------------------------------------------
// classConversions (:271-294). Keyed by binary name; values are the
// canonical bestiary entry.
// ---------------------------------------------------------------------------

const spd::HashMap<std::string, std::string>& Bestiary::classConversions() {
	static const spd::HashMap<std::string, std::string> table = {
		{"com.shatteredpixel.shatteredpixeldungeon.items.quest.CorpseDust$"
		 "DustWraith",
		 "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Wraith"},

		{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Necromancer$"
		 "NecroSkeleton",
		 "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Skeleton"},

		{"com.shatteredpixel.shatteredpixeldungeon.levels.traps.TenguDartTrap",
		 "com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		 "PoisonDartTrap"},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		 "GnollRockfallTrap",
		 "com.shatteredpixel.shatteredpixeldungeon.levels.traps."
		 "RockfallTrap"},

		{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
		 "VaultGhoul",
		 "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Ghoul"},
		{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
		 "VaultElemental$Fire",
		 "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental$"
		 "FireElemental"},
		{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
		 "VaultElemental$Frost",
		 "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental$"
		 "FrostElemental"},
		{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
		 "VaultElemental$Shock",
		 "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental$"
		 "ShockElemental"},
		{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
		 "VaultGolem",
		 "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Golem"},

		{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$"
		 "DKGhoul",
		 "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Ghoul"},
		{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$"
		 "DKWarlock",
		 "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Warlock"},
		{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$"
		 "DKMonk",
		 "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Monk"},
		{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$"
		 "DKGolem",
		 "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Golem"},

		{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogDzewa$"
		 "YogRipper",
		 "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.RipperDemon"},
		{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogDzewa$"
		 "YogEye",
		 "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Eye"},
		{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogDzewa$"
		 "YogScorpio",
		 "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Scorpio"},
	};
	return table;
}

const char* Bestiary::convert(const char* className) {
	const std::string* found =
		classConversions().find(std::string(className));
	return found != nullptr ? found->c_str() : className;
}

// ---------------------------------------------------------------------------
// Queries
// ---------------------------------------------------------------------------

spd::ArrayList<const spd::Class*> Bestiary::entities(Type cat) {
	spd::ArrayList<const spd::Class*> out;
	for (const spd::String& name : info(cat).seen.keySet()) {
		const spd::Class* cls = spd::findClass(name.c_str());
		// A name not in the registry cannot be handed out as a Class; in a
		// complete build every table entry is a registered Bundlable.
		if (cls != nullptr) out.add(cls);
	}
	return out;
}

spd::String Bestiary::title(Type cat) {
	return messages::Messages::get(&kMessageClass,
	                               spd::String(typeName(cat)) + ".title");
}

int Bestiary::totalEntities(Type cat) {
	return info(cat).seen.size();
}

int Bestiary::totalSeen(Type cat) {
	int seenTotal = 0;
	for (const bool entitySeen : info(cat).seen.values()) {
		if (entitySeen) seenTotal++;
	}
	return seenTotal;
}

bool Bestiary::skipCountingEncounters = false;

bool Bestiary::isSeen(const spd::Class* cls) {
	if (cls == nullptr) return false;
	const std::string name(cls->name);
	for (Type cat : values()) {
		Info& state = Bestiary::info(cat);
		if (state.seen.containsKey(name)) {
			return state.seen.get(name);
		}
	}
	return false;
}

void Bestiary::setSeen(const spd::Class* cls) {
	if (cls == nullptr) {
		spd::throwJavaException("NullPointerException", "Bestiary::setSeen");
	}
	const std::string name(convert(cls->name));
	for (Type cat : values()) {
		Info& state = Bestiary::info(cat);
		if (state.seen.containsKey(name) && !state.seen.get(name)) {
			state.seen.put(name, true);
			Journal::saveNeeded = true;
		}
	}
	Badges::validateCatalogBadges();
}

int Bestiary::encounterCount(const spd::Class* cls) {
	if (cls == nullptr) return 0;
	const std::string name(cls->name);
	for (Type cat : values()) {
		Info& state = Bestiary::info(cat);
		if (state.encounterCount.containsKey(name)) {
			return state.encounterCount.get(name);
		}
	}
	return 0;
}

void Bestiary::countEncounter(const spd::Class* cls) {
	countEncounters(cls, 1);
}

void Bestiary::countEncounters(const spd::Class* cls, int encounters) {
	if (skipCountingEncounters) return;
	if (cls == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "Bestiary::countEncounters");
	}
	const std::string name(convert(cls->name));
	for (Type cat : values()) {
		Info& state = Bestiary::info(cat);
		if (state.encounterCount.containsKey(name) &&
		    state.encounterCount.get(name) != INT_MAX_VALUE) {
			const int next = state.encounterCount.get(name) + encounters;
			state.encounterCount.put(name, next);
			// Java's overflow catch (:344-346).
			if (next < -1000000000) {
				state.encounterCount.put(name, INT_MAX_VALUE);
			}
			Journal::saveNeeded = true;
		}
	}
}

// ---------------------------------------------------------------------------
// Save/load (:352-416)
// ---------------------------------------------------------------------------

void Bestiary::store(spd::Bundle& bundle) {
	spd::ArrayList<std::string> classes;
	spd::ArrayList<bool> seen;
	spd::ArrayList<int> encounters;

	for (Type cat : values()) {
		Info& state = Bestiary::info(cat);
		for (const auto& entry : state.seen) {
			const int count = state.encounterCount.get(entry.key);
			if (entry.value || count > 0) {
				classes.add(entry.key);
				seen.add(entry.value);
				encounters.add(count);
			}
		}
	}

	// Java writes Class[] with Bundle.put, i.e. array[i].getName() -- bare
	// names. Class views with a null factory are enough for putClassArray.
	std::vector<spd::Class> views(static_cast<size_t>(classes.size()));
	std::vector<const spd::Class*> ptrs(static_cast<size_t>(classes.size()));
	for (int i = 0; i < classes.size(); i++) {
		views[static_cast<size_t>(i)].name = classes.get(i).c_str();
		views[static_cast<size_t>(i)].factory = nullptr;
		ptrs[static_cast<size_t>(i)] = &views[static_cast<size_t>(i)];
	}
	bundle.putClassArray(BESTIARY_CLASSES, ptrs.data(), ptrs.size());

	std::vector<bool> seenVec;
	seenVec.reserve(static_cast<size_t>(seen.size()));
	for (bool b : seen) seenVec.push_back(b);
	std::unique_ptr<bool[]> seenArr(new bool[seenVec.size()]);
	for (size_t i = 0; i < seenVec.size(); i++) seenArr[i] = seenVec[i];
	bundle.putBooleanArray(BESTIARY_SEEN, seenArr.get(), seenVec.size());

	std::vector<int> encounterVec;
	encounterVec.reserve(static_cast<size_t>(encounters.size()));
	for (int v : encounters) encounterVec.push_back(v);
	bundle.putIntArray(BESTIARY_ENCOUNTERS, encounterVec);
}

void Bestiary::restore(spd::Bundle& bundle) {
	if (!bundle.contains(BESTIARY_CLASSES) ||
	    !bundle.contains(BESTIARY_SEEN) ||
	    !bundle.contains(BESTIARY_ENCOUNTERS)) {
		return;
	}
	const std::vector<spd::Class*> classes =
		bundle.getClassArray(BESTIARY_CLASSES);
	const std::vector<bool> seen = bundle.getBooleanArray(BESTIARY_SEEN);
	const std::vector<int> encounters = bundle.getIntArray(BESTIARY_ENCOUNTERS);

	for (size_t i = 0; i < classes.size(); i++) {
		// Java would throw an ArrayIndexOutOfBoundsException here.
		if (i >= seen.size() || i >= encounters.size()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"Bestiary::restore: seen/encounters shorter than classes");
		}
		if (classes[i] == nullptr) continue;
		const std::string name(classes[i]->name);
		for (Type cat : values()) {
			Info& state = Bestiary::info(cat);
			if (state.seen.containsKey(name)) {
				state.seen.put(name, seen[i]);
				state.encounterCount.put(name, encounters[i]);
			}
		}
	}
}

void Bestiary::unload() {
	for (Type cat : values()) {
		Info& state = Bestiary::info(cat);
		const spd::ArrayList<std::string> names = state.seen.keySet();
		for (const std::string& name : names) {
			state.seen.put(name, false);
			state.encounterCount.put(name, 0);
		}
	}
}

}  // namespace journal
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
