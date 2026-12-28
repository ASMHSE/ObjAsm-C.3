; ==================================================================================================
; Title:      Maze3D_Models.inc
; Author:     G. Friedrich
; Version:    See Maze3D.asm
; Purpose:    Shapes of the robots, the weapons and the items.
; Notes:      - A part (PART_xxx) is a model of SceneModels made of the rows of GameShapes: boxes with
;               rounded edges, cylinders, balls and claws. They can be tapered and tilted.
;             - Each part exists twice: the fine one, and a simple one for the distance. The simple one
;               has no rounded edges, fewer corners, and no shapes with SHAPE_NEAR.
;             - The hands of the player come from Res\Models.bin, made by Res\Maze3D_Hands.py.
;             - Unit: 1 cell. The origin of a robot is the floor below it, the origin of a leg or an
;               arm is its joint. +z is the front.
; ==================================================================================================


SHAPE_BOX           equ   0                             ;Ends at the bottom and at the top
SHAPE_CYL_X         equ   1                             ;Cylinder along the x axis
SHAPE_CYL_Y         equ   2
SHAPE_CYL_Z         equ   3
SHAPE_BALL          equ   4
SHAPE_CLAW          equ   5                             ;Along the z axis, curved down at the front. r4Top: 1 = pointed, 0 = round

SHAPE_MIRROR        equ   1                             ;The same shape on the left side (-x) too
SHAPE_NEAR          equ   2                             ;Only in the fine part
SHAPE_BOTH          equ   SHAPE_MIRROR or SHAPE_NEAR

SHAPE_MAX_POINTS    equ   16                            ;Corners of a cylinder and of a ball
SHAPE_BALL_STEPS    equ   10
SHAPE_CLAW_STEPS    equ   6
SHAPE_CLAW_POINTS   equ   8
SHAPE_MAX_FACES     equ   512                           ;Enough for a ball and its mirrored copy
MODEL_MAX_VERTS     equ   4096                          ;Largest mesh of the camera
MODEL_FULL          equ   3000                          ;Vertices. Then the next shape begins a new model

MAZESHAPE struc
  dPart         DWORD     ?
  r4X0          REAL4     ?
  r4Y0          REAL4     ?
  r4Z0          REAL4     ?
  r4X1          REAL4     ?
  r4Y1          REAL4     ?
  r4Z1          REAL4     ?
  r4Top         REAL4     ?                             ;Size of the end / size of the start
  dColor        DWORD     ?
  dShape        DWORD     ?                             ;SHAPE_xxx
  dFlags        DWORD     ?
  r4Edge        REAL4     ?                             ;Size of the rounded edges, less than half of the shape
  r4TiltX       REAL4     ?                             ;[degrees] around the middle, positive: top to the back
  r4TiltZ       REAL4     ?                             ;[degrees] positive: top to the left (-x)
MAZESHAPE ends

SHAPEFACE struc
  dCorners      DWORD     ?                             ;3 or 4
  Corner        D3Vector  4 dup({})
  Area          D3Vector  {}                            ;Normal vector, its length is the double area
  Nrm           D3Vector  {}                            ;The same with length 1
SHAPEFACE ends

;Model that is being built
MODELWORK struc
  pVerts        POINTER   ?                             ;MODELVERTEX
  pIndices      POINTER   ?                             ;WORD
  pFaces        POINTER   ?                             ;SHAPEFACE of the current shape
  dVerts        DWORD     ?
  dFirstVert    DWORD     ?                             ;First vertex of the current shape
  dIndices      DWORD     ?
  dFaces        DWORD     ?
  r4Radius      REAL4     ?
MODELWORK ends

.const
;                          Part                X0        Y0        Z0        X1        Y1        Z1    Top   Color             Shape        Flags         Edge    Tilt x, z
GameShapes      MAZESHAPE {PART_BODY,        -0.0900,   0.3620,  -0.0650,   0.0900,   0.4350,   0.0650, 1.00, $RGB( 62, 66, 74), SHAPE_BOX,   0,            0.0160,   0.0,   0.0}  ;Hip
                MAZESHAPE {PART_BODY,        -0.1000,   0.4250,  -0.0720,   0.1000,   0.4500,   0.0720, 1.00, $RGB(196,112, 40), SHAPE_BOX,   0,            0.0080,   0.0,   0.0}
                MAZESHAPE {PART_BODY,        -0.0760,   0.4450,  -0.0600,   0.0760,   0.5200,   0.0600, 1.00, $RGB( 34, 34, 40), SHAPE_CYL_Y, 0,            0.0000,   0.0,   0.0}  ;Belly
                MAZESHAPE {PART_BODY,        -0.0820,   0.4680,  -0.0660,   0.0820,   0.4820,   0.0660, 1.00, $RGB( 62, 66, 74), SHAPE_CYL_Y, SHAPE_NEAR,   0.0040,   0.0,   0.0}
                MAZESHAPE {PART_BODY,        -0.0820,   0.4920,  -0.0660,   0.0820,   0.5060,   0.0660, 1.00, $RGB( 62, 66, 74), SHAPE_CYL_Y, SHAPE_NEAR,   0.0040,   0.0,   0.0}
                MAZESHAPE {PART_BODY,        -0.1150,   0.5080,  -0.0800,   0.1150,   0.6720,   0.0850, 1.22, $RGB(112,128,146), SHAPE_BOX,   0,            0.0280,   0.0,   0.0}  ;Chest
                MAZESHAPE {PART_BODY,         0.0100,   0.5720,   0.0720,   0.1080,   0.6620,   0.1120, 1.00, $RGB(196,112, 40), SHAPE_BOX,   SHAPE_MIRROR, 0.0120,  -8.0,   0.0}
                MAZESHAPE {PART_BODY,        -0.0340,   0.5120,   0.0740,   0.0340,   0.5720,   0.1040, 1.00, $RGB( 34, 34, 40), SHAPE_CYL_Z, 0,            0.0060,   0.0,   0.0}
                MAZESHAPE {PART_BODY,        -0.0750,   0.4900,  -0.1450,   0.0750,   0.6550,  -0.0720, 1.00, $RGB( 62, 66, 74), SHAPE_BOX,   0,            0.0180,   0.0,   0.0}  ;Back
                MAZESHAPE {PART_BODY,         0.0120,   0.5000,  -0.1900,   0.0660,   0.6700,  -0.1360, 1.00, $RGB(196,112, 40), SHAPE_CYL_Y, SHAPE_MIRROR, 0.0140,   0.0,   0.0}
                MAZESHAPE {PART_BODY,         0.0180,   0.5550,  -0.1940,   0.0600,   0.5700,  -0.1320, 1.00, $RGB( 34, 34, 40), SHAPE_CYL_Y, SHAPE_BOTH,   0.0000,   0.0,   0.0}
                MAZESHAPE {PART_BODY,         0.1420,   0.5750,  -0.0740,   0.2580,   0.7020,   0.0740, 1.00, $RGB(196,112, 40), SHAPE_BALL,  SHAPE_MIRROR, 0.0000,   0.0,   0.0}  ;Shoulders
                MAZESHAPE {PART_BODY,         0.1500,   0.6060,  -0.0520,   0.2680,   0.6720,   0.0520, 1.00, $RGB( 62, 66, 74), SHAPE_CYL_X, SHAPE_MIRROR, 0.0080,   0.0,   0.0}
                MAZESHAPE {PART_BODY,        -0.0320,   0.6650,  -0.0300,   0.0320,   0.7200,   0.0300, 1.00, $RGB( 34, 34, 40), SHAPE_CYL_Y, 0,            0.0000,   0.0,   0.0}  ;Neck
                MAZESHAPE {PART_BODY,        -0.0760,   0.7120,  -0.0750,   0.0760,   0.8260,   0.0750, 0.86, $RGB(140,154,170), SHAPE_BOX,   0,            0.0260,   0.0,   0.0}  ;Head
                MAZESHAPE {PART_BODY,        -0.0660,   0.7420,   0.0520,   0.0660,   0.7920,   0.0880, 1.00, $RGB( 12, 12, 14), SHAPE_BOX,   0,            0.0100,   0.0,   0.0}
                MAZESHAPE {PART_BODY,        -0.0460,   0.7120,   0.0460,   0.0460,   0.7400,   0.0860, 1.00, $RGB( 62, 66, 74), SHAPE_BOX,   0,            0.0080,   0.0,   0.0}
                MAZESHAPE {PART_BODY,        -0.0130,   0.8120,  -0.0620,   0.0130,   0.8420,   0.0520, 1.00, $RGB(196,112, 40), SHAPE_BOX,   0,            0.0060,   0.0,   0.0}
                MAZESHAPE {PART_BODY,         0.0660,   0.7400,  -0.0280,   0.0900,   0.7960,   0.0280, 1.00, $RGB( 62, 66, 74), SHAPE_CYL_X, SHAPE_MIRROR, 0.0060,   0.0,   0.0}
                MAZESHAPE {PART_BODY,         0.0790,   0.7850,  -0.0060,   0.0870,   0.9120,   0.0020, 1.00, $RGB( 34, 34, 40), SHAPE_CYL_Y, SHAPE_NEAR,   0.0000,   0.0,   0.0}
                MAZESHAPE {PART_EYE,         -0.0540,   0.7570,   0.0820,   0.0540,   0.7770,   0.0940, 1.00, $RGB(255, 40, 24), SHAPE_BOX,   0,            0.0040,   0.0,   0.0}
                MAZESHAPE {PART_EYE,          0.0750,   0.9040,  -0.0100,   0.0910,   0.9200,   0.0060, 1.00, $RGB(255, 40, 24), SHAPE_BALL,  SHAPE_NEAR,   0.0000,   0.0,   0.0}
                MAZESHAPE {PART_EYE,         -0.0200,   0.5240,   0.0980,   0.0200,   0.5600,   0.1090, 1.00, $RGB( 70,210,255), SHAPE_CYL_Z, 0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_LEG,         -0.0500,  -0.0500,  -0.0500,   0.0500,   0.0500,   0.0500, 1.00, $RGB( 62, 66, 74), SHAPE_BALL,  0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_LEG,         -0.0420,  -0.1700,  -0.0460,   0.0420,  -0.0150,   0.0460, 1.15, $RGB(112,128,146), SHAPE_BOX,   0,            0.0140,   0.0,   0.0}
                MAZESHAPE {PART_LEG,         -0.0500,  -0.2160,  -0.0340,   0.0500,  -0.1480,   0.0340, 1.00, $RGB( 62, 66, 74), SHAPE_CYL_X, 0,            0.0060,   0.0,   0.0}  ;Knee
                MAZESHAPE {PART_LEG,         -0.0360,  -0.2180,   0.0220,   0.0360,  -0.1400,   0.0560, 1.00, $RGB(196,112, 40), SHAPE_BOX,   0,            0.0100,   0.0,   0.0}
                MAZESHAPE {PART_LEG,         -0.0340,  -0.3450,  -0.0400,   0.0340,  -0.1950,   0.0340, 1.20, $RGB(112,128,146), SHAPE_BOX,   0,            0.0120,   0.0,   0.0}
                MAZESHAPE {PART_LEG,         -0.0110,  -0.3350,  -0.0640,   0.0110,  -0.1850,  -0.0420, 1.00, $RGB( 34, 34, 40), SHAPE_CYL_Y, SHAPE_NEAR,   0.0000,   0.0,   0.0}
                MAZESHAPE {PART_LEG,         -0.0500,  -0.3850,  -0.0620,   0.0500,  -0.3380,   0.0880, 0.84, $RGB( 62, 66, 74), SHAPE_BOX,   0,            0.0140,   0.0,   0.0}  ;Foot
                MAZESHAPE {PART_LEG,         -0.0440,  -0.3850,   0.0700,   0.0440,  -0.3520,   0.1180, 0.90, $RGB( 92,104,118), SHAPE_BOX,   0,            0.0100,   0.0,   0.0}
                MAZESHAPE {PART_ARM,         -0.0300,  -0.1650,  -0.0300,   0.0300,   0.0100,   0.0300, 1.00, $RGB(112,128,146), SHAPE_CYL_Y, 0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_ARM,         -0.0380,  -0.2050,  -0.0380,   0.0380,  -0.1300,   0.0380, 1.00, $RGB( 62, 66, 74), SHAPE_BALL,  0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_ARM,         -0.0330,  -0.3020,  -0.0360,   0.0330,  -0.1800,   0.0360, 1.15, $RGB(112,128,146), SHAPE_BOX,   0,            0.0110,   0.0,   0.0}
                MAZESHAPE {PART_ARM,         -0.0360,  -0.3000,  -0.0390,   0.0360,  -0.2860,   0.0390, 1.00, $RGB(196,112, 40), SHAPE_BOX,   SHAPE_NEAR,   0.0040,   0.0,   0.0}
                MAZESHAPE {PART_ARM,         -0.0260,  -0.3380,  -0.0280,   0.0260,  -0.2960,   0.0280, 1.00, $RGB( 34, 34, 40), SHAPE_BOX,   0,            0.0080,   0.0,   0.0}  ;Hand
                MAZESHAPE {PART_ARM,          0.0100,  -0.3720,  -0.0040,   0.0220,  -0.3300,   0.0260, 1.00, $RGB( 62, 66, 74), SHAPE_BOX,   SHAPE_BOTH,   0.0040,   0.0,   0.0}
                MAZESHAPE {PART_ARM,         -0.0260,  -0.3620,  -0.0300,  -0.0120,  -0.3300,  -0.0120, 1.00, $RGB( 62, 66, 74), SHAPE_BOX,   SHAPE_NEAR,   0.0040,   0.0,   0.0}
                MAZESHAPE {PART_GUN,         -0.0300,  -0.1650,  -0.0300,   0.0300,   0.0100,   0.0300, 1.00, $RGB(112,128,146), SHAPE_CYL_Y, 0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_GUN,         -0.0400,  -0.2050,  -0.0500,   0.0400,  -0.1300,   0.0300, 1.00, $RGB( 62, 66, 74), SHAPE_BALL,  0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_GUN,         -0.0400,  -0.2160,  -0.0300,   0.0400,  -0.1300,   0.1580, 1.00, $RGB(112,128,146), SHAPE_BOX,   0,            0.0140,   0.0,   0.0}
                MAZESHAPE {PART_GUN,         -0.0120,  -0.1340,  -0.0100,   0.0120,  -0.1160,   0.1300, 1.00, $RGB( 34, 34, 40), SHAPE_BOX,   SHAPE_NEAR,   0.0040,   0.0,   0.0}
                MAZESHAPE {PART_GUN,         -0.0220,  -0.2680,   0.0300,   0.0220,  -0.2080,   0.0820, 1.00, $RGB(196,112, 40), SHAPE_BOX,   0,            0.0070, -10.0,   0.0}
                MAZESHAPE {PART_GUN,         -0.0210,  -0.1940,   0.1500,   0.0210,  -0.1520,   0.2850, 1.00, $RGB( 34, 34, 40), SHAPE_CYL_Z, 0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_GUN,         -0.0290,  -0.2020,   0.2460,   0.0290,  -0.1440,   0.2780, 1.00, $RGB(196,112, 40), SHAPE_CYL_Z, 0,            0.0060,   0.0,   0.0}
                MAZESHAPE {PART_GUN,         -0.0130,  -0.1860,   0.2820,   0.0130,  -0.1600,   0.2880, 1.00, $RGB( 12, 12, 14), SHAPE_CYL_Z, 0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_RBODY,       -0.0660,   0.2850,  -0.1650,   0.0660,   0.3920,   0.1100, 1.00, $RGB( 54,122,116), SHAPE_BOX,   0,            0.0300,   0.0,   0.0}  ;Trunk
                MAZESHAPE {PART_RBODY,       -0.0780,   0.2680,   0.0100,   0.0780,   0.4120,   0.1420, 1.00, $RGB( 54,122,116), SHAPE_CYL_Z, 0,            0.0340,   0.0,   0.0}
                MAZESHAPE {PART_RBODY,       -0.0480,   0.2600,  -0.1400,   0.0480,   0.2920,   0.0400, 1.00, $RGB( 34, 34, 40), SHAPE_BOX,   0,            0.0100,   0.0,   0.0}
                MAZESHAPE {PART_RBODY,        0.0400,   0.2620,  -0.2050,   0.0980,   0.3920,  -0.0700, 1.00, $RGB( 74,150,142), SHAPE_BALL,  SHAPE_MIRROR, 0.0000,   0.0,   0.0}
                MAZESHAPE {PART_RBODY,        0.0520,   0.2680,   0.0180,   0.1060,   0.3920,   0.1420, 1.00, $RGB( 74,150,142), SHAPE_BALL,  SHAPE_MIRROR, 0.0000,   0.0,   0.0}
                MAZESHAPE {PART_RBODY,       -0.0340,   0.3880,  -0.1650,   0.0340,   0.4180,  -0.0990, 0.70, $RGB(210,176, 60), SHAPE_BOX,   0,            0.0080, -14.0,   0.0}  ;Back plates
                MAZESHAPE {PART_RBODY,       -0.0340,   0.3880,  -0.1050,   0.0340,   0.4180,  -0.0390, 0.70, $RGB(210,176, 60), SHAPE_BOX,   0,            0.0080, -14.0,   0.0}
                MAZESHAPE {PART_RBODY,       -0.0340,   0.3880,  -0.0450,   0.0340,   0.4180,   0.0210, 0.70, $RGB(210,176, 60), SHAPE_BOX,   0,            0.0080, -14.0,   0.0}
                MAZESHAPE {PART_RBODY,       -0.0340,   0.3880,   0.0150,   0.0340,   0.4180,   0.0810, 0.70, $RGB(210,176, 60), SHAPE_BOX,   0,            0.0080, -14.0,   0.0}
                MAZESHAPE {PART_RBODY,       -0.0340,   0.3880,   0.0700,   0.0340,   0.4180,   0.1360, 0.70, $RGB(210,176, 60), SHAPE_BOX,   0,            0.0080, -14.0,   0.0}
                MAZESHAPE {PART_RBODY,       -0.0360,   0.3600,   0.0950,   0.0360,   0.4320,   0.2150, 1.00, $RGB( 34, 34, 40), SHAPE_CYL_Z, 0,            0.0000, -28.0,   0.0}  ;Neck
                MAZESHAPE {PART_RBODY,       -0.0420,   0.3840,   0.1300,   0.0420,   0.4620,   0.1600, 1.00, $RGB( 62, 66, 74), SHAPE_CYL_Z, SHAPE_NEAR,   0.0000, -28.0,   0.0}
                MAZESHAPE {PART_RBODY,       -0.0540,   0.4020,   0.1650,   0.0540,   0.4840,   0.2780, 0.92, $RGB( 74,150,142), SHAPE_CYL_Z, 0,            0.0280,   0.0,   0.0}  ;Head
                MAZESHAPE {PART_RBODY,       -0.0360,   0.4040,   0.2620,   0.0360,   0.4500,   0.3620, 0.90, $RGB( 54,122,116), SHAPE_CYL_Z, 0,            0.0120,   0.0,   0.0}
                MAZESHAPE {PART_RBODY,       -0.0300,   0.4560,   0.1880,   0.0300,   0.4960,   0.2660, 1.00, $RGB(210,176, 60), SHAPE_BALL,  0,            0.0000,   8.0,   0.0}
                MAZESHAPE {PART_RBODY,       -0.0130,   0.4320,   0.3500,   0.0130,   0.4520,   0.3700, 1.00, $RGB( 12, 12, 14), SHAPE_BALL,  0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_RBODY,       -0.0310,   0.3660,   0.1900,   0.0310,   0.3900,   0.3420, 1.00, $RGB( 54,122,116), SHAPE_BOX,   0,            0.0070,  16.0,   0.0}  ;Jaw
                MAZESHAPE {PART_RBODY,       -0.0210,   0.3860,   0.2050,   0.0210,   0.3920,   0.3320, 1.00, $RGB(126, 34, 38), SHAPE_BOX,   SHAPE_NEAR,   0.0020,  16.0,   0.0}  ;Gums
                MAZESHAPE {PART_RBODY,        0.0220,   0.3967,   0.3230,   0.0330,   0.4077,   0.3590, 1.00, $RGB(240,236,220), SHAPE_CLAW,  SHAPE_BOTH,   0.0000,  90.0,   0.0}  ;Upper teeth, the fangs first
                MAZESHAPE {PART_RBODY,        0.0027,   0.3999,   0.3430,   0.0102,   0.4074,   0.3610, 1.00, $RGB(240,236,220), SHAPE_CLAW,  SHAPE_BOTH,   0.0000,  90.0,   0.0}
                MAZESHAPE {PART_RBODY,        0.0133,   0.4008,   0.3405,   0.0208,   0.4083,   0.3595, 1.00, $RGB(240,236,220), SHAPE_CLAW,  SHAPE_BOTH,   0.0000,  90.0,   0.0}
                MAZESHAPE {PART_RBODY,        0.0243,   0.4056,   0.3115,   0.0328,   0.4141,   0.3325, 1.00, $RGB(240,236,220), SHAPE_CLAW,  SHAPE_BOTH,   0.0000,  90.0,   0.0}
                MAZESHAPE {PART_RBODY,        0.0245,   0.4062,   0.2965,   0.0325,   0.4142,   0.3155, 1.00, $RGB(240,236,220), SHAPE_CLAW,  SHAPE_BOTH,   0.0000,  90.0,   0.0}
                MAZESHAPE {PART_RBODY,        0.0245,   0.4065,   0.2815,   0.0325,   0.4145,   0.2985, 1.00, $RGB(240,236,220), SHAPE_CLAW,  SHAPE_BOTH,   0.0000,  90.0,   0.0}
                MAZESHAPE {PART_RBODY,        0.0167,   0.3767,   0.3165,   0.0262,   0.3862,   0.3435, 1.00, $RGB(240,236,220), SHAPE_CLAW,  SHAPE_BOTH,   0.0000, -102.0,   0.0}  ;Lower teeth
                MAZESHAPE {PART_RBODY,        0.0035,   0.3716,   0.3250,   0.0105,   0.3786,   0.3410, 1.00, $RGB(240,236,220), SHAPE_CLAW,  SHAPE_BOTH,   0.0000, -102.0,   0.0}
                MAZESHAPE {PART_RBODY,        0.0205,   0.3771,   0.3055,   0.0285,   0.3851,   0.3225, 1.00, $RGB(240,236,220), SHAPE_CLAW,  SHAPE_BOTH,   0.0000, -102.0,   0.0}
                MAZESHAPE {PART_RBODY,        0.0205,   0.3807,   0.2905,   0.0285,   0.3887,   0.3055, 1.00, $RGB(240,236,220), SHAPE_CLAW,  SHAPE_BOTH,   0.0000, -102.0,   0.0}
                MAZESHAPE {PART_RBODY,        0.0180,   0.5050,   0.1320,   0.0520,   0.5250,   0.2280, 0.45, $RGB(210,176, 60), SHAPE_CLAW,  SHAPE_MIRROR, 0.0000, -108.0,  -14.0}  ;Ears
                MAZESHAPE {PART_RBODY,       -0.0130,   0.3680,  -0.3000,   0.0130,   0.3940,  -0.1500, 1.00, $RGB( 34, 34, 40), SHAPE_CYL_Z, 0,            0.0000,  26.0,   0.0}  ;Tail
                MAZESHAPE {PART_RBODY,       -0.0170,   0.4050,  -0.3250,   0.0170,   0.4390,  -0.2750, 1.00, $RGB(210,176, 60), SHAPE_BALL,  0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_REYE,         0.0260,   0.4380,   0.2540,   0.0520,   0.4600,   0.2840, 1.00, $RGB(255,200, 30), SHAPE_BALL,  SHAPE_MIRROR, 0.0000,   0.0,   0.0}
                MAZESHAPE {PART_REYE,        -0.0100,   0.3300,   0.1380,   0.0100,   0.3500,   0.1460, 1.00, $RGB(255,200, 30), SHAPE_CYL_Z, SHAPE_NEAR,   0.0000,   0.0,   0.0}
                MAZESHAPE {PART_RLEG,        -0.0240,  -0.1280,  -0.0420,   0.0240,   0.0220,   0.0360, 1.30, $RGB( 54,122,116), SHAPE_BOX,   0,            0.0120,  16.0,   0.0}
                MAZESHAPE {PART_RLEG,        -0.0260,  -0.1620,  -0.0440,   0.0260,  -0.1100,   0.0080, 1.00, $RGB( 62, 66, 74), SHAPE_CYL_X, 0,            0.0050,   0.0,   0.0}
                MAZESHAPE {PART_RLEG,        -0.0150,  -0.2750,  -0.0320,   0.0150,  -0.1300,  -0.0020, 1.00, $RGB( 34, 34, 40), SHAPE_CYL_Y, 0,            0.0000, -12.0,   0.0}
                MAZESHAPE {PART_RLEG,        -0.0190,  -0.2400,  -0.0220,   0.0190,  -0.1650,   0.0060, 1.20, $RGB( 74,150,142), SHAPE_BOX,   SHAPE_NEAR,   0.0060, -12.0,   0.0}
                MAZESHAPE {PART_RLEG,        -0.0270,  -0.3000,  -0.0300,   0.0270,  -0.2620,   0.0440, 0.80, $RGB( 92, 98,108), SHAPE_BOX,   0,            0.0100,   0.0,   0.0}  ;Paw
                MAZESHAPE {PART_RLEG,        -0.0070,  -0.3000,   0.0320,   0.0070,  -0.2760,   0.0860, 1.00, $RGB(210,176, 60), SHAPE_CLAW,  SHAPE_NEAR,   0.0000,   0.0,   0.0}  ;Claws
                MAZESHAPE {PART_RLEG,         0.0110,  -0.3000,   0.0280,   0.0240,  -0.2760,   0.0760, 1.00, $RGB(210,176, 60), SHAPE_CLAW,  SHAPE_BOTH,   0.0000,   0.0,   0.0}
                MAZESHAPE {PART_HBODY,       -0.1400,   0.3350,  -0.0960,   0.1400,   0.4320,   0.0960, 1.00, $RGB( 58, 60, 66), SHAPE_BOX,   0,            0.0260,   0.0,   0.0}  ;Hip
                MAZESHAPE {PART_HBODY,       -0.0500,   0.3180,   0.0700,   0.0500,   0.4200,   0.1120, 1.30, $RGB( 92, 98,108), SHAPE_BOX,   0,            0.0140,   0.0,   0.0}
                MAZESHAPE {PART_HBODY,       -0.1120,   0.4200,  -0.0900,   0.1120,   0.4900,   0.0900, 1.00, $RGB( 34, 34, 40), SHAPE_CYL_Y, 0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_HBODY,       -0.1850,   0.4600,  -0.1300,   0.1850,   0.7380,   0.1300, 1.14, $RGB(142, 52, 44), SHAPE_BOX,   0,            0.0440,   0.0,   0.0}  ;Chest
                MAZESHAPE {PART_HBODY,       -0.1280,   0.5050,   0.1040,   0.1280,   0.7000,   0.1700, 1.10, $RGB( 92, 98,108), SHAPE_BOX,   0,            0.0260,   0.0,   0.0}
                MAZESHAPE {PART_HBODY,       -0.0500,   0.5960,   0.1500,   0.0500,   0.6920,   0.1840, 1.00, $RGB( 34, 34, 40), SHAPE_CYL_Z, 0,            0.0080,   0.0,   0.0}
                MAZESHAPE {PART_HBODY,       -0.0780,   0.5200,   0.1600,   0.0780,   0.5320,   0.1790, 1.00, $RGB( 12, 12, 14), SHAPE_BOX,   SHAPE_NEAR,   0.0030,   0.0,   0.0}
                MAZESHAPE {PART_HBODY,       -0.0780,   0.5440,   0.1600,   0.0780,   0.5560,   0.1790, 1.00, $RGB( 12, 12, 14), SHAPE_BOX,   SHAPE_NEAR,   0.0030,   0.0,   0.0}
                MAZESHAPE {PART_HBODY,       -0.0780,   0.5680,   0.1600,   0.0780,   0.5800,   0.1790, 1.00, $RGB( 12, 12, 14), SHAPE_BOX,   SHAPE_NEAR,   0.0030,   0.0,   0.0}
                MAZESHAPE {PART_HBODY,        0.1040,   0.6800,   0.1500,   0.1200,   0.6940,   0.1780, 1.00, $RGB(196,196,190), SHAPE_CYL_Z, SHAPE_BOTH,   0.0000,   0.0,   0.0}
                MAZESHAPE {PART_HBODY,        0.1040,   0.5120,   0.1500,   0.1200,   0.5260,   0.1760, 1.00, $RGB(196,196,190), SHAPE_CYL_Z, SHAPE_BOTH,   0.0000,   0.0,   0.0}
                MAZESHAPE {PART_HBODY,        0.1580,   0.4700,  -0.0920,   0.2080,   0.6400,   0.0920, 1.00, $RGB( 58, 60, 66), SHAPE_BOX,   SHAPE_MIRROR, 0.0160,   0.0,   0.0}
                MAZESHAPE {PART_HBODY,       -0.1320,   0.4700,  -0.2220,   0.1320,   0.7420,  -0.1180, 1.00, $RGB( 62, 66, 74), SHAPE_BOX,   0,            0.0260,   0.0,   0.0}  ;Engine
                MAZESHAPE {PART_HBODY,        0.0560,   0.6900,  -0.2160,   0.1060,   0.8800,  -0.1660, 1.00, $RGB( 34, 34, 40), SHAPE_CYL_Y, SHAPE_MIRROR, 0.0040,   0.0,   0.0}
                MAZESHAPE {PART_HBODY,        0.0500,   0.8460,  -0.2220,   0.1120,   0.8720,  -0.1600, 1.00, $RGB( 92, 98,108), SHAPE_CYL_Y, SHAPE_MIRROR, 0.0060,   0.0,   0.0}
                MAZESHAPE {PART_HBODY,       -0.1000,   0.5200,  -0.2320,   0.1000,   0.5400,  -0.2140, 1.00, $RGB( 12, 12, 14), SHAPE_BOX,   SHAPE_NEAR,   0.0040,   0.0,   0.0}
                MAZESHAPE {PART_HBODY,       -0.1000,   0.5640,  -0.2320,   0.1000,   0.5840,  -0.2140, 1.00, $RGB( 12, 12, 14), SHAPE_BOX,   SHAPE_NEAR,   0.0040,   0.0,   0.0}
                MAZESHAPE {PART_HBODY,       -0.1000,   0.6080,  -0.2320,   0.1000,   0.6280,  -0.2140, 1.00, $RGB( 12, 12, 14), SHAPE_BOX,   SHAPE_NEAR,   0.0040,   0.0,   0.0}
                MAZESHAPE {PART_HBODY,       -0.1000,   0.6520,  -0.2320,   0.1000,   0.6720,  -0.2140, 1.00, $RGB( 12, 12, 14), SHAPE_BOX,   SHAPE_NEAR,   0.0040,   0.0,   0.0}
                MAZESHAPE {PART_HBODY,        0.2050,   0.5850,  -0.1100,   0.3600,   0.7800,   0.1100, 1.00, $RGB( 92, 98,108), SHAPE_BALL,  SHAPE_MIRROR, 0.0000,   0.0,   0.0}  ;Shoulders
                MAZESHAPE {PART_HBODY,        0.2120,   0.7000,  -0.1220,   0.3720,   0.8000,   0.1220, 0.74, $RGB(142, 52, 44), SHAPE_BOX,   SHAPE_MIRROR, 0.0280,   0.0, -12.0}
                MAZESHAPE {PART_HBODY,        0.2620,   0.7850,  -0.0660,   0.3000,   0.8500,  -0.0280, 0.08, $RGB(196,196,190), SHAPE_CYL_Y, SHAPE_MIRROR, 0.0000,   0.0,   0.0}
                MAZESHAPE {PART_HBODY,        0.2620,   0.7850,   0.0280,   0.3000,   0.8500,   0.0660, 0.08, $RGB(196,196,190), SHAPE_CYL_Y, SHAPE_MIRROR, 0.0000,   0.0,   0.0}
                MAZESHAPE {PART_HBODY,       -0.0500,   0.7250,  -0.0500,   0.0500,   0.7600,   0.0500, 1.00, $RGB( 34, 34, 40), SHAPE_CYL_Y, 0,            0.0000,   0.0,   0.0}  ;Head
                MAZESHAPE {PART_HBODY,       -0.0800,   0.7420,  -0.0620,   0.0800,   0.8680,   0.0900, 0.84, $RGB(142, 52, 44), SHAPE_BOX,   0,            0.0280,   0.0,   0.0}
                MAZESHAPE {PART_HBODY,       -0.0680,   0.7850,   0.0560,   0.0680,   0.8320,   0.1000, 1.00, $RGB( 12, 12, 14), SHAPE_BOX,   0,            0.0100,   0.0,   0.0}
                MAZESHAPE {PART_HBODY,       -0.0560,   0.7400,   0.0500,   0.0560,   0.7820,   0.1120, 1.00, $RGB( 92, 98,108), SHAPE_BOX,   0,            0.0120,   0.0,   0.0}
                MAZESHAPE {PART_HBODY,       -0.0200,   0.8500,  -0.0660,   0.0200,   0.8880,   0.0700, 0.80, $RGB( 92, 98,108), SHAPE_BOX,   0,            0.0080,   0.0,   0.0}
                MAZESHAPE {PART_HBODY,        0.0700,   0.7700,  -0.0340,   0.1000,   0.8380,   0.0340, 1.00, $RGB( 58, 60, 66), SHAPE_CYL_X, SHAPE_MIRROR, 0.0080,   0.0,   0.0}
                MAZESHAPE {PART_HBODY,        0.0120,   0.7460,   0.1060,   0.0220,   0.7740,   0.1170, 1.00, $RGB( 12, 12, 14), SHAPE_BOX,   SHAPE_BOTH,   0.0020,   0.0,   0.0}
                MAZESHAPE {PART_HBODY,        0.0340,   0.7460,   0.1060,   0.0440,   0.7740,   0.1170, 1.00, $RGB( 12, 12, 14), SHAPE_BOX,   SHAPE_BOTH,   0.0020,   0.0,   0.0}
                MAZESHAPE {PART_HEYE,        -0.0560,   0.7960,   0.0940,   0.0560,   0.8180,   0.1060, 1.00, $RGB(255, 40, 24), SHAPE_BOX,   0,            0.0040,   0.0,   0.0}
                MAZESHAPE {PART_HEYE,        -0.0300,   0.6140,   0.1780,   0.0300,   0.6740,   0.1900, 1.00, $RGB(255,150, 40), SHAPE_CYL_Z, 0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_HLEG,        -0.0660,  -0.0600,  -0.0660,   0.0660,   0.0600,   0.0660, 1.00, $RGB( 58, 60, 66), SHAPE_BALL,  0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_HLEG,        -0.0580,  -0.1700,  -0.0640,   0.0580,  -0.0100,   0.0640, 1.12, $RGB( 92, 98,108), SHAPE_BOX,   0,            0.0180,   0.0,   0.0}
                MAZESHAPE {PART_HLEG,        -0.0680,  -0.2050,  -0.0440,   0.0680,  -0.1200,   0.0440, 1.00, $RGB( 34, 34, 40), SHAPE_CYL_X, 0,            0.0080,   0.0,   0.0}
                MAZESHAPE {PART_HLEG,        -0.0500,  -0.2150,   0.0360,   0.0500,  -0.1100,   0.0800, 0.90, $RGB(142, 52, 44), SHAPE_BOX,   0,            0.0140,   0.0,   0.0}
                MAZESHAPE {PART_HLEG,        -0.0540,  -0.3180,  -0.0620,   0.0540,  -0.1800,   0.0560, 1.12, $RGB(142, 52, 44), SHAPE_BOX,   0,            0.0180,   0.0,   0.0}
                MAZESHAPE {PART_HLEG,         0.0240,  -0.3100,  -0.0860,   0.0460,  -0.1500,  -0.0600, 1.00, $RGB(196,196,190), SHAPE_CYL_Y, SHAPE_BOTH,   0.0000,   0.0,   0.0}
                MAZESHAPE {PART_HLEG,        -0.0760,  -0.3550,  -0.0900,   0.0760,  -0.2980,   0.0960, 0.84, $RGB( 58, 60, 66), SHAPE_BOX,   0,            0.0180,   0.0,   0.0}  ;Foot
                MAZESHAPE {PART_HLEG,         0.0080,  -0.3550,   0.0740,   0.0700,  -0.3140,   0.1500, 0.86, $RGB( 92, 98,108), SHAPE_BOX,   SHAPE_MIRROR, 0.0120,   0.0,   0.0}
                MAZESHAPE {PART_HLEG,        -0.0400,  -0.3550,  -0.1280,   0.0400,  -0.3150,  -0.0700, 1.00, $RGB( 92, 98,108), SHAPE_BOX,   0,            0.0120,   0.0,   0.0}
                MAZESHAPE {PART_HGUN,        -0.0420,  -0.1500,  -0.0440,   0.0420,   0.0100,   0.0440, 1.00, $RGB( 58, 60, 66), SHAPE_CYL_Y, 0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_HGUN,        -0.0520,  -0.1880,  -0.0620,   0.0520,  -0.0900,   0.0440, 1.00, $RGB( 34, 34, 40), SHAPE_BALL,  0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_HGUN,        -0.0560,  -0.2320,  -0.0560,   0.0560,  -0.1220,   0.1720, 1.00, $RGB( 92, 98,108), SHAPE_BOX,   0,            0.0180,   0.0,   0.0}
                MAZESHAPE {PART_HGUN,        -0.0600,  -0.2000,   0.0100,   0.0600,  -0.1500,   0.1100, 1.00, $RGB(142, 52, 44), SHAPE_BOX,   SHAPE_NEAR,   0.0080,   0.0,   0.0}
                MAZESHAPE {PART_HGUN,        -0.0760,  -0.2900,  -0.0280,   0.0760,  -0.1860,   0.0760, 1.00, $RGB( 58, 60, 66), SHAPE_CYL_X, 0,            0.0100,   0.0,   0.0}  ;Drum
                MAZESHAPE {PART_HGUN,        -0.0800,  -0.2560,   0.0060,   0.0800,  -0.2200,   0.0420, 1.00, $RGB(196,112, 40), SHAPE_CYL_X, SHAPE_NEAR,   0.0000,   0.0,   0.0}
                MAZESHAPE {PART_HGUN,         0.0040,  -0.1970,   0.1600,   0.0420,  -0.1590,   0.3250, 1.00, $RGB( 34, 34, 40), SHAPE_CYL_Z, SHAPE_MIRROR, 0.0000,   0.0,   0.0}  ;Barrels
                MAZESHAPE {PART_HGUN,        -0.0500,  -0.2040,   0.1960,   0.0500,  -0.1520,   0.2140, 1.00, $RGB( 58, 60, 66), SHAPE_BOX,   0,            0.0060,   0.0,   0.0}
                MAZESHAPE {PART_HGUN,        -0.0500,  -0.2060,   0.2720,   0.0500,  -0.1500,   0.2940, 1.00, $RGB(230,120, 40), SHAPE_BOX,   0,            0.0070,   0.0,   0.0}
                MAZESHAPE {PART_HGUN,         0.0110,  -0.1900,   0.3220,   0.0350,  -0.1660,   0.3280, 1.00, $RGB( 12, 12, 14), SHAPE_CYL_Z, SHAPE_MIRROR, 0.0000,   0.0,   0.0}
                MAZESHAPE {PART_PISTOL,      -0.0080,   0.0000,  -0.0140,   0.0080,   0.0150,   0.0680, 1.00, $RGB( 98,104,114), SHAPE_BOX,   0,            0.0024,   0.0,   0.0}  ;Slide
                MAZESHAPE {PART_PISTOL,       0.0070,   0.0025,  -0.0120,   0.0084,   0.0125,  -0.0106, 1.00, $RGB( 30, 32, 37), SHAPE_BOX,   SHAPE_MIRROR, 0.0000,   0.0,   0.0}
                MAZESHAPE {PART_PISTOL,       0.0070,   0.0025,  -0.0092,   0.0084,   0.0125,  -0.0078, 1.00, $RGB( 30, 32, 37), SHAPE_BOX,   SHAPE_MIRROR, 0.0000,   0.0,   0.0}
                MAZESHAPE {PART_PISTOL,       0.0070,   0.0025,  -0.0064,   0.0084,   0.0125,  -0.0050, 1.00, $RGB( 30, 32, 37), SHAPE_BOX,   SHAPE_MIRROR, 0.0000,   0.0,   0.0}
                MAZESHAPE {PART_PISTOL,       0.0070,   0.0025,  -0.0036,   0.0084,   0.0125,  -0.0022, 1.00, $RGB( 30, 32, 37), SHAPE_BOX,   SHAPE_MIRROR, 0.0000,   0.0,   0.0}
                MAZESHAPE {PART_PISTOL,       0.0070,   0.0025,  -0.0008,   0.0084,   0.0125,   0.0006, 1.00, $RGB( 30, 32, 37), SHAPE_BOX,   SHAPE_MIRROR, 0.0000,   0.0,   0.0}
                MAZESHAPE {PART_PISTOL,       0.0040,   0.0085,   0.0180,   0.0082,   0.0135,   0.0320, 1.00, $RGB( 12, 12, 14), SHAPE_BOX,   0,            0.0006,   0.0,   0.0}
                MAZESHAPE {PART_PISTOL,       0.0068,   0.0055,   0.0400,   0.0083,   0.0068,   0.0620, 1.00, $RGB( 48, 50, 58), SHAPE_BOX,   SHAPE_MIRROR, 0.0000,   0.0,   0.0}
                MAZESHAPE {PART_PISTOL,      -0.0070,  -0.0070,  -0.0100,   0.0070,   0.0005,   0.0560, 1.00, $RGB( 48, 50, 58), SHAPE_BOX,   0,            0.0016,   0.0,   0.0}  ;Frame
                MAZESHAPE {PART_PISTOL,      -0.0045,  -0.0095,   0.0360,   0.0045,  -0.0060,   0.0540, 1.00, $RGB( 30, 32, 37), SHAPE_BOX,   0,            0.0010,   0.0,   0.0}
                MAZESHAPE {PART_PISTOL,      -0.0044,   0.0030,   0.0660,   0.0044,   0.0118,   0.0712, 1.00, $RGB(130,136,146), SHAPE_CYL_Z, 0,            0.0000,   0.0,   0.0}  ;Barrel
                MAZESHAPE {PART_PISTOL,      -0.0029,   0.0045,   0.0700,   0.0029,   0.0103,   0.0716, 1.00, $RGB( 12, 12, 14), SHAPE_CYL_Z, 0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_PISTOL,      -0.0014,   0.0145,   0.0600,   0.0014,   0.0188,   0.0650, 0.70, $RGB(240,126, 40), SHAPE_BOX,   0,            0.0004,   0.0,   0.0}  ;Sights
                MAZESHAPE {PART_PISTOL,       0.0024,   0.0145,  -0.0120,   0.0062,   0.0190,  -0.0080, 1.00, $RGB( 30, 32, 37), SHAPE_BOX,   SHAPE_MIRROR, 0.0005,   0.0,   0.0}
                MAZESHAPE {PART_PISTOL,      -0.0024,  -0.0178,   0.0080,   0.0024,  -0.0158,   0.0290, 1.00, $RGB( 48, 50, 58), SHAPE_BOX,   0,            0.0000,   0.0,   0.0}  ;Trigger
                MAZESHAPE {PART_PISTOL,      -0.0024,  -0.0178,   0.0275,   0.0024,  -0.0060,   0.0295, 1.00, $RGB( 48, 50, 58), SHAPE_BOX,   0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_PISTOL,      -0.0014,  -0.0150,   0.0150,   0.0014,  -0.0060,   0.0172, 1.00, $RGB( 98,104,114), SHAPE_BOX,   0,            0.0000, -12.0,   0.0}
                MAZESHAPE {PART_PISTOL,      -0.0072,  -0.0440,  -0.0150,   0.0072,  -0.0040,   0.0050, 1.00, $RGB( 44, 38, 36), SHAPE_BOX,   0,            0.0028,  10.0,   0.0}  ;Grip
                MAZESHAPE {PART_PISTOL,      -0.0076,  -0.0470,  -0.0200,   0.0076,  -0.0425,   0.0020, 1.00, $RGB( 48, 50, 58), SHAPE_BOX,   0,            0.0010,  10.0,   0.0}
                MAZESHAPE {PART_SHOTGUN,     -0.0085,  -0.0040,  -0.0200,   0.0085,   0.0145,   0.0310, 1.00, $RGB( 46, 48, 54), SHAPE_BOX,   0,            0.0026,   0.0,   0.0}  ;Receiver
                MAZESHAPE {PART_SHOTGUN,      0.0070,   0.0035,  -0.0010,   0.0088,   0.0100,   0.0180, 1.00, $RGB( 12, 12, 14), SHAPE_BOX,   0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_SHOTGUN,      0.0074,  -0.0010,  -0.0150,   0.0089,   0.0010,   0.0250, 1.00, $RGB( 98,104,114), SHAPE_BOX,   SHAPE_BOTH,   0.0000,   0.0,   0.0}
                MAZESHAPE {PART_SHOTGUN,     -0.0050,   0.0045,   0.0300,   0.0050,   0.0145,   0.0980, 1.00, $RGB( 66, 70, 77), SHAPE_CYL_Z, 0,            0.0000,   0.0,   0.0}  ;Barrel
                MAZESHAPE {PART_SHOTGUN,     -0.0034,   0.0061,   0.0972,   0.0034,   0.0129,   0.0986, 1.00, $RGB( 12, 12, 14), SHAPE_CYL_Z, 0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_SHOTGUN,     -0.0043,  -0.0060,   0.0280,   0.0043,   0.0026,   0.0890, 1.00, $RGB( 40, 41, 46), SHAPE_CYL_Z, 0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_SHOTGUN,     -0.0050,  -0.0066,   0.0860,   0.0050,   0.0032,   0.0910, 1.00, $RGB( 98,104,114), SHAPE_CYL_Z, 0,            0.0010,   0.0,   0.0}
                MAZESHAPE {PART_SHOTGUN,     -0.0058,  -0.0064,   0.0800,   0.0058,   0.0142,   0.0826, 1.00, $RGB( 30, 32, 37), SHAPE_BOX,   0,            0.0010,   0.0,   0.0}
                MAZESHAPE {PART_SHOTGUN,     -0.0084,  -0.0092,   0.0460,   0.0084,   0.0050,   0.0780, 1.00, $RGB(122, 74, 38), SHAPE_BOX,   0,            0.0036,   0.0,   0.0}  ;Pump
                MAZESHAPE {PART_SHOTGUN,     -0.0088,  -0.0070,   0.0490,   0.0088,   0.0024,   0.0510, 1.00, $RGB( 92, 54, 28), SHAPE_BOX,   0,            0.0006,   0.0,   0.0}
                MAZESHAPE {PART_SHOTGUN,     -0.0088,  -0.0070,   0.0546,   0.0088,   0.0024,   0.0566, 1.00, $RGB( 92, 54, 28), SHAPE_BOX,   0,            0.0006,   0.0,   0.0}
                MAZESHAPE {PART_SHOTGUN,     -0.0088,  -0.0070,   0.0602,   0.0088,   0.0024,   0.0622, 1.00, $RGB( 92, 54, 28), SHAPE_BOX,   0,            0.0006,   0.0,   0.0}
                MAZESHAPE {PART_SHOTGUN,     -0.0088,  -0.0070,   0.0658,   0.0088,   0.0024,   0.0678, 1.00, $RGB( 92, 54, 28), SHAPE_BOX,   0,            0.0006,   0.0,   0.0}
                MAZESHAPE {PART_SHOTGUN,     -0.0088,  -0.0070,   0.0714,   0.0088,   0.0024,   0.0734, 1.00, $RGB( 92, 54, 28), SHAPE_BOX,   0,            0.0006,   0.0,   0.0}
                MAZESHAPE {PART_SHOTGUN,     -0.0066,  -0.0200,  -0.0780,   0.0066,   0.0030,  -0.0160, 1.00, $RGB(122, 74, 38), SHAPE_BOX,   0,            0.0032,  -9.0,   0.0}  ;Stock
                MAZESHAPE {PART_SHOTGUN,     -0.0070,  -0.0290,  -0.0830,   0.0070,  -0.0020,  -0.0770, 1.00, $RGB( 34, 34, 40), SHAPE_BOX,   0,            0.0016,  -9.0,   0.0}
                MAZESHAPE {PART_SHOTGUN,     -0.0060,  -0.0320,  -0.0330,   0.0060,  -0.0040,  -0.0170, 1.00, $RGB(122, 74, 38), SHAPE_BOX,   0,            0.0030,  20.0,   0.0}
                MAZESHAPE {PART_SHOTGUN,     -0.0014,   0.0142,   0.0920,   0.0014,   0.0172,   0.0950, 1.00, $RGB(240,126, 40), SHAPE_BALL,  0,            0.0000,   0.0,   0.0}  ;Bead
                MAZESHAPE {PART_SHOTGUN,     -0.0124,  -0.0010,  -0.0140,  -0.0076,   0.0120,  -0.0092, 1.00, $RGB(190, 44, 34), SHAPE_CYL_Y, 0,            0.0000,   0.0,   0.0}  ;Shells
                MAZESHAPE {PART_SHOTGUN,     -0.0126,  -0.0030,  -0.0142,  -0.0074,   0.0004,  -0.0090, 1.00, $RGB(214,172, 72), SHAPE_CYL_Y, 0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_SHOTGUN,     -0.0124,  -0.0010,  -0.0066,  -0.0076,   0.0120,  -0.0018, 1.00, $RGB(190, 44, 34), SHAPE_CYL_Y, 0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_SHOTGUN,     -0.0126,  -0.0030,  -0.0068,  -0.0074,   0.0004,  -0.0016, 1.00, $RGB(214,172, 72), SHAPE_CYL_Y, 0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_SHOTGUN,     -0.0124,  -0.0010,   0.0008,  -0.0076,   0.0120,   0.0056, 1.00, $RGB(190, 44, 34), SHAPE_CYL_Y, 0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_SHOTGUN,     -0.0126,  -0.0030,   0.0006,  -0.0074,   0.0004,   0.0058, 1.00, $RGB(214,172, 72), SHAPE_CYL_Y, 0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_SHOTGUN,     -0.0124,  -0.0010,   0.0082,  -0.0076,   0.0120,   0.0130, 1.00, $RGB(190, 44, 34), SHAPE_CYL_Y, 0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_SHOTGUN,     -0.0126,  -0.0030,   0.0080,  -0.0074,   0.0004,   0.0132, 1.00, $RGB(214,172, 72), SHAPE_CYL_Y, 0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_SHOTGUN,     -0.0020,  -0.0160,  -0.0120,   0.0020,  -0.0142,   0.0060, 1.00, $RGB( 48, 50, 58), SHAPE_BOX,   0,            0.0000,   0.0,   0.0}  ;Trigger
                MAZESHAPE {PART_SHOTGUN,     -0.0020,  -0.0160,   0.0045,   0.0020,  -0.0035,   0.0062, 1.00, $RGB( 48, 50, 58), SHAPE_BOX,   0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_SHOTGUN,     -0.0013,  -0.0130,  -0.0040,   0.0013,  -0.0035,  -0.0020, 1.00, $RGB( 98,104,114), SHAPE_BOX,   0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_RAPID,       -0.0090,  -0.0060,  -0.0300,   0.0090,   0.0150,   0.0410, 1.00, $RGB( 42, 45, 51), SHAPE_BOX,   0,            0.0028,   0.0,   0.0}  ;Receiver
                MAZESHAPE {PART_RAPID,       -0.0072,  -0.0085,  -0.0200,   0.0072,  -0.0040,   0.0340, 1.00, $RGB( 30, 32, 37), SHAPE_BOX,   0,            0.0012,   0.0,   0.0}
                MAZESHAPE {PART_RAPID,       -0.0094,   0.0048,  -0.0010,   0.0094,   0.0092,   0.0300, 1.00, $RGB(176,132, 36), SHAPE_BOX,   0,            0.0008,   0.0,   0.0}
                MAZESHAPE {PART_RAPID,        0.0074,   0.0010,   0.0060,   0.0094,   0.0046,   0.0220, 1.00, $RGB( 12, 12, 14), SHAPE_BOX,   0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_RAPID,       -0.0076,  -0.0030,   0.0400,   0.0076,   0.0122,   0.0820, 1.00, $RGB( 58, 62, 70), SHAPE_CYL_Z, 0,            0.0016,   0.0,   0.0}  ;Shroud
                MAZESHAPE {PART_RAPID,       -0.0081,   0.0028,   0.0460,   0.0081,   0.0064,   0.0530, 1.00, $RGB( 12, 12, 14), SHAPE_BOX,   0,            0.0008,   0.0,   0.0}
                MAZESHAPE {PART_RAPID,       -0.0018,  -0.0035,   0.0460,   0.0018,   0.0127,   0.0530, 1.00, $RGB( 12, 12, 14), SHAPE_BOX,   0,            0.0006,   0.0,   0.0}
                MAZESHAPE {PART_RAPID,       -0.0081,   0.0028,   0.0578,   0.0081,   0.0064,   0.0648, 1.00, $RGB( 12, 12, 14), SHAPE_BOX,   0,            0.0008,   0.0,   0.0}
                MAZESHAPE {PART_RAPID,       -0.0018,  -0.0035,   0.0578,   0.0018,   0.0127,   0.0648, 1.00, $RGB( 12, 12, 14), SHAPE_BOX,   0,            0.0006,   0.0,   0.0}
                MAZESHAPE {PART_RAPID,       -0.0081,   0.0028,   0.0696,   0.0081,   0.0064,   0.0766, 1.00, $RGB( 12, 12, 14), SHAPE_BOX,   0,            0.0008,   0.0,   0.0}
                MAZESHAPE {PART_RAPID,       -0.0018,  -0.0035,   0.0696,   0.0018,   0.0127,   0.0766, 1.00, $RGB( 12, 12, 14), SHAPE_BOX,   0,            0.0006,   0.0,   0.0}
                MAZESHAPE {PART_RAPID,       -0.0032,   0.0014,   0.0800,   0.0032,   0.0078,   0.0980, 1.00, $RGB( 30, 32, 37), SHAPE_CYL_Z, 0,            0.0000,   0.0,   0.0}  ;Barrel
                MAZESHAPE {PART_RAPID,       -0.0048,  -0.0002,   0.0880,   0.0048,   0.0094,   0.0990, 1.00, $RGB( 98,104,114), SHAPE_CYL_Z, 0,            0.0012,   0.0,   0.0}
                MAZESHAPE {PART_RAPID,       -0.0025,   0.0021,   0.0984,   0.0025,   0.0071,   0.0994, 1.00, $RGB( 12, 12, 14), SHAPE_CYL_Z, 0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_RAPID,       -0.0052,  -0.0420,   0.0100,   0.0052,  -0.0040,   0.0290, 1.00, $RGB( 30, 32, 37), SHAPE_BOX,   0,            0.0018, -10.0,   0.0}  ;Magazine
                MAZESHAPE {PART_RAPID,       -0.0058,  -0.0440,   0.0135,   0.0058,  -0.0395,   0.0345, 1.00, $RGB( 98,104,114), SHAPE_BOX,   0,            0.0012, -10.0,   0.0}
                MAZESHAPE {PART_RAPID,       -0.0062,  -0.0350,  -0.0240,   0.0062,  -0.0040,  -0.0070, 1.00, $RGB( 26, 27, 31), SHAPE_BOX,   0,            0.0028,  16.0,   0.0}  ;Grip
                MAZESHAPE {PART_RAPID,       -0.0034,   0.0010,  -0.0720,   0.0034,   0.0078,  -0.0280, 1.00, $RGB( 98,104,114), SHAPE_CYL_Z, 0,            0.0000,   0.0,   0.0}  ;Stock
                MAZESHAPE {PART_RAPID,       -0.0056,  -0.0130,  -0.0800,   0.0056,   0.0110,  -0.0700, 1.00, $RGB( 26, 27, 31), SHAPE_BOX,   0,            0.0022,   0.0,   0.0}
                MAZESHAPE {PART_RAPID,       -0.0042,   0.0145,  -0.0240,   0.0042,   0.0168,   0.0380, 1.00, $RGB( 30, 32, 37), SHAPE_BOX,   0,            0.0008,   0.0,   0.0}  ;Sight
                MAZESHAPE {PART_RAPID,        0.0034,   0.0160,  -0.0020,   0.0050,   0.0270,   0.0060, 1.00, $RGB( 48, 50, 58), SHAPE_BOX,   SHAPE_MIRROR, 0.0004,   0.0,   0.0}
                MAZESHAPE {PART_RAPID,       -0.0050,   0.0255,  -0.0020,   0.0050,   0.0272,   0.0060, 1.00, $RGB( 48, 50, 58), SHAPE_BOX,   0,            0.0004,   0.0,   0.0}
                MAZESHAPE {PART_RAPID,       -0.0050,   0.0160,  -0.0020,   0.0050,   0.0182,   0.0060, 1.00, $RGB( 48, 50, 58), SHAPE_BOX,   0,            0.0004,   0.0,   0.0}
                MAZESHAPE {PART_RAPID,       -0.0012,   0.0120,   0.0750,   0.0012,   0.0190,   0.0775, 0.60, $RGB(240,126, 40), SHAPE_BOX,   0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_MEDKIT,      -0.1100,  -0.0700,  -0.0600,   0.1100,   0.0700,   0.0600, 1.00, $RGB(232,232,226), SHAPE_BOX,   0,            0.0200,   0.0,   0.0}
                MAZESHAPE {PART_MEDKIT,      -0.1130,  -0.0050,  -0.0630,   0.1130,   0.0050,   0.0630, 1.00, $RGB(150,152,150), SHAPE_BOX,   0,            0.0045,   0.0,   0.0}
                MAZESHAPE {PART_MEDKIT,      -0.0520,  -0.0170,   0.0580,   0.0520,   0.0170,   0.0660, 1.00, $RGB(214, 30, 30), SHAPE_BOX,   0,            0.0020,   0.0,   0.0}
                MAZESHAPE {PART_MEDKIT,      -0.0170,  -0.0520,   0.0580,   0.0170,   0.0520,   0.0660, 1.00, $RGB(214, 30, 30), SHAPE_BOX,   0,            0.0020,   0.0,   0.0}
                MAZESHAPE {PART_MEDKIT,      -0.0520,  -0.0170,  -0.0660,   0.0520,   0.0170,  -0.0580, 1.00, $RGB(214, 30, 30), SHAPE_BOX,   0,            0.0020,   0.0,   0.0}
                MAZESHAPE {PART_MEDKIT,      -0.0170,  -0.0520,  -0.0660,   0.0170,   0.0520,  -0.0580, 1.00, $RGB(214, 30, 30), SHAPE_BOX,   0,            0.0020,   0.0,   0.0}
                MAZESHAPE {PART_MEDKIT,       0.0360,   0.0620,  -0.0100,   0.0500,   0.0960,   0.0100, 1.00, $RGB( 62, 66, 74), SHAPE_BOX,   SHAPE_MIRROR, 0.0030,   0.0,   0.0}  ;Handle
                MAZESHAPE {PART_MEDKIT,      -0.0540,   0.0860,  -0.0100,   0.0540,   0.1060,   0.0100, 1.00, $RGB( 62, 66, 74), SHAPE_CYL_X, 0,            0.0040,   0.0,   0.0}
                MAZESHAPE {PART_MEDKIT,       0.0700,  -0.0160,   0.0560,   0.0880,   0.0160,   0.0680, 1.00, $RGB(140,154,170), SHAPE_BOX,   SHAPE_MIRROR, 0.0030,   0.0,   0.0}
                MAZESHAPE {PART_AMMO,        -0.0800,  -0.0500,  -0.0500,   0.0800,   0.0340,   0.0500, 1.00, $RGB( 92,104, 60), SHAPE_BOX,   0,            0.0100,   0.0,   0.0}
                MAZESHAPE {PART_AMMO,        -0.0850,   0.0300,  -0.0550,   0.0850,   0.0520,   0.0550, 1.00, $RGB( 70, 82, 46), SHAPE_BOX,   0,            0.0080,   0.0,   0.0}
                MAZESHAPE {PART_AMMO,        -0.0830,  -0.0520,  -0.0530,   0.0830,  -0.0400,   0.0530, 1.00, $RGB( 70, 82, 46), SHAPE_BOX,   SHAPE_NEAR,   0.0054,   0.0,   0.0}
                MAZESHAPE {PART_AMMO,         0.0300,   0.0480,  -0.0070,   0.0400,   0.0700,   0.0070, 1.00, $RGB( 34, 34, 40), SHAPE_BOX,   SHAPE_MIRROR, 0.0020,   0.0,   0.0}  ;Handle
                MAZESHAPE {PART_AMMO,        -0.0440,   0.0640,  -0.0070,   0.0440,   0.0780,   0.0070, 1.00, $RGB( 34, 34, 40), SHAPE_CYL_X, 0,            0.0020,   0.0,   0.0}
                MAZESHAPE {PART_AMMO,         0.0780,  -0.0040,  -0.0160,   0.0920,   0.0440,   0.0160, 1.00, $RGB( 92, 98,108), SHAPE_BOX,   0,            0.0040,   0.0,   0.0}
                MAZESHAPE {PART_AMMO,        -0.0540,  -0.0300,   0.0430,  -0.0360,   0.0060,   0.0610, 1.00, $RGB(214,172, 72), SHAPE_CYL_Y, 0,            0.0000,   0.0,   0.0}  ;Bullets
                MAZESHAPE {PART_AMMO,        -0.0540,  -0.0120,   0.0430,  -0.0360,   0.0240,   0.0610, 1.00, $RGB(196,104, 58), SHAPE_BALL,  0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_AMMO,        -0.0240,  -0.0300,   0.0430,  -0.0060,   0.0060,   0.0610, 1.00, $RGB(214,172, 72), SHAPE_CYL_Y, 0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_AMMO,        -0.0240,  -0.0120,   0.0430,  -0.0060,   0.0240,   0.0610, 1.00, $RGB(196,104, 58), SHAPE_BALL,  0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_AMMO,         0.0060,  -0.0300,   0.0430,   0.0240,   0.0060,   0.0610, 1.00, $RGB(214,172, 72), SHAPE_CYL_Y, 0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_AMMO,         0.0060,  -0.0120,   0.0430,   0.0240,   0.0240,   0.0610, 1.00, $RGB(196,104, 58), SHAPE_BALL,  0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_AMMO,         0.0360,  -0.0300,   0.0430,   0.0540,   0.0060,   0.0610, 1.00, $RGB(214,172, 72), SHAPE_CYL_Y, 0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_AMMO,         0.0360,  -0.0120,   0.0430,   0.0540,   0.0240,   0.0610, 1.00, $RGB(196,104, 58), SHAPE_BALL,  0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_AMMO,        -0.0540,  -0.0300,  -0.0610,  -0.0360,   0.0060,  -0.0430, 1.00, $RGB(214,172, 72), SHAPE_CYL_Y, 0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_AMMO,        -0.0540,  -0.0120,  -0.0610,  -0.0360,   0.0240,  -0.0430, 1.00, $RGB(196,104, 58), SHAPE_BALL,  0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_AMMO,        -0.0240,  -0.0300,  -0.0610,  -0.0060,   0.0060,  -0.0430, 1.00, $RGB(214,172, 72), SHAPE_CYL_Y, 0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_AMMO,        -0.0240,  -0.0120,  -0.0610,  -0.0060,   0.0240,  -0.0430, 1.00, $RGB(196,104, 58), SHAPE_BALL,  0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_AMMO,         0.0060,  -0.0300,  -0.0610,   0.0240,   0.0060,  -0.0430, 1.00, $RGB(214,172, 72), SHAPE_CYL_Y, 0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_AMMO,         0.0060,  -0.0120,  -0.0610,   0.0240,   0.0240,  -0.0430, 1.00, $RGB(196,104, 58), SHAPE_BALL,  0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_AMMO,         0.0360,  -0.0300,  -0.0610,   0.0540,   0.0060,  -0.0430, 1.00, $RGB(214,172, 72), SHAPE_CYL_Y, 0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_AMMO,         0.0360,  -0.0120,  -0.0610,   0.0540,   0.0240,  -0.0430, 1.00, $RGB(196,104, 58), SHAPE_BALL,  0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_SHELLS,      -0.0760,  -0.0460,  -0.0460,   0.0760,   0.0200,   0.0460, 1.00, $RGB(150, 34, 30), SHAPE_BOX,   0,            0.0040,   0.0,   0.0}
                MAZESHAPE {PART_SHELLS,      -0.0780,  -0.0180,  -0.0480,   0.0780,   0.0020,   0.0480, 1.00, $RGB(226,190, 90), SHAPE_BOX,   0,            0.0030,   0.0,   0.0}
                MAZESHAPE {PART_SHELLS,      -0.0680,   0.0160,  -0.0380,   0.0680,   0.0220,   0.0380, 1.00, $RGB( 12, 12, 14), SHAPE_BOX,   0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_SHELLS,      -0.0570,   0.0100,  -0.0310,  -0.0330,   0.0440,  -0.0070, 1.00, $RGB(206, 52, 40), SHAPE_CYL_Y, 0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_SHELLS,      -0.0576,   0.0400,  -0.0316,  -0.0324,   0.0540,  -0.0064, 1.00, $RGB(214,172, 72), SHAPE_CYL_Y, 0,            0.0030,   0.0,   0.0}
                MAZESHAPE {PART_SHELLS,      -0.0570,   0.0100,   0.0070,  -0.0330,   0.0440,   0.0310, 1.00, $RGB(206, 52, 40), SHAPE_CYL_Y, 0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_SHELLS,      -0.0576,   0.0400,   0.0064,  -0.0324,   0.0540,   0.0316, 1.00, $RGB(214,172, 72), SHAPE_CYL_Y, 0,            0.0030,   0.0,   0.0}
                MAZESHAPE {PART_SHELLS,      -0.0270,   0.0100,  -0.0310,  -0.0030,   0.0440,  -0.0070, 1.00, $RGB(206, 52, 40), SHAPE_CYL_Y, 0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_SHELLS,      -0.0276,   0.0400,  -0.0316,  -0.0024,   0.0540,  -0.0064, 1.00, $RGB(214,172, 72), SHAPE_CYL_Y, 0,            0.0030,   0.0,   0.0}
                MAZESHAPE {PART_SHELLS,      -0.0270,   0.0100,   0.0070,  -0.0030,   0.0440,   0.0310, 1.00, $RGB(206, 52, 40), SHAPE_CYL_Y, 0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_SHELLS,      -0.0276,   0.0400,   0.0064,  -0.0024,   0.0540,   0.0316, 1.00, $RGB(214,172, 72), SHAPE_CYL_Y, 0,            0.0030,   0.0,   0.0}
                MAZESHAPE {PART_SHELLS,       0.0030,   0.0100,  -0.0310,   0.0270,   0.0440,  -0.0070, 1.00, $RGB(206, 52, 40), SHAPE_CYL_Y, 0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_SHELLS,       0.0024,   0.0400,  -0.0316,   0.0276,   0.0540,  -0.0064, 1.00, $RGB(214,172, 72), SHAPE_CYL_Y, 0,            0.0030,   0.0,   0.0}
                MAZESHAPE {PART_SHELLS,       0.0030,   0.0100,   0.0070,   0.0270,   0.0440,   0.0310, 1.00, $RGB(206, 52, 40), SHAPE_CYL_Y, 0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_SHELLS,       0.0024,   0.0400,   0.0064,   0.0276,   0.0540,   0.0316, 1.00, $RGB(214,172, 72), SHAPE_CYL_Y, 0,            0.0030,   0.0,   0.0}
                MAZESHAPE {PART_SHELLS,       0.0330,   0.0100,  -0.0310,   0.0570,   0.0440,  -0.0070, 1.00, $RGB(206, 52, 40), SHAPE_CYL_Y, 0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_SHELLS,       0.0324,   0.0400,  -0.0316,   0.0576,   0.0540,  -0.0064, 1.00, $RGB(214,172, 72), SHAPE_CYL_Y, 0,            0.0030,   0.0,   0.0}
                MAZESHAPE {PART_SHELLS,       0.0330,   0.0100,   0.0070,   0.0570,   0.0440,   0.0310, 1.00, $RGB(206, 52, 40), SHAPE_CYL_Y, 0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_SHELLS,       0.0324,   0.0400,   0.0064,   0.0576,   0.0540,   0.0316, 1.00, $RGB(214,172, 72), SHAPE_CYL_Y, 0,            0.0030,   0.0,   0.0}
                MAZESHAPE {PART_KEY,         -0.0210,   0.1250,  -0.0110,   0.0210,   0.1430,   0.0110, 1.00, $RGB(255,206, 60), SHAPE_BOX,   0,            0.0040,   0.0,   0.0}
                MAZESHAPE {PART_KEY,         -0.0535,   0.1115,  -0.0110,  -0.0115,   0.1295,   0.0110, 1.00, $RGB(255,206, 60), SHAPE_BOX,   0,            0.0040,   0.0,  45.0}
                MAZESHAPE {PART_KEY,         -0.0670,   0.0790,  -0.0110,  -0.0250,   0.0970,   0.0110, 1.00, $RGB(255,206, 60), SHAPE_BOX,   0,            0.0040,   0.0,  90.0}
                MAZESHAPE {PART_KEY,         -0.0535,   0.0465,  -0.0110,  -0.0115,   0.0645,   0.0110, 1.00, $RGB(255,206, 60), SHAPE_BOX,   0,            0.0040,   0.0, 135.0}
                MAZESHAPE {PART_KEY,         -0.0210,   0.0330,  -0.0110,   0.0210,   0.0510,   0.0110, 1.00, $RGB(255,206, 60), SHAPE_BOX,   0,            0.0040,   0.0, 180.0}
                MAZESHAPE {PART_KEY,          0.0115,   0.0465,  -0.0110,   0.0535,   0.0645,   0.0110, 1.00, $RGB(255,206, 60), SHAPE_BOX,   0,            0.0040,   0.0, 225.0}
                MAZESHAPE {PART_KEY,          0.0250,   0.0790,  -0.0110,   0.0670,   0.0970,   0.0110, 1.00, $RGB(255,206, 60), SHAPE_BOX,   0,            0.0040,   0.0, 270.0}
                MAZESHAPE {PART_KEY,          0.0115,   0.1115,  -0.0110,   0.0535,   0.1295,   0.0110, 1.00, $RGB(255,206, 60), SHAPE_BOX,   0,            0.0040,   0.0, 315.0}
                MAZESHAPE {PART_KEY,         -0.0110,  -0.1300,  -0.0110,   0.0110,   0.0380,   0.0110, 1.00, $RGB(255,206, 60), SHAPE_CYL_Y, 0,            0.0030,   0.0,   0.0}
                MAZESHAPE {PART_KEY,         -0.0180,   0.0180,  -0.0180,   0.0180,   0.0340,   0.0180, 1.00, $RGB(226,160, 40), SHAPE_CYL_Y, 0,            0.0040,   0.0,   0.0}
                MAZESHAPE {PART_KEY,         -0.0150,  -0.0040,  -0.0150,   0.0150,   0.0060,   0.0150, 1.00, $RGB(226,160, 40), SHAPE_CYL_Y, 0,            0.0030,   0.0,   0.0}
                MAZESHAPE {PART_KEY,          0.0060,  -0.1260,  -0.0080,   0.0520,  -0.1040,   0.0080, 1.00, $RGB(255,206, 60), SHAPE_BOX,   0,            0.0030,   0.0,   0.0}
                MAZESHAPE {PART_KEY,          0.0060,  -0.0880,  -0.0080,   0.0400,  -0.0680,   0.0080, 1.00, $RGB(255,206, 60), SHAPE_BOX,   0,            0.0030,   0.0,   0.0}
                MAZESHAPE {PART_KEY,         -0.0160,   0.0720,  -0.0100,   0.0160,   0.1040,   0.0100, 1.00, $RGB(220, 40, 50), SHAPE_BALL,  0,            0.0000,   0.0,   0.0}
                MAZESHAPE {PART_BBODY,        0.3100,   1.4500,  -0.3000,   0.5600,   1.7000,   0.1500, 1.00, $RGB( 58, 60, 66), SHAPE_CYL_Z, SHAPE_MIRROR, 0.0200,   0.0,   0.0}  ;Launchers
                MAZESHAPE {PART_BBODY,        0.3000,   1.4400,   0.0600,   0.5700,   1.7100,   0.1300, 1.00, $RGB( 92, 98,108), SHAPE_CYL_Z, SHAPE_MIRROR, 0.0160,   0.0,   0.0}
                MAZESHAPE {PART_BBODY,        0.3000,   1.4400,  -0.2400,   0.5700,   1.7100,  -0.1800, 1.00, $RGB( 92, 98,108), SHAPE_CYL_Z, SHAPE_MIRROR, 0.0160,   0.0,   0.0}
                MAZESHAPE {PART_BBODY,        0.3600,   1.5000,   0.1400,   0.5100,   1.6500,   0.1600, 1.00, $RGB(255,150, 40), SHAPE_CYL_Z, SHAPE_MIRROR, 0.0000,   0.0,   0.0}
                MAZESHAPE {PART_BBODY,        0.3900,   1.3600,  -0.1400,   0.4800,   1.4800,   0.0000, 1.00, $RGB( 34, 34, 40), SHAPE_BOX,   SHAPE_MIRROR, 0.0200,   0.0,   0.0}
                MAZESHAPE {PART_BBODY,        0.0230,   1.6200,  -0.0300,   0.0670,   1.7800,   0.0140, 0.05, $RGB(196,196,190), SHAPE_CYL_Y, SHAPE_MIRROR, 0.0000,   0.0, -10.0}  ;Crown
                MAZESHAPE {PART_BBODY,        0.0830,   1.6200,  -0.0300,   0.1270,   1.7300,   0.0140, 0.05, $RGB(196,196,190), SHAPE_CYL_Y, SHAPE_MIRROR, 0.0000,   0.0, -10.0}
                MAZESHAPE {PART_SCRAP,       -0.0220,  -0.0100,  -0.0150,   0.0220,   0.0100,   0.0150, 0.60, $RGB( 90, 98,110), SHAPE_BOX,   0,            0.0000,   0.0,   0.0}
GameShapeCount      equ   ($ - offset GameShapes)/sizeof MAZESHAPE

;Corners of a box: signs of u and v, 1 = moved in by the rounded edge
ShapeCorners    REAL4      1.0,  1.0, 0.0, 1.0
                REAL4      1.0,  1.0, 1.0, 0.0
                REAL4     -1.0,  1.0, 1.0, 0.0
                REAL4     -1.0,  1.0, 0.0, 1.0
                REAL4     -1.0, -1.0, 0.0, 1.0
                REAL4     -1.0, -1.0, 1.0, 0.0
                REAL4      1.0, -1.0, 1.0, 0.0
                REAL4      1.0, -1.0, 0.0, 1.0
r4ShDegree      REAL4     0.01745329
r4ShCorner      REAL4     0.6                           ;Rounding of the long edges

.code
; --------------------------------------------------------------------------------------------------
; Macro:      ShapeCross
; Purpose:    One coordinate of the cross product Side1 x Side2 for ShapeFace.
; Arguments:  Arg1: Coordinate.
;             Arg2-3: The coordinates after it.

ShapeCross macro First:req, Second:req, Third:req
  movss xmm0, Side1.Second
  mulss xmm0, Side2.Third
  movss xmm1, Side1.Third
  mulss xmm1, Side2.Second
  subss xmm0, xmm1
  movss [xdi].SHAPEFACE.Area.First, xmm0
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  ShapeFace
; Purpose:    Add a flat face to the list of the current shape.
; Arguments:  Arg1: -> MODELWORK.
;             Arg2-5: -> Corners (D3Vector), clockwise from outside. Arg5 = NULL for a triangle.
; Return:     Nothing.

ShapeFace proc uses xbx xdi, pWork:POINTER, pA:POINTER, pB:POINTER, pC:POINTER, pD:POINTER
  local Side1:D3Vector, Side2:D3Vector

  mov xbx, pWork
  .if [xbx].MODELWORK.dFaces >= SHAPE_MAX_FACES
    ret
  .endif
  imul edi, [xbx].MODELWORK.dFaces, sizeof SHAPEFACE
  add xdi, [xbx].MODELWORK.pFaces
  inc [xbx].MODELWORK.dFaces
  mov [xdi].SHAPEFACE.dCorners, 3
  mov xdx, pA
  SlCopy [xdi].SHAPEFACE.Corner[0*12], [xdx].D3Vector   ;12 = sizeof D3Vector
  mov xdx, pB
  SlCopy [xdi].SHAPEFACE.Corner[1*12], [xdx].D3Vector
  mov xdx, pC
  SlCopy [xdi].SHAPEFACE.Corner[2*12], [xdx].D3Vector
  mov xdx, pD
  .if xdx != NULL
    SlCopy [xdi].SHAPEFACE.Corner[3*12], [xdx].D3Vector
    inc [xdi].SHAPEFACE.dCorners
    SlSub Side1, [xdi].SHAPEFACE.Corner[2*12], [xdi].SHAPEFACE.Corner[0*12]
    SlSub Side2, [xdi].SHAPEFACE.Corner[3*12], [xdi].SHAPEFACE.Corner[1*12]
  .else
    SlSub Side1, [xdi].SHAPEFACE.Corner[1*12], [xdi].SHAPEFACE.Corner[0*12]
    SlSub Side2, [xdi].SHAPEFACE.Corner[2*12], [xdi].SHAPEFACE.Corner[0*12]
  .endif
  ;Cross product Side1 x Side2: its length is the double area
  ShapeCross r4X, r4Y, r4Z
  ShapeCross r4Y, r4Z, r4X
  ShapeCross r4Z, r4X, r4Y
  SlDot [xdi].SHAPEFACE.Area, [xdi].SHAPEFACE.Area
  sqrtss xmm1, xmm0
  comiss xmm1, $CReal4(1.0e-12)
  .if CARRY?                                            ;Not a face
    dec [xbx].MODELWORK.dFaces
    ret
  .endif
  for Item, <r4X, r4Y, r4Z>
    movss xmm0, [xdi].SHAPEFACE.Area.Item
    divss xmm0, xmm1
    movss [xdi].SHAPEFACE.Nrm.Item, xmm0
  endm
  ret
ShapeFace endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ShapeAddFace
; Purpose:    Add a triangle or a rectangle, and the same on the left side.
; Arguments:  Arg1: -> MODELWORK.
;             Arg2-5: -> Corners (D3Vector). Arg5 = NULL for a triangle.
;             Arg6: TRUE = add the mirrored face too.
; Return:     Nothing.

ShapeAddFace proc uses xbx xdi xsi, pWork:POINTER, pA:POINTER, pB:POINTER, pC:POINTER, pD:POINTER, dMirror:DWORD
  local Corner[4]:D3Vector

  invoke ShapeFace, pWork, pA, pB, pC, pD
  .if dMirror != FALSE
    lea xbx, Corner
    for Item, <pA, pB, pC, pD>
      mov xcx, Item
      .if xcx != NULL
        movss xmm0, REAL4 ptr [xcx]
        xorps xmm1, xmm1
        subss xmm1, xmm0
        movss REAL4 ptr [xbx], xmm1
        m2m DWORD ptr [xbx + 4], DWORD ptr [xcx + 4], eax
        m2m DWORD ptr [xbx + 8], DWORD ptr [xcx + 8], eax
      .endif
      add xbx, sizeof D3Vector
    endm
    .if pD == NULL
      invoke ShapeFace, pWork, addr Corner[2*12], addr Corner[1*12], addr Corner[0*12], NULL ;12 = sizeof D3Vector
    .else
      invoke ShapeFace, pWork, addr Corner[3*12], addr Corner[2*12], addr Corner[1*12], addr Corner[0*12]
    .endif
  .endif
  ret
ShapeAddFace endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ShapeFinish
; Purpose:    Add the faces of the list to the model, with round normal vectors. Faces that meet at a flat
;             angle share the light at their common corners, large faces count more. So rounded edges
;             look round and the sides between them stay flat.
; Arguments:  Arg1: -> MODELWORK.
;             Arg2: Color.
;             Arg3: Light and gloss of the shape, see MODELVERTEX.r4Glow.
;             Arg4: Pictures of the texture per cell.
;             Arg5: Cosine of the largest angle that looks round.
; Return:     Nothing.

ShapeFinish proc uses xbx xdi xsi, pWork:POINTER, dColor:DWORD, r4Glow:REAL4, r4Repeat:REAL4, r4Round:REAL4
  local dFace:DWORD, dCorner:DWORD, dOther:DWORD, Sum:D3Vector, Vert:MODELVERTEX, dNumbers[4]:DWORD, pPos:POINTER

  mov xbx, pWork
  movzx eax, BYTE ptr dColor[2]                         ;COLORREF: red is the lowest BYTE
  cvtsi2ss xmm0, eax
  mulss xmm0, $CReal4(0.0039215686)                     ;1/255
  movss Vert.r4Blue, xmm0
  movzx eax, BYTE ptr dColor[1]
  cvtsi2ss xmm0, eax
  mulss xmm0, $CReal4(0.0039215686)
  movss Vert.r4Green, xmm0
  movzx eax, BYTE ptr dColor[0]
  cvtsi2ss xmm0, eax
  mulss xmm0, $CReal4(0.0039215686)
  movss Vert.r4Red, xmm0
  m2m Vert.r4Glow, r4Glow, eax

  mov dFace, 0
  mov xsi, [xbx].MODELWORK.pFaces
  .while TRUE
    mov eax, dFace
    .break .if eax >= [xbx].MODELWORK.dFaces
    mov dCorner, 0
    .while TRUE
      mov eax, dCorner
      .break .if eax >= [xsi].SHAPEFACE.dCorners
      imul eax, eax, sizeof D3Vector
      lea xax, [xsi + xax].SHAPEFACE.Corner
      mov pPos, xax
      SlCopy Vert.Pos, [xax].D3Vector
      xorps xmm0, xmm0
      movss Sum.r4X, xmm0
      movss Sum.r4Y, xmm0
      movss Sum.r4Z, xmm0
      ;Faces with the same corner
      mov xdi, [xbx].MODELWORK.pFaces
      m2m dOther, [xbx].MODELWORK.dFaces, eax
      .while dOther != 0
        SlDot [xsi].SHAPEFACE.Nrm, [xdi].SHAPEFACE.Nrm
        comiss xmm0, r4Round
        .if !CARRY?
          mov ecx, [xdi].SHAPEFACE.dCorners
          lea xdx, [xdi].SHAPEFACE.Corner
          .while ecx != 0
            xorps xmm2, xmm2
            for Item, <r4X, r4Y, r4Z>
              movss xmm0, [xdx].D3Vector.Item
              subss xmm0, Vert.Pos.Item
              mulss xmm0, xmm0
              addss xmm2, xmm0
            endm
            comiss xmm2, $CReal4(1.0e-10)               ;The same place
            .if CARRY?
              for Item, <r4X, r4Y, r4Z>
                movss xmm0, Sum.Item
                addss xmm0, [xdi].SHAPEFACE.Area.Item
                movss Sum.Item, xmm0
              endm
              .break
            .endif
            add xdx, sizeof D3Vector
            dec ecx
          .endw
        .endif
        add xdi, sizeof SHAPEFACE
        dec dOther
      .endw
      SlDot Sum, Sum
      sqrtss xmm2, xmm0
      maxss xmm2, $CReal4(1.0e-15)                      ;Protects from a division by zero
      for Item, <r4X, r4Y, r4Z>
        movss xmm0, Sum.Item
        divss xmm0, xmm2
        movss Vert.Nrm.Item, xmm0
      endm

      ;Texture: seen from the side of the face
      movss xmm2, [xsi].SHAPEFACE.Nrm.r4X
      movss xmm3, [xsi].SHAPEFACE.Nrm.r4Y
      movss xmm4, [xsi].SHAPEFACE.Nrm.r4Z
      mulss xmm2, xmm2
      mulss xmm3, xmm3
      mulss xmm4, xmm4
      movss xmm0, Vert.Pos.r4X
      movss xmm1, Vert.Pos.r4Y
      comiss xmm2, xmm4
      .if !CARRY?
        movss xmm0, Vert.Pos.r4Z
      .endif
      maxss xmm2, xmm4
      comiss xmm3, xmm2
      .if !CARRY?                                       ;From above
        movss xmm0, Vert.Pos.r4X
        movss xmm1, Vert.Pos.r4Z
      .endif
      mulss xmm0, r4Repeat
      mulss xmm1, r4Repeat
      movss Vert.r4U, xmm0
      movss Vert.r4V, xmm1

      ;The same vertex exists already? Only this shape can have it
      mov xdi, [xbx].MODELWORK.pVerts
      mov ecx, [xbx].MODELWORK.dFirstVert
      mov eax, ecx
      imul eax, eax, sizeof MODELVERTEX
      add xdi, xax
      .while ecx < [xbx].MODELWORK.dVerts
        xorps xmm2, xmm2
        for Item, <Pos.r4X, Pos.r4Y, Pos.r4Z, Nrm.r4X, Nrm.r4Y, Nrm.r4Z, r4U, r4V>
          movss xmm0, [xdi].MODELVERTEX.Item
          subss xmm0, Vert.Item
          mulss xmm0, xmm0
          addss xmm2, xmm0
        endm
        comiss xmm2, $CReal4(1.0e-9)
        .break .if CARRY?
        add xdi, sizeof MODELVERTEX
        inc ecx
      .endw
      mov eax, dCorner
      mov dNumbers[4*xax], ecx
      .if ecx == [xbx].MODELWORK.dVerts && ecx < MODEL_MAX_VERTS
        inc [xbx].MODELWORK.dVerts
        invoke MemClone, xdi, addr Vert, sizeof Vert
        ;Largest distance to the origin
        SlDot Vert.Pos, Vert.Pos
        sqrtss xmm0, xmm0
        maxss xmm0, [xbx].MODELWORK.r4Radius
        movss [xbx].MODELWORK.r4Radius, xmm0
      .endif
      inc dCorner
    .endw

    ;Triangles: 0 1 2 and 0 2 3, clockwise from outside
    mov edi, [xbx].MODELWORK.dIndices
    add edi, edi
    add xdi, [xbx].MODELWORK.pIndices
    mov eax, dNumbers[0*4]
    mov WORD ptr [xdi], ax
    mov eax, dNumbers[1*4]
    mov WORD ptr [xdi + 2], ax
    mov eax, dNumbers[2*4]
    mov WORD ptr [xdi + 4], ax
    add [xbx].MODELWORK.dIndices, 3
    .if [xsi].SHAPEFACE.dCorners == 4
      mov eax, dNumbers[0*4]
      mov WORD ptr [xdi + 6], ax
      mov eax, dNumbers[2*4]
      mov WORD ptr [xdi + 8], ax
      mov eax, dNumbers[3*4]
      mov WORD ptr [xdi + 10], ax
      add [xbx].MODELWORK.dIndices, 3
    .endif
    add xsi, sizeof SHAPEFACE
    inc dFace
  .endw
  mov [xbx].MODELWORK.dFaces, 0
  m2m [xbx].MODELWORK.dFirstVert, [xbx].MODELWORK.dVerts, eax
  ret
ShapeFinish endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ModelFinish
; Purpose:    Store the finished model in the SceneModels object and start with an empty one.
; Arguments:  Arg1: -> MODELWORK.
;             Arg2: -> SceneModels.
; Return:     Nothing.

ModelFinish proc uses xbx xdi xsi, pWork:POINTER, pModels:$ObjPtr(SceneModels)
  local dBytes:DWORD

  mov xbx, pWork
  mov xsi, pModels
  .if [xbx].MODELWORK.dVerts != 0 && [xsi].$Obj(SceneModels).dCount < MODELS_MAX
    imul eax, [xsi].$Obj(SceneModels).dCount, sizeof SCENEMODEL
    lea xdi, [xsi + xax].$Obj(SceneModels).Models
    imul eax, [xbx].MODELWORK.dVerts, sizeof MODELVERTEX
    mov dBytes, eax
    mov ecx, [xbx].MODELWORK.dIndices
    lea eax, [xax + 2*xcx]                              ;2 = sizeof WORD
    invoke VirtualAlloc, NULL, eax, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
    .if xax != NULL
      mov [xdi].SCENEMODEL.pMemory, xax
      mov [xdi].SCENEMODEL.pVerts, xax
      mov ecx, dBytes
      add xax, xcx
      mov [xdi].SCENEMODEL.pIndices, xax
      m2m [xdi].SCENEMODEL.dVerts, [xbx].MODELWORK.dVerts, eax
      m2m [xdi].SCENEMODEL.r4Radius, [xbx].MODELWORK.r4Radius, eax
      mov eax, [xbx].MODELWORK.dIndices
      xor edx, edx
      mov ecx, 3                                        ;Corners of a triangle
      div ecx
      mov [xdi].SCENEMODEL.dTris, eax
      invoke MemClone, [xdi].SCENEMODEL.pVerts, [xbx].MODELWORK.pVerts, dBytes
      mov eax, [xbx].MODELWORK.dIndices
      add eax, eax
      invoke MemClone, [xdi].SCENEMODEL.pIndices, [xbx].MODELWORK.pIndices, eax
      inc [xsi].$Obj(SceneModels).dCount
    .endif
  .endif
  mov [xbx].MODELWORK.dVerts, 0
  mov [xbx].MODELWORK.dFirstVert, 0
  mov [xbx].MODELWORK.dIndices, 0
  mov [xbx].MODELWORK.dFaces, 0
  m2z [xbx].MODELWORK.r4Radius
  ret
ModelFinish endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ShapeGloss
; Purpose:    Find out how much a shape shines or reflects.
; Arguments:  Arg1: PART_xxx.
;             Arg2: Color.
; Return:     xmm0 = MODELVERTEX.r4Glow.

ShapeGloss proc dPart:DWORD, dColor:DWORD
  mov eax, dPart
  .if eax == PART_EYE || eax == PART_REYE || eax == PART_HEYE || eax == PART_BEYE
    movss xmm0, $CReal4(1.0)                            ;Shines by itself
    ret
  .endif
  movzx eax, BYTE ptr dColor[0]                         ;Red
  movzx ecx, BYTE ptr dColor[1]
  .if ecx > eax
    mov eax, ecx
  .endif
  movss xmm0, $CReal4(-0.55)                            ;Metal
  .if eax < 50                                          ;Rubber
    movss xmm0, $CReal4(-0.22)
  .elseif eax > 180                                     ;Gold and paint
    movss xmm0, $CReal4(-0.70)
  .endif
  mov ecx, dPart
  .if ecx == PART_PISTOL || ecx == PART_SHOTGUN || ecx == PART_RAPID
    mulss xmm0, r4GmHalf                                ;Weapons: a dull surface, they are very near
  .endif
  ret
ShapeGloss endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GameAddShape
; Purpose:    Add a shape to a model. The shape is made of rings of points along its axis.
; Arguments:  Arg1: -> MODELWORK.
;             Arg2: -> MAZESHAPE.
;             Arg3: Factor of the size.
;             Arg4: Color.
;             Arg5: TRUE = fine, FALSE = simple.
; Return:     Nothing.

GameAddShape proc uses xbx xdi xsi, pWork:POINTER, pShape:POINTER, r4Size:REAL4, dColor:DWORD, dFine:DWORD
  local Rings[2*SHAPE_MAX_POINTS]:D3Vector, r4Middle[3]:REAL4, r4Half[3]:REAL4, r4Point[3]:REAL4
  local r4SinX:REAL4, r4CosX:REAL4, r4SinZ:REAL4, r4CosZ:REAL4, r4Edge:REAL4, r4Long:REAL4
  local r4Place:REAL4, r4Wide:REAL4, r4In:REAL4, r4SizeU:REAL4, r4SizeV:REAL4, r4Angle:REAL4, r4Cut:REAL4
  local dAxisU:DWORD, dAxisV:DWORD, dAxis:DWORD, dPoints:DWORD, dRings:DWORD, dRing:DWORD
  local dOpen:DWORD, dOldOpen:DWORD, dMirror:DWORD, pNew:POINTER, pOld:POINTER, dValue:DWORD, pPoint1:POINTER, pPoint2:POINTER
  local r4Gloss:REAL4, r4Repeat:REAL4, r4Round:REAL4, r4Bend:REAL4

  mov xsi, pShape
  mov eax, [xsi].MAZESHAPE.dFlags
  and eax, SHAPE_MIRROR
  mov dMirror, eax
  .if dFine == FALSE
    test [xsi].MAZESHAPE.dFlags, SHAPE_NEAR
    jnz @@Exit
  .endif

  ;Middle and half size
  xor ebx, ebx
  .while ebx < 3
    movss xmm0, [xsi + 4*xbx].MAZESHAPE.r4X0
    movss xmm1, [xsi + 4*xbx].MAZESHAPE.r4X1
    movss xmm2, xmm1
    addss xmm1, xmm0
    subss xmm2, xmm0
    mulss xmm1, r4GmHalf
    mulss xmm2, r4GmHalf
    mulss xmm1, r4Size
    mulss xmm2, r4Size
    movss r4Middle[4*xbx], xmm1
    movss r4Half[4*xbx], xmm2
    inc ebx
  .endw
  fld [xsi].MAZESHAPE.r4TiltX
  fmul r4ShDegree
  fsincos
  fstp r4CosX
  fstp r4SinX
  fld [xsi].MAZESHAPE.r4TiltZ
  fmul r4ShDegree
  fsincos
  fstp r4CosZ
  fstp r4SinZ
  xorps xmm0, xmm0
  .if dFine != FALSE
    movss xmm0, [xsi].MAZESHAPE.r4Edge
    mulss xmm0, r4Size
  .endif
  movss r4Edge, xmm0

  ;Axis, u and v are the other two directions
  mov dAxis, 1
  .if [xsi].MAZESHAPE.dShape == SHAPE_CYL_X
    mov dAxis, 0
  .elseif [xsi].MAZESHAPE.dShape == SHAPE_CYL_Z || [xsi].MAZESHAPE.dShape == SHAPE_CLAW
    mov dAxis, 2
  .endif
  mov eax, dAxis
  inc eax
  .if eax == 3
    xor eax, eax
  .endif
  mov dAxisU, eax
  inc eax
  .if eax == 3
    xor eax, eax
  .endif
  mov dAxisV, eax
  mov eax, dAxis
  movss xmm0, r4Half[4*xax]
  addss xmm0, xmm0
  movss r4Long, xmm0

  ;Number of rings and of points
  mov eax, [xsi].MAZESHAPE.dShape
  .if eax == SHAPE_BALL
    mov ecx, SHAPE_BALL_STEPS/2 + 1
    .if dFine != FALSE
      mov ecx, SHAPE_BALL_STEPS + 1
    .endif
  .elseif eax == SHAPE_CLAW
    mov ecx, SHAPE_CLAW_STEPS + 1
  .elseif r4Edge != 0
    mov ecx, 4
  .else
    mov ecx, 2
  .endif
  mov dRings, ecx
  .if eax == SHAPE_BOX
    mov ecx, 4
    .if r4Edge != 0
      mov ecx, 8
    .endif
  .elseif eax == SHAPE_CLAW
    mov ecx, SHAPE_CLAW_POINTS
    test [xsi].MAZESHAPE.dFlags, SHAPE_NEAR              ;Small
    .if ZERO?
      mov ecx, SHAPE_MAX_POINTS
      .if dFine == FALSE
        mov ecx, 6
      .endif
    .endif
  .elseif dFine == FALSE
    mov ecx, 6                                          ;A simple shape has 6 corners
  .else
    mov ecx, SHAPE_MAX_POINTS
  .endif
  mov dPoints, ecx
  lea xax, Rings
  mov pOld, xax
  add xax, SHAPE_MAX_POINTS*sizeof D3Vector
  mov pNew, xax
  mov dOldOpen, FALSE

  mov dRing, 0
  .while TRUE
    mov eax, dRing
    .break .if eax >= dRings

    ;Place on the axis (0..1), size of the ring and how far it is moved in
    mov r4In, 0
    mov r4Bend, 0
    mov ecx, [xsi].MAZESHAPE.dShape
    .if ecx == SHAPE_BALL
      mov ecx, dRings
      dec ecx
      mov dValue, ecx
      fldpi
      fimul dRing
      fidiv dValue
      fsincos
      fsubr r4GmOne
      fmul r4GmHalf
      fstp r4Place
      fstp r4Wide
      mov eax, dRing
      .if eax == 0 || eax == dValue
        mov r4Wide, 0
      .endif
    .elseif ecx == SHAPE_CLAW
      mov ecx, dRings
      dec ecx
      cvtsi2ss xmm0, eax
      cvtsi2ss xmm1, ecx
      divss xmm0, xmm1
      movss r4Place, xmm0
      movss xmm1, xmm0
      mulss xmm1, xmm1
      movss xmm2, r4GmOne                               ;Size: 1 - Place^2 ends in a point
      subss xmm2, xmm1
      sqrtss xmm3, xmm2                                 ;Its square root is round
      subss xmm2, xmm3
      mulss xmm2, [xsi].MAZESHAPE.r4Top
      addss xmm2, xmm3
      movss r4Wide, xmm2
      ;Middle line, in half heights: 1.2*Place - 2.2*Place^2. It rises a little and ends at the bottom
      mulss xmm0, $CReal4(1.2)
      mulss xmm1, $CReal4(2.2)
      subss xmm0, xmm1
      mulss xmm0, r4Half[4]
      movss r4Bend, xmm0
      .if eax == ecx
        mov r4Wide, 0
      .endif
    .else
      m2m r4Wide, r4GmOne, ecx
      mov r4Place, 0                                    ;First ring
      inc eax
      .if eax == dRings                                 ;Last ring
        m2m r4Place, r4GmOne, ecx
      .endif
      .if r4Edge != 0
        .if eax == 1 || eax == 4
          m2m r4In, r4Edge, ecx
        .else
          movss xmm0, r4Edge
          divss xmm0, r4Long
          .if eax == 3
            movss xmm1, r4GmOne
            subss xmm1, xmm0
            movss xmm0, xmm1
          .endif
          movss r4Place, xmm0
        .endif
      .endif
    .endif
    m2m dOpen, r4Wide, eax                              ;0 = the ring is only a point

    ;Half size of the ring: Wide*(1 + (Top - 1)*Place)*Half - In
    movss xmm0, [xsi].MAZESHAPE.r4Top
    .if [xsi].MAZESHAPE.dShape == SHAPE_CLAW            ;r4Wide has the size already
      movss xmm0, r4GmOne
    .endif
    subss xmm0, r4GmOne
    mulss xmm0, r4Place
    addss xmm0, r4GmOne
    mulss xmm0, r4Wide
    mov eax, dAxisU
    movss xmm1, r4Half[4*xax]
    mulss xmm1, xmm0
    subss xmm1, r4In
    movss r4SizeU, xmm1
    mov eax, dAxisV
    movss xmm1, r4Half[4*xax]
    mulss xmm1, xmm0
    subss xmm1, r4In
    movss r4SizeV, xmm1
    movss xmm0, r4Edge
    mulss xmm0, r4ShCorner
    movss r4Cut, xmm0

    mov xdi, pNew
    xor ebx, ebx
    .while ebx < dPoints
      mov eax, dAxis
      movss xmm0, r4Place
      subss xmm0, r4GmHalf
      mulss xmm0, r4Long
      movss r4Point[4*xax], xmm0
      .if [xsi].MAZESHAPE.dShape == SHAPE_BOX
        mov ecx, ebx
        .if dPoints == 4
          add ecx, ecx
        .endif
        shl ecx, 4
        lea xdx, ShapeCorners
        add xdx, xcx
        movss xmm2, r4Cut
        movss xmm0, r4SizeU
        movss xmm1, REAL4 ptr [xdx + 8]
        mulss xmm1, xmm2
        subss xmm0, xmm1
        mulss xmm0, REAL4 ptr [xdx]
        mov eax, dAxisU
        movss r4Point[4*xax], xmm0
        movss xmm0, r4SizeV
        movss xmm1, REAL4 ptr [xdx + 12]
        mulss xmm1, xmm2
        subss xmm0, xmm1
        mulss xmm0, REAL4 ptr [xdx + 4]
        mov eax, dAxisV
        movss r4Point[4*xax], xmm0
      .else
        mov dValue, ebx
        fild dValue
        fadd r4GmHalf
        fmul r4GmTwoPi
        fidiv dPoints
        fsincos
        fmul r4SizeU
        mov eax, dAxisU
        fstp r4Point[4*xax]
        fmul r4SizeV
        mov eax, dAxisV
        fstp r4Point[4*xax]
      .endif

      ;Tilt around x, then around z
      movss xmm0, r4Point[4]
      addss xmm0, r4Bend
      movss xmm1, r4Point[8]
      movss xmm2, xmm0
      movss xmm3, xmm1
      mulss xmm0, r4CosX
      mulss xmm3, r4SinX
      subss xmm0, xmm3                                  ;y
      mulss xmm2, r4SinX
      mulss xmm1, r4CosX
      addss xmm1, xmm2                                  ;z
      addss xmm1, r4Middle[8]
      movss [xdi].D3Vector.r4Z, xmm1
      movss xmm1, r4Point[0]
      movss xmm2, xmm1
      movss xmm3, xmm0
      mulss xmm1, r4CosZ
      mulss xmm3, r4SinZ
      subss xmm1, xmm3
      addss xmm1, r4Middle[0]
      movss [xdi].D3Vector.r4X, xmm1
      mulss xmm2, r4SinZ
      mulss xmm0, r4CosZ
      addss xmm0, xmm2
      addss xmm0, r4Middle[4]
      movss [xdi].D3Vector.r4Y, xmm0
      add xdi, sizeof D3Vector
      inc ebx
    .endw

    ;Faces between this ring and the one before
    .if dRing != 0
      xor ebx, ebx
      .while ebx < dPoints
        imul eax, ebx, sizeof D3Vector
        lea ecx, [ebx + 1]
        .if ecx == dPoints
          xor ecx, ecx
        .endif
        imul ecx, ecx, sizeof D3Vector
        mov xdi, pOld
        lea xsi, [xdi + xcx]                            ;Next point, old ring
        add xdi, xax
        mov xdx, pNew
        add xax, xdx
        add xcx, xdx
        mov pPoint1, xax
        mov pPoint2, xcx
        .if dOldOpen == 0
          invoke ShapeAddFace, pWork, xsi, pPoint2, pPoint1, NULL, dMirror
        .elseif dOpen == 0
          invoke ShapeAddFace, pWork, xdi, xsi, pPoint1, NULL, dMirror
        .else
          invoke ShapeAddFace, pWork, xdi, xsi, pPoint2, pPoint1, dMirror
        .endif
        inc ebx
      .endw
      mov xsi, pShape
    .endif

    ;First or last ring: close the shape
    mov eax, dRing
    inc eax
    .if dOpen != 0 && (eax == 1 || eax == dRings)
      mov xdi, pNew
      mov ebx, dPoints
      sub ebx, 2
      .while ebx != 0
        add xdi, sizeof D3Vector
        lea xax, [xdi + sizeof D3Vector]
        mov pPoint1, xax
        .if dRing == 0
          invoke ShapeAddFace, pWork, pNew, pPoint1, xdi, NULL, dMirror
        .else
          invoke ShapeAddFace, pWork, pNew, xdi, pPoint1, NULL, dMirror
        .endif
        dec ebx
      .endw
    .endif

    m2m dOldOpen, dOpen, eax
    mov xax, pOld
    mov xcx, pNew
    mov pOld, xcx
    mov pNew, xax
    inc dRing
  .endw

  invoke ShapeGloss, [xsi].MAZESHAPE.dPart, dColor
  movss r4Gloss, xmm0
  ;Pictures of the texture per cell: more on the small things near the eye
  mov eax, [xsi].MAZESHAPE.dPart
  m2m r4Repeat, $CReal4(2.0), ecx
  .if eax >= PART_PISTOL && eax <= PART_RAPID
    m2m r4Repeat, $CReal4(9.0), ecx
  .endif
  movss xmm0, r4Repeat
  divss xmm0, r4Size
  movss r4Repeat, xmm0
  m2m r4Round, $CReal4(0.45), eax                       ;63 degrees
  invoke ShapeFinish, pWork, dColor, r4Gloss, r4Repeat, r4Round
@@Exit:
  ret
GameAddShape endp
