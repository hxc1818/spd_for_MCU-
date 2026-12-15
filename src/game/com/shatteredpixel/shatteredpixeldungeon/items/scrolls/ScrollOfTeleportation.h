// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// ScrollOfTeleportation (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/
//   ScrollOfTeleportation.java (347 lines) for the headless item core:
//
//   * doRead() (:60-70): teleportPreferringUnseen(curUser) then identify().
//     The backpack detach and the READ sound are unported (Bag, Sample);
//     readAnimation() is only reached when a real sprite exists.
//   * teleportToLocation(Char, int) (:72-92): the path-distance check, the
//     passable/avoid target check, the occupied-target check, appear(),
//     occupyCell() and the Roots detach are real. GLog and the hero-only
//     Dungeon.observe()/GameScene.updateFog() tail keep their Java shape:
//     observe() is a loud stub with a test seam, updateFog is rendering.
//   * teleportChar(Char) / teleportChar(Char, Class) (:94-140): the
//     RegularLevel-vs-plain-level split, the IMMOVABLE/isImmune gate, the
//     bounded randomRespawnCell retry (secret cells skipped), and the move.
//   * teleportPreferringUnseen(Hero) (:142-225): the room walk, the
//     SpecialRoom entrance-door skip rules, the unseen-candidate list, and
//     the secret-door discovery branch (Level::discover is real; the tilemap
//     repaint, audio and particle VFX are skipped).
//   * teleportInNonRegularLevel(Char, boolean) (:227-290): the
//     PathFinder distance flood over passable (AND openSpace for LARGE
//     chars), the not-seen > not-visible > visible priority, and the move.
//   * appear(Char, int) (:292-323): the real part is Char::move(pos, false);
//     every other statement is CharSprite/particle/audio/Camera work.
//   * appearVFX(Char) (:325-341): the real part is occupyCell(); the rest is
//     sprite/audio work.
//   * value() (:343-346): 30 * quantity once known, Scroll's price otherwise.
//
// -fno-rtti SEAMS (Java's `instanceof` / Class arguments):
//   * `ch instanceof RegularLevel` -> Level::asRegularLevel() (Level.h).
//   * `r instanceof SpecialRoom` -> Room::isInstanceOf(SpecialRoom's name).
//   * `r instanceof SecretRoom` -> the same with SecretRoom's name.
//   * `r instanceof VaultTreasureRoom` -- VaultTreasureRoom is NOT ported, so
//     its branch is guarded by isInstanceOf too: an unported class can never
//     be the runtime class of an object (Room.h), so the branch is false
//     until the class lands. No VaultTreasureRoom header is included.
//   * `ch.isImmune(Class source)` -> Char::isImmune(Char::DamageSource)
//     with the source's dotted class name (Char.h documents the token).
//
// NOT PORTED (each is skipped only because it has no headless state):
//   * GLog messages, Sample audio, CellEmitter/Speck particles, CharSprite
//     motion/alpha/place and Camera follow -- rendering, audio and the
//     message log.
//   * GameScene.updateFog()/discoverTile() -- tilemap rendering.
//   * detach(curUser.belongings.backpack) in doRead() -- Belongings has no
//     Backpack Bag in the port (the sibling scrolls document the same
//     limitation), so the scroll is not consumed.
//
// BUNDLE: ScrollOfTeleportation adds no save keys (Item's format is the whole
// item).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/Scroll.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {

class ScrollOfTeleportation : public Scroll {
public:
	const char* javaClassName() const override;

	// Java's instance initializer (:55-57): only the asset icon, so nothing
	// survives headless.
	ScrollOfTeleportation();
	~ScrollOfTeleportation() override = default;

	// Java (:60-70).
	void doRead() override;

	// Java (:72-92).
	static bool teleportToLocation(actors::Char& ch, int pos);

	// Java (:94-96).
	static bool teleportChar(actors::Char& ch);
	// Java (:98-140). `source` is a Class in Java; -fno-rtti uses the dotted
	// Java class name.
	static bool teleportChar(actors::Char& ch, const char* sourceClassName);

	// Java (:142-225).
	static bool teleportPreferringUnseen(actors::hero::Hero& hero);

	// Java (:292-323). Real state change: Char::move(pos, false).
	static void appear(actors::Char& ch, int pos);

	// Java (:325-341). Real state change: Level::occupyCell(ch).
	static void appearVFX(actors::Char& ch);

	// Java (:343-346).
	int value() override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

private:
	// Java (:227-290). The letter of Java's algorithm, with the unported
	// visual/audio tail skipped.
	static bool teleportInNonRegularLevel(actors::Char& ch, bool preferNotSeen);
};

}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
