; ==================================================================================================
; Title:      Canyon3D_Missions.inc
; Author:     G. Friedrich
; Version:    See Canyon3D.asm
; Purpose:    Enemies and missions of the 3 worlds. Included by Canyon3D_Game.inc.
; Notes:      - Flying enemies appear when the jet reaches the place of the event. Things on the ground
;               stand at the place itself, they appear early in the haze.
;             - The last event of a mission has the kind KIND_NONE.
; ==================================================================================================


KIND_NONE           equ   0
KIND_FIGHTER        equ   1                             ;Comes from ahead
KIND_CHASER         equ   2                             ;Overtakes and flies ahead
KIND_ACE            equ   3
KIND_HELI           equ   4
KIND_SAM            equ   5
KIND_BUNKER         equ   6
KIND_DEPOT          equ   7
KIND_RING           equ   8
KIND_BOMBER         equ   9
KIND_GUNSHIP        equ   10
KIND_FORT           equ   11
KIND_TURRET         equ   12                            ;Parts of the fortress
KIND_ENGINE         equ   13
KIND_CORE           equ   14
KIND_ARCH           equ   15
KIND_TEXT           equ   16                            ;Only a message
KIND_COUNT          equ   17

KINDDATA struc
  dModel        DWORD     ?
  r4Hits        REAL4     ?
  r4Radius      REAL4     ?                             ;For hits [m]
  dScore        DWORD     ?
  r4Blast       REAL4     ?                             ;Size of the explosion
  r4Fire        REAL4     ?                             ;Time between shots [s], 0 = never
  r4Lead        REAL4     ?                             ;Appears so far ahead of its place
  bTarget       DWORD     ?                             ;Can be shot
  bBoss         DWORD     ?
KINDDATA ends

MISSIONEVENT struc
  r4Z           REAL4     ?
  dKind         DWORD     ?
  dCount        DWORD     ?
  r4Off         REAL4     ?                             ;Beside the middle of the canyon
  r4Up          REAL4     ?                             ;Height above the ground
  r4StepZ       REAL4     ?                             ;Distances of several
  r4StepOff     REAL4     ?
  pText         POINTER   ?                             ;Radio message or NULL
MISSIONEVENT ends

FORTPART struc
  r4X           REAL4     ?
  r4Y           REAL4     ?
  r4Z           REAL4     ?
  dKind         DWORD     ?                             ;Not first: UASM reads {K... as a mask register
FORTPART ends

Ev macro Where_:req, Kind:req, Count:req, Aside:req, Up_:req, StepZ:req, StepOff:req, Text:=<NULL>
  MISSIONEVENT {Where_, Kind, Count, Aside, Up_, StepZ, StepOff, Text}
endm

.const
KindTable   KINDDATA  {MODEL_JET,      1.0,   1.0,  0,    1.0,  0.0,  0.0,    FALSE, FALSE}
            KINDDATA  {MODEL_FIGHTER,  2.0,   9.0,  100,  9.0,  1.3,  0.0,    TRUE,  FALSE}
            KINDDATA  {MODEL_FIGHTER,  4.0,   8.5,  150,  9.0,  2.6,  0.0,    TRUE,  FALSE}
            KINDDATA  {MODEL_FIGHTER,  46.0,  9.0,  1500, 13.0, 1.5,  0.0,    TRUE,  TRUE}
            KINDDATA  {MODEL_HELI,     6.0,   9.5,  200,  10.0, 2.2,  2600.0, TRUE,  FALSE}
            KINDDATA  {MODEL_SAM,      4.0,   8.0,  250,  10.0, 4.2,  2600.0, TRUE,  FALSE}
            KINDDATA  {MODEL_BUNKER,   7.0,   8.5,  200,  9.0,  1.7,  2600.0, TRUE,  FALSE}
            KINDDATA  {MODEL_DEPOT,    6.0,   16.0, 300,  22.0, 0.0,  2600.0, TRUE,  FALSE}
            KINDDATA  {MODEL_RING,     1.0,   17.0, 100,  1.0,  0.0,  2600.0, FALSE, FALSE}
            KINDDATA  {MODEL_BOMBER,   48.0,  22.0, 1000, 24.0, 1.4,  0.0,    TRUE,  FALSE}
            KINDDATA  {MODEL_BOMBER,   230.0, 32.0, 5000, 34.0, 1.6,  0.0,    TRUE,  TRUE}
            KINDDATA  {MODEL_FORT,     1.0,   40.0, 0,    40.0, 6.0,  0.0,    FALSE, FALSE}
            KINDDATA  {MODEL_TURRET,   20.0,  15.0, 400,  12.0, 2.6,  0.0,    TRUE,  TRUE}
            KINDDATA  {MODEL_ENGINE,   46.0,  24.0, 1000, 22.0, 0.0,  0.0,    TRUE,  TRUE}
            KINDDATA  {MODEL_CORE,     110.0, 23.0, 8000, 40.0, 0.9,  0.0,    TRUE,  TRUE}
            KINDDATA  {MODEL_ARCH,     1.0,   1.0,  250,  1.0,  0.0,  2900.0, FALSE, FALSE}
            KINDDATA  {MODEL_JET,      1.0,   1.0,  0,    1.0,  0.0,  0.0,    FALSE, FALSE}

;Turrets and engines on the fortress, the core comes last
FORT_PARTS      equ   11
FORT_FIRST      equ   10                                ;Turrets and engines
FortParts   FORTPART  {-46.0, 8.6, -57.0, KIND_TURRET}
            FORTPART  {46.0, 8.6, -57.0, KIND_TURRET}
            FORTPART  {-74.0, 7.6, -58.0, KIND_TURRET}
            FORTPART  {74.0, 7.6, -58.0, KIND_TURRET}
            FORTPART  {-17.0, 13.5, -72.0, KIND_TURRET}
            FORTPART  {17.0, 13.5, -72.0, KIND_TURRET}
            FORTPART  {-58.0, -16.0, -32.0, KIND_ENGINE}
            FORTPART  {58.0, -16.0, -32.0, KIND_ENGINE}
            FORTPART  {-90.0, -13.0, -36.0, KIND_ENGINE}
            FORTPART  {90.0, -13.0, -36.0, KIND_ENGINE}
            FORTPART  {0.0, 1.0, -97.0, KIND_CORE}

CStr szM1A, "Control: enemies in the red canyon. Follow the river and clear the way."
CStr szM1B, "Control: tank trucks ahead. Destroy them."
CStr szM1C, "Control: missiles on the ground. Roll to escape them."
CStr szM1D, "Control: fly through the green rings. They repair the jet."
CStr szM1E, "Control: a bomber. Get it before it escapes."
CStr szM1F, "Control: well done. The way to the end of the canyon is free."
CStr szM1Z, "Control: warning, the Red Aces are behind you."
CStr szM2A, "Control: the pass to the north. Snow is coming, keep your eyes open."
CStr szM2B, "Control: the bridge is high enough. Fly below it."
CStr szM2C, "Control: helicopters over the lake."
CStr szM2D, "Control: two bombers with escort."
CStr szM2E, "Control: supplies are ahead."
CStr szM2Z, "Control: something very big comes from behind. It is their gunship."
CStr szM3A, "Control: the dark gorge. Behind it flies the fortress."
CStr szM3B, "Control: do not touch the lava."
CStr szM3C, "Control: strong defense ahead."
CStr szM3D, "Control: last supplies before the fortress."
CStr szM3Z, "Control: there it is. First the turrets and engines, then the core."

align @WordSize
Mission1 label MISSIONEVENT
  Ev 700.0,   KIND_TEXT,    1, 0.0,   0.0,   0.0,   0.0, offset szM1A
  Ev 1500.0,  KIND_FIGHTER, 3, -40.0, 85.0,  70.0,  40.0
  Ev 3300.0,  KIND_ARCH,    1, 0.0,   0.0,   0.0,   0.0
  Ev 3000.0,  KIND_CHASER,  2, -30.0, 90.0,  40.0,  60.0
  Ev 4900.0,  KIND_DEPOT,   2, -52.0, 0.0,   260.0, 104.0, offset szM1B
  Ev 5300.0,  KIND_HELI,    2, -40.0, 75.0,  120.0, 80.0
  Ev 6300.0,  KIND_SAM,     2, 50.0,  0.0,   200.0, -100.0, offset szM1C
  Ev 6000.0,  KIND_FIGHTER, 4, -60.0, 95.0,  60.0,  40.0
  Ev 7300.0,  KIND_ARCH,    1, 0.0,   0.0,   0.0,   0.0
  Ev 8000.0,  KIND_RING,    1, 0.0,   60.0,  0.0,   0.0, offset szM1D
  Ev 8100.0,  KIND_CHASER,  3, -50.0, 95.0,  50.0,  50.0
  Ev 9700.0,  KIND_BUNKER,  3, -54.0, 0.0,   170.0, 54.0
  Ev 10300.0, KIND_ARCH,    1, 0.0,   0.0,   0.0,   0.0
  Ev 10400.0, KIND_HELI,    3, -60.0, 70.0,  160.0, 60.0
  Ev 11100.0, KIND_BOMBER,  1, 0.0,   120.0, 0.0,   0.0, offset szM1E
  Ev 12900.0, KIND_ARCH,    1, 0.0,   0.0,   0.0,   0.0
  Ev 13200.0, KIND_FIGHTER, 5, -70.0, 90.0,  60.0,  35.0
  Ev 14200.0, KIND_SAM,     2, -50.0, 0.0,   160.0, 100.0
  Ev 14500.0, KIND_CHASER,  3, -40.0, 100.0, 60.0,  40.0
  Ev 15900.0, KIND_RING,    1, 0.0,   70.0,  0.0,   0.0, offset szM1F
  Ev 17000.0, KIND_ACE,     3, -60.0, 100.0, 50.0,  60.0, offset szM1Z
  Ev 1.0e9,   KIND_NONE,    0, 0.0,   0.0,   0.0,   0.0

Mission2 label MISSIONEVENT
  Ev 700.0,   KIND_TEXT,    1, 0.0,   0.0,   0.0,   0.0, offset szM2A
  Ev 1500.0,  KIND_CHASER,  3, -50.0, 95.0,  40.0,  50.0
  Ev 3400.0,  KIND_ARCH,    1, 0.0,   0.0,   0.0,   0.0, offset szM2B
  Ev 3300.0,  KIND_FIGHTER, 4, -60.0, 90.0,  50.0,  40.0
  Ev 5200.0,  KIND_HELI,    3, -80.0, 65.0,  130.0, 80.0, offset szM2C
  Ev 6000.0,  KIND_SAM,     3, -90.0, 0.0,   130.0, 90.0
  Ev 6200.0,  KIND_CHASER,  3, -50.0, 95.0,  40.0,  50.0
  Ev 7600.0,  KIND_ARCH,    1, 0.0,   0.0,   0.0,   0.0
  Ev 8100.0,  KIND_RING,    1, 0.0,   60.0,  0.0,   0.0, offset szM2E
  Ev 8000.0,  KIND_FIGHTER, 5, 70.0,  95.0,  50.0,  -35.0
  Ev 9200.0,  KIND_BOMBER,  2, -60.0, 125.0, 60.0,  120.0, offset szM2D
  Ev 9900.0,  KIND_CHASER,  2, -40.0, 90.0,  40.0,  80.0
  Ev 11600.0, KIND_DEPOT,   2, -80.0, 0.0,   220.0, 160.0
  Ev 11900.0, KIND_BUNKER,  4, -90.0, 0.0,   120.0, 60.0
  Ev 12700.0, KIND_ARCH,    1, 0.0,   0.0,   0.0,   0.0
  Ev 12800.0, KIND_HELI,    4, -90.0, 75.0,  90.0,  60.0
  Ev 13700.0, KIND_FIGHTER, 5, -70.0, 90.0,  50.0,  35.0
  Ev 14500.0, KIND_CHASER,  4, -60.0, 100.0, 40.0,  40.0
  Ev 16000.0, KIND_RING,    2, 0.0,   60.0,  500.0, 40.0, offset szM2E
  Ev 17200.0, KIND_GUNSHIP, 1, 0.0,   125.0, 0.0,   0.0, offset szM2Z
  Ev 1.0e9,   KIND_NONE,    0, 0.0,   0.0,   0.0,   0.0

Mission3 label MISSIONEVENT
  Ev 700.0,   KIND_TEXT,    1, 0.0,   0.0,   0.0,   0.0, offset szM3A
  Ev 1400.0,  KIND_FIGHTER, 5, -50.0, 90.0,  50.0,  25.0
  Ev 2900.0,  KIND_ARCH,    1, 0.0,   0.0,   0.0,   0.0, offset szM3B
  Ev 3000.0,  KIND_CHASER,  4, -60.0, 95.0,  40.0,  40.0
  Ev 4700.0,  KIND_SAM,     3, 48.0,  0.0,   160.0, -48.0
  Ev 5000.0,  KIND_HELI,    3, -50.0, 75.0,  120.0, 50.0
  Ev 6000.0,  KIND_ARCH,    1, 0.0,   0.0,   0.0,   0.0
  Ev 6100.0,  KIND_RING,    1, 0.0,   70.0,  0.0,   0.0
  Ev 6400.0,  KIND_BOMBER,  1, 0.0,   125.0, 0.0,   0.0
  Ev 7000.0,  KIND_FIGHTER, 5, -60.0, 95.0,  50.0,  30.0
  Ev 8900.0,  KIND_BUNKER,  4, -48.0, 0.0,   140.0, 32.0, offset szM3C
  Ev 9400.0,  KIND_SAM,     3, -48.0, 0.0,   150.0, 48.0
  Ev 9000.0,  KIND_CHASER,  4, -60.0, 100.0, 40.0,  40.0
  Ev 10300.0, KIND_ARCH,    1, 0.0,   0.0,   0.0,   0.0
  Ev 11000.0, KIND_RING,    1, 0.0,   70.0,  0.0,   0.0
  Ev 11200.0, KIND_BOMBER,  2, -50.0, 125.0, 60.0,  100.0
  Ev 13200.0, KIND_HELI,    4, -60.0, 80.0,  110.0, 40.0
  Ev 13500.0, KIND_FIGHTER, 6, -70.0, 90.0,  50.0,  28.0
  Ev 14300.0, KIND_ARCH,    1, 0.0,   0.0,   0.0,   0.0
  Ev 14600.0, KIND_CHASER,  4, -60.0, 95.0,  40.0,  40.0
  Ev 16200.0, KIND_RING,    3, -30.0, 70.0,  400.0, 30.0, offset szM3D
  Ev 17600.0, KIND_FORT,    1, 0.0,   160.0, 0.0,   0.0, offset szM3Z
  Ev 1.0e9,   KIND_NONE,    0, 0.0,   0.0,   0.0,   0.0

Missions        POINTER   offset Mission1, offset Mission2, offset Mission3
ArchModels      DWORD     MODEL_ARCH, MODEL_VIADUCT, MODEL_SPIRES
ArchWidth       REAL4     64.0, 88.0, 58.0              ;Half width of the opening
ArchHeight      REAL4     84.0, 88.0, 86.0
ArchTints       REAL4     0.36, 0.52, 0.84              ;Blue green red
                REAL4     0.92, 0.95, 1.0
                REAL4     0.36, 0.32, 0.34
GameCeilings    REAL4     270.0, 320.0, 270.0
.code
