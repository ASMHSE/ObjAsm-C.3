; ==================================================================================================
; Title:      RadioPlayer.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm RadioPlayer object: plays one internet stream with BASS.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             - Threads: all methods are called by the GUI thread. The connection is made by a
;               worker thread that only posts its result. BASS calls the RadioSync procedures in
;               its own thread, which also only post a message. So hStream and dRequest need no lock.
;             - Each Open and Stop increments dRequest. A result with an older number is stale and
;               its stream is released.
;             - Equalizer: one parametric equalizer of BASS (DirectX) for each band. Boosted bands would
;               exceed the range of the samples, so the level before them is reduced by the peak of the
;               whole curve (EqLevel). The volume of the user (SetVolume) comes later and is not changed.
; ==================================================================================================


RADIO_TIMEOUT     equ   10000                           ;Connection timeout in ms
RADIO_READTIMEOUT equ   20000                           ;Close a connection without data after ms
RADIO_EXITWAIT    equ   12000                           ;Wait for pending workers at exit in ms

;RadioPlayer.dState
RPS_STOPPED       equ   0
RPS_CONNECTING    equ   1
RPS_PLAYING       equ   2

EQ_BANDS          equ   10
EQ_MAX            equ   12                              ;Range of a band: -12..12 dB. BASS allows 15
EQ_POINTS         equ   2*EQ_BANDS - 1

RADIO_JOB struct
  pPending        POINTER   ?                           ;-> DWORD: number of running workers
  hNotify         HWND      ?
  dRequest        DWORD     ?
  pRequest        POINTER   ?                           ;-> DWORD: present request
  cURL            CHRW      MAX_URL_CHARS dup(?)
RADIO_JOB ends

RADIO_OPEN struct                                       ;See RadioOpenURL
  pURL            POINTER   ?
  dFlags          DWORD     ?                           ;Flags of BASS_StreamCreateURL
  dUser           DWORD     ?                           ;For BASS_StreamCancel
  pNumber         POINTER   ?                           ;-> DWORD: if it is not dNumber any more, or if
  dNumber         DWORD     ?
  pStop           POINTER   ?                           ;-> DWORD that is not 0, nobody is waiting. NULL is allowed
  hNotify         HWND      ?                           ;Receives WM_RADIO_SLOW with dNumber, or 0
RADIO_OPEN ends
PRADIO_OPEN typedef ptr RADIO_OPEN


; --------------------------------------------------------------------------------------------------
; Object:     RadioPlayer
; Purpose:    Play an internet stream.

Object RadioPlayer,, Primer
  RedefineMethod    Done
  StaticMethod      EqApply
  StaticMethod      EqLevel
  StaticMethod      EqRemove
  VirtualMethod     EqSet,          POINTER, DWORD              ;-> EQ_BANDS SDWORDs in dB, TRUE = on
  VirtualMethod     GetBitrate
  VirtualMethod     GetBuffering
  VirtualMethod     GetSpectrum,    POINTER                     ;-> 512 REAL4
  VirtualMethod     GetStation,     PSTRING, DWORD              ;-> Buffer, characters
  VirtualMethod     GetTitle,       PSTRING, DWORD              ;-> Buffer, characters
  RedefineMethod    Init,           POINTER, HWND               ;-> Owner, notification window
  VirtualMethod     OnFailed,       DWORD                       ;Request number
  VirtualMethod     OnOpened,       DWORD, DWORD                ;Request number, stream
  VirtualMethod     Open,           PSTRING                     ;-> URL
  VirtualMethod     SetShortBuffer, DWORD                       ;TRUE = changes are heard sooner
  StaticMethod      SetMute,        DWORD                       ;TRUE = silent
  VirtualMethod     SetVolume,      DWORD                       ;0..100
  StaticMethod      Setup
  VirtualMethod     Stop

  DefineVariable    hNotify,        HWND,       0
  DefineVariable    pOutput,        POINTER,    NULL            ;-> RadioOutput
  DefineVariable    hStream,        DWORD,      0
  DefineVariable    dState,         DWORD,      RPS_STOPPED
  DefineVariable    dRequest,       DWORD,      0
  DefineVariable    dVolume,        DWORD,      50
  DefineVariable    dMuted,         DWORD,      FALSE
  DefineVariable    dReady,         DWORD,      FALSE           ;BASS_Init succeeded
  DefineVariable    dHls,           DWORD,      FALSE           ;HANDLE of the HLS add-on, 0 = not loaded
  DefineVariable    dEqOn,          DWORD,      FALSE
  DefineVariable    dEqError,       DWORD,      BASS_OK         ;Error of the present stream
  DefineVariable    dEqRate,        DWORD,      0               ;Sample rate of the present stream
  DefineVariable    rEqLevel,       REAL4,      1.0             ;Level before the bands
  DefineVariable    dShortBuffer,   DWORD,      FALSE
  DefineVariable    sdEqGains,      SDWORD,     EQ_BANDS dup(0) ;dB
  DefineVariable    dEqFX,          DWORD,      EQ_BANDS dup(0) ;Effect HANDLEs of the present stream
  DefineVariable    dPending,       DWORD,      0               ;Running workers (interlocked)
ObjectEnd


TagId3            proto :POINTER, :PSTRING, :DWORD       ;See RadioTitle.inc
RadioOpenURL      proto :PRADIO_OPEN                    ;See RadioRelay.inc
RadioIsLive       proto :PRADIO_OPEN

.const
;Center frequencies in Hz. BASS allows 80 to 16000 Hz, but not more than a third of the sample rate.
;With 44100 Hz, the rate of most stations, the limit is 14700 Hz
EqBands           dd      80, 140, 250, 450, 800, 1400, 2500, 4500, 8000, 14000
r4EqBandwidth     REAL4   10.0                          ;Semitones, about the distance of the bands
r4EqHalfZ         REAL4   0.20833333                    ;10/48, see EqLevel
r4EqReserve       REAL4   0.944                         ;-0.5 dB, for peaks between the EqPoints
;Frequencies where the curve is calculated: the bands and the middle between them
EqPoints          REAL4   80.0, 105.83, 140.0, 187.083, 250.0, 335.41, 450.0
                  REAL4   600.0, 800.0, 1058.3, 1400.0, 1870.83, 2500.0, 3354.1
                  REAL4   4500.0, 6000.0, 8000.0, 10583, 14000.0
;10^(dB/20) for -12..12 dB
EqAmp             REAL4   0.251189, 0.281838, 0.316228, 0.354813, 0.398107, 0.446684, 0.501187
                  REAL4   0.562341, 0.630957, 0.707946, 0.794328, 0.891251, 1.0, 1.12202
                  REAL4   1.25893, 1.41254, 1.58489, 1.77828, 1.99526, 2.23872, 2.51189
                  REAL4   2.81838, 3.16228, 3.54813, 3.98107
r4One             REAL4   1.0
r4ShortBuffer     REAL4   0.2                           ;Seconds of playback buffer
r4LongBuffer      REAL4   0.5                           ;Default of BASS
szTagStreamTitle  db    "StreamTitle='", 0              ;BASS tags are ANSI or UTF-8 strings
szTagTitleEnd     db    "';", 0
szTagIcyName      db    "icy-name:", 0
szTagArtist       db    "ARTIST=", 0
szTagTitle        db    "TITLE=", 0

.code
; ==================================================================================================
;    Helper procedures
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedures: RadioSyncMeta, RadioSyncEnd, RadioSyncStall
; Purpose:    BASS SYNCPROCs. Called by a BASS thread, they only post a message.
; Arguments:  Arg1: Sync HANDLE.
;             Arg2: Stream.
;             Arg3: Sync data.
;             Arg4: -> RadioPlayer.
; Return:     Nothing.

RadioSyncMeta proc uses xbx xsi hSync:DWORD, dChannel:DWORD, dData:DWORD, pPlayer:POINTER
  mov xsi, pPlayer
  mov ebx, dChannel
  invoke PostMessage, [xsi].$Obj(RadioPlayer).hNotify, WM_RADIO_META, xbx, 0
  ret
RadioSyncMeta endp

RadioSyncEnd proc uses xbx xsi hSync:DWORD, dChannel:DWORD, dData:DWORD, pPlayer:POINTER
  mov xsi, pPlayer
  mov ebx, dChannel
  invoke PostMessage, [xsi].$Obj(RadioPlayer).hNotify, WM_RADIO_END, xbx, 0
  ret
RadioSyncEnd endp

RadioSyncStall proc uses xbx xsi hSync:DWORD, dChannel:DWORD, dData:DWORD, pPlayer:POINTER
  mov xsi, pPlayer
  mov ebx, dChannel
  invoke PostMessage, [xsi].$Obj(RadioPlayer).hNotify, WM_RADIO_STALL, xbx, 0
  ret
RadioSyncStall endp

; --------------------------------------------------------------------------------------------------
; Procedure:  RadioWorker
; Purpose:    Worker thread: connect to the station and post the result.
; Arguments:  Arg1: -> RADIO_JOB, released here.
; Return:     eax = 0.

RadioWorker proc uses xbx xdi xsi pJob:POINTER
  local Open_:RADIO_OPEN

  mov xsi, pJob
  assume xsi:ptr RADIO_JOB
  mov ebx, [xsi].dRequest
  lea xax, [xsi].cURL
  mov Open_.pURL, xax
  mov Open_.dFlags, BASS_STREAM_BLOCK or BASS_UNICODE
  mov Open_.dUser, ebx
  m2m Open_.pNumber, [xsi].pRequest, xax
  mov Open_.dNumber, ebx
  m2z Open_.pStop
  m2m Open_.hNotify, [xsi].hNotify, xax
  invoke RadioOpenURL, addr Open_
  mov edi, eax
  .if edi != 0
    invoke PostMessage, [xsi].hNotify, WM_RADIO_OPENED, xbx, xdi
    .if eax == 0                                        ;The window is gone
      invoke BASS_StreamFree, edi
    .endif
  .else
    invoke BASS_ErrorGetCode                            ;The error code belongs to this thread
    mov edi, eax
    invoke PostMessage, [xsi].hNotify, WM_RADIO_FAILED, xbx, xdi
  .endif
  mov xbx, [xsi].pPending
  assume xsi:NOTHING
  MemFree xsi
  lock dec DWORD ptr [xbx]                              ;Last access to the player
  xor eax, eax
  ret
RadioWorker endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TagToText
; Purpose:    Convert a tag string to WIDE. Stations send UTF-8 or, mostly older ones, ANSI.
; Arguments:  Arg1: -> Source string.
;             Arg2: Number of BYTEs, or -1 for a zero terminated string.
;             Arg3: -> Destination buffer.
;             Arg4: Buffer size in characters.
; Return:     Nothing. The destination is always zero terminated.

TagToText proc uses xbx xdi pTag:POINTER, sdBytes:SDWORD, pBuffer:POINTER, dChars:DWORD
  mov xdi, pBuffer
  mov ebx, dChars
  dec ebx                                               ;Room for the ZTC
  m2z CHRW ptr [xdi]
  .if sdBytes == -1
    invoke StrLengthA, pTag
    mov sdBytes, eax
  .endif
  .if sdBytes > ebx                                     ;1 BYTE gives 1 character or less
    mov sdBytes, ebx
    mov xcx, pTag
    mov eax, ebx
    .while eax != 0                                     ;Do not cut a UTF-8 character
      mov dl, [xcx + xax]
      and dl, 0C0h
      .break .if dl != 80h
      dec eax
    .endw
    .if eax != 0
      mov sdBytes, eax
    .endif
  .endif
  .if sdBytes != 0
    invoke MultiByteToWideChar, CP_UTF8, MB_ERR_INVALID_CHARS, pTag, sdBytes, pBuffer, ebx
    .if eax == 0
      invoke MultiByteToWideChar, 1252, 0, pTag, sdBytes, pBuffer, ebx
    .endif
    mov ecx, eax
    m2z CHRW ptr [xdi + sizeof(CHRW)*xcx]
  .endif
  ret
TagToText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TagFind
; Purpose:    Find an entry of a series of zero terminated strings, e.g. "TITLE=".
; Arguments:  Arg1: -> Series, ends with an empty string. NULL is allowed.
;             Arg2: -> ANSI key.
; Return:     xax -> Text after the key, or NULL if not found.

TagFind proc uses xbx xdi xsi pTags:POINTER, pKey:POINTER
  mov xsi, pTags
  xor ebx, ebx
  .if xsi != NULL
    invoke StrLengthA, pKey
    mov edi, eax                                        ;edi = key length
    .while CHRA ptr [xsi] != 0
      invoke StrCICompA, xsi, pKey, edi
      .if eax == 0
        lea xbx, [xsi + xdi]
        .break
      .endif
      invoke StrLengthA, xsi
      mov eax, eax
      lea xsi, [xsi + xax + 1]
    .endw
  .endif
  mov xax, xbx
  ret
TagFind endp


; ==================================================================================================
;    RadioPlayer implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     RadioPlayer.Done
; Purpose:    Stop, wait for the pending workers and release BASS.
; Arguments:  None.
; Return:     Nothing.

Method RadioPlayer.Done, uses xbx xsi
  SetObject xsi
  OCall xsi.Stop                                        ;Cancels a pending connection
  xor ebx, ebx
  .while [xsi].dPending != 0 && ebx < RADIO_EXITWAIT/10
    mov eax, [xsi].dRequest
    dec eax
    invoke BASS_StreamCancel, xax                       ;The worker could be between two attempts
    invoke Sleep, 10
    inc ebx
  .endw
  .if [xsi].dPending == 0 && [xsi].dReady != FALSE      ;Otherwise the process end releases it
    invoke BASS_PluginFree, 0
    invoke BASS_SetConfigPtr, BASS_CONFIG_DEV_NOTIFY, NULL
    mov ebx, 1
    .while ebx < 64                                     ;All devices
      invoke BASS_SetDevice, ebx
      .if eax != FALSE
        invoke BASS_Free                                ;Also releases streams nobody received
      .endif
      inc ebx
    .endw
    mov [xsi].dReady, FALSE
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioPlayer.EqApply
; Purpose:    Bring the effects of the present stream up to date. If one fails, all are removed and the
;             stream plays without the equalizer, see dEqError.
; Arguments:  None.
; Return:     Nothing.

Method RadioPlayer.EqApply, uses xbx xdi xsi
  local Info:BASS_CHANNELINFO, Param:BASS_DX8_PARAMEQ, rOldLevel:REAL4

  SetObject xsi
  .if [xsi].hStream == 0
    mov [xsi].dEqError, BASS_OK
    mov [xsi].dEqRate, 0
    ExitMethod
  .endif
  .if [xsi].dEqOn == FALSE
    OCall xsi.EqRemove
    mov [xsi].dEqError, BASS_OK
    ExitMethod
  .endif

  m2z [xsi].dEqRate
  invoke BASS_ChannelGetInfo, [xsi].hStream, addr Info
  .if eax != FALSE
    m2m [xsi].dEqRate, Info.freq, eax
  .endif
  m2m rOldLevel, [xsi].rEqLevel, eax
  OCall xsi.EqLevel
  movss xmm0, [xsi].rEqLevel
  comiss xmm0, rOldLevel
  .if CARRY?                                            ;Lower: before the bands are raised
    invoke BASS_ChannelSetAttribute, [xsi].hStream, BASS_ATTRIB_VOLDSP, [xsi].rEqLevel
    .if eax == FALSE
      jmp @@Failed
    .endif
  .endif

  xor ebx, ebx
  lea xdi, [xsi].dEqFX
  .while ebx < EQ_BANDS
    lea xcx, EqBands
    mov eax, [xcx + sizeof(DWORD)*xbx]
    cvtsi2ss xmm0, eax
    movss Param.fCenter, xmm0
    lea eax, [eax + 2*eax]
    .if eax <= [xsi].dEqRate || [xsi].dEqRate == 0      ;Otherwise this band is not possible
      .if DWORD ptr [xdi] == 0 && [xsi].sdEqGains[xbx*sizeof(SDWORD)] != 0
        invoke BASS_ChannelSetFX, [xsi].hStream, BASS_FX_DX8_PARAMEQ, 0
        test eax, eax
        jz @@Failed
        mov [xdi], eax
      .endif
      .if DWORD ptr [xdi] != 0
        m2m Param.fBandwidth, r4EqBandwidth, eax
        cvtsi2ss xmm0, [xsi].sdEqGains[xbx*sizeof(SDWORD)]
        movss Param.fGain, xmm0
        invoke BASS_FXSetParameters, DWORD ptr [xdi], addr Param
        test eax, eax
        jz @@Failed
      .endif
    .endif
    add xdi, sizeof(DWORD)
    inc ebx
  .endw
  invoke BASS_ChannelSetAttribute, [xsi].hStream, BASS_ATTRIB_VOLDSP, [xsi].rEqLevel
  test eax, eax
  jz @@Failed
  mov [xsi].dEqError, BASS_OK
  ExitMethod

@@Failed:
  invoke BASS_ErrorGetCode
  .if eax == BASS_OK
    dec eax                                             ;Unknown
  .endif
  mov ebx, eax
  OCall xsi.EqRemove
  mov [xsi].dEqError, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioPlayer.EqLevel
; Purpose:    Calculate the level before the bands, so that the peak of the whole curve stays below 0 dB.
; Arguments:  None.
; Return:     rEqLevel.
; Note:       The effect is a digital peaking filter. With w = 2*pi*center/rate, A = 10^(dB/40),
;             x = tan(pi*frequency/rate) / tan(w/2) and
;             1/Q = 2^z - 2^-z, z = bandwidth/24 * w/sin(w), its gain is
;               |H|^2 = ((1 - x^2)^2 + (x*A/Q)^2) / ((1 - x^2)^2 + (x/(A*Q))^2)
;             This agrees with the measured response of the effect within 0.01 dB.

Method RadioPlayer.EqLevel, uses xbx xdi xsi
  local rPeak:REAL4, rPoint:REAL4, dFreq:DWORD, dRate:DWORD, dUsed:DWORD
  local rTan2[EQ_BANDS]:REAL4, rInvQ2[EQ_BANDS]:REAL4

  SetObject xsi
  mov eax, [xsi].dEqRate
  .if eax == 0
    mov eax, 44100
  .endif
  mov dRate, eax
  mov dUsed, FALSE

  ;Prepare the bands. rTan2 = 0: not used
  xor ebx, ebx
  .while ebx < EQ_BANDS
    m2z rTan2[xbx*sizeof(REAL4)]
    lea xcx, EqBands
    mov eax, [xcx + sizeof(DWORD)*xbx]
    mov dFreq, eax
    lea eax, [eax + 2*eax]
    .if eax <= dRate && [xsi].sdEqGains[xbx*sizeof(SDWORD)] != 0
      mov dUsed, TRUE
      fldpi
      fimul dFreq
      fidiv dRate                                       ;w/2
      fld st(0)
      fptan
      fstp st(0)
      fmul st(0), st(0)
      fstp rTan2[xbx*sizeof(REAL4)]
      fadd st(0), st(0)                                 ;w
      fld st(0)
      fsin
      fdivp st(1), st(0)                                ;w/sin(w)
      fmul r4EqHalfZ                                    ;z/2, below 1 as f2xm1 requires
      f2xm1
      fld1
      faddp st(1), st(0)
      fmul st(0), st(0)                                 ;2^z
      fld1
      fdiv st(0), st(1)                                 ;2^-z
      fsubp st(1), st(0)
      fmul st(0), st(0)
      fstp rInvQ2[xbx*sizeof(REAL4)]
    .endif
    inc ebx
  .endw

  m2m rPeak, r4One, eax
  xor edi, edi
  .while edi < EQ_POINTS && dUsed != FALSE
    lea xcx, EqPoints
    fld REAL4 ptr [xcx + sizeof(REAL4)*xdi]
    fadd st(0), st(0)
    fistp dFreq
    mov eax, dFreq
    .break .if eax >= dRate                             ;The stream has nothing above
    fld REAL4 ptr [xcx + sizeof(REAL4)*xdi]
    fldpi
    fmulp st(1), st(0)
    fidiv dRate
    fptan
    fstp st(0)
    fmul st(0), st(0)
    fstp rPoint
    movss xmm0, r4One                                   ;xmm0 = product of all bands
    xor ebx, ebx
    .while ebx < EQ_BANDS
      .if DWORD ptr rTan2[xbx*sizeof(REAL4)] != 0
        movss xmm1, rPoint
        divss xmm1, rTan2[xbx*sizeof(REAL4)]            ;xmm1 = x^2
        movss xmm2, r4One
        subss xmm2, xmm1
        mulss xmm2, xmm2                                ;xmm2 = (1 - x^2)^2
        mulss xmm1, rInvQ2[xbx*sizeof(REAL4)]           ;xmm1 = (x/Q)^2
        lea xcx, EqAmp
        mov edx, [xsi].sdEqGains[xbx*sizeof(SDWORD)]
        add edx, EQ_MAX
        movss xmm5, REAL4 ptr [xcx + sizeof(REAL4)*xdx] ;xmm5 = A^2
        movss xmm3, xmm1
        mulss xmm3, xmm5
        addss xmm3, xmm2
        divss xmm1, xmm5
        addss xmm1, xmm2
        divss xmm3, xmm1
        mulss xmm0, xmm3
      .endif
      inc ebx
    .endw
    maxss xmm0, rPeak
    movss rPeak, xmm0
    inc edi
  .endw
  movss xmm0, r4One
  .if dUsed != FALSE
    sqrtss xmm1, rPeak
    movss xmm0, r4EqReserve
    divss xmm0, xmm1
  .endif
  movss [xsi].rEqLevel, xmm0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioPlayer.EqRemove
; Purpose:    Remove the effects of the present stream.
; Arguments:  None.
; Return:     Nothing.

Method RadioPlayer.EqRemove, uses xbx xdi xsi
  SetObject xsi
  xor ebx, ebx
  lea xdi, [xsi].dEqFX
  .while ebx < EQ_BANDS
    .if DWORD ptr [xdi] != 0
      invoke BASS_ChannelRemoveFX, [xsi].hStream, DWORD ptr [xdi]
      m2z DWORD ptr [xdi]
    .endif
    add xdi, sizeof(DWORD)
    inc ebx
  .endw
  invoke BASS_ChannelSetAttribute, [xsi].hStream, BASS_ATTRIB_VOLDSP, r4One
  m2m [xsi].rEqLevel, r4One, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioPlayer.EqSet
; Purpose:    Set the equalizer for the present and all following streams.
; Arguments:  Arg1: -> EQ_BANDS SDWORDs, -EQ_MAX..EQ_MAX dB.
;             Arg2: TRUE = on.
; Return:     Nothing.

Method RadioPlayer.EqSet, uses xsi, pGains:POINTER, dOn:DWORD
  SetObject xsi
  m2m [xsi].dEqOn, dOn, eax
  invoke MemClone, addr [xsi].sdEqGains, pGains, EQ_BANDS*sizeof(SDWORD)
  OCall xsi.EqApply
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioPlayer.GetBitrate
; Purpose:    Return the average bitrate of the stream.
; Arguments:  None.
; Return:     eax = kbit/s, 0 if unknown.

Method RadioPlayer.GetBitrate, uses xsi
  local rBitrate:REAL4

  SetObject xsi
  m2z rBitrate
  invoke BASS_ChannelGetAttribute, [xsi].hStream, BASS_ATTRIB_BITRATE, addr rBitrate
  .if eax != FALSE
    cvtss2si eax, rBitrate
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioPlayer.GetBuffering
; Purpose:    Return the buffering progress of a stalled stream.
; Arguments:  None.
; Return:     eax = 0..99: percent already buffered, -1: the stream is not waiting for data.

Method RadioPlayer.GetBuffering, uses xsi
  SetObject xsi
  invoke BASS_ChannelIsActive, [xsi].hStream
  .if eax == BASS_ACTIVE_STALLED
    invoke BASS_StreamGetFilePosition, [xsi].hStream, BASS_FILEPOS_BUFFERING
    .if eax > 100                                       ;-1 = error
      mov eax, 100
    .endif
    mov ecx, 100
    sub ecx, eax
    .if ecx > 99
      mov ecx, 99
    .endif
    mov eax, ecx
  .else
    mov eax, -1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioPlayer.GetSpectrum
; Purpose:    Return the current spectrum.
; Arguments:  Arg1: -> Buffer for 512 REAL4 values.
; Return:     eax = TRUE if the buffer was filled.

Method RadioPlayer.GetSpectrum, uses xsi, pBuffer:POINTER
  SetObject xsi
  .if [xsi].dState != RPS_PLAYING
    xor eax, eax
  .else
    invoke BASS_ChannelGetData, [xsi].hStream, pBuffer, BASS_DATA_FFT1024
    .if eax == -1
      xor eax, eax
    .else
      mov eax, TRUE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioPlayer.GetStation
; Purpose:    Return the name that the station sends.
; Arguments:  Arg1: -> Buffer.
;             Arg2: Buffer size in characters.
; Return:     Nothing. The buffer is empty if there is no name.

Method RadioPlayer.GetStation, uses xsi, pBuffer:PSTRING, dChars:DWORD
  SetObject xsi
  mov xax, pBuffer
  m2z CHR ptr [xax]
  invoke BASS_ChannelGetTags, [xsi].hStream, BASS_TAG_ICY
  .if xax == NULL
    invoke BASS_ChannelGetTags, [xsi].hStream, BASS_TAG_HTTP
  .endif
  invoke TagFind, xax, offset szTagIcyName
  .if xax != NULL
    .while CHRA ptr [xax] == " "
      inc xax
    .endw
    invoke TagToText, xax, -1, pBuffer, dChars
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioPlayer.GetTitle
; Purpose:    Return the title that is being played.
; Arguments:  Arg1: -> Buffer.
;             Arg2: Buffer size in characters.
; Return:     Nothing. The buffer is empty if there is no title.

Method RadioPlayer.GetTitle, uses xbx xdi xsi, pBuffer:PSTRING, dChars:DWORD
  local cTitle[MAX_TITLE_CHARS]:CHR

  SetObject xsi
  mov xdi, pBuffer
  m2z CHR ptr [xdi]
  invoke BASS_ChannelGetTags, [xsi].hStream, BASS_TAG_META
  .if xax != NULL                                       ;Shoutcast or Icecast metadata
    invoke StrPosA, xax, offset szTagStreamTitle
    .if xax != NULL
      lea xbx, [xax + sizeof(szTagStreamTitle) - 1]
      invoke StrPosA, xbx, offset szTagTitleEnd
      .if xax != NULL
        sub xax, xbx
        invoke TagToText, xbx, eax, xdi, dChars
      .endif
    .endif
    ExitMethod
  .endif

  invoke BASS_ChannelGetTags, [xsi].hStream, BASS_TAG_OGG
  .if xax != NULL                                       ;OGG comments
    mov xbx, xax
    invoke TagFind, xbx, offset szTagArtist
    .if xax != NULL
      invoke TagToText, xax, -1, xdi, dChars
    .endif
    invoke TagFind, xbx, offset szTagTitle
    .if xax != NULL
      mov xbx, xax
      invoke TagToText, xbx, -1, addr cTitle, lengthof(cTitle)
      .if CHR ptr [xdi] != 0
        invoke StrCCat, xdi, $OfsCStr(" - "), dChars
      .endif
      invoke StrCCat, xdi, addr cTitle, dChars
    .endif
    ExitMethod
  .endif

  invoke BASS_ChannelGetTags, [xsi].hStream, BASS_TAG_ID3V2
  invoke TagId3, xax, xdi, dChars                       ;HLS with titles in the sound
  .if CHR ptr [xdi] != 0
    ExitMethod
  .endif

  invoke BASS_ChannelGetTags, [xsi].hStream, BASS_TAG_HLS_EXTINF
  .if xax != NULL                                       ;"duration,title"
    invoke StrLScanA, xax, ","
    .if xax != NULL
      inc xax
      invoke TagToText, xax, -1, xdi, dChars
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioPlayer.Init
; Purpose:    Initialize the player.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Window that receives the WM_RADIO_xxx messages.
; Return:     Nothing.

Method RadioPlayer.Init, uses xsi, pOwner:POINTER, hNotifyWnd:HWND
  SetObject xsi
  ACall xsi.Init, pOwner
  m2m [xsi].hNotify, hNotifyWnd, xax
  invoke BASS_SetConfig, BASS_CONFIG_FLOATDSP, TRUE     ;Equalizer without loss between the bands
  invoke BASS_SetConfig, BASS_CONFIG_NET_PLAYLIST, 1    ;Accept .pls and .m3u addresses
  invoke BASS_SetConfig, BASS_CONFIG_NET_TIMEOUT, RADIO_TIMEOUT
  invoke BASS_SetConfig, BASS_CONFIG_NET_READTIMEOUT, RADIO_READTIMEOUT
  OCall xsi.Setup
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioPlayer.Setup
; Purpose:    Initialize the default audio device and load the optional HLS add-on.
; Arguments:  None.
; Return:     eax = BASS_OK or the error code.

Method RadioPlayer.Setup, uses xbx xsi
  local cPath[MAX_PATH]:CHR

  SetObject xsi
  .if [xsi].dReady == FALSE
    invoke BASS_GetVersion
    shr eax, 16
    .if eax != BASSVERSION
      mov eax, -1
      ExitMethod
    .endif
    invoke BASS_Init, -1, 44100, 0, [xsi].hNotify, NULL
    .if eax == FALSE
      invoke BASS_ErrorGetCode
      ExitMethod
    .endif
    mov [xsi].dReady, TRUE
    invoke GetModuleFileName, NULL, addr cPath, lengthof(cPath)
    .if eax != 0 && eax < lengthof(cPath) - 16
      invoke StrRScan, addr cPath, "\"
      .if xax != NULL
        add xax, sizeof(CHR)
        mov xbx, xax
        invoke StrCopy, xbx, $OfsCStr("basshls.dll")
        invoke BASS_PluginLoad, addr cPath, BASS_UNICODE  ;Fails silently if it is not present
        .if eax != 0
          mov [xsi].dHls, eax
        .endif
      .endif
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioPlayer.OnFailed
; Purpose:    Process WM_RADIO_FAILED.
; Arguments:  Arg1: Request number.
; Return:     eax = TRUE if the current connection failed, FALSE if the message is stale.

Method RadioPlayer.OnFailed, uses xsi, dNumber:DWORD
  SetObject xsi
  mov eax, dNumber
  .if eax == [xsi].dRequest && [xsi].dState == RPS_CONNECTING
    mov [xsi].dState, RPS_STOPPED
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioPlayer.OnOpened
; Purpose:    Process WM_RADIO_OPENED: start the playback.
; Arguments:  Arg1: Request number.
;             Arg2: Stream.
; Return:     eax = 0: playing, -1: stale message, stream released, otherwise a BASS error code.

Method RadioPlayer.OnOpened, uses xbx xsi, dNumber:DWORD, dStream:DWORD
  local qZero:QWORD

  SetObject xsi
  mov eax, dNumber
  .if eax != [xsi].dRequest || [xsi].dState != RPS_CONNECTING
    invoke BASS_StreamFree, dStream
    mov eax, -1
    ExitMethod
  .endif

  m2m [xsi].hStream, dStream, eax
  mov [xsi].dState, RPS_PLAYING
  OCall xsi.SetVolume, [xsi].dVolume
  .if [xsi].dShortBuffer != FALSE
    OCall xsi.SetShortBuffer, TRUE
  .endif
  OCall xsi.EqApply                                     ;The stream also plays if this fails
  m2z DWORD ptr qZero[0]
  m2z DWORD ptr qZero[4]
  invoke BASS_ChannelSetSync, [xsi].hStream, BASS_SYNC_META, qZero, offset RadioSyncMeta, xsi
  invoke BASS_ChannelSetSync, [xsi].hStream, BASS_SYNC_OGG_CHANGE, qZero, offset RadioSyncMeta, xsi
  invoke BASS_ChannelSetSync, [xsi].hStream, BASS_SYNC_HLS_SEGMENT, qZero, offset RadioSyncMeta, xsi
  invoke BASS_ChannelSetSync, [xsi].hStream, BASS_SYNC_STALL, qZero, offset RadioSyncStall, xsi
  invoke BASS_ChannelSetSync, [xsi].hStream, BASS_SYNC_END, qZero, offset RadioSyncEnd, xsi
  .if [xsi].pOutput != NULL
    mov xcx, [xsi].pOutput
    OCall xcx::RadioOutput.Attach, [xsi].hStream        ;Select the devices
  .endif
  invoke BASS_ChannelPlay, [xsi].hStream, FALSE
  .if eax == FALSE
    invoke BASS_ErrorGetCode
    mov ebx, eax
    OCall xsi.Stop
    mov eax, ebx
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioPlayer.Open
; Purpose:    Stop the current stream and connect to a station in a worker thread.
; Arguments:  Arg1: -> URL.
; Return:     eax = BASS_OK if the connection was started, otherwise an error code.

Method RadioPlayer.Open, uses xbx xsi, pURL:PSTRING
  SetObject xsi
  OCall xsi.Stop
  OCall xsi.Setup                                       ;Try again if there was no audio device
  .if eax == BASS_OK
    MemAlloc sizeof(RADIO_JOB)
    mov xbx, xax
    .if xbx == NULL
      mov eax, -1
      ExitMethod
    .endif
    lea xax, [xsi].dPending
    mov [xbx].RADIO_JOB.pPending, xax
    m2m [xbx].RADIO_JOB.hNotify, [xsi].hNotify, xax
    m2m [xbx].RADIO_JOB.dRequest, [xsi].dRequest, eax
    lea xax, [xsi].dRequest
    mov [xbx].RADIO_JOB.pRequest, xax
    invoke StrCCopy, addr [xbx].RADIO_JOB.cURL, pURL, MAX_URL_CHARS - 1

    lock inc [xsi].dPending
    invoke CreateThread, NULL, 0, offset RadioWorker, xbx, 0, NULL
    .if xax == 0
      lock dec [xsi].dPending
      MemFree xbx
      mov eax, -1
    .else
      invoke CloseHandle, xax
      mov [xsi].dState, RPS_CONNECTING
      xor eax, eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioPlayer.SetShortBuffer
; Purpose:    Reduce the playback buffer while the user moves the sliders of the equalizer. The buffer
;             for the internet connection is a different one and does not change.
; Arguments:  Arg1: TRUE = short, FALSE = normal.
; Return:     Nothing.

Method RadioPlayer.SetShortBuffer, uses xsi, dShort:DWORD
  local rBuffer:REAL4

  SetObject xsi
  m2m [xsi].dShortBuffer, dShort, eax
  .if [xsi].hStream != 0
    m2m rBuffer, r4LongBuffer, eax
    .if dShort != FALSE
      m2m rBuffer, r4ShortBuffer, eax
    .endif
    invoke BASS_ChannelSetAttribute, [xsi].hStream, BASS_ATTRIB_BUFFER, rBuffer
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioPlayer.SetMute
; Purpose:    Make all devices silent, or not. The station plays on and the volume does not change.
; Arguments:  Arg1: TRUE = silent.
; Return:     Nothing.

Method RadioPlayer.SetMute, uses xsi, dOn:DWORD
  SetObject xsi
  m2m [xsi].dMuted, dOn, eax
  .if [xsi].pOutput != NULL
    mov xcx, [xsi].pOutput
    mov [xcx].$Obj(RadioOutput).dMuted, eax
  .endif
  OCall xsi.SetVolume, [xsi].dVolume
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioPlayer.SetVolume
; Purpose:    Set the volume of the stream. The volume of other programs is not changed.
; Arguments:  Arg1: Volume [0..100].
; Return:     Nothing.

Method RadioPlayer.SetVolume, uses xsi, dPercent:DWORD
  local rVolume:REAL4, dHundred:DWORD

  SetObject xsi
  mov eax, dPercent
  .if eax > 100
    mov eax, 100
  .endif
  mov [xsi].dVolume, eax
  .if [xsi].pOutput != NULL                             ;Each device has its own volume
    mov xcx, [xsi].pOutput
    OCall xcx::RadioOutput.ApplyVolume, eax
    mov eax, [xsi].dVolume
  .endif
  .if [xsi].hStream != 0
    mov dHundred, 100
    cvtsi2ss xmm0, eax
    cvtsi2ss xmm1, dHundred
    divss xmm0, xmm1
    movss rVolume, xmm0
    .if [xsi].pOutput == NULL
      .if [xsi].dMuted != FALSE
        m2z rVolume
      .endif
      invoke BASS_ChannelSetAttribute, [xsi].hStream, BASS_ATTRIB_VOL, rVolume
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioPlayer.Stop
; Purpose:    Stop the playback or cancel a pending connection.
; Arguments:  None.
; Return:     Nothing.

Method RadioPlayer.Stop, uses xbx xsi
  SetObject xsi
  mov ebx, [xsi].dRequest
  inc [xsi].dRequest                                    ;Older results are stale from now on
  .if [xsi].dState == RPS_CONNECTING
    invoke BASS_StreamCancel, xbx                       ;After inc, see RadioOpenURL
  .endif
  .if [xsi].hStream != 0
    .if [xsi].pOutput != NULL
      mov xcx, [xsi].pOutput
      OCall xcx::RadioOutput.Detach
    .endif
    invoke BASS_StreamFree, [xsi].hStream               ;Also releases the effects
    mov [xsi].hStream, 0
    invoke MemZero, addr [xsi].dEqFX, EQ_BANDS*sizeof(DWORD)
    m2m [xsi].rEqLevel, r4One, eax
    mov [xsi].dEqError, BASS_OK
    m2z [xsi].dEqRate
  .endif
  mov [xsi].dState, RPS_STOPPED
MethodEnd
