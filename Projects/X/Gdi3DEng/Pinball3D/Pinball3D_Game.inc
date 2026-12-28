; ==================================================================================================
; Title:      Pinball3D_Game.inc
; Author:     G. Friedrich
; Version:    See Pinball3D.asm
; Purpose:    Rules of the game: balls, score, lanes, lamps and sounds.
; Notes:      - Three balls. A ball that is lost within 10 seconds comes back, once per ball. The lamp
;               between the flippers shows it.
;             - The lanes I, C, E at the upper end light their lamps. The flippers move the lit lamps to
;               the side. All three: bonus, and all points count more, up to 5 times.
;             - The spinner of the radar turns longer after a fast ball, each half turn counts.
;             - The containers drop when they are hit. All three: bonus, and they come up again.
;             - The magnet of the comet holds a ball for a moment and throws it away.
;             - With several balls in play nothing happens to the game until the last one is lost.
;             - Bonus round of a Harbour Master: three balls, lost ones come back, all points count twice.
;             - An airlock throws one ball back from the outer lane on its side. The inner lane beside
;               it loads it again, I C E loads both.
;             - Missions and ranks: Pinball3D_Mission.inc.
;             - Who pushes the table too often: the flippers stop until the ball is lost.
; ==================================================================================================

PinGameID           equ   900062                        ;Used only in this application

STATE_DEMO          equ   0                             ;Nobody plays, the lamps show a pattern
STATE_LAUNCH        equ   1                             ;The ball lies on the plunger
STATE_PLAY          equ   2
STATE_WAIT          equ   3                             ;Short time between two balls
STATE_OVER          equ   4

BALLS               equ   3                             ;Per game
MULTIPLIER_MAX      equ   5

PUSH_LEFT           equ   0
PUSH_UP             equ   1
PUSH_RIGHT          equ   2

MISSION_ICE         equ   0                             ;First ice:   hit the bumpers
MISSION_CARGO       equ   1                             ;Cargo run:   drop the containers
MISSION_RADAR       equ   2                             ;Radar watch: turn the spinner
MISSION_TOW         equ   3                             ;Tow job:     drill ramp, then tug rail
MISSION_STORM       equ   4                             ;Solar storm: all arrows
MISSION_COMET       equ   5                             ;Comet catch: park two balls, then hit the comet with three
MISSIONS            equ   6
CATCH_PARK          equ   2                             ;Balls that have to be parked

RANKS               equ   6
RING_LAMPS          equ   8

ARROW_RADAR         equ   0                             ;Arrows on the table, LAMP_ARROW0 + ...
ARROW_DRILL         equ   1
ARROW_COMET         equ   2
ARROW_CARGO         equ   3
ARROW_TUG           equ   4
ARROW_ORBIT         equ   5
ARROW_DOCK          equ   6
ARROWS              equ   7

Object PinGame, PinGameID, Primer
  StaticMethod    AddScore,         DWORD
  StaticMethod    CheckLanes
  StaticMethod    CountMission,     DWORD, DWORD
  StaticMethod    EndMission,       DWORD
  RedefineMethod  Init,             POINTER, POINTER
  StaticMethod    GiveUp
  StaticMethod    LoseBall
  StaticMethod    LoseMore
  StaticMethod    MoveMachines,     REAL4
  VirtualMethod   PlaySound,        DWORD, REAL4, REAL4
  StaticMethod    PlayTune,         POINTER
  VirtualMethod   Push,             DWORD
  StaticMethod    ReadEvents
  StaticMethod    RollSound,        REAL4
  StaticMethod    Say,              POINTER, REAL4
  VirtualMethod   SetFlipper,       DWORD, DWORD
  VirtualMethod   SetPlunger,       DWORD
  VirtualMethod   Start
  StaticMethod    StartMission
  VirtualMethod   Update,           REAL4
  StaticMethod    UpdateLamps,      REAL4
  StaticMethod    UpdateMission,    REAL4

  Embed           Table,            PinTable

  DefineVariable  pSound,           POINTER,      NULL    ;-> SoundMixer
  DefineVariable  dState,           DWORD,        STATE_DEMO
  DefineVariable  dScore,           DWORD,        0
  DefineVariable  dBall,            DWORD,        0       ;1..BALLS
  DefineVariable  dMultiplier,      DWORD,        1
  DefineVariable  bSaveUsed,        DWORD,        FALSE   ;This ball came back already
  DefineVariable  bTilt,            DWORD,        FALSE
  DefineVariable  bLane,            DWORD,        3 dup(FALSE)    ;Lit lamps of the lanes I, C, E
  DefineVariable  bKey,             DWORD,        2 dup(FALSE)    ;Buttons of the flippers
  DefineVariable  bKeyPull,         DWORD,        FALSE
  DefineVariable  r4Clock,          REAL4,        0.0     ;[s]
  DefineVariable  r4Save,           REAL4,        0.0     ;Time left in which the ball comes back
  DefineVariable  r4Wait,           REAL4,        0.0
  DefineVariable  r4Tilt,           REAL4,        0.0     ;Grows with each push
  DefineVariable  r4Slow,           REAL4,        0.0     ;The ball has not moved for this time
  DefineVariable  r4ShakeX,         REAL4,        0.0     ;Movement of the picture after a push, 1 = strongest
  DefineVariable  r4ShakeY,         REAL4,        0.0
  DefineVariable  r4BonusTime,      REAL4,        0.0     ;The lamps of the lanes blink
  DefineVariable  pMessage,         POINTER,      NULL
  DefineVariable  r4Message,        REAL4,        0.0     ;Time until it disappears
  DefineVariable  r4Lamp,           REAL4,        LAMP_COUNT dup(0.0)   ;Brightness 0..1
  DefineVariable  r4Flash,          REAL4,        LAMP_COUNT dup(0.0)   ;The lamp is on for this time
  DefineVariable  dSeed,            DWORD,        4711    ;Random values

  DefineVariable  dMission,         DWORD,        MISSION_ICE   ;The present or the next mission
  DefineVariable  bMission,         DWORD,        FALSE   ;It is running
  DefineVariable  dGoal,            DWORD,        0       ;Hits that it needs
  DefineVariable  dDone,            DWORD,        0       ;Hits so far
  DefineVariable  r4Limit,          REAL4,        0.0     ;Time left, 0 = no limit [s]
  DefineVariable  dRank,            DWORD,        0       ;0..RANKS-1
  DefineVariable  dRing,            DWORD,        0       ;Lit lamps of the ring, 0..8
  DefineVariable  bArrow,           DWORD,        ARROWS dup(FALSE)  ;Lit arrows of the mission
  DefineVariable  r4RankTime,       REAL4,        0.0     ;The ring celebrates a new rank
  DefineVariable  r4Radar,          REAL4,        0.0     ;Angle of the spinner, 0..pi [rad]
  DefineVariable  r4RadarSpeed,     REAL4,        0.0     ;[rad/s]
  DefineVariable  r4DockTime,       REAL4,        0.0     ;Time until the dock throws the ball out
  DefineVariable  r4CargoTime,      REAL4,        0.0     ;Time until the containers come up
  DefineVariable  pTune,            POINTER,      NULL    ;-> Next note
  DefineVariable  r4Tune,           REAL4,        0.0     ;Time until it is played

  DefineVariable  dParked,          DWORD,        0       ;Balls in the store below the dock
  DefineVariable  bCatch,           DWORD,        FALSE   ;Comet catch: all balls are parked, now the comet
  DefineVariable  r4CometWait,      REAL4,        0.0     ;Time until the next hit of the comet counts
  DefineVariable  dRelease,         DWORD,        0       ;Balls that the dock still has to throw out
  DefineVariable  r4Release,        REAL4,        0.0     ;Time until the next one
  DefineVariable  r4Bonus,          REAL4,        0.0     ;Time left in the bonus round
  DefineVariable  r4SoundX,         REAL4,        5.0     ;Place of the sounds
  DefineVariable  r4Shock,          REAL4,        0.0     ;Vibration for the controller, 0..1: heavy
  DefineVariable  r4Buzz,           REAL4,        0.0     ;Light
ObjectEnd

.const
r4GmSaveTime    REAL4     10.0                          ;[s]
r4GmTiltLimit   REAL4     3.2                           ;Pushes that are too many
r4GmTiltWarn    REAL4     2.1
r4GmSideY       REAL4     5.6                           ;Place of the switches in the side lanes
r4GmRadarTurn   REAL4     1.7                           ;Turn of the spinner for the speed of the ball [rad/unit]
r4GmRadarFast   REAL4     60.0                          ;[rad/s]
r4GmRadarStop   REAL4     1.4                           ;It gets slower [1/s]
r4GmPi          REAL4     3.1415927
r4GmBonusTime   REAL4     30.0                          ;Bonus round [s]
r4GmCatchSave   REAL4     12.0                          ;Lost balls come back at the start of Comet catch [s]
r4GmLastBall    REAL4     15.0                          ;Comet catch: time with only one ball [s]

.code
; ==================================================================================================
;    PinGame implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     PinGame.Init
; Purpose:    Initialize the object.
; Arguments:  Arg1: -> Owner.
;             Arg2: -> SoundMixer.
; Return:     Nothing.

Method PinGame.Init, uses xsi, pOwner:POINTER, pMixer:POINTER
  SetObject xsi
  ACall xsi.Init, pOwner
  m2m [xsi].pSound, pMixer, xax
  OCall [xsi].Table::PinTable.Init, xsi
  mov [xsi].dSeed, $32($invoke(GetTickCount))
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinGame.PlaySound
; Purpose:    Play a sound at the place of the ball.
; Arguments:  Arg1: SND_xxx.
;             Arg2: Volume.
;             Arg3: Pitch, 1 = normal.
; Return:     Nothing.

Method PinGame.PlaySound, uses xdi xsi, dSound:DWORD, r4Volume:REAL4, r4Pitch:REAL4
  local r4Pan:REAL4

  SetObject xsi
  mov xdi, [xsi].pSound
  .if xdi != NULL
    ;r4Pan = (r4SoundX - 5)*0.1
    movss xmm0, [xsi].r4SoundX
    subss xmm0, $CReal4(5.0)
    mulss xmm0, $CReal4(0.1)
    movss r4Pan, xmm0
    OCall xdi::SoundMixer.Play, dSound, r4Volume, r4Pan, r4Pitch
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinGame.Say
; Purpose:    Show a message.
; Arguments:  Arg1: -> Text, it must stay valid.
;             Arg2: Time [s].
; Return:     Nothing.

Method PinGame.Say, uses xsi, pText:POINTER, r4Time:REAL4
  SetObject xsi
  m2m [xsi].pMessage, pText, xax
  m2m [xsi].r4Message, r4Time, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinGame.AddScore
; Purpose:    Count points.
; Arguments:  Arg1: Points.
; Return:     Nothing.

Method PinGame.AddScore, uses xsi, dPoints:DWORD
  SetObject xsi
  .if [xsi].bTilt == FALSE && [xsi].dState != STATE_DEMO
    mov eax, dPoints
    imul eax, [xsi].dMultiplier
    .if [xsi].r4Bonus != 0
      add eax, eax
    .endif
    add [xsi].dScore, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinGame.Start
; Purpose:    Begin a new game.
; Arguments:  None.
; Return:     Nothing.

Method PinGame.Start, uses xsi
  SetObject xsi
  m2z [xsi].dScore
  mov [xsi].dBall, 1
  mov [xsi].dMultiplier, 1
  mov [xsi].bSaveUsed, FALSE
  mov [xsi].bTilt, FALSE
  m2z [xsi].r4Tilt
  m2z [xsi].r4Save
  m2z [xsi].r4BonusTime
  m2z [xsi].bLane[0]
  m2z [xsi].bLane[4]
  m2z [xsi].bLane[8]
  xor eax, eax
  mov [xsi].bMission, eax
  mov [xsi].dMission, eax
  mov [xsi].dGoal, eax
  mov [xsi].dDone, eax
  mov [xsi].dRank, eax
  mov [xsi].dRing, eax
  m2z [xsi].r4Limit
  m2z [xsi].r4RankTime
  m2z [xsi].r4DockTime
  m2z [xsi].r4CargoTime
  xor ecx, ecx
  .while ecx < ARROWS
    mov [xsi + 4*xcx].$Obj(PinGame).bArrow, eax
    inc ecx
  .endw
  mov [xsi].Table.bDown[0], eax
  mov [xsi].Table.bDown[4], eax
  mov [xsi].Table.bDown[8], eax
  mov [xsi].Table.dBalls, eax                           ;Without the balls of the last game
  mov [xsi].Table.bBall, eax
  mov [xsi].Table.bDockBusy, eax
  mov [xsi].Table.dDockJob, eax
  m2z [xsi].Table.r4Magnet
  mov [xsi].dParked, eax
  mov [xsi].bCatch, eax
  mov [xsi].dRelease, eax
  m2z [xsi].r4Release
  m2z [xsi].r4Bonus
  m2z [xsi].r4RadarSpeed
  m2z [xsi].r4Radar
  mov [xsi].Table.bAirlock[0], TRUE
  mov [xsi].Table.bAirlock[4], TRUE
  mov [xsi].Table.bPull, FALSE
  mov [xsi].dState, STATE_LAUNCH
  OCall [xsi].Table::PinTable.PutBall
  m2z [xsi].r4Message
  OCall xsi.PlaySound, SND_START, $CReal4(0.5), $CReal4(1.0)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinGame.SetFlipper
; Purpose:    A flipper button was pressed or released.
; Arguments:  Arg1: 0 = left, 1 = right.
;             Arg2: TRUE = pressed.
; Return:     Nothing.

Method PinGame.SetFlipper, uses xbx xsi, dSide:DWORD, bDown:DWORD
  SetObject xsi
  mov ebx, dSide
  mov eax, bDown
  .if eax != [xsi + 4*xbx].$Obj(PinGame).bKey
    mov [xsi + 4*xbx].$Obj(PinGame).bKey, eax
    .if eax != FALSE && [xsi].bTilt == FALSE
      .if [xsi].dState != STATE_DEMO && [xsi].dState != STATE_OVER
        OCall xsi.PlaySound, SND_FLIPUP, $CReal4(0.55), $CReal4(1.0)
        ;Move the lit lamps of the lanes
        mov eax, [xsi].bLane[0]
        mov ecx, [xsi].bLane[4]
        mov edx, [xsi].bLane[8]
        .if ebx == 0
          mov [xsi].bLane[0], ecx
          mov [xsi].bLane[4], edx
          mov [xsi].bLane[8], eax
        .else
          mov [xsi].bLane[4], eax
          mov [xsi].bLane[8], ecx
          mov [xsi].bLane[0], edx
        .endif
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinGame.SetPlunger
; Purpose:    The launch button was pressed or released.
; Arguments:  Arg1: TRUE = pressed.
; Return:     Nothing.

Method PinGame.SetPlunger, uses xsi, bDown:DWORD
  SetObject xsi
  mov eax, bDown
  .if eax != [xsi].bKeyPull
    mov [xsi].bKeyPull, eax
    .if [xsi].dState == STATE_LAUNCH && eax != FALSE
      mov [xsi].Table.bPull, TRUE
    .elseif [xsi].Table.bPull != FALSE
      OCall [xsi].Table::PinTable.Launch
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinGame.Push
; Purpose:    The player pushes the table.
; Arguments:  Arg1: PUSH_xxx, direction in which the ball moves.
; Return:     Nothing.

Method PinGame.Push, uses xbx xsi, dSide:DWORD
  local r4PX:REAL4, r4PY:REAL4

  SetObject xsi
  .if [xsi].dState != STATE_PLAY || [xsi].bTilt != FALSE
    ExitMethod
  .endif
  m2z r4PX
  m2m r4PY, $CReal4(1.2), eax
  .if dSide == PUSH_LEFT
    m2m r4PX, $CReal4(-2.6), eax
  .elseif dSide == PUSH_RIGHT
    m2m r4PX, $CReal4(2.6), eax
  .else
    m2m r4PY, $CReal4(3.2), eax
  .endif
  OCall [xsi].Table::PinTable.Nudge, r4PX, r4PY
  ;r4ShakeX = r4PX*-0.4  (the table moves to the other side)
  movss xmm0, r4PX
  mulss xmm0, $CReal4(-0.4)
  movss [xsi].r4ShakeX, xmm0
  ;r4ShakeY = r4PY*0.3
  movss xmm0, r4PY
  mulss xmm0, $CReal4(0.3)
  movss [xsi].r4ShakeY, xmm0
  m2m [xsi].r4Shock, $CReal4(0.6), eax
  OCall xsi.PlaySound, SND_RUBBER, $CReal4(0.8), $CReal4(0.6)
  ;r4Tilt = r4Tilt + 1
  movss xmm0, [xsi].r4Tilt
  addss xmm0, $CReal4(1.0)
  movss [xsi].r4Tilt, xmm0
  ;If r4Tilt > r4GmTiltWarn
  movss xmm0, r4GmTiltWarn
  comiss xmm0, [xsi].r4Tilt
  .if CARRY?
    OCall xsi.Say, $OfsCStr("Careful: tilt"), $CReal4(1.5)
  .endif
  ;If r4Tilt > r4GmTiltLimit
  movss xmm0, r4GmTiltLimit
  comiss xmm0, [xsi].r4Tilt
  .if CARRY?
    mov [xsi].bTilt, TRUE
    m2z [xsi].r4Save
    OCall xsi.Say, $OfsCStr("Tilt"), $CReal4(4.0)
    OCall xsi.PlaySound, SND_TILT, $CReal4(0.8), $CReal4(1.0)
    mov [xsi].Table.bAirlock[0], FALSE
    mov [xsi].Table.bAirlock[4], FALSE
    mov [xsi].dRelease, 0
    m2z [xsi].r4Bonus
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinGame.LoseBall
; Purpose:    The ball has left the table: it comes back, or the next one, or the game is over.
; Arguments:  None.
; Return:     Nothing.

Method PinGame.LoseBall, uses xsi
  SetObject xsi
  mov [xsi].dState, STATE_WAIT
  m2m [xsi].r4Wait, $CReal4(1.3), eax
  .if [xsi].r4Save != 0 && [xsi].bSaveUsed == FALSE
    mov [xsi].bSaveUsed, TRUE
    OCall xsi.Say, $OfsCStr("Ball saved"), $CReal4(2.5)
    OCall xsi.PlaySound, SND_SAVED, $CReal4(0.6), $CReal4(1.0)
  .else
    OCall xsi.PlaySound, SND_LOST, $CReal4(0.6), $CReal4(1.0)
    mov [xsi].bSaveUsed, FALSE
    inc [xsi].dBall
    .if [xsi].dBall > BALLS
      mov [xsi].dBall, BALLS
      mov [xsi].dState, STATE_OVER
    .endif
  .endif
  m2z [xsi].r4Save
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinGame.GiveUp
; Purpose:    The player ends the game. The score counts.
; Arguments:  None.
; Return:     Nothing.

Method PinGame.GiveUp, uses xsi
  SetObject xsi
  .if [xsi].dState != STATE_DEMO
    xor eax, eax
    mov [xsi].Table.dBalls, eax
    mov [xsi].Table.bBall, eax
    mov [xsi].Table.bDockBusy, eax
    mov [xsi].Table.dDockJob, eax
    mov [xsi].dRelease, eax
    mov [xsi].dParked, eax
    mov [xsi].bMission, eax
    mov [xsi].bCatch, eax
    m2z [xsi].r4Bonus
    m2z [xsi].r4Limit
    m2z [xsi].r4Save
    m2z [xsi].r4Message
    mov [xsi].dState, STATE_OVER
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinGame.LoseMore
; Purpose:    One of several balls is lost, the others are still in play.
; Arguments:  None.
; Return:     Nothing.

Method PinGame.LoseMore, uses xsi
  SetObject xsi
  .if [xsi].bTilt == FALSE && ([xsi].r4Bonus != 0 || ([xsi].bCatch != FALSE && [xsi].r4Save != 0))
    inc [xsi].dRelease                                  ;It comes back through the dock
    OCall xsi.Say, $OfsCStr("Ball saved"), $CReal4(1.5)
    OCall xsi.PlaySound, SND_SAVED, $CReal4(0.45), $CReal4(1.2)
  .else
    OCall xsi.PlaySound, SND_LOST, $CReal4(0.35), $CReal4(1.2)
    mov eax, [xsi].Table.dBalls
    add eax, [xsi].dRelease
    .if eax == 1 && [xsi].bMission != FALSE && [xsi].bCatch != FALSE
      OCall xsi.Say, $OfsCStr("The last ball: hurry"), $CReal4(2.5)
      m2m [xsi].r4Limit, r4GmLastBall, eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinGame.ReadEvents
; Purpose:    Count points and play sounds for everything that the ball has touched.
; Arguments:  None.
; Return:     Nothing.

Method PinGame.ReadEvents, uses xbx xdi xsi
  local dKind:DWORD, r4Power:REAL4, r4Volume:REAL4, r4Pitch:REAL4

  SetObject xsi
  xor ebx, ebx
  .while ebx < [xsi].Table.dEvents
    imul eax, ebx, sizeof PINEVENT
    lea xdi, [xsi + xax].$Obj(PinGame).Table.Events
    m2m dKind, [xdi].PINEVENT.dKind, eax
    m2m r4Power, [xdi].PINEVENT.r4Power, eax
    m2m [xsi].r4SoundX, [xdi].PINEVENT.r4X, eax
    mov edi, [xdi].PINEVENT.dNumber
    .if dKind == EVENT_BUMPER
      invoke MtRandom, addr [xsi].dSeed, $CReal4(0.94), $CReal4(1.06)
      movss r4Pitch, xmm0
      OCall xsi.PlaySound, SND_BUMPER, $CReal4(0.7), r4Pitch
      ;r4Shock = max(r4Shock, 0.35)
      movss xmm0, [xsi].r4Shock
      maxss xmm0, $CReal4(0.35)
      movss [xsi].r4Shock, xmm0
      OCall xsi.AddScore, 100
      m2m [xsi + 4*xdi].$Obj(PinGame).r4Flash[4*LAMP_BUMP0], $CReal4(0.12), eax
      OCall xsi.CountMission, MISSION_ICE, 1
    .elseif dKind == EVENT_SLING
      OCall xsi.PlaySound, SND_SLING, $CReal4(0.65), $CReal4(1.0)
      ;r4Shock = max(r4Shock, 0.3)
      movss xmm0, [xsi].r4Shock
      maxss xmm0, $CReal4(0.3)
      movss [xsi].r4Shock, xmm0
      OCall xsi.AddScore, 20
      m2m [xsi + 4*xdi].$Obj(PinGame).r4Flash[4*LAMP_SLING0], $CReal4(0.12), eax
    .elseif dKind == EVENT_FLIPBACK
      OCall xsi.PlaySound, SND_FLIPBACK, $CReal4(0.35), $CReal4(1.0)
    .elseif dKind == EVENT_LAUNCH
      ;r4Volume = 0.3 + r4Power*0.02
      movss xmm0, r4Power
      mulss xmm0, $CReal4(0.02)
      addss xmm0, $CReal4(0.3)
      movss r4Volume, xmm0
      OCall xsi.PlaySound, SND_LAUNCH, r4Volume, $CReal4(1.0)
      ;r4Shock = max(r4Shock, r4Power*0.02)
      movss xmm0, r4Power
      mulss xmm0, $CReal4(0.02)
      maxss xmm0, [xsi].r4Shock
      movss [xsi].r4Shock, xmm0
    .elseif dKind == EVENT_ENTER
      mov [xsi].dState, STATE_PLAY
      .if [xsi].bMission != FALSE && [xsi].dMission == MISSION_COMET && [xsi].dParked >= CATCH_PARK
        ;The third ball: now the others come back
        mov [xsi].bCatch, TRUE
        mov [xsi].dParked, 0
        mov [xsi].dRelease, CATCH_PARK
        m2m [xsi].r4Release, $CReal4(0.6), eax
        mov [xsi].dDone, 0
        mov eax, [xsi].dRank
        add eax, 5                                      ;More hits for a higher rank
        mov [xsi].dGoal, eax
        mov [xsi].bArrow[4*ARROW_DOCK], FALSE
        mov [xsi].bArrow[4*ARROW_COMET], TRUE
        m2m [xsi].r4Save, r4GmCatchSave, eax
        OCall xsi.Say, $OfsCStr("Three balls: hit the comet"), $CReal4(3.5)
        OCall xsi.PlayTune, offset TuneRadio
      .elseif [xsi].bSaveUsed == FALSE
        m2m [xsi].r4Save, r4GmSaveTime, eax
      .endif
      .if [xsi].bMission == FALSE && [xsi].dRank == 0 && [xsi].dRing == 0 && [xsi].dMission == MISSION_ICE
        OCall xsi.StartMission                          ;The first one starts without the dock
      .endif
    .elseif dKind == EVENT_LOST
      mov eax, [xsi].Table.dBalls
      add eax, [xsi].dRelease
      .if eax != 0 || [xsi].r4Bonus != 0
        OCall xsi.LoseMore
      .elseif [xsi].dState == STATE_PLAY                ;Two can be lost at the same moment
        OCall xsi.LoseBall
      .endif
    .elseif dKind == EVENT_RAMPIN
      OCall xsi.PlaySound, SND_RAMP, $CReal4(0.35), $CReal4(1.0)
    .elseif dKind == EVENT_RAMPTOP
      OCall xsi.AddScore, 2000
      OCall xsi.PlaySound, SND_BELL, $CReal4(0.45), $CReal4(1.5)
      OCall xsi.CountMission, MISSION_TOW, edi
      .if edi == 0
        m2m [xsi].r4Flash[4*LAMP_ARROW0 + 4*ARROW_DRILL], $CReal4(1.0), eax
        OCall xsi.CountMission, MISSION_STORM, ARROW_DRILL
      .else
        m2m [xsi].r4Flash[4*LAMP_ARROW0 + 4*ARROW_TUG], $CReal4(1.0), eax
        OCall xsi.CountMission, MISSION_STORM, ARROW_TUG
      .endif
    .elseif dKind == EVENT_LAND
      ;r4Volume = min(0.2 + r4Power*0.03, 0.7)
      movss xmm0, r4Power
      mulss xmm0, $CReal4(0.03)
      addss xmm0, $CReal4(0.2)
      minss xmm0, $CReal4(0.7)
      movss r4Volume, xmm0
      OCall xsi.PlaySound, SND_RUBBER, r4Volume, $CReal4(0.7)
    .elseif dKind == EVENT_BALLS
      ;r4Volume = min(r4Power*0.02, 0.6)
      movss xmm0, r4Power
      mulss xmm0, $CReal4(0.02)
      minss xmm0, $CReal4(0.6)
      movss r4Volume, xmm0
      OCall xsi.PlaySound, SND_METAL, r4Volume, $CReal4(1.7)
    .elseif dKind == EVENT_MAGNET
      OCall xsi.PlaySound, SND_MAGNET, $CReal4(0.55), $CReal4(1.0)
      OCall xsi.AddScore, 1000
      m2m [xsi].r4Flash[4*LAMP_ARROW2], $CReal4(0.8), eax
      m2m [xsi].r4Buzz, $CReal4(0.6), eax
    .elseif dKind == EVENT_THROW
      OCall xsi.PlaySound, SND_LAUNCH, $CReal4(0.6), $CReal4(1.4)
      ;r4Shock = max(r4Shock, 0.45)
      movss xmm0, [xsi].r4Shock
      maxss xmm0, $CReal4(0.45)
      movss [xsi].r4Shock, xmm0
    .elseif dKind == EVENT_PARKED
      inc [xsi].dParked
      mov [xsi].dState, STATE_WAIT                      ;The next ball comes to the plunger
      m2m [xsi].r4Wait, $CReal4(0.6), eax
      OCall xsi.CountMission, MISSION_COMET, 1
    .elseif dKind == EVENT_RADAR
      ;r4RadarSpeed = min(r4RadarSpeed + r4Power*r4GmRadarTurn, r4GmRadarFast)
      movss xmm0, r4Power
      mulss xmm0, r4GmRadarTurn
      addss xmm0, [xsi].r4RadarSpeed
      minss xmm0, r4GmRadarFast
      movss [xsi].r4RadarSpeed, xmm0
      OCall xsi.CountMission, MISSION_STORM, ARROW_RADAR
    .elseif dKind == EVENT_ORBIT
      OCall xsi.AddScore, 1000
      OCall xsi.PlaySound, SND_BELL, $CReal4(0.4), $CReal4(0.84)
      m2m [xsi].r4Flash[4*LAMP_ARROW0 + 4*ARROW_ORBIT], $CReal4(0.6), eax
      OCall xsi.CountMission, MISSION_STORM, ARROW_ORBIT
    .elseif dKind == EVENT_CARGO
      OCall xsi.AddScore, 750
      OCall xsi.PlaySound, SND_CARGO, $CReal4(0.7), $CReal4(1.0)
      m2m [xsi].r4Flash[4*LAMP_ARROW0 + 4*ARROW_CARGO], $CReal4(0.4), eax
      OCall xsi.CountMission, MISSION_CARGO, 1
      OCall xsi.CountMission, MISSION_STORM, ARROW_CARGO
      mov eax, [xsi].Table.bDown[0]
      and eax, [xsi].Table.bDown[4]
      and eax, [xsi].Table.bDown[8]
      .if eax != FALSE && [xsi].r4CargoTime == 0
        m2m [xsi].r4CargoTime, $CReal4(1.2), eax
        OCall xsi.AddScore, 3000
        .if [xsi].bMission == FALSE || [xsi].dMission != MISSION_CARGO
          OCall xsi.Say, $OfsCStr("All containers"), $CReal4(2.0)
        .endif
      .endif
    .elseif dKind == EVENT_DOCK
      OCall xsi.AddScore, 1500
      OCall xsi.PlaySound, SND_DOCK, $CReal4(0.7), $CReal4(1.0)
      m2m [xsi].r4DockTime, $CReal4(1.8), eax
      ;r4Shock = max(r4Shock, 0.4)
      movss xmm0, [xsi].r4Shock
      maxss xmm0, $CReal4(0.4)
      movss [xsi].r4Shock, xmm0
      m2m [xsi].r4Flash[4*LAMP_ARROW0 + 4*ARROW_DOCK], $CReal4(1.0), eax
      .if [xsi].bTilt == FALSE
        .if [xsi].bMission == FALSE
          OCall xsi.StartMission
        .else
          OCall xsi.CountMission, MISSION_STORM, ARROW_DOCK
          .if [xsi].r4Limit != 0 && [xsi].bCatch == FALSE
            ;r4Limit = r4Limit + 10
            movss xmm0, [xsi].r4Limit
            addss xmm0, $CReal4(10.0)
            movss [xsi].r4Limit, xmm0
            OCall xsi.Say, $OfsCStr("10 seconds more"), $CReal4(2.0)
          .endif
        .endif
      .endif
    .elseif dKind == EVENT_AIRLOCK
      OCall xsi.PlaySound, SND_LAUNCH, $CReal4(0.7), $CReal4(1.3)
      OCall xsi.Say, $OfsCStr("The airlock saves the ball"), $CReal4(2.0)
      .if edi == 0
        m2m [xsi].r4Flash[4*LAMP_SIDE0], $CReal4(0.8), eax
      .else
        m2m [xsi].r4Flash[4*LAMP_SIDE3], $CReal4(0.8), eax
      .endif
    .elseif dKind == EVENT_HIT
      ;r4Volume = min(r4Power*0.028, 0.8)
      movss xmm0, r4Power
      mulss xmm0, $CReal4(0.028)
      minss xmm0, $CReal4(0.8)
      movss r4Volume, xmm0
      .if edi == SHAPE_RUBBER || edi == SHAPE_FLIPPER || edi == SHAPE_WALL || edi == SHAPE_PLUNGER
        OCall xsi.PlaySound, SND_RUBBER, r4Volume, $CReal4(1.0)
      .elseif edi == SHAPE_COMET
        OCall xsi.PlaySound, SND_METAL, r4Volume, $CReal4(0.6)
        OCall xsi.AddScore, 75
        m2m [xsi].r4Flash[4*LAMP_ARROW2], $CReal4(0.4), eax
        OCall xsi.CountMission, MISSION_STORM, ARROW_COMET
        .if [xsi].bCatch != FALSE && [xsi].r4CometWait == 0
          m2m [xsi].r4CometWait, $CReal4(0.35), eax     ;A ball that jumps at the comet counts once
          OCall xsi.PlaySound, SND_BELL, $CReal4(0.5), $CReal4(1.68)
          OCall xsi.AddScore, 5000
          OCall xsi.CountMission, MISSION_COMET, 1
        .endif
      .elseif edi == SHAPE_METAL || edi == SHAPE_GATE || edi == SHAPE_FLAP
        OCall xsi.PlaySound, SND_METAL, r4Volume, $CReal4(1.0)
      .endif
    .endif
    inc ebx
  .endw
  mov [xsi].Table.dEvents, 0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinGame.CheckLanes
; Purpose:    Switches in the lanes: has the ball passed one since the last picture?
; Arguments:  None.
; Return:     Nothing.

Method PinGame.CheckLanes, uses xbx xdi xsi
  local r4AX:REAL4, r4AY:REAL4, r4BY:REAL4, r4Side:REAL4, dIndex:DWORD, dLeft:DWORD

  SetObject xsi
  .if [xsi].bTilt != FALSE
    ExitMethod
  .endif
  mov dIndex, 0
@@NextBall:
  mov eax, dIndex
  mov ecx, [xsi + 4*xax].$Obj(PinGame).Table.dTrail
  .if ecx != 0
    dec ecx
  .endif
  mov dLeft, ecx
  imul eax, eax, PIN_TRAIL*sizeof PINPLACE
  lea xdi, [xsi + xax].$Obj(PinGame).Table.Trail
  .while dLeft != 0
    m2m r4AX, [xdi].PINPLACE.r4X, eax
    m2m r4AY, [xdi].PINPLACE.r4Y, eax
    m2m r4BY, [xdi + sizeof PINPLACE].PINPLACE.r4Y, eax
    m2m [xsi].r4SoundX, r4AX, eax
    ;Lanes I, C, E: in both directions
    ;r4Side = (r4AY - r4LaneY)*(r4BY - r4LaneY)
    movss xmm0, r4AY
    subss xmm0, r4LaneY
    movss xmm1, r4BY
    subss xmm1, r4LaneY
    mulss xmm0, xmm1
    movss r4Side, xmm0
    ;If r4Side < 0
    movss xmm0, r4Side
    comiss xmm0, $CReal4(0.0)
    .if CARRY?
      xor ebx, ebx
      .while ebx < 3
        lea xcx, LanePlaces
        ;r4Side = abs(r4AX - REAL4 ptr [xcx + 4*xbx])
        movss xmm0, r4AX
        subss xmm0, REAL4 ptr [xcx + 4*xbx]
        andps xmm0, OWORD ptr Mt16Abs
        movss r4Side, xmm0
        ;If r4Side < 0.5
        movss xmm0, r4Side
        comiss xmm0, $CReal4(0.5)
        .if CARRY?
          OCall xsi.AddScore, 500
          OCall xsi.PlaySound, SND_BELL, $CReal4(0.45), $CReal4(1.0)
          mov [xsi + 4*xbx].$Obj(PinGame).bLane, TRUE
          mov eax, [xsi].bLane[0]
          and eax, [xsi].bLane[4]
          and eax, [xsi].bLane[8]
          .if eax != FALSE
            m2z [xsi].bLane[0]
            m2z [xsi].bLane[4]
            m2z [xsi].bLane[8]
            m2m [xsi].r4BonusTime, $CReal4(1.6), eax
            OCall xsi.AddScore, 5000
            mov [xsi].Table.bAirlock[0], TRUE
            mov [xsi].Table.bAirlock[4], TRUE
            .if [xsi].dMultiplier < MULTIPLIER_MAX
              inc [xsi].dMultiplier
            .endif
            OCall xsi.Say, $OfsCStr("I C E complete"), $CReal4(2.5)
            OCall xsi.PlaySound, SND_BONUS, $CReal4(0.6), $CReal4(1.0)
          .endif
        .endif
        inc ebx
      .endw
    .endif
    ;Lanes beside the flippers: only downwards
    ;If r4AY >= r4GmSideY
    movss xmm0, r4AY
    comiss xmm0, r4GmSideY
    .if !CARRY?
      ;If r4BY < r4GmSideY
      movss xmm0, r4BY
      comiss xmm0, r4GmSideY
      .if CARRY?
      xor ebx, ebx
      .while ebx < 4
        lea xcx, SidePlaces
        ;r4Side = abs(r4AX - REAL4 ptr [xcx + 4*xbx])
        movss xmm0, r4AX
        subss xmm0, REAL4 ptr [xcx + 4*xbx]
        andps xmm0, OWORD ptr Mt16Abs
        movss r4Side, xmm0
        ;If r4Side < 0.4
        movss xmm0, r4Side
        comiss xmm0, $CReal4(0.4)
        .if CARRY?
          m2m [xsi + 4*xbx].$Obj(PinGame).r4Flash[4*LAMP_SIDE0], $CReal4(0.8), eax
          .if ebx == 0 || ebx == 3                      ;An empty airlock does not save the ball
            OCall xsi.AddScore, 1000
            OCall xsi.PlaySound, SND_BELL, $CReal4(0.45), $CReal4(0.6)
          .else
            OCall xsi.AddScore, 250
            OCall xsi.PlaySound, SND_BELL, $CReal4(0.4), $CReal4(1.26)
            ;The inner lane loads the airlock beside it
            .if [xsi].bTilt == FALSE && [xsi + 4*xbx].$Obj(PinGame).Table.bAirlock[-4] == FALSE
              mov [xsi + 4*xbx].$Obj(PinGame).Table.bAirlock[-4], TRUE
              OCall xsi.Say, $OfsCStr("Airlock loaded"), $CReal4(1.5)
            .endif
          .endif
        .endif
        inc ebx
      .endw
      .endif
    .endif
    add xdi, sizeof PINPLACE
    dec dLeft
  .endw
  inc dIndex
  mov eax, dIndex
  cmp eax, [xsi].Table.dBalls
  jb @@NextBall
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinGame.UpdateLamps
; Purpose:    Calculate the brightness of all lamps.
; Arguments:  Arg1: Time step [s].
; Return:     Nothing.

Method PinGame.UpdateLamps, uses xbx xsi, r4Step:REAL4
  local r4Aim:REAL4, r4Phase:REAL4, r4Sin:REAL4, r4Cos:REAL4, r4Blink:REAL4, r4Slow:REAL4

  SetObject xsi
  SinCos [xsi].r4Clock, r4Sin, r4Cos
  ;r4Phase = r4Clock*14
  movss xmm0, [xsi].r4Clock
  mulss xmm0, $CReal4(14.0)
  movss r4Phase, xmm0
  SinCos r4Phase, r4Blink, r4Cos
  ;r4Phase = r4Clock*6
  movss xmm0, [xsi].r4Clock
  mulss xmm0, $CReal4(6.0)
  movss r4Phase, xmm0
  SinCos r4Phase, r4Slow, r4Cos
  xor ebx, ebx
  .while ebx < LAMP_COUNT
    m2z r4Aim
    .if [xsi].dState == STATE_DEMO || [xsi].dState == STATE_OVER
      ;Waves of light
      cvtsi2ss xmm0, ebx
      movss r4Phase, xmm0
      ;r4Phase = r4Clock*2.4 - r4Phase*0.7854  (8 lamps = one wave)
      movss xmm0, [xsi].r4Clock
      mulss xmm0, $CReal4(2.4)
      movss xmm1, r4Phase
      mulss xmm1, $CReal4(0.7854)
      subss xmm0, xmm1
      movss r4Phase, xmm0
      SinCos r4Phase, r4Sin, r4Cos
      ;r4Aim = max(r4Sin*1.3 - 0.3, 0)
      movss xmm0, r4Sin
      mulss xmm0, $CReal4(1.3)
      subss xmm0, $CReal4(0.3)
      maxss xmm0, $CReal4(0.0)
      movss r4Aim, xmm0
    .elseif ebx <= LAMP_RING7
      .if ebx < [xsi].dRing
        m2m r4Aim, r4MtOne, eax
      .endif
      .if [xsi].r4RankTime != 0
        cvtsi2ss xmm0, ebx
        movss r4Phase, xmm0
        ;r4Phase = r4Clock*9 - r4Phase*0.7854  (a light runs around the ring)
        movss xmm0, [xsi].r4Clock
        mulss xmm0, $CReal4(9.0)
        movss xmm1, r4Phase
        mulss xmm1, $CReal4(0.7854)
        subss xmm0, xmm1
        movss r4Phase, xmm0
        SinCos r4Phase, r4Sin, r4Cos
        ;r4Aim = max(r4Sin, 0)
        movss xmm0, r4Sin
        maxss xmm0, $CReal4(0.0)
        movss r4Aim, xmm0
      .endif
    .elseif ebx >= LAMP_ARROW0 && ebx <= LAMP_ARROW6
      ;Arrows show where the ball should go. Without a mission: to the dock
      .if [xsi].bMission != FALSE
        mov eax, [xsi + 4*xbx].$Obj(PinGame).bArrow[-4*LAMP_ARROW0]
      .else
        xor eax, eax
        .if ebx == LAMP_ARROW0 + ARROW_DOCK
          inc eax
        .endif
      .endif
      .if eax != FALSE
        ;r4Aim = 0.62 + 0.38*r4Slow
        movss xmm0, $CReal4(0.38)
        mulss xmm0, r4Slow
        addss xmm0, $CReal4(0.62)
        movss r4Aim, xmm0
      .endif
    .elseif ebx >= LAMP_MISSION0 && ebx <= LAMP_MISSION5
      mov eax, ebx
      sub eax, LAMP_MISSION0
      .if eax == [xsi].dMission
        m2m r4Aim, r4MtOne, eax
        .if [xsi].bMission == FALSE                     ;The next one blinks
          ;r4Aim = max(r4Slow, 0)
          movss xmm0, r4Slow
          maxss xmm0, $CReal4(0.0)
          movss r4Aim, xmm0
        .endif
      .endif
    .elseif ebx == LAMP_SAVE
      .if [xsi].dState == STATE_LAUNCH && [xsi].bSaveUsed == FALSE
        m2m r4Aim, r4MtOne, eax
      .elseif [xsi].r4Save != 0
        m2m r4Aim, r4MtOne, eax
        ;If r4Save < 3
        movss xmm0, [xsi].r4Save
        comiss xmm0, $CReal4(3.0)
        .if CARRY?
          ;r4Aim = max(r4Blink, 0)  (the last seconds)
          movss xmm0, r4Blink
          maxss xmm0, $CReal4(0.0)
          movss r4Aim, xmm0
        .endif
      .endif
    .elseif ebx == LAMP_DOCK
      m2m r4Aim, $CReal4(0.45), eax
      .if [xsi].bMission == FALSE || [xsi].Table.bDockBusy != FALSE
        ;r4Aim = 0.6 + 0.4*r4Slow
        movss xmm0, $CReal4(0.4)
        mulss xmm0, r4Slow
        addss xmm0, $CReal4(0.6)
        movss r4Aim, xmm0
      .endif
    .elseif ebx == LAMP_SIDE0 || ebx == LAMP_SIDE3
      ;Lit = the airlock is loaded
      mov eax, [xsi].Table.bAirlock[0]
      .if ebx == LAMP_SIDE3
        mov eax, [xsi].Table.bAirlock[4]
      .endif
      .if eax != FALSE
        m2m r4Aim, r4MtOne, eax
      .endif
    .elseif ebx >= LAMP_LANE0 && ebx <= LAMP_LANE2
      mov eax, [xsi + 4*xbx].$Obj(PinGame).bLane[-4*LAMP_LANE0]
      .if eax != FALSE
        m2m r4Aim, r4MtOne, eax
      .endif
      .if [xsi].r4BonusTime != 0
        ;r4Aim = max(r4Blink, 0)
        movss xmm0, r4Blink
        maxss xmm0, $CReal4(0.0)
        movss r4Aim, xmm0
      .endif
    .elseif ebx == LAMP_SIDE1 || ebx == LAMP_SIDE2
      ;Blinks when the airlock beside it is empty
      m2m r4Aim, $CReal4(0.30), eax
      .if [xsi + 4*xbx].$Obj(PinGame).Table.bAirlock[-4*LAMP_SIDE1] == FALSE
        ;r4Aim = 0.55 + 0.45*r4Slow
        movss xmm0, $CReal4(0.45)
        mulss xmm0, r4Slow
        addss xmm0, $CReal4(0.55)
        movss r4Aim, xmm0
      .endif
    .elseif ebx >= LAMP_BUMP0 && ebx <= LAMP_BUMP2
      m2m r4Aim, $CReal4(0.40), eax
    .elseif ebx == LAMP_SLING0 || ebx == LAMP_SLING1
      m2m r4Aim, $CReal4(0.35), eax
    .endif
    .if [xsi].bTilt != FALSE
      m2z r4Aim
    .endif
    .if [xsi + 4*xbx].$Obj(PinGame).r4Flash != 0
      m2m r4Aim, r4MtOne, eax
      CountDown [xsi + 4*xbx].$Obj(PinGame).r4Flash, r4Step
    .endif
    ;A lamp needs a moment to become bright, and longer to become dark
    ;r4Phase = min(r4Step*12, 1)
    movss xmm0, r4Step
    mulss xmm0, $CReal4(12.0)
    minss xmm0, $CReal4(1.0)
    movss r4Phase, xmm0
    ;If r4Aim > $Obj(PinGame).r4Lamp
    movss xmm0, [xsi + 4*xbx].$Obj(PinGame).r4Lamp
    comiss xmm0, r4Aim
    .if CARRY?
      ;r4Phase = min(r4Step*45, 1)
      movss xmm0, r4Step
      mulss xmm0, $CReal4(45.0)
      minss xmm0, $CReal4(1.0)
      movss r4Phase, xmm0
    .endif
    ;$Obj(PinGame).r4Lamp = $Obj(PinGame).r4Lamp + (r4Aim - $Obj(PinGame).r4Lamp)*r4Phase
    movss xmm0, r4Aim
    subss xmm0, [xsi + 4*xbx].$Obj(PinGame).r4Lamp
    mulss xmm0, r4Phase
    addss xmm0, [xsi + 4*xbx].$Obj(PinGame).r4Lamp
    movss [xsi + 4*xbx].$Obj(PinGame).r4Lamp, xmm0
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinGame.Update
; Purpose:    Advance the game by the time of a picture.
; Arguments:  Arg1: Time step [s].
; Return:     Nothing.

Method PinGame.Update, uses xbx xdi xsi, r4Step:REAL4
  local r4Fade:REAL4

  SetObject xsi
  ;r4Clock = r4Clock + r4Step
  movss xmm0, [xsi].r4Clock
  addss xmm0, r4Step
  movss [xsi].r4Clock, xmm0
  ;If r4Clock > 628.3185
  movss xmm0, $CReal4(628.3185)
  comiss xmm0, [xsi].r4Clock
  .if CARRY?
    ;r4Clock = r4Clock - 628.3185  (100 waves: no loss of precision after hours)
    movss xmm0, [xsi].r4Clock
    subss xmm0, $CReal4(628.3185)
    movss [xsi].r4Clock, xmm0
  .endif
  CountDown [xsi].r4Message, r4Step
  CountDown [xsi].r4BonusTime, r4Step
  CountDown [xsi].r4RankTime, r4Step
  CountDown [xsi].r4CometWait, r4Step
  .if [xsi].dState == STATE_PLAY && [xsi].r4Bonus != 0
    CountDown [xsi].r4Bonus, r4Step
    .if [xsi].r4Bonus == 0
      OCall xsi.Say, $OfsCStr("The bonus round is over"), $CReal4(3.0)
    .endif
  .endif
  ;r4Tilt = max(r4Tilt - r4Step*0.4, 0)
  movss xmm0, [xsi].r4Tilt
  movss xmm1, r4Step
  mulss xmm1, $CReal4(0.4)
  subss xmm0, xmm1
  maxss xmm0, $CReal4(0.0)
  movss [xsi].r4Tilt, xmm0
  ;r4Fade = max(1 - r4Step*14, 0)
  movss xmm0, $CReal4(1.0)
  movss xmm1, r4Step
  mulss xmm1, $CReal4(14.0)
  subss xmm0, xmm1
  maxss xmm0, $CReal4(0.0)
  movss r4Fade, xmm0
  ;r4ShakeX = r4ShakeX*r4Fade
  movss xmm0, [xsi].r4ShakeX
  mulss xmm0, r4Fade
  movss [xsi].r4ShakeX, xmm0
  ;r4ShakeY = r4ShakeY*r4Fade
  movss xmm0, [xsi].r4ShakeY
  mulss xmm0, r4Fade
  movss [xsi].r4ShakeY, xmm0
  .if [xsi].dState == STATE_PLAY
    CountDown [xsi].r4Save, r4Step
  .elseif [xsi].dState == STATE_WAIT
    CountDown [xsi].r4Wait, r4Step
    .if [xsi].r4Wait == 0
      mov [xsi].dState, STATE_LAUNCH
      mov [xsi].bTilt, FALSE
      m2z [xsi].r4Tilt
      OCall [xsi].Table::PinTable.PutBall
      .if [xsi].bKeyPull != FALSE
        mov [xsi].Table.bPull, TRUE
      .endif
    .endif
  .endif

  ;The flippers have no power after a tilt
  xor ebx, ebx
  .while ebx < 2
    mov eax, [xsi + 4*xbx].$Obj(PinGame).bKey
    .if [xsi].bTilt != FALSE || [xsi].dState == STATE_DEMO || [xsi].dState == STATE_OVER
      xor eax, eax
    .endif
    mov [xsi + 4*xbx].$Obj(PinGame).Table.bFlipKey, eax
    inc ebx
  .endw
  ;The magnet rests while three balls are in play: the hits count then
  xor eax, eax
  .if [xsi].bCatch == FALSE && [xsi].bTilt == FALSE && [xsi].r4Bonus == 0
    inc eax
  .endif
  mov [xsi].Table.bMagnet, eax
  invoke MtRandom, addr [xsi].dSeed, $CReal4(-1.0), $CReal4(1.0)
  movss [xsi].Table.r4Luck, xmm0
  OCall [xsi].Table::PinTable.Update, r4Step
  OCall xsi.CheckLanes
  OCall xsi.ReadEvents
  m2m [xsi].r4SoundX, $CReal4(5.0), eax
  .if [xsi].Table.dBalls != 0
    m2m [xsi].r4SoundX, [xsi].Table.r4X, eax
  .endif
  OCall xsi.MoveMachines, r4Step
  OCall xsi.UpdateMission, r4Step
  OCall xsi.UpdateLamps, r4Step

  OCall xsi.RollSound, r4Step
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinGame.RollSound
; Purpose:    Sound of the rolling balls, and help for a ball that lies somewhere.
; Arguments:  Arg1: Time step [s].
; Return:     Nothing.

Method PinGame.RollSound, uses xbx xdi xsi, r4Step:REAL4
  local r4Speed:REAL4, r4Fast:REAL4, r4Volume:REAL4, r4Wire:REAL4, r4Pitch:REAL4, bRest:DWORD

  SetObject xsi
  m2z r4Fast                                            ;Fastest ball on the table
  m2z r4Wire                                            ;Fastest ball on a wire rail
  mov bRest, FALSE
  lea xdi, [xsi].Table.Balls
  xor ebx, ebx
  .while ebx < [xsi].Table.dBalls
    ;r4Speed = sqrt(r4VX*r4VX + r4VY*r4VY)
    movss xmm0, [xdi].PINBALL.r4VX
    mulss xmm0, [xdi].PINBALL.r4VX
    movss xmm1, [xdi].PINBALL.r4VY
    mulss xmm1, [xdi].PINBALL.r4VY
    addss xmm0, xmm1
    sqrtss xmm0, xmm0
    movss r4Speed, xmm0
    mov eax, [xdi].PINBALL.dMode
    .if eax == MODE_TABLE
      ;r4Fast = max(r4Fast, r4Speed)
      movss xmm0, r4Fast
      maxss xmm0, r4Speed
      movss r4Fast, xmm0
      ;If r4Speed < 0.3
      movss xmm0, r4Speed
      comiss xmm0, $CReal4(0.3)
      .if CARRY?
        mov bRest, TRUE
      .endif
    .elseif eax == MODE_RAMPL || eax == MODE_RAMPR
      .if [xdi].PINBALL.dWay >= PATH_WIRE
        ;r4Wire = max(r4Wire, r4Speed)
        movss xmm0, r4Wire
        maxss xmm0, r4Speed
        movss r4Wire, xmm0
      .else
        ;r4Fast = max(r4Fast, r4Speed)
        movss xmm0, r4Fast
        maxss xmm0, r4Speed
        movss r4Fast, xmm0
      .endif
    .endif
    add xdi, sizeof PINBALL
    inc ebx
  .endw

  .if bRest != FALSE && [xsi].dState == STATE_PLAY && [xsi].bKey[0] == FALSE && [xsi].bKey[4] == FALSE
    ;r4Slow = r4Slow + r4Step
    movss xmm0, [xsi].r4Slow
    addss xmm0, r4Step
    movss [xsi].r4Slow, xmm0
    ;If r4Slow > 2.5
    movss xmm0, $CReal4(2.5)
    comiss xmm0, [xsi].r4Slow
    .if CARRY?
      m2z [xsi].r4Slow
      invoke MtRandom, addr [xsi].dSeed, $CReal4(-5.0), $CReal4(5.0)
      movss r4Speed, xmm0
      OCall [xsi].Table::PinTable.Nudge, r4Speed, $CReal4(7.0)
    .endif
  .else
    m2z [xsi].r4Slow
  .endif

  mov xdi, [xsi].pSound
  .if xdi != NULL
    ;r4Volume = min(r4Fast*0.012, 0.4)
    movss xmm0, r4Fast
    mulss xmm0, $CReal4(0.012)
    minss xmm0, $CReal4(0.4)
    movss r4Volume, xmm0
    ;r4Pitch = 0.6 + min(r4Fast*0.02, 1)
    movss xmm0, r4Fast
    mulss xmm0, $CReal4(0.02)
    minss xmm0, $CReal4(1.0)
    addss xmm0, $CReal4(0.6)
    movss r4Pitch, xmm0
    OCall xdi::SoundMixer.PlayLoop, 0, SND_ROLL, r4Volume, $CReal4(0.0), r4Pitch
    ;r4Volume = min(r4Wire*0.0078, 0.26)
    movss xmm0, r4Wire
    mulss xmm0, $CReal4(0.0078)
    minss xmm0, $CReal4(0.26)
    movss r4Volume, xmm0
    ;r4Pitch = 0.6 + min(r4Wire*0.02, 1)
    movss xmm0, r4Wire
    mulss xmm0, $CReal4(0.02)
    minss xmm0, $CReal4(1.0)
    addss xmm0, $CReal4(0.6)
    movss r4Pitch, xmm0
    OCall xdi::SoundMixer.PlayLoop, 1, SND_WIRE, r4Volume, $CReal4(0.0), r4Pitch
  .endif
MethodEnd
