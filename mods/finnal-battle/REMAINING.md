# The Finnal Battle: what remains

The port lives in `mods/finnal-battle/` (`host.c` plus the gates in `mod.json`). The original is
uGuardian's [The Finnal Battle](https://steamcommunity.com/sharedfiles/filedetails/?id=2604058078);
its C# source is at <https://github.com/uGuardian/FinnalBattle> (branch `FinnalBattle`). The Switch
build cannot load the mod's DLL, so every behaviour is re-implemented in the host.

## Done

- Waves 1-12: the original's unit lists per wave, spawned through `StageController.AddNewUnit`.
- Per-unit spawn setup: passives `OnCreated` / `OnUnitCreated` / `OnWaveStart`, emotion level,
  5 light, 4 cards, per-unit `FormationPosition` clones, and the index dance.
- Layout: `PosShuffle` (a square grid over the field, or the scatter), index assignment, portraits
  (5-9, extras 5), `ChangeScale(L)`, `ReturnToFormationByBlink`.
- Per-round `CleanUp`: dead enemies unregistered (or parked from phase 7), indices and portraits
  refreshed, map/camera/UI rebuilt.
- Floor transitions and map changes, including the Angela unit for the last floor
  (her ego cards are not ported).
- Passive handling: vtable identification, the map's null replacements (1410014, 230013), class
  neutralization of the empty replacements (150037, 230124, 1300001, 151139), the emotion-bonus
  write cancelled for the map overrides (150036, 150037, 230124, 1300001, 151139).
- Settings: Scatter Mode, Pluto Off, Dice Speed Up, Xiao Powernull Start / Cooldown, Hardmode Head
  option 2 (draw 8 / light 12).
- Crying Children: card edits at spawn (42005-42008), damaged skins and 60 HP loss for 42101 /
  42201, the map manager's phase-5 stage manager taken over in the single-unit phase.
- Phase-5 targeting overrides (`HideEnemyTarget`, `BlockEnemyAggroChange`,
  `IsHideDiceAbilityInfo`).
- Special-unit cards for the Crying trio (`PassiveAbility_240028` card sets).

## Remaining

### Map

- **The map reverts after the Xiao switch (phase 7).** The log shows two `StartMapChangingEffect`
  calls one frame apart, then the floor map back on screen. The special map change now logs
  `phase N special map X ok=Y current ... bgm N`; trace which change wins and why the floor map is
  re-enabled (the stage's map list order at runtime is the first thing to check).
- **BGM per phase.** The map's own BGM is set by `ChangeToSpecialMap`, and phases 10 / 12 / 13 now
  call `ChangeToBlackSilenceTheme` / `ChangeToFinalFinalBinahTheme(0)`. Still missing: the custom
  clips of phase 9 (Argalia theme) and phase 11 (`CurrentPlayingTheme.loop = true`), and the
  Love Town theme that keeps playing into the Crying Children (probably needs `EndBgm` before the
  change).
- **Dialogs.** `MultiDialougeHandler` (`MDH`) and its dialog id lists per phase are not ported,
  so none of the scripted dialogue plays.
- **Map-manager swaps.** The original sets `mapCache._stageManager`, `_dlgIdList` and `_bInit` by
  reflection for phases 5 / 6 / 8 / 10; only the Crying phase's manager is taken over here.
- **Angela's ego cards.** After the Angela unit joins: remove her ego hand, add 9910020 and
  9910011-19 by phase, the Cogito buf at phase 12 and its removal at 13.

### Stage managers

- **Crying Children.** The takeover is in, but `ChangeToBasic` (five-unit phase when the trio
  dies), `ChildDiceEffect`, `SetAllWeak`, the dialog lists and the `240528` stun are not.
- **Black Silence.** Not ported: the pseudo manager (`curPhase = THIRD`,
  `thirdPhaseElapsed = -1`), `StartPhaseRound` / `CheckPhase` / `CheckThirdPhasePattern`, and its
  dialog lists. It drives 170201 / 170211.
- **Final Final.** Not ported: its phase machine, turn counts and effects, and `FFH_Active`.

### Passives

- 170201 / 170211: card sets (need the Black Silence phase).
- 230028 (Philip): mod-only bufs (`PhilipBuf1-4`) and map changes.
- 250227: the teleport timer component and its effect.
- 240528: the command list the Crying manager stuns from.
- 150036: `_speedDiceNumAdder` and the damaged motion beyond the cancelled emotion bonus.
- 150138: the extra burn application.
- 150238: the countdown buf the Finnal version shows while waiting.
- 170101: its Finnal version is effectively a no-op (its `CreateEnemys` returns at once).

### Settings

- Child Immobilize Nerf: needs the Crying manager's round-start stun.
- Hardmode Head option 1 (random order): needs skipping the base `OnRoundStartAfter`.

### Known limits

- Target arrows: the fixed pools (25 ally, 25 enemy, 30 parrying) are smaller than the target list,
  so only the first entries draw; the index is clamped so nothing aborts.
- Only five enemies can hold distinct slots (0-4); the rest share index 0 and portrait 5, as on PC.
- `SetEmotionLevel` caps at 5 and the emotion coin slot index is clamped, as the mod expects.
