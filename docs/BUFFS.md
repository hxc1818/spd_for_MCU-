# Buffs: inventory and dependency classification

Reference: `shattered-pixel-dungeon` at v4.0.3 (the version this port targets).
The batch this file documents ports the concrete `actors.buffs` classes whose
logic is expressible on the already-ported base (`Buff`, `FlavourBuff`,
`CounterBuff`, `Char`, `Actor`, `Hero` core, `Mob` core, `Level`, `Dungeon`,
`Messages`, item foundation).

## Current status (Wave 53; unchanged through Wave 56; `BlobImmunity`'s
immunity list completed in Wave 57)

Every Java file in `actors.buffs` has a C++ counterpart: all 88 `*.java` files
under `core/src/main/java/.../actors/buffs/` match a header in
`src/game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/`, and the
generated class registry carries no buff stub. Individual buffs may still keep
a documented seam for an unported visual/UI branch (the owning file names it);
the batch sections below are the record of when each group landed, so their
"not ported" lists are historical.

## Rules

* A buff is **ported** when every Java statement is either implemented or a
  documented, loud refusal on an unported *visual/UI* branch (`fx`, `tintIcon`,
  a sprite status line). Sprite branches are guarded by `sprite != nullptr`,
  the only representable state being a null sprite (Char.h's policy).
* A buff is **blocked** when an unconditional part of its logic needs an
  unported engine class or an unported member of `Char`/`Hero`/`Mob`. It is NOT
  half-ported: the generated registry keeps Java's `unportedClass()` stub,
  which aborts naming the class if a save asks for it.
* A buff is **deferred** when it is portable today but has no ported caller in
  this batch (it can land without any new base-class work).

## Ported in this batch (30 concrete classes + 1 nested)

| Buff | Base | Ported content beyond the base |
| --- | --- | --- |
| `Slow` | FlavourBuff | `DURATION`, NEGATIVE/announced, TIME icon, fade |
| `Speed` | FlavourBuff | `DURATION` |
| `Haste` | FlavourBuff | `DURATION`, POSITIVE, HASTE icon, fade |
| `Chill` | FlavourBuff | detaches Burning, `speedFactor()`, FROST icon, fade, desc |
| `Recharging` | FlavourBuff | `DURATION`, POSITIVE, RECHARGING icon, fade, `remainder()` |
| `Adrenaline` | FlavourBuff | `DURATION`, POSITIVE/announced, UPGRADE icon, fade |
| `Cripple` | FlavourBuff | `DURATION`, NEGATIVE/announced, CRIPPLE icon, fade |
| `Bless` | FlavourBuff | `DURATION`, POSITIVE/announced, BLESS icon, fade |
| `Daze` | FlavourBuff | `DURATION`, NEGATIVE/announced, DAZE icon, fade |
| `Hex` | FlavourBuff | `DURATION`, NEGATIVE/announced, HEX icon, fade |
| `Vulnerable` | FlavourBuff | `DURATION`, NEGATIVE/announced, VULNERABLE icon, fade |
| `Weakness` | FlavourBuff | `DURATION`, NEGATIVE/announced, WEAKNESS icon, fade |
| `Vertigo` | FlavourBuff | `DURATION`, NEGATIVE/announced, VERTIGO icon, fade |
| `Stamina` | FlavourBuff | `DURATION`, POSITIVE, HASTE icon, fade |
| `Roots` | FlavourBuff | `DURATION`, attach/detach of `Char.rooted`, flying refusal, ROOTS icon, fade |
| `Terror` | FlavourBuff | `object` (+`buffObject()`), bundle, TERROR icon, fade, `recover()` |
| `Sleep` | FlavourBuff | `SWS` |
| `SoulMark` | FlavourBuff | `DURATION`, NEGATIVE/announced, INVERT_MARK icon, fade |
| `Invulnerability` | FlavourBuff | `DURATION`, immunities, attaches detaching Paralysis/Frost, ANKH icon, fade |
| `Paralysis` | FlavourBuff | `DURATION`, `paralysed` counter, `processDamage()`, PARALYSIS icon, fade |
| `Paralysis$ParalysisResist` | Buff | damage decay, priority, immunity, bundle keys |
| `Invisibility` | FlavourBuff | `DURATION`, `invisible` counter, static `dispel()` |
| `Foresight` | FlavourBuff | `DURATION`, `DISTANCE`, hero attach hook, FORESIGHT icon, fade |
| `LostInventory` | Buff | attach/detach of `Belongings.lostInventory`, NOINV icon |
| `Fury` | Buff | `LEVEL`, HP-threshold act, FURY icon |
| `Doom` | Buff | NEGATIVE/announced, CORRUPT icon |
| `WandEmpower` | Buff | `dmgBoost`/`left`, `set()`, bundle, WAND icon, fade, text, desc |
| `AdrenalineSurge` | Buff | mutable `DURATION`, boost/interval, `reset()`/`delay()`, bundle |
| `PhysicalEmpower` | Buff | `dmgBoost`/`left`, `set()`, bundle, UPGRADE icon, fade, text, desc |
| `LockedFloor` | Buff | challenge-dependent `left`, act, `addTime`/`removeTime`, `regenOn()`, bundle |
| `SwarmIntelTracker` | Buff | mob scan, alert range, grace, bundle, TARGETED icon |

Every one is registered with `SPD_REGISTER_CLASS`; the generated registry no
longer carries a stub for them.

## Combat batch: 7 concrete buffs + 2 abstract bases

The `Char` combat family (attack/hit/damage, shield and DOT bookkeeping)
landed in this batch, so the buffs whose remaining dependencies were already
ported could be completed. Two of them are abstract bases, ported because the
combat code and `Char::add` query them by name:

| Buff | Base | Ported content beyond the base |
| --- | --- | --- |
| `ShieldBuff` | Buff | shield pool, set/inc/dec/absorbDamage, `processDamage` priority ordering, `needsShieldUpdate` |
| `AllyBuff` | Buff | `attachTo` alignment flip + PinCushion guard; `affectAndLoot` is a loud refusal |
| `Bleeding` | Buff (+DOTbuff) | level/source, `set`/`extend`, `act` decay, `totalIncomingDMG`, save keys |
| `Corrosion` | Buff (+DOTbuff) | growing damage, `set`/`extend`, `act`, `totalIncomingDMG`, source Class |
| `Corruption` | AllyBuff (+DOTbuff) | `corruptionHeal`, HT/100 per turn, `totalIncomingDMG`, partial_damage key |
| `Ooze` | Buff (+DOTbuff) | water wash-away, depth damage table, `set`/`extend`, `totalIncomingDMG` |
| `Poison` | Buff (+DOTbuff) | `set`/`extend`/`delay`, `act`, null-sprite attach quirk, `totalIncomingDMG` |
| `Barrier` | ShieldBuff | partial decay, `incShield`/`setShield` reset, save key |
| `Healing` | Buff | per-tick gated heal, best-of `setHeal`, pre-v4.0 save key |

`Buff.DOTbuff` is now a nested abstract C++ class plus the `asDOTbuff()` seam
(-fno-rtti has no `instanceof` against an interface).

Still blocked after the combat batch (8), with the first dependency that is
not combat:

* `Burning` -- `Blob`/`Fire` seeding, Hero item burning, Thief.
* `Berserk` -- `ActionIndicator`, Hero talents, `SpellSprite`, `Dungeon.fail`.
* `WellFed` -- `Hunger`'s constants plus `SaltCube` and the Hero resting flag.
* `Hunger` -- `SPDSettings`, `Document`, `GameScene`, `SaltCube`, `Shadows`, GLog.
* `Regeneration` -- Hero artifacts (`ChaliceOfBlood`), `SpiritForm`,
  `MagicImmune`, `SaltCube`.
* `TimeStasis` -- `Dungeon.observe()` on attach/detach and `Hunger`.
* `PrismaticGuard` -- Hero visible-enemy list, `PrismaticImage`, `PowerOfMany`.
* `MonkEnergy` -- `ActionIndicator`, the monk ability family and Hero talents.

## Not ported

Nothing in `actors.buffs` is left without a C++ port. The groups that used to
be listed here - the eight combat-family blockers, the Hero/Talent/artifact
surface, the scene/observe/fog layer, the mob-state seams, the item/imbue
classes and the deferred set - were resolved by later waves; the batch tables
above record the early ones. Remaining gaps inside a ported buff (usually a
sprite or indicator branch) are documented in that buff's own header.
