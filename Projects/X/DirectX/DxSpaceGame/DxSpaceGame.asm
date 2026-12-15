; ==================================================================================================
; Title:      DxSpaceGame.asm
; Author:     G. Friedrich
; Version:    2.1.0
; Purpose:    ObjAsm Direct3D 11 demo 21: "Kestrel", a 3D space shooter.
; Notes:      Version 2.1.0, December 2026
;               - Difficulty levels, new ship models, sound, XInput controller with rumble.
;             Version 2.0.0, December 2026
;               - New demo, not part of the ObjAsm32 DirectX samples.
;               - The player flies the starship Kestrel through an asteroid field and fights waves
;                 of Vorr raiders and heavy Vorr bastions with lasers and homing torpedoes.
;               - The ships are DirectX .x files (Ship.x, VorrRaider.x, VorrBastion.x), made by
;                 DxSpaceGame_Ships.py and read at startup with XFile.inc, from the folder of the
;                 EXE or, if they are not there, from ObjAsm\Resources\X. A copy of each is
;                 embedded in the EXE (RCDATA) and used when neither file exists, so the EXE also
;                 runs alone. The player ship is Ship.x; the embedded copy is Kestrel.x, so
;                 without a Ship.x the player flies the Kestrel (copy Merlin.x as Ship.x
;                 to fly the Merlin).
;                 Everything else is generated: the asteroids are spheres displaced by noise in
;                 the vertex shader, the stars and the space dust come from the instance number,
;                 the nebula, the sun and the planet are computed per pixel.
;               - Flat shading without normals: the pixel shader takes the normal of each
;                 triangle from the screen space derivatives of the position.
;               - The scene is drawn into a 16-bit float target, the bloom (bright pass, 2 x
;                 Gaussian blur) and ACES tone mapping go into the back buffer, then the HUD
;                 (brackets, radar, bars) and the text.
;               - Particles, bolts, beams and HUD shapes share one instance layout and one dynamic
;                 vertex buffer that is filled once per frame.
;               - DirectInput 8 reads the keyboard, the mouse and other game controllers; XInput
;                 reads Xbox compatible pads and drives their rumble motors (XInputPad object).
;               - Keys: arrows or mouse steer, A/D or Q/E roll, W/S or wheel throttle, Shift
;                 afterburner, Space or left button lasers, F/Ctrl or right button torpedo, T
;                 target nearest to the crosshair, Tab next target, M mouse steering on/off, P/F5
;                 pause, Enter start, 1-4 or Left/Right on the title difficulty, N sound on/off,
;                 I invert the controller Y axis.
;               - Pad: left stick steers, right stick rolls and sets the throttle, LB/RB roll, RT
;                 lasers, A torpedo, LT or B afterburner, X nearest target, Y next target, Start
;                 launch or pause, Back pause, D-pad left/right difficulty on the title.
;               - Six difficulty levels (Trainee, Rookie, Cadet, Pilot, Ace, Legend) change the
;                 damage, aim, fire rate, agility, speed and hull of the Vorr, the size of the waves,
;                 when the bastions come, the shield recharge, the torpedoes and the score. Each
;                 level has its own high score.
;               - Sound effects are synthesized at the start from the recipes in
;                 DxSpaceGame_Sound.inc and mixed by the SoundMixer object into waveOut buffers.
;               - The ship meshes come from DxSpaceGame_Ships.py (lofted hulls, wings, decals).
;                 The hull shader adds panel lines, grime and sky reflections.
;               - Difficulty, high scores and options are kept in DxSpaceGame.ini next to the EXE.
;               - The settings come from ..\DxSetup.dxs (saved by DX_01_Setup). File/Setup changes
;                 them at runtime; the game goes on.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\Code\Macros\Model.inc   ;Include & initialize standard modules
SysSetup OOP, WIN64, WIDE_STRING, CPU(SSE2, FPU);, DEBUG(WND)            ;Load OOP files and OS related objects

;DX_DEBUG_LAYER equ 1                                   ;D3D11 debug layer messages
% include &COMPath&COM.inc
% include &IncPath&Windows\commdlg.inc
% includelib &LibPath&Windows\comdlg32.lib
% includelib &LibPath&Windows\shell32.lib

include ..\Common\D3D11.inc
include ..\Common\D3D11Setup.inc
include ..\Common\DInput8.inc
include ..\Common\DXMath.inc

% include &IncPath&Windows\Richedit.inc                 ;TextView zoom messages (D3D11About)
% include &IncPath&Windows\CommCtrl.inc                 ;TextView tooltips (D3D11About)
;Load or build the following objects
MakeObjects Primer, Stream, WinPrimer, Window, Button, Hyperlink
MakeObjects Collection, DataCollection, SortedCollection, SortedDataCollection, XWCollection
MakeObjects Dialog, DialogModal, TextView
MakeObjects WinApp, SdiApp

include DxSpaceGame_Shared.inc                          ;Application information
%CStr szAppTitle, "&APP_TITLE"
CStr szSetupFile, "..\DxSetup.dxs"                     ;Saved by DX_01_Setup

D3DAPP_WIDTH    equ   1024
D3DAPP_HEIGHT   equ   720

include ..\Common\DialogDX11Setup.inc
include ..\Common\Direct3D11.inc
include ..\Common\D3D11Target.inc
include ..\Common\D3D11Font.inc
include ..\Common\D3D11Camera.inc
include ..\Common\DirectInput8.inc
include ..\Common\XFile.inc
include ..\Common\XInputPad.inc
include ..\Common\SoundMixer.inc
D3DA_LOGO_WIDTH equ 150                                 ;About: Res\KestrelAbout.png
D3DA_DIALOG_EXTRA equ 24                                ;About: same margin right of the text
IDM_FULL_SCREEN equ IDM_GAME_FULL                       ;D3D11App: F11 and this menu item
include ..\Common\D3D11App.inc

;Scan codes that DInput8.inc does not define
DIK_Q           equ   10h
DIK_W           equ   11h
DIK_E           equ   12h
DIK_A           equ   1Eh
DIK_S           equ   1Fh
DIK_D           equ   20h
DIK_F           equ   21h
DIK_SPACE       equ   39h
DIK_LSHIFT      equ   2Ah
DIK_RSHIFT      equ   36h
DIK_LCONTROL    equ   1Dh
DIK_RCONTROL    equ   9Dh
DIK_NUMPAD7     equ   47h                               ;Keypad, the same with NumLock on or off
DIK_NUMPAD9     equ   49h
DIK_NUMPAD5     equ   4Ch
DIK_NUMPAD0     equ   52h
DIK_DECIMAL     equ   53h
DIK_ADD         equ   4Eh
DIK_SUBTRACT    equ   4Ah
DIK_NUMPADENTER equ   9Ch

; --------------------------------------------------------------------------------------------------
;Game data

MVERTEX struct                                          ;Mesh vertex, see DxSpaceGame.hlsl
  Pos       DXVECTOR3   <>
  Col       DXVECTOR4   <>                              ;rgb = albedo, a = gloss / glow
MVERTEX ends
.erre sizeof MVERTEX eq 28, <MVERTEX must match XF_COLOR_VERTEX>

SPRITE struct                                           ;Instance of a particle, beam or HUD shape
  vA        DXVECTOR4   <>
  vB        DXVECTOR4   <>
  vC        DXVECTOR4   <>
SPRITE ends

FRAME_CONSTANTS struct
  mViewProj     DXMATRIX    <>
  mInvViewProj  DXMATRIX    <>
  vEyePos       DXVECTOR4   <>                          ;w = time
  vCamRight     DXVECTOR4   <>                          ;w = screen width
  vCamUp        DXVECTOR4   <>                          ;w = screen height
  vSunDir       DXVECTOR4   <>
  vVelocity     DXVECTOR4   <>
FRAME_CONSTANTS ends

OBJECT_CONSTANTS struct
  mWorld        DXMATRIX    <>
  vTint         DXVECTOR4   <>                          ;rgb = added color, a = rock seed
  vParams       DXVECTOR4   <>                          ;x = engine glow
OBJECT_CONSTANTS ends

POST_CONSTANTS struct
  vTexel        DXVECTOR4   <>
  vParams       DXVECTOR4   <>                          ;Exposure, bloom, hit flash, threshold
POST_CONSTANTS ends

SHIP_NONE       equ   0
SHIP_PLAYER     equ   1
SHIP_RAIDER     equ   2
SHIP_BASTION    equ   3
SHIP_TYPES      equ   4

AI_ATTACK       equ   0
AI_EVADE        equ   1

SHIP struct
  mWorld        DXMATRIX    <>                          ;Rows: right, up, forward, position
  vVel          DXVECTOR3   <>
  dType         DWORD       ?                           ;SHIP_xxx, SHIP_NONE = free slot
  r4Speed       REAL4       ?
  r4Hull        REAL4       ?
  r4Shield      REAL4       ?
  r4Cool        REAL4       ?                           ;Laser cooldown
  r4Cool2       REAL4       ?                           ;Torpedo cooldown
  r4Flash       REAL4       ?                           ;Hit flash
  r4Timer       REAL4       ?                           ;AI timer, player: time since the last hit
  dState        DWORD       ?                           ;AI_xxx
  vGoal         DXVECTOR3   <>                          ;Evade or wander goal
  r4RateYaw     REAL4       ?                           ;Turn rates [rad/s]
  r4RatePitch   REAL4       ?
  r4RateRoll    REAL4       ?
  dGun          DWORD       ?                           ;Alternating gun
  r4Glow        REAL4       ?                           ;Engine glow
SHIP ends
PSHIP typedef ptr SHIP

SHIP_RIGHT      equ   SHIP.mWorld + 0
SHIP_UP         equ   SHIP.mWorld + 16
SHIP_FWD        equ   SHIP.mWorld + 32
SHIP_POS        equ   SHIP.mWorld + 48

SHIP_TYPE struct
  r4Hull        REAL4       ?
  r4Radius      REAL4       ?                           ;Collision sphere
  r4Speed       REAL4       ?
  r4Turn        REAL4       ?                           ;rad/s
  r4BoltSpeed   REAL4       ?
  r4Damage      REAL4       ?                           ;Per bolt
  r4Range       REAL4       ?                           ;AI fires below this distance
  r4Cool        REAL4       ?                           ;AI time between shots
  dScore        DWORD       ?
  pName         POINTER     ?
  dFirst        DWORD       ?                           ;Vertices in the mesh buffer
  dCount        DWORD       ?
  vGun          DXVECTOR3   <>                          ;Right gun, the left one is mirrored
  vEngine       DXVECTOR3   <>                          ;Right engine, mirrored if x <> 0
  vEngineColor  DXVECTOR3   <>
  r4EngineSize  REAL4       ?
  vNav          DXVECTOR3   <>                          ;Right navigation light, the left one is mirrored
SHIP_TYPE ends

BOLT_FREE       equ   0
BOLT_LASER      equ   1                                 ;Player laser
BOLT_ENEMY      equ   2                                 ;Vorr laser
BOLT_TORPEDO    equ   3                                 ;Player torpedo

BOLT struct
  vPos          DXVECTOR3   <>
  vPrev         DXVECTOR3   <>                          ;Position of the last frame
  vVel          DXVECTOR3   <>
  r4Life        REAL4       ?
  r4Damage      REAL4       ?
  dKind         DWORD       ?                           ;BOLT_xxx
  dTarget       DWORD       ?                           ;Torpedo: ship index or -1
BOLT ends

SHAPE_GLOW      equ   0
SHAPE_RING      equ   1
SHAPE_SPARK     equ   2

PARTICLE struct
  vPos          DXVECTOR3   <>
  vVel          DXVECTOR3   <>
  vColor        DXVECTOR3   <>                          ;HDR color at birth
  r4Life        REAL4       ?                           ;Seconds left, <= 0: free
  r4MaxLife     REAL4       ?
  r4Size0       REAL4       ?                           ;Size at birth
  r4Size1       REAL4       ?                           ;Size at the end
  dShape        DWORD       ?                           ;SHAPE_xxx
PARTICLE ends

ROCK struct
  vPos          DXVECTOR3   <>
  vVel          DXVECTOR3   <>
  vAxis         DXVECTOR3   <>
  r4Radius      REAL4       ?
  r4Angle       REAL4       ?
  r4Spin        REAL4       ?
  r4Seed        REAL4       ?
  r4Hp          REAL4       ?
  r4Flash       REAL4       ?
ROCK ends

HUD_RECT        equ   0                                 ;HUD shapes, see ps_hud
HUD_FRAME       equ   1
HUD_DISC        equ   2
HUD_RING        equ   3
HUD_BRACKETS    equ   4
HUD_ARROW       equ   5
HUD_DIAMOND     equ   6

DIFFICULTY struct
  pName           POINTER ?
  pInfo           POINTER ?
  r4EnemyDamage   REAL4   ?                             ;Factor of the Vorr bolt damage
  r4EnemyCool     REAL4   ?                             ;Factor of the time between Vorr shots
  r4EnemySpread   REAL4   ?                             ;Factor of the Vorr aim error
  r4EnemyTurn     REAL4   ?                             ;Factor of the Vorr turn rate
  r4EnemySpeed    REAL4   ?                             ;Factor of the Vorr speed
  r4EnemyHull     REAL4   ?                             ;Factor of the Vorr hull
  r4Recharge      REAL4   ?                             ;Shield recharge [1/s]
  r4RechargeDelay REAL4   ?                             ;Seconds after a hit before it recharges
  sdRaiders       SDWORD  ?                             ;Raiders per wave added
  dTorpedoes      DWORD   ?                             ;At the start
  dScorePct       DWORD   ?                             ;Score in percent
  dBastionStep    DWORD   ?                             ;Waves per additional bastion
  dBastionMax     DWORD   ?                             ;Bastions per wave at most
DIFFICULTY ends
DIFF_LEVELS     equ   6
DIFF_DEFAULT    equ   3                                 ;Pilot

GS_TITLE        equ   0                                 ;Game states
GS_PLAY         equ   1
GS_DEAD         equ   2

MAX_SHIPS       equ   24                                ;Index 0 is the player
MAX_BOLTS       equ   256
MAX_PARTICLES   equ   4096                              ;Power of 2 (ring buffer)
MAX_ROCKS       equ   48
MAX_SPRITES     equ   MAX_PARTICLES + MAX_BOLTS + 768
MAX_MESH_VERTS  equ   8192
STARS           equ   3000
DUST            equ   700

ROCK_SEGMENTS   equ   32                                ;Finer, the rocks are smooth shaded
ROCK_SIDES      equ   20
ROCK_VERTICES   equ   (ROCK_SEGMENTS + 1)*(ROCK_SIDES + 1)
ROCK_INDICES    equ   ROCK_SEGMENTS*ROCK_SIDES*6
ROCK_FIELD      equ   600                               ;Half size of the cube around the player

PLAYER_HULL     equ   100
PLAYER_SHIELD   equ   100
MAX_TORPEDOES   equ   10

TEXT_WHITE      equ   0FFFFFFFFh
TEXT_DIM        equ   0B0C0D0E0h
TEXT_CYAN       equ   0FF60E0FFh
TEXT_YELLOW     equ   0FFFFD040h
TEXT_RED        equ   0FFFF5040h

.const
szPosition  CHRA  "POSITION", 0
szColor     CHRA  "COLOR", 0
szNormalSem CHRA  "NORMAL", 0
r4CosSmooth REAL4 0.6428                                  ;cos(SMOOTH_ANGLE = 50 degrees)
r4Tiny      REAL4 1.0e-20
szTexCoord  CHRA  "TEXCOORD", 0
MeshLayout  D3D11_INPUT_ELEMENT_DESC \
              {offset szPosition, 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, MVERTEX.Pos, \
               D3D11_INPUT_PER_VERTEX_DATA, 0}, \
              {offset szColor, 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, MVERTEX.Col, \
               D3D11_INPUT_PER_VERTEX_DATA, 0}, \
              {offset szNormalSem, 0, DXGI_FORMAT_R32G32B32_FLOAT, 1, 0, \
               D3D11_INPUT_PER_VERTEX_DATA, 0}          ;Stream 1: smoothed normals (DXVECTOR3)
SpriteLayout D3D11_INPUT_ELEMENT_DESC \
              {offset szTexCoord, 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, SPRITE.vA, \
               D3D11_INPUT_PER_INSTANCE_DATA, 1}, \
              {offset szTexCoord, 1, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, SPRITE.vB, \
               D3D11_INPUT_PER_INSTANCE_DATA, 1}, \
              {offset szTexCoord, 2, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, SPRITE.vC, \
               D3D11_INPUT_PER_INSTANCE_DATA, 1}

;Ship models, made by DxSpaceGame_Ships.py. They are searched in the folder of the executable
;first, then in szShipDir (relative to the executable), then the embedded copy (RCDATA
;resource, see DxSpaceGame.rc) is used. Forward is +z, up is +y, right is +x.
;The power of a material is the material w of the vertices: < 2 = gloss, 2..10 = light,
;>= 10 = engine (glows with the throttle).
CStr szShipDir,   "..\..\..\..\Resources\X\"
CStr szKestrelX,  "Ship.x"                     ;Player ship; embedded copy = Kestrel.x
CStr szRaiderX,   "VorrRaider.x"
CStr szBastionX,  "VorrBastion.x"

RockColor       DXVECTOR4 {0.42, 0.37, 0.33, 0.05}

AbsMask         DWORD     7FFFFFFFh, 7FFFFFFFh, 7FFFFFFFh, 7FFFFFFFh
vWorldUp        DXVECTOR3 {0.0, 1.0, 0.0}
vSunDir         DXVECTOR4 {0.62, 0.35, 0.70, 0.0}       ;Direction to the sun (normalized)
vZero3          DXVECTOR3 {0.0, 0.0, 0.0}
vFireColor      DXVECTOR3 {3.0, 1.3, 0.35}
vVorrColor      DXVECTOR3 {0.8, 3.0, 0.9}
vDustColor      DXVECTOR3 {0.9, 0.75, 0.6}
vFlashColor     DXVECTOR3 {8.0, 6.0, 4.5}
vRingColor      DXVECTOR3 {1.2, 1.1, 1.8}
vSparkColor     DXVECTOR3 {5.0, 3.6, 2.2}
vLaserColor     DXVECTOR4 {0.6, 2.2, 5.0, 0.0}          ;Player
vEnemyLaser     DXVECTOR4 {0.8, 5.0, 1.0, 0.0}          ;Vorr
vTorpedoColor   DXVECTOR3 {2.5, 3.0, 6.0}
vTrailColor     DXVECTOR3 {0.25, 0.35, 0.9}
vNavRed         DXVECTOR3 {2.0, 0.15, 0.1}              ;Navigation lights
vNavGreen       DXVECTOR3 {0.15, 2.0, 0.35}
vNavWhite       DXVECTOR3 {7.0, 7.0, 7.0}
vNavVorr        DXVECTOR3 {3.0, 1.3, 0.15}
r4TwoPi         REAL4     6.2831853
r4Pi            REAL4     3.1415927
r4HalfPi        REAL4     1.5707963
r4EmitStep      REAL4     0.016666667                   ;Particle emission: 60 per second
dRockSegments   DWORD     ROCK_SEGMENTS
dRockSides      DWORD     ROCK_SIDES

.data
Setup       D3D11_SETUP   {}                            ;Current settings

;Ship types, indexed by SHIP_xxx
ShipTypes   SHIP_TYPE {}                                ;SHIP_NONE
            SHIP_TYPE {100.0, 2.6, 60.0, 1.3, 420.0, 10.0, 0.0, 0.11, 0, offset szKestrel, 0, 0, \
                       {3.42, -0.05, 0.98}, {1.05, 0.04, -2.85}, {0.3, 0.8, 1.0}, 0.75,                        {3.58, -0.05, -2.15}}
            SHIP_TYPE {30.0, 2.8, 15.5, 1.3, 260.0, 6.0, 300.0, 0.7, 100, offset szRaider, 0, 0, \
                       {2.5, 0.55, 2.9}, {0.0, 0.0, -1.9}, {0.5, 1.0, 0.3}, 1.1,                        {1.95, 0.24, -0.85}}
            SHIP_TYPE {160.0, 6.0, 7.0, 0.55, 230.0, 10.0, 360.0, 1.3, 400, offset szBastion, \
                       0, 0, {3.8, 0.0, 2.75}, {1.05, 0.1, -4.55}, {0.4, 1.0, 0.3}, 1.6,                        {3.75, 0.35, -1.0}}

;Game state
dGameState      DWORD   GS_TITLE
dScore          DWORD   0
dWave           DWORD   0
dTorpedoes      DWORD   0
dTarget         DWORD   -1                              ;Ship index or -1
dKills          DWORD   0
r4GameTime      REAL4   0.0
r4StateTime     REAL4   0.0                             ;Time in the current state
r4WaveDelay     REAL4   0.0                             ;> 0: next wave after this time
r4MsgTime       REAL4   0.0                             ;Center message
pMessage        POINTER NULL
r4HitFlash      REAL4   0.0
r4Throttle      REAL4   0.6
r4Boost         REAL4   1.0
r4EmitAcc       REAL4   0.0
bEmitTick       DWORD   FALSE
dPartNext       DWORD   0
dBoltNext       DWORD   0

;Input of the current frame
r4InYaw         REAL4   0.0                             ;-1 .. +1
r4InPitch       REAL4   0.0
r4InRoll        REAL4   0.0
r4InThrottle    REAL4   0.0                             ;Change per second
r4KeyYaw        REAL4   0.0                             ;Keyboard steering ramps -1 .. +1 (KeyRamp)
r4KeyPitch      REAL4   0.0
r4KeyRoll       REAL4   0.0
r4KeyDt         REAL4   0.0                             ;Time step for KeyRamp, set by Move
bInFire         DWORD   FALSE
bInTorpedo      DWORD   FALSE
bInBoost        DWORD   FALSE
r4MouseX        REAL4   0.0                             ;Virtual stick of the mouse steering
r4MouseY        REAL4   0.0
bMouseSteer     DWORD   TRUE

;Camera
vCamFwd         DXVECTOR3 {0.0, 0.0, 1.0}               ;Smoothed ship axes
vCamUp          DXVECTOR3 {0.0, 1.0, 0.0}
vCamEye         DXVECTOR3 {0.0, 0.0, 0.0}

;Sprite list of the frame
dSprites        DWORD   0
dPartFirst      DWORD   0
dPartCount      DWORD   0
dBeamFirst      DWORD   0
dBeamCount      DWORD   0
dHudFirst       DWORD   0
dHudCount       DWORD   0
r4ScreenW       REAL4   1.0
r4ScreenH       REAL4   1.0

CStr szKestrel, "KESTREL"
CStr szRaider, "VORR RAIDER"
CStr szBastion, "VORR BASTION"

;Difficulty levels
CStr szTrainee, "TRAINEE"
CStr szRookie,  "ROOKIE"
CStr szCadet,   "CADET"
CStr szPilot,   "PILOT"
CStr szAce,     "ACE"
CStr szLegend,  "LEGEND"
CStr szRelaxed, "relaxed"
CStr szVeryEasy, "very easy"
CStr szEasy,    "easy"
CStr szNormal,  "normal"
CStr szHard,    "hard"
CStr szInsane,  "insane"
;                          Name            Info            Dmg  Cool Sprd Turn Spd  Hull Rech  Wait Raid Torp Score BStep BMax
Difficulties    DIFFICULTY {offset szTrainee, offset szRelaxed, 0.15, 3.0, 3.5, 0.55, 0.6, 0.5, 30.0, 1.0, -2, 20, 20, 4, 2}
                DIFFICULTY {offset szRookie,  offset szVeryEasy, 0.3, 2.2, 2.8, 0.65, 0.7, 0.6, 24.0, 1.5, -2, 14, 35, 3, 3}
                DIFFICULTY {offset szCadet,   offset szEasy,    0.5, 1.6, 2.0, 0.8,  0.8, 0.75, 18.0, 2.0, -1, 10, 50, 2, 4}
                DIFFICULTY {offset szPilot,   offset szNormal,  1.0, 1.0, 1.0, 1.0,  0.9, 1.0,  12.0, 3.0,  0,  6, 100, 2, 4}
                DIFFICULTY {offset szAce,     offset szHard,    1.4, 0.75, 0.6, 1.2, 1.05, 1.25, 8.0, 4.0,  1,  4, 150, 2, 4}
                DIFFICULTY {offset szLegend,  offset szInsane,  1.8, 0.55, 0.4, 1.35, 1.15, 1.5, 5.0, 5.0,  3,  3, 250, 2, 4}
dDifficulty     DWORD   DIFF_DEFAULT                    ;Selected level
dGameDiff       DWORD   DIFF_DEFAULT                    ;Level of the running game
dHiScores       DWORD   DIFF_LEVELS dup(0)              ;High score of each level
bBoosting       DWORD   FALSE                           ;Afterburner on in the last frame
bPadActive      DWORD   FALSE                           ;XInput pad connected

.data?
Ships           SHIP        MAX_SHIPS dup(<>)
Bolts           BOLT        MAX_BOLTS dup(<>)
Particles       PARTICLE    MAX_PARTICLES dup(<>)
Rocks           ROCK        MAX_ROCKS dup(<>)
Sprites         SPRITE      MAX_SPRITES dup(<>)
MeshVertices    MVERTEX     MAX_MESH_VERTS dup(<>)
MeshNormals     DXVECTOR3   MAX_MESH_VERTS dup(<>)      ;Smoothed vertex normals of the ships
FaceArea        DXVECTOR3   MAX_MESH_VERTS/3 + 1 dup(<>)
FaceUnit        DXVECTOR3   MAX_MESH_VERTS/3 + 1 dup(<>)
szIniPath       CHR         MAX_PATH dup(?)
RockVertices    MVERTEX     ROCK_VERTICES dup(<>)
RockIndices     WORD        ROCK_INDICES dup(?)
FrameConst           FRAME_CONSTANTS <>
ObjConst        OBJECT_CONSTANTS <>
PostConst       POST_CONSTANTS <>


; --------------------------------------------------------------------------------------------------
; Object:     Application
; Purpose:    The game: Direct3D resources, input, camera, rendering and HUD.

Object Application,, D3D11App
  RedefineMethod    CreateScene
  RedefineMethod    Done
  RedefineMethod    Move,           REAL4
  RedefineMethod    ReleaseScene
  RedefineMethod    Render
  RedefineMethod    ResizeScene
  VirtualMethod     BuildHud
  VirtualMethod     CompileVS,      POINTER, POINTER, DWORD, POINTER, POINTER
  VirtualMethod     RenderText
  VirtualMethod     PostPass,       POINTER, POINTER, POINTER, POINTER, REAL4, REAL4
  VirtualMethod     ReadInput
  VirtualMethod     TextCentered,   POINTER, SDWORD, POINTER, DWORD
  VirtualMethod     UpdateCamera,   REAL4

  RedefineMethod    OnCommand,      WPARAM, LPARAM
  RedefineMethod    OnKeyDown,      WPARAM, LPARAM
  VirtualEvent      OnActivateApp,  WM_ACTIVATEAPP

  DefineVariable    pInput,         $ObjPtr(DirectInput8),  NULL
  DefineVariable    pFont,          $ObjPtr(D3D11Font),     NULL
  DefineVariable    pBigFont,       $ObjPtr(D3D11Font),     NULL
  DefineVariable    pCamera,        $ObjPtr(D3D11Camera),   NULL
  DefineVariable    pVSQuad,        POINTER,    NULL    ;Shaders
  DefineVariable    pPSSky,         POINTER,    NULL
  DefineVariable    pVSStar,        POINTER,    NULL
  DefineVariable    pPSGlow,        POINTER,    NULL
  DefineVariable    pVSMesh,        POINTER,    NULL
  DefineVariable    pPSMesh,        POINTER,    NULL
  DefineVariable    pVSPart,        POINTER,    NULL
  DefineVariable    pVSBeam,        POINTER,    NULL
  DefineVariable    pVSDust,        POINTER,    NULL
  DefineVariable    pPSBeam,        POINTER,    NULL
  DefineVariable    pVSHud,         POINTER,    NULL
  DefineVariable    pPSHud,         POINTER,    NULL
  DefineVariable    pPSBright,      POINTER,    NULL
  DefineVariable    pPSBlurH,       POINTER,    NULL
  DefineVariable    pPSBlurV,       POINTER,    NULL
  DefineVariable    pPSFinal,       POINTER,    NULL
  DefineVariable    pMeshLayout,    POINTER,    NULL    ;ID3D11InputLayout
  DefineVariable    pSpriteLayout,  POINTER,    NULL
  DefineVariable    pShipVB,        POINTER,    NULL    ;ID3D11Buffer
  DefineVariable    pShipNB,        POINTER,    NULL    ;ID3D11Buffer, smoothed normals
  DefineVariable    pRockVB,        POINTER,    NULL
  DefineVariable    pRockIB,        POINTER,    NULL
  DefineVariable    pSpriteVB,      POINTER,    NULL    ;Dynamic
  DefineVariable    pFrameCB,       POINTER,    NULL
  DefineVariable    pObjectCB,      POINTER,    NULL
  DefineVariable    pPostCB,        POINTER,    NULL
  DefineVariable    pSampler,       POINTER,    NULL    ;ID3D11SamplerState
  DefineVariable    pBlendAdd,      POINTER,    NULL    ;ID3D11BlendState
  DefineVariable    pBlendAlpha,    POINTER,    NULL
  DefineVariable    pNoDepth,       POINTER,    NULL    ;ID3D11DepthStencilState
  DefineVariable    pDepthRead,     POINTER,    NULL
  DefineVariable    pRSNoCull,      POINTER,    NULL    ;ID3D11RasterizerState
  DefineVariable    HdrTarget,      RENDER_TARGET, {}
  DefineVariable    DepthTarget,    RENDER_TARGET, {}
  DefineVariable    BloomA,         RENDER_TARGET, {}
  DefineVariable    BloomB,         RENDER_TARGET, {}
  DefineVariable    dLineHeight,    DWORD,      18
  DefineVariable    dBigHeight,     DWORD,      48
  DefineVariable    bActive,        DWORD,      TRUE    ;Application in the foreground
ObjectEnd


.code
; ==================================================================================================
;    Helpers
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  LocalOf
; Purpose:    Coordinates of a point in the frame of a ship (right, up, forward).
; Arguments:  Arg1: -> SHIP.
;             Arg2: -> DXVECTOR3 point in world space.
;             Arg3: -> DXVECTOR3 result.
; Return:     Nothing.

LocalOf proc uses xbx pShip:PSHIP, pPoint:POINTER, pOut:POINTER
  mov xbx, pShip
  mov xax, pPoint
  DXM_V3Load xmm0, xmm5, xax
  DXM_V3Load xmm1, xmm5, xbx, SHIP_POS
  subps xmm0, xmm1
  DXM_V3Load xmm1, xmm5, xbx, SHIP_RIGHT
  DXM_Dot3 xmm2, xmm0, xmm1, xmm5
  DXM_V3Load xmm1, xmm5, xbx, SHIP_UP
  DXM_Dot3 xmm3, xmm0, xmm1, xmm5
  DXM_V3Load xmm1, xmm5, xbx, SHIP_FWD
  DXM_Dot3 xmm4, xmm0, xmm1, xmm5
  mov xax, pOut
  movss [xax].DXVECTOR3.x, xmm2
  movss [xax].DXVECTOR3.y, xmm3
  movss [xax].DXVECTOR3.z, xmm4
  ret
LocalOf endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SetShipFrame
; Purpose:    Place a ship and point it in a direction, upright if possible.
; Arguments:  Arg1: -> SHIP.
;             Arg2: -> DXVECTOR3 position.
;             Arg3: -> DXVECTOR3 direction.
; Return:     Nothing.

SetShipFrame proc uses xbx pShip:PSHIP, pPos:POINTER, pDir:POINTER
  mov xbx, pShip
  invoke DXM_MatrixIdentity, addr [xbx].SHIP.mWorld
  invoke DXM_Vec3SafeNormalize, addr [xbx + SHIP_FWD], pDir, addr [xbx + SHIP_FWD]
  mov xax, pPos
  DXM_V3Load xmm0, xmm5, xax
  DXM_V3Store xbx, SHIP_POS, xmm0, xmm5
  ;A forward almost vertical needs another up vector
  movss xmm0, REAL4 ptr [xbx + SHIP_FWD + 4]
  movups xmm1, XMMWORD ptr AbsMask
  andps xmm0, xmm1
  comiss xmm0, $CReal4(0.95)
  .if !CARRY?
    m2m REAL4 ptr [xbx + SHIP_UP], $CReal4(1.0), eax
    mov REAL4 ptr [xbx + SHIP_UP + 4], 0
  .endif
  invoke DXM_MatrixOrthoNormalize, addr [xbx].SHIP.mWorld
  ret
SetShipFrame endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TurnShip
; Purpose:    Turn a ship around its own axes.
; Arguments:  Arg1: -> SHIP.
;             Arg2: Yaw angle (nose right).
;             Arg3: Pitch angle (nose down).
;             Arg4: Roll angle (left wing down).
; Return:     Nothing.

TurnShip proc uses xbx pShip:PSHIP, r4Yaw:REAL4, r4Pitch:REAL4, r4Roll:REAL4
  local mRot:DXMATRIX

  invoke DXM_MatrixRotationYawPitchRoll, addr mRot, r4Yaw, r4Pitch, r4Roll
  mov xbx, pShip
  invoke DXM_MatrixMultiply, addr [xbx].SHIP.mWorld, addr mRot, addr [xbx].SHIP.mWorld
  invoke DXM_MatrixOrthoNormalize, addr [xbx].SHIP.mWorld
  ret
TurnShip endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Approach
; Purpose:    Move a value towards a goal, by at most a step.
; Arguments:  Arg1: Value.
;             Arg2: Goal.
;             Arg3: Largest step (>= 0).
; Return:     xmm0 = New value.

Approach proc r4Value:REAL4, r4Goal:REAL4, r4Step:REAL4
  movss xmm0, r4Goal
  subss xmm0, r4Value
  movss xmm1, r4Step
  minss xmm0, xmm1
  xorps xmm2, xmm2
  subss xmm2, xmm1
  maxss xmm0, xmm2
  addss xmm0, r4Value
  ret
Approach endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ClampUnit
; Purpose:    Limit a value to -1 .. +1.
; Arguments:  Arg1: Value.
; Return:     xmm0 = Limited value.

ClampUnit proc r4Value:REAL4
  movss xmm0, r4Value
  minss xmm0, $CReal4(1.0)
  maxss xmm0, $CReal4(-1.0)
  ret
ClampUnit endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GetShipType
; Purpose:    Return the type information of a ship.
; Arguments:  Arg1: -> SHIP.
; Return:     xax -> SHIP_TYPE.

GetShipType proc pShip:PSHIP
  mov xax, pShip
  imul eax, [xax].SHIP.dType, sizeof SHIP_TYPE
  lea xcx, ShipTypes
  add xax, xcx
  ret
GetShipType endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GetDiff
; Purpose:    Return the difficulty level of the running game.
; Arguments:  None.
; Return:     xax -> DIFFICULTY.

GetDiff proc
  imul eax, dGameDiff, sizeof DIFFICULTY
  lea xcx, Difficulties
  add xax, xcx
  ret
GetDiff endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AddScore
; Purpose:    Add points to the score, scaled by the difficulty.
; Arguments:  Arg1: Points at the normal level.
; Return:     Nothing.

AddScore proc dPoints:DWORD
  invoke GetDiff
  mov eax, [xax].DIFFICULTY.dScorePct
  mul dPoints
  mov ecx, 100
  div ecx
  add dScore, eax
  ret
AddScore endp

include DxSpaceGame_Sound.inc

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  LoadSettings
; Purpose:    Read difficulty, high scores and options from DxSpaceGame.ini next to the EXE.
; Arguments:  None.
; Return:     Nothing.

INI_INT macro Key:req, Var:req
  invoke GetPrivateProfileInt, $OfsCStr("Game"), $OfsCStr(Key), Var, offset szIniPath
  mov Var, eax
endm

LoadSettings proc
  invoke DX_ModulePath, offset szIniPath, $OfsCStr("DxSpaceGame.ini")
  ;Old files: "Difficulty" 0..3 = Cadet .. Legend
  mov dDifficulty, DIFF_DEFAULT - 2
  INI_INT "Difficulty", dDifficulty
  add dDifficulty, 2
  INI_INT "Level", dDifficulty
  .if dDifficulty >= DIFF_LEVELS
    mov dDifficulty, DIFF_DEFAULT
  .endif
  INI_INT "Sound", bSoundOn
  INI_INT "InvertY", bPadInvertY
  INI_INT "MouseSteering", bMouseSteer
  INI_INT "HighScore1", dHiScores[8]
  INI_INT "HighScore2", dHiScores[12]
  INI_INT "HighScore3", dHiScores[16]
  INI_INT "HighScore4", dHiScores[20]
  INI_INT "HighTrainee", dHiScores[0]
  INI_INT "HighRookie", dHiScores[4]
  INI_INT "HighCadet", dHiScores[8]
  INI_INT "HighPilot", dHiScores[12]
  INI_INT "HighAce", dHiScores[16]
  INI_INT "HighLegend", dHiScores[20]
  m2m dGameDiff, dDifficulty, eax
  ret
LoadSettings endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SaveSettings
; Purpose:    Write difficulty, high scores and options to DxSpaceGame.ini.
; Arguments:  None.
; Return:     Nothing.

INI_PUT macro Key:req, Var:req
  invoke wsprintf, addr cValue, $OfsCStr("%u"), Var
  invoke WritePrivateProfileString, $OfsCStr("Game"), $OfsCStr(Key), addr cValue, offset szIniPath
endm

INI_DEL macro Key:req
  invoke WritePrivateProfileString, $OfsCStr("Game"), $OfsCStr(Key), NULL, offset szIniPath
endm

SaveSettings proc
  local cValue[16]:CHR

  .if szIniPath == 0
    ret
  .endif
  INI_DEL "Difficulty"
  INI_PUT "Level", dDifficulty
  INI_PUT "Sound", bSoundOn
  INI_PUT "InvertY", bPadInvertY
  INI_PUT "MouseSteering", bMouseSteer
  INI_DEL "HighScore1"
  INI_DEL "HighScore2"
  INI_DEL "HighScore3"
  INI_DEL "HighScore4"
  INI_PUT "HighTrainee", dHiScores[0]
  INI_PUT "HighRookie", dHiScores[4]
  INI_PUT "HighCadet", dHiScores[8]
  INI_PUT "HighPilot", dHiScores[12]
  INI_PUT "HighAce", dHiScores[16]
  INI_PUT "HighLegend", dHiScores[20]
  ret
SaveSettings endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SyncMenu
; Purpose:    Show the options in the Game menu.
; Arguments:  Arg1: Window handle.
; Return:     Nothing.

MENU_CHECK macro Id:req, Var:req
  mov eax, MF_BYCOMMAND or MF_UNCHECKED
  .if Var != FALSE
    mov eax, MF_BYCOMMAND or MF_CHECKED
  .endif
  invoke CheckMenuItem, hMenu, Id, eax
endm

SyncMenu proc hWnd:HWND
  local hMenu:HMENU

  mov hMenu, $invoke(GetMenu, hWnd)
  .if xax != 0
    mov eax, dDifficulty
    add eax, IDM_DIFF_0
    invoke CheckMenuRadioItem, hMenu, IDM_DIFF_0, IDM_DIFF_5, eax, MF_BYCOMMAND
    MENU_CHECK IDM_GAME_SOUND, bSoundOn
    MENU_CHECK IDM_GAME_INVERT, bPadInvertY
    MENU_CHECK IDM_GAME_MOUSE, bMouseSteer
  .endif
  ret
SyncMenu endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SetDifficulty
; Purpose:    Select a difficulty level for the next game; on the title it applies at once.
; Arguments:  Arg1: Level 0 .. DIFF_LEVELS - 1.
;             Arg2: Window handle (menu).
; Return:     Nothing.

SetDifficulty proc dLevel:DWORD, hWnd:HWND
  mov eax, dLevel
  .if eax < DIFF_LEVELS && eax != dDifficulty
    mov dDifficulty, eax
    .if dGameState == GS_PLAY
      c2m pMessage, $OfsCStr("NEW LEVEL NEXT GAME"), xax
      m2m r4MsgTime, $CReal4(2.0), eax
    .else
      m2m dGameDiff, dDifficulty, eax
    .endif
    OCall pSound::SoundMixer.Play, SND_BEEP, $CReal4(0.5), $CReal4(0.0), $CReal4(0.8)
    invoke SyncMenu, hWnd
    invoke SaveSettings
  .endif
  ret
SetDifficulty endp


; ==================================================================================================
;    Meshes
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  LoadShipMesh
; Purpose:    Read the first mesh of a ship model into a triangle list (XFile.ColorTriangles):
;             the vertex color is the diffuse color of the face material, its w is the material
;             power (see the ship models above).
; Arguments:  Arg1: -> MVERTEX output.
;             Arg2: Room in the output in vertices.
;             Arg3: -> File name. It is searched next to the executable, then in szShipDir.
;             Arg4: -> Name of the embedded copy (RCDATA), used when no file is found.
; Return:     eax = Number of vertices written, 0 if the model is missing or not valid.

LoadShipMesh proc uses xsi pOut:POINTER, dRoom:DWORD, pFileName:PSTRING, pResName:PSTRING
  local cPath[MAX_PATH]:CHR, cMsg[MAX_PATH + 64]:CHR, cRel[MAX_PATH]:CHR, xSize:XWORD
  local dCount:DWORD

  ;Next to the executable, else in ObjAsm\Resources\X
  invoke DX_ModulePath, addr cPath, pFileName
  invoke GetFileAttributes, addr cPath
  .if eax == INVALID_FILE_ATTRIBUTES
    invoke wsprintf, addr cRel, $OfsCStr("%s%s"), offset szShipDir, pFileName
    invoke DX_ModulePath, addr cPath, addr cRel
  .endif
  mov dCount, 0
  mov xsi, $New(XFile)
  OCall xsi::XFile.Init, NULL
  invoke GetFileAttributes, addr cPath
  .if eax != INVALID_FILE_ATTRIBUTES
    OCall xsi::XFile.Load, addr cPath
  .else
    ;Embedded copy
    invoke DX_GetResource, pResName, addr xSize
    .if xax != NULL
      OCall xsi::XFile.LoadMem, xax, DWORD ptr xSize
    .endif
  .endif
  .if eax != FALSE
    OCall xsi::XFile.ColorTriangles, pOut, dRoom      ;MVERTEX = XF_COLOR_VERTEX
    mov dCount, eax
  .endif
  Destroy xsi
  .if dCount == 0
    invoke wsprintf, addr cMsg, $OfsCStr("Ship model missing or not valid:", 13, 10, "%s"), \
                     addr cPath
    invoke MessageBox, 0, addr cMsg, offset szAppTitle, MB_OK or MB_ICONERROR
    xor eax, eax
  .else
    mov eax, dCount
  .endif
  ret
LoadShipMesh endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BuildRockMesh
; Purpose:    Unit sphere with indices; the vertex shader displaces it into an asteroid.
; Arguments:  None.
; Return:     Nothing.

BuildRockMesh proc uses xbx xdi
  local dSeg:DWORD, dSide:DWORD, r4SinA:REAL4, r4CosA:REAL4, r4SinB:REAL4, r4CosB:REAL4
  local r4Step:REAL4, dRow:DWORD

  lea xdi, RockVertices
  mov dSeg, 0
  .while dSeg <= ROCK_SEGMENTS
    fild dSeg
    fmul r4TwoPi
    fidiv dRockSegments
    fsincos
    fstp r4CosA
    fstp r4SinA
    mov dSide, 0
    .while dSide <= ROCK_SIDES
      fild dSide
      fmul r4Pi
      fidiv dRockSides
      fsub r4HalfPi
      fsincos
      fstp r4CosB
      fstp r4SinB
      fld r4CosB
      fmul r4CosA
      fstp [xdi].MVERTEX.Pos.x
      m2m [xdi].MVERTEX.Pos.y, r4SinB, eax
      fld r4CosB
      fmul r4SinA
      fstp [xdi].MVERTEX.Pos.z
      m2m [xdi].MVERTEX.Col.x, RockColor.x, eax
      m2m [xdi].MVERTEX.Col.y, RockColor.y, eax
      m2m [xdi].MVERTEX.Col.z, RockColor.z, eax
      m2m [xdi].MVERTEX.Col.w, RockColor.w, eax
      add xdi, sizeof MVERTEX
      inc dSide
    .endw
    inc dSeg
  .endw

  ;Two triangles per quad
  mov dRow, ROCK_SIDES + 1
  lea xdi, RockIndices
  xor ebx, ebx
  .while ebx < ROCK_SEGMENTS
    mov eax, dRow
    imul eax, ebx
    xor ecx, ecx
    .while ecx < ROCK_SIDES
      mov edx, eax
      add edx, dRow
      mov [xdi], ax
      inc eax
      mov [xdi + 2], ax
      mov [xdi + 4], dx
      mov [xdi + 6], dx
      mov [xdi + 8], ax
      inc edx
      mov [xdi + 10], dx
      add xdi, 12
      inc ecx
    .endw
    inc ebx
  .endw
  ret
BuildRockMesh endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SmoothNormals
; Purpose:    Smooth vertex normals of a triangle list (MVERTEX, 3 vertices per triangle): the
;             normals of all triangles that share the position of a vertex and meet its own
;             triangle at less than SMOOTH_ANGLE are added, weighted by their area. Sharper edges
;             stay sharp. The winding of the triangles doesn't matter (the shader turns the normal
;             to the visible side of the triangle).
; Arguments:  Arg1: -> MVERTEX array.
;             Arg2: Number of vertices.
;             Arg3: -> DXVECTOR3 output array, one normal per vertex.
; Return:     Nothing.

CORNER_MATCH macro Corner:req
  local @@Skip
  ucomiss xmm3, [xbx + Corner*sizeof MVERTEX].MVERTEX.Pos.x
  jne @@Skip
  ucomiss xmm4, [xbx + Corner*sizeof MVERTEX].MVERTEX.Pos.y
  jne @@Skip
  ucomiss xmm5, [xbx + Corner*sizeof MVERTEX].MVERTEX.Pos.z
  je @@Hit
@@Skip:
endm

SmoothNormals proc uses xbx xdi xsi pVerts:POINTER, dCount:DWORD, pNormals:POINTER
  local dTris:DWORD, dLeft:DWORD, dCorner:DWORD, pOut:POINTER
  local r4Bx:REAL4, r4By:REAL4, r4Bz:REAL4, r4Ax:REAL4, r4Ay:REAL4, r4Az:REAL4

  mov eax, dCount
  xor edx, edx
  mov ecx, 3
  div ecx
  mov dTris, eax
  .if eax == 0
    ret
  .endif

  ;Normal of each triangle: FaceArea = cross product (length = 2 * area), FaceUnit = unit length
  mov xsi, pVerts
  lea xdi, FaceArea
  lea xbx, FaceUnit
  mov ecx, dTris
  .repeat
    movss xmm0, [xsi + 2*sizeof MVERTEX].MVERTEX.Pos.x
    subss xmm0, [xsi].MVERTEX.Pos.x
    movss r4Bx, xmm0
    movss xmm0, [xsi + 2*sizeof MVERTEX].MVERTEX.Pos.y
    subss xmm0, [xsi].MVERTEX.Pos.y
    movss r4By, xmm0
    movss xmm0, [xsi + 2*sizeof MVERTEX].MVERTEX.Pos.z
    subss xmm0, [xsi].MVERTEX.Pos.z
    movss r4Bz, xmm0
    movss xmm0, [xsi + sizeof MVERTEX].MVERTEX.Pos.x
    subss xmm0, [xsi].MVERTEX.Pos.x
    movss xmm1, [xsi + sizeof MVERTEX].MVERTEX.Pos.y
    subss xmm1, [xsi].MVERTEX.Pos.y
    movss xmm2, [xsi + sizeof MVERTEX].MVERTEX.Pos.z
    subss xmm2, [xsi].MVERTEX.Pos.z
    movss xmm3, xmm1                                    ;x = a.y*b.z - a.z*b.y
    mulss xmm3, r4Bz
    movss xmm4, xmm2
    mulss xmm4, r4By
    subss xmm3, xmm4
    movss [xdi].DXVECTOR3.x, xmm3
    movss xmm3, xmm2                                    ;y = a.z*b.x - a.x*b.z
    mulss xmm3, r4Bx
    movss xmm4, xmm0
    mulss xmm4, r4Bz
    subss xmm3, xmm4
    movss [xdi].DXVECTOR3.y, xmm3
    movss xmm3, xmm0                                    ;z = a.x*b.y - a.y*b.x
    mulss xmm3, r4By
    movss xmm4, xmm1
    mulss xmm4, r4Bx
    subss xmm3, xmm4
    movss [xdi].DXVECTOR3.z, xmm3
    movss xmm0, [xdi].DXVECTOR3.x
    mulss xmm0, xmm0
    movss xmm1, [xdi].DXVECTOR3.y
    mulss xmm1, xmm1
    addss xmm0, xmm1
    movss xmm1, [xdi].DXVECTOR3.z
    mulss xmm1, xmm1
    addss xmm0, xmm1
    sqrtss xmm0, xmm0
    maxss xmm0, r4Tiny
    movss xmm1, [xdi].DXVECTOR3.x
    divss xmm1, xmm0
    movss [xbx].DXVECTOR3.x, xmm1
    movss xmm1, [xdi].DXVECTOR3.y
    divss xmm1, xmm0
    movss [xbx].DXVECTOR3.y, xmm1
    movss xmm1, [xdi].DXVECTOR3.z
    divss xmm1, xmm0
    movss [xbx].DXVECTOR3.z, xmm1
    add xsi, 3*sizeof MVERTEX
    add xdi, sizeof DXVECTOR3
    add xbx, sizeof DXVECTOR3
    dec ecx
  .until ZERO?

  ;Normal of each vertex
  mov xsi, pVerts                                       ;xsi -> vertex
  lea xdi, FaceUnit                                     ;xdi -> unit normal of its triangle
  m2m pOut, pNormals, xax
  mov dCorner, 0
  m2m dLeft, dCount, eax
  .repeat
    xorps xmm0, xmm0
    movss r4Ax, xmm0
    movss r4Ay, xmm0
    movss r4Az, xmm0
    movss xmm3, [xsi].MVERTEX.Pos.x
    movss xmm4, [xsi].MVERTEX.Pos.y
    movss xmm5, [xsi].MVERTEX.Pos.z
    mov xbx, pVerts                                     ;xbx -> other triangle
    lea xdx, FaceUnit
    lea xax, FaceArea
    mov ecx, dTris
@@Tri:
    CORNER_MATCH 0
    CORNER_MATCH 1
    CORNER_MATCH 2
    jmp @@Next
@@Hit:
    movss xmm0, [xdi].DXVECTOR3.x                       ;d = cos of the angle between them
    mulss xmm0, [xdx].DXVECTOR3.x
    movss xmm1, [xdi].DXVECTOR3.y
    mulss xmm1, [xdx].DXVECTOR3.y
    addss xmm0, xmm1
    movss xmm1, [xdi].DXVECTOR3.z
    mulss xmm1, [xdx].DXVECTOR3.z
    addss xmm0, xmm1
    movss xmm1, xmm0                                    ;|d|
    xorps xmm2, xmm2
    subss xmm2, xmm0
    maxss xmm1, xmm2
    comiss xmm1, r4CosSmooth
    jb @@Next
    xorps xmm2, xmm2
    comiss xmm0, xmm2
    movss xmm0, r4Ax
    movss xmm1, r4Ay
    movss xmm2, r4Az
    jb @@Neg                                            ;Opposite winding
    addss xmm0, [xax].DXVECTOR3.x
    addss xmm1, [xax].DXVECTOR3.y
    addss xmm2, [xax].DXVECTOR3.z
    jmp @@Sum
@@Neg:
    subss xmm0, [xax].DXVECTOR3.x
    subss xmm1, [xax].DXVECTOR3.y
    subss xmm2, [xax].DXVECTOR3.z
@@Sum:
    movss r4Ax, xmm0
    movss r4Ay, xmm1
    movss r4Az, xmm2
@@Next:
    add xbx, 3*sizeof MVERTEX
    add xdx, sizeof DXVECTOR3
    add xax, sizeof DXVECTOR3
    dec ecx
    jnz @@Tri

    mov xcx, pOut
    movss xmm0, r4Ax
    mulss xmm0, xmm0
    movss xmm1, r4Ay
    mulss xmm1, xmm1
    addss xmm0, xmm1
    movss xmm1, r4Az
    mulss xmm1, xmm1
    addss xmm0, xmm1
    sqrtss xmm0, xmm0
    comiss xmm0, r4Tiny
    .if CARRY?                                          ;Degenerate: own triangle
      m2m [xcx].DXVECTOR3.x, [xdi].DXVECTOR3.x, eax
      m2m [xcx].DXVECTOR3.y, [xdi].DXVECTOR3.y, eax
      m2m [xcx].DXVECTOR3.z, [xdi].DXVECTOR3.z, eax
    .else
      movss xmm1, r4Ax
      divss xmm1, xmm0
      movss [xcx].DXVECTOR3.x, xmm1
      movss xmm1, r4Ay
      divss xmm1, xmm0
      movss [xcx].DXVECTOR3.y, xmm1
      movss xmm1, r4Az
      divss xmm1, xmm0
      movss [xcx].DXVECTOR3.z, xmm1
    .endif
    add pOut, sizeof DXVECTOR3
    add xsi, sizeof MVERTEX
    inc dCorner
    .if dCorner == 3
      mov dCorner, 0
      add xdi, sizeof DXVECTOR3
    .endif
    dec dLeft
  .until ZERO?
  ret
SmoothNormals endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BuildMeshes
; Purpose:    Load the models of all ship types into MeshVertices.
; Arguments:  None.
; Return:     eax = Number of vertices, 0 if a model could not be loaded.

LOAD_SHIP macro ShipType:req, FileName:req, ResName:req
  lea xcx, ShipTypes
  m2m [xcx + ShipType*sizeof SHIP_TYPE].SHIP_TYPE.dFirst, dTotal, eax
  mov eax, MAX_MESH_VERTS
  sub eax, dTotal
  mov dRoom, eax
  invoke LoadShipMesh, xdi, dRoom, offset FileName, $OfsCStr(ResName)
  .if eax == 0
    ret
  .endif
  lea xcx, ShipTypes
  mov [xcx + ShipType*sizeof SHIP_TYPE].SHIP_TYPE.dCount, eax
  mov dLoaded, eax
  mov eax, dTotal
  imul eax, sizeof DXVECTOR3
  lea xcx, MeshNormals
  add xax, xcx
  mov pNrm, xax
  invoke SmoothNormals, xdi, dLoaded, pNrm
  mov eax, dLoaded
  add dTotal, eax
  imul eax, sizeof MVERTEX
  add xdi, xax
endm

BuildMeshes proc uses xdi
  local dTotal:DWORD, dRoom:DWORD, dLoaded:DWORD, pNrm:POINTER

  lea xdi, MeshVertices
  mov dTotal, 0
  LOAD_SHIP SHIP_PLAYER, szKestrelX, "KESTREL_X"
  LOAD_SHIP SHIP_RAIDER, szRaiderX, "VORRRAIDER_X"
  LOAD_SHIP SHIP_BASTION, szBastionX, "VORRBASTION_X"
  mov eax, dTotal
  ret
BuildMeshes endp


; ==================================================================================================
;    Particles
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  SpawnParticle
; Purpose:    Start a particle. The oldest one is replaced when all are in use.
; Arguments:  Arg1: -> DXVECTOR3 position.
;             Arg2: -> DXVECTOR3 velocity.
;             Arg3: -> DXVECTOR3 HDR color.
;             Arg4: Lifetime in seconds.
;             Arg5: Size at birth.
;             Arg6: Size at the end.
;             Arg7: SHAPE_xxx.
; Return:     Nothing.

SpawnParticle proc uses xbx pPos:POINTER, pVel:POINTER, pColor:POINTER, r4Life:REAL4, \
                            r4Size0:REAL4, r4Size1:REAL4, dShape:DWORD
  mov eax, dPartNext
  lea ecx, [eax + 1]
  and ecx, MAX_PARTICLES - 1
  mov dPartNext, ecx
  imul eax, sizeof PARTICLE
  lea xbx, Particles
  add xbx, xax
  mov xax, pPos
  DXM_V3Load xmm0, xmm5, xax
  DXM_V3Store xbx, PARTICLE.vPos, xmm0, xmm5
  mov xax, pVel
  DXM_V3Load xmm0, xmm5, xax
  DXM_V3Store xbx, PARTICLE.vVel, xmm0, xmm5
  mov xax, pColor
  DXM_V3Load xmm0, xmm5, xax
  DXM_V3Store xbx, PARTICLE.vColor, xmm0, xmm5
  m2m [xbx].PARTICLE.r4Life, r4Life, eax
  m2m [xbx].PARTICLE.r4MaxLife, r4Life, eax
  m2m [xbx].PARTICLE.r4Size0, r4Size0, eax
  m2m [xbx].PARTICLE.r4Size1, r4Size1, eax
  m2m [xbx].PARTICLE.dShape, dShape, eax
  ret
SpawnParticle endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Explosion
; Purpose:    Flash, shock wave, fire and sparks.
; Arguments:  Arg1: -> DXVECTOR3 position.
;             Arg2: -> DXVECTOR3 velocity of the exploding object.
;             Arg3: Scale (1 = fighter).
;             Arg4: -> DXVECTOR3 fire color.
; Return:     Nothing.

Explosion proc uses xbx xdi pPos:POINTER, pVel:POINTER, r4Scale:REAL4, pColor:POINTER
  local vVel:DXVECTOR3, vColor:DXVECTOR3, r4A:REAL4, r4B:REAL4, r4Life:REAL4, r4Speed:REAL4

  ;Flash and ring
  movss xmm0, r4Scale
  mulss xmm0, $CReal4(7.0)
  movss r4A, xmm0
  movss xmm0, r4Scale
  mulss xmm0, $CReal4(14.0)
  movss r4B, xmm0
  invoke SpawnParticle, pPos, pVel, offset vFlashColor, $CReal4(0.3), r4A, r4B, SHAPE_GLOW
  movss xmm0, r4Scale
  mulss xmm0, $CReal4(2.0)
  movss r4A, xmm0
  movss xmm0, r4Scale
  mulss xmm0, $CReal4(26.0)
  movss r4B, xmm0
  invoke SpawnParticle, pPos, pVel, offset vRingColor, $CReal4(0.7), r4A, r4B, SHAPE_RING

  ;Fire puffs that grow and fade
  xor ebx, ebx
  .while ebx < 26
    invoke DXM_RandUnit, addr vVel
    invoke DXM_RandRange, $CReal4(4.0), $CReal4(24.0)
    mulss xmm0, r4Scale
    movss r4Speed, xmm0
    invoke DXM_Vec3MulAdd, addr vVel, pVel, addr vVel, r4Speed
    invoke DXM_RandRange, $CReal4(0.4), $CReal4(1.0)
    mov xax, pColor
    DXM_V3Load xmm1, xmm5, xax
    DXM_Splat xmm0
    mulps xmm1, xmm0
    lea xax, vColor
    DXM_V3Store xax, 0, xmm1, xmm5
    invoke DXM_RandRange, $CReal4(0.6), $CReal4(1.5)
    movss r4Life, xmm0
    invoke DXM_RandRange, $CReal4(1.2), $CReal4(2.4)
    mulss xmm0, r4Scale
    movss r4A, xmm0
    mulss xmm0, $CReal4(2.2)
    movss r4B, xmm0
    invoke SpawnParticle, pPos, addr vVel, addr vColor, r4Life, r4A, r4B, SHAPE_GLOW
    inc ebx
  .endw

  ;Fast sparks
  xor ebx, ebx
  .while ebx < 18
    invoke DXM_RandUnit, addr vVel
    invoke DXM_RandRange, $CReal4(35.0), $CReal4(90.0)
    mulss xmm0, r4Scale
    movss r4Speed, xmm0
    invoke DXM_Vec3MulAdd, addr vVel, pVel, addr vVel, r4Speed
    invoke DXM_RandRange, $CReal4(0.3), $CReal4(0.9)
    movss r4Life, xmm0
    movss xmm0, r4Scale
    mulss xmm0, $CReal4(0.45)
    movss r4A, xmm0
    invoke SpawnParticle, pPos, addr vVel, offset vSparkColor, r4Life, r4A, $CReal4(0.05), \
                          SHAPE_SPARK
    inc ebx
  .endw
  ret
Explosion endp

; --------------------------------------------------------------------------------------------------
; Procedure:  HitSparks
; Purpose:    Small flash and sparks where a bolt hits.
; Arguments:  Arg1: -> DXVECTOR3 position.
;             Arg2: -> DXVECTOR3 color of the flash.
; Return:     Nothing.

HitSparks proc uses xbx pPos:POINTER, pColor:POINTER
  local vVel:DXVECTOR3, r4Life:REAL4

  invoke SpawnParticle, pPos, offset vZero3, pColor, $CReal4(0.15), $CReal4(2.5), $CReal4(0.5), \
                        SHAPE_GLOW
  xor ebx, ebx
  .while ebx < 7
    invoke DXM_RandUnit, addr vVel
    invoke DXM_RandRange, $CReal4(10.0), $CReal4(40.0)
    DXM_Splat xmm0
    lea xax, vVel
    DXM_V3Load xmm1, xmm5, xax
    mulps xmm1, xmm0
    DXM_V3Store xax, 0, xmm1, xmm5
    invoke DXM_RandRange, $CReal4(0.15), $CReal4(0.45)
    movss r4Life, xmm0
    invoke SpawnParticle, pPos, addr vVel, offset vSparkColor, r4Life, $CReal4(0.3), \
                          $CReal4(0.05), SHAPE_SPARK
    inc ebx
  .endw
  ret
HitSparks endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EmitEngines
; Purpose:    Exhaust particles behind the engines of a ship.
; Arguments:  Arg1: -> SHIP.
; Return:     Nothing.

EmitEngines proc uses xbx xdi pShip:PSHIP
  local vLocal:DXVECTOR3, vPos:DXVECTOR3, vVel:DXVECTOR3, vColor:DXVECTOR3, r4Size:REAL4
  local dSide:DWORD

  mov xbx, pShip
  invoke GetShipType, xbx
  mov xdi, xax
  ;Color and size grow with the engine glow
  movss xmm0, [xbx].SHIP.r4Glow
  mulss xmm0, $CReal4(0.45)
  DXM_Splat xmm0
  DXM_V3Load xmm1, xmm5, xdi, SHIP_TYPE.vEngineColor
  mulps xmm1, xmm0
  lea xax, vColor
  DXM_V3Store xax, 0, xmm1, xmm5
  movss xmm0, [xdi].SHIP_TYPE.r4EngineSize
  mulss xmm0, [xbx].SHIP.r4Glow
  movss r4Size, xmm0
  ;Velocity: most of the ship velocity, backwards
  movss xmm0, [xbx].SHIP.r4Speed
  mulss xmm0, $CReal4(0.8)
  subss xmm0, $CReal4(6.0)
  DXM_Splat xmm0
  DXM_V3Load xmm1, xmm5, xbx, SHIP_FWD
  mulps xmm1, xmm0
  lea xax, vVel
  DXM_V3Store xax, 0, xmm1, xmm5

  mov dSide, 0
  .repeat
    DXM_V3Load xmm0, xmm5, xdi, SHIP_TYPE.vEngine
    lea xax, vLocal
    DXM_V3Store xax, 0, xmm0, xmm5
    .if dSide != 0
      xor vLocal.x, 80000000h
    .endif
    invoke DXM_Vec3TransformCoord, addr vPos, addr vLocal, addr [xbx].SHIP.mWorld
    invoke SpawnParticle, addr vPos, addr vVel, addr vColor, $CReal4(0.25), r4Size, \
                          $CReal4(0.1), SHAPE_GLOW
    inc dSide
  .until (dSide > 1) || ([xdi].SHIP_TYPE.vEngine.x == 0)
  ret
EmitEngines endp

; --------------------------------------------------------------------------------------------------
; Procedure:  UpdateParticles
; Purpose:    Move the particles and age them.
; Arguments:  Arg1: Time step.
; Return:     Nothing.

UpdateParticles proc uses xbx xdi r4Dt:REAL4
  local r4Keep:REAL4

  ;Drag: v *= 1 - 1.5 dt
  movss xmm0, r4Dt
  mulss xmm0, $CReal4(1.5)
  movss xmm1, $CReal4(1.0)
  subss xmm1, xmm0
  xorps xmm0, xmm0
  maxss xmm1, xmm0
  movss r4Keep, xmm1
  lea xbx, Particles
  xor edi, edi
  .while edi < MAX_PARTICLES
    movss xmm0, [xbx].PARTICLE.r4Life
    xorps xmm1, xmm1
    comiss xmm0, xmm1
    .if !ZERO? && !CARRY?
      subss xmm0, r4Dt
      movss [xbx].PARTICLE.r4Life, xmm0
      DXM_V3Load xmm0, xmm5, xbx, PARTICLE.vVel
      DXM_V3Load xmm1, xmm5, xbx, PARTICLE.vPos
      movss xmm2, r4Dt
      DXM_Splat xmm2
      mulps xmm2, xmm0
      addps xmm1, xmm2
      DXM_V3Store xbx, PARTICLE.vPos, xmm1, xmm5
      movss xmm2, r4Keep
      DXM_Splat xmm2
      mulps xmm0, xmm2
      DXM_V3Store xbx, PARTICLE.vVel, xmm0, xmm5
    .endif
    add xbx, sizeof PARTICLE
    inc edi
  .endw
  ret
UpdateParticles endp


; ==================================================================================================
;    Sprites
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  NextSprite
; Purpose:    Reserve the next sprite of the frame.
; Arguments:  None.
; Return:     xax -> SPRITE or NULL if the list is full.

NextSprite proc
  mov eax, dSprites
  .if eax >= MAX_SPRITES
    xor eax, eax
    ret
  .endif
  inc dSprites
  imul eax, sizeof SPRITE
  lea xcx, Sprites
  add xax, xcx
  ret
NextSprite endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AddPart
; Purpose:    Add a camera facing sprite.
; Arguments:  Arg1: -> DXVECTOR3 position.
;             Arg2: Size (half width).
;             Arg3: -> DXVECTOR3 HDR color.
;             Arg4: SHAPE_xxx.
; Return:     Nothing.

AddPart proc pPos:POINTER, r4Size:REAL4, pColor:POINTER, dShape:DWORD
  invoke NextSprite
  .if xax != NULL
    mov xcx, pPos
    DXM_V3Load xmm0, xmm5, xcx
    DXM_V3Store xax, SPRITE.vA, xmm0, xmm5
    m2m [xax].SPRITE.vA.w, r4Size, edx
    cvtsi2ss xmm0, dShape
    movss [xax].SPRITE.vB.x, xmm0
    mov xcx, pColor
    DXM_V3Load xmm0, xmm5, xcx
    DXM_V3Store xax, SPRITE.vC, xmm0, xmm5
    m2m [xax].SPRITE.vC.w, $CReal4(1.0), edx
  .endif
  ret
AddPart endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AddBeam
; Purpose:    Add a camera facing beam.
; Arguments:  Arg1: -> DXVECTOR3 start.
;             Arg2: -> DXVECTOR3 end.
;             Arg3: Half width.
;             Arg4: -> DXVECTOR3 HDR color.
; Return:     Nothing.

AddBeam proc pP0:POINTER, pP1:POINTER, r4Width:REAL4, pColor:POINTER
  invoke NextSprite
  .if xax != NULL
    mov xcx, pP0
    DXM_V3Load xmm0, xmm5, xcx
    DXM_V3Store xax, SPRITE.vA, xmm0, xmm5
    m2m [xax].SPRITE.vA.w, r4Width, edx
    mov xcx, pP1
    DXM_V3Load xmm0, xmm5, xcx
    DXM_V3Store xax, SPRITE.vB, xmm0, xmm5
    mov xcx, pColor
    DXM_V3Load xmm0, xmm5, xcx
    DXM_V3Store xax, SPRITE.vC, xmm0, xmm5
    m2m [xax].SPRITE.vC.w, $CReal4(1.0), edx
  .endif
  ret
AddBeam endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AddHud
; Purpose:    Add a HUD shape.
; Arguments:  Arg1: Center x in pixels.
;             Arg2: Center y in pixels.
;             Arg3: Half width in pixels.
;             Arg4: Half height in pixels.
;             Arg5: HUD_xxx shape.
;             Arg6: Line thickness in pixels.
;             Arg7: Rotation angle (radians, clockwise on screen).
;             Arg8: Color 0AARRGGBBh.
; Return:     Nothing.

AddHud proc r4X:REAL4, r4Y:REAL4, r4HW:REAL4, r4HH:REAL4, dShape:DWORD, r4Thick:REAL4, \
            r4Angle:REAL4, dColor:DWORD
  invoke NextSprite
  .if xax != NULL
    m2m [xax].SPRITE.vA.x, r4X, edx
    m2m [xax].SPRITE.vA.y, r4Y, edx
    m2m [xax].SPRITE.vA.z, r4HW, edx
    m2m [xax].SPRITE.vA.w, r4HH, edx
    cvtsi2ss xmm0, dShape
    movss [xax].SPRITE.vB.x, xmm0
    m2m [xax].SPRITE.vB.y, r4Thick, edx
    m2m [xax].SPRITE.vB.z, r4Angle, edx
    mov [xax].SPRITE.vB.w, 0
    movss xmm1, $CReal4(0.0039215686)                   ;1/255
    mov edx, dColor
    movzx ecx, dl
    cvtsi2ss xmm0, ecx
    mulss xmm0, xmm1
    movss [xax].SPRITE.vC.z, xmm0
    movzx ecx, dh
    cvtsi2ss xmm0, ecx
    mulss xmm0, xmm1
    movss [xax].SPRITE.vC.y, xmm0
    shr edx, 16
    movzx ecx, dl
    cvtsi2ss xmm0, ecx
    mulss xmm0, xmm1
    movss [xax].SPRITE.vC.x, xmm0
    movzx ecx, dh
    cvtsi2ss xmm0, ecx
    mulss xmm0, xmm1
    movss [xax].SPRITE.vC.w, xmm0
  .endif
  ret
AddHud endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Project
; Purpose:    Project a point to the screen with FrameConst.mViewProj.
; Arguments:  Arg1: -> DXVECTOR3 point.
;             Arg2: -> DXVECTOR3 result: x, y in pixels, z = clip w (distance along the view).
;                   Points behind the camera are mirrored, so their direction from the center
;                   of the screen is right for edge markers.
; Return:     eax = TRUE if the point is in front of the camera.

Project proc pPos:POINTER, pOut:POINTER
  mov xax, pPos
  DXM_V3Load xmm0, xmm5, xax
  movaps xmm1, xmm0
  DXM_Splat xmm1                                            ;x
  movaps xmm2, xmm0
  shufps xmm2, xmm2, 55h                                ;y
  shufps xmm0, xmm0, 0AAh                               ;z
  movups xmm3, XMMWORD ptr FrameConst.mViewProj._11
  mulps xmm1, xmm3
  movups xmm3, XMMWORD ptr FrameConst.mViewProj._21
  mulps xmm2, xmm3
  addps xmm1, xmm2
  movups xmm3, XMMWORD ptr FrameConst.mViewProj._31
  mulps xmm0, xmm3
  addps xmm1, xmm0
  movups xmm3, XMMWORD ptr FrameConst.mViewProj._41
  addps xmm1, xmm3                                      ;Clip x, y, z, w
  movaps xmm2, xmm1
  shufps xmm2, xmm2, 0FFh                               ;w
  mov xax, pOut
  movss [xax].DXVECTOR3.z, xmm2
  xor ecx, ecx
  comiss xmm2, $CReal4(0.5)
  .if !CARRY?
    inc ecx
  .endif
  movups xmm3, XMMWORD ptr AbsMask
  andps xmm2, xmm3
  maxss xmm2, $CReal4(0.001)
  DXM_Splat xmm2
  divps xmm1, xmm2                                      ;NDC
  ;x = (ndc.x + 1) * W / 2, y = (1 - ndc.y) * H / 2
  movss xmm0, xmm1
  addss xmm0, $CReal4(1.0)
  mulss xmm0, r4ScreenW
  mulss xmm0, $CReal4(0.5)
  movss [xax].DXVECTOR3.x, xmm0
  shufps xmm1, xmm1, 55h
  movss xmm0, $CReal4(1.0)
  subss xmm0, xmm1
  mulss xmm0, r4ScreenH
  mulss xmm0, $CReal4(0.5)
  movss [xax].DXVECTOR3.y, xmm0
  mov eax, ecx
  ret
Project endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ShipLights
; Purpose:    Add the glowing engine nozzles and the navigation lights of a ship to the sprites.
; Arguments:  Arg1: -> SHIP.
;             Arg2: Ship index (shifts the blinking of the Vorr lights).
; Return:     Nothing.

ShipLights proc uses xbx xdi pShip:PSHIP, dIndex:DWORD
  local vLocal:DXVECTOR3, vPos:DXVECTOR3, vColor:DXVECTOR3, r4Size:REAL4, dSide:DWORD
  local r4Blink:REAL4, pColor:POINTER

  mov xbx, pShip
  invoke GetShipType, xbx
  mov xdi, xax
  ;Engine cores: a hot glow in each nozzle, brighter with the throttle
  movss xmm0, [xbx].SHIP.r4Glow
  mulss xmm0, $CReal4(1.1)
  DXM_Splat xmm0
  DXM_V3Load xmm1, xmm5, xdi, SHIP_TYPE.vEngineColor
  mulps xmm1, xmm0
  lea xax, vColor
  DXM_V3Store xax, 0, xmm1, xmm5
  movss xmm0, [xdi].SHIP_TYPE.r4EngineSize
  mulss xmm0, $CReal4(0.9)
  movss r4Size, xmm0
  mov dSide, 0
  .repeat
    DXM_V3Load xmm0, xmm5, xdi, SHIP_TYPE.vEngine
    lea xax, vLocal
    DXM_V3Store xax, 0, xmm0, xmm5
    .if dSide != 0
      xor vLocal.x, 80000000h
    .endif
    invoke DXM_Vec3TransformCoord, addr vPos, addr vLocal, addr [xbx].SHIP.mWorld
    invoke AddPart, addr vPos, r4Size, addr vColor, SHAPE_GLOW
    inc dSide
  .until (dSide > 1) || ([xdi].SHIP_TYPE.vEngine.x == 0)

  ;Blink phase 0 .. 1
  cvtsi2ss xmm1, dIndex
  mulss xmm1, $CReal4(0.37)
  movss xmm0, r4GameTime
  mulss xmm0, $CReal4(0.9)
  addss xmm0, xmm1
  cvttss2si eax, xmm0
  cvtsi2ss xmm1, eax
  subss xmm0, xmm1
  movss r4Blink, xmm0

  ;Navigation lights at the wing tips: Kestrel red left, green right and a white strobe,
  ;Vorr amber, blinking
  mov dSide, 0
  .repeat
    DXM_V3Load xmm0, xmm5, xdi, SHIP_TYPE.vNav
    lea xax, vLocal
    DXM_V3Store xax, 0, xmm0, xmm5
    .if dSide != 0
      xor vLocal.x, 80000000h
    .endif
    invoke DXM_Vec3TransformCoord, addr vPos, addr vLocal, addr [xbx].SHIP.mWorld
    .if [xbx].SHIP.dType == SHIP_PLAYER
      lea xax, vNavGreen
      .if dSide != 0
        lea xax, vNavRed
      .endif
      mov pColor, xax
      invoke AddPart, addr vPos, $CReal4(0.3), pColor, SHAPE_GLOW
      movss xmm0, r4Blink
      comiss xmm0, $CReal4(0.06)
      .if CARRY?
        invoke AddPart, addr vPos, $CReal4(1.1), offset vNavWhite, SHAPE_GLOW
      .endif
    .else
      movss xmm0, r4Blink
      comiss xmm0, $CReal4(0.5)
      .if CARRY?
        invoke AddPart, addr vPos, $CReal4(0.6), offset vNavVorr, SHAPE_GLOW
      .endif
    .endif
    inc dSide
  .until dSide > 1
  ret
ShipLights endp


; ==================================================================================================
;    Game logic
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  FireBolt
; Purpose:    Start a laser bolt or a torpedo.
; Arguments:  Arg1: -> DXVECTOR3 position.
;             Arg2: -> DXVECTOR3 velocity.
;             Arg3: BOLT_xxx.
;             Arg4: Damage.
;             Arg5: Lifetime in seconds.
;             Arg6: Torpedo target (ship index) or -1.
; Return:     Nothing.

FireBolt proc uses xbx pPos:POINTER, pVel:POINTER, dKind:DWORD, r4Damage:REAL4, r4Life:REAL4, \
                       dTargetIdx:DWORD
  ;Next slot round robin; a bolt that is still flying is replaced only if all are in use
  xor ecx, ecx
  .repeat
    mov eax, dBoltNext
    inc dBoltNext
    and dBoltNext, MAX_BOLTS - 1
    imul eax, sizeof BOLT
    lea xbx, Bolts
    add xbx, xax
    .break .if [xbx].BOLT.dKind == BOLT_FREE
    inc ecx
  .until ecx >= MAX_BOLTS
  mov xax, pPos
  DXM_V3Load xmm0, xmm5, xax
  DXM_V3Store xbx, BOLT.vPos, xmm0, xmm5
  DXM_V3Store xbx, BOLT.vPrev, xmm0, xmm5
  mov xax, pVel
  DXM_V3Load xmm0, xmm5, xax
  DXM_V3Store xbx, BOLT.vVel, xmm0, xmm5
  m2m [xbx].BOLT.dKind, dKind, eax
  m2m [xbx].BOLT.r4Damage, r4Damage, eax
  m2m [xbx].BOLT.r4Life, r4Life, eax
  m2m [xbx].BOLT.dTarget, dTargetIdx, eax
  ret
FireBolt endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FireGun
; Purpose:    Fire a laser bolt from a gun of a ship towards a point.
; Arguments:  Arg1: -> SHIP.
;             Arg2: Gun side: 0 = right, 1 = left.
;             Arg3: -> DXVECTOR3 aim point.
;             Arg4: Spread (random deviation of the direction).
; Return:     Nothing.

FireGun proc uses xbx xdi pShip:PSHIP, dSide:DWORD, pAim:POINTER, r4Spread:REAL4
  local vLocal:DXVECTOR3, vMuzzle:DXVECTOR3, vDir:DXVECTOR3, vRand:DXVECTOR3, dKind:DWORD
  local r4Speed:REAL4, r4Damage:REAL4, r4Pitch:REAL4, r4Pan:REAL4

  mov xbx, pShip
  invoke GetShipType, xbx
  mov xdi, xax
  DXM_V3Load xmm0, xmm5, xdi, SHIP_TYPE.vGun
  lea xax, vLocal
  DXM_V3Store xax, 0, xmm0, xmm5
  .if dSide != 0
    xor vLocal.x, 80000000h
  .endif
  invoke DXM_Vec3TransformCoord, addr vMuzzle, addr vLocal, addr [xbx].SHIP.mWorld
  invoke DXM_Vec3Subtract, addr vDir, pAim, addr vMuzzle
  invoke DXM_Vec3SafeNormalize, addr vDir, addr vDir, addr [xbx + SHIP_FWD]
  invoke DXM_RandUnit, addr vRand
  invoke DXM_Vec3MulAdd, addr vDir, addr vDir, addr vRand, r4Spread
  invoke DXM_Vec3SafeNormalize, addr vDir, addr vDir, addr [xbx + SHIP_FWD]
  ;Bolt velocity = direction * bolt speed + ship velocity
  m2m r4Speed, [xdi].SHIP_TYPE.r4BoltSpeed, eax
  invoke DXM_Vec3MulAdd, addr vDir, addr [xbx].SHIP.vVel, addr vDir, r4Speed
  m2m r4Damage, [xdi].SHIP_TYPE.r4Damage, eax
  invoke DXM_RandRange, $CReal4(0.93), $CReal4(1.07)
  movss r4Pitch, xmm0
  mov dKind, BOLT_ENEMY
  .if [xbx].SHIP.dType == SHIP_PLAYER
    mov dKind, BOLT_LASER
    invoke SpawnParticle, addr vMuzzle, addr [xbx].SHIP.vVel, offset vLaserColor, \
                          $CReal4(0.06), $CReal4(1.2), $CReal4(0.6), SHAPE_GLOW
    m2m r4Pan, $CReal4(0.35), eax                       ;Right gun
    .if dSide != 0
      m2m r4Pan, $CReal4(-0.35), eax
    .endif
    OCall pSound::SoundMixer.Play, SND_LASER, $CReal4(0.32), r4Pan, r4Pitch
    OCall pPad::XInputPad.Rumble, $CReal4(0.0), $CReal4(0.12)
  .else
    invoke SpawnParticle, addr vMuzzle, addr [xbx].SHIP.vVel, offset vEnemyLaser, \
                          $CReal4(0.08), $CReal4(1.5), $CReal4(0.6), SHAPE_GLOW
    invoke GetDiff
    movss xmm0, r4Damage
    mulss xmm0, [xax].DIFFICULTY.r4EnemyDamage
    movss r4Damage, xmm0
    invoke Snd_At, SND_ENEMY_LASER, addr vMuzzle, $CReal4(0.9), r4Pitch
  .endif
  invoke FireBolt, addr vMuzzle, addr vDir, dKind, r4Damage, $CReal4(1.4), -1
  ret
FireGun endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DestroyShip
; Purpose:    Blow up a ship.
; Arguments:  Arg1: Ship index.
; Return:     Nothing.

DestroyShip proc uses xbx xdi dIndex:DWORD
  local r4Scale:REAL4

  imul eax, dIndex, sizeof SHIP
  lea xbx, Ships
  add xbx, xax
  invoke GetShipType, xbx
  mov xdi, xax
  movss xmm0, [xdi].SHIP_TYPE.r4Radius
  mulss xmm0, $CReal4(0.4)
  movss r4Scale, xmm0
  .if dIndex == 0
    invoke Explosion, addr [xbx + SHIP_POS], addr [xbx].SHIP.vVel, r4Scale, offset vFireColor
    invoke Explosion, addr [xbx + SHIP_POS], offset vZero3, $CReal4(1.6), offset vFireColor
    OCall pSound::SoundMixer.Play, SND_EXPLOSION, $CReal4(1.0), $CReal4(0.0), $CReal4(0.7)
    OCall pSound::SoundMixer.PlayLoop, SND_LOOP_ENGINE, SND_ENGINE, $CReal4(0.0), $CReal4(0.0), $CReal4(1.0)
    OCall pPad::XInputPad.Rumble, $CReal4(2.5), $CReal4(1.5)
    mov dGameState, GS_DEAD
    mov r4StateTime, 0
    mov r4HitFlash, 3F800000h                           ;1.0
    ;High score of the level
    mov ecx, dGameDiff
    lea xdx, dHiScores
    mov eax, dScore
    .if eax > [xdx + xcx*4]
      mov [xdx + xcx*4], eax
      invoke SaveSettings
    .endif
  .else
    invoke Explosion, addr [xbx + SHIP_POS], addr [xbx].SHIP.vVel, r4Scale, offset vFireColor
    invoke Explosion, addr [xbx + SHIP_POS], addr [xbx].SHIP.vVel, $CReal4(0.6), \
                      offset vVorrColor
    movss xmm0, $CReal4(1.0)
    .if [xbx].SHIP.dType == SHIP_BASTION
      movss xmm0, $CReal4(0.75)
    .endif
    movss r4Scale, xmm0
    invoke Snd_At, SND_EXPLOSION, addr [xbx + SHIP_POS], $CReal4(1.0), r4Scale
    .if dGameState == GS_PLAY
      invoke AddScore, [xdi].SHIP_TYPE.dScore
      inc dKills
      OCall pPad::XInputPad.Rumble, $CReal4(0.3), $CReal4(0.2)
    .endif
    mov eax, dIndex
    .if eax == dTarget
      mov dTarget, -1
    .endif
  .endif
  mov [xbx].SHIP.dType, SHIP_NONE
  ret
DestroyShip endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DamageShip
; Purpose:    Apply damage to a ship. The shield of the player absorbs it first.
; Arguments:  Arg1: Ship index.
;             Arg2: Damage.
; Return:     Nothing.

DamageShip proc uses xbx dIndex:DWORD, r4Damage:REAL4
  imul eax, dIndex, sizeof SHIP
  lea xbx, Ships
  add xbx, xax
  .if [xbx].SHIP.dType == SHIP_NONE
    ret
  .endif
  m2m [xbx].SHIP.r4Flash, $CReal4(0.12), eax
  .if dIndex == 0
    mov [xbx].SHIP.r4Timer, 0                           ;Shield recharge waits
    movss xmm1, r4Damage
    mulss xmm1, $CReal4(0.03)
    addss xmm1, r4HitFlash
    minss xmm1, $CReal4(0.6)
    movss r4HitFlash, xmm1
    movss xmm0, r4Damage
    movss xmm1, [xbx].SHIP.r4Shield
    comiss xmm1, xmm0
    .if !CARRY?
      subss xmm1, xmm0
      movss [xbx].SHIP.r4Shield, xmm1
      OCall pSound::SoundMixer.Play, SND_SHIELD, $CReal4(0.6), $CReal4(0.0), $CReal4(1.0)
      OCall pPad::XInputPad.Rumble, $CReal4(0.15), $CReal4(0.45)
      ret
    .endif
    subss xmm0, xmm1
    movss r4Damage, xmm0
    mov [xbx].SHIP.r4Shield, 0
    OCall pSound::SoundMixer.Play, SND_HIT, $CReal4(1.0), $CReal4(0.0), $CReal4(0.75)
    OCall pPad::XInputPad.Rumble, $CReal4(0.7), $CReal4(0.6)
  .else
    invoke Snd_At, SND_HIT, addr [xbx + SHIP_POS], $CReal4(0.6), $CReal4(1.4)
  .endif
  movss xmm0, r4Damage
  movss xmm1, [xbx].SHIP.r4Hull
  subss xmm1, xmm0
  movss [xbx].SHIP.r4Hull, xmm1
  xorps xmm0, xmm0
  comiss xmm1, xmm0
  .if CARRY? || ZERO?
    invoke DestroyShip, dIndex
  .endif
  ret
DamageShip endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PlaceRock
; Purpose:    Give an asteroid a new random place in the field around a center.
; Arguments:  Arg1: -> ROCK.
;             Arg2: -> DXVECTOR3 center.
;             Arg3: Smallest distance from the center.
; Return:     Nothing.

PlaceRock proc uses xbx pRock:POINTER, pCenter:POINTER, r4MinDist:REAL4
  local vRel:DXVECTOR3, r4Size:REAL4

  mov xbx, pRock
  .repeat
    invoke DXM_RandRange, $CReal4(-600.0), $CReal4(600.0)   ;ROCK_FIELD
    movss vRel.x, xmm0
    invoke DXM_RandRange, $CReal4(-600.0), $CReal4(600.0)
    movss vRel.y, xmm0
    invoke DXM_RandRange, $CReal4(-600.0), $CReal4(600.0)
    movss vRel.z, xmm0
    invoke DXM_Vec3Length, addr vRel
    comiss xmm0, r4MinDist
  .until !CARRY?
  invoke DXM_Vec3Add, addr [xbx].ROCK.vPos, pCenter, addr vRel
  ;Many small, few large ones: radius = 4 + 22 r^3
  invoke DXM_RandFloat
  movss xmm1, xmm0
  mulss xmm0, xmm1
  mulss xmm0, xmm1
  mulss xmm0, $CReal4(22.0)
  addss xmm0, $CReal4(4.0)
  movss [xbx].ROCK.r4Radius, xmm0
  mulss xmm0, $CReal4(5.0)
  movss [xbx].ROCK.r4Hp, xmm0
  invoke DXM_RandUnit, addr [xbx].ROCK.vAxis
  invoke DXM_RandUnit, addr [xbx].ROCK.vVel
  invoke DXM_RandRange, $CReal4(0.5), $CReal4(4.0)
  movss r4Size, xmm0
  invoke DXM_Vec3Scale, addr [xbx].ROCK.vVel, addr [xbx].ROCK.vVel, r4Size
  invoke DXM_RandRange, $CReal4(0.05), $CReal4(0.5)
  movss [xbx].ROCK.r4Spin, xmm0
  invoke DXM_RandRange, $CReal4(0.0), $CReal4(6.28)
  movss [xbx].ROCK.r4Angle, xmm0
  invoke DXM_RandRange, $CReal4(1.0), $CReal4(9.0)
  movss [xbx].ROCK.r4Seed, xmm0
  mov [xbx].ROCK.r4Flash, 0
  ret
PlaceRock endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DamageRock
; Purpose:    Apply damage to an asteroid; a destroyed one appears again far away.
; Arguments:  Arg1: -> ROCK.
;             Arg2: Damage.
;             Arg3: TRUE if the player did it.
; Return:     Nothing.

DamageRock proc uses xbx pRock:POINTER, r4Damage:REAL4, bPlayer:DWORD
  local r4Scale:REAL4

  mov xbx, pRock
  m2m [xbx].ROCK.r4Flash, $CReal4(0.1), eax
  movss xmm0, [xbx].ROCK.r4Hp
  subss xmm0, r4Damage
  movss [xbx].ROCK.r4Hp, xmm0
  xorps xmm1, xmm1
  comiss xmm0, xmm1
  .if CARRY? || ZERO?
    movss xmm0, [xbx].ROCK.r4Radius
    mulss xmm0, $CReal4(0.15)
    movss r4Scale, xmm0
    invoke Explosion, addr [xbx].ROCK.vPos, addr [xbx].ROCK.vVel, r4Scale, offset vDustColor
    invoke Snd_At, SND_EXPLOSION, addr [xbx].ROCK.vPos, $CReal4(0.7), $CReal4(1.5)
    .if bPlayer != FALSE && dGameState == GS_PLAY
      invoke AddScore, 10
    .endif
    invoke PlaceRock, xbx, offset Ships.mWorld._41, $CReal4(450.0)
  .endif
  ret
DamageRock endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SpawnEnemy
; Purpose:    Start an enemy ship in front of the player, at a distance, heading to the player.
; Arguments:  Arg1: SHIP_xxx.
; Return:     Nothing.

SpawnEnemy proc uses xbx xdi dType:DWORD
  local vDir:DXVECTOR3, vPos:DXVECTOR3, vToPlayer:DXVECTOR3, r4Dist:REAL4

  ;Free slot
  lea xbx, Ships
  add xbx, sizeof SHIP
  mov edi, 1
  .while edi < MAX_SHIPS
    .break .if [xbx].SHIP.dType == SHIP_NONE
    add xbx, sizeof SHIP
    inc edi
  .endw
  .if edi >= MAX_SHIPS
    ret
  .endif
  invoke MemZero, xbx, sizeof SHIP
  ;Direction: forward of the player with a large random deviation
  invoke DXM_RandUnit, addr vDir
  invoke DXM_Vec3MulAdd, addr vDir, addr vDir, offset Ships.mWorld._31, $CReal4(1.1)
  invoke DXM_Vec3SafeNormalize, addr vDir, addr vDir, offset Ships.mWorld._31
  invoke DXM_RandRange, $CReal4(450.0), $CReal4(700.0)
  movss r4Dist, xmm0
  invoke DXM_Vec3MulAdd, addr vPos, offset Ships.mWorld._41, addr vDir, r4Dist
  invoke DXM_Vec3Subtract, addr vToPlayer, offset Ships.mWorld._41, addr vPos
  invoke SetShipFrame, xbx, addr vPos, addr vToPlayer
  m2m [xbx].SHIP.dType, dType, eax
  invoke GetShipType, xbx
  mov xdi, xax
  m2m [xbx].SHIP.r4Speed, [xdi].SHIP_TYPE.r4Speed, ecx
  invoke GetDiff
  movss xmm0, [xdi].SHIP_TYPE.r4Hull
  mulss xmm0, [xax].DIFFICULTY.r4EnemyHull
  movss [xbx].SHIP.r4Hull, xmm0
  m2m [xbx].SHIP.r4Glow, $CReal4(1.0), ecx
  invoke DXM_RandRange, $CReal4(1.0), $CReal4(3.0)
  movss [xbx].SHIP.r4Cool, xmm0
  mov [xbx].SHIP.dState, AI_ATTACK
  ret
SpawnEnemy endp

; --------------------------------------------------------------------------------------------------
; Procedure:  StartWave
; Purpose:    Start the next wave of enemies.
; Arguments:  None.
; Return:     Nothing.

StartWave proc uses xbx
  inc dWave
  invoke GetDiff
  mov eax, [xax].DIFFICULTY.sdRaiders
  add eax, dWave
  add eax, 2
  .if SDWORD ptr eax < 1
    mov eax, 1
  .elseif eax > 14
    mov eax, 14
  .endif
  mov ebx, eax
  .while ebx > 0
    invoke SpawnEnemy, SHIP_RAIDER
    dec ebx
  .endw
  invoke GetDiff                                        ;Bastions: one more every dBastionStep
  mov ecx, [xax].DIFFICULTY.dBastionStep                ;  waves, from wave 1 + dBastionStep
  mov eax, dWave
  dec eax
  xor edx, edx
  div ecx
  mov ebx, eax
  invoke GetDiff
  .if ebx > [xax].DIFFICULTY.dBastionMax
    mov ebx, [xax].DIFFICULTY.dBastionMax
  .endif
  .while ebx > 0
    invoke SpawnEnemy, SHIP_BASTION
    dec ebx
  .endw
  c2m pMessage, $OfsCStr("WAVE %u"), xax
  m2m r4MsgTime, $CReal4(2.5), eax
  mov r4WaveDelay, 0
  OCall pSound::SoundMixer.Play, SND_ALERT, $CReal4(0.55), $CReal4(0.0), $CReal4(1.0)
  ret
StartWave endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ResetWorld
; Purpose:    Player at the origin, no enemies, bolts or particles, new asteroids.
; Arguments:  None.
; Return:     Nothing.

ResetWorld proc uses xbx xdi
  local vDir:DXVECTOR3

  invoke MemZero, offset Ships, sizeof Ships
  invoke MemZero, offset Bolts, sizeof Bolts
  invoke MemZero, offset Particles, sizeof Particles
  lea xbx, Ships
  mov vDir.x, 0
  mov vDir.y, 0
  m2m vDir.z, $CReal4(1.0), eax
  invoke SetShipFrame, xbx, offset vZero3, addr vDir
  mov [xbx].SHIP.dType, SHIP_PLAYER
  m2m [xbx].SHIP.r4Hull, $CReal4(100.0), eax            ;PLAYER_HULL
  m2m [xbx].SHIP.r4Shield, $CReal4(100.0), eax          ;PLAYER_SHIELD
  m2m [xbx].SHIP.r4Speed, $CReal4(60.0), eax
  m2m [xbx].SHIP.r4Glow, $CReal4(0.7), eax
  lea xbx, Rocks
  xor edi, edi
  .while edi < MAX_ROCKS
    invoke PlaceRock, xbx, offset vZero3, $CReal4(90.0)
    add xbx, sizeof ROCK
    inc edi
  .endw
  ;Camera behind the ship
  mov vCamFwd.x, 0
  mov vCamFwd.y, 0
  m2m vCamFwd.z, $CReal4(1.0), eax
  mov vCamUp.x, 0
  m2m vCamUp.y, $CReal4(1.0), eax
  mov vCamUp.z, 0
  mov dTarget, -1
  xor eax, eax
  mov r4KeyYaw, eax                                     ;No steering left over from the last game
  mov r4KeyPitch, eax
  mov r4KeyRoll, eax
  m2m r4Throttle, $CReal4(0.45), eax
  m2m r4Boost, $CReal4(1.0), eax
  mov r4MouseX, 0
  mov r4MouseY, 0
  ret
ResetWorld endp

; --------------------------------------------------------------------------------------------------
; Procedure:  NewGame
; Purpose:    Start a new game.
; Arguments:  None.
; Return:     Nothing.

NewGame proc
  invoke ResetWorld
  mov dGameState, GS_PLAY
  mov r4StateTime, 0
  mov dScore, 0
  mov dWave, 0
  mov dKills, 0
  m2m dGameDiff, dDifficulty, eax
  invoke GetDiff
  m2m dTorpedoes, [xax].DIFFICULTY.dTorpedoes, ecx
  mov r4HitFlash, 0
  mov bBoosting, FALSE
  invoke StartWave
  ret
NewGame endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PickTarget
; Purpose:    Select a target: the enemy nearest to the crosshair or the next one.
; Arguments:  Arg1: FALSE = nearest to the crosshair, TRUE = next after the current target.
; Return:     Nothing.

PickTarget proc uses xbx xdi bNext:DWORD
  local vLocal:DXVECTOR3, r4Best:REAL4, dBest:DWORD, dStart:DWORD

  mov dBest, -1
  .if bNext != FALSE
    ;Next enemy after the current target, round robin
    mov eax, dTarget
    .if eax == -1
      xor eax, eax
    .endif
    mov dStart, eax
    mov edi, eax
    .repeat
      inc edi
      .if edi >= MAX_SHIPS
        mov edi, 1
      .endif
      imul eax, edi, sizeof SHIP
      lea xbx, Ships
      add xbx, xax
      .if [xbx].SHIP.dType != SHIP_NONE
        mov dBest, edi
        .break
      .endif
    .until edi == dStart || (dStart == 0 && edi == MAX_SHIPS - 1)
  .else
    ;Smallest angle to the forward axis: largest z / length
    m2m r4Best, $CReal4(-2.0), eax
    lea xbx, Ships
    add xbx, sizeof SHIP
    mov edi, 1
    .while edi < MAX_SHIPS
      .if [xbx].SHIP.dType != SHIP_NONE
        invoke LocalOf, offset Ships, addr [xbx + SHIP_POS], addr vLocal
        invoke DXM_Vec3Length, addr vLocal
        maxss xmm0, $CReal4(0.001)
        movss xmm1, vLocal.z
        divss xmm1, xmm0
        comiss xmm1, r4Best
        .if !CARRY?
          movss r4Best, xmm1
          mov dBest, edi
        .endif
      .endif
      add xbx, sizeof SHIP
      inc edi
    .endw
  .endif
  m2m dTarget, dBest, eax
  ret
PickTarget endp

; --------------------------------------------------------------------------------------------------
; Procedure:  UpdatePlayer
; Purpose:    Fly the player ship with the input of the frame, fire, recharge.
; Arguments:  Arg1: Time step.
; Return:     Nothing.

UpdatePlayer proc uses xbx xdi r4Dt:REAL4
  local r4Goal:REAL4, r4Step:REAL4, r4Yaw:REAL4, r4Pitch:REAL4, r4Roll:REAL4, vAim:DXVECTOR3
  local vPos:DXVECTOR3, vVel:DXVECTOR3, dTorpTarget:DWORD

  lea xbx, Ships
  .if [xbx].SHIP.dType != SHIP_PLAYER
    ret
  .endif
  ;Turn rates follow the input smoothly: rate += (input * max - rate) * min(1, 12 dt),
  ;time constant 0.08 s (it was 0.2 s, the pad felt slow)
  movss xmm0, r4Dt
  mulss xmm0, $CReal4(12.0)
  minss xmm0, $CReal4(1.0)
  movss r4Step, xmm0
  RATE macro Rate, Input, Max
    movss xmm0, Input
    mulss xmm0, $CReal4(Max)
    subss xmm0, [xbx].SHIP.Rate
    mulss xmm0, r4Step
    addss xmm0, [xbx].SHIP.Rate
    movss [xbx].SHIP.Rate, xmm0
  endm
  RATE r4RateYaw, r4InYaw, 1.3
  RATE r4RatePitch, r4InPitch, 1.2
  RATE r4RateRoll, r4InRoll, 2.2
  movss xmm0, [xbx].SHIP.r4RateYaw
  mulss xmm0, r4Dt
  movss r4Yaw, xmm0
  movss xmm0, [xbx].SHIP.r4RatePitch
  mulss xmm0, r4Dt
  movss r4Pitch, xmm0
  movss xmm0, [xbx].SHIP.r4RateRoll
  mulss xmm0, r4Dt
  movss r4Roll, xmm0
  invoke TurnShip, xbx, r4Yaw, r4Pitch, r4Roll

  ;Throttle and afterburner
  movss xmm0, r4InThrottle
  mulss xmm0, r4Dt
  mulss xmm0, $CReal4(0.6)
  addss xmm0, r4Throttle
  xorps xmm1, xmm1
  maxss xmm0, xmm1
  minss xmm0, $CReal4(1.0)
  movss r4Throttle, xmm0
  mulss xmm0, $CReal4(75.0)
  addss xmm0, $CReal4(25.0)
  movss r4Goal, xmm0                                    ;25 .. 100
  movss xmm1, r4Boost
  .if bInBoost != FALSE && dGameState == GS_PLAY
    xorps xmm2, xmm2
    comiss xmm1, xmm2
    .if !CARRY? && !ZERO?
      ;Afterburner: always the same top speed, 2 x the full throttle speed, whatever the
      ;throttle is; after it the speed eases back to the throttle speed (Approach below)
      m2m r4Goal, $CReal4(200.0), eax
      movss xmm0, r4Dt
      mulss xmm0, $CReal4(0.3)
      subss xmm1, xmm0
      maxss xmm1, xmm2
      movss r4Boost, xmm1
      .if bBoosting == FALSE
        mov bBoosting, TRUE
        OCall pSound::SoundMixer.Play, SND_BOOST, $CReal4(0.6), $CReal4(0.0), $CReal4(1.0)
        OCall pPad::XInputPad.Rumble, $CReal4(0.35), $CReal4(0.0)
      .endif
      jmp @F
    .endif
  .endif
  mov bBoosting, FALSE
  movss xmm1, r4Boost
  movss xmm0, r4Dt
  mulss xmm0, $CReal4(0.1)
  addss xmm1, xmm0
  minss xmm1, $CReal4(1.0)
  movss r4Boost, xmm1
@@:
  movss xmm0, r4Dt
  mulss xmm0, $CReal4(60.0)
  movss r4Step, xmm0
  invoke Approach, [xbx].SHIP.r4Speed, r4Goal, r4Step
  movss [xbx].SHIP.r4Speed, xmm0
  ;Velocity and position
  movss xmm1, xmm0
  DXM_Splat xmm1
  DXM_V3Load xmm2, xmm5, xbx, SHIP_FWD
  mulps xmm2, xmm1
  DXM_V3Store xbx, SHIP.vVel, xmm2, xmm5
  movss xmm1, r4Dt
  DXM_Splat xmm1
  mulps xmm2, xmm1
  DXM_V3Load xmm0, xmm5, xbx, SHIP_POS
  addps xmm0, xmm2
  DXM_V3Store xbx, SHIP_POS, xmm0, xmm5
  ;Engine glow
  movss xmm0, [xbx].SHIP.r4Speed
  mulss xmm0, $CReal4(0.012)
  addss xmm0, $CReal4(0.3)
  movss [xbx].SHIP.r4Glow, xmm0

  ;Shield recharges a few seconds after the last hit
  invoke GetDiff
  mov xdi, xax
  movss xmm0, [xbx].SHIP.r4Timer
  addss xmm0, r4Dt
  movss [xbx].SHIP.r4Timer, xmm0
  comiss xmm0, [xdi].DIFFICULTY.r4RechargeDelay
  .if !CARRY?
    movss xmm0, r4Dt
    mulss xmm0, [xdi].DIFFICULTY.r4Recharge
    addss xmm0, [xbx].SHIP.r4Shield
    minss xmm0, $CReal4(100.0)
    movss [xbx].SHIP.r4Shield, xmm0
  .endif
  movss xmm0, [xbx].SHIP.r4Flash
  subss xmm0, r4Dt
  xorps xmm1, xmm1
  maxss xmm0, xmm1
  movss [xbx].SHIP.r4Flash, xmm0

  ;Weapons
  movss xmm0, [xbx].SHIP.r4Cool
  subss xmm0, r4Dt
  movss [xbx].SHIP.r4Cool, xmm0
  movss xmm0, [xbx].SHIP.r4Cool2
  subss xmm0, r4Dt
  movss [xbx].SHIP.r4Cool2, xmm0
  .if dGameState == GS_PLAY
    xorps xmm1, xmm1
    .if bInFire != FALSE
      movss xmm0, [xbx].SHIP.r4Cool
      comiss xmm0, xmm1
      .if CARRY? || ZERO?
        m2m [xbx].SHIP.r4Cool, $CReal4(0.11), eax
        ;Both guns aim at a point 300 units ahead
        invoke DXM_Vec3MulAdd, addr vAim, addr [xbx + SHIP_POS], addr [xbx + SHIP_FWD], $CReal4(300.0)
        xor [xbx].SHIP.dGun, 1
        invoke FireGun, xbx, [xbx].SHIP.dGun, addr vAim, $CReal4(0.004)
      .endif
    .endif
    xorps xmm1, xmm1
    .if bInTorpedo != FALSE && dTorpedoes > 0
      movss xmm0, [xbx].SHIP.r4Cool2
      comiss xmm0, xmm1
      .if CARRY? || ZERO?
        m2m [xbx].SHIP.r4Cool2, $CReal4(0.8), eax
        dec dTorpedoes
        .if dTarget == -1
          invoke PickTarget, FALSE
        .endif
        m2m dTorpTarget, dTarget, eax
        ;Below the nose, a bit faster than the ship
        invoke DXM_Vec3MulAdd, addr vPos, addr [xbx + SHIP_POS], addr [xbx + SHIP_UP], $CReal4(-0.8)
        invoke DXM_Vec3MulAdd, addr vPos, addr vPos, addr [xbx + SHIP_FWD], $CReal4(3.0)
        invoke DXM_Vec3MulAdd, addr vVel, addr [xbx].SHIP.vVel, addr [xbx + SHIP_FWD], $CReal4(40.0)
        invoke FireBolt, addr vPos, addr vVel, BOLT_TORPEDO, $CReal4(70.0), $CReal4(7.0), \
                         dTorpTarget
        OCall pSound::SoundMixer.Play, SND_TORPEDO, $CReal4(0.7), $CReal4(0.0), $CReal4(1.0)
        OCall pPad::XInputPad.Rumble, $CReal4(0.3), $CReal4(0.1)
      .endif
    .endif
  .endif
  .if bEmitTick != FALSE
    invoke EmitEngines, xbx
  .endif
  ret
UpdatePlayer endp

; --------------------------------------------------------------------------------------------------
; Procedure:  UpdateEnemy
; Purpose:    Vorr pilot: pursue the player with lead, fire when aligned, break away when close.
; Arguments:  Arg1: -> SHIP.
;             Arg2: Time step.
; Return:     Nothing.

UpdateEnemy proc uses xbx xdi pShip:PSHIP, r4Dt:REAL4
  local vAim:DXVECTOR3, vLocal:DXVECTOR3, vRand:DXVECTOR3, r4Dist:REAL4, r4Lead:REAL4
  local r4CmdYaw:REAL4, r4CmdPitch:REAL4, r4CmdRoll:REAL4, r4Step:REAL4, r4Goal:REAL4
  local r4Yaw:REAL4, r4Pitch:REAL4, r4Roll:REAL4, r4Turn:REAL4, bPlayer:DWORD, pDiff:POINTER
  local r4Spread:REAL4

  mov xbx, pShip
  mov pDiff, $invoke(GetDiff)
  invoke GetShipType, xbx
  mov xdi, xax
  mov bPlayer, FALSE
  .if Ships.dType == SHIP_PLAYER && dGameState == GS_PLAY
    mov bPlayer, TRUE
  .endif

  ;Aim point
  invoke DXM_Vec3Distance, addr [xbx + SHIP_POS], offset Ships.mWorld._41
  movss r4Dist, xmm0
  .if [xbx].SHIP.dState == AI_EVADE || bPlayer == FALSE
    movss xmm0, [xbx].SHIP.r4Timer
    subss xmm0, r4Dt
    movss [xbx].SHIP.r4Timer, xmm0
    xorps xmm1, xmm1
    comiss xmm0, xmm1
    .if CARRY?
      .if bPlayer != FALSE
        mov [xbx].SHIP.dState, AI_ATTACK
      .else
        ;Wander: a new goal every few seconds
        invoke DXM_RandUnit, addr vRand
        invoke DXM_Vec3MulAdd, addr [xbx].SHIP.vGoal, offset Ships.mWorld._41, addr vRand, \
                         $CReal4(250.0)
        m2m [xbx].SHIP.r4Timer, $CReal4(5.0), eax
      .endif
    .endif
    invoke MemClone, addr vAim, addr [xbx].SHIP.vGoal, sizeof DXVECTOR3
  .else
    ;Lead: where the player will be when the bolt arrives
    movss xmm0, r4Dist
    divss xmm0, [xdi].SHIP_TYPE.r4BoltSpeed
    movss r4Lead, xmm0
    invoke DXM_Vec3MulAdd, addr vAim, offset Ships.mWorld._41, offset Ships.vVel, r4Lead
    ;Too close: break away for a while (raiders only)
    movss xmm0, r4Dist
    .if [xbx].SHIP.dType == SHIP_RAIDER
      comiss xmm0, $CReal4(45.0)
      .if CARRY?
        mov [xbx].SHIP.dState, AI_EVADE
        invoke DXM_RandRange, $CReal4(1.5), $CReal4(3.0)
        movss [xbx].SHIP.r4Timer, xmm0
        invoke DXM_RandUnit, addr vRand
        invoke DXM_Vec3MulAdd, addr vRand, addr [xbx + SHIP_FWD], addr vRand, $CReal4(1.4)
        invoke DXM_Vec3MulAdd, addr [xbx].SHIP.vGoal, addr [xbx + SHIP_POS], addr vRand, $CReal4(300.0)
      .endif
    .endif
  .endif

  ;Steering commands from the direction to the aim point in the ship's frame
  invoke LocalOf, xbx, addr vAim, addr vLocal
  invoke DXM_Vec3SafeNormalize, addr vLocal, addr vLocal, addr [xbx + SHIP_FWD]
  movss xmm0, vLocal.x
  mulss xmm0, $CReal4(3.0)
  movss r4CmdYaw, xmm0
  invoke ClampUnit, r4CmdYaw
  movss r4CmdYaw, xmm0
  movss xmm0, vLocal.y
  mulss xmm0, $CReal4(-3.0)
  movss r4CmdPitch, xmm0
  invoke ClampUnit, r4CmdPitch
  movss r4CmdPitch, xmm0
  xorps xmm1, xmm1
  movss xmm0, vLocal.z
  comiss xmm0, xmm1
  .if CARRY?                                            ;Behind: turn hard
    movss xmm0, vLocal.x
    comiss xmm0, xmm1
    .if CARRY?
      m2m r4CmdYaw, $CReal4(-1.0), eax
    .else
      m2m r4CmdYaw, $CReal4(1.0), eax
    .endif
  .endif
  ;Bank into the turn and level out: roll = -1.5 right.y - 0.6 yaw
  movss xmm0, REAL4 ptr [xbx + SHIP_RIGHT + 4]
  mulss xmm0, $CReal4(-1.5)
  movss xmm1, r4CmdYaw
  mulss xmm1, $CReal4(0.6)
  subss xmm0, xmm1
  movss r4CmdRoll, xmm0
  invoke ClampUnit, r4CmdRoll
  movss r4CmdRoll, xmm0

  ;Turn rates follow the commands
  movss xmm0, r4Dt
  mulss xmm0, $CReal4(4.0)
  minss xmm0, $CReal4(1.0)
  movss r4Step, xmm0
  movss xmm0, [xdi].SHIP_TYPE.r4Turn
  mov xax, pDiff
  mulss xmm0, [xax].DIFFICULTY.r4EnemyTurn
  movss r4Turn, xmm0
  ERATE macro Rate, Cmd
    movss xmm0, Cmd
    mulss xmm0, r4Turn
    subss xmm0, [xbx].SHIP.Rate
    mulss xmm0, r4Step
    addss xmm0, [xbx].SHIP.Rate
    movss [xbx].SHIP.Rate, xmm0
  endm
  ERATE r4RateYaw, r4CmdYaw
  ERATE r4RatePitch, r4CmdPitch
  ERATE r4RateRoll, r4CmdRoll
  movss xmm0, [xbx].SHIP.r4RateYaw
  mulss xmm0, r4Dt
  movss r4Yaw, xmm0
  movss xmm0, [xbx].SHIP.r4RatePitch
  mulss xmm0, r4Dt
  movss r4Pitch, xmm0
  movss xmm0, [xbx].SHIP.r4RateRoll
  mulss xmm0, r4Dt
  movss r4Roll, xmm0
  invoke TurnShip, xbx, r4Yaw, r4Pitch, r4Roll

  ;Speed: faster when breaking away
  movss xmm0, [xdi].SHIP_TYPE.r4Speed
  mov xax, pDiff
  mulss xmm0, [xax].DIFFICULTY.r4EnemySpeed
  .if [xbx].SHIP.dState == AI_EVADE
    mulss xmm0, $CReal4(1.2)
  .endif
  movss r4Goal, xmm0
  movss xmm0, r4Dt
  mulss xmm0, $CReal4(40.0)
  movss r4Step, xmm0
  invoke Approach, [xbx].SHIP.r4Speed, r4Goal, r4Step
  movss [xbx].SHIP.r4Speed, xmm0
  movss xmm1, xmm0
  DXM_Splat xmm1
  DXM_V3Load xmm2, xmm5, xbx, SHIP_FWD
  mulps xmm2, xmm1
  DXM_V3Store xbx, SHIP.vVel, xmm2, xmm5
  movss xmm1, r4Dt
  DXM_Splat xmm1
  mulps xmm2, xmm1
  DXM_V3Load xmm0, xmm5, xbx, SHIP_POS
  addps xmm0, xmm2
  DXM_V3Store xbx, SHIP_POS, xmm0, xmm5

  movss xmm0, [xbx].SHIP.r4Flash
  subss xmm0, r4Dt
  xorps xmm1, xmm1
  maxss xmm0, xmm1
  movss [xbx].SHIP.r4Flash, xmm0

  ;Fire when the player is in a narrow cone in front and in range
  movss xmm0, [xbx].SHIP.r4Cool
  subss xmm0, r4Dt
  movss [xbx].SHIP.r4Cool, xmm0
  .if bPlayer != FALSE && [xbx].SHIP.dState == AI_ATTACK
    xorps xmm1, xmm1
    comiss xmm0, xmm1
    .if CARRY?
      movss xmm0, vLocal.z
      comiss xmm0, $CReal4(0.97)
      .if !CARRY?
        movss xmm0, r4Dist
        comiss xmm0, [xdi].SHIP_TYPE.r4Range
        .if CARRY?
          invoke DXM_RandRange, $CReal4(0.7), $CReal4(1.3)
          mulss xmm0, [xdi].SHIP_TYPE.r4Cool
          mov xax, pDiff
          mulss xmm0, [xax].DIFFICULTY.r4EnemyCool
          movss [xbx].SHIP.r4Cool, xmm0
          mov xax, pDiff
          movss xmm0, [xax].DIFFICULTY.r4EnemySpread
          .if [xbx].SHIP.dType == SHIP_BASTION
            mulss xmm0, $CReal4(0.02)
            movss r4Spread, xmm0
            invoke FireGun, xbx, 0, addr vAim, r4Spread
            invoke FireGun, xbx, 1, addr vAim, r4Spread
          .else
            mulss xmm0, $CReal4(0.025)
            movss r4Spread, xmm0
            xor [xbx].SHIP.dGun, 1
            invoke FireGun, xbx, [xbx].SHIP.dGun, addr vAim, r4Spread
          .endif
        .endif
      .endif
    .endif
  .endif
  .if bEmitTick != FALSE
    invoke EmitEngines, xbx
  .endif
  ret
UpdateEnemy endp

; --------------------------------------------------------------------------------------------------
; Procedure:  UpdateBolts
; Purpose:    Move lasers and torpedoes, steer torpedoes, test hits.
; Arguments:  Arg1: Time step.
; Return:     Nothing.

UpdateBolts proc uses xbx xdi xsi r4Dt:REAL4
  local vDir:DXVECTOR3, vWant:DXVECTOR3, vPos:DXVECTOR3, r4Speed:REAL4, r4Turn:REAL4
  local dBolt:DWORD, dShip:DWORD, r4Radius:REAL4, dRock:DWORD

  lea xbx, Bolts
  mov dBolt, 0
  .while dBolt < MAX_BOLTS
    .if [xbx].BOLT.dKind != BOLT_FREE
      DXM_V3Load xmm0, xmm5, xbx, BOLT.vPos
      DXM_V3Store xbx, BOLT.vPrev, xmm0, xmm5

      .if [xbx].BOLT.dKind == BOLT_TORPEDO
        ;Accelerate to 230 and turn towards the target
        invoke DXM_Vec3SafeNormalize, addr vDir, addr [xbx].BOLT.vVel, offset Ships.mWorld._31
        movss xmm1, r4Dt
        mulss xmm1, $CReal4(90.0)
        addss xmm0, xmm1
        minss xmm0, $CReal4(230.0)
        movss r4Speed, xmm0
        mov eax, [xbx].BOLT.dTarget
        .if eax != -1
          imul eax, sizeof SHIP
          lea xsi, Ships
          add xsi, xax
          .if [xsi].SHIP.dType != SHIP_NONE
            invoke DXM_Vec3Subtract, addr vWant, addr [xsi + SHIP_POS], addr [xbx].BOLT.vPos
            invoke DXM_Vec3SafeNormalize, addr vWant, addr vWant, addr vDir
            ;dir += (want - dir) * min(1, 3.5 dt)
            movss xmm0, r4Dt
            mulss xmm0, $CReal4(3.5)
            minss xmm0, $CReal4(1.0)
            movss r4Turn, xmm0
            invoke DXM_Vec3Subtract, addr vWant, addr vWant, addr vDir
            invoke DXM_Vec3MulAdd, addr vDir, addr vDir, addr vWant, r4Turn
            invoke DXM_Vec3SafeNormalize, addr vDir, addr vDir, addr vDir
          .else
            mov [xbx].BOLT.dTarget, -1
          .endif
        .endif
        invoke DXM_Vec3Scale, addr [xbx].BOLT.vVel, addr vDir, r4Speed
        .if bEmitTick != FALSE
          invoke SpawnParticle, addr [xbx].BOLT.vPos, offset vZero3, offset vTrailColor, \
                                $CReal4(0.9), $CReal4(0.5), $CReal4(2.2), SHAPE_GLOW
        .endif
      .endif

      invoke DXM_Vec3MulAdd, addr [xbx].BOLT.vPos, addr [xbx].BOLT.vPos, addr [xbx].BOLT.vVel, r4Dt
      movss xmm0, [xbx].BOLT.r4Life
      subss xmm0, r4Dt
      movss [xbx].BOLT.r4Life, xmm0
      xorps xmm1, xmm1
      comiss xmm0, xmm1
      .if CARRY?
        .if [xbx].BOLT.dKind == BOLT_TORPEDO
          invoke Explosion, addr [xbx].BOLT.vPos, offset vZero3, $CReal4(0.5), offset vTorpedoColor
          invoke Snd_At, SND_EXPLOSION, addr [xbx].BOLT.vPos, $CReal4(0.7), $CReal4(1.3)
        .endif
        mov [xbx].BOLT.dKind, BOLT_FREE
        jmp @@Next
      .endif

      ;Hits on ships
      .if [xbx].BOLT.dKind == BOLT_ENEMY
        .if Ships.dType == SHIP_PLAYER && dGameState == GS_PLAY
          invoke DXM_SegmentHitsSphere, addr [xbx].BOLT.vPrev, addr [xbx].BOLT.vPos, \
                                    offset Ships.mWorld._41, $CReal4(2.4)
          .if eax != FALSE
            invoke HitSparks, addr [xbx].BOLT.vPos, offset vEnemyLaser
            invoke DamageShip, 0, [xbx].BOLT.r4Damage
            mov [xbx].BOLT.dKind, BOLT_FREE
            jmp @@Next
          .endif
        .endif
      .else
        lea xsi, Ships
        add xsi, sizeof SHIP
        mov dShip, 1
        .while dShip < MAX_SHIPS
          .if [xsi].SHIP.dType != SHIP_NONE
            invoke GetShipType, xsi
            movss xmm0, [xax].SHIP_TYPE.r4Radius
            .if [xbx].BOLT.dKind == BOLT_TORPEDO
              addss xmm0, $CReal4(2.5)                  ;Proximity fuse
            .endif
            movss r4Radius, xmm0
            invoke DXM_SegmentHitsSphere, addr [xbx].BOLT.vPrev, addr [xbx].BOLT.vPos, \
                                      addr [xsi + SHIP_POS], r4Radius
            .if eax != FALSE
              .if [xbx].BOLT.dKind == BOLT_TORPEDO
                invoke Explosion, addr [xbx].BOLT.vPos, addr [xsi].SHIP.vVel, $CReal4(0.7), \
                                  offset vTorpedoColor
                invoke Snd_At, SND_EXPLOSION, addr [xbx].BOLT.vPos, $CReal4(0.8), $CReal4(1.2)
              .else
                invoke HitSparks, addr [xbx].BOLT.vPos, offset vLaserColor
              .endif
              invoke DamageShip, dShip, [xbx].BOLT.r4Damage
              mov [xbx].BOLT.dKind, BOLT_FREE
              jmp @@Next
            .endif
          .endif
          add xsi, sizeof SHIP
          inc dShip
        .endw
      .endif

      ;Hits on asteroids
      lea xsi, Rocks
      mov dRock, 0
      .while dRock < MAX_ROCKS
        movss xmm0, [xsi].ROCK.r4Radius
        mulss xmm0, $CReal4(0.9)
        movss r4Radius, xmm0
        invoke DXM_SegmentHitsSphere, addr [xbx].BOLT.vPrev, addr [xbx].BOLT.vPos, \
                                  addr [xsi].ROCK.vPos, r4Radius
        .if eax != FALSE
          xor edi, edi
          .if [xbx].BOLT.dKind != BOLT_ENEMY
            inc edi
          .endif
          .if [xbx].BOLT.dKind == BOLT_TORPEDO
            invoke Explosion, addr [xbx].BOLT.vPos, offset vZero3, $CReal4(0.6), \
                              offset vTorpedoColor
            invoke Snd_At, SND_EXPLOSION, addr [xbx].BOLT.vPos, $CReal4(0.7), $CReal4(1.3)
          .else
            invoke HitSparks, addr [xbx].BOLT.vPos, offset vSparkColor
          .endif
          invoke DamageRock, xsi, [xbx].BOLT.r4Damage, edi
          mov [xbx].BOLT.dKind, BOLT_FREE
          .break
        .endif
        add xsi, sizeof ROCK
        inc dRock
      .endw
    .endif
@@Next:
    add xbx, sizeof BOLT
    inc dBolt
  .endw
  ret
UpdateBolts endp

; --------------------------------------------------------------------------------------------------
; Procedure:  UpdateRocks
; Purpose:    Spin and drift the asteroids, keep them in a cube around the player, collide
;             them with the ships.
; Arguments:  Arg1: Time step.
; Return:     Nothing.

UpdateRocks proc uses xbx xdi xsi r4Dt:REAL4
  local vDelta:DXVECTOR3, r4Dist:REAL4, r4Min:REAL4, dRock:DWORD, dShip:DWORD, r4Damage:REAL4

  lea xbx, Rocks
  mov dRock, 0
  .while dRock < MAX_ROCKS
    movss xmm0, [xbx].ROCK.r4Spin
    mulss xmm0, r4Dt
    addss xmm0, [xbx].ROCK.r4Angle
    movss [xbx].ROCK.r4Angle, xmm0
    movss xmm0, [xbx].ROCK.r4Flash
    subss xmm0, r4Dt
    xorps xmm1, xmm1
    maxss xmm0, xmm1
    movss [xbx].ROCK.r4Flash, xmm0
    invoke DXM_Vec3MulAdd, addr [xbx].ROCK.vPos, addr [xbx].ROCK.vPos, addr [xbx].ROCK.vVel, r4Dt

    ;Wrap around: the field moves with the player
    lea xdx, Ships
    xor ecx, ecx
    .while ecx < 3
      movss xmm1, REAL4 ptr [xbx + xcx*4 + ROCK.vPos]
      movss xmm0, xmm1
      subss xmm0, REAL4 ptr [xdx + xcx*4 + SHIP_POS]
      comiss xmm0, $CReal4(600.0)
      .if !CARRY?
        subss xmm1, $CReal4(1200.0)
        movss REAL4 ptr [xbx + xcx*4 + ROCK.vPos], xmm1
      .else
        comiss xmm0, $CReal4(-600.0)
        .if CARRY?
          addss xmm1, $CReal4(1200.0)
          movss REAL4 ptr [xbx + xcx*4 + ROCK.vPos], xmm1
        .endif
      .endif
      inc ecx
    .endw

    ;Ships bounce off: push them out of the rock
    lea xsi, Ships
    mov dShip, 0
    .while dShip < MAX_SHIPS
      .if [xsi].SHIP.dType != SHIP_NONE
        invoke GetShipType, xsi
        movss xmm0, [xax].SHIP_TYPE.r4Radius
        movss xmm1, [xbx].ROCK.r4Radius
        mulss xmm1, $CReal4(0.85)
        addss xmm0, xmm1
        movss r4Min, xmm0
        invoke DXM_Vec3Subtract, addr vDelta, addr [xsi + SHIP_POS], addr [xbx].ROCK.vPos
        invoke DXM_Vec3SafeNormalize, addr vDelta, addr vDelta, offset vWorldUp
        movss r4Dist, xmm0
        comiss xmm0, r4Min
        .if CARRY?
          movss xmm0, r4Min
          movss r4Dist, xmm0
          invoke DXM_Vec3MulAdd, addr [xsi + SHIP_POS], addr [xbx].ROCK.vPos, addr vDelta, r4Dist
          .if dShip == 0 && dGameState == GS_PLAY
            ;Damage grows with the speed
            movss xmm0, [xsi].SHIP.r4Speed
            mulss xmm0, $CReal4(0.3)
            addss xmm0, $CReal4(8.0)
            movss r4Damage, xmm0
            invoke HitSparks, addr [xsi + SHIP_POS], offset vSparkColor
            invoke DamageShip, 0, r4Damage
          .endif
          movss xmm0, [xsi].SHIP.r4Speed
          mulss xmm0, $CReal4(0.3)
          movss [xsi].SHIP.r4Speed, xmm0
        .endif
      .endif
      add xsi, sizeof SHIP
      inc dShip
    .endw
    add xbx, sizeof ROCK
    inc dRock
  .endw
  ret
UpdateRocks endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CollideShips
; Purpose:    Ramming: the player and an enemy that touch both take damage and are pushed apart.
; Arguments:  None.
; Return:     Nothing.

CollideShips proc uses xbx xdi
  local vDelta:DXVECTOR3, r4Min:REAL4, r4Half:REAL4, dShip:DWORD

  .if Ships.dType != SHIP_PLAYER || dGameState != GS_PLAY
    ret
  .endif
  lea xbx, Ships
  add xbx, sizeof SHIP
  mov dShip, 1
  .while dShip < MAX_SHIPS
    .if [xbx].SHIP.dType != SHIP_NONE
      invoke GetShipType, xbx
      movss xmm0, [xax].SHIP_TYPE.r4Radius
      addss xmm0, $CReal4(2.2)
      movss r4Min, xmm0
      invoke DXM_Vec3Subtract, addr vDelta, offset Ships.mWorld._41, addr [xbx + SHIP_POS]
      invoke DXM_Vec3SafeNormalize, addr vDelta, addr vDelta, offset vWorldUp
      comiss xmm0, r4Min
      .if CARRY?
        movss xmm1, r4Min
        subss xmm1, xmm0
        mulss xmm1, $CReal4(0.55)
        movss r4Half, xmm1
        invoke DXM_Vec3MulAdd, offset Ships.mWorld._41, offset Ships.mWorld._41, addr vDelta, r4Half
        movss xmm0, r4Half
        xorps xmm1, xmm1
        subss xmm1, xmm0
        movss r4Half, xmm1
        invoke DXM_Vec3MulAdd, addr [xbx + SHIP_POS], addr [xbx + SHIP_POS], addr vDelta, r4Half
        invoke HitSparks, addr [xbx + SHIP_POS], offset vSparkColor
        invoke DamageShip, dShip, $CReal4(40.0)
        invoke DamageShip, 0, $CReal4(30.0)
        .break .if Ships.dType != SHIP_PLAYER
      .endif
    .endif
    add xbx, sizeof SHIP
    inc dShip
  .endw
  ret
CollideShips endp

; --------------------------------------------------------------------------------------------------
; Procedure:  UpdateGame
; Purpose:    Advance the game by one time step.
; Arguments:  Arg1: Time step.
; Return:     Nothing.

UpdateGame proc uses xbx xdi r4Dt:REAL4
  local r4Value:REAL4, dEnemies:DWORD

  movss xmm0, r4GameTime
  addss xmm0, r4Dt
  movss r4GameTime, xmm0
  movss xmm0, r4StateTime
  addss xmm0, r4Dt
  movss r4StateTime, xmm0
  movss xmm0, r4MsgTime
  subss xmm0, r4Dt
  movss r4MsgTime, xmm0
  movss xmm0, r4Dt
  mulss xmm0, $CReal4(1.5)
  movss xmm1, r4HitFlash
  subss xmm1, xmm0
  xorps xmm0, xmm0
  maxss xmm1, xmm0
  movss r4HitFlash, xmm1

  ;Particles are emitted 60 times per second, whatever the frame rate
  mov bEmitTick, FALSE
  movss xmm0, r4EmitAcc
  addss xmm0, r4Dt
  comiss xmm0, r4EmitStep
  .if !CARRY?
    mov bEmitTick, TRUE
    subss xmm0, r4EmitStep
    minss xmm0, r4EmitStep
  .endif
  movss r4EmitAcc, xmm0

  .if dGameState == GS_TITLE
    ;Autopilot: slow curves
    movss xmm0, r4GameTime
    mulss xmm0, $CReal4(0.23)
    movss r4Value, xmm0
    fld r4Value
    fsin
    fmul $CReal4(0.35)
    fstp r4InYaw
    movss xmm0, r4GameTime
    mulss xmm0, $CReal4(0.17)
    movss r4Value, xmm0
    fld r4Value
    fsin
    fmul $CReal4(0.25)
    fstp r4InPitch
    mov r4InRoll, 0
    mov r4InThrottle, 0
    m2m r4Throttle, $CReal4(0.4), eax
  .endif
  invoke UpdatePlayer, r4Dt

  ;Enemies
  lea xbx, Ships
  add xbx, sizeof SHIP
  mov dEnemies, 0
  mov edi, 1
  .while edi < MAX_SHIPS
    .if [xbx].SHIP.dType != SHIP_NONE
      inc dEnemies
      invoke UpdateEnemy, xbx, r4Dt
    .endif
    add xbx, sizeof SHIP
    inc edi
  .endw

  invoke UpdateBolts, r4Dt
  invoke UpdateRocks, r4Dt
  invoke CollideShips
  invoke UpdateParticles, r4Dt

  ;Waves: when all enemies are gone, repair a bit, then the next wave
  .if dGameState == GS_PLAY
    .if dTarget == -1 && dEnemies != 0
      invoke PickTarget, FALSE
    .endif
    .if dEnemies == 0
      movss xmm0, r4WaveDelay
      xorps xmm1, xmm1
      comiss xmm0, xmm1
      .if ZERO?
        m2m r4WaveDelay, $CReal4(3.5), eax
        c2m pMessage, $OfsCStr("WAVE %u CLEARED"), xax
        m2m r4MsgTime, $CReal4(3.0), eax
        OCall pSound::SoundMixer.Play, SND_CHIME, $CReal4(0.5), $CReal4(-0.3), $CReal4(1.0)
        OCall pSound::SoundMixer.Play, SND_CHIME, $CReal4(0.4), $CReal4(0.3), $CReal4(1.5)
        lea xbx, Ships
        movss xmm0, [xbx].SHIP.r4Hull
        addss xmm0, $CReal4(25.0)
        minss xmm0, $CReal4(100.0)
        movss [xbx].SHIP.r4Hull, xmm0
        add dTorpedoes, 3
        .if dTorpedoes > MAX_TORPEDOES
          mov dTorpedoes, MAX_TORPEDOES
        .endif
      .else
        subss xmm0, r4Dt
        movss r4WaveDelay, xmm0
        comiss xmm0, xmm1
        .if CARRY? || ZERO?
          invoke StartWave
        .endif
      .endif
    .endif
  .endif
  ret
UpdateGame endp


; ==================================================================================================
;    Application implementation
; ==================================================================================================

CREATE_SHADER macro Entry:req, Profile:req, Member:req
  invoke DX_CreateShader, xbx, pSource, xSize, $OfsCStrA(Entry), $OfsCStrA(Profile), \
                          addr [xsi].Member
  .if FAILED(eax)
    xor eax, eax
    ExitMethod
  .endif
endm

CHECK_HR macro
  .if FAILED(eax)
    xor eax, eax
    ExitMethod
  .endif
endm

; --------------------------------------------------------------------------------------------------
; Method:     Application.BuildHud
; Purpose:    Add the HUD shapes of the frame to the sprite list.
; Arguments:  None.
; Return:     Nothing.

Method Application.BuildHud, uses xbx xdi xsi
  local vAim:DXVECTOR3, vScr:DXVECTOR3, vLocal:DXVECTOR3, r4X:REAL4, r4Y:REAL4, r4Size:REAL4
  local r4CX:REAL4, r4CY:REAL4, r4Angle:REAL4, r4Len:REAL4, dShip:DWORD, dColor:DWORD
  local r4Lead:REAL4, r4Width:REAL4, r4Thick:REAL4, vLead:DXVECTOR3, bVisible:DWORD

  SetObject xsi
  movss xmm0, r4ScreenW
  mulss xmm0, $CReal4(0.5)
  movss r4CX, xmm0
  movss xmm0, r4ScreenH
  mulss xmm0, $CReal4(0.5)
  movss r4CY, xmm0
  .if dGameState != GS_PLAY
    ExitMethod
  .endif
  lea xbx, Ships

  ;Crosshair where the guns converge
  invoke DXM_Vec3MulAdd, addr vAim, addr [xbx + SHIP_POS], addr [xbx + SHIP_FWD], $CReal4(300.0)
  invoke Project, addr vAim, addr vScr
  .if eax != FALSE
    invoke AddHud, vScr.x, vScr.y, $CReal4(16.0), $CReal4(16.0), HUD_RING, $CReal4(1.5), 0, \
                   0C060E0FFh
    invoke AddHud, vScr.x, vScr.y, $CReal4(2.0), $CReal4(2.0), HUD_DISC, 0, 0, 0E060E0FFh
  .endif

  ;Mouse stick
  .if bMouseSteer != FALSE
    movss xmm0, r4MouseX
    mulss xmm0, r4ScreenH
    mulss xmm0, $CReal4(0.35)
    addss xmm0, r4CX
    movss r4X, xmm0
    movss xmm0, r4MouseY
    mulss xmm0, r4ScreenH
    mulss xmm0, $CReal4(0.35)
    addss xmm0, r4CY
    movss r4Y, xmm0
    invoke AddHud, r4X, r4Y, $CReal4(5.0), $CReal4(5.0), HUD_RING, $CReal4(1.5), 0, 090FFFFFFh
  .endif

  ;Enemies: brackets, the target in yellow with a lead marker or an edge arrow
  add xbx, sizeof SHIP
  mov dShip, 1
  .while dShip < MAX_SHIPS
    .if [xbx].SHIP.dType != SHIP_NONE
      invoke GetShipType, xbx
      mov xdi, xax
      invoke Project, addr [xbx + SHIP_POS], addr vScr
      mov bVisible, eax
      mov ecx, dShip
      mov edx, 0C0FF5040h
      m2m r4Thick, $CReal4(1.5), eax
      .if ecx == dTarget
        mov edx, 0F0FFD040h
        m2m r4Thick, $CReal4(2.0), eax
      .endif
      mov dColor, edx
      ;Visible if in front and on the screen
      xor ecx, ecx
      .if bVisible != FALSE
        movss xmm0, vScr.x
        movss xmm1, vScr.y
        xorps xmm2, xmm2
        comiss xmm0, xmm2
        .if !CARRY?
          comiss xmm1, xmm2
          .if !CARRY?
            comiss xmm0, r4ScreenW
            .if CARRY?
              comiss xmm1, r4ScreenH
              .if CARRY?
                inc ecx
              .endif
            .endif
          .endif
        .endif
      .endif
      .if ecx != 0
        ;Half size = radius * proj._22 * H / 2 / w, at least 10 pixels
        mov xax, [xsi].pCamera
        movss xmm0, [xdi].SHIP_TYPE.r4Radius
        mulss xmm0, [xax].$Obj(D3D11Camera).mProjection._22
        mulss xmm0, r4CY
        divss xmm0, vScr.z
        addss xmm0, $CReal4(4.0)
        maxss xmm0, $CReal4(10.0)
        movss r4Size, xmm0
        invoke AddHud, vScr.x, vScr.y, r4Size, r4Size, HUD_BRACKETS, r4Thick, 0, dColor
        mov eax, dShip
        .if eax == dTarget
          ;Lead marker: where to shoot so that the bolts meet the target
          invoke DXM_Vec3Distance, addr [xbx + SHIP_POS], offset Ships.mWorld._41
          divss xmm0, $CReal4(420.0)
          movss r4Lead, xmm0
          invoke DXM_Vec3Subtract, addr vLead, addr [xbx].SHIP.vVel, offset Ships.vVel
          invoke DXM_Vec3MulAdd, addr vLead, addr [xbx + SHIP_POS], addr vLead, r4Lead
          invoke Project, addr vLead, addr vLocal
          .if eax != FALSE
            invoke AddHud, vLocal.x, vLocal.y, $CReal4(7.0), $CReal4(7.0), HUD_DIAMOND, \
                           $CReal4(1.5), 0, 0E0FFD040h
          .endif
        .endif
      .else
        mov eax, dShip
        .if eax == dTarget
          ;Arrow at the edge, pointing to the target
          movss xmm0, vScr.x
          subss xmm0, r4CX
          movss vLocal.x, xmm0
          movss xmm0, vScr.y
          subss xmm0, r4CY
          movss vLocal.y, xmm0
          fld vLocal.y
          fld vLocal.x
          fpatan
          fstp r4Angle
          invoke DXM_SinCos, r4Angle, addr r4Y, addr r4X
          movss xmm0, r4ScreenH
          mulss xmm0, $CReal4(0.4)
          movss r4Len, xmm0
          movss xmm0, r4X
          mulss xmm0, r4Len
          addss xmm0, r4CX
          movss r4X, xmm0
          movss xmm0, r4Y
          mulss xmm0, r4Len
          addss xmm0, r4CY
          movss r4Y, xmm0
          invoke AddHud, r4X, r4Y, $CReal4(12.0), $CReal4(12.0), HUD_ARROW, 0, r4Angle, \
                         0E0FFD040h
        .endif
      .endif
    .endif
    add xbx, sizeof SHIP
    inc dShip
  .endw

  ;Radar: the enemies seen from above in the frame of the ship, 800 units = full radius
  movss xmm0, r4ScreenW
  subss xmm0, $CReal4(100.0)
  movss r4CX, xmm0
  movss xmm0, r4ScreenH
  subss xmm0, $CReal4(100.0)
  movss r4CY, xmm0
  invoke AddHud, r4CX, r4CY, $CReal4(80.0), $CReal4(80.0), HUD_DISC, 0, 0, 070081420h
  invoke AddHud, r4CX, r4CY, $CReal4(80.0), $CReal4(80.0), HUD_RING, $CReal4(1.5), 0, 0A040A0C0h
  invoke AddHud, r4CX, r4CY, $CReal4(40.0), $CReal4(40.0), HUD_RING, $CReal4(1.0), 0, 05040A0C0h
  invoke AddHud, r4CX, r4CY, $CReal4(5.0), $CReal4(5.0), HUD_ARROW, 0, $CReal4(-1.5707963), \
                 0E0FFFFFFh
  lea xbx, Ships
  add xbx, sizeof SHIP
  mov dShip, 1
  .while dShip < MAX_SHIPS
    .if [xbx].SHIP.dType != SHIP_NONE
      invoke LocalOf, offset Ships, addr [xbx + SHIP_POS], addr vLocal
      ;Scale 0.1 pixels per unit, clamp to the rim
      mov vLocal.y, 0
      invoke DXM_Vec3Length, addr vLocal
      mulss xmm0, $CReal4(0.1)
      movss r4Len, xmm0
      minss xmm0, $CReal4(77.0)
      movss xmm1, r4Len
      maxss xmm1, $CReal4(0.001)
      divss xmm0, xmm1
      mulss xmm0, $CReal4(0.1)
      movss xmm1, vLocal.x
      mulss xmm1, xmm0
      addss xmm1, r4CX
      movss r4X, xmm1
      movss xmm1, vLocal.z
      mulss xmm1, xmm0
      movss xmm2, r4CY
      subss xmm2, xmm1
      movss r4Y, xmm2
      mov edx, 0E0FF5040h
      mov eax, dShip
      .if eax == dTarget
        mov edx, 0FFFFD040h
      .endif
      mov dColor, edx
      invoke AddHud, r4X, r4Y, $CReal4(3.0), $CReal4(3.0), HUD_DISC, 0, 0, dColor
    .endif
    add xbx, sizeof SHIP
    inc dShip
  .endw

  ;Bars: shield, hull, afterburner. Width 160 pixels.
  movss xmm0, r4ScreenH
  subss xmm0, $CReal4(76.0)
  movss r4Y, xmm0
  lea xbx, Ships
  BAR macro Value, Scale, Color
    invoke AddHud, $CReal4(176.0), r4Y, $CReal4(81.0), $CReal4(5.0), HUD_RECT, 0, 0, 060203040h
    movss xmm0, Value
    mulss xmm0, $CReal4(Scale)
    xorps xmm1, xmm1
    maxss xmm0, xmm1
    movss r4Width, xmm0
    addss xmm0, $CReal4(96.0)
    movss r4X, xmm0
    invoke AddHud, r4X, r4Y, r4Width, $CReal4(4.0), HUD_RECT, 0, 0, Color
    movss xmm0, r4Y
    addss xmm0, $CReal4(22.0)
    movss r4Y, xmm0
  endm
  BAR [xbx].SHIP.r4Shield, 0.8, 0E040C0FFh
  BAR [xbx].SHIP.r4Hull, 0.8, 0E0FF8030h
  BAR r4Boost, 80.0, 0E0FFE040h
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.CompileVS
; Purpose:    Compile a vertex shader and create it with its input layout.
; Arguments:  Arg1: -> Entry point name (ANSI).
;             Arg2: -> D3D11_INPUT_ELEMENT_DESC array.
;             Arg3: Number of elements.
;             Arg4: -> Variable for the vertex shader.
;             Arg5: -> Variable for the input layout.
; Return:     eax = HRESULT.

Method Application.CompileVS, uses xbx xsi, pEntry:POINTER, pElements:POINTER, dCount:DWORD, \
                                            ppVS:POINTER, ppLayout:POINTER
  local pDevice:POINTER, pSource:POINTER, xSize:XWORD, pBlob:POINTER, pCode:POINTER
  local xCodeSize:XWORD, hResult:DWORD

  SetObject xsi
  mov xbx, [xsi].pD3D
  m2m pDevice, [xbx].$Obj(Direct3D11).pDevice, xax
  invoke DX_GetResource, $OfsCStr("SHADER"), addr xSize
  .if xax == NULL
    mov eax, E_FAIL
    ExitMethod
  .endif
  mov pSource, xax
  OCall xbx::Direct3D11.CompileShader, pSource, xSize, pEntry, $OfsCStrA("vs_4_0"), addr pBlob
  .if FAILED(eax)
    ExitMethod
  .endif
  mov pCode, $ICall(pBlob::ID3D10Blob.GetBufferPointer)
  mov xCodeSize, $ICall(pBlob::ID3D10Blob.GetBufferSize)
  ICall pDevice::ID3D11Device.CreateVertexShader, pCode, xCodeSize, NULL, ppVS
  mov hResult, eax
  .if SUCCEEDED(eax)
    ICall pDevice::ID3D11Device.CreateInputLayout, pElements, dCount, pCode, xCodeSize, ppLayout
    mov hResult, eax
  .endif
  ICall pBlob::ID3D10Blob.Release
  mov eax, hResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.CreateScene
; Purpose:    Create DirectInput (once), the fonts, the camera, the shaders, the buffers and the
;             states. The render targets are created in ResizeScene.
; Arguments:  None.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method Application.CreateScene, uses xbx xdi xsi
  local pDevice:POINTER, pSource:POINTER, xSize:XWORD, hDC:HDC, dSize:DWORD
  local SD:D3D11_SAMPLER_DESC, RD:D3D11_RASTERIZER_DESC, BlD:D3D11_BLEND_DESC
  local DSD:D3D11_DEPTH_STENCIL_DESC

  SetObject xsi
  mov xbx, [xsi].pD3D
  m2m pDevice, [xbx].$Obj(Direct3D11).pDevice, xax

  ;DirectInput lives as long as the window
  .if [xsi].pInput == NULL
    mov xdi, $New(DirectInput8)
    mov [xsi].pInput, xdi
    OCall xdi::DirectInput8.Init, xsi, [xsi].hWnd, DISCL_FOREGROUND or DISCL_NONEXCLUSIVE
    .if eax == FALSE
      invoke MessageBox, [xsi].hWnd, $OfsCStr("DirectInput could not be created."), \
                         offset szAppTitle, MB_OK or MB_ICONERROR
      Destroy [xsi].pInput
      mov [xsi].pInput, NULL
    .endif
  .endif

  ;Fonts: 13 and 34 points at the screen resolution
  mov hDC, $invoke(GetDC, 0)
  invoke GetDeviceCaps, hDC, LOGPIXELSY
  mov edi, eax
  invoke MulDiv, edi, 13, 72
  mov [xsi].dLineHeight, eax
  invoke MulDiv, edi, 34, 72
  mov [xsi].dBigHeight, eax
  invoke ReleaseDC, 0, hDC
  mov xdi, $New(D3D11Font)
  mov [xsi].pFont, xdi
  OCall xdi::D3D11Font.Init, xsi, xbx, $OfsCStr("Consolas"), [xsi].dLineHeight, FW_BOLD
  CHECK_HR
  mov xdi, $New(D3D11Font)
  mov [xsi].pBigFont, xdi
  OCall xdi::D3D11Font.Init, xsi, xbx, $OfsCStr("Arial Black"), [xsi].dBigHeight, FW_HEAVY
  CHECK_HR

  mov xdi, $New(D3D11Camera)
  mov [xsi].pCamera, xdi
  OCall xdi::D3D11Camera.Init, xsi
  m2m [xdi].$Obj(D3D11Camera).r4FOV, $CReal4(1.0), eax
  m2m [xdi].$Obj(D3D11Camera).r4ZNear, $CReal4(0.5), eax
  m2m [xdi].$Obj(D3D11Camera).r4ZFar, $CReal4(4000.0), eax

  ;Shaders
  invoke DX_GetResource, $OfsCStr("SHADER"), addr xSize
  .if xax == NULL
    xor eax, eax
    ExitMethod
  .endif
  mov pSource, xax
  OCall xsi.CompileVS, $OfsCStrA("vs_mesh"), offset MeshLayout, lengthof MeshLayout, \
                       addr [xsi].pVSMesh, addr [xsi].pMeshLayout
  CHECK_HR
  OCall xsi.CompileVS, $OfsCStrA("vs_part"), offset SpriteLayout, lengthof SpriteLayout, \
                       addr [xsi].pVSPart, addr [xsi].pSpriteLayout
  CHECK_HR
  CREATE_SHADER "vs_quad", "vs_4_0", pVSQuad
  CREATE_SHADER "ps_sky", "ps_4_0", pPSSky
  CREATE_SHADER "vs_star", "vs_4_0", pVSStar
  CREATE_SHADER "ps_glow", "ps_4_0", pPSGlow
  CREATE_SHADER "ps_mesh", "ps_4_0", pPSMesh
  CREATE_SHADER "vs_beam", "vs_4_0", pVSBeam
  CREATE_SHADER "vs_dust", "vs_4_0", pVSDust
  CREATE_SHADER "ps_beam", "ps_4_0", pPSBeam
  CREATE_SHADER "vs_hud", "vs_4_0", pVSHud
  CREATE_SHADER "ps_hud", "ps_4_0", pPSHud
  CREATE_SHADER "ps_bright", "ps_4_0", pPSBright
  CREATE_SHADER "ps_blurh", "ps_4_0", pPSBlurH
  CREATE_SHADER "ps_blurv", "ps_4_0", pPSBlurV
  CREATE_SHADER "ps_final", "ps_4_0", pPSFinal

  ;Meshes and buffers
  invoke BuildMeshes
  .if eax == 0                                          ;A ship model is missing
    ExitMethod                                          ;  (eax = FALSE)
  .endif
  imul eax, sizeof MVERTEX
  mov dSize, eax
  OCall xbx::Direct3D11.CreateBuffer, D3D11_BIND_VERTEX_BUFFER, dSize, offset MeshVertices, \
                                      D3D11_USAGE_IMMUTABLE, addr [xsi].pShipVB
  CHECK_HR
  mov eax, dSize
  xor edx, edx
  mov ecx, sizeof MVERTEX
  div ecx
  imul eax, sizeof DXVECTOR3
  mov dSize, eax
  OCall xbx::Direct3D11.CreateBuffer, D3D11_BIND_VERTEX_BUFFER, dSize, offset MeshNormals, \
                                      D3D11_USAGE_IMMUTABLE, addr [xsi].pShipNB
  CHECK_HR
  invoke BuildRockMesh
  OCall xbx::Direct3D11.CreateBuffer, D3D11_BIND_VERTEX_BUFFER, sizeof RockVertices, \
                                      offset RockVertices, D3D11_USAGE_IMMUTABLE, \
                                      addr [xsi].pRockVB
  CHECK_HR
  OCall xbx::Direct3D11.CreateBuffer, D3D11_BIND_INDEX_BUFFER, sizeof RockIndices, \
                                      offset RockIndices, D3D11_USAGE_IMMUTABLE, \
                                      addr [xsi].pRockIB
  CHECK_HR
  OCall xbx::Direct3D11.CreateBuffer, D3D11_BIND_VERTEX_BUFFER, sizeof Sprites, NULL, \
                                      D3D11_USAGE_DYNAMIC, addr [xsi].pSpriteVB
  CHECK_HR
  OCall xbx::Direct3D11.CreateBuffer, D3D11_BIND_CONSTANT_BUFFER, sizeof FRAME_CONSTANTS, NULL, \
                                      D3D11_USAGE_DEFAULT, addr [xsi].pFrameCB
  CHECK_HR
  OCall xbx::Direct3D11.CreateBuffer, D3D11_BIND_CONSTANT_BUFFER, sizeof OBJECT_CONSTANTS, NULL, \
                                      D3D11_USAGE_DEFAULT, addr [xsi].pObjectCB
  CHECK_HR
  OCall xbx::Direct3D11.CreateBuffer, D3D11_BIND_CONSTANT_BUFFER, sizeof POST_CONSTANTS, NULL, \
                                      D3D11_USAGE_DEFAULT, addr [xsi].pPostCB
  CHECK_HR

  ;States
  invoke MemZero, addr SD, sizeof SD
  mov SD.Filter, D3D11_FILTER_MIN_MAG_MIP_LINEAR
  mov SD.AddressU, D3D11_TEXTURE_ADDRESS_CLAMP
  mov SD.AddressV, D3D11_TEXTURE_ADDRESS_CLAMP
  mov SD.AddressW, D3D11_TEXTURE_ADDRESS_CLAMP
  mov SD.ComparisonFunc, D3D11_COMPARISON_NEVER
  m2m SD.MaxLOD, $CReal4(3.402823466e+38), eax
  ICall pDevice::ID3D11Device.CreateSamplerState, addr SD, addr [xsi].pSampler
  CHECK_HR

  invoke MemZero, addr BlD, sizeof BlD
  mov BlD.RenderTarget[0].BlendEnable, TRUE
  mov BlD.RenderTarget[0].SrcBlend, D3D11_BLEND_ONE
  mov BlD.RenderTarget[0].DestBlend, D3D11_BLEND_ONE
  mov BlD.RenderTarget[0].BlendOp, D3D11_BLEND_OP_ADD
  mov BlD.RenderTarget[0].SrcBlendAlpha, D3D11_BLEND_ZERO
  mov BlD.RenderTarget[0].DestBlendAlpha, D3D11_BLEND_ONE
  mov BlD.RenderTarget[0].BlendOpAlpha, D3D11_BLEND_OP_ADD
  mov BlD.RenderTarget[0].RenderTargetWriteMask, D3D11_COLOR_WRITE_ENABLE_ALL
  ICall pDevice::ID3D11Device.CreateBlendState, addr BlD, addr [xsi].pBlendAdd
  CHECK_HR
  mov BlD.RenderTarget[0].SrcBlend, D3D11_BLEND_SRC_ALPHA
  mov BlD.RenderTarget[0].DestBlend, D3D11_BLEND_INV_SRC_ALPHA
  ICall pDevice::ID3D11Device.CreateBlendState, addr BlD, addr [xsi].pBlendAlpha
  CHECK_HR

  invoke MemZero, addr DSD, sizeof DSD
  mov DSD.DepthEnable, FALSE
  mov DSD.DepthWriteMask, D3D11_DEPTH_WRITE_MASK_ZERO
  mov DSD.DepthFunc, D3D11_COMPARISON_ALWAYS
  mov DSD.FrontFace.StencilFailOp, D3D11_STENCIL_OP_KEEP
  mov DSD.FrontFace.StencilDepthFailOp, D3D11_STENCIL_OP_KEEP
  mov DSD.FrontFace.StencilPassOp, D3D11_STENCIL_OP_KEEP
  mov DSD.FrontFace.StencilFunc, D3D11_COMPARISON_ALWAYS
  invoke MemClone, addr DSD.BackFace, addr DSD.FrontFace, sizeof D3D11_DEPTH_STENCILOP_DESC
  ICall pDevice::ID3D11Device.CreateDepthStencilState, addr DSD, addr [xsi].pNoDepth
  CHECK_HR
  mov DSD.DepthEnable, TRUE
  mov DSD.DepthFunc, D3D11_COMPARISON_LESS
  ICall pDevice::ID3D11Device.CreateDepthStencilState, addr DSD, addr [xsi].pDepthRead
  CHECK_HR

  invoke MemZero, addr RD, sizeof RD
  mov RD.FillMode, D3D11_FILL_SOLID
  mov RD.CullMode, D3D11_CULL_NONE
  mov RD.DepthClipEnable, TRUE
  ICall pDevice::ID3D11Device.CreateRasterizerState, addr RD, addr [xsi].pRSNoCull
  CHECK_HR

  ;The first start shows the title with a world to fly through
  .if Ships.dType == SHIP_NONE && dGameState == GS_TITLE
    invoke ResetWorld
  .endif
  invoke SyncMenu, [xsi].hWnd
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Done
; Purpose:    Release DirectInput and finalize the application.
; Arguments:  None.
; Return:     Nothing.

Method Application.Done, uses xsi
  SetObject xsi
  OCall xsi.CaptureMouse, FALSE
  ACall xsi.Done
  .if [xsi].pInput != NULL
    Destroy [xsi].pInput
    mov [xsi].pInput, NULL
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.RenderText
; Purpose:    Draw the text of the HUD, the title and the messages.
; Arguments:  None.
; Return:     Nothing.

Method Application.RenderText, uses xbx xdi xsi
  local cBuffer[160]:CHR, sdY:SDWORD, sdX:SDWORD, dHull:DWORD, dShield:DWORD, dSpeed:DWORD
  local vScr:DXVECTOR3, dDist:DWORD, sdLine:SDWORD, pName:POINTER, pInfo:POINTER, dHigh:DWORD

  SetObject xsi
  mov xbx, [xsi].pFont
  mov eax, [xsi].dLineHeight
  mov sdLine, eax
  OCall xbx::D3D11Font.BeginText

  .if dGameState == GS_TITLE
    mov eax, [xsi].dHeight                              ;Below the title
    shr eax, 1
    sub eax, 150
    add eax, [xsi].dBigHeight
    add eax, sdLine
    mov sdY, eax
    OCall xsi.TextCentered, xbx, sdY, $OfsCStr("Defend the Drift against the Vorr"), TEXT_CYAN
    mov eax, sdLine
    shl eax, 1
    add sdY, eax
    OCall xsi.TextCentered, xbx, sdY, $OfsCStr("Arrows or mouse: steer     A/D: roll     W/S, wheel: throttle"), TEXT_DIM
    mov eax, sdLine
    add sdY, eax
    OCall xsi.TextCentered, xbx, sdY, $OfsCStr("Space, left button: lasers     F, Ctrl, right button: torpedo"), TEXT_DIM
    mov eax, sdLine
    add sdY, eax
    OCall xsi.TextCentered, xbx, sdY, $OfsCStr("Shift: afterburner     T: nearest target     Tab: next target"), TEXT_DIM
    mov eax, sdLine
    add sdY, eax
    OCall xsi.TextCentered, xbx, sdY, $OfsCStr("M: mouse steering     N: sound     P: pause     F11: full screen     Esc: quit"), TEXT_DIM
    mov eax, sdLine
    add sdY, eax
    OCall xsi.TextCentered, xbx, sdY, $OfsCStr("Keypad: 8 4 6 2 steer   7/9 roll   +/- throttle   0 lasers   . torpedo   5 afterburner"), TEXT_DIM
    mov eax, sdLine
    add sdY, eax
    OCall xsi.TextCentered, xbx, sdY, $OfsCStr("Pad: sticks fly   RT lasers   A torpedo   LT afterburner   X/Y target"), TEXT_DIM
    mov eax, sdLine
    shl eax, 1
    add sdY, eax
    ;Difficulty level and its high score
    imul eax, dDifficulty, sizeof DIFFICULTY
    lea xcx, Difficulties
    add xax, xcx
    m2m pName, [xax].DIFFICULTY.pName, xcx
    m2m pInfo, [xax].DIFFICULTY.pInfo, xcx
    invoke wsprintf, addr cBuffer, $OfsCStr("-   %s  (%s)   -"), pName, pInfo
    OCall xsi.TextCentered, xbx, sdY, addr cBuffer, TEXT_YELLOW
    mov eax, sdLine
    add sdY, eax
    OCall xsi.TextCentered, xbx, sdY, $OfsCStr("Difficulty: Left/Right, 1-6 or D-pad"), TEXT_DIM
    mov eax, sdLine
    add sdY, eax
    mov ecx, dDifficulty
    lea xdx, dHiScores
    mov eax, [xdx + xcx*4]
    .if eax != 0
      mov dHigh, eax
      invoke wsprintf, addr cBuffer, $OfsCStr("High score %u"), dHigh
      OCall xsi.TextCentered, xbx, sdY, addr cBuffer, TEXT_YELLOW
    .endif
    mov eax, sdLine
    shl eax, 1
    add sdY, eax
    ;Blinking prompt
    movss xmm0, r4GameTime
    mulss xmm0, $CReal4(2.0)
    cvttss2si eax, xmm0
    .if eax & 1
      OCall xsi.TextCentered, xbx, sdY, $OfsCStr("Press Enter or Start to launch"), TEXT_WHITE
    .endif
  .else
    ;Score line
    invoke GetDiff
    m2m pName, [xax].DIFFICULTY.pName, xcx
    mov ecx, dGameDiff
    lea xdx, dHiScores
    m2m dHigh, [xdx + xcx*4], eax
    invoke wsprintf, addr cBuffer, $OfsCStr("SCORE %u     WAVE %u     HIGH %u     %s"), dScore, \
                     dWave, dHigh, pName
    OCall xbx::D3D11Font.DrawAt, 12, 8, addr cBuffer, TEXT_WHITE
    invoke wsprintf, addr cBuffer, $OfsCStr("%u fps"), [xsi].dFps
    mov eax, sdLine
    add eax, 8
    mov sdY, eax
    OCall xbx::D3D11Font.DrawAt, 12, sdY, addr cBuffer, TEXT_DIM

    ;Labels of the bars, see BuildHud
    lea xdi, Ships
    cvttss2si eax, [xdi].SHIP.r4Shield
    mov dShield, eax
    cvttss2si eax, [xdi].SHIP.r4Hull
    .if SDWORD ptr eax < 0
      xor eax, eax
    .endif
    mov dHull, eax
    cvttss2si eax, [xdi].SHIP.r4Speed
    mov dSpeed, eax
    mov eax, [xsi].dHeight
    sub eax, 76
    mov ecx, sdLine
    shr ecx, 1
    sub eax, ecx
    mov sdY, eax
    OCall xbx::D3D11Font.DrawAt, 16, sdY, $OfsCStr("SHIELD"), TEXT_CYAN
    add sdY, 22
    OCall xbx::D3D11Font.DrawAt, 16, sdY, $OfsCStr("HULL"), 0FFFF9040h
    add sdY, 22
    OCall xbx::D3D11Font.DrawAt, 16, sdY, $OfsCStr("BURNER"), TEXT_YELLOW
    invoke wsprintf, addr cBuffer, $OfsCStr("SPEED %u     TORPEDOES %u"), dSpeed, dTorpedoes
    mov eax, sdY
    sub eax, 66
    mov sdY, eax
    OCall xbx::D3D11Font.DrawAt, 16, sdY, addr cBuffer, TEXT_WHITE

    ;Target information next to its bracket
    mov eax, dTarget
    .if eax != -1 && dGameState == GS_PLAY
      imul eax, sizeof SHIP
      lea xdi, Ships
      add xdi, xax
      .if [xdi].SHIP.dType != SHIP_NONE
        invoke DXM_Vec3Distance, addr [xdi + SHIP_POS], offset Ships.mWorld._41
        cvttss2si eax, xmm0
        mov dDist, eax
        invoke GetShipType, xdi
        invoke wsprintf, addr cBuffer, $OfsCStr("%s  %u m"), [xax].SHIP_TYPE.pName, dDist
        mov eax, [xsi].dHeight
        sub eax, 200
        OCall xbx::D3D11Font.DrawAt, 16, eax, $OfsCStr("TARGET"), TEXT_YELLOW
        mov eax, [xsi].dHeight
        sub eax, 200
        add eax, sdLine
        mov sdY, eax
        OCall xbx::D3D11Font.DrawAt, 16, sdY, addr cBuffer, TEXT_YELLOW
        ;Hull of the target in percent
        invoke GetDiff
        movss xmm1, [xax].DIFFICULTY.r4EnemyHull
        invoke GetShipType, xdi
        mulss xmm1, [xax].SHIP_TYPE.r4Hull
        movss xmm0, [xdi].SHIP.r4Hull
        mulss xmm0, $CReal4(100.0)
        divss xmm0, xmm1
        cvttss2si eax, xmm0
        mov dDist, eax
        invoke wsprintf, addr cBuffer, $OfsCStr("HULL %u%%"), dDist
        mov eax, [xsi].dHeight
        sub eax, 200
        add eax, sdLine
        add eax, sdLine
        mov sdY, eax
        OCall xbx::D3D11Font.DrawAt, 16, sdY, addr cBuffer, TEXT_YELLOW
      .endif
    .endif
  .endif

  ;Pause
  .if [xsi].bPaused != FALSE
    mov eax, [xsi].dHeight
    shr eax, 1
    add eax, 60
    mov sdY, eax
    OCall xsi.TextCentered, xbx, sdY, $OfsCStr("PAUSED - P to continue"), TEXT_WHITE
  .endif
  OCall xbx::D3D11Font.EndText

  ;Big text: title, messages, game over
  mov xbx, [xsi].pBigFont
  OCall xbx::D3D11Font.BeginText
  mov eax, [xsi].dHeight
  shr eax, 1
  sub eax, 150
  mov sdY, eax
  .if dGameState == GS_TITLE
    OCall xsi.TextCentered, xbx, sdY, $OfsCStr("K E S T R E L"), 0FFFFFFFFh
  .elseif dGameState == GS_DEAD
    movss xmm0, r4StateTime
    comiss xmm0, $CReal4(1.5)
    .if !CARRY?
      OCall xsi.TextCentered, xbx, sdY, $OfsCStr("SHIP LOST"), TEXT_RED
      invoke wsprintf, addr cBuffer, $OfsCStr("Score %u"), dScore
      mov eax, [xsi].dBigHeight
      add sdY, eax
      OCall xsi.TextCentered, xbx, sdY, addr cBuffer, TEXT_WHITE
      mov eax, [xsi].dBigHeight
      add sdY, eax
      OCall xsi.TextCentered, xbx, sdY, $OfsCStr("Enter or Start: new game"), TEXT_DIM
    .endif
  .else
    movss xmm0, r4MsgTime
    xorps xmm1, xmm1
    comiss xmm0, xmm1
    .if !CARRY? && pMessage != NULL
      invoke wsprintf, addr cBuffer, pMessage, dWave
      OCall xsi.TextCentered, xbx, sdY, addr cBuffer, TEXT_CYAN
    .endif
  .endif
  OCall xbx::D3D11Font.EndText
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Move
; Purpose:    Read the input, advance the game and place the camera.
; Arguments:  Arg1: Time since the last frame in seconds.
; Return:     Nothing.

Method Application.Move, uses xsi, r4Delta:REAL4
  local r4Dt:REAL4, r4Vol:REAL4, r4Pitch:REAL4

  SetObject xsi
  ;Long frames (dialogs, window moves) don't make the game jump
  movss xmm0, r4Delta
  minss xmm0, $CReal4(0.05)
  movss r4Dt, xmm0
  OCall pPad::XInputPad.Read, r4Dt
  mov bPadActive, eax
  m2m r4KeyDt, r4Dt, eax
  OCall xsi.ReadInput
  .if [xsi].bPaused == FALSE
    invoke UpdateGame, r4Dt
  .endif
  ;Engine sound: louder and higher with the speed, quiet on the title
  xor eax, eax
  mov r4Vol, eax
  m2m r4Pitch, $CReal4(1.0), eax
  .if [xsi].bPaused == FALSE && [xsi].bActive != FALSE && Ships.dType == SHIP_PLAYER
    movss xmm0, Ships.r4Speed
    mulss xmm0, $CReal4(0.0016)
    addss xmm0, $CReal4(0.08)
    .if dGameState == GS_TITLE
      mulss xmm0, $CReal4(0.5)
    .endif
    movss r4Vol, xmm0
    movss xmm0, Ships.r4Speed
    mulss xmm0, $CReal4(0.008)
    addss xmm0, $CReal4(0.6)
    movss r4Pitch, xmm0
  .endif
  OCall pSound::SoundMixer.PlayLoop, SND_LOOP_ENGINE, SND_ENGINE, r4Vol, $CReal4(0.0), r4Pitch
  .if [xsi].bPaused != FALSE || [xsi].bActive == FALSE
    OCall pPad::XInputPad.StopRumble
  .endif
  ;Hide and hold the cursor while flying with the mouse
  xor eax, eax
  .if dGameState == GS_PLAY && bMouseSteer != FALSE && [xsi].bPaused == FALSE && \
      [xsi].bActive != FALSE
    inc eax
  .endif
  OCall xsi.CaptureMouse, eax
  OCall xsi.UpdateCamera, r4Dt
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnActivateApp
; Purpose:    Event procedure for WM_ACTIVATEAPP: pause the game when another application gets
;             the focus.
; Arguments:  Arg1: TRUE if activated.
;             Arg2: Thread ID.
; Return:     eax = Zero.

Method Application.OnActivateApp, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xax, wParam
  mov [xsi].bActive, eax
  .if eax == FALSE
    OCall xsi.CaptureMouse, FALSE
    OCall pPad::XInputPad.StopRumble
    .if dGameState == GS_PLAY && [xsi].bPaused == FALSE
      invoke SendMessage, [xsi].hWnd, WM_COMMAND, IDM_GAME_PAUSE, 0
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnCommand
; Purpose:    Event procedure for WM_COMMAND: File/Setup and the Game menu, the rest goes to
;             D3D11App.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnCommand, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xax, wParam
  .if ax == IDM_FILE_SETUP
    OCall xsi.CaptureMouse, FALSE
    mov xbx, $New(DialogDX11Setup)
    OCall xbx::DialogDX11Setup.Init, xsi, [xsi].hWnd, offset Setup, NULL
    OCall xbx::DialogDX11Setup.Show
    .if eax == IDOK
      OCall xsi.Recreate, offset Setup
    .else
      invoke QueryPerformanceCounter, addr [xsi].qLast  ;Don't jump over the time in the dialog
    .endif
    Destroy xbx
    xor eax, eax
  .elseif ax == IDM_GAME_NEW
    invoke NewGame
    .if [xsi].bPaused != FALSE
      invoke SendMessage, [xsi].hWnd, WM_COMMAND, IDM_GAME_PAUSE, 0
    .endif
    xor eax, eax
  .elseif ax == IDM_GAME_PAUSE
    xor [xsi].bPaused, TRUE
    mov ebx, MF_BYCOMMAND or MF_UNCHECKED
    .if [xsi].bPaused != FALSE
      mov ebx, MF_BYCOMMAND or MF_CHECKED
    .endif
    invoke GetMenu, [xsi].hWnd
    invoke CheckMenuItem, xax, IDM_GAME_PAUSE, ebx
    xor eax, eax
  .elseif ax == IDM_GAME_MOUSE
    xor bMouseSteer, TRUE
    mov r4MouseX, 0
    mov r4MouseY, 0
    mov ebx, MF_BYCOMMAND or MF_UNCHECKED
    .if bMouseSteer != FALSE
      mov ebx, MF_BYCOMMAND or MF_CHECKED
    .endif
    invoke GetMenu, [xsi].hWnd
    invoke CheckMenuItem, xax, IDM_GAME_MOUSE, ebx
    invoke SaveSettings
    xor eax, eax
  .elseif ax >= IDM_DIFF_0 && ax <= IDM_DIFF_5
    movzx eax, ax
    sub eax, IDM_DIFF_0
    invoke SetDifficulty, eax, [xsi].hWnd
    xor eax, eax
  .elseif ax == IDM_GAME_SOUND
    xor bSoundOn, TRUE
    OCall pSound::SoundMixer.Enable, bSoundOn
    OCall pSound::SoundMixer.Play, SND_BEEP, $CReal4(0.5), $CReal4(0.0), $CReal4(1.0)
    invoke SyncMenu, [xsi].hWnd
    invoke SaveSettings
    xor eax, eax
  .elseif ax == IDM_GAME_INVERT
    xor bPadInvertY, TRUE
    invoke SyncMenu, [xsi].hWnd
    invoke SaveSettings
    xor eax, eax
  .else
    OCall xsi.CaptureMouse, FALSE
    ACall xsi.OnCommand, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN: keys that act once per press. Flight controls are
;             read with DirectInput.
; Arguments:  Arg1: Virtual key code.
;             Arg2: Key data.
; Return:     eax = Zero.

Method Application.OnKeyDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xax, wParam
  .if eax == VK_RETURN
    .if dGameState != GS_PLAY
      invoke SendMessage, [xsi].hWnd, WM_COMMAND, IDM_GAME_NEW, 0
    .endif
  .elseif eax == "P" || eax == VK_F5
    .if dGameState == GS_PLAY
      invoke SendMessage, [xsi].hWnd, WM_COMMAND, IDM_GAME_PAUSE, 0
    .endif
  .elseif eax == "M"
    invoke SendMessage, [xsi].hWnd, WM_COMMAND, IDM_GAME_MOUSE, 0
  .elseif eax == "N"
    invoke SendMessage, [xsi].hWnd, WM_COMMAND, IDM_GAME_SOUND, 0
  .elseif eax == "I"
    invoke SendMessage, [xsi].hWnd, WM_COMMAND, IDM_GAME_INVERT, 0
  .elseif eax >= "1" && eax <= "6"
    sub eax, "1"
    invoke SetDifficulty, eax, [xsi].hWnd
  .elseif (eax == VK_LEFT || eax == VK_NUMPAD4) && dGameState != GS_PLAY
    mov eax, dDifficulty
    .if eax > 0
      dec eax
      invoke SetDifficulty, eax, [xsi].hWnd
    .endif
  .elseif (eax == VK_RIGHT || eax == VK_NUMPAD6) && dGameState != GS_PLAY
    mov eax, dDifficulty
    inc eax
    invoke SetDifficulty, eax, [xsi].hWnd
  .elseif eax == "T"
    .if dGameState == GS_PLAY
      invoke PickTarget, FALSE
      OCall pSound::SoundMixer.Play, SND_BEEP, $CReal4(0.4), $CReal4(0.0), $CReal4(1.0)
    .endif
  .elseif eax == VK_TAB
    .if dGameState == GS_PLAY
      invoke PickTarget, TRUE
      OCall pSound::SoundMixer.Play, SND_BEEP, $CReal4(0.4), $CReal4(0.0), $CReal4(1.2)
    .endif
  .else
    ACall xsi.OnKeyDown, wParam, lParam
    ExitMethod
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.PostPass
; Purpose:    Draw a full screen triangle with a pixel shader into a target.
; Arguments:  Arg1: -> ID3D11PixelShader.
;             Arg2: -> RENDER_TARGET or NULL for the back buffer.
;             Arg3: -> Input 0 (ID3D11ShaderResourceView).
;             Arg4: -> Input 1 or NULL.
;             Arg5: Texel step x.
;             Arg6: Texel step y.
; Return:     Nothing.

Method Application.PostPass, uses xbx xdi xsi, pPS:POINTER, pTarget:POINTER, \
                             pSRV0:POINTER, pSRV1:POINTER, r4StepX:REAL4, r4StepY:REAL4
  local pContext:POINTER, SRVs[2]:POINTER

  SetObject xsi
  mov xbx, [xsi].pD3D
  m2m pContext, [xbx].$Obj(Direct3D11).pContext, xax

  ;A texture can't be input and target at once: unbind the inputs first
  mov SRVs[0], NULL
  mov SRVs[sizeof POINTER], NULL
  ICall pContext::ID3D11DeviceContext.PSSetShaderResources, 0, 2, addr SRVs
  mov xdi, pTarget
  .if xdi != NULL
    ICall pContext::ID3D11DeviceContext.OMSetRenderTargets, 1, \
                                        addr [xdi].RENDER_TARGET.pRTV, NULL
    ICall pContext::ID3D11DeviceContext.RSSetViewports, 1, addr [xdi].RENDER_TARGET.Viewport
  .else
    ICall pContext::ID3D11DeviceContext.OMSetRenderTargets, 1, \
                                        addr [xbx].$Obj(Direct3D11).pRTV, NULL
    ICall pContext::ID3D11DeviceContext.RSSetViewports, 1, addr [xbx].$Obj(Direct3D11).Viewport
  .endif
  m2m PostConst.vTexel.x, r4StepX, eax
  m2m PostConst.vTexel.y, r4StepY, eax
  ICall pContext::ID3D11DeviceContext.UpdateSubresource, [xsi].pPostCB, 0, NULL, \
                                                         offset PostConst, 0, 0
  m2m SRVs[0], pSRV0, xax
  m2m SRVs[sizeof POINTER], pSRV1, xax
  ICall pContext::ID3D11DeviceContext.PSSetShaderResources, 0, 2, addr SRVs
  ICall pContext::ID3D11DeviceContext.PSSetShader, pPS, NULL, 0
  ICall pContext::ID3D11DeviceContext.Draw, 3, 0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  KeyRamp
; Purpose:    Keyboard steering: a held key ramps the axis up to full in 0.4 s, so a short tap
;             only nudges the ship; a released key eases it back to 0 in about 0.17 s, so the
;             turn doesn't stop dead or drift on. The opposite key starts again from 0.
; Arguments:  Arg1: -> REAL4 ramp state -1 .. +1.
;             Arg2: Key target, -1, 0 or +1 (more keys may add up, it is clamped).
;             Arg3: Time step [s].
; Return:     xmm0 = Axis value s * (0.3 + 0.7 |s|) (soft start).

KeyRamp proc pState:POINTER, r4Target:REAL4, r4Step:REAL4
  mov xax, pState
  movss xmm0, REAL4 ptr [xax]
  movss xmm1, r4Target
  minss xmm1, $CReal4(1.0)
  maxss xmm1, $CReal4(-1.0)
  xorps xmm3, xmm3
  comiss xmm1, xmm3
  .if ZERO?
    ;Released: back to 0
    movss xmm2, r4Step
    mulss xmm2, $CReal4(6.0)                            ;Back to 0 in 0.17 s
    comiss xmm0, xmm3
    .if !CARRY?
      subss xmm0, xmm2
      maxss xmm0, xmm3
    .else
      addss xmm0, xmm2
      minss xmm0, xmm3
    .endif
  .else
    ;Held: a reversal starts from 0, then ramp up to the target
    movss xmm2, xmm0
    mulss xmm2, xmm1
    comiss xmm2, xmm3
    .if CARRY?
      xorps xmm0, xmm0
    .endif
    movss xmm2, xmm1
    mulss xmm2, r4Step
    mulss xmm2, $CReal4(2.5)                            ;Full in 0.4 s
    addss xmm0, xmm2
    minss xmm0, $CReal4(1.0)
    maxss xmm0, $CReal4(-1.0)
  .endif
  movss REAL4 ptr [xax], xmm0
  ;Soft start: s * (0.3 + 0.7 |s|)
  movss xmm1, xmm0
  comiss xmm0, xmm3
  .if CARRY?
    xorps xmm1, xmm1
    subss xmm1, xmm0
  .endif
  mulss xmm1, $CReal4(0.7)
  addss xmm1, $CReal4(0.3)
  mulss xmm0, xmm1
  ret
KeyRamp endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.ReadInput
; Purpose:    Read keyboard, mouse and game controller with DirectInput into the input variables.
; Arguments:  None.
; Return:     Nothing.

Method Application.ReadInput, uses xbx xdi xsi
  local r4Value:REAL4, dIndex:DWORD, dPressed:DWORD
  local r4KYaw:REAL4, r4KPitch:REAL4, r4KRoll:REAL4

  SetObject xsi
  xor eax, eax
  mov r4InYaw, eax
  mov r4InPitch, eax
  mov r4InRoll, eax
  mov r4InThrottle, eax
  mov bInFire, eax
  mov bInTorpedo, eax
  mov bInBoost, eax

  ;XInput pad: buttons that act once per press
  .if bPadActive != FALSE
    mov xax, pPad
    m2m dPressed, [xax].$Obj(XInputPad).State.dPressed, ecx
    .if dPressed & XINPUT_GAMEPAD_START
      .if dGameState == GS_PLAY
        invoke SendMessage, [xsi].hWnd, WM_COMMAND, IDM_GAME_PAUSE, 0
      .else
        invoke SendMessage, [xsi].hWnd, WM_COMMAND, IDM_GAME_NEW, 0
      .endif
    .elseif (dPressed & XINPUT_GAMEPAD_BACK) && dGameState == GS_PLAY
      invoke SendMessage, [xsi].hWnd, WM_COMMAND, IDM_GAME_PAUSE, 0
    .endif
    .if dGameState != GS_PLAY
      .if dPressed & XINPUT_GAMEPAD_DPAD_LEFT
        mov eax, dDifficulty
        .if eax > 0
          dec eax
          invoke SetDifficulty, eax, [xsi].hWnd
        .endif
      .elseif dPressed & XINPUT_GAMEPAD_DPAD_RIGHT
        mov eax, dDifficulty
        inc eax
        invoke SetDifficulty, eax, [xsi].hWnd
      .endif
    .elseif [xsi].bPaused == FALSE
      .if dPressed & XINPUT_GAMEPAD_X
        invoke PickTarget, FALSE
        OCall pSound::SoundMixer.Play, SND_BEEP, $CReal4(0.4), $CReal4(0.0), $CReal4(1.0)
      .elseif dPressed & XINPUT_GAMEPAD_Y
        invoke PickTarget, TRUE
        OCall pSound::SoundMixer.Play, SND_BEEP, $CReal4(0.4), $CReal4(0.0), $CReal4(1.2)
      .endif
    .endif
  .endif
  .if dGameState == GS_TITLE
    ExitMethod
  .endif

  ;XInput pad: left stick steers, right stick rolls and sets the throttle
  .if bPadActive != FALSE
    mov xcx, pPad
    movss xmm0, [xcx].$Obj(XInputPad).State.r4LX
    addss xmm0, r4InYaw
    movss r4InYaw, xmm0
    movss xmm0, [xcx].$Obj(XInputPad).State.r4LY                           ;Up = nose up, like the arrow keys
    .if bPadInvertY == FALSE
      xorps xmm1, xmm1
      subss xmm1, xmm0
      movss xmm0, xmm1
    .endif
    addss xmm0, r4InPitch
    movss r4InPitch, xmm0
    movss xmm0, r4InRoll
    subss xmm0, [xcx].$Obj(XInputPad).State.r4RX
    .if [xcx].$Obj(XInputPad).State.dButtons & XINPUT_GAMEPAD_LEFT_SHOULDER
      addss xmm0, $CReal4(1.0)
    .endif
    .if [xcx].$Obj(XInputPad).State.dButtons & XINPUT_GAMEPAD_RIGHT_SHOULDER
      subss xmm0, $CReal4(1.0)
    .endif
    movss r4InRoll, xmm0
    movss xmm0, r4InThrottle
    addss xmm0, [xcx].$Obj(XInputPad).State.r4RY
    .if [xcx].$Obj(XInputPad).State.dButtons & XINPUT_GAMEPAD_DPAD_UP
      addss xmm0, $CReal4(1.0)
    .endif
    .if [xcx].$Obj(XInputPad).State.dButtons & XINPUT_GAMEPAD_DPAD_DOWN
      subss xmm0, $CReal4(1.0)
    .endif
    movss r4InThrottle, xmm0
    movss xmm0, [xcx].$Obj(XInputPad).State.r4RT
    comiss xmm0, $CReal4(0.2)
    .if !CARRY?
      mov bInFire, TRUE
    .endif
    movss xmm0, [xcx].$Obj(XInputPad).State.r4LT
    comiss xmm0, $CReal4(0.2)
    .if !CARRY? || ([xcx].$Obj(XInputPad).State.dButtons & XINPUT_GAMEPAD_B)
      mov bInBoost, TRUE
    .endif
    .if [xcx].$Obj(XInputPad).State.dButtons & XINPUT_GAMEPAD_A
      mov bInTorpedo, TRUE
    .endif
  .endif

  mov xbx, [xsi].pInput
  .if xbx == NULL
    jmp @@Clamp
  .endif
  OCall xbx::DirectInput8.GetState

  ;Keyboard: the steering keys go through KeyRamp (ramp-up and damping)
  xor eax, eax
  mov r4KYaw, eax
  mov r4KPitch, eax
  mov r4KRoll, eax
  OCall xbx::DirectInput8.GetDevice, [xbx].$Obj(DirectInput8).dSysKeyboard
  .if xax != NULL
    lea xdi, [xax].DI_DEVICE.State
    KEYAXIS macro Var, KeyPlus, KeyMinus
      movss xmm0, Var
      .if BYTE ptr [xdi + KeyPlus] & 80h
        addss xmm0, $CReal4(1.0)
      .endif
      .if BYTE ptr [xdi + KeyMinus] & 80h
        subss xmm0, $CReal4(1.0)
      .endif
      movss Var, xmm0
    endm
    KEYAXIS r4KYaw, DIK_RIGHT, DIK_LEFT
    KEYAXIS r4KPitch, DIK_DOWN, DIK_UP
    KEYAXIS r4KRoll, DIK_A, DIK_D
    KEYAXIS r4KRoll, DIK_Q, DIK_E
    KEYAXIS r4InThrottle, DIK_W, DIK_S
    ;Numeric keypad (scan codes, so NumLock doesn't matter): 8 4 6 2 steer, 7 9 roll,
    ;+ - throttle, 0 lasers, . or Enter torpedo, 5 afterburner
    KEYAXIS r4KYaw, DIK_NUMPAD6, DIK_NUMPAD4
    KEYAXIS r4KPitch, DIK_NUMPAD2, DIK_NUMPAD8
    KEYAXIS r4KRoll, DIK_NUMPAD7, DIK_NUMPAD9
    KEYAXIS r4InThrottle, DIK_ADD, DIK_SUBTRACT
    mov al, BYTE ptr [xdi + DIK_SPACE]
    or al, BYTE ptr [xdi + DIK_NUMPAD0]
    .if al & 80h
      mov bInFire, TRUE
    .endif
    mov al, BYTE ptr [xdi + DIK_F]
    or al, BYTE ptr [xdi + DIK_LCONTROL]
    or al, BYTE ptr [xdi + DIK_RCONTROL]
    or al, BYTE ptr [xdi + DIK_DECIMAL]
    or al, BYTE ptr [xdi + DIK_NUMPADENTER]
    .if al & 80h
      mov bInTorpedo, TRUE
    .endif
    mov al, BYTE ptr [xdi + DIK_LSHIFT]
    or al, BYTE ptr [xdi + DIK_RSHIFT]
    or al, BYTE ptr [xdi + DIK_NUMPAD5]
    .if al & 80h
      mov bInBoost, TRUE
    .endif
  .endif
  invoke KeyRamp, offset r4KeyYaw, r4KYaw, r4KeyDt
  addss xmm0, r4InYaw
  movss r4InYaw, xmm0
  invoke KeyRamp, offset r4KeyPitch, r4KPitch, r4KeyDt
  addss xmm0, r4InPitch
  movss r4InPitch, xmm0
  invoke KeyRamp, offset r4KeyRoll, r4KRoll, r4KeyDt
  addss xmm0, r4InRoll
  movss r4InRoll, xmm0

  ;Mouse: the movement shifts a virtual stick that springs back slowly; wheel = throttle
  OCall xbx::DirectInput8.GetDevice, [xbx].$Obj(DirectInput8).dSysMouse
  .if xax != NULL && [xsi].bActive != FALSE
    lea xdi, [xax].DI_DEVICE.State
    .if bMouseSteer != FALSE && dGameState == GS_PLAY && [xsi].bPaused == FALSE
      cvtsi2ss xmm0, [xdi].DIMOUSESTATE.lX
      mulss xmm0, $CReal4(0.003)
      addss xmm0, r4MouseX
      mulss xmm0, $CReal4(0.985)
      movss r4MouseX, xmm0
      cvtsi2ss xmm0, [xdi].DIMOUSESTATE.lY
      mulss xmm0, $CReal4(0.003)
      addss xmm0, r4MouseY
      mulss xmm0, $CReal4(0.985)
      movss r4MouseY, xmm0
      ;Limit to the unit circle
      movss xmm0, r4MouseX
      mulss xmm0, xmm0
      movss xmm1, r4MouseY
      mulss xmm1, xmm1
      addss xmm0, xmm1
      sqrtss xmm0, xmm0
      comiss xmm0, $CReal4(1.0)
      .if !CARRY?
        movss xmm1, $CReal4(1.0)
        divss xmm1, xmm0
        movss xmm0, r4MouseX
        mulss xmm0, xmm1
        movss r4MouseX, xmm0
        movss xmm0, r4MouseY
        mulss xmm0, xmm1
        movss r4MouseY, xmm0
      .endif
      movss xmm0, r4InYaw
      addss xmm0, r4MouseX
      movss r4InYaw, xmm0
      movss xmm0, r4InPitch
      addss xmm0, r4MouseY
      movss r4InPitch, xmm0
    .endif
    ;Wheel: 120 per notch, 8% throttle per notch
    cvtsi2ss xmm0, [xdi].DIMOUSESTATE.lZ
    mulss xmm0, $CReal4(0.00066667)
    addss xmm0, r4Throttle
    xorps xmm1, xmm1
    maxss xmm0, xmm1
    minss xmm0, $CReal4(1.0)
    movss r4Throttle, xmm0
    .if [xdi].DIMOUSESTATE.rgbButtons[0] & 80h
      mov bInFire, TRUE
    .endif
    .if [xdi].DIMOUSESTATE.rgbButtons[1] & 80h
      mov bInTorpedo, TRUE
    .endif
  .endif

  ;First other game controller (not when an XInput pad is there, DirectInput sees it too):
  ;stick steers, buttons 1, 2, 3 = lasers, torpedo, afterburner
  mov dIndex, 0
  .while bPadActive == FALSE
    OCall xbx::DirectInput8.GetDevice, dIndex
    .break .if xax == NULL
    .if [xax].DI_DEVICE.dStateSize == sizeof DIJOYSTATE
      lea xdi, [xax].DI_DEVICE.State
      cvtsi2ss xmm0, [xdi].DIJOYSTATE.lX
      mulss xmm0, $CReal4(0.001)
      addss xmm0, r4InYaw
      movss r4InYaw, xmm0
      cvtsi2ss xmm0, [xdi].DIJOYSTATE.lY
      mulss xmm0, $CReal4(0.001)
      addss xmm0, r4InPitch
      movss r4InPitch, xmm0
      .if [xdi].DIJOYSTATE.rgbButtons[0] & 80h
        mov bInFire, TRUE
      .endif
      .if [xdi].DIJOYSTATE.rgbButtons[1] & 80h
        mov bInTorpedo, TRUE
      .endif
      .if [xdi].DIJOYSTATE.rgbButtons[2] & 80h
        mov bInBoost, TRUE
      .endif
      .break
    .endif
    inc dIndex
  .endw

@@Clamp:
  invoke ClampUnit, r4InYaw
  movss r4InYaw, xmm0
  invoke ClampUnit, r4InPitch
  movss r4InPitch, xmm0
  invoke ClampUnit, r4InRoll
  movss r4InRoll, xmm0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ReleaseScene
; Purpose:    Release the scene resources. DirectInput stays.
; Arguments:  None.
; Return:     Nothing.

Method Application.ReleaseScene, uses xsi
  SetObject xsi
  invoke RT_Release, addr [xsi].BloomB
  invoke RT_Release, addr [xsi].BloomA
  invoke RT_Release, addr [xsi].DepthTarget
  invoke RT_Release, addr [xsi].HdrTarget
  SAFE_RELEASE_AND_NULLIFY [xsi].pRSNoCull
  SAFE_RELEASE_AND_NULLIFY [xsi].pDepthRead
  SAFE_RELEASE_AND_NULLIFY [xsi].pNoDepth
  SAFE_RELEASE_AND_NULLIFY [xsi].pBlendAlpha
  SAFE_RELEASE_AND_NULLIFY [xsi].pBlendAdd
  SAFE_RELEASE_AND_NULLIFY [xsi].pSampler
  SAFE_RELEASE_AND_NULLIFY [xsi].pPostCB
  SAFE_RELEASE_AND_NULLIFY [xsi].pObjectCB
  SAFE_RELEASE_AND_NULLIFY [xsi].pFrameCB
  SAFE_RELEASE_AND_NULLIFY [xsi].pSpriteVB
  SAFE_RELEASE_AND_NULLIFY [xsi].pRockIB
  SAFE_RELEASE_AND_NULLIFY [xsi].pRockVB
  SAFE_RELEASE_AND_NULLIFY [xsi].pShipVB
  SAFE_RELEASE_AND_NULLIFY [xsi].pShipNB
  SAFE_RELEASE_AND_NULLIFY [xsi].pSpriteLayout
  SAFE_RELEASE_AND_NULLIFY [xsi].pMeshLayout
  SAFE_RELEASE_AND_NULLIFY [xsi].pPSFinal
  SAFE_RELEASE_AND_NULLIFY [xsi].pPSBlurV
  SAFE_RELEASE_AND_NULLIFY [xsi].pPSBlurH
  SAFE_RELEASE_AND_NULLIFY [xsi].pPSBright
  SAFE_RELEASE_AND_NULLIFY [xsi].pPSHud
  SAFE_RELEASE_AND_NULLIFY [xsi].pVSHud
  SAFE_RELEASE_AND_NULLIFY [xsi].pPSBeam
  SAFE_RELEASE_AND_NULLIFY [xsi].pVSDust
  SAFE_RELEASE_AND_NULLIFY [xsi].pVSBeam
  SAFE_RELEASE_AND_NULLIFY [xsi].pVSPart
  SAFE_RELEASE_AND_NULLIFY [xsi].pPSMesh
  SAFE_RELEASE_AND_NULLIFY [xsi].pVSMesh
  SAFE_RELEASE_AND_NULLIFY [xsi].pPSGlow
  SAFE_RELEASE_AND_NULLIFY [xsi].pVSStar
  SAFE_RELEASE_AND_NULLIFY [xsi].pPSSky
  SAFE_RELEASE_AND_NULLIFY [xsi].pVSQuad
  .if [xsi].pCamera != NULL
    Destroy [xsi].pCamera
    mov [xsi].pCamera, NULL
  .endif
  .if [xsi].pBigFont != NULL
    Destroy [xsi].pBigFont
    mov [xsi].pBigFont, NULL
  .endif
  .if [xsi].pFont != NULL
    Destroy [xsi].pFont
    mov [xsi].pFont, NULL
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Render
; Purpose:    Sky, stars, ships and asteroids, glowing sprites, bloom and tone mapping, HUD, text.
; Arguments:  None.
; Return:     Nothing.

Method Application.Render, uses xbx xdi xsi
  local pContext:POINTER, Mapped:D3D11_MAPPED_SUBRESOURCE, r4Clear[4]:REAL4, dStride:DWORD
  local dStrideN:DWORD
  local dOffset:DWORD, dShip:DWORD, mRot:DXMATRIX, mPart:DXMATRIX, r4StepX:REAL4, r4StepY:REAL4
  local vColor:DXVECTOR3, vTail:DXVECTOR3, r4Size:REAL4, r4T:REAL4, SRVs[2]:POINTER
  local dCount:DWORD, dFirst:DWORD

  SetObject xsi
  .if [xsi].HdrTarget.pRTV == NULL || [xsi].DepthTarget.pDSV == NULL || \
      [xsi].BloomA.pRTV == NULL || [xsi].BloomB.pRTV == NULL
    ExitMethod
  .endif
  mov xbx, [xsi].pD3D
  m2m pContext, [xbx].$Obj(Direct3D11).pContext, xax

  ;FrameConst constants ---------------------------------------------------------------------------------
  mov xdi, [xsi].pCamera
  invoke MemClone, offset FrameConst.mViewProj, addr [xdi].$Obj(D3D11Camera).mViewProj, sizeof DXMATRIX
  invoke DXM_MatrixInverse, offset FrameConst.mInvViewProj, offset FrameConst.mViewProj
  lea xax, [xdi].$Obj(D3D11Camera).vPosition
  DXM_V3Load xmm0, xmm5, xax
  lea xcx, FrameConst.vEyePos
  DXM_V3Store xcx, 0, xmm0, xmm5
  m2m FrameConst.vEyePos.w, r4GameTime, eax
  m2m FrameConst.vCamRight.x, [xdi].$Obj(D3D11Camera).vRight.x, eax
  m2m FrameConst.vCamRight.y, [xdi].$Obj(D3D11Camera).vRight.y, eax
  m2m FrameConst.vCamRight.z, [xdi].$Obj(D3D11Camera).vRight.z, eax
  m2m FrameConst.vCamRight.w, r4ScreenW, eax
  m2m FrameConst.vCamUp.x, [xdi].$Obj(D3D11Camera).vUp.x, eax
  m2m FrameConst.vCamUp.y, [xdi].$Obj(D3D11Camera).vUp.y, eax
  m2m FrameConst.vCamUp.z, [xdi].$Obj(D3D11Camera).vUp.z, eax
  m2m FrameConst.vCamUp.w, r4ScreenH, eax
  m2m FrameConst.vSunDir.x, vSunDir.x, eax
  m2m FrameConst.vSunDir.y, vSunDir.y, eax
  m2m FrameConst.vSunDir.z, vSunDir.z, eax
  m2m FrameConst.vVelocity.x, Ships.vVel.x, eax
  m2m FrameConst.vVelocity.y, Ships.vVel.y, eax
  m2m FrameConst.vVelocity.z, Ships.vVel.z, eax
  .if Ships.dType == SHIP_NONE
    mov FrameConst.vVelocity.x, 0
    mov FrameConst.vVelocity.y, 0
    mov FrameConst.vVelocity.z, 0
  .endif
  ICall pContext::ID3D11DeviceContext.UpdateSubresource, [xsi].pFrameCB, 0, NULL, \
                                                         offset FrameConst, 0, 0

  ;Sprite list: particles, engine flares and torpedo heads, then beams, then the HUD -------------
  mov dSprites, 0
  lea xdi, Particles
  xor ebx, ebx
  .while ebx < MAX_PARTICLES
    movss xmm0, [xdi].PARTICLE.r4Life
    xorps xmm1, xmm1
    comiss xmm0, xmm1
    .if !CARRY? && !ZERO?
      divss xmm0, [xdi].PARTICLE.r4MaxLife              ;t = 1 at birth, 0 at the end
      movss r4T, xmm0
      ;Size = Size1 + (Size0 - Size1) t
      movss xmm1, [xdi].PARTICLE.r4Size0
      subss xmm1, [xdi].PARTICLE.r4Size1
      mulss xmm1, xmm0
      addss xmm1, [xdi].PARTICLE.r4Size1
      movss r4Size, xmm1
      DXM_Splat xmm0
      DXM_V3Load xmm1, xmm5, xdi, PARTICLE.vColor
      mulps xmm1, xmm0
      lea xax, vColor
      DXM_V3Store xax, 0, xmm1, xmm5
      invoke AddPart, addr [xdi].PARTICLE.vPos, r4Size, addr vColor, [xdi].PARTICLE.dShape
    .endif
    add xdi, sizeof PARTICLE
    inc ebx
  .endw
  ;Torpedo heads
  lea xdi, Bolts
  xor ebx, ebx
  .while ebx < MAX_BOLTS
    .if [xdi].BOLT.dKind == BOLT_TORPEDO
      invoke AddPart, addr [xdi].BOLT.vPos, $CReal4(1.4), offset vTorpedoColor, SHAPE_SPARK
      invoke AddPart, addr [xdi].BOLT.vPos, $CReal4(3.0), offset vTrailColor, SHAPE_GLOW
    .endif
    add xdi, sizeof BOLT
    inc ebx
  .endw
  ;Engine cores and navigation lights
  lea xdi, Ships
  xor ebx, ebx
  .while ebx < MAX_SHIPS
    .if [xdi].SHIP.dType != SHIP_NONE
      invoke ShipLights, xdi, ebx
    .endif
    add xdi, sizeof SHIP
    inc ebx
  .endw
  mov eax, dSprites
  mov dPartCount, eax
  mov dPartFirst, 0
  mov dBeamFirst, eax
  ;Laser bolts: 7 units long
  lea xdi, Bolts
  xor ebx, ebx
  .while ebx < MAX_BOLTS
    .if [xdi].BOLT.dKind == BOLT_LASER || [xdi].BOLT.dKind == BOLT_ENEMY
      invoke DXM_Vec3SafeNormalize, addr vTail, addr [xdi].BOLT.vVel, offset vWorldUp
      invoke DXM_Vec3MulAdd, addr vTail, addr [xdi].BOLT.vPos, addr vTail, $CReal4(-7.0)
      .if [xdi].BOLT.dKind == BOLT_LASER
        invoke AddBeam, addr vTail, addr [xdi].BOLT.vPos, $CReal4(0.3), offset vLaserColor
      .else
        invoke AddBeam, addr vTail, addr [xdi].BOLT.vPos, $CReal4(0.35), offset vEnemyLaser
      .endif
    .endif
    add xdi, sizeof BOLT
    inc ebx
  .endw
  mov eax, dSprites
  sub eax, dBeamFirst
  mov dBeamCount, eax
  m2m dHudFirst, dSprites, eax
  OCall xsi.BuildHud
  mov eax, dSprites
  sub eax, dHudFirst
  mov dHudCount, eax
  .if dSprites != 0
    ICall pContext::ID3D11DeviceContext.Map, [xsi].pSpriteVB, 0, D3D11_MAP_WRITE_DISCARD, 0, \
                                             addr Mapped
    .if SUCCEEDED(eax)
      imul eax, dSprites, sizeof SPRITE
      invoke MemClone, Mapped.pData, offset Sprites, eax
      ICall pContext::ID3D11DeviceContext.Unmap, [xsi].pSpriteVB, 0
    .endif
  .endif

  ;Scene into the HDR target -----------------------------------------------------------------------
  ICall pContext::ID3D11DeviceContext.OMSetRenderTargets, 1, addr [xsi].HdrTarget.pRTV, \
                                                          [xsi].DepthTarget.pDSV
  ICall pContext::ID3D11DeviceContext.RSSetViewports, 1, addr [xsi].HdrTarget.Viewport
  xor eax, eax
  mov r4Clear[0], eax
  mov r4Clear[4], eax
  mov r4Clear[8], eax
  mov r4Clear[12], eax
  ICall pContext::ID3D11DeviceContext.ClearRenderTargetView, [xsi].HdrTarget.pRTV, addr r4Clear
  ICall pContext::ID3D11DeviceContext.ClearDepthStencilView, [xsi].DepthTarget.pDSV, \
                                                             D3D11_CLEAR_DEPTH, $CReal4(1.0), 0
  ICall pContext::ID3D11DeviceContext.VSSetConstantBuffers, 0, 1, addr [xsi].pFrameCB
  ICall pContext::ID3D11DeviceContext.PSSetConstantBuffers, 0, 1, addr [xsi].pFrameCB
  ICall pContext::ID3D11DeviceContext.VSSetConstantBuffers, 1, 1, addr [xsi].pObjectCB
  ICall pContext::ID3D11DeviceContext.PSSetConstantBuffers, 1, 1, addr [xsi].pObjectCB
  ICall pContext::ID3D11DeviceContext.PSSetConstantBuffers, 2, 1, addr [xsi].pPostCB
  ICall pContext::ID3D11DeviceContext.PSSetSamplers, 0, 1, addr [xsi].pSampler
  ICall pContext::ID3D11DeviceContext.RSSetState, [xsi].pRSNoCull
  ICall pContext::ID3D11DeviceContext.GSSetShader, NULL, NULL, 0

  ;Sky and stars, no depth
  ICall pContext::ID3D11DeviceContext.OMSetDepthStencilState, [xsi].pNoDepth, 0
  ICall pContext::ID3D11DeviceContext.IASetInputLayout, NULL
  ICall pContext::ID3D11DeviceContext.IASetPrimitiveTopology, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST
  ICall pContext::ID3D11DeviceContext.VSSetShader, [xsi].pVSQuad, NULL, 0
  ICall pContext::ID3D11DeviceContext.PSSetShader, [xsi].pPSSky, NULL, 0
  ICall pContext::ID3D11DeviceContext.Draw, 3, 0
  ICall pContext::ID3D11DeviceContext.OMSetBlendState, [xsi].pBlendAdd, NULL, 0FFFFFFFFh
  ICall pContext::ID3D11DeviceContext.IASetPrimitiveTopology, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP
  ICall pContext::ID3D11DeviceContext.VSSetShader, [xsi].pVSStar, NULL, 0
  ICall pContext::ID3D11DeviceContext.PSSetShader, [xsi].pPSGlow, NULL, 0
  ICall pContext::ID3D11DeviceContext.DrawInstanced, 4, STARS, 0, 0

  ;Ships and asteroids
  ICall pContext::ID3D11DeviceContext.OMSetBlendState, NULL, NULL, 0FFFFFFFFh
  ICall pContext::ID3D11DeviceContext.OMSetDepthStencilState, NULL, 0
  ICall pContext::ID3D11DeviceContext.IASetInputLayout, [xsi].pMeshLayout
  ICall pContext::ID3D11DeviceContext.IASetPrimitiveTopology, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST
  ICall pContext::ID3D11DeviceContext.VSSetShader, [xsi].pVSMesh, NULL, 0
  ICall pContext::ID3D11DeviceContext.PSSetShader, [xsi].pPSMesh, NULL, 0
  mov dStride, sizeof MVERTEX
  mov dOffset, 0
  ICall pContext::ID3D11DeviceContext.IASetVertexBuffers, 0, 1, addr [xsi].pShipVB, \
                                                          addr dStride, addr dOffset
  mov dStrideN, sizeof DXVECTOR3
  ICall pContext::ID3D11DeviceContext.IASetVertexBuffers, 1, 1, addr [xsi].pShipNB, \
                                                          addr dStrideN, addr dOffset
  lea xdi, Ships
  mov dShip, 0
  .while dShip < MAX_SHIPS
    .if [xdi].SHIP.dType != SHIP_NONE
      invoke MemClone, offset ObjConst.mWorld, addr [xdi].SHIP.mWorld, sizeof DXMATRIX
      movss xmm0, [xdi].SHIP.r4Flash
      mulss xmm0, $CReal4(8.0)
      movss ObjConst.vTint.x, xmm0
      movss ObjConst.vTint.y, xmm0
      movss ObjConst.vTint.z, xmm0
      mov ObjConst.vTint.w, 0
      m2m ObjConst.vParams.x, [xdi].SHIP.r4Glow, eax
      ICall pContext::ID3D11DeviceContext.UpdateSubresource, [xsi].pObjectCB, 0, NULL, \
                                                             offset ObjConst, 0, 0
      invoke GetShipType, xdi
      m2m dCount, [xax].SHIP_TYPE.dCount, ecx
      m2m dFirst, [xax].SHIP_TYPE.dFirst, ecx
      ICall pContext::ID3D11DeviceContext.Draw, dCount, dFirst
    .endif
    add xdi, sizeof SHIP
    inc dShip
  .endw
  ICall pContext::ID3D11DeviceContext.IASetVertexBuffers, 0, 1, addr [xsi].pRockVB, \
                                                          addr dStride, addr dOffset
  ;Stream 1 of the rocks: their positions (unit sphere), the pixel shader computes the normal
  ICall pContext::ID3D11DeviceContext.IASetVertexBuffers, 1, 1, addr [xsi].pRockVB, \
                                                          addr dStride, addr dOffset
  ICall pContext::ID3D11DeviceContext.IASetIndexBuffer, [xsi].pRockIB, DXGI_FORMAT_R16_UINT, 0
  lea xdi, Rocks
  mov dShip, 0
  .while dShip < MAX_ROCKS
    ;World = Scale(r) * RotationAxis(axis, angle) * Translation(pos)
    invoke DXM_MatrixScaling, addr mRot, [xdi].ROCK.r4Radius, [xdi].ROCK.r4Radius, \
                              [xdi].ROCK.r4Radius
    invoke DXM_MatrixRotationAxis, addr mPart, addr [xdi].ROCK.vAxis, [xdi].ROCK.r4Angle
    invoke DXM_MatrixMultiply, addr mRot, addr mRot, addr mPart
    invoke DXM_MatrixTranslation, addr mPart, [xdi].ROCK.vPos.x, [xdi].ROCK.vPos.y, \
                                  [xdi].ROCK.vPos.z
    invoke DXM_MatrixMultiply, offset ObjConst.mWorld, addr mRot, addr mPart
    movss xmm0, [xdi].ROCK.r4Flash
    mulss xmm0, $CReal4(3.0)
    movss ObjConst.vTint.x, xmm0
    movss ObjConst.vTint.y, xmm0
    movss ObjConst.vTint.z, xmm0
    m2m ObjConst.vTint.w, [xdi].ROCK.r4Seed, eax
    ICall pContext::ID3D11DeviceContext.UpdateSubresource, [xsi].pObjectCB, 0, NULL, \
                                                           offset ObjConst, 0, 0
    ICall pContext::ID3D11DeviceContext.DrawIndexed, ROCK_INDICES, 0, 0
    add xdi, sizeof ROCK
    inc dShip
  .endw

  ;Glowing things: added, tested against the depth but not written
  ICall pContext::ID3D11DeviceContext.OMSetBlendState, [xsi].pBlendAdd, NULL, 0FFFFFFFFh
  ICall pContext::ID3D11DeviceContext.OMSetDepthStencilState, [xsi].pDepthRead, 0
  ICall pContext::ID3D11DeviceContext.IASetPrimitiveTopology, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP
  ICall pContext::ID3D11DeviceContext.IASetInputLayout, NULL
  ICall pContext::ID3D11DeviceContext.VSSetShader, [xsi].pVSDust, NULL, 0
  ICall pContext::ID3D11DeviceContext.PSSetShader, [xsi].pPSBeam, NULL, 0
  ICall pContext::ID3D11DeviceContext.DrawInstanced, 4, DUST, 0, 0
  mov dStride, sizeof SPRITE
  ICall pContext::ID3D11DeviceContext.IASetInputLayout, [xsi].pSpriteLayout
  ICall pContext::ID3D11DeviceContext.IASetVertexBuffers, 0, 1, addr [xsi].pSpriteVB, \
                                                          addr dStride, addr dOffset
  .if dBeamCount != 0
    ICall pContext::ID3D11DeviceContext.VSSetShader, [xsi].pVSBeam, NULL, 0
    ICall pContext::ID3D11DeviceContext.DrawInstanced, 4, dBeamCount, 0, dBeamFirst
  .endif
  .if dPartCount != 0
    ICall pContext::ID3D11DeviceContext.VSSetShader, [xsi].pVSPart, NULL, 0
    ICall pContext::ID3D11DeviceContext.PSSetShader, [xsi].pPSGlow, NULL, 0
    ICall pContext::ID3D11DeviceContext.DrawInstanced, 4, dPartCount, 0, dPartFirst
  .endif
  ICall pContext::ID3D11DeviceContext.OMSetBlendState, NULL, NULL, 0FFFFFFFFh
  ICall pContext::ID3D11DeviceContext.OMSetDepthStencilState, [xsi].pNoDepth, 0

  ;Post effects ------------------------------------------------------------------------------------
  ICall pContext::ID3D11DeviceContext.IASetInputLayout, NULL
  ICall pContext::ID3D11DeviceContext.IASetPrimitiveTopology, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST
  ICall pContext::ID3D11DeviceContext.VSSetShader, [xsi].pVSQuad, NULL, 0
  m2m PostConst.vParams.x, $CReal4(1.0), eax            ;Exposure
  m2m PostConst.vParams.y, $CReal4(0.9), eax            ;Bloom
  m2m PostConst.vParams.z, r4HitFlash, eax
  m2m PostConst.vParams.w, $CReal4(0.9), eax            ;Threshold
  OCall xsi.PostPass, [xsi].pPSBright, addr [xsi].BloomA, [xsi].HdrTarget.pSRV, NULL, \
                      $CReal4(0.0), $CReal4(0.0)
  fld1
  fidiv [xsi].BloomA.dWidth
  fstp r4StepX
  fld1
  fidiv [xsi].BloomA.dHeight
  fstp r4StepY
  xor edi, edi
  .while edi < 2
    OCall xsi.PostPass, [xsi].pPSBlurH, addr [xsi].BloomB, [xsi].BloomA.pSRV, NULL, \
                        r4StepX, $CReal4(0.0)
    OCall xsi.PostPass, [xsi].pPSBlurV, addr [xsi].BloomA, [xsi].BloomB.pSRV, NULL, \
                        $CReal4(0.0), r4StepY
    movss xmm0, r4StepX
    addss xmm0, xmm0
    movss r4StepX, xmm0
    movss xmm0, r4StepY
    addss xmm0, xmm0
    movss r4StepY, xmm0
    inc edi
  .endw
  OCall xsi.PostPass, [xsi].pPSFinal, NULL, [xsi].HdrTarget.pSRV, [xsi].BloomA.pSRV, \
                      $CReal4(0.0), $CReal4(0.0)
  mov SRVs[0], NULL
  mov SRVs[sizeof POINTER], NULL
  ICall pContext::ID3D11DeviceContext.PSSetShaderResources, 0, 2, addr SRVs

  ;HUD ---------------------------------------------------------------------------------------------
  .if dHudCount != 0
    ICall pContext::ID3D11DeviceContext.OMSetBlendState, [xsi].pBlendAlpha, NULL, 0FFFFFFFFh
    ICall pContext::ID3D11DeviceContext.IASetPrimitiveTopology, \
                                        D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP
    ICall pContext::ID3D11DeviceContext.IASetInputLayout, [xsi].pSpriteLayout
    ICall pContext::ID3D11DeviceContext.IASetVertexBuffers, 0, 1, addr [xsi].pSpriteVB, \
                                                            addr dStride, addr dOffset
    ICall pContext::ID3D11DeviceContext.VSSetShader, [xsi].pVSHud, NULL, 0
    ICall pContext::ID3D11DeviceContext.PSSetShader, [xsi].pPSHud, NULL, 0
    ICall pContext::ID3D11DeviceContext.DrawInstanced, 4, dHudCount, 0, dHudFirst
    ICall pContext::ID3D11DeviceContext.OMSetBlendState, NULL, NULL, 0FFFFFFFFh
  .endif
  ICall pContext::ID3D11DeviceContext.OMSetDepthStencilState, NULL, 0
  ICall pContext::ID3D11DeviceContext.RSSetState, NULL
  OCall xsi.RenderText
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ResizeScene
; Purpose:    Create the render targets in the window size and adapt the camera projection.
; Arguments:  None.
; Return:     Nothing.

Method Application.ResizeScene, uses xbx xdi xsi
  local pDevice:POINTER, dHalfW:DWORD, dHalfH:DWORD

  SetObject xsi
  mov xbx, [xsi].pD3D
  m2m pDevice, [xbx].$Obj(Direct3D11).pDevice, xax
  invoke RT_Create, pDevice, addr [xsi].HdrTarget, [xsi].dWidth, [xsi].dHeight, \
                    DXGI_FORMAT_R16G16B16A16_FLOAT
  invoke RT_Create, pDevice, addr [xsi].DepthTarget, [xsi].dWidth, [xsi].dHeight, \
                    DXGI_FORMAT_D32_FLOAT
  mov eax, [xsi].dWidth
  shr eax, 1
  .if eax == 0
    inc eax
  .endif
  mov dHalfW, eax
  mov eax, [xsi].dHeight
  shr eax, 1
  .if eax == 0
    inc eax
  .endif
  mov dHalfH, eax
  invoke RT_Create, pDevice, addr [xsi].BloomA, dHalfW, dHalfH, DXGI_FORMAT_R16G16B16A16_FLOAT
  invoke RT_Create, pDevice, addr [xsi].BloomB, dHalfW, dHalfH, DXGI_FORMAT_R16G16B16A16_FLOAT
  cvtsi2ss xmm0, [xsi].dWidth
  movss r4ScreenW, xmm0
  cvtsi2ss xmm0, [xsi].dHeight
  movss r4ScreenH, xmm0
  OCall [xsi].pCamera::D3D11Camera.SetProjection, [xsi].dWidth, [xsi].dHeight
  OCall xsi.UpdateCamera, $CReal4(0.0)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.TextCentered
; Purpose:    Draw a line of text centered horizontally.
; Arguments:  Arg1: -> D3D11Font (between BeginText and EndText).
;             Arg2: y in pixels.
;             Arg3: -> Text.
;             Arg4: Color.
; Return:     Nothing.

Method Application.TextCentered, uses xbx xsi, pFontObj:POINTER, sdY:SDWORD, pText:POINTER, \
                                                dColor:DWORD
  local sdX:SDWORD

  SetObject xsi
  mov xbx, pFontObj
  OCall xbx::D3D11Font.GetTextWidth, pText
  mov ecx, [xsi].dWidth
  sub ecx, eax
  sar ecx, 1
  mov sdX, ecx
  OCall xbx::D3D11Font.DrawAt, sdX, sdY, pText, dColor
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.UpdateCamera
; Purpose:    Chase camera behind the player ship; orbit on the title screen; fixed while the
;             wreck burns.
; Arguments:  Arg1: Time step.
; Return:     Nothing.

Method Application.UpdateCamera, uses xbx xdi xsi, r4Dt:REAL4
  local vAt:DXVECTOR3, vOrbit:DXVECTOR3, r4K:REAL4, r4Sin:REAL4, r4Cos:REAL4, r4Angle:REAL4

  SetObject xsi
  mov xdi, [xsi].pCamera
  .if xdi == NULL
    ExitMethod
  .endif
  lea xbx, Ships
  .if dGameState == GS_TITLE
    ;Slow orbit around the ship
    movss xmm0, r4GameTime
    mulss xmm0, $CReal4(0.15)
    movss r4Angle, xmm0
    invoke DXM_SinCos, r4Angle, addr r4Sin, addr r4Cos
    movss xmm0, r4Sin
    mulss xmm0, $CReal4(26.0)
    movss vOrbit.x, xmm0
    m2m vOrbit.y, $CReal4(5.0), eax
    movss xmm0, r4Cos
    mulss xmm0, $CReal4(26.0)
    movss vOrbit.z, xmm0
    invoke DXM_Vec3Add, offset vCamEye, addr [xbx + SHIP_POS], addr vOrbit
    invoke MemClone, addr vAt, addr [xbx + SHIP_POS], sizeof DXVECTOR3
    movss xmm0, vAt.y                                   ;Look above the ship, so it sits
    addss xmm0, $CReal4(9.0)                            ;  below the title text
    movss vAt.y, xmm0
    invoke MemClone, offset vCamUp, offset vWorldUp, sizeof DXVECTOR3
  .elseif dGameState == GS_DEAD
    ;Look at the wreck, drift back slowly
    invoke MemClone, addr vAt, addr [xbx + SHIP_POS], sizeof DXVECTOR3
    movss xmm0, r4Dt
    mulss xmm0, $CReal4(-4.0)
    movss r4K, xmm0
    invoke DXM_Vec3MulAdd, offset vCamEye, offset vCamEye, offset vCamFwd, r4K
  .else
    ;The camera axes follow the ship axes with a short delay
    movss xmm0, r4Dt
    mulss xmm0, $CReal4(6.0)
    minss xmm0, $CReal4(1.0)
    movss r4K, xmm0
    invoke DXM_Vec3Subtract, addr vOrbit, addr [xbx + SHIP_FWD], offset vCamFwd
    invoke DXM_Vec3MulAdd, offset vCamFwd, offset vCamFwd, addr vOrbit, r4K
    invoke DXM_Vec3SafeNormalize, offset vCamFwd, offset vCamFwd, addr [xbx + SHIP_FWD]
    invoke DXM_Vec3Subtract, addr vOrbit, addr [xbx + SHIP_UP], offset vCamUp
    invoke DXM_Vec3MulAdd, offset vCamUp, offset vCamUp, addr vOrbit, r4K
    invoke DXM_Vec3SafeNormalize, offset vCamUp, offset vCamUp, addr [xbx + SHIP_UP]
    ;Eye = P - F 15 + U 4, looking at P + F 30 + U 2
    invoke DXM_Vec3MulAdd, offset vCamEye, addr [xbx + SHIP_POS], offset vCamFwd, $CReal4(-15.0)
    invoke DXM_Vec3MulAdd, offset vCamEye, offset vCamEye, offset vCamUp, $CReal4(4.0)
    invoke DXM_Vec3MulAdd, addr vAt, addr [xbx + SHIP_POS], offset vCamFwd, $CReal4(30.0)
    invoke DXM_Vec3MulAdd, addr vAt, addr vAt, offset vCamUp, $CReal4(2.0)
  .endif
  OCall xdi::D3D11Camera.LookAtPoint, offset vCamEye, addr vAt, offset vCamUp
  OCall xdi::D3D11Camera.Update, $CReal4(0.0)
MethodEnd


.code
start proc                                              ;Program entry point
  SysInit                                               ;Runtime initialization of OOP model

  invoke D3D11Setup_Default, offset Setup
  invoke D3D11Setup_Load, offset szSetupFile, offset Setup
  invoke LoadSettings
  mov pSound, $New(SoundMixer)
  OCall pSound::SoundMixer.Init, NULL, offset SynthTable, SND_COUNT   ;FALSE: silent, no device
  OCall pSound::SoundMixer.Enable, bSoundOn
  mov pPad, $New(XInputPad)
  OCall pPad::XInputPad.Init, NULL, -1                  ;FALSE: no XInput, keyboard, mouse, DInput

  OCall $ObjTmpl(Application)::Application.Init, offset Setup
  OCall $ObjTmpl(Application)::Application.Run
  OCall $ObjTmpl(Application)::Application.Done

  Destroy pPad
  Destroy pSound
  invoke SaveSettings

  SysDone                                               ;Runtime finalization of the OOP model
  invoke ExitProcess, 0                                 ;Exit program returning 0 to the OS
start endp

end
