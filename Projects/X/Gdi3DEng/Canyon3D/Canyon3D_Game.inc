; ==================================================================================================
; Title:      Canyon3D_Game.inc
; Author:     G. Friedrich
; Version:    See Canyon3D.asm
; Purpose:    The jet, enemies, shots and missions of ObjAsm Canyon3D.
; Notes:      - The jet flies always ahead. Its direction is limited around the line of the canyon.
;             - Most enemies move in relation to the jet and to the line of the canyon.
;             - Two entries of the table Shots belong together only by their kind: tracers and
;               missiles of the jet, plasma and rockets of the enemies.
; ==================================================================================================


CanyonGameID        equ   900024                        ;Used only in this application

include Canyon3D_Missions.inc

GAME_UNITS          equ   72                            ;Enemies, supplies and gates at the same time
GAME_SHOTS          equ   200                           ;Shots of both sides at the same time
GAME_CHUNKS         equ   40                            ;Flying debris
GAME_LIVES          equ   3
GAME_MISSILES       equ   12                            ;At the start and at most
WORLD_COUNT         equ   3

STATE_FLY           equ   0
STATE_DEAD          equ   1                             ;Wait for the next jet
STATE_WON           equ   2                             ;The boss is destroyed
STATE_OVER          equ   3
STATE_VICTORY       equ   4

SHOT_NONE           equ   0
SHOT_TRACER         equ   1
SHOT_MISSILE        equ   2
SHOT_PLASMA         equ   3
SHOT_ROCKET         equ   4

UNIT struc
  dKind         DWORD     ?                             ;KIND_NONE = free
  dNumber       DWORD     ?                             ;Changes if the place in the table is used again
  Pos           D3Vector  {}
  Vel           D3Vector  {}
  r4Yaw         REAL4     ?
  r4Pitch       REAL4     ?
  r4Roll        REAL4     ?
  r4Hits        REAL4     ?
  r4Radius      REAL4     ?
  r4Off         REAL4     ?                             ;Place beside the middle of the canyon
  r4Up          REAL4     ?
  r4Along       REAL4     ?                             ;Distance to the jet
  r4Phase       REAL4     ?
  r4Age         REAL4     ?
  r4Fire        REAL4     ?                             ;Time until the next shot
  r4Flash       REAL4     ?
  dState        DWORD     ?
  dPart         DWORD     ?                             ;Number of the part of the fortress
  r4Wide        REAL4     ?                             ;Arch: size of the opening
  r4Tall        REAL4     ?
UNIT ends

SHOT struc
  dKind         DWORD     ?
  Pos           D3Vector  {}
  Vel           D3Vector  {}
  r4Life        REAL4     ?
  dTarget       DWORD     ?                             ;Index of the unit + 1, rocket: 1 = the jet
  dNumber       DWORD     ?                             ;Number of the target
  r4Smoke       REAL4     ?
SHOT ends

CHUNK struc
  Pos           D3Vector  {}
  Vel           D3Vector  {}
  r4Life        REAL4     ?
  r4Turn        REAL4     ?
  r4Spin        REAL4     ?
  r4Big         REAL4     ?
CHUNK ends

FLYER struc
  Pos           D3Vector  {}
  Vel           D3Vector  {}
  r4Yaw         REAL4     ?
  r4Pitch       REAL4     ?
  r4Roll        REAL4     ?
  r4Speed       REAL4     ?
  r4Turning     REAL4     ?                             ;Smoothed inputs
  r4Climbing    REAL4     ?
  r4InX         REAL4     ?                             ;Inputs -1..1
  r4InY         REAL4     ?                             ;1 = nose up
  bFire         DWORD     ?
  bBoost        DWORD     ?
  bBrake        DWORD     ?
  bMissile      DWORD     ?                             ;Once per press
  sdRoll        SDWORD    ?                             ;Once per press: -1, 1
  r4RollTime    REAL4     ?
  r4RollSide    REAL4     ?
  r4Shield      REAL4     ?
  dMissiles     DWORD     ?
  r4Safe        REAL4     ?                             ;Cannot be hit
  r4Hit         REAL4     ?                             ;Red picture
  r4Heal        REAL4     ?
  r4Scrape      REAL4     ?
  r4FireWait    REAL4     ?
  dGun          DWORD     ?
  r4Burner      REAL4     ?                             ;0..1
  r4Ground      REAL4     ?                             ;Height above the ground
  bWater        DWORD     ?
  Pose          MODELPOSE {}
FLYER ends

Object CanyonGame, CanyonGameID, Primer
  RedefineMethod  Done
  VirtualMethod   Draw,             $ObjPtr(D3RasterCamera), $ObjPtr(SceneLight)
  VirtualMethod   DrawLights,       $ObjPtr(D3RasterCamera), REAL4
  RedefineMethod  Init,             POINTER, POINTER, POINTER, POINTER, POINTER
  VirtualMethod   PlaceCamera,      $ObjPtr(D3RasterCamera), REAL4
  VirtualMethod   StartWorld,       DWORD, DWORD
  VirtualMethod   Update,           REAL4
  StaticMethod    Fire,             REAL4
  StaticMethod    FirePlasma,       POINTER, REAL4, REAL4
  StaticMethod    FireRocket,       POINTER
  StaticMethod    HitStone,         DWORD, POINTER, DWORD
  StaticMethod    HitStones
  StaticMethod    HurtJet,          REAL4
  StaticMethod    HurtUnit,         POINTER, REAL4
  StaticMethod    MoveJet,          REAL4
  StaticMethod    MoveShots,        REAL4
  StaticMethod    MoveUnits,        REAL4
  StaticMethod    NewShot,          DWORD, POINTER, POINTER, REAL4
  StaticMethod    NextEvents
  StaticMethod    Noise,            DWORD, REAL4, POINTER
  StaticMethod    Gain,             DWORD, POINTER
  StaticMethod    Pilot
  StaticMethod    PlayLoops
  StaticMethod    PoseUnit,         POINTER, POINTER
  StaticMethod    Respawn
  StaticMethod    Scatter,          POINTER, POINTER, DWORD
  StaticMethod    SelectTarget,     REAL4
  StaticMethod    Spawn,            DWORD, REAL4, REAL4, REAL4
  StaticMethod    StoneAhead,       POINTER, POINTER
  StaticMethod    Tell,             POINTER
  StaticMethod    UpdateParts,      REAL4

  DefineVariable  pLand,            POINTER,      NULL
  DefineVariable  pModels,          POINTER,      NULL
  DefineVariable  pEffects,         POINTER,      NULL
  DefineVariable  pMixer,           POINTER,      NULL
  DefineVariable  pSound,           POINTER,      NULL    ;NULL: silent
  DefineVariable  dState,           DWORD,        STATE_FLY
  DefineVariable  r4State,          REAL4,        0.0     ;Time in this state
  DefineVariable  dWorld,           DWORD,        0
  DefineVariable  dLevel,           DWORD,        1       ;0 = easy, 2 = hard
  DefineVariable  bPilot,           DWORD,        FALSE   ;The computer flies
  DefineVariable  dSeed,            DWORD,        1
  DefineVariable  dSerial,          DWORD,        0
  DefineVariable  dEvent,           DWORD,        0
  DefineVariable  dLives,           DWORD,        GAME_LIVES
  DefineVariable  dScore,           DWORD,        0
  DefineVariable  dKills,           DWORD,        0
  DefineVariable  dChain,           DWORD,        0
  DefineVariable  r4Chain,          REAL4,        0.0
  DefineVariable  dGain,            DWORD,        0       ;Shown for a short time
  DefineVariable  r4Gain,           REAL4,        0.0
  DefineVariable  pGainText,        POINTER,      NULL
  DefineVariable  r4LowTime,        REAL4,        0.0
  DefineVariable  pMessage,         POINTER,      NULL    ;Radio
  DefineVariable  r4Message,        REAL4,        0.0
  DefineVariable  dTarget,          DWORD,        0       ;Index of the unit + 1
  DefineVariable  dTargetNumber,    DWORD,        0
  DefineVariable  r4Lock,           REAL4,        0.0
  DefineVariable  bWarning,         DWORD,        FALSE   ;A rocket follows the jet
  DefineVariable  r4Beep,           REAL4,        0.0
  DefineVariable  bBoss,            DWORD,        FALSE
  DefineVariable  r4BossFull,       REAL4,        0.0
  DefineVariable  r4BossNow,        REAL4,        0.0
  DefineVariable  r4Supply,         REAL4,        0.0
  DefineVariable  r4Help,           REAL4,        0.0     ;Time until the gunship gets help
  DefineVariable  r4Finale,         REAL4,        0.0     ;The fortress explodes
  DefineVariable  r4Weather,        REAL4,        5.0     ;Time until the next lightning
  DefineVariable  r4Thunder,        REAL4,        0.0
  DefineVariable  r4Shake,          REAL4,        0.0
  DefineVariable  r4PilotTime,      REAL4,        0.0
  DefineVariable  bCamReset,        DWORD,        TRUE
  DefineVariable  r4CamYaw,         REAL4,        0.0
  DefineVariable  r4CamPitch,       REAL4,        0.0
  DefineVariable  r4CamRoll,        REAL4,        0.0
  DefineVariable  r4CamTan,         REAL4,        0.62
  DefineVariable  Jet,              FLYER,        {}
  DefineVariable  FortPose,         MODELPOSE,    {}
  DefineVariable  Units,            UNIT,         GAME_UNITS dup({})
  DefineVariable  Shots,            SHOT,         GAME_SHOTS dup({})
  DefineVariable  Chunks,           CHUNK,        GAME_CHUNKS dup({})
ObjectEnd

.const
r4GmCruise      REAL4     160.0                         ;[m/s]
r4GmFast        REAL4     265.0                         ;With boost
r4GmSlow        REAL4     105.0                         ;With brake
r4GmFull        REAL4     100.0                         ;Full shield
r4GmTracer      REAL4     900.0                         ;In addition to the speed of the jet
r4GmPlasma      REAL4     300.0                         ;In relation to the jet
r4GmKmh         REAL4     3.6
r4GmFort        REAL4     1.45                          ;Size of the fortress
JetEnds         D3Vector  {0.0, 0.0, 9.2}, {-5.6, -0.12, -3.6}, {5.6, -0.12, -3.6}, {0.0, 2.9, -6.4} ;Nose, wings, fin
r4GmYawLimit    REAL4     0.95                          ;Around the direction of the canyon
r4GmPitchLimit  REAL4     0.72
r4GmMinusLimit  REAL4     -0.72                         ;The same downwards
r4GmRollTime    REAL4     0.75
r4GmPi          REAL4     3.14159265
GmDamage        REAL4     0.55, 1.0, 1.4                ;By the level
GmPatience      REAL4     1.5, 1.0, 0.72                ;Time between shots
GmError         REAL4     20.0, 10.0, 5.0               ;Aiming error [m]
GmStrength      REAL4     0.8, 1.0, 1.25                ;Hits of the bosses
CStr szGainLow, "Low flight"
CStr szGainArch, "Through the gate"
CStr szGainRing, "Supplies"
CStr szGainKill, ""

.code
; --------------------------------------------------------------------------------------------------
; Macros:     GmTurnAngle, GmPick, GmLocal
; Purpose:    GmTurnAngle: xmm0 = angle between -pi and pi.
;             GmPick: xmm0 = value of a table by the level.
;             GmLocal: LandLine for a z in memory.

GmPick macro Table:req
  mov eax, [xsi].dLevel
  lea xcx, Table
  movss xmm0, REAL4 ptr [xcx + 4*xax]
endm

GmRandom macro Smallest:req, Largest:req
  invoke MtRandom, addr [xsi].dSeed, Smallest, Largest
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  AngleTo
; Purpose:    Calculate yaw and pitch of a direction.
; Arguments:  Arg1: -> D3Vector.
;             Arg2: -> REAL4, yaw.
;             Arg3: -> REAL4, pitch.
; Return:     Nothing.

AngleTo proc uses xbx, pVec:POINTER, pYaw:POINTER, pPitch:POINTER
  mov xbx, pVec
  mov xcx, pYaw
  fld [xbx].D3Vector.r4X
  fld [xbx].D3Vector.r4Z
  fpatan
  fstp REAL4 ptr [xcx]
  mov xcx, pPitch
  fld [xbx].D3Vector.r4Y
  fld [xbx].D3Vector.r4X
  fmul st(0), st(0)
  fld [xbx].D3Vector.r4Z
  fmul st(0), st(0)
  faddp st(1), st(0)
  fsqrt
  fpatan
  fstp REAL4 ptr [xcx]
  ret
AngleTo endp

; --------------------------------------------------------------------------------------------------
; Procedure:  WrapAngle
; Purpose:    Bring an angle between -pi and pi.
; Arguments:  Arg1: Angle.
; Return:     xmm0 = angle.

WrapAngle proc r4Angle:REAL4
  movss xmm0, r4Angle
  movss xmm1, xmm0
  divss xmm1, $CReal4(6.28318531)                       ;2*pi
  cvtss2si eax, xmm1
  cvtsi2ss xmm1, eax
  mulss xmm1, $CReal4(6.28318531)                       ;2*pi
  subss xmm0, xmm1
  ret
WrapAngle endp

; --------------------------------------------------------------------------------------------------
; Procedure:  VecLength
; Purpose:    Calculate the length of a vector.
; Arguments:  Arg1: -> D3Vector.
; Return:     xmm0 = length.

VecLength proc pVec:POINTER
  ?mov ecx, pVec
  VDot [xcx].D3Vector, [xcx].D3Vector
  sqrtss xmm0, xmm0
  ret
VecLength endp

; ==================================================================================================
;    CanyonGame implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     CanyonGame.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method CanyonGame.Done, uses xsi
  SetObject xsi
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonGame.Init
; Purpose:    Initialize the object.
; Arguments:  Arg1: -> Owner object.
;             Arg2: -> CanyonLand.
;             Arg3: -> CanyonModels.
;             Arg4: -> CanyonEffects.
;             Arg5: -> SoundMixer.
; Return:     Nothing.

Method CanyonGame.Init, uses xsi, pOwner:POINTER, pLandObj:POINTER, pModelObj:POINTER, pEffectObj:POINTER, pMixerObj:POINTER
  SetObject xsi
  ACall xsi.Init, pOwner
  m2m [xsi].pLand, pLandObj, xax
  m2m [xsi].pModels, pModelObj, xax
  m2m [xsi].pEffects, pEffectObj, xax
  m2m [xsi].pMixer, pMixerObj, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonGame.StartWorld
; Purpose:    Begin a mission.
; Arguments:  Arg1: Number of the world, 0..WORLD_COUNT - 1.
;             Arg2: TRUE: new game, FALSE: keep score, lives and missiles.
; Return:     Nothing.

Method CanyonGame.StartWorld, uses xbx xdi xsi, dNumber:DWORD, bNew:DWORD
  local r4Old:REAL4, dOld:DWORD

  SetObject xsi
  m2m [xsi].dWorld, dNumber, eax
  mov dOld, GAME_MISSILES/2
  .if bNew != FALSE
    mov [xsi].dScore, 0
    mov [xsi].dKills, 0
    mov [xsi].dLives, GAME_LIVES
  .else
    mov eax, [xsi].Jet.dMissiles
    .if eax > dOld
      mov dOld, eax
    .endif
  .endif
  invoke MemZero, addr [xsi].Jet, sizeof(FLYER)
  invoke MemZero, addr [xsi].Units, GAME_UNITS*sizeof(UNIT)
  invoke MemZero, addr [xsi].Shots, GAME_SHOTS*sizeof(SHOT)
  invoke MemZero, addr [xsi].Chunks, GAME_CHUNKS*sizeof(CHUNK)
  m2m [xsi].Jet.dMissiles, dOld, eax
  xor eax, eax
  mov [xsi].dState, STATE_FLY
  mov [xsi].dEvent, eax
  mov [xsi].dChain, eax
  mov [xsi].dTarget, eax
  mov [xsi].bBoss, eax
  mov [xsi].bWarning, eax
  mov [xsi].r4State, eax                                ;0.0
  mov [xsi].r4Chain, eax
  mov [xsi].r4Gain, eax
  mov [xsi].r4Message, eax
  mov [xsi].r4Lock, eax
  mov [xsi].r4Finale, eax
  mov [xsi].r4Shake, eax
  mov [xsi].r4Thunder, eax
  mov [xsi].r4LowTime, eax
  mov [xsi].bCamReset, TRUE
  mov [xsi].dSeed, 12345                                ;Every game begins with the same random numbers
  mov xbx, [xsi].pEffects
  OCall xbx::CanyonEffects.Reset

  m2m r4LandArena, $CReal4(1.0e9), eax                  ;Very far away: no arena
  .if dNumber == WORLD_COUNT - 1
    m2m r4LandArena, $CReal4(17800.0), eax              ;The canyon becomes wide there, room for the final fight [m]
  .endif
  mov xdi, [xsi].pLand
  OCall xdi::CanyonLand.SetTheme, dNumber
  mov xbx, [xsi].pModels
  OCall xbx::CanyonModels.SetLight, [xdi].$Obj(CanyonLand).pTheme
  mov xbx, [xsi].pEffects
  mov xax, [xdi].$Obj(CanyonLand).pTheme
  m2m [xbx].$Obj(CanyonEffects).dHaze, [xax].LANDTHEME.dHaze, ecx
  m2m [xbx].$Obj(CanyonEffects).r4HazeFrom, [xax].LANDTHEME.r4HazeFrom, ecx
  m2m [xbx].$Obj(CanyonEffects).r4HazeTo, [xax].LANDTHEME.r4HazeTo, ecx

  m2m [xsi].Jet.Pos.r4Z, $CReal4(500.0), eax            ;Start [m]
  m2m [xsi].Jet.r4Shield, r4GmFull, eax
  m2m [xsi].Jet.r4Speed, r4GmCruise, eax
  m2m [xsi].Jet.r4Safe, $CReal4(3.0), eax
  m2m [xsi].Jet.r4Ground, r4GmFull, eax
  OCall xdi::CanyonLand.Prepare, [xsi].Jet.Pos.r4Z, LAND_CHUNKS
  OCall xsi.Respawn
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonGame.Respawn
; Purpose:    Put the jet into the middle of the canyon.
; Arguments:  None.
; Return:     Nothing.

Method CanyonGame.Respawn, uses xdi xsi
  local Place:LANDPLACE

  SetObject xsi
  mov xdi, [xsi].pLand
  invoke LandLine, [xdi].$Obj(CanyonLand).pTheme, [xsi].Jet.Pos.r4Z, addr Place
  m2m [xsi].Jet.Pos.r4X, Place.r4Center, eax
  invoke LandSurface, xdi, [xsi].Jet.Pos.r4X, [xsi].Jet.Pos.r4Z
  addss xmm0, $CReal4(85.0)                             ;Height above the ground at the start [m]
  movss [xsi].Jet.Pos.r4Y, xmm0
  fld Place.r4Slope
  fld1
  fpatan
  fstp [xsi].Jet.r4Yaw
  xor eax, eax
  mov [xsi].Jet.r4Pitch, eax
  mov [xsi].Jet.r4Roll, eax
  mov [xsi].Jet.r4Turning, eax
  mov [xsi].Jet.r4Climbing, eax
  mov [xsi].Jet.r4RollTime, eax
  mov [xsi].Jet.sdRoll, eax
  mov [xsi].Jet.bMissile, eax
  m2m [xsi].Jet.r4Speed, r4GmCruise, eax
  m2m [xsi].Jet.r4Shield, r4GmFull, eax
  invoke PoseInit, addr [xsi].Jet.Pose, addr [xsi].Jet.Pos, r4MtOne
  invoke PoseAngles, addr [xsi].Jet.Pose, [xsi].Jet.r4Yaw, [xsi].Jet.r4Pitch, [xsi].Jet.r4Roll
  VMad [xsi].Jet.Vel, MtZero, [xsi].Jet.Pose.AxisZ, [xsi].Jet.r4Speed
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonGame.Tell
; Purpose:    Show a radio message.
; Arguments:  Arg1: -> Text.
; Return:     Nothing.

Method CanyonGame.Tell, uses xbx xsi, pText:POINTER
  SetObject xsi
  m2m [xsi].pMessage, pText, xax
  m2m [xsi].r4Message, $CReal4(6.0), eax                ;[s]
  .if [xsi].pSound != NULL
    mov xbx, [xsi].pSound
    OCall xbx::SoundMixer.Play, SND_RADIO, $CReal4(0.45), $CReal4(0.0), $CReal4(1.0)
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonGame.Noise
; Purpose:    Play a sound at a place.
; Arguments:  Arg1: SND_xxx.
;             Arg2: Volume.
;             Arg3: -> D3Vector or NULL = at the jet.
; Return:     Nothing.

Method CanyonGame.Noise, uses xbx xsi, dSound:DWORD, r4Volume:REAL4, pPlace:POINTER
  local Diff:D3Vector, r4Dist:REAL4, r4Side:REAL4, r4Tune:REAL4

  SetObject xsi
  .if [xsi].pSound != NULL
    m2z r4Side
    .if pPlace != NULL
      mov xax, pPlace
      VSub Diff, [xax].D3Vector, [xsi].Jet.Pos
      invoke VecLength, addr Diff
      maxss xmm0, r4MtOne
      movss r4Dist, xmm0
      VDot Diff, [xsi].Jet.Pose.AxisX
      divss xmm0, r4Dist
      mulss xmm0, $CReal4(0.8)
      movss r4Side, xmm0
      movss xmm0, r4Dist
      mulss xmm0, $CReal4(0.0032)
      addss xmm0, r4MtOne
      movss xmm1, r4Volume
      divss xmm1, xmm0
      movss r4Volume, xmm1
    .endif
    GmRandom $CReal4(0.88), $CReal4(1.12)
    movss r4Tune, xmm0
    mov xbx, [xsi].pSound
    OCall xbx::SoundMixer.Play, dSound, r4Volume, r4Side, r4Tune
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonGame.Spawn
; Purpose:    Add a unit.
; Arguments:  Arg1: KIND_xxx.
;             Arg2: Place beside the middle of the canyon.
;             Arg3: Height above the ground.
;             Arg4: z.
; Return:     xax -> UNIT or NULL.

Method CanyonGame.Spawn, uses xbx xdi xsi, dKind:DWORD, r4Off:REAL4, r4Up:REAL4, r4Z:REAL4
  local Place:LANDPLACE, dLeft:DWORD, r4Factor:REAL4

  SetObject xsi
  lea xbx, [xsi].Units
  mov dLeft, GAME_UNITS
  .while dLeft != 0
    .break .if [xbx].UNIT.dKind == KIND_NONE
    add xbx, sizeof UNIT
    dec dLeft
  .endw
  .if dLeft == 0
    xor eax, eax
    ExitMethod
  .endif
  invoke MemZero, xbx, sizeof(UNIT)
  m2m [xbx].UNIT.dKind, dKind, eax
  inc [xsi].dSerial
  m2m [xbx].UNIT.dNumber, [xsi].dSerial, eax
  mov xdi, [xsi].pLand
  invoke LandLine, [xdi].$Obj(CanyonLand).pTheme, r4Z, addr Place
  movss xmm0, Place.r4Center
  addss xmm0, r4Off
  movss [xbx].UNIT.Pos.r4X, xmm0
  m2m [xbx].UNIT.Pos.r4Z, r4Z, eax
  invoke LandSurface, xdi, [xbx].UNIT.Pos.r4X, r4Z
  addss xmm0, r4Up
  movss [xbx].UNIT.Pos.r4Y, xmm0
  m2m [xbx].UNIT.r4Off, r4Off, eax
  m2m [xbx].UNIT.r4Up, r4Up, eax
  movss xmm0, r4Z
  subss xmm0, [xsi].Jet.Pos.r4Z
  movss [xbx].UNIT.r4Along, xmm0
  fld Place.r4Slope
  fld1
  fpatan
  fstp [xbx].UNIT.r4Yaw
  GmRandom $CReal4(0.0), $CReal4(6.28)                  ;Any angle, 2*pi
  movss [xbx].UNIT.r4Phase, xmm0
  imul eax, dKind, sizeof KINDDATA
  lea xdi, KindTable
  add xdi, xax
  m2m [xbx].UNIT.r4Radius, [xdi].KINDDATA.r4Radius, eax
  GmRandom $CReal4(0.6), $CReal4(1.6)
  mulss xmm0, [xdi].KINDDATA.r4Fire
  movss [xbx].UNIT.r4Fire, xmm0
  m2m r4Factor, r4MtOne, eax
  .if [xdi].KINDDATA.bBoss != FALSE
    GmPick GmStrength
    movss r4Factor, xmm0
  .endif
  movss xmm0, [xdi].KINDDATA.r4Hits
  mulss xmm0, r4Factor
  movss [xbx].UNIT.r4Hits, xmm0
  .if dKind == KIND_ARCH
    mov ecx, [xsi].dWorld
    lea xax, ArchWidth
    m2m [xbx].UNIT.r4Wide, REAL4 ptr [xax + 4*xcx], edx
    lea xax, ArchHeight
    m2m [xbx].UNIT.r4Tall, REAL4 ptr [xax + 4*xcx], edx
    m2z [xbx].UNIT.Pos.r4Y
  .endif
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonGame.NextEvents
; Purpose:    Let the units of the mission appear.
; Arguments:  None.
; Return:     Nothing.

Method CanyonGame.NextEvents, uses xbx xdi xsi
  local dLeft:DWORD, r4Off:REAL4, r4Z:REAL4, pKind:POINTER, dPart:DWORD, pUnit:POINTER

  SetObject xsi
  .while TRUE
    mov eax, [xsi].dWorld
    lea xcx, Missions
    mov xbx, POINTER ptr [xcx + sizeof(POINTER)*xax]
    imul eax, [xsi].dEvent, sizeof MISSIONEVENT
    add xbx, xax
    .break .if [xbx].MISSIONEVENT.dKind == KIND_NONE
    imul eax, [xbx].MISSIONEVENT.dKind, sizeof KINDDATA
    lea xcx, KindTable
    add xcx, xax
    mov pKind, xcx
    movss xmm0, [xsi].Jet.Pos.r4Z
    addss xmm0, [xcx].KINDDATA.r4Lead
    comiss xmm0, [xbx].MISSIONEVENT.r4Z
    .break .if CARRY?
    inc [xsi].dEvent
    .if [xbx].MISSIONEVENT.pText != NULL
      OCall xsi.Tell, [xbx].MISSIONEVENT.pText
    .endif
    .continue .if [xbx].MISSIONEVENT.dKind == KIND_TEXT
    m2m r4Off, [xbx].MISSIONEVENT.r4Off, eax
    m2m r4Z, [xbx].MISSIONEVENT.r4Z, eax
    .if [xbx].MISSIONEVENT.dKind == KIND_FIGHTER
      movss xmm0, [xsi].Jet.Pos.r4Z
      addss xmm0, $CReal4(2300.0)                       ;Appears so far ahead [m]
      movss r4Z, xmm0
    .elseif [xbx].MISSIONEVENT.dKind == KIND_CHASER || [xbx].MISSIONEVENT.dKind == KIND_ACE || \
            [xbx].MISSIONEVENT.dKind == KIND_BOMBER || [xbx].MISSIONEVENT.dKind == KIND_GUNSHIP
      movss xmm0, [xsi].Jet.Pos.r4Z
      subss xmm0, $CReal4(110.0)                        ;Appears behind the jet and overtakes it [m]
      movss r4Z, xmm0
    .elseif [xbx].MISSIONEVENT.dKind == KIND_FORT
      movss xmm0, [xsi].Jet.Pos.r4Z
      addss xmm0, $CReal4(2600.0)                       ;Far ahead, it comes nearer slowly [m]
      movss r4Z, xmm0
    .endif
    m2m dLeft, [xbx].MISSIONEVENT.dCount, eax
    .while dLeft != 0
      OCall xsi.Spawn, [xbx].MISSIONEVENT.dKind, r4Off, [xbx].MISSIONEVENT.r4Up, r4Z
      .if xax != NULL
        mov pUnit, xax
        mov xcx, pKind
        .if [xcx].KINDDATA.bBoss != FALSE || [xbx].MISSIONEVENT.dKind == KIND_FORT
          .if [xsi].bBoss == FALSE
            mov [xsi].bBoss, TRUE
            m2z [xsi].r4BossFull
            m2m [xsi].r4Supply, $CReal4(14.0), edx      ;First supplies after [s]
            m2m [xsi].r4Help, $CReal4(12.0), edx        ;First help for the enemy after [s]
          .endif
          .if [xbx].MISSIONEVENT.dKind != KIND_FORT
            movss xmm0, [xsi].r4BossFull
            addss xmm0, [xax].UNIT.r4Hits
            movss [xsi].r4BossFull, xmm0
          .else
            lea xdi, FortParts
            mov dPart, 0
            .while dPart < FORT_PARTS
              OCall xsi.Spawn, [xdi].FORTPART.dKind, $CReal4(0.0), $CReal4(200.0), r4Z
              .if xax != NULL
                mov ecx, dPart
                inc ecx
                mov [xax].UNIT.dPart, ecx
                movss xmm0, [xsi].r4BossFull
                addss xmm0, [xax].UNIT.r4Hits
                movss [xsi].r4BossFull, xmm0
              .endif
              add xdi, sizeof FORTPART
              inc dPart
            .endw
          .endif
          m2m [xsi].r4BossNow, [xsi].r4BossFull, edx
        .endif
      .endif
      movss xmm0, r4Off
      addss xmm0, [xbx].MISSIONEVENT.r4StepOff
      movss r4Off, xmm0
      movss xmm0, r4Z
      addss xmm0, [xbx].MISSIONEVENT.r4StepZ
      movss r4Z, xmm0
      dec dLeft
    .endw
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonGame.HitStone
; Purpose:    Check if the jet touches a solid model.
; Arguments:  Arg1: MODEL_xxx.
;             Arg2: -> MODELPOSE.
;             Arg3: TRUE = the jet can not fly over it: gate or bridge.
; Return:     Nothing.
; Note:       The body in the stone of a gate: the jet explodes. A wing or the fin: damage, and the jet is
;             pushed away. Stones on the ground throw the jet up, like the ground itself.

Method CanyonGame.HitStone, uses xbx xdi xsi, dModel:DWORD, pPose:POINTER, bGate:DWORD
  local Point:D3Vector, Way:D3Vector, dLine:DWORD, r4Hit:REAL4, r4Long:REAL4

  SetObject xsi
  lea xbx, [xsi].Jet
  mov xdi, [xsi].pModels
  mov dLine, 0
  .while dLine < 4
    ;Lines from the middle of the jet to its ends
    lea xcx, JetEnds
    imul eax, dLine, sizeof D3Vector
    add xcx, xax
    m2m Point.r4X, [xcx].D3Vector.r4X, eax
    m2m Point.r4Y, [xcx].D3Vector.r4Y, eax
    m2m Point.r4Z, [xcx].D3Vector.r4Z, eax
    invoke PosePoint, addr Way, addr [xbx].FLYER.Pose, Point.r4X, Point.r4Y, Point.r4Z
    VCopy Point, Way
    OCall xdi::CanyonModels.HitLine, dModel, pPose, addr [xbx].FLYER.Pos, addr Point
    .if eax != FALSE
      movss r4Hit, xmm0
      .if bGate == FALSE
        ;Up, above the stone
        mov xcx, pPose
        movss xmm0, [xcx].MODELPOSE.Scale.r4Y
        mulss xmm0, $CReal4(1.2)                        ;Way up per picture [m]
        addss xmm0, [xbx].FLYER.Pos.r4Y
        movss [xbx].FLYER.Pos.r4Y, xmm0
        movss [xbx].FLYER.Pose.Pos.r4Y, xmm0
        movss xmm0, [xbx].FLYER.r4Pitch
        maxss xmm0, $CReal4(0.34)                       ;At least 19 degrees up
        movss [xbx].FLYER.r4Pitch, xmm0
      .else
        VSub Way, [xbx].FLYER.Pos, Point
        VDot Way, Way
        sqrtss xmm0, xmm0
        movss r4Long, xmm0
        mulss xmm0, r4Hit                               ;Distance of the stone to the middle of the jet
        comiss xmm0, $CReal4(1.7)                       ;The body [m]
        .if CARRY? || dLine == 0
          m2z [xbx].FLYER.r4Safe                        ;Nothing helps against a wall of stone
          m2m [xbx].FLYER.r4Shield, $CReal4(0.001), eax
          OCall xsi.HurtJet, r4GmFull
          ExitMethod
        .endif
        ;Away from the stone, until it does not touch any more
        movss xmm0, r4MtOne
        subss xmm0, r4Hit
        movss xmm1, $CReal4(0.6)                        ;Additional distance [m]
        divss xmm1, r4Long
        addss xmm0, xmm1
        movss r4Hit, xmm0
        VMad [xbx].FLYER.Pos, [xbx].FLYER.Pos, Way, r4Hit
        VCopy [xbx].FLYER.Pose.Pos, [xbx].FLYER.Pos
      .endif
      .if [xbx].FLYER.r4Scrape == 0
        m2m [xbx].FLYER.r4Scrape, $CReal4(0.45), eax    ;Next damage after [s]
        OCall xsi.HurtJet, $CReal4(20.0)
        .if [xsi].dState != STATE_FLY
          ExitMethod
        .endif
        OCall xsi.Noise, SND_SCRAPE, r4MtOne, NULL
      .endif
    .endif
    inc dLine
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonGame.HitStones
; Purpose:    Check if the jet touches a gate, a bridge or a stone on the ground.
; Arguments:  None.
; Return:     Nothing.

Method CanyonGame.HitStones, uses xbx xdi xsi
  local Pose:MODELPOSE, Diff:D3Vector, dModel:DWORD, dLeft:DWORD, dProps:DWORD

  SetObject xsi
  lea xbx, [xsi].Units
  mov dLeft, GAME_UNITS
  .while dLeft != 0
    .if [xbx].UNIT.dKind == KIND_ARCH
      movss xmm0, [xbx].UNIT.Pos.r4Z
      subss xmm0, [xsi].Jet.Pos.r4Z
      andps xmm0, OWORD ptr Mt16Abs
      comiss xmm0, $CReal4(120.0)                       ;The canyon can cross it at an angle [m]
      .if CARRY?
        OCall xsi.PoseUnit, xbx, addr Pose
        mov eax, [xsi].dWorld
        lea xcx, ArchModels
        m2m dModel, DWORD ptr [xcx + 4*xax], edx
        OCall xsi.HitStone, dModel, addr Pose, TRUE
        .if [xsi].dState != STATE_FLY
          ExitMethod
        .endif
      .endif
    .endif
    add xbx, sizeof UNIT
    dec dLeft
  .endw

  ;Stones, crystals and cactuses in the chunks around the jet
  mov xdi, [xsi].pLand
  lea xdi, [xdi].$Obj(CanyonLand).Chunks
  mov dLeft, LAND_CHUNKS
  .while dLeft != 0
    movss xmm0, [xdi].LANDCHUNK.Middle.r4X
    subss xmm0, [xsi].Jet.Pos.r4X
    andps xmm0, OWORD ptr Mt16Abs
    movss xmm1, [xdi].LANDCHUNK.Middle.r4Z
    subss xmm1, [xsi].Jet.Pos.r4Z
    andps xmm1, OWORD ptr Mt16Abs
    maxss xmm0, xmm1
    comiss xmm0, $CReal4(190.0)                         ;Half of a chunk and the largest stone [m]
    .if CARRY? && [xdi].LANDCHUNK.sdRow != -1000000     ;-1000000 = empty
      lea xbx, [xdi].LANDCHUNK.Props
      m2m dProps, [xdi].LANDCHUNK.dPropCount, eax
      .while dProps != 0
        .if [xbx].LANDPROP.dModel < PLANT_FIR
          VSub Diff, [xbx].LANDPROP.Pos, [xsi].Jet.Pos
          VDot Diff, Diff
          comiss xmm0, $CReal4(1600.0)                  ;40 m
          .if CARRY?
            invoke PoseInit, addr Pose, addr [xbx].LANDPROP.Pos, [xbx].LANDPROP.r4Size
            invoke PoseAngles, addr Pose, [xbx].LANDPROP.r4Yaw, $CReal4(0.0), $CReal4(0.0)
            OCall xsi.HitStone, [xbx].LANDPROP.dModel, addr Pose, FALSE
            .if [xsi].dState != STATE_FLY
              ExitMethod
            .endif
          .endif
        .endif
        add xbx, sizeof LANDPROP
        dec dProps
      .endw
    .endif
    add xdi, sizeof LANDCHUNK
    dec dLeft
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonGame.HurtJet
; Purpose:    Reduce the shield of the jet.
; Arguments:  Arg1: Damage of the medium level.
; Return:     Nothing.

Method CanyonGame.HurtJet, uses xbx xsi, r4Damage:REAL4
  SetObject xsi
  .if [xsi].dState != STATE_FLY || [xsi].Jet.r4Safe != 0
    ExitMethod
  .endif
  GmPick GmDamage
  mulss xmm0, r4Damage
  .if [xsi].bPilot != FALSE
    mulss xmm0, $CReal4(0.25)                           ;The demonstration lasts longer
  .endif
  movss xmm2, xmm0                                      ;Small hits: only a light red picture
  mulss xmm2, $CReal4(0.035)
  addss xmm2, $CReal4(0.25)
  minss xmm2, r4MtOne
  maxss xmm2, [xsi].Jet.r4Hit
  movss [xsi].Jet.r4Hit, xmm2
  movss xmm1, [xsi].Jet.r4Shield
  subss xmm1, xmm0
  xorps xmm0, xmm0
  maxss xmm1, xmm0
  movss [xsi].Jet.r4Shield, xmm1
  m2m [xsi].r4Shake, r4MtOne, eax
  .if [xsi].Jet.r4Shield == 0
    mov [xsi].dState, STATE_DEAD
    m2z [xsi].r4State
    .if [xsi].bPilot == FALSE
      dec [xsi].dLives
    .endif
    mov [xsi].dChain, 0
    mov xbx, [xsi].pEffects
    OCall xbx::CanyonEffects.Blast, addr [xsi].Jet.Pos, $CReal4(12.0), addr [xsi].Jet.Vel ;12 = size of the explosion
    OCall xsi.Scatter, addr [xsi].Jet.Pos, addr [xsi].Jet.Vel, 10
    OCall xsi.Noise, SND_BIG, $CReal4(1.0), NULL
  .else
    OCall xsi.Noise, SND_HURT, $CReal4(0.8), NULL
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonGame.Scatter
; Purpose:    Add flying debris.
; Arguments:  Arg1: -> D3Vector, place.
;             Arg2: -> D3Vector, speed.
;             Arg3: Number.
; Return:     Nothing.

Method CanyonGame.Scatter, uses xbx xdi xsi, pPlace:POINTER, pSpeed:POINTER, dCount:DWORD
  local dLeft:DWORD

  SetObject xsi
  lea xbx, [xsi].Chunks
  mov dLeft, GAME_CHUNKS
  .while dLeft != 0 && dCount != 0
    .if [xbx].CHUNK.r4Life == 0
      mov xdi, pPlace
      VCopy [xbx].CHUNK.Pos, [xdi].D3Vector
      mov xdi, pSpeed
      for Item, <r4X, r4Y, r4Z>
        GmRandom $CReal4(-38.0), $CReal4(38.0)          ;Speed of the pieces in all directions [m/s]
        movss xmm1, [xdi].D3Vector.Item
        mulss xmm1, $CReal4(0.75)
        addss xmm0, xmm1
        movss [xbx].CHUNK.Vel.Item, xmm0
      endm
      movss xmm0, [xbx].CHUNK.Vel.r4Y
      addss xmm0, $CReal4(18.0)                         ;More of them fly upwards
      movss [xbx].CHUNK.Vel.r4Y, xmm0
      GmRandom $CReal4(1.2), $CReal4(2.6)
      movss [xbx].CHUNK.r4Life, xmm0
      GmRandom $CReal4(4.0), $CReal4(14.0)              ;Radian per second
      movss [xbx].CHUNK.r4Spin, xmm0
      GmRandom $CReal4(0.5), $CReal4(1.7)
      movss [xbx].CHUNK.r4Big, xmm0
      dec dCount
    .endif
    add xbx, sizeof CHUNK
    dec dLeft
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonGame.Gain
; Purpose:    Add points and show them.
; Arguments:  Arg1: Points.
;             Arg2: -> Text.
; Return:     Nothing.

Method CanyonGame.Gain, uses xsi, dPoints:DWORD, pText:POINTER
  SetObject xsi
  mov eax, dPoints
  add [xsi].dScore, eax
  mov [xsi].dGain, eax
  m2m [xsi].pGainText, pText, xax
  m2m [xsi].r4Gain, $CReal4(1.6), eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonGame.HurtUnit
; Purpose:    Damage a unit.
; Arguments:  Arg1: -> UNIT.
;             Arg2: Damage.
; Return:     Nothing.

Method CanyonGame.HurtUnit, uses xbx xdi xsi, pUnit:POINTER, r4Damage:REAL4
  local r4Big:REAL4, dPoints:DWORD

  SetObject xsi
  mov xbx, pUnit
  imul eax, [xbx].UNIT.dKind, sizeof KINDDATA
  lea xdi, KindTable
  add xdi, xax
  .if [xdi].KINDDATA.bTarget == FALSE
    ExitMethod
  .endif
  .if [xbx].UNIT.dKind == KIND_CORE && [xbx].UNIT.dState == 0
    ExitMethod                                          ;Protected
  .endif
  m2m [xbx].UNIT.r4Flash, r4MtOne, eax
  movss xmm0, [xbx].UNIT.r4Hits
  subss xmm0, r4Damage
  xorps xmm1, xmm1
  maxss xmm0, xmm1
  movss [xbx].UNIT.r4Hits, xmm0
  .if [xbx].UNIT.r4Hits != 0
    ExitMethod
  .endif

  ;Destroyed
  mov xcx, [xsi].pEffects
  OCall xcx::CanyonEffects.Blast, addr [xbx].UNIT.Pos, [xdi].KINDDATA.r4Blast, addr [xbx].UNIT.Vel
  OCall xsi.Scatter, addr [xbx].UNIT.Pos, addr [xbx].UNIT.Vel, 6
  movss xmm0, [xdi].KINDDATA.r4Blast
  comiss xmm0, $CReal4(20.0)                            ;Only large explosions make the loud noise
  .if CARRY?
    OCall xsi.Noise, SND_BLAST, $CReal4(1.0), addr [xbx].UNIT.Pos
  .else
    OCall xsi.Noise, SND_BIG, $CReal4(1.0), addr [xbx].UNIT.Pos
    m2m [xsi].r4Shake, r4MtOne, eax
  .endif
  inc [xsi].dKills
  .if [xsi].dChain < 8
    inc [xsi].dChain
  .endif
  m2m [xsi].r4Chain, $CReal4(5.0), eax                  ;The next hit has to come within this time [s]
  mov eax, [xdi].KINDDATA.dScore
  imul eax, [xsi].dChain
  mov dPoints, eax
  OCall xsi.Gain, dPoints, offset szGainKill
  .if [xbx].UNIT.dKind == KIND_CORE
    m2m [xsi].r4Finale, $CReal4(6.0), eax               ;Time to fall down [s]
  .endif
  mov [xbx].UNIT.dKind, KIND_NONE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonGame.NewShot
; Purpose:    Add a shot.
; Arguments:  Arg1: SHOT_xxx.
;             Arg2: -> D3Vector, place.
;             Arg3: -> D3Vector, speed.
;             Arg4: Life [s].
; Return:     xax -> SHOT or NULL.

Method CanyonGame.NewShot, uses xbx xsi, dKind:DWORD, pPlace:POINTER, pSpeed:POINTER, r4Life:REAL4
  SetObject xsi
  lea xbx, [xsi].Shots
  mov ecx, GAME_SHOTS
  .while ecx != 0
    .if [xbx].SHOT.dKind == SHOT_NONE
      m2m [xbx].SHOT.dKind, dKind, eax
      m2m [xbx].SHOT.r4Life, r4Life, eax
      mov xax, pPlace
      VCopy [xbx].SHOT.Pos, [xax].D3Vector
      mov xax, pSpeed
      VCopy [xbx].SHOT.Vel, [xax].D3Vector
      mov [xbx].SHOT.dTarget, 0
      m2z [xbx].SHOT.r4Smoke
      mov xax, xbx
      ExitMethod
    .endif
    add xbx, sizeof SHOT
    dec ecx
  .endw
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonGame.FirePlasma
; Purpose:    Shoot at the jet. The shot hits if the jet does not change its direction.
; Arguments:  Arg1: -> D3Vector, place.
;             Arg2: Aiming error [m], additional to the one of the level.
;             Arg3: Volume.
; Return:     Nothing.

Method CanyonGame.FirePlasma, uses xbx xsi, pPlace:POINTER, r4Error:REAL4, r4Volume:REAL4
  local Diff:D3Vector, r4Plus:REAL4, r4Minus:REAL4

  SetObject xsi
  mov xbx, pPlace
  GmPick GmError
  addss xmm0, r4Error
  movss r4Plus, xmm0
  xorps xmm0, OWORD ptr Mt16Sign
  movss r4Minus, xmm0
  VSub Diff, [xsi].Jet.Pos, [xbx].D3Vector
  for Item, <r4X, r4Y, r4Z>
    GmRandom r4Minus, r4Plus
    addss xmm0, Diff.Item
    movss Diff.Item, xmm0
  endm
  VNormal Diff
  VMad Diff, [xsi].Jet.Vel, Diff, r4GmPlasma
  OCall xsi.NewShot, SHOT_PLASMA, xbx, addr Diff, $CReal4(5.0) ;Life time [s]
  OCall xsi.Noise, SND_PLASMA, r4Volume, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonGame.FireRocket
; Purpose:    Start a rocket that follows the jet.
; Arguments:  Arg1: -> UNIT.
; Return:     Nothing.

Method CanyonGame.FireRocket, uses xbx xsi, pUnit:POINTER
  local Vel:D3Vector

  SetObject xsi
  mov xbx, pUnit
  VCopy Vel, [xbx].UNIT.Vel
  movss xmm0, Vel.r4Y
  addss xmm0, $CReal4(70.0)                             ;The rocket starts upwards [m/s]
  movss Vel.r4Y, xmm0
  OCall xsi.NewShot, SHOT_ROCKET, addr [xbx].UNIT.Pos, addr Vel, $CReal4(8.0)
  .if xax != NULL
    mov [xax].SHOT.dTarget, 1
  .endif
  OCall xsi.Noise, SND_ROCKET, $CReal4(0.9), addr [xbx].UNIT.Pos
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonGame.SelectTarget
; Purpose:    Find the unit nearest to the line of sight.
; Arguments:  Arg1: Time step.
; Return:     Nothing.

Method CanyonGame.SelectTarget, uses xbx xdi xsi, r4Time:REAL4
  local Diff:D3Vector, r4Dist:REAL4, r4Best:REAL4, dIndex:DWORD, dFound:DWORD

  SetObject xsi
  m2m r4Best, $CReal4(0.955), eax                       ;cos 17 degrees
  mov dFound, 0
  lea xbx, [xsi].Units
  mov dIndex, 0
  .while dIndex < GAME_UNITS
    .if [xbx].UNIT.dKind != KIND_NONE
      imul eax, [xbx].UNIT.dKind, sizeof KINDDATA
      lea xdi, KindTable
      add xdi, xax
      .if [xdi].KINDDATA.bTarget != FALSE && !([xbx].UNIT.dKind == KIND_CORE && [xbx].UNIT.dState == 0)
        VSub Diff, [xbx].UNIT.Pos, [xsi].Jet.Pos
        invoke VecLength, addr Diff
        movss r4Dist, xmm0
        comiss xmm0, $CReal4(1500.0)                    ;Farther away it can not be heard [m]
        .if CARRY?
          VDot Diff, [xsi].Jet.Pose.AxisZ
          divss xmm0, r4Dist
          mov eax, dIndex
          inc eax
          .if eax == [xsi].dTarget                      ;Keep it
            addss xmm0, $CReal4(0.012)
          .endif
          comiss xmm0, r4Best
          .if !CARRY?
            movss r4Best, xmm0
            mov dFound, eax
          .endif
        .endif
      .endif
    .endif
    add xbx, sizeof UNIT
    inc dIndex
  .endw
  mov eax, dFound
  .if eax != [xsi].dTarget
    mov [xsi].dTarget, eax
    m2z [xsi].r4Lock
  .endif
  .if eax != 0
    dec eax
    imul eax, eax, sizeof UNIT
    lea xbx, [xsi + xax].$Obj(CanyonGame).Units
    m2m [xsi].dTargetNumber, [xbx].UNIT.dNumber, eax
    m2m r4Dist, [xsi].r4Lock, eax
    movss xmm0, r4Time
    mulss xmm0, $CReal4(2.0)
    addss xmm0, [xsi].r4Lock
    minss xmm0, r4MtOne
    movss [xsi].r4Lock, xmm0
    .if [xsi].r4Lock == 3F800000h && r4Dist != 3F800000h && [xsi].Jet.dMissiles != 0 ;3F800000h = 1.0: just locked
      OCall xsi.Noise, SND_LOCK, $CReal4(0.35), NULL
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonGame.Fire
; Purpose:    Cannon and missiles of the jet.
; Arguments:  Arg1: Time step.
; Return:     Nothing.

Method CanyonGame.Fire, uses xbx xdi xsi, r4Time:REAL4
  local Place:D3Vector, Aim:D3Vector, r4Side:REAL4, r4Dist:REAL4, Diff:D3Vector

  SetObject xsi
  CountDown [xsi].Jet.r4FireWait, r4Time
  .if [xsi].Jet.bFire != FALSE && [xsi].Jet.r4FireWait == 0
    m2m [xsi].Jet.r4FireWait, $CReal4(0.075), eax
    xor [xsi].Jet.dGun, 1
    m2m r4Side, $CReal4(2.4), eax                       ;The two guns shoot in turn, 2.4 m beside the middle
    .if [xsi].Jet.dGun != 0
      m2m r4Side, $CReal4(-2.4), eax
    .endif
    invoke PosePoint, addr Place, addr [xsi].Jet.Pose, r4Side, $CReal4(-0.4), $CReal4(3.0)
    ;Point ahead of the jet, or the place of a target near the line of sight
    VMad Aim, [xsi].Jet.Pos, [xsi].Jet.Pose.AxisZ, $CReal4(650.0) ;Where both guns meet [m]
    .if [xsi].dTarget != 0
      mov eax, [xsi].dTarget
      dec eax
      imul eax, eax, sizeof UNIT
      lea xbx, [xsi + xax].$Obj(CanyonGame).Units
      VSub Diff, [xbx].UNIT.Pos, [xsi].Jet.Pos
      invoke VecLength, addr Diff
      movss r4Dist, xmm0
      divss xmm0, r4GmTracer                            ;Time of flight
      VSub Aim, [xbx].UNIT.Vel, [xsi].Jet.Vel
      movss xmm3, r4Dist
      divss xmm3, r4GmTracer
      movss r4Side, xmm3
      VMad Diff, [xbx].UNIT.Pos, Aim, r4Side            ;Place of the target then
      VSub Aim, Diff, [xsi].Jet.Pos
      VNormal Aim
      VDot Aim, [xsi].Jet.Pose.AxisZ
      comiss xmm0, $CReal4(0.9903)                      ;8 degrees
      .if CARRY?
        VMad Aim, [xsi].Jet.Pos, [xsi].Jet.Pose.AxisZ, $CReal4(650.0)
      .else
        VCopy Aim, Diff
      .endif
    .endif
    VSub Diff, Aim, Place
    VNormal Diff
    VMad Diff, [xsi].Jet.Vel, Diff, r4GmTracer
    OCall xsi.NewShot, SHOT_TRACER, addr Place, addr Diff, $CReal4(1.4)
    OCall xsi.Noise, SND_CANNON, $CReal4(0.34), NULL
  .endif

  .if [xsi].Jet.bMissile != FALSE
    mov [xsi].Jet.bMissile, FALSE
    .if [xsi].Jet.dMissiles != 0
      dec [xsi].Jet.dMissiles
      m2m r4Side, $CReal4(3.6), eax                     ;The missiles hang 3.6 m beside the middle, left and right in turn
      .if [xsi].Jet.dMissiles & 1
        m2m r4Side, $CReal4(-3.6), eax
      .endif
      invoke PosePoint, addr Place, addr [xsi].Jet.Pose, r4Side, $CReal4(-1.0), $CReal4(0.0)
      VMad Diff, [xsi].Jet.Vel, [xsi].Jet.Pose.AxisZ, $CReal4(90.0) ;Speed at the start [m/s]
      OCall xsi.NewShot, SHOT_MISSILE, addr Place, addr Diff, $CReal4(5.0) ;Life time [s]
      .if xax != NULL && [xsi].r4Lock == 3F800000h      ;3F800000h = 1.0: locked
        m2m [xax].SHOT.dTarget, [xsi].dTarget, ecx
        m2m [xax].SHOT.dNumber, [xsi].dTargetNumber, ecx
      .endif
      OCall xsi.Noise, SND_ROCKET, $CReal4(0.75), NULL
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonGame.MoveJet
; Purpose:    Move the jet, check the ground.
; Arguments:  Arg1: Time step.
; Return:     Nothing.

Method CanyonGame.MoveJet, uses xbx xdi xsi, r4Time:REAL4
  local Place:LANDPLACE, r4Value:REAL4, r4Path:REAL4, r4Target:REAL4, r4Aside:REAL4, r4Bank:REAL4, r4Below:REAL4, Point:D3Vector
  local Speed:D3Vector

  SetObject xsi
  lea xbx, [xsi].Jet
  mov xdi, [xsi].pLand
  CountDown [xbx].FLYER.r4Safe, r4Time
  CountDown [xbx].FLYER.r4Scrape, r4Time
  CountDown [xbx].FLYER.r4RollTime, r4Time

  ;Speed
  m2m r4Target, r4GmCruise, eax
  m2z r4Value
  .if [xbx].FLYER.bBoost != FALSE
    m2m r4Target, r4GmFast, eax
    m2m r4Value, r4MtOne, eax
  .elseif [xbx].FLYER.bBrake != FALSE
    m2m r4Target, r4GmSlow, eax
  .endif
  Toward [xbx].FLYER.r4Speed, r4Target, $CReal4(1.7), r4Time ;1.7, 5, 7, 6, ...: rates of Toward, larger = faster
  Toward [xbx].FLYER.r4Burner, r4Value, $CReal4(5.0), r4Time

  ;Direction
  invoke LandLine, [xdi].$Obj(CanyonLand).pTheme, [xbx].FLYER.Pos.r4Z, addr Place
  fld Place.r4Slope
  fld1
  fpatan
  fstp r4Path
  Toward [xbx].FLYER.r4Turning, [xbx].FLYER.r4InX, $CReal4(7.0), r4Time
  Toward [xbx].FLYER.r4Climbing, [xbx].FLYER.r4InY, $CReal4(7.0), r4Time
  movss xmm0, [xbx].FLYER.r4Turning
  mulss xmm0, $CReal4(1.15)                             ;Fastest turn [radian/s]
  mulss xmm0, r4Time
  addss xmm0, [xbx].FLYER.r4Yaw
  movss [xbx].FLYER.r4Yaw, xmm0
  ;Without input the jet turns slowly into the direction of the canyon
  movss xmm0, [xbx].FLYER.r4Turning
  andps xmm0, OWORD ptr Mt16Abs
  movss xmm1, r4MtOne
  subss xmm1, xmm0
  mulss xmm1, $CReal4(0.55)                             ;Rate at which it turns back
  movss r4Value, xmm1
  ;Far away from the canyon it turns back
  movss xmm0, [xbx].FLYER.Pos.r4X
  subss xmm0, Place.r4Center
  movss r4Aside, xmm0
  movss xmm2, xmm0
  andps xmm0, OWORD ptr Mt16Abs
  subss xmm0, Place.r4Half
  subss xmm0, $CReal4(230.0)                            ;So far beside the canyon is allowed [m]
  xorps xmm1, xmm1
  comiss xmm0, xmm1
  .if !CARRY?
    mulss xmm0, $CReal4(0.004)                          ;Angle per meter
    minss xmm0, $CReal4(0.75)                           ;43 degrees at most
    comiss xmm2, xmm1
    .if !CARRY?
      xorps xmm0, OWORD ptr Mt16Sign
    .endif
    addss xmm0, r4Path
    movss r4Path, xmm0
    m2m r4Value, $CReal4(2.6), eax
  .endif
  Toward [xbx].FLYER.r4Yaw, r4Path, r4Value, r4Time
  subss xmm0, r4Path
  minss xmm0, r4GmYawLimit
  movss xmm1, r4GmYawLimit
  xorps xmm1, OWORD ptr Mt16Sign
  maxss xmm0, xmm1
  addss xmm0, r4Path
  movss [xbx].FLYER.r4Yaw, xmm0

  movss xmm0, [xbx].FLYER.r4Climbing
  mulss xmm0, r4GmPitchLimit
  movss r4Target, xmm0
  ;Ceiling
  mov eax, [xsi].dWorld
  lea xcx, GameCeilings
  movss xmm1, REAL4 ptr [xcx + 4*xax]
  subss xmm1, [xbx].FLYER.Pos.r4Y
  mulss xmm1, $CReal4(0.012)                            ;Radian per meter: soft below the ceiling
  minss xmm0, xmm1
  maxss xmm0, r4GmMinusLimit
  movss r4Target, xmm0
  Toward [xbx].FLYER.r4Pitch, r4Target, $CReal4(3.2), r4Time

  ;Bank and barrel roll
  .if [xbx].FLYER.sdRoll != 0
    .if [xbx].FLYER.r4RollTime == 0
      m2m [xbx].FLYER.r4RollTime, r4GmRollTime, eax
      cvtsi2ss xmm0, [xbx].FLYER.sdRoll
      movss [xbx].FLYER.r4RollSide, xmm0
      OCall xsi.Noise, SND_ROLL, $CReal4(0.8), NULL
    .endif
    mov [xbx].FLYER.sdRoll, 0
  .endif
  movss xmm0, [xbx].FLYER.r4Turning
  mulss xmm0, $CReal4(1.05)                             ;Bank: 60 degrees at full turn
  movss r4Bank, xmm0
  Toward [xbx].FLYER.r4Roll, r4Bank, $CReal4(6.0), r4Time
  movss r4Bank, xmm0
  VCopy Speed, MtZero
  .if [xbx].FLYER.r4RollTime != 0
    movss xmm0, [xbx].FLYER.r4RollTime
    divss xmm0, r4GmRollTime
    movss xmm1, r4MtOne
    subss xmm1, xmm0
    movss r4Value, xmm1
    invoke MtSmooth, r4Value, $CReal4(0.0), r4MtOne
    mulss xmm0, $CReal4(6.28318531)                     ;One full roll, 2*pi
    mulss xmm0, [xbx].FLYER.r4RollSide
    addss xmm0, r4Bank
    movss r4Bank, xmm0
    movss xmm0, [xbx].FLYER.r4RollSide
    mulss xmm0, $CReal4(62.0)                           ;The roll moves the jet aside [m/s]
    movss Speed.r4X, xmm0
  .endif

  invoke PoseInit, addr [xbx].FLYER.Pose, addr [xbx].FLYER.Pos, r4MtOne
  invoke PoseAngles, addr [xbx].FLYER.Pose, [xbx].FLYER.r4Yaw, [xbx].FLYER.r4Pitch, r4Bank
  VMad [xbx].FLYER.Vel, Speed, [xbx].FLYER.Pose.AxisZ, [xbx].FLYER.r4Speed
  VMad [xbx].FLYER.Pos, [xbx].FLYER.Pos, [xbx].FLYER.Vel, r4Time
  ;Pale as long as it is safe, without blinking
  xorps xmm0, xmm0
  .if [xsi].dState == STATE_FLY && [xsi].bPilot == FALSE
    movss xmm0, [xbx].FLYER.r4Safe
    minss xmm0, r4MtOne
    mulss xmm0, $CReal4(0.35)
  .endif
  maxss xmm0, [xbx].FLYER.r4Hit
  movss [xbx].FLYER.Pose.r4Flash, xmm0

  ;Ground, below the jet and a little ahead
  VMad Point, [xbx].FLYER.Pos, [xbx].FLYER.Pose.AxisZ, $CReal4(14.0) ;14 m ahead
  invoke LandSurface, xdi, Point.r4X, Point.r4Z
  movss r4Below, xmm0
  invoke LandSurface, xdi, [xbx].FLYER.Pos.r4X, [xbx].FLYER.Pos.r4Z
  mov [xbx].FLYER.bWater, eax
  movss r4Value, xmm0
  movss xmm1, [xbx].FLYER.Pos.r4Y
  subss xmm1, xmm0
  movss [xbx].FLYER.r4Ground, xmm1
  movss xmm1, r4Below
  maxss xmm1, xmm0
  addss xmm1, $CReal4(3.2)
  movss r4Below, xmm1
  comiss xmm1, [xbx].FLYER.Pos.r4Y
  .if !CARRY?
    movss [xbx].FLYER.Pos.r4Y, xmm1
    m2m [xbx].FLYER.r4Ground, $CReal4(3.2), eax
    movss xmm0, [xbx].FLYER.r4Pitch
    maxss xmm0, $CReal4(0.34)                           ;At least 19 degrees up
    movss [xbx].FLYER.r4Pitch, xmm0
    .if [xbx].FLYER.r4Scrape == 0
      m2m [xbx].FLYER.r4Scrape, $CReal4(0.45), eax      ;Next damage by the ground after [s]
      OCall xsi.HurtJet, $CReal4(13.0)
      .if [xsi].dState == STATE_FLY
        OCall xsi.Noise, SND_SCRAPE, $CReal4(0.9), NULL
      .endif
    .endif
  .endif
  VCopy [xbx].FLYER.Pose.Pos, [xbx].FLYER.Pos           ;Drawn where the camera expects it
  .if [xsi].dState == STATE_FLY
    OCall xsi.HitStones
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonGame.StoneAhead
; Purpose:    Check if a gate, a bridge or a stone on the ground is in the way of a shot.
; Arguments:  Arg1: -> D3Vector, place of the shot.
;             Arg2: -> D3Vector, its next step.
; Return:     eax = TRUE if there is one, xmm0 = part of the step until then, 0..1.
; Note:       It uses the triangles that are drawn, like HitStones.

Method CanyonGame.StoneAhead, uses xbx xdi xsi, pPlace:POINTER, pStep:POINTER
  local Place:D3Vector, Goal:D3Vector, Pose:MODELPOSE, Diff:D3Vector, dModel:DWORD, dLeft:DWORD, dProps:DWORD
  local r4Best:REAL4, r4Reach:REAL4, pModel:POINTER

  SetObject xsi
  m2m pModel, [xsi].pModels, xax
  mov xax, pPlace
  VCopy Place, [xax].D3Vector
  mov xax, pStep
  VMad Goal, Place, [xax].D3Vector, r4MtOne
  mov xax, pStep
  VDot [xax].D3Vector, [xax].D3Vector
  sqrtss xmm0, xmm0
  addss xmm0, $CReal4(24.0)                             ;Radius of the largest stone [m]
  mulss xmm0, xmm0
  movss r4Reach, xmm0
  m2m r4Best, r4MtTwo, eax                              ;Nothing found

  ;Gates and bridges
  lea xbx, [xsi].Units
  mov dLeft, GAME_UNITS
  .while dLeft != 0
    .if [xbx].UNIT.dKind == KIND_ARCH
      movss xmm0, [xbx].UNIT.Pos.r4Z
      subss xmm0, Place.r4Z
      andps xmm0, OWORD ptr Mt16Abs
      comiss xmm0, $CReal4(250.0)                       ;Half of a bridge across the canyon and a step [m]
      .if CARRY?
        OCall xsi.PoseUnit, xbx, addr Pose
        mov eax, [xsi].dWorld
        lea xcx, ArchModels
        m2m dModel, DWORD ptr [xcx + 4*xax], edx
        mov xdi, pModel
        OCall xdi::CanyonModels.HitLine, dModel, addr Pose, addr Place, addr Goal
        .if eax != FALSE
          minss xmm0, r4Best
          movss r4Best, xmm0
        .endif
      .endif
    .endif
    add xbx, sizeof UNIT
    dec dLeft
  .endw

  ;Stones, crystals and cactuses in the chunks around the shot
  mov xdi, [xsi].pLand
  lea xdi, [xdi].$Obj(CanyonLand).Chunks
  mov dLeft, LAND_CHUNKS
  .while dLeft != 0
    movss xmm0, [xdi].LANDCHUNK.Middle.r4X
    subss xmm0, Place.r4X
    andps xmm0, OWORD ptr Mt16Abs
    movss xmm1, [xdi].LANDCHUNK.Middle.r4Z
    subss xmm1, Place.r4Z
    andps xmm1, OWORD ptr Mt16Abs
    maxss xmm0, xmm1
    comiss xmm0, $CReal4(230.0)                         ;Half of a chunk, a stone and a step [m]
    .if CARRY? && [xdi].LANDCHUNK.sdRow != -1000000     ;-1000000 = empty
      lea xbx, [xdi].LANDCHUNK.Props
      m2m dProps, [xdi].LANDCHUNK.dPropCount, eax
      .while dProps != 0
        .if [xbx].LANDPROP.dModel < PLANT_FIR
          VSub Diff, [xbx].LANDPROP.Pos, Place
          VDot Diff, Diff
          comiss xmm0, r4Reach
          .if CARRY?
            invoke PoseInit, addr Pose, addr [xbx].LANDPROP.Pos, [xbx].LANDPROP.r4Size
            invoke PoseAngles, addr Pose, [xbx].LANDPROP.r4Yaw, $CReal4(0.0), $CReal4(0.0)
            mov xcx, pModel
            OCall xcx::CanyonModels.HitLine, [xbx].LANDPROP.dModel, addr Pose, addr Place, addr Goal
            .if eax != FALSE
              minss xmm0, r4Best
              movss r4Best, xmm0
            .endif
          .endif
        .endif
        add xbx, sizeof LANDPROP
        dec dProps
      .endw
    .endif
    add xdi, sizeof LANDCHUNK
    dec dLeft
  .endw
  xor eax, eax
  movss xmm0, r4Best
  comiss xmm0, r4MtTwo
  .if CARRY?
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonGame.MoveShots
; Purpose:    Move all shots and check what they hit.
; Arguments:  Arg1: Time step.
; Return:     Nothing.

SteerShot macro Rate:req                                ;;Vel toward Wish
  for Item, <r4X, r4Y, r4Z>
    Toward [xbx].SHOT.Vel.Item, Wish.Item, Rate, r4Time
  endm
endm

Method CanyonGame.MoveShots, uses xbx xdi xsi, r4Time:REAL4
  local dLeft:DWORD, Diff:D3Vector, Wish:D3Vector, Step:D3Vector, r4Dist:REAL4, dUnits:DWORD, r4Part:REAL4, r4Damage:REAL4, bHit:DWORD
  local r4Reach:REAL4, pFx:POINTER, r4Slow:REAL4, bStone:DWORD

  SetObject xsi
  m2m pFx, [xsi].pEffects, xax
  mov [xsi].bWarning, FALSE
  lea xbx, [xsi].Shots
  mov dLeft, GAME_SHOTS
  .while dLeft != 0
    .if [xbx].SHOT.dKind != SHOT_NONE
      CountDown [xbx].SHOT.r4Life, r4Time
      .if [xbx].SHOT.r4Life == 0
        mov [xbx].SHOT.dKind, SHOT_NONE
        jmp @@Next
      .endif

      ;Steer
      .if [xbx].SHOT.dKind == SHOT_MISSILE
        .if [xbx].SHOT.dTarget != 0
          mov eax, [xbx].SHOT.dTarget
          dec eax
          imul eax, eax, sizeof UNIT
          lea xdi, [xsi + xax].$Obj(CanyonGame).Units
          mov eax, [xdi].UNIT.dNumber
          .if [xdi].UNIT.dKind == KIND_NONE || eax != [xbx].SHOT.dNumber
            mov [xbx].SHOT.dTarget, 0
          .else
            VSub Diff, [xdi].UNIT.Pos, [xbx].SHOT.Pos
            VNormal Diff
            VMad Wish, [xdi].UNIT.Vel, Diff, $CReal4(430.0) ;Speed of a missile with a target [m/s]
            SteerShot $CReal4(5.5)
          .endif
        .else
          VCopy Diff, [xbx].SHOT.Vel
          VNormal Diff
          VMad Wish, MtZero, Diff, $CReal4(620.0)       ;Speed without a target [m/s]
          SteerShot $CReal4(2.0)
        .endif
      .elseif [xbx].SHOT.dKind == SHOT_ROCKET
        .if [xsi].Jet.r4RollTime != 0 || [xsi].dState != STATE_FLY
          VSub Diff, [xsi].Jet.Pos, [xbx].SHOT.Pos      ;Too early rolls do not help
          invoke VecLength, addr Diff
          comiss xmm0, $CReal4(330.0)                   ;A roll helps only when the rocket is nearer [m]
          .if CARRY? || [xsi].dState != STATE_FLY
            mov [xbx].SHOT.dTarget, 0
            movss xmm0, [xbx].SHOT.r4Life
            minss xmm0, $CReal4(1.6)
            movss [xbx].SHOT.r4Life, xmm0
          .endif
        .endif
        .if [xbx].SHOT.dTarget != 0
          mov [xsi].bWarning, TRUE
          VSub Diff, [xsi].Jet.Pos, [xbx].SHOT.Pos
          VNormal Diff
          VMad Wish, [xsi].Jet.Vel, Diff, $CReal4(175.0) ;A little slower than the missiles of the jet [m/s]
          SteerShot $CReal4(2.3)
        .endif
      .endif
      VMad Step, MtZero, [xbx].SHOT.Vel, r4Time
      OCall xsi.StoneAhead, addr [xbx].SHOT.Pos, addr Step
      mov bStone, eax
      .if eax != FALSE                                  ;Only until the stone
        movss r4Part, xmm0
        VMad Step, MtZero, Step, r4Part
      .endif

      .if [xbx].SHOT.dKind == SHOT_TRACER || [xbx].SHOT.dKind == SHOT_MISSILE
        lea xdi, [xsi].Units
        mov dUnits, GAME_UNITS
        mov bHit, FALSE
        .while dUnits != 0
          .if [xdi].UNIT.dKind != KIND_NONE && [xdi].UNIT.dKind != KIND_RING && [xdi].UNIT.dKind != KIND_ARCH && \
              [xdi].UNIT.dKind != KIND_FORT
            ;Nearest point of the way to the middle, seen from the unit
            VMad Wish, MtZero, [xdi].UNIT.Vel, r4Time
            VSub Wish, Step, Wish
            VSub Diff, [xdi].UNIT.Pos, [xbx].SHOT.Pos
            VDot Wish, Wish
            maxss xmm0, r4MtTiny
            movss r4Dist, xmm0
            VDot Diff, Wish
            divss xmm0, r4Dist
            xorps xmm1, xmm1
            maxss xmm0, xmm1
            minss xmm0, r4MtOne
            movss r4Part, xmm0
            VMad Wish, MtZero, Wish, r4Part
            VSub Diff, Diff, Wish
            VDot Diff, Diff
            movss xmm1, [xdi].UNIT.r4Radius
            mulss xmm1, xmm1
            comiss xmm0, xmm1
            .if CARRY?
              VMad [xbx].SHOT.Pos, [xbx].SHOT.Pos, Step, r4Part
              m2m r4Damage, r4MtOne, eax
              .if [xbx].SHOT.dKind == SHOT_MISSILE
                m2m r4Damage, $CReal4(9.0), eax         ;A missile counts like 9 tracers
              .endif
              OCall xsi.HurtUnit, xdi, r4Damage
              mov bHit, TRUE
              .break
            .endif
          .endif
          add xdi, sizeof UNIT
          dec dUnits
        .endw
        .if bHit != FALSE
          mov xdi, pFx
          .if [xbx].SHOT.dKind == SHOT_MISSILE
            OCall xdi::CanyonEffects.Blast, addr [xbx].SHOT.Pos, $CReal4(6.0), addr [xsi].Jet.Vel
            OCall xsi.Noise, SND_BLAST, $CReal4(0.7), addr [xbx].SHOT.Pos
          .else
            OCall xdi::CanyonEffects.Puff, addr [xbx].SHOT.Pos, addr [xsi].Jet.Vel, $CReal4(3.0), $CReal4(16.0), $CReal4(0.14), \
                                           $CReal4(1.0), 00FFD890h, SPRITE_FLASH, TRUE
            OCall xsi.Noise, SND_TICK, $CReal4(0.45), addr [xbx].SHOT.Pos
          .endif
          mov [xbx].SHOT.dKind, SHOT_NONE
          jmp @@Next
        .endif
        VMad [xbx].SHOT.Pos, [xbx].SHOT.Pos, Step, r4MtOne

      .else
        ;Shots of the enemies
        VMad Wish, MtZero, [xsi].Jet.Vel, r4Time
        VSub Wish, Step, Wish
        VSub Diff, [xsi].Jet.Pos, [xbx].SHOT.Pos
        VDot Wish, Wish
        maxss xmm0, r4MtTiny
        movss r4Dist, xmm0
        VDot Diff, Wish
        divss xmm0, r4Dist
        xorps xmm1, xmm1
        maxss xmm0, xmm1
        minss xmm0, r4MtOne
        movss r4Part, xmm0
        VMad Wish, MtZero, Wish, r4Part
        VSub Diff, Diff, Wish
        invoke VecLength, addr Diff
        movss r4Dist, xmm0
        m2m r4Reach, $CReal4(4.6), eax                  ;Hits within this distance [m]
        m2m r4Damage, $CReal4(7.0), eax                 ;Of 100
        .if [xbx].SHOT.dKind == SHOT_ROCKET
          m2m r4Reach, $CReal4(8.0), eax                ;A rocket does not need to be as exact
          m2m r4Damage, $CReal4(24.0), eax
        .endif
        .if [xsi].Jet.r4RollTime != 0
          m2z r4Reach
        .endif
        movss xmm0, r4Dist
        comiss xmm0, r4Reach
        .if CARRY? && [xsi].dState == STATE_FLY
          mov xdi, pFx
          .if [xbx].SHOT.dKind == SHOT_ROCKET
            OCall xdi::CanyonEffects.Blast, addr [xbx].SHOT.Pos, $CReal4(5.0), addr [xsi].Jet.Vel
          .else
            OCall xdi::CanyonEffects.Puff, addr [xsi].Jet.Pos, addr [xsi].Jet.Vel, $CReal4(4.0), $CReal4(22.0), $CReal4(0.2), \
                                           $CReal4(1.0), 00FF8850h, SPRITE_FLASH, TRUE
          .endif
          OCall xsi.HurtJet, r4Damage
          mov [xbx].SHOT.dKind, SHOT_NONE
          jmp @@Next
        .endif
        VMad [xbx].SHOT.Pos, [xbx].SHOT.Pos, Step, r4MtOne
      .endif

      ;Smoke
      .if [xbx].SHOT.dKind == SHOT_MISSILE || [xbx].SHOT.dKind == SHOT_ROCKET
        CountDown [xbx].SHOT.r4Smoke, r4Time
        .if [xbx].SHOT.r4Smoke == 0
          m2m [xbx].SHOT.r4Smoke, $CReal4(0.012), eax
          VMad Diff, MtZero, [xbx].SHOT.Vel, $CReal4(0.12)
          mov xdi, pFx
          mov eax, dLeft
          and eax, 1
          mov dUnits, eax
          OCall xdi::CanyonEffects.Puff, addr [xbx].SHOT.Pos, addr Diff, $CReal4(1.5), $CReal4(4.0), $CReal4(1.2), \
                                         $CReal4(0.55), 00C8C4C0h, dUnits, FALSE
        .endif
      .endif

      ;Stone or ground
      m2m bHit, bStone, eax
      mov dUnits, FALSE
      .if eax == FALSE
        mov xdi, [xsi].pLand
        invoke LandSurface, xdi, [xbx].SHOT.Pos.r4X, [xbx].SHOT.Pos.r4Z
        comiss xmm0, [xbx].SHOT.Pos.r4Y
        .if !CARRY?
          mov dUnits, eax
          movss [xbx].SHOT.Pos.r4Y, xmm0
          mov bHit, TRUE
        .endif
      .endif
      .if bHit != FALSE
        mov xdi, pFx
        .if [xbx].SHOT.dKind == SHOT_MISSILE || [xbx].SHOT.dKind == SHOT_ROCKET
          OCall xdi::CanyonEffects.Blast, addr [xbx].SHOT.Pos, $CReal4(7.0), offset MtZero
          OCall xsi.Noise, SND_BLAST, $CReal4(0.7), addr [xbx].SHOT.Pos
        .else
          VCopy Diff, MtZero
          m2m Diff.r4Y, $CReal4(14.0), eax              ;The dust rises [m/s]
          mov eax, 00A08468h                            ;Dust of the ground
          .if dUnits != FALSE
            mov eax, 00D8E4F0h                          ;Spray of water
          .elseif bStone != FALSE
            mov eax, 00B4ACA4h                          ;Dust of stone
          .endif
          mov dUnits, eax
          OCall xdi::CanyonEffects.Puff, addr [xbx].SHOT.Pos, addr Diff, $CReal4(2.0), $CReal4(9.0), $CReal4(0.5), \
                                         $CReal4(0.6), dUnits, SPRITE_SMOKE, FALSE
        .endif
        mov [xbx].SHOT.dKind, SHOT_NONE
      .endif
    .endif
@@Next:
    add xbx, sizeof SHOT
    dec dLeft
  .endw

  ;Debris
  lea xbx, [xsi].Chunks
  mov dLeft, GAME_CHUNKS
  .while dLeft != 0
    .if [xbx].CHUNK.r4Life != 0
      CountDown [xbx].CHUNK.r4Life, r4Time
      movss xmm0, r4Time
      mulss xmm0, $CReal4(-32.0)                        ;Gravity, stronger than the real one [m/s^2]
      addss xmm0, [xbx].CHUNK.Vel.r4Y
      movss [xbx].CHUNK.Vel.r4Y, xmm0
      VMad [xbx].CHUNK.Pos, [xbx].CHUNK.Pos, [xbx].CHUNK.Vel, r4Time
      movss xmm0, r4Time
      mulss xmm0, [xbx].CHUNK.r4Spin
      addss xmm0, [xbx].CHUNK.r4Turn
      movss [xbx].CHUNK.r4Turn, xmm0
    .endif
    add xbx, sizeof CHUNK
    dec dLeft
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonGame.MoveUnits
; Purpose:    Move enemies, rings and arches.
; Arguments:  Arg1: Time step.
; Return:     Nothing.

UnitWave macro Rate:req, Phase:req, Size_:req           ;;xmm0 = Size*sin(Age*Rate + Phase*k)
  fld [xbx].UNIT.r4Age
  fmul Rate
  fld [xbx].UNIT.r4Phase
  fmul Phase
  faddp st(1), st(0)
  fsin
  fmul Size_
  fstp r4Value
  movss xmm0, r4Value
endm

Method CanyonGame.MoveUnits, uses xbx xdi xsi, r4Time:REAL4
  local dLeft:DWORD, Old:D3Vector, Place:LANDPLACE, r4Value:REAL4, r4Yaw:REAL4, r4Pitch:REAL4, Diff:D3Vector, r4Dist:REAL4
  local r4Off:REAL4, r4Goal:REAL4, r4Rate:REAL4, bMoving:DWORD, dKind:DWORD, r4Wait:REAL4, r4Depth:REAL4, dShots:DWORD, r4OldYaw:REAL4
  local Muzzle:D3Vector

  SetObject xsi
  GmPick GmPatience
  movss r4Wait, xmm0
  m2z [xsi].r4BossNow
  lea xbx, [xsi].Units
  mov dLeft, GAME_UNITS
  .while dLeft != 0
    .if [xbx].UNIT.dKind != KIND_NONE
      movss xmm0, [xbx].UNIT.r4Age
      addss xmm0, r4Time
      movss [xbx].UNIT.r4Age, xmm0
      movss xmm2, r4Time
      mulss xmm2, $CReal4(7.0)                          ;Turn of the helicopter
      movss r4Value, xmm2
      CountDown [xbx].UNIT.r4Flash, r4Value
      VCopy Old, [xbx].UNIT.Pos
      m2m dKind, [xbx].UNIT.dKind, eax
      mov bMoving, FALSE
      mov dShots, 0

      .if dKind == KIND_FIGHTER
        mov bMoving, TRUE
        movss xmm0, r4Time
        mulss xmm0, $CReal4(-85.0)                      ;Speed toward the jet [m/s]
        addss xmm0, [xbx].UNIT.Pos.r4Z
        movss [xbx].UNIT.Pos.r4Z, xmm0
        UnitWave $CReal4(1.1), $CReal4(1.0), $CReal4(34.0) ;Speed, phase and width [m] of the wave
        addss xmm0, [xbx].UNIT.r4Off
        movss r4Off, xmm0
        UnitWave $CReal4(1.7), $CReal4(2.0), $CReal4(16.0)
        addss xmm0, [xbx].UNIT.r4Up
        movss r4Goal, xmm0

      .elseif dKind == KIND_CHASER || dKind == KIND_ACE || dKind == KIND_BOMBER || dKind == KIND_GUNSHIP
        mov bMoving, TRUE
        ;Distance to the jet
        .if dKind == KIND_CHASER
          UnitWave $CReal4(0.7), $CReal4(1.0), $CReal4(60.0) ;Not too easy to hit: the distance changes
          addss xmm0, $CReal4(205.0)                    ;Average distance [m]
        .elseif dKind == KIND_ACE
          UnitWave $CReal4(0.55), $CReal4(1.0), $CReal4(110.0)
          addss xmm0, $CReal4(235.0)
        .elseif dKind == KIND_BOMBER
          UnitWave $CReal4(0.3), $CReal4(1.0), $CReal4(40.0)
          addss xmm0, $CReal4(250.0)
        .else
          UnitWave $CReal4(0.33), $CReal4(1.0), $CReal4(75.0)
          addss xmm0, $CReal4(280.0)
        .endif
        movss r4Goal, xmm0
        m2m r4Rate, $CReal4(0.8), eax
        .if dKind == KIND_CHASER && [xbx].UNIT.r4Age > 41900000h     ;18 s: it escapes
          m2m r4Goal, $CReal4(2600.0), eax              ;Flies away
          m2m r4Rate, $CReal4(0.18), eax
        .elseif dKind == KIND_BOMBER && [xbx].UNIT.r4Age > 42040000h ;33 s
          m2m r4Goal, $CReal4(2900.0), eax              ;Flies away
          m2m r4Rate, $CReal4(0.10), eax
        .endif
        Toward [xbx].UNIT.r4Along, r4Goal, r4Rate, r4Time
        addss xmm0, [xsi].Jet.Pos.r4Z
        movss [xbx].UNIT.Pos.r4Z, xmm0
        ;Side and height
        .if dKind == KIND_CHASER
          UnitWave $CReal4(0.95), $CReal4(1.0), $CReal4(48.0)
        .elseif dKind == KIND_ACE
          UnitWave $CReal4(1.35), $CReal4(1.0), $CReal4(72.0)
        .elseif dKind == KIND_BOMBER
          UnitWave $CReal4(0.35), $CReal4(1.0), $CReal4(22.0)
        .else
          UnitWave $CReal4(0.45), $CReal4(1.0), $CReal4(60.0)
        .endif
        movss xmm1, [xbx].UNIT.r4Off
        mulss xmm1, $CReal4(0.6)
        addss xmm0, xmm1
        movss r4Off, xmm0
        .if dKind == KIND_CHASER || dKind == KIND_ACE
          UnitWave $CReal4(1.25), $CReal4(2.0), $CReal4(30.0)
        .else
          UnitWave $CReal4(0.5), $CReal4(2.0), $CReal4(14.0)
        .endif
        addss xmm0, [xbx].UNIT.r4Up
        movss r4Goal, xmm0

      .elseif dKind == KIND_FORT
        mov bMoving, TRUE
        UnitWave $CReal4(0.2), $CReal4(1.0), $CReal4(65.0) ;Fortress: slow movements
        addss xmm0, $CReal4(370.0)                      ;Average distance [m]
        movss r4Goal, xmm0
        Toward [xbx].UNIT.r4Along, r4Goal, $CReal4(0.35), r4Time
        addss xmm0, [xsi].Jet.Pos.r4Z
        movss [xbx].UNIT.Pos.r4Z, xmm0
        UnitWave $CReal4(0.23), $CReal4(0.0), $CReal4(50.0)
        movss r4Off, xmm0
        UnitWave $CReal4(0.31), $CReal4(0.0), $CReal4(16.0)
        addss xmm0, [xbx].UNIT.r4Up
        .if [xsi].r4Finale != 0                         ;It falls
          movss xmm1, $CReal4(6.0)                      ;r4Finale counts from 6 s to 0
          subss xmm1, [xsi].r4Finale
          mulss xmm1, xmm1
          mulss xmm1, $CReal4(4.6)
          subss xmm0, xmm1
        .endif
        movss r4Goal, xmm0
      .endif

      .if bMoving != FALSE
        mov xdi, [xsi].pLand
        invoke LandLine, [xdi].$Obj(CanyonLand).pTheme, [xbx].UNIT.Pos.r4Z, addr Place
        movss xmm0, Place.r4Center
        addss xmm0, r4Off
        movss r4Off, xmm0
        Toward [xbx].UNIT.Pos.r4X, r4Off, $CReal4(2.5), r4Time
        .if dKind != KIND_FORT
          invoke LandSurface, xdi, [xbx].UNIT.Pos.r4X, [xbx].UNIT.Pos.r4Z
          addss xmm0, $CReal4(26.0)                     ;At least 26 m above the ground
          maxss xmm0, r4Goal
          movss r4Goal, xmm0
        .endif
        Toward [xbx].UNIT.Pos.r4Y, r4Goal, $CReal4(2.0), r4Time
        ;Speed and angles
        movss xmm3, r4MtOne
        divss xmm3, r4Time
        movss r4Value, xmm3
        VSub Diff, [xbx].UNIT.Pos, Old
        VMad Diff, MtZero, Diff, r4Value
        for Item, <r4X, r4Y, r4Z>
          Toward [xbx].UNIT.Vel.Item, Diff.Item, $CReal4(9.0), r4Time
        endm
        invoke AngleTo, addr [xbx].UNIT.Vel, addr r4Yaw, addr r4Pitch
        m2m r4OldYaw, [xbx].UNIT.r4Yaw, eax
        .if dKind == KIND_FORT
          movss xmm0, r4Yaw
          mulss xmm0, $CReal4(0.35)
          movss r4Yaw, xmm0
          movss xmm0, r4Pitch
          mulss xmm0, $CReal4(0.3)
          movss r4Pitch, xmm0
        .endif
        m2m [xbx].UNIT.r4Yaw, r4Yaw, eax
        m2m [xbx].UNIT.r4Pitch, r4Pitch, eax
        movss xmm0, r4Yaw
        subss xmm0, r4OldYaw
        movss r4Value, xmm0
        invoke WrapAngle, r4Value
        divss xmm0, r4Time
        mulss xmm0, $CReal4(1.5)
        minss xmm0, $CReal4(1.25)
        maxss xmm0, $CReal4(-1.25)
        .if dKind == KIND_BOMBER || dKind == KIND_GUNSHIP || dKind == KIND_FORT
          mulss xmm0, $CReal4(0.4)
        .endif
        movss r4Goal, xmm0
        Toward [xbx].UNIT.r4Roll, r4Goal, $CReal4(3.0), r4Time

      .elseif dKind == KIND_HELI
        ;Waits behind the ground, then rises
        VSub Diff, [xbx].UNIT.Pos, [xsi].Jet.Pos
        movss xmm0, Diff.r4Z
        comiss xmm0, $CReal4(1500.0)                    ;Farther away it does not aim [m]
        .if CARRY?
          movss xmm0, [xbx].UNIT.r4Along
          addss xmm0, r4Time
          minss xmm0, r4MtOne
        .endif
        UnitWave $CReal4(0.8), $CReal4(1.0), $CReal4(0.35)
        movss [xbx].UNIT.r4Pitch, xmm0
        mulss xmm0, $CReal4(0.3)                        ;Leans to the side it moves to
        movss [xbx].UNIT.r4Roll, xmm0
        mulss xmm0, $CReal4(140.0)
        mulss xmm0, r4Time
        addss xmm0, [xbx].UNIT.Pos.r4X
        movss [xbx].UNIT.Pos.r4X, xmm0
        movss xmm0, [xbx].UNIT.r4Pitch
        mulss xmm0, $CReal4(0.3)
        movss [xbx].UNIT.r4Pitch, xmm0
        VMad Diff, MtZero, Diff, r4MtMinusOne
        invoke AngleTo, addr Diff, addr r4Yaw, addr r4Pitch
        m2m [xbx].UNIT.r4Yaw, r4Yaw, eax

      .elseif dKind == KIND_RING
        movss xmm0, [xbx].UNIT.r4Age
        mulss xmm0, $CReal4(1.6)
        movss [xbx].UNIT.r4Roll, xmm0
        VSub Diff, [xbx].UNIT.Pos, [xsi].Jet.Pos
        invoke VecLength, addr Diff
        comiss xmm0, [xbx].UNIT.r4Radius
        .if CARRY? && [xsi].dState == STATE_FLY
          movss xmm0, [xsi].Jet.r4Shield
          addss xmm0, $CReal4(35.0)                     ;A ring repairs so much of 100
          minss xmm0, r4GmFull
          movss [xsi].Jet.r4Shield, xmm0
          m2m [xsi].Jet.r4Heal, r4MtOne, eax
          mov eax, [xsi].Jet.dMissiles
          add eax, 4
          .if eax > GAME_MISSILES
            mov eax, GAME_MISSILES
          .endif
          mov [xsi].Jet.dMissiles, eax
          OCall xsi.Gain, 100, offset szGainRing
          OCall xsi.Noise, SND_SUPPLY, $CReal4(0.8), NULL
          mov [xbx].UNIT.dKind, KIND_NONE
          jmp @@Next
        .endif

      .elseif dKind == KIND_ARCH
        ;Place of the jet in the plane of the arch
        VSub Diff, [xsi].Jet.Pos, [xbx].UNIT.Pos
        SinCos [xbx].UNIT.r4Yaw, r4Yaw, r4Pitch
        movss xmm0, Diff.r4X
        mulss xmm0, r4Yaw
        movss xmm1, Diff.r4Z
        mulss xmm1, r4Pitch
        addss xmm0, xmm1
        movss r4Depth, xmm0                             ;Behind it: positive
        movss xmm0, Diff.r4X
        mulss xmm0, r4Pitch
        movss xmm1, Diff.r4Z
        mulss xmm1, r4Yaw
        subss xmm0, xmm1
        divss xmm0, [xbx].UNIT.r4Wide
        movss r4Off, xmm0
        movss xmm1, Diff.r4Y
        divss xmm1, [xbx].UNIT.r4Tall
        xorps xmm2, xmm2
        maxss xmm1, xmm2
        mulss xmm0, xmm0
        mulss xmm1, xmm1
        addss xmm0, xmm1
        movss r4Value, xmm0                             ;< 1: in the opening
        movss xmm0, r4Depth
        andps xmm0, OWORD ptr Mt16Abs
        comiss xmm0, $CReal4(13.0)                      ;Half of the depth of a gate [m]
        .if CARRY? && [xsi].dState == STATE_FLY
          movss xmm0, r4Value
          comiss xmm0, $CReal4(0.90)
          .if CARRY?
            .if [xbx].UNIT.dState == 0
              mov [xbx].UNIT.dState, 1
              OCall xsi.Gain, 250, offset szGainArch
              OCall xsi.Noise, SND_LOCK, $CReal4(0.5), NULL
            .endif
          .endif                                        ;The stone itself: see HitStones
        .endif
      .endif

      ;Behind the camera or too far away
      movss xmm0, [xbx].UNIT.Pos.r4Z
      subss xmm0, [xsi].Jet.Pos.r4Z
      movss r4Depth, xmm0
      .if [xbx].UNIT.dPart == 0
        comiss xmm0, $CReal4(-130.0)                    ;So far behind the jet it is removed [m]
        .if CARRY?
          mov [xbx].UNIT.dKind, KIND_NONE
          jmp @@Next
        .endif
        .if dKind == KIND_CHASER || dKind == KIND_BOMBER
          comiss xmm0, $CReal4(1900.0)                  ;So far ahead it has escaped [m]
          .if !CARRY?
            mov [xbx].UNIT.dKind, KIND_NONE
            jmp @@Next
          .endif
        .endif
      .endif

      ;Boss
      imul eax, dKind, sizeof KINDDATA
      lea xdi, KindTable
      add xdi, xax
      .if [xdi].KINDDATA.bBoss != FALSE
        movss xmm0, [xsi].r4BossNow
        addss xmm0, [xbx].UNIT.r4Hits
        movss [xsi].r4BossNow, xmm0
      .endif

      ;Collision with the jet
      .if [xdi].KINDDATA.bTarget != FALSE && [xsi].dState == STATE_FLY && [xbx].UNIT.dPart == 0
        VSub Diff, [xbx].UNIT.Pos, [xsi].Jet.Pos
        invoke VecLength, addr Diff
        movss xmm1, [xbx].UNIT.r4Radius
        mulss xmm1, $CReal4(0.75)
        comiss xmm0, xmm1
        .if CARRY? && [xsi].Jet.r4Safe == 0
          OCall xsi.HurtJet, $CReal4(30.0)              ;Collision
          m2m [xsi].Jet.r4Safe, $CReal4(0.8), eax       ;[s]
          OCall xsi.HurtUnit, xbx, $CReal4(12.0)        ;The enemy is damaged too
          .if [xbx].UNIT.dKind == KIND_NONE
            jmp @@Next
          .endif
        .endif
      .endif

      ;Shoot
      .if [xdi].KINDDATA.r4Fire != 0 && [xsi].dState == STATE_FLY && !(dKind == KIND_CORE && [xbx].UNIT.dState == 0)
        movss xmm0, r4Depth
        comiss xmm0, $CReal4(130.0)                     ;Not when it is too near ...
        .if !CARRY?
          comiss xmm0, $CReal4(1250.0)                  ;... or too far away [m]
          .if CARRY?
            CountDown [xbx].UNIT.r4Fire, r4Time
            .if [xbx].UNIT.r4Fire == 0
              movss xmm0, r4Wait
              mulss xmm0, [xdi].KINDDATA.r4Fire
              movss [xbx].UNIT.r4Fire, xmm0
              inc [xbx].UNIT.dState
              VCopy Muzzle, [xbx].UNIT.Pos
              .if dKind == KIND_SAM
                OCall xsi.FireRocket, xbx
              .elseif dKind == KIND_FORT
                .if [xsi].r4Finale == 0
                  OCall xsi.FireRocket, xbx
                .endif
              .elseif dKind == KIND_GUNSHIP || dKind == KIND_CORE
                mov eax, [xbx].UNIT.dState
                and eax, 3
                .if eax == 0
                  OCall xsi.FireRocket, xbx
                .else
                  mov dShots, 5                         ;Fan of five shots
                  .while dShots != 0
                    OCall xsi.FirePlasma, addr Muzzle, $CReal4(26.0), $CReal4(0.35)
                    dec dShots
                  .endw
                .endif
              .elseif dKind == KIND_ACE
                mov eax, [xbx].UNIT.dState
                .if eax & 4
                  and eax, 3
                  .if eax == 0
                    OCall xsi.FireRocket, xbx
                  .endif
                .endif
                OCall xsi.FirePlasma, addr Muzzle, $CReal4(0.0), $CReal4(0.7)
              .elseif dKind == KIND_HELI || dKind == KIND_BUNKER || dKind == KIND_TURRET || dKind == KIND_BOMBER
                mov dShots, 3                           ;Three shots one after the other
                .while dShots != 0
                  OCall xsi.FirePlasma, addr Muzzle, $CReal4(7.0), $CReal4(0.45)
                  VSub Diff, Muzzle, [xsi].Jet.Pos
                  VNormal Diff
                  VMad Muzzle, Muzzle, Diff, $CReal4(26.0) ;26 m between the shots
                  dec dShots
                .endw
              .else
                OCall xsi.FirePlasma, addr Muzzle, $CReal4(0.0), $CReal4(0.7)
              .endif
            .endif
          .endif
        .endif
      .endif

      ;Damaged things smoke
      movss xmm0, [xdi].KINDDATA.r4Hits
      mulss xmm0, $CReal4(0.5)
      comiss xmm0, [xbx].UNIT.r4Hits
      .if !CARRY? && [xdi].KINDDATA.bTarget != FALSE
        GmRandom $CReal4(0.0), r4MtOne
        movss xmm1, r4Time
        mulss xmm1, $CReal4(22.0)                       ;Chance: 22 puffs per second
        comiss xmm0, xmm1
        .if CARRY?
          mov xdi, [xsi].pEffects
          VMad Diff, MtZero, [xbx].UNIT.Vel, $CReal4(0.6)
          movss xmm0, [xbx].UNIT.r4Radius
          mulss xmm0, $CReal4(0.22)
          movss r4Value, xmm0
          OCall xdi::CanyonEffects.Puff, addr [xbx].UNIT.Pos, addr Diff, r4Value, $CReal4(5.0), $CReal4(1.1), \
                                         $CReal4(0.6), 00343030h, SPRITE_SMOKE + 1, FALSE
        .endif
      .endif
    .endif
@@Next:
    add xbx, sizeof UNIT
    dec dLeft
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonGame.UpdateParts
; Purpose:    Move the turrets and engines of the fortress with it, let it explode at the end.
; Arguments:  Arg1: Time step.
; Return:     Nothing.

Method CanyonGame.UpdateParts, uses xbx xdi xsi, r4Time:REAL4
  local dLeft:DWORD, pFort:POINTER, dGuns:DWORD, Diff:D3Vector, r4Yaw:REAL4, r4Pitch:REAL4, r4Old:REAL4

  SetObject xsi
  m2z pFort
  mov dGuns, 0
  lea xbx, [xsi].Units
  mov dLeft, GAME_UNITS
  .while dLeft != 0
    .if [xbx].UNIT.dKind == KIND_FORT
      mov pFort, xbx
    .elseif [xbx].UNIT.dKind == KIND_TURRET || [xbx].UNIT.dKind == KIND_ENGINE
      inc dGuns
    .endif
    add xbx, sizeof UNIT
    dec dLeft
  .endw
  .if pFort == NULL
    ExitMethod
  .endif
  mov xdi, pFort
  invoke PoseInit, addr [xsi].FortPose, addr [xdi].UNIT.Pos, r4GmFort
  invoke PoseAngles, addr [xsi].FortPose, [xdi].UNIT.r4Yaw, [xdi].UNIT.r4Pitch, [xdi].UNIT.r4Roll
  lea xbx, [xsi].Units
  mov dLeft, GAME_UNITS
  .while dLeft != 0
    .if [xbx].UNIT.dKind != KIND_NONE && [xbx].UNIT.dPart != 0
      mov eax, [xbx].UNIT.dPart
      dec eax
      imul eax, eax, sizeof FORTPART
      lea xdi, FortParts
      add xdi, xax
      invoke PosePoint, addr [xbx].UNIT.Pos, addr [xsi].FortPose, [xdi].FORTPART.r4X, [xdi].FORTPART.r4Y, [xdi].FORTPART.r4Z
      mov xdi, pFort
      VCopy [xbx].UNIT.Vel, [xdi].UNIT.Vel
      .if [xbx].UNIT.dKind == KIND_TURRET
        VSub Diff, [xsi].Jet.Pos, [xbx].UNIT.Pos
        invoke AngleTo, addr Diff, addr r4Yaw, addr r4Pitch
        m2m [xbx].UNIT.r4Yaw, r4Yaw, eax
        m2m [xbx].UNIT.r4Pitch, r4Pitch, eax
      .else
        m2m [xbx].UNIT.r4Yaw, [xdi].UNIT.r4Yaw, eax
        m2m [xbx].UNIT.r4Pitch, [xdi].UNIT.r4Pitch, eax
        m2m [xbx].UNIT.r4Roll, [xdi].UNIT.r4Roll, eax
        .if [xbx].UNIT.dKind == KIND_CORE && dGuns == 0 && [xbx].UNIT.dState == 0
          mov [xbx].UNIT.dState, 1
          OCall xsi.Tell, $OfsCStr("Control: the core is open. Now, fire everything.")
        .endif
      .endif
    .endif
    add xbx, sizeof UNIT
    dec dLeft
  .endw

  .if [xsi].r4Finale != 0
    m2m r4Old, [xsi].r4Finale, eax
    CountDown [xsi].r4Finale, r4Time
    m2m [xsi].r4Shake, $CReal4(0.7), eax
    ;Explosions everywhere, about 7 per second
    GmRandom $CReal4(0.0), r4MtOne
    movss xmm1, r4Time
    mulss xmm1, $CReal4(7.0)                            ;Chance: 7 explosions per second
    comiss xmm0, xmm1
    .if CARRY?
      GmRandom $CReal4(-95.0), $CReal4(95.0)            ;Anywhere on the fortress [m]
      movss Diff.r4X, xmm0
      GmRandom $CReal4(-10.0), $CReal4(20.0)
      movss Diff.r4Y, xmm0
      GmRandom $CReal4(-100.0), $CReal4(40.0)
      movss Diff.r4Z, xmm0
      invoke PosePoint, addr Diff, addr [xsi].FortPose, Diff.r4X, Diff.r4Y, Diff.r4Z
      mov xdi, pFort
      mov xbx, [xsi].pEffects
      OCall xbx::CanyonEffects.Blast, addr Diff, $CReal4(17.0), addr [xdi].UNIT.Vel ;17, 85, 50 = size of the explosions
      OCall xsi.Noise, SND_BIG, $CReal4(0.7), addr Diff
      OCall xsi.Scatter, addr Diff, addr [xdi].UNIT.Vel, 3
    .endif
    .if [xsi].r4Finale == 0
      mov xdi, pFort
      mov xbx, [xsi].pEffects
      OCall xbx::CanyonEffects.Blast, addr [xdi].UNIT.Pos, $CReal4(85.0), addr [xdi].UNIT.Vel
      OCall xbx::CanyonEffects.Blast, addr [xdi].UNIT.Pos, $CReal4(50.0), addr [xdi].UNIT.Vel
      OCall xsi.Scatter, addr [xdi].UNIT.Pos, addr [xdi].UNIT.Vel, 24
      OCall xsi.Noise, SND_BIG, $CReal4(1.4), NULL
      OCall xsi.Noise, SND_THUNDER, r4MtOne, NULL
      m2m [xsi].r4Shake, $CReal4(2.0), eax
      mov [xdi].UNIT.dKind, KIND_NONE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonGame.Pilot
; Purpose:    The computer sets the inputs of the jet.
; Arguments:  None.
; Return:     Nothing.

Method CanyonGame.Pilot, uses xbx xdi xsi
  local Place:LANDPLACE, r4Z:REAL4, r4Wish:REAL4, r4Up:REAL4, r4Yaw:REAL4, r4Pitch:REAL4, Diff:D3Vector, dLeft:DWORD, r4Off:REAL4
  local bFree:DWORD, Wish:D3Vector

  SetObject xsi
  mov xdi, [xsi].pLand
  movss xmm0, [xsi].Jet.Pos.r4Z
  addss xmm0, $CReal4(230.0)                            ;The autopilot looks at a point 230 m ahead
  movss r4Z, xmm0
  invoke LandLine, [xdi].$Obj(CanyonLand).pTheme, r4Z, addr Place
  ;Swing slowly, aim at targets, but fly in the middle near an arch
  fld [xsi].r4PilotTime
  fmul $CReal4(0.45)                                    ;Slow weaving, so that it does not look stiff
  fsin
  fmul $CReal4(22.0)                                    ;[m]
  fstp r4Off
  m2m r4Up, $CReal4(68.0), eax                          ;Usual height above the river [m]
  mov bFree, TRUE
  .if [xsi].dTarget != 0
    mov eax, [xsi].dTarget
    dec eax
    imul eax, eax, sizeof UNIT
    lea xbx, [xsi + xax].$Obj(CanyonGame).Units
    invoke LandLine, [xdi].$Obj(CanyonLand).pTheme, [xbx].UNIT.Pos.r4Z, addr Diff
    movss xmm0, [xbx].UNIT.Pos.r4X
    subss xmm0, Diff.r4X
    minss xmm0, $CReal4(60.0)                           ;Not more than 60 m beside the middle
    maxss xmm0, $CReal4(-60.0)
    movss r4Off, xmm0
    movss xmm0, [xbx].UNIT.Pos.r4Y
    minss xmm0, $CReal4(170.0)                          ;Neither too high nor too low [m]
    maxss xmm0, $CReal4(38.0)
    movss r4Up, xmm0
  .endif
  lea xbx, [xsi].Units
  mov dLeft, GAME_UNITS
  .while dLeft != 0
    .if [xbx].UNIT.dKind == KIND_ARCH || [xbx].UNIT.dKind == KIND_RING
      movss xmm0, [xbx].UNIT.Pos.r4Z
      subss xmm0, [xsi].Jet.Pos.r4Z
      comiss xmm0, $CReal4(-15.0)                       ;Between 15 m behind ...
      .if !CARRY?
        comiss xmm0, $CReal4(620.0)                     ;... and 620 m ahead
        .if CARRY?
          m2z r4Off
          mov bFree, FALSE
          m2m r4Up, $CReal4(46.0), eax                  ;Height of gates and rings [m]
          .if [xbx].UNIT.dKind == KIND_RING
            m2m r4Up, [xbx].UNIT.Pos.r4Y, eax
          .endif
        .endif
      .endif
    .endif
    add xbx, sizeof UNIT
    dec dLeft
  .endw
  movss xmm0, Place.r4Center
  addss xmm0, r4Off
  movss r4Wish, xmm0
  invoke LandSurface, xdi, r4Wish, r4Z
  addss xmm0, $CReal4(24.0)                             ;Distance to the ground [m]
  maxss xmm0, r4Up
  subss xmm0, [xsi].Jet.Pos.r4Y
  movss Diff.r4Y, xmm0
  movss xmm0, r4Wish
  subss xmm0, [xsi].Jet.Pos.r4X
  movss Diff.r4X, xmm0
  m2m Diff.r4Z, $CReal4(230.0), eax                     ;The same 230 m as above
  invoke AngleTo, addr Diff, addr r4Yaw, addr r4Pitch
  .if bFree != FALSE && [xsi].dTarget != 0              ;Aim if there is no hill on this way
    mov eax, [xsi].dTarget
    dec eax
    imul eax, eax, sizeof UNIT
    lea xbx, [xsi + xax].$Obj(CanyonGame).Units
    VSub Diff, [xbx].UNIT.Pos, [xsi].Jet.Pos
    VNormal Diff
    VMad Wish, [xsi].Jet.Pos, Diff, $CReal4(210.0)      ;The point 210 m ahead on the way to the enemy
    invoke LandSurface, xdi, Wish.r4X, Wish.r4Z
    addss xmm0, $CReal4(24.0)                           ;Distance to the ground [m]
    comiss xmm0, Wish.r4Y
    .if CARRY?
      invoke AngleTo, addr Diff, addr r4Yaw, addr r4Pitch
    .endif
  .endif
  movss xmm0, r4Yaw
  subss xmm0, [xsi].Jet.r4Yaw
  mulss xmm0, $CReal4(3.2)
  minss xmm0, r4MtOne
  maxss xmm0, r4MtMinusOne
  movss [xsi].Jet.r4InX, xmm0
  movss xmm0, r4Pitch
  mulss xmm0, $CReal4(1.9)
  minss xmm0, r4MtOne
  maxss xmm0, r4MtMinusOne
  movss [xsi].Jet.r4InY, xmm0

  xor eax, eax
  mov [xsi].Jet.bBoost, eax
  mov [xsi].Jet.bBrake, eax
  mov [xsi].Jet.bFire, eax
  .if [xsi].dTarget != 0
    fld [xsi].r4PilotTime                               ;Bursts
    fmul $CReal4(2.2)
    fsin
    fstp r4Wish
    .if r4Wish < 80000000h                              ;Not negative: shoots half of the time
      mov [xsi].Jet.bFire, TRUE
    .endif
    .if [xsi].r4Lock == 3F800000h && [xsi].Jet.dMissiles != 0 ;3F800000h = 1.0: locked
      GmRandom $CReal4(0.0), r4MtOne
      comiss xmm0, $CReal4(0.006)
      .if CARRY?
        mov [xsi].Jet.bMissile, TRUE
      .endif
    .endif
  .endif
  .if [xsi].bWarning != FALSE
    GmRandom $CReal4(0.0), r4MtOne
    comiss xmm0, $CReal4(0.02)
    .if CARRY?
      mov [xsi].Jet.sdRoll, 1
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonGame.PlayLoops
; Purpose:    Set the sounds of engine, wind, helicopters and rain.
; Arguments:  None.
; Return:     Nothing.

Method CanyonGame.PlayLoops, uses xbx xdi xsi
  local r4Volume:REAL4, r4Tune:REAL4, r4Near:REAL4, dLeft:DWORD

  SetObject xsi
  .if [xsi].pSound == NULL
    ExitMethod
  .endif
  mov xdi, [xsi].pSound
  m2z r4Volume
  .if [xsi].dState != STATE_DEAD && [xsi].dState != STATE_OVER
    movss xmm0, [xsi].Jet.r4Burner
    mulss xmm0, $CReal4(0.20)
    addss xmm0, $CReal4(0.20)
    movss r4Volume, xmm0
  .endif
  movss xmm0, [xsi].Jet.r4Speed
  divss xmm0, r4GmCruise
  mulss xmm0, $CReal4(0.7)
  addss xmm0, $CReal4(0.35)
  movss r4Tune, xmm0
  OCall xdi::SoundMixer.PlayLoop, 0, SND_ENGINE, r4Volume, $CReal4(0.0), r4Tune
  movss xmm0, [xsi].Jet.r4Speed
  mulss xmm0, $CReal4(0.0009)
  movss r4Volume, xmm0
  OCall xdi::SoundMixer.PlayLoop, 1, SND_WIND, r4Volume, $CReal4(0.0), r4Tune
  ;Nearest helicopter
  m2z r4Volume
  lea xbx, [xsi].Units
  mov dLeft, GAME_UNITS
  .while dLeft != 0
    .if [xbx].UNIT.dKind == KIND_HELI
      movss xmm0, [xbx].UNIT.Pos.r4Z
      subss xmm0, [xsi].Jet.Pos.r4Z
      andps xmm0, OWORD ptr Mt16Abs
      mulss xmm0, $CReal4(0.0012)
      movss xmm1, $CReal4(0.75)
      subss xmm1, xmm0
      maxss xmm1, r4Volume
      movss r4Volume, xmm1
    .endif
    add xbx, sizeof UNIT
    dec dLeft
  .endw
  OCall xdi::SoundMixer.PlayLoop, 2, SND_ROTOR, r4Volume, $CReal4(0.0), r4MtOne
  m2z r4Volume
  .if [xsi].dWorld == THEME_STORM
    m2m r4Volume, $CReal4(0.16), eax
  .endif
  OCall xdi::SoundMixer.PlayLoop, 3, SND_RAIN, r4Volume, $CReal4(0.0), r4MtOne
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonGame.Update
; Purpose:    Advance the game.
; Arguments:  Arg1: Time since the last picture [s].
; Return:     Nothing.

Method CanyonGame.Update, uses xbx xdi xsi, r4Time:REAL4
  local r4Value:REAL4, Point:D3Vector, r4Bright:REAL4

  SetObject xsi
  .if r4Time == 0
    ExitMethod
  .endif
  mov xdi, [xsi].pLand
  movss xmm0, [xdi].$Obj(CanyonLand).r4Clock
  addss xmm0, r4Time
  movss [xdi].$Obj(CanyonLand).r4Clock, xmm0
  movss xmm0, [xsi].r4State
  addss xmm0, r4Time
  movss [xsi].r4State, xmm0
  movss xmm0, [xsi].r4PilotTime
  addss xmm0, r4Time
  movss [xsi].r4PilotTime, xmm0
  CountDown [xsi].r4Gain, r4Time
  CountDown [xsi].r4Message, r4Time
  movss xmm2, r4Time
  mulss xmm2, $CReal4(1.9)
  movss r4Value, xmm2
  CountDown [xsi].r4Shake, r4Value
  movss xmm2, r4Time
  mulss xmm2, $CReal4(2.6)
  movss r4Value, xmm2
  CountDown [xsi].Jet.r4Hit, r4Value
  CountDown [xsi].Jet.r4Heal, r4Value
  .if [xsi].dChain != 0
    CountDown [xsi].r4Chain, r4Time
    .if [xsi].r4Chain == 0
      mov [xsi].dChain, 0
    .endif
  .endif

  .if [xsi].dState == STATE_WON || [xsi].dState == STATE_VICTORY
    OCall xsi.Pilot                                     ;The jet flies on alone
    mov [xsi].Jet.bFire, FALSE
    mov [xsi].Jet.bMissile, FALSE
    m2m [xsi].Jet.r4Safe, r4MtOne, eax
  .elseif [xsi].bPilot != FALSE
    OCall xsi.Pilot
  .endif

  .if [xsi].dState == STATE_DEAD
    ;The camera flies on
    movss xmm0, [xsi].Jet.r4Speed
    mulss xmm0, $CReal4(0.985)
    movss [xsi].Jet.r4Speed, xmm0
    movss xmm0, [xsi].r4State
    comiss xmm0, $CReal4(2.8)
    .if !CARRY?
      .if [xsi].dLives == 0
        mov [xsi].dState, STATE_OVER
        m2z [xsi].r4State
        .if [xsi].pSound != NULL
          mov xbx, [xsi].pSound
          OCall xbx::SoundMixer.Play, SND_LOSE, $CReal4(0.7), $CReal4(0.0), r4MtOne
        .endif
      .else
        mov [xsi].dState, STATE_FLY
        m2z [xsi].r4State
        ;Not in the stone of a gate, but behind it
        lea xbx, [xsi].Units
        mov ecx, GAME_UNITS
        .while ecx != 0
          .if [xbx].UNIT.dKind == KIND_ARCH
            movss xmm0, [xbx].UNIT.Pos.r4Z
            subss xmm0, [xsi].Jet.Pos.r4Z
            andps xmm0, OWORD ptr Mt16Abs
            comiss xmm0, $CReal4(70.0)                  ;[m]
            .if CARRY?
              movss xmm0, [xbx].UNIT.Pos.r4Z
              addss xmm0, $CReal4(70.0)
              movss [xsi].Jet.Pos.r4Z, xmm0
            .endif
          .endif
          add xbx, sizeof UNIT
          dec ecx
        .endw
        OCall xsi.Respawn
        mov eax, [xsi].Jet.dMissiles
        .if eax < GAME_MISSILES/2
          mov [xsi].Jet.dMissiles, GAME_MISSILES/2
        .endif
        m2m [xsi].Jet.r4Safe, $CReal4(3.5), eax
        mov [xsi].bCamReset, TRUE
      .endif
    .endif
  .elseif [xsi].dState != STATE_OVER
    OCall xsi.MoveJet, r4Time
    .if [xsi].dState != STATE_DEAD
      OCall xsi.SelectTarget, r4Time
      OCall xsi.Fire, r4Time
    .endif
  .endif

  .if [xsi].dState == STATE_FLY
    OCall xsi.NextEvents
  .endif
  OCall xsi.MoveUnits, r4Time
  OCall xsi.UpdateParts, r4Time
  OCall xsi.MoveShots, r4Time

  ;Warning
  .if [xsi].bWarning != FALSE
    CountDown [xsi].r4Beep, r4Time
    .if [xsi].r4Beep == 0
      m2m [xsi].r4Beep, $CReal4(0.32), eax
      OCall xsi.Noise, SND_WARN, $CReal4(0.4), NULL
    .endif
  .endif

  ;Low flight
  .if [xsi].dState == STATE_FLY && [xsi].Jet.r4Scrape == 0
    movss xmm0, [xsi].Jet.r4Ground
    comiss xmm0, $CReal4(17.0)                          ;So low the flight gives points and stirs up dust [m]
    .if CARRY?
      movss xmm0, [xsi].r4LowTime
      addss xmm0, r4Time
      movss [xsi].r4LowTime, xmm0
      comiss xmm0, r4MtOne
      .if !CARRY?
        m2z [xsi].r4LowTime
        OCall xsi.Gain, 50, offset szGainLow
      .endif
      ;Dust or spray
      mov xbx, [xsi].pEffects
      VMad Point, [xsi].Jet.Pos, [xsi].Jet.Pose.AxisZ, $CReal4(-7.0) ;7 m behind the middle of the jet
      movss xmm0, Point.r4Y
      subss xmm0, [xsi].Jet.r4Ground
      movss Point.r4Y, xmm0
      mov ecx, 00A88C70h                                ;Sand
      .if [xsi].Jet.bWater != FALSE
        mov ecx, 00E8F0F8h                              ;Water
        .if [xsi].dWorld == THEME_STORM
          mov ecx, 00FF9040h                            ;Lava
        .endif
      .elseif [xsi].dWorld == THEME_STORM
        mov ecx, 0048444Ch                              ;Ash
      .elseif [xsi].dWorld == THEME_ALPINE
        mov ecx, 00D8DCE0h                              ;Snow
      .endif
      mov edi, ecx
      m2m r4Value, r4MtOne, eax
      GmRandom $CReal4(3.0), $CReal4(12.0)              ;Speed upward [m/s]
      movss r4Bright, xmm0
      VMad Point, Point, MtUp, r4Value
      VMad [xsi].FortPose.Scale, MtZero, MtUp, r4Bright ;Speed upward
      OCall xbx::CanyonEffects.Puff, addr Point, addr [xsi].FortPose.Scale, $CReal4(3.0), $CReal4(11.0), $CReal4(0.75), $CReal4(0.5), \
                                     edi, SPRITE_SMOKE, FALSE
    .else
      m2z [xsi].r4LowTime
    .endif
  .endif

  ;Boss: supplies, help and the end
  .if [xsi].bBoss != FALSE && [xsi].dState == STATE_FLY
    CountDown [xsi].r4Supply, r4Time
    .if [xsi].r4Supply == 0
      m2m [xsi].r4Supply, $CReal4(21.0), eax            ;Next supplies after [s]
      GmRandom $CReal4(-35.0), $CReal4(35.0)            ;Beside the middle [m]
      movss r4Value, xmm0
      movss xmm0, [xsi].Jet.Pos.r4Z
      addss xmm0, $CReal4(1900.0)                       ;So far ahead [m]
      movss Point.r4Z, xmm0
      OCall xsi.Spawn, KIND_RING, r4Value, $CReal4(70.0), Point.r4Z
    .endif
    .if [xsi].dWorld != THEME_CANYON
      CountDown [xsi].r4Help, r4Time
      .if [xsi].r4Help == 0
        m2m [xsi].r4Help, $CReal4(17.0), eax            ;Next help for the enemy after [s]
        movss xmm0, [xsi].Jet.Pos.r4Z
        subss xmm0, $CReal4(110.0)                      ;They come from behind [m]
        movss Point.r4Z, xmm0
        OCall xsi.Spawn, KIND_CHASER, $CReal4(-50.0), $CReal4(100.0), Point.r4Z
        OCall xsi.Spawn, KIND_CHASER, $CReal4(50.0), $CReal4(85.0), Point.r4Z
      .endif
    .endif
    .if [xsi].r4BossNow == 0 && [xsi].r4Finale == 0
      mov [xsi].dState, STATE_WON
      .if [xsi].dWorld == WORLD_COUNT - 1
        mov [xsi].dState, STATE_VICTORY
      .endif
      m2z [xsi].r4State
      mov [xsi].bBoss, FALSE
      ;The others leave
      invoke MemZero, addr [xsi].Shots, GAME_SHOTS*sizeof(SHOT)
      mov eax, [xsi].dLives
      imul eax, eax, 1000                               ;Points for each jet that is left
      add [xsi].dScore, eax
      .if [xsi].pSound != NULL
        mov xbx, [xsi].pSound
        OCall xbx::SoundMixer.Play, SND_WIN, $CReal4(0.8), $CReal4(0.0), r4MtOne
      .endif
    .endif
  .endif

  ;Lightning
  .if [xsi].dWorld == THEME_STORM
    CountDown [xsi].r4Weather, r4Time
    .if [xsi].r4Weather == 0
      GmRandom $CReal4(2.5), $CReal4(8.0)               ;Next lightning after [s]
      movss [xsi].r4Weather, xmm0
      GmRandom $CReal4(-1700.0), $CReal4(1700.0)        ;Somewhere in the sky ahead [m]
      addss xmm0, [xsi].Jet.Pos.r4X
      movss Point.r4X, xmm0
      m2m Point.r4Y, $CReal4(1450.0), eax               ;Height [m]
      movss xmm0, [xsi].Jet.Pos.r4Z
      addss xmm0, $CReal4(2700.0)                       ;Distance [m]
      movss Point.r4Z, xmm0
      mov xbx, [xsi].pEffects
      OCall xbx::CanyonEffects.Strike, addr Point
      m2m [xsi].r4Thunder, $CReal4(0.9), eax
    .endif
    .if [xsi].r4Thunder != 0
      CountDown [xsi].r4Thunder, r4Time
      .if [xsi].r4Thunder == 0
        OCall xsi.Noise, SND_THUNDER, $CReal4(0.75), NULL
      .endif
    .endif
  .endif

  mov xbx, [xsi].pEffects
  OCall xbx::CanyonEffects.Update, r4Time
  mov xdi, [xsi].pLand
  OCall xdi::CanyonLand.Prepare, [xsi].Jet.Pos.r4Z, 2
  OCall xsi.PlayLoops
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonGame.PlaceCamera
; Purpose:    Move the camera behind the jet.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: Time since the last picture [s].
; Return:     Nothing.

Method CanyonGame.PlaceCamera, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera), r4Time:REAL4
  local Pose:MODELPOSE, r4Goal:REAL4, r4Step:REAL4, r4Back:REAL4, r4Over:REAL4, Eye:D3Vector, r4Plus:REAL4, r4Minus:REAL4

  SetObject xsi
  mov xdi, pCam
  m2m r4Step, r4Time, eax
  .if [xsi].bCamReset != FALSE
    mov [xsi].bCamReset, FALSE
    m2m r4Step, $CReal4(100.0), eax                     ;At once
  .endif
  Toward [xsi].r4CamYaw, [xsi].Jet.r4Yaw, $CReal4(4.6), r4Step
  movss xmm0, [xsi].Jet.r4Pitch
  mulss xmm0, $CReal4(0.85)
  movss r4Goal, xmm0
  Toward [xsi].r4CamPitch, r4Goal, $CReal4(4.6), r4Step
  movss xmm0, [xsi].Jet.r4Roll
  mulss xmm0, $CReal4(0.42)
  movss r4Goal, xmm0
  Toward [xsi].r4CamRoll, r4Goal, $CReal4(4.0), r4Step
  movss xmm0, [xsi].Jet.r4Burner
  mulss xmm0, $CReal4(0.13)
  addss xmm0, $CReal4(0.62)
  movss r4Goal, xmm0
  Toward [xsi].r4CamTan, r4Goal, $CReal4(3.0), r4Step
  m2m [xdi].$Obj(D3RasterCamera).r4ViewTan, [xsi].r4CamTan, eax

  invoke PoseInit, addr Pose, addr [xsi].Jet.Pos, r4MtOne
  invoke PoseAngles, addr Pose, [xsi].r4CamYaw, [xsi].r4CamPitch, [xsi].r4CamRoll
  movss xmm0, [xsi].Jet.r4Burner
  mulss xmm0, $CReal4(-5.0)                             ;With boost the camera stays 5 m farther behind
  subss xmm0, $CReal4(26.4)                             ;Usual distance [m]
  movss r4Back, xmm0
  VMad Eye, [xsi].Jet.Pos, Pose.AxisZ, r4Back
  VMad Eye, Eye, Pose.AxisY, $CReal4(7.8)               ;Height above the jet [m]
  .if [xsi].r4Shake != 0
    movss xmm0, [xsi].r4Shake
    mulss xmm0, $CReal4(0.55)
    movss r4Plus, xmm0
    xorps xmm0, OWORD ptr Mt16Sign
    movss r4Minus, xmm0
    for Item, <r4X, r4Y>
      GmRandom r4Minus, r4Plus
      addss xmm0, Eye.Item
      movss Eye.Item, xmm0
    endm
  .endif
  mov xbx, [xsi].pLand
  invoke LandSurface, xbx, Eye.r4X, Eye.r4Z
  addss xmm0, $CReal4(2.5)
  maxss xmm0, Eye.r4Y
  movss Eye.r4Y, xmm0
  VCopy [xdi].$Obj(D3RasterCamera).Displacement, Eye
  VCopy [xdi].$Obj(D3RasterCamera).VectronX.Vt, Pose.AxisX
  VCopy [xdi].$Obj(D3RasterCamera).VectronY.Vt, Pose.AxisY
  VCopy [xdi].$Obj(D3RasterCamera).VectronZ.Vt, Pose.AxisZ
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonGame.PoseUnit
; Purpose:    Calculate place and direction of the model of a unit.
; Arguments:  Arg1: -> UNIT.
;             Arg2: -> MODELPOSE.
; Return:     Nothing.

Method CanyonGame.PoseUnit, uses xbx xdi xsi, pUnit:POINTER, pPose:POINTER
  SetObject xsi
  mov xbx, pUnit
  mov xdi, pPose
  invoke PoseInit, xdi, addr [xbx].UNIT.Pos, r4MtOne
  invoke PoseAngles, xdi, [xbx].UNIT.r4Yaw, [xbx].UNIT.r4Pitch, [xbx].UNIT.r4Roll
  movss xmm0, [xbx].UNIT.r4Flash
  mulss xmm0, $CReal4(0.6)
  movss [xdi].MODELPOSE.r4Flash, xmm0
  .if [xbx].UNIT.dKind == KIND_ARCH
    m2m [xdi].MODELPOSE.Scale.r4X, [xbx].UNIT.r4Wide, eax
    m2m [xdi].MODELPOSE.Scale.r4Y, [xbx].UNIT.r4Tall, eax
    m2m [xdi].MODELPOSE.Scale.r4Z, [xbx].UNIT.r4Wide, eax
    imul ecx, [xsi].dWorld, 12                          ;12 = 3 REAL4
    lea xax, ArchTints
    add xax, xcx
    m2m [xdi].MODELPOSE.r4TintB, REAL4 ptr [xax], ecx
    m2m [xdi].MODELPOSE.r4TintG, REAL4 ptr [xax + 4], ecx
    m2m [xdi].MODELPOSE.r4TintR, REAL4 ptr [xax + 8], ecx
  .elseif [xbx].UNIT.dKind == KIND_ACE
    m2m [xdi].MODELPOSE.r4TintR, $CReal4(2.7), eax
    m2m [xdi].MODELPOSE.r4TintG, $CReal4(0.55), eax
    m2m [xdi].MODELPOSE.r4TintB, $CReal4(0.50), eax
  .elseif [xbx].UNIT.dKind == KIND_GUNSHIP
    m2m [xdi].MODELPOSE.Scale.r4X, $CReal4(1.6), eax
    mov [xdi].MODELPOSE.Scale.r4Y, eax
    mov [xdi].MODELPOSE.Scale.r4Z, eax
  .elseif [xbx].UNIT.dKind == KIND_TURRET
    m2m [xdi].MODELPOSE.Scale.r4X, $CReal4(2.5), eax
    mov [xdi].MODELPOSE.Scale.r4Y, eax
    mov [xdi].MODELPOSE.Scale.r4Z, eax
  .elseif [xbx].UNIT.dKind == KIND_FORT || [xbx].UNIT.dKind == KIND_ENGINE
    m2m [xdi].MODELPOSE.Scale.r4X, r4GmFort, eax
    mov [xdi].MODELPOSE.Scale.r4Y, eax
    mov [xdi].MODELPOSE.Scale.r4Z, eax
    m2m [xdi].MODELPOSE.r4TintR, $CReal4(1.7), eax      ;Brighter than the dark sky
    m2m [xdi].MODELPOSE.r4TintG, $CReal4(1.6), eax
    m2m [xdi].MODELPOSE.r4TintB, $CReal4(1.6), eax
  .elseif [xbx].UNIT.dKind == KIND_CORE
    m2m [xdi].MODELPOSE.Scale.r4X, r4GmFort, eax
    mov [xdi].MODELPOSE.Scale.r4Y, eax
    mov [xdi].MODELPOSE.Scale.r4Z, eax
    .if [xbx].UNIT.dState == 0                          ;Closed
      m2m [xdi].MODELPOSE.r4TintR, $CReal4(0.30), eax
      m2m [xdi].MODELPOSE.r4TintG, $CReal4(0.45), eax
      m2m [xdi].MODELPOSE.r4TintB, $CReal4(1.0), eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  AddPlant
; Purpose:    Add the picture of a plant to the second pass.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: -> SceneLight.
;             Arg3: -> LANDPROP.
; Return:     Nothing.

AddPlant proc uses xbx xdi, pCam:$ObjPtr(D3RasterCamera), pLight:$ObjPtr(SceneLight), pProp:POINTER
  local Tree:SCENETREE

  mov xbx, pProp
  VCopy Tree.Pos, [xbx].LANDPROP.Pos
  movss xmm0, [xbx].LANDPROP.r4Size                     ;0.9..2.2
  movss xmm1, [xbx].LANDPROP.r4Yaw                      ;0..6.28: used as a second random value
  mulss xmm1, $CReal4(5.0)
  addss xmm1, $CReal4(84.0)                             ;84..115: not all plants have the same color
  movss Tree.Tint.r4Green, xmm1
  movss xmm2, xmm1
  mulss xmm2, $CReal4(0.62)
  movss Tree.Tint.r4Blue, xmm2
  movss xmm2, xmm1
  mulss xmm2, $CReal4(0.74)
  movss Tree.Tint.r4Red, xmm2
  .if [xbx].LANDPROP.dModel == PLANT_BUSH
    mov Tree.dShape, 3                                  ;See SHAPES in Scene_Pictures.c
    mulss xmm0, $CReal4(1.7)                            ;Up to 4 m large
    mulss xmm1, $CReal4(1.16)                           ;Dry: more red
    movss Tree.Tint.r4Red, xmm1
  .elseif [xbx].LANDPROP.dModel == PLANT_FIRS
    mov Tree.dShape, 4
    mulss xmm0, $CReal4(8.5)
  .else
    mov Tree.dShape, 2
    mulss xmm0, $CReal4(7.0)                            ;Up to 30 m high
  .endif
  movss Tree.r4Size, xmm0
  mulss xmm0, $CReal4(0.06)                             ;The foot is in the ground
  movss xmm1, Tree.Pos.r4Y
  subss xmm1, xmm0
  movss Tree.Pos.r4Y, xmm1
  mov xdi, pLight
  OCall xdi::SceneLight.AddTrees, pCam, addr Tree, 1
  ret
AddPlant endp

; --------------------------------------------------------------------------------------------------
; Method:     CanyonGame.Draw
; Purpose:    Add the landscape and all things to the picture.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: -> SceneLight, for trees and the shadow of the jet.
; Return:     Nothing.

Method CanyonGame.Draw, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera), pLight:$ObjPtr(SceneLight)
  local Pose:MODELPOSE, dLeft:DWORD, dModel:DWORD, r4Yaw:REAL4, r4Pitch:REAL4, dProps:DWORD, dDrawn:DWORD, r4Big:REAL4, Diff:D3Vector
  local pModel:POINTER

  SetObject xsi
  m2m pModel, [xsi].pModels, xax

  ;Jet
  mov ebx, TRUE
  .if [xsi].dState == STATE_DEAD || [xsi].dState == STATE_OVER
    xor ebx, ebx
  .endif
  .if ebx != FALSE
    mov xdi, pModel
    OCall xdi::CanyonModels.Draw, pCam, MODEL_JET, addr [xsi].Jet.Pose
    movss xmm0, $CReal4(260.0)                          ;Below this height the jet has a shadow [m]
    subss xmm0, [xsi].Jet.r4Ground
    mulss xmm0, $CReal4(0.0055)                         ;The lower, the darker
    minss xmm0, $CReal4(0.66)
    movss r4Big, xmm0
    xorps xmm1, xmm1
    comiss xmm0, xmm1
    .if !CARRY? && [xsi].dWorld != THEME_STORM          ;No sun there
      OCall xdi::CanyonModels.CastShadow, pLight, MODEL_JET, addr [xsi].Jet.Pose, r4Big
    .endif
  .endif

  lea xbx, [xsi].Units
  mov dLeft, GAME_UNITS
  .while dLeft != 0
    .if [xbx].UNIT.dKind != KIND_NONE
      OCall xsi.PoseUnit, xbx, addr Pose
      imul eax, [xbx].UNIT.dKind, sizeof KINDDATA
      lea xcx, KindTable
      m2m dModel, [xcx + xax].KINDDATA.dModel, edx
      .if [xbx].UNIT.dKind == KIND_ARCH
        mov eax, [xsi].dWorld
        lea xcx, ArchModels
        m2m dModel, DWORD ptr [xcx + 4*xax], edx
      .endif
      mov xdi, pModel
      OCall xdi::CanyonModels.Draw, pCam, dModel, addr Pose
      .if [xbx].UNIT.dKind == KIND_HELI
        invoke PosePoint, addr Pose.Pos, addr Pose, $CReal4(0.0), $CReal4(2.8), $CReal4(-0.4) ;Axis of the rotor
        movss xmm0, [xbx].UNIT.r4Age
        mulss xmm0, $CReal4(23.0)                       ;Radian per second
        movss r4Yaw, xmm0
        invoke PoseAngles, addr Pose, r4Yaw, $CReal4(0.0), $CReal4(0.05)
        OCall xdi::CanyonModels.Draw, pCam, MODEL_ROTOR, addr Pose
      .elseif [xbx].UNIT.dKind == KIND_BUNKER
        VSub Diff, [xsi].Jet.Pos, [xbx].UNIT.Pos
        invoke AngleTo, addr Diff, addr r4Yaw, addr r4Pitch
        invoke PosePoint, addr Pose.Pos, addr Pose, $CReal4(0.0), $CReal4(3.6), $CReal4(0.0)
        invoke PoseAngles, addr Pose, r4Yaw, r4Pitch, $CReal4(0.0)
        OCall xdi::CanyonModels.Draw, pCam, MODEL_TURRET, addr Pose
      .endif
    .endif
    add xbx, sizeof UNIT
    dec dLeft
  .endw

  ;Shots
  lea xbx, [xsi].Shots
  mov dLeft, GAME_SHOTS
  .while dLeft != 0
    .if [xbx].SHOT.dKind != SHOT_NONE && [xbx].SHOT.dKind != SHOT_PLASMA
      invoke PoseInit, addr Pose, addr [xbx].SHOT.Pos, r4MtOne
      VSub Diff, [xbx].SHOT.Vel, MtZero
      mov dModel, MODEL_MISSILE
      .if [xbx].SHOT.dKind == SHOT_TRACER
        VSub Diff, [xbx].SHOT.Vel, [xsi].Jet.Vel        ;Seen from the jet
        mov dModel, MODEL_TRACER
        m2m Pose.Scale.r4X, $CReal4(0.24), eax          ;Thin and long: a tracer
        mov Pose.Scale.r4Y, eax
        m2m Pose.Scale.r4Z, $CReal4(9.0), eax
        m2m Pose.r4TintB, $CReal4(0.45), eax
        m2m Pose.r4TintG, $CReal4(0.95), eax
        m2m Pose.r4TintR, $CReal4(1.0), eax
      .else
        m2m Pose.Scale.r4X, $CReal4(1.5), eax
        mov Pose.Scale.r4Y, eax
        mov Pose.Scale.r4Z, eax
      .endif
      invoke AngleTo, addr Diff, addr r4Yaw, addr r4Pitch
      invoke PoseAngles, addr Pose, r4Yaw, r4Pitch, $CReal4(0.0)
      mov xdi, pModel
      OCall xdi::CanyonModels.Draw, pCam, dModel, addr Pose
    .endif
    add xbx, sizeof SHOT
    dec dLeft
  .endw

  lea xbx, [xsi].Chunks
  mov dLeft, GAME_CHUNKS
  .while dLeft != 0
    .if [xbx].CHUNK.r4Life != 0
      invoke PoseInit, addr Pose, addr [xbx].CHUNK.Pos, [xbx].CHUNK.r4Big
      invoke PoseAngles, addr Pose, [xbx].CHUNK.r4Turn, [xbx].CHUNK.r4Turn, [xbx].CHUNK.r4Spin
      mov xdi, pModel
      OCall xdi::CanyonModels.Draw, pCam, MODEL_DEBRIS, addr Pose
    .endif
    add xbx, sizeof CHUNK
    dec dLeft
  .endw

  mov xdi, [xsi].pLand
  OCall xdi::CanyonLand.Draw, pCam

  ;Plants and stones, the nearest first
  mov dDrawn, 0
  mov dLeft, 0
  .while TRUE
    mov eax, dLeft
    mov xdi, [xsi].pLand
    .break .if eax >= [xdi].$Obj(CanyonLand).dDrawn
    mov xbx, [xdi + sizeof(POINTER)*xax].$Obj(CanyonLand).pVisible
    movss xmm0, [xbx].LANDCHUNK.r4Near
    comiss xmm0, $CReal4(1280.0)                        ;Farther away they are too small [m]
    .break .if !CARRY?
    m2m dProps, [xbx].LANDCHUNK.dPropCount, eax
    lea xbx, [xbx].LANDCHUNK.Props
    .while dProps != 0
      .if [xbx].LANDPROP.dModel >= PLANT_FIR
        invoke AddPlant, pCam, pLight, xbx
        jmp @@NextProp
      .endif
      cmp dDrawn, 90                                    ;Not more models than that
      jae @@NextProp
      mov xdi, pCam
      VSub Diff, [xbx].LANDPROP.Pos, [xdi].$Obj(D3RasterCamera).Displacement
      VDot Diff, [xdi].$Obj(D3RasterCamera).VectronZ.Vt
      movss xmm1, $CReal4(900.0)                        ;They grow slowly in the distance
      subss xmm1, xmm0
      mulss xmm1, $CReal4(0.005)
      minss xmm1, r4MtOne
      mulss xmm1, [xbx].LANDPROP.r4Size
      movss r4Big, xmm1
      xorps xmm0, xmm0
      comiss xmm1, xmm0
      .if !CARRY?
        invoke CameraSees, xdi, addr [xbx].LANDPROP.Pos, $CReal4(24.0) ;24 m = radius of the largest one
        .if eax != FALSE
          invoke PoseInit, addr Pose, addr [xbx].LANDPROP.Pos, r4Big
          invoke PoseAngles, addr Pose, [xbx].LANDPROP.r4Yaw, $CReal4(0.0), $CReal4(0.0)
          .if [xbx].LANDPROP.dModel == MODEL_BOULDER
            mov xax, [xsi].pLand
            mov xax, [xax].$Obj(CanyonLand).pTheme
            movss xmm0, [xax].LANDTHEME.RockB.r4Blue
            mulss xmm0, $CReal4(0.0039)
            movss Pose.r4TintB, xmm0
            movss xmm0, [xax].LANDTHEME.RockB.r4Green
            mulss xmm0, $CReal4(0.0039)
            movss Pose.r4TintG, xmm0
            movss xmm0, [xax].LANDTHEME.RockB.r4Red
            mulss xmm0, $CReal4(0.0039)
            movss Pose.r4TintR, xmm0
          .endif
          mov xdi, pModel
          OCall xdi::CanyonModels.Draw, pCam, [xbx].LANDPROP.dModel, addr Pose
          inc dDrawn
        .endif
      .endif
    @@NextProp:
      add xbx, sizeof LANDPROP
      dec dProps
    .endw
    inc dLeft
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CanyonGame.DrawLights
; Purpose:    Mix sun, engines, plasma, smoke and weather into the finished picture.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: Time step.
; Return:     Nothing.

DrawGlow macro Range:req, Color:req, Power:req, Image:=<SPRITE_GLOW>  ;;At Point
  .if $invoke(ScreenPoint, pCam, addr Point, addr Pt) != FALSE
    movss xmm0, Pt[12]                                  ;;Pixels per meter at this place
    mulss xmm0, Range
    movss r4Half, xmm0
    movss xmm0, Pt[8]                                   ;;In front of the model
    subss xmm0, r4MtTwo
    maxss xmm0, r4MtOne
    movss r4Deep, xmm0
    mov xax, [xsi].pEffects
    mov xax, [xax].$Obj(CanyonEffects).pMasks
    add xax, Image*128*128                              ;;128*128 = size of a mask
    mov pMask, xax
    invoke SpriteDraw, pCam, pMask, Pt[0], Pt[4], r4Half, r4Half, r4Deep, Color, Power, TRUE
  .endif
endm

Method CanyonGame.DrawLights, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera), r4Time:REAL4
  local Point:D3Vector, Pt[4]:REAL4, r4Half:REAL4, r4Deep:REAL4, pMask:POINTER, dLeft:DWORD, Pose:MODELPOSE
  local r4Flare:REAL4, dPower:DWORD, r4Side:REAL4

  SetObject xsi
  mov xdi, pCam
  mov xbx, [xsi].pLand
  ;Smoke and fire
  mov xbx, [xsi].pEffects
  OCall xbx::CanyonEffects.Draw, pCam

  ;Engines of the jet
  .if [xsi].dState != STATE_DEAD && [xsi].dState != STATE_OVER
    fld [xsi].r4PilotTime                               ;They flicker
    fmul $CReal4(61.0)                                  ;Fast enough to look like fire
    fsin
    fmul $CReal4(0.08)
    fadd r4MtOne
    fstp r4Flare
    movss xmm0, [xsi].Jet.r4Burner
    mulss xmm0, $CReal4(1.5)
    addss xmm0, $CReal4(1.25)
    mulss xmm0, r4Flare
    movss r4Flare, xmm0
    m2m r4Side, $CReal4(0.92), eax
    mov dLeft, 2
    .while dLeft != 0
      invoke PosePoint, addr Point, addr [xsi].Jet.Pose, r4Side, $CReal4(0.1), $CReal4(-8.0) ;Nozzles
      DrawGlow r4Flare, 00FF9848h, 230                  ;Orange glow, white middle
      DrawGlow $CReal4(0.62), 00FFF0D0h, 256
      movss xmm0, [xsi].Jet.r4Burner
      comiss xmm0, $CReal4(0.15)
      .if !CARRY?
        mulss xmm0, $CReal4(200.0)                      ;With boost there is a blue flame too
        cvttss2si eax, xmm0
        mov dPower, eax
        invoke PosePoint, addr Point, addr [xsi].Jet.Pose, r4Side, $CReal4(0.1), $CReal4(-10.2)
        DrawGlow $CReal4(1.5), 0070A0FFh, dPower
      .endif
      m2m r4Side, $CReal4(-0.92), eax
      dec dLeft
    .endw
    ;Wing tips in curves
    movss xmm0, [xsi].Jet.r4Turning
    andps xmm0, OWORD ptr Mt16Abs
    comiss xmm0, $CReal4(0.55)
    .if !CARRY? || [xsi].Jet.r4RollTime != 0
      m2m r4Side, $CReal4(5.6), eax                     ;Tips of the wings: 5.6 m beside the middle
      mov dLeft, 2
      .while dLeft != 0
        invoke PosePoint, addr Point, addr [xsi].Jet.Pose, r4Side, $CReal4(-0.1), $CReal4(-4.0)
        VMad Pose.Pos, Point, [xsi].Jet.Pose.AxisZ, $CReal4(-13.0) ;Length of the trail [m]
        invoke LineDraw, pCam, addr Point, addr Pose.Pos, 00484C54h, 2
        m2m r4Side, $CReal4(-5.6), eax
        dec dLeft
      .endw
    .endif
  .endif

  ;Engines and lights of the units
  lea xbx, [xsi].Units
  mov dLeft, GAME_UNITS
  .while dLeft != 0
    .if [xbx].UNIT.dKind == KIND_FIGHTER || [xbx].UNIT.dKind == KIND_CHASER || [xbx].UNIT.dKind == KIND_ACE
      OCall xsi.PoseUnit, xbx, addr Pose
      invoke PosePoint, addr Point, addr Pose, $CReal4(0.0), $CReal4(0.1), $CReal4(-7.4) ;Nozzle
      DrawGlow $CReal4(3.0), 00FF6030h, 230
    .elseif [xbx].UNIT.dKind == KIND_BOMBER || [xbx].UNIT.dKind == KIND_GUNSHIP
      OCall xsi.PoseUnit, xbx, addr Pose
      for Item, <-14.0, -7.5, 7.5, 14.0>                ;The four engines [m]
        invoke PosePoint, addr Point, addr Pose, $CReal4(Item), $CReal4(-0.6), $CReal4(-7.0)
        DrawGlow $CReal4(3.4), 00FF7030h, 220
      endm
    .elseif [xbx].UNIT.dKind == KIND_ENGINE
      OCall xsi.PoseUnit, xbx, addr Pose
      invoke PosePoint, addr Point, addr Pose, $CReal4(0.0), $CReal4(0.0), $CReal4(-28.0)
      DrawGlow $CReal4(26.0), 00FF8038h, 240
      DrawGlow $CReal4(10.0), 00FFF0C8h, 256
    .elseif [xbx].UNIT.dKind == KIND_CORE
      VCopy Point, [xbx].UNIT.Pos
      .if [xbx].UNIT.dState != 0
        DrawGlow $CReal4(30.0), 00FF5028h, 256
      .else
        DrawGlow $CReal4(17.0), 003060E0h, 200
      .endif
    .elseif [xbx].UNIT.dKind == KIND_RING
      VCopy Point, [xbx].UNIT.Pos
      DrawGlow $CReal4(26.0), 0030B070h, 150
    .endif
    add xbx, sizeof UNIT
    dec dLeft
  .endw

  ;Plasma, tails of missiles
  lea xbx, [xsi].Shots
  mov dLeft, GAME_SHOTS
  .while dLeft != 0
    .if [xbx].SHOT.dKind == SHOT_PLASMA
      VCopy Point, [xbx].SHOT.Pos
      DrawGlow $CReal4(5.0), 00FF3018h, 256
      DrawGlow $CReal4(2.0), 00FFE8C0h, 256
    .elseif [xbx].SHOT.dKind == SHOT_MISSILE || [xbx].SHOT.dKind == SHOT_ROCKET
      VMad Point, [xbx].SHOT.Pos, [xbx].SHOT.Vel, $CReal4(-0.008) ;Way of 8 ms: behind the missile
      DrawGlow $CReal4(4.0), 00FFB060h, 256
    .elseif [xbx].SHOT.dKind == SHOT_TRACER
      VCopy Point, [xbx].SHOT.Pos
      DrawGlow $CReal4(1.7), 00FFC050h, 130
    .endif
    add xbx, sizeof SHOT
    dec dLeft
  .endw

  mov xbx, [xsi].pEffects
  VCopy Point, [xsi].Jet.Vel
  .if r4Time == 0
    VCopy Point, MtZero
  .endif
  OCall xbx::CanyonEffects.DrawWeather, pCam, [xsi].dWorld, r4Time, addr Point
MethodEnd
