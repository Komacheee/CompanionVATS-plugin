// CompanionVATS.dll: the xNVSE plugin of the Companion VATS mod for Fallout: New Vegas.
// Copyright (C) 2026 Komacheee
// SPDX-License-Identifier: GPL-3.0-or-later
//
// This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public
// License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any
// later version. This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without
// even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public
// License for more details. You should have received a copy of the GNU General Public License along with this
// program (LICENSE). If not, see <https://www.gnu.org/licenses/>.
//
// Companion VATS plugin (xNVSE), HISTORY 83.
//
// One job: for the companion whose Companion VATS turn it is, and its target only, two engine checks are eased so
// its own combat AI aims at the target, wherever it stands (the script route proved both are needed, HISTORY
// 80-82, but could only change them for everyone: a weapon form, a game setting):
//  1. detection: when that companion's detection against that target is worked out
//     (Actor::GetDetectionLevelAgainstActor, 0x8A0D10), the distance handed to the detection formula
//     (AiFormulas::GetActorDetectedTarget, 0x642ED0, its 5th argument) is at most kNearDistance. Line of sight,
//     light, sneaking and the rest still count. Nobody else's detection changes.
//  2. range: when that companion's combat controller works out its weapon's optimal ranges
//     (CombatUtilities::ComputeOptimalWeaponRanges, 0x9A9180) while it targets that target, the max and absolute
//     max ranges reach at least kFarRange, so the target is "in range" and it attacks rather than walks in.
//     (HISTORY 105's min range 0, 1.08, taken out again in 1.09, HISTORY 110: it did not make Boone aim, and from
//     then on Sydney and Bittercup took about 4.4 s to aim, not 1.2.) 1.15 (HISTORY 138): the min range 0 again, with the
//     Firing Range's navmesh: Boone never aimed in three turns, close or far; 1.16 (HISTORY 139) took it out again.
//  3. line of fire (HISTORY 84): when that companion traces a shot (CombatUtilities::CalculateProjectileLOS,
//     0x9A6E90, TraceShot in CombatProcedureAttackRanged), nothing is in the way: with a railing or a fellow
//     companion in the line it held its fire and walked for a clear line. The bullet cam's bullet passes through
//     anyway; other shots strike what is there.
//  4. aim point (HISTORY 85): TESObjectWEAP::Fire (JIP FireWeaponEx) launches an NPC's shot only when its combat
//     controller gives an aim point (CombatController::GetTargetedPoint, 0x9807F0; only the ranged attack
//     procedure has one, and only while aiming or firing), else nothing, or a shot from the lowered gun. For that
//     companion, while the script has set one (CVATSSetAimPoint: the planned part's bone), the controller gives
//     that point: every scripted shot launches, toward the part, from any pose.
//  5. the bullet passes through (HISTORY 86): for the bullet cam's bullet (CVATSSetBullet), an impact counts only on
//     the target (Projectile::IsValidImpact, 0x9C2C80): the player, a fellow companion, railings, rocks, terrain
//     no longer destroy it, so it flies, visible, all the way to the part and strikes it there.
//     HISTORY 88: and, while the script asks (CVATSPinShots 1: a killing shot armed), every projectile the focus
//     companion fires (Projectile +0xFC, sourceRef), from its spawn: the engine's spawn-time trace struck a
//     companion standing beside the shooter before the script could name the bullet.
//  6. no spread (HISTORY 89): TESObjectWEAP::Fire adds a random cone (the weapon's spread, the actor's skill and
//     wobble) to each shot's heading and pitch, then launches it (Projectile::Launch, 0x9BCA60). For the focus
//     companion's shots, with an aim point set, the heading and pitch are the exact line from the muzzle to the aim
//     point and the cone offsets are 0: the bullet's tracer streak lies along its flight (it swung wide: Fly.gek
//     carries the bullet on the line, but the streak keeps the heading it was fired at).
//  7. no attacks of its own (HISTORY 130, 1.11): while the script asks (CVATSBlockAttacks 1, with the focus), the
//     focus companion's AI cannot queue an attack (Actor::QueueAttack, 0x8935F0, the NPC's attack request): the
//     scripted shot is the only one. Its own attack went off beside it (two rounds, two flashes, then its gun kick)
//     once the forced firing animation was gone (HISTORY 129). Reload and jam animation groups (173 - 222) still pass.
//     QueueAttack is also where an NPC's jam is rolled, so the mod's scripts roll that themselves (JamRoll.gek).
//     1.12 (HISTORY 132): CVATSAllowAttack <n> lets the next n attacks through the block: the companion's own attack
//     is the shot (its attack animation with the gun's kick, flash, sound, ammo, and the game's own jam roll), steered
//     by hooks 5 and 7 to the planned part. A queued attack counts; one that jams or is refused does not.
//     1.13 (HISTORY 133): held, its AI never asked (no attack came through in 4 shots), so ref.CVATSAttack <weapon>
//     queues the attack itself, on the script's cue: Actor::QueueAttack with the group the ranged attack procedure
//     passes (CombatProcedureAttackRanged: the weapon's attack animation, TESObjectWEAP +0x11D, 32 AttackRight if
//     none), past the block.
//     1.14 (HISTORY 135): an automatic weapon's burst, its own. ref.CVATSBurst <weapon> <rounds>, called each frame by
//     the script, does per call what the ranged attack procedure does for an automatic (UpdateRangedAttack): at the
//     burst's start its StartFiring (CombatProcedureAttackRanged::StartFiring, 0x9D1BC0: the process's sustained fire
//     on, BaseProcess +0x6E0 SetSustainedState, and its shot timer started, +0x434 SetStartShooting), then each frame
//     the engine's HighProcess::FireAtObject (0x9037E0): the rounds due at the weapon's fire rate (+0x438, the auto-
//     fire timer), and while its attack animation is at a point that takes one, those set (+0x43C) and the attack
//     queued (Actor::QueueAttack, past the block), sustained fire kept on. The attack-loop animation loops while
//     sustained fire is on (Animation's update: GetSustainedFire and anim action 2). Each of the actor's rounds is
//     counted at its launch (hook 7); at the last one sustained fire goes off, so the loop ends after it. The game
//     rolls its jam on each queued round, as for its AI.
//  9. sights at any distance (HISTORY 141, 1.17): an NPC raises its gun to its sights (Actor::SetIronSights, 0x8BB650,
//     thiscall: abIronSights, abPostAnim, abCheckAnimBlendOut) only when its target is farther than
//     fCombatIronSightsDistance x the weapon's Sight Usage (HighProcess::AimAtTarget; HISTORY 140: 812 x 1.5 = 1218 units
//     for Boone's rifle with the AI Merge), and fires from the hip closer. While the attack block is on (its turn), for
//     the focus companion a call that lowers the sights asks for them instead, unless it is drawing, holstering or
//     reloading (anim action 0, 1, 9, 15 - 17: BaseProcess +0x3E4).
// 10. a log only (HISTORY 142, 1.18): each procedure the focus companion's combat controller is given during its turn
//     (CombatController::SetActionProcedure, 0x980110, and SetMovementProcedure, 0x9801B0, thiscall: the procedure),
//     named by its vtable, to CompanionVATS.log: which action its combat planner picked (Boone ran at a close target
//     through his draw, HISTORY 141). Changes nothing. Not counted in CVATSFocusInfo.
// 11. no moving in the turn (HISTORY 143, 1.19): close up the game's combat planner picks its move actions (move and
//     shoot, or a move alone: Boone ran at the target or away, HISTORY 142); far off it stands and shoots. While the
//     attack block is on, for the focus companion the move actions' cost (CombatActionMove::GetCost, 0x97BCC0, and
//     CombatActionMoveAndAttackRanged::GetCost, 0x97C310, thiscall on the action: controller, action value) is the
//     planner's impossible cost (FLT_MAX, as the game gives a player teammate set to melee), so standing to shoot is
//     what is left. Bits 512 (move) and 1024 (move and shoot).
// 12. reloads at normal speed in a turn (HISTORY 181, 1.24; not a hook, nor a command): each frame (xNVSE's
//     MainGameLoop message) while a focus is set, the focus companion's reload speed (its Animation's
//     weaponReloadSpeed, +0x118, which Animation::Update gives the reload groups) is its own value times 1 / the
//     world's time multiplier (0x11AC3A0, the current one), at most x10: the world runs slowed (fPlaybackTimeMult,
//     0.3) and the reload plays at the speed it would at normal time, as the player's does in VATS. Its own value is
//     Actor::SetReloadSpeed's (0x8C17C0: Agility and the Adjust Reload Speed perks, written only at an equip or an
//     unequip); a change by the engine meanwhile is taken as its new own value. When the focus moves or clears,
//     Actor::SetReloadSpeed puts it back. 1.25 (HISTORY 182): CVATSSetFocus calls Actor::SetReloadSpeed for the
//     companion first, so a turn scales its reload speed as it is now (a perk or Agility change since its last equip).
//     1.26 (HISTORY 188): the same for its draw and holster: the Animation's equip speed (+0x11C, m_fEquipModifier,
//     which Animation::Update gives the Equip and Unequip groups, 24 and 25) is its own value x 1 / the time
//     multiplier, put back by Actor::SetEquipSpeed (0x8C1940: Agility and perks, as SetReloadSpeed). ED-E's draw
//     took about 7 real s at the world's 0.3, and the engine refuses an attack until it ends.
// Detection (HISTORY 85) also counts as in sight for the pair: the formula's line-of-sight argument (its 3rd: 0
// cuts the distance term to fSneakSoundLosMult, 0.25) at least 1, and the caller's line-of-sight result true.
// Addresses and signatures from the byte-matching decomp (github.com/momusdigital/fnv_decomp) of the Steam
// FalloutNV.exe 1.4.0.525. Hooks by MinHook trampolines, installed at load (the game's code is decrypted in memory
// by then, as for every NVSE plugin).
//
// Script commands (the pair is set by the mod's scripts at the start of each turn, cleared at its end):
//   CVATSSetFocus <companion> <target>   -> 1 when set
//   CVATSClearFocus                      -> 1
//   CVATSSetAimPoint <x> <y> <z>         -> 1: the point its shots go to (cleared with the focus)
//   CVATSSetBullet <projectile>          -> 1: the bullet cam's bullet; impacts only on the target
//   CVATSClearBullet                     -> 1
//   CVATSPinShots <0/1>                  -> 1: the focus companion's shots strike only the target, from spawn
//   CVATSFocusInfo                       -> hooks: 1 detection, 2 formula, 4 range, 8 line of fire, 16 aim point,
//                                           32 bullet, 64 no spread, 128 no own attacks, 256 sights, 512 / 1024 no
//                                           moving (2047 = all; 511 before 1.19, 255 before 1.17, 127 before 1.11)
//   CVATSSetWorldFOV <fov>               -> the world FOV setting before the call (1.07, HISTORY 101: the fly-by
//                                           zoom); 0 or less only reads it
//   ref.CVATSReload <weapon> <anim> <mod> -> 1 when reloaded (1.10, HISTORY 120): the engine's own reload of the
//                                           actor's weapon (Actor::ReloadWeapon, 0x8A8420): the magazine filled to the
//                                           clip size or the ammo it carries, whichever is less; anim 1 also plays the
//                                           reload animation (as its AI does), 0 fills it silently; mod 1 counts the
//                                           weapon's magazine mod (TESObjectWEAP::GetClipRounds' bModValue).
//                                           1.22 (HISTORY 150): anim 2 plays the reload at once for any weapon (1
//                                           does only for an automatic; a pistol's is stored for after its next attack)
//   CVATSBlockAttacks <0/1>              -> 1 (1.11, HISTORY 130): the focus companion's AI queues no attacks of its own
//                                           (cleared with the focus)
//   CVATSAllowAttack <n>                 -> 1 (1.12, HISTORY 132): the next n attacks it queues pass the block (0 shuts
//                                           it again; cleared with the focus)
//   CVATSAttacksLeft                     -> the attacks still allowed (1.12)
//   ref.CVATSAttack <weapon>             -> 1 when the attack was queued (1.13, HISTORY 133): the engine's
//                                           Actor::QueueAttack for the actor with the weapon's attack group; 0 when
//                                           the engine refused it (not ready, no ammo, mid-reload) or it jammed
//   ref.CVATSBurst <weapon> <rounds>     -> the rounds of the burst launched so far (1.14, HISTORY 135): an automatic
//                                           weapon's burst of that many rounds, by the engine's own firing; call it
//                                           each frame until it returns the count. rounds 0 ends it (and returns the
//                                           count). A high-process actor only. Ended too when the focus is set or cleared.
//                                           1.20 (HISTORY 145): counted per projectile launched, so for a weapon with
//                                           several projectiles a shot the script passes rounds x projectiles
//   CVATSSetPellets <landed>             -> 1 (1.23, HISTORY 154, opcode 0x436B): the pellets of the focus companion's
//                                           next shot, with an aim point set: the first <landed> projectiles launched
//                                           go within 6 units of the aim point, the rest 55 to 100 units wide of it, a
//                                           random way (the script's roll, Shot.gek, made the damage). Each call starts
//                                           the count again; -1 (and the focus cleared) = every projectile on the line
//
// Self-contained: declares only the few xNVSE structures it needs, with the layouts of xNVSE's PluginAPI.h and
// CommandTable.h (third_party/xnvse).

#include <windows.h>
#include <cstdio>
#include <cstdarg>
#include <cstdint>
#include <cmath>
#include "MinHook.h"

typedef uint32_t UInt32;
typedef uint16_t UInt16;
typedef uint8_t UInt8;

// ---- xNVSE declarations (layouts from PluginAPI.h / CommandTable.h) ---------------------------------------------
struct TESObjectREFR;
struct Script;
struct ScriptEventList;

struct ParamInfo
{
	const char *typeStr;
	UInt32 typeID;
	UInt32 isOptional;
};

#define COMMAND_ARGS ParamInfo *paramInfo, void *scriptData, TESObjectREFR *thisObj, TESObjectREFR *containingObj, \
	Script *scriptObj, ScriptEventList *eventList, double *result, UInt32 *opcodeOffsetPtr

typedef bool (*Cmd_Execute)(COMMAND_ARGS);

struct CommandInfo
{
	const char *longName;   // 00
	const char *shortName;  // 04
	UInt32 opcode;          // 08
	const char *helpText;   // 0C
	UInt16 needsParent;     // 10
	UInt16 numParams;       // 12
	ParamInfo *params;      // 14
	Cmd_Execute execute;    // 18
	void *parse;            // 1C (null: xNVSE's default parser)
	void *eval;             // 20
	UInt32 flags;           // 24
};

struct PluginInfo
{
	enum { kInfoVersion = 1 };
	UInt32 infoVersion;
	const char *name;
	UInt32 version;
};

struct NVSEInterface
{
	UInt32 nvseVersion;
	UInt32 runtimeVersion;
	UInt32 editorVersion;
	UInt32 isEditor;
	bool (*RegisterCommand)(CommandInfo *info);
	void (*SetOpcodeBase)(UInt32 opcode);
	void *(*QueryInterface)(UInt32 id);
	UInt32 (*GetPluginHandle)(void);
	bool (*RegisterTypedCommand)(CommandInfo *info, UInt8 retnType);
	const char *(*GetRuntimeDirectory)();
	UInt32 isNogore;
};

struct NVSEScriptInterface
{
	void *CallFunction;
	void *GetFunctionParams;
	bool (*ExtractArgsEx)(ParamInfo *paramInfo, void *scriptDataIn, UInt32 *scriptDataOffset, Script *scriptObj,
		ScriptEventList *eventList, ...);
};

// 1.24: the messaging interface (PluginAPI.h NVSEMessagingInterface), for the MainGameLoop message
struct NVSEMessage
{
	const char *sender;
	UInt32 type;
	UInt32 dataLen;
	void *data;
};
struct NVSEMessagingInterface
{
	UInt32 version;
	bool (*RegisterListener)(UInt32 listener, const char *sender, void (*handler)(NVSEMessage *msg));
	bool (*Dispatch)(UInt32 sender, UInt32 messageType, void *data, UInt32 dataLen, const char *receiver);
};
enum { kInterface_Messaging = 2, kMessage_MainGameLoop = 20 };  // PluginAPI.h: the 21st NVSE message (xNVSE, kVersion 4)
enum { kInterface_Script = 6 };            // PluginAPI.h: Serialization 0, Console 1, Messaging 2, CommandTable 3,
                                           // StringVar 4, ArrayVar 5, Script 6
enum { kParamType_Integer = 0x01, kParamType_Float = 0x02, kParamType_ObjectID = 0x03, kParamType_ObjectRef = 0x04,
	kParamType_Actor = 0x06 };
static const UInt32 kRuntime_1_4_0_525 = 0x040020D0;  // RUNTIME_VERSION_1_4_0_525, nvse_version.h
static const UInt32 kPluginVersion = 126;             // 1.26: GetPluginVersion "CompanionVATS"
static const UInt32 kOpcodeBase = 0x435D;             // OFFICIAL (HISTORY 93): CompanionVATS' range 435D-436C (16), assigned
                                                      // on the xNVSE Discord 2026-11-24. Never change it, nor the order the
                                                      // commands are registered in: new commands go after the last one

// ---- game layouts (xNVSE GameForms.h / GameProcess.h) ------------------------------------------------------------
static inline UInt32 RefID(const void *form) { return form ? *(const UInt32 *)((const char *)form + 0x0C) : 0; }
static inline void *CtrlOwner(const void *ctrl) { return *(void *const *)((const char *)ctrl + 0xBC); }   // packageOwner
static inline void *CtrlTarget(const void *ctrl) { return *(void *const *)((const char *)ctrl + 0xC0); }  // packageTarget

// ---- state -------------------------------------------------------------------------------------------------------
static volatile UInt32 g_compID = 0;    // the companion whose turn it is (0: none)
static volatile UInt32 g_targetID = 0;  // its target
static thread_local bool t_inPair = false;
static UInt32 g_hooks = 0;              // 1 detection, 2 formula, 4 range, 8 line of fire, 16 aim point
static bool g_hooksLogged = false;      // a hook lost to another plugin, logged once a session (LiveHooks)
static volatile bool g_aimSet = false;  // the pair's aim point (CVATSSetAimPoint)
static float g_aimX = 0, g_aimY = 0, g_aimZ = 0;
static volatile UInt32 g_bulletID = 0;  // the bullet cam's bullet (CVATSSetBullet)
static volatile bool g_pinShots = false; // the focus companion's shots pinned (CVATSPinShots)
static volatile bool g_blockAttacks = false; // the focus companion queues no attacks of its own (CVATSBlockAttacks)
static volatile int g_allowAttacks = 0;      // attacks let through the block (CVATSAllowAttack, 1.12)
static volatile int g_pellets = -1;          // 1.23: projectiles of the next shot that land (CVATSSetPellets; -1 all on the line)
static volatile int g_pelletIdx = 0;         // projectiles launched since that call
static UInt32 g_rng = 0x9E3779B9u;           // xorshift32, for the pellets' scatter
static float Rand01()
{
	g_rng ^= g_rng << 13;
	g_rng ^= g_rng >> 17;
	g_rng ^= g_rng << 5;
	return (float)(g_rng & 0xFFFFFF) / 16777216.0f;
}
static inline void *ProjSource(const void *proj) { return *(void *const *)((const char *)proj + 0xFC); }
static inline void *ActorProcess(const void *actor) { return *(void *const *)((const char *)actor + 0x68); }
// 1.14: the companion's own burst (CVATSBurst)
static void *volatile g_burstActor = nullptr;
static volatile UInt32 g_burstID = 0;
static volatile int g_burstRounds = 0;    // rounds asked for
static volatile int g_burstFired = 0;     // its rounds launched since the burst began (hook 7)
static volatile int g_burstQueued = 0;    // attacks queued for it (hook 8)
static volatile bool g_burstPass = false; // FireAtObject running: its attack passes the block
static NVSEScriptInterface *g_script = nullptr;

static const float kNearDistance = 256.0f;   // the distance the detection formula sees for the pair
static const float kFarRange = 60000.0f;     // the optimal range the pair's combat controller gets

static FILE *g_log = nullptr;
static void Log(const char *fmt, ...)
{
	if (!g_log)
		return;
	va_list args;
	va_start(args, fmt);
	vfprintf(g_log, fmt, args);
	va_end(args);
	fputc('\n', g_log);
	fflush(g_log);
}

// BaseProcess virtuals (the decomp's BaseProcess.h, xNVSE GameProcess.h): +0x3F8 IsAimingWeapon (the "ready" the
// ranged procedure and QueueAttack require), +0x434 SetStartShooting(bool), +0x6E0 SetSustainedState(bool). A bool
// argument goes on the stack as a dword under thiscall.
typedef void(__thiscall *ProcSetFn)(void *process, int value);
typedef bool(__thiscall *ProcGetFn)(void *process);
static void ProcSet(void *process, UInt32 offset, int value)
{
	if (process)
		((ProcSetFn)(*(void ***)process)[offset / 4])(process, value);
}
static bool ProcGet(void *process, UInt32 offset)
{
	return process ? ((ProcGetFn)(*(void ***)process)[offset / 4])(process) : false;
}

// 1.20 (HISTORY 145, the code audit): the game's form by ID (its form map, 0x11C54C0, an NiTPointerMap: numBuckets
// +4, buckets +8, entries next / key / data; xNVSE GameAPI.cpp LookupFormByID). Null when it is gone.
static void *LookupForm(UInt32 id)
{
	const char *map = id ? *(const char *const *)0x011C54C0 : nullptr;
	if (!map)
		return nullptr;
	const UInt32 buckets = *(const UInt32 *)(map + 4);
	const UInt32 *const *table = *(const UInt32 *const *const *)(map + 8);
	if (!buckets || !table)
		return nullptr;
	for (const UInt32 *entry = table[id % buckets]; entry; entry = (const UInt32 *)entry[0])
		if (entry[1] == id)
			return (void *)entry[2];
	return nullptr;
}

// the companion's own burst ended: sustained fire off, the shot timer stopped (as the ranged procedure's reset does).
// 1.20: only on the actor the game still has under the burst's ID at that address (a burst ended after a load or an
// unload no longer touches a reference that may have been freed); otherwise the state is just dropped.
static void EndBurst(const char *why)
{
	void *actor = g_burstActor;
	if (actor && LookupForm(g_burstID) != actor)
	{
		Log("burst for %08X dropped (%s): the reference is gone", g_burstID, why);
		actor = nullptr;
	}
	if (actor)
	{
		void *process = ActorProcess(actor);
		ProcSet(process, 0x6E0, 0);
		ProcSet(process, 0x434, 0);
		Log("burst for %08X ended (%s): %d of %d rounds, %d attacks queued", g_burstID, why, g_burstFired, g_burstRounds,
			g_burstQueued);
	}
	g_burstActor = nullptr;
	g_burstID = 0;
	g_burstRounds = 0;
	g_burstFired = 0;
	g_burstQueued = 0;
}

// ---- 1.24 (HISTORY 181): the focus companion reloads at normal speed in its turn ----------------------------------
// TESObjectREFR virtual +0x1E4 GetAnimData (JIP GameObjects.h; the decomp's Actor v121, as Actor::SetReloadSpeed
// calls it for an NPC): the actor's Animation, null without one. Its +0x118 weaponReloadSpeed (JIP / kNVSE
// GameProcess.h; Animation::SetReloadModifier, 0x8C1920, writes it) is the speed Animation::Update plays the reload
// groups at (kNVSE's GetAnimMult reads it for ReloadA-Z, its looping reloads included).
typedef void *(__thiscall *GetAnimDataFn)(void *ref);
typedef void(__thiscall *ActorVoidFn)(void *actor);
static const float kMaxReloadScale = 10.0f;
static UInt32 g_reloadID = 0;     // the actor whose reload speed is scaled (0: none)
static float g_reloadOwn = 0;     // its own value (Actor::SetReloadSpeed's)
static float g_reloadSet = 0;     // the value last written
static bool g_reloadLogged = false;
static float g_equipOwn = 0;      // 1.26: its own equip speed (Actor::SetEquipSpeed's), the same actor
static float g_equipSet = 0;
static bool g_equipLogged = false;

static bool IsActorForm(const void *form)
{
	if (!form)
		return false;
	const UInt8 type = *((const UInt8 *)form + 4);
	return (type == 0x3B || type == 0x3C) && ActorProcess(form);
}

static float *ReloadSpeedField(void *actor)
{
	void *anim = ((GetAnimDataFn)(*(void ***)actor)[0x1E4 / 4])(actor);
	return anim ? (float *)((char *)anim + 0x118) : nullptr;
}

// 1.26: the Animation's equip speed (+0x11C), the Equip / Unequip groups' play speed
static float *EquipSpeedField(void *actor)
{
	void *anim = ((GetAnimDataFn)(*(void ***)actor)[0x1E4 / 4])(actor);
	return anim ? (float *)((char *)anim + 0x11C) : nullptr;
}

// its own speed back: Actor::SetReloadSpeed (0x8C17C0, thiscall on the actor) works it out and writes it again
static void RestoreReloadSpeed(const char *why)
{
	if (!g_reloadID)
		return;
	void *actor = LookupForm(g_reloadID);
	if (IsActorForm(actor))
	{
		((ActorVoidFn)0x008C17C0)(actor);
		float *field = ReloadSpeedField(actor);
		Log("reload speed for %08X back to its own (%s): %.2f", g_reloadID, why, field ? *field : -1.0f);
		((ActorVoidFn)0x008C1940)(actor);  // 1.26: Actor::SetEquipSpeed
		float *equip = EquipSpeedField(actor);
		Log("equip speed for %08X back to its own: %.2f", g_reloadID, equip ? *equip : -1.0f);
	}
	g_reloadID = 0;
	g_reloadOwn = 0;
	g_reloadSet = 0;
	g_reloadLogged = false;
	g_equipOwn = 0;
	g_equipSet = 0;
	g_equipLogged = false;
}

static void ReloadSpeedTick()
{
	const UInt32 id = g_compID;
	if (id != g_reloadID)
	{
		RestoreReloadSpeed("the focus moved");
		if (!id)
			return;
		g_reloadID = id;
	}
	void *actor = LookupForm(id);
	if (!IsActorForm(actor))
		return;
	float *field = ReloadSpeedField(actor);
	if (!field)
		return;
	const float tm = *(const float *)0x011AC3A0;
	float scale = (tm > 0 && tm < 1) ? 1.0f / tm : 1.0f;
	if (scale > kMaxReloadScale)
		scale = kMaxReloadScale;
	// 1.26: the equip speed, the same way (not what was last written: the engine's own value)
	float *equip = EquipSpeedField(actor);
	if (equip)
	{
		if (g_equipOwn <= 0 || *equip != g_equipSet)
			g_equipOwn = *equip;
		if (g_equipOwn > 0)
		{
			const float wantEquip = g_equipOwn * scale;
			if (*equip != wantEquip)
				*equip = wantEquip;
			g_equipSet = *equip;
			if (!g_equipLogged && scale > 1.0f)
			{
				g_equipLogged = true;
				Log("equip speed for %08X: its own %.2f x %.2f (world at %.2f)", id, g_equipOwn, scale, tm);
			}
		}
	}
	// not what was last written: the engine wrote its own value (the first frame, or an equip meanwhile)
	if (g_reloadOwn <= 0 || *field != g_reloadSet)
		g_reloadOwn = *field;
	if (g_reloadOwn <= 0)
		return;
	const float want = g_reloadOwn * scale;
	if (*field != want)
		*field = want;
	g_reloadSet = *field;
	if (!g_reloadLogged && scale > 1.0f)
	{
		g_reloadLogged = true;
		Log("reload speed for %08X: its own %.2f x %.2f (world at %.2f)", id, g_reloadOwn, scale, tm);
	}
}

static void OnNVSEMessage(NVSEMessage *msg)
{
	if (msg && msg->type == kMessage_MainGameLoop && (g_compID || g_reloadID))
		ReloadSpeedTick();
}

// ---- hook 1: Actor::GetDetectionLevelAgainstActor (0x8A0D10), __thiscall -------------------------------------------
// pdb params: abRunFormula, apActor, abLineofSight, binCombat, abattacked, abCombat, ap360LineOfSight
typedef int(__thiscall *DetectionFn)(void *self, bool runFormula, void *target, bool *lineOfSight, bool inCombat,
	bool attacked, int combat, bool *lineOfSight360);
static DetectionFn g_origDetection = nullptr;

static int __fastcall HookDetection(void *self, void * /*edx*/, bool runFormula, void *target, bool *lineOfSight,
	bool inCombat, bool attacked, int combat, bool *lineOfSight360)
{
	const UInt32 comp = g_compID;
	if (comp && RefID(self) == comp && RefID(target) == g_targetID)
	{
		t_inPair = true;
		int result = g_origDetection(self, runFormula, target, lineOfSight, inCombat, attacked, combat, lineOfSight360);
		t_inPair = false;
		// in sight for the pair (HISTORY 85)
		if (lineOfSight)
			*lineOfSight = true;
		return result;
	}
	return g_origDetection(self, runFormula, target, lineOfSight, inCombat, attacked, combat, lineOfSight360);
}

// ---- hook 2: AiFormulas::GetActorDetectedTarget (0x642ED0), __cdecl ------------------------------------------------
// pdb params: aiPercepA, aiSneakB, aiLineofSite, aiVisual, afDistance, aiLightLevelB, aiBlindess, abInvisibilityB,
// aiBootweightB, abMovingB, abSneakingB, abRunning, absleeping, abAlert, aiActionSound, aiTargetSize, bExterior,
// abInCombat, aiAmbushValue, afSoundSubtotal, afVisualSubtotal, afSkillSubtotal, iLevelA, iLevelB, iArmorB
// (mangled: int (int,int,int,int,float,int,int,bool,int,bool,bool,bool,bool,bool,int,int,bool,bool,int,
// float*,float*,float*,int,int,int))
typedef int(__cdecl *FormulaFn)(int, int, int, int, float, int, int, bool, int, bool, bool, bool, bool, bool, int,
	int, bool, bool, int, float *, float *, float *, int, int, int);
static FormulaFn g_origFormula = nullptr;

static int __cdecl HookFormula(int a1, int a2, int a3, int a4, float distance, int a6, int a7, bool a8, int a9,
	bool a10, bool a11, bool a12, bool a13, bool a14, int a15, int a16, bool a17, bool a18, int a19, float *a20,
	float *a21, float *a22, int a23, int a24, int a25)
{
	if (t_inPair)
	{
		if (distance > kNearDistance)
			distance = kNearDistance;
		if (a3 < 1)
			a3 = 1;  // line of sight (HISTORY 85)
	}
	return g_origFormula(a1, a2, a3, a4, distance, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19,
		a20, a21, a22, a23, a24, a25);
}

// ---- hook 3: CombatUtilities::ComputeOptimalWeaponRanges (0x9A9180), __cdecl ----------------------------------------
// pdb params: apCombatController, apEquippedWeapon, arfMinRange, arfMaxRange, arfAbsoluteMaxRange
typedef void(__cdecl *RangesFn)(void *controller, void *weapon, float *minRange, float *maxRange, float *absMaxRange);
static RangesFn g_origRanges = nullptr;

static void __cdecl HookRanges(void *controller, void *weapon, float *minRange, float *maxRange, float *absMaxRange)
{
	g_origRanges(controller, weapon, minRange, maxRange, absMaxRange);
	const UInt32 comp = g_compID;
	if (!comp || !controller)
		return;
	if (RefID(CtrlOwner(controller)) != comp || RefID(CtrlTarget(controller)) != g_targetID)
		return;
	// the min range is left alone: 0 for the pair (1.08, 1.15) stopped the companion aiming at any range (HISTORY 110,
	// 139: Boone at 990 units never aimed; with it as the game has it he aimed in 0.9 s)
	if (maxRange && *maxRange < kFarRange)
		*maxRange = kFarRange;
	if (absMaxRange && *absMaxRange < kFarRange * 1.5f)
		*absMaxRange = kFarRange * 1.5f;
}

// ---- hook 4: CombatUtilities::CalculateProjectileLOS (0x9A6E90), __cdecl ------------------------------------------
// mangled forms: bool (void*, BGSProjectile*, float, NiPoint3, NiPoint3, int, int*, float*) and TraceShot's
// bool (Actor*, WeaponInfo*, float, Point, Point, Point*, Actor**, float*); true = the line struck something.
// For the pair it answers false (clear) without touching the outputs (one caller passes an int last).
struct Vec3 { float x, y, z; };
typedef bool(__cdecl *LineFn)(void *actor, void *weapon, float f, Vec3 start, Vec3 end, void *a6, void *a7, void *a8);
static LineFn g_origLine = nullptr;

static bool __cdecl HookLine(void *actor, void *weapon, float f, Vec3 start, Vec3 end, void *a6, void *a7, void *a8)
{
	const UInt32 comp = g_compID;
	if (comp && actor && RefID(actor) == comp)
		return false;
	return g_origLine(actor, weapon, f, start, end, a6, a7, a8);
}

// ---- hook 5: CombatController::GetTargetedPoint (0x9807F0), __thiscall --------------------------------------------
// pdb params: arTargetedPoint, arReleasePoint (the ranged procedure takes the second as an unsigned int: untouched)
typedef bool(__thiscall *AimFn)(void *controller, Vec3 *targetedPoint, void *releasePoint);
static AimFn g_origAim = nullptr;

static bool __fastcall HookAim(void *controller, void * /*edx*/, Vec3 *targetedPoint, void *releasePoint)
{
	const UInt32 comp = g_compID;
	if (g_aimSet && comp && controller && targetedPoint && RefID(CtrlOwner(controller)) == comp)
	{
		targetedPoint->x = g_aimX;
		targetedPoint->y = g_aimY;
		targetedPoint->z = g_aimZ;
		return true;
	}
	return g_origAim(controller, targetedPoint, releasePoint);
}

// ---- hook 6: Projectile::IsValidImpact (0x9C2C80), __cdecl --------------------------------------------------------
// pdb params: apCollidee, apTargetCollidable, apProjectile, apProjectileBase
typedef bool(__cdecl *ImpactFn)(void *collidee, void *collidable, void *projectile, void *projectileBase);
static ImpactFn g_origImpact = nullptr;

static bool __cdecl HookImpact(void *collidee, void *collidable, void *projectile, void *projectileBase)
{
	const UInt32 bullet = g_bulletID;
	const UInt32 comp = g_compID;
	if (projectile && ((bullet && RefID(projectile) == bullet) ||
		(g_pinShots && comp && RefID(ProjSource(projectile)) == comp)))
	{
		if (!collidee || RefID(collidee) != g_targetID || !g_targetID)
			return false;
	}
	return g_origImpact(collidee, collidable, projectile, projectileBase);
}

// ---- hook 7: Projectile::Launch (0x9BCA60), __cdecl -----------------------------------------------------------------
// mangled: FireRefData* (FireRefData* projBase, FireRef* source, FireTarget* target, FireWeapon* weapon, FirePoint pos,
// float yaw, float pitch, FireNode* lastNode, FireRef* aimTarget, bool aimed, bool special, float yawOffset,
// float pitchOffset, int/TESObjectCELL*). Fire computes yaw = GetAngleFromVector (atan(x / y), + pi below y 0:
// clockwise from +Y) and pitch = -asin(dz / length), radians, then adds the cone.
typedef void *(__cdecl *LaunchFn)(void *projBase, void *source, void *target, void *weapon, Vec3 pos, float yaw,
	float pitch, void *lastNode, void *aimTarget, bool aimed, bool special, float yawOffset, float pitchOffset, void *cell);
static LaunchFn g_origLaunch = nullptr;

static void *__cdecl HookLaunch(void *projBase, void *source, void *target, void *weapon, Vec3 pos, float yaw,
	float pitch, void *lastNode, void *aimTarget, bool aimed, bool special, float yawOffset, float pitchOffset, void *cell)
{
	// 1.14: a round of the companion's own burst; at the last, sustained fire off, so its attack loop ends after it
	if (source && g_burstID && RefID(source) == g_burstID)
	{
		const int fired = g_burstFired + 1;
		g_burstFired = fired;
		if (fired >= g_burstRounds)
			ProcSet(ActorProcess(source), 0x6E0, 0);
	}
	const UInt32 comp = g_compID;
	if (g_aimSet && comp && source && RefID(source) == comp)
	{
		const float dx = g_aimX - pos.x, dy = g_aimY - pos.y, dz = g_aimZ - pos.z;
		const float len = sqrtf(dx * dx + dy * dy + dz * dz);
		if (len > 1.0f)
		{
			yaw = atan2f(dx, dy);
			if (yaw < 0.0f)
				yaw += 6.2831853f;
			pitch = -asinf(dz / len);
			yawOffset = 0.0f;
			pitchOffset = 0.0f;
			// 1.23 (HISTORY 154): a shotgun's pellets as the script rolled them, so the ones that missed are seen to:
			// the first g_pellets near the aim point (not one stack), the rest wide of it, a random way
			const int landed = g_pellets;
			if (landed >= 0)
			{
				const int idx = g_pelletIdx;
				g_pelletIdx = idx + 1;
				const float d = idx < landed ? Rand01() * 6.0f : 55.0f + Rand01() * 45.0f;
				const float th = Rand01() * 6.2831853f;
				const float a = atanf(d / len);
				const float cp = cosf(pitch);
				yaw += a * cosf(th) / (cp > 0.3f ? cp : 0.3f);
				pitch += a * sinf(th);
			}
		}
	}
	return g_origLaunch(projBase, source, target, weapon, pos, yaw, pitch, lastNode, aimTarget, aimed, special,
		yawOffset, pitchOffset, cell);
}

// ---- hook 8: Actor::QueueAttack (0x8935F0), __thiscall (HISTORY 130) ---------------------------------------------
// pdb params: aeAttack (an anim group: the attack's; the jam path inside plays the reload group + 23). Returns
// whether the attack was queued. The player's attacks never reach the block (its refID is never the focus).
typedef bool(__thiscall *QueueAttackFn)(void *actor, int attack);
static QueueAttackFn g_origQueueAttack = nullptr;

static bool __fastcall HookQueueAttack(void *actor, void * /*edx*/, int attack)
{
	const UInt32 comp = g_compID;
	if (g_blockAttacks && comp && actor && RefID(actor) == comp && (attack < 173 || attack > 222))
	{
		// 1.14: the script's burst (CVATSBurst: the engine's FireAtObject queues each round)
		if (g_burstPass)
		{
			const bool queued = g_origQueueAttack(actor, attack);
			if (queued)
				g_burstQueued = g_burstQueued + 1;
			return queued;
		}
		// 1.12: one let through by the script (the companion's own attack is the shot); counted only once queued
		if (g_allowAttacks <= 0)
			return false;
		const bool queued = g_origQueueAttack(actor, attack);
		if (queued)
		{
			g_allowAttacks = g_allowAttacks - 1;
			Log("attack %d let through for %08X (%d left)", attack, comp, g_allowAttacks);
		}
		return queued;
	}
	return g_origQueueAttack(actor, attack);
}

// ---- hook 9: Actor::SetIronSights (0x8BB650), __thiscall (HISTORY 141) ----------------------------------------
// pdb: Actor::SetIronSights, params abIronSights, abPostAnim, abCheckAnimBlendOut (bools, a dword each on the stack)
typedef void(__thiscall *IronSightsFn)(void *actor, int ironSights, int postAnim, int checkBlendOut);
static IronSightsFn g_origIronSights = nullptr;
static volatile int g_sightsForced = 0;  // calls turned to sights this focus (logged at the first)

static void __fastcall HookIronSights(void *actor, void * /*edx*/, int ironSights, int postAnim, int checkBlendOut)
{
	const UInt32 comp = g_compID;
	if (!(ironSights & 0xFF) && g_blockAttacks && comp && actor && RefID(actor) == comp)
	{
		void *process = ActorProcess(actor);
		int action = -1;
		if (process)
			action = (short)((int(__thiscall *)(void *))(*(void ***)process)[0x3E4 / 4])(process);
		if (action != 0 && action != 1 && action != 9 && (action < 15 || action > 17))
		{
			if (g_sightsForced == 0)
				Log("sights asked for %08X at any distance (anim action %d)", comp, action);
			g_sightsForced = g_sightsForced + 1;
			ironSights = 1;
		}
	}
	g_origIronSights(actor, ironSights, postAnim, checkBlendOut);
}

// ---- hook 10: CombatController::SetActionProcedure / SetMovementProcedure (0x980110 / 0x9801B0), a log (HISTORY 142)
typedef void(__thiscall *SetProcFn)(void *controller, void *procedure);
static SetProcFn g_origSetAction = nullptr;
static SetProcFn g_origSetMovement = nullptr;
static DWORD g_focusTick = 0;  // GetTickCount when the focus was set

// the procedure classes' vtables (the decomp's build/units.json, ??_7CombatProcedure...@@6B@)
static const char *ProcName(void *procedure)
{
	if (!procedure)
		return "none";
	switch (*(const UInt32 *)procedure)
	{
	case 0x0109082C: return "ActivateObject";
	case 0x01090C04: return "AttackMelee";
	case 0x01090ED4: return "AttackRanged";
	case 0x010910F4: return "BeInCover";
	case 0x01091514: return "EngageTarget";
	case 0x01091A64: return "HideFromTarget";
	case 0x01091BB4: return "Move";
	case 0x01091DB4: return "Search";
	case 0x010920CC: return "SwitchWeapon";
	case 0x0109214C: return "UseCombatItem";
	}
	return nullptr;
}

static void LogProc(void *controller, void *procedure, const char *kind)
{
	const UInt32 comp = g_compID;
	if (!comp || !controller || RefID(CtrlOwner(controller)) != comp)
		return;
	const char *name = ProcName(procedure);
	const double t = (GetTickCount() - g_focusTick) / 1000.0;
	if (name)
		Log("  %.2f s: %08X's %s procedure: %s", t, comp, kind, name);
	else
		Log("  %.2f s: %08X's %s procedure: vtable %08X", t, comp, kind, *(const UInt32 *)procedure);
}

static void __fastcall HookSetAction(void *controller, void * /*edx*/, void *procedure)
{
	LogProc(controller, procedure, "action");
	g_origSetAction(controller, procedure);
}

static void __fastcall HookSetMovement(void *controller, void * /*edx*/, void *procedure)
{
	LogProc(controller, procedure, "movement");
	g_origSetMovement(controller, procedure);
}

// ---- hook 11: the combat planner's move actions' cost (HISTORY 143) --------------------------------------------
typedef float(__thiscall *ActionCostFn)(void *action, void *controller, int value);
static ActionCostFn g_origMoveCost = nullptr;
static ActionCostFn g_origMoveAttackCost = nullptr;
static volatile int g_movesBarred = 0;  // costs barred this focus (logged at the first of each kind)
static const float kImpossibleCost = 3.402823466e+38f;  // FLT_MAX, the planner's 0x108CB10

static bool BarMoves(void *controller)
{
	const UInt32 comp = g_compID;
	return g_blockAttacks && comp && controller && RefID(CtrlOwner(controller)) == comp;
}

static float __fastcall HookMoveCost(void *action, void * /*edx*/, void *controller, int value)
{
	if (BarMoves(controller))
	{
		if (!(g_movesBarred & 1))
			Log("  %.2f s: a move barred for %08X", (GetTickCount() - g_focusTick) / 1000.0, g_compID);
		g_movesBarred = g_movesBarred | 1;
		return kImpossibleCost;
	}
	return g_origMoveCost(action, controller, value);
}

static float __fastcall HookMoveAttackCost(void *action, void * /*edx*/, void *controller, int value)
{
	if (BarMoves(controller))
	{
		if (!(g_movesBarred & 2))
			Log("  %.2f s: move and shoot barred for %08X", (GetTickCount() - g_focusTick) / 1000.0, g_compID);
		g_movesBarred = g_movesBarred | 2;
		return kImpossibleCost;
	}
	return g_origMoveAttackCost(action, controller, value);
}

static UInt32 LiveHooks();  // the hooks still in place (below)

// ---- commands ----------------------------------------------------------------------------------------------------
static ParamInfo kParams_TwoActors[] = {
	{"companion", kParamType_Actor, 0},
	{"target", kParamType_Actor, 0},
};

static bool Cmd_CVATSSetFocus_Execute(COMMAND_ARGS)
{
	*result = 0;
	TESObjectREFR *comp = nullptr, *target = nullptr;
	if (!g_script || !g_script->ExtractArgsEx(paramInfo, scriptData, opcodeOffsetPtr, scriptObj, eventList, &comp,
		&target))
		return true;
	if (!comp || !target)
		return true;
	if (g_burstActor)
		EndBurst("the focus set");
	g_targetID = RefID(target);
	g_focusTick = GetTickCount();
	g_compID = RefID(comp);
	g_pellets = -1;  // 1.23: every projectile on the line until the script says otherwise
	Log("focus: companion %08X, target %08X", g_compID, g_targetID);
	// 1.25 (HISTORY 182): its own reload speed worked out again now (the engine does it only at an equip or an
	// unequip); the next frame's ReloadSpeedTick sees a value it did not write and takes it as its own
	if (IsActorForm(comp))
	{
		((ActorVoidFn)0x008C17C0)(comp);
		float *field = ReloadSpeedField(comp);
		Log("reload speed for %08X worked out at the turn's start: %.2f", g_compID, field ? *field : -1.0f);
		((ActorVoidFn)0x008C1940)(comp);  // 1.26: Actor::SetEquipSpeed, the same
		float *equip = EquipSpeedField(comp);
		Log("equip speed for %08X worked out at the turn's start: %.2f", g_compID, equip ? *equip : -1.0f);
	}
	if (!g_hooksLogged)
		LiveHooks();
	*result = 1;
	return true;
}

static bool Cmd_CVATSClearFocus_Execute(COMMAND_ARGS)
{
	if (g_compID)
		Log("focus cleared (companion %08X)", g_compID);
	if (g_burstActor)
		EndBurst("the focus cleared");
	RestoreReloadSpeed("the focus cleared");  // 1.24
	g_compID = 0;
	g_targetID = 0;
	g_aimSet = false;
	g_bulletID = 0;
	g_pinShots = false;
	g_blockAttacks = false;
	g_allowAttacks = 0;
	g_pellets = -1;
	g_pelletIdx = 0;
	g_sightsForced = 0;
	g_movesBarred = 0;
	*result = 1;
	return true;
}

static ParamInfo kParams_ThreeFloats[] = {
	{"x", kParamType_Float, 0},
	{"y", kParamType_Float, 0},
	{"z", kParamType_Float, 0},
};

static bool Cmd_CVATSSetAimPoint_Execute(COMMAND_ARGS)
{
	*result = 0;
	float x = 0, y = 0, z = 0;
	if (!g_script || !g_script->ExtractArgsEx(paramInfo, scriptData, opcodeOffsetPtr, scriptObj, eventList, &x, &y, &z))
		return true;
	g_aimX = x;
	g_aimY = y;
	g_aimZ = z;
	g_aimSet = true;
	*result = 1;
	return true;
}

static ParamInfo kParams_OneRef[] = {
	{"projectile", kParamType_ObjectRef, 0},
};

static bool Cmd_CVATSSetBullet_Execute(COMMAND_ARGS)
{
	*result = 0;
	TESObjectREFR *bullet = nullptr;
	if (!g_script || !g_script->ExtractArgsEx(paramInfo, scriptData, opcodeOffsetPtr, scriptObj, eventList, &bullet))
		return true;
	g_bulletID = RefID(bullet);
	*result = g_bulletID ? 1 : 0;
	return true;
}

static bool Cmd_CVATSClearBullet_Execute(COMMAND_ARGS)
{
	g_bulletID = 0;
	*result = 1;
	return true;
}

static ParamInfo kParams_OneInt[] = {
	{"on", kParamType_Integer, 0},
};

static bool Cmd_CVATSPinShots_Execute(COMMAND_ARGS)
{
	*result = 0;
	int on = 0;
	if (!g_script || !g_script->ExtractArgsEx(paramInfo, scriptData, opcodeOffsetPtr, scriptObj, eventList, &on))
		return true;
	g_pinShots = on != 0;
	*result = 1;
	return true;
}

// 1.23 (HISTORY 154)
static ParamInfo kParams_Pellets[] = {
	{"landed", kParamType_Integer, 0},
};

static bool Cmd_CVATSSetPellets_Execute(COMMAND_ARGS)
{
	*result = 0;
	int landed = -1;
	if (!g_script || !g_script->ExtractArgsEx(paramInfo, scriptData, opcodeOffsetPtr, scriptObj, eventList, &landed))
		return true;
	g_pellets = landed < 0 ? -1 : landed;
	g_pelletIdx = 0;
	*result = 1;
	return true;
}

static bool Cmd_CVATSBlockAttacks_Execute(COMMAND_ARGS)
{
	*result = 0;
	int on = 0;
	if (!g_script || !g_script->ExtractArgsEx(paramInfo, scriptData, opcodeOffsetPtr, scriptObj, eventList, &on))
		return true;
	g_blockAttacks = on != 0;
	*result = 1;
	return true;
}

static ParamInfo kParams_OneCount[] = {
	{"count", kParamType_Integer, 0},
};

static bool Cmd_CVATSAllowAttack_Execute(COMMAND_ARGS)
{
	*result = 0;
	int count = 0;
	if (!g_script || !g_script->ExtractArgsEx(paramInfo, scriptData, opcodeOffsetPtr, scriptObj, eventList, &count))
		return true;
	g_allowAttacks = count > 0 ? count : 0;
	*result = 1;
	return true;
}

static bool Cmd_CVATSAttacksLeft_Execute(COMMAND_ARGS)
{
	*result = g_allowAttacks;
	return true;
}

static ParamInfo kParams_Weapon[] = {
	{"weapon", kParamType_ObjectID, 0},
};

static bool Cmd_CVATSAttack_Execute(COMMAND_ARGS)
{
	*result = 0;
	void *weapon = nullptr;
	if (!g_script || !g_script->ExtractArgsEx(paramInfo, scriptData, opcodeOffsetPtr, scriptObj, eventList, &weapon))
		return true;
	if (!thisObj || !weapon || !g_origQueueAttack)
		return true;
	const UInt8 type = *((const UInt8 *)thisObj + 4);
	if (type != 0x3B && type != 0x3C)
		return true;
	if (!*(void *const *)((const char *)thisObj + 0x68))
		return true;
	int group = *((const UInt8 *)weapon + 0x11D);
	if (group == 255)
		group = 32;
	const bool queued = g_origQueueAttack(thisObj, group);
	Log("attack %d queued by the script for %08X: %d", group, RefID(thisObj), queued ? 1 : 0);
	*result = queued ? 1 : 0;
	return true;
}

// 1.14 (HISTORY 135): an automatic weapon's burst, the companion's own (see the top). HighProcess::FireAtObject
// (0x9037E0, thiscall on the process: apActor, apWeapon) is a HighProcess method: only for a high process
// (BaseProcess +0x28 processLevel 0).
typedef void(__thiscall *FireAtObjectFn)(void *process, void *actor, void *weapon);

static ParamInfo kParams_Burst[] = {
	{"weapon", kParamType_ObjectID, 0},
	{"rounds", kParamType_Integer, 0},
};

static bool Cmd_CVATSBurst_Execute(COMMAND_ARGS)
{
	*result = 0;
	void *weapon = nullptr;
	int rounds = 0;
	if (!g_script || !g_script->ExtractArgsEx(paramInfo, scriptData, opcodeOffsetPtr, scriptObj, eventList, &weapon,
		&rounds))
		return true;
	if (rounds <= 0)
	{
		*result = g_burstFired;
		if (g_burstActor)
			EndBurst("by the script");
		return true;
	}
	if (!thisObj || !weapon)
		return true;
	const UInt8 type = *((const UInt8 *)thisObj + 4);
	if (type != 0x3B && type != 0x3C)
		return true;
	void *process = ActorProcess(thisObj);
	if (!process || *(const UInt32 *)((const char *)process + 0x28) != 0)
		return true;
	if (g_burstActor != thisObj)
	{
		if (g_burstActor)
			EndBurst("another burst");
		g_burstRounds = rounds;
		g_burstFired = 0;
		g_burstQueued = 0;
		g_burstID = RefID(thisObj);
		g_burstActor = thisObj;
		ProcSet(process, 0x6E0, 1);
		ProcSet(process, 0x434, 1);
		Log("burst of %d rounds for %08X begun (ready %d)", rounds, g_burstID, ProcGet(process, 0x3F8) ? 1 : 0);
	}
	if (g_burstFired < g_burstRounds)
	{
		g_burstPass = true;
		((FireAtObjectFn)0x009037E0)(process, thisObj, weapon);
		g_burstPass = false;
	}
	*result = g_burstFired;
	return true;
}

static bool Cmd_CVATSFocusInfo_Execute(COMMAND_ARGS)
{
	*result = LiveHooks();
	return true;
}

// HISTORY 101: the world field of view, for the fly-by zoom. No script command sets it: xNVSE does not import the
// console's SetCameraFOV (only a short list of console commands), and that one also sets the first-person FOV (to 75
// when its second number is left out). This does the console's world half (Script::SetCameraFOV, 0x5C5840, in the
// decomp), applied at once:
//  - the INI setting fDefaultWorldFOV:Display (0x120315C, a Setting: its float at +4): PlayerCharacter::
//    DoIronSightsZoom (0x95DE30) steps the player's world FOV toward it every frame, so it is the target;
//  - the player's world FOV (PlayerCharacter +0x670, JIP's worldFOV; PlayerCharacter::SetWorldFOV, 0x5C59C0), which
//    PlayerCharacter::UpdateCamera (0x94AE40) gives the camera each frame: the same as the target, so no easing;
//  - the world camera now: BSSceneGraph::SetCameraFOV (0xC52020, thiscall: fov, force, camera, set-LOD-mult) on the
//    world scene graph (TES::GetWorldSceneGraph, 0x45C670), and BSShaderManager::SetFOV (0xB54000).
// The setting lives in memory only (the INI file is written only when the game saves its settings), so the mod puts
// the player's value back after the shot.
static void *const *const kThePlayer = (void *const *)0x011DEA3C;
static const UInt32 kSettingDefaultWorldFOV = 0x0120315C;
typedef void *(__cdecl *GetSceneGraphFn)();
typedef void(__thiscall *SceneGraphSetFOVFn)(void *sceneGraph, float fov, bool force, void *camera, bool setLODMult);
typedef void(__cdecl *ShaderSetFOVFn)(float fov);

static ParamInfo kParams_OneFloat[] = {
	{"fov", kParamType_Float, 0},
};

static bool Cmd_CVATSSetWorldFOV_Execute(COMMAND_ARGS)
{
	float *setting = (float *)(kSettingDefaultWorldFOV + 4);
	*result = *setting;
	float fov = 0;
	if (!g_script || !g_script->ExtractArgsEx(paramInfo, scriptData, opcodeOffsetPtr, scriptObj, eventList, &fov))
		return true;
	void *player = *kThePlayer;
	if (fov <= 0.0f || !player)
		return true;
	if (fov < 5.0f)
		fov = 5.0f;
	if (fov > 160.0f)
		fov = 160.0f;
	*setting = fov;
	*(float *)((char *)player + 0x670) = fov;
	if (void *sceneGraph = ((GetSceneGraphFn)0x0045C670)())
		((SceneGraphSetFOVFn)0x00C52020)(sceneGraph, fov, false, nullptr, false);
	((ShaderSetFOVFn)0x00B54000)(fov);
	return true;
}

// HISTORY 120 (1.10): a companion's magazine filled by the engine's own reload, so it does not start the next fight
// on an empty or part-used one (the AI reloads only in combat). Actor::ReloadWeapon (0x8A8420 in the decomp, pdb
// params apWeapon, aiReloadAnim, bUseModValue; thiscall on the actor): it reads the weapon's current ammo and how
// much of it the actor carries, makes the ammo info if there is none, and with aiReloadAnim 1 sets the loaded count
// to min(the clip size, the count carried) and plays the weapon's reload animation group (an automatic weapon at once,
// anim action 9, as Actor::IsReloading reads it; another queues it); 0 sets the count only. Called from a script
// command, so on the main thread. Only for a Character / Creature (form type 3B / 3C) with a process (+0x68).
typedef bool(__thiscall *ReloadWeaponFn)(void *actor, void *weapon, int reloadAnim, bool useModValue);

static ParamInfo kParams_Reload[] = {
	{"weapon", kParamType_ObjectID, 0},
	{"anim", kParamType_Integer, 0},
	{"mod", kParamType_Integer, 0},
};

static bool Cmd_CVATSReload_Execute(COMMAND_ARGS)
{
	*result = 0;
	void *weapon = nullptr;
	int anim = 1, mod = 0;
	if (!g_script || !g_script->ExtractArgsEx(paramInfo, scriptData, opcodeOffsetPtr, scriptObj, eventList, &weapon,
		&anim, &mod))
		return true;
	if (!thisObj || !weapon)
		return true;
	const UInt8 type = *((const UInt8 *)thisObj + 4);
	if (type != 0x3B && type != 0x3C)
		return true;
	if (!*(void *const *)((const char *)thisObj + 0x68))
		return true;
	// 1.22 (HISTORY 150): anim 2 passed through. With 1, a weapon that is not automatic only gets its reload group
	// stored on the actor's Animation (0x8A8820 SetField: played after its next attack), so a pistol's reload in a
	// Companion VATS turn never played. With 2 the engine plays the reload group at once for any weapon (PlayGroup,
	// anim action 9), when the magazine is not full and the count carried differs from the count loaded; the
	// loaded count is still set to min(clip, carried) after it. Older scripts pass 0 or 1: unchanged.
	*result = ((ReloadWeaponFn)0x008A8420)(thisObj, weapon, anim >= 2 ? 2 : (anim ? 1 : 0), mod != 0) ? 1 : 0;
	return true;
}

static CommandInfo kCommandInfo_CVATSSetFocus = {"CVATSSetFocus", "", 0,
	"Companion VATS: eases detection and weapon range for this companion against this target", 0, 2,
	kParams_TwoActors, Cmd_CVATSSetFocus_Execute, nullptr, nullptr, 0};
static CommandInfo kCommandInfo_CVATSClearFocus = {"CVATSClearFocus", "", 0,
	"Companion VATS: clears the focus pair", 0, 0, nullptr, Cmd_CVATSClearFocus_Execute, nullptr, nullptr, 0};
static CommandInfo kCommandInfo_CVATSSetAimPoint = {"CVATSSetAimPoint", "", 0,
	"Companion VATS: the point the focus companion's shots go to", 0, 3, kParams_ThreeFloats,
	Cmd_CVATSSetAimPoint_Execute, nullptr, nullptr, 0};
static CommandInfo kCommandInfo_CVATSSetBullet = {"CVATSSetBullet", "", 0,
	"Companion VATS: the bullet cam's bullet, which strikes only the target", 0, 1, kParams_OneRef,
	Cmd_CVATSSetBullet_Execute, nullptr, nullptr, 0};
static CommandInfo kCommandInfo_CVATSClearBullet = {"CVATSClearBullet", "", 0,
	"Companion VATS: clears the bullet cam's bullet", 0, 0, nullptr, Cmd_CVATSClearBullet_Execute, nullptr, nullptr, 0};
static CommandInfo kCommandInfo_CVATSPinShots = {"CVATSPinShots", "", 0,
	"Companion VATS: the focus companion's shots strike only the target, from their spawn", 0, 1, kParams_OneInt,
	Cmd_CVATSPinShots_Execute, nullptr, nullptr, 0};
static CommandInfo kCommandInfo_CVATSFocusInfo = {"CVATSFocusInfo", "", 0,
	"Companion VATS: which hooks are in (1 detection, 2 formula, 4 range, 8 line of fire, 16 aim point, 32 bullet, 64 no spread, 128 no own attacks, 256 sights, 512 / 1024 no moving)",
	0, 0, nullptr,
	Cmd_CVATSFocusInfo_Execute, nullptr, nullptr, 0};
static CommandInfo kCommandInfo_CVATSSetWorldFOV = {"CVATSSetWorldFOV", "", 0,
	"Companion VATS: sets the world field of view at once (0 or less: only reads it); returns the setting before",
	0, 1, kParams_OneFloat, Cmd_CVATSSetWorldFOV_Execute, nullptr, nullptr, 0};
static CommandInfo kCommandInfo_CVATSReload = {"CVATSReload", "", 0,
	"Companion VATS: the engine's reload of the actor's weapon (anim 1 with the animation, 0 silent; mod 1 counts its magazine mod)",
	1, 3, kParams_Reload, Cmd_CVATSReload_Execute, nullptr, nullptr, 0};
static CommandInfo kCommandInfo_CVATSBlockAttacks = {"CVATSBlockAttacks", "", 0,
	"Companion VATS: 1 = the focus companion's AI queues no attacks of its own (cleared with the focus)", 0, 1,
	kParams_OneInt, Cmd_CVATSBlockAttacks_Execute, nullptr, nullptr, 0};
static CommandInfo kCommandInfo_CVATSAllowAttack = {"CVATSAllowAttack", "", 0,
	"Companion VATS: the next n attacks the focus companion queues pass the attack block (0 shuts it)", 0, 1,
	kParams_OneCount, Cmd_CVATSAllowAttack_Execute, nullptr, nullptr, 0};
static CommandInfo kCommandInfo_CVATSAttack = {"CVATSAttack", "", 0,
	"Companion VATS: queues the actor's attack with the weapon's attack group (the engine's Actor::QueueAttack); 1 when queued",
	1, 1, kParams_Weapon, Cmd_CVATSAttack_Execute, nullptr, nullptr, 0};
static CommandInfo kCommandInfo_CVATSBurst = {"CVATSBurst", "", 0,
	"Companion VATS: the actor's own burst of n rounds with its automatic weapon, by the engine's firing (call each frame, 0 ends it); returns the rounds launched",
	1, 2, kParams_Burst, Cmd_CVATSBurst_Execute, nullptr, nullptr, 0};
static CommandInfo kCommandInfo_CVATSSetPellets = {"CVATSSetPellets", "", 0,
	"Companion VATS: the focus companion's next shot lands this many pellets near the aim point, the rest wide (-1: all on the line)",
	0, 1, kParams_Pellets, Cmd_CVATSSetPellets_Execute, nullptr, nullptr, 0};
static CommandInfo kCommandInfo_CVATSAttacksLeft = {"CVATSAttacksLeft", "", 0,
	"Companion VATS: the attacks still let through the block", 0, 0, nullptr, Cmd_CVATSAttacksLeft_Execute, nullptr,
	nullptr, 0};

// ---- hooks -------------------------------------------------------------------------------------------------------
struct HookRec { UInt32 address; void *detour; UInt32 bit; const char *name; };
static HookRec g_hookRecs[13];
static int g_hookCount = 0;

static bool Hook(UInt32 address, void *detour, void **original, UInt32 bit, const char *name)
{
	MH_STATUS status = MH_CreateHook((void *)address, detour, original);
	if (status == MH_OK)
		status = MH_EnableHook((void *)address);
	Log("hook %s at %08X: %s", name, address, MH_StatusToString(status));
	if (status != MH_OK)
		return false;
	g_hooks |= bit;
	if (g_hookCount < 13)
		g_hookRecs[g_hookCount++] = {address, detour, bit, name};
	return true;
}

// HISTORY 90: the hooks still in place. MinHook (x86) puts a jmp rel32 to the detour at the function's start (or, as a
// hot patch, a short jmp back to one in the 5 bytes before it). A plugin loaded after this one that writes its own
// jump there takes the function over silently; this tells which hooks are still ours.
static bool HookLive(const HookRec &h)
{
	const unsigned char *at = (const unsigned char *)h.address;
	if (at[0] == 0xEB && at[1] == 0xF9)
		at -= 5;
	if (at[0] != 0xE9)
		return false;
	const UInt32 dest = (UInt32)(at + 5) + *(const UInt32 *)(at + 1);
	return dest == (UInt32)h.detour;
}

static UInt32 LiveHooks()
{
	UInt32 live = 0;
	bool lost = false;
	for (int i = 0; i < g_hookCount; i++)
	{
		if (HookLive(g_hookRecs[i]))
			live |= g_hookRecs[i].bit;
		else
		{
			lost = true;
			if (!g_hooksLogged)
				Log("hook %s at %08X is no longer in place: another plugin wrote over it", g_hookRecs[i].name,
					g_hookRecs[i].address);
		}
	}
	// 1.20: a lost log-only hook (bit 0) counts too, so its line is written once a session, not at every focus
	if (lost)
		g_hooksLogged = true;
	return live;
}

static void InstallHooks()
{
	MH_STATUS status = MH_Initialize();
	if (status != MH_OK && status != MH_ERROR_ALREADY_INITIALIZED)
	{
		Log("MinHook init failed: %s", MH_StatusToString(status));
		return;
	}
	// the formula hook only matters with the detection one; the range one stands alone
	if (Hook(0x00642ED0, (void *)HookFormula, (void **)&g_origFormula, 2, "GetActorDetectedTarget"))
		Hook(0x008A0D10, (void *)HookDetection, (void **)&g_origDetection, 1, "GetDetectionLevelAgainstActor");
	Hook(0x009A9180, (void *)HookRanges, (void **)&g_origRanges, 4, "ComputeOptimalWeaponRanges");
	Hook(0x009A6E90, (void *)HookLine, (void **)&g_origLine, 8, "CalculateProjectileLOS");
	Hook(0x009807F0, (void *)HookAim, (void **)&g_origAim, 16, "CombatController::GetTargetedPoint");
	Hook(0x009C2C80, (void *)HookImpact, (void **)&g_origImpact, 32, "Projectile::IsValidImpact");
	Hook(0x009BCA60, (void *)HookLaunch, (void **)&g_origLaunch, 64, "Projectile::Launch");
	Hook(0x008935F0, (void *)HookQueueAttack, (void **)&g_origQueueAttack, 128, "Actor::QueueAttack");
	Hook(0x008BB650, (void *)HookIronSights, (void **)&g_origIronSights, 256, "Actor::SetIronSights");
	// 1.18: a log only, not counted in the hooks bits
	Hook(0x00980110, (void *)HookSetAction, (void **)&g_origSetAction, 0, "CombatController::SetActionProcedure");
	Hook(0x009801B0, (void *)HookSetMovement, (void **)&g_origSetMovement, 0, "CombatController::SetMovementProcedure");
	Hook(0x0097BCC0, (void *)HookMoveCost, (void **)&g_origMoveCost, 512, "CombatActionMove::GetCost");
	Hook(0x0097C310, (void *)HookMoveAttackCost, (void **)&g_origMoveAttackCost, 1024, "CombatActionMoveAndAttackRanged::GetCost");
}

// ---- entry points ------------------------------------------------------------------------------------------------
extern "C" {

__declspec(dllexport) bool NVSEPlugin_Query(const NVSEInterface *nvse, PluginInfo *info)
{
	info->infoVersion = PluginInfo::kInfoVersion;
	info->name = "CompanionVATS";
	info->version = kPluginVersion;
	if (nvse->isEditor)
		return false;
	if (nvse->runtimeVersion != kRuntime_1_4_0_525)
		return false;
	return true;
}

__declspec(dllexport) bool NVSEPlugin_Load(NVSEInterface *nvse)
{
	if (nvse->isEditor)
		return false;
	char path[MAX_PATH];
	snprintf(path, sizeof(path), "%sCompanionVATS.log", nvse->GetRuntimeDirectory ? nvse->GetRuntimeDirectory() : "");
	g_log = fopen(path, "w");
	Log("Companion VATS plugin %u.%02u", kPluginVersion / 100, kPluginVersion % 100);
	// 1.21 (HISTORY 149): the scripts' bDebug log, the game's console output file (con_SCOF, Chance.gek), only ever
	// grew: 14.9 MB, 200,850 lines from a week of sessions, 7% of them the mod's. At each game start the last one is
	// kept as CompanionVATS_chance.old.txt (any older copy replaced) and the scripts start a new one.
	{
		const char *dir = nvse->GetRuntimeDirectory ? nvse->GetRuntimeDirectory() : "";
		char chance[MAX_PATH], old[MAX_PATH];
		snprintf(chance, sizeof(chance), "%sCompanionVATS_chance.txt", dir);
		snprintf(old, sizeof(old), "%sCompanionVATS_chance.old.txt", dir);
		if (GetFileAttributesA(chance) != INVALID_FILE_ATTRIBUTES)
		{
			if (MoveFileExA(chance, old, MOVEFILE_REPLACE_EXISTING))
				Log("chance log of the last session kept as CompanionVATS_chance.old.txt");
			else
				Log("chance log not rotated (error %lu)", GetLastError());
		}
	}

	g_script = (NVSEScriptInterface *)nvse->QueryInterface(kInterface_Script);
	// 1.24 (HISTORY 181): each frame, the focus companion's reload speed
	{
		NVSEMessagingInterface *msgs = (NVSEMessagingInterface *)nvse->QueryInterface(kInterface_Messaging);
		const bool listening = msgs && msgs->RegisterListener(nvse->GetPluginHandle(), "NVSE", OnNVSEMessage);
		Log("reload speed in a turn: %s", listening ? "on (MainGameLoop)" : "off (no messaging interface)");
	}
	nvse->SetOpcodeBase(kOpcodeBase);
	nvse->RegisterCommand(&kCommandInfo_CVATSSetFocus);
	nvse->RegisterCommand(&kCommandInfo_CVATSClearFocus);
	nvse->RegisterCommand(&kCommandInfo_CVATSFocusInfo);
	nvse->RegisterCommand(&kCommandInfo_CVATSSetAimPoint);
	nvse->RegisterCommand(&kCommandInfo_CVATSSetBullet);
	nvse->RegisterCommand(&kCommandInfo_CVATSClearBullet);
	nvse->RegisterCommand(&kCommandInfo_CVATSPinShots);
	nvse->RegisterCommand(&kCommandInfo_CVATSSetWorldFOV);  // 1.07, opcode 0x4364
	nvse->RegisterCommand(&kCommandInfo_CVATSReload);       // 1.10, opcode 0x4365
	nvse->RegisterCommand(&kCommandInfo_CVATSBlockAttacks); // 1.11, opcode 0x4366
	nvse->RegisterCommand(&kCommandInfo_CVATSAllowAttack);  // 1.12, opcode 0x4367
	nvse->RegisterCommand(&kCommandInfo_CVATSAttacksLeft);  // 1.12, opcode 0x4368
	nvse->RegisterCommand(&kCommandInfo_CVATSAttack);       // 1.13, opcode 0x4369
	nvse->RegisterCommand(&kCommandInfo_CVATSBurst);        // 1.14, opcode 0x436A
	nvse->RegisterCommand(&kCommandInfo_CVATSSetPellets);   // 1.23, opcode 0x436B (HISTORY 154)

	InstallHooks();
	Log("hooks in: %u (2047 = all)", g_hooks);
	return true;
}

}  // extern "C"
