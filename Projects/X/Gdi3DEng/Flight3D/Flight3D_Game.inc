; ==================================================================================================
; Title:      Flight3D_Game.inc
; Author:     G. Friedrich
; Version:    See Flight3D.asm
; Purpose:    The flight: airfield, views, obstacles, smoke, sounds and hints for the pilot.
; Notes:      - Four airfields, see Airfields in Flight3D_Land.inc. The nearest one counts: the place of the
;               plane is calculated in its system (r4Side, r4Along).
;             - Each runway can be used from both ends. Four lamps left of it show the height during the
;               approach: two white and two red ones are right, more red ones mean too low.
;             - A line of white lights leads to each end of a runway.
; ==================================================================================================


FlightGameID        equ   900045                        ;Used only in this application

STATE_FLY           equ   0
STATE_CRASH         equ   1

START_RUNWAY        equ   0
START_APPROACH      equ   1
START_DEMO          equ   2                             ;Background of the menu

VIEW_COCKPIT        equ   0
VIEW_BEHIND         equ   1

HINT_FULL           equ   0                             ;Texts of the hints, see Flight3D_Main.inc
HINT_STRAIGHT       equ   1
HINT_PULL           equ   2
HINT_CLIMB          equ   3
HINT_CRUISE         equ   4
HINT_LAMPS          equ   5
HINT_LOW            equ   6
HINT_HIGH           equ   7
HINT_FLARE          equ   8
HINT_BRAKE          equ   9
HINT_SLOW           equ   10
HINT_PARKED         equ   11
HINT_NONE           equ   -1

WIND_CALM           equ   0
WIND_LIGHT          equ   1
WIND_FRESH          equ   2
WIND_STRONG         equ   3

SMOKE_COUNT         equ   28

SCORE_SOFT          equ   0                             ;Parts of the points for a landing
SCORE_MIDDLE        equ   1
SCORE_PLACE         equ   2
SCORE_STRAIGHT      equ   3
SCORE_ONCE          equ   4
SCORE_PARTS         equ   5

SMOKEPUFF struc
  Pos           D3Vector  {}
  r4Age         REAL4     ?                             ;[s], negative = not used
  r4Size        REAL4     ?
SMOKEPUFF ends

FIELDPROP struc
  dModel        DWORD     ?
  r4Side        REAL4     ?                             ;Place in the system of the airfield
  r4Along       REAL4     ?
  r4Yaw         REAL4     ?
  r4Reach       REAL4     ?                             ;Radius and height for the check of collisions
  r4Tall        REAL4     ?
FIELDPROP ends

LIGHTSPOT struc                                         ;Light that shines, see DrawLights
  Pos           D3Vector  {}
  r4OutX        REAL4     ?                             ;Shines mainly in this direction
  r4OutZ        REAL4     ?
  r4Back        REAL4     ?                             ;Strength in the other direction, 0..1
  r4Size        REAL4     ?                             ;Radius [m]
  r4Least       REAL4     ?                             ;Smallest radius [pixel at a picture height of 720]
  dColor        DWORD     ?                             ;00RRGGBBh
LIGHTSPOT ends

SPOT_COUNT          equ   300                           ;Lights of all airfields
LAMP_COUNT          equ   4*AIRFIELD_COUNT              ;Lamps that show the height

Object FlightGame, FlightGameID, Primer
  StaticMethod    AddSpot,          POINTER, REAL4, REAL4, REAL4, REAL4, REAL4, DWORD
  StaticMethod    CheckHits
  StaticMethod    CheckLanding,     REAL4
  StaticMethod    Crash,            POINTER
  VirtualMethod   CastShadow,       POINTER
  VirtualMethod   Draw,             $ObjPtr(D3RasterCamera)
  StaticMethod    DrawCockpit,      $ObjPtr(D3RasterCamera)
  StaticMethod    DrawField,        $ObjPtr(D3RasterCamera), POINTER
  StaticMethod    DrawLights,       $ObjPtr(D3RasterCamera), POINTER, DWORD
  StaticMethod    DrawPlane,        $ObjPtr(D3RasterCamera)
  VirtualMethod   DrawSprites,      $ObjPtr(D3RasterCamera)
  StaticMethod    FindField
  StaticMethod    FindHint
  StaticMethod    Guide
  RedefineMethod  Init,             POINTER, POINTER, POINTER, POINTER
  StaticMethod    MakeLights
  StaticMethod    MakeSounds
  StaticMethod    MakeWind,         REAL4
  VirtualMethod   PlaceCamera,      $ObjPtr(D3RasterCamera), REAL4
  VirtualMethod   SetWind,          DWORD
  VirtualMethod   Start,            DWORD, DWORD
  VirtualMethod   Update,           REAL4

  DefineVariable  pLand,            POINTER,      NULL
  DefineVariable  pModels,          POINTER,      NULL
  DefineVariable  pCabin,           POINTER,      NULL    ;-> FlightCabin
  DefineVariable  pSound,           POINTER,      NULL    ;NULL = silent
  DefineVariable  pMasks,           POINTER,      NULL    ;Resource Sprites.bin
  DefineVariable  dState,           DWORD,        STATE_FLY
  DefineVariable  r4State,          REAL4,        0.0     ;Time since the last change [s]
  DefineVariable  dStart,           DWORD,        START_RUNWAY
  DefineVariable  pField,           POINTER,      NULL    ;-> AIRFIELD, the nearest one
  DefineVariable  r4Side,           REAL4,        0.0     ;Place of the plane there
  DefineVariable  r4Along,          REAL4,        0.0
  DefineVariable  r4Way,            REAL4,        1.0     ;1: flies in the direction of the runway, -1: against it
  DefineVariable  dView,            DWORD,        VIEW_COCKPIT
  DefineVariable  dHint,            DWORD,        HINT_NONE
  DefineVariable  bFlown,           DWORD,        FALSE   ;The plane has been in the air
  DefineVariable  bLanded,          DWORD,        FALSE
  DefineVariable  r4Sink,           REAL4,        0.0     ;Speed of the last touch [m/s]
  DefineVariable  r4Message,        REAL4,        0.0     ;Remaining time of the text
  DefineVariable  pMessage,         POINTER,      NULL
  DefineVariable  r4LookX,          REAL4,        0.0     ;Direction of the head: to the right [rad]
  DefineVariable  r4LookY,          REAL4,        0.0     ;Up
  DefineVariable  CamDir,           D3Vector,     {}      ;View from behind: smooth direction
  DefineVariable  bCamReset,        DWORD,        TRUE
  DefineVariable  r4Orbit,          REAL4,        0.0     ;Menu: the camera moves around the plane
  DefineVariable  r4Turned,         REAL4,        0.0     ;Angle of the propeller
  DefineVariable  r4NextPuff,       REAL4,        0.0
  DefineVariable  dNextPuff,        DWORD,        0
  DefineVariable  dSeed,            DWORD,        77      ;Any number
  DefineVariable  r4SockYaw,        REAL4,        0.6     ;Direction of the windsocks
  DefineVariable  dWasWheels,       DWORD,        0
  DefineVariable  dWasFlaps,        DWORD,        0
  DefineVariable  Puffs,            SMOKEPUFF,    SMOKE_COUNT dup({})
  DefineVariable  dWind,            DWORD,        WIND_CALM
  DefineVariable  r4WindYaw,        REAL4,        0.6     ;The air moves in this direction [rad]
  DefineVariable  r4WindTime,       REAL4,        0.0
  DefineVariable  WindMean,         D3Vector,     {}      ;Without gusts, at the height of the clouds [m/s]
  DefineVariable  bTouched,         DWORD,        FALSE   ;A landing has begun
  DefineVariable  r4WasAir,         REAL4,        0.0     ;Time in the air before the touch [s]
  DefineVariable  r4TouchSide,      REAL4,        0.0     ;Place of the first touch [m]
  DefineVariable  r4TouchOut,       REAL4,        0.0     ;Behind the lamps [m]
  DefineVariable  r4TouchTurn,      REAL4,        0.0     ;Angle between nose and runway [degrees]
  DefineVariable  dBounces,         DWORD,        0
  DefineVariable  dScores,          DWORD,        SCORE_PARTS dup(0) ;Points of the last landing
  DefineVariable  dPoints,          DWORD,        0       ;Sum
  DefineVariable  bScored,          DWORD,        FALSE   ;The last landing was on a runway
  DefineVariable  dNewScore,        DWORD,        FALSE   ;TRUE: the owner has not stored it yet
  DefineVariable  dSpots,           DWORD,        0       ;Number of entries in Spots
  DefineVariable  Spots,            LIGHTSPOT,    SPOT_COUNT dup({})
  DefineVariable  dLamps,           DWORD,        0       ;Lamps in this picture
  DefineVariable  Lamps,            LIGHTSPOT,    LAMP_COUNT dup({})
  Embed   Plane,  FlightPlane
ObjectEnd

.const
FieldProps      FIELDPROP {MODEL_SOCK, 40.0, -330.0, 0.0, 0.6, 6.0}
                FIELDPROP {MODEL_SOCK, 40.0, 420.0, 0.0, 0.6, 6.0}
                FIELDPROP {MODEL_HANGAR, 214.0, 70.0, -1.5708, 16.0, 9.0}   ;Doors to the runway
                FIELDPROP {MODEL_HANGAR, 214.0, 28.0, -1.5708, 16.0, 9.0}
                FIELDPROP {MODEL_HANGAR, 214.0, -60.0, -1.5708, 16.0, 9.0}
                FIELDPROP {MODEL_TOWER, 200.0, -16.0, -1.5708, 6.0, 15.0}
                FIELDPROP {MODEL_PLANE, 166.0, 52.0, -1.2, 5.0, 2.6}
                FIELDPROP {MODEL_PLANE, 166.0, 34.0, -1.2, 5.0, 2.6}
                FIELDPROP {MODEL_PLANE, 166.0, -46.0, -1.9, 5.0, 2.6}
                FIELDPROP {MODEL_TRUCK, 176.0, 8.0, 0.3, 3.0, 2.8}
FIELD_PROPS     equ       10
SmallProps      FIELDPROP {MODEL_SOCK, 32.0, -150.0, 0.0, 0.6, 6.0}         ;Field without hangars
                FIELDPROP {MODEL_SOCK, 32.0, 210.0, 0.0, 0.6, 6.0}
                FIELDPROP {MODEL_BARN, 78.0, 30.0, -1.5708, 8.0, 8.0}
                FIELDPROP {MODEL_HOUSE, 84.0, -4.0, -1.5708, 5.5, 6.0}
                FIELDPROP {MODEL_PLANE, 52.0, 14.0, -1.3, 5.0, 2.6}
SMALL_PROPS     equ       5

;Speed of the wind, part of the gusts
WindTable       REAL4     0.0, 0.0
                REAL4     3.0, 0.15
                REAL4     6.5, 0.25
                REAL4     9.5, 0.42

;Points for a landing: most points, value without loss, loss per unit behind it
ScoreTable      REAL4     35.0, 0.6, 12.0                                   ;Speed down [m/s]
                REAL4     20.0, 1.5, 1.9                                    ;Distance from the middle line [m]
                REAL4     25.0, 120.0, 0.12                                 ;Distance from the best place [m]
                REAL4     10.0, 2.0, 1.0                                    ;Angle [degrees]
                REAL4     10.0, 0.0, 5.0                                    ;Bounces

;Radius and height of the models, for the check of collisions. In the order of MODEL_xxx
ModelReach      REAL4     0.0, 0.0,  0.0, 0.0,  0.0, 0.0,  16.0, 9.0,  6.0, 15.0,  0.6, 6.0
                REAL4     5.5, 6.0,  8.0, 8.0,  8.0, 13.0

CStr szGmWater,   "The plane is in the water"
CStr szGmTree,    "The plane has touched a tree"
CStr szGmHouse,   "The plane has touched a building"
CStr szGmHard,    "The landing was too hard"
CStr szGmBody,    "The plane has touched the ground"
CStr szGmLanded,  "Landed, but not on a runway"
CStr szGmField,   "Landed on the runway. Well done."

.code
GmLoud macro dNumber:req, r4Loud:req, r4High:=<1.0>
  .if [xsi].pSound != NULL
    mov xax, [xsi].pSound
    OCall xax::SoundMixer.Play, dNumber, $CReal4(r4Loud), $CReal4(0.0), $CReal4(r4High)
  .endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      GmProps
; Purpose:    Get the buildings of an airfield.
; Arguments:  Arg1: Register -> AIRFIELD.
; Return:     xbx -> FIELDPROP, dLeft = number.

GmProps macro Field:req
  .if [Field].AIRFIELD.bLarge != FALSE
    lea xbx, FieldProps
    mov dLeft, FIELD_PROPS
  .else
    lea xbx, SmallProps
    mov dLeft, SMALL_PROPS
  .endif
endm

; ==================================================================================================
;    FlightGame implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     FlightGame.AddSpot
; Purpose:    Add a light of an airfield.
; Arguments:  Arg1: -> AIRFIELD.
;             Arg2: Place in its system: side.
;             Arg3: Along.
;             Arg4: Direction of the light: 1 = along, -1 = against it.
;             Arg5: Strength in the other direction, 0..1.
;             Arg6: Smallest radius [pixel at a picture height of 720].
;             Arg7: Color.
; Return:     Nothing.

Method FlightGame.AddSpot, uses xbx xdi xsi, pPlace:POINTER, r4Side:REAL4, r4Along:REAL4, r4Dir:REAL4, r4Back:REAL4, r4Least:REAL4, dColor:DWORD
  SetObject xsi
  .if [xsi].dSpots >= SPOT_COUNT
    ExitMethod
  .endif
  mov xdi, pPlace
  imul eax, [xsi].dSpots, sizeof LIGHTSPOT
  lea xbx, [xsi].Spots
  add xbx, xax
  inc [xsi].dSpots
  invoke FieldPlace, xdi, r4Side, r4Along
  movss [xbx].LIGHTSPOT.Pos.r4X, xmm0
  movss [xbx].LIGHTSPOT.Pos.r4Z, xmm1
  invoke LandHeight, [xbx].LIGHTSPOT.Pos.r4X, [xbx].LIGHTSPOT.Pos.r4Z
  xorps xmm1, xmm1
  maxss xmm0, xmm1                                      ;Not below the water
  addss xmm0, $CReal4(0.6)                              ;Above the ground [m]
  movss [xbx].LIGHTSPOT.Pos.r4Y, xmm0
  movss xmm0, r4Dir
  mulss xmm0, [xdi].AIRFIELD.r4Sine
  movss [xbx].LIGHTSPOT.r4OutX, xmm0
  movss xmm0, r4Dir
  mulss xmm0, [xdi].AIRFIELD.r4Cosine
  movss [xbx].LIGHTSPOT.r4OutZ, xmm0
  m2m [xbx].LIGHTSPOT.r4Back, r4Back, eax
  m2m [xbx].LIGHTSPOT.r4Size, $CReal4(0.35), eax
  m2m [xbx].LIGHTSPOT.r4Least, r4Least, eax
  m2m [xbx].LIGHTSPOT.dColor, dColor, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightGame.CheckHits
; Purpose:    Check if the plane has touched the water, trees, buildings or the ground too hard.
; Arguments:  None.
; Return:     Nothing.

NearThing macro ThingX:req, ThingZ:req, r4Range:req     ;;CARRY if the plane is nearer than the range in memory
  movss xmm0, [xsi].Plane.Pos.r4X
  subss xmm0, ThingX
  mulss xmm0, xmm0
  movss xmm1, [xsi].Plane.Pos.r4Z
  subss xmm1, ThingZ
  mulss xmm1, xmm1
  addss xmm0, xmm1
  movss xmm1, r4Range
  addss xmm1, $CReal4(2.0)                              ;;The plane itself [m]. Its thin wings may pass
  mulss xmm1, xmm1
  comiss xmm0, xmm1
endm

Method FlightGame.CheckHits, uses xbx xdi xsi
  local sdCol:SDWORD, sdRow:SDWORD, dLeft:DWORD, r4Low:REAL4, r4Limit:REAL4

  SetObject xsi
  movss xmm0, [xsi].Plane.Pos.r4Y
  subss xmm0, $CReal4(0.9)                              ;Lowest part [m]
  movss r4Low, xmm0
  xorps xmm1, xmm1
  comiss xmm0, xmm1
  .if CARRY?
    OCall xsi.Crash, offset szGmWater
    ExitMethod
  .endif

  ;Limits of the plane. It is stronger if the flight is easy
  m2m r4Limit, $CReal4(4.2), eax                        ;[m/s]
  .if [xsi].Plane.bEasy != FALSE
    m2m r4Limit, $CReal4(6.5), eax
  .endif
  movss xmm0, [xsi].Plane.r4HitGear
  comiss xmm0, r4Limit
  .if !CARRY?
    OCall xsi.Crash, offset szGmHard
    ExitMethod
  .endif
  movss xmm0, [xsi].Plane.r4HitBody
  movss xmm1, [xsi].Plane.r4Scrape
  comiss xmm0, $CReal4(2.5)                             ;[m/s]
  .if CARRY?
    comiss xmm1, $CReal4(9.0)                           ;A slow scratch is allowed [m/s]
  .endif
  .if !CARRY?
    OCall xsi.Crash, offset szGmBody
    ExitMethod
  .endif

  ;Buildings of the airfield
  mov xdi, [xsi].pField
  GmProps xdi
  .while dLeft != 0
    movss xmm0, [xbx].FIELDPROP.r4Tall
    addss xmm0, [xdi].AIRFIELD.Pos.r4Y
    comiss xmm0, r4Low
    .if !CARRY?
      movss xmm0, [xsi].r4Side
      subss xmm0, [xbx].FIELDPROP.r4Side
      mulss xmm0, xmm0
      movss xmm1, [xsi].r4Along
      subss xmm1, [xbx].FIELDPROP.r4Along
      mulss xmm1, xmm1
      addss xmm0, xmm1
      movss xmm1, [xbx].FIELDPROP.r4Reach
      addss xmm1, $CReal4(2.0)                          ;The plane itself [m]
      mulss xmm1, xmm1
      comiss xmm0, xmm1
      .if CARRY?
        OCall xsi.Crash, offset szGmHouse
        ExitMethod
      .endif
    .endif
    add xbx, sizeof FIELDPROP
    dec dLeft
  .endw

  ;Farms and villages
  for Item, <X, Z>
    movss xmm0, [xsi].Plane.Pos.r4&Item
    addss xmm0, r4LdHalf
    mulss xmm0, $CReal4(0.00078125)                     ;1/1280: far chunk
    LandFloor
    ifidn <Item>, <X>
      mov sdCol, eax
    else
      mov sdRow, eax
    endif
  endm
  mov xdi, $invoke(LandChunkAt, [xsi].pLand, sdCol, sdRow, LAND_FAR)
  mov eax, sdCol
  mov ecx, sdRow
  .if eax == [xdi].LANDCHUNK.sdCol && ecx == [xdi].LANDCHUNK.sdRow
    m2m dLeft, [xdi].LANDCHUNK.dPropCount, eax
    lea xbx, [xdi].LANDCHUNK.Props
    .while dLeft != 0
      mov eax, [xbx].LANDPROP.dModel
      lea xdi, ModelReach
      lea xdi, [xdi + 8*xax]                            ;2 REAL4 per model
      movss xmm0, REAL4 ptr [xdi + 4]
      addss xmm0, [xbx].LANDPROP.Pos.r4Y
      comiss xmm0, r4Low
      .if !CARRY?
        NearThing [xbx].LANDPROP.Pos.r4X, [xbx].LANDPROP.Pos.r4Z, REAL4 ptr [xdi]
        .if CARRY?
          OCall xsi.Crash, offset szGmHouse
          ExitMethod
        .endif
      .endif
      add xbx, sizeof LANDPROP
      dec dLeft
    .endw
  .endif

  ;Trees
  for Item, <X, Z>
    movss xmm0, [xsi].Plane.Pos.r4&Item
    addss xmm0, r4LdHalf
    mulss xmm0, $CReal4(0.003125)                       ;1/320: near chunk
    LandFloor
    ifidn <Item>, <X>
      mov sdCol, eax
    else
      mov sdRow, eax
    endif
  endm
  mov xdi, $invoke(LandChunkAt, [xsi].pLand, sdCol, sdRow, LAND_NEAR)
  mov eax, sdCol
  mov ecx, sdRow
  .if eax == [xdi].LANDCHUNK.sdCol && ecx == [xdi].LANDCHUNK.sdRow
    m2m dLeft, [xdi].LANDCHUNK.dTrees, eax
    mov xbx, [xdi].LANDCHUNK.pTrees
    .while dLeft != 0
      movss xmm0, [xbx].LANDTREE.r4Size                 ;Top
      mulss xmm0, $CReal4(1.5)
      addss xmm0, [xbx].LANDTREE.Pos.r4Y
      comiss xmm0, r4Low
      .if !CARRY?
        NearThing [xbx].LANDTREE.Pos.r4X, [xbx].LANDTREE.Pos.r4Z, r4MtHalf
        .if CARRY?
          OCall xsi.Crash, offset szGmTree
          ExitMethod
        .endif
      .endif
      add xbx, sizeof LANDTREE
      dec dLeft
    .endw
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightGame.CheckLanding
; Purpose:    Watch the wheels and give points for a landing.
; Arguments:  Arg1: Time since the last picture.
; Return:     Nothing.

Method FlightGame.CheckLanding, uses xbx xdi xsi, r4Time:REAL4
  local r4Values[SCORE_PARTS]:REAL4, r4Angle:REAL4

  SetObject xsi
  .if [xsi].Plane.dWheels == 0
    m2m [xsi].r4WasAir, [xsi].Plane.r4InAir, eax
    .if [xsi].bTouched != FALSE
      movss xmm0, [xsi].r4WasAir
      comiss xmm0, $CReal4(6.0)                         ;[s]
      .if !CARRY?
        mov [xsi].bTouched, FALSE                       ;The plane flies again: the next touch is a new landing
      .endif
    .endif
    ExitMethod
  .endif
  .if [xsi].bFlown == FALSE || [xsi].bLanded != FALSE
    ExitMethod
  .endif

  mov xbx, [xsi].pField
  .if [xsi].dWasWheels == 0
    .if [xsi].bTouched == FALSE
      mov [xsi].bTouched, TRUE
      mov [xsi].dBounces, 0
      m2z [xsi].r4Sink
      m2m [xsi].r4TouchSide, [xsi].r4Side, eax
      movss xmm0, [xsi].r4Along
      mulss xmm0, [xsi].r4Way
      addss xmm0, [xbx].AIRFIELD.r4Lamps
      movss [xsi].r4TouchOut, xmm0
      movss xmm0, [xsi].Plane.Pose.AxisZ.r4X            ;Sine of the angle between nose and runway
      mulss xmm0, [xbx].AIRFIELD.r4Cosine
      movss xmm1, [xsi].Plane.Pose.AxisZ.r4Z
      mulss xmm1, [xbx].AIRFIELD.r4Sine
      subss xmm0, xmm1
      movss r4Angle, xmm0
      fld r4Angle
      fmul r4PnDeg                                      ;Small angle: sine = angle
      fabs
      fstp [xsi].r4TouchTurn
    .else
      movss xmm0, [xsi].r4WasAir
      comiss xmm0, $CReal4(0.35)                        ;A short hop does not count [s]
      .if !CARRY?
        inc [xsi].dBounces
      .endif
    .endif
  .endif
  .if [xsi].bTouched != FALSE
    movss xmm0, [xsi].r4Sink                            ;The hardest touch counts
    maxss xmm0, [xsi].Plane.r4HitGear
    movss [xsi].r4Sink, xmm0
  .endif

  movss xmm0, [xsi].Plane.r4Ground
  comiss xmm0, r4MtOne
  .if !CARRY? || [xsi].Plane.dWheels != 3
    ExitMethod                                          ;Still rolling
  .endif
  mov [xsi].bLanded, TRUE
  mov [xsi].bTouched, FALSE
  mov [xsi].bScored, FALSE
  c2m [xsi].pMessage, offset szGmLanded, xax
  m2m [xsi].r4Message, $CReal4(8.0), eax                ;[s]
  GmLoud SND_WELL, 0.6
  movss xmm0, [xsi].r4Side
  andps xmm0, OWORD ptr Mt16Abs
  subss xmm0, $CReal4(2.0)                              ;The middle of the plane may be a little outside [m]
  comiss xmm0, [xbx].AIRFIELD.r4Wide
  .if CARRY?
    movss xmm0, [xsi].r4Along
    andps xmm0, OWORD ptr Mt16Abs
    subss xmm0, $CReal4(5.0)
    comiss xmm0, [xbx].AIRFIELD.r4Half
    .if CARRY?
      mov [xsi].bScored, TRUE
    .endif
  .endif
  .if [xsi].bScored == FALSE
    ExitMethod
  .endif

  c2m [xsi].pMessage, offset szGmField, xax
  m2m [xsi].r4Message, $CReal4(20.0), eax               ;More to read [s]
  mov [xsi].dNewScore, TRUE
  m2m r4Values[4*SCORE_SOFT], [xsi].r4Sink, eax
  movss xmm0, [xsi].r4TouchSide
  andps xmm0, OWORD ptr Mt16Abs
  movss r4Values[4*SCORE_MIDDLE], xmm0
  movss xmm0, [xsi].r4TouchOut                          ;Best: 80 m behind the lamps
  subss xmm0, $CReal4(80.0)
  andps xmm0, OWORD ptr Mt16Abs
  movss r4Values[4*SCORE_PLACE], xmm0
  m2m r4Values[4*SCORE_STRAIGHT], [xsi].r4TouchTurn, eax
  cvtsi2ss xmm0, [xsi].dBounces
  movss r4Values[4*SCORE_ONCE], xmm0
  mov [xsi].dPoints, 0
  lea xdi, ScoreTable
  xor ecx, ecx
  .while ecx < SCORE_PARTS
    movss xmm0, r4Values[4*xcx]
    subss xmm0, REAL4 ptr [xdi + 4]
    xorps xmm2, xmm2
    maxss xmm0, xmm2
    mulss xmm0, REAL4 ptr [xdi + 8]
    movss xmm1, REAL4 ptr [xdi]
    subss xmm1, xmm0
    maxss xmm1, xmm2
    cvtss2si eax, xmm1
    mov [xsi + 4*xcx].$Obj(FlightGame).dScores, eax
    add [xsi].dPoints, eax
    add xdi, 12                                         ;3 x REAL4
    inc ecx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightGame.Crash
; Purpose:    End the flight.
; Arguments:  Arg1: -> Text with the reason.
; Return:     Nothing.

Method FlightGame.Crash, uses xsi, pText:POINTER
  SetObject xsi
  mov [xsi].dState, STATE_CRASH
  m2z [xsi].r4State
  m2m [xsi].pMessage, pText, xax
  mov [xsi].dHint, HINT_NONE
  mov [xsi].Plane.bRunning, FALSE
  m2z [xsi].Plane.r4Rps
  mov [xsi].dView, VIEW_BEHIND                          ;Look at it from outside
  mov [xsi].bCamReset, TRUE
  m2z [xsi].r4NextPuff
  GmLoud SND_CRASH, 1.0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightGame.Draw
; Purpose:    Draw plane, airfield, buildings and landscape. PlaceCamera must be called before.
; Arguments:  Arg1: -> D3RasterCamera.
; Return:     Nothing.

Method FlightGame.Draw, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera)
  local Pose:MODELPOSE, dLeft:DWORD, pLast:POINTER, pChunk:POINTER

  SetObject xsi
  mov xdi, pCam
  mov [xsi].dLamps, 0
  .if [xsi].dView == VIEW_COCKPIT
    OCall xsi.DrawCockpit, xdi
  .else
    OCall xdi::D3RasterCamera.BeginScene
    OCall xsi.DrawPlane, xdi
  .endif
  mov dLeft, 0
  .while dLeft < AIRFIELD_COUNT
    imul eax, dLeft, sizeof AIRFIELD
    lea xbx, Airfields
    add xbx, xax
    movss xmm0, [xbx].AIRFIELD.Pos.r4X
    subss xmm0, [xdi].$Obj(D3RasterCamera).Displacement.r4X
    mulss xmm0, xmm0
    movss xmm1, [xbx].AIRFIELD.Pos.r4Z
    subss xmm1, [xdi].$Obj(D3RasterCamera).Displacement.r4Z
    mulss xmm1, xmm1
    addss xmm0, xmm1
    comiss xmm0, $CReal4(4.0e7)                         ;Nothing to see from 6.3 km
    .if CARRY?
      OCall xsi.DrawField, xdi, xbx
    .endif
    inc dLeft
  .endw

  ;Farms and villages
  mov xbx, [xsi].pLand
  lea xbx, [xbx].$Obj(FlightLand).Chunks[NEAR_CHUNKS*sizeof(LANDCHUNK)]
  mov dLeft, FAR_CHUNKS
  .while dLeft != 0
    .if [xbx].LANDCHUNK.sdCol != LAND_EMPTY && [xbx].LANDCHUNK.dPropCount != 0
      movss xmm0, [xbx].LANDCHUNK.Middle.r4X
      subss xmm0, [xdi].$Obj(D3RasterCamera).Displacement.r4X
      mulss xmm0, xmm0
      movss xmm1, [xbx].LANDCHUNK.Middle.r4Z
      subss xmm1, [xdi].$Obj(D3RasterCamera).Displacement.r4Z
      mulss xmm1, xmm1
      addss xmm0, xmm1
      comiss xmm0, $CReal4(2.0e7)                       ;4.5 km
      .if CARRY?
        mov pChunk, xbx
        imul eax, [xbx].LANDCHUNK.dPropCount, sizeof LANDPROP
        lea xcx, [xbx].LANDCHUNK.Props
        add xax, xcx
        mov pLast, xax
        mov xbx, xcx
        .while xbx < pLast
          invoke PoseInit, addr Pose, addr [xbx].LANDPROP.Pos, r4MtOne
          invoke PoseAngles, addr Pose, [xbx].LANDPROP.r4Yaw, $CReal4(0.0), $CReal4(0.0)
          mov xcx, [xsi].pModels
          OCall xcx::FlightModels.Draw, xdi, [xbx].LANDPROP.dModel, addr Pose
          add xbx, sizeof LANDPROP
        .endw
        mov xbx, pChunk
      .endif
    .endif
    add xbx, sizeof LANDCHUNK
    dec dLeft
  .endw
  mov xax, [xsi].pLand
  OCall xax::FlightLand.Draw, xdi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightGame.CastShadow
; Purpose:    Calculate the shadow of the own plane.
; Arguments:  Arg1: -> FlightLight.
; Return:     Nothing.

Method FlightGame.CastShadow, uses xbx xdi xsi, pLight:POINTER
  local Pose:MODELPOSE, r4Part:REAL4, r4Slope:REAL4, Diff:D3Vector, pVerts:POINTER, pIndices:POINTER, dTris:DWORD

  SetObject xsi
  ;Shadow: the plane, projected to the ground along the light of the sun
  movss xmm0, [xsi].Plane.r4Clear
  comiss xmm0, $CReal4(120.0)                           ;[m]
  .if CARRY?
    s2s Pose, [xsi].Plane.Pose, xmm0, xmm1, xax, xcx
    lea xbx, LandTheme
    VDot [xbx].LANDTHEME.Sun, [xsi].Plane.Normal
    movss xmm3, r4MtMinusOne
    divss xmm3, xmm0
    movss r4Slope, xmm3
    for Axis_, <AxisX, AxisY, AxisZ>
      VDot Pose.Axis_, [xsi].Plane.Normal
      mulss xmm0, r4Slope
      movss r4Part, xmm0
      VMad Pose.Axis_, Pose.Axis_, [xbx].LANDTHEME.Sun, r4Part
    endm
    VSub Diff, Pose.Pos, [xsi].Plane.Spot
    VDot Diff, [xsi].Plane.Normal
    mulss xmm0, r4Slope
    movss r4Part, xmm0
    VMad Pose.Pos, Pose.Pos, [xbx].LANDTHEME.Sun, r4Part
    mov xax, [xsi].pModels
    mov xdi, [xax].$Obj(FlightModels).pData
    if MODEL_PLANE ne 0
      .err <The shape of the plane must be the first one>
    endif
    mov ecx, [xdi + 4].MODELHEADER.dVertOffset          ;4 = sizeof DWORD, number of models
    add xcx, xdi
    mov pVerts, xcx
    mov ecx, [xdi + 4].MODELHEADER.dIndexOffset
    add xcx, xdi
    mov pIndices, xcx
    m2m dTris, [xdi + 4].MODELHEADER.dTris, eax
    movss xmm0, [xsi].Plane.r4Clear                     ;Weaker far above the ground
    mulss xmm0, $CReal4(0.0083333)                      ;1/120 m
    movss xmm1, r4MtOne
    subss xmm1, xmm0
    mulss xmm1, $CReal4(0.58)
    movss r4Part, xmm1
    mov xcx, pLight
    OCall xcx::FlightLight.MakeShadow, pVerts, sizeof MODELVERTEX, pIndices, dTris, addr Pose, r4Part
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightGame.DrawCockpit
; Purpose:    Begin the picture with the cockpit.
; Arguments:  Arg1: -> D3RasterCamera.
; Return:     Nothing.
; Note:       The REAL4 numbers of the landscape are too coarse for parts that are 0.8 m away from the
;             eye. So the cockpit is drawn as if the camera were at the point 0, 0, 0.

Method FlightGame.DrawCockpit, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera)
  local Pose:MODELPOSE, Eye:D3Vector, dTris:DWORD, pTexture:POINTER

  SetObject xsi
  mov xdi, pCam
  VCopy Eye, [xdi].$Obj(D3RasterCamera).Displacement
  VCopy [xdi].$Obj(D3RasterCamera).Displacement, MtZero
  OCall xdi::D3RasterCamera.BeginScene
  s2s Pose, [xsi].Plane.Pose, xmm0, xmm1, xax, xcx
  VMad Pose.Pos, MtZero, Pose.AxisY, $CReal4(-0.52)     ;EYE_Y
  VMad Pose.Pos, Pose.Pos, Pose.AxisZ, $CReal4(0.05)    ;EYE_Z
  mov xcx, [xsi].pModels
  m2z [xcx].$Obj(FlightModels).r4Material               ;MAT_NONE: no haze
  mov xax, [xsi].pLand
  m2m [xcx].$Obj(FlightModels).pTexture, [xax].$Obj(FlightLand).pTextures[TEX_HULL*sizeof(POINTER)], xdx
  m2m pTexture, [xcx].$Obj(FlightModels).pTexture, xax
  mov xcx, [xsi].pCabin
  OCall xcx::FlightCabin.DrawCover, pCam, addr Pose, pTexture
  mov xcx, [xsi].pModels
  OCall xcx::FlightModels.Draw, xdi, MODEL_COWL, addr Pose
  mov xcx, [xsi].pModels
  m2m [xcx].$Obj(FlightModels).r4Material, $CReal4(128.0), eax  ;MAT_MODEL
  m2m dTris, [xdi].$Obj(D3RasterCamera).dTriCount, eax
  VCopy [xdi].$Obj(D3RasterCamera).Displacement, Eye
  OCall xdi::D3RasterCamera.BeginScene                  ;Uses the new place, the triangles still exist
  m2m [xdi].$Obj(D3RasterCamera).dTriCount, dTris, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightGame.DrawField
; Purpose:    Draw buildings, parked planes and lamps of an airfield.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: -> AIRFIELD.
; Return:     Nothing.

Method FlightGame.DrawField, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera), pPlace:POINTER
  local Pose:MODELPOSE, dLeft:DWORD, r4Angle:REAL4, r4Yaw:REAL4, r4Far:REAL4, r4Dir:REAL4, r4OffX:REAL4, r4OffZ:REAL4, dModel:DWORD
  local r4Gap:REAL4

  SetObject xsi
  mov xdi, pPlace
  GmProps xdi
  .while dLeft != 0
    movss xmm0, [xbx].FIELDPROP.r4Yaw
    addss xmm0, [xdi].AIRFIELD.r4Yaw
    .if [xbx].FIELDPROP.dModel == MODEL_SOCK
      movss xmm0, [xsi].r4SockYaw
    .endif
    movss r4Yaw, xmm0
    invoke FieldPlace, xdi, [xbx].FIELDPROP.r4Side, [xbx].FIELDPROP.r4Along
    movss r4OffX, xmm0
    movss r4OffZ, xmm1
    invoke PoseInit, addr Pose, addr [xdi].AIRFIELD.Pos, r4MtOne
    m2m Pose.Pos.r4X, r4OffX, eax
    m2m Pose.Pos.r4Z, r4OffZ, eax
    invoke PoseAngles, addr Pose, r4Yaw, $CReal4(0.0), $CReal4(0.0)
    .if [xbx].FIELDPROP.dModel == MODEL_PLANE
      movss xmm0, Pose.Pos.r4Y
      addss xmm0, $CReal4(1.27)                         ;On its wheels
      movss Pose.Pos.r4Y, xmm0
      movss xmm0, $CReal4(0.62)                         ;Another color
      movss Pose.r4TintR, xmm0
    .endif
    mov xcx, [xsi].pModels
    OCall xcx::FlightModels.Draw, pCam, [xbx].FIELDPROP.dModel, addr Pose
    add xbx, sizeof FIELDPROP
    dec dLeft
  .endw

  ;Lights at both edges of the runway, every 100 m. Grass: every 90 m
  invoke PoseInit, addr Pose, addr [xdi].AIRFIELD.Pos, r4MtOne
  invoke PoseAngles, addr Pose, [xdi].AIRFIELD.r4Yaw, $CReal4(0.0), $CReal4(0.0)
  mov ebx, 26
  mov dModel, 100
  .if [xdi].AIRFIELD.bLarge == FALSE
    mov ebx, 14
    mov dModel, 90
  .endif
  mov dLeft, ebx
  .while dLeft != 0
    dec dLeft
    mov eax, dLeft
    shr eax, 1
    mov ecx, ebx                                        ;Middle one = 0
    shr ecx, 2
    sub eax, ecx
    imul eax, dModel
    cvtsi2ss xmm0, eax
    movss r4Far, xmm0
    movss xmm0, [xdi].AIRFIELD.r4Wide
    addss xmm0, $CReal4(1.5)                            ;[m]
    test dLeft, 1
    .if ZERO?
      xorps xmm0, OWORD ptr Mt16Sign
    .endif
    movss r4Angle, xmm0
    invoke FieldPlace, xdi, r4Angle, r4Far
    movss Pose.Pos.r4X, xmm0
    movss Pose.Pos.r4Z, xmm1
    mov xcx, [xsi].pModels
    OCall xcx::FlightModels.Draw, pCam, MODEL_LIGHT, addr Pose
  .endw

  ;Four lamps for the approach at the end that is nearer to the camera.
  ;Each one has another angle: 2.8, 3.6, 4.4 and 5.2 degrees
  mov xbx, pCam
  invoke FieldLocal, xdi, [xbx].$Obj(D3RasterCamera).Displacement.r4X, [xbx].$Obj(D3RasterCamera).Displacement.r4Z
  m2m r4Dir, r4MtOne, eax
  xorps xmm2, xmm2
  comiss xmm1, xmm2
  .if !CARRY?
    m2m r4Dir, r4MtMinusOne, eax                        ;The camera is behind the far end
  .endif
  mulss xmm1, r4Dir
  xorps xmm1, OWORD ptr Mt16Sign
  subss xmm1, [xdi].AIRFIELD.r4Lamps
  movss r4Far, xmm1
  fld [xbx].$Obj(D3RasterCamera).Displacement.r4Y
  fsub [xdi].AIRFIELD.Pos.r4Y
  fld r4Far
  fpatan
  fmul r4PnDeg
  fstp r4Angle
  ;Larger in the distance, so that they can be seen
  movss xmm0, r4Far
  mulss xmm0, $CReal4(0.0011)
  maxss xmm0, r4MtOne
  minss xmm0, $CReal4(3.0)
  movss Pose.Scale.r4X, xmm0
  movss Pose.Scale.r4Y, xmm0
  movss Pose.Scale.r4Z, xmm0
  ;Also the distance between them: they stay separate up to 3 km
  movss xmm0, r4Far
  mulss xmm0, $CReal4(0.002)
  maxss xmm0, r4MtOne
  minss xmm0, $CReal4(6.0)
  mulss xmm0, $CReal4(4.0)
  movss r4Gap, xmm0
  mov dLeft, 0
  .while dLeft < 4
    mov eax, dLeft
    sub eax, 3
    cvtsi2ss xmm0, eax
    mulss xmm0, r4Gap
    subss xmm0, $CReal4(26.0)                           ;Left of the runway [m]
    mulss xmm0, r4Dir
    movss r4OffX, xmm0
    movss xmm0, [xdi].AIRFIELD.r4Lamps
    mulss xmm0, r4Dir
    xorps xmm0, OWORD ptr Mt16Sign
    movss r4OffZ, xmm0
    invoke FieldPlace, xdi, r4OffX, r4OffZ
    movss Pose.Pos.r4X, xmm0
    movss Pose.Pos.r4Z, xmm1
    cvtsi2ss xmm0, dLeft                                ;The right one becomes white last
    mulss xmm0, $CReal4(0.8)
    addss xmm0, $CReal4(2.8)
    m2m Pose.r4TintR, $CReal4(1.0), eax
    m2m Pose.r4TintG, $CReal4(0.10), eax                ;Red
    m2m Pose.r4TintB, $CReal4(0.06), eax
    comiss xmm0, r4Angle
    .if CARRY?
      m2m Pose.r4TintG, r4MtOne, eax                    ;White
      m2m Pose.r4TintB, r4MtOne, eax
    .endif
    mov xcx, [xsi].pModels
    OCall xcx::FlightModels.Draw, pCam, MODEL_LAMP, addr Pose
    ;Its light, see DrawSprites
    imul eax, [xsi].dLamps, sizeof LIGHTSPOT
    lea xbx, [xsi].Lamps
    add xbx, xax
    inc [xsi].dLamps
    VCopy [xbx].LIGHTSPOT.Pos, Pose.Pos
    movss xmm0, Pose.Scale.r4Y
    mulss xmm0, r4MtHalf                                ;Middle of the lamp [m]
    addss xmm0, Pose.Pos.r4Y
    movss [xbx].LIGHTSPOT.Pos.r4Y, xmm0
    movss xmm0, r4Dir                                   ;Direction of the approach
    xorps xmm0, OWORD ptr Mt16Sign
    movss xmm1, xmm0
    mulss xmm0, [xdi].AIRFIELD.r4Sine
    movss [xbx].LIGHTSPOT.r4OutX, xmm0
    mulss xmm1, [xdi].AIRFIELD.r4Cosine
    movss [xbx].LIGHTSPOT.r4OutZ, xmm1
    m2z [xbx].LIGHTSPOT.r4Back
    movss xmm0, r4Gap
    mulss xmm0, $CReal4(0.34)                           ;They do not touch each other
    movss [xbx].LIGHTSPOT.r4Size, xmm0
    m2m [xbx].LIGHTSPOT.r4Least, $CReal4(1.2), eax
    mov [xbx].LIGHTSPOT.dColor, 00FF1C10h               ;Red
    movss xmm0, Pose.r4TintG
    comiss xmm0, r4MtHalf
    .if !CARRY?
      mov [xbx].LIGHTSPOT.dColor, 00FFFFFFh
    .endif
    inc dLeft
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightGame.DrawLights
; Purpose:    Draw shining lights. From far they stay larger than they are, so that they can be seen.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: -> LIGHTSPOTs.
;             Arg3: Number of them.
; Return:     Nothing.

Method FlightGame.DrawLights, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera), pSpots:POINTER, dCount:DWORD
  local Pt[4]:REAL4, r4Dist:REAL4, r4Strong:REAL4, r4Size:REAL4, r4Pixel:REAL4, r4DX:REAL4, r4DZ:REAL4

  SetObject xsi
  mov xdi, pCam
  mov xbx, pSpots
  cvtsi2ss xmm0, [xdi].$Obj(D3RasterCamera).dSizeY
  mulss xmm0, $CReal4(0.00138889)                       ;1/720
  movss r4Pixel, xmm0
  .while dCount != 0
    for Item, <X, Z>
      movss xmm0, [xdi].$Obj(D3RasterCamera).Displacement.r4&Item
      subss xmm0, [xbx].LIGHTSPOT.Pos.r4&Item
      movss r4D&Item, xmm0
    endm
    mulss xmm0, xmm0
    movss xmm1, r4DX
    mulss xmm1, xmm1
    addss xmm0, xmm1
    addss xmm0, r4MtOne                                 ;Not zero
    sqrtss xmm0, xmm0
    movss r4Dist, xmm0
    comiss xmm0, $CReal4(9000.0)                        ;[m]
    .if CARRY?
      .if $invoke(ScreenPoint, xdi, addr [xbx].LIGHTSPOT.Pos, addr Pt) != FALSE
        invoke MtSmooth, r4Dist, $CReal4(4500.0), $CReal4(9000.0)
        movss xmm1, r4MtOne
        subss xmm1, xmm0
        movss r4Strong, xmm1
        invoke MtSmooth, [xdi].$Obj(D3RasterCamera).Displacement.r4Y, $CReal4(650.0), $CReal4(900.0)
        movss xmm1, r4MtOne                             ;Not through the clouds
        subss xmm1, xmm0
        mulss xmm1, r4Strong
        movss xmm0, r4DX                                ;Cosine of the angle to the main direction
        mulss xmm0, [xbx].LIGHTSPOT.r4OutX
        movss xmm2, r4DZ
        mulss xmm2, [xbx].LIGHTSPOT.r4OutZ
        addss xmm0, xmm2
        divss xmm0, r4Dist
        mulss xmm0, $CReal4(2.5)                        ;Full strength up to 66 degrees
        maxss xmm0, [xbx].LIGHTSPOT.r4Back
        minss xmm0, r4MtOne
        mulss xmm0, xmm1
        movss r4Strong, xmm0
        movss xmm0, [xbx].LIGHTSPOT.r4Size
        mulss xmm0, Pt[12]
        movss xmm1, [xbx].LIGHTSPOT.r4Least
        mulss xmm1, r4Pixel
        maxss xmm0, xmm1
        movss r4Size, xmm0
        movss xmm0, Pt[8]                               ;The ground is less exact in the distance
        mulss xmm0, $CReal4(0.97)
        movss Pt[8], xmm0
        invoke LightDraw, xdi, Pt[0], Pt[4], r4Size, Pt[8], [xbx].LIGHTSPOT.dColor, r4Strong
      .endif
    .endif
    add xbx, sizeof LIGHTSPOT
    dec dCount
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightGame.DrawPlane
; Purpose:    Draw the own plane.
; Arguments:  Arg1: -> D3RasterCamera.
; Return:     Nothing.

Method FlightGame.DrawPlane, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera)
  local Pose:MODELPOSE, r4Sine:REAL4, r4Cosine:REAL4

  SetObject xsi
  mov xdi, pCam
  mov xcx, [xsi].pModels
  OCall xcx::FlightModels.Draw, xdi, MODEL_PLANE, addr [xsi].Plane.Pose
  movss xmm0, [xsi].Plane.r4Rps
  comiss xmm0, $CReal4(9.0)                             ;Faster: DrawSprites
  .if CARRY?
    s2s Pose, [xsi].Plane.Pose, xmm0, xmm1, xax, xcx
    SinCos [xsi].r4Turned, r4Sine, r4Cosine
    VMad Pose.Pos, Pose.Pos, Pose.AxisZ, $CReal4(2.40)  ;Place of the propeller
    VMad Pose.AxisX, MtZero, [xsi].Plane.Pose.AxisX, r4Cosine
    VMad Pose.AxisX, Pose.AxisX, [xsi].Plane.Pose.AxisY, r4Sine
    VCross Pose.AxisY, Pose.AxisZ, Pose.AxisX
    mov xcx, [xsi].pModels
    OCall xcx::FlightModels.Draw, xdi, MODEL_PROP, addr Pose
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightGame.DrawSprites
; Purpose:    Mix lights, the turning propeller and the smoke into the finished picture.
; Arguments:  Arg1: -> D3RasterCamera.
; Return:     Nothing.

Method FlightGame.DrawSprites, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera)
  local Point:D3Vector, Pt[4]:REAL4, r4Wide:REAL4, r4High:REAL4, dLeft:DWORD, sdPower:SDWORD, pMask:POINTER

  SetObject xsi
  mov xdi, pCam
  OCall xsi.DrawLights, xdi, addr [xsi].Spots, [xsi].dSpots
  OCall xsi.DrawLights, xdi, addr [xsi].Lamps, [xsi].dLamps
  .if [xsi].dView == VIEW_BEHIND
    movss xmm0, [xsi].Plane.r4Rps
    comiss xmm0, $CReal4(9.0)
    .if !CARRY?
      invoke PosePoint, addr Point, addr [xsi].Plane.Pose, $CReal4(0.0), $CReal4(0.02), $CReal4(2.40)
      .if $invoke(ScreenPoint, xdi, addr Point, addr Pt) != FALSE
        ;From the side the disc is narrow. Its radius is 0.95 m
        VSub Point, Point, [xdi].$Obj(D3RasterCamera).Displacement
        VNormal Point
        VDot Point, [xsi].Plane.Pose.AxisZ
        andps xmm0, OWORD ptr Mt16Abs
        maxss xmm0, $CReal4(0.08)
        movss xmm1, Pt[12]
        mulss xmm1, $CReal4(0.95)
        movss r4High, xmm1
        mulss xmm0, xmm1
        movss r4Wide, xmm0
        mov xax, [xsi].pMasks
        add xax, MASK_PROP*MASK_BYTES
        mov pMask, xax
        invoke SpriteDraw, xdi, pMask, Pt[0], Pt[4], r4Wide, r4High, Pt[8], 00303034h, 110, FALSE
      .endif
    .endif
  .endif

  lea xbx, [xsi].Puffs
  mov dLeft, SMOKE_COUNT
  .while dLeft != 0
    movss xmm0, [xbx].SMOKEPUFF.r4Age
    xorps xmm1, xmm1
    comiss xmm0, xmm1
    .if !CARRY?
      .if $invoke(ScreenPoint, xdi, addr [xbx].SMOKEPUFF.Pos, addr Pt) != FALSE
        movss xmm0, Pt[12]
        mulss xmm0, [xbx].SMOKEPUFF.r4Size
        movss r4Wide, xmm0
        movss xmm0, $CReal4(7.0)                        ;Life of a puff [s]
        subss xmm0, [xbx].SMOKEPUFF.r4Age
        mulss xmm0, $CReal4(26.0)                       ;Strength at the start: 182 of 256
        cvttss2si eax, xmm0
        mov sdPower, eax
        m2m pMask, [xsi].pMasks, xax
        invoke SpriteDraw, xdi, pMask, Pt[0], Pt[4], r4Wide, r4Wide, Pt[8], 0055565Ah, sdPower, FALSE
      .endif
    .endif
    add xbx, sizeof SMOKEPUFF
    dec dLeft
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightGame.FindField
; Purpose:    Find the nearest airfield and the place of the plane there.
; Arguments:  None.
; Return:     Nothing. pField, r4Side, r4Along and r4Way are set.

Method FlightGame.FindField, uses xsi
  SetObject xsi
  mov [xsi].pField, $invoke(FieldNear, [xsi].Plane.Pos.r4X, [xsi].Plane.Pos.r4Z)
  invoke FieldLocal, [xsi].pField, [xsi].Plane.Pos.r4X, [xsi].Plane.Pos.r4Z
  movss [xsi].r4Side, xmm0
  movss [xsi].r4Along, xmm1
  mov xcx, [xsi].pField
  movss xmm0, [xsi].Plane.Pose.AxisZ.r4X
  mulss xmm0, [xcx].AIRFIELD.r4Sine
  movss xmm1, [xsi].Plane.Pose.AxisZ.r4Z
  mulss xmm1, [xcx].AIRFIELD.r4Cosine
  addss xmm0, xmm1
  m2m [xsi].r4Way, r4MtOne, eax
  xorps xmm1, xmm1
  comiss xmm0, xmm1
  .if CARRY?
    m2m [xsi].r4Way, r4MtMinusOne, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightGame.FindHint
; Purpose:    Choose the next advice for the pilot.
; Arguments:  None.
; Return:     Nothing. dHint = HINT_xxx.

Method FlightGame.FindHint, uses xbx xsi
  local r4Angle:REAL4, r4Out:REAL4

  SetObject xsi
  mov xbx, [xsi].pField
  mov [xsi].dHint, HINT_NONE
  .if [xsi].dState != STATE_FLY || [xsi].dStart == START_DEMO
    ExitMethod
  .endif
  movss xmm2, [xsi].Plane.r4Speed
  movss xmm3, [xsi].Plane.r4Throttle
  movss xmm4, [xsi].Plane.r4Clear
  .if [xsi].bFlown == FALSE
    comiss xmm3, $CReal4(0.95)
    .if CARRY?
      mov [xsi].dHint, HINT_FULL
      ExitMethod
    .endif
    mov [xsi].dHint, HINT_STRAIGHT
    comiss xmm2, $CReal4(28.0)                          ;[m/s]
    .if !CARRY?
      mov [xsi].dHint, HINT_PULL
    .endif
    ExitMethod
  .endif

  .if [xsi].Plane.dWheels != 0
    mov [xsi].dHint, HINT_BRAKE
    movss xmm2, [xsi].Plane.r4Ground
    comiss xmm2, $CReal4(1.0)
    .if CARRY?
      mov [xsi].dHint, HINT_PARKED
    .endif
    ExitMethod
  .endif

  comiss xmm2, $CReal4(29.0)                            ;Almost too slow
  .if CARRY?
    comiss xmm4, $CReal4(12.0)
    .if !CARRY?
      mov [xsi].dHint, HINT_SLOW
      ExitMethod
    .endif
  .endif

  ;Approach: behind the beginning of the runway, in its direction, less than 5 km
  movss xmm0, [xsi].r4Along
  mulss xmm0, [xsi].r4Way
  addss xmm0, [xbx].AIRFIELD.r4Lamps
  xorps xmm0, OWORD ptr Mt16Sign
  movss r4Out, xmm0
  xorps xmm1, xmm1
  comiss xmm0, xmm1
  .if !CARRY?
    comiss xmm0, $CReal4(5000.0)
    .if CARRY?
      mulss xmm0, $CReal4(0.35)                         ;In a sector of 20 degrees to each side
      addss xmm0, $CReal4(20.0)
      movss xmm1, [xsi].r4Side
      andps xmm1, OWORD ptr Mt16Abs
      comiss xmm1, xmm0
      .if CARRY?
        movss xmm0, [xsi].Plane.Pose.AxisZ.r4X         ;Less than 37 degrees from the direction of the runway
        mulss xmm0, [xbx].AIRFIELD.r4Sine
        movss xmm1, [xsi].Plane.Pose.AxisZ.r4Z
        mulss xmm1, [xbx].AIRFIELD.r4Cosine
        addss xmm0, xmm1
        andps xmm0, OWORD ptr Mt16Abs
        comiss xmm0, $CReal4(0.8)
        .if !CARRY?
          comiss xmm4, $CReal4(9.0)
          .if CARRY?
            mov [xsi].dHint, HINT_FLARE
            ExitMethod
          .endif
          fld [xsi].Plane.Pos.r4Y
          fsub [xbx].AIRFIELD.Pos.r4Y
          fld r4Out
          fpatan
          fmul r4PnDeg
          fstp r4Angle
          movss xmm0, r4Angle
          mov [xsi].dHint, HINT_LAMPS
          comiss xmm0, $CReal4(2.8)
          .if CARRY?
            mov [xsi].dHint, HINT_LOW
          .else
            comiss xmm0, $CReal4(5.2)
            .if !CARRY?
              mov [xsi].dHint, HINT_HIGH
            .endif
          .endif
          ExitMethod
        .endif
      .endif
    .endif
  .endif

  comiss xmm4, $CReal4(9.0)
  .if CARRY?
    movss xmm0, [xsi].r4Side
    andps xmm0, OWORD ptr Mt16Abs
    movss xmm1, [xsi].r4Along
    andps xmm1, OWORD ptr Mt16Abs
    comiss xmm0, $CReal4(20.0)
    .if CARRY?
      comiss xmm1, [xbx].AIRFIELD.r4Half
    .endif
    .if CARRY?
      comiss xmm3, $CReal4(0.5)
      .if CARRY?
        mov [xsi].dHint, HINT_FLARE                     ;Above the runway without power
        ExitMethod
      .endif
    .endif
  .endif
  .if [xsi].dStart == START_RUNWAY
    movss xmm0, [xsi].Plane.r4InAir
    comiss xmm0, $CReal4(25.0)                          ;[s]
    .if CARRY?
      mov [xsi].dHint, HINT_CLIMB
    .else
      comiss xmm0, $CReal4(45.0)
      .if CARRY?
        mov [xsi].dHint, HINT_CRUISE
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightGame.Guide
; Purpose:    Easy and wind: calculate the bank that leads the plane to the middle line of the runway.
; Arguments:  None.
; Return:     Nothing. Plane.bGuide, r4GuideRoll and r4GuideYaw are set.
; Note:       Only during the approach, on the runway and as long as the player does not turn away.

Method FlightGame.Guide, uses xbx xsi
  local r4Cross:REAL4, r4Drift:REAL4

  SetObject xsi
  mov [xsi].Plane.bGuide, FALSE
  .if [xsi].Plane.bWindy == FALSE || [xsi].Plane.bEasy == FALSE || [xsi].dStart == START_DEMO
    ExitMethod
  .endif
  mov xbx, [xsi].pField
  movss xmm0, [xsi].r4Side                              ;Seen from the pilot: positive = right of the middle line
  mulss xmm0, [xsi].r4Way
  movss r4Cross, xmm0
  andps xmm0, OWORD ptr Mt16Abs
  comiss xmm0, $CReal4(150.0)                           ;[m]
  jae @@Exit
  movss xmm0, [xsi].r4Along
  mulss xmm0, [xsi].r4Way
  comiss xmm0, [xbx].AIRFIELD.r4Half                    ;Behind the runway
  jae @@Exit
  comiss xmm0, $CReal4(-3400.0)                         ;Too far away [m]
  jb @@Exit
  movss xmm0, [xsi].Plane.Pose.AxisZ.r4X                ;Less than 37 degrees from its direction
  mulss xmm0, [xbx].AIRFIELD.r4Sine
  movss xmm1, [xsi].Plane.Pose.AxisZ.r4Z
  mulss xmm1, [xbx].AIRFIELD.r4Cosine
  addss xmm0, xmm1
  andps xmm0, OWORD ptr Mt16Abs
  comiss xmm0, $CReal4(0.8)
  jb @@Exit
  movss xmm0, [xsi].Plane.r4HoldRoll                    ;The player turns
  andps xmm0, OWORD ptr Mt16Abs
  comiss xmm0, $CReal4(0.17)                            ;[rad]
  jae @@Exit

  mov [xsi].Plane.bGuide, TRUE
  movss xmm0, [xsi].Plane.Vel.r4X                       ;Speed to the side
  mulss xmm0, [xbx].AIRFIELD.r4Cosine
  movss xmm1, [xsi].Plane.Vel.r4Z
  mulss xmm1, [xbx].AIRFIELD.r4Sine
  subss xmm0, xmm1
  mulss xmm0, [xsi].r4Way
  movss r4Drift, xmm0
  mulss xmm0, $CReal4(-0.0204)                          ;-(0.01*side + 0.2*speed)/9.81
  movss xmm1, r4Cross
  mulss xmm1, $CReal4(-0.00102)
  addss xmm0, xmm1
  movss xmm1, [xsi].Plane.r4Speed                       ;Bank against the side wind
  mulss xmm1, xmm1
  mulss xmm1, [xsi].Plane.r4Beta
  mulss xmm1, $CReal4(0.00035)
  addss xmm0, xmm1
  maxss xmm0, $CReal4(-0.14)
  minss xmm0, $CReal4(0.14)
  movss [xsi].Plane.r4GuideRoll, xmm0

  xorps xmm0, xmm0
  .if [xsi].Plane.dWheels != 0                          ;On the ground: steer to the middle line
    movss xmm0, r4Cross
    mulss xmm0, $CReal4(-0.02)
    movss xmm1, r4Drift
    mulss xmm1, $CReal4(-0.03)
    addss xmm0, xmm1
    maxss xmm0, $CReal4(-0.2)
    minss xmm0, $CReal4(0.2)
  .endif
  addss xmm0, [xbx].AIRFIELD.r4Yaw
  xorps xmm1, xmm1
  comiss xmm1, [xsi].r4Way
  .if !CARRY?
    addss xmm0, $CReal4(3.1415927)                      ;Lands from the other end
  .endif
  movss [xsi].Plane.r4GuideYaw, xmm0
@@Exit:
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightGame.Init
; Purpose:    Initialize the object.
; Arguments:  Arg1: -> Owner object.
;             Arg2: -> FlightLand.
;             Arg3: -> FlightModels.
;             Arg4: -> SoundMixer or NULL.
; Return:     Nothing. pMasks = NULL if it failed.

Method FlightGame.Init, uses xsi, pOwner:POINTER, pGround:POINTER, pShapes:POINTER, pMixer:POINTER
  SetObject xsi
  ACall xsi.Init, pOwner
  m2m [xsi].pLand, pGround, xax
  m2m [xsi].pModels, pShapes, xax
  m2m [xsi].pSound, pMixer, xax
  OCall [xsi].Plane::FlightPlane.Init, xsi, pGround
  invoke FindResource, 0, $OfsCStr("SPRITES"), RT_RCDATA
  .if xax != 0
    invoke LoadResource, 0, xax
    invoke LockResource, xax
    mov [xsi].pMasks, xax
  .endif
  mov xax, [xsi].pModels
  OCall xax::FlightModels.SetLight, offset LandTheme
  mov [xsi].dSeed, $32($invoke(GetTickCount))            ;Each start has another wind
  OCall xsi.MakeLights
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightGame.MakeLights
; Purpose:    Place the lights of all airfields: a white line of 420 m that leads to each end of the
;             runway, with a cross line, green lights at the beginning and white ones at both edges.
;             The field of grass has a line of 180 m without the cross line.
; Arguments:  None.
; Return:     Nothing.

Method FlightGame.MakeLights, uses xbx xdi xsi
  local dLeft:DWORD, r4Dir:REAL4, r4Side:REAL4, r4Along:REAL4, r4Step:REAL4, dPairs:DWORD, dLine:DWORD

  SetObject xsi
  mov [xsi].dSpots, 0
  lea xdi, Airfields
  mov dLeft, AIRFIELD_COUNT
  .while dLeft != 0
    mov dLine, 14
    mov dPairs, 6                                       ;Pairs of lights from the middle to each end
    m2m r4Step, $CReal4(100.0), eax
    .if [xdi].AIRFIELD.bLarge == FALSE
      mov dLine, 6
      mov dPairs, 3
      m2m r4Step, $CReal4(90.0), eax
    .endif
    m2m r4Dir, r4MtOne, eax
    .while TRUE                                         ;Both ends
      ;Line that leads to the runway, every 30 m
      xor ebx, ebx
      .while ebx < dLine
        inc ebx
        imul eax, ebx, 30
        cvtsi2ss xmm0, eax
        addss xmm0, [xdi].AIRFIELD.r4Half
        mulss xmm0, r4Dir
        movss r4Along, xmm0
        OCall xsi.AddSpot, xdi, $CReal4(0.0), r4Along, r4Dir, $CReal4(0.3), $CReal4(1.4), 00FFFFF4h
        .if ebx == 10 && [xdi].AIRFIELD.bLarge != FALSE ;Cross line at 300 m
          for Item, <-18.0, -12.0, -6.0, 6.0, 12.0, 18.0>
            OCall xsi.AddSpot, xdi, $CReal4(Item), r4Along, r4Dir, $CReal4(0.3), $CReal4(1.4), 00FFFFF4h
          endm
        .endif
      .endw
      ;Beginning of the runway
      movss xmm0, [xdi].AIRFIELD.r4Half
      addss xmm0, $CReal4(3.0)
      mulss xmm0, r4Dir
      movss r4Along, xmm0
      for Item, <-12.5, -7.5, -2.5, 2.5, 7.5, 12.5>
        OCall xsi.AddSpot, xdi, $CReal4(Item), r4Along, r4Dir, $CReal4(0.0), $CReal4(1.1), 0030FF60h
      endm
      ;Edges
      xor ebx, ebx                                      ;0: pair in the middle, only once
      movss xmm0, r4Dir
      comiss xmm0, r4MtOne
      .if !ZERO?
        inc ebx
      .endif
      .while ebx <= dPairs
        cvtsi2ss xmm0, ebx
        mulss xmm0, r4Step
        mulss xmm0, r4Dir
        movss r4Along, xmm0
        movss xmm0, [xdi].AIRFIELD.r4Wide
        addss xmm0, $CReal4(1.5)                        ;[m]
        movss r4Side, xmm0
        OCall xsi.AddSpot, xdi, r4Side, r4Along, r4Dir, r4MtOne, $CReal4(0.8), 00FFF6D8h
        movss xmm0, r4Side
        xorps xmm0, OWORD ptr Mt16Sign
        movss r4Side, xmm0
        OCall xsi.AddSpot, xdi, r4Side, r4Along, r4Dir, r4MtOne, $CReal4(0.8), 00FFF6D8h
        inc ebx
      .endw
      movss xmm0, r4Dir
      comiss xmm0, r4MtOne
      .break .if !ZERO?
      m2m r4Dir, r4MtMinusOne, eax
    .endw
    add xdi, sizeof AIRFIELD
    dec dLeft
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightGame.MakeSounds
; Purpose:    Set the lasting sounds: engine, wind, stall warning and wheels.
; Arguments:  None.
; Return:     Nothing.

Method FlightGame.MakeSounds, uses xbx xsi
  local r4Loud:REAL4, r4High:REAL4

  SetObject xsi
  mov xbx, [xsi].pSound
  .if xbx == NULL
    ExitMethod
  .endif
  ;Engine: the pitch follows the propeller
  movss xmm0, [xsi].Plane.r4Rps
  mulss xmm0, $CReal4(0.0263)                           ;1.0 at 38 turns per second
  movss r4High, xmm0
  movss xmm0, [xsi].Plane.r4Throttle
  mulss xmm0, $CReal4(0.34)
  addss xmm0, $CReal4(0.20)
  .if [xsi].Plane.bRunning == FALSE
    xorps xmm0, xmm0
  .endif
  movss r4Loud, xmm0
  OCall xbx::SoundMixer.PlayLoop, 0, SND_ENGINE, r4Loud, $CReal4(0.0), r4High

  ;Wind: with the square of the speed
  movss xmm0, [xsi].Plane.r4Speed
  mulss xmm0, $CReal4(0.0143)                           ;1.0 at 70 m/s
  movss xmm1, xmm0
  mulss xmm0, xmm0
  mulss xmm0, $CReal4(0.55)
  minss xmm0, $CReal4(0.8)
  mulss xmm1, $CReal4(0.6)
  addss xmm1, $CReal4(0.6)
  .if [xsi].dState != STATE_FLY
    xorps xmm0, xmm0
  .endif
  movss r4Loud, xmm0
  movss r4High, xmm1
  OCall xbx::SoundMixer.PlayLoop, 1, SND_WIND, r4Loud, $CReal4(0.0), r4High

  ;Horn shortly before the stall
  m2z r4Loud
  .if [xsi].Plane.dWheels == 0 && [xsi].dState == STATE_FLY
    movss xmm0, [xsi].Plane.r4Flap
    mulss xmm0, $CReal4(-0.045)
    addss xmm0, $CReal4(0.225)                          ;[rad], the stall begins at 0.275
    comiss xmm0, [xsi].Plane.r4Alpha
    .if CARRY?
      m2m r4Loud, $CReal4(0.35), eax
    .endif
  .endif
  OCall xbx::SoundMixer.PlayLoop, 2, SND_HORN, r4Loud, $CReal4(0.0), $CReal4(1.0)

  ;Wheels
  xorps xmm0, xmm0
  .if [xsi].Plane.dWheels != 0 && [xsi].dState == STATE_FLY
    movss xmm0, [xsi].Plane.r4Ground
    mulss xmm0, $CReal4(0.022)
    minss xmm0, $CReal4(0.6)
  .endif
  movss r4Loud, xmm0
  addss xmm0, $CReal4(0.6)
  movss r4High, xmm0
  OCall xbx::SoundMixer.PlayLoop, 3, SND_ROLL, r4Loud, $CReal4(0.0), r4High
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightGame.MakeWind
; Purpose:    Calculate the wind at the plane.
; Arguments:  Arg1: Time since the last picture.
; Return:     Nothing.

Method FlightGame.MakeWind, uses xbx xsi, r4Time:REAL4
  local r4Sine:REAL4, r4Cosine:REAL4, r4Ahead:REAL4, r4Side:REAL4, r4Up:REAL4, r4Gust:REAL4, r4Speed:REAL4

  SetObject xsi
  movss xmm0, [xsi].r4WindTime
  addss xmm0, r4Time
  movss [xsi].r4WindTime, xmm0
  mov eax, [xsi].dWind
  lea xbx, WindTable
  lea xbx, [xbx + 8*xax]                                ;2 x REAL4
  mov ecx, FALSE
  .if eax != WIND_CALM
    inc ecx
  .endif
  mov [xsi].Plane.bWindy, ecx
  SinCos [xsi].r4WindYaw, r4Sine, r4Cosine
  movss xmm0, REAL4 ptr [xbx]
  movss xmm1, xmm0
  mulss xmm0, r4Sine
  mulss xmm1, r4Cosine
  movss [xsi].WindMean.r4X, xmm0
  movss [xsi].WindMean.r4Z, xmm1

  ;Weaker near the ground: 65 % there, 100 % from 150 m up
  movss xmm0, [xsi].Plane.r4Clear
  xorps xmm1, xmm1
  maxss xmm0, xmm1
  mulss xmm0, $CReal4(0.0023333)                        ;0.35/150 m
  addss xmm0, $CReal4(0.65)
  minss xmm0, r4MtOne
  mulss xmm0, REAL4 ptr [xbx]
  movss r4Speed, xmm0
  mulss xmm0, REAL4 ptr [xbx + 4]
  addss xmm0, xmm0                                      ;The noise minus 0.5 has the range -0.5..0.5
  movss r4Gust, xmm0
  invoke MtNoise, [xsi].r4WindTime, $CReal4(0.0), $CReal4(0.35), 21
  subss xmm0, r4MtHalf
  mulss xmm0, r4Gust
  addss xmm0, r4Speed
  movss r4Ahead, xmm0
  invoke MtNoise, [xsi].r4WindTime, $CReal4(0.0), $CReal4(1.3), 22 ;Short ones
  subss xmm0, r4MtHalf
  mulss xmm0, r4Gust
  mulss xmm0, $CReal4(0.35)
  addss xmm0, r4Ahead
  movss r4Ahead, xmm0
  invoke MtNoise, [xsi].r4WindTime, $CReal4(0.0), $CReal4(0.5), 23
  subss xmm0, r4MtHalf
  mulss xmm0, r4Gust
  mulss xmm0, $CReal4(0.6)
  movss r4Side, xmm0
  invoke MtNoise, [xsi].r4WindTime, $CReal4(0.0), $CReal4(0.8), 24
  subss xmm0, r4MtHalf
  mulss xmm0, r4Gust
  movss xmm1, [xsi].Plane.r4Clear                       ;The ground stops the air: nothing up or down there
  mulss xmm1, $CReal4(0.02)                             ;1/50 m
  xorps xmm2, xmm2
  maxss xmm1, xmm2
  minss xmm1, $CReal4(0.6)
  mulss xmm0, xmm1
  movss r4Up, xmm0

  movss xmm0, r4Ahead
  mulss xmm0, r4Sine
  movss xmm1, r4Side
  mulss xmm1, r4Cosine
  addss xmm0, xmm1
  movss [xsi].Plane.Wind.r4X, xmm0
  m2m [xsi].Plane.Wind.r4Y, r4Up, eax
  movss xmm0, r4Ahead
  mulss xmm0, r4Cosine
  movss xmm1, r4Side
  mulss xmm1, r4Sine
  subss xmm0, xmm1
  movss [xsi].Plane.Wind.r4Z, xmm0
  .if [xsi].dWind != WIND_CALM
    fld [xsi].Plane.Wind.r4X                            ;The windsocks follow the gusts too
    fld [xsi].Plane.Wind.r4Z
    fpatan
    fstp [xsi].r4SockYaw
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightGame.PlaceCamera
; Purpose:    Set the view: from the seat of the pilot or from behind.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: Time since the last picture.
; Return:     Nothing.

Method FlightGame.PlaceCamera, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera), r4Time:REAL4
  local Pose:MODELPOSE, Head:MODELPOSE, Eye:D3Vector, r4Yaw:REAL4, r4Pitch:REAL4, r4Step:REAL4, r4Out:REAL4

  SetObject xsi
  mov xdi, pCam
  .if [xsi].dView == VIEW_COCKPIT
    m2m [xdi].$Obj(D3RasterCamera).r4ViewTan, $CReal4(0.60), eax ;Half of the picture = 31 degrees
    movss xmm0, [xsi].r4LookY
    subss xmm0, $CReal4(0.0872665)                      ;The normal view is 5 degrees down
    movss r4Pitch, xmm0
    invoke PoseInit, addr Head, addr [xsi].Plane.Pos, r4MtOne
    invoke PoseAngles, addr Head, [xsi].r4LookX, r4Pitch, $CReal4(0.0)
    ;From the system of the plane to the world
    for Axis_, <AxisX, AxisY, AxisZ>
      VMad Pose.Axis_, MtZero, [xsi].Plane.Pose.AxisX, Head.Axis_.r4X
      VMad Pose.Axis_, Pose.Axis_, [xsi].Plane.Pose.AxisY, Head.Axis_.r4Y
      VMad Pose.Axis_, Pose.Axis_, [xsi].Plane.Pose.AxisZ, Head.Axis_.r4Z
    endm
    VMad Eye, [xsi].Plane.Pos, [xsi].Plane.Pose.AxisY, $CReal4(0.52)  ;EYE_Y
    VMad Eye, Eye, [xsi].Plane.Pose.AxisZ, $CReal4(-0.05)             ;EYE_Z
  .else
    m2m [xdi].$Obj(D3RasterCamera).r4ViewTan, $CReal4(0.55), eax
    m2m r4Step, r4Time, eax
    .if [xsi].bCamReset != FALSE
      mov [xsi].bCamReset, FALSE
      m2m r4Step, $CReal4(100.0), eax                   ;At once
    .endif
    for Axis_, <r4X, r4Y, r4Z>                          ;A direction instead of angles: no jump between north-west and north-east
      Toward [xsi].CamDir.Axis_, [xsi].Plane.Pose.AxisZ.Axis_, $CReal4(2.6), r4Step
    endm
    fld [xsi].CamDir.r4X
    fld [xsi].CamDir.r4Z
    fpatan
    fadd [xsi].r4LookX
    fadd [xsi].r4Orbit
    fstp r4Yaw
    movss xmm0, [xsi].CamDir.r4Y
    mulss xmm0, $CReal4(0.7)
    addss xmm0, [xsi].r4LookY
    subss xmm0, $CReal4(0.12)
    maxss xmm0, $CReal4(-1.4)
    minss xmm0, $CReal4(1.2)
    movss r4Pitch, xmm0
    invoke PoseInit, addr Pose, addr [xsi].Plane.Pos, r4MtOne
    invoke PoseAngles, addr Pose, r4Yaw, r4Pitch, $CReal4(0.0)
    VMad Eye, [xsi].Plane.Pos, Pose.AxisZ, $CReal4(-15.0) ;Distance [m]
    movss xmm0, Eye.r4Y
    addss xmm0, $CReal4(1.5)
    movss Eye.r4Y, xmm0
    invoke LandGround, [xsi].pLand, Eye.r4X, Eye.r4Z
    addss xmm0, $CReal4(1.4)
    maxss xmm0, Eye.r4Y
    movss Eye.r4Y, xmm0
  .endif
  VCopy [xdi].$Obj(D3RasterCamera).Displacement, Eye
  VCopy [xdi].$Obj(D3RasterCamera).VectronX.Vt, Pose.AxisX
  VCopy [xdi].$Obj(D3RasterCamera).VectronY.Vt, Pose.AxisY
  VCopy [xdi].$Obj(D3RasterCamera).VectronZ.Vt, Pose.AxisZ
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightGame.SetWind
; Purpose:    Set the strength of the wind. Start chooses its direction.
; Arguments:  Arg1: WIND_xxx.
; Return:     Nothing.

Method FlightGame.SetWind, uses xsi, dStrength:DWORD
  SetObject xsi
  m2m [xsi].dWind, dStrength, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightGame.Start
; Purpose:    Begin a flight.
; Arguments:  Arg1: START_xxx.
;             Arg2: Number of the airfield.
; Return:     Nothing.

Method FlightGame.Start, uses xbx xsi, dPlace:DWORD, dField:DWORD
  local r4X:REAL4, r4Y:REAL4, r4Z:REAL4, r4Yaw:REAL4, r4Dir:REAL4, r4Fast:REAL4

  SetObject xsi
  m2m [xsi].dStart, dPlace, eax
  imul eax, dField, sizeof AIRFIELD
  lea xbx, Airfields
  add xbx, xax
  m2m r4Dir, r4MtOne, eax
  m2m r4Yaw, [xbx].AIRFIELD.r4Yaw, eax

  ;Direction of the wind: any, but not more than 55 degrees from the runway. The flight begins against it
  .if [xsi].dWind != WIND_CALM
    invoke MtRandom, addr [xsi].dSeed, $CReal4(-0.96), $CReal4(0.96)
    addss xmm0, r4Yaw
    movss [xsi].r4WindYaw, xmm0
    invoke MtRandom, addr [xsi].dSeed, r4MtMinusOne, r4MtOne
    xorps xmm1, xmm1
    comiss xmm0, xmm1
    .if CARRY? || dPlace == START_DEMO
      movss xmm0, [xsi].r4WindYaw                       ;The air comes from ahead
      addss xmm0, $CReal4(3.1415927)
      movss [xsi].r4WindYaw, xmm0
    .else
      m2m r4Dir, r4MtMinusOne, eax                      ;Begin at the other end
      movss xmm0, r4Yaw
      addss xmm0, $CReal4(3.1415927)
      movss r4Yaw, xmm0
    .endif
  .endif
  .if dPlace == START_RUNWAY
    m2m r4X, $CReal4(0.0), eax
    m2m r4Y, $CReal4(1.2), eax                          ;On the wheels
    m2m r4Fast, $CReal4(0.0), eax
    movss xmm0, $CReal4(25.0)                           ;From the beginning of the runway [m]
    subss xmm0, [xbx].AIRFIELD.r4Half
  .elseif dPlace == START_APPROACH                      ;2.7 km before the lamps, 4 degrees
    m2m r4X, $CReal4(0.0), eax
    m2m r4Y, $CReal4(190.0), eax
    m2m r4Fast, $CReal4(35.0), eax
    movss xmm0, $CReal4(-2700.0)
    subss xmm0, [xbx].AIRFIELD.r4Lamps
  .else
    m2m r4X, $CReal4(-900.0), eax
    m2m r4Y, $CReal4(166.0), eax
    m2m r4Fast, $CReal4(48.0), eax
    movss xmm0, r4Yaw
    addss xmm0, $CReal4(0.6)
    movss r4Yaw, xmm0
    movss xmm0, $CReal4(-300.0)
  .endif
  mulss xmm0, r4Dir
  movss r4Z, xmm0
  movss xmm0, r4Y
  subss xmm0, $CReal4(1.2)
  movss [xsi].Plane.r4Clear, xmm0
  OCall xsi.MakeWind, $CReal4(0.0)
  .if dPlace == START_APPROACH                          ;Nose a little into the side wind: the way leads to the runway
    fld [xsi].r4WindYaw
    fsub r4Yaw
    fsin
    fld [xsi].WindMean.r4X
    fmul st(0), st(0)
    fld [xsi].WindMean.r4Z
    fmul st(0), st(0)
    faddp st(1), st(0)
    fsqrt
    fmulp st(1), st(0)
    fdiv r4Fast                                         ;Small angle: sine = angle
    fsubr r4Yaw
    fstp r4Yaw
  .endif
  invoke FieldPlace, xbx, r4X, r4Z
  movss r4X, xmm0
  movss r4Z, xmm1
  movss xmm0, r4Y
  addss xmm0, [xbx].AIRFIELD.Pos.r4Y
  movss r4Y, xmm0
  OCall [xsi].Plane::FlightPlane.Place, r4X, r4Y, r4Z, r4Yaw, r4Fast
  .if dPlace == START_APPROACH
    mov [xsi].Plane.dFlaps, 2
    m2m [xsi].Plane.r4Flap, $CReal4(0.66), eax
    m2m [xsi].Plane.r4Throttle, $CReal4(0.22), eax      ;Easy: the nose stays level
    .if [xsi].Plane.bEasy == FALSE
      m2m [xsi].Plane.r4Throttle, $CReal4(0.40), eax    ;Keeps 34 m/s with this trim
    .endif
    m2m [xsi].Plane.r4Rps, $CReal4(32.0), eax
    m2m [xsi].Plane.r4Trim, $CReal4(0.20), eax
  .elseif dPlace == START_DEMO
    m2m [xsi].Plane.r4Throttle, $CReal4(0.68), eax
    m2m [xsi].Plane.r4HoldRoll, $CReal4(0.32), eax
  .endif
  OCall xsi.FindField
  mov [xsi].dState, STATE_FLY
  m2z [xsi].r4State
  mov [xsi].dView, VIEW_COCKPIT
  .if dPlace == START_DEMO
    mov [xsi].dView, VIEW_BEHIND
  .endif
  xor eax, eax
  .if dPlace != START_RUNWAY
    inc eax
  .endif
  mov [xsi].bFlown, eax
  mov [xsi].bLanded, FALSE
  mov [xsi].bCamReset, TRUE
  for Item, <r4LookX, r4LookY, r4Orbit, r4Message, r4Sink, dWasWheels, bTouched, dNewScore>
    m2z [xsi].Item
  endm
  m2m [xsi].dWasFlaps, [xsi].Plane.dFlaps, eax
  mov [xsi].dHint, HINT_NONE
  lea xax, [xsi].Puffs
  mov ecx, SMOKE_COUNT
  .while ecx != 0
    m2m [xax].SMOKEPUFF.r4Age, r4MtMinusOne, edx
    add xax, sizeof SMOKEPUFF
    dec ecx
  .endw
  mov xbx, [xsi].pLand
  OCall xbx::FlightLand.Prepare, [xsi].Plane.Pos.r4X, [xsi].Plane.Pos.r4Z, LAND_CHUNKS
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightGame.Update
; Purpose:    Advance the flight.
; Arguments:  Arg1: Time since the last picture.
; Return:     Nothing.

Method FlightGame.Update, uses xbx xsi, r4Time:REAL4
  local r4GoalX:REAL4, r4GoalZ:REAL4

  SetObject xsi
  movss xmm0, [xsi].r4State
  addss xmm0, r4Time
  movss [xsi].r4State, xmm0
  CountDown [xsi].r4Message, r4Time
  mov xbx, [xsi].pLand
  OCall xbx::FlightLand.Prepare, [xsi].Plane.Pos.r4X, [xsi].Plane.Pos.r4Z, 4
  movss xmm0, [xbx].$Obj(FlightLand).r4Clock
  addss xmm0, r4Time
  movss [xbx].$Obj(FlightLand).r4Clock, xmm0

  .if [xsi].dState == STATE_FLY
    .if [xsi].dStart == START_DEMO                      ;A wide turn 166 m above the airfield
      mov xcx, [xsi].pField
      movss xmm0, $CReal4(166.0)
      addss xmm0, [xcx].AIRFIELD.Pos.r4Y
      subss xmm0, [xsi].Plane.Pos.r4Y
      mulss xmm0, $CReal4(0.004)
      maxss xmm0, $CReal4(-0.15)
      minss xmm0, $CReal4(0.15)
      movss [xsi].Plane.r4HoldPitch, xmm0
      m2m [xsi].Plane.r4HoldRoll, $CReal4(0.32), eax
      movss xmm0, r4Time
      mulss xmm0, $CReal4(0.09)                         ;One turn of the camera in 70 s
      addss xmm0, [xsi].r4Orbit
      movss [xsi].r4Orbit, xmm0
    .endif
    OCall xsi.MakeWind, r4Time
    OCall xsi.Guide
    OCall [xsi].Plane::FlightPlane.Update, r4Time
    OCall xsi.FindField
    .if [xsi].dStart != START_DEMO
      OCall xsi.CheckHits
    .endif
    .if [xsi].dState == STATE_FLY
      movss xmm0, [xsi].Plane.r4InAir
      comiss xmm0, $CReal4(2.0)
      .if !CARRY?
        mov [xsi].bFlown, TRUE
        mov [xsi].bLanded, FALSE
      .endif
      OCall xsi.CheckLanding, r4Time
      .if [xsi].Plane.dWheels != 0 && [xsi].dWasWheels == 0 && [xsi].bFlown != FALSE
        movss xmm0, [xsi].Plane.r4HitGear
        comiss xmm0, $CReal4(0.15)
        .if !CARRY?
          GmLoud SND_TOUCH, 0.7
        .endif
      .endif
      m2m [xsi].dWasWheels, [xsi].Plane.dWheels, eax
      mov eax, [xsi].Plane.dFlaps
      .if eax != [xsi].dWasFlaps
        mov [xsi].dWasFlaps, eax
        GmLoud SND_FLAPS, 0.5
      .endif
    .endif
  .else
    OCall xsi.MakeWind, r4Time
    ;Smoke rises from the plane for some time
    movss xmm0, [xsi].r4State
    comiss xmm0, $CReal4(25.0)                          ;[s]
    .if CARRY?
      movss xmm0, [xsi].r4NextPuff
      subss xmm0, r4Time
      movss [xsi].r4NextPuff, xmm0
      xorps xmm1, xmm1
      comiss xmm0, xmm1
      .if CARRY?
        m2m [xsi].r4NextPuff, $CReal4(0.27), eax        ;A puff lives 7 s: 26 at the same time
        imul eax, [xsi].dNextPuff, sizeof SMOKEPUFF
        lea xbx, [xsi + xax].$Obj(FlightGame).Puffs
        inc [xsi].dNextPuff
        .if [xsi].dNextPuff == SMOKE_COUNT
          mov [xsi].dNextPuff, 0
        .endif
        m2z [xbx].SMOKEPUFF.r4Age
        m2m [xbx].SMOKEPUFF.r4Size, $CReal4(0.8), eax
        VCopy [xbx].SMOKEPUFF.Pos, [xsi].Plane.Pos
        for Item, <r4X, r4Z>
          invoke MtRandom, addr [xsi].dSeed, $CReal4(-0.6), $CReal4(0.6)
          addss xmm0, [xbx].SMOKEPUFF.Pos.Item
          movss [xbx].SMOKEPUFF.Pos.Item, xmm0
        endm
      .endif
    .endif
  .endif

  ;The propeller, turns in one direction
  fld [xsi].Plane.r4Rps
  fmul $CReal4(6.2831853)                               ;2*pi
  fmul r4Time
  fadd [xsi].r4Turned
  fld $CReal4(6.2831853)
  fxch
  fprem
  fstp [xsi].r4Turned
  fstp st(0)

  ;Smoke moves up and with the wind. Calm: 1.1 m/s to the east
  m2m r4GoalX, $CReal4(1.1), eax
  m2z r4GoalZ
  .if [xsi].dWind != WIND_CALM
    m2m r4GoalX, [xsi].Plane.Wind.r4X, eax
    m2m r4GoalZ, [xsi].Plane.Wind.r4Z, eax
  .endif
  lea xbx, [xsi].Puffs
  mov ecx, SMOKE_COUNT
  .while ecx != 0
    movss xmm0, [xbx].SMOKEPUFF.r4Age
    xorps xmm1, xmm1
    comiss xmm0, xmm1
    .if !CARRY?
      movss xmm2, r4Time
      addss xmm0, xmm2
      comiss xmm0, $CReal4(7.0)                         ;[s]
      .if !CARRY?
        movss xmm0, r4MtMinusOne
      .endif
      movss [xbx].SMOKEPUFF.r4Age, xmm0
      movss xmm1, xmm2
      mulss xmm1, $CReal4(2.4)
      addss xmm1, [xbx].SMOKEPUFF.Pos.r4Y
      movss [xbx].SMOKEPUFF.Pos.r4Y, xmm1
      movss xmm1, xmm2
      mulss xmm1, r4GoalX
      addss xmm1, [xbx].SMOKEPUFF.Pos.r4X
      movss [xbx].SMOKEPUFF.Pos.r4X, xmm1
      movss xmm1, xmm2
      mulss xmm1, r4GoalZ
      addss xmm1, [xbx].SMOKEPUFF.Pos.r4Z
      movss [xbx].SMOKEPUFF.Pos.r4Z, xmm1
      mulss xmm2, $CReal4(0.55)
      addss xmm2, [xbx].SMOKEPUFF.r4Size
      movss [xbx].SMOKEPUFF.r4Size, xmm2
    .endif
    add xbx, sizeof SMOKEPUFF
    dec ecx
  .endw
  OCall xsi.MakeSounds
  OCall xsi.FindHint
MethodEnd
