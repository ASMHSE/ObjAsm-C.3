; ==================================================================================================
; Title:      Flight3D_Plane.inc
; Author:     G. Friedrich
; Version:    See Flight3D.asm
; Purpose:    The plane: forces, movement and the help for beginners.
; Notes:      - Single engine, high wing, 1000 kg, span 11 m, wing area 16.2 m2, about 160 hp.
;             - PlaneStep adds the forces of both halves of the wing, the tail, the propeller and the
;               wheels and moves the plane by a time of 5 ms at most. Lift, stall, spin, ground effect
;               and the behaviour of the controls follow from these forces.
;             - Each formula stands as a comment above its code.
;             - Easy: Help steers for the player. The stick changes the direction of the nose and the
;               bank, the plane keeps them, the rudder works by itself and the wing does not stall.
;             - Wind moves the air: the forces depend on the speed through the air, the wheels on the speed
;               above the ground.
;             - Units: meters, seconds, kg, Newton, rad.
; ==================================================================================================


FlightPlaneID       equ   900043                        ;Used only in this application

PLANE_STEP          equ   5                             ;Longest time step [ms]

;Point that can touch the ground
FLIGHTPART struc
  r4X           REAL4     ?                             ;Place in the plane [m]
  r4Y           REAL4     ?
  r4Z           REAL4     ?
  r4Spring      REAL4     ?                             ;[N/m]
  r4Damp        REAL4     ?                             ;[Ns/m]
  r4Grip        REAL4     ?                             ;Friction to the side
  r4Drag        REAL4     ?                             ;Friction in the direction of the wheel
  r4Brake       REAL4     ?                             ;Additional friction with brakes
  r4IsWheel     REAL4     ?                             ;1.0 or 0.0
  r4IsBody      REAL4     ?                             ;1.0: no wheel, it must not touch the ground hard
  r4IsWing      REAL4     ?                             ;1.0: it must not touch the ground fast
  r4Steer       REAL4     ?                             ;1.0: the rudder pedals turn this wheel
  dWheel        DWORD     ?                             ;1 or 0
FLIGHTPART ends

EXACTPLACE struc
  r8X           REAL8     ?
  r8Y           REAL8     ?
  r8Z           REAL8     ?
EXACTPLACE ends

Object FlightPlane, FlightPlaneID, Primer
  StaticMethod    Angles
  StaticMethod    Help,             REAL4
  RedefineMethod  Init,             POINTER, POINTER
  VirtualMethod   Place,            REAL4, REAL4, REAL4, REAL4, REAL4
  StaticMethod    Step,             REAL4
  VirtualMethod   Update,           REAL4

  DefineVariable  pLand,            POINTER,      NULL
  DefineVariable  Pos,              D3Vector,     {}      ;Center of gravity
  DefineVariable  Exact,            EXACTPLACE,   {}      ;The same with more digits
  DefineVariable  Vel,              D3Vector,     {}      ;[m/s]
  DefineVariable  Pose,             MODELPOSE,    {}      ;Its axes are the direction of the plane
  DefineVariable  r4RateX,          REAL4,        0.0     ;Rotation: right wing down [rad/s]
  DefineVariable  r4RateY,          REAL4,        0.0     ;Nose to the right
  DefineVariable  r4RateZ,          REAL4,        0.0     ;Nose up
  DefineVariable  r4Yaw,            REAL4,        0.0     ;Direction, 0 = north, positive = to the right
  DefineVariable  r4Pitch,          REAL4,        0.0     ;Positive = nose up
  DefineVariable  r4Roll,           REAL4,        0.0     ;Positive = right wing down

  DefineVariable  r4InX,            REAL4,        0.0     ;Stick: -1 left .. 1 right
  DefineVariable  r4InY,            REAL4,        0.0     ;-1 nose down .. 1 nose up
  DefineVariable  r4InR,            REAL4,        0.0     ;Pedals: -1 left .. 1 right
  DefineVariable  r4Throttle,       REAL4,        0.0     ;0..1
  DefineVariable  r4Brake,          REAL4,        0.0     ;0..1
  DefineVariable  dFlaps,           DWORD,        0       ;Position of the lever, 0..3
  DefineVariable  r4Trim,           REAL4,        0.0     ;-1..1
  DefineVariable  bEasy,            DWORD,        TRUE
  DefineVariable  bRunning,         DWORD,        TRUE    ;Engine

  DefineVariable  r4Elevator,       REAL4,        0.0     ;-1..1, set by the player or by Help
  DefineVariable  r4Aileron,        REAL4,        0.0
  DefineVariable  r4Rudder,         REAL4,        0.0
  DefineVariable  r4Flap,           REAL4,        0.0     ;0..1, moves slowly
  DefineVariable  r4Rps,            REAL4,        12.0    ;Turns of the propeller per second
  DefineVariable  r4Speed,          REAL4,        0.0     ;Through the air
  DefineVariable  r4Alpha,          REAL4,        0.0     ;Angle between wing and air
  DefineVariable  r4Beta,           REAL4,        0.0     ;Angle between the nose and the air, from the side
  DefineVariable  r4Thrust,         REAL4,        0.0
  DefineVariable  r4Stall,          REAL4,        0.0     ;0..1
  DefineVariable  r4Load,           REAL4,        1.0     ;1 = normal weight
  DefineVariable  r4HoldPitch,      REAL4,        0.0     ;Easy: direction that is kept
  DefineVariable  r4HoldRoll,       REAL4,        0.0
  DefineVariable  r4Auto,           REAL4,        0.0     ;Easy: automatic trim

  DefineVariable  Spot,             D3Vector,     {}      ;Ground below the plane
  DefineVariable  Normal,           D3Vector,     {}
  DefineVariable  r4Clear,          REAL4,        0.0     ;Height of the wheels above the ground
  DefineVariable  dWheels,          DWORD,        0       ;Wheels on the ground
  DefineVariable  r4InAir,          REAL4,        0.0     ;Time since the wheels have left the ground
  DefineVariable  r4HitGear,        REAL4,        0.0     ;Hardest touch since the last picture [m/s]
  DefineVariable  r4HitBody,        REAL4,        0.0
  DefineVariable  r4Scrape,         REAL4,        0.0
  DefineVariable  Wind,             D3Vector,     {}      ;Movement of the air, set by the owner [m/s]
  DefineVariable  r4Ground,         REAL4,        0.0     ;Speed above the ground
  DefineVariable  bWindy,           DWORD,        FALSE
  DefineVariable  bGuide,           DWORD,        FALSE   ;Easy, with wind: keep the plane on the runway
  DefineVariable  r4GuideRoll,      REAL4,        0.0     ;Bank that leads to the middle line
  DefineVariable  r4GuideYaw,       REAL4,        0.0     ;Direction of the runway
  DefineVariable  r4HoldYaw,        REAL4,        0.0     ;Easy, with wind: direction on the ground
ObjectEnd

.const
FlightParts     FLIGHTPART {-1.3, -1.25, -0.38, 42000.0, 4800.0, 0.75, 0.025, 0.42, 1.0, 0.0, 0.0, 0.0, 1}    ;Left wheel
                FLIGHTPART {1.3, -1.25, -0.38, 42000.0, 4800.0, 0.75, 0.025, 0.42, 1.0, 0.0, 0.0, 0.0, 1}     ;Right wheel
                FLIGHTPART {0.0, -1.25, 1.35, 28000.0, 3200.0, 0.75, 0.025, 0.0, 1.0, 0.0, 0.0, 1.0, 1}       ;Front wheel
                FLIGHTPART {-5.5, 0.95, 0.0, 60000.0, 4000.0, 0.4, 0.4, 0.0, 0.0, 1.0, 1.0, 0.0, 0}           ;Tips of the wing
                FLIGHTPART {5.5, 0.95, 0.0, 60000.0, 4000.0, 0.4, 0.4, 0.0, 0.0, 1.0, 1.0, 0.0, 0}
                FLIGHTPART {0.0, -0.1, -5.1, 60000.0, 4000.0, 0.4, 0.4, 0.0, 0.0, 1.0, 0.0, 0.0, 0}           ;Tail
                FLIGHTPART {0.0, -0.95, 2.2, 60000.0, 5000.0, 0.4, 0.4, 0.0, 0.0, 1.0, 1.0, 0.0, 0}           ;Propeller
                FLIGHTPART {0.0, 1.2, 0.0, 60000.0, 5000.0, 0.4, 0.4, 0.0, 0.0, 1.0, 1.0, 0.0, 0}             ;Roof
                FLIGHTPART {0.0, -0.62, -0.5, 60000.0, 5000.0, 0.4, 0.4, 0.0, 0.0, 1.0, 1.0, 0.0, 0}          ;Belly
FLIGHT_PARTS    equ       9
FlapPlaces      REAL4     0.0, 0.33, 0.66, 1.0

.code
; ==================================================================================================
;    FlightPlane implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     FlightPlane.Angles
; Purpose:    Calculate yaw, pitch and roll from the axes of the plane.
; Arguments:  None.
; Return:     Nothing.

Method FlightPlane.Angles, uses xsi
  local r4Out:REAL4

  SetObject xsi
  ;r4Out = sqrt(AxisZ.r4X*AxisZ.r4X + AxisZ.r4Z*AxisZ.r4Z)
  movss xmm0, [xsi].Pose.AxisZ.r4X
  mulss xmm0, [xsi].Pose.AxisZ.r4X
  movss xmm1, [xsi].Pose.AxisZ.r4Z
  mulss xmm1, [xsi].Pose.AxisZ.r4Z
  addss xmm0, xmm1
  sqrtss xmm0, xmm0
  movss r4Out, xmm0
  ;r4Pitch = atan2(AxisZ.r4Y, r4Out)
  fld [xsi].Pose.AxisZ.r4Y
  fld r4Out
  fpatan
  fstp [xsi].r4Pitch
  ;r4Yaw = atan2(AxisZ.r4X, AxisZ.r4Z)
  fld [xsi].Pose.AxisZ.r4X
  fld [xsi].Pose.AxisZ.r4Z
  fpatan
  fstp [xsi].r4Yaw
  ;r4Out = -AxisX.r4Y
  movss xmm0, [xsi].Pose.AxisX.r4Y
  xorps xmm0, OWORD ptr Mt16Sign
  movss r4Out, xmm0
  ;r4Roll = atan2(r4Out, AxisY.r4Y)
  fld r4Out
  fld [xsi].Pose.AxisY.r4Y
  fpatan
  fstp [xsi].r4Roll
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightPlane.Help
; Purpose:    Easy: use the stick to choose a direction and keep it.
; Arguments:  Arg1: Time step.
; Return:     Nothing.

Method FlightPlane.Help, uses xsi, r4Dt:REAL4
  local r4Turn:REAL4, r4Over:REAL4, r4Temp:REAL4, r4Sin:REAL4, r4Cos:REAL4, r4Gain:REAL4, r4Slow:REAL4
  local r4Sink:REAL4, r4Slip:REAL4, r4Back:REAL4

  SetObject xsi
  movss xmm0, [xsi].r4InAir
  comiss xmm0, $CReal4(0.4)
  .if CARRY?
    m2m [xsi].r4HoldPitch, [xsi].r4Pitch, eax
    m2z [xsi].r4HoldRoll
    m2z [xsi].r4Auto
    ;r4Elevator = r4InY*0.75
    movss xmm0, [xsi].r4InY
    mulss xmm0, $CReal4(0.75)
    movss [xsi].r4Elevator, xmm0
    ;r4Aileron = max(min(-1.5*r4Roll - 0.6*r4RateX, 1), -1)
    movss xmm0, $CReal4(-1.5)
    mulss xmm0, [xsi].r4Roll
    movss xmm1, $CReal4(0.6)
    mulss xmm1, [xsi].r4RateX
    subss xmm0, xmm1
    minss xmm0, r4MtOne
    maxss xmm0, $CReal4(-1.0)
    movss [xsi].r4Aileron, xmm0
    ;r4Turn = max(1.0 - 0.012*r4Speed, 0.25)
    movss xmm0, r4MtOne
    movss xmm1, $CReal4(0.012)
    mulss xmm1, [xsi].r4Speed
    subss xmm0, xmm1
    maxss xmm0, $CReal4(0.25)
    movss r4Turn, xmm0
    ;r4Rudder = max(min((r4InX + r4InR)*r4Turn - 0.5*r4RateY, 1), -1)
    movss xmm0, [xsi].r4InX
    addss xmm0, [xsi].r4InR
    mulss xmm0, r4Turn
    movss xmm1, $CReal4(0.5)
    mulss xmm1, [xsi].r4RateY
    subss xmm0, xmm1
    minss xmm0, r4MtOne
    maxss xmm0, $CReal4(-1.0)
    movss [xsi].r4Rudder, xmm0
    ;Side wind turns the nose: hold the direction, on a runway its middle line
    .if [xsi].bWindy != FALSE
      ;r4Over = abs(r4InX) + abs(r4InR)
      movss xmm0, [xsi].r4InX
      andps xmm0, OWORD ptr Mt16Abs
      movss xmm1, [xsi].r4InR
      andps xmm1, OWORD ptr Mt16Abs
      addss xmm0, xmm1
      movss r4Over, xmm0
      movss xmm0, $CReal4(0.05)
      comiss xmm0, r4Over
      .if CARRY?
        m2m [xsi].r4HoldYaw, [xsi].r4Yaw, eax
      .endif
      movss xmm0, r4Over
      comiss xmm0, $CReal4(0.05)
      .if CARRY?
        ;r4Temp = r4HoldYaw - r4Yaw
        movss xmm0, [xsi].r4HoldYaw
        subss xmm0, [xsi].r4Yaw
        movss r4Temp, xmm0
        .if [xsi].bGuide != FALSE
          ;r4Temp = r4GuideYaw - r4Yaw
          movss xmm0, [xsi].r4GuideYaw
          subss xmm0, [xsi].r4Yaw
          movss r4Temp, xmm0
        .endif
        ;r4Sin, r4Cos = sincos(r4Temp)
        SinCos r4Temp, r4Sin, r4Cos
        ;r4Temp = min(r4Ground*0.2, 1)
        movss xmm0, [xsi].r4Ground
        mulss xmm0, $CReal4(0.2)
        minss xmm0, r4MtOne
        movss r4Temp, xmm0
        ;r4Rudder = max(min(r4Rudder + (r4Sin*4.0 - r4RateY)*r4Temp, 1), -1)
        movss xmm0, r4Sin
        mulss xmm0, $CReal4(4.0)
        subss xmm0, [xsi].r4RateY
        mulss xmm0, r4Temp
        addss xmm0, [xsi].r4Rudder
        minss xmm0, r4MtOne
        maxss xmm0, $CReal4(-1.0)
        movss [xsi].r4Rudder, xmm0
      .endif
    .endif
    ExitMethod
  .endif
  m2m [xsi].r4HoldYaw, [xsi].r4Yaw, eax
  ;r4Gain = max(min(1400.0/max(0.6125*r4Speed*r4Speed, 1), 3), 0.5)
  movss xmm0, $CReal4(1400.0)
  movss xmm1, $CReal4(0.6125)
  mulss xmm1, [xsi].r4Speed
  mulss xmm1, [xsi].r4Speed
  maxss xmm1, r4MtOne
  divss xmm0, xmm1
  minss xmm0, $CReal4(3.0)
  maxss xmm0, $CReal4(0.5)
  movss r4Gain, xmm0

  ;The wings stay where they are, almost level becomes level
  ;r4HoldRoll = max(min(r4HoldRoll + r4InX*1*r4Dt, 0.87), -0.87)
  movss xmm0, [xsi].r4InX
  mulss xmm0, r4MtOne
  mulss xmm0, r4Dt
  addss xmm0, [xsi].r4HoldRoll
  minss xmm0, $CReal4(0.87)
  maxss xmm0, $CReal4(-0.87)
  movss [xsi].r4HoldRoll, xmm0
  movss xmm0, [xsi].r4InX
  andps xmm0, OWORD ptr Mt16Abs
  comiss xmm0, $CReal4(0.05)
  .if CARRY?
    movss xmm0, [xsi].r4HoldRoll
    andps xmm0, OWORD ptr Mt16Abs
    comiss xmm0, $CReal4(0.1)
    .if CARRY?
      ;r4HoldRoll = r4HoldRoll*max(1.0 - 2*r4Dt, 0)
      movss xmm0, r4MtOne
      movss xmm1, $CReal4(2.0)
      mulss xmm1, r4Dt
      subss xmm0, xmm1
      maxss xmm0, $CReal4(0.0)
      mulss xmm0, [xsi].r4HoldRoll
      movss [xsi].r4HoldRoll, xmm0
    .endif
  .endif
  ;Side wind during the approach: small banks keep the plane on the middle line
  .if [xsi].bGuide != FALSE
    movss xmm0, [xsi].r4InX
    andps xmm0, OWORD ptr Mt16Abs
    comiss xmm0, $CReal4(0.05)
    .if CARRY?
      ;r4HoldRoll = r4HoldRoll + (r4GuideRoll - r4HoldRoll)*min(2*r4Dt, 1)
      movss xmm0, [xsi].r4GuideRoll
      subss xmm0, [xsi].r4HoldRoll
      movss xmm1, $CReal4(2.0)
      mulss xmm1, r4Dt
      minss xmm1, r4MtOne
      mulss xmm0, xmm1
      addss xmm0, [xsi].r4HoldRoll
      movss [xsi].r4HoldRoll, xmm0
    .endif
  .endif
  ;r4Turn = max(min((r4HoldRoll - r4Roll)*2.5, 1.2), -1.2) - r4RateX
  movss xmm0, [xsi].r4HoldRoll
  subss xmm0, [xsi].r4Roll
  mulss xmm0, $CReal4(2.5)
  minss xmm0, $CReal4(1.2)
  maxss xmm0, $CReal4(-1.2)
  subss xmm0, [xsi].r4RateX
  movss r4Turn, xmm0
  ;r4Aileron = max(min(r4Turn*0.9*r4Gain, 1), -1)
  movss xmm0, r4Turn
  mulss xmm0, $CReal4(0.9)
  mulss xmm0, r4Gain
  minss xmm0, r4MtOne
  maxss xmm0, $CReal4(-1.0)
  movss [xsi].r4Aileron, xmm0

  ;The nose stays where it is. Too slow: it goes down
  ;r4HoldPitch = max(min(r4HoldPitch + r4InY*0.32*r4Dt, 0.42), -0.42)
  movss xmm0, [xsi].r4InY
  mulss xmm0, $CReal4(0.32)
  mulss xmm0, r4Dt
  addss xmm0, [xsi].r4HoldPitch
  minss xmm0, $CReal4(0.42)
  maxss xmm0, $CReal4(-0.42)
  movss [xsi].r4HoldPitch, xmm0
  ;r4Slow = max(r4Alpha - 0.18 + 0.03*r4Flap, 0)
  movss xmm0, [xsi].r4Alpha
  subss xmm0, $CReal4(0.18)
  movss xmm1, $CReal4(0.03)
  mulss xmm1, [xsi].r4Flap
  addss xmm0, xmm1
  maxss xmm0, $CReal4(0.0)
  movss r4Slow, xmm0
  ;r4HoldPitch = r4HoldPitch - r4Slow*6*r4Dt
  movss xmm0, [xsi].r4HoldPitch
  movss xmm1, r4Slow
  mulss xmm1, $CReal4(6.0)
  mulss xmm1, r4Dt
  subss xmm0, xmm1
  movss [xsi].r4HoldPitch, xmm0
  ;Help with the landing: do not sink too fast near the ground
  movss xmm0, [xsi].r4Clear
  comiss xmm0, $CReal4(8.0)
  .if CARRY?
    ;r4Sink = max(-Vel.r4Y - 0.5 - 0.25*r4Clear, 0)
    movss xmm0, [xsi].Vel.r4Y
    xorps xmm0, OWORD ptr Mt16Sign
    subss xmm0, $CReal4(0.5)
    movss xmm1, $CReal4(0.25)
    mulss xmm1, [xsi].r4Clear
    subss xmm0, xmm1
    maxss xmm0, $CReal4(0.0)
    movss r4Sink, xmm0
    movss xmm0, [xsi].r4HoldPitch
    comiss xmm0, $CReal4(0.08)
    .if CARRY?
      ;r4HoldPitch = r4HoldPitch + r4Sink*0.12*r4Dt
      movss xmm0, r4Sink
      mulss xmm0, $CReal4(0.12)
      mulss xmm0, r4Dt
      addss xmm0, [xsi].r4HoldPitch
      movss [xsi].r4HoldPitch, xmm0
    .endif
    ;And do not climb again without power
    movss xmm0, [xsi].r4Throttle
    comiss xmm0, $CReal4(0.6)
    .if CARRY?
      movss xmm0, [xsi].r4InY
      andps xmm0, OWORD ptr Mt16Abs
      comiss xmm0, $CReal4(0.05)
      .if CARRY?
        ;r4HoldPitch = r4HoldPitch - max(Vel.r4Y + 0.3, 0)*0.10*r4Dt
        movss xmm0, [xsi].r4HoldPitch
        movss xmm1, [xsi].Vel.r4Y
        addss xmm1, $CReal4(0.3)
        maxss xmm1, $CReal4(0.0)
        mulss xmm1, $CReal4(0.1)
        mulss xmm1, r4Dt
        subss xmm0, xmm1
        movss [xsi].r4HoldPitch, xmm0
      .endif
    .endif
  .endif
  ;r4Over = r4HoldPitch - r4Pitch
  movss xmm0, [xsi].r4HoldPitch
  subss xmm0, [xsi].r4Pitch
  movss r4Over, xmm0
  movss xmm0, $CReal4(0.12)
  comiss xmm0, r4Over
  .if CARRY?
    ;r4HoldPitch = r4Pitch + 0.12
    movss xmm0, [xsi].r4Pitch
    addss xmm0, $CReal4(0.12)
    movss [xsi].r4HoldPitch, xmm0
  .endif
  movss xmm0, r4Over
  comiss xmm0, $CReal4(-0.12)
  .if CARRY?
    ;r4HoldPitch = r4Pitch - 0.12
    movss xmm0, [xsi].r4Pitch
    subss xmm0, $CReal4(0.12)
    movss [xsi].r4HoldPitch, xmm0
  .endif
  ;r4Over = max(min(r4Over, 0.12), -0.12)
  movss xmm0, r4Over
  minss xmm0, $CReal4(0.12)
  maxss xmm0, $CReal4(-0.12)
  movss r4Over, xmm0
  ;r4Sin, r4Cos = sincos(r4Roll)
  SinCos [xsi].r4Roll, r4Sin, r4Cos
  ;r4Turn = r4Over*2.2 + 9.81*r4Sin*r4Sin/(max(r4Cos, 0.5)*max(r4Speed, 20)) - r4RateZ - r4Slow*4.0
  movss xmm0, r4Over
  mulss xmm0, $CReal4(2.2)
  movss xmm1, $CReal4(9.81)
  mulss xmm1, r4Sin
  mulss xmm1, r4Sin
  movss xmm2, r4Cos
  maxss xmm2, $CReal4(0.5)
  movss xmm3, [xsi].r4Speed
  maxss xmm3, $CReal4(20.0)
  mulss xmm2, xmm3
  divss xmm1, xmm2
  addss xmm0, xmm1
  subss xmm0, [xsi].r4RateZ
  movss xmm1, r4Slow
  mulss xmm1, $CReal4(4.0)
  subss xmm0, xmm1
  movss r4Turn, xmm0
  ;r4Auto = max(min(r4Auto + r4Turn*2*r4Gain*r4Dt, 1), -0.8)
  movss xmm0, r4Turn
  mulss xmm0, $CReal4(2.0)
  mulss xmm0, r4Gain
  mulss xmm0, r4Dt
  addss xmm0, [xsi].r4Auto
  minss xmm0, r4MtOne
  maxss xmm0, $CReal4(-0.8)
  movss [xsi].r4Auto, xmm0
  ;r4Elevator = max(min(r4Turn*1.1*r4Gain + r4Auto, 1), -1)
  movss xmm0, r4Turn
  mulss xmm0, $CReal4(1.1)
  mulss xmm0, r4Gain
  addss xmm0, [xsi].r4Auto
  minss xmm0, r4MtOne
  maxss xmm0, $CReal4(-1.0)
  movss [xsi].r4Elevator, xmm0
  ;r4Sin = 9.81*r4Sin/max(r4Speed, 20)
  movss xmm0, $CReal4(9.81)
  mulss xmm0, r4Sin
  movss xmm1, [xsi].r4Speed
  maxss xmm1, $CReal4(20.0)
  divss xmm0, xmm1
  movss r4Sin, xmm0
  m2m r4Slip, [xsi].r4Beta, eax
  ;Shortly before the touch: turn the nose from the wind to the runway
  .if [xsi].bGuide != FALSE
    ;r4Temp = smooth(r4Clear, 0.4, 2.5)
    invoke MtSmooth, [xsi].r4Clear, $CReal4(0.4), $CReal4(2.5)
    movss r4Temp, xmm0
    ;r4Over = r4GuideYaw - r4Yaw
    movss xmm0, [xsi].r4GuideYaw
    subss xmm0, [xsi].r4Yaw
    movss r4Over, xmm0
    ;r4Back, r4Cos = sincos(r4Over)
    SinCos r4Over, r4Back, r4Cos
    ;r4Slip = r4Slip*r4Temp + r4Back*1.2*(1.0 - r4Temp)
    movss xmm0, r4Slip
    mulss xmm0, r4Temp
    movss xmm1, r4Back
    mulss xmm1, $CReal4(1.2)
    movss xmm2, r4MtOne
    subss xmm2, r4Temp
    mulss xmm1, xmm2
    addss xmm0, xmm1
    movss r4Slip, xmm0
  .endif
  ;r4Rudder = max(min(r4Slip*2.5 + (r4Sin - r4RateY)*0.8*r4Gain + 0.5*r4InR, 1), -1)
  movss xmm0, r4Slip
  mulss xmm0, $CReal4(2.5)
  movss xmm1, r4Sin
  subss xmm1, [xsi].r4RateY
  mulss xmm1, $CReal4(0.8)
  mulss xmm1, r4Gain
  addss xmm0, xmm1
  movss xmm1, $CReal4(0.5)
  mulss xmm1, [xsi].r4InR
  addss xmm0, xmm1
  minss xmm0, r4MtOne
  maxss xmm0, $CReal4(-1.0)
  movss [xsi].r4Rudder, xmm0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightPlane.Init
; Purpose:    Initialize the object.
; Arguments:  Arg1: -> Owner object.
;             Arg2: -> FlightLand.
; Return:     Nothing.

Method FlightPlane.Init, uses xsi, pOwner:POINTER, pGround:POINTER
  SetObject xsi
  ACall xsi.Init, pOwner
  m2m [xsi].pLand, pGround, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightPlane.Place
; Purpose:    Put the plane somewhere, wings level.
; Arguments:  Arg1-3: Place.
;             Arg4: Direction (yaw).
;             Arg5: Speed. 0 = the engine idles.
; Return:     Nothing.

Method FlightPlane.Place, uses xsi, r4X:REAL4, r4Y:REAL4, r4Z:REAL4, r4Turn:REAL4, r4Fast:REAL4
  SetObject xsi
  for Item, <X, Y, Z>
    m2m [xsi].Pos.r4&Item, r4&Item, eax
    fld r4&Item
    fstp [xsi].Exact.r8&Item
  endm
  invoke PoseInit, addr [xsi].Pose, addr [xsi].Pos, r4MtOne
  invoke PoseAngles, addr [xsi].Pose, r4Turn, $CReal4(0.0), $CReal4(0.0)
  VMad [xsi].Vel, [xsi].Wind, [xsi].Pose.AxisZ, r4Fast  ;Speed through the air
  .if r4Fast == 0
    VCopy [xsi].Vel, MtZero
  .endif
  for Item, <r4RateX, r4RateY, r4RateZ, r4InX, r4InY, r4InR, r4Elevator, r4Aileron, r4Rudder, r4Throttle, r4Brake, r4Trim>
    m2z [xsi].Item
  endm
  for Item, <r4Flap, r4HoldPitch, r4HoldRoll, r4Auto, r4InAir, r4HitGear, r4HitBody, r4Scrape, r4Stall, r4Clear, dWheels, dFlaps>
    m2z [xsi].Item
  endm
  m2m [xsi].r4Speed, r4Fast, eax
  m2m [xsi].r4Ground, r4Fast, eax
  m2m [xsi].r4HoldYaw, r4Turn, eax
  mov [xsi].bGuide, FALSE
  mov [xsi].bRunning, TRUE
  m2m [xsi].r4Rps, $CReal4(12.0), eax                   ;Idle
  .if r4Fast != 0
    m2m [xsi].r4Rps, $CReal4(37.0), eax
    m2m [xsi].r4InAir, $CReal4(10.0), eax               ;In the air for a while
  .endif
  OCall xsi.Angles
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightPlane.Step
; Purpose:    Calculate the forces and move the plane.
; Arguments:  Arg1: Time step.
; Return:     Nothing.

Method FlightPlane.Step, uses xbx xdi xsi, r4Dt:REAL4
  local r4GX:REAL4, r4GY:REAL4, r4GZ:REAL4, r4U:REAL4, r4V:REAL4, r4W:REAL4, r4Air:REAL4, r4Thin:REAL4
  local r4Press:REAL4, r4Temp:REAL4, r4Rate:REAL4, r4Drag:REAL4, r4Turn:REAL4, r4Tail:REAL4, r4FX:REAL4
  local r4FY:REAL4, r4FZ:REAL4, r4Half:REAL4, r4MX:REAL4, r4MY:REAL4, r4Near:REAL4, r4Limit:REAL4, r4Over:REAL4
  local r4Angle:REAL4, r4Loss:REAL4, r4Back:REAL4, r4Sin:REAL4, r4Cos:REAL4, r4Lift:REAL4, r4Up:REAL4
  local r4Ahead:REAL4, r4MZ:REAL4, r4NX:REAL4, r4NY:REAL4, r4NZ:REAL4, r4Stop:REAL4, r4Deep:REAL4, r4VX:REAL4
  local r4VY:REAL4, r4VZ:REAL4, r4Down:REAL4, r4Load:REAL4, r4Side:REAL4, r4Roll:REAL4, r4AX:REAL4, r4AY:REAL4
  local r4AZ:REAL4

  SetObject xsi

  ;Speed above the ground in the system of the plane: r4GX = to the right, r4GY = up, r4GZ = ahead
  ;r4GX = Vel.r4X*AxisX.r4X + Vel.r4Y*AxisX.r4Y + Vel.r4Z*AxisX.r4Z
  movss xmm0, [xsi].Vel.r4X
  mulss xmm0, [xsi].Pose.AxisX.r4X
  movss xmm1, [xsi].Vel.r4Y
  mulss xmm1, [xsi].Pose.AxisX.r4Y
  addss xmm0, xmm1
  movss xmm1, [xsi].Vel.r4Z
  mulss xmm1, [xsi].Pose.AxisX.r4Z
  addss xmm0, xmm1
  movss r4GX, xmm0
  ;r4GY = Vel.r4X*AxisY.r4X + Vel.r4Y*AxisY.r4Y + Vel.r4Z*AxisY.r4Z
  movss xmm0, [xsi].Vel.r4X
  mulss xmm0, [xsi].Pose.AxisY.r4X
  movss xmm1, [xsi].Vel.r4Y
  mulss xmm1, [xsi].Pose.AxisY.r4Y
  addss xmm0, xmm1
  movss xmm1, [xsi].Vel.r4Z
  mulss xmm1, [xsi].Pose.AxisY.r4Z
  addss xmm0, xmm1
  movss r4GY, xmm0
  ;r4GZ = Vel.r4X*AxisZ.r4X + Vel.r4Y*AxisZ.r4Y + Vel.r4Z*AxisZ.r4Z
  movss xmm0, [xsi].Vel.r4X
  mulss xmm0, [xsi].Pose.AxisZ.r4X
  movss xmm1, [xsi].Vel.r4Y
  mulss xmm1, [xsi].Pose.AxisZ.r4Y
  addss xmm0, xmm1
  movss xmm1, [xsi].Vel.r4Z
  mulss xmm1, [xsi].Pose.AxisZ.r4Z
  addss xmm0, xmm1
  movss r4GZ, xmm0
  ;r4Ground = sqrt(r4GX*r4GX + r4GY*r4GY + r4GZ*r4GZ)
  movss xmm0, r4GX
  mulss xmm0, r4GX
  movss xmm1, r4GY
  mulss xmm1, r4GY
  addss xmm0, xmm1
  movss xmm1, r4GZ
  mulss xmm1, r4GZ
  addss xmm0, xmm1
  sqrtss xmm0, xmm0
  movss [xsi].r4Ground, xmm0

  ;Flow of the air, without the wind: r4U = ahead, r4V = to the right, r4W = down
  ;r4U = r4GZ - (Wind.r4X*AxisZ.r4X + Wind.r4Y*AxisZ.r4Y + Wind.r4Z*AxisZ.r4Z)
  movss xmm0, r4GZ
  movss xmm1, [xsi].Wind.r4X
  mulss xmm1, [xsi].Pose.AxisZ.r4X
  movss xmm2, [xsi].Wind.r4Y
  mulss xmm2, [xsi].Pose.AxisZ.r4Y
  addss xmm1, xmm2
  movss xmm2, [xsi].Wind.r4Z
  mulss xmm2, [xsi].Pose.AxisZ.r4Z
  addss xmm1, xmm2
  subss xmm0, xmm1
  movss r4U, xmm0
  ;r4V = r4GX - (Wind.r4X*AxisX.r4X + Wind.r4Y*AxisX.r4Y + Wind.r4Z*AxisX.r4Z)
  movss xmm0, r4GX
  movss xmm1, [xsi].Wind.r4X
  mulss xmm1, [xsi].Pose.AxisX.r4X
  movss xmm2, [xsi].Wind.r4Y
  mulss xmm2, [xsi].Pose.AxisX.r4Y
  addss xmm1, xmm2
  movss xmm2, [xsi].Wind.r4Z
  mulss xmm2, [xsi].Pose.AxisX.r4Z
  addss xmm1, xmm2
  subss xmm0, xmm1
  movss r4V, xmm0
  ;r4W = Wind.r4X*AxisY.r4X + Wind.r4Y*AxisY.r4Y + Wind.r4Z*AxisY.r4Z - r4GY
  movss xmm0, [xsi].Wind.r4X
  mulss xmm0, [xsi].Pose.AxisY.r4X
  movss xmm1, [xsi].Wind.r4Y
  mulss xmm1, [xsi].Pose.AxisY.r4Y
  addss xmm0, xmm1
  movss xmm1, [xsi].Wind.r4Z
  mulss xmm1, [xsi].Pose.AxisY.r4Z
  addss xmm0, xmm1
  subss xmm0, r4GY
  movss r4W, xmm0
  .if [xsi].bWindy != FALSE
    ;The tires hold a standing plane against side wind
    .if [xsi].dWheels != FALSE
      ;r4V = r4V*min(r4Ground*0.6 + 0.01, 1)
      movss xmm0, [xsi].r4Ground
      mulss xmm0, $CReal4(0.6)
      addss xmm0, $CReal4(0.01)
      minss xmm0, r4MtOne
      mulss xmm0, r4V
      movss r4V, xmm0
    .endif
  .endif
  ;r4Speed = sqrt(r4U*r4U + r4V*r4V + r4W*r4W)
  movss xmm0, r4U
  mulss xmm0, r4U
  movss xmm1, r4V
  mulss xmm1, r4V
  addss xmm0, xmm1
  movss xmm1, r4W
  mulss xmm1, r4W
  addss xmm0, xmm1
  sqrtss xmm0, xmm0
  movss [xsi].r4Speed, xmm0
  ;r4Air = max(r4Speed, 1)
  movss xmm0, [xsi].r4Speed
  maxss xmm0, r4MtOne
  movss r4Air, xmm0
  ;r4Thin = max(1.0 - 0.000095*Pos.r4Y, 0.3). Density of the air, 1 = at sea level
  movss xmm0, r4MtOne
  movss xmm1, $CReal4(9.5e-05)
  mulss xmm1, [xsi].Pos.r4Y
  subss xmm0, xmm1
  maxss xmm0, $CReal4(0.3)
  movss r4Thin, xmm0
  ;r4Press = 0.6125*r4Thin*r4Speed*r4Speed
  movss xmm0, $CReal4(0.6125)
  mulss xmm0, r4Thin
  mulss xmm0, [xsi].r4Speed
  mulss xmm0, [xsi].r4Speed
  movss r4Press, xmm0
  ;r4Temp = max(r4U, 0.5)
  movss xmm0, r4U
  maxss xmm0, $CReal4(0.5)
  movss r4Temp, xmm0
  ;r4Alpha = atan2(r4W, r4Temp)
  fld r4W
  fld r4Temp
  fpatan
  fstp [xsi].r4Alpha
  ;r4Beta = r4V/r4Air
  movss xmm0, r4V
  divss xmm0, r4Air
  movss [xsi].r4Beta, xmm0

  ;Propeller and engine: torque of the engine against torque of the propeller
  ;r4Rate = r4U/(max(r4Rps, 3)*1.9). Advance ratio, 1.9 m = diameter
  movss xmm0, r4U
  movss xmm1, [xsi].r4Rps
  maxss xmm1, $CReal4(3.0)
  mulss xmm1, $CReal4(1.9)
  divss xmm0, xmm1
  movss r4Rate, xmm0
  ;r4Temp = 1.225*r4Thin*r4Rps*r4Rps
  movss xmm0, $CReal4(1.225)
  mulss xmm0, r4Thin
  mulss xmm0, [xsi].r4Rps
  mulss xmm0, [xsi].r4Rps
  movss r4Temp, xmm0
  ;r4Thrust = r4Temp*13.03*max(min(0.0835 - 0.0596*r4Rate, 0.0835), -0.02). 13.03 = diameter^4
  movss xmm0, r4Temp
  mulss xmm0, $CReal4(13.03)
  movss xmm1, $CReal4(0.0835)
  movss xmm2, $CReal4(0.0596)
  mulss xmm2, r4Rate
  subss xmm1, xmm2
  minss xmm1, $CReal4(0.0835)
  maxss xmm1, $CReal4(-0.02)
  mulss xmm0, xmm1
  movss [xsi].r4Thrust, xmm0
  ;r4Drag = r4Temp*3.941*max(0.046 - 0.018*r4Rate*r4Rate, -0.004). 3.941 = diameter^5/(2*pi)
  movss xmm0, r4Temp
  mulss xmm0, $CReal4(3.941)
  movss xmm1, $CReal4(0.046)
  movss xmm2, $CReal4(0.018)
  mulss xmm2, r4Rate
  mulss xmm2, r4Rate
  subss xmm1, xmm2
  maxss xmm1, $CReal4(-0.004)
  mulss xmm0, xmm1
  movss r4Drag, xmm0
  ;r4Turn = 421*(0.075 + 0.925*r4Throttle*r4Thin)*max(min((62.0 - r4Rps)*0.0588, 1), 0)
  movss xmm0, $CReal4(0.925)
  mulss xmm0, [xsi].r4Throttle
  mulss xmm0, r4Thin
  addss xmm0, $CReal4(0.075)
  mulss xmm0, $CReal4(421.0)
  movss xmm1, $CReal4(62.0)
  subss xmm1, [xsi].r4Rps
  mulss xmm1, $CReal4(0.0588)
  minss xmm1, r4MtOne
  maxss xmm1, $CReal4(0.0)
  mulss xmm0, xmm1
  movss r4Turn, xmm0
  .if [xsi].bRunning != FALSE
    ;r4Rps = max(r4Rps + (r4Turn - r4Drag)*0.1326*r4Dt, 0). 0.1326 = 1/(2*pi*moment of inertia)
    movss xmm0, r4Turn
    subss xmm0, r4Drag
    mulss xmm0, $CReal4(0.1326)
    mulss xmm0, r4Dt
    addss xmm0, [xsi].r4Rps
    maxss xmm0, $CReal4(0.0)
    movss [xsi].r4Rps, xmm0
  .endif
  ;r4Tail = r4Press + 0.12*max(r4Thrust, 0). The propeller blows at the tail too
  movss xmm0, [xsi].r4Thrust
  maxss xmm0, $CReal4(0.0)
  mulss xmm0, $CReal4(0.12)
  addss xmm0, r4Press
  movss r4Tail, xmm0

  ;Forces: r4FX = right, r4FY = up, r4FZ = ahead. Moments: r4MX = roll right, r4MY = yaw right, r4MZ = nose up
  ;r4FX = r4Press*16.2*(-0.35*r4Beta - 0.1*r4Rudder)
  movss xmm0, r4Press
  mulss xmm0, $CReal4(16.2)
  movss xmm1, $CReal4(-0.35)
  mulss xmm1, [xsi].r4Beta
  movss xmm2, $CReal4(0.1)
  mulss xmm2, [xsi].r4Rudder
  subss xmm1, xmm2
  mulss xmm0, xmm1
  movss r4FX, xmm0
  m2z r4FY
  m2m r4FZ, [xsi].r4Thrust, eax
  ;r4Half = 0.5/r4Air
  movss xmm0, $CReal4(0.5)
  divss xmm0, r4Air
  movss r4Half, xmm0
  ;r4MX = -r4Press*178*0.085*r4Beta
  movss xmm0, r4Press
  xorps xmm0, OWORD ptr Mt16Sign
  mulss xmm0, $CReal4(178.0)
  mulss xmm0, $CReal4(0.085)
  mulss xmm0, [xsi].r4Beta
  movss r4MX, xmm0
  ;r4MY = r4Press*178*(0.065*r4Beta - 0.008*r4Aileron - 0.33*r4RateX*r4Half) + r4Tail*178*(0.05*r4Rudder
  ;  - 1.4*r4RateY*r4Half)
  movss xmm0, r4Press
  mulss xmm0, $CReal4(178.0)
  movss xmm1, $CReal4(0.065)
  mulss xmm1, [xsi].r4Beta
  movss xmm2, $CReal4(0.008)
  mulss xmm2, [xsi].r4Aileron
  subss xmm1, xmm2
  movss xmm2, $CReal4(0.33)
  mulss xmm2, [xsi].r4RateX
  mulss xmm2, r4Half
  subss xmm1, xmm2
  mulss xmm0, xmm1
  movss xmm1, r4Tail
  mulss xmm1, $CReal4(178.0)
  movss xmm2, $CReal4(0.05)
  mulss xmm2, [xsi].r4Rudder
  movss xmm3, $CReal4(1.4)
  mulss xmm3, [xsi].r4RateY
  mulss xmm3, r4Half
  subss xmm2, xmm3
  mulss xmm1, xmm2
  addss xmm0, xmm1
  movss r4MY, xmm0
  .if [xsi].bEasy == FALSE
    ;r4MX = r4MX - 0.9*r4Drag. Torque of the propeller
    movss xmm0, r4MX
    movss xmm1, $CReal4(0.9)
    mulss xmm1, r4Drag
    subss xmm0, xmm1
    movss r4MX, xmm0
    ;r4MY = r4MY - r4Thrust*0.3*max(1.0 - r4Speed*0.02, 0). and its twisted air at the fin
    movss xmm0, r4MY
    movss xmm1, [xsi].r4Thrust
    mulss xmm1, $CReal4(0.3)
    movss xmm2, r4MtOne
    movss xmm3, [xsi].r4Speed
    mulss xmm3, $CReal4(0.02)
    subss xmm2, xmm3
    maxss xmm2, $CReal4(0.0)
    mulss xmm1, xmm2
    subss xmm0, xmm1
    movss r4MY, xmm0
  .endif

  ;Each half of the wing for itself: that gives the damping, the stall of one wing and the spin
  ;r4Temp = min(max(r4Clear + 1.7, 0.5)*0.0909, 1). Height of the wing in wing spans
  movss xmm0, [xsi].r4Clear
  addss xmm0, $CReal4(1.7)
  maxss xmm0, $CReal4(0.5)
  mulss xmm0, $CReal4(0.0909)
  minss xmm0, r4MtOne
  movss r4Temp, xmm0
  ;r4Near = (0.4 + 0.6*sqrt(r4Temp))*0.053. Less drag near the ground
  movss xmm0, r4Temp
  sqrtss xmm0, xmm0
  mulss xmm0, $CReal4(0.6)
  addss xmm0, $CReal4(0.4)
  mulss xmm0, $CReal4(0.053)
  movss r4Near, xmm0
  ;r4Limit = 0.275 - 0.045*r4Flap
  movss xmm0, $CReal4(0.275)
  movss xmm1, $CReal4(0.045)
  mulss xmm1, [xsi].r4Flap
  subss xmm0, xmm1
  movss r4Limit, xmm0
  m2z r4Over
  for SIDE, <r4MtMinusOne, r4MtOne>                     ;;Left, right
    ;r4Angle = r4Alpha + SIDE*2.6*r4RateX/r4Air
    movss xmm0, SIDE
    mulss xmm0, $CReal4(2.6)
    mulss xmm0, [xsi].r4RateX
    divss xmm0, r4Air
    addss xmm0, [xsi].r4Alpha
    movss r4Angle, xmm0
    ;r4Temp = r4Limit + 0.11
    movss xmm0, r4Limit
    addss xmm0, $CReal4(0.11)
    movss r4Temp, xmm0
    ;r4Loss = smooth(r4Angle, r4Limit, r4Temp)
    invoke MtSmooth, r4Angle, r4Limit, r4Temp
    movss r4Loss, xmm0
    ;r4Temp = -r4Angle
    movss xmm0, r4Angle
    xorps xmm0, OWORD ptr Mt16Sign
    movss r4Temp, xmm0
    ;r4Back = smooth(r4Temp, 0.24, 0.35)
    invoke MtSmooth, r4Temp, $CReal4(0.24), $CReal4(0.35)
    movss r4Back, xmm0
    ;r4Loss = min(r4Loss + r4Back, 1)
    movss xmm0, r4Loss
    addss xmm0, r4Back
    minss xmm0, r4MtOne
    movss r4Loss, xmm0
    ;r4Over = r4Over + 0.5*r4Loss
    movss xmm0, $CReal4(0.5)
    mulss xmm0, r4Loss
    addss xmm0, r4Over
    movss r4Over, xmm0
    ;r4Sin, r4Cos = sincos(r4Angle)
    SinCos r4Angle, r4Sin, r4Cos
    ;r4Lift = (0.3 + 4.7*r4Angle + 0.62*r4Flap)*(1.0 - r4Loss) + 1.8*r4Sin*r4Cos*r4Loss
    ;  - SIDE*r4Aileron*0.2*(1.0 - 0.6*r4Loss)
    movss xmm0, $CReal4(4.7)
    mulss xmm0, r4Angle
    addss xmm0, $CReal4(0.3)
    movss xmm1, $CReal4(0.62)
    mulss xmm1, [xsi].r4Flap
    addss xmm0, xmm1
    movss xmm1, r4MtOne
    subss xmm1, r4Loss
    mulss xmm0, xmm1
    movss xmm1, $CReal4(1.8)
    mulss xmm1, r4Sin
    mulss xmm1, r4Cos
    mulss xmm1, r4Loss
    addss xmm0, xmm1
    movss xmm1, SIDE
    mulss xmm1, [xsi].r4Aileron
    mulss xmm1, $CReal4(0.2)
    movss xmm2, r4MtOne
    movss xmm3, $CReal4(0.6)
    mulss xmm3, r4Loss
    subss xmm2, xmm3
    mulss xmm1, xmm2
    subss xmm0, xmm1
    movss r4Lift, xmm0
    ;r4Drag = 0.031 + 0.055*r4Flap + r4Near*r4Lift*r4Lift + 1.7*r4Sin*r4Sin*r4Loss
    movss xmm0, $CReal4(0.055)
    mulss xmm0, [xsi].r4Flap
    addss xmm0, $CReal4(0.031)
    movss xmm1, r4Near
    mulss xmm1, r4Lift
    mulss xmm1, r4Lift
    addss xmm0, xmm1
    movss xmm1, $CReal4(1.7)
    mulss xmm1, r4Sin
    mulss xmm1, r4Sin
    mulss xmm1, r4Loss
    addss xmm0, xmm1
    movss r4Drag, xmm0
    ;r4Temp = r4Press*8.1*max(1.0 - SIDE*5.2*r4RateY/r4Air, 0). 8.1 m2 = half of the wing
    movss xmm0, r4Press
    mulss xmm0, $CReal4(8.1)
    movss xmm1, r4MtOne
    movss xmm2, SIDE
    mulss xmm2, $CReal4(5.2)
    mulss xmm2, [xsi].r4RateY
    divss xmm2, r4Air
    subss xmm1, xmm2
    maxss xmm1, $CReal4(0.0)
    mulss xmm0, xmm1
    movss r4Temp, xmm0
    ;r4Up = r4Temp*(r4Lift*r4Cos + r4Drag*r4Sin)
    movss xmm0, r4Lift
    mulss xmm0, r4Cos
    movss xmm1, r4Drag
    mulss xmm1, r4Sin
    addss xmm0, xmm1
    mulss xmm0, r4Temp
    movss r4Up, xmm0
    ;r4Ahead = r4Temp*(r4Lift*r4Sin - r4Drag*r4Cos)
    movss xmm0, r4Lift
    mulss xmm0, r4Sin
    movss xmm1, r4Drag
    mulss xmm1, r4Cos
    subss xmm0, xmm1
    mulss xmm0, r4Temp
    movss r4Ahead, xmm0
    ;r4FY = r4FY + r4Up
    movss xmm0, r4FY
    addss xmm0, r4Up
    movss r4FY, xmm0
    ;r4FZ = r4FZ + r4Ahead
    movss xmm0, r4FZ
    addss xmm0, r4Ahead
    movss r4FZ, xmm0
    ;r4MX = r4MX - SIDE*2.6*r4Up
    movss xmm0, r4MX
    movss xmm1, SIDE
    mulss xmm1, $CReal4(2.6)
    mulss xmm1, r4Up
    subss xmm0, xmm1
    movss r4MX, xmm0
    ;r4MY = r4MY - SIDE*2.6*r4Ahead
    movss xmm0, r4MY
    movss xmm1, SIDE
    mulss xmm1, $CReal4(2.6)
    mulss xmm1, r4Ahead
    subss xmm0, xmm1
    movss r4MY, xmm0
  endm
  m2m [xsi].r4Stall, r4Over, eax
  ;r4Temp = max(min(r4Alpha, 0.6), -0.6)
  movss xmm0, [xsi].r4Alpha
  minss xmm0, $CReal4(0.6)
  maxss xmm0, $CReal4(-0.6)
  movss r4Temp, xmm0
  ;r4MZ = r4Press*24.1*(0.02 - 0.9*r4Temp - 0.03*r4Flap - 0.25*r4Over) + r4Tail*24.1*(0.42*r4Elevator
  ;  + 0.25*r4Trim - 22*r4RateZ*r4Half)
  movss xmm0, r4Press
  mulss xmm0, $CReal4(24.1)
  movss xmm1, $CReal4(0.02)
  movss xmm2, $CReal4(0.9)
  mulss xmm2, r4Temp
  subss xmm1, xmm2
  movss xmm2, $CReal4(0.03)
  mulss xmm2, [xsi].r4Flap
  subss xmm1, xmm2
  movss xmm2, $CReal4(0.25)
  mulss xmm2, r4Over
  subss xmm1, xmm2
  mulss xmm0, xmm1
  movss xmm1, r4Tail
  mulss xmm1, $CReal4(24.1)
  movss xmm2, $CReal4(0.42)
  mulss xmm2, [xsi].r4Elevator
  movss xmm3, $CReal4(0.25)
  mulss xmm3, [xsi].r4Trim
  addss xmm2, xmm3
  movss xmm3, $CReal4(22.0)
  mulss xmm3, [xsi].r4RateZ
  mulss xmm3, r4Half
  subss xmm2, xmm3
  mulss xmm1, xmm2
  addss xmm0, xmm1
  movss r4MZ, xmm0

  ;Wheels, then the parts that must not touch the ground. Normal vector of the ground in the plane:
  mov [xsi].dWheels, 0
  ;r4NX = Normal.r4X*AxisX.r4X + Normal.r4Y*AxisX.r4Y + Normal.r4Z*AxisX.r4Z
  movss xmm0, [xsi].Normal.r4X
  mulss xmm0, [xsi].Pose.AxisX.r4X
  movss xmm1, [xsi].Normal.r4Y
  mulss xmm1, [xsi].Pose.AxisX.r4Y
  addss xmm0, xmm1
  movss xmm1, [xsi].Normal.r4Z
  mulss xmm1, [xsi].Pose.AxisX.r4Z
  addss xmm0, xmm1
  movss r4NX, xmm0
  ;r4NY = Normal.r4X*AxisY.r4X + Normal.r4Y*AxisY.r4Y + Normal.r4Z*AxisY.r4Z
  movss xmm0, [xsi].Normal.r4X
  mulss xmm0, [xsi].Pose.AxisY.r4X
  movss xmm1, [xsi].Normal.r4Y
  mulss xmm1, [xsi].Pose.AxisY.r4Y
  addss xmm0, xmm1
  movss xmm1, [xsi].Normal.r4Z
  mulss xmm1, [xsi].Pose.AxisY.r4Z
  addss xmm0, xmm1
  movss r4NY, xmm0
  ;r4NZ = Normal.r4X*AxisZ.r4X + Normal.r4Y*AxisZ.r4Y + Normal.r4Z*AxisZ.r4Z
  movss xmm0, [xsi].Normal.r4X
  mulss xmm0, [xsi].Pose.AxisZ.r4X
  movss xmm1, [xsi].Normal.r4Y
  mulss xmm1, [xsi].Pose.AxisZ.r4Y
  addss xmm0, xmm1
  movss xmm1, [xsi].Normal.r4Z
  mulss xmm1, [xsi].Pose.AxisZ.r4Z
  addss xmm0, xmm1
  movss r4NZ, xmm0
  ;r4Over = (Pos.r4X - Spot.r4X)*Normal.r4X + (Pos.r4Y - Spot.r4Y)*Normal.r4Y + (Pos.r4Z - Spot.r4Z)*Normal.r4Z
  movss xmm0, [xsi].Pos.r4X
  subss xmm0, [xsi].Spot.r4X
  mulss xmm0, [xsi].Normal.r4X
  movss xmm1, [xsi].Pos.r4Y
  subss xmm1, [xsi].Spot.r4Y
  mulss xmm1, [xsi].Normal.r4Y
  addss xmm0, xmm1
  movss xmm1, [xsi].Pos.r4Z
  subss xmm1, [xsi].Spot.r4Z
  mulss xmm1, [xsi].Normal.r4Z
  addss xmm0, xmm1
  movss r4Over, xmm0
  movss xmm0, r4Over
  comiss xmm0, $CReal4(8.0)
  .if CARRY?
    ;r4Temp = 0.35*r4Rudder*max(1.0 - 0.04*r4Ground, 0.12). The front wheel steers
    movss xmm0, $CReal4(0.35)
    mulss xmm0, [xsi].r4Rudder
    movss xmm1, r4MtOne
    movss xmm2, $CReal4(0.04)
    mulss xmm2, [xsi].r4Ground
    subss xmm1, xmm2
    maxss xmm1, $CReal4(0.12)
    mulss xmm0, xmm1
    movss r4Temp, xmm0
    ;r4Sin, r4Cos = sincos(r4Temp)
    SinCos r4Temp, r4Sin, r4Cos
    m2m r4Stop, [xsi].r4Brake, eax
    .if [xsi].bEasy != FALSE
      ;Fast and with side wind: the plane would tilt
      .if [xsi].bWindy != FALSE
        ;r4Stop = min(r4Stop, max(1.5 - 0.05*r4Speed, 0.15))
        movss xmm0, $CReal4(1.5)
        movss xmm1, $CReal4(0.05)
        mulss xmm1, [xsi].r4Speed
        subss xmm0, xmm1
        maxss xmm0, $CReal4(0.15)
        minss xmm0, r4Stop
        movss r4Stop, xmm0
      .endif
    .endif
    lea xdi, FlightParts
    mov ebx, FLIGHT_PARTS
    .while ebx != 0
      ;r4Deep = -(r4Over + r4X*r4NX + r4Y*r4NY + r4Z*r4NZ)
      movss xmm0, [xdi].FLIGHTPART.r4X
      mulss xmm0, r4NX
      addss xmm0, r4Over
      movss xmm1, [xdi].FLIGHTPART.r4Y
      mulss xmm1, r4NY
      addss xmm0, xmm1
      movss xmm1, [xdi].FLIGHTPART.r4Z
      mulss xmm1, r4NZ
      addss xmm0, xmm1
      xorps xmm0, OWORD ptr Mt16Sign
      movss r4Deep, xmm0
      movss xmm0, $CReal4(0.0)
      comiss xmm0, r4Deep
      .if CARRY?
        ;r4VX = r4GX + r4RateX*r4Y + r4RateY*r4Z
        movss xmm0, [xsi].r4RateX
        mulss xmm0, [xdi].FLIGHTPART.r4Y
        addss xmm0, r4GX
        movss xmm1, [xsi].r4RateY
        mulss xmm1, [xdi].FLIGHTPART.r4Z
        addss xmm0, xmm1
        movss r4VX, xmm0
        ;r4VY = r4GY - r4RateX*r4X + r4RateZ*r4Z
        movss xmm0, r4GY
        movss xmm1, [xsi].r4RateX
        mulss xmm1, [xdi].FLIGHTPART.r4X
        subss xmm0, xmm1
        movss xmm1, [xsi].r4RateZ
        mulss xmm1, [xdi].FLIGHTPART.r4Z
        addss xmm0, xmm1
        movss r4VY, xmm0
        ;r4VZ = r4GZ - r4RateZ*r4Y - r4RateY*r4X
        movss xmm0, r4GZ
        movss xmm1, [xsi].r4RateZ
        mulss xmm1, [xdi].FLIGHTPART.r4Y
        subss xmm0, xmm1
        movss xmm1, [xsi].r4RateY
        mulss xmm1, [xdi].FLIGHTPART.r4X
        subss xmm0, xmm1
        movss r4VZ, xmm0
        ;r4Down = -(r4VX*r4NX + r4VY*r4NY + r4VZ*r4NZ)
        movss xmm0, r4VX
        mulss xmm0, r4NX
        movss xmm1, r4VY
        mulss xmm1, r4NY
        addss xmm0, xmm1
        movss xmm1, r4VZ
        mulss xmm1, r4NZ
        addss xmm0, xmm1
        xorps xmm0, OWORD ptr Mt16Sign
        movss r4Down, xmm0
        ;r4HitGear = max(r4HitGear, r4Down*r4IsWheel)
        movss xmm0, r4Down
        mulss xmm0, [xdi].FLIGHTPART.r4IsWheel
        maxss xmm0, [xsi].r4HitGear
        movss [xsi].r4HitGear, xmm0
        ;r4HitBody = max(r4HitBody, r4Down*r4IsBody)
        movss xmm0, r4Down
        mulss xmm0, [xdi].FLIGHTPART.r4IsBody
        maxss xmm0, [xsi].r4HitBody
        movss [xsi].r4HitBody, xmm0
        ;r4Scrape = max(r4Scrape, r4Ground*r4IsWing)
        movss xmm0, [xsi].r4Ground
        mulss xmm0, [xdi].FLIGHTPART.r4IsWing
        maxss xmm0, [xsi].r4Scrape
        movss [xsi].r4Scrape, xmm0
        ;dWheels = dWheels + dWheel
        mov eax, [xdi].FLIGHTPART.dWheel
        add [xsi].dWheels, eax
        ;r4Load = max(min(r4Deep, 0.6)*r4Spring + r4Down*r4Damp, 0)
        movss xmm0, r4Deep
        minss xmm0, $CReal4(0.6)
        mulss xmm0, [xdi].FLIGHTPART.r4Spring
        movss xmm1, r4Down
        mulss xmm1, [xdi].FLIGHTPART.r4Damp
        addss xmm0, xmm1
        maxss xmm0, $CReal4(0.0)
        movss r4Load, xmm0
        m2m r4Side, r4VX, eax
        m2m r4Roll, r4VZ, eax
        movss xmm0, $CReal4(0.0)
        comiss xmm0, [xdi].FLIGHTPART.r4Steer
        .if CARRY?
          ;r4Side = r4VX*r4Cos - r4VZ*r4Sin
          movss xmm0, r4VX
          mulss xmm0, r4Cos
          movss xmm1, r4VZ
          mulss xmm1, r4Sin
          subss xmm0, xmm1
          movss r4Side, xmm0
          ;r4Roll = r4VX*r4Sin + r4VZ*r4Cos
          movss xmm0, r4VX
          mulss xmm0, r4Sin
          movss xmm1, r4VZ
          mulss xmm1, r4Cos
          addss xmm0, xmm1
          movss r4Roll, xmm0
        .endif
        ;r4Side = -max(min(r4Side*3, 1), -1)*r4Load*r4Grip
        movss xmm0, r4Side
        mulss xmm0, $CReal4(3.0)
        minss xmm0, r4MtOne
        maxss xmm0, $CReal4(-1.0)
        xorps xmm0, OWORD ptr Mt16Sign
        mulss xmm0, r4Load
        mulss xmm0, [xdi].FLIGHTPART.r4Grip
        movss r4Side, xmm0
        ;r4Roll = -max(min(r4Roll*2, 1), -1)*r4Load*(r4Drag + r4Brake*r4Stop)
        movss xmm0, r4Roll
        mulss xmm0, $CReal4(2.0)
        minss xmm0, r4MtOne
        maxss xmm0, $CReal4(-1.0)
        xorps xmm0, OWORD ptr Mt16Sign
        mulss xmm0, r4Load
        movss xmm1, [xdi].FLIGHTPART.r4Brake
        mulss xmm1, r4Stop
        addss xmm1, [xdi].FLIGHTPART.r4Drag
        mulss xmm0, xmm1
        movss r4Roll, xmm0
        ;r4AX = r4Load*r4NX + r4Side
        movss xmm0, r4Load
        mulss xmm0, r4NX
        addss xmm0, r4Side
        movss r4AX, xmm0
        ;r4AY = r4Load*r4NY
        movss xmm0, r4Load
        mulss xmm0, r4NY
        movss r4AY, xmm0
        ;r4AZ = r4Load*r4NZ + r4Roll
        movss xmm0, r4Load
        mulss xmm0, r4NZ
        addss xmm0, r4Roll
        movss r4AZ, xmm0
        movss xmm0, $CReal4(0.0)
        comiss xmm0, [xdi].FLIGHTPART.r4Steer
        .if CARRY?
          ;r4AX = r4Load*r4NX + r4Side*r4Cos + r4Roll*r4Sin
          movss xmm0, r4Load
          mulss xmm0, r4NX
          movss xmm1, r4Side
          mulss xmm1, r4Cos
          addss xmm0, xmm1
          movss xmm1, r4Roll
          mulss xmm1, r4Sin
          addss xmm0, xmm1
          movss r4AX, xmm0
          ;r4AZ = r4Load*r4NZ + r4Roll*r4Cos - r4Side*r4Sin
          movss xmm0, r4Load
          mulss xmm0, r4NZ
          movss xmm1, r4Roll
          mulss xmm1, r4Cos
          addss xmm0, xmm1
          movss xmm1, r4Side
          mulss xmm1, r4Sin
          subss xmm0, xmm1
          movss r4AZ, xmm0
        .endif
        ;r4FX = r4FX + r4AX
        movss xmm0, r4FX
        addss xmm0, r4AX
        movss r4FX, xmm0
        ;r4FY = r4FY + r4AY
        movss xmm0, r4FY
        addss xmm0, r4AY
        movss r4FY, xmm0
        ;r4FZ = r4FZ + r4AZ
        movss xmm0, r4FZ
        addss xmm0, r4AZ
        movss r4FZ, xmm0
        ;r4MX = r4MX + r4AX*r4Y - r4AY*r4X
        movss xmm0, r4AX
        mulss xmm0, [xdi].FLIGHTPART.r4Y
        addss xmm0, r4MX
        movss xmm1, r4AY
        mulss xmm1, [xdi].FLIGHTPART.r4X
        subss xmm0, xmm1
        movss r4MX, xmm0
        ;r4MY = r4MY + r4AX*r4Z - r4AZ*r4X
        movss xmm0, r4AX
        mulss xmm0, [xdi].FLIGHTPART.r4Z
        addss xmm0, r4MY
        movss xmm1, r4AZ
        mulss xmm1, [xdi].FLIGHTPART.r4X
        subss xmm0, xmm1
        movss r4MY, xmm0
        ;r4MZ = r4MZ + r4AY*r4Z - r4AZ*r4Y
        movss xmm0, r4AY
        mulss xmm0, [xdi].FLIGHTPART.r4Z
        addss xmm0, r4MZ
        movss xmm1, r4AZ
        mulss xmm1, [xdi].FLIGHTPART.r4Y
        subss xmm0, xmm1
        movss r4MZ, xmm0
      .endif
      add xdi, sizeof FLIGHTPART
      dec ebx
    .endw
  .endif

  ;Movement, mass 1000 kg
  ;r4Load = r4FY*0.000102. 1 = weight
  movss xmm0, r4FY
  mulss xmm0, $CReal4(0.000102)
  movss [xsi].r4Load, xmm0
  ;Vel.r4X = Vel.r4X + (r4FX*AxisX.r4X + r4FY*AxisY.r4X + r4FZ*AxisZ.r4X)*0.001*r4Dt
  movss xmm0, r4FX
  mulss xmm0, [xsi].Pose.AxisX.r4X
  movss xmm1, r4FY
  mulss xmm1, [xsi].Pose.AxisY.r4X
  addss xmm0, xmm1
  movss xmm1, r4FZ
  mulss xmm1, [xsi].Pose.AxisZ.r4X
  addss xmm0, xmm1
  mulss xmm0, $CReal4(0.001)
  mulss xmm0, r4Dt
  addss xmm0, [xsi].Vel.r4X
  movss [xsi].Vel.r4X, xmm0
  ;Vel.r4Y = Vel.r4Y + (r4FX*AxisX.r4Y + r4FY*AxisY.r4Y + r4FZ*AxisZ.r4Y)*0.001*r4Dt
  movss xmm0, r4FX
  mulss xmm0, [xsi].Pose.AxisX.r4Y
  movss xmm1, r4FY
  mulss xmm1, [xsi].Pose.AxisY.r4Y
  addss xmm0, xmm1
  movss xmm1, r4FZ
  mulss xmm1, [xsi].Pose.AxisZ.r4Y
  addss xmm0, xmm1
  mulss xmm0, $CReal4(0.001)
  mulss xmm0, r4Dt
  addss xmm0, [xsi].Vel.r4Y
  movss [xsi].Vel.r4Y, xmm0
  ;Vel.r4Z = Vel.r4Z + (r4FX*AxisX.r4Z + r4FY*AxisY.r4Z + r4FZ*AxisZ.r4Z)*0.001*r4Dt
  movss xmm0, r4FX
  mulss xmm0, [xsi].Pose.AxisX.r4Z
  movss xmm1, r4FY
  mulss xmm1, [xsi].Pose.AxisY.r4Z
  addss xmm0, xmm1
  movss xmm1, r4FZ
  mulss xmm1, [xsi].Pose.AxisZ.r4Z
  addss xmm0, xmm1
  mulss xmm0, $CReal4(0.001)
  mulss xmm0, r4Dt
  addss xmm0, [xsi].Vel.r4Z
  movss [xsi].Vel.r4Z, xmm0
  ;Vel.r4Y = Vel.r4Y - 9.81*r4Dt
  movss xmm0, [xsi].Vel.r4Y
  movss xmm1, $CReal4(9.81)
  mulss xmm1, r4Dt
  subss xmm0, xmm1
  movss [xsi].Vel.r4Y, xmm0
  ;Exact.r8X = Exact.r8X + Vel.r4X*r4Dt
  fld [xsi].Vel.r4X
  fmul r4Dt
  fadd [xsi].Exact.r8X
  fstp [xsi].Exact.r8X
  fld [xsi].Exact.r8X
  fstp [xsi].Pos.r4X
  ;Exact.r8Y = Exact.r8Y + Vel.r4Y*r4Dt
  fld [xsi].Vel.r4Y
  fmul r4Dt
  fadd [xsi].Exact.r8Y
  fstp [xsi].Exact.r8Y
  fld [xsi].Exact.r8Y
  fstp [xsi].Pos.r4Y
  ;Exact.r8Z = Exact.r8Z + Vel.r4Z*r4Dt
  fld [xsi].Vel.r4Z
  fmul r4Dt
  fadd [xsi].Exact.r8Z
  fstp [xsi].Exact.r8Z
  fld [xsi].Exact.r8Z
  fstp [xsi].Pos.r4Z

  ;Rotation, moments of inertia 1285, 2667 and 1825 kg m2
  ;r4Temp = (r4MX - 842*r4RateY*r4RateZ)/1285.0
  movss xmm0, r4MX
  movss xmm1, $CReal4(842.0)
  mulss xmm1, [xsi].r4RateY
  mulss xmm1, [xsi].r4RateZ
  subss xmm0, xmm1
  divss xmm0, $CReal4(1285.0)
  movss r4Temp, xmm0
  ;r4Turn = (r4MY + 540*r4RateX*r4RateZ)/2667.0
  movss xmm0, $CReal4(540.0)
  mulss xmm0, [xsi].r4RateX
  mulss xmm0, [xsi].r4RateZ
  addss xmm0, r4MY
  divss xmm0, $CReal4(2667.0)
  movss r4Turn, xmm0
  ;r4Lift = (r4MZ + 1382*r4RateX*r4RateY)/1825.0
  movss xmm0, $CReal4(1382.0)
  mulss xmm0, [xsi].r4RateX
  mulss xmm0, [xsi].r4RateY
  addss xmm0, r4MZ
  divss xmm0, $CReal4(1825.0)
  movss r4Lift, xmm0
  ;r4RateX = max(min(r4RateX + r4Temp*r4Dt, 6), -6)
  movss xmm0, r4Temp
  mulss xmm0, r4Dt
  addss xmm0, [xsi].r4RateX
  minss xmm0, $CReal4(6.0)
  maxss xmm0, $CReal4(-6.0)
  movss [xsi].r4RateX, xmm0
  ;r4RateY = max(min(r4RateY + r4Turn*r4Dt, 4), -4)
  movss xmm0, r4Turn
  mulss xmm0, r4Dt
  addss xmm0, [xsi].r4RateY
  minss xmm0, $CReal4(4.0)
  maxss xmm0, $CReal4(-4.0)
  movss [xsi].r4RateY, xmm0
  ;r4RateZ = max(min(r4RateZ + r4Lift*r4Dt, 4), -4)
  movss xmm0, r4Lift
  mulss xmm0, r4Dt
  addss xmm0, [xsi].r4RateZ
  minss xmm0, $CReal4(4.0)
  maxss xmm0, $CReal4(-4.0)
  movss [xsi].r4RateZ, xmm0
  ;r4AX = r4RateX*r4Dt
  movss xmm0, [xsi].r4RateX
  mulss xmm0, r4Dt
  movss r4AX, xmm0
  ;r4AY = r4RateY*r4Dt
  movss xmm0, [xsi].r4RateY
  mulss xmm0, r4Dt
  movss r4AY, xmm0
  ;r4AZ = r4RateZ*r4Dt
  movss xmm0, [xsi].r4RateZ
  mulss xmm0, r4Dt
  movss r4AZ, xmm0
  ;r4Temp = AxisZ.r4X + AxisY.r4X*r4AZ + AxisX.r4X*r4AY
  movss xmm0, [xsi].Pose.AxisY.r4X
  mulss xmm0, r4AZ
  addss xmm0, [xsi].Pose.AxisZ.r4X
  movss xmm1, [xsi].Pose.AxisX.r4X
  mulss xmm1, r4AY
  addss xmm0, xmm1
  movss r4Temp, xmm0
  ;AxisY.r4X = AxisY.r4X - AxisZ.r4X*r4AZ + AxisX.r4X*r4AX
  movss xmm0, [xsi].Pose.AxisY.r4X
  movss xmm1, [xsi].Pose.AxisZ.r4X
  mulss xmm1, r4AZ
  subss xmm0, xmm1
  movss xmm1, [xsi].Pose.AxisX.r4X
  mulss xmm1, r4AX
  addss xmm0, xmm1
  movss [xsi].Pose.AxisY.r4X, xmm0
  m2m [xsi].Pose.AxisZ.r4X, r4Temp, eax
  ;r4Temp = AxisZ.r4Y + AxisY.r4Y*r4AZ + AxisX.r4Y*r4AY
  movss xmm0, [xsi].Pose.AxisY.r4Y
  mulss xmm0, r4AZ
  addss xmm0, [xsi].Pose.AxisZ.r4Y
  movss xmm1, [xsi].Pose.AxisX.r4Y
  mulss xmm1, r4AY
  addss xmm0, xmm1
  movss r4Temp, xmm0
  ;AxisY.r4Y = AxisY.r4Y - AxisZ.r4Y*r4AZ + AxisX.r4Y*r4AX
  movss xmm0, [xsi].Pose.AxisY.r4Y
  movss xmm1, [xsi].Pose.AxisZ.r4Y
  mulss xmm1, r4AZ
  subss xmm0, xmm1
  movss xmm1, [xsi].Pose.AxisX.r4Y
  mulss xmm1, r4AX
  addss xmm0, xmm1
  movss [xsi].Pose.AxisY.r4Y, xmm0
  m2m [xsi].Pose.AxisZ.r4Y, r4Temp, eax
  ;r4Temp = AxisZ.r4Z + AxisY.r4Z*r4AZ + AxisX.r4Z*r4AY
  movss xmm0, [xsi].Pose.AxisY.r4Z
  mulss xmm0, r4AZ
  addss xmm0, [xsi].Pose.AxisZ.r4Z
  movss xmm1, [xsi].Pose.AxisX.r4Z
  mulss xmm1, r4AY
  addss xmm0, xmm1
  movss r4Temp, xmm0
  ;AxisY.r4Z = AxisY.r4Z - AxisZ.r4Z*r4AZ + AxisX.r4Z*r4AX
  movss xmm0, [xsi].Pose.AxisY.r4Z
  movss xmm1, [xsi].Pose.AxisZ.r4Z
  mulss xmm1, r4AZ
  subss xmm0, xmm1
  movss xmm1, [xsi].Pose.AxisX.r4Z
  mulss xmm1, r4AX
  addss xmm0, xmm1
  movss [xsi].Pose.AxisY.r4Z, xmm0
  m2m [xsi].Pose.AxisZ.r4Z, r4Temp, eax

  ;Right angles and length 1 again
  VNormal [xsi].Pose.AxisZ
  VCross [xsi].Pose.AxisX, [xsi].Pose.AxisY, [xsi].Pose.AxisZ
  VNormal [xsi].Pose.AxisX
  VCross [xsi].Pose.AxisY, [xsi].Pose.AxisZ, [xsi].Pose.AxisX
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FlightPlane.Update
; Purpose:    Fly for the time of a picture.
; Arguments:  Arg1: Time.
; Return:     Nothing.

Method FlightPlane.Update, uses xbx xsi, r4Time:REAL4
  local dSteps:DWORD, r4Dt:REAL4, r4X:REAL4, r4Y:REAL4, r4Z:REAL4, r4Next:REAL4, r4Goal:REAL4

  SetObject xsi
  m2z [xsi].r4HitGear
  m2z [xsi].r4HitBody
  m2z [xsi].r4Scrape
  movss xmm0, r4Time
  mulss xmm0, $CReal4(200.0)                            ;1000/PLANE_STEP
  cvttss2si eax, xmm0
  inc eax
  mov dSteps, eax
  cvtsi2ss xmm1, eax
  movss xmm0, r4Time
  divss xmm0, xmm1
  movss r4Dt, xmm0

  ;The flaps need 4 seconds for the whole way
  mov eax, [xsi].dFlaps
  lea xcx, FlapPlaces
  m2m r4Goal, REAL4 ptr [xcx + 4*xax], edx
  movss xmm2, r4Time
  mulss xmm2, $CReal4(0.25)
  movss xmm0, r4Goal
  subss xmm0, [xsi].r4Flap
  minss xmm0, xmm2
  xorps xmm2, OWORD ptr Mt16Sign
  maxss xmm0, xmm2
  addss xmm0, [xsi].r4Flap
  movss [xsi].r4Flap, xmm0

  .while dSteps != 0
    ;Ground below the plane and its slope, from 3 points
    m2m r4X, [xsi].Pos.r4X, eax
    m2m r4Z, [xsi].Pos.r4Z, eax
    invoke LandGround, [xsi].pLand, r4X, r4Z
    movss r4Y, xmm0
    m2m [xsi].Spot.r4X, r4X, eax
    m2m [xsi].Spot.r4Y, r4Y, eax
    m2m [xsi].Spot.r4Z, r4Z, eax
    movss xmm0, r4X
    addss xmm0, r4MtOne
    movss r4Next, xmm0
    invoke LandGround, [xsi].pLand, r4Next, r4Z
    movss xmm1, r4Y
    subss xmm1, xmm0
    movss [xsi].Normal.r4X, xmm1
    movss xmm0, r4Z
    addss xmm0, r4MtOne
    movss r4Next, xmm0
    invoke LandGround, [xsi].pLand, r4X, r4Next
    movss xmm1, r4Y
    subss xmm1, xmm0
    movss [xsi].Normal.r4Z, xmm1
    m2m [xsi].Normal.r4Y, r4MtOne, eax
    VNormal [xsi].Normal
    movss xmm0, [xsi].Pos.r4Y
    subss xmm0, r4Y
    subss xmm0, $CReal4(1.2)                            ;Height of the plane on its wheels
    movss [xsi].r4Clear, xmm0
    movss xmm0, [xsi].r4InAir
    addss xmm0, r4Dt
    movss [xsi].r4InAir, xmm0
    .if [xsi].dWheels != 0
      m2z [xsi].r4InAir
    .endif

    OCall xsi.Angles
    .if [xsi].bEasy != FALSE
      OCall xsi.Help, r4Dt
    .else
      m2m [xsi].r4Aileron, [xsi].r4InX, eax
      m2m [xsi].r4Rudder, [xsi].r4InR, eax
      movss xmm0, [xsi].r4InY
      mulss xmm0, $CReal4(0.85)
      movss [xsi].r4Elevator, xmm0
    .endif
    OCall xsi.Step, r4Dt
    dec dSteps
  .endw
  VCopy [xsi].Pose.Pos, [xsi].Pos
  OCall xsi.Angles
MethodEnd
