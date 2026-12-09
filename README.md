# CompanionVATS.dll

The source of `CompanionVATS.dll`, the xNVSE plugin that ships with the **Companion VATS** mod for Fallout: New
Vegas and Tale of Two Wastelands. The mod lets you aim at an enemy, press a key, and have your companions run a
VATS-style attack of their own, shown over their shoulder.

- The mod (download, install, requirements): **[Companion VATS on Nexus Mods](https://www.nexusmods.com/newvegas/mods/100970)**
- This repository holds the plugin only. The mod's scripts, menus and settings ship on Nexus.

## What the plugin does

During a Companion VATS turn the mod's scripts name one **focus pair**: the companion whose turn it is and its
target (`CVATSSetFocus`), and clear it when the turn ends (`CVATSClearFocus`). Every hook below acts **only for that
companion and that target**. Nobody else's detection, aim, weapons or projectiles change, and with no turn running
each hook costs one compare and calls the game's own function unchanged.

The hooks are MinHook trampolines on functions of the Steam `FalloutNV.exe` 1.4.0.525. The plugin refuses to load on
any other runtime and in the GECK.

| # | Game function hooked | What changes, for the focus pair only |
|---|---|---|
| 1 | `Actor::GetDetectionLevelAgainstActor` (0x8A0D10) | The companion detects its target at any distance: the distance passed to the detection formula is capped. Light, sneaking and the rest still count. |
| 2 | `AiFormulas::GetActorDetectedTarget` (0x642ED0) | The detection formula's line-of-sight term counts as in sight (works with 1). |
| 3 | `CombatUtilities::ComputeOptimalWeaponRanges` (0x9A9180) | The weapon's max ranges reach far enough that the target is "in range", so the companion aims instead of walking closer. |
| 4 | `CombatUtilities::CalculateProjectileLOS` (0x9A6E90) | The companion's shot trace sees nothing in the way, so it fires instead of walking around a railing or a fellow companion. |
| 5 | `CombatController::GetTargetedPoint` (0x9807F0) | While the script has set an aim point (`CVATSSetAimPoint`: the chosen body part), the combat controller returns it, so each scripted shot launches toward that part. |
| 6 | `Projectile::IsValidImpact` (0x9C2C80) | The bullet cam's bullet (`CVATSSetBullet`), and while `CVATSPinShots 1` every projectile the companion fires, can strike only the target, so it flies through other actors and scenery to the part. |
| 7 | `Projectile::Launch` (0x9BCA60) | With an aim point set, the companion's shot flies on the exact line from the muzzle to the aim point, with no spread cone. `CVATSSetPellets` spreads a shotgun's missed pellets visibly wide. Each round of a burst is counted here. |
| 8 | `Actor::QueueAttack` (0x8935F0) | While `CVATSBlockAttacks 1`, the companion's AI queues no attacks of its own: the scripted shot is the only one. Reload and jam animations still pass; `CVATSAllowAttack` lets a set number through. |
| 9 | `Actor::SetIronSights` (0x8BB650) | While the attack block is on, a call that would lower the companion's sights raises them instead (not while it draws, holsters or reloads), so it aims down the sights at any distance. |
| 10 | `CombatController::SetActionProcedure` / `SetMovementProcedure` (0x980110 / 0x9801B0) | Log only: the combat procedures the companion is given during its turn are written to `CompanionVATS.log`. Changes nothing. |
| 11 | `CombatActionMove::GetCost` / `CombatActionMoveAndAttackRanged::GetCost` (0x97BCC0 / 0x97C310) | While the attack block is on, the combat planner's move actions cost the maximum, so the companion stands and shoots. |

Not a hook: each frame while a pair is set (xNVSE's MainGameLoop message), the companion's reload and equip speeds
are scaled by 1 / the world's time multiplier (at most x10), so a reload or draw in the slowed turn takes the real
time it would at normal speed. The game's own `Actor::SetReloadSpeed` / `SetEquipSpeed` put the values back when the
pair moves or clears.

At load the plugin also renames the mod's debug log `CompanionVATS_chance.txt` to `CompanionVATS_chance.old.txt`, so
it does not grow across sessions. It writes its own log, `CompanionVATS.log`, next to the game (or in Mod Organizer
2's overwrite folder). `CVATSFocusInfo` reports which hooks are still in place, so a plugin loaded later that writes
over one of them is named there.

The full reasoning for each hook, with the structure offsets used, is in the comments at the top of
[`src/main.cpp`](src/main.cpp). (`HISTORY nn` in those comments refers to the mod's own development log, which is
not published.)

## Script commands and opcodes

The plugin's official xNVSE opcode range is **0x435D-0x436C** (16 opcodes). Commands are registered in this order
from the base, which never changes:

| Opcode | Command | Returns / does |
|---|---|---|
| 0x435D | `CVATSSetFocus <companion> <target>` | 1 when the focus pair is set |
| 0x435E | `CVATSClearFocus` | 1; clears the pair and everything below that is "cleared with the focus" |
| 0x435F | `CVATSFocusInfo` | Bits of the hooks in place: 1 detection, 2 formula, 4 range, 8 line of fire, 16 aim point, 32 bullet, 64 no spread, 128 no own attacks, 256 sights, 512 / 1024 no moving (2047 = all) |
| 0x4360 | `CVATSSetAimPoint <x> <y> <z>` | 1; the point the companion's shots go to |
| 0x4361 | `CVATSSetBullet <projectile>` | 1; the bullet cam's bullet, which strikes only the target |
| 0x4362 | `CVATSClearBullet` | 1 |
| 0x4363 | `CVATSPinShots <0/1>` | 1; the companion's shots strike only the target, from their spawn |
| 0x4364 | `CVATSSetWorldFOV <fov>` | The world field of view before the call; sets it at once (the bullet cam's zoom). 0 or less only reads it |
| 0x4365 | `ref.CVATSReload <weapon> <anim> <mod>` | 1 when reloaded, by the engine's own `Actor::ReloadWeapon`. anim 0 silent, 1 as the AI does, 2 plays the reload at once; mod 1 counts a magazine mod |
| 0x4366 | `CVATSBlockAttacks <0/1>` | 1; the companion's AI queues no attacks of its own |
| 0x4367 | `CVATSAllowAttack <n>` | 1; the next n attacks it queues pass the block |
| 0x4368 | `CVATSAttacksLeft` | The attacks still allowed through the block |
| 0x4369 | `ref.CVATSAttack <weapon>` | 1 when the engine queued the attack with the weapon's attack animation; 0 if refused or jammed |
| 0x436A | `ref.CVATSBurst <weapon> <rounds>` | Rounds launched so far of an automatic weapon's burst by the engine's own firing; call each frame until it returns the count. 0 ends it |
| 0x436B | `CVATSSetPellets <landed>` | 1; of the next shot, the first `landed` projectiles go to the aim point, the rest visibly wide. -1 = all on the line |
| 0x436C | (reserved) | |

**If you fork this plugin, do not register commands in the range 0x435D-0x436C.** It is assigned to Companion VATS
by the xNVSE team, and two plugins on the same opcodes break each other's scripts. Ask the xNVSE team for your own
range, and please give your DLL a different file name and plugin name. (The GPL can't require this; it is a
request.)

## Building

Needs Windows, [Visual Studio](https://visualstudio.microsoft.com/) 2022 or later with the **Desktop development with
C++** workload (its MSVC, CMake and Ninja are used), and git.

```
git clone --recursive https://github.com/Komacheee/CompanionVATS-plugin.git
cd CompanionVATS-plugin
build.cmd
```

The DLL is `build\CompanionVATS.dll`, a 32-bit (x86) Release build with the static C runtime, so players need no
Visual C++ redistributable. `build.cmd "<folder>"` also copies it to a folder, for example your mod manager's
`Companion VATS\nvse\plugins`; close the game first, as it locks the DLL. Visual Studio is found with `vswhere`; set
`VS=<install folder>` to choose one. Already cloned without `--recursive`? Run `git submodule update --init`.

## Third-party code and licences

- **[MinHook](https://github.com/TsudaKageyu/minhook)** by Tsuda Kageyu (BSD 2-Clause licence; it bundles the Hacker
  Disassembler Engine by Vyacheslav Patkov, also BSD), a git submodule in `third_party/minhook`, pinned to the commit
  the shipped DLL is built from. It is compiled into the DLL; both licences are in
  `third_party/minhook/LICENSE.txt` and go with every binary release.
- **[xNVSE](https://github.com/xNVSE/NVSE)**: no xNVSE code is included or needed. `src/main.cpp` re-declares the few
  plugin API structures it uses (`NVSEInterface`, `CommandInfo` and others) with the layouts of xNVSE's
  `PluginAPI.h` and `CommandTable.h`, so it builds without the xNVSE source.
- Game function addresses and signatures come from the byte-matching decompilation of `FalloutNV.exe` 1.4.0.525,
  [momusdigital/fnv_decomp](https://github.com/momusdigital/fnv_decomp), and are cited in the comments. No game code
  or data is included.

## Licence

Copyright (C) 2026 Komacheee. Licensed under the **GNU General Public License v3.0 or later**: see
[`LICENSE`](LICENSE). You may share and change it; a fork you distribute must stay under the GPL with its source
available.

The plugin's code was written with AI assistance; the mod's design and the in-game testing are the author's.
