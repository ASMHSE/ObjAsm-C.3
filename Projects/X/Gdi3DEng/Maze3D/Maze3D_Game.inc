; ==================================================================================================
; Title:      Maze3D_Game.inc
; Author:     G. Friedrich
; Version:    See Maze3D.asm
; Purpose:    Rules of the game: robots, weapon, doors, items, health and effects.
; Notes:      - The robots, the items and the weapons are D3Objects, see Maze3D_Models.inc. A robot has 6
;               parts (the fast one, a dog, has 4 legs), all robots of a type share them. GameTypes and GameWeapons hold their properties.
;               A part is moved to its place before it is drawn.
;             - A robot walks around until it sees you or hears a shot. Then it follows you, through
;               the doors too, stops to aim, and shoots. The way to you comes from a map with the
;               number of steps to your cell (Flow).
;             - The last robot shoots with two guns or throws fire balls, that fly slowly enough to step
;               aside. Below half of its health it attacks faster.
;             - Angles: 0 = north (z), positive to the right. A positive tilt leans back.
; ==================================================================================================


MazeGameID          equ   900002                        ;Used only in this application

;MazeGame.dState
GAME_PLAY           equ   0
GAME_LOST           equ   1
GAME_WON            equ   2

SCORE_CRYSTAL       equ   100                           ;Points
SCORE_SECRET        equ   300                           ;For each secret door
SCORE_TIME          equ   1200                          ;At most, for a finished level

;MAZEROBOT.dState
ROBOT_PATROL        equ   0
ROBOT_HUNT          equ   1
ROBOT_AIM           equ   2
ROBOT_PAIN          equ   3
ROBOT_DEAD          equ   4

;Models of the game. PART_SPARK, PART_FIRE and PART_BALL are D3Objects, they shine by themselves
PART_BODY           equ   0                             ;Guard
PART_EYE            equ   1
PART_LEG            equ   2
PART_ARM            equ   3
PART_GUN            equ   4
PART_PISTOL         equ   5                             ;Weapons in the order of WEAPON_xxx
PART_SHOTGUN        equ   6
PART_RAPID          equ   7
PART_HAND           equ   8                             ;Hand at the grip
PART_HAND2          equ   9                             ;Hand below the barrel
PART_MEDKIT         equ   10
PART_AMMO           equ   11
PART_SHELLS         equ   12
PART_KEY            equ   13
PART_SPARK          equ   14
PART_SCRAP          equ   15
PART_FIRE           equ   16
PART_CRYSTAL        equ   17
PART_RBODY          equ   18                            ;Runner
PART_REYE           equ   19
PART_RLEG           equ   20
PART_HBODY          equ   21                            ;Heavy robot
PART_HEYE           equ   22
PART_HLEG           equ   23
PART_HGUN           equ   24
PART_SHOTGUN_ITEM   equ   25                            ;Large copies of the weapons, to pick them up
PART_RAPID_ITEM     equ   26
PART_BBODY          equ   27                            ;The last robot: a large heavy robot. The same order
PART_BEYE           equ   28
PART_BLEG           equ   29
PART_BGUN           equ   30
PART_BALL           equ   31                            ;Fire ball
PART_COUNT          equ   32

;Weapons
WEAPON_PISTOL       equ   0
WEAPON_SHOTGUN      equ   1
WEAPON_RAPID        equ   2
WEAPON_COUNT        equ   3

GAME_MAX_EFFECTS    equ   128                           ;Sparks, pieces and flames at the same time
GAME_AMMO_START     equ   24                            ;Bullets at the start of a level, at least
GAME_AMMO_MAX       equ   200                           ;At most
GAME_SHELLS_MAX     equ   50                            ;At most
GAME_SHELL_BOX      equ   6                             ;Shells in a box
GAME_DROP_NONE      equ   -1
GAME_AMMO_BOX       equ   8 
GAME_MEDKIT         equ   25                            ;Health
GAME_MAX_BALLS      equ   8
GAME_BOSS_ANGRY     equ   1300                          ;Health
GAME_MANY_TRIS      equ   13000                         ;Of a picture
GAME_NOISE_STEPS    equ   11                            ;A shot is heard so many cells away

;Position and direction of a body. The same order as in Application
MAZEPOSE struc
  r4X           REAL4     ?
  r4Y           REAL4     ?
  r4Z           REAL4     ?
  r4Yaw         REAL4     ?
  r4Pitch       REAL4     ?
MAZEPOSE ends

MAZEROBOT struc
  r4X           REAL4     ?                             ;Feet
  r4Y           REAL4     ?
  r4Z           REAL4     ?
  r4Yaw         REAL4     ?
  r4Fall        REAL4     ?                             ;0 = stands, 1 = lies on the back
  r4Phase       REAL4     ?                             ;Of the steps
  r4Swing       REAL4     ?                             ;Size of the steps, 0..1
  r4Timer       REAL4     ?                             ;Time of the current state [s]
  r4Reload      REAL4     ?                             ;Time until the next shot [s]
  r4Lost        REAL4     ?                             ;Time since it saw you [s]
  r4Flash       REAL4     ?                             ;Fire at the gun [s]
  r4Side        REAL4     ?                             ;Sideways movement while it reloads
  dState        DWORD     ?                             ;ROBOT_xxx
  sdHealth      SDWORD    ?
  sdGoalX       SDWORD    ?                             ;Next cell of the way
  sdGoalZ       SDWORD    ?
  dDirection    DWORD     ?                             ;Index in MazeWays
  dType         DWORD     ?                             ;ROBOT_GUARD, ROBOT_RUNNER or ROBOT_HEAVY
  dBurst        DWORD     ?                             ;Shots left in this attack
  dBall         DWORD     ?                             ;TRUE: this attack is a fire ball
MAZEROBOT ends

;Properties of a robot type
MAZETYPE struc
  sdHealth      SDWORD    ?
  r4Radius      REAL4     ?                             ;These 3 are a MAZEBODY
  r4Tall        REAL4     ?
  r4Drop        REAL4     ?
  r4GapRobot    REAL4     ?                             ;Distance to other robots
  r4GapPlayer   REAL4     ?                             ;Distance it keeps from the player
  r4GapStop     REAL4     ?                             ;Distance that stops the player
  r4HitWidth    REAL4     ?                             ;Target, half width
  r4HitTop      REAL4     ?                             ;Target, height
  r4Patrol      REAL4     ?                             ;[cells/s]
  r4Hunt        REAL4     ?
  r4Near        REAL4     ?                             ;It comes so near
  r4Range       REAL4     ?                             ;It attacks from here
  r4AimTime     REAL4     ?                             ;[s]
  dBurst        DWORD     ?                             ;Shots per attack
  r4BurstTime   REAL4     ?                             ;Time between them [s]
  r4Reload      REAL4     ?                             ;Shortest pause [s]
  r4ReloadVar   REAL4     ?                             ;Random part of the pause [s]
  r4Chance      REAL4     ?                             ;Chance to hit at distance 0
  r4ChanceFall  REAL4     ?                             ;Decrease per cell
  dDamage       DWORD     ?                             ;Smallest damage
  dDamageMask   DWORD     ?                             ;Random part, 2^n - 1
  dPainMask     DWORD     ?                             ;0 = each hit stops it, 7 = every 8th
  dSound        DWORD     ?                             ;Of its attack
  r4Pitch       REAL4     ?                             ;Of its other sounds
  dDrop         DWORD     ?                             ;ITEM_xxx or GAME_DROP_NONE
  dBodyPart     DWORD     ?
  dEyePart      DWORD     ?
  dLegPart      DWORD     ?
  dLeftPart     DWORD     ?                             ;Arms, -1 = none
  dRightPart    DWORD     ?
  r4Leg         REAL4     3 dup(?)                      ;Places on the right side
  r4Arm         REAL4     3 dup(?)
  r4Hind        REAL4     3 dup(?)                      ;Second pair of legs, x = 0: none
  r4Muzzle      REAL4     3 dup(?)
  r4LegSwing    REAL4     ?
  r4StepRate    REAL4     ?                             ;[rad/cell]
MAZETYPE ends

;Properties of a weapon
MAZEWEAPON struc
  dSound        DWORD     ?
  dShells       DWORD     ?                             ;TRUE: needs shells
  dPellets      DWORD     ?                             ;Bullets per shot
  r4Reload      REAL4     ?                             ;[s]
  r4Spread      REAL4     ?                             ;[rad]
  dDamage       DWORD     ?                             ;Smallest damage of a bullet
  dDamageMask   DWORD     ?                             ;Random part, 2^n - 1
  r4Kick        REAL4     ?                             ;Size of the recoil
  r4PlaceY      REAL4     ?                             ;In front of the eye
  r4PlaceZ      REAL4     ?
  r4MuzzleY     REAL4     ?
  r4MuzzleZ     REAL4     ?
MAZEWEAPON ends

MAZEEFFECT struc
  r4X           REAL4     ?
  r4Y           REAL4     ?
  r4Z           REAL4     ?
  r4VX          REAL4     ?
  r4VY          REAL4     ?
  r4VZ          REAL4     ?
  r4Life        REAL4     ?                             ;[s], 0 = free
  dPart         DWORD     ?                             ;PART_SPARK, PART_SCRAP or PART_FIRE
MAZEEFFECT ends

MAZEBALL struc
  r4X           REAL4     ?
  r4Y           REAL4     ?
  r4Z           REAL4     ?
  r4VX          REAL4     ?
  r4VY          REAL4     ?
  r4VZ          REAL4     ?
  r4Life        REAL4     ?                             ;[s], 0 = free
  r4Smoke       REAL4     ?                             ;Time until the next spark [s]
MAZEBALL ends

Object MazeGame, MazeGameID, Primer
  RedefineMethod  Done
  VirtualMethod   Draw,             DWORD
  VirtualMethod   DrawGlows
  VirtualMethod   Fire
  RedefineMethod  Init,             POINTER, $ObjPtr(D3Scene), $ObjPtr(D3RasterCamera), $ObjPtr(SceneModels), $ObjPtr(MazeLevel), $ObjPtr(SoundMixer), POINTER
  VirtualMethod   CurrentAmmo
  VirtualMethod   KeepWeapons
  VirtualMethod   PrepareLight
  VirtualMethod   NextWeapon,       DWORD
  VirtualMethod   Restart
  VirtualMethod   SelectWeapon,     DWORD
  VirtualMethod   SetMessage,       POINTER
  VirtualMethod   SetStart,         DWORD
  VirtualMethod   Update,           REAL4, DWORD
  VirtualMethod   UseDoor
  StaticMethod    BallFires,        POINTER
  StaticMethod    AddEffects,       POINTER, DWORD, DWORD, REAL4, REAL4
  StaticMethod    DrawPart,         DWORD, POINTER, POINTER, REAL4, REAL4, REAL4, DWORD
  StaticMethod    DrawWeapon
  StaticMethod    FollowFlow,       POINTER, DWORD
  StaticMethod    FireRay,          REAL4, REAL4, SDWORD, DWORD
  StaticMethod    GiveAmmo,         DWORD, DWORD
  StaticMethod    DrawRobot,        POINTER
  StaticMethod    HitPlayer,        SDWORD
  StaticMethod    HitRobot,         POINTER, SDWORD
  StaticMethod    MakeFlow
  StaticMethod    MakeNoise
  StaticMethod    OpenDoor,         POINTER
  StaticMethod    PlayAt,           DWORD, POINTER, REAL4, REAL4
  StaticMethod    RobotShot,        POINTER
  StaticMethod    TakeItems
  StaticMethod    ThrowBall,        POINTER
  StaticMethod    TurnRobot,        POINTER, REAL4, REAL4
  StaticMethod    UpdateBalls
  StaticMethod    UpdateDoors
  StaticMethod    UpdateEffects
  StaticMethod    UpdateRobot,      POINTER
  StaticMethod    WalkRobot,        POINTER, REAL4, REAL4, REAL4, DWORD

  DefineVariable  sdHealth,         SDWORD,     100
  DefineVariable  dAmmo,            DWORD,      GAME_AMMO_START
  DefineVariable  dState,           DWORD,      GAME_PLAY
  DefineVariable  dKills,           DWORD,      0
  DefineVariable  dShots,           DWORD,      0
  DefineVariable  dHits,            DWORD,      0
  DefineVariable  bKey,             DWORD,      FALSE
  DefineVariable  r4Clock,          REAL4,      0.0     ;Playing time [s]
  DefineVariable  r4EndTime,        REAL4,      0.0     ;Time since the end [s]
  DefineVariable  r4Hurt,           REAL4,      0.0     ;Red picture, 1..0
  DefineVariable  r4Glow,           REAL4,      0.0     ;Picture after an item, 1..0
  DefineVariable  r4Reload,         REAL4,      0.0
  DefineVariable  r4Recoil,         REAL4,      0.0     ;1..0
  DefineVariable  r4Flash,          REAL4,      0.0     ;Fire at the pistol [s]
  DefineVariable  r4Bob,            REAL4,      0.0     ;Phase of the steps of the player
  DefineVariable  r4PlayerSpeed,    REAL4,      0.0     ;[cells/s]
  DefineVariable  r4Time,           REAL4,      0.0     ;Time step of this picture [s]
  DefineVariable  r4Message,        REAL4,      0.0     ;Time that the message stays [s]
  DefineVariable  pMessage,         POINTER,    NULL
  DefineVariable  pPlayer,          POINTER,    NULL    ;-> MAZEPOSE
  DefineVariable  pScene,           $ObjPtr(D3Scene),         NULL
  DefineVariable  pCamera,          $ObjPtr(D3RasterCamera),  NULL
  DefineVariable  pModels,          $ObjPtr(SceneModels),     NULL
  DefineVariable  pLevel,           $ObjPtr(MazeLevel),       NULL
  DefineVariable  pSound,           $ObjPtr(SoundMixer),      NULL
  DefineVariable  pParts,           POINTER,    PART_COUNT dup(NULL)  ;D3Objects of the scene, most are NULL
  DefineVariable  dSeed,            DWORD,      7919
  DefineVariable  dFlowCell,        DWORD,      -1      ;Cell of the player in Flow
  DefineVariable  dNextEffect,      DWORD,      0
  DefineVariable  dShells,          DWORD,      0
  DefineVariable  dWeapon,          DWORD,      WEAPON_PISTOL
  DefineVariable  dWeapons,         DWORD,      1       ;Bit n: the player has weapon n
  DefineVariable  r4Switch,         REAL4,      0.0     ;The weapon comes up, 1..0
  DefineVariable  r4Threat,         REAL4,      1.0     ;Factor of the damage by robots
  DefineVariable  dStartAmmo,       DWORD,      GAME_AMMO_START ;At the start of the level
  DefineVariable  dStartShells,     DWORD,      0
  DefineVariable  dStartWeapons,    DWORD,      1
  DefineVariable  dStartWeapon,     DWORD,      WEAPON_PISTOL
  DefineVariable  dStartScore,      DWORD,      0
  DefineVariable  dScore,           DWORD,      0
  DefineVariable  Robots,           MAZEROBOT,  MAZE_MAX_ROBOTS dup({})
  DefineVariable  Effects,          MAZEEFFECT, GAME_MAX_EFFECTS dup({})
  DefineVariable  Balls,            MAZEBALL,   GAME_MAX_BALLS dup({})
  DefineVariable  dTimeBonus,       DWORD,      0       ;Not saved
  DefineVariable  Flow,             WORD,       MAZE_MAX_SIZE*MAZE_MAX_SIZE dup(0)  ;Steps + 1, 0 = no way
  DefineVariable  Queue,            WORD,       MAZE_MAX_SIZE*MAZE_MAX_SIZE dup(0)
  DefineVariable  Shine,            SCENESHINE, {}      ;Light at the place of the current body
  DefineVariable  dFirstModel,      DWORD,      2*PART_COUNT dup(0)   ;Fine parts, then the simple ones for the distance
  DefineVariable  dModels,          DWORD,      2*PART_COUNT dup(0)   ;Number of models, large parts have several
ObjectEnd


include Maze3D_Models.inc                               ;Shapes of the robots, weapons and items
include Maze3D_Crystal.inc                              ;Transparent crystals

CStr szWeaponPistol,  "Pistol"
CStr szWeaponShotgun, "Shotgun"
CStr szWeaponRapid,   "Rapid gun"

.const
GameWeaponNames POINTER   offset szWeaponPistol, offset szWeaponShotgun, offset szWeaponRapid

OfsZero         REAL4     0.0, 0.0, 0.0

;Order of the values: see MAZETYPE
GameTypes \
  MAZETYPE {100, 0.27, 0.90, 0.3, 0.56, 0.60, 0.45, 0.27, 0.95, 0.65, 1.55, 3.2, 9.0, 0.42, 1, 0.0, 0.6, 0.9, 0.82, 0.065, 6, 7, 0, \
            SND_ROBOT_SHOT, 1.0, ITEM_AMMO, PART_BODY, PART_EYE, PART_LEG, PART_ARM, PART_GUN, \
            {0.066, 0.385, 0.0}, {0.200, 0.640, 0.0}, {0.0, 0.0, 0.0}, {0.200, 0.468, 0.310}, 0.55, 8.0}
GameTypeRunner \
  MAZETYPE {50, 0.22, 0.55, 0.3, 0.46, 0.55, 0.40, 0.20, 0.55, 0.90, 3.00, 0.80, 0.95, 0.20, 1, 0.0, 0.5, 0.4, 0.95, 0.0, 5, 3, 0, \
            SND_ZAP, 1.7, GAME_DROP_NONE, PART_RBODY, PART_REYE, PART_RLEG, -1, -1, \
            {0.072, 0.300, 0.085}, {0.0, 0.0, 0.0}, {0.070, 0.300, -0.130}, {0.0, 0.400, 0.360}, 0.65, 9.0}
GameTypeHeavy \
  MAZETYPE {380, 0.34, 0.95, 0.3, 0.62, 0.68, 0.52, 0.34, 0.95, 0.45, 0.95, 3.6, 11.0, 0.65, 4, 0.16, 1.1, 0.9, 0.72, 0.045, 5, 7, 7, \
            SND_HEAVY_SHOT, 0.65, ITEM_SHELLS, PART_HBODY, PART_HEYE, PART_HLEG, PART_HGUN, PART_HGUN, \
            {0.110, 0.355, 0.0}, {0.285, 0.650, 0.0}, {0.0, 0.0, 0.0}, {0.285, 0.473, 0.345}, 0.40, 7.0}
GameTypeBoss \                                          ;Size = 1.9*heavy robot
  MAZETYPE {2600, 0.46, 1.80, 0.3, 0.80, 0.95, 0.72, 0.56, 1.75, 0.60, 1.25, 3.0, 20.0, 0.60, 6, 0.13, 1.2, 0.8, 0.78, 0.035, 5, 7, 63, \
            SND_HEAVY_SHOT, 0.45, ITEM_KEY, PART_BBODY, PART_BEYE, PART_BLEG, PART_BGUN, PART_BGUN, \
            {0.209, 0.6745, 0.0}, {0.5415, 1.235, 0.0}, {0.0, 0.0, 0.0}, {0.5415, 0.8987, 0.6555}, 0.35, 3.8}

;Order of the values: see MAZEWEAPON
GameWeapons     MAZEWEAPON {SND_PISTOL,  FALSE, 1, 0.34,  0.0,   28, 15, 1.0,  -0.046, 0.132, 0.010, 0.078}
                MAZEWEAPON {SND_SHOTGUN, TRUE,  8, 0.85,  0.055, 12, 7,  1.6,  -0.050, 0.112, 0.009, 0.104}
                MAZEWEAPON {SND_RAPID,   FALSE, 1, 0.095, 0.016, 15, 7,  0.45, -0.052, 0.112, 0.005, 0.104}

r4GmTwoPi       REAL4     6.2831853                     ;2*pi
r4GmHalf        REAL4     0.5
r4GmOne         REAL4     1.0
r4GmFar2        REAL4     18.0                          ;Simple robots and items from here, distance^2
r4GmNear2       REAL4     2.5                           ;The same in a picture with many triangles
r4GmItemSize    REAL4     3.2                           ;Weapons to pick up
r4GmAbsMask     DWORD     7FFFFFFFh                     ;Everything but the sign
r4GmTurnSpeed   REAL4     5.0                           ;[rad/s]
r4GmSight       REAL4     14.0                          ;[cells]
r4GmDoorSpeed   REAL4     1.7                           ;[1/s]
r4GmDoorTime    REAL4     4.0                           ;[s]
r4GmGravity     REAL4     5.0                           ;[cells/s^2]
GameScores      DWORD     100, 75, 250, 2000            ;For each robot type
r4GmBossSize    REAL4     1.9
r4GmBallSpeed   REAL4     3.6                           ;[cells/s]
r4GmBallRange   REAL4     1.3                           ;Of the fire

.code
; --------------------------------------------------------------------------------------------------
; Macros:     IfLess, IfNotLess
; Purpose:    .if A < B / .if A >= B for REAL4 values in memory. Close them with .endif.
; Note:       Changes xmm0.

IfLess macro ValA:req, ValB:req
  movss xmm0, ValA
  comiss xmm0, ValB
  .if CARRY?
endm

IfNotLess macro ValA:req, ValB:req
  movss xmm0, ValA
  comiss xmm0, ValB
  .if !CARRY?
endm

; --------------------------------------------------------------------------------------------------
; Macro:      FadeDown
; Purpose:    Decrease a REAL4 value with the time, not below 0.
; Arguments:  Arg1: Value.
;             Arg2: Time step.
;             Arg3: Speed [1/s].

FadeDown macro Value:req, Step:req, Rate:req
  movss xmm0, Step
  mulss xmm0, Rate
  movss xmm1, Value
  subss xmm1, xmm0
  xorps xmm0, xmm0
  maxss xmm1, xmm0
  movss Value, xmm1
endm

; --------------------------------------------------------------------------------------------------
; Macros:     GameTypeOf, GameWeaponOf
; Purpose:    Get the POINTER to the properties of a robot or of the current weapon.
; Arguments:  Arg1: Register that gets the POINTER.
;             Arg2: Register -> MAZEROBOT / instance register.

GameTypeOf macro Reg:req, Robot:req
  imul $SubReg(Reg, 4), [Robot].MAZEROBOT.dType, sizeof MAZETYPE
  if TARGET_BITNESS eq 64
    push xdx                                            ;;Never used while arguments are read
    lea xdx, GameTypes
    add Reg, xdx
    pop xdx
  else
    add Reg, offset GameTypes
  endif
endm

GameWeaponOf macro Reg:req, Inst:req
  imul $SubReg(Reg, 4), [Inst].$Obj(MazeGame).dWeapon, sizeof MAZEWEAPON
  if TARGET_BITNESS eq 64
    push xdx
    lea xdx, GameWeapons
    add Reg, xdx
    pop xdx
  else
    add Reg, offset GameWeapons
  endif
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  GameRandom
; Purpose:    Get a random number.
; Arguments:  Arg1: -> DWORD, state of the generator.
; Return:     eax = 0..32767, xmm0 = 0..1 (REAL4).

GameRandom proc pSeed:POINTER
  mov xcx, pSeed
  imul eax, DWORD ptr [xcx], 214013                     ;Linear congruential generator, constants of the C runtime library
  add eax, 2531011
  mov DWORD ptr [xcx], eax
  shr eax, 16
  and eax, 7FFFh                                        ;15 bits: 0..32767
  cvtsi2ss xmm0, eax
  mulss xmm0, $CReal4(3.0517578e-5)                     ;1/32768: 0.0 to 1.0
  ret
GameRandom endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GamePlace
; Purpose:    Calculate the position of a point that belongs to a tilted and turned body.
; Arguments:  Arg1: -> Result, 3 x REAL4.
;             Arg2: -> Origin of the body, 3 x REAL4.
;             Arg3: -> Point relative to the origin, 3 x REAL4.
;             Arg4: Tilt.
;             Arg5: Yaw.
; Return:     Nothing.

GamePlace proc pResult:POINTER, pOrigin:POINTER, pOffset:POINTER, r4Tilt:REAL4, r4Yaw:REAL4
  local r4S:REAL4, r4C:REAL4, r4Dz:REAL4

  fld r4Tilt
  fsincos
  fstp r4C
  fstp r4S
  mov xcx, pOffset
  mov xdx, pOrigin
  mov xax, pResult
  fld REAL4 ptr [xcx + 4]                               ;y*cos + z*sin
  fmul r4C
  fld REAL4 ptr [xcx + 8]
  fmul r4S
  faddp st(1), st(0)
  fadd REAL4 ptr [xdx + 4]
  fstp REAL4 ptr [xax + 4]
  fld REAL4 ptr [xcx + 8]                               ;z*cos - y*sin
  fmul r4C
  fld REAL4 ptr [xcx + 4]
  fmul r4S
  fsubp st(1), st(0)
  fstp r4Dz
  fld r4Yaw
  fsincos
  fstp r4C
  fstp r4S
  fld REAL4 ptr [xcx]
  fmul r4C
  fld r4Dz
  fmul r4S
  faddp st(1), st(0)
  fadd REAL4 ptr [xdx]
  fstp REAL4 ptr [xax]
  fld r4Dz
  fmul r4C
  fld REAL4 ptr [xcx]
  fmul r4S
  fsubp st(1), st(0)
  fadd REAL4 ptr [xdx + 8]
  fstp REAL4 ptr [xax + 8]
  ret
GamePlace endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GameShadow
; Purpose:    Add a shadow to the next picture, if the place is near enough and was visible.
; Arguments:  Arg1: -> MazeGame.
;             Arg2: -> D3Vector, place on the floor.
;             Arg3: Radius.
;             Arg4: Height of the body.
;             Arg5: Strength, 0..1.
; Return:     Nothing.

GameShadow proc uses xbx xdi, pGame:POINTER, pPoint:POINTER, r4Radius:REAL4, r4Tall:REAL4, r4Strength:REAL4
  mov xdi, pGame
  mov xbx, pPoint
  mov xcx, [xdi].$Obj(MazeGame).pPlayer
  movss xmm0, [xbx].D3Vector.r4X
  subss xmm0, [xcx].MAZEPOSE.r4X
  mulss xmm0, xmm0
  movss xmm1, [xbx].D3Vector.r4Z
  subss xmm1, [xcx].MAZEPOSE.r4Z
  mulss xmm1, xmm1
  addss xmm0, xmm1
  comiss xmm0, $CReal4(81.0)                            ;9 cells
  .if CARRY?
    mov xdi, [xdi].$Obj(MazeGame).pLevel
    cvttss2si ecx, [xbx].D3Vector.r4X
    cvttss2si edx, [xbx].D3Vector.r4Z
    MazeCellOf xax, ecx, edx, xdi
    mov ecx, [xdi].$Obj(MazeLevel).dPicture
    .if [xax].MAZECELL.dSeen == ecx
      invoke MazeAddCaster, xdi, xbx, r4Radius, r4Tall, r4Strength
    .endif
  .endif
  ret
GameShadow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GameSees
; Purpose:    Check if there is a free line between the eyes of a robot and the player.
; Arguments:  Arg1: -> MazeLevel.
;             Arg2: -> MAZEROBOT.
;             Arg3: -> MAZEPOSE.
; Return:     eax = TRUE or FALSE.

GameSees proc pMaze:POINTER, pRobot:POINTER, pPose:POINTER
  local r4From[3]:REAL4

  mov xdx, pRobot
  GameTypeOf xcx, xdx
  movss xmm0, [xcx].MAZETYPE.r4HitTop
  mulss xmm0, $CReal4(0.8)
  addss xmm0, [xdx].MAZEROBOT.r4Y
  movss r4From[4], xmm0
  m2m r4From[0], [xdx].MAZEROBOT.r4X, eax
  m2m r4From[8], [xdx].MAZEROBOT.r4Z, eax
  invoke MazeRayOpen, pMaze, addr r4From, pPose
  ret
GameSees endp

; --------------------------------------------------------------------------------------------------
; Macro:      GameOtherSide
; Purpose:    A robot (xbx) stops its sideways movement and later goes to the other side.

GameOtherSide macro
  xor DWORD ptr [xbx].MAZEROBOT.r4Side, 80000000h       ;;Sign bit
  invoke GameRandom, addr [xsi].dSeed
  addss xmm0, r4GmHalf
  movss [xbx].MAZEROBOT.r4Timer, xmm0                   ;;Pause: 0.5 to 1.5 s
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  GameWayClear
; Purpose:    Check if the whole body of a robot can go straight to the player. At a corner it often
;             sees the player already, but the wall still stops its shoulder.
; Arguments:  Arg1: -> MazeLevel.
;             Arg2: -> MAZEROBOT.
;             Arg3: -> MAZEPOSE.
; Return:     eax = TRUE or FALSE.

GameWayClear proc uses xbx xdi, pMaze:POINTER, pRobot:POINTER, pPose:POINTER
  local r4From[3]:REAL4, r4To[3]:REAL4, r4SideX:REAL4, r4SideZ:REAL4, dLeft:DWORD

  mov xbx, pRobot
  mov xdi, pPose
  GameTypeOf xcx, xbx
  ;Sideways: (dz, -dx)/Distance*Radius
  movss xmm0, [xdi].MAZEPOSE.r4X
  subss xmm0, [xbx].MAZEROBOT.r4X
  movss xmm1, [xdi].MAZEPOSE.r4Z
  subss xmm1, [xbx].MAZEROBOT.r4Z
  movss xmm2, xmm0
  mulss xmm2, xmm2
  movss xmm3, xmm1
  mulss xmm3, xmm3
  addss xmm2, xmm3
  sqrtss xmm2, xmm2
  maxss xmm2, $CReal4(0.01)
  movss xmm3, [xcx].MAZETYPE.r4Radius
  mulss xmm3, $CReal4(0.9)
  divss xmm3, xmm2
  mulss xmm1, xmm3
  movss r4SideX, xmm1
  mulss xmm0, xmm3
  xorps xmm1, xmm1
  subss xmm1, xmm0
  movss r4SideZ, xmm1
  ;Above the steps that a robot can climb
  movss xmm0, [xbx].MAZEROBOT.r4Y
  addss xmm0, $CReal4(0.35)
  movss r4From[4], xmm0
  movss r4To[4], xmm0
  m2m r4To[0], [xdi].MAZEPOSE.r4X, eax
  m2m r4To[8], [xdi].MAZEPOSE.r4Z, eax
  mov dLeft, 2                                          ;Both shoulders
  .while dLeft != 0
    movss xmm0, [xbx].MAZEROBOT.r4X
    addss xmm0, r4SideX
    movss r4From[0], xmm0
    movss xmm0, [xbx].MAZEROBOT.r4Z
    addss xmm0, r4SideZ
    movss r4From[8], xmm0
    invoke MazeRayOpen, pMaze, addr r4From, addr r4To
    .break .if eax == FALSE
    xorps xmm0, xmm0
    subss xmm0, r4SideX
    movss r4SideX, xmm0
    xorps xmm0, xmm0
    subss xmm0, r4SideZ
    movss r4SideZ, xmm0
    dec dLeft
    mov eax, TRUE
  .endw
  ret
GameWayClear endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GameKeepAway
; Purpose:    Move a body away from another one, if it is too near. It moves 0.1 at most.
; Arguments:  Arg1: -> Position of the body, 3 x REAL4.
;             Arg2: -> Position of the other body, 3 x REAL4.
;             Arg3: Smallest distance.
; Return:     Nothing.
; Note:       Keeps xdx.

GameKeepAway proc uses xdx, pBody:POINTER, pOther:POINTER, r4Gap:REAL4
  movss xmm5, r4Gap
  mov xcx, pBody
  mov xax, pOther
  movss xmm0, REAL4 ptr [xcx]
  movss xmm1, REAL4 ptr [xcx + 8]
  subss xmm0, REAL4 ptr [xax]
  subss xmm1, REAL4 ptr [xax + 8]
  movss xmm2, xmm0
  movss xmm3, xmm1
  mulss xmm2, xmm2
  mulss xmm3, xmm3
  addss xmm2, xmm3
  sqrtss xmm2, xmm2
  comiss xmm2, xmm5
  .if CARRY?
    comiss xmm2, $CReal4(0.001)
    .if !CARRY?
      subss xmm5, xmm2
      minss xmm5, $CReal4(0.1)                          ;Never far, there may be a wall
      divss xmm5, xmm2
      mulss xmm0, xmm5
      mulss xmm1, xmm5
      addss xmm0, REAL4 ptr [xcx]
      addss xmm1, REAL4 ptr [xcx + 8]
      movss REAL4 ptr [xcx], xmm0
      movss REAL4 ptr [xcx + 8], xmm1
    .endif
  .endif
  ret
GameKeepAway endp

; ==================================================================================================
;    MazeGame implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.AddEffects
; Purpose:    Start flying particles.
; Arguments:  Arg1: -> Position, 3 x REAL4.
;             Arg2: PART_SPARK, PART_SCRAP or PART_FIRE.
;             Arg3: Number.
;             Arg4: Speed [cells/s].
;             Arg5: Longest life [s].
; Return:     Nothing.

Method MazeGame.AddEffects, uses xbx xdi xsi, pPos:POINTER, dPart:DWORD, dCount:DWORD, r4Speed:REAL4, r4Life:REAL4
  SetObject xsi
  .while dCount != 0
    mov eax, [xsi].dNextEffect
    lea ecx, [xax + 1]
    .if ecx >= GAME_MAX_EFFECTS
      xor ecx, ecx
    .endif
    mov [xsi].dNextEffect, ecx
    shl eax, 5                                          ;sizeof MAZEEFFECT = 32
    lea xbx, [xsi + xax].Effects
    mov xdx, pPos
    m2m [xbx].MAZEEFFECT.r4X, DWORD ptr [xdx], eax
    m2m [xbx].MAZEEFFECT.r4Y, DWORD ptr [xdx + 4], eax
    m2m [xbx].MAZEEFFECT.r4Z, DWORD ptr [xdx + 8], eax
    m2m [xbx].MAZEEFFECT.dPart, dPart, eax
    for Item, <r4VX, r4VY, r4VZ>
      invoke GameRandom, addr [xsi].dSeed
      subss xmm0, r4GmHalf
      addss xmm0, xmm0
      mulss xmm0, r4Speed
      movss [xbx].MAZEEFFECT.Item, xmm0
    endm
    invoke GameRandom, addr [xsi].dSeed
    mulss xmm0, r4GmHalf
    addss xmm0, r4GmHalf
    mulss xmm0, r4Life
    movss [xbx].MAZEEFFECT.r4Life, xmm0
    dec dCount
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.BallFires
; Purpose:    A fire ball bursts. The player loses health if there is no wall between.
; Arguments:  Arg1: -> MAZEBALL.
; Return:     Nothing.

Method MazeGame.BallFires, uses xbx xdi xsi, pBall:POINTER
  local r4Dist:REAL4, sdDamage:SDWORD

  SetObject xsi
  mov xbx, pBall
  m2z [xbx].MAZEBALL.r4Life
  OCall xsi.AddEffects, xbx, PART_FIRE, 12, $CReal4(1.4), $CReal4(0.4) ;Number, speed and life time of the pieces
  OCall xsi.AddEffects, xbx, PART_SPARK, 14, $CReal4(2.2), $CReal4(0.6)
  OCall xsi.PlayAt, SND_EXPLOSION, xbx, $CReal4(0.7), $CReal4(1.5)
  mov xdi, [xsi].pPlayer
  xorps xmm0, xmm0
  for Item, <r4X, r4Y, r4Z>
    movss xmm1, [xbx].MAZEBALL.Item
    subss xmm1, [xdi].MAZEPOSE.Item
    mulss xmm1, xmm1
    addss xmm0, xmm1
  endm
  sqrtss xmm0, xmm0
  movss r4Dist, xmm0
  IfLess r4Dist, r4GmBallRange
    invoke MazeRayOpen, [xsi].pLevel, xbx, xdi
    .if eax != FALSE
      movss xmm0, r4GmOne                               ;Damage*(1 - Distance/Range)
      movss xmm1, r4Dist
      divss xmm1, r4GmBallRange
      subss xmm0, xmm1
      mulss xmm0, $CReal4(34.0)                         ;Damage in the middle of the explosion, of 100
      cvtss2si eax, xmm0
      mov sdDamage, eax
      OCall xsi.HitPlayer, sdDamage
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.CurrentAmmo
; Purpose:    Get the ammunition of the current weapon.
; Arguments:  None.
; Return:     eax = Number of shots.

Method MazeGame.CurrentAmmo, uses xsi
  SetObject xsi
  mov eax, [xsi].dAmmo
  .if [xsi].dWeapon == WEAPON_SHOTGUN
    mov eax, [xsi].dShells
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.Done
; Purpose:    Finalize the object. The scene owns the D3Objects.
; Arguments:  None.
; Return:     Nothing.

Method MazeGame.Done, uses xsi
  SetObject xsi
  invoke CrystalDone
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.Draw
; Purpose:    Add the visible robots, items and effects and the weapon to the picture.
; Arguments:  Arg1: TRUE = draw the weapon.
; Return:     Nothing.

Method MazeGame.Draw, uses xbx xdi xsi, bWeapon:DWORD
  local dLeft:DWORD, r4Pos[3]:REAL4, r4Turn:REAL4, dBright:DWORD, dPart:DWORD, sdStep:SDWORD

  SetObject xsi

  ;Items
  mov xdi, [xsi].pLevel
  lea xbx, [xdi].$Obj(MazeLevel).Items
  m2m dLeft, [xdi].$Obj(MazeLevel).dItemCount, eax
  .while dLeft != 0
    mov ecx, [xbx].MAZEITEM.dCell
    shl ecx, 4                                          ;sizeof MAZECELL = 16
    add xcx, [xdi].$Obj(MazeLevel).pCells
    mov eax, [xdi].$Obj(MazeLevel).dPicture
    .if [xbx].MAZEITEM.dTaken == FALSE && [xcx].MAZECELL.dSeen == eax
      m2m r4Pos[0], [xbx].MAZEITEM.r4X, eax
      m2m r4Pos[8], [xbx].MAZEITEM.r4Z, eax
      fld [xsi].r4Clock
      fadd [xsi].r4EndTime
      fmul $CReal4(1.3)
      fst r4Turn
      fadd st(0), st(0)
      fsin
      fmul $CReal4(0.03)
      mov eax, [xbx].MAZEITEM.dKind
      .if eax == ITEM_CRYSTAL
        mov dPart, PART_CRYSTAL
        fadd $CReal4(0.42)
      .elseif eax == ITEM_MEDKIT
        mov dPart, PART_MEDKIT
        fadd $CReal4(0.17)
      .elseif eax == ITEM_AMMO
        mov dPart, PART_AMMO
        fadd $CReal4(0.14)
      .elseif eax == ITEM_SHELLS
        mov dPart, PART_SHELLS
        fadd $CReal4(0.14)
      .elseif eax == ITEM_SHOTGUN
        mov dPart, PART_SHOTGUN_ITEM
        fadd $CReal4(0.26)
      .elseif eax == ITEM_RAPID
        mov dPart, PART_RAPID_ITEM
        fadd $CReal4(0.28)
      .else
        mov dPart, PART_KEY
        fadd $CReal4(0.36)
      .endif
      fstp r4Pos[4]
      invoke MazeFloorAt, xdi, addr r4Pos, TRUE
      addss xmm0, r4Pos[4]
      movss r4Pos[4], xmm0
      invoke MazeShineAt, xdi, addr r4Pos, addr [xsi].Shine
      for Item, <Blue, Green, Red>                      ;;Items can be found in the dark too
        movss xmm0, [xsi].Shine.Ambient.r4&Item
        maxss xmm0, $CReal4(0.42)
        movss [xsi].Shine.Ambient.r4&Item, xmm0
      endm
      .if dPart == PART_CRYSTAL                         ;Transparent, see CrystalDraw
        invoke CrystalAdd, [xsi].pCamera, addr r4Pos, r4Turn, addr [xsi].Shine
      .else
        OCall xsi.DrawPart, dPart, addr r4Pos, offset OfsZero, $CReal4(0.0), $CReal4(0.0), r4Turn, 256 ;256 = 1.0
      .endif
    .endif
    add xbx, sizeof MAZEITEM
    dec dLeft
  .endw

  ;Robots: visible if one of the cells around them was drawn
  lea xbx, [xsi].Robots
  m2m dLeft, [xdi].$Obj(MazeLevel).dRobotCount, eax
  .while dLeft != 0
    mov sdStep, 0
    .while sdStep < 5                                   ;Its middle and four points around it
      movss xmm0, [xbx].MAZEROBOT.r4X
      movss xmm1, [xbx].MAZEROBOT.r4Z
      movss xmm2, $CReal4(0.4)
      mov eax, sdStep
      .if eax == 1
        addss xmm0, xmm2
      .elseif eax == 2
        subss xmm0, xmm2
      .elseif eax == 3
        addss xmm1, xmm2
      .elseif eax == 4
        subss xmm1, xmm2
      .endif
      cvttss2si ecx, xmm1
      cvttss2si eax, xmm0
      shl ecx, 6                                        ;MAZE_MAX_SIZE = 64
      add ecx, eax
      shl ecx, 4
      add xcx, [xdi].$Obj(MazeLevel).pCells
      mov eax, [xdi].$Obj(MazeLevel).dPicture
      .if [xcx].MAZECELL.bSolid == 0 && [xcx].MAZECELL.dSeen == eax
        m2m r4Pos[0], [xbx].MAZEROBOT.r4X, eax
        m2m r4Pos[8], [xbx].MAZEROBOT.r4Z, eax
        movss xmm0, [xbx].MAZEROBOT.r4Y
        addss xmm0, r4GmHalf
        movss r4Pos[4], xmm0
        invoke MazeShineAt, xdi, addr r4Pos, addr [xsi].Shine
        OCall xsi.DrawRobot, xbx
        .break
      .endif
      inc sdStep
    .endw
    add xbx, sizeof MAZEROBOT
    dec dLeft
  .endw

  ;Effects
  lea xbx, [xsi].Effects
  mov dLeft, GAME_MAX_EFFECTS
  mov dPart, FALSE                                      ;TRUE = the light of the pieces is known
  .while dLeft != 0
    .if [xbx].MAZEEFFECT.r4Life != 0
      mov dBright, 512                                  ;512 = twice as bright as normal, they shine by themselves
      .if [xbx].MAZEEFFECT.dPart == PART_SCRAP
        mov dBright, 256
        .if dPart == FALSE                              ;The same light for all pieces
          invoke MazeShineAt, xdi, addr [xbx].MAZEEFFECT.r4X, addr [xsi].Shine
          mov dPart, TRUE
        .endif
      .endif
      fld [xbx].MAZEEFFECT.r4Life
      fmul $CReal4(14.0)                                ;They turn fast [rad/s]
      fstp r4Turn
      OCall xsi.DrawPart, [xbx].MAZEEFFECT.dPart, addr [xbx].MAZEEFFECT.r4X, offset OfsZero, $CReal4(0.0), \
                          r4Turn, r4Turn, dBright
    .endif
    add xbx, sizeof MAZEEFFECT
    dec dLeft
  .endw

  ;Fire balls
  lea xbx, [xsi].Balls
  mov dLeft, GAME_MAX_BALLS
  .while dLeft != 0
    .if [xbx].MAZEBALL.r4Life != 0
      fld [xbx].MAZEBALL.r4Life
      fmul $CReal4(9.0)                                 ;[rad/s]
      fstp r4Turn
      OCall xsi.DrawPart, PART_BALL, addr [xbx].MAZEBALL.r4X, offset OfsZero, $CReal4(0.0), r4Turn, r4Turn, 640 ;640 = shines by itself
    .endif
    add xbx, sizeof MAZEBALL
    dec dLeft
  .endw

  .if bWeapon != FALSE
    OCall xsi.DrawWeapon
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.DrawGlows
; Purpose:    Draw the light around lamps, shots and flames. The picture must be finished.
; Arguments:  None.
; Return:     Nothing.

Method MazeGame.DrawGlows, uses xbx xdi xsi
  local dLeft:DWORD, Point:D3Vector, dPower:DWORD

  SetObject xsi
  mov xdi, [xsi].pLevel
  lea xbx, [xdi].$Obj(MazeLevel).Lamps
  m2m dLeft, [xdi].$Obj(MazeLevel).dLampCount, eax
  .while dLeft != 0
    cvttss2si ecx, [xbx].MAZELAMP.r4X
    cvttss2si edx, [xbx].MAZELAMP.r4Z
    MazeCellOf xax, ecx, edx, xdi
    mov ecx, [xdi].$Obj(MazeLevel).dPicture
    .if [xax].MAZECELL.dSeen == ecx
      movss xmm0, $CReal4(120.0)
      .if [xbx].MAZELAMP.dType == 2                     ;Flickering lamp
        mulss xmm0, [xdi].$Obj(MazeLevel).r4Flicker
      .endif
      cvttss2si eax, xmm0
      mov dPower, eax
      SlCopy Point, [xbx].MAZELAMP
      movss xmm0, Point.r4Y
      subss xmm0, $CReal4(0.05)                         ;Below the lamp
      movss Point.r4Y, xmm0
      invoke GlowLight, [xsi].pCamera, addr Point, $CReal4(0.42), 00FFE8C0h, dPower
    .endif
    add xbx, sizeof MAZELAMP
    dec dLeft
  .endw

  lea xbx, [xdi].$Obj(MazeLevel).Glows                  ;See PrepareLight
  m2m dLeft, [xdi].$Obj(MazeLevel).dGlowCount, eax
  .while dLeft != 0
    invoke GlowLight, [xsi].pCamera, xbx, $CReal4(0.38), 00FFA050h, 200
    add xbx, sizeof MAZEGLOW
    dec dLeft
  .endw
  lea xbx, [xsi].Effects
  mov dLeft, GAME_MAX_EFFECTS
  .while dLeft != 0
    .if [xbx].MAZEEFFECT.r4Life != 0 && [xbx].MAZEEFFECT.dPart == PART_SPARK
      invoke GlowLight, [xsi].pCamera, xbx, $CReal4(0.045), 00FFC870h, 170
    .endif
    add xbx, sizeof MAZEEFFECT
    dec dLeft
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.DrawPart
; Purpose:    Add a part to the picture. Shine is its light.
; Arguments:  Arg1: PART_xxx.
;             Arg2: -> Origin of the body, 3 x REAL4.
;             Arg3: -> Place of the part on the body, 3 x REAL4.
;             Arg4: Tilt of the body.
;             Arg5: Additional tilt of the part.
;             Arg6: Yaw.
;             Arg7: Brightness, 256 = normal.
; Return:     Nothing.

Method MazeGame.DrawPart, uses xbx xdi xsi, dPart:DWORD, pOrigin:POINTER, pOffset:POINTER, \
                                            r4Tilt:REAL4, r4Swing:REAL4, r4Yaw:REAL4, dBright:DWORD
  local Rotation:D3Vector, Pose:MODELPOSE, r4SinT:REAL4, r4CosT:REAL4, r4SinY:REAL4, r4CosY:REAL4

  SetObject xsi
  invoke GamePlace, addr Pose.Pos, pOrigin, pOffset, r4Tilt, r4Yaw
  fld r4Tilt
  fadd r4Swing
  fst Rotation.r4X
  fsincos
  fstp r4CosT
  fstp r4SinT
  mov ebx, dPart
  .if ebx == PART_SPARK || ebx == PART_FIRE || ebx == PART_BALL
    m2m Rotation.r4Y, r4Yaw, eax
    m2z Rotation.r4Z
    mov xdi, [xsi + sizeof(POINTER)*xbx].$Obj(MazeGame).pParts
    OCall xdi::D3Object.Move, addr Rotation, addr Pose.Pos
    mov xax, [xsi].pCamera
    mov [xax].$Obj(D3RasterCamera).dClosedObjects, FALSE
    OCall [xsi].pCamera::D3RasterCamera.DrawObject, xdi, dBright
    ExitMethod
  .endif

  ;Axes of the part: tilt around x, then turn around y
  fld r4Yaw
  fsincos
  fstp r4CosY
  fstp r4SinY
  xorps xmm4, xmm4
  movss xmm0, r4SinT
  movss xmm1, r4CosT
  movss xmm2, r4SinY
  movss xmm3, r4CosY
  movss Pose.AxisX.r4X, xmm3
  movss Pose.AxisX.r4Y, xmm4
  movss xmm5, xmm4
  subss xmm5, xmm2
  movss Pose.AxisX.r4Z, xmm5
  subss xmm4, xmm0                                      ;-sin(Tilt)
  movss xmm5, xmm4
  mulss xmm5, xmm2
  movss Pose.AxisY.r4X, xmm5
  movss Pose.AxisY.r4Y, xmm1
  mulss xmm4, xmm3
  movss Pose.AxisY.r4Z, xmm4
  movss Pose.AxisZ.r4Y, xmm0
  mulss xmm2, xmm1
  movss Pose.AxisZ.r4X, xmm2
  mulss xmm3, xmm1
  movss Pose.AxisZ.r4Z, xmm3
  movss xmm0, r4GmOne
  movss Pose.Scale.r4X, xmm0
  movss Pose.Scale.r4Y, xmm0
  movss Pose.Scale.r4Z, xmm0
  m2z Pose.r4Flash
  cvtsi2ss xmm0, dBright
  mulss xmm0, $CReal4(0.00390625)                       ;1/256
  movss Pose.r4Bright, xmm0

  mov xcx, [xsi].pPlayer
  movss xmm0, Pose.Pos.r4X
  subss xmm0, [xcx].MAZEPOSE.r4X
  mulss xmm0, xmm0
  movss xmm1, Pose.Pos.r4Z
  subss xmm1, [xcx].MAZEPOSE.r4Z
  mulss xmm1, xmm1
  addss xmm0, xmm1
  movss xmm1, r4GmFar2
  mov xcx, [xsi].pCamera
  .if [xcx].$Obj(D3RasterCamera).dTriCount > GAME_MANY_TRIS
    movss xmm1, r4GmNear2                               ;Many robots at the same time
  .endif
  comiss xmm0, xmm1
  .if !CARRY?
    add ebx, PART_COUNT                                 ;The simple part
  .endif
  mov edi, [xsi + 4*xbx].$Obj(MazeGame).dFirstModel
  mov ebx, [xsi + 4*xbx].$Obj(MazeGame).dModels
  .while ebx != 0
    OCall [xsi].pModels::SceneModels.Draw, [xsi].pCamera, edi, addr Pose, addr [xsi].Shine
    inc edi
    dec ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.DrawWeapon
; Purpose:    Draw the weapon in the hands of the player. It is so small and near to the eye, that it
;             never reaches a wall.
; Arguments:  None.
; Return:     Nothing.

Method MazeGame.DrawWeapon, uses xbx xdi xsi
  local r4Ofs[3]:REAL4, r4Swing:REAL4, dBright:DWORD, r4Kick:REAL4, dPart:DWORD

  SetObject xsi
  mov xbx, [xsi].pPlayer
  GameWeaponOf xdi, xsi
  invoke MazeShineAt, [xsi].pLevel, xbx, addr [xsi].Shine
  for Item, <Blue, Green, Red>                          ;;Hand and weapon stay visible in the dark
    movss xmm0, [xsi].Shine.Ambient.r4&Item
    movss xmm1, [xsi].Shine.SunLight.r4&Item             ;;Light of lamps ahead comes back from the player
    mulss xmm1, $CReal4(0.28)
    addss xmm0, xmm1
    maxss xmm0, $CReal4(0.48)
    movss [xsi].Shine.Ambient.r4&Item, xmm0
  endm
  mov dBright, 340                                      ;A little brighter than the robots
  fld [xsi].r4Recoil
  fmul [xdi].MAZEWEAPON.r4Kick
  fstp r4Kick

  ;Steps: to the side and up, recoil: back and up, change of the weapon: from below
  fld [xsi].r4Bob
  fmul r4GmHalf
  fsin
  fmul $CReal4(0.0035)
  fadd $CReal4(0.042)
  fstp r4Ofs[0]
  fld [xsi].r4Bob
  fsin
  fmul $CReal4(0.0022)
  fadd [xdi].MAZEWEAPON.r4PlaceY
  fld r4Kick
  fmul $CReal4(0.008)
  faddp st(1), st(0)
  fld [xsi].r4Switch
  fmul $CReal4(0.07)
  fsubp st(1), st(0)
  fstp r4Ofs[4]
  fld [xdi].MAZEWEAPON.r4PlaceZ
  fld r4Kick
  fmul $CReal4(0.022)
  fsubp st(1), st(0)
  fstp r4Ofs[8]
  fld r4Kick
  fmul $CReal4(0.20)
  fstp r4Swing
  mov eax, [xsi].dWeapon
  add eax, PART_PISTOL
  mov dPart, eax
  OCall xsi.DrawPart, dPart, xbx, addr r4Ofs, [xbx].MAZEPOSE.r4Pitch, r4Swing, [xbx].MAZEPOSE.r4Yaw, dBright
  mov dBright, 172                                      ;The colors of the skin are made for half of the light
  OCall xsi.DrawPart, PART_HAND, xbx, addr r4Ofs, [xbx].MAZEPOSE.r4Pitch, r4Swing, [xbx].MAZEPOSE.r4Yaw, dBright
  .if [xsi].dWeapon != WEAPON_PISTOL
    OCall xsi.DrawPart, PART_HAND2, xbx, addr r4Ofs, [xbx].MAZEPOSE.r4Pitch, r4Swing, [xbx].MAZEPOSE.r4Yaw, dBright
  .endif

  .if [xsi].r4Flash != 0
    fld r4Ofs[8]
    fadd [xdi].MAZEWEAPON.r4MuzzleZ
    fstp r4Ofs[8]
    fld r4Ofs[4]
    fadd [xdi].MAZEWEAPON.r4MuzzleY
    fstp r4Ofs[4]
    OCall xsi.DrawPart, PART_SPARK, xbx, addr r4Ofs, [xbx].MAZEPOSE.r4Pitch, [xsi].r4Clock, [xbx].MAZEPOSE.r4Yaw, 700
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.DrawRobot
; Purpose:    Draw a robot.
; Arguments:  Arg1: -> MAZEROBOT.
; Return:     Nothing.

Method MazeGame.DrawRobot, uses xbx xdi xsi, pRobot:POINTER
  local r4Tilt:REAL4, r4Leg:REAL4, r4Leg2:REAL4, r4Gun:REAL4, dBright:DWORD, dEye:DWORD, r4Left[3]:REAL4
  local r4Place[3]:REAL4, r4HindLeg:REAL4, r4HindLeg2:REAL4

  SetObject xsi
  mov xbx, pRobot
  GameTypeOf xdi, xbx

  GameMirror macro Member:req                           ;;Place on the left side
    fld [xdi].MAZETYPE.Member[0]
    fchs
    fstp r4Left[0]
    m2m r4Left[4], [xdi].MAZETYPE.Member[4], eax
    m2m r4Left[8], [xdi].MAZETYPE.Member[8], eax
  endm
  mov dBright, 256                                      ;1.0
  fld [xbx].MAZEROBOT.r4Fall
  fmul $CReal4(1.5)
  fstp r4Tilt
  fld [xbx].MAZEROBOT.r4Phase
  fsin
  fmul [xbx].MAZEROBOT.r4Swing
  fmul [xdi].MAZETYPE.r4LegSwing
  fst r4Leg
  fchs
  fstp r4Leg2
  m2m r4Place[0], [xbx].MAZEROBOT.r4X, eax
  m2m r4Place[4], [xbx].MAZEROBOT.r4Y, eax
  m2m r4Place[8], [xbx].MAZEROBOT.r4Z, eax
  .if [xdi].MAZETYPE.r4Hind != 0 && [xbx].MAZEROBOT.dState == ROBOT_DEAD
    m2z r4Tilt                                          ;A dog breaks down on its 4 legs
    fld [xbx].MAZEROBOT.r4Fall
    fmul $CReal4(0.35)
    fsubr r4Place[4]
    fstp r4Place[4]
    fld [xbx].MAZEROBOT.r4Fall
    fmul $CReal4(1.35)
    fst r4Leg
    fchs
    fstp r4Leg2
  .endif
  mov r4Gun, 0                                          ;The gun is only held up in a fight
  mov dEye, 380                                         ;Eyes: 256 = normal
  .if [xbx].MAZEROBOT.dState == ROBOT_PATROL
    m2m r4Gun, $CReal4(-0.6), eax
    mov dEye, 220                                       ;Weak: it has not seen the player
  .elseif [xbx].MAZEROBOT.dState == ROBOT_DEAD
    m2m r4Gun, $CReal4(-0.9), eax
    mov dEye, 40                                        ;Nearly dark
  .elseif [xbx].MAZEROBOT.dState == ROBOT_AIM           ;Warning before a shot
    mov dEye, 640                                      ;Very bright
  .endif
  OCall xsi.DrawPart, [xdi].MAZETYPE.dBodyPart, addr r4Place, offset OfsZero, r4Tilt, $CReal4(0.0), [xbx].MAZEROBOT.r4Yaw, dBright
  OCall xsi.DrawPart, [xdi].MAZETYPE.dEyePart, addr r4Place, offset OfsZero, r4Tilt, $CReal4(0.0), [xbx].MAZEROBOT.r4Yaw, dEye
  OCall xsi.DrawPart, [xdi].MAZETYPE.dLegPart, addr r4Place, addr [xdi].MAZETYPE.r4Leg, r4Tilt, r4Leg2, [xbx].MAZEROBOT.r4Yaw, dBright
  .if [xdi].MAZETYPE.r4Hind != 0                        ;Opposite legs move together
    mov eax, r4Leg
    .if [xbx].MAZEROBOT.dState == ROBOT_DEAD
      mov r4HindLeg, eax
      mov r4HindLeg2, eax
      m2m r4Leg, r4Leg2, ecx
    .else
      mov r4HindLeg, eax
      m2m r4HindLeg2, r4Leg2, ecx
    .endif
    OCall xsi.DrawPart, [xdi].MAZETYPE.dLegPart, addr r4Place, addr [xdi].MAZETYPE.r4Hind, r4Tilt, r4HindLeg, [xbx].MAZEROBOT.r4Yaw, dBright
    GameMirror r4Hind
    OCall xsi.DrawPart, [xdi].MAZETYPE.dLegPart, addr r4Place, addr r4Left, r4Tilt, r4HindLeg2, [xbx].MAZEROBOT.r4Yaw, dBright
  .endif
  GameMirror r4Leg
  OCall xsi.DrawPart, [xdi].MAZETYPE.dLegPart, addr r4Place, addr r4Left, r4Tilt, r4Leg, [xbx].MAZEROBOT.r4Yaw, dBright
  mov eax, [xdi].MAZETYPE.dRightPart
  .if eax != -1
    .if eax == [xdi].MAZETYPE.dLeftPart                 ;Two guns
      m2m r4Leg2, r4Gun, ecx
    .endif
    OCall xsi.DrawPart, [xdi].MAZETYPE.dRightPart, addr r4Place, addr [xdi].MAZETYPE.r4Arm, r4Tilt, r4Gun, [xbx].MAZEROBOT.r4Yaw, dBright
    GameMirror r4Arm
    OCall xsi.DrawPart, [xdi].MAZETYPE.dLeftPart, addr r4Place, addr r4Left, r4Tilt, r4Leg2, [xbx].MAZEROBOT.r4Yaw, dBright
  .endif
  .if [xbx].MAZEROBOT.r4Flash != 0
    GameMirror r4Muzzle
    test [xbx].MAZEROBOT.dBurst, 1                      ;The guns shoot in turns
    .if ZERO?
      m2m r4Left[0], [xdi].MAZETYPE.r4Muzzle[0], eax
    .endif
    OCall xsi.DrawPart, PART_FIRE, addr r4Place, addr r4Left, r4Tilt, [xsi].r4Clock, [xbx].MAZEROBOT.r4Yaw, 700
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.Fire
; Purpose:    Shoot in the direction of view.
; Arguments:  None.
; Return:     Nothing.

Method MazeGame.Fire, uses xbx xdi xsi
  local dLeft:DWORD, dHit:DWORD, r4Right:REAL4, r4Up:REAL4, sdDamage:SDWORD, dLoud:DWORD

  SetObject xsi
  .if [xsi].dState != GAME_PLAY || [xsi].r4Reload != 0
    ExitMethod
  .endif
  GameWeaponOf xdi, xsi
  m2m [xsi].r4Reload, [xdi].MAZEWEAPON.r4Reload, eax
  OCall xsi.CurrentAmmo
  .if eax == 0
    m2m [xsi].r4Reload, $CReal4(0.35), eax
    OCall [xsi].pSound::SoundMixer.Play, SND_EMPTY, $CReal4(0.6), $CReal4(0.0), $CReal4(1.0)
    OCall xsi.SetMessage, $OfsCStr("No ammunition")
    ;Take another weapon that can still shoot
    .if [xsi].dAmmo != 0
      xor eax, eax
      test [xsi].dWeapons, 1 shl WEAPON_RAPID
      .if !ZERO?
        mov eax, WEAPON_RAPID
      .endif
      OCall xsi.SelectWeapon, eax
    .elseif [xsi].dShells != 0
      OCall xsi.SelectWeapon, WEAPON_SHOTGUN
    .endif
    ExitMethod
  .endif
  .if [xdi].MAZEWEAPON.dShells != FALSE
    dec [xsi].dShells
  .else
    dec [xsi].dAmmo
  .endif
  inc [xsi].dShots
  m2m [xsi].r4Recoil, r4GmOne, eax
  m2m [xsi].r4Flash, $CReal4(0.06), eax
  OCall [xsi].pSound::SoundMixer.Play, [xdi].MAZEWEAPON.dSound, $CReal4(0.85), $CReal4(0.05), $CReal4(1.0)

  mov dHit, FALSE
  mov dLoud, TRUE                                       ;Only the first bullet
  m2m dLeft, [xdi].MAZEWEAPON.dPellets, eax
  .while dLeft != 0
    for Item, <r4Right, r4Up>
      invoke GameRandom, addr [xsi].dSeed
      subss xmm0, r4GmHalf
      addss xmm0, xmm0
      mulss xmm0, [xdi].MAZEWEAPON.r4Spread
      movss Item, xmm0
    endm
    invoke GameRandom, addr [xsi].dSeed
    and eax, [xdi].MAZEWEAPON.dDamageMask
    add eax, [xdi].MAZEWEAPON.dDamage
    mov sdDamage, eax
    OCall xsi.FireRay, r4Right, r4Up, sdDamage, dLoud
    or dHit, eax
    mov dLoud, FALSE
    dec dLeft
  .endw
  .if dHit != FALSE
    inc [xsi].dHits
  .endif
  OCall xsi.MakeNoise
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.FireRay
; Purpose:    Follow a bullet of the player to a robot or a wall.
; Arguments:  Arg1: Deviation to the right [rad].
;             Arg2: Deviation up [rad].
;             Arg3: Damage.
;             Arg4: TRUE = with sound.
; Return:     eax = TRUE if a robot was hit.

Method MazeGame.FireRay, uses xbx xdi xsi, r4Aside0:REAL4, r4Up0:REAL4, sdDamage:SDWORD, dLoud:DWORD
  local r4Dir[3]:REAL4, r4Best:REAL4, pBest:POINTER, dLeft:DWORD, r4Ahead:REAL4, r4Aside:REAL4, r4Height:REAL4
  local r4Point[3]:REAL4, dStep:DWORD, r4Cos:REAL4, r4Slope:REAL4, r4Width:REAL4, r4Top:REAL4

  SetObject xsi
  mov xdi, [xsi].pPlayer
  fld [xdi].MAZEPOSE.r4Yaw
  fadd r4Aside0
  fsincos
  fstp r4Dir[8]
  fstp r4Dir[0]
  fld [xdi].MAZEPOSE.r4Pitch
  fadd r4Up0
  fsincos
  fst r4Cos
  fdivp st(1), st(0)
  fstp r4Slope

  ;Nearest robot in the line of fire
  m2m r4Best, $CReal4(1000.0), eax                      ;Larger than each level [cells]
  m2z pBest
  mov xax, [xsi].pLevel
  m2m dLeft, [xax].$Obj(MazeLevel).dRobotCount, ecx
  lea xbx, [xsi].Robots
  .while dLeft != 0
    .if [xbx].MAZEROBOT.dState != ROBOT_DEAD
      ;Ahead = d*dir, Aside = |d x dir|
      movss xmm0, [xbx].MAZEROBOT.r4X
      movss xmm1, [xbx].MAZEROBOT.r4Z
      subss xmm0, [xdi].MAZEPOSE.r4X
      subss xmm1, [xdi].MAZEPOSE.r4Z
      movss xmm2, xmm0
      movss xmm3, xmm1
      mulss xmm2, r4Dir[0]
      mulss xmm3, r4Dir[8]
      addss xmm2, xmm3
      movss r4Ahead, xmm2
      mulss xmm0, r4Dir[8]
      mulss xmm1, r4Dir[0]
      subss xmm0, xmm1
      movss xmm1, r4GmAbsMask
      andps xmm0, xmm1
      movss r4Aside, xmm0
      mulss xmm2, r4Slope
      addss xmm2, [xdi].MAZEPOSE.r4Y
      subss xmm2, [xbx].MAZEROBOT.r4Y
      movss r4Height, xmm2
      GameTypeOf xcx, xbx
      m2m r4Width, [xcx].MAZETYPE.r4HitWidth, eax
      m2m r4Top, [xcx].MAZETYPE.r4HitTop, eax
      IfLess r4Aside, r4Width
        IfLess $CReal4(0.0), r4Ahead
          IfLess r4Ahead, r4Best
            IfLess r4Height, r4Top
              IfLess $CReal4(-0.05), r4Height           ;Not below its feet
                invoke GameSees, [xsi].pLevel, xbx, xdi
                .if eax != FALSE
                  m2m r4Best, r4Ahead, eax
                  mov pBest, xbx
                .endif
              .endif
            .endif
          .endif
        .endif
      .endif
    .endif
    add xbx, sizeof MAZEROBOT
    dec dLeft
  .endw

  .if pBest != NULL
    mov xbx, pBest
    movss xmm0, r4Best                                  ;Sparks in front of the robot
    GameTypeOf xcx, xbx
    subss xmm0, [xcx].MAZETYPE.r4Radius
    addss xmm0, $CReal4(0.12)
    movss r4Ahead, xmm0
  .else
    ;Follow the shot to a wall, the floor or the ceiling
    mov dStep, 1
    .while dStep < 1200                                 ;1200 steps of 0.025 cells: 30 cells
      cvtsi2ss xmm3, dStep
      mulss xmm3, $CReal4(0.025)
      movss xmm0, r4Dir[0]
      movss xmm1, r4Slope
      movss xmm2, r4Dir[8]
      mulss xmm0, xmm3
      mulss xmm1, xmm3
      mulss xmm2, xmm3
      addss xmm0, [xdi].MAZEPOSE.r4X
      addss xmm1, [xdi].MAZEPOSE.r4Y
      addss xmm2, [xdi].MAZEPOSE.r4Z
      movss r4Point[0], xmm0
      movss r4Point[4], xmm1
      movss r4Point[8], xmm2
      movss r4Ahead, xmm3
      invoke MazeShotStops, [xsi].pLevel, addr r4Point
      .break .if eax != FALSE
      inc dStep
    .endw
    movss xmm0, r4Ahead
    subss xmm0, $CReal4(0.035)
    movss r4Ahead, xmm0
  .endif
  movss xmm3, r4Ahead
  movss xmm0, r4Dir[0]
  movss xmm1, r4Slope
  movss xmm2, r4Dir[8]
  mulss xmm0, xmm3
  mulss xmm1, xmm3
  mulss xmm2, xmm3
  addss xmm0, [xdi].MAZEPOSE.r4X
  addss xmm1, [xdi].MAZEPOSE.r4Y
  addss xmm2, [xdi].MAZEPOSE.r4Z
  movss r4Point[0], xmm0
  movss r4Point[4], xmm1
  movss r4Point[8], xmm2
  .if dLoud != FALSE
    mov dStep, 9                                        ;Number of sparks
  .else
    mov dStep, 4
  .endif
  OCall xsi.AddEffects, addr r4Point, PART_SPARK, dStep, $CReal4(1.1), $CReal4(0.35)
  .if pBest != NULL
    .if dLoud != FALSE
      OCall xsi.PlayAt, SND_METAL, addr r4Point, $CReal4(0.8), $CReal4(1.0)
    .endif
    OCall xsi.HitRobot, pBest, sdDamage
    mov eax, TRUE
  .else
    .if dLoud != FALSE
      OCall xsi.PlayAt, SND_WALL, addr r4Point, $CReal4(0.6), $CReal4(1.0)
    .endif
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.FollowFlow
; Purpose:    A robot goes one step on the shortest way to the player.
; Arguments:  Arg1: -> MAZEROBOT.
;             Arg2: TRUE = look ahead, FALSE = keep the direction of the eyes.
; Return:     eax = TRUE or FALSE if there is no way.

Method MazeGame.FollowFlow, uses xbx xdi xsi, pRobot:POINTER, bTurn:DWORD
  local dBest:DWORD, dWay:DWORD, sdX:SDWORD, sdZ:SDWORD, sdNextX:SDWORD, sdNextZ:SDWORD, dSteps:DWORD
  local pBody:POINTER, r4GoalX:REAL4, r4GoalZ:REAL4, dFound:DWORD, r4Speed:REAL4

  SetObject xsi
  mov xbx, pRobot
  GameTypeOf xax, xbx
  m2m r4Speed, [xax].MAZETYPE.r4Hunt, ecx
  lea xcx, [xax].MAZETYPE.r4Radius
  mov pBody, xcx
  mov dFound, FALSE
  cvttss2si eax, [xbx].MAZEROBOT.r4X
  cvttss2si edx, [xbx].MAZEROBOT.r4Z
  mov sdX, eax
  mov sdZ, edx
  shl edx, 6                                            ;64 = MAZE_MAX_SIZE
  add edx, eax
  movzx eax, [xsi + 2*xdx].$Obj(MazeGame).Flow
  .if eax > 1
    mov dBest, eax
    lea xdi, MazeWays
    mov dWay, 4
    .while dWay != 0
      mov edx, sdZ
      add edx, [xdi].MAZEWAY.sdStepZ
      mov sdNextZ, edx
      mov eax, sdX
      add eax, [xdi].MAZEWAY.sdStepX
      mov sdNextX, eax
      shl edx, 6                                        ;64 = MAZE_MAX_SIZE
      add edx, eax
      movzx eax, [xsi + 2*xdx].$Obj(MazeGame).Flow
      .if eax != 0 && eax < dBest
        mov dSteps, eax
        OCall [xsi].pLevel::MazeLevel.CanWalk, sdX, sdZ, sdNextX, sdNextZ, pBody
        .if eax != FALSE
          m2m dBest, dSteps, eax
          m2m [xbx].MAZEROBOT.sdGoalX, sdNextX, eax
          m2m [xbx].MAZEROBOT.sdGoalZ, sdNextZ, eax
          mov dFound, TRUE
        .endif
      .endif
      add xdi, sizeof MAZEWAY
      dec dWay
    .endw
    .if dFound != FALSE
      OCall [xsi].pLevel::MazeLevel.DoorAt, [xbx].MAZEROBOT.sdGoalX, [xbx].MAZEROBOT.sdGoalZ
      .if xax != NULL
        OCall xsi.OpenDoor, xax
      .endif
      cvtsi2ss xmm0, [xbx].MAZEROBOT.sdGoalX
      cvtsi2ss xmm1, [xbx].MAZEROBOT.sdGoalZ
      addss xmm0, r4GmHalf
      addss xmm1, r4GmHalf
      movss r4GoalX, xmm0
      movss r4GoalZ, xmm1
      OCall xsi.WalkRobot, xbx, r4GoalX, r4GoalZ, r4Speed, bTurn
    .endif
  .endif
  mov eax, dFound
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.GiveAmmo
; Purpose:    The player gets ammunition.
; Arguments:  Arg1: TRUE = shells, FALSE = bullets.
;             Arg2: Number.
; Return:     eax = TRUE or FALSE if the player has enough of it.

Method MazeGame.GiveAmmo, uses xsi, bShells:DWORD, dCount:DWORD
  SetObject xsi
  lea xcx, [xsi].dAmmo
  mov edx, GAME_AMMO_MAX
  .if bShells != FALSE
    lea xcx, [xsi].dShells
    mov edx, GAME_SHELLS_MAX
  .endif
  xor eax, eax
  .if DWORD ptr [xcx] < edx
    mov eax, dCount
    add eax, DWORD ptr [xcx]
    .if eax > edx
      mov eax, edx
    .endif
    mov DWORD ptr [xcx], eax
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.HitPlayer
; Purpose:    The player loses health.
; Arguments:  Arg1: Damage.
; Return:     Nothing.

Method MazeGame.HitPlayer, uses xsi, sdDamage:SDWORD
  SetObject xsi
  .if [xsi].dState == GAME_PLAY
    m2m [xsi].r4Hurt, r4GmOne, eax
    cvtsi2ss xmm0, sdDamage
    mulss xmm0, [xsi].r4Threat
    cvtss2si eax, xmm0
    sub [xsi].sdHealth, eax
    .if [xsi].sdHealth <= 0
      mov [xsi].sdHealth, 0
      mov [xsi].dState, GAME_LOST
      OCall [xsi].pSound::SoundMixer.Play, SND_END, $CReal4(0.8), $CReal4(0.0), $CReal4(1.0)
    .else
      OCall [xsi].pSound::SoundMixer.Play, SND_HURT, $CReal4(0.7), $CReal4(0.0), $CReal4(1.0)
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.HitRobot
; Purpose:    A robot loses health. A destroyed one can leave ammunition.
; Arguments:  Arg1: -> MAZEROBOT.
;             Arg2: Damage.
; Return:     Nothing.

Method MazeGame.HitRobot, uses xbx xdi xsi, pRobot:POINTER, sdDamage:SDWORD
  local r4Middle[3]:REAL4, dKind:DWORD

  SetObject xsi
  mov xbx, pRobot
  .if [xbx].MAZEROBOT.dState == ROBOT_DEAD
    ExitMethod
  .endif
  GameTypeOf xdi, xbx
  m2z [xbx].MAZEROBOT.r4Lost
  mov eax, sdDamage
  sub [xbx].MAZEROBOT.sdHealth, eax
  .if [xbx].MAZEROBOT.sdHealth > 0
    invoke GameRandom, addr [xsi].dSeed
    test eax, [xdi].MAZETYPE.dPainMask
    .if ZERO?
      mov [xbx].MAZEROBOT.dState, ROBOT_PAIN
      m2m [xbx].MAZEROBOT.r4Timer, $CReal4(0.28), eax
    .elseif [xbx].MAZEROBOT.dState == ROBOT_PATROL
      mov [xbx].MAZEROBOT.dState, ROBOT_HUNT
    .endif
  .else
    mov [xbx].MAZEROBOT.dState, ROBOT_DEAD
    m2z [xbx].MAZEROBOT.r4Swing
    m2z [xbx].MAZEROBOT.r4Flash
    inc [xsi].dKills
    mov eax, [xbx].MAZEROBOT.dType
    lea xcx, GameScores
    mov eax, DWORD ptr [xcx + 4*xax]
    add [xsi].dScore, eax
    m2m r4Middle[0], [xbx].MAZEROBOT.r4X, eax
    m2m r4Middle[8], [xbx].MAZEROBOT.r4Z, eax
    movss xmm0, [xdi].MAZETYPE.r4HitTop
    mulss xmm0, $CReal4(0.58)
    addss xmm0, [xbx].MAZEROBOT.r4Y
    movss r4Middle[4], xmm0
    OCall xsi.AddEffects, addr r4Middle, PART_FIRE, 8, $CReal4(0.7), $CReal4(0.35)
    OCall xsi.AddEffects, addr r4Middle, PART_SPARK, 14, $CReal4(2.0), $CReal4(0.6) ;Number, speed and life time of the pieces
    OCall xsi.AddEffects, addr r4Middle, PART_SCRAP, 10, $CReal4(1.6), $CReal4(1.4)
    OCall xsi.PlayAt, SND_EXPLOSION, addr r4Middle, $CReal4(1.0), [xdi].MAZETYPE.r4Pitch
    .if [xbx].MAZEROBOT.dType == ROBOT_BOSS
      OCall xsi.AddEffects, addr r4Middle, PART_FIRE, 40, $CReal4(1.6), $CReal4(0.8) ;Much more of them
      OCall xsi.AddEffects, addr r4Middle, PART_SCRAP, 40, $CReal4(2.6), $CReal4(2.2)
      OCall xsi.SetMessage, $OfsCStr("The last robot is destroyed. It had the key")
    .endif

    m2m dKind, [xdi].MAZETYPE.dDrop, eax
    mov xdi, [xsi].pLevel
    mov eax, [xdi].$Obj(MazeLevel).dItemCount
    .if eax < MAZE_MAX_ITEMS && dKind != GAME_DROP_NONE
      inc [xdi].$Obj(MazeLevel).dItemCount
      shl eax, 5                                        ;sizeof MAZEITEM = 32
      lea xcx, [xdi + xax].$Obj(MazeLevel).Items
      m2m [xcx].MAZEITEM.r4X, r4Middle[0], eax
      m2m [xcx].MAZEITEM.r4Z, r4Middle[8], eax
      mov [xcx].MAZEITEM.dTaken, FALSE
      m2m [xcx].MAZEITEM.dKind, dKind, eax
      cvttss2si eax, r4Middle[8]
      cvttss2si edx, r4Middle[0]
      shl eax, 6                                        ;64 = MAZE_MAX_SIZE
      add eax, edx
      mov [xcx].MAZEITEM.dCell, eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.Init
; Purpose:    Initialize the object and build the models.
; Arguments:  Arg1: -> Owner object.
;             Arg2: -> D3Scene that owns the D3Objects.
;             Arg3: -> D3RasterCamera.
;             Arg4: -> SceneModels that gets the parts.
;             Arg5: -> MazeLevel.
;             Arg6: -> SoundMixer.
;             Arg7: -> MAZEPOSE of the player.
; Return:     Nothing.

Method MazeGame.Init, uses xbx xdi xsi, pOwner:POINTER, pTheScene:$ObjPtr(D3Scene), pTheCamera:$ObjPtr(D3RasterCamera), \
                                        pTheModels:$ObjPtr(SceneModels), \
                                        pTheLevel:$ObjPtr(MazeLevel), pTheSound:$ObjPtr(SoundMixer), pPose:POINTER
  local dPart:DWORD, dFine:DWORD, r4Size:REAL4, dColor:DWORD, dLeft:DWORD, pMemory:POINTER, Work:MODELWORK

  SetObject xsi
  ACall xsi.Init, pOwner
  m2m [xsi].pScene, pTheScene, xax
  m2m [xsi].pCamera, pTheCamera, xax
  m2m [xsi].pModels, pTheModels, xax
  m2m [xsi].pLevel, pTheLevel, xax
  m2m [xsi].pSound, pTheSound, xax
  m2m [xsi].pPlayer, pPose, xax

  xor ebx, ebx
  .while ebx < PART_COUNT
    .if ebx == PART_SPARK
      OCall [xsi].pScene::D3Scene.CreateIcoSphere, 0, $CReal4(0.011), $RGB(255, 210, 90)
    .elseif ebx == PART_FIRE
      OCall [xsi].pScene::D3Scene.CreateIcoSphere, 1, $CReal4(0.050), $RGB(255, 150, 40)
    .elseif ebx == PART_BALL
      OCall [xsi].pScene::D3Scene.CreateIcoSphere, 2, $CReal4(0.12), $RGB(255, 120, 30)
    .else
      xor eax, eax
    .endif
    mov [xsi + sizeof(POINTER)*xbx].$Obj(MazeGame).pParts, xax
    inc ebx
  .endw

  ;Models
  invoke MemZero, addr Work, sizeof Work
  invoke VirtualAlloc, NULL, MODEL_MAX_VERTS*(sizeof(MODELVERTEX) + 12) + SHAPE_MAX_FACES*sizeof(SHAPEFACE), \ ;12 = 2 triangles
                       MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
  mov pMemory, xax
  .if xax == NULL
    ExitMethod
  .endif
  mov Work.pVerts, xax
  add xax, MODEL_MAX_VERTS*sizeof(MODELVERTEX)
  mov Work.pIndices, xax
  add xax, MODEL_MAX_VERTS*12
  mov Work.pFaces, xax
  xor ebx, ebx
  .while ebx < 2*PART_COUNT
    mov dFine, TRUE
    mov eax, ebx
    .if eax >= PART_COUNT
      mov dFine, FALSE
      sub eax, PART_COUNT
    .endif
    mov dPart, eax
    mov xcx, [xsi].pModels
    m2m [xsi + 4*xbx].$Obj(MazeGame).dFirstModel, [xcx].$Obj(SceneModels).dCount, eax
    lea xdi, GameShapes
    mov dLeft, GameShapeCount
    .while dLeft != 0
      m2m r4Size, r4GmOne, eax
      m2m dColor, [xdi].MAZESHAPE.dColor, eax
      mov eax, [xdi].MAZESHAPE.dPart
      mov ecx, dPart
      .if eax != ecx
        .if ecx == PART_SHOTGUN_ITEM || ecx == PART_RAPID_ITEM ;Large copy to pick it up
          add eax, PART_SHOTGUN_ITEM - PART_SHOTGUN
          m2m r4Size, r4GmItemSize, edx
        .elseif ecx >= PART_BBODY && ecx <= PART_BGUN   ;Large copy with another color: the last robot
          add eax, PART_BBODY - PART_HBODY
          m2m r4Size, r4GmBossSize, edx
          .if dColor == $RGB(142,52,44)
            mov dColor, $RGB(92,58,140)
          .endif
        .endif
      .endif
      .if eax == ecx
        .if Work.dVerts > MODEL_FULL
          invoke ModelFinish, addr Work, [xsi].pModels
        .endif
        invoke GameAddShape, addr Work, xdi, r4Size, dColor, dFine
      .endif
      add xdi, sizeof MAZESHAPE
      dec dLeft
    .endw
    invoke ModelFinish, addr Work, [xsi].pModels
    mov xcx, [xsi].pModels
    mov eax, [xcx].$Obj(SceneModels).dCount
    sub eax, [xsi + 4*xbx].$Obj(MazeGame).dFirstModel
    mov [xsi + 4*xbx].$Obj(MazeGame).dModels, eax
    .if dPart == PART_HAND || dPart == PART_HAND2       ;The first models of the resource MODELS: right and left hand
      mov eax, dPart
      sub eax, PART_HAND
      mov [xsi + 4*xbx].$Obj(MazeGame).dFirstModel, eax
      mov [xsi + 4*xbx].$Obj(MazeGame).dModels, 1
    .endif
    inc ebx
  .endw
  invoke VirtualFree, pMemory, 0, MEM_RELEASE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.KeepWeapons
; Purpose:    The next level starts with the weapons and the ammunition of this one.
; Arguments:  None.
; Return:     Nothing.

Method MazeGame.KeepWeapons, uses xsi
  SetObject xsi
  mov eax, [xsi].dAmmo
  .if eax < GAME_AMMO_START
    mov eax, GAME_AMMO_START
  .endif
  mov [xsi].dStartAmmo, eax
  m2m [xsi].dStartShells, [xsi].dShells, eax
  m2m [xsi].dStartWeapons, [xsi].dWeapons, eax
  m2m [xsi].dStartWeapon, [xsi].dWeapon, eax
  m2m [xsi].dStartScore, [xsi].dScore, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.MakeFlow
; Purpose:    Calculate the number of steps from every cell to the player. Locked doors stop the way.
; Arguments:  None.
; Return:     Nothing.
; Note:       Only done if the player has reached another cell or dFlowCell = -1.

Method MazeGame.MakeFlow, uses xbx xdi xsi
  local dRead:DWORD, dWrite:DWORD, dCell:DWORD, dWay:DWORD, dSteps:DWORD, dNext:DWORD, sdX:SDWORD, sdZ:SDWORD
  local sdFromX:SDWORD, sdFromZ:SDWORD

  SetObject xsi
  mov xax, [xsi].pPlayer
  cvttss2si ecx, [xax].MAZEPOSE.r4X
  cvttss2si edx, [xax].MAZEPOSE.r4Z
  shl edx, 6                                            ;MAZE_MAX_SIZE = 64
  add edx, ecx
  .if edx != [xsi].dFlowCell
    mov [xsi].dFlowCell, edx
    mov dCell, edx
    invoke MemZero, addr [xsi].Flow, sizeof(WORD)*MAZE_MAX_SIZE*MAZE_MAX_SIZE
    mov edx, dCell
    mov eax, edx
    shl eax, 4                                          ;sizeof MAZECELL = 16
    mov xcx, [xsi].pLevel
    add xax, [xcx].$Obj(MazeLevel).pCells
    .if [xax].MAZECELL.bSolid != 0                      ;Never leave the level
      ExitMethod
    .endif
    mov [xsi + 2*xdx].$Obj(MazeGame).Flow, 1
    mov [xsi].Queue[0], dx
    mov dRead, 0
    mov dWrite, 1
    .while TRUE
      mov eax, dRead
      .break .if eax >= dWrite
      inc dRead
      movzx edx, [xsi + 2*xax].$Obj(MazeGame).Queue
      mov dCell, edx
      movzx eax, [xsi + 2*xdx].$Obj(MazeGame).Flow
      inc eax
      mov dSteps, eax
      lea xdi, MazeWays
      mov dWay, 4
      .while dWay != 0
        mov eax, [xdi].MAZEWAY.sdStepZ
        shl eax, 6                                      ;64 = MAZE_MAX_SIZE
        add eax, [xdi].MAZEWAY.sdStepX
        add eax, dCell                                  ;The border of the level is closed
        mov dNext, eax
        mov ebx, eax
        shl ebx, 4                                      ;sizeof MAZECELL = 16
        mov xcx, [xsi].pLevel
        add xbx, [xcx].$Obj(MazeLevel).pCells
        .if [xbx].MAZECELL.bSolid == 0 && [xsi + 2*xax].$Obj(MazeGame).Flow == 0
          mov ecx, 1
          .if [xbx].MAZECELL.bShut & SHUT_DOOR
            mov ecx, eax
            and ecx, MAZE_MAX_SIZE - 1
            shr eax, 6                                  ;64 = MAZE_MAX_SIZE
            mov sdX, ecx
            mov sdZ, eax
            OCall [xsi].pLevel::MazeLevel.DoorAt, sdX, sdZ
            xor ecx, ecx
            .if xax != NULL && [xax].MAZEDOOR.dLocked == FALSE
              inc ecx
            .endif
          .endif
          .if ecx != 0                                  ;The robots go from there to here
            mov eax, dNext
            mov ecx, eax
            and eax, MAZE_MAX_SIZE - 1
            shr ecx, 6                                  ;64 = MAZE_MAX_SIZE
            mov sdX, eax
            mov sdZ, ecx
            mov eax, dCell
            mov ecx, eax
            and eax, MAZE_MAX_SIZE - 1
            shr ecx, 6                                  ;64 = MAZE_MAX_SIZE
            mov sdFromX, eax
            mov sdFromZ, ecx
            OCall [xsi].pLevel::MazeLevel.CanWalk, sdX, sdZ, sdFromX, sdFromZ, offset PlayerBody
            mov ecx, eax
          .endif
          .if ecx != 0
            mov eax, dNext
            mov ecx, dSteps
            mov [xsi + 2*xax].$Obj(MazeGame).Flow, cx
            mov edx, dWrite
            mov [xsi + 2*xdx].$Obj(MazeGame).Queue, ax
            inc dWrite
          .endif
        .endif
        add xdi, sizeof MAZEWAY
        dec dWay
      .endw
    .endw
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.MakeNoise
; Purpose:    The robots near to the player hear a shot.
; Arguments:  None.
; Return:     Nothing.

Method MazeGame.MakeNoise, uses xbx xdi xsi
  SetObject xsi
  OCall xsi.MakeFlow
  lea xbx, [xsi].Robots
  mov xax, [xsi].pLevel
  mov edi, [xax].$Obj(MazeLevel).dRobotCount
  .while edi != 0
    .if [xbx].MAZEROBOT.dState == ROBOT_PATROL
      cvttss2si ecx, [xbx].MAZEROBOT.r4X
      cvttss2si edx, [xbx].MAZEROBOT.r4Z
      shl edx, 6                                        ;64 = MAZE_MAX_SIZE
      add edx, ecx
      movzx eax, [xsi + 2*xdx].$Obj(MazeGame).Flow
      .if eax != 0 && eax <= GAME_NOISE_STEPS + 1
        mov [xbx].MAZEROBOT.dState, ROBOT_HUNT
        m2z [xbx].MAZEROBOT.r4Lost
        m2m [xbx].MAZEROBOT.r4Reload, $CReal4(0.6), eax
      .endif
    .endif
    add xbx, sizeof MAZEROBOT
    dec edi
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.NextWeapon
; Purpose:    Take the next weapon that the player has.
; Arguments:  Arg1: 1 = next, WEAPON_COUNT - 1 = previous.
; Return:     Nothing.

Method MazeGame.NextWeapon, uses xbx xsi, dStep:DWORD
  SetObject xsi
  mov ebx, [xsi].dWeapon
  .while TRUE
    add ebx, dStep
    .if ebx >= WEAPON_COUNT
      sub ebx, WEAPON_COUNT
    .endif
    bt [xsi].dWeapons, ebx                              ;The current weapon ends the loop
    .break .if CARRY?
  .endw
  OCall xsi.SelectWeapon, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.OpenDoor
; Purpose:    Open a door or keep it open. Locked doors stay closed.
; Arguments:  Arg1: -> MAZEDOOR.
; Return:     Nothing.

Method MazeGame.OpenDoor, uses xbx xsi, pDoor:POINTER
  local r4Place[3]:REAL4

  SetObject xsi
  mov xbx, pDoor
  .if [xbx].MAZEDOOR.dLocked == FALSE
    m2m [xbx].MAZEDOOR.r4Timer, r4GmDoorTime, eax
    .if [xbx].MAZEDOOR.dState == DOOR_CLOSED || [xbx].MAZEDOOR.dState == DOOR_CLOSING
      cvtsi2ss xmm0, [xbx].MAZEDOOR.sdX
      cvtsi2ss xmm1, [xbx].MAZEDOOR.sdZ
      addss xmm0, r4GmHalf
      addss xmm1, r4GmHalf
      movss r4Place[0], xmm0
      movss r4Place[8], xmm1
      m2m r4Place[4], r4GmHalf, eax
      OCall xsi.PlayAt, SND_DOOR, addr r4Place, $CReal4(0.8), $CReal4(1.0)
      OCall [xsi].pLevel::MazeLevel.SetDoorState, xbx, DOOR_OPENING
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.PlayAt
; Purpose:    Play a sound at a place of the maze.
; Arguments:  Arg1: SND_xxx.
;             Arg2: -> Position, 3 x REAL4.
;             Arg3: Volume at a short distance.
;             Arg4: Pitch.
; Return:     Nothing.

Method MazeGame.PlayAt, uses xsi, dSound:DWORD, pPlace:POINTER, r4Volume:REAL4, r4Pitch:REAL4
  local r4Dx:REAL4, r4Dz:REAL4, r4Dist:REAL4, r4Pan:REAL4

  SetObject xsi
  mov xax, [xsi].pPlayer
  mov xcx, pPlace
  fld REAL4 ptr [xcx]
  fsub [xax].MAZEPOSE.r4X
  fst r4Dx
  fmul st(0), st(0)
  fld REAL4 ptr [xcx + 8]
  fsub [xax].MAZEPOSE.r4Z
  fst r4Dz
  fmul st(0), st(0)
  faddp st(1), st(0)
  fsqrt
  fstp r4Dist
  ;Part to the right: dx*cos(Yaw) - dz*sin(Yaw)
  fld [xax].MAZEPOSE.r4Yaw
  fsincos
  fmul r4Dx
  fxch st(1)
  fmul r4Dz
  fsubp st(1), st(0)
  fmul $CReal4(0.8)
  fld r4Dist
  fadd $CReal4(0.6)
  fdivp st(1), st(0)
  fstp r4Pan
  ;Volume*4/(4 + Distance^2/3)
  fld r4Dist
  fmul r4Dist
  fmul $CReal4(0.3333)
  fadd $CReal4(4.0)
  fdivr $CReal4(4.0)
  fmul r4Volume
  fstp r4Volume
  IfNotLess r4Volume, $CReal4(0.01)
    OCall [xsi].pSound::SoundMixer.Play, dSound, r4Volume, r4Pan, r4Pitch
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.PrepareLight
; Purpose:    Collect the moving lights and the shadows of the next picture. Must be called before the
;             level is drawn.
; Arguments:  None.
; Return:     Nothing.

Method MazeGame.PrepareLight, uses xbx xdi xsi
  local dLeft:DWORD, dFires:DWORD, Point:D3Vector, r4Radius:REAL4, r4Tall:REAL4, r4Strength:REAL4

  SetObject xsi
  mov xdi, [xsi].pLevel
  mov [xdi].$Obj(MazeLevel).dGlowCount, 0
  mov [xdi].$Obj(MazeLevel).dCasterCount, 0

  lea xbx, [xsi].Balls
  mov dLeft, GAME_MAX_BALLS
  .while dLeft != 0
    .if [xbx].MAZEBALL.r4Life != 0
      invoke MazeAddGlow, xdi, xbx, $CReal4(4.0), 00FF7828h, $CReal4(1.5)
    .endif
    add xbx, sizeof MAZEBALL
    dec dLeft
  .endw
  ;The flames of an explosion are close together: a few of them are enough
  lea xbx, [xsi].Effects
  mov dLeft, GAME_MAX_EFFECTS
  mov dFires, 0
  .while dLeft != 0 && dFires < 3
    .if [xbx].MAZEEFFECT.r4Life != 0 && [xbx].MAZEEFFECT.dPart == PART_FIRE
      movss xmm0, [xbx].MAZEEFFECT.r4Life
      minss xmm0, r4GmHalf
      mulss xmm0, $CReal4(2.4)                          ;It fades away
      movss r4Strength, xmm0
      invoke MazeAddGlow, xdi, xbx, $CReal4(4.5), 00FF9A40h, r4Strength
      inc dFires
    .endif
    add xbx, sizeof MAZEEFFECT
    dec dLeft
  .endw

  ;Robots: fire of their guns and shadows. dSeen: the picture before this one
  lea xbx, [xsi].Robots
  m2m dLeft, [xdi].$Obj(MazeLevel).dRobotCount, eax
  .while dLeft != 0
    .if [xbx].MAZEROBOT.r4Flash != 0
      fld [xbx].MAZEROBOT.r4Yaw
      fsincos
      fmul $CReal4(0.7)                                 ;Ahead of the robot
      fadd [xbx].MAZEROBOT.r4Z
      fstp Point.r4Z
      fmul $CReal4(0.7)
      fadd [xbx].MAZEROBOT.r4X
      fstp Point.r4X
      fld [xbx].MAZEROBOT.r4Y
      fadd r4GmHalf
      fstp Point.r4Y
      invoke MazeAddGlow, xdi, addr Point, $CReal4(4.5), 00FFC070h, $CReal4(0.75)
    .endif
    GameTypeOf xcx, xbx
    m2m r4Radius, [xcx].MAZETYPE.r4Radius, eax
    m2m r4Tall, [xcx].MAZETYPE.r4HitTop, eax
    invoke GameShadow, xsi, xbx, r4Radius, r4Tall, $CReal4(0.72)
    add xbx, sizeof MAZEROBOT
    dec dLeft
  .endw

  lea xbx, [xdi].$Obj(MazeLevel).Items
  m2m dLeft, [xdi].$Obj(MazeLevel).dItemCount, eax
  .while dLeft != 0
    .if [xbx].MAZEITEM.dTaken == FALSE
      m2m Point.r4X, [xbx].MAZEITEM.r4X, eax
      m2m Point.r4Z, [xbx].MAZEITEM.r4Z, eax
      m2z Point.r4Y
      invoke MazeFloorAt, xdi, addr Point, TRUE
      movss Point.r4Y, xmm0
      invoke GameShadow, xsi, addr Point, $CReal4(0.17), $CReal4(0.20), $CReal4(0.5)
    .endif
    add xbx, sizeof MAZEITEM
    dec dLeft
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.Restart
; Purpose:    Start the level again. MazeLevel.Restart must be called before.
; Arguments:  None.
; Return:     Nothing.

Method MazeGame.Restart, uses xbx xdi xsi
  local pSpawn:POINTER

  SetObject xsi
  mov [xsi].sdHealth, 100                               ;Full health
  m2m [xsi].dAmmo, [xsi].dStartAmmo, eax
  m2m [xsi].dShells, [xsi].dStartShells, eax
  m2m [xsi].dWeapons, [xsi].dStartWeapons, eax
  m2m [xsi].dWeapon, [xsi].dStartWeapon, eax
  m2m [xsi].dScore, [xsi].dStartScore, eax
  mov [xsi].dState, GAME_PLAY
  xor eax, eax
  mov [xsi].dKills, eax
  mov [xsi].dShots, eax
  mov [xsi].dHits, eax
  mov [xsi].bKey, eax
  mov [xsi].r4Clock, eax
  mov [xsi].r4EndTime, eax
  mov [xsi].r4Hurt, eax
  mov [xsi].r4Glow, eax
  mov [xsi].r4Reload, eax
  mov [xsi].r4Recoil, eax
  mov [xsi].r4Flash, eax
  mov [xsi].r4Message, eax
  mov [xsi].r4Switch, eax
  mov [xsi].dFlowCell, -1
  invoke MemZero, addr [xsi].Robots, MAZE_MAX_ROBOTS*sizeof MAZEROBOT
  invoke MemZero, addr [xsi].Effects, GAME_MAX_EFFECTS*sizeof MAZEEFFECT
  invoke MemZero, addr [xsi].Balls, GAME_MAX_BALLS*sizeof MAZEBALL

  mov xax, [xsi].pLevel
  mov edi, [xax].$Obj(MazeLevel).dRobotCount
  lea xcx, [xax].$Obj(MazeLevel).Spawns
  lea xbx, [xsi].Robots
  .while edi != 0
    m2m [xbx].MAZEROBOT.r4X, [xcx].MAZESPAWN.r4X, eax
    m2m [xbx].MAZEROBOT.r4Z, [xcx].MAZESPAWN.r4Z, eax
    cvttss2si eax, [xbx].MAZEROBOT.r4X
    mov [xbx].MAZEROBOT.sdGoalX, eax
    cvttss2si eax, [xbx].MAZEROBOT.r4Z
    mov [xbx].MAZEROBOT.sdGoalZ, eax
    m2m [xbx].MAZEROBOT.dType, [xcx].MAZESPAWN.dType, eax
    GameTypeOf xax, xbx
    m2m [xbx].MAZEROBOT.sdHealth, [xax].MAZETYPE.sdHealth, edx
    mov eax, edi
    and eax, 3
    mov [xbx].MAZEROBOT.dDirection, eax
    cvtsi2ss xmm0, eax
    mulss xmm0, $CReal4(1.5707963)
    movss [xbx].MAZEROBOT.r4Yaw, xmm0
    m2m [xbx].MAZEROBOT.r4Side, r4GmOne, eax
    mov pSpawn, xcx
    invoke MazeFloorAt, [xsi].pLevel, xbx, FALSE
    movss [xbx].MAZEROBOT.r4Y, xmm0
    mov xcx, pSpawn
    add xcx, sizeof MAZESPAWN
    add xbx, sizeof MAZEROBOT
    dec edi
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.RobotShot
; Purpose:    A robot shoots at the player. The chance is better near to it and if the player stands.
; Arguments:  Arg1: -> MAZEROBOT.
; Return:     Nothing.

Method MazeGame.RobotShot, uses xbx xdi xsi, pRobot:POINTER
  local r4Chance:REAL4, sdDamage:SDWORD, r4Dist:REAL4, r4Limit:REAL4, pType:POINTER

  SetObject xsi
  mov xbx, pRobot
  GameTypeOf xax, xbx
  mov pType, xax
  .if [xbx].MAZEROBOT.dBall != FALSE
    OCall xsi.ThrowBall, xbx
    ExitMethod
  .endif
  m2m [xbx].MAZEROBOT.r4Flash, $CReal4(0.09), ecx
  OCall xsi.PlayAt, [xax].MAZETYPE.dSound, xbx, $CReal4(0.9), $CReal4(1.0)
  mov xdi, [xsi].pPlayer
  invoke GameSees, [xsi].pLevel, xbx, xdi
  .if eax != FALSE
    fld [xbx].MAZEROBOT.r4X
    fsub [xdi].MAZEPOSE.r4X
    fmul st(0), st(0)
    fld [xbx].MAZEROBOT.r4Z
    fsub [xdi].MAZEPOSE.r4Z
    fmul st(0), st(0)
    faddp st(1), st(0)
    fsqrt
    fst r4Dist
    mov xax, pType
    fmul [xax].MAZETYPE.r4ChanceFall
    fsubr [xax].MAZETYPE.r4Chance
    fld [xsi].r4PlayerSpeed
    fmul $CReal4(0.07)
    fsubp st(1), st(0)
    fstp r4Chance
    fld [xax].MAZETYPE.r4Range                          ;It may be out of reach now
    fadd $CReal4(0.35)
    fstp r4Limit
    IfNotLess r4Dist, r4Limit
      ExitMethod
    .endif
    invoke GameRandom, addr [xsi].dSeed
    comiss xmm0, r4Chance
    .if CARRY?
      invoke GameRandom, addr [xsi].dSeed
      mov xcx, pType
      and eax, [xcx].MAZETYPE.dDamageMask
      add eax, [xcx].MAZETYPE.dDamage
      mov sdDamage, eax
      OCall xsi.HitPlayer, sdDamage
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.SelectWeapon
; Purpose:    Take a weapon, if the player has it.
; Arguments:  Arg1: WEAPON_xxx.
; Return:     Nothing.

Method MazeGame.SelectWeapon, uses xsi, dNumber:DWORD
  SetObject xsi
  mov eax, dNumber
  .if [xsi].dState == GAME_PLAY && eax < WEAPON_COUNT && eax != [xsi].dWeapon
    bt [xsi].dWeapons, eax
    .if CARRY?
      mov [xsi].dWeapon, eax
      m2m [xsi].r4Switch, r4GmOne, eax
      m2m [xsi].r4Reload, $CReal4(0.25), eax
      m2z [xsi].r4Recoil
      m2z [xsi].r4Flash
      OCall [xsi].pSound::SoundMixer.Play, SND_SWITCH, $CReal4(0.5), $CReal4(0.0), $CReal4(1.0)
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.SetMessage
; Purpose:    Show a short text.
; Arguments:  Arg1: -> Text.
; Return:     Nothing.

Method MazeGame.SetMessage, uses xsi, pText:POINTER
  SetObject xsi
  m2m [xsi].pMessage, pText, xax
  m2m [xsi].r4Message, $CReal4(2.5), eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.SetStart
; Purpose:    Set the weapons and the danger for the start of a level.
; Arguments:  Arg1: Number of the level, 1..
; Return:     Nothing.

Method MazeGame.SetStart, uses xsi, dNumber:DWORD
  SetObject xsi
  mov [xsi].dStartAmmo, GAME_AMMO_START
  mov [xsi].dStartScore, 0
  mov [xsi].dStartShells, 0
  mov [xsi].dStartWeapons, 1 shl WEAPON_PISTOL
  mov [xsi].dStartWeapon, WEAPON_PISTOL
  .if dNumber >= 2
    mov [xsi].dStartShells, 14                          ;The later levels begin with more, also without a level before
    mov [xsi].dStartWeapons, (1 shl WEAPON_PISTOL) or (1 shl WEAPON_SHOTGUN)
    mov [xsi].dStartWeapon, WEAPON_SHOTGUN
  .endif
  .if dNumber >= 3
    mov [xsi].dStartAmmo, 90
    mov [xsi].dStartShells, 20
    mov [xsi].dStartWeapons, (1 shl WEAPON_PISTOL) or (1 shl WEAPON_SHOTGUN) or (1 shl WEAPON_RAPID)
    mov [xsi].dStartWeapon, WEAPON_RAPID
  .endif
  .if dNumber >= 4
    mov [xsi].dStartAmmo, 160
    mov [xsi].dStartShells, 30
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.TakeItems
; Purpose:    Pick up the items next to the player.
; Arguments:  None.
; Return:     Nothing.

Method MazeGame.TakeItems, uses xbx xdi xsi
  local dSound:DWORD, dLeft:DWORD, pText:POINTER, dNew:DWORD

  SetObject xsi
  mov xdi, [xsi].pLevel
  lea xbx, [xdi].$Obj(MazeLevel).Items
  m2m dLeft, [xdi].$Obj(MazeLevel).dItemCount, eax
  .while dLeft != 0
    .if [xbx].MAZEITEM.dTaken == FALSE
      mov xax, [xsi].pPlayer
      movss xmm0, [xbx].MAZEITEM.r4X
      movss xmm1, [xbx].MAZEITEM.r4Z
      subss xmm0, [xax].MAZEPOSE.r4X
      subss xmm1, [xax].MAZEPOSE.r4Z
      mulss xmm0, xmm0
      mulss xmm1, xmm1
      addss xmm0, xmm1
      comiss xmm0, $CReal4(0.2)
      .if CARRY?
        m2z pText
        mov dSound, SND_ITEM
        mov eax, [xbx].MAZEITEM.dKind
        .if eax == ITEM_CRYSTAL
          inc [xdi].$Obj(MazeLevel).dCrystalsTaken
          add [xsi].dScore, SCORE_CRYSTAL
          c2m pText, $OfsCStr("Crystal"), xax
        .elseif eax == ITEM_MEDKIT
          .if [xsi].sdHealth < 100                      ;Full health
            add [xsi].sdHealth, GAME_MEDKIT
            .if [xsi].sdHealth > 100
              mov [xsi].sdHealth, 100
            .endif
            c2m pText, $OfsCStr("Medkit"), xax
          .endif
        .elseif eax == ITEM_AMMO
          OCall xsi.GiveAmmo, FALSE, GAME_AMMO_BOX
          .if eax != FALSE
            c2m pText, $OfsCStr("Ammunition"), xax
          .endif
        .elseif eax == ITEM_SHELLS
          OCall xsi.GiveAmmo, TRUE, GAME_SHELL_BOX
          .if eax != FALSE
            c2m pText, $OfsCStr("Shells"), xax
          .endif
        .elseif eax == ITEM_SHOTGUN || eax == ITEM_RAPID
          mov dSound, SND_WEAPON
          sub eax, ITEM_SHOTGUN - WEAPON_SHOTGUN
          mov dNew, eax
          .if eax == WEAPON_SHOTGUN
            OCall xsi.GiveAmmo, TRUE, 10                ;A new weapon is not empty
            c2m pText, $OfsCStr("Shotgun (key 2)"), xax
          .else
            OCall xsi.GiveAmmo, FALSE, 40               ;A new weapon is not empty
            c2m pText, $OfsCStr("Rapid gun (key 3)"), xax
          .endif
          mov eax, dNew
          bts [xsi].dWeapons, eax
          .if !CARRY?
            OCall xsi.SelectWeapon, dNew
          .endif
        .else
          mov [xsi].bKey, TRUE
          mov dSound, SND_KEY
          c2m pText, $OfsCStr("You have the key"), xax
        .endif
        .if pText != NULL                               ;NULL: not needed now, it stays there
          mov [xbx].MAZEITEM.dTaken, TRUE
          m2m [xsi].r4Glow, r4GmOne, eax
          OCall xsi.SetMessage, pText
          OCall [xsi].pSound::SoundMixer.Play, dSound, $CReal4(0.6), $CReal4(0.0), $CReal4(1.0)
        .endif
      .endif
    .endif
    add xbx, sizeof MAZEITEM
    dec dLeft
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.ThrowBall
; Purpose:    The last robot throws a fire ball to the place where the player is now.
; Arguments:  Arg1: -> MAZEROBOT.
; Return:     Nothing.

Method MazeGame.ThrowBall, uses xbx xdi xsi, pRobot:POINTER
  local dLeft:DWORD, r4From[3]:REAL4, r4Place[3]:REAL4

  SetObject xsi
  mov xdi, pRobot
  lea xbx, [xsi].Balls
  mov dLeft, GAME_MAX_BALLS
  .while dLeft != 0
    .if [xbx].MAZEBALL.r4Life == 0
      ;From the right or the left shoulder
      m2m r4Place[0], $CReal4(0.43), eax
      test [xdi].MAZEROBOT.dBurst, 1
      .if !ZERO?
        m2m r4Place[0], $CReal4(-0.43), eax             ;Shoulders: 0.43 cells beside the middle
      .endif
      m2m r4Place[4], $CReal4(1.58), eax
      m2m r4Place[8], $CReal4(0.20), eax
      invoke GamePlace, addr r4From, xdi, addr r4Place, $CReal4(0.0), [xdi].MAZEROBOT.r4Yaw
      m2m [xbx].MAZEBALL.r4X, r4From[0], eax
      m2m [xbx].MAZEBALL.r4Y, r4From[4], eax
      m2m [xbx].MAZEBALL.r4Z, r4From[8], eax
      m2m [xbx].MAZEBALL.r4Life, $CReal4(7.0), eax      ;Longest flight [s]
      m2z [xbx].MAZEBALL.r4Smoke
      mov xcx, [xsi].pPlayer
      movss xmm0, [xcx].MAZEPOSE.r4X
      movss xmm1, [xcx].MAZEPOSE.r4Y
      movss xmm2, [xcx].MAZEPOSE.r4Z
      subss xmm0, r4From[0]
      subss xmm1, r4From[4]
      subss xmm2, r4From[8]
      movss xmm3, xmm0
      mulss xmm3, xmm3
      movss xmm4, xmm1
      mulss xmm4, xmm4
      addss xmm3, xmm4
      movss xmm4, xmm2
      mulss xmm4, xmm4
      addss xmm3, xmm4
      sqrtss xmm3, xmm3
      maxss xmm3, $CReal4(0.1)
      movss xmm4, r4GmBallSpeed
      divss xmm4, xmm3
      mulss xmm0, xmm4
      mulss xmm1, xmm4
      mulss xmm2, xmm4
      movss [xbx].MAZEBALL.r4VX, xmm0
      movss [xbx].MAZEBALL.r4VY, xmm1
      movss [xbx].MAZEBALL.r4VZ, xmm2
      OCall xsi.PlayAt, SND_BALL, xdi, $CReal4(1.0), $CReal4(1.0)
      .break
    .endif
    add xbx, sizeof MAZEBALL
    dec dLeft
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.TurnRobot
; Purpose:    Turn a robot to a point.
; Arguments:  Arg1: -> MAZEROBOT.
;             Arg2: X of the point.
;             Arg3: Z of the point.
; Return:     eax = TRUE if it already looks nearly there.

Method MazeGame.TurnRobot, uses xbx xsi, pRobot:POINTER, r4X:REAL4, r4Z:REAL4
  local r4Diff:REAL4, r4Limit:REAL4

  SetObject xsi
  mov xbx, pRobot
  fld r4GmTwoPi
  fld r4X
  fsub [xbx].MAZEROBOT.r4X
  fld r4Z
  fsub [xbx].MAZEROBOT.r4Z
  fpatan                                                ;atan(dx/dz)
  fsub [xbx].MAZEROBOT.r4Yaw
  fprem1                                                ;-Pi..Pi
  fstp r4Diff
  fstp st(0)
  movss xmm0, [xsi].r4Time
  mulss xmm0, r4GmTurnSpeed
  xorps xmm1, xmm1
  subss xmm1, xmm0
  minss xmm0, r4Diff
  maxss xmm0, xmm1
  addss xmm0, [xbx].MAZEROBOT.r4Yaw
  movss [xbx].MAZEROBOT.r4Yaw, xmm0
  movss xmm0, r4Diff
  movss xmm1, r4GmAbsMask
  andps xmm0, xmm1
  xor eax, eax
  comiss xmm0, $CReal4(0.8)
  .if CARRY?
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.Update
; Purpose:    Advance the game.
; Arguments:  Arg1: Time step [s].
;             Arg2: TRUE = the trigger is pulled.
; Return:     Nothing.

Method MazeGame.Update, uses xbx xdi xsi, r4Step:REAL4, bTrigger:DWORD
  local dLeft:DWORD, sdX:SDWORD, sdZ:SDWORD

  SetObject xsi
  m2m [xsi].r4Time, r4Step, eax
  FadeDown [xsi].r4Reload, r4Step, r4GmOne
  FadeDown [xsi].r4Flash, r4Step, r4GmOne
  FadeDown [xsi].r4Recoil, r4Step, $CReal4(5.0)         ;5, 4: speed [1/s]
  FadeDown [xsi].r4Switch, r4Step, $CReal4(4.0)
  FadeDown [xsi].r4Hurt, r4Step, $CReal4(2.2)
  FadeDown [xsi].r4Glow, r4Step, $CReal4(4.0)
  FadeDown [xsi].r4Message, r4Step, r4GmOne
  OCall xsi.UpdateDoors
  OCall xsi.UpdateEffects
  OCall xsi.UpdateBalls
  .if [xsi].dState != GAME_PLAY
    fld [xsi].r4EndTime
    fadd r4Step
    fstp [xsi].r4EndTime
    ExitMethod
  .endif
  fld [xsi].r4Clock
  fadd r4Step
  fstp [xsi].r4Clock
  .if bTrigger != FALSE
    OCall xsi.Fire
  .endif
  OCall xsi.TakeItems
  OCall xsi.MakeFlow
  lea xbx, [xsi].Robots
  mov xax, [xsi].pLevel
  m2m dLeft, [xax].$Obj(MazeLevel).dRobotCount, ecx
  .while dLeft != 0
    OCall xsi.UpdateRobot, xbx
    add xbx, sizeof MAZEROBOT
    dec dLeft
  .endw

  ;Exit
  mov xdi, [xsi].pPlayer
  cvttss2si eax, [xdi].MAZEPOSE.r4X
  cvttss2si ecx, [xdi].MAZEPOSE.r4Z
  shl ecx, 6                                            ;64 = MAZE_MAX_SIZE
  add ecx, eax
  shl ecx, 4
  mov xax, [xsi].pLevel
  add xcx, [xax].$Obj(MazeLevel).pCells
  .if [xcx].MAZECELL.bFloorTex == TEX_EXIT && [xsi].dState == GAME_PLAY
    mov [xsi].dState, GAME_WON
    cvttss2si ecx, [xsi].r4Clock                        ;Two points less for each second
    add ecx, ecx
    mov eax, SCORE_TIME
    sub eax, ecx
    .if CARRY?
      xor eax, eax
    .endif
    mov [xsi].dTimeBonus, eax
    add [xsi].dScore, eax
    OCall [xsi].pSound::SoundMixer.Play, SND_EXIT, $CReal4(0.7), $CReal4(0.0), $CReal4(1.0)
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.UpdateBalls
; Purpose:    Move the fire balls. They burst at a wall or at the player.
; Arguments:  None.
; Return:     Nothing.

Method MazeGame.UpdateBalls, uses xbx xdi xsi
  local r4Step:REAL4, dPart:DWORD, dHit:DWORD

  SetObject xsi
  fld [xsi].r4Time                                      ;At most 0.05 s: 0.09 cells per part
  fmul r4GmHalf
  fstp r4Step
  lea xbx, [xsi].Balls
  mov edi, GAME_MAX_BALLS
  .while edi != 0
    mov dPart, 0
    .while dPart < 2 && [xbx].MAZEBALL.r4Life != 0
      FadeDown [xbx].MAZEBALL.r4Life, r4Step, r4GmOne
      movss xmm3, r4Step
      for Item, <X, Y, Z>
        movss xmm0, [xbx].MAZEBALL.r4V&Item
        mulss xmm0, xmm3
        addss xmm0, [xbx].MAZEBALL.r4&Item
        movss [xbx].MAZEBALL.r4&Item, xmm0
      endm
      invoke MazeShotStops, [xsi].pLevel, xbx
      mov dHit, eax
      mov xcx, [xsi].pPlayer
      xorps xmm0, xmm0
      for Item, <r4X, r4Y, r4Z>
        movss xmm1, [xbx].MAZEBALL.Item
        subss xmm1, [xcx].MAZEPOSE.Item
        mulss xmm1, xmm1
        addss xmm0, xmm1
      endm
      comiss xmm0, $CReal4(0.12)
      .if CARRY?
        mov dHit, TRUE
      .endif
      .if dHit != FALSE
        ;Back in front of the wall
        movss xmm3, r4Step
        for Item, <X, Y, Z>
          movss xmm0, [xbx].MAZEBALL.r4&Item
          movss xmm1, [xbx].MAZEBALL.r4V&Item
          mulss xmm1, xmm3
          subss xmm0, xmm1
          movss [xbx].MAZEBALL.r4&Item, xmm0
        endm
        OCall xsi.BallFires, xbx
      .endif
      inc dPart
    .endw
    .if [xbx].MAZEBALL.r4Life != 0
      FadeDown [xbx].MAZEBALL.r4Smoke, [xsi].r4Time, r4GmOne
      .if [xbx].MAZEBALL.r4Smoke == 0
        m2m [xbx].MAZEBALL.r4Smoke, $CReal4(0.05), eax
        OCall xsi.AddEffects, xbx, PART_SPARK, 1, $CReal4(0.3), $CReal4(0.35)
      .endif
    .endif
    add xbx, sizeof MAZEBALL
    dec edi
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.UpdateDoors
; Purpose:    Move the doors. A door never closes on a body.
; Arguments:  None.
; Return:     Nothing.

Method MazeGame.UpdateDoors, uses xbx xdi xsi
  local dLeft:DWORD, dBodies:DWORD, dBlocked:DWORD, pBody:POINTER, dNewState:DWORD

  SetObject xsi
  mov xdi, [xsi].pLevel
  lea xbx, [xdi].$Obj(MazeLevel).Doors
  m2m dLeft, [xdi].$Obj(MazeLevel).dDoorCount, eax
  .while dLeft != 0
    .if [xbx].MAZEDOOR.dState != DOOR_CLOSED
      ;Is the player or a robot in the cell of the door?
      mov dBlocked, FALSE
      m2m pBody, [xsi].pPlayer, xax
      mov dBodies, 0
      .while TRUE
        mov xax, pBody
        cvtsi2ss xmm2, [xbx].MAZEDOOR.sdX
        cvtsi2ss xmm3, [xbx].MAZEDOOR.sdZ
        addss xmm2, r4GmHalf
        addss xmm3, r4GmHalf
        subss xmm2, REAL4 ptr [xax]
        subss xmm3, REAL4 ptr [xax + 8]
        movss xmm1, r4GmAbsMask
        andps xmm2, xmm1
        andps xmm3, xmm1
        maxss xmm2, xmm3
        movss xmm1, $CReal4(0.71)
        .if dBodies != 0
          movss xmm1, $CReal4(0.76)
        .endif
        comiss xmm2, xmm1
        .if CARRY?
          mov dBlocked, TRUE
        .endif
        mov eax, dBodies
        .break .if eax >= [xdi].$Obj(MazeLevel).dRobotCount
        imul eax, eax, sizeof MAZEROBOT
        lea xax, [xsi + xax].Robots
        mov pBody, xax
        inc dBodies
      .endw

      mov eax, [xbx].MAZEDOOR.dState
      .if eax == DOOR_OPENING
        fld [xsi].r4Time
        fmul r4GmDoorSpeed
        fadd [xbx].MAZEDOOR.r4Open
        fstp [xbx].MAZEDOOR.r4Open
        mov dNewState, DOOR_OPENING
        IfNotLess [xbx].MAZEDOOR.r4Open, r4GmOne
          m2m [xbx].MAZEDOOR.r4Open, r4GmOne, eax
          mov dNewState, DOOR_OPEN
        .endif
        OCall xdi::MazeLevel.SetDoorState, xbx, dNewState
      .elseif eax == DOOR_OPEN
        FadeDown [xbx].MAZEDOOR.r4Timer, [xsi].r4Time, r4GmOne
        .if [xbx].MAZEDOOR.r4Timer == 0 && dBlocked == FALSE && [xbx].MAZEDOOR.dLockType < LOCK_SECRET
          OCall xdi::MazeLevel.SetDoorState, xbx, DOOR_CLOSING
        .endif
      .elseif dBlocked != FALSE
        OCall xsi.OpenDoor, xbx
      .else
        FadeDown [xbx].MAZEDOOR.r4Open, [xsi].r4Time, r4GmDoorSpeed
        mov dNewState, DOOR_CLOSING
        .if [xbx].MAZEDOOR.r4Open == 0
          mov dNewState, DOOR_CLOSED
        .endif
        OCall xdi::MazeLevel.SetDoorState, xbx, dNewState
      .endif
    .endif
    add xbx, sizeof MAZEDOOR
    dec dLeft
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.UpdateEffects
; Purpose:    Move the particles.
; Arguments:  None.
; Return:     Nothing.

Method MazeGame.UpdateEffects, uses xbx xdi xsi
  local r4Floor:REAL4

  SetObject xsi
  lea xbx, [xsi].Effects
  mov edi, GAME_MAX_EFFECTS
  .while edi != 0
    .if [xbx].MAZEEFFECT.r4Life != 0
      FadeDown [xbx].MAZEEFFECT.r4Life, [xsi].r4Time, r4GmOne
      movss xmm3, [xsi].r4Time
      .if [xbx].MAZEEFFECT.dPart != PART_FIRE
        movss xmm0, r4GmGravity
        mulss xmm0, xmm3
        movss xmm1, [xbx].MAZEEFFECT.r4VY
        subss xmm1, xmm0
        movss [xbx].MAZEEFFECT.r4VY, xmm1
      .endif
      for Item, <X, Y, Z>
        movss xmm0, [xbx].MAZEEFFECT.r4V&Item
        mulss xmm0, xmm3
        addss xmm0, [xbx].MAZEEFFECT.r4&Item
        movss [xbx].MAZEEFFECT.r4&Item, xmm0
      endm
      invoke MazeFloorAt, [xsi].pLevel, xbx, TRUE
      addss xmm0, $CReal4(0.015)
      movss r4Floor, xmm0
      IfLess [xbx].MAZEEFFECT.r4Y, r4Floor              ;Bounce on the floor
        m2m [xbx].MAZEEFFECT.r4Y, r4Floor, eax
        fld [xbx].MAZEEFFECT.r4VX
        fmul $CReal4(0.6)
        fstp [xbx].MAZEEFFECT.r4VX
        fld [xbx].MAZEEFFECT.r4VY
        fmul $CReal4(-0.35)                             ;They bounce, but lower each time
        fstp [xbx].MAZEEFFECT.r4VY
        fld [xbx].MAZEEFFECT.r4VZ
        fmul $CReal4(0.6)
        fstp [xbx].MAZEEFFECT.r4VZ
      .endif
      ;Against a wall: stop
      cvttss2si eax, [xbx].MAZEEFFECT.r4X
      cvttss2si ecx, [xbx].MAZEEFFECT.r4Z
      .if eax < MAZE_MAX_SIZE && ecx < MAZE_MAX_SIZE
        shl ecx, 6                                      ;64 = MAZE_MAX_SIZE
        add ecx, eax
        shl ecx, 4
        mov xax, [xsi].pLevel
        add xcx, [xax].$Obj(MazeLevel).pCells
        .if [xcx].MAZECELL.bSolid != 0
          m2z [xbx].MAZEEFFECT.r4Life
        .endif
      .else
        m2z [xbx].MAZEEFFECT.r4Life
      .endif
    .endif
    add xbx, sizeof MAZEEFFECT
    dec edi
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.UpdateRobot
; Purpose:    Think and move.
; Arguments:  Arg1: -> MAZEROBOT.
; Return:     Nothing.

Method MazeGame.UpdateRobot, uses xbx xdi xsi, pRobot:POINTER
  local r4Dx:REAL4, r4Dz:REAL4, r4Dist:REAL4, dSees:DWORD, r4Front:REAL4, r4GoalX:REAL4, r4GoalZ:REAL4
  local dTry:DWORD, sdX:SDWORD, sdZ:SDWORD, r4OldPhase:REAL4, dMoved:DWORD, dOther:DWORD
  local r4OldX:REAL4, r4OldZ:REAL4, pType:POINTER, pBody:POINTER, r4Gap:REAL4
  local sdFromX:SDWORD, sdFromZ:SDWORD, r4Feet:REAL4
  local r4StartX:REAL4, r4StartZ:REAL4, r4OldSwing:REAL4, r4Way:REAL4, r4SideX:REAL4, r4SideZ:REAL4, dAside:DWORD, dAhead:DWORD

  SetObject xsi
  mov xbx, pRobot
  GameTypeOf xax, xbx
  mov pType, xax
  lea xcx, [xax].MAZETYPE.r4Radius
  mov pBody, xcx
  mov xdi, [xsi].pPlayer
  FadeDown [xbx].MAZEROBOT.r4Flash, [xsi].r4Time, r4GmOne
  .if [xbx].MAZEROBOT.dState == ROBOT_DEAD
    fld [xsi].r4Time
    fmul $CReal4(2.4)
    fadd [xbx].MAZEROBOT.r4Fall
    fstp [xbx].MAZEROBOT.r4Fall
    IfNotLess [xbx].MAZEROBOT.r4Fall, r4GmOne
      m2m [xbx].MAZEROBOT.r4Fall, r4GmOne, eax
    .endif
    fld [xbx].MAZEROBOT.r4Fall                          ;The back lies on the floor
    fmul $CReal4(0.15)
    .if [xbx].MAZEROBOT.dType == ROBOT_BOSS
      fmul r4GmBossSize
    .endif
    fstp r4Front
    invoke MazeFloorAt, [xsi].pLevel, xbx, FALSE
    addss xmm0, r4Front
    movss [xbx].MAZEROBOT.r4Y, xmm0
    ExitMethod
  .endif
  FadeDown [xbx].MAZEROBOT.r4Reload, [xsi].r4Time, r4GmOne
  FadeDown [xbx].MAZEROBOT.r4Timer, [xsi].r4Time, r4GmOne
  m2m r4OldPhase, [xbx].MAZEROBOT.r4Phase, eax
  m2m r4OldSwing, [xbx].MAZEROBOT.r4Swing, eax
  mov dAside, FALSE
  mov dAhead, FALSE
  m2m r4StartX, [xbx].MAZEROBOT.r4X, eax
  m2m r4StartZ, [xbx].MAZEROBOT.r4Z, eax
  mov dMoved, FALSE

  ;Does it see the player?
  fld [xdi].MAZEPOSE.r4X
  fsub [xbx].MAZEROBOT.r4X
  fst r4Dx
  fmul st(0), st(0)
  fld [xdi].MAZEPOSE.r4Z
  fsub [xbx].MAZEROBOT.r4Z
  fst r4Dz
  fmul st(0), st(0)
  faddp st(1), st(0)
  fsqrt
  fstp r4Dist
  mov dSees, FALSE
  IfLess r4Dist, r4GmSight
    invoke GameSees, [xsi].pLevel, xbx, xdi
    mov dSees, eax
  .endif
  .if dSees != FALSE
    m2z [xbx].MAZEROBOT.r4Lost
  .else
    fld [xbx].MAZEROBOT.r4Lost
    fadd [xsi].r4Time
    fstp [xbx].MAZEROBOT.r4Lost
  .endif

  mov eax, [xbx].MAZEROBOT.dState
  .if eax == ROBOT_PATROL
    ;Only what is in front of it or very near is noticed: d*Forward > 0.3*Distance
    .if dSees != FALSE
      fld [xbx].MAZEROBOT.r4Yaw
      fsincos
      fmul r4Dz
      fxch st(1)
      fmul r4Dx
      faddp st(1), st(0)
      fld r4Dist
      fmul $CReal4(0.3)
      fsubp st(1), st(0)
      fstp r4Front
      IfLess r4Dist, $CReal4(1.4)
        mov r4Front, 0
      .endif
      IfNotLess r4Front, $CReal4(0.0)
        mov [xbx].MAZEROBOT.dState, ROBOT_HUNT
        m2m [xbx].MAZEROBOT.r4Reload, $CReal4(0.55), eax
        mov xax, pType
        OCall xsi.PlayAt, SND_ALERT, xbx, $CReal4(0.8), [xax].MAZETYPE.r4Pitch
        ExitMethod
      .endif
    .endif
    cvtsi2ss xmm0, [xbx].MAZEROBOT.sdGoalX
    cvtsi2ss xmm1, [xbx].MAZEROBOT.sdGoalZ
    addss xmm0, r4GmHalf
    addss xmm1, r4GmHalf
    movss r4GoalX, xmm0
    movss r4GoalZ, xmm1
    mov xax, pType
    OCall xsi.WalkRobot, xbx, r4GoalX, r4GoalZ, [xax].MAZETYPE.r4Patrol, TRUE
    mov dMoved, TRUE
    .if eax != FALSE
      ;Goal reached: go on, sometimes turn, never into a door
      invoke GameRandom, addr [xsi].dSeed
      and eax, 3
      .if eax == 0
        invoke GameRandom, addr [xsi].dSeed
        shr eax, 4
        and eax, 3
        mov [xbx].MAZEROBOT.dDirection, eax
      .endif
      mov dTry, 0
      .while dTry < 4
        mov eax, [xbx].MAZEROBOT.dDirection
        imul eax, eax, sizeof MAZEWAY
        lea xcx, MazeWays
        add xcx, xax
        cvttss2si eax, [xbx].MAZEROBOT.r4X
        cvttss2si edx, [xbx].MAZEROBOT.r4Z
        add eax, [xcx].MAZEWAY.sdStepX
        add edx, [xcx].MAZEWAY.sdStepZ
        mov sdX, eax
        mov sdZ, edx
        mov xcx, [xsi].pLevel
        shl edx, 6                                      ;64 = MAZE_MAX_SIZE
        add edx, eax
        shl edx, 4
        add xdx, [xcx].$Obj(MazeLevel).pCells
        xor eax, eax
        .if [xdx].MAZECELL.bSolid == 0 && [xdx].MAZECELL.bShut == 0
          cvttss2si eax, [xbx].MAZEROBOT.r4X
          cvttss2si edx, [xbx].MAZEROBOT.r4Z
          mov sdFromX, eax
          mov sdFromZ, edx
          OCall xcx::MazeLevel.CanWalk, sdFromX, sdFromZ, sdX, sdZ, pBody
        .endif
        .if eax != FALSE
          m2m [xbx].MAZEROBOT.sdGoalX, sdX, eax
          m2m [xbx].MAZEROBOT.sdGoalZ, sdZ, eax
          .break
        .endif
        invoke GameRandom, addr [xsi].dSeed
        shr eax, 5                                      ;The low bits are used elsewhere
        and eax, 1
        lea eax, [xax + xax + 1]                          ;Left or right, later back
        add eax, [xbx].MAZEROBOT.dDirection
        and eax, 3
        mov [xbx].MAZEROBOT.dDirection, eax
        inc dTry
      .endw
    .endif

  .elseif eax == ROBOT_PAIN
    .if [xbx].MAZEROBOT.r4Timer == 0
      mov [xbx].MAZEROBOT.dState, ROBOT_HUNT
    .endif

  .elseif eax == ROBOT_AIM
    OCall xsi.TurnRobot, xbx, [xdi].MAZEPOSE.r4X, [xdi].MAZEPOSE.r4Z
    .if [xbx].MAZEROBOT.r4Timer == 0
      OCall xsi.RobotShot, xbx
      dec [xbx].MAZEROBOT.dBurst
      .if !ZERO?
        mov xcx, pType
        m2m [xbx].MAZEROBOT.r4Timer, [xcx].MAZETYPE.r4BurstTime, eax
        .if [xbx].MAZEROBOT.dBall != FALSE
          m2m [xbx].MAZEROBOT.r4Timer, $CReal4(0.35), eax
        .endif
        ExitMethod
      .endif
      mov [xbx].MAZEROBOT.dState, ROBOT_HUNT
      invoke GameRandom, addr [xsi].dSeed
      mov xcx, pType
      mulss xmm0, [xcx].MAZETYPE.r4ReloadVar
      addss xmm0, [xcx].MAZETYPE.r4Reload
      .if [xbx].MAZEROBOT.dType == ROBOT_BOSS && [xbx].MAZEROBOT.sdHealth < GAME_BOSS_ANGRY
        mulss xmm0, r4GmHalf
      .endif
      movss [xbx].MAZEROBOT.r4Reload, xmm0
      invoke GameRandom, addr [xsi].dSeed
      and eax, 16                                       ;Any bit of the random number
      .if eax != 0
        xor DWORD ptr [xbx].MAZEROBOT.r4Side, 80000000h ;Sign bit: to the other side
      .endif
    .endif

  .elseif dSees != FALSE                                ;ROBOT_HUNT
    OCall xsi.TurnRobot, xbx, [xdi].MAZEPOSE.r4X, [xdi].MAZEPOSE.r4Z
    mov dTry, eax
    .if dTry != FALSE && [xbx].MAZEROBOT.r4Reload == 0
      mov xcx, pType
      IfLess r4Dist, [xcx].MAZETYPE.r4Range
        mov [xbx].MAZEROBOT.dState, ROBOT_AIM
        m2m [xbx].MAZEROBOT.r4Timer, [xcx].MAZETYPE.r4AimTime, eax
        m2m [xbx].MAZEROBOT.dBurst, [xcx].MAZETYPE.dBurst, eax
        mov [xbx].MAZEROBOT.dBall, FALSE
        .if [xbx].MAZEROBOT.dType == ROBOT_BOSS         ;Every second attack is a fire ball
          invoke GameRandom, addr [xsi].dSeed
          test eax, 16
          .if !ZERO?
            mov [xbx].MAZEROBOT.dBall, TRUE
            mov [xbx].MAZEROBOT.dBurst, 1
            .if [xbx].MAZEROBOT.sdHealth < GAME_BOSS_ANGRY
              mov [xbx].MAZEROBOT.dBurst, 3
            .endif
          .endif
        .endif
        ExitMethod
      .endif
    .endif
    mov xax, pType
    IfNotLess r4Dist, [xax].MAZETYPE.r4Near
      .if [xbx].MAZEROBOT.r4Timer == 0                  ;Not waiting for another robot
        ;Straight ahead on the same floor if the body fits, otherwise around the corner or by the stairs.
        ;It looks at the player all the time
        movss xmm0, [xdi].MAZEPOSE.r4Y
        subss xmm0, r4EyeHeight
        subss xmm0, [xbx].MAZEROBOT.r4Y
        movss xmm1, r4GmAbsMask
        andps xmm0, xmm1
        xor eax, eax
        comiss xmm0, $CReal4(0.3)
        .if CARRY?
          invoke GameWayClear, [xsi].pLevel, xbx, xdi
        .endif
        .if eax != FALSE
          xor eax, eax
        .else
          OCall xsi.FollowFlow, xbx, FALSE
        .endif
        .if eax == FALSE
          mov xax, pType
          OCall xsi.WalkRobot, xbx, [xdi].MAZEPOSE.r4X, [xdi].MAZEPOSE.r4Z, [xax].MAZETYPE.r4Hunt, FALSE
        .endif
        mov dMoved, TRUE
        mov dAhead, TRUE
      .endif
    .else
      ;Sideways: position + Side*(dz, -dx)/Distance*Speed*Time
      xor eax, eax
      .if [xbx].MAZEROBOT.r4Timer == 0                  ;No short pause
        IfNotLess r4Dist, $CReal4(0.3)
          inc eax
        .endif
      .endif
      .if eax != FALSE
        fld [xbx].MAZEROBOT.r4Side
        fdiv r4Dist
        fld st(0)
        fmul r4Dz
        fstp r4SideX
        fmul r4Dx
        fchs
        fstp r4SideZ
        ;Not into a wall and not where it loses sight of the player: look 0.25 cells ahead
        movss xmm0, r4SideX
        mulss xmm0, $CReal4(0.25)
        addss xmm0, r4StartX
        movss [xbx].MAZEROBOT.r4X, xmm0
        movss r4GoalX, xmm0
        movss xmm0, r4SideZ
        mulss xmm0, $CReal4(0.25)
        addss xmm0, r4StartZ
        movss [xbx].MAZEROBOT.r4Z, xmm0
        movss r4GoalZ, xmm0
        invoke GameSees, [xsi].pLevel, xbx, xdi
        .if eax != FALSE
          OCall [xsi].pLevel::MazeLevel.PushOut, addr [xbx].MAZEROBOT.r4X, addr [xbx].MAZEROBOT.r4Z, pBody, [xbx].MAZEROBOT.r4Y
          movss xmm0, [xbx].MAZEROBOT.r4X
          subss xmm0, r4GoalX
          mulss xmm0, xmm0
          movss xmm1, [xbx].MAZEROBOT.r4Z
          subss xmm1, r4GoalZ
          mulss xmm1, xmm1
          addss xmm0, xmm1
          xor eax, eax
          comiss xmm0, $CReal4(0.0025)                  ;0.05^2: a wall pushes it back
          .if CARRY?
            inc eax
          .endif
        .endif
        m2m [xbx].MAZEROBOT.r4X, r4StartX, ecx
        m2m [xbx].MAZEROBOT.r4Z, r4StartZ, ecx
        .if eax == FALSE
          GameOtherSide
        .else
          movss xmm1, [xsi].r4Time
          mulss xmm1, $CReal4(0.8)                      ;Speed
          movss xmm0, r4SideX
          mulss xmm0, xmm1
          addss xmm0, r4StartX
          movss [xbx].MAZEROBOT.r4X, xmm0
          mulss xmm1, r4SideZ
          addss xmm1, r4StartZ
          movss [xbx].MAZEROBOT.r4Z, xmm1
          fld [xsi].r4Time
          fmul $CReal4(6.0)                             ;Rhythm of the steps
          fadd [xbx].MAZEROBOT.r4Phase
          fstp [xbx].MAZEROBOT.r4Phase
          m2m [xbx].MAZEROBOT.r4Swing, r4GmHalf, eax
          mov dMoved, TRUE
          mov dAside, TRUE
        .endif
      .endif
    .endif

  .else                                                 ;ROBOT_HUNT without sight: follow the flow
    IfNotLess [xbx].MAZEROBOT.r4Lost, $CReal4(14.0)     ;It gives up after 14 s
      mov [xbx].MAZEROBOT.dState, ROBOT_PATROL
      cvttss2si eax, [xbx].MAZEROBOT.r4X
      mov [xbx].MAZEROBOT.sdGoalX, eax
      cvttss2si eax, [xbx].MAZEROBOT.r4Z
      mov [xbx].MAZEROBOT.sdGoalZ, eax
      ExitMethod
    .endif
    .if [xbx].MAZEROBOT.r4Timer == 0                    ;Not waiting for another robot
      OCall xsi.FollowFlow, xbx, TRUE
      mov dMoved, eax
      mov dAhead, eax
    .endif
  .endif

  ;Distance to the other robots and to the player
  m2m r4OldX, [xbx].MAZEROBOT.r4X, eax
  m2m r4OldZ, [xbx].MAZEROBOT.r4Z, eax
  lea xdx, [xsi].Robots
  mov xax, [xsi].pLevel
  m2m dOther, [xax].$Obj(MazeLevel).dRobotCount, ecx
  mov xax, pType
  m2m r4Gap, [xax].MAZETYPE.r4GapRobot, ecx
  .while dOther != 0
    .if xdx != xbx && [xdx].MAZEROBOT.dState != ROBOT_DEAD
      invoke GameKeepAway, xbx, xdx, r4Gap
    .endif
    add xdx, sizeof MAZEROBOT
    dec dOther
  .endw
  mov xax, pType
  .if dAhead != FALSE
    ;Another robot is in the way: wait 0.25 to 0.75 s
    movss xmm0, [xbx].MAZEROBOT.r4X
    subss xmm0, r4OldX
    mulss xmm0, xmm0
    movss xmm1, [xbx].MAZEROBOT.r4Z
    subss xmm1, r4OldZ
    mulss xmm1, xmm1
    addss xmm0, xmm1
    sqrtss xmm0, xmm0                                   ;Pushed so far
    movss xmm1, [xsi].r4Time
    mulss xmm1, [xax].MAZETYPE.r4Hunt
    mulss xmm1, r4GmHalf
    comiss xmm0, xmm1
    .if !CARRY?
      invoke GameRandom, addr [xsi].dSeed
      mulss xmm0, r4GmHalf
      addss xmm0, $CReal4(0.25)
      movss [xbx].MAZEROBOT.r4Timer, xmm0
      mov xax, pType
    .endif
  .endif
  m2m r4Gap, [xax].MAZETYPE.r4GapPlayer, ecx
  invoke GameKeepAway, xbx, xdi, r4Gap
  OCall [xsi].pLevel::MazeLevel.PushOut, addr [xbx].MAZEROBOT.r4X, addr [xbx].MAZEROBOT.r4Z, pBody, [xbx].MAZEROBOT.r4Y
  cvttss2si eax, [xbx].MAZEROBOT.r4X
  cvttss2si ecx, [xbx].MAZEROBOT.r4Z
  mov sdX, eax
  mov sdZ, ecx
  OCall [xsi].pLevel::MazeLevel.IsSolid, sdX, sdZ
  .if eax != 0                                          ;Pushed into a wall by several bodies
    m2m [xbx].MAZEROBOT.r4X, r4OldX, eax
    m2m [xbx].MAZEROBOT.r4Z, r4OldZ, eax
  .endif
  invoke MazeFloorAt, [xsi].pLevel, xbx, FALSE
  movss [xbx].MAZEROBOT.r4Y, xmm0
  ;Sideways, but another robot is there
  .if dAside != FALSE
    movss xmm0, [xbx].MAZEROBOT.r4X
    subss xmm0, r4StartX
    mulss xmm0, r4SideX
    movss xmm1, [xbx].MAZEROBOT.r4Z
    subss xmm1, r4StartZ
    mulss xmm1, r4SideZ
    addss xmm0, xmm1                                    ;Way to the side
    movss xmm1, [xsi].r4Time
    mulss xmm1, $CReal4(0.4)                            ;Half of the speed
    comiss xmm0, xmm1
    .if CARRY?
      GameOtherSide
    .endif
  .endif

  ;The legs stand still if something stops the robot
  .if dMoved != FALSE
    movss xmm0, [xbx].MAZEROBOT.r4X
    subss xmm0, r4StartX
    mulss xmm0, xmm0
    movss xmm1, [xbx].MAZEROBOT.r4Z
    subss xmm1, r4StartZ
    mulss xmm1, xmm1
    addss xmm0, xmm1
    sqrtss xmm0, xmm0
    movss r4Way, xmm0
    movss xmm1, [xsi].r4Time
    mulss xmm1, $CReal4(0.15)                           ;Slower than 0.15 cells/s
    comiss xmm0, xmm1
    .if CARRY?
      mov dMoved, FALSE
      mov eax, [xbx].MAZEROBOT.r4Phase
      .if eax != r4OldPhase && [xbx].MAZEROBOT.dState == ROBOT_PATROL
        cvttss2si eax, [xbx].MAZEROBOT.r4X              ;Turn back
        mov [xbx].MAZEROBOT.sdGoalX, eax
        cvttss2si eax, [xbx].MAZEROBOT.r4Z
        mov [xbx].MAZEROBOT.sdGoalZ, eax
        xor [xbx].MAZEROBOT.dDirection, 2
      .endif
      m2m [xbx].MAZEROBOT.r4Phase, r4OldPhase, eax
      m2m [xbx].MAZEROBOT.r4Swing, r4OldSwing, eax
    .else
      movss xmm0, [xsi].r4Time                          ;The steps become larger and smaller slowly
      mulss xmm0, $CReal4(5.0)
      addss xmm0, r4OldSwing
      minss xmm0, [xbx].MAZEROBOT.r4Swing
      movss [xbx].MAZEROBOT.r4Swing, xmm0
    .endif
  .endif
  .if dMoved == FALSE
    FadeDown [xbx].MAZEROBOT.r4Swing, [xsi].r4Time, $CReal4(4.0)
  .else
    ;Sound of a step at every multiple of Pi
    fldpi
    fdivr r4OldPhase
    fistp sdX
    fldpi
    fdivr [xbx].MAZEROBOT.r4Phase
    fistp sdZ
    mov eax, sdX
    .if eax != sdZ
      mov xax, pType
      OCall xsi.PlayAt, SND_ROBOT_STEP, xbx, $CReal4(0.35), [xax].MAZETYPE.r4Pitch
    .endif
  .endif

  ;A robot that can't give way stops the player
  mov xax, pType
  m2m r4Gap, [xax].MAZETYPE.r4GapStop, ecx
  invoke GameKeepAway, xdi, xbx, r4Gap
  movss xmm0, [xdi].MAZEPOSE.r4Y
  subss xmm0, r4EyeHeight
  movss r4Feet, xmm0
  OCall [xsi].pLevel::MazeLevel.PushOut, addr [xdi].MAZEPOSE.r4X, addr [xdi].MAZEPOSE.r4Z, offset PlayerBody, r4Feet
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.UseDoor
; Purpose:    Open the door or the secret wall in front of the player.
; Arguments:  None.
; Return:     Nothing.

Method MazeGame.UseDoor, uses xbx xdi xsi
  local r4Sin:REAL4, r4Cos:REAL4, dStep:DWORD, sdX:SDWORD, sdZ:SDWORD

  SetObject xsi
  .if [xsi].dState == GAME_PLAY
    mov xdi, [xsi].pPlayer
    fld [xdi].MAZEPOSE.r4Yaw
    fsincos
    fstp r4Cos
    fstp r4Sin
    mov dStep, 1
    .while dStep < 6                                    ;5 steps of 0.25 cells: up to 1.25 cells ahead
      cvtsi2ss xmm2, dStep
      mulss xmm2, $CReal4(0.25)
      movss xmm0, r4Sin
      movss xmm1, r4Cos
      mulss xmm0, xmm2
      mulss xmm1, xmm2
      addss xmm0, [xdi].MAZEPOSE.r4X
      addss xmm1, [xdi].MAZEPOSE.r4Z
      cvttss2si eax, xmm0
      cvttss2si ecx, xmm1
      mov sdX, eax
      mov sdZ, ecx
      shl ecx, 6                                        ;Not through a wall
      add ecx, eax
      shl ecx, 4
      mov xax, [xsi].pLevel
      add xcx, [xax].$Obj(MazeLevel).pCells
      .break .if [xcx].MAZECELL.bSolid != 0
      OCall [xsi].pLevel::MazeLevel.DoorAt, sdX, sdZ
      .if xax != NULL
        mov xbx, xax
        .if [xbx].MAZEDOOR.dLocked != FALSE
          .if [xbx].MAZEDOOR.dLockType >= LOCK_SECRET
            mov [xbx].MAZEDOOR.dLocked, FALSE
            mov [xsi].dFlowCell, -1
            mov xax, [xsi].pLevel
            inc [xax].$Obj(MazeLevel).dSecretsFound
            add [xsi].dScore, SCORE_SECRET
            OCall [xsi].pSound::SoundMixer.Play, SND_SECRET, $CReal4(0.6), $CReal4(0.0), $CReal4(1.0)
            OCall xsi.SetMessage, $OfsCStr("You have found a secret")
          .elseif [xsi].bKey == FALSE
            OCall [xsi].pSound::SoundMixer.Play, SND_LOCKED, $CReal4(0.6), $CReal4(0.0), $CReal4(1.0)
            OCall xsi.SetMessage, $OfsCStr("This door needs a key")
          .else
            mov [xbx].MAZEDOOR.dLocked, FALSE
            mov [xsi].dFlowCell, -1                     ;A new way for the robots
          .endif
        .endif
        OCall xsi.OpenDoor, xbx
        .break
      .endif
      inc dStep
    .endw
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeGame.WalkRobot
; Purpose:    Go to a point.
; Arguments:  Arg1: -> MAZEROBOT.
;             Arg2: X of the point.
;             Arg3: Z of the point.
;             Arg4: Speed [cells/s].
;             Arg5: TRUE = turn to the point first, FALSE = walk sideways or backwards.
; Return:     eax = TRUE if the point is reached.

Method MazeGame.WalkRobot, uses xbx xsi, pRobot:POINTER, r4X:REAL4, r4Z:REAL4, r4Speed:REAL4, bTurn:DWORD
  local r4Dx:REAL4, r4Dz:REAL4, r4Dist:REAL4, r4Way:REAL4

  SetObject xsi
  mov xbx, pRobot
  fld r4X
  fsub [xbx].MAZEROBOT.r4X
  fst r4Dx
  fmul st(0), st(0)
  fld r4Z
  fsub [xbx].MAZEROBOT.r4Z
  fst r4Dz
  fmul st(0), st(0)
  faddp st(1), st(0)
  fsqrt
  fstp r4Dist
  IfLess r4Dist, $CReal4(0.06)
    mov eax, TRUE
    ExitMethod
  .endif
  mov eax, TRUE
  .if bTurn != FALSE
    OCall xsi.TurnRobot, xbx, r4X, r4Z
  .endif
  .if eax != FALSE
    movss xmm0, [xsi].r4Time
    mulss xmm0, r4Speed
    minss xmm0, r4Dist
    movss r4Way, xmm0
    divss xmm0, r4Dist
    movss xmm1, xmm0
    mulss xmm0, r4Dx
    mulss xmm1, r4Dz
    addss xmm0, [xbx].MAZEROBOT.r4X
    addss xmm1, [xbx].MAZEROBOT.r4Z
    movss [xbx].MAZEROBOT.r4X, xmm0
    movss [xbx].MAZEROBOT.r4Z, xmm1
    fld r4Way
    GameTypeOf xax, xbx
    fmul [xax].MAZETYPE.r4StepRate
    fadd [xbx].MAZEROBOT.r4Phase
    fstp [xbx].MAZEROBOT.r4Phase
    m2m [xbx].MAZEROBOT.r4Swing, r4GmOne, eax
  .endif
  xor eax, eax
MethodEnd
