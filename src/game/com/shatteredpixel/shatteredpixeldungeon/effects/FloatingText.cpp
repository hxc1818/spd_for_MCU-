// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.FloatingText.
// See FloatingText.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ChampionEnemy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Momentum.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/ArmoredStatue.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Statue.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KindOfWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/DriedRose.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfAccuracy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfEvasion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/FerretTuft.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/utils/RectF.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

using actors::Char;
using scenes::PixelScene;
using tiles::DungeonTilemap;
using watabou::noosa::BitmapText;
using watabou::noosa::Camera;
using watabou::noosa::Game;
using watabou::noosa::Image;
using watabou::noosa::Texture;
using watabou::noosa::TextureFilm;
using watabou::utils::RectF;

namespace {

// -fno-rtti class identities for the reason-icon checks (Java's
// `buff(X.class)` / `instanceof`). Dotted Java names, '$' for nested classes.
const char* const kIlluminated =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.GuidingLight$"
	"Illuminated";
const char* const kChampionEnemy =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ChampionEnemy";
const char* const kBless =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bless";
const char* const kHex =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hex";
const char* const kDaze =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Daze";
const char* const kMomentum =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Momentum";
const char* const kSwordDance =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Scimitar$"
	"SwordDance";
const char* const kDefensiveStance =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Quarterstaff$"
	"DefensiveStance";
const char* const kPreciseAssaultTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"PreciseAssaultTracker";
const char* const kLiquidAgilACCTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"LiquidAgilACCTracker";
const char* const kLiquidAgilEVATracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"LiquidAgilEVATracker";
const char* const kMissileWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"MissileWeapon";
const char* const kStoneGlyph =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Stone";

// Java's gear-owning NPCs for the wep/arm source chains
// (FloatingText.java:340-347 and :432-439): MirrorImage, Statue (and its
// ArmoredStatue subclass), PrismaticImage and DriedRose.GhostHero. The
// -fno-rtti seam is the exact runtime class name (the Ratmogrify
// hasJavaClass pattern); ArmoredStatue is listed with Statue because Java's
// `instanceof Statue` matches it.
const char* const kMirrorImage =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.MirrorImage";
const char* const kStatue =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Statue";
const char* const kArmoredStatue =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.ArmoredStatue";
const char* const kPrismaticImage =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.PrismaticImage";
const char* const kGhostHero =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.DriedRose$"
	"GhostHero";

// Java: `ch.buff(Name.class) != null` -- Char::buffs(name) is the assignable
// query (Buff::isInstanceOf), exactly like Java's isAssignableFrom.
bool hasBuffOf(actors::Char& ch, const char* name) {
	return !ch.buffs(name).vec().empty();
}

// Java dereferences Dungeon.hero directly in the MirrorImage/PrismaticImage
// gear sources. The port refuses loudly instead of dereferencing null (the
// GhostHero::act precedent).
actors::hero::Hero& requireHero(const char* where) {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: Dungeon.hero is null (Java NPE'd at Dungeon.hero, "
			"FloatingText.java)",
			where);
	}
	return *Dungeon::hero;
}

// Java (:340-343 and :432-435): the wep source chain, in Java's order.
// Non-owning: every owner (Belongings, Statue, DriedRose) outlives the query,
// so the returned pointer stays valid after the accessor's Ref temporary dies.
items::KindOfWeapon* weaponSource(actors::Char& attacker,
                                  actors::hero::Hero* attackerHero) {
	items::KindOfWeapon* wep = nullptr;
	if (attackerHero != nullptr) {
		wep = attackerHero->belongings.attackingWeapon().get();
	}
	const char* const cls = attacker.javaClassName();
	if (std::strcmp(cls, kMirrorImage) == 0) {
		wep = requireHero("FloatingText weapon source")
		          .belongings.weapon()
		          .get();
	}
	if (std::strcmp(cls, kStatue) == 0 ||
	    std::strcmp(cls, kArmoredStatue) == 0) {
		wep = static_cast<actors::mobs::Statue&>(attacker).weapon();
	}
	if (std::strcmp(cls, kGhostHero) == 0) {
		wep = static_cast<items::artifacts::DriedRose::GhostHero&>(attacker)
		          .weapon()
		          .get();
	}
	return wep;
}

// Java (:344-347 and :436-439): the arm source chain, in Java's order.
items::armor::Armor* armorSource(actors::Char& defender,
                                actors::hero::Hero* defenderHero) {
	items::armor::Armor* arm = nullptr;
	if (defenderHero != nullptr) {
		arm = defenderHero->belongings.armor().get();
	}
	const char* const cls = defender.javaClassName();
	if (std::strcmp(cls, kPrismaticImage) == 0) {
		arm = requireHero("FloatingText armor source")
		          .belongings.armor()
		          .get();
	}
	if (std::strcmp(cls, kArmoredStatue) == 0) {
		arm = static_cast<actors::mobs::ArmoredStatue&>(defender).armor();
	}
	if (std::strcmp(cls, kGhostHero) == 0) {
		arm = static_cast<items::artifacts::DriedRose::GhostHero&>(defender)
		          .armor()
		          .get();
	}
	return arm;
}

// Java: buff(ChampionEnemy.class).evasionAndAccuracyFactor(), or 1 with no
// champion buff.
float championAccuracyFactor(actors::Char& ch) {
	const spd::LinkedHashSet<spd::Ref<actors::buffs::Buff>> champs =
		ch.buffs(kChampionEnemy);
	if (champs.vec().empty()) {
		return 1.0f;
	}
	return static_cast<actors::buffs::ChampionEnemy*>(champs.vec().front().get())
		->evasionAndAccuracyFactor();
}

// Java's HashMap<Integer, Float> of reasons: put() replaces a duplicate key.
// The port keeps insertion order; sortReasons() is stable, so it is
// deterministic where Java's HashMap iteration order was not.
void putReason(std::vector<std::pair<int, float>>& reasons, int icon,
               float factor) {
	for (auto& reason : reasons) {
		if (reason.first == icon) {
			reason.second = factor;
			return;
		}
	}
	reasons.emplace_back(icon, factor);
}

// Java's Comparator over the reason map: sort by the factor folded to >= 1
// (a reduction x becomes 1/x), largest first.
void sortReasons(std::vector<std::pair<int, float>>& reasons) {
	std::stable_sort(
		reasons.begin(), reasons.end(),
		[](const std::pair<int, float>& a, const std::pair<int, float>& b) {
			const float a1 = a.second >= 1.0f ? a.second : 1.0f / a.second;
			const float b1 = b.second >= 1.0f ? b.second : 1.0f / b.second;
			return b1 < a1;  // (int) Math.signum(b1 - a1) < 0
		});
}

// The unwind loop shared by both reason functions: divide the roll the reason
// modified by its factor, and stop at the first reason that flips the
// comparison. Java's two loops are mirror images: in the hit loop a boost
// (>= 1) divides accRoll and a reduction (< 1) divides defRoll; in the miss
// loop a boost divides defRoll and a reduction divides accRoll. `hit` selects
// both the division side and Java's accRoll < defRoll (hit) or
// defRoll < accRoll (miss) test.
int unwindReason(const std::vector<std::pair<int, float>>& reasons,
                 float accRoll, float defRoll, bool hit) {
	for (const auto& reason : reasons) {
		const bool boost = reason.second >= 1.0f;
		if (hit == boost) {
			accRoll /= reason.second;
		} else {
			defRoll /= reason.second;
		}
		if (hit ? accRoll < defRoll : defRoll < accRoll) {
			return reason.first;
		}
	}
	return -1;
}

}  // namespace

const float FloatingText::DISTANCE = static_cast<float>(DungeonTilemap::SIZE);

void FloatingText::setTexture(const spd::Ref<Texture>& icons) {
	assetTexture_ = icons;
}

void FloatingText::setProvider(FloatingTextProvider provider) {
	provider_ = provider;
}

const TextureFilm* FloatingText::iconFilm() {
	if (!iconFilm_) {
		// Java: iconFilm = new TextureFilm( Assets.Effects.TEXT_ICONS, ... )
		// when no host injected a texture first.
		if (assetTexture_ == nullptr) {
			assetTexture_ = Texture::get(Assets::Effects::TEXT_ICONS);
		}
		if (assetTexture_ != nullptr) {
			iconFilm_ = spd::makeRef<TextureFilm>(assetTexture_, ICON_WIDTH,
			                                      ICON_HEIGHT);
		}
	}
	return iconFilm_.get();
}

// Java: public FloatingText() (:136-139)
FloatingText::FloatingText() {
	// Java: super( 9*PixelScene.defaultZoom ); setHightlighting( false );
	// The zoom is undone again in reset(), so the net text size is 9px.
	text_ = spd::makeRef<BitmapText>();
	text_->setPixelSize(9);
	add(text_);
}

// Java: @Override public void update() (:141-166)
void FloatingText::update() {
	Component::update();

	if (timeLeft >= 0) {
		if ((timeLeft -= Game::elapsed) <= 0) {
			kill();
		} else {
			float p = timeLeft / LIFESPAN;
			const float a = p > 0.5f ? 1.0f : p * 2.0f;
			alpha(a);
			if (text_ != nullptr) {
				text_->alpha(a);
			}

			float yMove = (DISTANCE / LIFESPAN) * Game::elapsed;
			// Java moves the block and every RenderedText word; the port's
			// single BitmapText child is repositioned by layout().
			setPos(left(), top() - yMove);

			if (icon != nullptr) {
				// icon.y moves with the component through layout().
				icon->alpha(a);
			}
		}
	}
}

// Java: @Override protected synchronized void layout() (:168-180)
void FloatingText::layout() {
	Component::layout();

	// The BitmapText child measured itself when text() was called.
	width_ = text_->width;
	height_ = text_->height;

	if (icon != nullptr) {
		if (iconLeft) {
			icon->x = left();
			text_->x = left() + icon->width - 0.5f;
		} else {
			text_->x = left();
			icon->x = left() + text_->width - 0.5f;
		}
		icon->y = top();
		text_->y = top();
		if (Camera::main) {
			icon->x = PixelScene::align(Camera::main.get(), icon->x);
			icon->y = PixelScene::align(Camera::main.get(), icon->y);
			text_->x = PixelScene::align(Camera::main.get(), text_->x);
			text_->y = PixelScene::align(Camera::main.get(), text_->y);
		}
	} else {
		text_->x = left();
		text_->y = top();
		if (Camera::main) {
			text_->x = PixelScene::align(Camera::main.get(), text_->x);
			text_->y = PixelScene::align(Camera::main.get(), text_->y);
		}
	}
}

// Java: @Override public float width() (:182-188)
// SHADOWS Component::width() -- see the header note.
float FloatingText::width() const {
	float result = Component::width();
	if (icon != nullptr) {
		result += icon->width - 0.5f;
	}
	return result;
}

// Java: @Override public void kill() (:190-200)
void FloatingText::kill() {
	if (key != -1) {
		auto* stack = stacks.find(key);
		if (stack != nullptr) {
			auto it = std::find(stack->begin(), stack->end(), this);
			if (it != stack->end()) {
				stack->erase(it);
			}
		}
		key = -1;
	}
	Group::kill();
}

// Java: @Override public void destroy() (:202-206)
void FloatingText::destroy() {
	kill();
	Group::destroy();
}

// Java: public void reset( float x, float y, String text, int color,
//                         int iconIdx, boolean left ) (:208-239)
void FloatingText::reset(float x, float y, const std::string& textValue,
                         int color, int iconIdx, bool left) {
	revive();

	// Java: zoom( 1 / (float)PixelScene.defaultZoom ); -- the net size stays
	// 9px, pinned in the constructor.

	text_->text(textValue);
	text_->hardlight(color);
	text_->alpha(1.0f);

	if (icon != nullptr) {
		remove(icon);
		icon = nullptr;
	}

	if (iconIdx != NO_ICON) {
		const TextureFilm* film = iconFilm();
		icon = spd::makeRef<Image>(assetTexture_);
		if (film != nullptr) {
			const RectF* iconFrame = film->get(iconIdx);
			if (iconFrame != nullptr) {
				icon->frame(*iconFrame);
			}
		}
		icon->alpha(1.0f);
		add(icon);
		iconLeft = left;
		// Java: if (iconLeft) align( RIGHT_ALIGN ); -- BitmapText has no
		// alignment mode; layout() places the icon on the requested side.
	}

	width_ = text_->width;
	height_ = text_->height;

	float px = x - width() / 2;
	float py = y - height();
	if (Camera::main) {
		px = PixelScene::align(Camera::main.get(), px);
		py = PixelScene::align(Camera::main.get(), py);
	}
	setPos(px, py);

	timeLeft = LIFESPAN;
}

// Java: public static void show( float x, float y, String text, int color )
// (:243-245)
void FloatingText::show(float x, float y, const std::string& textValue,
                        int color) {
	show(x, y, -1, textValue, color, -1, false);
}

// Java: public static void show( float x, float y, int key, String text,
//                                int color ) (:247-249)
void FloatingText::show(float x, float y, int key,
                        const std::string& textValue, int color) {
	show(x, y, key, textValue, color, -1, false);
}

// Java: public static void show( float x, float y, int key, String text,
//                                int color, int iconIdx, boolean left )
// (:251-261)
void FloatingText::show(float x, float y, int key,
                        const std::string& textValue, int color, int iconIdx,
                        bool left) {
	// Java posts this to the render thread; the port is single-threaded, so it
	// runs inline (same decision as Actor's thread protocol).
	if (provider_ == nullptr) {
		return;
	}
	spd::Ref<FloatingText> txt = provider_();
	if (txt != nullptr) {
		txt->reset(x, y, textValue, color, iconIdx, left);
		if (key != -1) push(*txt, key);
	}
}

// Java: private static void push( FloatingText txt, int key ) (:263-305)
void FloatingText::push(FloatingText& txt, int key) {
	txt.key = key;

	std::vector<FloatingText*>* stack = stacks.find(key);
	if (stack == nullptr) {
		stacks.put(key, std::vector<FloatingText*>());
		stack = stacks.find(key);
	}

	if (!stack->empty()) {
		FloatingText* below = &txt;
		int aboveIndex = static_cast<int>(stack->size()) - 1;
		int numBelow = 0;
		while (aboveIndex >= 0) {
			numBelow++;
			FloatingText* above = (*stack)[static_cast<size_t>(aboveIndex)];
			if (above->bottom() + 4 > below->top()) {
				above->setPos(above->left(),
				              below->top() - above->height() - 4);

				// reduce remaining time on texts being nudged up, to prevent
				// spam
				above->timeLeft =
				    std::min(above->timeLeft,
				             LIFESPAN - (static_cast<float>(numBelow) / 5.0f));
				above->timeLeft = std::max(above->timeLeft, 0.0f);

				below = above;
				aboveIndex--;
			} else {
				break;
			}
		}
	}

	stack->push_back(&txt);
}

// Java: public static int getHitReasonIcon( Char attacker, float accRoll,
//     Char defender, float defRoll ) (:313-427)
//
// PORTED: the guaranteed-hit checks that need only ported state, every
// wep/arm source (Hero, MirrorImage, Statue/ArmoredStatue, GhostHero,
// PrismaticImage), ChampionEnemy/Bless/talent/RingOfAccuracy/FerretTuft
// boost factors, the Hex/Daze/paralysis reductions and the final
// sort-then-unwind loop, all over the ported Char/Ring/Armor APIs.
int FloatingText::getHitReasonIcon(Char& attacker, float accRoll,
                                  Char& defender, float defRoll) {
	std::vector<std::pair<int, float>> hitReasons;

	const bool infiniteAcc =
		accRoll == static_cast<float>(Char::INFINITE_ACCURACY);

	// go through some guaranteed hit interactions first
	if (defRoll == 0 && hasBuffOf(defender, kIlluminated)) {
		return HIT_BLS;
	}
	if (infiniteAcc && attacker.invisible > 0) {
		return HIT_SUPR;
	}
	// Java: defRoll == 0 && defender instanceof Mob &&
	//       ((Mob) defender).surprisedBy(attacker) -> HIT_SUPR.
	// Char::asMob() is the -fno-rtti instanceof+cast seam.
	if (defRoll == 0) {
		actors::mobs::Mob* const mob = defender.asMob();
		if (mob != nullptr && mob->surprisedBy(&attacker)) {
			return HIT_SUPR;
		}
	}
	if (infiniteAcc && hasBuffOf(attacker, kPreciseAssaultTracker)) {
		return HIT_PRES;
	}
	if (infiniteAcc && hasBuffOf(attacker, kLiquidAgilACCTracker)) {
		return HIT_LIQ;
	}

	// wep/arm: the full Java source chains (Hero, MirrorImage, Statue,
	// DriedRose.GhostHero weapons; Hero, PrismaticImage, ArmoredStatue,
	// DriedRose.GhostHero armor).
	actors::hero::Hero* const attackerHero = attacker.asHero();
	actors::hero::Hero* const defenderHero = defender.asHero();
	items::KindOfWeapon* const wep = weaponSource(attacker, attackerHero);
	items::armor::Armor* const arm = armorSource(defender, defenderHero);

	// one last check
	if (defRoll == 0 && arm != nullptr &&
	    arm->hasGlyph(kStoneGlyph, &defender)) {
		return HIT_ARM;
	}

	// accuracy boosts (always > 1)
	if (wep != nullptr && wep->accuracyFactor(&attacker, &defender) > 1.0f) {
		putReason(hitReasons, HIT_WEP,
		          wep->accuracyFactor(&attacker, &defender));
	}
	float blessBoost = 1.0f;  // a few different sources contribute
	const float champAcc = championAccuracyFactor(attacker);
	if (champAcc > 1.0f) {
		blessBoost *= champAcc;
	}
	if (hasBuffOf(attacker, kBless)) blessBoost *= 1.25f;
	if (Dungeon::hero != nullptr &&
	    Dungeon::hero->heroClass != actors::hero::HeroClass::CLERIC &&
	    Dungeon::hero->hasTalent(actors::hero::Talent::BLESS) &&
	    attacker.alignment == Char::Alignment::ALLY) {
		// + 3%/5%
		blessBoost *= 1.01f + 0.02f * static_cast<float>(
			Dungeon::hero->pointsInTalent(actors::hero::Talent::BLESS));
	}
	if (blessBoost > 1.0f) putReason(hitReasons, HIT_BLS, blessBoost);
	if (items::rings::RingOfAccuracy::accuracyMultiplier(attacker) > 1.0f) {
		putReason(hitReasons, HIT_ACC,
		          items::rings::RingOfAccuracy::accuracyMultiplier(attacker));
	}
	if (hasBuffOf(attacker, kSwordDance)) {
		putReason(hitReasons, HIT_DANCE, 1.5f);
	}
	if (wep == nullptr || !wep->isInstanceOf(kMissileWeapon)) {
		if (attackerHero != nullptr &&
		    attackerHero->hasTalent(actors::hero::Talent::PRECISE_ASSAULT) &&
		    attackerHero->heroClass != actors::hero::HeroClass::DUELIST) {
			if (Dungeon::hero == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"FloatingText::getHitReasonIcon(): Dungeon.hero is null "
					"(Java NPE'd at pointsInTalent, FloatingText.java:373)");
			}
			putReason(hitReasons, HIT_PRES,
			          0.1f * static_cast<float>(
			              Dungeon::hero->pointsInTalent(
			                  actors::hero::Talent::PRECISE_ASSAULT)));
		}
		if (hasBuffOf(attacker, kPreciseAssaultTracker)) {
			if (Dungeon::hero == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"FloatingText::getHitReasonIcon(): Dungeon.hero is null "
					"(Java NPE'd at pointsInTalent, FloatingText.java:376)");
			}
			putReason(hitReasons, HIT_PRES,
			          Dungeon::hero->pointsInTalent(
			              actors::hero::Talent::PRECISE_ASSAULT) == 2
			              ? 5.0f
			              : 2.0f);
		} else if (hasBuffOf(attacker, kLiquidAgilACCTracker)) {
			putReason(hitReasons, HIT_LIQ, 3.0f);
		}
	} else {
		const spd::Ref<actors::buffs::Buff> momentum =
			attacker.buff(kMomentum);
		if (attackerHero != nullptr && momentum != nullptr &&
		    static_cast<actors::buffs::Momentum*>(momentum.get())
		        ->freerunning() &&
		    attackerHero->hasTalent(actors::hero::Talent::PROJECTILE_MOMENTUM)) {
			putReason(hitReasons, HIT_MOMEN,
			          1.0f + static_cast<float>(
			                     attackerHero->pointsInTalent(
			                         actors::hero::Talent::PROJECTILE_MOMENTUM)) /
			                     2.0f);
		}
	}

	// evasion reductions (always < 1)
	if (hasBuffOf(defender, kHex)) putReason(hitReasons, HIT_HEX, 0.8f);
	if (hasBuffOf(defender, kDaze)) putReason(hitReasons, HIT_DAZE, 0.5f);
	if (items::rings::RingOfEvasion::evasionMultiplier(defender) < 1.0f) {
		putReason(hitReasons, HIT_EVA,
		          items::rings::RingOfEvasion::evasionMultiplier(defender));
	}
	if (arm != nullptr && arm->evasionFactor(defender, 100.0f) < 100.0f) {
		// we express armor's normally flat evasion boost as a %, yes this is
		// very awkward
		items::armor::Armor::testingNoArmDefSkill = true;
		const int baseDef = defender.defenseSkill(&attacker);
		items::armor::Armor::testingNoArmDefSkill = false;
		putReason(hitReasons, HIT_ARM,
		          static_cast<float>(defender.defenseSkill(&attacker)) /
		              static_cast<float>(baseDef));
	}
	// hero specifically gets 1/2 eva when stunned, for mobs its a guaranteed
	// hit
	if (defender.paralysed > 0) {
		if (defenderHero != nullptr) {
			putReason(hitReasons, HIT_SUPR, 0.5f);
		} else {
			return HIT_SUPR;
		}
	}

	sortReasons(hitReasons);
	return unwindReason(hitReasons, accRoll, defRoll, true);
}

// Java: public static int getMissReasonIcon( Char attacker, float accRoll,
//     Char defender, float defRoll ) (:429-510)
//
// Same sources as getHitReasonIcon (every wep/arm owner is ported; the
// Mob-surprise check exists only in the hit side, exactly like Java).
int FloatingText::getMissReasonIcon(Char& attacker, float accRoll,
                                    Char& defender, float defRoll) {
	std::vector<std::pair<int, float>> missReasons;

	// some guaranteed dodged first
	if (defRoll == static_cast<float>(Char::INFINITE_EVASION) &&
	    hasBuffOf(defender, kLiquidAgilEVATracker)) {
		return MISS_LIQ;
	}

	actors::hero::Hero* const attackerHero = attacker.asHero();
	actors::hero::Hero* const defenderHero = defender.asHero();
	items::KindOfWeapon* const wep = weaponSource(attacker, attackerHero);
	items::armor::Armor* const arm = armorSource(defender, defenderHero);

	// evasion boosts (always > 1)
	float blessBoost = 1.0f;  // a few different sources contribute
	const float champEva = championAccuracyFactor(defender);
	if (champEva > 1.0f) {
		blessBoost *= champEva;
	}
	if (hasBuffOf(defender, kBless)) blessBoost *= 1.25f;
	if (Dungeon::hero != nullptr &&
	    Dungeon::hero->heroClass != actors::hero::HeroClass::CLERIC &&
	    Dungeon::hero->hasTalent(actors::hero::Talent::BLESS) &&
	    defender.alignment == Char::Alignment::ALLY) {
		// + 3%/5%
		blessBoost *= 1.01f + 0.02f * static_cast<float>(
			Dungeon::hero->pointsInTalent(actors::hero::Talent::BLESS));
	}
	if (blessBoost > 1.0f) putReason(missReasons, MISS_BLS, blessBoost);
	if (items::trinkets::FerretTuft::evasionMultiplier() > 1.0f) {
		putReason(missReasons, MISS_TUFT,
		          items::trinkets::FerretTuft::evasionMultiplier());
	}
	if (items::rings::RingOfEvasion::evasionMultiplier(defender) > 1.0f) {
		putReason(missReasons, MISS_EVA,
		          items::rings::RingOfEvasion::evasionMultiplier(defender));
	}
	if (hasBuffOf(defender, kDefensiveStance)) {
		putReason(missReasons, MISS_DEF, 3.0f);
	}
	if (arm != nullptr && arm->evasionFactor(defender, 100.0f) > 100.0f) {
		items::armor::Armor::testingNoArmDefSkill = true;
		const int baseDef = defender.defenseSkill(&attacker);
		items::armor::Armor::testingNoArmDefSkill = false;
		const float factor = static_cast<float>(defender.defenseSkill(&attacker)) /
		                     static_cast<float>(baseDef);
		if (hasBuffOf(defender, kMomentum)) {
			// this is cheating a little, as evasion aug gets wrapped into
			// this too
			putReason(missReasons, MISS_RUN, factor);
		} else {
			putReason(missReasons, MISS_ARM, factor);
		}
	}
	if (hasBuffOf(defender, kLiquidAgilEVATracker)) {
		putReason(missReasons, MISS_LIQ, 3.0f);
	}

	// accuracy reductions (always < 1)
	if (wep != nullptr && wep->accuracyFactor(&attacker, &defender) < 1.0f) {
		putReason(missReasons, MISS_WEP,
		          wep->accuracyFactor(&attacker, &defender));
	}
	if (hasBuffOf(attacker, kHex)) putReason(missReasons, MISS_HEX, 0.8f);
	if (hasBuffOf(attacker, kDaze)) putReason(missReasons, MISS_DAZE, 0.5f);
	if (items::rings::RingOfAccuracy::accuracyMultiplier(attacker) < 1.0f) {
		putReason(missReasons, MISS_ACC,
		          items::rings::RingOfAccuracy::accuracyMultiplier(attacker));
	}

	sortReasons(missReasons);
	return unwindReason(missReasons, accRoll, defRoll, false);
}

// Applies Java's inherited alpha to the children of this Component.
void FloatingText::alpha(float value) {
	text_->alpha(value);
	if (icon != nullptr) {
		icon->alpha(value);
	}
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
