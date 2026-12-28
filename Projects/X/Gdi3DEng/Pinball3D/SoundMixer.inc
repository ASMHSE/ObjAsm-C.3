; ==================================================================================================
; Title:      SoundMixer.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Purpose:    ObjAsm sound effect object: synthesized effects, mixed by an own thread into waveOut
;             buffers (44.1 kHz, 16 bit, stereo).
; Notes:      Version C.1.1, December 2026
;               - Effects without decay (loops) are not faded out at their end.
;             Version C.1.0, December 2026
;               - First release, taken out of DxSpaceGame. Same code as the SoundMixer.inc of
;                 that project, copied because the games use nothing of the DirectX folder.
;               - Init gets a table of SYNTH recipes and renders every effect into mono 16-bit
;                 samples, so a program needs no sound files. The noise has its own random
;                 generator, so the effects sound the same at every start and the random numbers
;                 of the program are not touched.
;               - Play starts an effect with volume, pan and pitch on a free voice; when all are
;                 busy, the oldest started one in turn is replaced. PlayLoop drives a looping effect
;                 (engine, wind, hum) on one of SNDM_LOOPS reserved voices.
;               - The mixer adds up to SNDM_VOICES voices in 32-bit integers, then packs them with
;                 saturation into 16-bit samples. The voices are guarded by a critical section,
;                 so all methods can be called from any thread.
;               - Without an audio device Init returns FALSE and all methods do nothing, so a
;                 program runs silently. Enable switches the sound off and on.
;               - Usage:
;                   mov pSound, $New(SoundMixer)
;                   OCall pSound::SoundMixer.Init, NULL, offset MySynthTable, MY_SOUND_COUNT
;                   OCall pSound::SoundMixer.Play, MY_BEEP, $CReal4(0.5), $CReal4(0.0), $CReal4(1.0)
;                   OCall pSound::SoundMixer.PlayLoop, 0, MY_ENGINE, r4Vol, $CReal4(0.0), r4Pitch
;                   ...
;                   Destroy pSound
; ==================================================================================================


% include &IncPath&Windows\mmsystem.inc
% includelib &LibPath&Windows\WinMM.lib

SNDM_RATE       equ   44100                             ;Samples per second
SNDM_BUFFERS    equ   4
SNDM_FRAMES     equ   384                               ;Frames per buffer (9 ms). Short: a flipper is heard at once
SNDM_VOICES     equ   32                                ;Sounds at the same time
SNDM_LOOPS      equ   4                                 ;Voices 0 .. SNDM_LOOPS-1: PlayLoop
SNDM_VOL_SHIFT  equ   10
SNDM_VOL_ONE    equ   1 shl SNDM_VOL_SHIFT              ;Voice volume 1.0

WAVE_SINE       equ   0
WAVE_SQUARE     equ   1
WAVE_SAW        equ   2
WAVE_TRIANGLE   equ   3

SYNTH struct                                            ;Recipe of a sound effect
  r4Dur         REAL4   ?                               ;Duration [s]
  dWave         DWORD   ?                               ;WAVE_xxx
  r4Freq0       REAL4   ?                               ;Frequency at the start [Hz]
  r4Freq1       REAL4   ?                               ;Frequency at the end (linear sweep)
  r4Tone        REAL4   ?                               ;Amount of the wave
  r4Noise       REAL4   ?                               ;Amount of white noise
  r4Cut0        REAL4   ?                               ;Low pass coefficient at the start (0..1)
  r4Cut1        REAL4   ?                               ;Low pass coefficient at the end
  r4Attack      REAL4   ?                               ;Rise time [s]
  r4Decay       REAL4   ?                               ;Exponential decay after the attack [1/s]
  r4Volume      REAL4   ?
SYNTH ends
PSYNTH typedef ptr SYNTH

SNDM_SOUND struct
  pData         POINTER ?                               ;Mono 16-bit samples
  dLength       DWORD   ?                               ;Samples
SNDM_SOUND ends

SNDM_VOICE struct
  pData         POINTER ?
  dLength       DWORD   ?
  dPos          DWORD   ?                               ;Sample index
  dFrac         DWORD   ?                               ;Fraction of the index (16 bits)
  dStep         DWORD   ?                               ;Index step per frame, 16.16 fixed point
  sdVolL        SDWORD  ?                               ;SNDM_VOL_ONE = 1.0
  sdVolR        SDWORD  ?
  dSound        DWORD   ?                               ;Index of the effect
  bLoop         DWORD   ?
  bActive       DWORD   ?
SNDM_VOICE ends

SNDM_BLOCK struct                                       ;Working memory of the mixer
  Voices        SNDM_VOICE  SNDM_VOICES dup(<>)
  WaveHdrs      WAVEHDR     SNDM_BUFFERS dup(<>)
  MixAcc        SDWORD      SNDM_FRAMES*2 dup(?)
  WaveData      WORD        SNDM_BUFFERS*SNDM_FRAMES*2 dup(?)
SNDM_BLOCK ends


; --------------------------------------------------------------------------------------------------
; Object:     SoundMixer
; Purpose:    Synthesized sound effects, mixed into a waveOut stream.

Object SoundMixer,, Primer
  RedefineMethod    Done
  RedefineMethod    Init,           POINTER, POINTER, DWORD   ;-> Owner, -> SYNTH table, count
  VirtualMethod     Enable,         DWORD
  VirtualMethod     PlayLoop,       DWORD, DWORD, REAL4, REAL4, REAL4
  VirtualMethod     Play,           DWORD, REAL4, REAL4, REAL4
  VirtualMethod     StopAll
  StaticMethod      Mix,            POINTER             ;Private, mixer thread

  DefineVariable    bReady,         DWORD,      FALSE   ;Device open, thread running
  DefineVariable    bEnabled,       DWORD,      TRUE
  DefineVariable    bQuit,          DWORD,      FALSE
  DefineVariable    bLockInit,      DWORD,      FALSE
  DefineVariable    hWaveOut,       HANDLE,     0
  DefineVariable    hEvent,         HANDLE,     0
  DefineVariable    hThread,        HANDLE,     0
  DefineVariable    dVoiceNext,     DWORD,      SNDM_LOOPS
  DefineVariable    dSeed,          DWORD,      2A9B4C1Dh
  DefineVariable    pSounds,        POINTER,    NULL    ;SNDM_SOUND array
  DefineVariable    dSounds,        DWORD,      0
  DefineVariable    pBlock,         POINTER,    NULL    ;SNDM_BLOCK
  DefineVariable    CritSect,       CRITICAL_SECTION, {}
ObjectEnd


.code
; --------------------------------------------------------------------------------------------------
; Procedure:  SndM_Synthesize
; Purpose:    Render a sound effect from its recipe.
; Arguments:  Arg1: -> SYNTH.
;             Arg2: -> SNDM_SOUND that receives the samples (allocated with MemAlloc).
;             Arg3: -> DWORD random seed.
; Return:     eax = TRUE if succeeded.

SndM_Synthesize proc uses xbx xdi xsi pSynth:POINTER, pSound:POINTER, pSeed:POINTER
  local dCount:DWORD, dIdx:DWORD, dAttack:DWORD, r4Phase:REAL4, r4LP:REAL4, r4Env:REAL4
  local r4K:REAL4, r4T:REAL4, r4Wave:REAL4, dSeed:DWORD

  mov xsi, pSynth
  mov xbx, pSound
  mov xax, pSeed
  m2m dSeed, DWORD ptr [xax], ecx
  ;Samples
  movss xmm0, [xsi].SYNTH.r4Dur
  mulss xmm0, $CReal4(44100.0)                          ;SNDM_RATE: seconds to samples
  cvttss2si eax, xmm0
  mov dCount, eax
  mov [xbx].SNDM_SOUND.dLength, eax
  add eax, eax
  MemAlloc xax, MEM_INIT_ZERO
  mov [xbx].SNDM_SOUND.pData, xax
  .if xax == NULL
    xor eax, eax
    ret
  .endif
  mov xdi, xax
  movss xmm0, [xsi].SYNTH.r4Attack
  mulss xmm0, $CReal4(44100.0)                          ;SNDM_RATE
  cvttss2si eax, xmm0
  mov dAttack, eax
  ;Decay per sample: k = exp(-decay / rate) = 1 + (2^(-decay / rate * log2(e)) - 1)
  movss xmm0, [xsi].SYNTH.r4Decay
  divss xmm0, $CReal4(-44100.0)                         ;-SNDM_RATE
  movss r4K, xmm0
  fld r4K
  fldl2e
  fmul
  f2xm1
  fld1
  fadd
  fstp r4K
  xor eax, eax
  mov r4Phase, eax
  mov r4LP, eax
  m2m r4Env, $CReal4(1.0), eax

  mov dIdx, 0
  .while TRUE
    mov eax, dIdx
    .break .if eax >= dCount
    ;t = i / count
    cvtsi2ss xmm0, dIdx
    cvtsi2ss xmm1, dCount
    divss xmm0, xmm1
    movss r4T, xmm0
    ;Phase += f / rate
    movss xmm1, [xsi].SYNTH.r4Freq1
    subss xmm1, [xsi].SYNTH.r4Freq0
    mulss xmm1, xmm0
    addss xmm1, [xsi].SYNTH.r4Freq0
    divss xmm1, $CReal4(44100.0)                        ;SNDM_RATE
    addss xmm1, r4Phase
    comiss xmm1, $CReal4(1.0)
    .if !CARRY?
      subss xmm1, $CReal4(1.0)
    .endif
    movss r4Phase, xmm1
    ;Wave -1 .. +1
    mov eax, [xsi].SYNTH.dWave
    .if eax == WAVE_SINE
      fld r4Phase
      fmul $CReal4(6.2831853)                           ;2*pi
      fsin
      fstp r4Wave
    .elseif eax == WAVE_SQUARE
      m2m r4Wave, $CReal4(1.0), ecx
      comiss xmm1, $CReal4(0.5)
      .if !CARRY?
        m2m r4Wave, $CReal4(-1.0), ecx
      .endif
    .elseif eax == WAVE_SAW
      addss xmm1, xmm1
      subss xmm1, $CReal4(1.0)
      movss r4Wave, xmm1
    .else
      subss xmm1, $CReal4(0.5)                          ;4 |phase - 0.5| - 1
      xorps xmm2, xmm2
      subss xmm2, xmm1
      maxss xmm1, xmm2
      mulss xmm1, $CReal4(4.0)
      subss xmm1, $CReal4(1.0)
      movss r4Wave, xmm1
    .endif
    ;Random number in [0, 1) (linear congruential generator)
    imul eax, dSeed, 1664525                            ;Constants from "Numerical Recipes"
    add eax, 1013904223
    mov dSeed, eax
    shr eax, 9                                          ;23 bit mantissa
    or eax, 3F800000h                                   ;[1, 2)
    movd xmm0, eax
    subss xmm0, $CReal4(1.0)
    ;x = tone * wave + noise * (2 rand - 1)
    addss xmm0, xmm0
    subss xmm0, $CReal4(1.0)
    mulss xmm0, [xsi].SYNTH.r4Noise
    movss xmm1, r4Wave
    mulss xmm1, [xsi].SYNTH.r4Tone
    addss xmm0, xmm1
    ;Low pass: lp += c (x - lp), c from Cut0 to Cut1
    movss xmm1, [xsi].SYNTH.r4Cut1
    subss xmm1, [xsi].SYNTH.r4Cut0
    mulss xmm1, r4T
    addss xmm1, [xsi].SYNTH.r4Cut0
    subss xmm0, r4LP
    mulss xmm0, xmm1
    addss xmm0, r4LP
    movss r4LP, xmm0
    ;Envelope: linear attack, then exponential decay
    mov eax, dIdx
    .if eax < dAttack
      cvtsi2ss xmm1, eax
      cvtsi2ss xmm2, dAttack
      divss xmm1, xmm2
    .else
      movss xmm1, r4Env
      mulss xmm1, r4K
      movss r4Env, xmm1
    .endif
    mulss xmm0, xmm1
    ;Fade out over the last 256 samples, but not a loop
    .if [xsi].SYNTH.r4Decay != 0
      mov eax, dCount
      sub eax, dIdx
      cvtsi2ss xmm1, eax
      mulss xmm1, $CReal4(0.00390625)
      minss xmm1, $CReal4(1.0)
      mulss xmm0, xmm1
    .endif
    mulss xmm0, [xsi].SYNTH.r4Volume
    minss xmm0, $CReal4(1.0)
    maxss xmm0, $CReal4(-1.0)
    mulss xmm0, $CReal4(32000.0)                        ;A little below the maximum of 32767
    cvtss2si eax, xmm0
    mov [xdi], ax
    add xdi, 2
    inc dIdx
  .endw
  mov xax, pSeed
  m2m DWORD ptr [xax], dSeed, ecx
  mov eax, TRUE
  ret
SndM_Synthesize endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SndM_SetVoice
; Purpose:    Set volume, pan and pitch of a voice (inside the lock).
; Arguments:  Arg1: -> SNDM_VOICE.
;             Arg2: Volume 0 .. 1.
;             Arg3: Pan -1 (left) .. +1 (right).
;             Arg4: Pitch (1 = original).
; Return:     Nothing.

SndM_SetVoice proc pVoice:POINTER, r4Vol:REAL4, r4Pan:REAL4, r4Pitch:REAL4
  mov xax, pVoice
  movss xmm0, r4Vol
  mulss xmm0, $CReal4(1024.0)                           ;SNDM_VOL_ONE
  movss xmm1, $CReal4(1.0)
  subss xmm1, r4Pan
  minss xmm1, $CReal4(1.0)
  mulss xmm1, xmm0
  cvttss2si ecx, xmm1
  mov [xax].SNDM_VOICE.sdVolL, ecx
  movss xmm1, $CReal4(1.0)
  addss xmm1, r4Pan
  minss xmm1, $CReal4(1.0)
  mulss xmm1, xmm0
  cvttss2si ecx, xmm1
  mov [xax].SNDM_VOICE.sdVolR, ecx
  movss xmm0, r4Pitch
  maxss xmm0, $CReal4(0.1)
  minss xmm0, $CReal4(8.0)
  mulss xmm0, $CReal4(65536.0)                          ;Step with a 16 bit fraction
  cvttss2si ecx, xmm0
  mov [xax].SNDM_VOICE.dStep, ecx
  ret
SndM_SetVoice endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SndM_Thread
; Purpose:    Mixer thread: refill the waveOut buffers that the device has played.
; Arguments:  Arg1: -> SoundMixer.
; Return:     eax = Zero.

SndM_Thread proc uses xbx xdi xsi pSelf:POINTER
  mov xsi, pSelf
  .while TRUE
    invoke WaitForSingleObject, [xsi].$Obj(SoundMixer).hEvent, INFINITE
    .break .if [xsi].$Obj(SoundMixer).bQuit != FALSE
    mov xbx, [xsi].$Obj(SoundMixer).pBlock
    lea xbx, [xbx].SNDM_BLOCK.WaveHdrs
    xor edi, edi
    .while edi < SNDM_BUFFERS
      .if [xbx].WAVEHDR.dwFlags & WHDR_DONE
        OCall xsi::SoundMixer.Mix, xbx
        invoke waveOutWrite, [xsi].$Obj(SoundMixer).hWaveOut, xbx, sizeof WAVEHDR
      .endif
      add xbx, sizeof WAVEHDR
      inc edi
    .endw
  .endw
  xor eax, eax
  ret
SndM_Thread endp

; --------------------------------------------------------------------------------------------------
; Method:     SoundMixer.Done
; Purpose:    Stop the mixer, close the device and free the effects.
; Arguments:  None.
; Return:     Nothing.

Method SoundMixer.Done, uses xbx xdi xsi
  SetObject xsi
  .if [xsi].bReady != FALSE
    mov [xsi].bQuit, TRUE
    invoke SetEvent, [xsi].hEvent
    invoke WaitForSingleObject, [xsi].hThread, 2000     ;[ms]
    invoke CloseHandle, [xsi].hThread
    mov [xsi].hThread, 0
    invoke waveOutReset, [xsi].hWaveOut
    mov xbx, [xsi].pBlock
    lea xbx, [xbx].SNDM_BLOCK.WaveHdrs
    xor edi, edi
    .while edi < SNDM_BUFFERS
      inc edi
      invoke waveOutUnprepareHeader, [xsi].hWaveOut, xbx, sizeof WAVEHDR
      add xbx, sizeof WAVEHDR
    .endw
    invoke waveOutClose, [xsi].hWaveOut
    mov [xsi].hWaveOut, 0
    mov [xsi].bReady, FALSE
  .endif
  .if [xsi].hEvent != 0
    invoke CloseHandle, [xsi].hEvent
    mov [xsi].hEvent, 0
  .endif
  .if [xsi].pSounds != NULL
    mov xbx, [xsi].pSounds
    xor edi, edi
    .while edi < [xsi].dSounds
      inc edi
      .if [xbx].SNDM_SOUND.pData != NULL
        MemFree [xbx].SNDM_SOUND.pData
      .endif
      add xbx, sizeof SNDM_SOUND
    .endw
    MemFree [xsi].pSounds
    mov [xsi].pSounds, NULL
  .endif
  .if [xsi].pBlock != NULL
    MemFree [xsi].pBlock
    mov [xsi].pBlock, NULL
  .endif
  .if [xsi].bLockInit != FALSE
    invoke DeleteCriticalSection, addr [xsi].CritSect
    mov [xsi].bLockInit, FALSE
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SoundMixer.Enable
; Purpose:    Switch the sound on or off. Off silences all voices.
; Arguments:  Arg1: TRUE = on, FALSE = off.
; Return:     Nothing.

Method SoundMixer.Enable, uses xsi, bOn:DWORD
  SetObject xsi
  mov eax, bOn
  mov [xsi].bEnabled, eax
  .if eax == FALSE
    OCall xsi.StopAll
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SoundMixer.Init
; Purpose:    Synthesize the effects, open the audio device and start the mixer.
; Arguments:  Arg1: -> Owner.
;             Arg2: -> SYNTH array.
;             Arg3: Number of SYNTH entries = number of effects.
; Return:     eax = TRUE if the sound works.

Method SoundMixer.Init, uses xbx xdi xsi, pOwner:POINTER, pSynths:POINTER, dCount:DWORD
  local Wfx:WAVEFORMATEX

  SetObject xsi
  ACall xsi.Init, pOwner
  invoke InitializeCriticalSection, addr [xsi].CritSect
  mov [xsi].bLockInit, TRUE
  mov [xsi].pBlock, $MemAlloc(sizeof SNDM_BLOCK, MEM_INIT_ZERO)
  .if xax == NULL
    xor eax, eax
    ExitMethod
  .endif
  ;The effects
  mov eax, dCount
  imul eax, sizeof SNDM_SOUND
  mov [xsi].pSounds, $MemAlloc(xax, MEM_INIT_ZERO)
  .if xax == NULL
    xor eax, eax
    ExitMethod
  .endif
  m2m [xsi].dSounds, dCount, eax
  mov xbx, pSynths
  mov xdi, [xsi].pSounds
  .while dCount > 0
    invoke SndM_Synthesize, xbx, xdi, addr [xsi].dSeed
    add xbx, sizeof SYNTH
    add xdi, sizeof SNDM_SOUND
    dec dCount
  .endw

  mov [xsi].hEvent, $invoke(CreateEvent, NULL, FALSE, FALSE, NULL)
  mov Wfx.wFormatTag, WAVE_FORMAT_PCM
  mov Wfx.nChannels, 2
  mov Wfx.nSamplesPerSec, SNDM_RATE
  mov Wfx.nAvgBytesPerSec, SNDM_RATE*4
  mov Wfx.nBlockAlign, 4
  mov Wfx.wBitsPerSample, 16
  mov Wfx.cbSize, 0
  invoke waveOutOpen, addr [xsi].hWaveOut, WAVE_MAPPER, addr Wfx, [xsi].hEvent, 0, CALLBACK_EVENT
  .if eax != MMSYSERR_NOERROR
    mov [xsi].hWaveOut, 0
    xor eax, eax
    ExitMethod
  .endif
  invoke WaitForSingleObject, [xsi].hEvent, 100         ;WOM_OPEN

  ;Queue all buffers with silence; the thread refills them when they are done
  mov xbx, [xsi].pBlock
  lea xdi, [xbx].SNDM_BLOCK.WaveData
  lea xbx, [xbx].SNDM_BLOCK.WaveHdrs
  mov dCount, 0
  .while dCount < SNDM_BUFFERS
    inc dCount
    mov [xbx].WAVEHDR.lpData, xdi
    mov [xbx].WAVEHDR.dwBufferLength, SNDM_FRAMES*4
    mov [xbx].WAVEHDR.dwFlags, 0
    invoke waveOutPrepareHeader, [xsi].hWaveOut, xbx, sizeof WAVEHDR
    invoke waveOutWrite, [xsi].hWaveOut, xbx, sizeof WAVEHDR
    add xbx, sizeof WAVEHDR
    add xdi, SNDM_FRAMES*4
  .endw
  mov [xsi].bQuit, FALSE
  mov [xsi].hThread, $invoke(CreateThread, NULL, 0, offset SndM_Thread, xsi, 0, NULL)
  invoke SetThreadPriority, [xsi].hThread, THREAD_PRIORITY_ABOVE_NORMAL
  mov [xsi].bReady, TRUE
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SoundMixer.PlayLoop
; Purpose:    Drive a looping effect on a reserved voice. The effect starts when the volume
;             becomes > 0 and stops when it is 0. Call it every frame to follow volume and pitch.
; Arguments:  Arg1: Loop voice 0 .. SNDM_LOOPS - 1.
;             Arg2: Effect index.
;             Arg3: Volume 0 .. 1 (0 stops it).
;             Arg4: Pan -1 (left) .. +1 (right).
;             Arg5: Pitch (1 = original).
; Return:     Nothing.

Method SoundMixer.PlayLoop, uses xbx xsi, dSlot:DWORD, dSound:DWORD, r4Vol:REAL4, r4Pan:REAL4, \
                                     r4Pitch:REAL4
  SetObject xsi
  mov eax, dSlot
  mov ecx, dSound
  .if [xsi].bReady == FALSE || eax >= SNDM_LOOPS || ecx >= [xsi].dSounds
    ExitMethod
  .endif
  imul eax, sizeof SNDM_VOICE
  mov xbx, [xsi].pBlock
  add xbx, xax                                          ;-> SNDM_BLOCK.Voices[dSlot]
  invoke EnterCriticalSection, addr [xsi].CritSect
  xorps xmm0, xmm0
  .if [xsi].bEnabled == FALSE
    movss r4Vol, xmm0
  .endif
  movss xmm1, r4Vol
  comiss xmm1, xmm0
  .if ZERO? || CARRY?
    mov [xbx].SNDM_VOICE.bActive, FALSE
  .else
    mov eax, dSound
    .if [xbx].SNDM_VOICE.bActive == FALSE || eax != [xbx].SNDM_VOICE.dSound
      mov [xbx].SNDM_VOICE.bActive, FALSE
      mov [xbx].SNDM_VOICE.dSound, eax
      imul eax, sizeof SNDM_SOUND
      mov xcx, [xsi].pSounds
      add xcx, xax
      m2m [xbx].SNDM_VOICE.pData, [xcx].SNDM_SOUND.pData, xax
      m2m [xbx].SNDM_VOICE.dLength, [xcx].SNDM_SOUND.dLength, eax
      mov [xbx].SNDM_VOICE.dPos, 0
      mov [xbx].SNDM_VOICE.dFrac, 0
      mov [xbx].SNDM_VOICE.bLoop, TRUE
      .if [xbx].SNDM_VOICE.pData != NULL
        mov [xbx].SNDM_VOICE.bActive, TRUE
      .endif
    .endif
    invoke SndM_SetVoice, xbx, r4Vol, r4Pan, r4Pitch
  .endif
  invoke LeaveCriticalSection, addr [xsi].CritSect
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SoundMixer.Mix
; Purpose:    Mix the active voices into a waveOut buffer (private, called by the mixer thread).
; Arguments:  Arg1: -> WAVEHDR.
; Return:     Nothing.

Method SoundMixer.Mix, uses xbx xdi xsi, pHdr:POINTER
  local dVoice:DWORD, pSamples:POINTER, pAcc:POINTER

  SetObject xsi
  mov xax, [xsi].pBlock
  lea xax, [xax].SNDM_BLOCK.MixAcc
  mov pAcc, xax
  invoke MemZero, pAcc, SNDM_FRAMES*2*sizeof SDWORD
  invoke EnterCriticalSection, addr [xsi].CritSect
  mov xbx, [xsi].pBlock                                 ;-> SNDM_BLOCK.Voices
  mov dVoice, 0
  .while dVoice < SNDM_VOICES
    .if [xbx].SNDM_VOICE.bActive != FALSE
      m2m pSamples, [xbx].SNDM_VOICE.pData, xax
      mov xdi, pAcc
      mov ecx, SNDM_FRAMES
      .repeat
        mov eax, [xbx].SNDM_VOICE.dPos
        mov xdx, pSamples
        movsx eax, WORD ptr [xdx + xax*2]
        mov edx, eax
        imul eax, [xbx].SNDM_VOICE.sdVolL
        add [xdi], eax
        imul edx, [xbx].SNDM_VOICE.sdVolR
        add [xdi + 4], edx
        add xdi, 8
        mov eax, [xbx].SNDM_VOICE.dFrac
        add eax, [xbx].SNDM_VOICE.dStep
        mov edx, eax
        shr edx, 16
        and eax, 0FFFFh                                 ;Fraction
        mov [xbx].SNDM_VOICE.dFrac, eax
        add edx, [xbx].SNDM_VOICE.dPos
        .if edx >= [xbx].SNDM_VOICE.dLength
          .if [xbx].SNDM_VOICE.bLoop != FALSE
            sub edx, [xbx].SNDM_VOICE.dLength
          .else
            mov [xbx].SNDM_VOICE.bActive, FALSE
            .break
          .endif
        .endif
        mov [xbx].SNDM_VOICE.dPos, edx
        dec ecx
      .until ZERO?
    .endif
    add xbx, sizeof SNDM_VOICE
    inc dVoice
  .endw
  invoke LeaveCriticalSection, addr [xsi].CritSect

  ;32-bit sums to 16-bit samples with saturation, 8 at a time
  mov xsi, pAcc
  mov xbx, pHdr
  mov xdi, [xbx].WAVEHDR.lpData
  mov ecx, SNDM_FRAMES*2/8
  .repeat
    movdqu xmm0, XMMWORD ptr [xsi]
    movdqu xmm1, XMMWORD ptr [xsi + 16]
    psrad xmm0, SNDM_VOL_SHIFT
    psrad xmm1, SNDM_VOL_SHIFT
    packssdw xmm0, xmm1
    movdqu XMMWORD ptr [xdi], xmm0
    add xsi, 32                                         ;8 values of 4 bytes
    add xdi, 16
    dec ecx
  .until ZERO?
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SoundMixer.Play
; Purpose:    Start a sound effect. When all voices are busy, the next one in turn is replaced.
; Arguments:  Arg1: Effect index.
;             Arg2: Volume 0 .. 1.
;             Arg3: Pan -1 (left) .. +1 (right).
;             Arg4: Pitch (1 = original).
; Return:     eax = Voice index or -1 if not played.

Method SoundMixer.Play, uses xbx xdi xsi, dSound:DWORD, r4Vol:REAL4, r4Pan:REAL4, r4Pitch:REAL4
  SetObject xsi
  mov eax, dSound
  .if [xsi].bReady == FALSE || [xsi].bEnabled == FALSE || eax >= [xsi].dSounds
    mov eax, -1
    ExitMethod
  .endif
  invoke EnterCriticalSection, addr [xsi].CritSect
  ;A free voice, else the next one in turn (the first SNDM_LOOPS voices are for PlayLoop)
  mov xbx, [xsi].pBlock
  add xbx, SNDM_LOOPS*sizeof SNDM_VOICE
  mov edi, SNDM_LOOPS
  .while edi < SNDM_VOICES
    .break .if [xbx].SNDM_VOICE.bActive == FALSE
    add xbx, sizeof SNDM_VOICE
    inc edi
  .endw
  .if edi >= SNDM_VOICES
    mov eax, [xsi].dVoiceNext
    inc eax
    .if eax >= SNDM_VOICES
      mov eax, SNDM_LOOPS
    .endif
    mov [xsi].dVoiceNext, eax
    mov edi, eax
    imul eax, sizeof SNDM_VOICE
    mov xbx, [xsi].pBlock
    add xbx, xax
  .endif
  mov eax, dSound
  mov [xbx].SNDM_VOICE.dSound, eax
  imul eax, sizeof SNDM_SOUND
  mov xcx, [xsi].pSounds
  add xcx, xax
  m2m [xbx].SNDM_VOICE.pData, [xcx].SNDM_SOUND.pData, xax
  m2m [xbx].SNDM_VOICE.dLength, [xcx].SNDM_SOUND.dLength, eax
  mov [xbx].SNDM_VOICE.dPos, 0
  mov [xbx].SNDM_VOICE.dFrac, 0
  mov [xbx].SNDM_VOICE.bLoop, FALSE
  invoke SndM_SetVoice, xbx, r4Vol, r4Pan, r4Pitch
  .if [xbx].SNDM_VOICE.pData != NULL
    mov [xbx].SNDM_VOICE.bActive, TRUE
  .else
    mov edi, -1
  .endif
  invoke LeaveCriticalSection, addr [xsi].CritSect
  mov eax, edi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SoundMixer.StopAll
; Purpose:    Silence all voices.
; Arguments:  None.
; Return:     Nothing.

Method SoundMixer.StopAll, uses xsi
  SetObject xsi
  .if [xsi].bReady != FALSE
    invoke EnterCriticalSection, addr [xsi].CritSect
    mov xcx, [xsi].pBlock
    xor eax, eax
    .while eax < SNDM_VOICES
      mov [xcx].SNDM_VOICE.bActive, FALSE
      add xcx, sizeof SNDM_VOICE
      inc eax
    .endw
    invoke LeaveCriticalSection, addr [xsi].CritSect
  .endif
MethodEnd
