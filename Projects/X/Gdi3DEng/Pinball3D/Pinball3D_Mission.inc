; ==================================================================================================
; Title:      Pinball3D_Mission.inc
; Author:     G. Friedrich
; Version:    See Pinball3D.asm
; Purpose:    Missions and ranks, and the machines that belong to them: radar, containers and dock.
; Notes:      - The first mission starts with the first ball. The dock starts all others.
;             - A finished mission lights lamps in the ring around the planet. When all eight are lit, the
;               player gets the next rank and the lamps start again.
;             - Each rank asks for more hits in less time (MissionTable).
;             - When the time is over, the next mission is offered. So nobody has to stay at a mission
;               that is too difficult.
;             - Comet catch: two balls are parked in the store below the dock. When the third one is
;               launched, all three are in play. With the last ball the time is short.
;             - The time stands still while no ball is in play and while the dock holds the ball.
; ==================================================================================================

PINMISSION struc
  dGoal         DWORD     ?                             ;Hits for the lowest rank
  dGoalMore     DWORD     ?                             ;More hits for each rank
  r4Limit       REAL4     ?                             ;Time for the lowest rank, 0 = no limit [s]
  r4LimitLess   REAL4     ?                             ;Less time for each rank [s]
  dLamps        DWORD     ?                             ;Lamps that it lights in the ring
  dArrows       DWORD     ?                             ;Bit n = arrow n shows the way
  pName         POINTER   ?
  pText         POINTER   ?                             ;What the player has to do
PINMISSION ends

PINNOTE struc
  r4Wait        REAL4     ?                             ;Time after the last note [s], negative = end of the tune
  dSound        DWORD     ?                             ;SND_xxx
  r4Volume      REAL4     ?
  r4Pitch       REAL4     ?                             ;1 = C5 for SND_NOTE
PINNOTE ends

.const
CStr szMissionIce,    "First ice"
CStr szMissionCargo,  "Cargo run"
CStr szMissionRadar,  "Radar watch"
CStr szMissionTow,    "Tow job"
CStr szMissionStorm,  "Solar storm"
CStr szMissionComet,  "Comet catch"
CStr szDoIce,         "Hit the ice crushers"
CStr szDoCargo,       "Knock down the containers"
CStr szDoRadar,       "Spin the radar in the left lane"
CStr szDoTow,         "Drill ramp first, then the tug rail"
CStr szDoStorm,       "Hit all lit arrows"
CStr szDoComet,       "Park two balls in the dock"
CStr szDoCatch,       "Hit the comet with your balls"
CStr szRank0,         "Deckhand"
CStr szRank1,         "Loader"
CStr szRank2,         "Tug pilot"
CStr szRank3,         "Navigator"
CStr szRank4,         "Dock master"
CStr szRank5,         "Harbour Master"
align @WordSize
RankNames       POINTER   offset szRank0, offset szRank1, offset szRank2, offset szRank3, offset szRank4, offset szRank5
;                          Goal More Time  Less Lamps Arrows
MissionTable    PINMISSION {12, 3,   0.0,  0.0, 3,    0000000b, offset szMissionIce,   offset szDoIce}
                PINMISSION {6,  1,   0.0,  0.0, 4,    0001000b, offset szMissionCargo, offset szDoCargo}
                PINMISSION {25, 5,   60.0, 3.0, 4,    0000001b, offset szMissionRadar, offset szDoRadar}
                PINMISSION {2,  0,   20.0, 1.5, 4,    0000010b, offset szMissionTow,   offset szDoTow}
                PINMISSION {7,  0,   60.0, 2.0, 5,    1111111b, offset szMissionStorm, offset szDoStorm}
                PINMISSION {CATCH_PARK, 0, 0.0, 0.0, 8, 1000000b, offset szMissionComet, offset szDoComet}

;Harbour radio: noise, three beeps, noise
TuneRadio       PINNOTE   {0.00, SND_RADIO, 0.35, 1.0}, {0.14, SND_NOTE, 0.45, 1.682}, {0.13, SND_NOTE, 0.45, 1.682}
                PINNOTE   {0.13, SND_NOTE, 0.50, 2.245}, {0.32, SND_RADIO, 0.30, 1.2}, {-1.0, 0, 0.0, 0.0}
;C E G C
TuneDone        PINNOTE   {0.00, SND_NOTE, 0.55, 1.0}, {0.10, SND_NOTE, 0.55, 1.26}, {0.10, SND_NOTE, 0.55, 1.498}
                PINNOTE   {0.10, SND_NOTE, 0.65, 2.0}, {-1.0, 0, 0.0, 0.0}
;G C E G, E G
TuneRank        PINNOTE   {0.00, SND_NOTE, 0.60, 0.749}, {0.12, SND_NOTE, 0.60, 1.0}, {0.12, SND_NOTE, 0.60, 1.26}
                PINNOTE   {0.12, SND_NOTE, 0.65, 1.498}, {0.24, SND_NOTE, 0.60, 1.26}, {0.12, SND_NOTE, 0.70, 1.498}
                PINNOTE   {0.00, SND_NOTE, 0.60, 1.0}, {0.00, SND_NOTE, 0.60, 2.0}, {-1.0, 0, 0.0, 0.0}

.code
; --------------------------------------------------------------------------------------------------
; Macro:      GetMission
; Purpose:    Address of the present mission.
; Return:     xdi -> PINMISSION.

GetMission macro
  imul eax, [xsi].dMission, sizeof PINMISSION
  lea xdi, MissionTable
  add xdi, xax
endm

; --------------------------------------------------------------------------------------------------
; Method:     PinGame.StartMission
; Purpose:    Begin the mission that is offered.
; Arguments:  None.
; Return:     Nothing.

Method PinGame.StartMission, uses xbx xdi xsi
  local r4Rank:REAL4

  SetObject xsi
  GetMission
  mov [xsi].bMission, TRUE
  m2z [xsi].dDone
  mov eax, [xsi].dRank
  imul eax, [xdi].PINMISSION.dGoalMore
  add eax, [xdi].PINMISSION.dGoal
  mov [xsi].dGoal, eax
  cvtsi2ss xmm0, [xsi].dRank
  movss r4Rank, xmm0
  ;r4Limit = [xdi].PINMISSION.r4Limit - r4Rank*[xdi].PINMISSION.r4LimitLess
  movss xmm0, [xdi].PINMISSION.r4Limit
  movss xmm1, r4Rank
  mulss xmm1, [xdi].PINMISSION.r4LimitLess
  subss xmm0, xmm1
  movss [xsi].r4Limit, xmm0
  .if [xsi].dMission == MISSION_TOW
    m2z [xsi].r4Limit                                   ;The time begins after the first ramp
  .endif
  mov eax, [xdi].PINMISSION.dArrows
  xor ebx, ebx
  .while ebx < ARROWS
    mov ecx, eax
    and ecx, 1
    mov [xsi + 4*xbx].$Obj(PinGame).bArrow, ecx
    shr eax, 1
    inc ebx
  .endw
  .if [xsi].dMission == MISSION_COMET && [xsi].Table.dBalls > 1
    ;Several balls are in play already: directly to the comet
    mov [xsi].bCatch, TRUE
    mov eax, [xsi].dRank
    add eax, 5
    mov [xsi].dGoal, eax
    mov [xsi].bArrow[4*ARROW_DOCK], FALSE
    mov [xsi].bArrow[4*ARROW_COMET], TRUE
    m2m [xsi].r4Save, r4GmCatchSave, eax
    mov eax, PIN_BALLS
    sub eax, [xsi].Table.dBalls
    mov [xsi].dRelease, eax
    m2m [xsi].r4Release, $CReal4(2.5), eax              ;After the ball that is in the dock
  .endif
  OCall xsi.Say, $OfsCStr("Harbour radio: new mission"), $CReal4(3.0)
  OCall xsi.PlayTune, offset TuneRadio
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinGame.CountMission
; Purpose:    The ball has hit something that may belong to the mission.
; Arguments:  Arg1: MISSION_xxx, only this mission counts it.
;             Arg2: Number of hits. Tow job: ramp. Solar storm: ARROW_xxx.
; Return:     Nothing.

Method PinGame.CountMission, uses xdi xsi, dKind:DWORD, dNumber:DWORD
  local r4Rank:REAL4

  SetObject xsi
  mov eax, dKind
  .if [xsi].bMission == FALSE || eax != [xsi].dMission || [xsi].bTilt != FALSE
    ExitMethod
  .endif
  mov ecx, dNumber
  .if eax == MISSION_STORM
    .if [xsi + 4*xcx].$Obj(PinGame).bArrow == FALSE
      ExitMethod
    .endif
    mov [xsi + 4*xcx].$Obj(PinGame).bArrow, FALSE
    OCall xsi.PlaySound, SND_BELL, $CReal4(0.5), $CReal4(2.0)
    mov ecx, 1
  .elseif eax == MISSION_TOW
    .if ecx != [xsi].dDone                              ;The other ramp is the next one
      ExitMethod
    .endif
    .if ecx == 0
      GetMission
      cvtsi2ss xmm0, [xsi].dRank
      movss r4Rank, xmm0
      ;r4Limit = [xdi].PINMISSION.r4Limit - r4Rank*[xdi].PINMISSION.r4LimitLess
      movss xmm0, [xdi].PINMISSION.r4Limit
      movss xmm1, r4Rank
      mulss xmm1, [xdi].PINMISSION.r4LimitLess
      subss xmm0, xmm1
      movss [xsi].r4Limit, xmm0
      mov [xsi].bArrow[4*ARROW_DRILL], FALSE
      mov [xsi].bArrow[4*ARROW_TUG], TRUE
      OCall xsi.Say, $OfsCStr("Now the tug rail"), $CReal4(3.0)
    .endif
    mov ecx, 1
  .endif
  add [xsi].dDone, ecx
  mov eax, [xsi].dDone
  .if eax >= [xsi].dGoal && ([xsi].dMission != MISSION_COMET || [xsi].bCatch != FALSE)
    OCall xsi.EndMission, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinGame.EndMission
; Purpose:    The mission is finished or the time is over. Offer the next one.
; Arguments:  Arg1: TRUE = finished.
; Return:     Nothing.

Method PinGame.EndMission, uses xbx xdi xsi, bFinished:DWORD
  SetObject xsi
  GetMission
  mov [xsi].bMission, FALSE
  mov [xsi].bCatch, FALSE
  m2z [xsi].r4Limit
  xor eax, eax
  xor ebx, ebx
  .while ebx < ARROWS
    mov [xsi + 4*xbx].$Obj(PinGame).bArrow, eax
    inc ebx
  .endw
  .if bFinished == FALSE
    OCall xsi.Say, $OfsCStr("The time is over"), $CReal4(3.0)
    OCall xsi.PlaySound, SND_LOST, $CReal4(0.35), $CReal4(1.4)
  .else
    mov ebx, [xsi].dRank
    inc ebx
    imul ebx, ebx, 25000                                ;Points for the mission: more for a higher rank
    OCall xsi.AddScore, ebx
    mov eax, [xdi].PINMISSION.dLamps
    add [xsi].dRing, eax
    .if [xsi].dRing < RING_LAMPS
      OCall xsi.Say, $OfsCStr("Mission complete"), $CReal4(3.5)
      OCall xsi.PlayTune, offset TuneDone
    .else
      m2m [xsi].r4RankTime, $CReal4(4.0), eax
      imul ebx, ebx, 4                                  ;Four times the points of the mission
      OCall xsi.AddScore, ebx
      OCall xsi.PlayTune, offset TuneRank
      mov eax, [xsi].dRank
      .if eax < RANKS - 1
        inc [xsi].dRank
        mov [xsi].dRing, 0
        .if eax == RANKS - 2
          OCall xsi.Say, $OfsCStr("You are Harbour Master"), $CReal4(5.0)
          OCall xsi.AddScore, 1000000
          m2m [xsi].r4Bonus, r4GmBonusTime, eax
          mov eax, PIN_BALLS
          sub eax, [xsi].Table.dBalls
          mov [xsi].dRelease, eax
          m2m [xsi].r4Release, $CReal4(1.0), eax
        .else
          OCall xsi.Say, $OfsCStr("New rank"), $CReal4(5.0)
        .endif
      .else
        mov [xsi].dRing, 0
        OCall xsi.Say, $OfsCStr("The harbour thanks you"), $CReal4(5.0)
      .endif
    .endif
  .endif
  inc [xsi].dMission
  .if [xsi].dMission >= MISSIONS
    mov [xsi].dMission, 0
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinGame.UpdateMission
; Purpose:    Count the time of the mission.
; Arguments:  Arg1: Time step [s].
; Return:     Nothing.

Method PinGame.UpdateMission, uses xdi xsi, r4Step:REAL4
  SetObject xsi
  .if [xsi].bMission != FALSE && [xsi].dState == STATE_PLAY && [xsi].r4Limit != 0
    .if [xsi].Table.bDockBusy == FALSE || [xsi].Table.dBalls > 1
      CountDown [xsi].r4Limit, r4Step
      .if [xsi].r4Limit == 0
        .if [xsi].dMission == MISSION_TOW
          ;Back to the first ramp
          m2z [xsi].dDone
          mov [xsi].bArrow[4*ARROW_DRILL], TRUE
          mov [xsi].bArrow[4*ARROW_TUG], FALSE
          OCall xsi.Say, $OfsCStr("Too late. The drill ramp again"), $CReal4(3.0)
          OCall xsi.PlaySound, SND_LOST, $CReal4(0.3), $CReal4(1.6)
        .else
          OCall xsi.EndMission, FALSE
        .endif
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinGame.MoveMachines
; Purpose:    Spinner, dock, containers and tunes.
; Arguments:  Arg1: Time step [s].
; Return:     Nothing.

Method PinGame.MoveMachines, uses xbx xdi xsi, r4Step:REAL4
  local r4SpeedX:REAL4

  SetObject xsi
  ;Notes of a tune, several can start at the same time
  .if [xsi].pTune != NULL
    CountDown [xsi].r4Tune, r4Step
    .while [xsi].r4Tune == 0
      mov xdi, [xsi].pTune
      OCall xsi.PlaySound, [xdi].PINNOTE.dSound, [xdi].PINNOTE.r4Volume, [xdi].PINNOTE.r4Pitch
      add xdi, sizeof PINNOTE
      mov [xsi].pTune, xdi
      m2m [xsi].r4Tune, [xdi].PINNOTE.r4Wait, eax
      .if SDWORD ptr eax < 0
        m2z [xsi].pTune
        .break
      .endif
    .endw
  .endif

  ;Spinner: it stops with the plate upright
  ;If r4RadarSpeed > 0
  movss xmm0, $CReal4(0.0)
  comiss xmm0, [xsi].r4RadarSpeed
  .if CARRY?
    ;r4RadarSpeed = r4RadarSpeed*(1 - r4GmRadarStop*r4Step)
    movss xmm0, $CReal4(1.0)
    movss xmm1, r4GmRadarStop
    mulss xmm1, r4Step
    subss xmm0, xmm1
    mulss xmm0, [xsi].r4RadarSpeed
    movss [xsi].r4RadarSpeed, xmm0
    ;r4Radar = r4Radar + r4RadarSpeed*r4Step
    movss xmm0, [xsi].r4RadarSpeed
    mulss xmm0, r4Step
    addss xmm0, [xsi].r4Radar
    movss [xsi].r4Radar, xmm0
    ;If r4Radar >= r4GmPi
    movss xmm0, [xsi].r4Radar
    comiss xmm0, r4GmPi
    .if !CARRY?
      ;r4Radar = r4Radar - r4GmPi
      movss xmm0, [xsi].r4Radar
      subss xmm0, r4GmPi
      movss [xsi].r4Radar, xmm0
      OCall xsi.AddScore, 100
      OCall xsi.PlaySound, SND_RADAR, $CReal4(0.4), $CReal4(1.0)
      m2m [xsi].r4Flash[4*LAMP_ARROW0 + 4*ARROW_RADAR], $CReal4(0.05), eax
      OCall xsi.CountMission, MISSION_RADAR, 1
      ;If r4RadarSpeed < 4
      movss xmm0, [xsi].r4RadarSpeed
      comiss xmm0, $CReal4(4.0)
      .if CARRY?
        m2z [xsi].r4RadarSpeed
        m2z [xsi].r4Radar
      .endif
    .endif
    ;If r4RadarSpeed < 2.5
    movss xmm0, [xsi].r4RadarSpeed
    comiss xmm0, $CReal4(2.5)
    .if CARRY?
      m2m [xsi].r4RadarSpeed, $CReal4(2.5), eax         ;To the end of this half turn
      ;If r4Radar <= 0
      movss xmm0, $CReal4(0.0)
      comiss xmm0, [xsi].r4Radar
      .if !CARRY?
        m2z [xsi].r4RadarSpeed
      .endif
    .endif
  .endif

  ;Dock
  .if [xsi].r4DockTime != 0
    CountDown [xsi].r4DockTime, r4Step
    .if [xsi].r4DockTime == 0
      .if [xsi].bMission != FALSE && [xsi].dMission == MISSION_COMET && [xsi].bCatch == FALSE && [xsi].bTilt == FALSE && [xsi].Table.dBalls == 1
        OCall [xsi].Table::PinTable.Park
      .else
        invoke MtRandom, addr [xsi].dSeed, $CReal4(0.1), $CReal4(0.9)
        movss r4SpeedX, xmm0
        OCall [xsi].Table::PinTable.Eject, r4SpeedX, $CReal4(-10.0)
        OCall xsi.PlaySound, SND_LAUNCH, $CReal4(0.5), $CReal4(1.6)
      .endif
    .endif
  .endif

  ;More balls from the store
  .if [xsi].dRelease != 0
    CountDown [xsi].r4Release, r4Step
    .if [xsi].r4Release == 0
      invoke MtRandom, addr [xsi].dSeed, $CReal4(0.1), $CReal4(0.9)
      movss r4SpeedX, xmm0
      OCall [xsi].Table::PinTable.ReleaseBall, r4SpeedX, $CReal4(-10.0)
      .if eax != FALSE
        dec [xsi].dRelease
        m2m [xsi].r4Release, $CReal4(1.1), eax
        OCall xsi.PlaySound, SND_LAUNCH, $CReal4(0.5), $CReal4(1.6)
      .elseif [xsi].Table.dBalls >= PIN_BALLS
        mov [xsi].dRelease, 0
      .endif
    .endif
  .endif

  ;The containers come up when no ball is above them
  .if [xsi].r4CargoTime != 0
    CountDown [xsi].r4CargoTime, r4Step
    .if [xsi].r4CargoTime == 0
      lea xdi, [xsi].Table.Balls
      xor ebx, ebx
      .while ebx < [xsi].Table.dBalls
        ;If r4X > 4.9
        movss xmm0, $CReal4(4.9)
        comiss xmm0, [xdi].PINBALL.r4X
        .if CARRY?
          ;If r4X < 7
          movss xmm0, [xdi].PINBALL.r4X
          comiss xmm0, $CReal4(7.0)
          .if CARRY?
            ;If r4Y > 10.2
            movss xmm0, $CReal4(10.2)
            comiss xmm0, [xdi].PINBALL.r4Y
            .if CARRY?
              ;If r4Y < 11.8
              movss xmm0, [xdi].PINBALL.r4Y
              comiss xmm0, $CReal4(11.8)
              .if CARRY?
          m2m [xsi].r4CargoTime, $CReal4(0.1), eax
              .endif
            .endif
          .endif
        .endif
        add xdi, sizeof PINBALL
        inc ebx
      .endw
      .if [xsi].r4CargoTime == 0
        xor eax, eax
        mov [xsi].Table.bDown[0], eax
        mov [xsi].Table.bDown[4], eax
        mov [xsi].Table.bDown[8], eax
        OCall xsi.PlaySound, SND_CARGO, $CReal4(0.4), $CReal4(0.7)
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinGame.PlayTune
; Purpose:    Begin a sequence of sounds. PinGame.MoveMachines plays the notes.
; Arguments:  Arg1: -> PINNOTE array.
; Return:     Nothing.

Method PinGame.PlayTune, uses xsi, pNotes:POINTER
  SetObject xsi
  m2m [xsi].pTune, pNotes, xax
  m2z [xsi].r4Tune
MethodEnd
