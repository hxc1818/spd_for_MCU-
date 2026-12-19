// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// BlobImmunity (SPN v4.0.3), implementation. BlobImmunity.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/BlobImmunity.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blizzard.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/ConfusionGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/CorrosiveGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Electricity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Freezing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Inferno.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/ParalyticGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Regrowth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/SmokeScreen.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/StenchGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/StormCloud.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/ToxicGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/VaultFlameTraps.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Web.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Tengu.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/MagicalFireRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.BlobImmunity";

// The dotted names Blob's own javaClassName() answers. Kept file-local like
// every port's kName.
const char* const kBlizzard =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blizzard";
const char* const kConfusionGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ConfusionGas";
const char* const kCorrosiveGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.CorrosiveGas";
const char* const kElectricity =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Electricity";
const char* const kFire =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";
const char* const kFreezing =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Freezing";
const char* const kInferno =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Inferno";
const char* const kParalyticGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ParalyticGas";
const char* const kRegrowth =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Regrowth";
const char* const kSmokeScreen =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.SmokeScreen";
const char* const kStenchGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.StenchGas";
const char* const kStormCloud =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.StormCloud";
const char* const kToxicGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas";
const char* const kWeb =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Web";
const char* const kEternalFire =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"MagicalFireRoom$EternalFire";
const char* const kFireBlob =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu$FireAbility$"
	"FireBlob";
const char* const kVaultFlameTraps =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.VaultFlameTraps";

// Linker anchors. The immunity list names these Blobs only as dotted strings,
// so this TU references no out-of-line Blob symbol of its own; a static
// library would drop each Blob.cpp.obj and its SPD_REGISTER_CLASS initializer.
// The never-called thunks supply the missing references and the volatile
// reads in the constructor keep them (GrippingTrap.cpp kLinkCripple).
spd::Ref<blobs::Blizzard> (*volatile const kLinkBlizzard)() = []() {
	return spd::makeRef<blobs::Blizzard>();
};
spd::Ref<blobs::ConfusionGas> (*volatile const kLinkConfusionGas)() = []() {
	return spd::makeRef<blobs::ConfusionGas>();
};
spd::Ref<blobs::CorrosiveGas> (*volatile const kLinkCorrosiveGas)() = []() {
	return spd::makeRef<blobs::CorrosiveGas>();
};
spd::Ref<blobs::Electricity> (*volatile const kLinkElectricity)() = []() {
	return spd::makeRef<blobs::Electricity>();
};
spd::Ref<blobs::Fire> (*volatile const kLinkFire)() = []() {
	return spd::makeRef<blobs::Fire>();
};
spd::Ref<blobs::Freezing> (*volatile const kLinkFreezing)() = []() {
	return spd::makeRef<blobs::Freezing>();
};
spd::Ref<blobs::Inferno> (*volatile const kLinkInferno)() = []() {
	return spd::makeRef<blobs::Inferno>();
};
spd::Ref<blobs::ParalyticGas> (*volatile const kLinkParalyticGas)() = []() {
	return spd::makeRef<blobs::ParalyticGas>();
};
spd::Ref<blobs::Regrowth> (*volatile const kLinkRegrowth)() = []() {
	return spd::makeRef<blobs::Regrowth>();
};
spd::Ref<blobs::SmokeScreen> (*volatile const kLinkSmokeScreen)() = []() {
	return spd::makeRef<blobs::SmokeScreen>();
};
spd::Ref<blobs::StenchGas> (*volatile const kLinkStenchGas)() = []() {
	return spd::makeRef<blobs::StenchGas>();
};
spd::Ref<blobs::StormCloud> (*volatile const kLinkStormCloud)() = []() {
	return spd::makeRef<blobs::StormCloud>();
};
spd::Ref<blobs::ToxicGas> (*volatile const kLinkToxicGas)() = []() {
	return spd::makeRef<blobs::ToxicGas>();
};
spd::Ref<blobs::Web> (*volatile const kLinkWeb)() = []() {
	return spd::makeRef<blobs::Web>();
};
spd::Ref<levels::rooms::special::MagicalFireRoom::EternalFire> (
	*volatile const kLinkEternalFire)() = []() {
	return spd::makeRef<levels::rooms::special::MagicalFireRoom::EternalFire>();
};
spd::Ref<mobs::Tengu::FireAbility::FireBlob> (
	*volatile const kLinkFireBlob)() = []() {
	return spd::makeRef<mobs::Tengu::FireAbility::FireBlob>();
};
spd::Ref<blobs::VaultFlameTraps> (*volatile const kLinkVaultFlameTraps)() =
	[]() { return spd::makeRef<blobs::VaultFlameTraps>(); };

}  // namespace

// Java's two instance initializers (:45-47, :61-82).
BlobImmunity::BlobImmunity() {
	type = buffType::POSITIVE;

	// all harmful blobs
	immunities_.add(spd::String(kBlizzard));
	immunities_.add(spd::String(kConfusionGas));
	immunities_.add(spd::String(kCorrosiveGas));
	immunities_.add(spd::String(kElectricity));
	immunities_.add(spd::String(kFire));
	immunities_.add(spd::String(kEternalFire));
	immunities_.add(spd::String(kFreezing));
	immunities_.add(spd::String(kInferno));
	immunities_.add(spd::String(kParalyticGas));
	immunities_.add(spd::String(kRegrowth));
	immunities_.add(spd::String(kSmokeScreen));
	immunities_.add(spd::String(kStenchGas));
	immunities_.add(spd::String(kStormCloud));
	immunities_.add(spd::String(kToxicGas));
	immunities_.add(spd::String(kWeb));

	immunities_.add(spd::String(kFireBlob));

	immunities_.add(spd::String(kVaultFlameTraps));

	// Linker anchors, not calls: see kLinkBlizzard.
	(void)kLinkBlizzard;
	(void)kLinkConfusionGas;
	(void)kLinkCorrosiveGas;
	(void)kLinkElectricity;
	(void)kLinkFire;
	(void)kLinkFreezing;
	(void)kLinkInferno;
	(void)kLinkParalyticGas;
	(void)kLinkRegrowth;
	(void)kLinkSmokeScreen;
	(void)kLinkStenchGas;
	(void)kLinkStormCloud;
	(void)kLinkToxicGas;
	(void)kLinkWeb;
	(void)kLinkEternalFire;
	(void)kLinkFireBlob;
	(void)kLinkVaultFlameTraps;
}

// Java (:51-54).
int32_t BlobImmunity::icon() {
	return ui::BuffIndicator::IMMUNITY;
}

// Java (:56-59).
float BlobImmunity::iconFadePercent() {
	return spd::Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

// Java: Buff.immunities() (:63-65), inherited by BlobImmunity. A fresh copy,
// exactly like Java's `new HashSet<>(immunities)`.
spd::ArrayList<spd::String> BlobImmunity::immunities() const {
	return actors::buffs::Buff::immunities();
}

const char* BlobImmunity::javaClassName() const {
	return kName;
}

bool BlobImmunity::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* BlobImmunity::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.BlobImmunity",
	BlobImmunity);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
