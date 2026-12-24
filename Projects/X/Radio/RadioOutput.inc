; ==================================================================================================
; Title:      RadioOutput.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm RadioOutput object: selects the sound devices, one or several at once.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             - The stream of the station plays on one device, the main device. BASS moves it to an
;               other device while it plays, without a new connection.
;             - Each further device has a "push" stream. A DSP procedure at the end of the DSP chain of
;               the main stream copies the decoded sound, equalizer included, to all of them. So there
;               is only one connection to the station.
;             - Each device has its own clock. Sync compares the positions and changes the playback rate
;               of the push streams by up to 0.5 % until they are together.
;             - Threads: all methods are called by the GUI thread. OutputDsp runs in a thread of BASS,
;               BASS_ChannelLock keeps it out while the list of push streams changes.
;             - Devices are saved with the endpoint ID of Windows, the device numbers of BASS change.
;             - INI file, section [Output]: DeviceN=selected|volume|ID|name
; ==================================================================================================


OUT_MAX           equ   16                              ;Known devices
MAX_OUTID_CHARS   equ   96
MAX_OUTTEXT_CHARS equ   300

;OUT_ITEM.dState
OUT_OFF           equ   0
OUT_ON            equ   1
OUT_FALLBACK      equ   2                               ;Not selected, but no other device works
OUT_SAME          equ   3                               ;Already used as Windows default
OUT_MISSING       equ   4
OUT_FAILED        equ   5                               ;See dError

OUT_ITEM struct
  cID             CHR       MAX_OUTID_CHARS dup(?)      ;Endpoint ID or "default"
  cName           CHR       MAX_NAME_CHARS dup(?)
  dWanted         DWORD     ?
  dVolume         DWORD     ?                           ;0..100
  dDevice         DWORD     ?                           ;Number of BASS, 0 = not connected
  dFlags          DWORD     ?
  dState          DWORD     ?
  dError          DWORD     ?
  dLatency        DWORD     ?                           ;ms
  dSamples        DWORD     ?                           ;Number of measurements since the start
  hPush           DWORD     ?                           ;0 = no push stream
  rBase           REAL4     ?                           ;Not used, alignment
  r8Base          REAL8     ?                           ;Position in the main stream of its begin, seconds
  r8Delay         REAL8     ?                           ;Filtered delay to the main stream, seconds
OUT_ITEM ends

; --------------------------------------------------------------------------------------------------
; Object:     RadioOutput
; Purpose:    Sound devices. Usage: Init, LoadConfig, Refresh, Attach, Sync, Detach, SaveConfig, Done.

Object RadioOutput,, Primer
  StaticMethod      AddPush,        POINTER                     ;-> OUT_ITEM
  VirtualMethod     ApplyVolume,    DWORD                       ;0..100
  VirtualMethod     Attach,         DWORD                       ;Stream
  VirtualMethod     Detach
  RedefineMethod    Done
  StaticMethod      Find,           PSTRING, PSTRING            ;-> ID, -> name
  RedefineMethod    Init,           POINTER, HWND               ;-> Owner, notification window
  VirtualMethod     LoadConfig,     PSTRING                     ;-> INI file
  VirtualMethod     Refresh
  StaticMethod      Missing
  StaticMethod      RemovePush,     POINTER                     ;-> OUT_ITEM
  StaticMethod      Restart
  StaticMethod      SetFade,        DWORD                       ;0..1000
  VirtualMethod     SaveConfig,     PSTRING                     ;-> INI file
  VirtualMethod     Sync

  DefineVariable    pItems,         POINTER,    NULL            ;-> OUT_MAX OUT_ITEMs
  DefineVariable    dCount,         DWORD,      0
  DefineVariable    dMaster,        DWORD,      0               ;Device number of the main stream
  DefineVariable    dMasterLatency, DWORD,      0
  DefineVariable    dVolume,        DWORD,      50
  DefineVariable    dMuted,         DWORD,      FALSE           ;TRUE = silent, dVolume stays
  DefineVariable    dFade,          DWORD,      1000            ;Fade-out of the stop timer, 1000 = none
  DefineVariable    hMain,          DWORD,      0
  DefineVariable    dFreq,          DWORD,      44100
  DefineVariable    dChans,         DWORD,      2
  DefineVariable    dMainFrame,     DWORD,      4               ;Bytes of a frame of the main stream
  DefineVariable    qFrames,        QWORD,      0               ;Frames copied since the start
ObjectEnd


.const
r8OutFilter       REAL8   0.1
r8OutGain         REAL8   0.3                           ;10 ms delay => 0.3 % faster
r8OutMaxRate      REAL8   0.005
r8OutMinRate      REAL8   -0.005
r8OutJump         REAL8   0.15                          ;Seconds: too much for the rate, start again
r8Thousand        REAL8   1000.0
CStr szOutDefault, "default"
CStr szOutSection, "Output"

.data
hOutNotify        HWND    0

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  OutputDsp
; Purpose:    DSP callback procedure of the main stream: copy the sound to the other devices.
; Arguments:  See DSPPROC in the documentation of BASS. The samples are REAL4 (BASS_CONFIG_FLOATDSP).
; Return:     Nothing.

OutputDsp proc WIN_STD_CALL_CONV uses xbx xdi xsi hDsp:DWORD, dChannel:DWORD, pBuffer:POINTER, dLength:DWORD, pUser:POINTER
  local dBytes:DWORD, pData:POINTER

  m2m dBytes, dLength, eax
  m2m pData, pBuffer, xax
  mov xsi, pUser
  assume xsi:ptr $Obj(RadioOutput)
  mov xbx, [xsi].pItems
  mov edi, [xsi].dCount
  .while edi != 0
    .if [xbx].OUT_ITEM.hPush != 0
      invoke BASS_StreamPutData, [xbx].OUT_ITEM.hPush, pData, dBytes
    .endif
    add xbx, sizeof(OUT_ITEM)
    dec edi
  .endw
  mov ecx, [xsi].dChans
  shl ecx, 2
  mov eax, dBytes
  xor edx, edx
  div ecx
  add DWORD ptr [xsi].qFrames[0], eax
  adc DWORD ptr [xsi].qFrames[4], 0
  assume xsi:NOTHING
  ret
OutputDsp endp

; --------------------------------------------------------------------------------------------------
; Procedure:  OutputNotify
; Purpose:    BASS calls it if the list of the devices or the default device changes.
; Arguments:  Arg1: Kind of the change.
; Return:     Nothing.

OutputNotify proc WIN_STD_CALL_CONV dKind:DWORD
  invoke PostMessage, hOutNotify, WM_OUT_CHANGED, 0, 0
  ret
OutputNotify endp

; --------------------------------------------------------------------------------------------------
; Procedure:  OutputPosition
; Purpose:    Return the heard position of a stream in seconds.
; Arguments:  Arg1: Stream.
;             Arg2: Bytes of a frame.
;             Arg3: Frames per second.
;             Arg4: -> REAL8.
; Return:     eax = TRUE if succeeded.

OutputPosition proc hChannel:DWORD, dFrame:DWORD, dRate:DWORD, pResult:POINTER
  local qPos:QWORD, dFrameBytes:DWORD, dFrameRate:DWORD

  m2m dFrameBytes, dFrame, eax
  m2m dFrameRate, dRate, eax
  invoke BASS_ChannelGetPosition, hChannel, 0
  if TARGET_BITNESS eq 64
    mov qPos, rax
  else
    mov DWORD ptr qPos[0], eax
    mov DWORD ptr qPos[4], edx
  endif
  mov xcx, pResult
  .if DWORD ptr qPos[4] == -1
    m2z DWORD ptr [xcx]
    m2z DWORD ptr [xcx + 4]
    xor eax, eax
  .else
    fild qPos
    fidiv dFrameBytes
    fidiv dFrameRate
    fstp REAL8 ptr [xcx]
    mov eax, TRUE
  .endif
  ret
OutputPosition endp

; --------------------------------------------------------------------------------------------------
; Method:     RadioOutput.AddPush
; Purpose:    Start a further device. The main stream has sound in its buffer that this device did not
;             get. Silence of the same length takes its place, so both are together from the begin.
; Arguments:  Arg1: -> OUT_ITEM.
; Return:     Nothing. See dState and dError.

Method RadioOutput.AddPush, uses xbx xdi xsi, pItem:POINTER
  local hNew:DWORD, dGap:DWORD, dFrame:DWORD, r8Gap:REAL8, Info:BASS_INFO, rZero:REAL4

  SetObject xsi
  mov xbx, pItem
  invoke BASS_SetDevice, [xbx].OUT_ITEM.dDevice
  invoke BASS_GetInfo, addr Info
  m2m [xbx].OUT_ITEM.dLatency, Info.latency, eax
  invoke BASS_StreamCreate, [xsi].dFreq, [xsi].dChans, BASS_SAMPLE_FLOAT, STREAMPROC_PUSH, NULL
  mov hNew, eax
  .if eax != 0
    mov eax, [xsi].dChans
    shl eax, 2
    mov dFrame, eax
    invoke BASS_ChannelLock, [xsi].hMain, TRUE
    invoke OutputPosition, [xsi].hMain, [xsi].dMainFrame, [xsi].dFreq, addr [xbx].OUT_ITEM.r8Base
    fild [xsi].qFrames
    fidiv [xsi].dFreq
    fsub [xbx].OUT_ITEM.r8Base
    fimul [xsi].dFreq
    fistp dGap                                          ;Frames
    mov eax, dGap
    mov ecx, [xsi].dFreq
    shl ecx, 1
    .if SDWORD ptr eax > 0 && eax < ecx                 ;Up to 2 seconds
      mul dFrame
      mov edi, eax
      invoke GlobalAlloc, GPTR, xdi
      .if xax != NULL
        mov pItem, xax
        invoke BASS_StreamPutData, hNew, pItem, edi
        invoke GlobalFree, pItem
      .endif
    .endif
    m2z [xbx].OUT_ITEM.dSamples
    m2m [xbx].OUT_ITEM.hPush, hNew, eax
    m2z rZero                                           ;Silent until ApplyVolume, which follows
    invoke BASS_ChannelSetAttribute, hNew, BASS_ATTRIB_VOL, rZero
    invoke BASS_ChannelPlay, hNew, FALSE
    mov edi, eax
    invoke BASS_ChannelLock, [xsi].hMain, FALSE
    .if edi == FALSE
      invoke BASS_ErrorGetCode
      mov [xbx].OUT_ITEM.dError, eax
      mov [xbx].OUT_ITEM.dState, OUT_FAILED
      OCall xsi.RemovePush, xbx
    .endif
  .else
    invoke BASS_ErrorGetCode
    mov [xbx].OUT_ITEM.dError, eax
    mov [xbx].OUT_ITEM.dState, OUT_FAILED
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioOutput.ApplyVolume
; Purpose:    Set the volume of all devices: volume of the application * volume of the device.
; Arguments:  Arg1: Volume of the application, 0..100.
; Return:     Nothing.

Method RadioOutput.ApplyVolume, uses xbx xdi xsi, dPercent:DWORD
  local rVolume:REAL4, dTenThousand:DWORD

  SetObject xsi
  m2m [xsi].dVolume, dPercent, eax
  mov dTenThousand, 100*100*1000
  mov xbx, [xsi].pItems
  mov edi, [xsi].dCount
  .while edi != 0
    mov eax, [xbx].OUT_ITEM.dVolume
    mul [xsi].dVolume
    mul [xsi].dFade
    .if [xsi].dMuted != FALSE
      xor eax, eax
    .endif
    cvtsi2ss xmm0, eax
    cvtsi2ss xmm1, dTenThousand
    divss xmm0, xmm1
    movss rVolume, xmm0
    .if [xbx].OUT_ITEM.hPush != 0
      invoke BASS_ChannelSetAttribute, [xbx].OUT_ITEM.hPush, BASS_ATTRIB_VOL, rVolume
    .elseif [xbx].OUT_ITEM.dDevice != 0 && [xsi].hMain != 0
      mov eax, [xbx].OUT_ITEM.dDevice
      .if eax == [xsi].dMaster
        invoke BASS_ChannelSetAttribute, [xsi].hMain, BASS_ATTRIB_VOL, rVolume
      .endif
    .endif
    add xbx, sizeof(OUT_ITEM)
    dec edi
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioOutput.Attach
; Purpose:    Use a new stream. It is not playing yet.
; Arguments:  Arg1: Stream.
; Return:     Nothing.

Method RadioOutput.Attach, uses xsi, hStream:DWORD
  local Info:BASS_CHANNELINFO

  SetObject xsi
  m2m [xsi].hMain, hStream, eax
  m2z DWORD ptr [xsi].qFrames[0]
  m2z DWORD ptr [xsi].qFrames[4]
  invoke BASS_ChannelGetInfo, [xsi].hMain, addr Info
  .if eax != FALSE
    m2m [xsi].dFreq, Info.freq, eax
    m2m [xsi].dChans, Info.chans, ecx
    mov eax, ecx
    .ifBitSet Info.flags, BASS_SAMPLE_FLOAT
      shl eax, 2
    .else
      .ifBitClr Info.flags, BASS_SAMPLE_8BITS
        shl eax, 1
      .endif
    .endif
    mov [xsi].dMainFrame, eax
    ;Priority below the equalizer, so its result is copied
    invoke BASS_ChannelSetDSP, [xsi].hMain, offset OutputDsp, xsi, -10
    OCall xsi.Refresh
  .else
    mov [xsi].hMain, 0
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioOutput.Detach
; Purpose:    The main stream ends. Call it before the stream is released.
; Arguments:  None.
; Return:     Nothing.

Method RadioOutput.Detach, uses xbx xdi xsi
  SetObject xsi
  .if [xsi].hMain != 0
    mov xbx, [xsi].pItems
    mov edi, [xsi].dCount
    .while edi != 0
      OCall xsi.RemovePush, xbx
      add xbx, sizeof(OUT_ITEM)
      dec edi
    .endw
    mov [xsi].hMain, 0
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioOutput.Done
; Purpose:    Finalize the object. The player has released BASS before.
; Arguments:  None.
; Return:     Nothing.

Method RadioOutput.Done, uses xsi
  SetObject xsi
  .if [xsi].pItems != NULL
    invoke GlobalFree, [xsi].pItems
    m2z [xsi].pItems
    m2z [xsi].dCount
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioOutput.Find
; Purpose:    Find a device or add it.
; Arguments:  Arg1: -> ID.
;             Arg2: -> Name.
; Return:     xax -> OUT_ITEM or NULL if the table is full.

Method RadioOutput.Find, uses xbx xdi xsi, pID:PSTRING, pName:PSTRING
  SetObject xsi
  mov xbx, [xsi].pItems
  mov edi, [xsi].dCount
  .while edi != 0
    invoke lstrcmpi, addr [xbx].OUT_ITEM.cID, pID
    .break .if eax == 0
    add xbx, sizeof(OUT_ITEM)
    dec edi
  .endw
  .if edi == 0
    .if [xsi].dCount >= OUT_MAX
      xor eax, eax
      ExitMethod
    .endif
    inc [xsi].dCount                                    ;GlobalAlloc has set all to 0
    invoke lstrcpyn, addr [xbx].OUT_ITEM.cID, pID, MAX_OUTID_CHARS
    mov [xbx].OUT_ITEM.dVolume, 100
  .endif
  invoke lstrcpyn, addr [xbx].OUT_ITEM.cName, pName, MAX_NAME_CHARS
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioOutput.Init
; Purpose:    Initialize the object. Must be called before the first BASS_Init.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Window that gets WM_OUT_CHANGED.
; Return:     Nothing.

Method RadioOutput.Init, uses xsi, pOwner:POINTER, hNotifyWnd:HWND
  SetObject xsi
  ACall xsi.Init, pOwner
  m2m hOutNotify, hNotifyWnd, xax
  mov [xsi].pItems, $invoke(GlobalAlloc, GPTR, OUT_MAX*sizeof(OUT_ITEM))
  invoke BASS_SetConfig, BASS_CONFIG_UNICODE, TRUE      ;Device names in UTF-8
  OCall xsi.Find, offset szOutDefault, $OfsCStr("Windows default")
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioOutput.LoadConfig
; Purpose:    Read the selection. Without a valid one, the Windows default is selected.
; Arguments:  Arg1: -> INI file name.
; Return:     Nothing.

Method RadioOutput.LoadConfig, uses xbx xdi xsi, pFile:PSTRING
  local cText[MAX_OUTTEXT_CHARS]:CHR, cKey[16]:CHR, dWanted:DWORD, dNumber:DWORD, dAny:DWORD, pID:POINTER

  SetObject xsi
  mov dAny, FALSE
  mov dNumber, 1
  .while dNumber <= OUT_MAX
    invoke wsprintf, addr cKey, $OfsCStr("Device%u"), dNumber
    invoke GetPrivateProfileString, offset szOutSection, addr cKey, $OfsCStr(""), addr cText, \
                                    lengthof(cText), pFile
    lea xbx, cText                                      ;selected|volume|ID|name
    .if (CHR ptr [xbx] == "0" || CHR ptr [xbx] == "1") && CHR ptr [xbx + sizeof(CHR)] == "|"
      movzx eax, CHR ptr [xbx]
      sub eax, "0"
      mov dWanted, eax
      add xbx, 2*sizeof(CHR)
      xor edi, edi
      .while CHR ptr [xbx] >= "0" && CHR ptr [xbx] <= "9"
        .if edi <= 100
          imul edi, edi, 10
          movzx ecx, CHR ptr [xbx]
          lea edi, [edi + ecx - "0"]
        .endif
        add xbx, sizeof(CHR)
      .endw
      .if edi > 100
        mov edi, 100
      .endif
      .if CHR ptr [xbx] == "|"
        add xbx, sizeof(CHR)
        mov pID, xbx
        .while CHR ptr [xbx] != 0 && CHR ptr [xbx] != "|"
          add xbx, sizeof(CHR)
        .endw
        .if CHR ptr [xbx] == "|" && xbx != pID
          m2z CHR ptr [xbx]
          mov xcx, xbx
          sub xcx, pID
          .if ecx < MAX_OUTID_CHARS*sizeof(CHR)
            add xbx, sizeof(CHR)
            invoke lstrcmpi, pID, offset szOutDefault
            .if eax == 0
              lea xbx, $OfsCStr("Windows default")
            .endif
            OCall xsi.Find, pID, xbx
            .if xax != NULL
              mov [xax].OUT_ITEM.dVolume, edi
              m2m [xax].OUT_ITEM.dWanted, dWanted, ecx
              or dAny, ecx
            .endif
          .endif
        .endif
      .endif
    .endif
    inc dNumber
  .endw
  .if dAny == FALSE
    mov xcx, [xsi].pItems
    mov [xcx].OUT_ITEM.dWanted, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioOutput.Refresh
; Purpose:    Read the devices and bring the output in accordance with the selection.
; Arguments:  None.
; Return:     Nothing.

Method RadioOutput.Refresh, uses xbx xdi xsi
  local Info:BASS_DEVICEINFO, cID[MAX_OUTID_CHARS]:CHR, cName[MAX_NAME_CHARS]:CHR
  local dUsed:DWORD, dMasterOk:DWORD, dFirst:DWORD, dRound:DWORD, DevInfo:BASS_INFO

  SetObject xsi
  ;Present devices
  mov xbx, [xsi].pItems
  mov edi, [xsi].dCount
  .while edi != 0
    m2z [xbx].OUT_ITEM.dDevice
    m2z [xbx].OUT_ITEM.dFlags
    add xbx, sizeof(OUT_ITEM)
    dec edi
  .endw
  mov edi, 1                                            ;0 = "No sound"
  .while TRUE
    invoke BASS_GetDeviceInfo, edi, addr Info
    .break .if eax == FALSE
    .ifBitSet Info.flags, BASS_DEVICE_ENABLED
      mov cID[0], 0
      .if Info.driver != NULL
        invoke MultiByteToWideChar, CP_UTF8, 0, Info.driver, -1, addr cID, lengthof(cID)
        mov cID[(MAX_OUTID_CHARS - 1)*sizeof(CHR)], 0
      .endif
      .if cID[0] == 0                                   ;The "Default" entry of BASS
        OCall xsi.Find, offset szOutDefault, $OfsCStr("Windows default")
      .else
        mov cName[0], 0
        invoke MultiByteToWideChar, CP_UTF8, 0, Info.name_, -1, addr cName, lengthof(cName)
        mov cName[(MAX_NAME_CHARS - 1)*sizeof(CHR)], 0
        OCall xsi.Find, addr cID, addr cName
      .endif
      .if xax != NULL
        mov [xax].OUT_ITEM.dDevice, edi
        m2m [xax].OUT_ITEM.dFlags, Info.flags, ecx
      .endif
    .endif
    inc edi
  .endw

  ;What each device has to do. Second round: nothing works, use the Windows default
  mov dRound, 0
  .while dRound < 2
    mov dUsed, 0
    mov dFirst, 0
    mov dMasterOk, FALSE
    mov xbx, [xsi].pItems
    xor edi, edi
    .while edi < [xsi].dCount
      m2z [xbx].OUT_ITEM.dError
      mov [xbx].OUT_ITEM.dState, OUT_OFF
      .if [xbx].OUT_ITEM.dWanted != FALSE || (edi == 0 && dRound == 1)
        .if [xbx].OUT_ITEM.dWanted != FALSE
          mov [xbx].OUT_ITEM.dState, OUT_ON
        .else
          mov [xbx].OUT_ITEM.dState, OUT_FALLBACK
        .endif
        mov xcx, [xsi].pItems
        .if [xbx].OUT_ITEM.dDevice == 0
          mov [xbx].OUT_ITEM.dState, OUT_MISSING
        .elseif edi != 0 && ([xcx].OUT_ITEM.dState == OUT_ON || [xcx].OUT_ITEM.dState == OUT_FALLBACK) && \
                ([xbx].OUT_ITEM.dFlags & BASS_DEVICE_DEFAULT)
          mov [xbx].OUT_ITEM.dState, OUT_SAME
        .else
          .ifBitClr [xbx].OUT_ITEM.dFlags, BASS_DEVICE_INIT
            invoke BASS_Init, [xbx].OUT_ITEM.dDevice, 44100, 0, NULL, NULL
            .if eax == FALSE
              invoke BASS_ErrorGetCode
              .if eax != BASS_ERROR_ALREADY
                mov [xbx].OUT_ITEM.dError, eax
                mov [xbx].OUT_ITEM.dState, OUT_FAILED
              .endif
            .endif
          .endif
          .if [xbx].OUT_ITEM.dState != OUT_FAILED
            inc dUsed
            mov eax, [xbx].OUT_ITEM.dDevice
            .if dFirst == 0
              mov dFirst, eax
            .endif
            .if eax == [xsi].dMaster
              mov dMasterOk, TRUE
            .endif
          .endif
        .endif
      .endif
      add xbx, sizeof(OUT_ITEM)
      inc edi
    .endw
    .break .if dUsed != 0
    inc dRound
  .endw

  ;Main device: keep it if possible
  .if dUsed != 0
    .if dMasterOk == FALSE
      m2m [xsi].dMaster, dFirst, eax
    .endif
    invoke BASS_SetDevice, [xsi].dMaster
    invoke BASS_GetInfo, addr DevInfo
    m2m [xsi].dMasterLatency, DevInfo.latency, eax
    .if [xsi].hMain != 0
      ;Stop the devices that are not used any more or become the main device
      mov xbx, [xsi].pItems
      mov edi, [xsi].dCount
      .while edi != 0
        .if [xbx].OUT_ITEM.hPush != 0
          invoke BASS_ChannelGetDevice, [xbx].OUT_ITEM.hPush
          .if eax != [xbx].OUT_ITEM.dDevice || eax == [xsi].dMaster || \
              ([xbx].OUT_ITEM.dState != OUT_ON && [xbx].OUT_ITEM.dState != OUT_FALLBACK)
            OCall xsi.RemovePush, xbx
          .endif
        .endif
        add xbx, sizeof(OUT_ITEM)
        dec edi
      .endw
      invoke BASS_ChannelGetDevice, [xsi].hMain
      .if eax != [xsi].dMaster
        invoke BASS_ChannelIsActive, [xsi].hMain
        mov edi, eax
        invoke BASS_ChannelSetDevice, [xsi].hMain, [xsi].dMaster
        .if eax != FALSE && edi != BASS_ACTIVE_STOPPED  ;Not before the first start
          invoke BASS_ChannelPlay, [xsi].hMain, FALSE
        .endif
      .endif
      mov xbx, [xsi].pItems
      mov edi, [xsi].dCount
      .while edi != 0
        .if ([xbx].OUT_ITEM.dState == OUT_ON || [xbx].OUT_ITEM.dState == OUT_FALLBACK) && [xbx].OUT_ITEM.hPush == 0
          mov eax, [xbx].OUT_ITEM.dDevice
          .if eax != [xsi].dMaster
            OCall xsi.AddPush, xbx
          .endif
        .endif
        add xbx, sizeof(OUT_ITEM)
        dec edi
      .endw
      OCall xsi.ApplyVolume, [xsi].dVolume
    .endif
  .endif

  ;Release the devices that are not used. The first one (Default) stays, new streams begin there
  mov edi, 2
  .while TRUE
    invoke BASS_GetDeviceInfo, edi, addr Info
    .break .if eax == FALSE
    .ifBitSet Info.flags, BASS_DEVICE_INIT
      mov xbx, [xsi].pItems
      mov ecx, [xsi].dCount
      .while ecx != 0
        .if edi == [xbx].OUT_ITEM.dDevice && ([xbx].OUT_ITEM.dState == OUT_ON || [xbx].OUT_ITEM.dState == OUT_FALLBACK)
          .break
        .endif
        add xbx, sizeof(OUT_ITEM)
        dec ecx
      .endw
      .if ecx == 0
        invoke BASS_SetDevice, edi
        .if eax != FALSE
          invoke BASS_Free
        .endif
      .endif
    .endif
    inc edi
  .endw
  .if [xsi].dMaster != 0
    invoke BASS_SetDevice, [xsi].dMaster
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioOutput.Missing
; Purpose:    Count the selected devices that are not present. Call Refresh before.
; Arguments:  None.
; Return:     eax = Number of devices.

Method RadioOutput.Missing, uses xsi
  SetObject xsi
  mov xdx, [xsi].pItems
  mov ecx, [xsi].dCount
  xor eax, eax
  .while ecx != 0
    .if [xdx].OUT_ITEM.dWanted != FALSE && [xdx].OUT_ITEM.dDevice == 0
      inc eax
    .endif
    add xdx, sizeof(OUT_ITEM)
    dec ecx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioOutput.Restart
; Purpose:    Start the devices again if Windows has stopped them, for example after sleep.
; Arguments:  None.
; Return:     Nothing.

Method RadioOutput.Restart, uses xbx xdi xsi
  SetObject xsi
  mov xbx, [xsi].pItems
  mov edi, [xsi].dCount
  .while edi != 0
    .if [xbx].OUT_ITEM.dDevice != 0 && ([xbx].OUT_ITEM.dState == OUT_ON || [xbx].OUT_ITEM.dState == OUT_FALLBACK)
      invoke BASS_SetDevice, [xbx].OUT_ITEM.dDevice
      .if eax != FALSE
        invoke BASS_Start
      .endif
    .endif
    add xbx, sizeof(OUT_ITEM)
    dec edi
  .endw
  .if [xsi].dMaster != 0
    invoke BASS_SetDevice, [xsi].dMaster
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioOutput.SetFade
; Purpose:    Reduce the sound of all devices. The volume of the user does not change.
; Arguments:  Arg1: Part of the volume [0..1000], 1000 = normal.
; Return:     Nothing.

Method RadioOutput.SetFade, uses xsi, dPart:DWORD
  SetObject xsi
  mov eax, dPart
  .if eax != [xsi].dFade
    mov [xsi].dFade, eax
    .if [xsi].pItems != NULL
      OCall xsi.ApplyVolume, [xsi].dVolume
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioOutput.RemovePush
; Purpose:    Stop a further device.
; Arguments:  Arg1: -> OUT_ITEM.
; Return:     Nothing.

Method RadioOutput.RemovePush, uses xbx xdi xsi, pItem:POINTER
  SetObject xsi
  mov xbx, pItem
  .if [xbx].OUT_ITEM.hPush != 0
    invoke BASS_ChannelLock, [xsi].hMain, TRUE
    mov edi, [xbx].OUT_ITEM.hPush
    m2z [xbx].OUT_ITEM.hPush
    invoke BASS_ChannelLock, [xsi].hMain, FALSE
    invoke BASS_StreamFree, edi
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioOutput.SaveConfig
; Purpose:    Write the selection. Only selected devices and those with a changed volume are saved.
; Arguments:  Arg1: -> INI file name.
; Return:     Nothing.

Method RadioOutput.SaveConfig, uses xbx xdi xsi, pFile:PSTRING
  local pText:POINTER, dNumber:DWORD, dLeft:DWORD

  SetObject xsi
  mov pText, $invoke(GlobalAlloc, GPTR, OUT_MAX*MAX_OUTTEXT_CHARS*sizeof(CHR) + 2*sizeof(CHR))
  .if xax != NULL
    mov xdi, xax
    mov dNumber, 1
    mov xbx, [xsi].pItems
    m2m dLeft, [xsi].dCount, eax
    .while dLeft != 0
      .if [xbx].OUT_ITEM.dWanted != FALSE || [xbx].OUT_ITEM.dVolume != 100
        invoke wsprintf, xdi, $OfsCStr("Device%u=%u|%u|%s|%s"), dNumber, [xbx].OUT_ITEM.dWanted, \
                         [xbx].OUT_ITEM.dVolume, addr [xbx].OUT_ITEM.cID, addr [xbx].OUT_ITEM.cName
        lea xdi, [xdi + sizeof(CHR)*xax + sizeof(CHR)]
        inc dNumber
      .endif
      add xbx, sizeof(OUT_ITEM)
      dec dLeft
    .endw
    invoke WritePrivateProfileSection, offset szOutSection, pText, pFile
    invoke GlobalFree, pText
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioOutput.Sync
; Purpose:    Measure the delay of the further devices and correct it. Called by a timer.
; Arguments:  None.
; Return:     Nothing.

Method RadioOutput.Sync, uses xbx xdi xsi
  local r8Main:REAL8, r8Push:REAL8, r8Rate:REAL8, rFreq:REAL4, dFrame:DWORD

  SetObject xsi
  .if [xsi].hMain == 0
    ExitMethod
  .endif
  invoke BASS_ChannelIsActive, [xsi].hMain
  .if eax != BASS_ACTIVE_PLAYING
    ExitMethod
  .endif
  mov eax, [xsi].dChans
  shl eax, 2
  mov dFrame, eax

  mov xbx, [xsi].pItems
  mov edi, [xsi].dCount
  .while edi != 0
    .if [xbx].OUT_ITEM.hPush != 0
      invoke BASS_ChannelIsActive, [xbx].OUT_ITEM.hPush
      .if eax == BASS_ACTIVE_PLAYING
        invoke OutputPosition, [xsi].hMain, [xsi].dMainFrame, [xsi].dFreq, addr r8Main
        .if eax != FALSE
          invoke OutputPosition, [xbx].OUT_ITEM.hPush, dFrame, [xsi].dFreq, addr r8Push
        .endif
        .if eax != FALSE
          ;Delay = (main - latency) - (base + push - latency)
          fild [xbx].OUT_ITEM.dLatency
          fisub [xsi].dMasterLatency
          fdiv r8Thousand
          fadd r8Main
          fsub r8Push
          fsub [xbx].OUT_ITEM.r8Base
          .if [xbx].OUT_ITEM.dSamples != 0
            fsub [xbx].OUT_ITEM.r8Delay
            fmul r8OutFilter
            fadd [xbx].OUT_ITEM.r8Delay
          .endif
          fstp [xbx].OUT_ITEM.r8Delay
          inc [xbx].OUT_ITEM.dSamples

          movsd xmm0, [xbx].OUT_ITEM.r8Delay
          movsd xmm1, xmm0
          mulsd xmm1, xmm1
          movsd xmm2, r8OutJump
          mulsd xmm2, xmm2
          comisd xmm1, xmm2
          .if !CARRY? && [xbx].OUT_ITEM.dSamples > 20
            OCall xsi.RemovePush, xbx
            OCall xsi.AddPush, xbx
            OCall xsi.ApplyVolume, [xsi].dVolume
          .else
            mulsd xmm0, r8OutGain
            minsd xmm0, r8OutMaxRate
            maxsd xmm0, r8OutMinRate
            movsd r8Rate, xmm0
            fld1
            fadd r8Rate
            fimul [xsi].dFreq
            fstp rFreq
            invoke BASS_ChannelSetAttribute, [xbx].OUT_ITEM.hPush, BASS_ATTRIB_FREQ, rFreq
          .endif
        .endif
      .endif
    .endif
    add xbx, sizeof(OUT_ITEM)
    dec edi
  .endw
MethodEnd
