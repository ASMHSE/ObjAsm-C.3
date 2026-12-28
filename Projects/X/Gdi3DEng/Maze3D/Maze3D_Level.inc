; ==================================================================================================
; Title:      Maze3D_Level.inc
; Author:     G. Friedrich
; Version:    See Maze3D.asm
; Purpose:    Level of the maze: map, walls, doors, lamps, visibility and collision.
; Notes:      - A level is a text with one character per cell. A cell is a cube with an edge of 1.0.
;               The last row of the text has z = 0, the first column has x = 0.
;                 #  brick wall      .  floor with tiles
;                 S  stone wall      ,  floor with slabs
;                 W  wooden wall     L  ceiling lamp
;                 M  metal wall      F  flickering ceiling lamp
;                 O  crystal         ^ > v <  start of the player and its direction
;                 D  door            K  locked door, needs the key
;                 k  key             +  medkit
;                 a  ammunition      R  guard robot
;                 c  shells          r  fast robot, attacks from near
;                 2  shotgun         H  heavy robot
;                 3  rapid gun       X  exit
;                 B  the last robot, needs a ceiling 2.0 above the floor. It leaves the key
;                 b s w m  secret wall of brick, stone, wood or metal: opens like a door
;               The level must be closed by walls. Largest size: 64 x 64 cells.
;             - Each visible side of a cell is a face with 4 x 4 squares. The light of its vertices
;               is calculated when the level is loaded, with shadows of the walls. The flickering
;               lamps are kept apart, in Light2. All other light: see Maze3D_Light.inc.
;             - DrawView starts in the cell of the eye and goes on through the open sides of the
;               cells, as long as they can be seen. The hidden parts of the level cost no time.
;             - A door needs walls on two opposite sides. It slides into one of them. A closed door
;               stops the view, bodies and shots. The light is calculated with open doors.
;             - A secret wall is a thick door that looks like a wall. It stays open and the map does
;               not show it before.
;             - Cells with an object or a lamp get the floor of the cell to the left or above.
;             - Two more layers can follow the map, each with the size of the map:
;                 =floor    0..9 = height of the floor in halves, . = 0,
;                           ^ > v < = stairs that go up by one half in this direction. They start at
;                           the height of the cell behind them.
;                 =ceiling  1..9 = height of the ceiling in halves, . = 1.0 above the floor
;               Doors need a ceiling 1.0 above the floor. Bodies climb 0.3 at most without stairs.
; ==================================================================================================


MazeLevelID         equ   900001                        ;Used only in this application

MAZE_MAX_SIZE       equ   64                            ;Cells per side, power of 2
MAZE_MAX_LAMPS      equ   256                           ;Per level
MAZE_MAX_ITEMS      equ   128
MAZE_MAX_DOORS      equ   32
MAZE_MAX_ROBOTS     equ   48
MAZE_FACE_VERTS     equ   25                            ;5 x 5 points
MAZE_FACE_TRIS      equ   32                            ;4 x 4 squares, 2 triangles each
MAZE_MAX_GLOWS      equ   8                             ;Moving lights per picture
MAZE_MAX_CASTERS    equ   32                            ;Shadows on the floor per picture, one bit each

;Textures
TEX_BRICK           equ   0
TEX_STONE           equ   1
TEX_WOOD            equ   2
TEX_METAL           equ   3
TEX_TILES           equ   4
TEX_SLABS           equ   5
TEX_CEILING         equ   6
TEX_LAMP            equ   7
TEX_DOOR            equ   8
TEX_LOCKED          equ   9
TEX_EXIT            equ   10
TEX_COUNT           equ   11

;MAZECELL.bShut
SHUT_BODY           equ   1                             ;A door that stops bodies and shots
SHUT_VIEW           equ   2                             ;A door that is completely closed
SHUT_DOOR           equ   4                             ;The cell has a door
SHUT_SECRET         equ   8                             ;The cell has a secret wall that is still closed

;MAZEDOOR.dLockType
LOCK_NONE           equ   0
LOCK_KEY            equ   1
LOCK_SECRET         equ   2                             ;+ TEX_xxx of the wall

;MAZESPAWN.dType, MAZEROBOT.dType
ROBOT_GUARD         equ   0
ROBOT_RUNNER        equ   1
ROBOT_HEAVY         equ   2
ROBOT_BOSS          equ   3

;MAZEITEM.dKind
ITEM_CRYSTAL        equ   0
ITEM_MEDKIT         equ   1
ITEM_AMMO           equ   2
ITEM_KEY            equ   3
ITEM_SHELLS         equ   4
ITEM_SHOTGUN        equ   5                             ;Order of WEAPON_xxx
ITEM_RAPID          equ   6

;MAZEDOOR.dState
DOOR_CLOSED         equ   0
DOOR_OPENING        equ   1
DOOR_OPEN           equ   2
DOOR_CLOSING        equ   3

MAZECELL struc
  bSolid        BYTE      ?                             ;0 = open, otherwise wall texture + 1
  bFloorTex     BYTE      ?
  bLampType     BYTE      ?                             ;0 = none, 1 = steady, 2 = flickering
  bShut         BYTE      ?                             ;SHUT_xxx
  dFirstFace    DWORD     ?
  bFaces        BYTE      ?
  bFloor        BYTE      ?                             ;Height in halves. Stairs: lower end
  bCeiling      BYTE      ?                             ;Height in halves
  bStair        BYTE      ?                             ;0 = none, otherwise way up, index in MazeWays + 1
  dSeen         DWORD     ?                             ;Number of the last picture that showed it
MAZECELL ends

MAZEFACE struc
  r4Nx          REAL4     ?                             ;Normal vector
  r4Ny          REAL4     ?
  r4Nz          REAL4     ?
  r4Dist        REAL4     ?                             ;Normal * point of the face
  dTex          DWORD     ?
  dUnused       DWORD     3 dup(?)
  Verts         D3TEXVERTEX MAZE_FACE_VERTS dup({})
MAZEFACE ends

;Shape of a face: first corner, directions of u and v, normal, size and first texture coordinates
MAZESIDE struc
  r4P0          REAL4     3 dup(?)
  r4DirU        REAL4     3 dup(?)
  r4DirV        REAL4     3 dup(?)
  r4Norm        REAL4     3 dup(?)
  r4LenU        REAL4     ?                             ;Not used in MazeSides
  r4LenV        REAL4     ?
  r4U0          REAL4     ?
  r4V0          REAL4     ?
  dFree         DWORD     ?                             ;TRUE: door, there is light behind it
MAZESIDE ends

;Moving light: shot, fire or explosion
MAZEGLOW struc
  Pos           D3Vector  {}
  r4Range       REAL4     ?                             ;[cells]
  r4Blue        REAL4     ?                             ;Color*strength, 256 = 1.0
  r4Green       REAL4     ?
  r4Red         REAL4     ?
  r4Zero        REAL4     ?
MAZEGLOW ends

;Thing with a shadow on the floor
MAZECASTER struc
  r4X           REAL4     ?
  r4Y           REAL4     ?                             ;Height of the floor
  r4Z           REAL4     ?
  r4Radius      REAL4     ?
  r4DirX        REAL4     ?                             ;Direction away from the lamps, length 1
  r4DirZ        REAL4     ?
  r4Long        REAL4     ?                             ;The shadow is longer in this direction
  r4Strength    REAL4     ?
MAZECASTER ends

;Size of a body
MAZEBODY struc
  r4Radius      REAL4     ?                             ;Smaller than 0.5
  r4Tall        REAL4     ?
  r4Drop        REAL4     ?                             ;It does not go down more than that
MAZEBODY ends

MAZELAMP struc
  r4X           REAL4     ?
  r4Y           REAL4     ?
  r4Z           REAL4     ?
  dType         DWORD     ?
MAZELAMP ends

MAZEITEM struc
  r4X           REAL4     ?
  r4Z           REAL4     ?
  dCell         DWORD     ?
  dTaken        DWORD     ?
  dKind         DWORD     ?                             ;ITEM_xxx
  dUnused       DWORD     3 dup(?)
MAZEITEM ends

MAZEDOOR struc
  sdX           SDWORD    ?
  sdZ           SDWORD    ?
  dAlongX       DWORD     ?                             ;TRUE: slides to the east, else to the north
  dLockType     DWORD     ?                             ;LOCK_xxx
  dLocked       DWORD     ?                             ;TRUE: still locked
  dState        DWORD     ?                             ;DOOR_xxx
  r4Open        REAL4     ?                             ;0 = closed, 1 = open
  r4Timer       REAL4     ?                             ;Time until it closes [s]
MAZEDOOR ends

;Start of a robot
MAZESPAWN struc
  r4X           REAL4     ?
  r4Z           REAL4     ?
  dType         DWORD     ?                             ;ROBOT_xxx
MAZESPAWN ends

;Side of a door: first corner, direction of u
MAZEDOORSIDE struc
  r4X           REAL4     ?
  r4Z           REAL4     ?
  r4DirX        REAL4     ?
  r4DirZ        REAL4     ?
  r4Width       REAL4     ?
MAZEDOORSIDE ends

;Range of view between two directions, relative to the eye
MAZEWEDGE struc
  r4Lx          REAL4     ?
  r4Lz          REAL4     ?
  r4Rx          REAL4     ?
  r4Rz          REAL4     ?
MAZEWEDGE ends

;Way to a neighbour cell. Ends of the common side: left and right, seen from the cell
MAZEWAY struc
  sdStepX       SDWORD    ?
  sdStepZ       SDWORD    ?
  sdLeftX       SDWORD    ?
  sdLeftZ       SDWORD    ?
  sdRightX      SDWORD    ?
  sdRightZ      SDWORD    ?
MAZEWAY ends

Object MazeLevel, MazeLevelID, Primer
  VirtualMethod   CanWalk,          SDWORD, SDWORD, SDWORD, SDWORD, POINTER
  RedefineMethod  Done
  VirtualMethod   DoorAt,           SDWORD, SDWORD
  VirtualMethod   DrawDoors,        $ObjPtr(D3RasterCamera)
  VirtualMethod   DrawView,         $ObjPtr(D3RasterCamera), POINTER, POINTER
  RedefineMethod  Init,             POINTER
  VirtualMethod   IsSolid,          SDWORD, SDWORD
  VirtualMethod   LoadText,         POINTER, DWORD
  VirtualMethod   PushOut,          POINTER, POINTER, POINTER, REAL4
  VirtualMethod   Restart
  VirtualMethod   SetDoorState,     POINTER, DWORD
  StaticMethod    LoadLayers,       POINTER, DWORD
  StaticMethod    MakeFaces

  DefineVariable  pCells,           POINTER,    NULL    ;-> MAZECELL[MAZE_MAX_SIZE*MAZE_MAX_SIZE]
  DefineVariable  pFaces,           POINTER,    NULL    ;-> MAZEFACE array
  DefineVariable  dFaceCount,       DWORD,      0
  DefineVariable  dDoorFaces,       DWORD,      0       ;Number of the first face of the doors, 3 per door
  DefineVariable  pCellLight,       POINTER,    NULL    ;Indirect light, 8 REAL4 per cell, see MazeBounce
  DefineVariable  r4Flicker,        REAL4,      1.0     ;Brightness of the flickering lamps
  DefineVariable  r4Head,           REAL4,      1.0     ;Light of the player
  DefineVariable  Eye,              D3Vector,   {}
  DefineVariable  dGlowCount,       DWORD,      0
  DefineVariable  dCasterCount,     DWORD,      0
  DefineVariable  dCols,            DWORD,      0       ;Size of the level
  DefineVariable  dRows,            DWORD,      0
  DefineVariable  dLampCount,       DWORD,      0
  DefineVariable  dItemCount,       DWORD,      0
  DefineVariable  dItemBase,        DWORD,      0       ;Items of the text, the others were dropped
  DefineVariable  dDoorCount,       DWORD,      0
  DefineVariable  dRobotCount,      DWORD,      0
  DefineVariable  dCrystals,        DWORD,      0
  DefineVariable  dCrystalsTaken,   DWORD,      0
  DefineVariable  dSecrets,         DWORD,      0
  DefineVariable  dSecretsFound,    DWORD,      0
  DefineVariable  dPicture,         DWORD,      0       ;Number of the current picture
  DefineVariable  r4StartX,         REAL4,      1.5
  DefineVariable  r4StartZ,         REAL4,      1.5
  DefineVariable  r4StartYaw,       REAL4,      0.0
  DefineVariable  dCheck,           DWORD,      0       ;Check sum of the text
  DefineVariable  pTextures,        POINTER,    TEX_COUNT dup(NULL)
  DefineVariable  Lamps,            MAZELAMP,   MAZE_MAX_LAMPS dup({})
  DefineVariable  Items,            MAZEITEM,   MAZE_MAX_ITEMS dup({})
  DefineVariable  Doors,            MAZEDOOR,   MAZE_MAX_DOORS dup({})
  DefineVariable  Spawns,           MAZESPAWN,  MAZE_MAX_ROBOTS dup({})
  DefineVariable  Glows,            MAZEGLOW,   MAZE_MAX_GLOWS dup({})
  DefineVariable  Casters,          MAZECASTER, MAZE_MAX_CASTERS dup({})
ObjectEnd


.const
;                          P0             U              V              N
MazeSides       MAZESIDE  {{0.0,1.0,1.0}, { 1.0,0.0,0.0}, {0.0,-1.0,0.0}, {0.0,0.0,-1.0}} ;North wall
                MAZESIDE  {{1.0,1.0,1.0}, { 0.0,0.0,-1.0},{0.0,-1.0,0.0}, {-1.0,0.0,0.0}} ;East wall
                MAZESIDE  {{1.0,1.0,0.0}, {-1.0,0.0,0.0}, {0.0,-1.0,0.0}, {0.0,0.0,1.0}}  ;South wall
                MAZESIDE  {{0.0,1.0,0.0}, { 0.0,0.0,1.0}, {0.0,-1.0,0.0}, {1.0,0.0,0.0}}  ;West wall
                MAZESIDE  {{0.0,0.0,1.0}, { 1.0,0.0,0.0}, {0.0,0.0,-1.0}, {0.0,1.0,0.0}}  ;Floor
                MAZESIDE  {{0.0,1.0,0.0}, { 1.0,0.0,0.0}, {0.0,0.0,1.0},  {0.0,-1.0,0.0}} ;Ceiling

MazeWays        MAZEWAY   { 0, 1,  0, 1,  1, 1}         ;North
                MAZEWAY   { 1, 0,  1, 1,  1, 0}         ;East
                MAZEWAY   { 0,-1,  1, 0,  0, 0}         ;South
                MAZEWAY   {-1, 0,  0, 0,  0, 1}         ;West

;Doors: 3 sides if they slide to the east, 3 sides if they slide to the north. The same for secret walls
;                         X     Z     DirX  DirZ  Width
MazeDoorSides   MAZEDOORSIDE {0.0,  0.44, 1.0,  0.0,  1.0}   ;South side
                MAZEDOORSIDE {1.0,  0.56,-1.0,  0.0,  1.0}   ;North side
                MAZEDOORSIDE {0.0,  0.56, 0.0, -1.0,  0.12}   ;Edge
                MAZEDOORSIDE {0.44, 1.0,  0.0, -1.0,  1.0}   ;West side
                MAZEDOORSIDE {0.56, 0.0,  0.0,  1.0,  1.0}   ;East side
                MAZEDOORSIDE {0.44, 0.0,  1.0,  0.0,  0.12}   ;Edge
                MAZEDOORSIDE {0.0,  0.01, 1.0,  0.0,  1.0}   ;Secret walls. Not in the same
                MAZEDOORSIDE {1.0,  0.99,-1.0,  0.0,  1.0}   ;plane as the walls next to them
                MAZEDOORSIDE {0.0,  0.99, 0.0, -1.0,  0.98}
                MAZEDOORSIDE {0.01, 1.0,  0.0, -1.0,  1.0}
                MAZEDOORSIDE {0.99, 0.0,  0.0,  1.0,  1.0}
                MAZEDOORSIDE {0.01, 0.0,  1.0,  0.0,  0.98}

r4MzOne         REAL4     1.0
r4MzExitGlow    REAL4     330.0                         ;Brighter than normal (256), so that the exit is found
r4MzDoorGone    REAL4     0.99
r4MzZero        REAL4     0.0
r4MzHalf        REAL4     0.5
r4MzQuarter     REAL4     0.25
r4MzTiny        REAL4     1.0e-6                        ;Protects from a division by zero
r4MzHuge        REAL4     1.0e30
r4MzLampGap     REAL4     0.06                          ;Lamp below the ceiling
r4MzEighth      REAL4     0.125
r4MzFour        REAL4     4.0
r4MzClimb       REAL4     0.3                           ;Bodies climb so much
r4MzTouch       REAL4     0.01
r4MzShrink      REAL4     0.01                          ;Start of a shadow ray: part of the distance
r4MzRange2      REAL4     49.0                          ;Range of a lamp, squared
r4MzRangeInv    REAL4     0.0204082
r4MzPower       REAL4     430.0                         ;Brightness beside the lamp
r4MzFade0       REAL4     0.70
r4MzFade2       REAL4     0.45
r4MzWrap        REAL4     0.20                          ;Light of a face seen from the side
r4MzWrapInv     REAL4     0.80
r4MzGlow        REAL4     470.0                         ;Glass of a lamp
r4MzNear        REAL4     0.02                          ;Distances of the corner darkening
r4MzFar         REAL4     0.27
r4MzLift        REAL4     0.04
r4MzDarkNear    REAL4     0.70
r4MzDarkFar     REAL4     0.90
r4MzAbsMask     DWORD     7FFFFFFFh                     ;Everything but the sign
r4MzAmbient     REAL4     34.0, 30.0, 29.0              ;Blue, green, red
r4MzColor1      REAL4     0.72, 0.90, 1.0               ;Steady lamp
r4MzColor2      REAL4     0.42, 0.72, 1.0               ;Flickering lamp
r4MzSpots       REAL4     -0.17, -0.17,  0.17, -0.17,  -0.17, 0.17,  0.17, 0.17

;Point of a side in the middle of a quarter, in eighths: x = X0 + Xq*(2*quarter + 1), z the same way
MazeEdges       SDWORD    0, 1, 8, 0                    ;North: X0, Xq, Z0, Zq
                SDWORD    8, 0, 8,-1                    ;East
                SDWORD    8,-1, 0, 0                    ;South
                SDWORD    0, 0, 0, 1                    ;West

.data?
align 4
MazeIndices     WORD      3*MAZE_FACE_TRIS dup(?)       ;The same for all faces

.code

;Maze3D_Light.inc
MazeBounce proto :POINTER
MazeMakeFine proto
MazeBounceFace proto :POINTER, :POINTER, :POINTER
MazeDrawFace proto :POINTER, :POINTER, :POINTER, :REAL4, :REAL4

; --------------------------------------------------------------------------------------------------
; Macro:      MazeCellOf
; Purpose:    Get the POINTER to a cell. The coordinates are not checked.
; Arguments:  Arg1: Register that gets the POINTER.
;             Arg2-3: X and Z, 32 bit registers or memory.
;             Arg4: Register with the instance POINTER.

MazeCellOf macro Reg:req, CoordX:req, CoordZ:req, Inst:req
  mov $SubReg(Reg, 4), CoordZ
  shl $SubReg(Reg, 4), 6                                ;;MAZE_MAX_SIZE = 64
  add $SubReg(Reg, 4), CoordX
  shl $SubReg(Reg, 4), 4                                ;;sizeof MAZECELL = 16
  add Reg, [Inst].$Obj(MazeLevel).pCells
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  MazeCellFloor
; Purpose:    Get the height of the floor at a point of a cell.
; Arguments:  Arg1: -> MAZECELL.
;             Arg2: X in the cell, 0..1.
;             Arg3: Z in the cell, 0..1.
;             Arg4: TRUE = with the steps of the stairs, FALSE = stairs are a slope.
; Return:     xmm0 = Height.
; Note:       Changes eax, xcx and xmm1.

MazeCellFloor proc pCell:POINTER, r4Fx:REAL4, r4Fz:REAL4, bSteps:DWORD
  mov xcx, pCell
  movzx eax, [xcx].MAZECELL.bFloor
  cvtsi2ss xmm0, eax
  mulss xmm0, r4MzHalf
  movzx eax, [xcx].MAZECELL.bStair
  .if eax != 0
    movss xmm1, r4Fx
    test eax, 1                                         ;1 = north, 2 = east, 3 = south, 4 = west
    .if !ZERO?
      movss xmm1, r4Fz
    .endif
    .if eax >= 3
      movss r4Fx, xmm1
      movss xmm1, r4MzOne
      subss xmm1, r4Fx
    .endif
    .if bSteps != FALSE
      mulss xmm1, r4MzFour
      cvttss2si eax, xmm1
      .if eax > 3
        mov eax, 3
      .endif
      inc eax
      cvtsi2ss xmm1, eax
      mulss xmm1, r4MzEighth
    .else
      mulss xmm1, r4MzHalf
    .endif
    addss xmm0, xmm1
  .endif
  ret
MazeCellFloor endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MazeFloorAt
; Purpose:    Get the height of the floor below a point of the level.
; Arguments:  Arg1: -> MazeLevel.
;             Arg2: -> Point, 3 x REAL4. Y is not used.
;             Arg3: TRUE = with the steps of the stairs, FALSE = stairs are a slope.
; Return:     xmm0 = Height.

MazeFloorAt proc uses xbx, pLevel:POINTER, pPoint:POINTER, bSteps:DWORD
  local r4Fx:REAL4, r4Fz:REAL4

  mov xdx, pPoint
  cvttss2si ecx, REAL4 ptr [xdx]
  cvttss2si eax, REAL4 ptr [xdx + 8]
  movss xmm0, REAL4 ptr [xdx]
  movss xmm1, REAL4 ptr [xdx + 8]
  cvtsi2ss xmm2, ecx
  cvtsi2ss xmm3, eax
  subss xmm0, xmm2
  subss xmm1, xmm3
  movss r4Fx, xmm0
  movss r4Fz, xmm1
  shl eax, 6                                            ;64 = MAZE_MAX_SIZE
  add eax, ecx
  shl eax, 4
  mov xbx, pLevel
  mov xbx, [xbx].$Obj(MazeLevel).pCells
  add xbx, xax
  invoke MazeCellFloor, xbx, r4Fx, r4Fz, bSteps
  ret
MazeFloorAt endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MazeSolidAt
; Purpose:    Check if a point lies in a wall.
; Arguments:  Arg1: -> MazeLevel.
;             Arg2: -> Point, 3 x REAL4.
; Return:     eax = TRUE or FALSE. Below the floor and above the ceiling: TRUE.

MazeSolidAt proc uses xbx xdi, pLevel:POINTER, pPoint:POINTER
  mov xdi, pPoint
  cvttss2si ecx, REAL4 ptr [xdi]
  cvttss2si eax, REAL4 ptr [xdi + 8]
  shl eax, 6                                            ;64 = MAZE_MAX_SIZE
  add eax, ecx
  shl eax, 4
  mov xbx, pLevel
  mov xbx, [xbx].$Obj(MazeLevel).pCells
  add xbx, xax
  .if [xbx].MAZECELL.bSolid != 0
    mov eax, TRUE
    ret
  .endif
  movzx eax, [xbx].MAZECELL.bCeiling
  cvtsi2ss xmm0, eax
  mulss xmm0, r4MzHalf
  comiss xmm0, REAL4 ptr [xdi + 4]
  .if CARRY?
    mov eax, TRUE
    ret
  .endif
  invoke MazeFloorAt, pLevel, xdi, TRUE
  xor ecx, ecx
  comiss xmm0, REAL4 ptr [xdi + 4]
  seta cl
  mov eax, ecx
  ret
MazeSolidAt endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MazeShotStops
; Purpose:    Check if a shot ends at a point: wall, floor, ceiling or shut door.
; Arguments:  Arg1: -> MazeLevel.
;             Arg2: -> Point, 3 x REAL4.
; Return:     eax = TRUE or FALSE.

MazeShotStops proc uses xbx xdi, pLevel:POINTER, pPoint:POINTER
  local sdX:SDWORD, sdZ:SDWORD

  mov xdi, pPoint
  invoke MazeSolidAt, pLevel, xdi
  .if eax == FALSE
    cvttss2si eax, REAL4 ptr [xdi]
    mov sdX, eax
    cvttss2si eax, REAL4 ptr [xdi + 8]
    mov sdZ, eax
    mov xbx, pLevel
    MazeCellOf xax, sdX, sdZ, xbx
    movzx eax, [xax].MAZECELL.bShut
    and eax, SHUT_BODY
    .if eax != 0
      OCall xbx::MazeLevel.DoorAt, sdX, sdZ
      .if xax != NULL
        mov xbx, xax
        mov eax, TRUE
        .if [xbx].MAZEDOOR.dLockType < LOCK_SECRET      ;A thin door in the middle of the cell
          mov xcx, xdi
          .if [xbx].MAZEDOOR.dAlongX != FALSE
            add xcx, 8
          .endif
          movss xmm0, REAL4 ptr [xcx]
          cvttss2si edx, xmm0
          cvtsi2ss xmm1, edx
          subss xmm0, xmm1
          xor eax, eax
          comiss xmm0, $CReal4(0.44)
          .if !CARRY?
            comiss xmm0, $CReal4(0.56)
            .if CARRY?
              inc eax
            .endif
          .endif
        .endif
      .endif
    .endif
  .endif
  ret
MazeShotStops endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MazeRayFits
; Purpose:    Check if a ray is between floor and ceiling of a cell.
; Arguments:  Arg1: -> MAZECELL.
;             Arg2: X of the cell.
;             Arg3: Z of the cell.
;             Arg4: -> First point of the ray, 3 x REAL4.
;             Arg5: -> Second point of the ray, 3 x REAL4.
;             Arg6: Place on the ray, 0..1.
; Return:     eax = TRUE or FALSE.

MazeRayFits proc uses xbx, pCell:POINTER, sdX:SDWORD, sdZ:SDWORD, pFrom:POINTER, pTo:POINTER, r4Place:REAL4
  local r4Point[3]:REAL4

  mov xax, pFrom
  mov xdx, pTo
  lea xbx, r4Point
  xor ecx, ecx
  .while ecx < 3
    movss xmm0, REAL4 ptr [xdx + 4*xcx]
    subss xmm0, REAL4 ptr [xax + 4*xcx]
    mulss xmm0, r4Place
    addss xmm0, REAL4 ptr [xax + 4*xcx]
    movss REAL4 ptr [xbx + 4*xcx], xmm0
    inc ecx
  .endw
  cvtsi2ss xmm2, sdX
  cvtsi2ss xmm3, sdZ
  xorps xmm4, xmm4
  movss xmm0, r4Point[0]
  movss xmm1, r4Point[8]
  subss xmm0, xmm2
  subss xmm1, xmm3
  maxss xmm0, xmm4
  maxss xmm1, xmm4
  minss xmm0, r4MzOne
  minss xmm1, r4MzOne
  movss r4Point[0], xmm0
  movss r4Point[8], xmm1
  invoke MazeCellFloor, pCell, r4Point[0], r4Point[8], FALSE
  subss xmm0, r4MzTouch
  comiss xmm0, r4Point[4]
  .if !CARRY?
    xor eax, eax
    ret
  .endif
  mov xcx, pCell
  movzx eax, [xcx].MAZECELL.bCeiling
  cvtsi2ss xmm0, eax
  mulss xmm0, r4MzHalf
  addss xmm0, r4MzTouch
  xor eax, eax
  comiss xmm0, r4Point[4]
  seta al
  ret
MazeRayFits endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MazeRayOpen
; Purpose:    Check if there is no wall, floor, ceiling or shut door between two points.
; Arguments:  Arg1: -> MazeLevel.
;             Arg2: -> First point, 3 x REAL4.
;             Arg3: -> Second point, 3 x REAL4.
; Return:     eax = TRUE or FALSE.
; Note:       Goes from cell to cell. t = 0 at the first and 1 at the second point.

MazeRayOpen proc uses xbx xdi xsi, pLevel:POINTER, pFrom:POINTER, pTo:POINTER
  local r4NextX:REAL4, r4NextZ:REAL4, r4PerX:REAL4, r4PerZ:REAL4, sdStepX:SDWORD, sdStepZ:SDWORD
  local bLow:DWORD, r4Enter:REAL4, r4Leave:REAL4, pCell:POINTER

  mov xsi, pFrom
  mov xdi, pTo

  ;Between 0 and 1 most cells need no further check
  movss xmm0, REAL4 ptr [xsi + 4]
  movss xmm1, REAL4 ptr [xdi + 4]
  movss xmm2, xmm0
  minss xmm0, xmm1
  maxss xmm2, xmm1
  xor ecx, ecx
  xorps xmm3, xmm3
  comiss xmm0, xmm3
  .if !CARRY?
    comiss xmm2, r4MzOne
    .if CARRY?
      inc ecx
    .endif
  .endif
  mov bLow, ecx
  m2z r4Enter

  MazeRayAxis macro Ofs:req, Reg:req, Axis:req
    cvttss2si Reg, REAL4 ptr [xsi + Ofs]
    movss xmm0, REAL4 ptr [xdi + Ofs]
    subss xmm0, REAL4 ptr [xsi + Ofs]
    movss xmm1, xmm0
    movss xmm2, r4MzAbsMask
    andps xmm1, xmm2                                    ;;xmm1 = |distance|
    m2m r4Next&Axis, r4MzHuge, eax
    m2m r4Per&Axis, r4MzHuge, eax
    mov sdStep&Axis, 0
    comiss xmm1, r4MzTiny
    .if !CARRY?
      movss xmm2, r4MzOne
      divss xmm2, xmm1
      movss r4Per&Axis, xmm2
      cvtsi2ss xmm3, Reg
      movss xmm4, REAL4 ptr [xsi + Ofs]
      subss xmm4, xmm3                                  ;;Position in the cell, 0..1
      mov sdStep&Axis, -1
      xorps xmm5, xmm5
      comiss xmm0, xmm5
      .if !CARRY?
        mov sdStep&Axis, 1
        movss xmm3, r4MzOne
        subss xmm3, xmm4
        movss xmm4, xmm3
      .endif
      mulss xmm4, xmm2
      movss r4Next&Axis, xmm4
    .endif
  endm

  MazeRayAxis 0, ebx, X
  MazeRayAxis 8, ecx, Z
  mov edi, ecx                                          ;ebx = x, edi = z
  mov xsi, pLevel
  MazeCellOf xax, ebx, edi, xsi
  mov pCell, xax
  .while TRUE
    movss xmm0, r4NextX
    minss xmm0, r4NextZ
    minss xmm0, r4MzOne
    movss r4Leave, xmm0
    mov xcx, pCell
    mov eax, DWORD ptr [xcx].MAZECELL.bFaces            ;bFloor = 0, bCeiling = 2, bStair = 0 ?
    and eax, 0FFFFFF00h                                 ;Without bFaces
    .if bLow == FALSE || eax != 00020000h               ;Floor 0, ceiling 2, no stair
      invoke MazeRayFits, pCell, ebx, edi, pFrom, pTo, r4Enter
      .if eax != FALSE
        invoke MazeRayFits, pCell, ebx, edi, pFrom, pTo, r4Leave
      .endif
      .if eax == FALSE
        ret
      .endif
    .endif
    m2m r4Enter, r4Leave, eax
    movss xmm0, r4NextX
    comiss xmm0, r4NextZ
    .if CARRY?
      comiss xmm0, r4MzOne
      .break .if !CARRY?
      addss xmm0, r4PerX
      movss r4NextX, xmm0
      add ebx, sdStepX
    .else
      movss xmm0, r4NextZ
      comiss xmm0, r4MzOne
      .break .if !CARRY?
      addss xmm0, r4PerZ
      movss r4NextZ, xmm0
      add edi, sdStepZ
    .endif
    MazeCellOf xax, ebx, edi, xsi
    mov pCell, xax
    movzx ecx, [xax].MAZECELL.bShut
    and ecx, SHUT_BODY
    or cl, [xax].MAZECELL.bSolid
    .if ecx != 0
      xor eax, eax
      ret
    .endif
  .endw
  mov eax, TRUE
  ret
MazeRayOpen endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MazeDarkness
; Purpose:    Calculate how much the corners next to a vertex keep the light away.
; Arguments:  Arg1: -> MazeLevel.
;             Arg2: -> MAZESIDE.
;             Arg3: -> Vertex position.
;             Arg4: -> Result (REAL4), 0..1.
; Return:     Nothing.

MazeDarkness proc uses xbx xdi xsi, pLevel:POINTER, pSide:POINTER, pPosition:POINTER, pResult:POINTER
  local r4Point[3]:REAL4, dStep:DWORD, r4Length:REAL4

  mov xdi, pResult
  mov REAL4 ptr [xdi], 3F800000h                        ;1.0 = nothing was hit
  mov dStep, 0
  .while dStep < 8                                      ;Bit 0: near/far, bit 1: sign, bit 2: U or V
    m2m r4Length, r4MzNear, eax
    test dStep, 1
    .if !ZERO?
      m2m r4Length, r4MzFar, eax
    .endif
    test dStep, 2
    .if !ZERO?
      xor DWORD ptr r4Length, 80000000h                 ;Changes the sign
    .endif
    mov xsi, pSide
    lea xbx, [xsi].MAZESIDE.r4DirU
    test dStep, 4
    .if !ZERO?
      lea xbx, [xsi].MAZESIDE.r4DirV
    .endif
    mov xdx, pPosition
    lea xax, r4Point
    xor ecx, ecx
    .while ecx < 3
      movss xmm0, REAL4 ptr [xbx + 4*xcx]
      mulss xmm0, r4Length
      movss xmm1, [xsi + 4*xcx].MAZESIDE.r4Norm
      mulss xmm1, r4MzLift
      addss xmm0, xmm1
      addss xmm0, REAL4 ptr [xdx + 4*xcx]
      movss REAL4 ptr [xax + 4*xcx], xmm0
      inc ecx
    .endw
    invoke MazeSolidAt, pLevel, addr r4Point
    .if eax != FALSE
      movss xmm0, REAL4 ptr [xdi]
      test dStep, 1
      .if ZERO?
        mulss xmm0, r4MzDarkNear
      .else
        mulss xmm0, r4MzDarkFar
      .endif
      movss REAL4 ptr [xdi], xmm0
    .endif
    inc dStep
  .endw
  ret
MazeDarkness endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MazeLightVertex
; Purpose:    Calculate the light of a vertex.
; Arguments:  Arg1: -> MazeLevel.
;             Arg2: -> MAZESIDE.
;             Arg3: -> D3TEXVERTEX. Position and texture coordinates are already set.
; Return:     Nothing.

MazeLightVertex proc uses xbx xdi xsi, pLevel:POINTER, pSide:POINTER, pVertex:POINTER
  local r4Dark:REAL4, r4Dx:REAL4, r4Dy:REAL4, r4Dz:REAL4, r4Dist2:REAL4, r4Amount:REAL4
  local r4Start[3]:REAL4, r4End[3]:REAL4, dLamps:DWORD, dSpot:DWORD, dOpen:DWORD

  mov xdi, pVertex
  invoke MazeDarkness, pLevel, pSide, xdi, addr r4Dark
  xor eax, eax
  mov [xdi].D3TEXVERTEX.r4B2, eax
  mov [xdi].D3TEXVERTEX.r4G2, eax
  mov [xdi].D3TEXVERTEX.r4R2, eax
  m2m [xdi].D3TEXVERTEX.r4Unused, r4Dark, eax           ;For MazeBounceFace
  m2m [xdi].D3TEXVERTEX.r4B1, r4MzAmbient[0], eax
  m2m [xdi].D3TEXVERTEX.r4G1, r4MzAmbient[4], eax
  m2m [xdi].D3TEXVERTEX.r4R1, r4MzAmbient[8], eax

  mov xax, pLevel
  m2m dLamps, [xax].$Obj(MazeLevel).dLampCount, ecx
  lea xsi, [xax].$Obj(MazeLevel).Lamps
  .while dLamps != 0
    movss xmm0, [xsi].MAZELAMP.r4X
    movss xmm1, [xsi].MAZELAMP.r4Y
    movss xmm2, [xsi].MAZELAMP.r4Z
    subss xmm0, [xdi].D3TEXVERTEX.r4X
    subss xmm1, [xdi].D3TEXVERTEX.r4Y
    subss xmm2, [xdi].D3TEXVERTEX.r4Z
    movss r4Dx, xmm0
    movss r4Dy, xmm1
    movss r4Dz, xmm2
    mov xbx, pSide
    movss xmm3, xmm0                                    ;Distance^2
    movss xmm4, xmm1
    movss xmm5, xmm2
    mulss xmm3, xmm3
    mulss xmm4, xmm4
    mulss xmm5, xmm5
    addss xmm3, xmm4
    addss xmm3, xmm5
    movss r4Dist2, xmm3
    comiss xmm3, r4MzRange2
    .if CARRY?
      ;Angle between face and lamp
      mulss xmm0, [xbx].MAZESIDE.r4Norm[0]
      mulss xmm1, [xbx].MAZESIDE.r4Norm[4]
      mulss xmm2, [xbx].MAZESIDE.r4Norm[8]
      addss xmm0, xmm1
      addss xmm0, xmm2
      sqrtss xmm3, xmm3
      divss xmm0, xmm3
      xorps xmm1, xmm1
      .if [xbx].MAZESIDE.dFree != FALSE                 ;No light from behind
        comiss xmm0, xmm1
        jbe @@NextLamp
      .endif
      maxss xmm0, xmm1
      mulss xmm0, r4MzWrapInv
      addss xmm0, r4MzWrap
      mulss xmm0, r4MzPower
      ;Distance: Power*(1 - d^2/Range^2)^2/(Fade0 + Fade2*d^2)
      movss xmm1, r4Dist2
      mulss xmm1, r4MzRangeInv
      movss xmm2, r4MzOne
      subss xmm2, xmm1
      mulss xmm2, xmm2
      mulss xmm0, xmm2
      movss xmm1, r4Dist2
      mulss xmm1, r4MzFade2
      addss xmm1, r4MzFade0
      divss xmm0, xmm1
      mulss xmm0, r4Dark
      mulss xmm0, r4MzQuarter                           ;4 points of the lamp
      movss r4Amount, xmm0

      ;Shadow: rays from 4 points of the lamp
      movss xmm0, r4Dx
      movss xmm1, r4Dz
      mulss xmm0, r4MzShrink
      mulss xmm1, r4MzShrink
      addss xmm0, [xdi].D3TEXVERTEX.r4X
      addss xmm1, [xdi].D3TEXVERTEX.r4Z
      movss r4End[0], xmm0
      movss r4End[8], xmm1
      movss xmm0, r4Dy
      mulss xmm0, r4MzShrink
      addss xmm0, [xdi].D3TEXVERTEX.r4Y
      movss r4End[4], xmm0
      m2m r4Start[4], [xsi].MAZELAMP.r4Y, eax
      mov dSpot, 0
      mov dOpen, 0
      .while dSpot < 4
        mov eax, dSpot
        lea xcx, r4MzSpots
        movss xmm0, REAL4 ptr [xcx + 8*xax]
        movss xmm1, REAL4 ptr [xcx + 8*xax + 4]
        addss xmm0, [xsi].MAZELAMP.r4X
        addss xmm1, [xsi].MAZELAMP.r4Z
        movss r4Start[0], xmm0
        movss r4Start[8], xmm1
        invoke MazeRayOpen, pLevel, addr r4Start, addr r4End
        add dOpen, eax
        inc dSpot
      .endw
      cvtsi2ss xmm0, dOpen
      mulss xmm0, r4Amount
      lea xbx, r4MzColor1
      lea xax, [xdi].D3TEXVERTEX.r4B1
      .if [xsi].MAZELAMP.dType == 2
        lea xbx, r4MzColor2
        lea xax, [xdi].D3TEXVERTEX.r4B2
      .endif
      xor ecx, ecx
      .while ecx < 3
        movss xmm1, REAL4 ptr [xbx + 4*xcx]
        mulss xmm1, xmm0
        addss xmm1, REAL4 ptr [xax + 4*xcx]
        movss REAL4 ptr [xax + 4*xcx], xmm1
        inc ecx
      .endw
    .endif
@@NextLamp:
    add xsi, sizeof MAZELAMP
    dec dLamps
  .endw
  ret
MazeLightVertex endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MazeTexturePlace
; Purpose:    Set the texture coordinates of a face to its place in the level. So the textures go on from
;             face to face. They are repeated after 2 cells.
; Arguments:  Arg1: -> MAZESIDE.
; Return:     Nothing.

MazeTexturePlace proc uses xbx, pSide:POINTER
  mov xbx, pSide
  for Item, <U, V>
    movss xmm0, [xbx].MAZESIDE.r4P0[0]
    mulss xmm0, [xbx].MAZESIDE.r4Dir&Item[0]
    movss xmm1, [xbx].MAZESIDE.r4P0[4]
    mulss xmm1, [xbx].MAZESIDE.r4Dir&Item[4]
    addss xmm0, xmm1
    movss xmm1, [xbx].MAZESIDE.r4P0[8]
    mulss xmm1, [xbx].MAZESIDE.r4Dir&Item[8]
    addss xmm0, xmm1
    addss xmm0, $CReal4(128.0)                          ;;Larger than MAZE_MAX_SIZE and even: positive
    mulss xmm0, r4MzHalf
    movss xmm2, xmm0
    addss xmm2, $CReal4(0.0001)                         ;;Tolerance
    cvttss2si eax, xmm2
    cvtsi2ss xmm1, eax
    subss xmm0, xmm1
    movss [xbx].MAZESIDE.r4&Item&0, xmm0
  endm
  ;Walls: the lines of the plan begin with different halves of the picture
  movss xmm0, [xbx].MAZESIDE.r4Norm[4]
  mulss xmm0, xmm0
  comiss xmm0, r4MzHalf
  .if CARRY?
    movss xmm0, [xbx].MAZESIDE.r4P0[0]
    mulss xmm0, [xbx].MAZESIDE.r4Norm[0]
    movss xmm1, [xbx].MAZESIDE.r4P0[8]
    mulss xmm1, [xbx].MAZESIDE.r4Norm[8]
    addss xmm0, xmm1
    cvtss2si eax, xmm0
    imul eax, eax, 5                                    ;Pattern of the halves: 0 1 1 0 ...
    shr eax, 1
    and eax, 1
    cvtsi2ss xmm0, eax
    mulss xmm0, r4MzHalf
    addss xmm0, [xbx].MAZESIDE.r4V0
    movss [xbx].MAZESIDE.r4V0, xmm0
  .endif
  ret
MazeTexturePlace endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MazeMakeFace
; Purpose:    Add a face to the level. It is only counted, as long as there is no memory for the faces.
; Arguments:  Arg1: -> MazeLevel.
;             Arg2: -> MAZECELL that shows the face.
;             Arg3: -> MAZESIDE with the position in the level.
;             Arg4: Texture.
; Return:     Nothing.

MazeMakeFace proc uses xbx xdi xsi, pLevel:POINTER, pCell:POINTER, pSide:POINTER, dTexNumber:DWORD
  local dColumn:DWORD, dLine:DWORD, r4Scale:REAL4

  mov xsi, pSide
  mov xbx, pLevel
  mov edi, [xbx].$Obj(MazeLevel).dFaceCount
  inc [xbx].$Obj(MazeLevel).dFaceCount
  .if [xbx].$Obj(MazeLevel).pFaces == NULL
    ret
  .endif
  imul edi, edi, sizeof MAZEFACE
  add xdi, [xbx].$Obj(MazeLevel).pFaces
  m2m [xdi].MAZEFACE.dTex, dTexNumber, eax

  movss xmm0, [xsi].MAZESIDE.r4P0[0]
  movss xmm1, [xsi].MAZESIDE.r4P0[8]
  movss xmm2, [xsi].MAZESIDE.r4P0[4]
  mulss xmm0, [xsi].MAZESIDE.r4Norm[0]
  mulss xmm1, [xsi].MAZESIDE.r4Norm[8]
  mulss xmm2, [xsi].MAZESIDE.r4Norm[4]
  addss xmm0, xmm1
  addss xmm0, xmm2
  movss [xdi].MAZEFACE.r4Dist, xmm0
  m2m [xdi].MAZEFACE.r4Nx, [xsi].MAZESIDE.r4Norm[0], eax
  m2m [xdi].MAZEFACE.r4Ny, [xsi].MAZESIDE.r4Norm[4], eax
  m2m [xdi].MAZEFACE.r4Nz, [xsi].MAZESIDE.r4Norm[8], eax

  m2m r4Scale, r4MzOne, eax
  .if dTexNumber < TEX_LAMP                             ;Walls, floors and ceilings: 2 x 2 cells per picture
    m2m r4Scale, r4MzHalf, eax
    invoke MazeTexturePlace, xsi
  .endif
  lea xdi, [xdi].MAZEFACE.Verts
  mov dLine, 0
  .while dLine < 5                                      ;5 x 5 points
    mov dColumn, 0
    .while dColumn < 5
      cvtsi2ss xmm0, dColumn
      cvtsi2ss xmm1, dLine
      mulss xmm0, r4MzQuarter                           ;Exact values
      mulss xmm1, r4MzQuarter
      mulss xmm0, [xsi].MAZESIDE.r4LenU
      mulss xmm1, [xsi].MAZESIDE.r4LenV
      movss xmm2, xmm0
      movss xmm3, xmm1
      mulss xmm2, r4Scale
      mulss xmm3, r4Scale
      addss xmm2, [xsi].MAZESIDE.r4U0
      addss xmm3, [xsi].MAZESIDE.r4V0
      movss [xdi].D3TEXVERTEX.r4U, xmm2
      movss [xdi].D3TEXVERTEX.r4V, xmm3
      xor ecx, ecx
      .while ecx < 3
        movss xmm2, [xsi + 4*xcx].MAZESIDE.r4DirU
        movss xmm3, [xsi + 4*xcx].MAZESIDE.r4DirV
        mulss xmm2, xmm0
        mulss xmm3, xmm1
        addss xmm2, xmm3
        addss xmm2, [xsi + 4*xcx].MAZESIDE.r4P0
        movss [xdi + 4*xcx].D3TEXVERTEX.r4X, xmm2
        inc ecx
      .endw
      invoke MazeLightVertex, pLevel, pSide, xdi

      ;The glass of a lamp covers the 2 x 2 squares in the middle
      .if dTexNumber == TEX_LAMP && dColumn > 0 && dColumn < 4 && dLine > 0 && dLine < 4
        mov xcx, pCell
        lea xax, [xdi].D3TEXVERTEX.r4B1
        lea xdx, r4MzColor1
        .if [xcx].MAZECELL.bLampType == 2
          lea xax, [xdi].D3TEXVERTEX.r4B2
          lea xdx, r4MzColor2
        .endif
        xor ecx, ecx
        .while ecx < 3
          movss xmm0, REAL4 ptr [xdx + 4*xcx]
          mulss xmm0, r4MzGlow
          movss REAL4 ptr [xax + 4*xcx], xmm0
          inc ecx
        .endw
      .elseif dTexNumber == TEX_EXIT
        movss xmm0, r4MzExitGlow
        movss [xdi].D3TEXVERTEX.r4B1, xmm0
        movss [xdi].D3TEXVERTEX.r4G1, xmm0
        movss [xdi].D3TEXVERTEX.r4R1, xmm0
      .endif
      add xdi, sizeof D3TEXVERTEX
      inc dColumn
    .endw
    inc dLine
  .endw
  ret
MazeMakeFace endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MazeGetSide
; Purpose:    Get the shape of a side of a cell with its position in the level.
; Arguments:  Arg1: -> Result, MAZESIDE.
;             Arg2: Index in MazeSides.
;             Arg3: X of the cell.
;             Arg4: Z of the cell.
; Return:     Nothing.

MazeGetSide proc uses xdi, pSide:POINTER, dSide:DWORD, sdX:SDWORD, sdZ:SDWORD
  mov eax, dSide
  imul eax, eax, sizeof MAZESIDE
  lea xdx, MazeSides
  add xdx, xax
  mov xdi, pSide
  xor ecx, ecx
  .while ecx < sizeof(MAZESIDE)/4
    mov eax, DWORD ptr [xdx + 4*xcx]
    mov DWORD ptr [xdi + 4*xcx], eax
    inc ecx
  .endw
  cvtsi2ss xmm0, sdX
  cvtsi2ss xmm1, sdZ
  addss xmm0, [xdi].MAZESIDE.r4P0[0]
  addss xmm1, [xdi].MAZESIDE.r4P0[8]
  movss [xdi].MAZESIDE.r4P0[0], xmm0
  movss [xdi].MAZESIDE.r4P0[8], xmm1
  m2m [xdi].MAZESIDE.r4LenU, r4MzOne, eax
  m2m [xdi].MAZESIDE.r4LenV, r4MzOne, eax
  ret
MazeGetSide endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MazeEdgeFloor
; Purpose:    Get the height of the floor at a quarter of a side.
; Arguments:  Arg1: -> MAZECELL.
;             Arg2: Side, 0..3, index in MazeWays.
;             Arg3: Quarter, 0..3, from the left to the right.
;             Arg4: TRUE = the MAZECELL is the neighbour on the other side.
; Return:     eax = Height in eighths.

MazeEdgeFloor proc uses xbx xdi, pCell:POINTER, dSide:DWORD, dQuarter:DWORD, bOther:DWORD
  mov eax, dSide
  shl eax, 4
  lea xcx, MazeEdges
  add xcx, xax
  mov edx, dQuarter
  lea edx, [2*xdx + 1]
  mov ebx, [xcx + 4]
  imul ebx, edx
  add ebx, [xcx]                                        ;ebx = x, edi = z
  mov edi, [xcx + 12]                                   ;12 = sizeof D3Vector
  imul edi, edx
  add edi, [xcx + 8]
  .if bOther != FALSE                                   ;0 <-> 8 across the side
    test dSide, 1
    .if ZERO?
      xor edi, 8
    .else
      xor ebx, 8
    .endif
  .endif
  mov xcx, pCell
  movzx edx, [xcx].MAZECELL.bStair
  movzx eax, [xcx].MAZECELL.bFloor
  shl eax, 2
  .if edx != 0
    test edx, 1
    .if !ZERO?
      mov ebx, edi
    .endif
    .if edx >= 3
      neg ebx
      add ebx, 8
    .endif
    shr ebx, 1                                          ;Step 0..3
    .if ebx > 3
      mov ebx, 3
    .endif
    lea eax, [xax + xbx + 1]
  .endif
  ret
MazeEdgeFloor endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MazeAddWall
; Purpose:    Add a part of a wall. A high wall gets a face for each height unit.
; Arguments:  Arg1: -> MazeLevel.
;             Arg2: X of the cell that shows the wall.
;             Arg3: Z of the cell.
;             Arg4: Side, 0..3.
;             Arg5: First quarter of the side.
;             Arg6: Number of quarters.
;             Arg7: Lower end in eighths.
;             Arg8: Upper end in eighths.
;             Arg9: Texture.
; Return:     Nothing.

MazeAddWall proc uses xbx xdi, pLevel:POINTER, sdX:SDWORD, sdZ:SDWORD, dSide:DWORD, dQuarter:DWORD, dQuarters:DWORD, \
                               dLow:DWORD, dHigh:DWORD, dTexNumber:DWORD
  local Side:MAZESIDE, dTop:DWORD, pCell:POINTER

  mov xbx, pLevel
  MazeCellOf xax, sdX, sdZ, xbx
  mov pCell, xax
  .while TRUE
    mov eax, dLow
    .break .if eax >= dHigh
    and eax, 0FFFFFFF8h                                 ;Next multiple of 8
    add eax, 8
    mov edi, eax                                        ;Next unit
    .if eax > dHigh
      mov eax, dHigh
    .endif
    mov dTop, eax
    invoke MazeGetSide, addr Side, dSide, sdX, sdZ
    cvtsi2ss xmm0, dQuarter
    mulss xmm0, r4MzQuarter
    movss Side.r4U0, xmm0
    movss xmm1, xmm0
    mulss xmm0, Side.r4DirU[0]
    mulss xmm1, Side.r4DirU[8]
    addss xmm0, Side.r4P0[0]
    addss xmm1, Side.r4P0[8]
    movss Side.r4P0[0], xmm0
    movss Side.r4P0[8], xmm1
    cvtsi2ss xmm0, dQuarters
    mulss xmm0, r4MzQuarter
    movss Side.r4LenU, xmm0
    cvtsi2ss xmm0, dTop
    mulss xmm0, r4MzEighth
    movss Side.r4P0[4], xmm0
    mov eax, dTop
    sub edi, eax
    sub eax, dLow
    cvtsi2ss xmm0, eax
    cvtsi2ss xmm1, edi
    mulss xmm0, r4MzEighth
    mulss xmm1, r4MzEighth
    movss Side.r4LenV, xmm0
    movss Side.r4V0, xmm1
    invoke MazeMakeFace, pLevel, pCell, addr Side, dTexNumber
    m2m dLow, dTop, eax
  .endw
  ret
MazeAddWall endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MazeWallNear
; Purpose:    Find the texture of the walls around a cell, for the walls between different heights.
; Arguments:  Arg1: -> MazeLevel.
;             Arg2: X of the cell.
;             Arg3: Z of the cell.
; Return:     eax = Texture.

MazeWallNear proc uses xbx xdi xsi, pLevel:POINTER, sdX:SDWORD, sdZ:SDWORD
  local dWay:DWORD

  mov xsi, pLevel
  mov ebx, 1                                            ;Distance
  .while ebx < MAZE_MAX_SIZE
    lea xdi, MazeWays
    mov dWay, 4
    .while dWay != 0
      mov eax, [xdi].MAZEWAY.sdStepX
      mov ecx, [xdi].MAZEWAY.sdStepZ
      imul eax, ebx
      imul ecx, ebx
      add eax, sdX
      add ecx, sdZ
      .if eax < [xsi].$Obj(MazeLevel).dCols && ecx < [xsi].$Obj(MazeLevel).dRows
        MazeCellOf xdx, eax, ecx, xsi
        movzx eax, [xdx].MAZECELL.bSolid
        .if eax != 0
          dec eax
          ret
        .endif
      .endif
      add xdi, sizeof MAZEWAY
      dec dWay
    .endw
    inc ebx
  .endw
  mov eax, TEX_STONE
  ret
MazeWallNear endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MazeAddSide
; Purpose:    Add the walls between a cell and its neighbour: a wall or steps of floor and ceiling.
; Arguments:  Arg1: -> MazeLevel.
;             Arg2: X of the cell.
;             Arg3: Z of the cell.
;             Arg4: Side, 0..3.
; Return:     Nothing.

MazeAddSide proc uses xbx xdi xsi, pLevel:POINTER, sdX:SDWORD, sdZ:SDWORD, dSide:DWORD
  local pNext:POINTER, dTexNumber:DWORD, dPart:DWORD, dLows[4]:DWORD, dHighs[4]:DWORD, dMine:DWORD, dTop:DWORD, dUpper:DWORD

  mov xsi, pLevel
  MazeCellOf xbx, sdX, sdZ, xsi
  mov eax, dSide
  imul eax, eax, sizeof MAZEWAY
  lea xcx, MazeWays
  add xcx, xax
  mov eax, sdX
  mov edx, sdZ
  add eax, [xcx].MAZEWAY.sdStepX
  add edx, [xcx].MAZEWAY.sdStepZ
  MazeCellOf xcx, eax, edx, xsi
  mov pNext, xcx
  movzx eax, [xbx].MAZECELL.bCeiling
  shl eax, 2
  mov dTop, eax
  movzx eax, [xcx].MAZECELL.bSolid
  .if eax != 0
    dec eax
  .else
    invoke MazeWallNear, pLevel, sdX, sdZ
  .endif
  mov dTexNumber, eax

  mov dPart, 0                                          ;0 = wall or step of the floor, 1 = step of the ceiling
  .while dPart < 2
    xor edi, edi
    .while edi < 4
      invoke MazeEdgeFloor, xbx, dSide, edi, FALSE
      mov dMine, eax
      mov xcx, pNext
      .if [xcx].MAZECELL.bSolid != 0
        mov eax, dTop
        mov ecx, dMine
        .if dPart != 0
          mov ecx, eax                                  ;Nothing
        .endif
      .elseif dPart == 0
        invoke MazeEdgeFloor, pNext, dSide, edi, TRUE
        .if eax > dTop
          mov eax, dTop
        .endif
        mov ecx, dMine
      .else
        movzx ecx, [xcx].MAZECELL.bCeiling
        shl ecx, 2
        .if ecx < dMine
          mov ecx, dMine
        .endif
        mov eax, dTop
      .endif
      mov dLows[4*xdi], ecx
      mov dHighs[4*xdi], eax
      inc edi
    .endw
    ;One face if all quarters are the same
    mov eax, dLows[0]
    mov edx, dHighs[0]
    .if eax == dLows[4] && eax == dLows[8] && eax == dLows[12] && edx == dHighs[4] && edx == dHighs[8] && edx == dHighs[12]
      invoke MazeAddWall, pLevel, sdX, sdZ, dSide, 0, 4, dLows[0], dHighs[0], dTexNumber
    .else
      xor edi, edi
      .while edi < 4
        mov eax, dLows[4*xdi]
        mov dMine, eax
        mov eax, dHighs[4*xdi]
        mov dUpper, eax
        invoke MazeAddWall, pLevel, sdX, sdZ, dSide, edi, 1, dMine, dUpper, dTexNumber
        inc edi
      .endw
    .endif
    inc dPart
  .endw
  ret
MazeAddSide endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MazeAddFloor
; Purpose:    Add the floor or the 4 steps of a cell and its ceiling. These are the last faces of a cell.
; Arguments:  Arg1: -> MazeLevel.
;             Arg2: X of the cell.
;             Arg3: Z of the cell.
; Return:     Nothing.

MazeAddFloor proc uses xbx xdi xsi, pLevel:POINTER, sdX:SDWORD, sdZ:SDWORD
  local Side:MAZESIDE, dTexNumber:DWORD, dWallTex:DWORD, r4Base:REAL4, r4Far:REAL4, dSide:DWORD

  mov xsi, pLevel
  MazeCellOf xbx, sdX, sdZ, xsi
  movzx eax, [xbx].MAZECELL.bFloorTex
  mov dTexNumber, eax
  movzx eax, [xbx].MAZECELL.bFloor
  cvtsi2ss xmm0, eax
  mulss xmm0, r4MzHalf
  movss r4Base, xmm0
  .if [xbx].MAZECELL.bStair == 0
    invoke MazeGetSide, addr Side, 4, sdX, sdZ
    m2m Side.r4P0[4], r4Base, eax
    invoke MazeMakeFace, pLevel, xbx, addr Side, dTexNumber
  .else
    invoke MazeWallNear, pLevel, sdX, sdZ
    mov dWallTex, eax
    xor edi, edi
    .while edi < 4
      mov eax, 4
      sub eax, edi
      cvtsi2ss xmm0, eax
      mulss xmm0, r4MzQuarter
      movss r4Far, xmm0                                 ;Distance of the riser to the upper end
      .if edi != 0                                      ;The first one belongs to the cell below
        movzx eax, [xbx].MAZECELL.bStair
        dec eax
        mov dSide, eax
        invoke MazeGetSide, addr Side, dSide, sdX, sdZ
        movss xmm0, Side.r4Norm[0]                      ;The normal shows down the stairs
        movss xmm1, Side.r4Norm[8]
        mulss xmm0, r4Far
        mulss xmm1, r4Far
        addss xmm0, Side.r4P0[0]
        addss xmm1, Side.r4P0[8]
        movss Side.r4P0[0], xmm0
        movss Side.r4P0[8], xmm1
        lea eax, [xdi + 1]
        cvtsi2ss xmm0, eax
        cvtsi2ss xmm1, edi
        mulss xmm0, r4MzEighth
        mulss xmm1, r4MzEighth
        addss xmm0, r4Base
        movss Side.r4P0[4], xmm0
        movss Side.r4V0, xmm1
        m2m Side.r4LenV, r4MzEighth, eax
        invoke MazeMakeFace, pLevel, xbx, addr Side, dWallTex
      .endif

      invoke MazeGetSide, addr Side, 4, sdX, sdZ
      lea eax, [xdi + 1]
      cvtsi2ss xmm0, eax
      mulss xmm0, r4MzEighth
      addss xmm0, r4Base
      movss Side.r4P0[4], xmm0
      ;Part of the cell: x to the right of P0, z below P0
      movzx eax, [xbx].MAZECELL.bStair
      mov ecx, edi
      .if eax == 1 || eax == 4                          ;North: rows from below, west: columns from the right
        neg ecx
        add ecx, 3
      .endif
      cvtsi2ss xmm0, ecx
      mulss xmm0, r4MzQuarter
      test eax, 1
      .if !ZERO?
        movss Side.r4V0, xmm0
        movss xmm1, Side.r4P0[8]
        subss xmm1, xmm0
        movss Side.r4P0[8], xmm1
        m2m Side.r4LenV, r4MzQuarter, eax
      .else
        movss Side.r4U0, xmm0
        addss xmm0, Side.r4P0[0]
        movss Side.r4P0[0], xmm0
        m2m Side.r4LenU, r4MzQuarter, eax
      .endif
      invoke MazeMakeFace, pLevel, xbx, addr Side, dTexNumber
      inc edi
    .endw
  .endif

  invoke MazeGetSide, addr Side, 5, sdX, sdZ            ;5 = side of the ceiling
  movzx eax, [xbx].MAZECELL.bCeiling
  cvtsi2ss xmm0, eax
  mulss xmm0, r4MzHalf
  movss Side.r4P0[4], xmm0
  mov dTexNumber, TEX_CEILING
  .if [xbx].MAZECELL.bLampType != 0
    mov dTexNumber, TEX_LAMP
  .endif
  invoke MazeMakeFace, pLevel, xbx, addr Side, dTexNumber
  ret
MazeAddFloor endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MazeAddDoor
; Purpose:    Add the 3 sides of a closed door.
; Arguments:  Arg1: -> MazeLevel.
;             Arg2: -> MAZEDOOR.
; Return:     Nothing.

MazeAddDoor proc uses xbx xdi xsi, pLevel:POINTER, pDoor:POINTER
  local Side:MAZESIDE, dLeft:DWORD, pCell:POINTER, dTexNumber:DWORD

  mov xbx, pDoor
  mov xsi, pLevel
  MazeCellOf xax, [xbx].MAZEDOOR.sdX, [xbx].MAZEDOOR.sdZ, xsi
  mov pCell, xax
  mov dTexNumber, TEX_DOOR
  .if [xbx].MAZEDOOR.dLockType >= LOCK_SECRET
    mov eax, [xbx].MAZEDOOR.dLockType
    sub eax, LOCK_SECRET
    mov dTexNumber, eax
  .elseif [xbx].MAZEDOOR.dLockType != LOCK_NONE
    mov dTexNumber, TEX_LOCKED
  .endif
  lea xdi, MazeDoorSides
  .if [xbx].MAZEDOOR.dAlongX == FALSE
    add xdi, 3*sizeof MAZEDOORSIDE
  .endif
  .if [xbx].MAZEDOOR.dLockType >= LOCK_SECRET
    add xdi, 6*sizeof MAZEDOORSIDE                      ;The other sides are 6 entries farther
  .endif
  mov dLeft, 3
  .while dLeft != 0
    invoke MemZero, addr Side, sizeof Side
    cvtsi2ss xmm0, [xbx].MAZEDOOR.sdX
    addss xmm0, [xdi].MAZEDOORSIDE.r4X
    movss Side.r4P0[0], xmm0
    cvtsi2ss xmm0, [xbx].MAZEDOOR.sdZ
    addss xmm0, [xdi].MAZEDOORSIDE.r4Z
    movss Side.r4P0[8], xmm0
    mov xax, pCell
    movzx eax, [xax].MAZECELL.bFloor
    cvtsi2ss xmm0, eax
    mulss xmm0, r4MzHalf
    addss xmm0, r4MzOne
    movss Side.r4P0[4], xmm0                            ;Upper end
    m2m Side.r4DirU[0], [xdi].MAZEDOORSIDE.r4DirX, eax
    m2m Side.r4DirU[8], [xdi].MAZEDOORSIDE.r4DirZ, eax
    m2m Side.r4DirV[4], $CReal4(-1.0), eax
    m2m Side.r4Norm[0], [xdi].MAZEDOORSIDE.r4DirZ, eax  ;To the right of the direction
    xorps xmm0, xmm0
    subss xmm0, [xdi].MAZEDOORSIDE.r4DirX
    movss Side.r4Norm[8], xmm0
    m2m Side.r4LenU, [xdi].MAZEDOORSIDE.r4Width, eax
    m2m Side.r4LenV, r4MzOne, eax
    mov Side.dFree, TRUE
    invoke MazeMakeFace, xsi, pCell, addr Side, dTexNumber
    add xdi, sizeof MAZEDOORSIDE
    dec dLeft
  .endw
  ret
MazeAddDoor endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MazeVisitCell
; Purpose:    Draw a cell and all cells that can be seen through its open sides.
; Arguments:  Arg1: -> MazeLevel.
;             Arg2: -> D3RasterCamera.
;             Arg3: -> Position of the eye, 3 x REAL4.
;             Arg4: X of the cell.
;             Arg5: Z of the cell.
;             Arg6: -> MAZEWEDGE, the visible range of directions.
; Return:     Nothing.
; Note:       Recursive. Each step leads away from the eye, so the depth is less than cols + rows.

MazeVisitCell proc uses xbx xdi xsi, pLevel:POINTER, pCam:POINTER, pEye:POINTER, sdX:SDWORD, sdZ:SDWORD, pWedge:POINTER
  local Wedge:MAZEWEDGE, dWay:DWORD, dFacesLeft:DWORD, sdNextX:SDWORD, sdNextZ:SDWORD
  local r4Ax:REAL4, r4Az:REAL4, r4Bx:REAL4, r4Bz:REAL4, r4T0:REAL4, r4T1:REAL4

  mov xsi, pLevel
  MazeCellOf xbx, sdX, sdZ, xsi
  mov eax, [xsi].$Obj(MazeLevel).dPicture
  .if [xbx].MAZECELL.dSeen != eax
    mov [xbx].MAZECELL.dSeen, eax
    movzx eax, [xbx].MAZECELL.bFaces
    mov dFacesLeft, eax
    mov edi, [xbx].MAZECELL.dFirstFace
    imul edi, edi, sizeof MAZEFACE
    add xdi, [xsi].$Obj(MazeLevel).pFaces
    .while dFacesLeft != 0
      mov xax, pEye                                     ;Only faces turned to the eye
      movss xmm0, REAL4 ptr [xax]
      movss xmm1, REAL4 ptr [xax + 4]
      movss xmm2, REAL4 ptr [xax + 8]
      mulss xmm0, [xdi].MAZEFACE.r4Nx
      mulss xmm1, [xdi].MAZEFACE.r4Ny
      mulss xmm2, [xdi].MAZEFACE.r4Nz
      addss xmm0, xmm1
      addss xmm0, xmm2
      comiss xmm0, [xdi].MAZEFACE.r4Dist
      .if !CARRY?
        invoke MazeDrawFace, xsi, pCam, xdi, r4MzZero, r4MzZero
      .endif
      add xdi, sizeof MAZEFACE
      dec dFacesLeft
    .endw
  .endif
  MazeCellOf xbx, sdX, sdZ, xsi
  .if [xbx].MAZECELL.bShut & SHUT_VIEW                  ;Nothing can be seen behind the door
    ret
  .endif

  lea xdi, MazeWays
  mov dWay, 4
  .while dWay != 0
    mov eax, sdX
    mov ecx, sdZ
    add eax, [xdi].MAZEWAY.sdStepX
    add ecx, [xdi].MAZEWAY.sdStepZ
    mov sdNextX, eax
    mov sdNextZ, ecx
    MazeCellOf xdx, eax, ecx, xsi
    .if [xdx].MAZECELL.bSolid == 0
      ;Ends of the common side relative to the eye: A = left, B = right
      mov xbx, pEye
      mov eax, sdX
      add eax, [xdi].MAZEWAY.sdLeftX
      cvtsi2ss xmm0, eax
      mov eax, sdZ
      add eax, [xdi].MAZEWAY.sdLeftZ
      cvtsi2ss xmm1, eax
      mov eax, sdX
      add eax, [xdi].MAZEWAY.sdRightX
      cvtsi2ss xmm2, eax
      mov eax, sdZ
      add eax, [xdi].MAZEWAY.sdRightZ
      cvtsi2ss xmm3, eax
      subss xmm0, REAL4 ptr [xbx]
      subss xmm1, REAL4 ptr [xbx + 8]
      subss xmm2, REAL4 ptr [xbx]
      subss xmm3, REAL4 ptr [xbx + 8]
      movss r4Ax, xmm0
      movss r4Az, xmm1
      movss r4Bx, xmm2
      movss r4Bz, xmm3

      ;Side(P, Q) = Pz*Qx - Px*Qz is positive if Q lies to the right of P. The way must lead away
      ;from the eye: Side(A, B) > 0
      mulss xmm2, xmm1
      mulss xmm3, xmm0
      comiss xmm2, xmm3
      .if !CARRY? && !ZERO?
        mov r4T0, 0
        m2m r4T1, r4MzOne, eax
        mov xbx, pWedge

        ;Part of the side to the right of the left limit
        movss xmm0, r4Ax
        movss xmm1, r4Az
        mulss xmm0, [xbx].MAZEWEDGE.r4Lz
        mulss xmm1, [xbx].MAZEWEDGE.r4Lx
        subss xmm0, xmm1                                ;xmm0 = Side(L, A)
        movss xmm2, r4Bx
        movss xmm3, r4Bz
        mulss xmm2, [xbx].MAZEWEDGE.r4Lz
        mulss xmm3, [xbx].MAZEWEDGE.r4Lx
        subss xmm2, xmm3                                ;xmm2 = Side(L, B)
        xorps xmm5, xmm5
        movss xmm4, xmm0
        subss xmm4, xmm2
        comiss xmm0, xmm5
        .if CARRY?
          comiss xmm2, xmm5
          jbe @@NextWay
          divss xmm0, xmm4
          movss r4T0, xmm0
        .else
          comiss xmm2, xmm5
          .if CARRY?
            divss xmm0, xmm4
            movss r4T1, xmm0
          .endif
        .endif

        ;Part of the side to the left of the right limit
        movss xmm0, r4Az
        movss xmm1, r4Ax
        mulss xmm0, [xbx].MAZEWEDGE.r4Rx
        mulss xmm1, [xbx].MAZEWEDGE.r4Rz
        subss xmm0, xmm1                                ;xmm0 = -Side(R, A)
        movss xmm2, r4Bz
        movss xmm3, r4Bx
        mulss xmm2, [xbx].MAZEWEDGE.r4Rx
        mulss xmm3, [xbx].MAZEWEDGE.r4Rz
        subss xmm2, xmm3                                ;xmm2 = -Side(R, B)
        movss xmm4, xmm0
        subss xmm4, xmm2
        comiss xmm0, xmm5
        .if CARRY?
          comiss xmm2, xmm5
          jbe @@NextWay
          divss xmm0, xmm4
          maxss xmm0, r4T0
          movss r4T0, xmm0
        .else
          comiss xmm2, xmm5
          .if CARRY?
            divss xmm0, xmm4
            minss xmm0, r4T1
            movss r4T1, xmm0
          .endif
        .endif

        movss xmm0, r4T0
        movss xmm1, r4T1
        comiss xmm0, xmm1
        .if CARRY?
          movss xmm2, r4Bx
          movss xmm3, r4Bz
          subss xmm2, r4Ax
          subss xmm3, r4Az
          movss xmm4, xmm2
          movss xmm5, xmm3
          mulss xmm4, xmm0
          mulss xmm5, xmm0
          addss xmm4, r4Ax
          addss xmm5, r4Az
          movss Wedge.r4Lx, xmm4
          movss Wedge.r4Lz, xmm5
          mulss xmm2, xmm1
          mulss xmm3, xmm1
          addss xmm2, r4Ax
          addss xmm3, r4Az
          movss Wedge.r4Rx, xmm2
          movss Wedge.r4Rz, xmm3
          invoke MazeVisitCell, xsi, pCam, pEye, sdNextX, sdNextZ, addr Wedge
        .endif
      .endif
    .endif
@@NextWay:
    add xdi, sizeof MAZEWAY
    dec dWay
  .endw
  ret
MazeVisitCell endp

; ==================================================================================================
;    MazeLevel implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     MazeLevel.CanWalk
; Purpose:    Check if a body can walk from a cell to its neighbour. Doors are not checked.
; Arguments:  Arg1: X of the cell.
;             Arg2: Z of the cell.
;             Arg3: X of the neighbour.
;             Arg4: Z of the neighbour.
;             Arg5: -> MAZEBODY.
; Return:     eax = TRUE or FALSE.

Method MazeLevel.CanWalk, uses xbx xdi xsi, sdX:SDWORD, sdZ:SDWORD, sdNextX:SDWORD, sdNextZ:SDWORD, pBody:POINTER
  local r4Fx:REAL4, r4Fz:REAL4, r4Mine:REAL4

  SetObject xsi
  mov ecx, sdNextX
  mov edx, sdNextZ
  .if ecx >= [xsi].dCols || edx >= [xsi].dRows
    xor eax, eax
    ExitMethod
  .endif
  MazeCellOf xbx, sdX, sdZ, xsi
  MazeCellOf xdi, sdNextX, sdNextZ, xsi
  .if [xdi].MAZECELL.bSolid != 0
    xor eax, eax
    ExitMethod
  .endif
  ;Heights in the middle of the common side
  mov eax, sdNextX
  sub eax, sdX
  inc eax                                               ;0..2
  mov ecx, sdNextZ
  sub ecx, sdZ
  inc ecx
  cvtsi2ss xmm0, eax
  cvtsi2ss xmm1, ecx
  mulss xmm0, r4MzHalf
  mulss xmm1, r4MzHalf
  movss r4Fx, xmm0
  movss r4Fz, xmm1
  invoke MazeCellFloor, xbx, r4Fx, r4Fz, FALSE
  movss r4Mine, xmm0
  movss xmm0, r4MzOne
  movss xmm1, xmm0
  subss xmm0, r4Fx
  subss xmm1, r4Fz
  movss r4Fx, xmm0
  movss r4Fz, xmm1
  invoke MazeCellFloor, xdi, r4Fx, r4Fz, FALSE
  movss xmm1, xmm0
  subss xmm1, r4Mine
  movss xmm2, r4MzAbsMask
  andps xmm1, xmm2
  comiss xmm1, r4MzClimb
  .if !CARRY?
    xor eax, eax
    ExitMethod
  .endif
  mov xcx, pBody
  maxss xmm0, r4Mine
  addss xmm0, [xcx].MAZEBODY.r4Tall
  movzx eax, [xdi].MAZECELL.bCeiling
  cvtsi2ss xmm1, eax
  mulss xmm1, r4MzHalf
  xor eax, eax
  comiss xmm1, xmm0
  .if !CARRY?
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeLevel.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method MazeLevel.Done, uses xbx xsi
  SetObject xsi
  .if [xsi].pCells != NULL
    invoke VirtualFree, [xsi].pCells, 0, MEM_RELEASE
    m2z [xsi].pCells
  .endif
  .if [xsi].pFaces != NULL
    invoke VirtualFree, [xsi].pFaces, 0, MEM_RELEASE
    m2z [xsi].pFaces
  .endif
  .if [xsi].pCellLight != NULL
    invoke VirtualFree, [xsi].pCellLight, 0, MEM_RELEASE
    m2z [xsi].pCellLight
  .endif
  xor ebx, ebx
  .while ebx < TEX_COUNT
    mov xax, [xsi + sizeof(POINTER)*xbx].pTextures
    .if xax != NULL
      invoke VirtualFree, xax, 0, MEM_RELEASE
      m2z [xsi + sizeof(POINTER)*xbx].pTextures
    .endif
    inc ebx
  .endw
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeLevel.DoorAt
; Purpose:    Find the door of a cell.
; Arguments:  Arg1: X of the cell.
;             Arg2: Z of the cell.
; Return:     xax -> MAZEDOOR or NULL.

Method MazeLevel.DoorAt, uses xsi, sdX:SDWORD, sdZ:SDWORD
  SetObject xsi
  mov ecx, [xsi].dDoorCount
  lea xax, [xsi].Doors
  mov edx, sdX
  .while ecx != 0
    .if edx == [xax].MAZEDOOR.sdX
      mov edx, sdZ
      cmp edx, [xax].MAZEDOOR.sdZ
      je @@Found
      mov edx, sdX
    .endif
    add xax, sizeof MAZEDOOR
    dec ecx
  .endw
  xor eax, eax
@@Found:
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeLevel.DrawDoors
; Purpose:    Add the visible doors to the picture. DrawView must be called before.
; Arguments:  Arg1: -> D3RasterCamera.
; Return:     Nothing.

Method MazeLevel.DrawDoors, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera)
  local dDoor:DWORD, dSide:DWORD, r4MoveX:REAL4, r4MoveZ:REAL4

  SetObject xsi
  lea xbx, [xsi].Doors
  mov edi, [xsi].dDoorFaces
  imul edi, edi, sizeof MAZEFACE
  add xdi, [xsi].pFaces
  m2m dDoor, [xsi].dDoorCount, eax
  .while dDoor != 0
    MazeCellOf xcx, [xbx].MAZEDOOR.sdX, [xbx].MAZEDOOR.sdZ, xsi
    mov eax, [xsi].dPicture
    movss xmm0, [xbx].MAZEDOOR.r4Open
    comiss xmm0, r4MzDoorGone
    .if CARRY? && [xcx].MAZECELL.dSeen == eax
      m2z r4MoveX
      m2z r4MoveZ
      .if [xbx].MAZEDOOR.dAlongX != FALSE
        movss r4MoveX, xmm0
      .else
        movss r4MoveZ, xmm0
      .endif
      mov dSide, 3
      .while dSide != 0
        invoke MazeDrawFace, xsi, pCam, xdi, r4MoveX, r4MoveZ
        add xdi, sizeof MAZEFACE
        dec dSide
      .endw
    .else
      add xdi, 3*sizeof MAZEFACE
    .endif
    add xbx, sizeof MAZEDOOR
    dec dDoor
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeLevel.DrawView
; Purpose:    Add the visible part of the level to the picture.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: -> Position of the eye, 3 x REAL4.
;             Arg3: -> MAZEWEDGE, horizontal range of view. Must be smaller than 180 degrees.
; Return:     Nothing.

Method MazeLevel.DrawView, uses xsi, pCam:$ObjPtr(D3RasterCamera), pEye:POINTER, pWedge:POINTER
  local sdX:SDWORD, sdZ:SDWORD

  SetObject xsi
  inc [xsi].dPicture
  mov xax, pEye
  cvttss2si ecx, REAL4 ptr [xax]
  cvttss2si edx, REAL4 ptr [xax + 8]
  mov sdX, ecx
  mov sdZ, edx
  OCall xsi.IsSolid, sdX, sdZ
  .if eax == FALSE
    invoke MazeVisitCell, xsi, pCam, pEye, sdX, sdZ, pWedge
    OCall xsi.DrawDoors, pCam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeLevel.Init
; Purpose:    Initialize the object.
; Arguments:  Arg1: -> Owner object.
; Return:     Nothing.

Method MazeLevel.Init, uses xbx xdi xsi, pOwner:POINTER
  SetObject xsi
  ACall xsi.Init, pOwner
  invoke VirtualAlloc, NULL, MAZE_MAX_SIZE*MAZE_MAX_SIZE*sizeof MAZECELL, \
                       MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
  mov [xsi].pCells, xax
  invoke VirtualAlloc, NULL, 2*MAZE_MAX_SIZE*MAZE_MAX_SIZE*32, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE ;8 REAL4, 2 tables
  mov [xsi].pCellLight, xax
  invoke MazeMakeFine

  ;Vertex numbers of the 16 squares: a b    Triangles, clockwise: a b c, b d c
  ;                                  c d
  lea xdi, MazeIndices
  xor ebx, ebx                                          ;Vertex a
  .while ebx < 20                                       ;The last row begins no squares
    mov eax, ebx
    mov ecx, 5                                          ;5 points per row
    xor edx, edx
    div ecx
    .if edx != 4                                        ;Last column
      mov WORD ptr [xdi], bx
      lea eax, [xbx + 1]
      mov WORD ptr [xdi + 2], ax
      mov WORD ptr [xdi + 6], ax
      lea eax, [xbx + 5]                                ;b + 4 = the point below
      mov WORD ptr [xdi + 4], ax
      mov WORD ptr [xdi + 10], ax
      lea eax, [xbx + 6]                                ;The point below on the right
      mov WORD ptr [xdi + 8], ax
      add xdi, 12                                       ;6 indices
    .endif
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeLevel.IsSolid
; Purpose:    Check if a cell is a wall or has a shut door.
; Arguments:  Arg1: X of the cell.
;             Arg2: Z of the cell.
; Return:     eax = Zero if the cell is open. Outside of the level: 1.

Method MazeLevel.IsSolid, uses xsi, sdX:SDWORD, sdZ:SDWORD
  SetObject xsi
  mov ecx, sdX
  mov edx, sdZ
  mov eax, 1
  .if ecx < [xsi].dCols && edx < [xsi].dRows            ;Unsigned: negative values are outside too
    MazeCellOf xax, ecx, edx, xsi
    mov xcx, xax
    movzx eax, [xcx].MAZECELL.bShut
    and eax, SHUT_BODY
    or al, [xcx].MAZECELL.bSolid
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeLevel.LoadText
; Purpose:    Build a level from its text.
; Arguments:  Arg1: -> Text (ANSI).
;             Arg2: Size of the text in BYTEs.
; Return:     eax = TRUE if succeeded.

Method MazeLevel.LoadText, uses xbx xdi xsi, pText:POINTER, dSize:DWORD
  local dRow:DWORD, dCol:DWORD, dLeft:DWORD, bStart:DWORD
  local sdZ:SDWORD, pLayers:POINTER, dLayers:DWORD

  SetObject xsi
  .if [xsi].pCells == NULL
    xor eax, eax
    ExitMethod
  .endif

  ;The map ends at the first "="
  mov xcx, pText
  mov edx, dSize
  mov [xsi].dCheck, 811C9DC5h                           ;FNV-1a hash: start value
  .while edx != 0
    movzx eax, BYTE ptr [xcx]
    .if eax > 32                                        ;Only characters, no spaces and line ends
      xor eax, [xsi].dCheck
      imul eax, eax, 16777619                           ;FNV-1a hash: prime number
      mov [xsi].dCheck, eax
    .endif
    inc xcx
    dec edx
  .endw
  mov xcx, pText
  mov edx, dSize
  .while edx != 0
    .break .if BYTE ptr [xcx] == "="
    inc xcx
    dec edx
  .endw
  mov pLayers, xcx
  mov dLayers, edx
  sub dSize, edx
  invoke MemZero, [xsi].pCells, MAZE_MAX_SIZE*MAZE_MAX_SIZE*sizeof MAZECELL
  .if [xsi].pFaces != NULL
    invoke VirtualFree, [xsi].pFaces, 0, MEM_RELEASE
    m2z [xsi].pFaces
  .endif
  xor eax, eax
  mov [xsi].dFaceCount, eax
  mov [xsi].dLampCount, eax
  mov [xsi].dItemCount, eax
  mov [xsi].dDoorCount, eax
  mov [xsi].dRobotCount, eax
  mov [xsi].dPicture, eax
  mov [xsi].dCols, eax
  mov [xsi].dRows, eax
  mov bStart, eax

  ;Size of the level
  mov xdi, pText
  m2m dLeft, dSize, eax
  xor ecx, ecx                                          ;Column
  .while dLeft != 0
    movzx eax, BYTE ptr [xdi]
    .if eax == 10                                       ;10 = end of the line
      .if ecx != 0
        inc [xsi].dRows
      .endif
      xor ecx, ecx
    .elseif eax > 32
      inc ecx
      .if ecx > [xsi].dCols
        mov [xsi].dCols, ecx
      .endif
    .endif
    inc xdi
    dec dLeft
  .endw
  .if ecx != 0
    inc [xsi].dRows
  .endif
  .if [xsi].dCols < 3 || [xsi].dRows < 3 || [xsi].dCols > MAZE_MAX_SIZE || [xsi].dRows > MAZE_MAX_SIZE
    xor eax, eax
    ExitMethod
  .endif

  ;All cells are walls until the text says something else
  mov xdi, [xsi].pCells
  mov ecx, MAZE_MAX_SIZE*MAZE_MAX_SIZE
  .while ecx != 0
    mov [xdi].MAZECELL.bSolid, TEX_BRICK + 1
    mov [xdi].MAZECELL.bCeiling, 2
    add xdi, sizeof MAZECELL
    dec ecx
  .endw

  ;Cells
  mov xdi, pText
  m2m dLeft, dSize, eax
  mov dRow, 0
  mov dCol, 0
  .while dLeft != 0
    movzx ebx, BYTE ptr [xdi]
    .if ebx == 10                                       ;10 = end of the line
      .if dCol != 0
        inc dRow
      .endif
      mov dCol, 0
    .elseif ebx > 32
      mov eax, [xsi].dRows
      dec eax
      sub eax, dRow
      mov sdZ, eax
      MazeCellOf xcx, dCol, sdZ, xsi
      ;The border always stays closed
      mov eax, [xsi].dCols
      dec eax
      mov edx, [xsi].dRows
      dec edx
      .if ebx == "#"
        ;Brick
      .elseif ebx == "S"
        mov [xcx].MAZECELL.bSolid, TEX_STONE + 1
      .elseif ebx == "W"
        mov [xcx].MAZECELL.bSolid, TEX_WOOD + 1
      .elseif ebx == "M"
        mov [xcx].MAZECELL.bSolid, TEX_METAL + 1
      .elseif dCol != 0 && dCol < eax && sdZ != 0 && sdZ < edx
        mov [xcx].MAZECELL.bSolid, 0
        mov [xcx].MAZECELL.bFloorTex, TEX_TILES
        .if ebx != "."                                  ;The same floor as the cell to the left or above
          .if [xcx - sizeof MAZECELL].MAZECELL.bSolid == 0
            mov al, [xcx - sizeof MAZECELL].MAZECELL.bFloorTex
          .elseif [xcx + MAZE_MAX_SIZE*sizeof MAZECELL].MAZECELL.bSolid == 0
            mov al, [xcx + MAZE_MAX_SIZE*sizeof MAZECELL].MAZECELL.bFloorTex
          .else
            mov al, TEX_TILES
          .endif
          .if al == TEX_SLABS
            mov [xcx].MAZECELL.bFloorTex, al
          .endif
        .endif
        mov edx, sdZ                                    ;Center of the cell
        cvtsi2ss xmm0, dCol
        cvtsi2ss xmm1, edx
        addss xmm0, r4MzHalf
        addss xmm1, r4MzHalf
        .if ebx == ","
          mov [xcx].MAZECELL.bFloorTex, TEX_SLABS
        .elseif ebx == "L" || ebx == "F"
          xor eax, eax
          cmp ebx, "F"
          sete al
          inc eax
          mov edx, [xsi].dLampCount
          .if edx < MAZE_MAX_LAMPS
            mov [xcx].MAZECELL.bLampType, al
            inc [xsi].dLampCount
            shl edx, 4                                  ;sizeof MAZELAMP = 16
            lea xdx, [xsi + xdx].Lamps
            movss [xdx].MAZELAMP.r4X, xmm0
            movss [xdx].MAZELAMP.r4Z, xmm1
            mov [xdx].MAZELAMP.dType, eax
          .endif
        .elseif ebx == "X"
          mov [xcx].MAZECELL.bFloorTex, TEX_EXIT
        .elseif ebx == "R" || ebx == "r" || ebx == "H" || ebx == "B"
          mov edx, [xsi].dRobotCount
          .if edx < MAZE_MAX_ROBOTS
            inc [xsi].dRobotCount
            imul edx, edx, sizeof MAZESPAWN
            lea xdx, [xsi + xdx].Spawns
            movss [xdx].MAZESPAWN.r4X, xmm0
            movss [xdx].MAZESPAWN.r4Z, xmm1
            mov eax, ROBOT_GUARD
            .if ebx == "r"
              mov eax, ROBOT_RUNNER
            .elseif ebx == "H"
              mov eax, ROBOT_HEAVY
            .elseif ebx == "B"
              mov eax, ROBOT_BOSS
            .endif
            mov [xdx].MAZESPAWN.dType, eax
          .endif
        .elseif ebx == "D" || ebx == "K" || ebx == "b" || ebx == "s" || ebx == "w" || ebx == "m"
          mov edx, [xsi].dDoorCount
          .if edx < MAZE_MAX_DOORS
            inc [xsi].dDoorCount
            shl edx, 5                                  ;sizeof MAZEDOOR = 32
            lea xdx, [xsi + xdx].Doors
            m2m [xdx].MAZEDOOR.sdX, dCol, eax
            m2m [xdx].MAZEDOOR.sdZ, sdZ, eax
            mov eax, LOCK_NONE
            .if ebx == "K"
              mov eax, LOCK_KEY
            .elseif ebx == "b"
              mov eax, LOCK_SECRET + TEX_BRICK
            .elseif ebx == "s"
              mov eax, LOCK_SECRET + TEX_STONE
            .elseif ebx == "w"
              mov eax, LOCK_SECRET + TEX_WOOD
            .elseif ebx == "m"
              mov eax, LOCK_SECRET + TEX_METAL
            .endif
            mov [xdx].MAZEDOOR.dLockType, eax
          .endif
        .elseif ebx == "O" || ebx == "k" || ebx == "+" || ebx == "a" || ebx == "c" || ebx == "2" || ebx == "3"
          mov edx, [xsi].dItemCount
          .if edx < MAZE_MAX_ITEMS
            inc [xsi].dItemCount
            shl edx, 5                                  ;sizeof MAZEITEM = 32
            lea xdx, [xsi + xdx].Items
            mov eax, ITEM_CRYSTAL
            .if ebx == "k"
              mov eax, ITEM_KEY
            .elseif ebx == "+"
              mov eax, ITEM_MEDKIT
            .elseif ebx == "a"
              mov eax, ITEM_AMMO
            .elseif ebx == "c"
              mov eax, ITEM_SHELLS
            .elseif ebx == "2"
              mov eax, ITEM_SHOTGUN
            .elseif ebx == "3"
              mov eax, ITEM_RAPID
            .endif
            mov [xdx].MAZEITEM.dKind, eax
            movss [xdx].MAZEITEM.r4X, xmm0
            movss [xdx].MAZEITEM.r4Z, xmm1
            mov [xdx].MAZEITEM.dTaken, FALSE
            mov eax, sdZ
            shl eax, 6                                  ;64 = MAZE_MAX_SIZE
            add eax, dCol
            mov [xdx].MAZEITEM.dCell, eax
          .endif
        .elseif ebx == "^" || ebx == ">" || ebx == "v" || ebx == "<"
          movss [xsi].r4StartX, xmm0
          movss [xsi].r4StartZ, xmm1
          mov bStart, TRUE
          fldz
          .if ebx == ">"
            fldpi
            fmul r4MzHalf
            faddp st(1), st(0)
          .elseif ebx == "v"
            fldpi
            faddp st(1), st(0)
          .elseif ebx == "<"
            fldpi
            fmul r4MzHalf
            fsubp st(1), st(0)
          .endif
          fstp [xsi].r4StartYaw
        .endif
      .endif
      inc dCol
    .endif
    inc xdi
    dec dLeft
  .endw
  .if bStart == FALSE
    xor eax, eax
    ExitMethod
  .endif

  m2m [xsi].dItemBase, [xsi].dItemCount, eax

  ;Direction of the doors
  lea xbx, [xsi].Doors
  mov edi, [xsi].dDoorCount
  .while edi != 0
    MazeCellOf xcx, [xbx].MAZEDOOR.sdX, [xbx].MAZEDOOR.sdZ, xsi
    xor eax, eax
    .if [xcx - sizeof MAZECELL].MAZECELL.bSolid != 0 && [xcx + sizeof MAZECELL].MAZECELL.bSolid != 0
      inc eax
    .endif
    mov [xbx].MAZEDOOR.dAlongX, eax
    add xbx, sizeof MAZEDOOR
    dec edi
  .endw

  OCall xsi.LoadLayers, pLayers, dLayers

  ;Lamps below the ceiling
  lea xbx, [xsi].Lamps
  mov edi, [xsi].dLampCount
  .while edi != 0
    cvttss2si eax, [xbx].MAZELAMP.r4X
    cvttss2si edx, [xbx].MAZELAMP.r4Z
    MazeCellOf xcx, eax, edx, xsi
    movzx eax, [xcx].MAZECELL.bCeiling
    cvtsi2ss xmm0, eax
    mulss xmm0, r4MzHalf
    subss xmm0, r4MzLampGap
    movss [xbx].MAZELAMP.r4Y, xmm0
    add xbx, sizeof MAZELAMP
    dec edi
  .endw

  OCall xsi.MakeFaces                                   ;Count them
  mov eax, [xsi].dFaceCount
  imul eax, eax, sizeof MAZEFACE
  invoke VirtualAlloc, NULL, eax, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
  mov [xsi].pFaces, xax
  .if xax == NULL
    ExitMethod
  .endif
  OCall xsi.MakeFaces
  invoke MazeBounce, xsi
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeLevel.LoadLayers
; Purpose:    Read the heights of floors and ceilings and the stairs.
; Arguments:  Arg1: -> Text (ANSI), begins with "=" or is empty.
;             Arg2: Size of the text in BYTEs.
; Return:     Nothing.

Method MazeLevel.LoadLayers, uses xbx xdi xsi, pText:POINTER, dSize:DWORD
  local dRow:DWORD, dCol:DWORD, dLayer:DWORD, dPass:DWORD, sdX:SDWORD, sdZ:SDWORD

  SetObject xsi
  .if dSize == 0                                        ;All cells keep the height 1.0
    ExitMethod
  .endif
  mov xdi, [xsi].pCells
  mov ecx, MAZE_MAX_SIZE*MAZE_MAX_SIZE
  .while ecx != 0
    mov [xdi].MAZECELL.bCeiling, 0                      ;Not known
    add xdi, sizeof MAZECELL
    dec ecx
  .endw

  mov xdi, pText
  mov dLayer, 0                                         ;1 = floor, 2 = ceiling
  mov dRow, 0
  mov dCol, 0
  .while dSize != 0
    movzx ebx, BYTE ptr [xdi]
    .if ebx == 10                                       ;10 = end of the line
      .if dCol != 0
        inc dRow
      .endif
      mov dCol, 0
    .elseif ebx == "="
      mov dLayer, 1
      .if dSize > 1 && BYTE ptr [xdi + 1] == "c"
        mov dLayer, 2
      .endif
      .while dSize > 1 && BYTE ptr [xdi + 1] != 10      ;Rest of the line
        inc xdi
        dec dSize
      .endw
      mov dRow, 0
      mov dCol, 0
    .elseif ebx > 32
      mov eax, dRow
      mov ecx, dCol
      .if eax < [xsi].dRows && ecx < [xsi].dCols
        mov edx, [xsi].dRows
        dec edx
        sub edx, eax
        MazeCellOf xax, ecx, edx, xsi
        .if ebx >= "0" && ebx <= "9"
          sub ebx, "0"
          .if dLayer == 1
            mov [xax].MAZECELL.bFloor, bl
          .else
            mov [xax].MAZECELL.bCeiling, bl
          .endif
        .elseif dLayer == 1
          xor ecx, ecx
          .if ebx == "^"
            mov ecx, 1
          .elseif ebx == ">"
            mov ecx, 2
          .elseif ebx == "v"
            mov ecx, 3
          .elseif ebx == "<"
            mov ecx, 4
          .endif
          .if ecx != 0
            mov [xax].MAZECELL.bStair, cl
            mov [xax].MAZECELL.bFloor, 255              ;Not known
          .endif
        .endif
      .endif
      inc dCol
    .endif
    inc xdi
    dec dSize
  .endw

  ;Stairs start at the height of the cell behind them. A long staircase needs a pass for each cell.
  mov dPass, 0
  .while dPass < MAZE_MAX_SIZE
    mov sdZ, 1
    .while TRUE
      mov eax, [xsi].dRows
      dec eax
      .break .if sdZ >= eax
      mov sdX, 1
      .while TRUE
        mov eax, [xsi].dCols
        dec eax
        .break .if sdX >= eax
        MazeCellOf xbx, sdX, sdZ, xsi
        movzx eax, [xbx].MAZECELL.bStair
        .if eax != 0 && [xbx].MAZECELL.bFloor == 255    ;255 = height is not known yet
          dec eax
          imul eax, eax, sizeof MAZEWAY
          lea xdi, MazeWays
          add xdi, xax
          mov eax, sdX
          mov ecx, sdZ
          sub eax, [xdi].MAZEWAY.sdStepX
          sub ecx, [xdi].MAZEWAY.sdStepZ
          MazeCellOf xdx, eax, ecx, xsi
          movzx eax, [xdx].MAZECELL.bFloor
          .if eax != 255
            .if [xdx].MAZECELL.bStair != 0
              inc eax
            .endif
            mov [xbx].MAZECELL.bFloor, al
          .elseif dPass == MAZE_MAX_SIZE - 1            ;Stairs without a begin
            mov [xbx].MAZECELL.bFloor, 0
          .endif
        .endif
        inc sdX
      .endw
      inc sdZ
    .endw
    inc dPass
  .endw

  mov xdi, [xsi].pCells
  mov ecx, MAZE_MAX_SIZE*MAZE_MAX_SIZE
  .while ecx != 0
    movzx eax, [xdi].MAZECELL.bFloor
    add eax, 2
    .if [xdi].MAZECELL.bStair != 0
      inc eax
    .endif
    .if [xdi].MAZECELL.bCeiling < al                    ;Never too low to stand
      mov [xdi].MAZECELL.bCeiling, al
    .endif
    add xdi, sizeof MAZECELL
    dec ecx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeLevel.MakeFaces
; Purpose:    Build the faces of all open cells and doors. Without memory for them they are only counted.
; Arguments:  None.
; Return:     Nothing.

Method MazeLevel.MakeFaces, uses xbx xsi
  local sdX:SDWORD, sdZ:SDWORD, dSide:DWORD

  SetObject xsi
  mov [xsi].dFaceCount, 0
  mov sdZ, 0
  .while TRUE
    mov eax, sdZ
    .break .if eax >= [xsi].dRows
    mov sdX, 0
    .while TRUE
      mov eax, sdX
      .break .if eax >= [xsi].dCols
      MazeCellOf xbx, sdX, sdZ, xsi
      .if [xbx].MAZECELL.bSolid == 0
        m2m [xbx].MAZECELL.dFirstFace, [xsi].dFaceCount, eax
        mov dSide, 0
        .while dSide < 4
          invoke MazeAddSide, xsi, sdX, sdZ, dSide
          inc dSide
        .endw
        invoke MazeAddFloor, xsi, sdX, sdZ
        mov eax, [xsi].dFaceCount
        sub eax, [xbx].MAZECELL.dFirstFace
        mov [xbx].MAZECELL.bFaces, al
      .endif
      inc sdX
    .endw
    inc sdZ
  .endw

  m2m [xsi].dDoorFaces, [xsi].dFaceCount, eax
  lea xbx, [xsi].Doors
  m2m dSide, [xsi].dDoorCount, eax
  .while dSide != 0
    invoke MazeAddDoor, xsi, xbx
    add xbx, sizeof MAZEDOOR
    dec dSide
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeLevel.PushOut
; Purpose:    Move a round body out of the walls and away from floors and ceilings that do not fit.
;             It slides along them.
; Arguments:  Arg1: -> X of the center (REAL4), corrected.
;             Arg2: -> Z of the center (REAL4), corrected.
;             Arg3: -> MAZEBODY.
;             Arg4: Height of the feet.
; Return:     Nothing.

Method MazeLevel.PushOut, uses xbx xdi xsi, pX:POINTER, pZ:POINTER, pBody:POINTER, r4Feet:REAL4
  local sdX:SDWORD, sdZ:SDWORD, dPass:DWORD, dNeighbour:DWORD, r4Fx:REAL4, r4Fz:REAL4

  SetObject xsi
  mov xbx, pX
  mov xdi, pZ
  mov dPass, 3                                          ;A corner needs more than one pass
  .while dPass != 0
    mov dNeighbour, 0
    .while dNeighbour < 9                               ;The cell itself and its 8 neighbours
      mov eax, dNeighbour
      xor edx, edx
      mov ecx, 3
      div ecx                                           ;edx = 0..2, eax = 0..2
      cvttss2si ecx, REAL4 ptr [xbx]
      lea ecx, [xcx + xdx - 1]
      mov sdX, ecx
      cvttss2si ecx, REAL4 ptr [xdi]
      lea ecx, [xcx + xax - 1]
      mov sdZ, ecx
      OCall xsi.IsSolid, sdX, sdZ
      .if eax == 0 && dNeighbour != 4                   ;Not the cell of the body itself
        movss xmm0, REAL4 ptr [xbx]
        movss xmm1, REAL4 ptr [xdi]
        cvtsi2ss xmm2, sdX
        cvtsi2ss xmm3, sdZ
        xorps xmm4, xmm4
        subss xmm0, xmm2
        subss xmm1, xmm3
        maxss xmm0, xmm4
        maxss xmm1, xmm4
        minss xmm0, r4MzOne
        minss xmm1, r4MzOne
        movss r4Fx, xmm0
        movss r4Fz, xmm1
        MazeCellOf xdx, sdX, sdZ, xsi
        invoke MazeCellFloor, xdx, r4Fx, r4Fz, FALSE
        MazeCellOf xdx, sdX, sdZ, xsi
        mov xcx, pBody
        movss xmm1, xmm0
        subss xmm1, r4Feet                              ;Up
        xorps xmm2, xmm2
        subss xmm2, xmm1                                ;Down
        maxss xmm0, r4Feet
        addss xmm0, [xcx].MAZEBODY.r4Tall
        movzx eax, [xdx].MAZECELL.bCeiling
        cvtsi2ss xmm3, eax
        mulss xmm3, r4MzHalf
        xor eax, eax
        comiss xmm1, r4MzClimb
        .if !CARRY?
          inc eax
        .endif
        comiss xmm2, [xcx].MAZEBODY.r4Drop
        .if !CARRY?
          inc eax
        .endif
        comiss xmm3, xmm0
        .if CARRY?
          inc eax
        .endif
      .endif
      .if eax != 0
        ;Nearest point of the wall
        movss xmm0, REAL4 ptr [xbx]
        movss xmm1, REAL4 ptr [xdi]
        cvtsi2ss xmm2, sdX
        cvtsi2ss xmm3, sdZ
        movss xmm4, xmm0
        maxss xmm4, xmm2
        addss xmm2, r4MzOne
        minss xmm4, xmm2
        movss xmm5, xmm1
        maxss xmm5, xmm3
        addss xmm3, r4MzOne
        minss xmm5, xmm3
        subss xmm0, xmm4                                ;Vector from the wall to the body
        subss xmm1, xmm5
        movss xmm2, xmm0
        movss xmm3, xmm1
        mulss xmm2, xmm2
        mulss xmm3, xmm3
        addss xmm2, xmm3
        sqrtss xmm2, xmm2
        mov xax, pBody                                  ;First member: radius
        comiss xmm2, REAL4 ptr [xax]
        .if CARRY?
          comiss xmm2, r4MzTiny
          .if !CARRY?
            movss xmm3, REAL4 ptr [xax]
            divss xmm3, xmm2
            mulss xmm0, xmm3
            mulss xmm1, xmm3
            addss xmm0, xmm4
            addss xmm1, xmm5
            movss REAL4 ptr [xbx], xmm0
            movss REAL4 ptr [xdi], xmm1
          .endif
        .endif
      .endif
      inc dNeighbour
    .endw
    dec dPass
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeLevel.Restart
; Purpose:    Put the items back, close the doors and forget the explored part of the map.
; Arguments:  None.
; Return:     Nothing.

Method MazeLevel.Restart, uses xbx xdi xsi
  SetObject xsi
  m2m [xsi].dItemCount, [xsi].dItemBase, eax
  mov [xsi].dPicture, 0
  mov [xsi].dCrystals, 0
  mov [xsi].dCrystalsTaken, 0
  mov [xsi].dSecrets, 0
  mov [xsi].dSecretsFound, 0
  lea xdx, [xsi].Items
  mov ecx, [xsi].dItemCount
  .while ecx != 0
    mov [xdx].MAZEITEM.dTaken, FALSE
    .if [xdx].MAZEITEM.dKind == ITEM_CRYSTAL
      inc [xsi].dCrystals
    .endif
    add xdx, sizeof MAZEITEM
    dec ecx
  .endw
  mov xdx, [xsi].pCells
  mov ecx, MAZE_MAX_SIZE*MAZE_MAX_SIZE
  .while ecx != 0
    mov [xdx].MAZECELL.dSeen, 0
    add xdx, sizeof MAZECELL
    dec ecx
  .endw
  lea xbx, [xsi].Doors
  mov edi, [xsi].dDoorCount
  .while edi != 0
    m2m [xbx].MAZEDOOR.dLocked, [xbx].MAZEDOOR.dLockType, eax
    m2z [xbx].MAZEDOOR.r4Open
    m2z [xbx].MAZEDOOR.r4Timer
    .if [xbx].MAZEDOOR.dLockType >= LOCK_SECRET
      inc [xsi].dSecrets
    .endif
    OCall xsi.SetDoorState, xbx, DOOR_CLOSED
    add xbx, sizeof MAZEDOOR
    dec edi
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MazeLevel.SetDoorState
; Purpose:    Set the state of a door and update what its cell stops.
; Arguments:  Arg1: -> MAZEDOOR. r4Open is already set.
;             Arg2: DOOR_xxx.
; Return:     Nothing.

Method MazeLevel.SetDoorState, uses xbx xsi, pDoor:POINTER, dState:DWORD
  SetObject xsi
  mov xbx, pDoor
  m2m [xbx].MAZEDOOR.dState, dState, eax
  mov edx, SHUT_DOOR
  movss xmm0, [xbx].MAZEDOOR.r4Open
  comiss xmm0, $CReal4(0.75)
  .if CARRY?
    or edx, SHUT_BODY
  .endif
  .if [xbx].MAZEDOOR.dState == DOOR_CLOSED
    or edx, SHUT_VIEW
    .if [xbx].MAZEDOOR.dLockType >= LOCK_SECRET
      or edx, SHUT_SECRET
    .endif
  .endif
  MazeCellOf xcx, [xbx].MAZEDOOR.sdX, [xbx].MAZEDOOR.sdZ, xsi
  mov [xcx].MAZECELL.bShut, dl
MethodEnd
