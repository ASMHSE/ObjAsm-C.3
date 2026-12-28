; ==================================================================================================
; Title:      Pinball3D_Physics.inc
; Author:     G. Friedrich
; Version:    See Pinball3D.asm
; Purpose:    The ball, the flippers and the plunger: movement and collisions.
; Notes:      - Units: 1 = 50 mm, seconds, rad. x = right, y = away from the player.
;             - The table is calculated in steps of 0.5 ms. The fastest ball moves less than one fifth
;               of its radius in this time, so it can not jump through a wall.
;             - All walls are lines with round ends (PINSHAPE, see Pinball3D_Table.inc). The upper end
;               of the table is an exact arc.
;             - On a ramp the ball follows the middle line of the ramp (PINPATH) and rolls from side to
;               side between its walls. A ball that is too slow comes back.
;             - The numbers that decide how the ball feels are together below ("How it feels").
;             - What the ball hits is reported as a list of events. The rules are in Pinball3D_Game.inc.
;             - Each formula stands as a comment above its code.
; ==================================================================================================

PinTableID          equ   900060                        ;Used only in this application

PIN_EVENTS          equ   32                            ;Largest number of events per picture
PIN_TRAIL           equ   128                           ;Places of the ball since the last picture

EVENT_HIT           equ   0                             ;The ball touches something, dNumber = SHAPE_xxx
EVENT_BUMPER        equ   1                             ;dNumber = 0..2
EVENT_SLING         equ   2                             ;Side kicker, dNumber = 0 left, 1 right
EVENT_FLIPPER       equ   3                             ;A flipper starts to move up, dNumber = 0, 1
EVENT_LAUNCH        equ   4
EVENT_ENTER         equ   5                             ;The ball has left the launch lane
EVENT_LOST          equ   6
EVENT_FLIPBACK      equ   7                             ;A flipper is back
EVENT_RAMPIN        equ   8                             ;The ball rolls into a ramp, dNumber = 0 drill ramp, 1 tug rail
EVENT_RAMPTOP       equ   9                             ;It has passed the highest place
EVENT_LAND          equ   10                            ;It falls on the table
EVENT_RADAR         equ   11                            ;It passes the spinner
EVENT_ORBIT         equ   12                            ;It goes up through the right lane
EVENT_CARGO         equ   13                            ;A container drops, dNumber = 0..2
EVENT_DOCK          equ   14                            ;The ball is in the hole
EVENT_AIRLOCK       equ   15                            ;The airlock has thrown it back

MODE_TABLE          equ   0                             ;Where the ball is
MODE_RAMPL          equ   1
MODE_RAMPR          equ   2
MODE_DOCK           equ   3
MODE_EJECT          equ   4                             ;It is lifted out of the hole

SHAPE_FLIPPER       equ   SHAPE_FLAP + 1                ;These have no PINSHAPE
SHAPE_ARC           equ   SHAPE_FLAP + 2
SHAPE_PLUNGER       equ   SHAPE_FLAP + 3

PINEVENT struc
  dKind         DWORD     ?                             ;EVENT_xxx
  dNumber       DWORD     ?
  r4Power       REAL4     ?                             ;Speed of the hit
PINEVENT ends

PINPLACE struc
  r4X           REAL4     ?
  r4Y           REAL4     ?
  r4Z           REAL4     ?                             ;Middle of the ball
PINPLACE ends

Object PinTable, PinTableID, Primer
  StaticMethod    AddEvent,         DWORD, DWORD, REAL4
  StaticMethod    Contact,          DWORD, DWORD
  VirtualMethod   Eject,            REAL4, REAL4
  StaticMethod    FollowRamp
  StaticMethod    HitFlippers
  StaticMethod    HitShapes
  RedefineMethod  Init,             POINTER
  VirtualMethod   Launch
  StaticMethod    MoveFlippers
  StaticMethod    MoveHeight
  VirtualMethod   Nudge,            REAL4, REAL4
  VirtualMethod   PutBall
  StaticMethod    Step
  StaticMethod    Switches,         REAL4
  VirtualMethod   Update,           REAL4

  DefineVariable  bBall,            DWORD,        FALSE   ;A ball is on the table
  DefineVariable  r4X,              REAL4,        0.0     ;Ball
  DefineVariable  r4Y,              REAL4,        0.0
  DefineVariable  r4VX,             REAL4,        0.0
  DefineVariable  r4VY,             REAL4,        0.0
  DefineVariable  r4Spin,           REAL4,        0.0     ;Around the vertical axis [rad/s]
  DefineVariable  bEntered,         DWORD,        FALSE   ;The ball has passed the gate of the launch lane

  DefineVariable  bFlipKey,         DWORD,        2 dup(FALSE)  ;Left, right button is pressed
  DefineVariable  r4Flip,           REAL4,        2 dup(0.0)    ;Angle, for both like the left flipper
  DefineVariable  r4FlipSpeed,      REAL4,        2 dup(0.0)    ;[rad/s]
  DefineVariable  r4FlipCos,        REAL4,        2 dup(0.0)    ;Real direction of the flippers
  DefineVariable  r4FlipSin,        REAL4,        2 dup(0.0)
  DefineVariable  bPull,            DWORD,        FALSE   ;The plunger is pulled
  DefineVariable  r4Pull,           REAL4,        0.0     ;0..1
  DefineVariable  r4KickWait,       REAL4,        5 dup(0.0)    ;Time until a bumper or side kicker works again

  DefineVariable  r4Rest,           REAL4,        0.0     ;Time that was not calculated yet
  DefineVariable  r4Nx,             REAL4,        0.0     ;Contact: direction away from the wall
  DefineVariable  r4Ny,             REAL4,        0.0
  DefineVariable  r4Deep,           REAL4,        0.0     ;Contact: the ball is so far in the wall
  DefineVariable  r4WallX,          REAL4,        0.0     ;Contact: speed of the wall
  DefineVariable  r4WallY,          REAL4,        0.0
  DefineVariable  dEvents,          DWORD,        0
  DefineVariable  Events,           PINEVENT,     PIN_EVENTS dup({})
  DefineVariable  dTrail,           DWORD,        0
  DefineVariable  Trail,            PINPLACE,     PIN_TRAIL dup({})

  DefineVariable  dMode,            DWORD,        MODE_TABLE
  DefineVariable  r4Z,              REAL4,        0.27    ;Middle of the ball, r4BallR = it lies on the table
  DefineVariable  r4VZ,             REAL4,        0.0
  DefineVariable  dWay,             DWORD,        0       ;Ramp: index of the last point
  DefineVariable  r4Way,            REAL4,        0.0     ;Ramp: distance from the entrance
  DefineVariable  r4WaySpeed,       REAL4,        0.0
  DefineVariable  r4Side,           REAL4,        0.0     ;Ramp: distance from the middle, positive = left
  DefineVariable  r4SideSpeed,      REAL4,        0.0
  DefineVariable  bTop,             DWORD,        FALSE   ;Ramp: EVENT_RAMPTOP is reported
  DefineVariable  r4EjectX,         REAL4,        0.0     ;Speed after the dock
  DefineVariable  r4EjectY,         REAL4,        0.0
  DefineVariable  r4DockWait,       REAL4,        0.0     ;The dock does not catch the ball
  DefineVariable  bDown,            DWORD,        3 dup(FALSE)  ;Dropped containers
  DefineVariable  r4Down,           REAL4,        3 dup(0.0)    ;The same as movement, 0..1
  DefineVariable  bAirlock,         DWORD,        FALSE   ;The next ball in the left outer lane is thrown back
ObjectEnd

.const
r4PtStep        REAL4     0.0005                        ;Time step [s]
r4PtRate        REAL4     2000.0                        ;Steps per second

;How it feels
r4PtSlope       REAL4     15.5                          ;Slope of the table: 6.5 degrees, rolling ball [units/s^2]
r4PtDrag        REAL4     0.045                         ;A rolling ball gets slower [1/s]
r4PtFastest     REAL4     72.0                          ;3.6 m/s
r4PtFlipUp      REAL4     1900.0                        ;Acceleration of the flippers [rad/s^2]
r4PtFlipUpMax   REAL4     23.0                          ;The way up takes about 1/20 s
r4PtFlipDown    REAL4     700.0
r4PtFlipDownMax REAL4     13.0
r4PtBumper      REAL4     23.0                          ;Speed of the ball after a bumper
r4PtSling       REAL4     19.0                          ;Speed that a side kicker gives
r4PtSlingMin    REAL4     1.6                           ;A slower ball does not switch it
r4PtLaunchMin   REAL4     6.0                           ;Speed at the plunger
r4PtLaunchPull  REAL4     29.0                          ;More with a full pull
r4PtPull        REAL4     0.95                          ;Pulls of the plunger per second
r4PtGravity     REAL4     140.0                         ;Weight of a rolling ball on a slope [units/s^2]
r4PtFall        REAL4     196.0                         ;The same without a floor
r4PtRampDrag    REAL4     0.12                          ;[1/s]
r4PtWireDrag    REAL4     1.25
r4PtDockFast    REAL4     24.0                          ;A faster ball jumps over the hole
r4PtDockPull    REAL4     150.0                         ;The edge of the hole leads the ball to its middle
r4PtAirlock     REAL4     33.0                          ;Speed after the airlock
r4PtCargo       REAL4     2.5                           ;A slower ball does not drop a container
;                         Wall  Rubber Bumper Sling Metal Gate  Cargo Comet Flap  Flipper Arc Plunger
PtBounce        REAL4     0.42, 0.68, 0.40, 0.60, 0.40, 0.15, 0.42, 0.50, 0.35, 0.62, 0.20, 0.10     ;Part of the speed that is kept
PtGrip          REAL4     0.06, 0.30, 0.10, 0.25, 0.05, 0.05, 0.08, 0.08, 0.05, 0.28, 0.02, 0.05     ;Friction

.code
; ==================================================================================================
;    PinTable implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     PinTable.AddEvent
; Purpose:    Report something to the rules.
; Arguments:  Arg1: EVENT_xxx.
;             Arg2: Number.
;             Arg3: Speed.
; Return:     Nothing.

Method PinTable.AddEvent, uses xsi, dKind:DWORD, dNumber:DWORD, r4Power:REAL4
  SetObject xsi
  mov eax, [xsi].dEvents
  .if eax < PIN_EVENTS
    inc [xsi].dEvents
    imul eax, eax, sizeof PINEVENT
    lea xcx, [xsi].Events
    add xcx, xax
    m2m [xcx].PINEVENT.dKind, dKind, eax
    m2m [xcx].PINEVENT.dNumber, dNumber, eax
    m2m [xcx].PINEVENT.r4Power, r4Power, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinTable.Contact
; Purpose:    The ball touches something: push it out, bounce, rub and kick.
; Arguments:  Arg1: SHAPE_xxx.
;             Arg2: Which one of its kind.
; Return:     Nothing.
; Note:       r4Nx, r4Ny, r4Deep, r4WallX and r4WallY describe the contact.

Method PinTable.Contact, uses xbx xsi, dKind:DWORD, dNumber:DWORD
  local r4Hit:REAL4, r4Bounce:REAL4, r4Push:REAL4, r4Slip:REAL4, r4Limit:REAL4

  SetObject xsi
  ;r4X = r4X + r4Nx*r4Deep
  movss xmm0, [xsi].r4Nx
  mulss xmm0, [xsi].r4Deep
  addss xmm0, [xsi].r4X
  movss [xsi].r4X, xmm0
  ;r4Y = r4Y + r4Ny*r4Deep
  movss xmm0, [xsi].r4Ny
  mulss xmm0, [xsi].r4Deep
  addss xmm0, [xsi].r4Y
  movss [xsi].r4Y, xmm0
  ;r4Hit = -((r4VX - r4WallX)*r4Nx + (r4VY - r4WallY)*r4Ny)  (speed towards the wall)
  movss xmm0, [xsi].r4VX
  subss xmm0, [xsi].r4WallX
  mulss xmm0, [xsi].r4Nx
  movss xmm1, [xsi].r4VY
  subss xmm1, [xsi].r4WallY
  mulss xmm1, [xsi].r4Ny
  addss xmm0, xmm1
  xorps xmm0, OWORD ptr Mt16Sign
  movss r4Hit, xmm0
  mov ebx, dKind
  lea xcx, PtBounce
  m2m r4Bounce, [xcx + 4*xbx], eax
  lea xcx, PtGrip
  m2m r4Limit, [xcx + 4*xbx], eax
  ;If r4Hit > 0
  movss xmm0, $CReal4(0.0)
  comiss xmm0, r4Hit
  .if CARRY?
    ;A slow ball does not bounce, a very fast one loses more
    ;r4Bounce = r4Bounce*min(max((r4Hit - 0.7)*0.4, 0), 1)/(1 + 0.008*r4Hit)
    movss xmm0, r4Hit
    subss xmm0, $CReal4(0.7)
    mulss xmm0, $CReal4(0.4)
    maxss xmm0, $CReal4(0.0)
    minss xmm0, $CReal4(1.0)
    mulss xmm0, r4Bounce
    movss xmm1, $CReal4(0.008)
    mulss xmm1, r4Hit
    addss xmm1, $CReal4(1.0)
    divss xmm0, xmm1
    movss r4Bounce, xmm0
    ;r4Push = (1 + r4Bounce)*r4Hit
    movss xmm0, $CReal4(1.0)
    addss xmm0, r4Bounce
    mulss xmm0, r4Hit
    movss r4Push, xmm0
    ;r4VX = r4VX + r4Push*r4Nx
    movss xmm0, r4Push
    mulss xmm0, [xsi].r4Nx
    addss xmm0, [xsi].r4VX
    movss [xsi].r4VX, xmm0
    ;r4VY = r4VY + r4Push*r4Ny
    movss xmm0, r4Push
    mulss xmm0, [xsi].r4Ny
    addss xmm0, [xsi].r4VY
    movss [xsi].r4VY, xmm0
    ;Friction turns the ball. 2/7 of the slip and 2.5/radius follow from the inertia of a sphere
    ;r4Slip = (r4VY - r4WallY)*r4Nx - (r4VX - r4WallX)*r4Ny - r4BallR*r4Spin
    movss xmm0, [xsi].r4VY
    subss xmm0, [xsi].r4WallY
    mulss xmm0, [xsi].r4Nx
    movss xmm1, [xsi].r4VX
    subss xmm1, [xsi].r4WallX
    mulss xmm1, [xsi].r4Ny
    subss xmm0, xmm1
    movss xmm1, r4BallR
    mulss xmm1, [xsi].r4Spin
    subss xmm0, xmm1
    movss r4Slip, xmm0
    ;r4Limit = r4Limit*r4Push
    movss xmm0, r4Limit
    mulss xmm0, r4Push
    movss r4Limit, xmm0
    ;r4Slip = max(min(r4Slip*-0.285714, r4Limit), -r4Limit)
    movss xmm0, r4Slip
    mulss xmm0, $CReal4(-0.285714)
    minss xmm0, r4Limit
    movss xmm1, r4Limit
    xorps xmm1, OWORD ptr Mt16Sign
    maxss xmm0, xmm1
    movss r4Slip, xmm0
    ;r4VX = r4VX - r4Slip*r4Ny
    movss xmm0, [xsi].r4VX
    movss xmm1, r4Slip
    mulss xmm1, [xsi].r4Ny
    subss xmm0, xmm1
    movss [xsi].r4VX, xmm0
    ;r4VY = r4VY + r4Slip*r4Nx
    movss xmm0, r4Slip
    mulss xmm0, [xsi].r4Nx
    addss xmm0, [xsi].r4VY
    movss [xsi].r4VY, xmm0
    ;r4Spin = r4Spin - 2.5*r4Slip/r4BallR
    movss xmm0, [xsi].r4Spin
    movss xmm1, $CReal4(2.5)
    mulss xmm1, r4Slip
    divss xmm1, r4BallR
    subss xmm0, xmm1
    movss [xsi].r4Spin, xmm0
    ;If r4Hit > 1.2
    movss xmm0, $CReal4(1.2)
    comiss xmm0, r4Hit
    .if CARRY?
      .if ebx != SHAPE_BUMPER
        OCall xsi.AddEvent, EVENT_HIT, ebx, r4Hit
      .endif
    .endif
  .endif

  .if ebx == SHAPE_BUMPER
    mov ebx, dNumber
    .if [xsi].r4KickWait[4*xbx] == 0
      m2m [xsi].r4KickWait[4*xbx], $CReal4(0.06), eax
      ;The speed away from the bumper is always the same
      ;r4Push = r4PtBumper - (r4VX*r4Nx + r4VY*r4Ny)
      movss xmm0, r4PtBumper
      movss xmm1, [xsi].r4VX
      mulss xmm1, [xsi].r4Nx
      movss xmm2, [xsi].r4VY
      mulss xmm2, [xsi].r4Ny
      addss xmm1, xmm2
      subss xmm0, xmm1
      movss r4Push, xmm0
      ;r4VX = r4VX + r4Push*r4Nx
      movss xmm0, r4Push
      mulss xmm0, [xsi].r4Nx
      addss xmm0, [xsi].r4VX
      movss [xsi].r4VX, xmm0
      ;r4VY = r4VY + r4Push*r4Ny
      movss xmm0, r4Push
      mulss xmm0, [xsi].r4Ny
      addss xmm0, [xsi].r4VY
      movss [xsi].r4VY, xmm0
      OCall xsi.AddEvent, EVENT_BUMPER, ebx, r4Push
    .endif
  .elseif ebx == SHAPE_SLING
    mov ebx, dNumber
    ;If r4Hit > r4PtSlingMin
    movss xmm0, r4PtSlingMin
    comiss xmm0, r4Hit
    .if CARRY?
      .if [xsi].r4KickWait[4*xbx + 12] == 0             ;3 bumpers before them
        m2m [xsi].r4KickWait[4*xbx + 12], $CReal4(0.10), eax
        ;r4VX = r4VX + r4PtSling*r4Nx
        movss xmm0, r4PtSling
        mulss xmm0, [xsi].r4Nx
        addss xmm0, [xsi].r4VX
        movss [xsi].r4VX, xmm0
        ;r4VY = r4VY + r4PtSling*r4Ny
        movss xmm0, r4PtSling
        mulss xmm0, [xsi].r4Ny
        addss xmm0, [xsi].r4VY
        movss [xsi].r4VY, xmm0
        OCall xsi.AddEvent, EVENT_SLING, ebx, r4Hit
      .endif
    .endif
  .elseif ebx == SHAPE_CARGO
    mov ebx, dNumber
    ;If r4Hit > r4PtCargo
    movss xmm0, r4PtCargo
    comiss xmm0, r4Hit
    .if CARRY?
      mov [xsi].bDown[4*xbx], TRUE
      OCall xsi.AddEvent, EVENT_CARGO, ebx, r4Hit
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinTable.HitShapes
; Purpose:    Collisions with the walls, posts, bumpers, the arc and the plunger.
; Arguments:  None.
; Return:     Nothing.

Method PinTable.HitShapes, uses xbx xdi xsi
  local r4DX:REAL4, r4DY:REAL4, r4Along:REAL4, r4Dist:REAL4, r4Reach:REAL4

  SetObject xsi
  m2z [xsi].r4WallX
  m2z [xsi].r4WallY
  lea xdi, PinShapes
  mov ebx, SHAPE_COUNT
  .while ebx != 0
    ;r4DX = r4X - r4X0
    movss xmm0, [xsi].r4X
    subss xmm0, [xdi].PINSHAPE.r4X0
    movss r4DX, xmm0
    ;r4DY = r4Y - r4Y0
    movss xmm0, [xsi].r4Y
    subss xmm0, [xdi].PINSHAPE.r4Y0
    movss r4DY, xmm0
    ;r4Along = min(max(r4DX*r4DirX + r4DY*r4DirY, 0), r4Length)
    movss xmm0, r4DX
    mulss xmm0, [xdi].PINSHAPE.r4DirX
    movss xmm1, r4DY
    mulss xmm1, [xdi].PINSHAPE.r4DirY
    addss xmm0, xmm1
    maxss xmm0, $CReal4(0.0)
    minss xmm0, [xdi].PINSHAPE.r4Length
    movss r4Along, xmm0
    .if [xdi].PINSHAPE.dKind == SHAPE_GATE && [xsi].bEntered == FALSE
      ;The gate closes when the ball is completely on its upper side
      ;If r4DY*r4DirX - r4DX*r4DirY > r4Radius + r4BallR + 0.02
      movss xmm0, [xdi].PINSHAPE.r4Radius
      addss xmm0, r4BallR
      addss xmm0, $CReal4(0.02)
      movss xmm1, r4DY
      mulss xmm1, [xdi].PINSHAPE.r4DirX
      movss xmm2, r4DX
      mulss xmm2, [xdi].PINSHAPE.r4DirY
      subss xmm1, xmm2
      comiss xmm0, xmm1
      .if CARRY?
        mov [xsi].bEntered, TRUE
        OCall xsi.AddEvent, EVENT_ENTER, 0, r4Dist
      .endif
    .else
      ;r4DX = r4DX - r4Along*r4DirX
      movss xmm0, r4DX
      movss xmm1, r4Along
      mulss xmm1, [xdi].PINSHAPE.r4DirX
      subss xmm0, xmm1
      movss r4DX, xmm0
      ;r4DY = r4DY - r4Along*r4DirY
      movss xmm0, r4DY
      movss xmm1, r4Along
      mulss xmm1, [xdi].PINSHAPE.r4DirY
      subss xmm0, xmm1
      movss r4DY, xmm0
      ;r4Dist = r4DX*r4DX + r4DY*r4DY
      movss xmm0, r4DX
      mulss xmm0, r4DX
      movss xmm1, r4DY
      mulss xmm1, r4DY
      addss xmm0, xmm1
      movss r4Dist, xmm0
      ;r4Reach = r4Radius + r4BallR
      movss xmm0, [xdi].PINSHAPE.r4Radius
      addss xmm0, r4BallR
      movss r4Reach, xmm0
      ;If r4Dist < r4Reach*r4Reach
      movss xmm0, r4Dist
      movss xmm1, r4Reach
      mulss xmm1, r4Reach
      comiss xmm0, xmm1
      .if CARRY?
        ;r4Dist = max(sqrt(r4Dist), r4MtTiny)
        movss xmm0, r4Dist
        sqrtss xmm0, xmm0
        maxss xmm0, r4MtTiny
        movss r4Dist, xmm0
        ;r4Nx = r4DX/r4Dist
        movss xmm0, r4DX
        divss xmm0, r4Dist
        movss [xsi].r4Nx, xmm0
        ;r4Ny = r4DY/r4Dist
        movss xmm0, r4DY
        divss xmm0, r4Dist
        movss [xsi].r4Ny, xmm0
        ;r4Deep = r4Reach - r4Dist
        movss xmm0, r4Reach
        subss xmm0, r4Dist
        movss [xsi].r4Deep, xmm0
        .if [xdi].PINSHAPE.dKind == SHAPE_FLAP
          ;It stops only balls that come from the right side
          ;If r4VX < 0
          movss xmm0, [xsi].r4VX
          comiss xmm0, $CReal4(0.0)
          .if CARRY?
            ;If r4DX > 0
            movss xmm0, $CReal4(0.0)
            comiss xmm0, r4DX
            .if CARRY?
              ;If r4Deep < 0.1
              movss xmm0, [xsi].r4Deep
              comiss xmm0, $CReal4(0.1)
              .if CARRY?
            OCall xsi.Contact, SHAPE_FLAP, 0
              .endif
            .endif
          .endif
        .else
          mov ecx, [xdi].PINSHAPE.dNumber
          .if [xdi].PINSHAPE.dKind != SHAPE_CARGO || [xsi].bDown[4*xcx] == FALSE
            OCall xsi.Contact, [xdi].PINSHAPE.dKind, [xdi].PINSHAPE.dNumber
          .endif
        .endif
      .endif
    .endif
    add xdi, sizeof PINSHAPE
    dec ebx
  .endw

  ;Arc at the upper end: the ball is inside
  ;If r4Y > r4ArcY
  movss xmm0, r4ArcY
  comiss xmm0, [xsi].r4Y
  .if CARRY?
    ;r4DX = r4X - r4ArcX
    movss xmm0, [xsi].r4X
    subss xmm0, r4ArcX
    movss r4DX, xmm0
    ;r4DY = r4Y - r4ArcY
    movss xmm0, [xsi].r4Y
    subss xmm0, r4ArcY
    movss r4DY, xmm0
    ;r4Dist = sqrt(r4DX*r4DX + r4DY*r4DY)
    movss xmm0, r4DX
    mulss xmm0, r4DX
    movss xmm1, r4DY
    mulss xmm1, r4DY
    addss xmm0, xmm1
    sqrtss xmm0, xmm0
    movss r4Dist, xmm0
    ;r4Deep = r4Dist + r4BallR - r4ArcR
    movss xmm0, r4Dist
    addss xmm0, r4BallR
    subss xmm0, r4ArcR
    movss [xsi].r4Deep, xmm0
    ;If r4Deep > 0
    movss xmm0, $CReal4(0.0)
    comiss xmm0, [xsi].r4Deep
    .if CARRY?
      ;r4Nx = -r4DX/r4Dist
      movss xmm0, r4DX
      xorps xmm0, OWORD ptr Mt16Sign
      divss xmm0, r4Dist
      movss [xsi].r4Nx, xmm0
      ;r4Ny = -r4DY/r4Dist
      movss xmm0, r4DY
      xorps xmm0, OWORD ptr Mt16Sign
      divss xmm0, r4Dist
      movss [xsi].r4Ny, xmm0
      OCall xsi.Contact, SHAPE_ARC, 0
    .endif
  .endif

  .if [xsi].bEntered == FALSE
    ;The plunger is the floor of the launch lane
    ;r4Deep = r4PlungerTip - r4PlungerWay*r4Pull + r4BallR - r4Y
    movss xmm0, r4PlungerTip
    movss xmm1, r4PlungerWay
    mulss xmm1, [xsi].r4Pull
    subss xmm0, xmm1
    addss xmm0, r4BallR
    subss xmm0, [xsi].r4Y
    movss [xsi].r4Deep, xmm0
    ;If r4Deep > 0
    movss xmm0, $CReal4(0.0)
    comiss xmm0, [xsi].r4Deep
    .if CARRY?
      m2z [xsi].r4Nx
      m2m [xsi].r4Ny, r4MtOne, eax
      OCall xsi.Contact, SHAPE_PLUNGER, 0
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinTable.Eject
; Purpose:    Throw the ball out of the dock.
; Arguments:  Arg1: Speed to the right.
;             Arg2: Speed away from the player.
; Return:     Nothing.

Method PinTable.Eject, uses xsi, r4SpeedX:REAL4, r4SpeedY:REAL4
  SetObject xsi
  .if [xsi].dMode == MODE_DOCK
    mov [xsi].dMode, MODE_EJECT
    m2m [xsi].r4EjectX, r4SpeedX, eax
    m2m [xsi].r4EjectY, r4SpeedY, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinTable.FollowRamp
; Purpose:    Move the ball along a ramp and its wire rail.
; Arguments:  None.
; Return:     Nothing.

Method PinTable.FollowRamp, uses xbx xdi xsi
  local r4Push:REAL4, r4Drag:REAL4, r4Part:REAL4, r4NX:REAL4, r4NY:REAL4

  SetObject xsi
  imul eax, [xsi].dMode, PATH_POINTS                    ;MODE_RAMPL = 1
  add eax, [xsi].dWay
  sub eax, PATH_POINTS
  imul eax, eax, sizeof PINPATH
  lea xdi, PinPaths
  add xdi, xax

  ;Along the ramp: weight of the ball, less speed on the wires
  m2m r4Drag, r4PtRampDrag, eax
  .if [xsi].dWay >= PATH_TOP
    m2m r4Drag, r4PtWireDrag, eax
  .endif
  ;r4WaySpeed = (r4WaySpeed - (r4PtSlope*r4DirY + r4PtGravity*r4DirZ)*r4PtStep)*(1 - r4Drag*r4PtStep)
  movss xmm0, [xsi].r4WaySpeed
  movss xmm1, r4PtSlope
  mulss xmm1, [xdi].PINPATH.r4DirY
  movss xmm2, r4PtGravity
  mulss xmm2, [xdi].PINPATH.r4DirZ
  addss xmm1, xmm2
  mulss xmm1, r4PtStep
  subss xmm0, xmm1
  movss xmm1, $CReal4(1.0)
  movss xmm2, r4Drag
  mulss xmm2, r4PtStep
  subss xmm1, xmm2
  mulss xmm0, xmm1
  movss [xsi].r4WaySpeed, xmm0
  ;r4Way = r4Way + r4WaySpeed*r4PtStep
  movss xmm0, [xsi].r4WaySpeed
  mulss xmm0, r4PtStep
  addss xmm0, [xsi].r4Way
  movss [xsi].r4Way, xmm0

  ;Beside the middle: slope of the table and the curve. The wires pull it back
  ;r4Push = -r4PtSlope*r4SideY - r4Bend*r4WaySpeed*r4WaySpeed
  movss xmm0, r4PtSlope
  xorps xmm0, OWORD ptr Mt16Sign
  mulss xmm0, [xdi].PINPATH.r4SideY
  movss xmm1, [xdi].PINPATH.r4Bend
  mulss xmm1, [xsi].r4WaySpeed
  mulss xmm1, [xsi].r4WaySpeed
  subss xmm0, xmm1
  movss r4Push, xmm0
  .if [xsi].dWay >= PATH_WIRE
    ;r4Push = r4Push - 600*r4Side - 12*r4SideSpeed
    movss xmm0, r4Push
    movss xmm1, $CReal4(600.0)
    mulss xmm1, [xsi].r4Side
    subss xmm0, xmm1
    movss xmm1, $CReal4(12.0)
    mulss xmm1, [xsi].r4SideSpeed
    subss xmm0, xmm1
    movss r4Push, xmm0
  .endif
  ;r4SideSpeed = r4SideSpeed + r4Push*r4PtStep
  movss xmm0, r4Push
  mulss xmm0, r4PtStep
  addss xmm0, [xsi].r4SideSpeed
  movss [xsi].r4SideSpeed, xmm0
  ;r4Side = r4Side + r4SideSpeed*r4PtStep
  movss xmm0, [xsi].r4SideSpeed
  mulss xmm0, r4PtStep
  addss xmm0, [xsi].r4Side
  movss [xsi].r4Side, xmm0
  ;If abs(r4Side) > r4Room
  movss xmm0, [xdi].PINPATH.r4Room
  movss xmm1, [xsi].r4Side
  andps xmm1, OWORD ptr Mt16Abs
  comiss xmm0, xmm1
  .if CARRY?
    ;If r4Side*r4SideSpeed > 0
    movss xmm0, $CReal4(0.0)
    movss xmm1, [xsi].r4Side
    mulss xmm1, [xsi].r4SideSpeed
    comiss xmm0, xmm1
    .if CARRY?
      ;If abs(r4SideSpeed) > 2
      movss xmm0, $CReal4(2.0)
      movss xmm1, [xsi].r4SideSpeed
      andps xmm1, OWORD ptr Mt16Abs
      comiss xmm0, xmm1
      .if CARRY?
        .if [xsi].dWay < PATH_WIRE
          ;r4Push = abs(r4SideSpeed)
          movss xmm0, [xsi].r4SideSpeed
          andps xmm0, OWORD ptr Mt16Abs
          movss r4Push, xmm0
          OCall xsi.AddEvent, EVENT_HIT, SHAPE_RUBBER, r4Push
        .endif
      .endif
      ;r4SideSpeed = r4SideSpeed*-0.35
      movss xmm0, [xsi].r4SideSpeed
      mulss xmm0, $CReal4(-0.35)
      movss [xsi].r4SideSpeed, xmm0
    .endif
    ;r4Side = max(min(r4Side, r4Room), -r4Room)
    movss xmm0, [xsi].r4Side
    minss xmm0, [xdi].PINPATH.r4Room
    movss xmm1, [xdi].PINPATH.r4Room
    xorps xmm1, OWORD ptr Mt16Sign
    maxss xmm0, xmm1
    movss [xsi].r4Side, xmm0
  .endif

  ;Next or last point
  .if [xsi].dWay < PATH_POINTS - 2
    ;If r4Way > [xdi + sizeof(PINPATH)].PINPATH.r4Far
    movss xmm0, [xdi + sizeof(PINPATH)].PINPATH.r4Far
    comiss xmm0, [xsi].r4Way
    .if CARRY?
      inc [xsi].dWay
      add xdi, sizeof PINPATH
    .endif
  .endif
  .if [xsi].dWay != 0
    ;If r4Way < r4Far
    movss xmm0, [xsi].r4Way
    comiss xmm0, [xdi].PINPATH.r4Far
    .if CARRY?
      dec [xsi].dWay
      sub xdi, sizeof PINPATH
    .endif
  .endif
  .if [xsi].dWay >= PATH_TOP && [xsi].bTop == FALSE
    mov [xsi].bTop, TRUE
    mov ebx, [xsi].dMode
    dec ebx
    OCall xsi.AddEvent, EVENT_RAMPTOP, ebx, [xsi].r4WaySpeed
  .endif

  ;Place on the table
  ;r4Part = (r4Way - r4Far)/([xdi + sizeof(PINPATH)].PINPATH.r4Far - r4Far)
  movss xmm0, [xsi].r4Way
  subss xmm0, [xdi].PINPATH.r4Far
  movss xmm1, [xdi + sizeof(PINPATH)].PINPATH.r4Far
  subss xmm1, [xdi].PINPATH.r4Far
  divss xmm0, xmm1
  movss r4Part, xmm0
  ;r4NX = r4SideX + ([xdi + sizeof(PINPATH)].PINPATH.r4SideX - r4SideX)*r4Part
  movss xmm0, [xdi + sizeof(PINPATH)].PINPATH.r4SideX
  subss xmm0, [xdi].PINPATH.r4SideX
  mulss xmm0, r4Part
  addss xmm0, [xdi].PINPATH.r4SideX
  movss r4NX, xmm0
  ;r4NY = r4SideY + ([xdi + sizeof(PINPATH)].PINPATH.r4SideY - r4SideY)*r4Part
  movss xmm0, [xdi + sizeof(PINPATH)].PINPATH.r4SideY
  subss xmm0, [xdi].PINPATH.r4SideY
  mulss xmm0, r4Part
  addss xmm0, [xdi].PINPATH.r4SideY
  movss r4NY, xmm0
  ;r4X = r4X + ([xdi + sizeof(PINPATH)].PINPATH.r4X - r4X)*r4Part + r4NX*r4Side
  movss xmm0, [xdi + sizeof(PINPATH)].PINPATH.r4X
  subss xmm0, [xdi].PINPATH.r4X
  mulss xmm0, r4Part
  addss xmm0, [xdi].PINPATH.r4X
  movss xmm1, r4NX
  mulss xmm1, [xsi].r4Side
  addss xmm0, xmm1
  movss [xsi].r4X, xmm0
  ;r4Y = r4Y + ([xdi + sizeof(PINPATH)].PINPATH.r4Y - r4Y)*r4Part + r4NY*r4Side
  movss xmm0, [xdi + sizeof(PINPATH)].PINPATH.r4Y
  subss xmm0, [xdi].PINPATH.r4Y
  mulss xmm0, r4Part
  addss xmm0, [xdi].PINPATH.r4Y
  movss xmm1, r4NY
  mulss xmm1, [xsi].r4Side
  addss xmm0, xmm1
  movss [xsi].r4Y, xmm0
  ;r4Z = r4Z + ([xdi + sizeof(PINPATH)].PINPATH.r4Z - r4Z)*r4Part + r4BallR
  movss xmm0, [xdi + sizeof(PINPATH)].PINPATH.r4Z
  subss xmm0, [xdi].PINPATH.r4Z
  mulss xmm0, r4Part
  addss xmm0, [xdi].PINPATH.r4Z
  addss xmm0, r4BallR
  movss [xsi].r4Z, xmm0
  ;r4VX = r4DirX*r4WaySpeed + r4NX*r4SideSpeed
  movss xmm0, [xdi].PINPATH.r4DirX
  mulss xmm0, [xsi].r4WaySpeed
  movss xmm1, r4NX
  mulss xmm1, [xsi].r4SideSpeed
  addss xmm0, xmm1
  movss [xsi].r4VX, xmm0
  ;r4VY = r4DirY*r4WaySpeed + r4NY*r4SideSpeed
  movss xmm0, [xdi].PINPATH.r4DirY
  mulss xmm0, [xsi].r4WaySpeed
  movss xmm1, r4NY
  mulss xmm1, [xsi].r4SideSpeed
  addss xmm0, xmm1
  movss [xsi].r4VY, xmm0
  ;r4VZ = r4DirZ*r4WaySpeed
  movss xmm0, [xdi].PINPATH.r4DirZ
  mulss xmm0, [xsi].r4WaySpeed
  movss [xsi].r4VZ, xmm0

  ;Both ends
  ;If r4Way < 0
  movss xmm0, [xsi].r4Way
  comiss xmm0, $CReal4(0.0)
  .if CARRY?
    mov [xsi].dMode, MODE_TABLE
    m2m [xsi].r4Z, r4BallR, eax
    m2z [xsi].r4VZ
  .endif
  .if [xsi].dWay >= PATH_POINTS - 2
    ;If r4Part > 1
    movss xmm0, $CReal4(1.0)
    comiss xmm0, r4Part
    .if CARRY?
      mov [xsi].dMode, MODE_TABLE                       ;it falls down
      m2z [xsi].r4Spin
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinTable.MoveFlippers
; Purpose:    Turn the flippers.
; Arguments:  None.
; Return:     Nothing.

Method PinTable.MoveFlippers, uses xbx xsi
  local r4Sin:REAL4, r4Cos:REAL4

  SetObject xsi
  xor ebx, ebx
  .while ebx < 2
    .if [xsi].bFlipKey[4*xbx] != FALSE
      ;r4FlipSpeed[4*xbx] = min(r4FlipSpeed[4*xbx] + r4PtFlipUp*r4PtStep, r4PtFlipUpMax)
      movss xmm0, r4PtFlipUp
      mulss xmm0, r4PtStep
      addss xmm0, [xsi].r4FlipSpeed[4*xbx]
      minss xmm0, r4PtFlipUpMax
      movss [xsi].r4FlipSpeed[4*xbx], xmm0
    .else
      ;r4FlipSpeed[4*xbx] = max(r4FlipSpeed[4*xbx] - r4PtFlipDown*r4PtStep, -r4PtFlipDownMax)
      movss xmm0, [xsi].r4FlipSpeed[4*xbx]
      movss xmm1, r4PtFlipDown
      mulss xmm1, r4PtStep
      subss xmm0, xmm1
      movss xmm1, r4PtFlipDownMax
      xorps xmm1, OWORD ptr Mt16Sign
      maxss xmm0, xmm1
      movss [xsi].r4FlipSpeed[4*xbx], xmm0
    .endif
    ;r4Flip[4*xbx] = r4Flip[4*xbx] + r4FlipSpeed[4*xbx]*r4PtStep
    movss xmm0, [xsi].r4FlipSpeed[4*xbx]
    mulss xmm0, r4PtStep
    addss xmm0, [xsi].r4Flip[4*xbx]
    movss [xsi].r4Flip[4*xbx], xmm0
    comiss xmm0, r4FlipUp
    .if !CARRY?
      m2m [xsi].r4Flip[4*xbx], r4FlipUp, eax
      m2z [xsi].r4FlipSpeed[4*xbx]
    .endif
    movss xmm0, [xsi].r4Flip[4*xbx]
    comiss xmm0, r4FlipRest
    .if CARRY? || ZERO?
      ;If r4FlipSpeed[4*xbx] < -3
      movss xmm0, [xsi].r4FlipSpeed[4*xbx]
      comiss xmm0, $CReal4(-3.0)
      .if CARRY?
        OCall xsi.AddEvent, EVENT_FLIPBACK, ebx, r4MtOne
      .endif
      m2m [xsi].r4Flip[4*xbx], r4FlipRest, eax
      m2z [xsi].r4FlipSpeed[4*xbx]
    .endif
    SinCos [xsi].r4Flip[4*xbx], r4Sin, r4Cos
    .if ebx != 0                                        ;The right flipper is the mirror image
      ;r4Cos = -r4Cos
      movss xmm0, r4Cos
      xorps xmm0, OWORD ptr Mt16Sign
      movss r4Cos, xmm0
    .endif
    m2m [xsi].r4FlipCos[4*xbx], r4Cos, eax
    m2m [xsi].r4FlipSin[4*xbx], r4Sin, eax
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinTable.MoveHeight
; Purpose:    A ball above the table falls down.
; Arguments:  None.
; Return:     Nothing.

Method PinTable.MoveHeight, uses xsi
  local r4Hit:REAL4

  SetObject xsi
  ;If r4Z <= r4BallR
  movss xmm0, r4BallR
  comiss xmm0, [xsi].r4Z
  .if !CARRY?
    .if [xsi].r4VZ == 0
      ExitMethod
    .endif
  .endif
  ;r4VZ = r4VZ - r4PtFall*r4PtStep
  movss xmm0, [xsi].r4VZ
  movss xmm1, r4PtFall
  mulss xmm1, r4PtStep
  subss xmm0, xmm1
  movss [xsi].r4VZ, xmm0
  ;r4Z = r4Z + r4VZ*r4PtStep
  movss xmm0, [xsi].r4VZ
  mulss xmm0, r4PtStep
  addss xmm0, [xsi].r4Z
  movss [xsi].r4Z, xmm0
  ;If r4Z <= r4BallR
  movss xmm0, r4BallR
  comiss xmm0, [xsi].r4Z
  .if !CARRY?
    m2m [xsi].r4Z, r4BallR, eax
    ;r4Hit = -r4VZ
    movss xmm0, [xsi].r4VZ
    xorps xmm0, OWORD ptr Mt16Sign
    movss r4Hit, xmm0
    ;If r4Hit > 1.5
    movss xmm0, $CReal4(1.5)
    comiss xmm0, r4Hit
    .if CARRY?
      OCall xsi.AddEvent, EVENT_LAND, 0, r4Hit
    .endif
    ;It jumps a little
    m2z [xsi].r4VZ
    ;If r4Hit > 5
    movss xmm0, $CReal4(5.0)
    comiss xmm0, r4Hit
    .if CARRY?
      ;r4VZ = 0.25*r4Hit
      movss xmm0, $CReal4(0.25)
      mulss xmm0, r4Hit
      movss [xsi].r4VZ, xmm0
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinTable.HitFlippers
; Purpose:    Collisions with the flippers. Their speed at the place of the contact moves the ball.
; Arguments:  None.
; Return:     Nothing.

Method PinTable.HitFlippers, uses xbx xdi xsi
  local r4PX:REAL4, r4PY:REAL4, r4Along:REAL4, r4Side:REAL4, r4DX:REAL4, r4DY:REAL4, r4Dist:REAL4, r4Thick:REAL4, r4Turn:REAL4

  SetObject xsi
  xor ebx, ebx
  lea xdi, FlipPlaces
  .while ebx < 2
    ;r4PX = r4X - REAL4 ptr [xdi]
    movss xmm0, [xsi].r4X
    subss xmm0, REAL4 ptr [xdi]
    movss r4PX, xmm0
    ;r4PY = r4Y - REAL4 ptr [xdi + 4]
    movss xmm0, [xsi].r4Y
    subss xmm0, REAL4 ptr [xdi + 4]
    movss r4PY, xmm0
    ;Coordinates along the flipper and beside it
    ;r4Along = r4PX*r4FlipCos[4*xbx] + r4PY*r4FlipSin[4*xbx]
    movss xmm0, r4PX
    mulss xmm0, [xsi].r4FlipCos[4*xbx]
    movss xmm1, r4PY
    mulss xmm1, [xsi].r4FlipSin[4*xbx]
    addss xmm0, xmm1
    movss r4Along, xmm0
    ;r4Side = abs(r4PX*r4FlipSin[4*xbx] - r4PY*r4FlipCos[4*xbx])
    movss xmm0, r4PX
    mulss xmm0, [xsi].r4FlipSin[4*xbx]
    movss xmm1, r4PY
    mulss xmm1, [xsi].r4FlipCos[4*xbx]
    subss xmm0, xmm1
    andps xmm0, OWORD ptr Mt16Abs
    movss r4Side, xmm0
    ;Nearest circle of the flipper. 0 = axis, 1 = tip
    ;r4Along = min(max((r4Along + r4Side*r4FlipTan)/r4FlipLen, 0), 1)
    movss xmm0, r4Side
    mulss xmm0, r4FlipTan
    addss xmm0, r4Along
    divss xmm0, r4FlipLen
    maxss xmm0, $CReal4(0.0)
    minss xmm0, $CReal4(1.0)
    movss r4Along, xmm0
    ;r4Thick = r4FlipR0 + (r4FlipR1 - r4FlipR0)*r4Along
    movss xmm0, r4FlipR1
    subss xmm0, r4FlipR0
    mulss xmm0, r4Along
    addss xmm0, r4FlipR0
    movss r4Thick, xmm0
    ;r4DX = r4PX - r4Along*r4FlipLen*r4FlipCos[4*xbx]
    movss xmm0, r4PX
    movss xmm1, r4Along
    mulss xmm1, r4FlipLen
    mulss xmm1, [xsi].r4FlipCos[4*xbx]
    subss xmm0, xmm1
    movss r4DX, xmm0
    ;r4DY = r4PY - r4Along*r4FlipLen*r4FlipSin[4*xbx]
    movss xmm0, r4PY
    movss xmm1, r4Along
    mulss xmm1, r4FlipLen
    mulss xmm1, [xsi].r4FlipSin[4*xbx]
    subss xmm0, xmm1
    movss r4DY, xmm0
    ;r4Dist = max(sqrt(r4DX*r4DX + r4DY*r4DY), r4MtTiny)
    movss xmm0, r4DX
    mulss xmm0, r4DX
    movss xmm1, r4DY
    mulss xmm1, r4DY
    addss xmm0, xmm1
    sqrtss xmm0, xmm0
    maxss xmm0, r4MtTiny
    movss r4Dist, xmm0
    ;If r4Dist < r4Thick + r4BallR
    movss xmm0, r4Dist
    movss xmm1, r4Thick
    addss xmm1, r4BallR
    comiss xmm0, xmm1
    .if CARRY?
      ;r4Nx = r4DX/r4Dist
      movss xmm0, r4DX
      divss xmm0, r4Dist
      movss [xsi].r4Nx, xmm0
      ;r4Ny = r4DY/r4Dist
      movss xmm0, r4DY
      divss xmm0, r4Dist
      movss [xsi].r4Ny, xmm0
      ;r4Deep = r4Thick + r4BallR - r4Dist
      movss xmm0, r4Thick
      addss xmm0, r4BallR
      subss xmm0, r4Dist
      movss [xsi].r4Deep, xmm0
      movss xmm0, [xsi].r4FlipSpeed[4*xbx]
      movss r4Turn, xmm0
      .if ebx != 0
        ;r4Turn = -r4Turn
        movss xmm0, r4Turn
        xorps xmm0, OWORD ptr Mt16Sign
        movss r4Turn, xmm0
      .endif
      ;Speed of the surface: turn x distance from the axis
      ;r4WallX = -r4Turn*(r4PY - r4Ny*r4BallR)
      movss xmm0, r4PY
      movss xmm1, [xsi].r4Ny
      mulss xmm1, r4BallR
      subss xmm0, xmm1
      movss xmm1, r4Turn
      xorps xmm1, OWORD ptr Mt16Sign
      mulss xmm0, xmm1
      movss [xsi].r4WallX, xmm0
      ;r4WallY = r4Turn*(r4PX - r4Nx*r4BallR)
      movss xmm0, r4PX
      movss xmm1, [xsi].r4Nx
      mulss xmm1, r4BallR
      subss xmm0, xmm1
      mulss xmm0, r4Turn
      movss [xsi].r4WallY, xmm0
      OCall xsi.Contact, SHAPE_FLIPPER, ebx
    .endif
    add xdi, 8                                          ;Place of the next flipper
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinTable.Init
; Purpose:    Initialize the object.
; Arguments:  Arg1: -> Owner.
; Return:     Nothing.

Method PinTable.Init, uses xsi, pOwner:POINTER
  SetObject xsi
  ACall xsi.Init, pOwner
  m2m [xsi].r4Flip[0], r4FlipRest, eax
  m2m [xsi].r4Flip[4], r4FlipRest, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinTable.Launch
; Purpose:    Let the plunger go.
; Arguments:  None.
; Return:     Nothing.

Method PinTable.Launch, uses xsi
  local r4Speed:REAL4

  SetObject xsi
  mov [xsi].bPull, FALSE
  .if [xsi].bBall != FALSE && [xsi].bEntered == FALSE
    ;Only if the ball lies on the plunger
    ;If r4Y < r4PlungerTip - r4PlungerWay*r4Pull + r4BallR + 0.08
    movss xmm0, [xsi].r4Y
    movss xmm1, r4PlungerTip
    movss xmm2, r4PlungerWay
    mulss xmm2, [xsi].r4Pull
    subss xmm1, xmm2
    addss xmm1, r4BallR
    addss xmm1, $CReal4(0.08)
    comiss xmm0, xmm1
    .if CARRY?
      ;r4Speed = r4PtLaunchMin + r4PtLaunchPull*r4Pull
      movss xmm0, r4PtLaunchPull
      mulss xmm0, [xsi].r4Pull
      addss xmm0, r4PtLaunchMin
      movss r4Speed, xmm0
      m2m [xsi].r4VY, r4Speed, eax
      OCall xsi.AddEvent, EVENT_LAUNCH, 0, r4Speed
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinTable.Nudge
; Purpose:    Push the table.
; Arguments:  Arg1: Speed to the right.
;             Arg2: Speed away from the player.
; Return:     Nothing.

Method PinTable.Nudge, uses xsi, r4PushX:REAL4, r4PushY:REAL4
  SetObject xsi
  .if [xsi].bBall != FALSE && [xsi].bEntered != FALSE && [xsi].dMode == MODE_TABLE
    ;r4VX = r4VX + r4PushX
    movss xmm0, [xsi].r4VX
    addss xmm0, r4PushX
    movss [xsi].r4VX, xmm0
    ;r4VY = r4VY + r4PushY
    movss xmm0, [xsi].r4VY
    addss xmm0, r4PushY
    movss [xsi].r4VY, xmm0
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinTable.PutBall
; Purpose:    Lay a ball on the plunger.
; Arguments:  None.
; Return:     Nothing.

Method PinTable.PutBall, uses xsi
  SetObject xsi
  mov [xsi].bBall, TRUE
  mov [xsi].bEntered, FALSE
  m2m [xsi].r4X, r4PlungerX, eax
  ;r4Y = r4PlungerTip + r4BallR + 0.4  (it falls down the rest)
  movss xmm0, r4PlungerTip
  addss xmm0, r4BallR
  addss xmm0, $CReal4(0.4)
  movss [xsi].r4Y, xmm0
  m2z [xsi].r4VX
  m2z [xsi].r4VY
  m2z [xsi].r4Spin
  mov [xsi].dMode, MODE_TABLE
  m2m [xsi].r4Z, r4BallR, eax
  m2z [xsi].r4VZ
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinTable.Step
; Purpose:    Move everything by 0.5 ms.
; Arguments:  None.
; Return:     Nothing.

Method PinTable.Step, uses xbx xsi
  local r4Speed:REAL4, r4Factor:REAL4, r4Old:REAL4

  SetObject xsi
  OCall xsi.MoveFlippers
  .if [xsi].bPull != FALSE
    ;r4Pull = min(r4Pull + r4PtPull*r4PtStep, 1)
    movss xmm0, r4PtPull
    mulss xmm0, r4PtStep
    addss xmm0, [xsi].r4Pull
    minss xmm0, $CReal4(1.0)
    movss [xsi].r4Pull, xmm0
  .else
    ;r4Pull = max(r4Pull - 25*r4PtStep, 0)  (back within 1/25 s)
    movss xmm0, [xsi].r4Pull
    movss xmm1, $CReal4(25.0)
    mulss xmm1, r4PtStep
    subss xmm0, xmm1
    maxss xmm0, $CReal4(0.0)
    movss [xsi].r4Pull, xmm0
  .endif
  xor ebx, ebx
  .while ebx < 5
    CountDown [xsi].r4KickWait[4*xbx], r4PtStep
    inc ebx
  .endw

  ;The containers drop within 1/12 s and come up within 1/3 s
  xor ebx, ebx
  .while ebx < 3
    .if [xsi].bDown[4*xbx] != FALSE
      ;r4Down[4*xbx] = min(r4Down[4*xbx] + 12*r4PtStep, 1)
      movss xmm0, $CReal4(12.0)
      mulss xmm0, r4PtStep
      addss xmm0, [xsi].r4Down[4*xbx]
      minss xmm0, $CReal4(1.0)
      movss [xsi].r4Down[4*xbx], xmm0
    .else
      ;r4Down[4*xbx] = max(r4Down[4*xbx] - 3*r4PtStep, 0)
      movss xmm0, [xsi].r4Down[4*xbx]
      movss xmm1, $CReal4(3.0)
      mulss xmm1, r4PtStep
      subss xmm0, xmm1
      maxss xmm0, $CReal4(0.0)
      movss [xsi].r4Down[4*xbx], xmm0
    .endif
    inc ebx
  .endw
  CountDown [xsi].r4DockWait, r4PtStep

  .if [xsi].bBall == FALSE
    ExitMethod
  .endif
  mov eax, [xsi].dMode
  .if eax == MODE_RAMPL || eax == MODE_RAMPR
    OCall xsi.FollowRamp
  .elseif eax == MODE_DOCK
    ;It rolls to the middle of the hole and sinks
    ;r4Factor = 30*r4PtStep
    movss xmm0, $CReal4(30.0)
    mulss xmm0, r4PtStep
    movss r4Factor, xmm0
    ;r4X = r4X + (r4DockX - r4X)*r4Factor
    movss xmm0, r4DockX
    subss xmm0, [xsi].r4X
    mulss xmm0, r4Factor
    addss xmm0, [xsi].r4X
    movss [xsi].r4X, xmm0
    ;r4Y = r4Y + (r4DockY - r4Y)*r4Factor
    movss xmm0, r4DockY
    subss xmm0, [xsi].r4Y
    mulss xmm0, r4Factor
    addss xmm0, [xsi].r4Y
    movss [xsi].r4Y, xmm0
    ;r4Z = max(r4Z - 4*r4PtStep, -0.24)
    movss xmm0, [xsi].r4Z
    movss xmm1, $CReal4(4.0)
    mulss xmm1, r4PtStep
    subss xmm0, xmm1
    maxss xmm0, $CReal4(-0.24)
    movss [xsi].r4Z, xmm0
  .elseif eax == MODE_EJECT
    ;r4Z = r4Z + 8*r4PtStep
    movss xmm0, $CReal4(8.0)
    mulss xmm0, r4PtStep
    addss xmm0, [xsi].r4Z
    movss [xsi].r4Z, xmm0
    ;If r4Z >= r4BallR
    movss xmm0, [xsi].r4Z
    comiss xmm0, r4BallR
    .if !CARRY?
      m2m [xsi].r4Z, r4BallR, eax
      mov [xsi].dMode, MODE_TABLE
      m2m [xsi].r4VX, [xsi].r4EjectX, eax
      m2m [xsi].r4VY, [xsi].r4EjectY, eax
      m2m [xsi].r4DockWait, $CReal4(0.6), eax
    .endif
  .else
    ;r4Factor = 1 - r4PtDrag*r4PtStep
    movss xmm0, $CReal4(1.0)
    movss xmm1, r4PtDrag
    mulss xmm1, r4PtStep
    subss xmm0, xmm1
    movss r4Factor, xmm0
    ;r4VX = r4VX*r4Factor
    movss xmm0, [xsi].r4VX
    mulss xmm0, r4Factor
    movss [xsi].r4VX, xmm0
    ;r4VY = (r4VY - r4PtSlope*r4PtStep)*r4Factor
    movss xmm0, [xsi].r4VY
    movss xmm1, r4PtSlope
    mulss xmm1, r4PtStep
    subss xmm0, xmm1
    mulss xmm0, r4Factor
    movss [xsi].r4VY, xmm0
    ;r4Spin = r4Spin*(1 - 0.6*r4PtStep)
    movss xmm0, $CReal4(1.0)
    movss xmm1, $CReal4(0.6)
    mulss xmm1, r4PtStep
    subss xmm0, xmm1
    mulss xmm0, [xsi].r4Spin
    movss [xsi].r4Spin, xmm0
    ;r4Speed = sqrt(r4VX*r4VX + r4VY*r4VY)
    movss xmm0, [xsi].r4VX
    mulss xmm0, [xsi].r4VX
    movss xmm1, [xsi].r4VY
    mulss xmm1, [xsi].r4VY
    addss xmm0, xmm1
    sqrtss xmm0, xmm0
    movss r4Speed, xmm0
    ;If r4Speed > r4PtFastest
    movss xmm0, r4PtFastest
    comiss xmm0, r4Speed
    .if CARRY?
      ;r4Factor = r4PtFastest/r4Speed
      movss xmm0, r4PtFastest
      divss xmm0, r4Speed
      movss r4Factor, xmm0
      ;r4VX = r4VX*r4Factor
      movss xmm0, [xsi].r4VX
      mulss xmm0, r4Factor
      movss [xsi].r4VX, xmm0
      ;r4VY = r4VY*r4Factor
      movss xmm0, [xsi].r4VY
      mulss xmm0, r4Factor
      movss [xsi].r4VY, xmm0
    .endif
    m2m r4Old, [xsi].r4Y, eax
    ;r4X = r4X + r4VX*r4PtStep
    movss xmm0, [xsi].r4VX
    mulss xmm0, r4PtStep
    addss xmm0, [xsi].r4X
    movss [xsi].r4X, xmm0
    ;r4Y = r4Y + r4VY*r4PtStep
    movss xmm0, [xsi].r4VY
    mulss xmm0, r4PtStep
    addss xmm0, [xsi].r4Y
    movss [xsi].r4Y, xmm0
    OCall xsi.MoveHeight
    ;If r4Z < 0.72
    movss xmm0, [xsi].r4Z
    comiss xmm0, $CReal4(0.72)
    .if CARRY?
      ;A higher ball is above the walls
      OCall xsi.HitShapes
      OCall xsi.HitFlippers
    .endif
    .if [xsi].bEntered != FALSE
      OCall xsi.Switches, r4Old
      ;Lost: below the edge of the apron
      ;If r4Y < 1.35
      movss xmm0, [xsi].r4Y
      comiss xmm0, $CReal4(1.35)
      .if CARRY?
        mov [xsi].bBall, FALSE
        OCall xsi.AddEvent, EVENT_LOST, 0, r4Speed
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinTable.Switches
; Purpose:    Entrances of the ramps, dock, airlock and the switches in the outer lanes.
; Arguments:  Arg1: r4Y one step before.
; Return:     Nothing.

Method PinTable.Switches, uses xbx xdi xsi, r4Old:REAL4
  local r4DX:REAL4, r4DY:REAL4, r4Along:REAL4, r4Beside:REAL4, r4Speed:REAL4, r4Item:REAL4

  SetObject xsi
  ;Entrances of the ramps
  ;If r4Y > 9.4
  movss xmm0, $CReal4(9.4)
  comiss xmm0, [xsi].r4Y
  .if CARRY?
    ;If r4Y < 10.5
    movss xmm0, [xsi].r4Y
    comiss xmm0, $CReal4(10.5)
    .if CARRY?
    lea xdi, PinPaths
    mov ebx, MODE_RAMPL
    .while ebx <= MODE_RAMPR
      ;r4DX = r4X - r4X
      movss xmm0, [xsi].r4X
      subss xmm0, [xdi].PINPATH.r4X
      movss r4DX, xmm0
      ;r4DY = r4Y - r4Y
      movss xmm0, [xsi].r4Y
      subss xmm0, [xdi].PINPATH.r4Y
      movss r4DY, xmm0
      ;r4Along = r4DX*r4SideY - r4DY*r4SideX  (the direction is the side, turned by 90 degrees)
      movss xmm0, r4DX
      mulss xmm0, [xdi].PINPATH.r4SideY
      movss xmm1, r4DY
      mulss xmm1, [xdi].PINPATH.r4SideX
      subss xmm0, xmm1
      movss r4Along, xmm0
      ;r4Beside = r4DX*r4SideX + r4DY*r4SideY
      movss xmm0, r4DX
      mulss xmm0, [xdi].PINPATH.r4SideX
      movss xmm1, r4DY
      mulss xmm1, [xdi].PINPATH.r4SideY
      addss xmm0, xmm1
      movss r4Beside, xmm0
      ;If r4Along > 0
      movss xmm0, $CReal4(0.0)
      comiss xmm0, r4Along
      .if CARRY?
        ;If r4Along < 0.6
        movss xmm0, r4Along
        comiss xmm0, $CReal4(0.6)
        .if CARRY?
          ;If abs(r4Beside) < 0.35
          movss xmm0, r4Beside
          andps xmm0, OWORD ptr Mt16Abs
          comiss xmm0, $CReal4(0.35)
          .if CARRY?
        ;r4Speed = r4VX*r4SideY - r4VY*r4SideX
        movss xmm0, [xsi].r4VX
        mulss xmm0, [xdi].PINPATH.r4SideY
        movss xmm1, [xsi].r4VY
        mulss xmm1, [xdi].PINPATH.r4SideX
        subss xmm0, xmm1
        movss r4Speed, xmm0
        ;If r4Speed > 0
        movss xmm0, $CReal4(0.0)
        comiss xmm0, r4Speed
        .if CARRY?
          mov [xsi].dMode, ebx
          mov [xsi].dWay, 0
          mov [xsi].bTop, FALSE
          m2m [xsi].r4Way, r4Along, eax
          m2m [xsi].r4WaySpeed, r4Speed, eax
          m2m [xsi].r4Side, r4Beside, eax
          ;r4SideSpeed = r4VX*r4SideX + r4VY*r4SideY
          movss xmm0, [xsi].r4VX
          mulss xmm0, [xdi].PINPATH.r4SideX
          movss xmm1, [xsi].r4VY
          mulss xmm1, [xdi].PINPATH.r4SideY
          addss xmm0, xmm1
          movss [xsi].r4SideSpeed, xmm0
          dec ebx
          OCall xsi.AddEvent, EVENT_RAMPIN, ebx, r4Speed
          ExitMethod
        .endif
          .endif
        .endif
      .endif
      add xdi, PATH_POINTS*sizeof PINPATH
      inc ebx
    .endw
    .endif
  .endif

  ;Spinner in the left lane, it takes a little speed. Switch in the right lane
  ;r4Item = (r4Old - r4RadarY)*(r4Y - r4RadarY)
  movss xmm0, r4Old
  subss xmm0, r4RadarY
  movss xmm1, [xsi].r4Y
  subss xmm1, r4RadarY
  mulss xmm0, xmm1
  movss r4Item, xmm0
  ;If r4Item < 0
  movss xmm0, r4Item
  comiss xmm0, $CReal4(0.0)
  .if CARRY?
    ;If r4X < 1.25
    movss xmm0, [xsi].r4X
    comiss xmm0, $CReal4(1.25)
    .if CARRY?
    ;r4Speed = abs(r4VY)
    movss xmm0, [xsi].r4VY
    andps xmm0, OWORD ptr Mt16Abs
    movss r4Speed, xmm0
    ;r4VY = r4VY*0.94
    movss xmm0, [xsi].r4VY
    mulss xmm0, $CReal4(0.94)
    movss [xsi].r4VY, xmm0
    OCall xsi.AddEvent, EVENT_RADAR, 0, r4Speed
    .endif
  .endif
  ;If r4Old < r4OrbitY
  movss xmm0, r4Old
  comiss xmm0, r4OrbitY
  .if CARRY?
    ;If r4Y >= r4OrbitY
    movss xmm0, [xsi].r4Y
    comiss xmm0, r4OrbitY
    .if !CARRY?
      ;If r4X > 7.85
      movss xmm0, $CReal4(7.85)
      comiss xmm0, [xsi].r4X
      .if CARRY?
    OCall xsi.AddEvent, EVENT_ORBIT, 0, [xsi].r4VY
      .endif
    .endif
  .endif

  ;Dock
  .if [xsi].r4DockWait == 0
    ;r4DX = r4DockX - r4X
    movss xmm0, r4DockX
    subss xmm0, [xsi].r4X
    movss r4DX, xmm0
    ;r4DY = r4DockY - r4Y
    movss xmm0, r4DockY
    subss xmm0, [xsi].r4Y
    movss r4DY, xmm0
    ;r4Item = sqrt(r4DX*r4DX + r4DY*r4DY)
    movss xmm0, r4DX
    mulss xmm0, r4DX
    movss xmm1, r4DY
    mulss xmm1, r4DY
    addss xmm0, xmm1
    sqrtss xmm0, xmm0
    movss r4Item, xmm0
    ;If r4Item < r4DockR
    movss xmm0, r4Item
    comiss xmm0, r4DockR
    .if CARRY?
      ;r4Speed = sqrt(r4VX*r4VX + r4VY*r4VY)
      movss xmm0, [xsi].r4VX
      mulss xmm0, [xsi].r4VX
      movss xmm1, [xsi].r4VY
      mulss xmm1, [xsi].r4VY
      addss xmm0, xmm1
      sqrtss xmm0, xmm0
      movss r4Speed, xmm0
      ;r4VX = r4VX + r4DX*r4PtDockPull*r4PtStep/r4DockR
      movss xmm0, r4DX
      mulss xmm0, r4PtDockPull
      mulss xmm0, r4PtStep
      divss xmm0, r4DockR
      addss xmm0, [xsi].r4VX
      movss [xsi].r4VX, xmm0
      ;r4VY = r4VY + r4DY*r4PtDockPull*r4PtStep/r4DockR
      movss xmm0, r4DY
      mulss xmm0, r4PtDockPull
      mulss xmm0, r4PtStep
      divss xmm0, r4DockR
      addss xmm0, [xsi].r4VY
      movss [xsi].r4VY, xmm0
      ;If r4Item < 0.22
      movss xmm0, r4Item
      comiss xmm0, $CReal4(0.22)
      .if CARRY?
        ;If r4Speed < r4PtDockFast
        movss xmm0, r4Speed
        comiss xmm0, r4PtDockFast
        .if CARRY?
        mov [xsi].dMode, MODE_DOCK
        m2z [xsi].r4VX
        m2z [xsi].r4VY
        OCall xsi.AddEvent, EVENT_DOCK, 0, r4Speed
        ExitMethod
        .endif
      .endif
    .endif
  .endif

  ;Airlock at the lower end of the left outer lane
  .if [xsi].bAirlock != FALSE
    ;If r4X < 0.95
    movss xmm0, [xsi].r4X
    comiss xmm0, $CReal4(0.95)
    .if CARRY?
      ;If r4Y < 3.9
      movss xmm0, [xsi].r4Y
      comiss xmm0, $CReal4(3.9)
      .if CARRY?
        ;If r4VY < 0
        movss xmm0, [xsi].r4VY
        comiss xmm0, $CReal4(0.0)
        .if CARRY?
      mov [xsi].bAirlock, FALSE
      m2z [xsi].r4VX
      m2m [xsi].r4VY, r4PtAirlock, eax
      OCall xsi.AddEvent, EVENT_AIRLOCK, 0, r4PtAirlock
        .endif
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinTable.Update
; Purpose:    Move everything by the time of a picture.
; Arguments:  Arg1: Time [s].
; Return:     Nothing.

Method PinTable.Update, uses xbx xdi xsi, r4Dt:REAL4
  local r4Steps:REAL4

  SetObject xsi
  mov [xsi].dTrail, 0
  mov [xsi].dEvents, 0
  ;r4Steps = (r4Rest + r4Dt)*r4PtRate
  movss xmm0, [xsi].r4Rest
  addss xmm0, r4Dt
  mulss xmm0, r4PtRate
  movss r4Steps, xmm0
  cvttss2si ebx, r4Steps
  cvtsi2ss xmm1, ebx
  movss xmm0, r4Steps
  subss xmm0, xmm1
  mulss xmm0, r4PtStep
  movss [xsi].r4Rest, xmm0
  .while SDWORD ptr ebx > 0
    OCall xsi.Step
    mov eax, [xsi].dTrail
    .if eax < PIN_TRAIL && [xsi].bBall != FALSE
      inc [xsi].dTrail
      imul eax, eax, sizeof PINPLACE
      lea xcx, [xsi + xax].$Obj(PinTable).Trail
      m2m [xcx].PINPLACE.r4X, [xsi].r4X, eax
      m2m [xcx].PINPLACE.r4Y, [xsi].r4Y, eax
      m2m [xcx].PINPLACE.r4Z, [xsi].r4Z, eax
    .endif
    dec ebx
  .endw
MethodEnd
