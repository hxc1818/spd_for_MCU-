// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.darts.Dart (SPN v4.0.3), implementation. Dart.h owns the port's
// scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/Dart.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <limits>
#include <vector>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Crossbow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/TippedDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace missiles {
namespace darts {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts."
	"Dart";
const char* const kCrossbowName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Crossbow";
const char* const kChargedShotName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"Crossbow$ChargedShot";
const char* const kTippedDartName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts."
	"TippedDart";
const char* const kMagicImmuneName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";
// Java's anonymous Actor in processChargedShot().
const char* const kChargedShotActorName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts."
	"Dart$1";

}  // namespace

// Java (:117): protected static Crossbow bow;
//
// The Ref is typed Ref<Item> so Dart.h stays free of Crossbow.h; every read
// first proves the dynamic class with isInstanceOf(kCrossbowName) and then
// static_casts to Crossbow (the -fno-rtti contract, exactly like
// Item::isInstanceOf).
spd::Ref<Item> Dart::bow;

namespace {

// The Crossbow* behind a bow Ref, or null. Only valid after an
// isInstanceOf(kCrossbowName) test, which is the port's instanceof.
melee::Crossbow* crossbowOf(const spd::Ref<Item>& bow) {
	if (bow == nullptr) return nullptr;
	return static_cast<melee::Crossbow*>(bow.get());
}

}  // namespace

// Java (:50-64). image and hitSound are unported asset ids (see Dart.h); the
// rest is real data.
Dart::Dart() {
	image_ = sprites::ItemSpriteSheet::DART;
	levelKnown = true;
	hitSoundPitch = 1.3f;
	tier = 1;
	// infinite, even with penalties
	baseUses = 1000.0f;
	// all darts share a set ID
	setID = 0;

	// MissileWeapon's constructor ran defaultQuantity() before Dart existed
	// as a dynamic type; C++ dispatches that to MissileWeapon (3), Java to
	// Dart (2). Re-apply Java's value, exactly like the usesToID note in
	// MissileWeapon's constructor.
	quantity(defaultQuantity());
}

// Java (:68-73).
spd::ArrayList<spd::String> Dart::actions(actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = MissileWeapon::actions(hero);
	actions.add(spd::String(AC_TIP));
	return actions;
}

// Java (:75-81). super.execute is Item's (neither MissileWeapon nor Dart's
// ancestors override it); the TIP branch opens the seed selector.
void Dart::execute(actors::hero::Hero* hero, const spd::String& action) {
	MissileWeapon::execute(hero, action);
	if (action.equals(AC_TIP)) {
		// Java's anonymous itemSelector (:266-366), rebuilt here. curItem and
		// curUser are read now, exactly as the Java inner class reads them when
		// the selection completes (the bag closes synchronously).
		class TipSelector : public windows::WndBag::ItemSelector {
		public:
			TipSelector(spd::Ref<Item> darts, actors::hero::Hero* user)
			    : darts_(std::move(darts)), user_(user) {}

			std::string textPrompt() override {
				return messages::Messages::get(Dart::staticMessageClass(),
				                               "prompt")
					.str();
			}

			const spd::Class* preferredBag() override {
				return spd::findClass(
					"com.shatteredpixel.shatteredpixeldungeon.items.bags."
					"VelvetPouch");
			}

			bool itemSelectable(spd::Ref<items::Item> item) override {
				return item != nullptr &&
				       item->isInstanceOf(
					           "com.shatteredpixel.shatteredpixeldungeon.plants."
					           "Plant$Seed");
			}

			void onSelect(spd::Ref<items::Item> item) override {
				if (item == nullptr) return;

				if (darts_ == nullptr) {
					spd::throwJavaException(
						"NullPointerException",
						"Dart::TipSelector::onSelect: curItem is null");
				}
				if (user_ == nullptr) {
					spd::throwJavaException(
						"NullPointerException",
						"Dart::TipSelector::onSelect: curUser is null");
				}

				const int maxToTip =
					std::min(darts_->quantity(), item->quantity() * 2);
				const int maxSeedsToUse = (maxToTip + 1) / 2;

				int singleSeedDarts = 0;
				std::vector<std::string> options;

				if (darts_->quantity() == 1) {
					singleSeedDarts = 1;
					options = {
						messages::Messages::get(Dart::staticMessageClass(),
						                        "tip_one")
							.str(),
						messages::Messages::get(Dart::staticMessageClass(),
						                        "tip_cancel")
							.str()};
				} else {
					singleSeedDarts = 2;
					if (maxToTip <= 2) {
						options = {
							messages::Messages::get(Dart::staticMessageClass(),
							                        "tip_two")
								.str(),
							messages::Messages::get(Dart::staticMessageClass(),
							                        "tip_cancel")
								.str()};
					} else {
						options = {
							messages::Messages::get(
								Dart::staticMessageClass(), "tip_all", maxToTip,
								maxSeedsToUse)
								.str(),
							messages::Messages::get(Dart::staticMessageClass(),
							                        "tip_two")
								.str(),
							messages::Messages::get(Dart::staticMessageClass(),
							                        "tip_cancel")
								.str()};
					}
				}

				const spd::Ref<TippedDart> tipResult =
					TippedDart::getTipped(static_cast<plants::Plant::Seed&>(*item),
					                     1);

				// Java's anonymous WndOptions (:316-362).
				class TipOptions : public windows::WndOptions {
				public:
					TipOptions(spd::Ref<watabou::noosa::Image> icon,
					           const std::string& title,
					           const std::string& message,
					           const std::vector<std::string>& opts,
					           spd::Ref<Item> seed, spd::Ref<Item> darts,
					           actors::hero::Hero* user, int maxTip,
					           int maxSeeds, int singleDarts)
					    : WndOptions(std::move(icon), title, message, opts),
					      seed_(std::move(seed)),
					      darts_(std::move(darts)),
					      user_(user),
					      maxToTip_(maxTip),
					      maxSeeds_(maxSeeds),
					      singleSeedDarts_(singleDarts),
					      optionCount_(static_cast<int>(opts.size())) {}

				protected:
					void onSelect(int index) override {
						windows::WndOptions::onSelect(index);

						if (index == 0 && optionCount_ == 3) {
							if (seed_->quantity() <= maxSeeds_) {
								seed_->detachAll(&user_->belongings.backpack);
							} else {
								seed_->quantity(seed_->quantity() - maxSeeds_);
							}

							if (maxToTip_ < darts_->quantity()) {
								darts_->quantity(darts_->quantity() - maxToTip_);
							} else {
								darts_->detachAll(
									&user_->belongings.backpack);
							}

							const spd::Ref<TippedDart> newDart =
								TippedDart::getTipped(
									static_cast<plants::Plant::Seed&>(*seed_),
									maxToTip_);
							if (!static_cast<Item&>(*newDart).collect()) {
								if (Dungeon::level == nullptr) {
									spd::throwJavaException(
										"NullPointerException",
										"Dart::TipOptions::onSelect: Dungeon."
										"level is null");
								}
								const spd::Ref<Heap> heap =
									Dungeon::level->drop(newDart, user_->pos);
								if (heap->sprite != nullptr) {
									heap->sprite->drop();
								}
							}

							user_->spend(1.0f);
							user_->busy();
							if (user_->sprite != nullptr) {
								user_->sprite->operate(user_->pos);
							}

						} else if ((index == 1 && optionCount_ == 3) ||
						           (index == 0 && optionCount_ == 2)) {
							seed_->detach(&user_->belongings.backpack);

							if (darts_->quantity() <= singleSeedDarts_) {
								darts_->detachAll(
									&user_->belongings.backpack);
							} else {
								darts_->quantity(darts_->quantity() -
								                 singleSeedDarts_);
							}

							const spd::Ref<TippedDart> newDart =
								TippedDart::getTipped(
									static_cast<plants::Plant::Seed&>(*seed_),
									singleSeedDarts_);
							if (!static_cast<Item&>(*newDart).collect()) {
								if (Dungeon::level == nullptr) {
									spd::throwJavaException(
										"NullPointerException",
										"Dart::TipOptions::onSelect: Dungeon."
										"level is null");
								}
								const spd::Ref<Heap> heap =
									Dungeon::level->drop(newDart, user_->pos);
								if (heap->sprite != nullptr) {
									heap->sprite->drop();
								}
							}

							user_->spend(1.0f);
							user_->busy();
							if (user_->sprite != nullptr) {
								user_->sprite->operate(user_->pos);
							}
						}
					}

				private:
					spd::Ref<Item> seed_;
					spd::Ref<Item> darts_;
					actors::hero::Hero* user_;
					int maxToTip_;
					int maxSeeds_;
					int singleSeedDarts_;
					int optionCount_;
				};

				scenes::GameScene::show(spd::makeRef<TipOptions>(
					spd::makeRef<sprites::ItemSprite>(item.get()),
					messages::Messages::titleCase(item->name()).str(),
					(messages::Messages::get(Dart::staticMessageClass(),
					                         "tip_desc", tipResult->name()) +
					 spd::String("\n\n") + tipResult->desc())
						.str(),
					options, item, darts_, user_, maxToTip, maxSeedsToUse,
					singleSeedDarts));
			}

		private:
			spd::Ref<Item> darts_;
			actors::hero::Hero* user_;
		};

		scenes::GameScene::selectItem(
			spd::makeRef<TipSelector>(Item::curItem, Item::curUser));
	}
}

// Java (:83-98).
int Dart::min(int32_t lvl) {
	if (bow != nullptr) {
		if (!isInstanceOf(kTippedDartName)) {
			if (Dungeon::hero == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"Dart::min: Dungeon.hero is null (Java NPE'd at "
					"Dungeon.hero.buff, Dart.java:86)");
			}
			if (Dungeon::hero->buff(kChargedShotName) != nullptr) {
				// crossbow dart damage + ability 50% base and scaling +
				// another +1 per level (ring of sharpshooting)
				return crossbowOf(bow)->dartMin() + 4 +
				       crossbowOf(bow)->buffedLvl() + lvl;
			}
		}
		// crossbow dart damage + another +1 per level
		return crossbowOf(bow)->dartMin() + lvl;
	}
	// 1 base, down from 2; scaling unchanged.
	return 1 + lvl;
}

// Java (:100-115).
int Dart::max(int32_t lvl) {
	if (bow != nullptr) {
		if (!isInstanceOf(kTippedDartName)) {
			if (Dungeon::hero == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"Dart::max: Dungeon.hero is null (Java NPE'd at "
					"Dungeon.hero.buff, Dart.java:103)");
			}
			if (Dungeon::hero->buff(kChargedShotName) != nullptr) {
				return crossbowOf(bow)->dartMax() + 4 +
				       crossbowOf(bow)->buffedLvl() + 2 * lvl;
			}
		}
		return crossbowOf(bow)->dartMax() + 2 * lvl;
	}
	// 2 base, down from 5; scaling unchanged.
	return 2 + 2 * lvl;
}

// Java (:119-130).
void Dart::updateCrossbow() {
	if (Dungeon::hero == nullptr) {
		bow = nullptr;
	} else if (Dungeon::hero->belongings.weapon() != nullptr &&
	           Dungeon::hero->belongings.weapon()->isInstanceOf(kCrossbowName)) {
		bow = Dungeon::hero->belongings.weapon();
	} else if (Dungeon::hero->belongings.secondWep() != nullptr &&
	           Dungeon::hero->belongings.secondWep()->isInstanceOf(
	               kCrossbowName)) {
		// player can instant swap anyway, so this is just QoL
		bow = Dungeon::hero->belongings.secondWep();
	} else {
		bow = nullptr;
	}
}

// Java (:132-134).
bool Dart::crossbowHasEnchant(actors::Char& owner) {
	return bow != nullptr && crossbowOf(bow)->enchantment != nullptr &&
	       owner.buff(kMagicImmuneName) == nullptr;
}

// Java (:136-143). SHADOW: Weapon::hasEnchant is not virtual, so a call
// through a MissileWeapon* binds the base (Dart.h documents it).
bool Dart::hasEnchant(const char* type, actors::Char* owner) {
	if (bow != nullptr && crossbowOf(bow)->hasEnchant(type, owner)) {
		return true;
	}
	return MissileWeapon::hasEnchant(type, owner);
}

// Java (:145-153).
float Dart::accuracyFactor(actors::Char* owner, actors::Char* target) {
	if (bow != nullptr) {
		if (owner == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Dart::accuracyFactor: owner is null (Java NPE'd at "
				"owner.buff, Dart.java:148)");
		}
		if (owner->buff(kChargedShotName) != nullptr) {
			return static_cast<float>(actors::Char::INFINITE_ACCURACY);
		}
	}
	return MissileWeapon::accuracyFactor(owner, target);
}

// Java (:155-166).
int Dart::proc(actors::Char* attacker, actors::Char* defender,
               int damage) {
	if (bow != nullptr && !processingChargedShot) {
		damage = crossbowOf(bow)->proc(attacker, defender, damage);
	}
	const int dmg = MissileWeapon::proc(attacker, defender, damage);
	if (!processingChargedShot) {
		processChargedShot(defender, damage);
	}
	return dmg;
}

// Java (:168-172).
int32_t Dart::throwPos(actors::hero::Hero* user, int32_t dst) {
	updateCrossbow();
	return MissileWeapon::throwPos(user, dst);
}

// Java (:174-180).
void Dart::onThrow(int32_t cell) {
	updateCrossbow();
	// we have to set this here, as on-hit effects can move the target we aim
	// at
	chargedShotPos = cell;
	MissileWeapon::onThrow(cell);
}

// Java (:184-211).
void Dart::processChargedShot(actors::Char* target, int dmg) {
	processingChargedShot = true;
	if (chargedShotPos != -1 && bow != nullptr &&
	    Dungeon::hero != nullptr &&
	    Dungeon::hero->buff(kChargedShotName) != nullptr) {
		if (Dungeon::level == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Dart::processChargedShot: Dungeon.level is null (Java NPE'd "
				"at Dungeon.level.passable, Dart.java:188)");
		}
		// PathFinder.buildDistanceMap(chargedShotPos, Dungeon.level.passable,
		//     3); int[] distance = PathFinder.distance.clone();
		// The clone is necessary as some on-hit effects use PathFinder.
		spd::game::com::watabou::utils::PathFinder::buildDistanceMap(
			chargedShotPos, Dungeon::level->passable, 3);
		const std::vector<int32_t> distance =
			spd::game::com::watabou::utils::PathFinder::distance;

		// Java's anonymous VFX-priority Actor (:193-203): on the next frame it
		// credits an ability kill, then removes itself.
		class AbilityKillActor : public actors::Actor {
		public:
			AbilityKillActor(const spd::Ref<actors::Char>& ch,
			                 const spd::Ref<Item>& bow,
			                 const spd::Ref<actors::hero::Hero>& hero)
				: ch_(ch), bow_(bow), hero_(hero) {
				actPriority_ = VFX_PRIO;
			}

			const char* javaClassName() const override {
				return kChargedShotActorName;
			}

			spd::Ref<actors::Actor> self_;

		protected:
			bool act() override {
				if (!ch_->isAlive()) {
					// Java reads the static Dart.bow here; the port holds the
					// same Ref captured when the actor was scheduled.
					melee::MeleeWeapon::onAbilityKill(hero_.get(), ch_.get());
				}
				actors::Actor::remove(self_);
				self_ = nullptr;
				return true;
			}

		private:
			spd::Ref<actors::Char> ch_;
			spd::Ref<Item> bow_;
			spd::Ref<actors::hero::Hero> hero_;
		};

		for (const spd::Ref<actors::Actor>& a : actors::Actor::chars()) {
			actors::Char* const ch = a->asChar();
			if (ch == nullptr) continue;
			if (ch == target) {
				// The anonymous actor is an inner class of the Dart instance in
				// Java; here it holds the same Refs the scheduler holds.
				const spd::Ref<actors::Char> chRef =
					std::static_pointer_cast<actors::Char>(a);
				if (chRef->weak_from_this().expired()) {
					spd::throwJavaException(
						"IllegalStateException",
						"Dart::processChargedShot: the target has no shared "
						"owner, so Java's actor reference cannot be held");
				}
				const spd::Ref<AbilityKillActor> actor =
					spd::makeRef<AbilityKillActor>(chRef, bow,
					                              Dungeon::hero);
				actor->self_ = actor;
				actors::Actor::add(actor);
			} else {
				if (ch->pos < 0 ||
				    static_cast<size_t>(ch->pos) >= distance.size()) {
					spd::throwJavaException(
						"ArrayIndexOutOfBoundsException",
						"Dart::processChargedShot: pos %d outside the "
						"distance map", ch->pos);
				}
				if (distance[static_cast<size_t>(ch->pos)] !=
				    std::numeric_limits<int32_t>::max()) {
					proc(Dungeon::hero.get(), ch, dmg);
				}
			}
		}
	}
	chargedShotPos = -1;
	processingChargedShot = false;
}

// Java (:213-219). SHADOW: MissileWeapon::decrementDurability is not virtual
// (Dart.h documents it).
void Dart::decrementDurability() {
	MissileWeapon::decrementDurability();
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Dart::decrementDurability: Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero.buff, Dart.java:216)");
	}
	if (Dungeon::hero->buff(kChargedShotName) != nullptr) {
		Dungeon::hero->buff(kChargedShotName)->detach();
	}
}

// Java (:221-229).
void Dart::throwSound() {
	updateCrossbow();
	if (bow != nullptr) {
		watabou::noosa::Sample::instance().play(
			Assets::Sounds::ATK_CROSSBOW, 1.0f,
			spd::game::com::watabou::utils::Random::Float(0.87f, 1.15f));
	} else {
		MissileWeapon::throwSound();
	}
}

// Java (:231-244).
spd::String Dart::info() {
	updateCrossbow();
	if (bow != nullptr && !bow->isIdentified()) {
		// While the bow is unidentified, temporarily swap in a fresh Crossbow
		// so the text cannot leak its identity.
		const spd::Ref<Item> realBow = bow;
		bow = spd::makeRef<melee::Crossbow>();
		const spd::String info = MissileWeapon::info();
		bow = realBow;
		return info;
	}
	return MissileWeapon::info();
}

// Java (:246-249).
bool Dart::isUpgradable() {
	return false;
}

// Java (:251-254).
bool Dart::isIdentified() {
	return true;
}

// Java (:256-259).
int32_t Dart::defaultQuantity() {
	return 2;
}

// Java (:261-264): half normal value.
int Dart::value() {
	return spd::Math::round(static_cast<float>(MissileWeapon::value()) / 2.0f);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Dart::javaClassName() const {
	return kName;
}

const messages::MessageClass* Dart::staticMessageClass() {
	static const messages::MessageClass kDartClass{
		kName, MissileWeapon::staticMessageClass()};
	return &kDartClass;
}

const messages::MessageClass* Dart::messageClass() const {
	return staticMessageClass();
}

bool Dart::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MissileWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered =
	SPD_REGISTER_CLASS(
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts."
		"Dart",
		Dart);

}  // namespace

}  // namespace darts
}  // namespace missiles
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
