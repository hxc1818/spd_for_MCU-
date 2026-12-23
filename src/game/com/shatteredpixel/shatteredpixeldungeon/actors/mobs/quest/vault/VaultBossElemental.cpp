// SPD-MCU -- port of ...quest.vault.VaultBossElemental. See the .h for the
// scope, the seams and the C++ shadows.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/quest/vault/VaultBossElemental.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Chill.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Frost.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Paralysis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/PinCushion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Lightning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/MagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/FlameParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/SparkParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KindOfWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/AntiMagic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/RegularLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/ConeAOE.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/VaultBossElementalSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/utils/GameMath.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {
namespace quest {
namespace vault {

using spd::game::com::watabou::utils::GameMath;
using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::PointF;
using spd::game::com::watabou::utils::Random;

namespace {

// The JVM binary name of the boss and of every nested class ('$', not '.').
const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
	"VaultBossElemental";
const char* const kPinCushionRemoverName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
	"VaultBossElemental$PinCushionRemover";
const char* const kFireWallName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
	"VaultBossElemental$FireWall";
const char* const kFrostResistName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
	"VaultBossElemental$FrostResist";
const char* const kFrostConeName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
	"VaultBossElemental$FrostCone";
const char* const kFrostVortexName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
	"VaultBossElemental$FrostVortex";
const char* const kShockResistName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
	"VaultBossElemental$ShockResist";
const char* const kLightningChaseName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
	"VaultBossElemental$LightningChase";

// The buffs and blobs this class names through the -fno-rtti registry
// (Buff.h's rule: a Class becomes its dotted Java name).
const char* const kBurningName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
const char* const kChillName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Chill";
const char* const kFrostName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Frost";
const char* const kParalysisName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis";
const char* const kPinCushionName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.PinCushion";
const char* const kFireBlobName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";

// Java's `src instanceof ...` / `effect == ...` class tokens that have no C++
// class hierarchy reachable here. The exact-name compare is the port's
// -fno-rtti form (Buff.h).
const char* const kWandName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kClericSpellName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.ClericSpell";
const char* const kWandOfLightningName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfLightning";
const char* const kMissileWeaponName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"MissileWeapon";
const char* const kMeleeWeaponName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"MeleeWeapon";
// new Shocking() / new Electricity() are only class tokens for
// Char::DamageSource; neither instance is ever used.
const char* const kShockingName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Shocking";
const char* const kElectricityName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Electricity";

// Save keys, Java's verbatim.
const char* const FORM = "elemental_form";
const char* const ENV_ATK_COOLDOWN = "env_atk_cooldown";
const char* const SP_ATK_COOLDOWN = "sp_atk_cooldown";
const char* const SP_TARGET_CELL = "sp_target_cell";
const char* const LAST_ENEMY_POS = "last_enemy_pos";
const char* const LIGHTNING_OFS = "lightning_ofs";

const char* const WALL_CELLS = "cells";
const char* const WALL_DIRECTION = "direction";
const char* const WALL_LEFT = "left";

const char* const CONE_START_POS = "start_pos";
const char* const CONE_CELLS = "cells";
const char* const CONE_DISTANCE = "distance";

const char* const VORTEX_TARGET_CELL = "target_cell";
const char* const VORTEX_DISTANCE = "distance";
const char* const VORTEX_FULL = "full_vortex";
const char* const VORTEX_ALT_DIR = "alt_direction";

const char* const CHASE_DIRECTION = "direction";
const char* const CHASE_CUR_CELL = "cur_cell";
const char* const CHASE_MID_CELL = "mid_cell";
const char* const CHASE_END_CELL = "end_cell";

// Java's enum constant names, declaration order (Bundle.getEnum falls back to
// the first, exactly like Java).
const char* const kElementalFormNames[] = {"FIRE", "FROST", "SHOCK",
                                           "UNSTABLE"};

// Messages.get(this, ...) chain: Object -> Actor -> Char -> Mob ->
// VaultBossElemental.
const messages::MessageClass kMsgObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kMsgActorClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kMsgObjectClass};
const messages::MessageClass kMsgCharClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Char", &kMsgActorClass};
const messages::MessageClass kMsgMobClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mob",
	&kMsgCharClass};
const messages::MessageClass kVaultBossMessageClass{kName, &kMsgMobClass};

// Linker anchors, not calls: a static library drops a TU nothing references,
// and these buff/blob classes are only named at runtime through the registry.
spd::Ref<buffs::Burning> (*volatile const kLinkBurning)() = []() {
	return spd::makeRef<buffs::Burning>();
};
spd::Ref<buffs::Chill> (*volatile const kLinkChill)() = []() {
	return spd::makeRef<buffs::Chill>();
};
spd::Ref<buffs::Frost> (*volatile const kLinkFrost)() = []() {
	return spd::makeRef<buffs::Frost>();
};
spd::Ref<buffs::Paralysis> (*volatile const kLinkParalysis)() = []() {
	return spd::makeRef<buffs::Paralysis>();
};
spd::Ref<buffs::PinCushion> (*volatile const kLinkPinCushion)() = []() {
	return spd::makeRef<buffs::PinCushion>();
};
spd::Ref<blobs::Fire> (*volatile const kLinkFire)() = []() {
	return spd::makeRef<blobs::Fire>();
};

// Loud refusal for a dependency that has no port yet. Same policy as the
// registry's unportedClass(): a silent skip would drop gameplay state.
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// Buff::affect takes a Ref<Char> because Char is Ref-owned. A null char is
// Java's null target (the factory refuses it with a NullPointerException); a
// char without a shared owner cannot yield a Ref, so refuse first -- the
// Elemental.cpp convention.
spd::Ref<Char> refOf(Char* ch, const char* what) {
	if (ch == nullptr) {
		return spd::Ref<Char>();
	}
	if (ch->weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: %s has no shared owner, so Buff::affect cannot take a "
			"Ref<Char>",
			what, ch->javaClassName());
	}
	return ch->shared_from_this();
}

// Dungeon.level for Java's direct dereference. Named levelOrThrow, never
// requireLevel: Mob's private requireLevel() would hide a same-named helper.
levels::Level& levelOrThrow(const char* what) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", what);
	}
	return *Dungeon::level;
}

// Java reads Dungeon.hero directly in this class (cooldown, pos, interrupt,
// belongings). A missing hero is Java's NullPointerException.
hero::Hero& heroOrThrow(const char* what) {
	if (!Dungeon::hero) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.hero is null", what);
	}
	return *Dungeon::hero;
}

// Java indexes the level arrays unchecked; out of range is
// ArrayIndexOutOfBoundsException, never undefined behaviour.
bool flagAt(const spd::game::com::watabou::utils::BoolArray& flags,
            int32_t cell, const char* what) {
	if (cell < 0 || static_cast<size_t>(cell) >= flags.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: cell %d outside [0, %d)",
			what, cell, static_cast<int>(flags.size()));
	}
	return flags[static_cast<size_t>(cell)] != 0;
}

// Statistics.questScores is Java's int[5]; the vector may not be sized yet.
void questScorePenalty(int32_t index, int32_t amount) {
	if (Statistics::questScores.size() <= static_cast<size_t>(index)) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"questScores has no index %d (VaultBossElemental.java)",
			index);
	}
	Statistics::questScores[static_cast<size_t>(index)] -= amount;
}

// Java's `ch == Dungeon.hero` identity test. Dungeon.hero is the real reference
// (heroChar() may be a test stand-in, so comparisons use the field Java reads).
bool isHero(const Char* ch) {
	return ch != nullptr && Dungeon::hero != nullptr &&
	       ch == Dungeon::hero.get();
}

// Java's boolean hero test for a damage source: `src == Dungeon.hero`.
bool isHeroSource(const Char::DamageSource& src) {
	return src.character != nullptr && isHero(src.character);
}

// Dungeon.hero.belongings.attackingWeapon() instanceof MissileWeapon.
// Java dereferences the hero here; the call sites only reach it when
// src == Dungeon.hero, which implies the hero exists.
bool heroAttackingMissile() {
	hero::Hero& hero = heroOrThrow("VaultBossElemental");
	const spd::Ref<items::KindOfWeapon> wep = hero.belongings.attackingWeapon();
	return wep != nullptr && wep->isInstanceOf(kMissileWeaponName);
}

// Java's Class object always exists; a missing registry entry means this
// port's registration was dropped, never a game state.
const spd::Class* classNamed(const char* name, const char* what) {
	const spd::Class* const cls = spd::findClass(name);
	if (cls == nullptr) {
		spd::throwJavaException("IllegalStateException",
		                        "%s: %s is not registered", what, name);
	}
	return cls;
}

std::vector<int> toIntVector(const std::vector<int32_t>& values) {
	return std::vector<int>(values.begin(), values.end());
}

std::vector<int32_t> toInt32Vector(const std::vector<int>& values) {
	return std::vector<int32_t>(values.begin(), values.end());
}

void addAll(spd::HashSet<int32_t>& dst, const spd::HashSet<int32_t>& src) {
	for (const int32_t value : src) {
		dst.add(value);
	}
}

// ((RegularLevel)Dungeon.level).room(pos).center() -- Java's cast NPEs/CCEs
// on a wrong level and the Room dereference NPEs on a cell outside a room.
Point vaultRoomCenter(int32_t at, const char* what) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", what);
	}
	levels::RegularLevel* const regular = Dungeon::level->asRegularLevel();
	if (regular == nullptr) {
		spd::throwJavaException(
			"ClassCastException",
			"%s: Dungeon.level is not a RegularLevel (VaultLevel extends "
			"CityLevel extends RegularLevel in Java)",
			what);
	}
	const spd::Ref<levels::rooms::Room> room = regular->room(at);
	if (room == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: no room contains cell %d", what, at);
	}
	return room->center();
}

}  // namespace

// ---------------------------------------------------------------------------
// Construction and stats (:83-135).
// ---------------------------------------------------------------------------

// Java's instance initializer (:83-91) and constructor (:93-97), in Java's
// order: the field initializers that draw from Random (:146-147) run before
// the constructor body's form roll.
VaultBossElemental::VaultBossElemental() {
	HP = HT = 600;
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites."
		"VaultBossElementalSprite";

	EXP = 30;
	defenseSkill_ = 20;

	properties_.add(Char::Property::BOSS);

	// form = null and formChances = {2, 2, 2} are field defaults; the two
	// cooldown draws are Java's field initializers, in textual order.
	envAttackCooldown = Random::NormalIntRange(10, 15);
	spAttackCooldown = Random::NormalIntRange(6, 10);

	form = static_cast<ElementalForm>(Random::Int(3));
	--formChances[static_cast<int>(*form)];
}

const char* VaultBossElemental::javaClassName() const {
	return kName;
}

// Java: if (form == ElementalForm.FROST) return NormalIntRange(15, 20);
//       else return NormalIntRange(20, 25); (:100-107)
int32_t VaultBossElemental::damageRoll() {
	if (form == ElementalForm::FROST) {
		return Random::NormalIntRange(15, 20);
	}
	return Random::NormalIntRange(20, 25);
}

// Java: return 28; (:109-112)
int32_t VaultBossElemental::attackSkill(Char* target) {
	(void)target;
	return 28;
}

// Java: return super.drRoll() + Random.NormalIntRange(0, 10); (:114-117)
// Sequenced explicitly: both calls draw from Random and C++ does not order the
// operands of `+`, while Java evaluates left to right. Mob does not override
// drRoll, so super.drRoll() is Char's.
int32_t VaultBossElemental::drRoll() {
	const int32_t base = Char::drRoll();
	return base + Random::NormalIntRange(0, 10);
}

// Java (:119-135), the three-way branch in Java's order. Hero is the only
// subclass of itself, so asHero() is Java's instanceof + cast.
int32_t VaultBossElemental::defenseSkill(Char* enemy) {
	hero::Hero* const h = enemy != nullptr ? enemy->asHero() : nullptr;

	if (form == ElementalForm::FIRE && h != nullptr) {
		const spd::Ref<items::KindOfWeapon> wep =
			h->belongings.attackingWeapon();
		if (wep != nullptr && wep->isInstanceOf(kMissileWeaponName)) {
			levels::Level& level =
				levelOrThrow("VaultBossElemental::defenseSkill");
			if (!level.adjacent(pos, enemy->pos)) {
				// always gets hit by a thrown weapon attack when not adjacent
				return 0;
			}
		}
	} else if (form == ElementalForm::FROST && h != nullptr) {
		const spd::Ref<items::KindOfWeapon> wep =
			h->belongings.attackingWeapon();
		if (wep != nullptr && wep->isInstanceOf(kMeleeWeaponName)) {
			// halved evasion in frost form vs. melee attacks
			return Mob::defenseSkill(enemy) / 2;
		}
	}
	return Mob::defenseSkill(enemy);
}

// ---------------------------------------------------------------------------
// Forms (:152-216).
// ---------------------------------------------------------------------------

// Java (:152-159). Random.chances over the three-element array; Java's
// values()[-1] on an exhausted array is an ArrayIndexOutOfBoundsException.
void VaultBossElemental::changeForm() {
	ElementalForm newForm = ElementalForm::FIRE;
	do {
		const int32_t index = Random::chances(formChances, 3);
		if (index < 0) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"VaultBossElemental::changeForm(): Random.chances returned "
				"-1 (all form chances exhausted), Java's values()[-1]");
		}
		newForm = static_cast<ElementalForm>(index);
	} while (form.has_value() && newForm == *form);
	--formChances[static_cast<int>(newForm)];
	setElementalForm(newForm);
}

// Java: public ElementalForm curForm() (:161-163) -- the field may be null.
std::optional<VaultBossElemental::ElementalForm> VaultBossElemental::curForm()
	const {
	return form;
}

// Java (:165-210). PORTED: the PinCushionRemover affect and its
// preferGrouping flag (read from the OLD form, before the assignment), the
// form assignment, the Chill/Frost or Burning detach, the sp-attack reset,
// the halved environment cooldown and the weakAnnounced reset.
// SKIPPED (documented): the sprite flip/updateForm/emitter bursts and the
// Samples (the sprite package and audio are unported; a non-null sprite
// refuses), AttackIndicator.target() (unported UI) and BossHealthBar
// (stand-in field bossBarAssigned).
void VaultBossElemental::setElementalForm(ElementalForm newForm) {
	// always remove pincushion as we're either leaving or entering frost form
	const spd::Ref<PinCushionRemover> remover =
		buffs::Buff::affect<PinCushionRemover>(
			refOf(this, "VaultBossElemental::setElementalForm"),
			kPinCushionRemoverName);
	remover->preferGrouping =
		form.has_value() && *form == ElementalForm::FIRE;

	form = newForm;

	// Java: boolean wasTurned = sprite.flipHorizontal; ... the updateForm and
	// emitter bursts ... sprite.flipHorizontal = wasTurned; (:170-196, :207)
	if (static_cast<Char&>(*this).sprite != nullptr) {
		sprites::CharSprite& sprite = *static_cast<Char&>(*this).sprite;
		const bool wasTurned = sprite.flipHorizontal;

		static_cast<sprites::VaultBossElementalSprite*>(&sprite)->updateForm();
		// Java: AttackIndicator.target(this); -- unported UI.

		watabou::noosa::particles::Emitter* const emitter = sprite.emitter();
		if (*form == ElementalForm::FIRE) {
			// Java: e.burst(FlameParticle.FACTORY, 50);
			//       Sample.INSTANCE.play(Assets.Sounds.BURNING, 2f);
			if (emitter != nullptr) {
				emitter->burst(effects::particles::FlameParticle::FACTORY, 50);
			}
			watabou::noosa::Sample::instance().play(Assets::Sounds::BURNING,
			                                       2.0f);
		} else if (*form == ElementalForm::FROST) {
			// Java: e.burst(MagicMissile.MagicParticle.FACTORY, 50);
			//       Sample.INSTANCE.play(Assets.Sounds.GAS, 2f);
			if (emitter != nullptr) {
				emitter->burst(effects::MagicMissile::MagicParticle::FACTORY,
				               50);
			}
			watabou::noosa::Sample::instance().play(Assets::Sounds::GAS, 2.0f);
		} else if (*form == ElementalForm::SHOCK) {
			// Java: e.burst(SparkParticle.FACTORY, 50);
			//       Sample.INSTANCE.play(Assets.Sounds.LIGHTNING, 2f);
			if (emitter != nullptr) {
				emitter->burst(
					effects::particles::SparkParticle::FACTORY, 50);
			}
			watabou::noosa::Sample::instance().play(
				Assets::Sounds::LIGHTNING, 2.0f);
		}

		sprite.flipHorizontal = wasTurned;
	}

	if (*form == ElementalForm::FIRE) {
		// Java: for (Buff b : buffs()) if (b instanceof Chill || b instanceof
		// Frost) b.detach(); -- buffs() is a copy, so detaching is safe.
		// Linker anchors, not calls: see kLinkBurning/kLinkChill/kLinkFrost.
		(void)kLinkBurning;
		(void)kLinkChill;
		(void)kLinkFrost;
		for (const spd::Ref<buffs::Buff>& b : buffs()) {
			if (b->isInstanceOf(kChillName) || b->isInstanceOf(kFrostName)) {
				b->detach();
			}
		}
	} else if (*form == ElementalForm::FROST) {
		for (const spd::Ref<buffs::Buff>& b : buffs()) {
			if (b->isInstanceOf(kBurningName)) {
				b->detach();
			}
		}
	}

	// don't want to follow through now that form changed, so force a new sp
	// attack instead
	if (spTargetCell != -1) {
		spTargetCell = -1;
		spAttackCooldown = 0;
	}

	// significantly reduce environment attack cooldown
	envAttackCooldown /= 2;

	// Java: BossHealthBar.assignBoss(this, true); -- unported UI, stand-in.
	bossBarAssigned = true;
	weakAnnounced = false;
}

// Java: @Override public void aggro(Char ch) (:212-216).
// C++ SHADOW: Mob::aggro is non-virtual in the frozen base, so base-class AI
// code binds Mob's version and never reaches this. Documented in the header.
void VaultBossElemental::aggro(Char* ch) {
	Mob::aggro(ch);
	enemySeen = true;  // to prevent opening surprise attack
}

// ---------------------------------------------------------------------------
// The turn (:218-319).
// ---------------------------------------------------------------------------

// Java (:218-294).
bool VaultBossElemental::act() {
	// i.e. right after loading a save
	if (enemy == nullptr) {
		levels::Level& level = levelOrThrow("VaultBossElemental::act");
		if (fieldOfView.empty() ||
		    fieldOfView.size() != static_cast<size_t>(level.length())) {
			fieldOfView.assign(static_cast<size_t>(level.length()), 0);
			level.updateFieldOfView(*this, fieldOfView);
		}
		chooseEnemy();
	}

	if (spTargetCell != -1 && paralysed == 0 && enemy != nullptr) {
		// Java: if (sprite != null && (sprite.visible || enemy.sprite.visible))
		// { sprite.zap(spTargetCell); ... return false; } else { zap(); ...
		// return true; }
		if (static_cast<Char&>(*this).sprite != nullptr &&
		    (static_cast<Char&>(*this).sprite->visible ||
		     (enemy->sprite != nullptr && enemy->sprite->visible))) {
			static_cast<sprites::VaultBossElementalSprite*>(
				static_cast<Char&>(*this).sprite)
				->zap(spTargetCell);
			lastEnemyPos = enemy->pos;
			return false;
		}
		zap();
		lastEnemyPos = enemy->pos;
		return true;
	}

	--spAttackCooldown;
	--envAttackCooldown;
	if (state == HUNTING && paralysed == 0 && enemy != nullptr) {
		if (spAttackCooldown <= 0) {
			hero::Hero& hero = heroOrThrow("VaultBossElemental::act");
			// Java evaluates attackDelay(), then the hero cooldown, then
			// 3*attackDelay() -- attackDelay() is called twice.
			const float delay = GameMath::gate(
				attackDelay(),
				static_cast<float>(static_cast<int32_t>(std::ceil(
					static_cast<double>(hero.cooldown())))),
				3.0f * attackDelay());
			spend(delay);
			if (form == ElementalForm::FIRE) {
				setupFireBall(enemy);
			} else if (form == ElementalForm::FROST) {
				setupFrostCone(enemy);
			} else if (form == ElementalForm::SHOCK) {
				setupLightningBolt(enemy);
			}
			hero.interrupt();
			lastEnemyPos = enemy->pos;
			return true;
		} else if (envAttackCooldown <= 0) {
			spend(TICK);
			if (form == ElementalForm::FIRE) {
				setupFireWall();
			} else if (form == ElementalForm::FROST) {
				setupFrostVortex();
			} else if (form == ElementalForm::SHOCK) {
				setupLightningChase();
			}
			// not an actual attack, do nothing
			// Java: sprite.operate(enemy.pos);
			if (static_cast<Char&>(*this).sprite != nullptr) {
				static_cast<Char&>(*this).sprite->operate(enemy->pos);
			}
			envAttackCooldown = Random::NormalIntRange(10, 15);
			// shock form gets faster abilities
			if (form == ElementalForm::SHOCK) {
				envAttackCooldown = static_cast<int32_t>(
					static_cast<float>(envAttackCooldown) * 0.67f);
			}

			heroOrThrow("VaultBossElemental::act").interrupt();
			lastEnemyPos = enemy->pos;
			return true;
		}
	}

	const spd::Ref<AiState> lastState = state;
	const bool result = Mob::act();

	// if state changed from wandering to hunting, we haven't acted yet, don't
	// update.
	if (!(lastState == WANDERING && state == HUNTING)) {
		if (enemy != nullptr) {
			lastEnemyPos = enemy->pos;
		} else {
			Char* const hero = Dungeon::heroChar();
			if (hero == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"VaultBossElemental::act(): Dungeon.hero is null "
					"(VaultBossElemental.java:289)");
			}
			lastEnemyPos = hero->pos;
		}
	}

	return result;
}

// Java: protected void zap() (:296-314).
void VaultBossElemental::zap() {
	spend(Actor::TICK);

	buffs::Invisibility::dispel(*this);

	if (form == ElementalForm::FIRE) {
		doFireBall(spTargetCell);
	} else if (form == ElementalForm::FROST) {
		doFrostCone(spTargetCell);
	} else if (form == ElementalForm::SHOCK) {
		doLightningBolt(spTargetCell);
	}

	spAttackCooldown = Random::NormalIntRange(6, 10);
	// shock form gets faster abilities
	if (form == ElementalForm::SHOCK) {
		spAttackCooldown = static_cast<int32_t>(
			static_cast<float>(spAttackCooldown) * 0.67f);
	}
	spTargetCell = -1;
}

// Java: public void onZapComplete() (:316-319).
void VaultBossElemental::onZapComplete() {
	zap();
	next();
}

// Java: @Override public int defenseProc(Char enemy, int damage) (:321-338).
// The shock counter-attack's damage, paralysis-free arithmetic is ported;
// the Lightning/sprite/sound block is guarded and the hero-lived/died tails
// are loud refusals (Badges, Dungeon.fail and GLog are unported).
int32_t VaultBossElemental::defenseProc(Char* enemy, int32_t damage) {
	if (enemy == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "VaultBossElemental::defenseProc(): enemy is null");
	}

	if (form == ElementalForm::SHOCK && isHero(enemy) &&
	    !heroAttackingMissile()) {
		// Java: enemy.sprite.parent.addToFront(new Lightning(
		//     sprite.center(), enemy.sprite.center(), null)); (:324)
		if (static_cast<Char&>(*this).sprite != nullptr &&
		    enemy->sprite != nullptr && enemy->sprite->parent != nullptr) {
			enemy->sprite->parent->addToFront(spd::makeRef<effects::Lightning>(
				static_cast<Char&>(*this).sprite->center(),
				enemy->sprite->center(), spd::Ref<watabou::utils::Callback>()));
		}
		enemy->damage(Random::IntRange(5, 10),
		              Char::DamageSource(kShockingName));
		// Java: Sample.INSTANCE.play(Assets.Sounds.LIGHTNING);
		watabou::noosa::Sample::instance().play(Assets::Sounds::LIGHTNING);
		scenes::PixelScene::shake(2.0f, 0.3f);
		// Java: enemy.sprite.centerEmitter().burst(SparkParticle.FACTORY, 3);
		//       enemy.sprite.flash(); (:328-329)
		if (enemy->sprite != nullptr) {
			watabou::noosa::particles::Emitter* const emitter =
				enemy->sprite->centerEmitter();
			if (emitter != nullptr) {
				emitter->burst(
					effects::particles::SparkParticle::FACTORY, 3);
			}
			enemy->sprite->flash();
		}
		if (!enemy->isAlive()) {
			// Java: Badges.validateDeathFromEnemyMagic();
			//       Dungeon.fail(this); (:330-333)
			Badges::validateDeathFromEnemyMagic();
			Dungeon::fail(spd::findClass(kName));
		} else {
			// Java: GLog.w(Messages.get(this, "shock_resist"));
			utils::GLog::w(messages::Messages::get(
				&kVaultBossMessageClass, "shock_resist"));
		}
	}

	return Mob::defenseProc(enemy, damage);
}

// ---------------------------------------------------------------------------
// Damage and death (:342-429).
// ---------------------------------------------------------------------------

// Java (:342-422).
//
// PORTED: the form resistance/weakness modifiers, the HP-bracket damage cap,
// the form change and the cooldown credits.
// SKIPPED, documented: GLog lines and Sample (text/audio only).
// REFUSED at their exact Java conditions: Dungeon.hero.belongings.charge()
// (unported), and any sprite work (none is reachable here).
void VaultBossElemental::damage(int32_t dmg, const Char::DamageSource& src) {
	// fire form is resistant to magic and weak to thrown weapons
	if (form == ElementalForm::FIRE) {
		if (items::armor::glyphs::AntiMagic::RESISTS.contains(
				spd::String(src.className))) {
			dmg /= 4;
			// prompts faster attacks, only do this if it's from the hero
			// Java: if (src instanceof Wand || src instanceof ClericSpell)
			// -- exact class-name tests under -fno-rtti: a concrete wand's
			// own name does not match the Wand base name (documented).
			if (src.isInstanceOf(kWandName) ||
			    src.isInstanceOf(kClericSpellName)) {
				// GLog.w(Messages.get(this, "fire_resist")); -- text only.
				spAttackCooldown -= 3;
				envAttackCooldown -= 5;
			}
		} else if (isHeroSource(src) && heroAttackingMissile()) {
			// GLog.p(...) is text only.
			weakAnnounced = true;
			// Sample HIT_STRONG -- audio only.
			dmg += 10;
		}
	// frost form is resistant to thrown weapons and weak to melee (only from
	// the hero though!)
	} else if (form == ElementalForm::FROST) {
		if (isHeroSource(src) && heroAttackingMissile()) {
			// GLog.w(...) is text only.
			// penalty is that the weapon sticks
			dmg /= 4;
		} else if (isHeroSource(src) && !heroAttackingMissile()) {
			// GLog.p(...) is text only.
			weakAnnounced = true;
			// Sample HIT_STRONG -- audio only.
			dmg += 10;
		}
	// shock form is resistant to melee and weak to magic
	} else if (form == ElementalForm::SHOCK) {
		if (items::armor::glyphs::AntiMagic::RESISTS.contains(
				spd::String(src.className))) {
			// GLog.p(...) is text only.
			weakAnnounced = true;
			// all wands get a little charge
			if (src.isInstanceOf(kWandName) ||
			    src.isInstanceOf(kClericSpellName)) {
				// Java: Dungeon.hero.belongings.charge(0.2f);
				// Belongings has no charge() in this port.
				unportedMethod("VaultBossElemental::damage()",
				               "Belongings::charge and the Hero's inventory "
				               "(VaultBossElemental.java:385)");
			}
			// Sample HIT_STRONG -- audio only.
			dmg += 10;
		} else if (src.character != nullptr &&
		           !(isHeroSource(src) && heroAttackingMissile())) {
			// resisted text already in defenseproc, as well as shock penalty
			// (only for the hero)
			dmg /= 4;
		}
	}

	const int32_t hpBracket = HT / 5;  // 120 HP
	const float ratio =
		static_cast<float>(HP) / static_cast<float>(hpBracket);
	const int32_t curbracket =
		spd::Math::toInt(std::ceil(static_cast<double>(ratio)));

	const int32_t preHP = HP;
	Mob::damage(dmg, src);

	const int32_t dmgTaken = preHP - HP;
	if (dmgTaken > 0) {
		// Java: int -= float -- the arithmetic happens in float, then the
		// compound assignment narrows back to int (truncation toward zero).
		envAttackCooldown = spd::Math::toInt(
			static_cast<float>(envAttackCooldown) -
			static_cast<float>(dmgTaken) / 24.0f);
		spAttackCooldown = spd::Math::toInt(
			static_cast<float>(spAttackCooldown) -
			static_cast<float>(dmgTaken) / 12.0f);
	}

	if (HP <= (curbracket - 1) * hpBracket) {
		if (isAlive()) {
			// cannot be hit through multiple brackets at a time
			HP = spd::Math::max(HP, (curbracket - 2) * hpBracket);

			// changes forms! Java discards the roll's result and then calls
			// changeForm(), which rolls again -- both draws are kept.
			ElementalForm ignoredForm = ElementalForm::FIRE;
			do {
				ignoredForm = static_cast<ElementalForm>(Random::Int(3));
			} while (form.has_value() && ignoredForm == *form);

			changeForm();
			spend(TICK);
		}
	}
}

// Java: @Override public void die(Object cause) (:424-429).
void VaultBossElemental::die() {
	Mob::die();
	levels::Level& level = levelOrThrow("VaultBossElemental::die");
	level.unseal();
	// Java: GameScene.bossSlain(); -- the boss-slain banner and music, UI
	// only (the ported GameScene has no bossSlain).
}

// Java: @Override public CharSprite sprite() (:431-441). Java's
// changeForm() prelude is kept; super.sprite() is the port's documented
// refusal because CharSprite is unported.
actors::sprites::CharSprite* VaultBossElemental::sprite() {
	if (!form.has_value()) {
		changeForm();
	}
	return Mob::sprite();
}

// Java: @Override public boolean add(Buff buff) (:443-463).
bool VaultBossElemental::add(const spd::Ref<buffs::Buff>& buff) {
	if (buff == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "VaultBossElemental::add(): buff is null");
	}

	if (buff->isInstanceOf(kPinCushionName) &&
	    form != ElementalForm::FROST) {
		const spd::Ref<PinCushionRemover> remover =
			buffs::Buff::affect<PinCushionRemover>(
				refOf(this, "VaultBossElemental::add"),
				kPinCushionRemoverName);
		remover->preferGrouping =
			form.has_value() && *form == ElementalForm::FIRE;
	}

	bool harmful = false;
	if (form == ElementalForm::FIRE) {
		harmful = buff->isInstanceOf(kFrostName) ||
		          buff->isInstanceOf(kChillName);
	} else if (form == ElementalForm::FROST) {
		harmful = buff->isInstanceOf(kBurningName);
	}

	// damaged by these, but much less so than regular elementals
	if (harmful) {
		damage(Random::NormalIntRange(5, 10), Char::DamageSource(*buff));
		return false;
	}

	return Mob::add(buff);
}

// Java: @Override public HashSet<Property> properties() (:465-476).
// C++ SHADOW: Char::properties() is non-virtual, so Char-typed callers bind
// the base (documented in the header).
spd::HashSet<Char::Property> VaultBossElemental::properties() const {
	spd::HashSet<Char::Property> props = properties_;
	if (form == ElementalForm::FIRE) {
		props.add(Char::Property::FIERY);
	} else if (form == ElementalForm::FROST) {
		props.add(Char::Property::ICY);
	} else if (form == ElementalForm::SHOCK) {
		props.add(Char::Property::ELECTRIC);
	}
	return props;
}

// Java: @Override public float resist(Class effect) (:478-484).
// C++ SHADOW of the non-virtual Char::resist (see the header). The Class is
// the dotted Java name; the base answer is the DamageSource overload with an
// exact-name token, which is Java's Class.isInstance for a class with no
// ported subclass chain.
float VaultBossElemental::resist(const char* effectClassName) const {
	if (effectClassName == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "VaultBossElemental::resist(): effect is null");
	}
	if (form == ElementalForm::SHOCK &&
	    std::strcmp(effectClassName, kWandOfLightningName) == 0) {
		// shock form doesn't resist wand of lightning as it's a wand, and
		// wands are effective vs. shock form
		return 1.0f;
	}
	return Char::resist(Char::DamageSource(effectClassName));
}

// Java: @Override public String description() (:486-502). Mob's body is
// already the documented refusal for the mob Messages chain, so the
// desc_fire/desc_frost/desc_shock append is unreachable.
spd::String VaultBossElemental::description() {
	return Mob::description();
}

// ---------------------------------------------------------------------------
// Save (:504-539).
// ---------------------------------------------------------------------------

void VaultBossElemental::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	// Java: bundle.put(FORM, form) -- nothing for a null enum.
	if (form.has_value()) {
		bundle.putEnum(FORM, kElementalFormNames[static_cast<int>(*form)]);
	}

	bundle.putInt(ENV_ATK_COOLDOWN, envAttackCooldown);
	bundle.putInt(SP_ATK_COOLDOWN, spAttackCooldown);
	bundle.putInt(SP_TARGET_CELL, spTargetCell);

	bundle.putInt(LAST_ENEMY_POS, lastEnemyPos);
	bundle.putInt(LIGHTNING_OFS, lightningOfs);
}

void VaultBossElemental::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	// Java's Bundle.getEnum falls back to the first constant when the key is
	// missing or unknown.
	form = static_cast<ElementalForm>(
		bundle.getEnum(FORM, kElementalFormNames, 4));

	envAttackCooldown = bundle.getInt(ENV_ATK_COOLDOWN);
	spAttackCooldown = bundle.getInt(SP_ATK_COOLDOWN);
	spTargetCell = bundle.getInt(SP_TARGET_CELL);

	lastEnemyPos = bundle.getInt(LAST_ENEMY_POS);
	lightningOfs = bundle.getInt(LIGHTNING_OFS);

	// Java: BossHealthBar.assignBoss(this); -- unported UI, stand-in.
	bossBarAssigned = true;
}

// ---------------------------------------------------------------------------
// Fire form (:611-866).
// ---------------------------------------------------------------------------

// Java (:615-649).
void VaultBossElemental::setupFireBall(Char* enemy) {
	if (enemy == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "VaultBossElemental::setupFireBall(): enemy is null");
	}
	levels::Level& level = levelOrThrow("VaultBossElemental::setupFireBall");

	// aim at direction enemy is moving
	if (level.adjacent(enemy->pos, lastEnemyPos)) {
		spTargetCell = enemy->pos + (enemy->pos - lastEnemyPos);
	} else {
		// random otherwise
		spTargetCell =
			enemy->pos +
			PathFinder::NEIGHBOURS8[static_cast<size_t>(Random::Int(8))];
	}

	// if there's a firewall, fiddle with fireball position so that it cannot
	// be inside a firewall cell
	const spd::Ref<buffs::Buff> wallBuff = buff(kFireWallName);
	if (wallBuff != nullptr) {
		const spd::Ref<FireWall> wall =
			std::static_pointer_cast<FireWall>(wallBuff);
		int32_t ofs = 0;
		bool valid;
		do {
			valid = true;
			for (const int32_t i : wall->cells) {
				if (i == spTargetCell + ofs) {
					do {
						ofs = PathFinder::NEIGHBOURS8[static_cast<size_t>(
							Random::Int(4))];
					} while (Actor::findChar(ofs) != nullptr);
					valid = false;
					break;
				}
			}
		} while (!valid);
		spTargetCell += ofs;
	}

	for (const int32_t i : PathFinder::NEIGHBOURS9) {
		if (!flagAt(level.solid, spTargetCell + i,
		            "VaultBossElemental::setupFireBall")) {
			// Java: GameScene.targetedCell(spTargetCell + i, cooldown());
			// (:646)
			scenes::GameScene::targetedCell(spTargetCell + i, cooldown());
		}
	}
}

// Java (:651-672).
void VaultBossElemental::doFireBall(int cell) {
	// Sample.INSTANCE.play(Assets.Sounds.BURNING); -- audio only.
	levels::Level& level = levelOrThrow("VaultBossElemental::doFireBall");
	const spd::Class* const fireClass =
		classNamed(kFireBlobName, "VaultBossElemental::doFireBall");

	for (const int32_t i : PathFinder::NEIGHBOURS9) {
		const int32_t target = cell + i;
		if (flagAt(level.solid, target,
		           "VaultBossElemental::doFireBall")) {
			continue;
		}

		// CellEmitter.get(target).burst(FlameParticle.FACTORY, 10): VFX only.

		// Java: GameScene.add(Blob.seed(target, 2, Fire.class)) (:660).
		scenes::GameScene::add(blobs::Blob::seed(target, 2, fireClass));
		// Linker anchor, not a call: see kLinkFire.
		(void)kLinkFire;

		Char* const ch = Actor::findChar(target);
		if (ch != nullptr &&
		    std::strcmp(ch->javaClassName(), kName) != 0) {
			// at this depth fire deals ~32 damage, already loads
			buffs::Buff::affect<buffs::Burning>(
				refOf(ch, "VaultBossElemental::doFireBall"), kBurningName)
				->reignite(*ch);
			if (isHero(ch)) {
				questScorePenalty(3, 100);
			}
		}
	}
}

// Java (:674-757).
void VaultBossElemental::setupFireWall() {
	const spd::Ref<FireWall> wall = buffs::Buff::append<FireWall>(
		refOf(this, "VaultBossElemental::setupFireWall"), kFireWallName);
	wall->cells.assign(10, 0);

	const Point c = vaultRoomCenter(pos, "VaultBossElemental::setupFireWall");
	levels::Level& level = levelOrThrow("VaultBossElemental::setupFireWall");
	int32_t i = 0;

	spd::ArrayList<int32_t> wallDistances;

	// 0,1,2,3 for left,top,right,bottom
	const Point heroPos =
		level.cellToPoint(heroOrThrow("VaultBossElemental::setupFireWall").pos);
	wallDistances.add(0, heroPos.x - (c.x - 6));
	wallDistances.add(1, heroPos.y - (c.y - 6));
	wallDistances.add(2, (c.x + 6) - heroPos.x);
	wallDistances.add(3, (c.y + 6) - heroPos.y);

	spd::ArrayList<int32_t> sortedDistances = wallDistances;
	Random::shuffle(sortedDistances.vec());
	std::sort(sortedDistances.vec().begin(), sortedDistances.vec().end());

	int32_t wallFrom = 0;
	int32_t minSkipDist = 0;
	int32_t maxSkipDist = 0;

	// always pick the furthest wall when above half HP
	if (HP > HT / 2) {
		minSkipDist = 1;
		maxSkipDist = 3;
		do {
			wallFrom = Random::Int(4);
		} while (wallDistances.get(wallFrom) < sortedDistances.get(1));
	// otherwise always pick between 2nd and 3rd furthest
	} else {
		minSkipDist = 4;
		maxSkipDist = 6;
		// in the specific cases of 2x2 walls being equidistant (or all 4 walls
		// equidistant) just pick a random wall
		if (sortedDistances.get(0) == sortedDistances.get(1) &&
		    sortedDistances.get(2) == sortedDistances.get(3)) {
			wallFrom = Random::Int(4);
		} else {
			do {
				wallFrom = Random::Int(4);
			} while (wallDistances.get(wallFrom) == sortedDistances.get(0) ||
			         wallDistances.get(wallFrom) == sortedDistances.get(3));
		}
	}

	if (wallFrom == 1 || wallFrom == 3) {
		int32_t y = 0;
		if (wallFrom == 1) {
			y = c.y - 6;
			wall->direction = Dungeon::level->width();
		} else {
			y = c.y + 6;
			wall->direction = -Dungeon::level->width();
		}
		int32_t skip = 0;
		do {
			skip = Random::IntRange(c.x - 5, c.x + 5);
		} while (spd::Math::abs(skip - heroPos.x) > maxSkipDist ||
		         spd::Math::abs(skip - heroPos.x) < minSkipDist);
		for (int32_t x = c.x - 5; x <= c.x + 5; x++) {
			if (x == skip) continue;
			wall->cells[static_cast<size_t>(i)] =
				x + (y * Dungeon::level->width());
			i++;
		}
	} else {
		int32_t x = 0;
		if (wallFrom == 0) {
			x = c.x - 6;
			wall->direction = 1;
		} else {
			x = c.x + 6;
			wall->direction = -1;
		}
		int32_t skip = 0;
		do {
			skip = Random::IntRange(c.y - 5, c.y + 5);
		} while (spd::Math::abs(skip - heroPos.y) > maxSkipDist ||
		         spd::Math::abs(skip - heroPos.y) < minSkipDist);
		for (int32_t y = c.y - 5; y <= c.y + 5; y++) {
			if (y == skip) continue;
			wall->cells[static_cast<size_t>(i)] =
				x + (y * Dungeon::level->width());
			i++;
		}
	}
}

// ---------------------------------------------------------------------------
// The nested buffs.
// ---------------------------------------------------------------------------

// Java: public static class PinCushionRemover extends Buff (:542-609).
VaultBossElemental::PinCushionRemover::PinCushionRemover() {
	// Java's instance initializer (:544-546).
	actPriority_ = Actor::VFX_PRIO;
}

const char* VaultBossElemental::PinCushionRemover::javaClassName() const {
	return kPinCushionRemoverName;
}

// Java (:551-608).
bool VaultBossElemental::PinCushionRemover::act() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"VaultBossElemental$PinCushionRemover::act(): target is null");
	}

	if (target->buff(kPinCushionName) == nullptr) {
		detach();
		return true;
	}
	// Linker anchor, not a call: see kLinkPinCushion.
	(void)kLinkPinCushion;

	levels::Level& level =
		levelOrThrow("VaultBossElemental$PinCushionRemover::act");
	const Char* const hero =
		heroOrThrow("VaultBossElemental$PinCushionRemover::act").asChar();

	PathFinder::buildDistanceMap(target->pos, level.passable, 2);
	std::vector<int32_t> candidates;
	int32_t furthestDist = 1;
	int32_t closestDist = 100;
	for (int32_t i = 0; i < level.length(); i++) {
		if (static_cast<size_t>(i) >= PathFinder::distance.size()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"PinCushionRemover::act(): PathFinder.distance[%d] is out of "
				"range", i);
		}
		if (PathFinder::distance[static_cast<size_t>(i)] == 2) {
			const int32_t dist = level.distance(i, hero->pos);
			if (dist > 1) {
				if (dist < closestDist) {
					closestDist = dist;
				}
				if (dist > furthestDist) {
					furthestDist = dist;
				}
				candidates.push_back(i);
			}
		}
	}

	// prevent overlap if hero is close
	if (spd::Math::abs(furthestDist - closestDist) <= 1) {
		furthestDist++;
		closestDist--;
	}

	std::vector<int32_t> existingStacks;

	// Java iterates candidates.toArray() (a snapshot) and removes by OBJECT
	// ((Integer)i), so a std::vector with erase-remove keeps the same meaning
	// (ArrayList<int> remove(int) would be the index).
	const std::vector<int32_t> snapshot = candidates;
	for (const int32_t i : snapshot) {
		const int32_t dist = level.distance(i, hero->pos);
		if (dist <= closestDist || dist >= furthestDist) {
			candidates.erase(
				std::remove(candidates.begin(), candidates.end(), i),
				candidates.end());
		} else {
			if (level.heaps.get(i) != nullptr) {
				existingStacks.push_back(i);
			}
		}
	}

	// always place thrown weapons onto each other if possible, but only in
	// fire form
	if (preferGrouping && !existingStacks.empty()) {
		candidates = existingStacks;
	}

	while (target->buff(kPinCushionName) != nullptr) {
		const spd::Ref<buffs::PinCushion> cushion =
			std::static_pointer_cast<buffs::PinCushion>(
				target->buff(kPinCushionName));
		const spd::Ref<items::Item> item = cushion->grabOne();

		// Java: Random.element(candidates) throws IllegalArgumentException on
		// an empty list; the port's element() returns null for empty, so the
		// Java failure is made explicit.
		if (candidates.empty()) {
			spd::throwJavaException(
				"IllegalArgumentException",
				"PinCushionRemover::act(): Random.element on an empty "
				"candidate list (VaultBossElemental.java:604)");
		}
		const int32_t dropCell = *Random::element(candidates);
		// Java: Dungeon.level.drop(item, dropCell).sprite.drop(target.pos);
		// Level::drop is a loud stub in this build; the sprite drop is
		// rendering only.
		level.drop(item, dropCell);
	}
	detach();
	return true;
}

// Java: public static class FireWall extends Buff (:759-866).
VaultBossElemental::FireWall::FireWall() = default;

const char* VaultBossElemental::FireWall::javaClassName() const {
	return kFireWallName;
}

// Java (:768-800).
bool VaultBossElemental::FireWall::act() {
	levels::Level& level = levelOrThrow("VaultBossElemental$FireWall::act");

	for (size_t index = 0; index < cells.size(); ++index) {
		const int32_t cell = cells[index];

		for (int32_t j = 0; j < 2; ++j) {
			const int32_t target = cell + j * direction;
			if (level.insideMap(target) &&
			    !flagAt(level.solid, target,
			            "VaultBossElemental$FireWall::act")) {
				// CellEmitter.get(target).burst(FlameParticle.FACTORY, 10):
				// VFX only.
				Char* const ch = Actor::findChar(target);
				if (ch != nullptr &&
				    std::strcmp(ch->javaClassName(), kName) != 0) {
					// ~20 effective damage
					buffs::Buff::affect<buffs::Burning>(
						refOf(ch, "VaultBossElemental$FireWall::act"),
						kBurningName)
						->reignite(*ch, 5.0f);
					if (isHero(ch)) {
						// Sample.INSTANCE.play(Assets.Sounds.BURNING) is
						// audio only.
						questScorePenalty(3, 100);
					}
				}
			}
		}

		cells[index] = cell + direction;
	}

	// Sample.INSTANCE.play(Assets.Sounds.BURNING, 0.5f): audio only.

	if (left-- <= 0) {
		detach();
	} else {
		updateFX();
	}

	spend(TICK);
	return true;
}

// Java (:802-833): particle emitters only, so there is no headless state.
void VaultBossElemental::FireWall::updateFX() {}

// Java (:835-845): toggles the same emitters.
void VaultBossElemental::FireWall::fx(bool on) {
	(void)on;
}

// Java (:851-865).
void VaultBossElemental::FireWall::storeInBundle(spd::Bundle& bundle) const {
	buffs::Buff::storeInBundle(bundle);
	bundle.putIntArray(WALL_CELLS, toIntVector(cells));
	bundle.putInt(WALL_DIRECTION, direction);
	bundle.putInt(WALL_LEFT, left);
}

void VaultBossElemental::FireWall::restoreFromBundle(spd::Bundle& bundle) {
	buffs::Buff::restoreFromBundle(bundle);
	cells = toInt32Vector(bundle.getIntArray(WALL_CELLS));
	direction = bundle.getInt(WALL_DIRECTION);
	left = bundle.getInt(WALL_LEFT);
}

// Java: public static class FrostResist extends Buff (:897-913).
VaultBossElemental::FrostResist::FrostResist() {
	// Java's instance initializer (:899-901): after other buffs.
	actPriority_ = Actor::BUFF_PRIO - 1;
}

const char* VaultBossElemental::FrostResist::javaClassName() const {
	return kFrostResistName;
}

// Java (:904-912).
bool VaultBossElemental::FrostResist::act() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"VaultBossElemental$FrostResist::act(): target is null");
	}
	if (target->buff(kFrostName) != nullptr) {
		spend(target->cooldown());
		return true;
	}
	detach();
	return true;
}

// Java: public static class FrostCone extends Buff (:915-1023).
VaultBossElemental::FrostCone::FrostCone() = default;

const char* VaultBossElemental::FrostCone::javaClassName() const {
	return kFrostConeName;
}

// Java (:924-965).
bool VaultBossElemental::FrostCone::act() {
	levels::Level& level = levelOrThrow("VaultBossElemental$FrostCone::act");

	const spd::ArrayList<int32_t> snapshot = cells.toArray();
	for (const int32_t cell : snapshot) {
		if (level.trueDistance(cell, startPos) <=
		    static_cast<float>(distance)) {
			// CellEmitter.get(cell).burst(MagicMissile.WhiteParticle...):
			// VFX only.
			Char* const ch = Actor::findChar(cell);
			if (ch != nullptr &&
			    std::strcmp(ch->javaClassName(), kName) != 0 &&
			    ch->buff(kFrostResistName) == nullptr) {
				ch->damage(Random::NormalIntRange(10, 15),
				           Char::DamageSource(kFrostName));
				buffs::Buff::affect<buffs::Frost>(
					refOf(ch, "VaultBossElemental$FrostCone::act"),
					kFrostName, 5.0f);
				buffs::Buff::affect<FrostResist>(
					refOf(ch, "VaultBossElemental$FrostCone::act"),
					kFrostResistName);
				if (isHero(ch)) {
					questScorePenalty(3, 100);
					// Sample.INSTANCE.play(Assets.Sounds.SHATTER) is audio.
					if (!ch->isAlive()) {
						// Java: Badges.validateDeathFromEnemyMagic();
						//       Dungeon.fail(target); (:937-940)
						Badges::validateDeathFromEnemyMagic();
						if (target == nullptr) {
							spd::throwJavaException(
								"NullPointerException",
								"VaultBossElemental$FrostCone::act(): "
								"target is null (Java NPEs at "
								"Dungeon.fail)");
						}
						Dungeon::fail(
							spd::findClass(target->javaClassName()));
					}
				}
			}
			if (level.trueDistance(cell, startPos) <=
			    static_cast<float>(distance - 4)) {
				cells.remove(cell);
			}
		}
	}

	updateFX();
	distance += 2;

	if (cells.isEmpty()) {
		detach();
	} else {
		spend(TICK);
		for (const int32_t cell : cells) {
			const float dist = level.trueDistance(cell, startPos);
			if (dist <= static_cast<float>(distance) &&
			    dist > static_cast<float>(distance - 2)) {
				// Java: GameScene.targetedCell(cell, cooldown()); (:959)
				scenes::GameScene::targetedCell(cell, cooldown());
			}
		}
	}

	return true;
}

// Java (:967-980): emitters only.
void VaultBossElemental::FrostCone::updateFX() {}

// Java (:982-992): toggles the same emitters.
void VaultBossElemental::FrostCone::fx(bool on) {
	(void)on;
}

// Java (:994-1021).
void VaultBossElemental::FrostCone::storeInBundle(
	spd::Bundle& bundle) const {
	buffs::Buff::storeInBundle(bundle);
	bundle.putInt(CONE_START_POS, startPos);
	const spd::ArrayList<int32_t> cellList = cells.toArray();
	bundle.putIntArray(CONE_CELLS, toIntVector(cellList.vec()));
	bundle.putInt(CONE_DISTANCE, distance);
}

void VaultBossElemental::FrostCone::restoreFromBundle(spd::Bundle& bundle) {
	buffs::Buff::restoreFromBundle(bundle);
	startPos = bundle.getInt(CONE_START_POS);
	for (const int32_t cell : toInt32Vector(bundle.getIntArray(CONE_CELLS))) {
		cells.add(cell);
	}
	distance = bundle.getInt(CONE_DISTANCE);
}

// Java: public static class FrostVortex extends Buff (:1030-1205).
VaultBossElemental::FrostVortex::FrostVortex() = default;

const char* VaultBossElemental::FrostVortex::javaClassName() const {
	return kFrostVortexName;
}

// Java (:1041-1099).
bool VaultBossElemental::FrostVortex::act() {
	if (distance == -1000) {
		int32_t furthestDist = 0;
		int32_t dist = getFurthestValid(targetCell, -1, -1);
		if (dist > furthestDist) furthestDist = dist;
		dist = getFurthestValid(targetCell, -1, 1);
		if (dist > furthestDist) furthestDist = dist;
		dist = getFurthestValid(targetCell, 1, 1);
		if (dist > furthestDist) furthestDist = dist;
		dist = getFurthestValid(targetCell, 1, -1);
		if (dist > furthestDist) furthestDist = dist;
		// won't it always be 4 now?
		distance = spd::Math::min(furthestDist, 5);

		if (target == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"VaultBossElemental$FrostVortex::act(): target is null");
		}
		fullVortex = target->HP <= target->HT / 2;
		altDirection = Random::Int(2) == 0;
	}

	spd::HashSet<int32_t> cells;
	if (fullVortex) {
		addAll(cells, getCells(targetCell, distance, -1, -1));
		addAll(cells, getCells(targetCell, distance, -1, 1));
		addAll(cells, getCells(targetCell, distance, 1, 1));
		addAll(cells, getCells(targetCell, distance, 1, -1));
	} else {
		if (altDirection) {
			addAll(cells, getCells(targetCell, distance, -1, -1));
			addAll(cells, getCells(targetCell, distance, 1, 1));
		} else {
			addAll(cells, getCells(targetCell, distance, -1, 1));
			addAll(cells, getCells(targetCell, distance, 1, -1));
		}
	}

	distance--;

	updateFX();

	if (cells.isEmpty()) {
		detach();
		return true;
	}

	for (const int32_t cell : cells) {
		// CellEmitter burst: VFX only.
		Char* const ch = Actor::findChar(cell);
		if (ch != nullptr && std::strcmp(ch->javaClassName(), kName) != 0 &&
		    ch->buff(kFrostResistName) == nullptr) {
			buffs::Buff::affect<buffs::Frost>(
				refOf(ch, "VaultBossElemental$FrostVortex::act"), kFrostName,
				5.0f);
			buffs::Buff::affect<FrostResist>(
				refOf(ch, "VaultBossElemental$FrostVortex::act"),
				kFrostResistName);
			if (isHero(ch)) {
				// Sample.INSTANCE.play(Assets.Sounds.SHATTER): audio only.
				questScorePenalty(3, 100);
			}
		}
	}
	// Sample.INSTANCE.play(Assets.Sounds.GAS, 0.25f): audio only.
	spend(TICK);
	return true;
}

// Java (:1101-1130): emitters only.
void VaultBossElemental::FrostVortex::updateFX() {}

// Java (:1132-1142).
void VaultBossElemental::FrostVortex::fx(bool on) {
	(void)on;
}

// Java (:1144-1156).
int32_t VaultBossElemental::FrostVortex::getFurthestValid(
	int32_t start, int32_t dirX, int32_t dirY) {
	levels::Level& level =
		levelOrThrow("VaultBossElemental$FrostVortex::getFurthestValid");
	int32_t dist = 0;
	if (flagAt(level.solid, start,
	           "VaultBossElemental$FrostVortex::getFurthestValid")) {
		return dist;
	}
	do {
		if (dist % 2 == 0) {
			start += dirX;
		} else {
			start += dirY * level.width();
		}
		dist++;
	} while (level.insideMap(start) &&
	         !flagAt(level.solid, start,
	                 "VaultBossElemental$FrostVortex::getFurthestValid"));
	return dist;
}

// Java (:1158-1179).
spd::HashSet<int32_t> VaultBossElemental::FrostVortex::getCells(
	int32_t start, int32_t dist, int32_t dirX, int32_t dirY) {
	levels::Level& level =
		levelOrThrow("VaultBossElemental$FrostVortex::getCells");

	dist = spd::Math::abs(dist);
	if (getFurthestValid(start, dirX, dirY) < dist) {
		return spd::HashSet<int32_t>();
	}
	const int32_t xOfs = (dirX * (dist + 1) / 2);
	const int32_t yOfs = (dirY * dist / 2) * level.width();
	const int32_t initialOfsCell = start + xOfs + yOfs;
	spd::HashSet<int32_t> cells;
	int32_t cell = initialOfsCell;
	do {
		cells.add(cell);
		cell += -dirX + dirY * level.width();
	} while (level.insideMap(cell) &&
	         !flagAt(level.solid, cell,
	                 "VaultBossElemental$FrostVortex::getCells"));
	cell = initialOfsCell;
	do {
		cells.add(cell);
		cell += dirX - dirY * level.width();
	} while (level.insideMap(cell) &&
	         !flagAt(level.solid, cell,
	                 "VaultBossElemental$FrostVortex::getCells"));
	return cells;
}

// Java (:1187-1203).
void VaultBossElemental::FrostVortex::storeInBundle(
	spd::Bundle& bundle) const {
	buffs::Buff::storeInBundle(bundle);
	bundle.putInt(VORTEX_TARGET_CELL, targetCell);
	bundle.putInt(VORTEX_DISTANCE, distance);
	bundle.putBool(VORTEX_FULL, fullVortex);
	bundle.putBool(VORTEX_ALT_DIR, altDirection);
}

void VaultBossElemental::FrostVortex::restoreFromBundle(
	spd::Bundle& bundle) {
	buffs::Buff::restoreFromBundle(bundle);
	targetCell = bundle.getInt(VORTEX_TARGET_CELL);
	distance = bundle.getInt(VORTEX_DISTANCE);
	fullVortex = bundle.getBoolean(VORTEX_FULL);
	altDirection = bundle.getBoolean(VORTEX_ALT_DIR);
}

// Java: public static class ShockResist extends Buff (:1272-1288).
VaultBossElemental::ShockResist::ShockResist() {
	// Java's instance initializer (:1274-1276): after other buffs.
	actPriority_ = Actor::BUFF_PRIO - 1;
}

const char* VaultBossElemental::ShockResist::javaClassName() const {
	return kShockResistName;
}

// Java (:1279-1287).
bool VaultBossElemental::ShockResist::act() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"VaultBossElemental$ShockResist::act(): target is null");
	}
	if (target->buff(kParalysisName) != nullptr) {
		spend(target->cooldown());
		return true;
	}
	detach();
	return true;
}

// ---------------------------------------------------------------------------
// Frost form (:868-894, :1025-1028) and the LightningChase buff.
// ---------------------------------------------------------------------------

// Java (:872-884).
void VaultBossElemental::setupFrostCone(Char* enemy) {
	if (enemy == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"VaultBossElemental::setupFrostCone(): enemy is null");
	}
	levels::Level& level =
		levelOrThrow("VaultBossElemental::setupFrostCone");

	spTargetCell = enemy->pos;
	const mechanics::Ballistica core(pos, enemy->pos,
	                                 mechanics::Ballistica::WONT_STOP);

	const mechanics::ConeAOE cone(core, 10.0f, 50.0f,
	                              mechanics::Ballistica::STOP_SOLID);
	for (const int32_t cell : cone.cells) {
		if (level.trueDistance(cell, pos) <= 2.0f) {
			// Java: GameScene.targetedCell(cell, cooldown()); (:880)
			scenes::GameScene::targetedCell(cell, cooldown());
		}
	}
}

// Java (:886-894).
void VaultBossElemental::doFrostCone(int cell) {
	const spd::Ref<FrostCone> cone = buffs::Buff::append<FrostCone>(
		refOf(this, "VaultBossElemental::doFrostCone"), kFrostConeName);

	const mechanics::Ballistica core(pos, cell,
	                                 mechanics::Ballistica::WONT_STOP);
	cone->cells = mechanics::ConeAOE(core, 10.0f, 50.0f,
	                                mechanics::Ballistica::STOP_SOLID)
	                  .cells;
	cone->startPos = pos;
}

// Java (:1025-1028).
void VaultBossElemental::setupFrostVortex() {
	const spd::Ref<FrostVortex> vortex = buffs::Buff::append<FrostVortex>(
		refOf(this, "VaultBossElemental::setupFrostVortex"),
		kFrostVortexName);
	vortex->targetCell = heroOrThrow("VaultBossElemental::setupFrostVortex").pos;
}

// Java: public static class LightningChase extends Buff (:1316-1504).
float VaultBossElemental::LightningChase::lastSFXTime = -1.0f;

VaultBossElemental::LightningChase::LightningChase() = default;

const char* VaultBossElemental::LightningChase::javaClassName() const {
	return kLightningChaseName;
}

// Java (:1329-1424).
//
// The first-turn branch and the steering branch are wrapped in a lambda so
// the shared PointF can be copy-CONSTRUCTED once (the port never assigns
// Point/PointF: -Wdeprecated-copy).
bool VaultBossElemental::LightningChase::act() {
	levels::Level& level =
		levelOrThrow("VaultBossElemental$LightningChase::act");

	bool detached = false;
	const PointF curPos = [&]() -> PointF {
		if (direction == -1.0f) {
			PointF startPos(level.cellToPoint(curCell));
			startPos.x += 0.5f;
			startPos.y += 0.5f;

			Char* const hero =
				heroOrThrow("VaultBossElemental$LightningChase::act").asChar();
			direction = PointF::angle(
				startPos, PointF(level.cellToPoint(hero->pos)));

			// just started, so do initial bolt visuals
			// Java shadows its field here: `int curCell = ...` -- the field
			// stays -1 for this turn; the local only feeds the emitter.
			const int32_t curCellLocal = level.pointToCell(startPos.floor());
			(void)curCellLocal;  // CellEmitter burst: VFX only.

			return startPos;
		}

		// CellEmitter.get(curCell).burst(SparkParticle.FACTORY, 10): VFX only.
		Char* ch = Actor::findChar(curCell);
		if (ch != nullptr && std::strcmp(ch->javaClassName(), kName) != 0 &&
		    ch->buff(kShockResistName) == nullptr) {
			shockChar(ch);
		}
		if (level.insideMap(midCell) &&
		    !flagAt(level.solid, midCell,
		            "VaultBossElemental$LightningChase::act")) {
			// CellEmitter burst: VFX only.
			ch = Actor::findChar(midCell);
			if (ch != nullptr &&
			    std::strcmp(ch->javaClassName(), kName) != 0 &&
			    ch->buff(kShockResistName) == nullptr) {
				shockChar(ch);
			}
			if (level.insideMap(endCell) &&
			    !flagAt(level.solid, endCell,
			            "VaultBossElemental$LightningChase::act")) {
				// CellEmitter burst: VFX only.
				ch = Actor::findChar(endCell);
				if (ch != nullptr &&
				    std::strcmp(ch->javaClassName(), kName) != 0 &&
				    ch->buff(kShockResistName) == nullptr) {
					shockChar(ch);
				}
			} else {
				detach();
				detached = true;
				return PointF();
			}
		} else {
			detach();
			detached = true;
			return PointF();
		}

		PointF newPos(level.cellToPoint(endCell));
		newPos.x += 0.5f;
		newPos.y += 0.5f;

		Char* const hero =
			heroOrThrow("VaultBossElemental$LightningChase::act").asChar();
		float targetAngle =
			PointF::angle(newPos, PointF(level.cellToPoint(hero->pos)));

		if (spd::Math::abs(direction - targetAngle) > PointF::PI) {
			if (direction > targetAngle) {
				targetAngle = targetAngle + PointF::PI2;
			} else {
				targetAngle = targetAngle - PointF::PI2;
			}
		}

		const float maxMove = Random::Float(PointF::PI / 8.0f, PointF::PI / 6.0f);
		if (direction > targetAngle) {
			direction -= spd::Math::min(direction - targetAngle, maxMove);
		} else {
			direction += spd::Math::min(targetAngle - direction, maxMove);
		}

		if (direction > PointF::PI) {
			direction -= PointF::PI2;
		} else if (direction < -PointF::PI) {
			direction += PointF::PI2;
		}

		return newPos;
	}();

	if (detached) {
		return true;
	}

	PointF endPos(curPos);
	endPos.offset(PointF(curPos).polar(direction, 2.0f));
	// always snap to the middle of the cell
	endPos.x = static_cast<float>(spd::Math::round(2.0f * endPos.x)) / 2.0f;
	endPos.y = static_cast<float>(spd::Math::round(2.0f * endPos.y)) / 2.0f;

	const PointF midPos = PointF::inter(curPos, endPos, 0.5f);

	endCell = level.pointToCell(endPos.floor());
	midCell = level.pointToCell(midPos.floor());
	curCell = level.pointToCell(curPos.floor());

	// prevents many instances from all making their sfx at once
	if (Actor::now() > lastSFXTime) {
		// Sample.INSTANCE.play(Assets.Sounds.LIGHTNING, 0.5f): audio only;
		// the throttle clock is kept.
		lastSFXTime = Actor::now();
	}

	updateFX();

	spend(TICK);
	return true;
}

// Java (:1426-1441).
void VaultBossElemental::LightningChase::shockChar(Char* ch) {
	ch->damage(Random::NormalIntRange(10, 15),
	           Char::DamageSource(kElectricityName));
	// Linker anchor, not a call: see kLinkParalysis.
	(void)kLinkParalysis;
	buffs::Buff::prolong<buffs::Paralysis>(
		refOf(ch, "VaultBossElemental$LightningChase::shockChar"),
		kParalysisName, 1.0f);
	buffs::Buff::affect<ShockResist>(
		refOf(ch, "VaultBossElemental$LightningChase::shockChar"),
		kShockResistName);
	// Java: ch.sprite.centerEmitter().burst(SparkParticle.FACTORY, 3);
	//       ch.sprite.flash(); (:1430-1431)
	if (ch->sprite != nullptr) {
		watabou::noosa::particles::Emitter* const emitter =
			ch->sprite->centerEmitter();
		if (emitter != nullptr) {
			emitter->burst(effects::particles::SparkParticle::FACTORY, 3);
		}
		ch->sprite->flash();
	}
	if (isHero(ch)) {
		// Java: Sample.INSTANCE.play(Assets.Sounds.LIGHTNING);
		watabou::noosa::Sample::instance().play(Assets::Sounds::LIGHTNING);
		scenes::PixelScene::shake(2.0f, 0.3f);
		questScorePenalty(3, 100);
		if (!ch->isAlive()) {
			// Java: Badges.validateDeathFromEnemyMagic();
			//       Dungeon.fail(target); (:1436-1439)
			Badges::validateDeathFromEnemyMagic();
			if (target == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"VaultBossElemental$LightningChase::shockChar(): "
					"target is null (Java NPEs at Dungeon.fail)");
			}
			Dungeon::fail(spd::findClass(target->javaClassName()));
		}
	}
}

// Java (:1443-1467): emitters only.
void VaultBossElemental::LightningChase::updateFX() {}

// Java (:1469-1479).
void VaultBossElemental::LightningChase::fx(bool on) {
	(void)on;
}

// Java (:1486-1503). Java stores the float direction but restores it with
// getInt (org.json narrows the number), reproduced by the same key spelling.
void VaultBossElemental::LightningChase::storeInBundle(
	spd::Bundle& bundle) const {
	buffs::Buff::storeInBundle(bundle);
	bundle.putFloat(CHASE_DIRECTION, direction);
	bundle.putInt(CHASE_CUR_CELL, curCell);
	bundle.putInt(CHASE_MID_CELL, midCell);
	bundle.putInt(CHASE_END_CELL, endCell);
}

void VaultBossElemental::LightningChase::restoreFromBundle(
	spd::Bundle& bundle) {
	buffs::Buff::restoreFromBundle(bundle);
	direction = static_cast<float>(bundle.getInt(CHASE_DIRECTION));
	curCell = bundle.getInt(CHASE_CUR_CELL);
	midCell = bundle.getInt(CHASE_MID_CELL);
	endCell = bundle.getInt(CHASE_END_CELL);
	lastSFXTime = -1.0f;
}

// ---------------------------------------------------------------------------
// Shock form (:1207-1314).
// ---------------------------------------------------------------------------

// Java (:1213-1227).
void VaultBossElemental::setupLightningBolt(Char* enemy) {
	if (enemy == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"VaultBossElemental::setupLightningBolt(): enemy is null");
	}

	spTargetCell = enemy->pos;
	lightningOfs = Random::Int(2);

	const mechanics::Ballistica bolt(
		pos, spTargetCell, mechanics::Ballistica::STOP_SOLID);
	for (const int32_t cell : bolt.subPath(0, bolt.dist)) {
		// Java: GameScene.targetedCell(cell, cooldown()); (:1220)
		scenes::GameScene::targetedCell(cell, cooldown());
	}

	for (int32_t i = lightningOfs % 2;
	     i < static_cast<int32_t>(PathFinder::CIRCLE8.size()); i += 2) {
		// Java: GameScene.targetedCell(spTargetCell + CIRCLE8[i], cooldown());
		// (:1224)
		const int32_t ofs = PathFinder::CIRCLE8[static_cast<std::size_t>(i)];
		scenes::GameScene::targetedCell(spTargetCell + ofs, cooldown());
	}
}

// Java (:1229-1269).
void VaultBossElemental::doLightningBolt(int cell) {
	spd::HashSet<int32_t> affectedCells;

	const mechanics::Ballistica bolt(
		pos, cell, mechanics::Ballistica::STOP_SOLID);
	for (const int32_t c : bolt.subPath(0, bolt.dist)) {
		// CellEmitter.get(c).burst(SparkParticle.FACTORY, 5): VFX only.
		affectedCells.add(c);
	}

	for (int32_t i = lightningOfs % 2;
	     i < static_cast<int32_t>(PathFinder::CIRCLE8.size()); i += 2) {
		// CellEmitter burst: VFX only.
		affectedCells.add(cell + PathFinder::CIRCLE8[static_cast<size_t>(i)]);
	}

	for (const int32_t c : affectedCells) {
		Char* const ch = Actor::findChar(c);
		if (ch != nullptr && std::strcmp(ch->javaClassName(), kName) != 0 &&
		    ch->buff(kShockResistName) == nullptr) {
			ch->damage(Random::NormalIntRange(20, 30),
			           Char::DamageSource(kElectricityName));
			buffs::Buff::prolong<buffs::Paralysis>(
				refOf(ch, "VaultBossElemental::doLightningBolt"),
				kParalysisName, 1.0f);
			buffs::Buff::affect<ShockResist>(
				refOf(ch, "VaultBossElemental::doLightningBolt"),
				kShockResistName);
			// Java: ch.sprite.centerEmitter().burst(SparkParticle.FACTORY, 3);
			//       ch.sprite.flash(); (:1250-1251)
			if (ch->sprite != nullptr) {
				watabou::noosa::particles::Emitter* const emitter =
					ch->sprite->centerEmitter();
				if (emitter != nullptr) {
					emitter->burst(
						effects::particles::SparkParticle::FACTORY, 3);
				}
				ch->sprite->flash();
			}
			if (isHero(ch)) {
				// Java: Sample.INSTANCE.play(Assets.Sounds.LIGHTNING);
				watabou::noosa::Sample::instance().play(
					Assets::Sounds::LIGHTNING);
				scenes::PixelScene::shake(2.0f, 0.3f);
				questScorePenalty(3, 100);
				if (!ch->isAlive()) {
					// Java: Badges.validateDeathFromEnemyMagic();
					//       Dungeon.fail(this); (:1256-1259)
					Badges::validateDeathFromEnemyMagic();
					Dungeon::fail(spd::findClass(kName));
				}
			}
		}
	}

	// Java: sprite.parent.add(new Lightning(
	//     cell + CIRCLE8[lightningOfs], cell + CIRCLE8[lightningOfs+4], null));
	//       and the [+2, +6] arc (:1264-1267).
	const auto circle = [](int32_t index) {
		if (index < 0 ||
		    static_cast<size_t>(index) >= PathFinder::CIRCLE8.size()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"VaultBossElemental::doLightningBolt(): "
				"PathFinder.CIRCLE8[%d] outside the %d-entry array",
				index, static_cast<int>(PathFinder::CIRCLE8.size()));
		}
		return PathFinder::CIRCLE8[static_cast<size_t>(index)];
	};
	if (static_cast<Char&>(*this).sprite != nullptr &&
	    static_cast<Char&>(*this).sprite->parent != nullptr) {
		watabou::noosa::Group* const parent =
			static_cast<Char&>(*this).sprite->parent;
		parent->add(spd::makeRef<effects::Lightning>(
			cell + circle(lightningOfs), cell + circle(lightningOfs + 4),
			spd::Ref<watabou::utils::Callback>()));
		parent->add(spd::makeRef<effects::Lightning>(
			cell + circle(lightningOfs + 2), cell + circle(lightningOfs + 6),
			spd::Ref<watabou::utils::Callback>()));
	}
}

// Java (:1291-1314).
void VaultBossElemental::setupLightningChase() {
	const Point c =
		vaultRoomCenter(pos, "VaultBossElemental::setupLightningChase");
	levels::Level& level =
		levelOrThrow("VaultBossElemental::setupLightningChase");

	const bool alt = Random::Int(2) == 0;

	if (alt || HP <= HT / 2) {
		const spd::Ref<LightningChase> chase1 = buffs::Buff::append<LightningChase>(
			refOf(this, "VaultBossElemental::setupLightningChase"),
			kLightningChaseName);
		chase1->curCell = c.x + (c.y - 5) * level.width();

		const spd::Ref<LightningChase> chase2 = buffs::Buff::append<LightningChase>(
			refOf(this, "VaultBossElemental::setupLightningChase"),
			kLightningChaseName);
		chase2->curCell = c.x + (c.y + 5) * level.width();
	}

	if (!alt || HP <= HT / 2) {
		const spd::Ref<LightningChase> chase3 = buffs::Buff::append<LightningChase>(
			refOf(this, "VaultBossElemental::setupLightningChase"),
			kLightningChaseName);
		chase3->curCell = c.x - 5 + (c.y) * level.width();

		const spd::Ref<LightningChase> chase4 = buffs::Buff::append<LightningChase>(
			refOf(this, "VaultBossElemental::setupLightningChase"),
			kLightningChaseName);
		chase4->curCell = c.x + 5 + (c.y) * level.width();
	}
}

// ---------------------------------------------------------------------------
// Registry. The literals are spelled inline (not through the k*Name
// constants): tools/gen_class_registry.py recognises hand registrations by
// their string literal and drops the generated stub for each name.
// ---------------------------------------------------------------------------

namespace {

const bool kRegisteredVaultBossElemental = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
	"VaultBossElemental",
	VaultBossElemental);

const bool kRegisteredPinCushionRemover = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
	"VaultBossElemental$PinCushionRemover",
	VaultBossElemental::PinCushionRemover);

const bool kRegisteredFireWall = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
	"VaultBossElemental$FireWall",
	VaultBossElemental::FireWall);

const bool kRegisteredFrostResist = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
	"VaultBossElemental$FrostResist",
	VaultBossElemental::FrostResist);

const bool kRegisteredFrostCone = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
	"VaultBossElemental$FrostCone",
	VaultBossElemental::FrostCone);

const bool kRegisteredFrostVortex = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
	"VaultBossElemental$FrostVortex",
	VaultBossElemental::FrostVortex);

const bool kRegisteredShockResist = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
	"VaultBossElemental$ShockResist",
	VaultBossElemental::ShockResist);

const bool kRegisteredLightningChase = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
	"VaultBossElemental$LightningChase",
	VaultBossElemental::LightningChase);

}  // namespace

}  // namespace vault
}  // namespace quest
}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
