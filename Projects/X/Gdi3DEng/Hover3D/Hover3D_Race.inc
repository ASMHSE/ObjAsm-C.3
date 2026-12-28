; ==================================================================================================
; Title:      Hover3D_Race.inc
; Author:     G. Friedrich
; Version:    See Hover3D.asm
; Purpose:    Gliders, computer pilots, extras, places, lap times and the ghost of the best lap.
; Notes:      - A GLIDER contains everything about one vehicle. GliderStep moves it for a short time,
;               using only its 4 inputs. They come from the keyboard or from GliderPilot.
;             - The glider floats over the surface of the track. It moves in its own direction of
;               travel; the grip turns that direction slowly to the direction of the nose. This is
;               what makes it slide in the curves.
; ==================================================================================================


HoverRaceID         equ   900012                        ;Used only in this application

RACE_COUNTDOWN      equ   0
RACE_RUN            equ   1
RACE_DONE           equ   2                             ;The player has finished, the others drive on

RACE_MODE_TIME      equ   0                             ;Alone, for the best lap
RACE_MODE_FIGHT     equ   1                             ;Against the computer pilots

RACE_GLIDERS        equ   6
RACE_LAPS           equ   3
RACE_HULLS          equ   RACE_GLIDERS + 1              ;The last one is the ghost
MODEL_FINE          equ   0                             ;Gliders in the resource MODELS
MODEL_SIMPLE        equ   1

EXTRA_NONE          equ   0
EXTRA_TURBO         equ   1
EXTRA_ARMOR         equ   2
EXTRA_PULSE         equ   3
EXTRA_ROWS          equ   5                             ;Rows of 3 crystals on the track
EXTRA_COUNT         equ   3*EXTRA_ROWS
PULSE_COUNT         equ   4

GLIDER struc
  Pos           D3Vector  {}
  Vel           D3Vector  {}                            ;[m/s]
  Up            D3Vector  {}                            ;Follows the surface with a delay
  r4Yaw         REAL4     ?                             ;Direction of the nose [rad]
  r4YawRate     REAL4     ?                             ;[rad/s]
  r4Steer       REAL4     ?                             ;-1..1, follows r4Turn
  r4Roll        REAL4     ?                             ;[rad]
  r4Power       REAL4     ?                             ;0..1, length of the flames
  r4Speed       REAL4     ?                             ;In the direction of the nose [m/s]
  r4Shield      REAL4     ?                             ;0..100
  r4Boost       REAL4     ?                             ;Remaining time of the boost [s]
  r4FieldWait   REAL4     ?                             ;A field works only once per passage
  r4Glow        REAL4     ?                             ;Effect after a shield field
  r4Hit         REAL4     ?                             ;Effect after a collision
  r4Dead        REAL4     ?                             ;Time until the glider starts again, 0 = it drives
  r4WrongWay    REAL4     ?                             ;Time in the wrong direction
  r4Progress    REAL4     ?                             ;Way in this lap, negative before the start line
  r4LapTime     REAL4     ?
  r4LastLap     REAL4     ?                             ;0 = none
  dLaps         DWORD     ?                             ;Finished laps
  dIndex        DWORD     ?                             ;Sample of the track
  bLapPilot     DWORD     ?                             ;The computer has driven in this lap
  r4Turn        REAL4     ?                             ;Inputs: -1..1, -1 = left
  r4Gas         REAL4     ?                             ;0..1
  r4Brake       REAL4     ?                             ;0..1
  bSlide        DWORD     ?
  Place         TRACKPLACE  {}
  Axes          TRACKSAMPLE {}                          ;Position and axes for the picture
  r4Engine      REAL4     ?                             ;Factor of the thrust
  r4Skill       REAL4     ?                             ;Factor of the speed in curves, only for the pilot
  r4Line        REAL4     ?                             ;The pilot drives so far beside the center [m]
  r4LineWait    REAL4     ?                             ;Time until it chooses another line
  r4ExtraWait   REAL4     ?                             ;Time until it uses its extra
  r4Armor       REAL4     ?                             ;Remaining time of the protection [s]
  r4Stun        REAL4     ?                             ;Remaining time without engine after a pulse [s]
  r4RaceTime    REAL4     ?                             ;Result
  dExtra        DWORD     ?                             ;EXTRA_xxx
  bUse          DWORD     ?                             ;Input: use the extra
  dPlace        DWORD     ?                             ;1..RACE_GLIDERS
  dFinish       DWORD     ?                             ;Place at the end of the race, 0 = it still drives
  r4Again       REAL4     ?                             ;Place where it starts again [m]
  r4OldBoost    REAL4     ?                             ;Values of the last picture, for the sounds
  r4OldGlow     REAL4     ?
  r4OldHit      REAL4     ?
  r4OldDead     REAL4     ?
GLIDER ends

;Crystal on the track
RACEEXTRA struc
  Sample        TRACKSAMPLE {}                          ;Pos = middle of the crystal
  r4Side        REAL4     ?
  r4Wait        REAL4     ?                             ;Time until it is there again
RACEEXTRA ends

;Pulse: two waves along the track
RACEPULSE struc
  r4At          REAL4     ?
  r4Radius      REAL4     ?                             ;0 = not used
  dOwner        DWORD     ?                             ;Number of the glider
RACEPULSE ends

;File with the best laps
HOVERTIME struc
  dCheck        DWORD     ?                             ;Checksum of the track, 0 = empty
  r4Best        REAL4     ?
HOVERTIME ends

HOVER_TIME_COUNT    equ   32
HOVER_TIME_MAGIC    equ   33445648h                     ;"HVD3"

HOVERTIMES struc
  dMagic        DWORD     ?
  dNext         DWORD     ?                             ;Next entry to be replaced
  Entries       HOVERTIME HOVER_TIME_COUNT dup({})
HOVERTIMES ends

GHOST_MAX           equ   6000                          ;Points, 300 s
GHOST_MAGIC         equ   31475648h                     ;"HVG1"
GHOST_VALUES        equ   9                             ;REAL4 values per point

;Place of the glider, 20 times per second
GHOSTPOINT struc
  Pos           D3Vector  {}
  Up            D3Vector  {}
  r4Yaw         REAL4     ?
  r4Roll        REAL4     ?
  r4Power       REAL4     ?
GHOSTPOINT ends

;The file starts with this, the points follow
GHOSTHEADER struc
  dMagic        DWORD     ?
  dCheck        DWORD     ?                             ;Checksum of the track
  dCount        DWORD     ?
  r4Time        REAL4     ?                             ;Lap time
GHOSTHEADER ends

GliderAxes          proto :POINTER
RaceAhead           proto :POINTER, :REAL4, :REAL4

Object HoverRace, HoverRaceID, Primer
  VirtualMethod   Draw,             $ObjPtr(D3RasterCamera), $ObjPtr(SceneLight)
  VirtualMethod   DrawLights,       $ObjPtr(D3RasterCamera)
  RedefineMethod  Done
  RedefineMethod  Init,             POINTER, $ObjPtr(D3Scene), $ObjPtr(HoverTrack)
  VirtualMethod   PlaceCamera,      $ObjPtr(D3RasterCamera), REAL4
  VirtualMethod   Restart
  VirtualMethod   Update,           REAL4
  StaticMethod    ChangeTrack
  StaticMethod    ChooseLine,       POINTER, REAL4
  StaticMethod    Collide
  StaticMethod    DrawGlider,       $ObjPtr(D3RasterCamera), $ObjPtr(SceneLight), POINTER, DWORD
  StaticMethod    FinishLap,        POINTER, DWORD, REAL4
  StaticMethod    PlaySounds
  StaticMethod    ReadGhost
  StaticMethod    ReadTimes
  StaticMethod    RecordGhost
  StaticMethod    StoreGhost
  StaticMethod    StoreTime
  StaticMethod    UpdateExtras,     REAL4
  StaticMethod    UpdateGhost
  StaticMethod    UpdatePlaces
  StaticMethod    UseExtra,         POINTER, DWORD

  DefineVariable  pTrack,           POINTER,      NULL
  DefineVariable  pParts,           POINTER,      PART_COUNT dup(NULL)
  DefineVariable  pModels,          POINTER,      NULL    ;-> SceneModels: MODEL_FINE and MODEL_SIMPLE
  DefineVariable  pSound,           POINTER,      NULL    ;-> SoundMixer
  DefineVariable  dMode,            DWORD,        RACE_MODE_FIGHT
  DefineVariable  dLevel,           DWORD,        1       ;Computer pilots: 0 = easy, 2 = hard
  DefineVariable  dGliders,         DWORD,        1       ;Number of gliders in this race
  DefineVariable  dFinished,        DWORD,        0
  DefineVariable  r4Angle,          REAL4,        0.0     ;Of the crystals
  DefineVariable  Extras,           RACEEXTRA,    EXTRA_COUNT dup({})
  DefineVariable  Pulses,           RACEPULSE,    PULSE_COUNT dup({})
  DefineVariable  dState,           DWORD,        RACE_COUNTDOWN
  DefineVariable  r4Count,          REAL4,        0.0     ;Time until the start, later since the start
  DefineVariable  r4Best,           REAL4,        0.0     ;Best lap of this track, 0 = none
  DefineVariable  r4Delta,          REAL4,        0.0     ;Last lap - best lap before it
  DefineVariable  r4Message,        REAL4,        0.0     ;Time to show the result of a lap
  DefineVariable  bRecord,          DWORD,        FALSE
  DefineVariable  bPilot,           DWORD,        FALSE   ;The computer drives
  DefineVariable  bCamReset,        DWORD,        TRUE
  DefineVariable  dCamIndex,        DWORD,        0
  DefineVariable  r4CamYaw,         REAL4,        0.0
  DefineVariable  r4CamTan,         REAL4,        0.6
  DefineVariable  CamUp,            D3Vector,     {}
  DefineVariable  CamAhead,         D3Vector,     {}
  DefineVariable  Player,           GLIDER,       {}      ;These two are used as one table
  DefineVariable  Others,           GLIDER,       RACE_GLIDERS - 1 dup({})
  DefineVariable  Times,            HOVERTIMES,   {}
  DefineVariable  pGhost,           POINTER,      NULL    ;Points of the best lap
  DefineVariable  pRecord,          POINTER,      NULL    ;Points of this lap
  DefineVariable  dRecord,          DWORD,        0
  DefineVariable  bGhost,           DWORD,        FALSE   ;It is on the track now
  DefineVariable  GhostHead,        GHOSTHEADER,  {}      ;dCount = 0: there is no ghost
  DefineVariable  Ghost,            GLIDER,       {}
ObjectEnd

.const
r4RcSubStep     REAL4     0.008                         ;Longest step of the movement [s]
r4RcStart       REAL4     -14.0                         ;Place at the start, before the line
r4RcThrust      REAL4     30.0                          ;[m/s^2]
r4RcDrag        REAL4     0.40                          ;Together: 75 m/s = 270 km/h
r4RcRoll        REAL4     0.22                          ;Drag without thrust [1/s]
r4RcBrake       REAL4     42.0                          ;[m/s^2]
r4RcReverse     REAL4     -9.0                          ;[m/s]
r4RcBoost       REAL4     22.0                          ;Additional thrust
r4RcBoostTime   REAL4     1.3
r4RcGrip        REAL4     3.4                           ;Decrease of the movement to the side [1/s]
r4RcSlide       REAL4     1.5                           ;The same with the slide key
r4RcTurn        REAL4     1.9                           ;[rad/s]
r4RcTurnSlide   REAL4     2.5
r4RcTurnSpeed   REAL4     0.0105                        ;Less at a high speed [s/m]
r4RcGravity     REAL4     9.81                          ;[m/s^2]
r4RcFall        REAL4     24.0                          ;After a hill top [m/s^2]
r4RcHover       REAL4     0.95                          ;Height above the track
r4RcReach       REAL4     1.6                           ;Up to here the air cushion works
r4RcSpring      REAL4     95.0                          ;Spring of the air cushion [1/s^2]
r4RcDamper      REAL4     15.0                          ;Its damper [1/s]
r4RcBody        REAL4     1.9                           ;Half width
r4RcFull        REAL4     100.0                         ;Full shield
r4RcCharge      REAL4     35.0                          ;Shield field
r4RcRepair      REAL4     2.5                           ;[s]
r4RcPi          REAL4     3.14159265
r4RcTwoPi       REAL4     6.28318531                    ;2*pi
r4RcKmh         REAL4     3.6
r4RcTurbo       REAL4     2.4                           ;[s]
r4RcArmor       REAL4     6.0                           ;[s]
r4RcPulseSpeed  REAL4     130.0                         ;[m/s]
r4RcPulseRange  REAL4     90.0                          ;[m]
r4RcTouch       REAL4     3.5                           ;Distance of two gliders that touch each other
r4RcLevels      REAL4     0.735, 0.80, 0.915            ;Thrust of the slowest pilot
r4RcSkills      REAL4     0.70, 0.85, 1.0               ;Speed in curves

HullColors      D3Vector  {0.12, 0.16, 0.81}, {0.82, 0.36, 0.12}, {0.09, 0.64, 0.93}, {0.25, 0.57, 0.13} ;Blue, green, red
                D3Vector  {0.72, 0.20, 0.54}, {0.08, 0.39, 0.91}, {0.94, 0.84, 0.59}
Nozzles         D3Vector  {-1.52, 0.14, -2.35}, {1.52, 0.14, -2.35}, {0.0, 0.32, -2.45}
NozzleColors    DWORD     0060B4FFh, 0060B4FFh, 00FFA848h    ;00RRGGBBh

.code
; --------------------------------------------------------------------------------------------------
; Macros:     RcToward, RcCountDown
; Purpose:    RcToward:    Value = Value + (Target - Value)*min(1, Rate*Time).
;             RcCountDown: Value = max(0, Value - Time).

RcToward macro Value:req, Target:req, Rate:req, Time:req
  movss xmm1, Rate
  mulss xmm1, Time
  minss xmm1, r4TkOne
  movss xmm0, Target
  subss xmm0, Value
  mulss xmm0, xmm1
  addss xmm0, Value
  movss Value, xmm0
endm

RcCountDown macro Value:req, Time:req
  movss xmm0, Value
  subss xmm0, Time
  xorps xmm1, xmm1
  maxss xmm0, xmm1
  movss Value, xmm0
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  RaceAngle
; Purpose:    Bring an angle into the range -Pi..Pi.
; Arguments:  Arg1: Angle, -20..20.
; Return:     xmm0 = angle.

RaceAngle proc r4Angle:REAL4
  movss xmm0, r4Angle
  .while TRUE
    comiss xmm0, r4RcPi
    .break .if CARRY? || ZERO?
    subss xmm0, r4RcTwoPi
  .endw
  .while TRUE
    movss xmm1, xmm0
    addss xmm1, r4RcPi
    xorps xmm2, xmm2
    comiss xmm1, xmm2
    .break .if !CARRY?
    addss xmm0, r4RcTwoPi
  .endw
  ret
RaceAngle endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GliderReset
; Purpose:    Place a glider on the track.
; Arguments:  Arg1: -> HoverTrack.
;             Arg2: -> GLIDER.
;             Arg3: Place on the track [m].
;             Arg4: Distance from the center [m].
; Return:     Nothing.

GliderReset proc uses xbx, pTrack:POINTER, pGlider:POINTER, r4At:REAL4, r4Side:REAL4
  mov xbx, pGlider
  invoke TrackAt, pTrack, r4At, addr [xbx].GLIDER.Place.Sample
  VMad [xbx].GLIDER.Pos, [xbx].GLIDER.Place.Sample.Pos, [xbx].GLIDER.Place.Sample.R, r4Side
  m2m [xbx].GLIDER.Place.r4Height, [xbx].GLIDER.Pos.r4Y, eax
  VMad [xbx].GLIDER.Pos, [xbx].GLIDER.Pos, TkUp, r4RcHover
  VCopy [xbx].GLIDER.Up, [xbx].GLIDER.Place.Sample.U
  fld [xbx].GLIDER.Place.Sample.T.r4X
  fld [xbx].GLIDER.Place.Sample.T.r4Z
  fpatan
  fstp [xbx].GLIDER.r4Yaw
  movss xmm0, [xbx].GLIDER.Place.Sample.r4At
  mov xcx, pTrack
  divss xmm0, [xcx].$Obj(HoverTrack).r4Step
  cvttss2si eax, xmm0
  .if eax >= [xcx].$Obj(HoverTrack).dSampleCount
    xor eax, eax
  .endif
  mov [xbx].GLIDER.dIndex, eax
  xor eax, eax
  for Item, <Vel.r4X, Vel.r4Y, Vel.r4Z, r4YawRate, r4Steer, r4Roll, r4Power, r4Speed, r4Boost, r4FieldWait, \
             r4Glow, r4Hit, r4Dead, r4WrongWay, r4Stun>
    mov [xbx].GLIDER.Item, eax
  endm
  m2m [xbx].GLIDER.Place.r4Side, r4Side, eax
  m2m [xbx].GLIDER.r4Shield, r4RcFull, eax
  invoke GliderAxes, xbx
  ret
GliderReset endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GliderAxes
; Purpose:    Calculate the position and the axes of a glider for the picture.
; Arguments:  Arg1: -> GLIDER.
; Return:     Nothing.

GliderAxes proc uses xbx, pGlider:POINTER
  local Nose:D3Vector, Right:D3Vector, Up:D3Vector, r4Sin:REAL4, r4Cos:REAL4, r4Value:REAL4

  mov xbx, pGlider
  VCopy [xbx].GLIDER.Axes.Pos, [xbx].GLIDER.Pos
  fld [xbx].GLIDER.r4Yaw
  fsincos
  fstp Nose.r4Z
  fstp Nose.r4X
  m2z Nose.r4Y
  VCopy Up, [xbx].GLIDER.Up
  VCross Right, Up, Nose
  VNormal Right
  VCross [xbx].GLIDER.Axes.T, Right, Up
  VNormal [xbx].GLIDER.Axes.T
  fld [xbx].GLIDER.r4Roll
  fsincos
  fstp r4Cos
  fstp r4Sin
  ;R = Right*cos - Up*sin, U = T x R
  for Axis, <r4X, r4Y, r4Z>
    movss xmm0, Right.Axis
    mulss xmm0, r4Cos
    movss xmm1, Up.Axis
    mulss xmm1, r4Sin
    subss xmm0, xmm1
    movss [xbx].GLIDER.Axes.R.Axis, xmm0
  endm
  VCross [xbx].GLIDER.Axes.U, [xbx].GLIDER.Axes.T, [xbx].GLIDER.Axes.R
  ret
GliderAxes endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GliderPilot
; Purpose:    Set the inputs of a glider: the computer drives.
; Arguments:  Arg1: -> HoverTrack.
;             Arg2: -> GLIDER.
; Return:     Nothing.

GliderPilot proc uses xbx xdi, pTrack:POINTER, pGlider:POINTER
  local Sample:TRACKSAMPLE, r4At:REAL4, r4Ahead:REAL4, r4Limit:REAL4, r4Error:REAL4

  mov xbx, pGlider
  ;Direction: to a point of its line
  movss xmm0, [xbx].GLIDER.r4Speed
  mulss xmm0, $CReal4(0.45)
  addss xmm0, $CReal4(13.0)                             ;It looks at least 13 m ahead, farther at a high speed
  addss xmm0, [xbx].GLIDER.Place.Sample.r4At
  movss r4At, xmm0
  invoke TrackAt, pTrack, r4At, addr Sample
  VMad Sample.Pos, Sample.Pos, Sample.R, [xbx].GLIDER.r4Line
  fld Sample.Pos.r4X
  fsub [xbx].GLIDER.Pos.r4X
  fld Sample.Pos.r4Z
  fsub [xbx].GLIDER.Pos.r4Z
  fpatan
  fsub [xbx].GLIDER.r4Yaw
  fstp r4Error
  invoke RaceAngle, r4Error
  movss xmm1, [xbx].GLIDER.r4YawRate                    ;Do not turn too far
  mulss xmm1, $CReal4(0.12)
  subss xmm0, xmm1
  m2z [xbx].GLIDER.r4Turn
  comiss xmm0, $CReal4(0.035)                           ;2 degrees
  .if !CARRY?
    m2m [xbx].GLIDER.r4Turn, r4TkOne, eax
  .else
    comiss xmm0, $CReal4(-0.035)                        ;The same to the other side
    .if CARRY?
      m2m [xbx].GLIDER.r4Turn, $CReal4(-1.0), eax
    .endif
  .endif

  ;Speed: slow enough for all curves within the next 150 m
  m2m r4Limit, $CReal4(1.0e6), eax                      ;Square of the speed
  xor edi, edi
  .while edi <= 150                                     ;[m]
    cvtsi2ss xmm0, edi
    movss r4Ahead, xmm0
    addss xmm0, [xbx].GLIDER.Place.Sample.r4At
    movss r4At, xmm0
    invoke TrackAt, pTrack, r4At, addr Sample
    movss xmm1, Sample.r4Curve
    andps xmm1, OWORD ptr Tk16Abs
    maxss xmm1, $CReal4(0.0001)
    movss xmm0, $CReal4(34.0)                           ;Acceleration to the side
    mulss xmm0, [xbx].GLIDER.r4Skill
    divss xmm0, xmm1
    movss xmm1, r4Ahead
    mulss xmm1, $CReal4(52.0)                           ;2*braking
    addss xmm0, xmm1
    minss xmm0, r4Limit
    movss r4Limit, xmm0
    add edi, 10                                         ;Every 10 m
  .endw
  movss xmm0, r4Limit
  sqrtss xmm0, xmm0
  xor eax, eax
  mov [xbx].GLIDER.r4Gas, eax
  mov [xbx].GLIDER.r4Brake, eax
  mov [xbx].GLIDER.bSlide, eax
  comiss xmm0, [xbx].GLIDER.r4Speed
  .if !CARRY?
    m2m [xbx].GLIDER.r4Gas, r4TkOne, eax
  .else
    addss xmm0, r4TkThree
    comiss xmm0, [xbx].GLIDER.r4Speed
    .if CARRY?
      m2m [xbx].GLIDER.r4Brake, r4TkOne, eax
    .endif
  .endif
  ret
GliderPilot endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GliderStep
; Purpose:    Move a glider.
; Arguments:  Arg1: -> HoverTrack.
;             Arg2: -> GLIDER.
;             Arg3: Time [s], at most r4RcSubStep.
; Return:     eax = TRUE if a lap was finished in this step.

GliderStep proc uses xbx xdi xsi, pTrack:POINTER, pGlider:POINTER, r4Time:REAL4
  local r4Sin:REAL4, r4Cos:REAL4, r4Ahead:REAL4, r4Aside:REAL4, r4Value:REAL4, r4Rate:REAL4, r4Limit:REAL4
  local r4Side:REAL4, r4Up:REAL4, r4OldAt:REAL4, r4OldHeight:REAL4, r4RightX:REAL4, r4RightZ:REAL4, bLap:DWORD

  mov xbx, pGlider
  mov xsi, pTrack
  xor edi, edi
  mov bLap, FALSE
  movss xmm0, [xbx].GLIDER.r4LapTime
  addss xmm0, r4Time
  movss [xbx].GLIDER.r4LapTime, xmm0
  for Item, <r4Boost, r4FieldWait, r4Glow, r4Hit, r4Armor, r4Stun>
    RcCountDown [xbx].GLIDER.Item, r4Time
  endm

  ;Destroyed: it starts again at the same place
  .if [xbx].GLIDER.r4Dead != 0
    RcCountDown [xbx].GLIDER.r4Dead, r4Time
    .if [xbx].GLIDER.r4Dead == 0
      m2m r4Value, [xbx].GLIDER.r4Again, eax
      invoke RaceAhead, xsi, [xbx].GLIDER.Place.Sample.r4At, r4Value
      addss xmm0, [xbx].GLIDER.r4Progress
      movss [xbx].GLIDER.r4Progress, xmm0
      invoke GliderReset, xsi, xbx, r4Value, $CReal4(0.0)
    .endif
    xor eax, eax
    ret
  .endif

  ;Steering
  m2m r4Value, [xbx].GLIDER.r4Turn, eax
  RcToward [xbx].GLIDER.r4Steer, r4Value, $CReal4(9.0), r4Time ;9, 7, 5: rates of RcToward, larger = faster
  movss xmm1, [xbx].GLIDER.r4Speed
  andps xmm1, OWORD ptr Tk16Abs
  movss xmm2, xmm1
  mulss xmm1, r4RcTurnSpeed
  addss xmm1, r4TkOne
  movss xmm0, r4RcTurn
  .if [xbx].GLIDER.bSlide != FALSE
    movss xmm0, r4RcTurnSlide
  .endif
  divss xmm0, xmm1
  mulss xmm0, [xbx].GLIDER.r4Steer
  movss r4Value, xmm0
  RcToward [xbx].GLIDER.r4YawRate, r4Value, $CReal4(8.0), r4Time
  mulss xmm0, r4Time
  addss xmm0, [xbx].GLIDER.r4Yaw
  movss r4Value, xmm0
  invoke RaceAngle, r4Value
  movss [xbx].GLIDER.r4Yaw, xmm0
  movss xmm0, [xbx].GLIDER.r4YawRate                    ;Lean into the curve: the right side goes down
  mulss xmm0, $CReal4(0.38)                             ;Radian per radian/s
  movss r4Value, xmm0
  RcToward [xbx].GLIDER.r4Roll, r4Value, $CReal4(7.0), r4Time

  ;Movement ahead and to the side
  fld [xbx].GLIDER.r4Yaw
  fsincos
  fstp r4Cos
  fstp r4Sin
  movss xmm0, [xbx].GLIDER.Vel.r4X
  movss xmm1, [xbx].GLIDER.Vel.r4Z
  movss xmm2, xmm0
  movss xmm3, xmm1
  mulss xmm0, r4Sin
  mulss xmm1, r4Cos
  addss xmm0, xmm1
  movss r4Ahead, xmm0
  mulss xmm2, r4Cos
  mulss xmm3, r4Sin
  subss xmm2, xmm3
  movss r4Aside, xmm2

  ;Thrust, brake and drag
  movss xmm2, xmm0
  mulss xmm2, r4RcRoll
  xorps xmm1, xmm1
  subss xmm1, xmm2
  .if [xbx].GLIDER.r4Gas != 0 && [xbx].GLIDER.r4Stun == 0
    movss xmm1, r4RcThrust
    mulss xmm1, [xbx].GLIDER.r4Engine
    mulss xmm1, [xbx].GLIDER.r4Gas
    movss xmm2, r4RcDrag                                ;Between rolling and full thrust
    subss xmm2, r4RcRoll
    mulss xmm2, [xbx].GLIDER.r4Gas
    addss xmm2, r4RcRoll
    mulss xmm2, xmm0
    subss xmm1, xmm2
  .endif
  .if [xbx].GLIDER.r4Boost != 0
    addss xmm1, r4RcBoost
  .endif
  .if [xbx].GLIDER.r4Brake != 0
    comiss xmm0, r4RcReverse
    .if !CARRY?
      movss xmm2, r4RcBrake
      mulss xmm2, [xbx].GLIDER.r4Brake
      subss xmm1, xmm2
    .endif
  .endif
  movss xmm2, [xbx].GLIDER.Place.Sample.T.r4Y           ;Uphill and downhill
  mulss xmm2, r4RcGravity
  subss xmm1, xmm2
  mulss xmm1, r4Time
  addss xmm0, xmm1
  movss r4Ahead, xmm0
  movss [xbx].GLIDER.r4Speed, xmm0
  mov r4Value, 0
  .if [xbx].GLIDER.r4Gas != 0 && [xbx].GLIDER.r4Stun == 0
    movss xmm0, [xbx].GLIDER.r4Gas
    mulss xmm0, $CReal4(0.75)
    movss r4Value, xmm0
  .endif
  .if [xbx].GLIDER.r4Boost != 0
    m2m r4Value, $CReal4(1.5), eax
  .endif
  RcToward [xbx].GLIDER.r4Power, r4Value, $CReal4(7.0), r4Time

  ;Grip, less on ice
  movss xmm0, r4RcGrip
  .if [xbx].GLIDER.bSlide != FALSE
    movss xmm0, r4RcSlide
  .endif
  mulss xmm0, [xsi].$Obj(HoverTrack).r4Grip
  movss r4Rate, xmm0
  movss xmm0, r4TkOne
  movss xmm1, r4Rate
  mulss xmm1, r4Time
  subss xmm0, xmm1
  mulss xmm0, r4Aside
  movss r4Aside, xmm0

  ;Back to x and z
  movss xmm0, r4Ahead
  mulss xmm0, r4Sin
  movss xmm1, r4Aside
  mulss xmm1, r4Cos
  addss xmm0, xmm1
  movss xmm2, r4Ahead
  mulss xmm2, r4Cos
  movss xmm3, r4Aside
  mulss xmm3, r4Sin
  subss xmm2, xmm3
  ;The banked surface pushes to its lower side
  movss xmm1, [xbx].GLIDER.Place.Sample.R.r4Y
  mulss xmm1, r4RcGravity
  mulss xmm1, r4Time
  movss xmm3, xmm1
  mulss xmm1, [xbx].GLIDER.Place.Sample.R.r4X
  mulss xmm3, [xbx].GLIDER.Place.Sample.R.r4Z
  subss xmm0, xmm1
  subss xmm2, xmm3
  movss [xbx].GLIDER.Vel.r4X, xmm0
  movss [xbx].GLIDER.Vel.r4Z, xmm2
  VMad [xbx].GLIDER.Pos, [xbx].GLIDER.Pos, [xbx].GLIDER.Vel, r4Time

  ;Place on the track
  m2m r4OldAt, [xbx].GLIDER.Place.Sample.r4At, eax
  m2m r4OldHeight, [xbx].GLIDER.Place.r4Height, eax
  invoke TrackFind, xsi, addr [xbx].GLIDER.Pos, addr [xbx].GLIDER.dIndex, addr [xbx].GLIDER.Place

  ;Walls
  movss xmm0, [xbx].GLIDER.Place.Sample.r4Half
  subss xmm0, r4RcBody
  movss r4Limit, xmm0
  movss xmm1, [xbx].GLIDER.Place.r4Side
  movss xmm2, xmm1
  andps xmm2, OWORD ptr Tk16Abs
  comiss xmm2, xmm0
  .if !CARRY?
    ;Horizontal direction to the wall
    movss xmm3, [xbx].GLIDER.Place.Sample.R.r4X
    movss xmm4, [xbx].GLIDER.Place.Sample.R.r4Z
    movss xmm5, xmm3
    mulss xmm5, xmm3
    movss xmm0, xmm4
    mulss xmm0, xmm4
    addss xmm5, xmm0
    sqrtss xmm5, xmm5
    divss xmm3, xmm5
    divss xmm4, xmm5
    xorps xmm0, xmm0
    comiss xmm1, xmm0
    .if CARRY?                                          ;Left wall
      xorps xmm1, xmm1
      subss xmm1, xmm3
      movss xmm3, xmm1
      xorps xmm1, xmm1
      subss xmm1, xmm4
      movss xmm4, xmm1
    .endif
    movss r4RightX, xmm3
    movss r4RightZ, xmm4
    ;Back to the limit
    subss xmm2, r4Limit
    mulss xmm2, xmm5
    movss xmm0, xmm2
    mulss xmm0, xmm3
    mulss xmm2, xmm4
    movss xmm1, [xbx].GLIDER.Pos.r4X
    subss xmm1, xmm0
    movss [xbx].GLIDER.Pos.r4X, xmm1
    movss xmm1, [xbx].GLIDER.Pos.r4Z
    subss xmm1, xmm2
    movss [xbx].GLIDER.Pos.r4Z, xmm1
    invoke TrackFind, xsi, addr [xbx].GLIDER.Pos, addr [xbx].GLIDER.dIndex, addr [xbx].GLIDER.Place
    ;Speed towards the wall
    movss xmm0, [xbx].GLIDER.Vel.r4X
    mulss xmm0, r4RightX
    movss xmm1, [xbx].GLIDER.Vel.r4Z
    mulss xmm1, r4RightZ
    addss xmm0, xmm1
    xorps xmm1, xmm1
    comiss xmm0, xmm1
    .if !CARRY?
      movss r4Side, xmm0
      ;Friction: always a little, more after a hard hit
      movss xmm2, $CReal4(0.9)
      mulss xmm2, r4Time
      movss xmm3, xmm0
      mulss xmm3, $CReal4(0.010)
      addss xmm2, xmm3
      minss xmm2, $CReal4(0.35)
      movss xmm3, r4TkOne
      subss xmm3, xmm2
      mulss xmm0, $CReal4(1.4)                          ;A part of the speed comes back
      movss xmm1, xmm0
      mulss xmm0, r4RightX
      mulss xmm1, r4RightZ
      movss xmm2, [xbx].GLIDER.Vel.r4X
      subss xmm2, xmm0
      mulss xmm2, xmm3
      movss [xbx].GLIDER.Vel.r4X, xmm2
      movss xmm2, [xbx].GLIDER.Vel.r4Z
      subss xmm2, xmm1
      mulss xmm2, xmm3
      movss [xbx].GLIDER.Vel.r4Z, xmm2
      movss xmm0, r4Side
      comiss xmm0, r4TkThree
      .if !CARRY?
        mulss xmm0, $CReal4(0.8)
        movss xmm1, [xbx].GLIDER.r4Shield
        .if [xbx].GLIDER.r4Armor == 0
          subss xmm1, xmm0
        .endif
        xorps xmm0, xmm0
        maxss xmm1, xmm0
        movss [xbx].GLIDER.r4Shield, xmm1
        m2m [xbx].GLIDER.r4Hit, $CReal4(0.35), eax
        .if [xbx].GLIDER.r4Shield == 0
          m2m [xbx].GLIDER.r4Dead, r4RcRepair, eax
          m2m [xbx].GLIDER.r4Again, [xbx].GLIDER.Place.Sample.r4At, eax
          xor eax, eax
          for Item, <Vel.r4X, Vel.r4Y, Vel.r4Z, r4Speed, r4Power, r4Boost, r4YawRate>
            mov [xbx].GLIDER.Item, eax
          endm
        .endif
      .endif
      ;The nose turns away from the wall
      fld [xbx].GLIDER.Place.Sample.T.r4X
      fld [xbx].GLIDER.Place.Sample.T.r4Z
      fpatan
      fsub [xbx].GLIDER.r4Yaw
      fstp r4Value
      invoke RaceAngle, r4Value
      movss xmm1, xmm0
      andps xmm1, OWORD ptr Tk16Abs
      comiss xmm1, $CReal4(1.4)
      .if CARRY?                                        ;Not when it drives back
        mulss xmm0, $CReal4(4.0)
        mulss xmm0, r4Time
        addss xmm0, [xbx].GLIDER.r4Yaw
        movss [xbx].GLIDER.r4Yaw, xmm0
      .endif
    .endif
  .endif

  ;Height: air cushion or free fall
  movss xmm0, [xbx].GLIDER.Pos.r4Y
  subss xmm0, [xbx].GLIDER.Place.r4Height
  movss r4Up, xmm0
  xorps xmm1, xmm1
  subss xmm1, r4RcFall
  comiss xmm0, r4RcReach
  .if CARRY? && [xbx].GLIDER.Place.Sample.r4Gap < 3F000000h     ;0.5
    movss xmm1, r4RcHover
    subss xmm1, xmm0
    mulss xmm1, r4RcSpring
    movss xmm2, [xbx].GLIDER.Place.r4Height             ;Speed of the surface below
    subss xmm2, r4OldHeight
    divss xmm2, r4Time
    minss xmm2, $CReal4(40.0)                           ;Never thrown into the sky
    maxss xmm2, $CReal4(-40.0)                          ;The same downwards
    subss xmm2, [xbx].GLIDER.Vel.r4Y
    mulss xmm2, r4RcDamper
    addss xmm1, xmm2
  .endif
  mulss xmm1, r4Time
  addss xmm1, [xbx].GLIDER.Vel.r4Y
  movss [xbx].GLIDER.Vel.r4Y, xmm1

  ;Too short: it falls into the gap or hits its end
  movss xmm0, r4Up
  xorps xmm1, xmm1
  .if [xbx].GLIDER.Place.Sample.r4Gap >= 3F000000h      ;3F000000h = 0.5: in the middle of the gap
    movss xmm1, $CReal4(-6.0)                           ;So deep it may fall [m]
  .elseif [xbx].GLIDER.Place.Sample.r4Gap != 0
    movss xmm1, $CReal4(-1.3)
  .else
    movss xmm1, $CReal4(-1.6)
  .endif
  comiss xmm0, xmm1
  .if CARRY?
    m2m [xbx].GLIDER.r4Dead, r4RcRepair, eax
    mov eax, [xbx].GLIDER.dIndex                        ;Back to a place before the gap
    mov ecx, 60                                         ;At most so many samples back
    .while ecx != 0
      mov edx, eax
      shl edx, 6                                        ;sizeof TRACKSAMPLE = 64
      add xdx, [xsi].$Obj(HoverTrack).pSamples
      .if ecx > 20 && [xdx].TRACKSAMPLE.r4Gap != 0
        mov edi, 1
      .elseif ecx > 20 && edi == 1
        mov ecx, 20                                     ;Now 20 samples more
        xor edi, edi
      .endif
      .if eax == 0
        mov eax, [xsi].$Obj(HoverTrack).dSampleCount
      .endif
      dec eax
      dec ecx
    .endw
    cvtsi2ss xmm0, eax
    mulss xmm0, [xsi].$Obj(HoverTrack).r4Step
    movss [xbx].GLIDER.r4Again, xmm0
    xor eax, eax
    for Item, <Vel.r4X, Vel.r4Y, Vel.r4Z, r4Speed, r4Power, r4Boost, r4YawRate>
      mov [xbx].GLIDER.Item, eax
    endm
    xor eax, eax
    ret
  .endif

  movss xmm0, [xbx].GLIDER.Place.r4Height
  addss xmm0, $CReal4(0.35)
  comiss xmm0, [xbx].GLIDER.Pos.r4Y
  .if !CARRY? && [xbx].GLIDER.Place.Sample.r4Gap < 3F000000h   ;It touches the ground
    movss [xbx].GLIDER.Pos.r4Y, xmm0
    xorps xmm0, xmm0
    maxss xmm0, [xbx].GLIDER.Vel.r4Y
    movss [xbx].GLIDER.Vel.r4Y, xmm0
  .endif
  for Axis, <r4X, r4Y, r4Z>
    RcToward [xbx].GLIDER.Up.Axis, [xbx].GLIDER.Place.Sample.U.Axis, $CReal4(9.0), r4Time
  endm
  VNormal [xbx].GLIDER.Up

  ;Way in this lap
  movss xmm0, [xbx].GLIDER.Place.Sample.r4At
  subss xmm0, r4OldAt
  movss xmm1, [xsi].$Obj(HoverTrack).r4Length
  movss xmm2, xmm1
  mulss xmm2, r4TkHalf
  comiss xmm0, xmm2
  .if !CARRY?
    subss xmm0, xmm1
  .else
    movss xmm3, xmm0
    addss xmm3, xmm2
    xorps xmm4, xmm4
    comiss xmm3, xmm4
    .if CARRY?
      addss xmm0, xmm1
    .endif
  .endif
  movss r4Side, xmm0                                    ;Way in this step
  movss xmm2, [xbx].GLIDER.r4Progress
  movss xmm3, xmm2
  addss xmm2, xmm0
  movss [xbx].GLIDER.r4Progress, xmm2
  ;Start line: the time of the first lap begins here too
  xorps xmm4, xmm4
  comiss xmm3, xmm4
  .if CARRY?
    comiss xmm2, xmm4
    .if !CARRY? && [xbx].GLIDER.dLaps == 0 && [xbx].GLIDER.r4LastLap == 0
      m2z [xbx].GLIDER.r4LapTime
    .endif
  .endif
  comiss xmm2, xmm1
  .if !CARRY?
    subss xmm2, xmm1
    movss [xbx].GLIDER.r4Progress, xmm2
    ;The line was crossed a moment ago: Late = way behind the line/way of the step*time
    divss xmm2, r4Side
    mulss xmm2, r4Time
    movss xmm0, [xbx].GLIDER.r4LapTime
    subss xmm0, xmm2
    movss [xbx].GLIDER.r4LastLap, xmm0
    movss [xbx].GLIDER.r4LapTime, xmm2
    inc [xbx].GLIDER.dLaps
    mov bLap, TRUE
  .endif

  ;Wrong direction
  movss xmm0, [xbx].GLIDER.Vel.r4X
  mulss xmm0, [xbx].GLIDER.Place.Sample.T.r4X
  movss xmm1, [xbx].GLIDER.Vel.r4Z
  mulss xmm1, [xbx].GLIDER.Place.Sample.T.r4Z
  addss xmm0, xmm1
  comiss xmm0, $CReal4(-4.0)                            ;Faster than 4 m/s backwards
  .if CARRY?
    movss xmm0, [xbx].GLIDER.r4WrongWay
    addss xmm0, r4Time
    movss [xbx].GLIDER.r4WrongWay, xmm0
  .else
    m2z [xbx].GLIDER.r4WrongWay
  .endif

  ;Fields
  .if [xbx].GLIDER.r4FieldWait == 0
    lea xdi, [xsi].$Obj(HoverTrack).Fields
    mov ecx, [xsi].$Obj(HoverTrack).dFieldCount
    .while ecx != 0
      movss xmm0, [xdi].TRACKFIELD.r4At
      subss xmm0, [xbx].GLIDER.Place.Sample.r4At
      andps xmm0, OWORD ptr Tk16Abs
      comiss xmm0, r4FieldBefore
      .if CARRY?
        movss xmm0, [xdi].TRACKFIELD.r4Side
        subss xmm0, [xbx].GLIDER.Place.r4Side
        andps xmm0, OWORD ptr Tk16Abs
        movss xmm1, r4FieldHalf
        addss xmm1, $CReal4(0.8)
        comiss xmm0, xmm1
        .if CARRY?
          m2m [xbx].GLIDER.r4FieldWait, r4TkOne, eax
          .if [xdi].TRACKFIELD.dKind == FIELD_BOOST
            m2m [xbx].GLIDER.r4Boost, r4RcBoostTime, eax
          .else
            movss xmm0, [xbx].GLIDER.r4Shield
            addss xmm0, r4RcCharge
            minss xmm0, r4RcFull
            movss [xbx].GLIDER.r4Shield, xmm0
            m2m [xbx].GLIDER.r4Glow, $CReal4(0.6), eax
          .endif
          .break
        .endif
      .endif
      add xdi, sizeof TRACKFIELD
      dec ecx
    .endw
  .endif
  mov eax, bLap
  ret
GliderStep endp

; --------------------------------------------------------------------------------------------------
; Procedure:  RaceAhead
; Purpose:    Calculate the way between two places of the track.
; Arguments:  Arg1: -> HoverTrack.
;             Arg2: First place, 0..length of the track.
;             Arg3: Second place.
; Return:     xmm0 = way from the first to the second one, negative if it is behind. At most half a lap.

RaceAhead proc pTrack:POINTER, r4From:REAL4, r4To:REAL4
  mov xcx, pTrack
  movss xmm0, r4To
  subss xmm0, r4From
  movss xmm1, [xcx].$Obj(HoverTrack).r4Length
  movss xmm2, xmm1
  mulss xmm2, r4TkHalf
  comiss xmm0, xmm2
  .if !CARRY?
    subss xmm0, xmm1
  .else
    addss xmm2, xmm0
    xorps xmm3, xmm3
    comiss xmm2, xmm3
    .if CARRY?
      addss xmm0, xmm1
    .endif
  .endif
  ret
RaceAhead endp

; --------------------------------------------------------------------------------------------------
; Procedure:  RaceHear
; Purpose:    Calculate how the player hears another glider.
; Arguments:  Arg1: -> HoverRace.
;             Arg2: -> GLIDER.
; Return:     xmm0 = volume 0..1, xmm1 = pan -1..1.

RaceHear proc uses xbx xdi, pRace:POINTER, pGlider:POINTER
  local Diff:D3Vector, r4Far:REAL4

  mov xdi, pRace
  lea xdi, [xdi].$Obj(HoverRace).Player
  mov xbx, pGlider
  .if xbx == xdi
    movss xmm0, r4TkOne
    xorps xmm1, xmm1
    ret
  .endif
  VSub Diff, [xbx].GLIDER.Pos, [xdi].GLIDER.Pos
  VDot Diff, Diff
  movss r4Far, xmm0
  VDot Diff, [xdi].GLIDER.Axes.R
  movss xmm1, r4Far
  sqrtss xmm1, xmm1
  addss xmm1, $CReal4(4.0)
  divss xmm0, xmm1
  mulss xmm0, $CReal4(0.8)
  movss xmm1, xmm0
  movss xmm2, r4Far
  mulss xmm2, $CReal4(0.0025)
  addss xmm2, r4TkOne
  movss xmm0, r4TkOne
  divss xmm0, xmm2
  ret
RaceHear endp

; --------------------------------------------------------------------------------------------------
; Procedure:  RacePlaySound
; Purpose:    Play a sound at the place of a glider.
; Arguments:  Arg1: -> HoverRace.
;             Arg2: -> GLIDER.
;             Arg3: Sound, SND_xxx.
;             Arg4: Volume 0..1.
; Return:     Nothing.

RacePlaySound proc uses xdi, pRace:POINTER, pGlider:POINTER, dSound:DWORD, r4Volume:REAL4
  local r4Pan:REAL4

  mov xdi, pRace
  mov xdi, [xdi].$Obj(HoverRace).pSound
  .if xdi != NULL
    invoke RaceHear, pRace, pGlider
    movss r4Pan, xmm1
    mulss xmm0, r4Volume
    movss r4Volume, xmm0
    comiss xmm0, $CReal4(0.02)
    .if !CARRY?
      OCall xdi::SoundMixer.Play, dSound, r4Volume, r4Pan, $CReal4(1.0)
    .endif
  .endif
  ret
RacePlaySound endp

; --------------------------------------------------------------------------------------------------
; Procedure:  RacePlaceObject
; Purpose:    Move the points of a D3Object into the system of a TRACKSAMPLE.
; Arguments:  Arg1: -> D3Object.
;             Arg2: -> TRACKSAMPLE.
;             Arg3: Distance along the T axis.
;             Arg4: Factor of the length (z).
; Return:     Nothing.

RacePlaceObject proc uses xbx xdi xsi, pObject:POINTER, pSample:POINTER, r4Shift:REAL4, r4Long:REAL4
  local r4Z:REAL4, dLeft:DWORD

  mov xbx, pSample
  mov xcx, pObject
  mov xcx, [xcx].$Obj(D3Object).pVectrons
  m2m dLeft, [xcx].$Obj(Collection).dCount, eax
  mov xsi, [xcx].$Obj(Collection).pItems
  .while dLeft != 0
    mov xdi, [xsi]
    movss xmm0, [xdi].D3Vectron.Vo.r4Z
    mulss xmm0, r4Long
    addss xmm0, r4Shift
    movss r4Z, xmm0
    VMad [xdi].D3Vectron.Vt, [xbx].TRACKSAMPLE.Pos, [xbx].TRACKSAMPLE.R, [xdi].D3Vectron.Vo.r4X
    VMad [xdi].D3Vectron.Vt, [xdi].D3Vectron.Vt, [xbx].TRACKSAMPLE.U, [xdi].D3Vectron.Vo.r4Y
    VMad [xdi].D3Vectron.Vt, [xdi].D3Vectron.Vt, [xbx].TRACKSAMPLE.T, r4Z
    add xsi, sizeof POINTER
    dec dLeft
  .endw
  ret
RacePlaceObject endp

; ==================================================================================================
;    HoverRace implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     HoverRace.ChangeTrack
; Purpose:    Another track was loaded: read its best time and its ghost.
; Arguments:  None.
; Return:     Nothing.

Method HoverRace.ChangeTrack, uses xsi
  SetObject xsi
  OCall xsi.ReadTimes
  OCall xsi.ReadGhost
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HoverRace.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method HoverRace.Done, uses xsi
  SetObject xsi
  .if [xsi].pGhost != NULL
    MemFree [xsi].pGhost
  .endif
  .if [xsi].pRecord != NULL
    MemFree [xsi].pRecord
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HoverRace.ChooseLine
; Purpose:    A computer pilot chooses where it drives and when it uses its extra.
; Arguments:  Arg1: -> GLIDER.
;             Arg2: Time since the last picture [s].
; Return:     Nothing.

Method HoverRace.ChooseLine, uses xbx xdi xsi, pGlider:POINTER, r4Time:REAL4
  local r4Limit:REAL4, r4Value:REAL4, r4Ahead:REAL4, dLeft:DWORD, dClose:DWORD, dIndex:DWORD, r4Gain:REAL4

  SetObject xsi
  mov xbx, pGlider
  movss xmm0, [xbx].GLIDER.Place.Sample.r4Half
  subss xmm0, $CReal4(4.2)                              ;Not nearer to the edge [m]
  movss r4Limit, xmm0
  RcCountDown [xbx].GLIDER.r4LineWait, r4Time
  .if [xbx].GLIDER.r4LineWait == 0
    invoke TrackRandom, [xsi].pTrack, $CReal4(-0.75), $CReal4(0.75) ;Part of the half width
    mulss xmm0, r4Limit
    movss [xbx].GLIDER.r4Line, xmm0
    invoke TrackRandom, [xsi].pTrack, $CReal4(2.0), $CReal4(5.0) ;Another line after 2 to 5 s
    movss [xbx].GLIDER.r4LineWait, xmm0
  .endif

  ;Look for gliders in the way
  mov dClose, 0
  lea xdi, [xsi].Player
  m2m dLeft, [xsi].dGliders, eax
  .while dLeft != 0
    .if xdi != xbx
      invoke RaceAhead, [xsi].pTrack, [xbx].GLIDER.Place.Sample.r4At, [xdi].GLIDER.Place.Sample.r4At
      movss r4Ahead, xmm0
      andps xmm0, OWORD ptr Tk16Abs
      comiss xmm0, $CReal4(70.0)                        ;Somebody is near [m]
      .if CARRY?
        inc dClose
      .endif
      movss xmm0, r4Ahead
      comiss xmm0, $CReal4(1.0)
      jb @@Next
      comiss xmm0, $CReal4(32.0)                        ;Only the next 32 m are important
      ja @@Next
      movss xmm0, [xbx].GLIDER.r4Speed
      addss xmm0, r4TkTwo
      comiss xmm0, [xdi].GLIDER.r4Speed
      jb @@Next
      movss xmm0, [xbx].GLIDER.r4Line
      subss xmm0, [xdi].GLIDER.Place.r4Side
      movss r4Value, xmm0
      andps xmm0, OWORD ptr Tk16Abs
      comiss xmm0, $CReal4(4.6)                         ;Enough space beside it [m]
      ja @@Next
      ;Pass on the side with more space
      movss xmm0, [xdi].GLIDER.Place.r4Side
      xorps xmm1, xmm1
      comiss xmm0, xmm1
      .if CARRY?
        addss xmm0, $CReal4(5.4)                        ;Beside the other one [m]
      .else
        subss xmm0, $CReal4(5.4)
      .endif
      movss [xbx].GLIDER.r4Line, xmm0
      m2m [xbx].GLIDER.r4LineWait, $CReal4(1.5), eax
@@Next:
    .endif
    add xdi, sizeof GLIDER
    dec dLeft
  .endw
  movss xmm0, [xbx].GLIDER.r4Line
  minss xmm0, r4Limit
  xorps xmm1, xmm1
  subss xmm1, r4Limit
  maxss xmm0, xmm1
  movss [xbx].GLIDER.r4Line, xmm0

  ;Extra: a pulse only if there is somebody to hit
  .if [xbx].GLIDER.dExtra != EXTRA_NONE
    RcCountDown [xbx].GLIDER.r4ExtraWait, r4Time
    .if [xbx].GLIDER.r4ExtraWait == 0
      .if [xbx].GLIDER.dExtra != EXTRA_PULSE || dClose != 0
        mov [xbx].GLIDER.bUse, TRUE
      .endif
    .endif
  .endif

  ;The engine depends a little on the distance to the player: the race stays interesting
  lea xdi, [xsi].Player
  mov xax, xbx
  sub xax, xdi
  xor edx, edx
  mov ecx, sizeof GLIDER
  div ecx
  mov dIndex, eax
  .if eax != 0
    mov eax, [xsi].dLevel
    lea xcx, r4RcLevels
    movss xmm0, REAL4 ptr [xcx + 4*xax]
    lea xcx, r4RcSkills
    m2m [xbx].GLIDER.r4Skill, REAL4 ptr [xcx + 4*xax], edx
    cvtsi2ss xmm1, dIndex
    mulss xmm1, $CReal4(0.016)
    addss xmm0, xmm1
    movss [xbx].GLIDER.r4Engine, xmm0
    ;Way in front of the player, all laps
    mov eax, [xbx].GLIDER.dLaps
    sub eax, [xdi].GLIDER.dLaps
    cvtsi2ss xmm0, eax
    mov xcx, [xsi].pTrack
    mulss xmm0, [xcx].$Obj(HoverTrack).r4Length
    addss xmm0, [xbx].GLIDER.r4Progress
    subss xmm0, [xdi].GLIDER.r4Progress
    mulss xmm0, $CReal4(-0.0004)                        ;Ahead: slower, behind: faster. So the race stays exciting
    minss xmm0, $CReal4(0.05)
    maxss xmm0, $CReal4(-0.08)                          ;At most 8 % slower, 5 % faster
    addss xmm0, [xbx].GLIDER.r4Engine
    movss [xbx].GLIDER.r4Engine, xmm0
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HoverRace.Collide
; Purpose:    Gliders that touch each other are pushed apart.
; Arguments:  None.
; Return:     Nothing.

Method HoverRace.Collide, uses xbx xdi xsi
  local dFirst:DWORD, dSecond:DWORD, r4X:REAL4, r4Z:REAL4, r4Push:REAL4, r4Hard:REAL4, pTouch[2]:POINTER, dSide:DWORD

  SetObject xsi
  mov dFirst, 0
  .while TRUE
    mov eax, dFirst
    .break .if eax >= [xsi].dGliders
    imul ecx, eax, sizeof GLIDER
    lea xbx, [xsi + xcx].$Obj(HoverRace).Player
    inc eax
    mov dSecond, eax
    .while TRUE
      mov eax, dSecond
      .break .if eax >= [xsi].dGliders
      imul ecx, eax, sizeof GLIDER
      lea xdi, [xsi + xcx].$Obj(HoverRace).Player
      movss xmm0, [xdi].GLIDER.Pos.r4Y
      subss xmm0, [xbx].GLIDER.Pos.r4Y
      andps xmm0, OWORD ptr Tk16Abs
      comiss xmm0, r4TkThree
      ja @@Next
      movss xmm0, [xdi].GLIDER.Pos.r4X
      subss xmm0, [xbx].GLIDER.Pos.r4X
      movss xmm1, [xdi].GLIDER.Pos.r4Z
      subss xmm1, [xbx].GLIDER.Pos.r4Z
      movss r4X, xmm0
      movss r4Z, xmm1
      mulss xmm0, xmm0
      mulss xmm1, xmm1
      addss xmm0, xmm1
      sqrtss xmm0, xmm0
      comiss xmm0, r4RcTouch
      ja @@Next
      maxss xmm0, $CReal4(0.01)
      movss xmm1, r4RcTouch
      subss xmm1, xmm0
      mulss xmm1, r4TkHalf
      movss r4Push, xmm1
      for Axis, <X, Z>                                  ;;Direction from the first to the second
        movss xmm1, r4&Axis
        divss xmm1, xmm0
        movss r4&Axis, xmm1
        mulss xmm1, r4Push
        movss xmm2, [xdi].GLIDER.Pos.r4&Axis
        addss xmm2, xmm1
        movss [xdi].GLIDER.Pos.r4&Axis, xmm2
        movss xmm2, [xbx].GLIDER.Pos.r4&Axis
        subss xmm2, xmm1
        movss [xbx].GLIDER.Pos.r4&Axis, xmm2
      endm
      ;Speed towards each other
      movss xmm0, [xbx].GLIDER.Vel.r4X
      subss xmm0, [xdi].GLIDER.Vel.r4X
      mulss xmm0, r4X
      movss xmm1, [xbx].GLIDER.Vel.r4Z
      subss xmm1, [xdi].GLIDER.Vel.r4Z
      mulss xmm1, r4Z
      addss xmm0, xmm1
      xorps xmm1, xmm1
      comiss xmm0, xmm1
      jbe @@Next
      movss r4Hard, xmm0
      mulss xmm0, $CReal4(0.65)
      movss r4Push, xmm0
      for Axis, <X, Z>
        movss xmm1, r4Push
        mulss xmm1, r4&Axis
        movss xmm2, [xdi].GLIDER.Vel.r4&Axis
        addss xmm2, xmm1
        movss [xdi].GLIDER.Vel.r4&Axis, xmm2
        movss xmm2, [xbx].GLIDER.Vel.r4&Axis
        subss xmm2, xmm1
        movss [xbx].GLIDER.Vel.r4&Axis, xmm2
      endm
      ;Damage: never the last bit of the shield
      movss xmm0, r4Hard
      comiss xmm0, $CReal4(4.0)
      jb @@Next
      mov pTouch[0], xbx
      mov pTouch[sizeof(POINTER)], xdi
      for Item, <0, 1>
        mov xcx, pTouch[Item*sizeof(POINTER)]
        .if [xcx].GLIDER.r4Hit == 0 && [xcx].GLIDER.r4Armor == 0 && [xcx].GLIDER.r4Dead == 0
          movss xmm0, r4Hard
          mulss xmm0, $CReal4(0.35)
          movss xmm1, [xcx].GLIDER.r4Shield
          movss xmm2, xmm1
          subss xmm1, xmm0
          minss xmm2, r4TkThree
          maxss xmm1, xmm2
          movss [xcx].GLIDER.r4Shield, xmm1
          m2m [xcx].GLIDER.r4Hit, $CReal4(0.3), eax
        .endif
      endm
@@Next:
      inc dSecond
    .endw
    inc dFirst
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  RaceTurned
; Purpose:    Turn a system around its U axis.
; Arguments:  Arg1: -> TRACKSAMPLE, result. Its position is not changed.
;             Arg2: -> TRACKSAMPLE, source.
;             Arg3: Angle [rad].
; Return:     Nothing.

RaceTurned proc uses xbx xdi, pResult:POINTER, pSample:POINTER, r4Turn:REAL4
  local r4Sin:REAL4, r4Cos:REAL4

  mov xdi, pResult
  mov xbx, pSample
  fld r4Turn
  fsincos
  fstp r4Cos
  fstp r4Sin
  for Axis, <r4X, r4Y, r4Z>
    movss xmm0, [xbx].TRACKSAMPLE.R.Axis
    movss xmm1, [xbx].TRACKSAMPLE.T.Axis
    movss xmm2, xmm0
    movss xmm3, xmm1
    mulss xmm0, r4Cos
    mulss xmm1, r4Sin
    subss xmm0, xmm1
    movss [xdi].TRACKSAMPLE.R.Axis, xmm0
    mulss xmm2, r4Sin
    mulss xmm3, r4Cos
    addss xmm2, xmm3
    movss [xdi].TRACKSAMPLE.T.Axis, xmm2
  endm
  VCopy [xdi].TRACKSAMPLE.U, [xbx].TRACKSAMPLE.U
  ret
RaceTurned endp

; --------------------------------------------------------------------------------------------------
; Procedure:  RaceVisible
; Purpose:    Check if a point is in front of the camera and not too far away.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: -> D3Vector.
; Return:     eax = TRUE if it is visible.
;             xmm0 = distance in the direction of the view.

RaceVisible proc uses xbx xdi, pCam:POINTER, pPoint:POINTER
  local Diff:D3Vector

  mov xdi, pCam
  mov xbx, pPoint
  VSub Diff, [xbx].D3Vector, [xdi].$Obj(D3RasterCamera).Displacement
  VDot Diff, [xdi].$Obj(D3RasterCamera).VectronZ.Vt
  xor eax, eax
  comiss xmm0, $CReal4(-4.0)                            ;A little behind the camera is allowed [m]
  .if !CARRY?
    comiss xmm0, $CReal4(520.0)                         ;Farther away it is not visible [m]
    .if CARRY?
      inc eax
    .endif
  .endif
  ret
RaceVisible endp

RcLampLight macro Color:req, Axis:req                   ;;Add the light in Pose.Pos to Shine
  movss xmm0, Pose.Pos.r4&Axis
  mulss xmm0, $CReal4(0.0016)                           ;;Less than 1/256: it comes from above
  addss xmm0, Shine.Ambient.r4&Color
  movss Shine.Ambient.r4&Color, xmm0
endm

; --------------------------------------------------------------------------------------------------
; Method:     HoverRace.DrawGlider
; Purpose:    Draw a glider with its shadow, flames and protection.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: -> SceneLight.
;             Arg3: -> GLIDER.
;             Arg4: Number of the hull.
; Return:     Nothing.

Method HoverRace.DrawGlider, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera), pLight:$ObjPtr(SceneLight), pGlider:POINTER, dHull:DWORD
  local Shadow:TRACKSAMPLE, r4Long:REAL4, dModel:DWORD, Pose:MODELPOSE, Shine:SCENESHINE, dTunnel:DWORD, pTrack:POINTER

  SetObject xsi
  mov xbx, pGlider
  mov xdi, pCam
  invoke RaceVisible, xdi, addr [xbx].GLIDER.Pos
  .if eax == FALSE
    ExitMethod
  .endif
  mov dModel, MODEL_FINE
  movss r4Long, xmm0
  comiss xmm0, $CReal4(30.0)                            ;Farther away the simple shape is enough [m]
  .if !CARRY?
    mov dModel, MODEL_SIMPLE
  .endif

  ;Light at this place
  m2m pTrack, [xsi].pTrack, xax
  mov xcx, pTrack
  s2s Shine, [xcx].$Obj(HoverTrack).Shine, xmm0, xmm1, xax, xdx
  invoke TrackInRange, pTrack, [xbx].GLIDER.Place.Sample.r4At, RANGE_TUNNEL
  mov dTunnel, eax
  .if eax != FALSE
    for Item, <r4Blue, r4Green, r4Red>
      m2z Shine.SunLight.Item
      m2m Shine.Ambient.Item, $CReal4(0.85), eax
      m2m Shine.SkyColor.Item, $CReal4(170.0), eax      ;;Lamps at the ceiling
      m2m Shine.LandColor.Item, $CReal4(56.0), eax
    endm
  .else
    m2z Pose.Pos.r4X                                    ;Street lamps
    m2z Pose.Pos.r4Y
    m2z Pose.Pos.r4Z
    invoke TrackLampLight, addr [xbx].GLIDER.Pos, offset TkUp, addr Pose.Pos
    RcLampLight Blue, X
    RcLampLight Green, Y
    RcLampLight Red, Z
  .endif

  ;Soft shadow directly below it, then the shadow of the sun for the player
  movss xmm0, r4Long
  comiss xmm0, $CReal4(150.0)                           ;[m]
  .if CARRY? && [xbx].GLIDER.Place.Sample.r4Gap == 0
    mov xdi, pTrack
    OCall xdi::HoverTrack.DrawShade, pCam, addr [xbx].GLIDER.Axes, [xbx].GLIDER.dIndex, $CReal4(0.62)
  .endif

  VCopy Pose.Pos, [xbx].GLIDER.Axes.Pos
  VCopy Pose.AxisX, [xbx].GLIDER.Axes.R
  VCopy Pose.AxisY, [xbx].GLIDER.Axes.U
  VCopy Pose.AxisZ, [xbx].GLIDER.Axes.T
  for Item, <r4X, r4Y, r4Z>
    m2m Pose.Scale.Item, r4TkOne, eax
  endm
  imul eax, dHull, sizeof D3Vector
  lea xcx, HullColors
  add xcx, xax
  VCopy Pose.Paint, [xcx].D3Vector
  m2z Pose.r4Flash
  m2m Pose.r4Bright, r4TkOne, eax
  .if [xbx].GLIDER.r4Dead != 0
    m2m Pose.r4Bright, $CReal4(0.16), eax               ;Burnt: nearly black
  .elseif [xbx].GLIDER.r4Hit != 0
    m2m Pose.r4Flash, $CReal4(0.34), eax                ;Flashes after a hit
  .elseif [xbx].GLIDER.r4Stun != 0
    m2m Pose.r4Bright, $CReal4(0.45), eax               ;Dark: hit by a wave
  .endif
  mov xdi, [xsi].pModels
  OCall xdi::SceneModels.Draw, pCam, dModel, addr Pose, addr Shine
  .if dHull == 0 && dTunnel == FALSE
    movss xmm0, Shine.SunLight.r4Green                  ;The moon is weaker
    mulss xmm0, $CReal4(0.55)
    minss xmm0, $CReal4(0.55)
    movss r4Long, xmm0
    OCall xdi::SceneModels.CastShadow, pLight, MODEL_FINE, addr Pose, r4Long
  .endif
  mov xdi, pCam

  ;Flames, a little different in each picture
  movss xmm0, [xbx].GLIDER.r4Power
  comiss xmm0, $CReal4(0.06)
  .if !CARRY?
    movss r4Long, xmm0
    mov xcx, [xsi].pTrack
    invoke TrackRandom, xcx, $CReal4(0.8), $CReal4(1.2)
    mulss xmm0, r4Long
    movss r4Long, xmm0
    invoke RacePlaceObject, [xsi].pParts[PART_FLAME*sizeof(POINTER)], addr [xbx].GLIDER.Axes, $CReal4(-2.3), r4Long
    OCall xdi::D3RasterCamera.DrawObject, [xsi].pParts[PART_FLAME*sizeof(POINTER)], 520 ;520: it shines
  .endif
  .if [xbx].GLIDER.r4Armor != 0
    movss xmm0, [xsi].r4Angle
    addss xmm0, xmm0
    movss r4Long, xmm0
    invoke RaceTurned, addr Shadow, addr [xbx].GLIDER.Axes, r4Long
    VCopy Shadow.Pos, [xbx].GLIDER.Pos
    invoke RacePlaceObject, [xsi].pParts[PART_ARMOR*sizeof(POINTER)], addr Shadow, $CReal4(0.0), $CReal4(1.0)
    OCall xdi::D3RasterCamera.DrawObject, [xsi].pParts[PART_ARMOR*sizeof(POINTER)], 420
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HoverRace.Draw
; Purpose:    Draw the gliders, the crystals and the pulses.
; Arguments:  Arg1: -> D3RasterCamera.
; Return:     Nothing.

Method HoverRace.Draw, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera), pLight:$ObjPtr(SceneLight)
  local Sample:TRACKSAMPLE, dIndex:DWORD, dSide:DWORD, r4Place:REAL4

  SetObject xsi
  mov xdi, pCam
  mov [xdi].$Obj(D3RasterCamera).dClosedObjects, TRUE
  mov dIndex, 0
  .while TRUE
    mov eax, dIndex
    .break .if eax >= [xsi].dGliders
    imul ecx, eax, sizeof GLIDER
    lea xbx, [xsi + xcx].$Obj(HoverRace).Player
    OCall xsi.DrawGlider, xdi, pLight, xbx, dIndex
    inc dIndex
  .endw
  .if [xsi].dMode != RACE_MODE_FIGHT
    .if [xsi].bGhost != FALSE
      lea xbx, [xsi].Player                             ;Not inside of the glider
      VSub Sample.Pos, [xbx].GLIDER.Pos, [xsi].Ghost.Pos
      VDot Sample.Pos, Sample.Pos
      comiss xmm0, $CReal4(12.0)                        ;Square of the distance [m^2]
      .if !CARRY?
        OCall xsi.DrawGlider, xdi, pLight, addr [xsi].Ghost, RACE_HULLS - 1
      .endif
    .endif
    ExitMethod
  .endif

  lea xbx, [xsi].Extras
  mov dIndex, EXTRA_COUNT
  .while dIndex != 0
    .if [xbx].RACEEXTRA.r4Wait == 0
      invoke RaceVisible, xdi, addr [xbx].RACEEXTRA.Sample.Pos
      .if eax != FALSE
        invoke RaceTurned, addr Sample, addr [xbx].RACEEXTRA.Sample, [xsi].r4Angle
        VCopy Sample.Pos, [xbx].RACEEXTRA.Sample.Pos
        invoke RacePlaceObject, [xsi].pParts[PART_CRYSTAL*sizeof(POINTER)], addr Sample, $CReal4(0.0), $CReal4(1.0)
        OCall xdi::D3RasterCamera.DrawObject, [xsi].pParts[PART_CRYSTAL*sizeof(POINTER)], 330
      .endif
    .endif
    add xbx, sizeof RACEEXTRA
    dec dIndex
  .endw

  lea xbx, [xsi].Pulses
  mov dIndex, PULSE_COUNT
  .while dIndex != 0
    .if [xbx].RACEPULSE.r4Radius != 0
      mov dSide, 0
      .while dSide < 2                                  ;To the front and to the back
        movss xmm0, [xbx].RACEPULSE.r4At
        .if dSide == 0
          addss xmm0, [xbx].RACEPULSE.r4Radius
        .else
          subss xmm0, [xbx].RACEPULSE.r4Radius
        .endif
        movss r4Place, xmm0
        invoke TrackAt, [xsi].pTrack, r4Place, addr Sample
        invoke RaceVisible, xdi, addr Sample.Pos
        .if eax != FALSE
          for Axis, <r4X, r4Y, r4Z>                     ;;As wide as the road
            movss xmm0, Sample.R.Axis
            mulss xmm0, Sample.r4Half
            movss Sample.R.Axis, xmm0
          endm
          invoke RacePlaceObject, [xsi].pParts[PART_WAVE*sizeof(POINTER)], addr Sample, $CReal4(0.0), $CReal4(1.0)
          OCall xdi::D3RasterCamera.DrawObject, [xsi].pParts[PART_WAVE*sizeof(POINTER)], 480
        .endif
        inc dSide
      .endw
    .endif
    add xbx, sizeof RACEPULSE
    dec dIndex
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HoverRace.DrawLights
; Purpose:    Add the light of the engines to the finished picture.
; Arguments:  Arg1: -> D3RasterCamera.
; Return:     Nothing.

Method HoverRace.DrawLights, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera)
  local Point:D3Vector, dIndex:DWORD, dNozzle:DWORD, r4Size:REAL4, dColor:DWORD, dPower:DWORD

  SetObject xsi
  mov dIndex, 0
  .while TRUE
    mov eax, dIndex
    .break .if eax >= [xsi].dGliders
    imul ecx, eax, sizeof GLIDER
    lea xbx, [xsi + xcx].$Obj(HoverRace).Player
    movss xmm0, [xbx].GLIDER.r4Power
    comiss xmm0, $CReal4(0.06)
    .if !CARRY? && [xbx].GLIDER.r4Dead == 0
      invoke RaceVisible, pCam, addr [xbx].GLIDER.Pos
      .if eax != FALSE
        movss xmm0, [xbx].GLIDER.r4Power
        minss xmm0, r4TkTwo
        movss xmm1, xmm0
        mulss xmm0, $CReal4(0.55)                       ;The larger, the more power [m]
        addss xmm0, $CReal4(0.45)
        movss r4Size, xmm0
        mulss xmm1, $CReal4(90.0)
        addss xmm1, $CReal4(70.0)
        cvttss2si eax, xmm1
        mov dPower, eax
        mov dNozzle, 0
        .while dNozzle < 3
          mov eax, dNozzle
          lea xcx, NozzleColors
          m2m dColor, DWORD ptr [xcx + 4*xax], edx
          imul eax, eax, sizeof D3Vector
          lea xdi, Nozzles
          add xdi, xax
          invoke MeshPoint, addr Point, addr [xbx].GLIDER.Axes, [xdi].D3Vector.r4X, [xdi].D3Vector.r4Y, [xdi].D3Vector.r4Z
          invoke GlowLight, pCam, addr Point, r4Size, dColor, dPower
          inc dNozzle
        .endw
      .endif
    .endif
    inc dIndex
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HoverRace.FinishLap
; Purpose:    A glider has crossed the line at the end of a lap.
; Arguments:  Arg1: -> GLIDER.
;             Arg2: Number of the glider, 0 = player.
;             Arg3: Time since the start of the race [s].
; Return:     Nothing.

Method HoverRace.FinishLap, uses xbx xsi, pGlider:POINTER, dNumber:DWORD, r4Clock:REAL4
  SetObject xsi
  mov xbx, pGlider
  .if dNumber == 0
    m2m [xsi].r4Message, $CReal4(5.0), eax              ;[s]
    mov [xsi].bRecord, FALSE
    m2z [xsi].r4Delta
  .endif
  .if [xsi].dMode == RACE_MODE_TIME
    movss xmm0, [xbx].GLIDER.r4LastLap
    .if [xsi].r4Best != 0
      movss xmm1, xmm0
      subss xmm1, [xsi].r4Best
      movss [xsi].r4Delta, xmm1
    .endif
    .if [xbx].GLIDER.bLapPilot == FALSE                 ;Only laps without the computer count
      comiss xmm0, [xsi].r4Best
      .if CARRY? || [xsi].r4Best == 0
        movss [xsi].r4Best, xmm0
        mov [xsi].bRecord, TRUE
        OCall xsi.StoreTime
      .endif
      ;The ghost drives the best lap that was recorded
      .if [xsi].pRecord != NULL && [xsi].dRecord > 20 && [xsi].dRecord < GHOST_MAX ;More than 1 s
        movss xmm0, [xbx].GLIDER.r4LastLap
        comiss xmm0, [xsi].GhostHead.r4Time
        .if CARRY? || [xsi].GhostHead.dCount == 0
          movss [xsi].GhostHead.r4Time, xmm0
          m2m [xsi].GhostHead.dCount, [xsi].dRecord, eax
          mov xax, [xsi].pGhost
          mov xcx, [xsi].pRecord
          mov [xsi].pRecord, xax
          mov [xsi].pGhost, xcx
          OCall xsi.StoreGhost
        .endif
      .endif
    .endif
    mov [xsi].dRecord, 0
    m2m [xbx].GLIDER.bLapPilot, [xsi].bPilot, eax
    .if [xsi].bRecord != FALSE
      invoke RacePlaySound, xsi, xbx, SND_RECORD, $CReal4(0.6)
    .else
      invoke RacePlaySound, xsi, xbx, SND_LAP, $CReal4(0.5)
    .endif
  .elseif [xbx].GLIDER.dFinish == 0
    .if [xbx].GLIDER.dLaps >= RACE_LAPS
      movss xmm0, r4Clock                               ;The line was crossed a moment ago
      subss xmm0, [xbx].GLIDER.r4LapTime
      movss [xbx].GLIDER.r4RaceTime, xmm0
      inc [xsi].dFinished
      m2m [xbx].GLIDER.dFinish, [xsi].dFinished, eax
      .if dNumber == 0
        mov [xsi].dState, RACE_DONE
        .if [xbx].GLIDER.dFinish == 1
          invoke RacePlaySound, xsi, xbx, SND_RECORD, $CReal4(0.7)
        .else
          invoke RacePlaySound, xsi, xbx, SND_FINISH, $CReal4(0.6)
        .endif
      .endif
    .elseif dNumber == 0
      invoke RacePlaySound, xsi, xbx, SND_LAP, $CReal4(0.5)
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HoverRace.Init
; Purpose:    Initialize the object: create the shapes and read the best times.
; Arguments:  Arg1: -> Owner object.
;             Arg2: -> D3Scene, owner of the shapes.
;             Arg3: -> HoverTrack.
; Return:     Nothing.

Method HoverRace.Init, uses xbx xdi xsi, pOwner:POINTER, pScene:$ObjPtr(D3Scene), pTrack:$ObjPtr(HoverTrack)
  local pTarget:POINTER

  SetObject xsi
  ACall xsi.Init, pOwner
  m2m [xsi].pTrack, pTrack, xax
  xor ebx, ebx
  .while ebx < PART_COUNT
    OCall pScene::D3Scene.NewObject
    mov [xsi + sizeof(POINTER)*xbx].$Obj(HoverRace).pParts, xax
    inc ebx
  .endw
  lea xdi, HoverShapes
  mov ebx, HOVER_SHAPES
  .while ebx != 0
    mov eax, [xdi].HOVERSHAPE.dPart
    .if eax != PART_HULL
      m2m pTarget, [xsi + sizeof(POINTER)*xax].$Obj(HoverRace).pParts, xcx
      invoke ShapeAdd, pTarget, xdi, $CReal4(1.0), [xdi].HOVERSHAPE.dColor, TRUE
    .endif
    add xdi, sizeof HOVERSHAPE
    dec ebx
  .endw
  MemAlloc GHOST_MAX*sizeof(GHOSTPOINT)
  mov [xsi].pGhost, xax
  MemAlloc GHOST_MAX*sizeof(GHOSTPOINT)
  mov [xsi].pRecord, xax
  OCall xsi.ChangeTrack
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HoverRace.PlaceCamera
; Purpose:    Move the camera behind the glider.
; Arguments:  Arg1: -> D3RasterCamera.
;             Arg2: Time since the last picture [s].
; Return:     Nothing.

Method HoverRace.PlaceCamera, uses xbx xdi xsi, pCam:$ObjPtr(D3RasterCamera), r4Time:REAL4
  local Eye:D3Vector, Aim:D3Vector, Ahead:D3Vector, Right:D3Vector, Up:D3Vector, Place:TRACKPLACE
  local r4Value:REAL4, r4Follow:REAL4, r4Tan:REAL4

  SetObject xsi
  lea xbx, [xsi].Player
  mov xdi, pCam

  m2m r4Follow, r4Time, eax
  .if [xsi].bCamReset != FALSE
    mov [xsi].bCamReset, FALSE
    m2m r4Follow, r4TkOne, eax                          ;At once
    m2m [xsi].dCamIndex, [xbx].GLIDER.dIndex, eax
  .endif
  ;Direction: follows the nose
  movss xmm0, [xbx].GLIDER.r4Yaw
  subss xmm0, [xsi].r4CamYaw
  movss r4Value, xmm0
  invoke RaceAngle, r4Value
  movss xmm1, r4Follow
  mulss xmm1, $CReal4(5.5)                              ;Rate at which the camera follows
  minss xmm1, r4TkOne
  mulss xmm0, xmm1
  addss xmm0, [xsi].r4CamYaw
  movss r4Value, xmm0
  invoke RaceAngle, r4Value
  movss [xsi].r4CamYaw, xmm0
  ;Inclination: half of the bank
  for Axis, <r4X, r4Y, r4Z>
    movss xmm0, [xbx].GLIDER.Up.Axis
    addss xmm0, TkUp.Axis
    mulss xmm0, r4TkHalf
    movss r4Value, xmm0
    RcToward [xsi].CamUp.Axis, r4Value, $CReal4(5.0), r4Follow
  endm
  movss xmm0, [xbx].GLIDER.Place.Sample.T.r4Y           ;Slope of the track
  movss r4Value, xmm0
  RcToward [xsi].CamAhead.r4Y, r4Value, $CReal4(5.0), r4Follow

  fld [xsi].r4CamYaw
  fsincos
  fstp Ahead.r4Z
  fstp Ahead.r4X
  m2m Ahead.r4Y, [xsi].CamAhead.r4Y, eax
  VNormal Ahead
  ;Further back at a high speed
  movss xmm0, [xbx].GLIDER.r4Speed
  mulss xmm0, $CReal4(-0.022)                           ;Up to so much ...
  minss xmm0, $CReal4(0.5)
  subss xmm0, $CReal4(6.6)                              ;Usual distance behind the glider [m]
  movss r4Value, xmm0
  VMad Eye, [xbx].GLIDER.Pos, Ahead, r4Value
  VMad Eye, Eye, TkUp, $CReal4(2.5)                     ;Height above the glider [m]
  VMad Aim, [xbx].GLIDER.Pos, Ahead, $CReal4(9.0)       ;Looks at a point 9 m ahead of it
  VMad Aim, Aim, TkUp, $CReal4(0.9)

  ;Never below the track or behind a wall
  invoke TrackFind, [xsi].pTrack, addr Eye, addr [xsi].dCamIndex, addr Place
  movss xmm0, Place.r4Side
  movss xmm1, xmm0
  andps xmm1, OWORD ptr Tk16Abs
  movss xmm2, Place.Sample.r4Half
  subss xmm2, $CReal4(0.6)
  comiss xmm1, xmm2
  .if !CARRY?
    subss xmm2, xmm1                                    ;Negative
    xorps xmm3, xmm3
    comiss xmm0, xmm3
    .if CARRY?
      subss xmm3, xmm2
      movss xmm2, xmm3
    .endif
    movss r4Value, xmm2
    VMad Eye, Eye, Place.Sample.R, r4Value
  .endif
  movss xmm0, Place.r4Height
  addss xmm0, $CReal4(1.7)
  maxss xmm0, Eye.r4Y
  movss Eye.r4Y, xmm0

  VSub Ahead, Aim, Eye
  VNormal Ahead
  VCopy Up, [xsi].CamUp
  VCross Right, Up, Ahead
  VNormal Right
  VCross Up, Ahead, Right
  VCopy [xdi].$Obj(D3RasterCamera).VectronX.Vt, Right
  VCopy [xdi].$Obj(D3RasterCamera).VectronY.Vt, Up
  VCopy [xdi].$Obj(D3RasterCamera).VectronZ.Vt, Ahead
  VCopy [xdi].$Obj(D3RasterCamera).Displacement, Eye

  ;Wider view during a boost
  movss xmm0, [xbx].GLIDER.r4Speed
  xorps xmm1, xmm1
  maxss xmm0, xmm1
  mulss xmm0, $CReal4(0.0016)
  addss xmm0, $CReal4(0.55)
  movss r4Tan, xmm0
  RcToward [xsi].r4CamTan, r4Tan, $CReal4(4.0), r4Follow
  m2m [xdi].$Obj(D3RasterCamera).r4ViewTan, [xsi].r4CamTan, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  RaceTimesPath
; Purpose:    Get the path of the file with the best times: in the folder of the EXE.
; Arguments:  Arg1: -> Buffer with MAX_PATH + 32 characters.
; Return:     Nothing.

RaceTimesPath proc pBuffer:POINTER
  invoke GetModuleFileName, 0, pBuffer, MAX_PATH
  invoke PathRemoveFileSpec, pBuffer
  invoke StrCat, pBuffer, $OfsCStr("\Hover3D_Times.dat")
  ret
RaceTimesPath endp

; --------------------------------------------------------------------------------------------------
; Method:     HoverRace.ReadTimes
; Purpose:    Read the best times and find the one of this track.
; Arguments:  None.
; Return:     Nothing.

Method HoverRace.ReadTimes, uses xbx xsi
  local cPath[MAX_PATH + 32]:CHR, hFile:HANDLE, dRead:DWORD, dCheck:DWORD

  SetObject xsi
  mov dRead, 0
  invoke RaceTimesPath, addr cPath
  invoke CreateFile, addr cPath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, 0
  .if xax != INVALID_HANDLE_VALUE
    mov hFile, xax
    invoke ReadFile, hFile, addr [xsi].Times, sizeof(HOVERTIMES), addr dRead, NULL
    invoke CloseHandle, hFile
  .endif
  .if dRead != sizeof(HOVERTIMES) || [xsi].Times.dMagic != HOVER_TIME_MAGIC || [xsi].Times.dNext >= HOVER_TIME_COUNT
    invoke MemZero, addr [xsi].Times, sizeof(HOVERTIMES)
    mov [xsi].Times.dMagic, HOVER_TIME_MAGIC
  .endif
  mov xcx, [xsi].pTrack
  m2m dCheck, [xcx].$Obj(HoverTrack).dCheck, eax
  m2z [xsi].r4Best
  xor ebx, ebx
  .while ebx < HOVER_TIME_COUNT
    mov eax, dCheck
    .if eax == [xsi + sizeof(HOVERTIME)*xbx].$Obj(HoverRace).Times.Entries.dCheck
      ;Only a sensible number: 1..100000 s
      movss xmm0, [xsi + sizeof(HOVERTIME)*xbx].$Obj(HoverRace).Times.Entries.r4Best
      comiss xmm0, r4TkOne
      .if !CARRY?
        comiss xmm0, $CReal4(100000.0)                  ;[s]
        .if CARRY?
          movss [xsi].r4Best, xmm0
        .endif
      .endif
      .break
    .endif
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  RaceGhostPath
; Purpose:    Get the name of the file with the ghost of a track.
; Arguments:  Arg1: -> Buffer, MAX_PATH + 32 characters.
;             Arg2: Checksum of the track.
; Return:     Nothing.

RaceGhostPath proc pBuffer:POINTER, dCheck:DWORD
  local cName[40]:CHR

  invoke GetModuleFileName, 0, pBuffer, MAX_PATH
  invoke PathRemoveFileSpec, pBuffer
  invoke wsprintf, addr cName, $OfsCStr("\Hover3D_Ghost_%08X.dat"), dCheck
  invoke StrCat, pBuffer, addr cName
  ret
RaceGhostPath endp

; --------------------------------------------------------------------------------------------------
; Method:     HoverRace.ReadGhost
; Purpose:    Read the ghost of this track.
; Arguments:  None.
; Return:     Nothing.

Method HoverRace.ReadGhost, uses xbx xsi
  local cPath[MAX_PATH + 32]:CHR, hFile:HANDLE, dRead:DWORD, dBytes:DWORD, dCheck:DWORD

  SetObject xsi
  mov [xsi].bGhost, FALSE
  mov [xsi].dRecord, 0
  mov xcx, [xsi].pTrack
  m2m dCheck, [xcx].$Obj(HoverTrack).dCheck, eax
  invoke MemZero, addr [xsi].GhostHead, sizeof(GHOSTHEADER)
  .if [xsi].pGhost == NULL
    ExitMethod
  .endif
  invoke RaceGhostPath, addr cPath, dCheck
  invoke CreateFile, addr cPath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, 0
  .if xax != INVALID_HANDLE_VALUE
    mov hFile, xax
    mov dRead, 0
    invoke ReadFile, hFile, addr [xsi].GhostHead, sizeof(GHOSTHEADER), addr dRead, NULL
    mov eax, dCheck
    .if dRead == sizeof(GHOSTHEADER) && [xsi].GhostHead.dMagic == GHOST_MAGIC && [xsi].GhostHead.dCheck == eax && \
        [xsi].GhostHead.dCount <= GHOST_MAX
      imul eax, [xsi].GhostHead.dCount, sizeof GHOSTPOINT
      mov dBytes, eax
      mov dRead, 0
      invoke ReadFile, hFile, [xsi].pGhost, dBytes, addr dRead, NULL
      mov eax, dRead
      .if eax != dBytes
        mov [xsi].GhostHead.dCount, 0
      .endif
      ;Only sensible numbers
      mov xbx, [xsi].pGhost
      imul ecx, [xsi].GhostHead.dCount, GHOST_VALUES
      movss xmm1, $CReal4(5000.0)                       ;No place and no angle is larger
      .while ecx != 0
        movss xmm0, REAL4 ptr [xbx]
        andps xmm0, OWORD ptr Tk16Abs
        comiss xmm1, xmm0
        .if CARRY?
          mov [xsi].GhostHead.dCount, 0
          .break
        .endif
        add xbx, sizeof REAL4
        dec ecx
      .endw
    .else
      mov [xsi].GhostHead.dCount, 0
    .endif
    invoke CloseHandle, hFile
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HoverRace.RecordGhost
; Purpose:    Store the place of the player 20 times per second.
; Arguments:  None.
; Return:     Nothing.

Method HoverRace.RecordGhost, uses xbx xsi
  SetObject xsi
  lea xbx, [xsi].Player
  .if [xsi].pRecord != NULL && [xsi].dRecord < GHOST_MAX && \
      ([xbx].GLIDER.dLaps != 0 || [xbx].GLIDER.r4Progress < 80000000h) ;Not negative: it has passed the start line
    cvtsi2ss xmm0, [xsi].dRecord
    mulss xmm0, $CReal4(0.05)
    comiss xmm0, [xbx].GLIDER.r4LapTime
    .if CARRY? || ZERO?
      imul ecx, [xsi].dRecord, sizeof GHOSTPOINT
      add xcx, [xsi].pRecord
      VCopy [xcx].GHOSTPOINT.Pos, [xbx].GLIDER.Pos
      VCopy [xcx].GHOSTPOINT.Up, [xbx].GLIDER.Up
      for Item, <r4Yaw, r4Roll, r4Power>
        m2m [xcx].GHOSTPOINT.Item, [xbx].GLIDER.Item, eax
      endm
      inc [xsi].dRecord
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HoverRace.StoreGhost
; Purpose:    Write the ghost of this track to its file.
; Arguments:  None.
; Return:     Nothing.

Method HoverRace.StoreGhost, uses xsi
  local cPath[MAX_PATH + 32]:CHR, hFile:HANDLE, dWritten:DWORD, dBytes:DWORD

  SetObject xsi
  mov xcx, [xsi].pTrack
  m2m [xsi].GhostHead.dCheck, [xcx].$Obj(HoverTrack).dCheck, eax
  mov [xsi].GhostHead.dMagic, GHOST_MAGIC
  invoke RaceGhostPath, addr cPath, [xsi].GhostHead.dCheck
  invoke CreateFile, addr cPath, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0
  .if xax != INVALID_HANDLE_VALUE
    mov hFile, xax
    invoke WriteFile, hFile, addr [xsi].GhostHead, sizeof(GHOSTHEADER), addr dWritten, NULL
    imul eax, [xsi].GhostHead.dCount, sizeof GHOSTPOINT
    mov dBytes, eax
    invoke WriteFile, hFile, [xsi].pGhost, dBytes, addr dWritten, NULL
    invoke CloseHandle, hFile
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HoverRace.UpdateGhost
; Purpose:    Place the ghost where the best lap was at this time.
; Arguments:  None.
; Return:     Nothing.

Method HoverRace.UpdateGhost, uses xbx xdi xsi
  local r4Part:REAL4, r4Turn:REAL4

  SetObject xsi
  mov [xsi].bGhost, FALSE
  lea xbx, [xsi].Player
  .if [xsi].dMode != RACE_MODE_TIME || [xsi].dState != RACE_RUN || [xsi].GhostHead.dCount == 0
    ExitMethod
  .endif
  .if [xbx].GLIDER.dLaps == 0 && [xbx].GLIDER.r4Progress >= 80000000h
    ExitMethod                                          ;Before the start line
  .endif
  movss xmm0, [xbx].GLIDER.r4LapTime
  mulss xmm0, $CReal4(20.0)                             ;20 values per second
  cvttss2si eax, xmm0
  cvtsi2ss xmm1, eax
  subss xmm0, xmm1
  movss r4Part, xmm0
  lea ecx, [eax + 1]
  .if ecx >= [xsi].GhostHead.dCount
    ExitMethod                                          ;It has finished
  .endif
  imul edi, eax, sizeof GHOSTPOINT
  add xdi, [xsi].pGhost
  lea xbx, [xsi].Ghost
  invoke MemZero, xbx, sizeof(GLIDER)
  for Item, <Pos.r4X, Pos.r4Y, Pos.r4Z, Up.r4X, Up.r4Y, Up.r4Z, r4Roll, r4Power>
    movss xmm0, [xdi + sizeof(GHOSTPOINT)].GHOSTPOINT.Item
    subss xmm0, [xdi].GHOSTPOINT.Item
    mulss xmm0, r4Part
    addss xmm0, [xdi].GHOSTPOINT.Item
    movss [xbx].GLIDER.Item, xmm0
  endm
  movss xmm0, [xdi + sizeof(GHOSTPOINT)].GHOSTPOINT.r4Yaw
  subss xmm0, [xdi].GHOSTPOINT.r4Yaw
  movss r4Turn, xmm0
  invoke RaceAngle, r4Turn
  mulss xmm0, r4Part
  addss xmm0, [xdi].GHOSTPOINT.r4Yaw
  movss [xbx].GLIDER.r4Yaw, xmm0
  m2m [xbx].GLIDER.Place.Sample.r4Gap, r4TkOne, eax     ;Without shadow
  invoke GliderAxes, xbx
  mov [xsi].bGhost, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HoverRace.PlaySounds
; Purpose:    Play the sounds of the gliders: compare them with the last picture.
; Arguments:  None.
; Return:     Nothing.

RcRisen macro Member:req, Sound:req, Volume:req         ;;Sound if a value of the glider has become larger
  movss xmm0, [xbx].GLIDER.r4&Member
  comiss xmm0, [xbx].GLIDER.r4Old&Member
  .if !CARRY? && !ZERO?
    invoke RacePlaySound, xsi, xbx, Sound, $CReal4(Volume)
  .endif
  m2m [xbx].GLIDER.r4Old&Member, [xbx].GLIDER.r4&Member, eax
endm

Method HoverRace.PlaySounds, uses xbx xdi xsi
  local dLeft:DWORD, r4Volume:REAL4, r4Pitch:REAL4, r4Pan:REAL4, r4Near:REAL4, pNear:POINTER, Diff:D3Vector

  SetObject xsi
  .if [xsi].pSound == NULL
    ExitMethod
  .endif
  lea xbx, [xsi].Player
  mov pNear, NULL
  m2m r4Near, $CReal4(3600.0), eax                      ;Square of 60 m
  m2m dLeft, [xsi].dGliders, eax
  .while dLeft != 0
    RcRisen Boost, SND_BOOST, 0.7
    RcRisen Glow, SND_SHIELD, 0.6
    RcRisen Hit, SND_HIT, 0.8
    RcRisen Dead, SND_CRASH, 1.0
    lea xdi, [xsi].Player
    .if xdi != xbx
      VSub Diff, [xbx].GLIDER.Pos, [xdi].GLIDER.Pos
      VDot Diff, Diff
      comiss xmm0, r4Near
      .if CARRY?
        movss r4Near, xmm0
        mov pNear, xbx
      .endif
    .endif
    add xbx, sizeof GLIDER
    dec dLeft
  .endw

  ;Engine and wind of the player
  mov xdi, [xsi].pSound
  lea xbx, [xsi].Player
  movss xmm0, [xbx].GLIDER.r4Speed
  andps xmm0, OWORD ptr Tk16Abs
  mulss xmm0, $CReal4(0.0125)
  movss r4Volume, xmm0
  addss xmm0, $CReal4(0.55)
  movss xmm1, [xbx].GLIDER.r4Power
  mulss xmm1, $CReal4(0.22)
  addss xmm0, xmm1
  movss r4Pitch, xmm0
  movss xmm0, [xbx].GLIDER.r4Power
  mulss xmm0, $CReal4(0.17)
  addss xmm0, $CReal4(0.12)
  .if [xbx].GLIDER.r4Dead != 0
    xorps xmm0, xmm0
  .endif
  movss r4Pan, xmm0
  OCall xdi::SoundMixer.PlayLoop, 0, SND_ENGINE, r4Pan, $CReal4(0.0), r4Pitch
  movss xmm0, r4Volume
  mulss xmm0, xmm0
  mulss xmm0, $CReal4(0.22)
  movss r4Volume, xmm0
  OCall xdi::SoundMixer.PlayLoop, 1, SND_WIND, r4Volume, $CReal4(0.0), $CReal4(1.0)
  ;Sliding: speed to the side
  VDot [xbx].GLIDER.Vel, [xbx].GLIDER.Axes.R
  andps xmm0, OWORD ptr Tk16Abs
  subss xmm0, $CReal4(9.0)                              ;Slower than that it makes no noise [m/s]
  mulss xmm0, $CReal4(0.012)
  xorps xmm1, xmm1
  maxss xmm0, xmm1
  minss xmm0, $CReal4(0.25)
  movss r4Volume, xmm0
  OCall xdi::SoundMixer.PlayLoop, 3, SND_WIND, r4Volume, $CReal4(0.0), $CReal4(1.9)
  ;Engine of the next glider
  .if pNear != NULL
    mov xbx, pNear
    invoke RaceHear, xsi, xbx
    movss r4Pan, xmm1
    mulss xmm0, $CReal4(0.30)
    movss r4Volume, xmm0
    movss xmm0, [xbx].GLIDER.r4Speed
    mulss xmm0, $CReal4(0.0125)
    addss xmm0, $CReal4(0.72)
    movss r4Pitch, xmm0
    OCall xdi::SoundMixer.PlayLoop, 2, SND_ENGINE, r4Volume, r4Pan, r4Pitch
  .else
    OCall xdi::SoundMixer.PlayLoop, 2, SND_ENGINE, $CReal4(0.0), $CReal4(0.0), $CReal4(1.0)
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HoverRace.Restart
; Purpose:    Start again.
; Arguments:  None.
; Return:     Nothing.

Method HoverRace.Restart, uses xbx xdi xsi
  local dIndex:DWORD, r4Place:REAL4, r4Side:REAL4

  SetObject xsi
  mov [xsi].dGliders, 1
  .if [xsi].dMode == RACE_MODE_FIGHT
    mov [xsi].dGliders, RACE_GLIDERS
  .endif
  mov [xsi].dFinished, 0
  mov [xsi].dRecord, 0
  mov [xsi].bGhost, FALSE
  invoke MemZero, addr [xsi].Pulses, PULSE_COUNT*sizeof(RACEPULSE)
  mov dIndex, 0
  .while TRUE
    mov eax, dIndex
    .break .if eax >= [xsi].dGliders
    imul ecx, eax, sizeof GLIDER
    lea xbx, [xsi + xcx].$Obj(HoverRace).Player
    m2m r4Place, r4RcStart, ecx
    m2z r4Side
    .if [xsi].dMode == RACE_MODE_FIGHT
      ;Two columns. The fastest pilot stands in front, the player at the end
      .if dIndex == 0
        mov eax, RACE_GLIDERS - 1
      .else
        mov eax, RACE_GLIDERS - 1
        sub eax, dIndex
      .endif
      mov ecx, eax
      cvtsi2ss xmm0, eax
      mulss xmm0, $CReal4(-7.0)                         ;7 m between the rows
      addss xmm0, r4RcStart
      movss r4Place, xmm0
      m2m r4Side, $CReal4(-4.5), eax                    ;Left column [m]
      test ecx, 1
      .if !ZERO?
        m2m r4Side, $CReal4(4.5), eax
      .endif
    .endif
    invoke GliderReset, [xsi].pTrack, xbx, r4Place, r4Side
    m2m [xbx].GLIDER.r4Progress, r4Place, eax
    m2m [xbx].GLIDER.r4Line, r4Side, eax
    m2m [xbx].GLIDER.r4LineWait, r4TkThree, eax
    m2m [xbx].GLIDER.r4Engine, r4TkOne, eax
    m2m [xbx].GLIDER.r4Skill, r4TkOne, eax
    xor eax, eax
    for Item, <r4LapTime, r4LastLap, dLaps, r4ExtraWait, r4Armor, r4RaceTime, dExtra, bUse, dFinish, \
               r4OldBoost, r4OldGlow, r4OldHit, r4OldDead, r4Turn, r4Gas, r4Brake, bSlide>
      mov [xbx].GLIDER.Item, eax
    endm
    inc dIndex
  .endw
  m2m [xsi].Player.bLapPilot, [xsi].bPilot, eax

  ;Crystals: rows of 3 between the start lines
  lea xdi, [xsi].Extras
  mov dIndex, 0
  .while dIndex < EXTRA_COUNT
    mov eax, dIndex
    xor edx, edx
    mov ecx, 3
    div ecx
    cvtsi2ss xmm0, eax
    addss xmm0, $CReal4(0.45)
    mov xcx, [xsi].pTrack
    mulss xmm0, [xcx].$Obj(HoverTrack).r4Length
    divss xmm0, $CReal4(5.0)                            ;EXTRA_ROWS
    movss r4Place, xmm0
    dec edx
    cvtsi2ss xmm0, edx
    movss r4Side, xmm0
    invoke TrackAt, [xsi].pTrack, r4Place, addr [xdi].RACEEXTRA.Sample
    movss xmm0, [xdi].RACEEXTRA.Sample.r4Half
    subss xmm0, $CReal4(4.0)
    mulss xmm0, r4Side
    movss [xdi].RACEEXTRA.r4Side, xmm0
    movss r4Side, xmm0
    VMad [xdi].RACEEXTRA.Sample.Pos, [xdi].RACEEXTRA.Sample.Pos, [xdi].RACEEXTRA.Sample.R, r4Side
    VMad [xdi].RACEEXTRA.Sample.Pos, [xdi].RACEEXTRA.Sample.Pos, [xdi].RACEEXTRA.Sample.U, $CReal4(1.6)
    m2z [xdi].RACEEXTRA.r4Wait
    add xdi, sizeof RACEEXTRA
    inc dIndex
  .endw
  OCall xsi.UpdatePlaces
  mov [xsi].dState, RACE_COUNTDOWN
  m2m [xsi].r4Count, r4TkThree, eax
  m2z [xsi].r4Message
  mov [xsi].bCamReset, TRUE
  lea xbx, [xsi].Player
  invoke RacePlaySound, xsi, xbx, SND_BEEP, $CReal4(0.5)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HoverRace.StoreTime
; Purpose:    Write the best time of this track to the file.
; Arguments:  None.
; Return:     Nothing.

Method HoverRace.StoreTime, uses xbx xsi
  local cPath[MAX_PATH + 32]:CHR, hFile:HANDLE, dWritten:DWORD, dCheck:DWORD

  SetObject xsi
  mov xcx, [xsi].pTrack
  m2m dCheck, [xcx].$Obj(HoverTrack).dCheck, eax
  xor ebx, ebx
  .while ebx < HOVER_TIME_COUNT
    mov eax, dCheck
    .break .if eax == [xsi + sizeof(HOVERTIME)*xbx].$Obj(HoverRace).Times.Entries.dCheck
    inc ebx
  .endw
  .if ebx == HOVER_TIME_COUNT                           ;New track
    mov ebx, [xsi].Times.dNext
    lea eax, [ebx + 1]
    .if eax == HOVER_TIME_COUNT
      xor eax, eax
    .endif
    mov [xsi].Times.dNext, eax
  .endif
  m2m [xsi + sizeof(HOVERTIME)*xbx].$Obj(HoverRace).Times.Entries.dCheck, dCheck, eax
  m2m [xsi + sizeof(HOVERTIME)*xbx].$Obj(HoverRace).Times.Entries.r4Best, [xsi].r4Best, eax
  invoke RaceTimesPath, addr cPath
  invoke CreateFile, addr cPath, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0
  .if xax != INVALID_HANDLE_VALUE
    mov hFile, xax
    invoke WriteFile, hFile, addr [xsi].Times, sizeof(HOVERTIMES), addr dWritten, NULL
    invoke CloseHandle, hFile
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HoverRace.Update
; Purpose:    Advance the race.
; Arguments:  Arg1: Time since the last picture [s].
; Return:     Nothing.

Method HoverRace.Update, uses xbx xsi, r4Time:REAL4
  local r4Left:REAL4, r4Step:REAL4, r4Clock:REAL4, dIndex:DWORD, dBefore:DWORD, dAfter:DWORD, dPilot:DWORD

  SetObject xsi
  lea xbx, [xsi].Player
  RcCountDown [xsi].r4Message, r4Time
  movss xmm0, r4Time
  mulss xmm0, $CReal4(2.2)
  addss xmm0, [xsi].r4Angle
  comiss xmm0, r4RcTwoPi
  .if !CARRY?
    subss xmm0, r4RcTwoPi
  .endif
  movss [xsi].r4Angle, xmm0

  .if [xsi].dState == RACE_COUNTDOWN
    movss xmm0, [xsi].r4Count
    addss xmm0, $CReal4(0.999)
    cvttss2si eax, xmm0
    mov dBefore, eax
    RcCountDown [xsi].r4Count, r4Time
    movss xmm0, [xsi].r4Count
    addss xmm0, $CReal4(0.999)
    cvttss2si eax, xmm0
    mov dAfter, eax
    .if [xsi].r4Count == 0
      mov [xsi].dState, RACE_RUN
      invoke RacePlaySound, xsi, xbx, SND_GO, $CReal4(0.6)
    .elseif eax != dBefore
      invoke RacePlaySound, xsi, xbx, SND_BEEP, $CReal4(0.5)
    .endif
  .else
    m2m r4Clock, [xsi].r4Count, eax
    movss xmm0, [xsi].r4Count
    addss xmm0, r4Time
    movss [xsi].r4Count, xmm0
    .if [xsi].bPilot != FALSE
      mov [xbx].GLIDER.bLapPilot, TRUE
    .endif
    .if [xsi].dMode == RACE_MODE_FIGHT
      OCall xsi.UpdateExtras, r4Time
    .endif
    mov dIndex, 0
    .while TRUE
      mov eax, dIndex
      .break .if eax >= [xsi].dGliders
      imul ecx, eax, sizeof GLIDER
      lea xbx, [xsi + xcx].$Obj(HoverRace).Player
      .if eax != 0 || [xsi].bPilot != FALSE || [xsi].dState == RACE_DONE
        .if [xsi].dMode == RACE_MODE_FIGHT
          OCall xsi.ChooseLine, xbx, r4Time
        .else
          m2z [xbx].GLIDER.r4Line
        .endif
      .endif
      inc dIndex
    .endw

    m2m r4Left, r4Time, eax
    .while TRUE
      movss xmm0, r4Left
      comiss xmm0, $CReal4(0.00001)
      .break .if CARRY?
      minss xmm0, r4RcSubStep
      movss r4Step, xmm0
      movss xmm1, r4Left
      subss xmm1, xmm0
      movss r4Left, xmm1
      addss xmm0, r4Clock
      movss r4Clock, xmm0
      mov dIndex, 0
      .while TRUE
        mov eax, dIndex
        .break .if eax >= [xsi].dGliders
        imul ecx, eax, sizeof GLIDER
        lea xbx, [xsi + xcx].$Obj(HoverRace).Player
        .if eax != 0 || [xsi].bPilot != FALSE || [xsi].dState == RACE_DONE
          invoke GliderPilot, [xsi].pTrack, xbx
        .endif
        invoke GliderStep, [xsi].pTrack, xbx, r4Step
        .if eax != FALSE
          OCall xsi.FinishLap, xbx, dIndex, r4Clock
        .endif
        .if [xsi].dMode == RACE_MODE_TIME
          OCall xsi.RecordGhost
        .endif
        inc dIndex
      .endw
      .if [xsi].dMode == RACE_MODE_FIGHT
        OCall xsi.Collide
      .endif
    .endw
    OCall xsi.UpdatePlaces
  .endif

  mov dIndex, 0
  .while TRUE
    mov eax, dIndex
    .break .if eax >= [xsi].dGliders
    imul ecx, eax, sizeof GLIDER
    lea xbx, [xsi + xcx].$Obj(HoverRace).Player
    invoke GliderAxes, xbx
    inc dIndex
  .endw
  OCall xsi.UpdateGhost
  OCall xsi.PlaySounds
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HoverRace.UpdateExtras
; Purpose:    Collect and use the extras, move the pulses.
; Arguments:  Arg1: Time since the last picture [s].
; Return:     Nothing.

Method HoverRace.UpdateExtras, uses xbx xdi xsi, r4Time:REAL4
  local dIndex:DWORD, dGlider:DWORD, r4Old:REAL4, r4New:REAL4

  SetObject xsi
  ;Use
  mov dGlider, 0
  .while TRUE
    mov eax, dGlider
    .break .if eax >= [xsi].dGliders
    imul ecx, eax, sizeof GLIDER
    lea xbx, [xsi + xcx].$Obj(HoverRace).Player
    .if [xbx].GLIDER.bUse != FALSE
      mov [xbx].GLIDER.bUse, FALSE
      .if [xbx].GLIDER.dExtra != EXTRA_NONE && [xbx].GLIDER.r4Dead == 0
        OCall xsi.UseExtra, xbx, dGlider
      .endif
    .endif
    inc dGlider
  .endw

  ;Collect
  lea xdi, [xsi].Extras
  mov dIndex, EXTRA_COUNT
  .while dIndex != 0
    .if [xdi].RACEEXTRA.r4Wait != 0
      RcCountDown [xdi].RACEEXTRA.r4Wait, r4Time
    .else
      mov dGlider, 0
      .while TRUE
        mov eax, dGlider
        .break .if eax >= [xsi].dGliders
        imul ecx, eax, sizeof GLIDER
        lea xbx, [xsi + xcx].$Obj(HoverRace).Player
        .if [xbx].GLIDER.dExtra == EXTRA_NONE && [xbx].GLIDER.dFinish == 0
          invoke RaceAhead, [xsi].pTrack, [xbx].GLIDER.Place.Sample.r4At, [xdi].RACEEXTRA.Sample.r4At
          andps xmm0, OWORD ptr Tk16Abs
          comiss xmm0, r4TkThree
          .if CARRY?
            movss xmm0, [xbx].GLIDER.Place.r4Side
            subss xmm0, [xdi].RACEEXTRA.r4Side
            andps xmm0, OWORD ptr Tk16Abs
            comiss xmm0, $CReal4(2.6)
            .if CARRY?
              m2m [xdi].RACEEXTRA.r4Wait, $CReal4(4.0), eax
              invoke TrackRandom, [xsi].pTrack, $CReal4(1.0), $CReal4(3.999)
              cvttss2si eax, xmm0
              mov [xbx].GLIDER.dExtra, eax
              invoke TrackRandom, [xsi].pTrack, $CReal4(1.0), $CReal4(6.0) ;The pilots wait 1 to 6 s before they use it
              movss [xbx].GLIDER.r4ExtraWait, xmm0
              invoke RacePlaySound, xsi, xbx, SND_EXTRA, $CReal4(0.6)
              .break
            .endif
          .endif
        .endif
        inc dGlider
      .endw
    .endif
    add xdi, sizeof RACEEXTRA
    dec dIndex
  .endw

  ;Pulses
  lea xdi, [xsi].Pulses
  mov dIndex, PULSE_COUNT
  .while dIndex != 0
    .if [xdi].RACEPULSE.r4Radius != 0
      movss xmm0, [xdi].RACEPULSE.r4Radius
      movss r4Old, xmm0
      movss xmm1, r4RcPulseSpeed
      mulss xmm1, r4Time
      addss xmm0, xmm1
      movss r4New, xmm0
      movss [xdi].RACEPULSE.r4Radius, xmm0
      comiss xmm0, r4RcPulseRange
      .if !CARRY?
        m2z [xdi].RACEPULSE.r4Radius
      .endif
      mov dGlider, 0
      .while TRUE
        mov eax, dGlider
        .break .if eax >= [xsi].dGliders
        imul ecx, eax, sizeof GLIDER
        lea xbx, [xsi + xcx].$Obj(HoverRace).Player
        .if eax != [xdi].RACEPULSE.dOwner && [xbx].GLIDER.r4Dead == 0
          invoke RaceAhead, [xsi].pTrack, [xdi].RACEPULSE.r4At, [xbx].GLIDER.Place.Sample.r4At
          andps xmm0, OWORD ptr Tk16Abs
          ;The gliders move too: a little more than the way of the wave
          movss xmm1, r4New
          addss xmm1, r4TkTwo
          comiss xmm0, xmm1
          ja @@Next
          movss xmm1, r4Old
          subss xmm1, r4TkTwo
          comiss xmm0, xmm1
          jb @@Next
          .if [xbx].GLIDER.r4Armor == 0 && [xbx].GLIDER.r4Stun == 0
            m2m [xbx].GLIDER.r4Stun, $CReal4(1.2), eax
            m2m [xbx].GLIDER.r4Hit, $CReal4(0.35), eax
            m2z [xbx].GLIDER.r4Boost
            for Axis, <r4X, r4Z>
              movss xmm0, [xbx].GLIDER.Vel.Axis
              mulss xmm0, $CReal4(0.55)
              movss [xbx].GLIDER.Vel.Axis, xmm0
            endm
            movss xmm0, [xbx].GLIDER.r4Shield
            movss xmm1, xmm0
            subss xmm0, $CReal4(15.0)                   ;Damage by the wave, but at least 3 are left
            minss xmm1, r4TkThree
            maxss xmm0, xmm1
            movss [xbx].GLIDER.r4Shield, xmm0
          .endif
@@Next:
        .endif
        inc dGlider
      .endw
    .endif
    add xdi, sizeof RACEPULSE
    dec dIndex
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HoverRace.UpdatePlaces
; Purpose:    Calculate the places of all gliders.
; Arguments:  None.
; Return:     Nothing.

Method HoverRace.UpdatePlaces, uses xbx xdi xsi
  local r4Way[RACE_GLIDERS]:REAL4

  SetObject xsi
  ;Way of each glider. Finished ones come first, in the order of the finish
  lea xbx, [xsi].Player
  xor edi, edi
  .while edi < [xsi].dGliders
    mov xcx, [xsi].pTrack
    cvtsi2ss xmm0, [xbx].GLIDER.dLaps
    mulss xmm0, [xcx].$Obj(HoverTrack).r4Length
    addss xmm0, [xbx].GLIDER.r4Progress
    .if [xbx].GLIDER.dFinish != 0
      cvtsi2ss xmm1, [xbx].GLIDER.dFinish
      movss xmm0, $CReal4(1000.0)                       ;Finished: in front of all others, in the order of the places
      subss xmm0, xmm1
      mulss xmm0, $CReal4(10000.0)
    .endif
    movss r4Way[4*xdi], xmm0
    add xbx, sizeof GLIDER
    inc edi
  .endw
  lea xbx, [xsi].Player
  xor edi, edi
  .while edi < [xsi].dGliders
    movss xmm0, r4Way[4*xdi]
    mov eax, 1
    xor ecx, ecx
    .while ecx < [xsi].dGliders
      comiss xmm0, r4Way[4*xcx]
      .if CARRY?
        inc eax
      .endif
      inc ecx
    .endw
    mov [xbx].GLIDER.dPlace, eax
    add xbx, sizeof GLIDER
    inc edi
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HoverRace.UseExtra
; Purpose:    Start the extra of a glider.
; Arguments:  Arg1: -> GLIDER.
;             Arg2: Number of the glider.
; Return:     Nothing.

Method HoverRace.UseExtra, uses xbx xdi xsi, pGlider:POINTER, dNumber:DWORD
  SetObject xsi
  mov xbx, pGlider
  mov eax, [xbx].GLIDER.dExtra
  mov [xbx].GLIDER.dExtra, EXTRA_NONE
  .if eax == EXTRA_TURBO
    m2m [xbx].GLIDER.r4Boost, r4RcTurbo, eax
  .elseif eax == EXTRA_ARMOR
    m2m [xbx].GLIDER.r4Armor, r4RcArmor, eax
    movss xmm0, [xbx].GLIDER.r4Shield
    addss xmm0, $CReal4(25.0)                           ;A quarter of the shield
    minss xmm0, r4RcFull
    movss [xbx].GLIDER.r4Shield, xmm0
    invoke RacePlaySound, xsi, xbx, SND_ARMOR, $CReal4(0.6)
  .else
    lea xdi, [xsi].Pulses
    mov ecx, PULSE_COUNT
    .while ecx != 0
      .if [xdi].RACEPULSE.r4Radius == 0
        m2m [xdi].RACEPULSE.r4At, [xbx].GLIDER.Place.Sample.r4At, eax
        m2m [xdi].RACEPULSE.r4Radius, r4TkThree, eax
        m2m [xdi].RACEPULSE.dOwner, dNumber, eax
        .break
      .endif
      add xdi, sizeof RACEPULSE
      dec ecx
    .endw
    invoke RacePlaySound, xsi, xbx, SND_PULSE, $CReal4(0.9)
  .endif
MethodEnd
