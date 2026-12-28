; ==================================================================================================
; Title:      NeoProgress.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoProgress objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoProgressClass, "OAC_NeoProgress"
else
  externdef szNeoProgressClass:CHR                          ;Defined in the object library
endif

DEF_NEOPROGRESS       textequ <DEF_NEOCONTROL>

NEO_CLR_DEFAULT       equ   0FF000000h                  ;CLR_DEFAULT, color of the theme
WM_NEO_STEP           equ   WM_USER + 200               ;Private message, lParam = time [0.1 ms]


; --------------------------------------------------------------------------------------------------
; Object:     NeoProgress
; Purpose:    Implement a progress bar.
; Notes:      - Messages like the progress bar of Windows, msctls_progress32: PBM_xxx.
;             - Styles: PBS_VERTICAL, PBS_MARQUEE (a block runs after PBM_SETMARQUEE).
;             - PBST_ERROR paints the bar red, PBST_PAUSED yellow. With high contrast it keeps its color.
;             - The bar glides to a higher position. It jumps to a lower one (not with PBS_SMOOTHREVERSE), to
;               the end, and if the animations of Windows are switched off.
;             - A thread that waits for the refresh of the screen gives the pace. It only sends messages.
;             - A static text before it gives the name for screen readers.
;             - Dialog resource: CONTROL "", ID, "OAC_NeoProgress", 0, x, y, w, h

Object NeoProgress, NeoProgressID, NeoControl
  VirtualMethod     SetPos,           SDWORD
  VirtualMethod     SetRange,         SDWORD, SDWORD
  VirtualMethod     GetBar,           PRECT, PPOINT
  VirtualMethod     GetBarColor
  VirtualMethod     PaintBar,         PRECT, PPOINT, DWORD, COLORREF, COLORREF
  RedefineMethod    GetAccess,        PNEO_ACCESS_INFO
  RedefineMethod    Paint,            PRECT
  RedefineMethod    PartAt,           SDWORD, SDWORD
  StaticMethod      Animate
  StaticMethod      GetTarget
  StaticMethod      StartMoving
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualEvent      OnStyleChanged, WM_STYLECHANGED
  RedefineMethod    OnDestroy,      WPARAM, LPARAM
  VirtualEvent      OnStep,         WM_NEO_STEP
  VirtualEvent      OnSetRange,     PBM_SETRANGE
  VirtualEvent      OnSetRange32,   PBM_SETRANGE32
  VirtualEvent      OnGetRange,     PBM_GETRANGE
  VirtualEvent      OnSetPos,       PBM_SETPOS
  VirtualEvent      OnGetPos,       PBM_GETPOS
  VirtualEvent      OnDeltaPos,     PBM_DELTAPOS
  VirtualEvent      OnSetStep,      PBM_SETSTEP
  VirtualEvent      OnGetStep,      PBM_GETSTEP
  VirtualEvent      OnStepIt,       PBM_STEPIT
  VirtualEvent      OnSetMarquee,   PBM_SETMARQUEE
  VirtualEvent      OnSetState,     PBM_SETSTATE
  VirtualEvent      OnGetState,     PBM_GETSTATE
  VirtualEvent      OnSetBarColor,  PBM_SETBARCOLOR
  VirtualEvent      OnGetBarColor,  PBM_GETBARCOLOR
  VirtualEvent      OnSetBkColor,   PBM_SETBKCOLOR
  VirtualEvent      OnGetBkColor,   PBM_GETBKCOLOR

  DefineVariable    sdMin,          SDWORD,     0
  DefineVariable    sdMax,          SDWORD,     100
  DefineVariable    sdPos,          SDWORD,     0
  DefineVariable    sdStep,         SDWORD,     10      ;Step of PBM_STEPIT
  DefineVariable    dBarState,      DWORD,      PBST_NORMAL
  DefineVariable    dBarColor,      COLORREF,   NEO_CLR_DEFAULT
  DefineVariable    dBackBarColor,  COLORREF,   NEO_CLR_DEFAULT
  DefineVariable    dInterval,      DWORD,      0       ;[ms] PBS_MARQUEE: 0 = no block
  DefineVariable    dPhase,         DWORD,      0       ;[0.1 ms] Position of the block
  DefineVariable    dShown,         DWORD,      0       ;0 to NPG_WHOLE, it follows sdPos
  DefineVariable    dLastTick,      DWORD,      0       ;[0.1 ms] 0 = the movement starts
  DefineVariable    dMoving,        DWORD,      FALSE   ;The thread sends WM_NEO_STEP
  DefineVariable    dPending,       DWORD,      FALSE   ;The last WM_NEO_STEP was not processed yet
  DefineVariable    dQuit,          DWORD,      FALSE   ;Command for the thread
  DefineVariable    hThread,        HANDLE,     0
  DefineVariable    hWake,          HANDLE,     0       ;Event

  RedefineVariable  pClassName,     offset szNeoProgressClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NPG_PERIOD            equ   20000                       ;[0.1 ms] Way of the block of PBS_MARQUEE
NPG_GLIDE             equ   1500                        ;[0.1 ms] Time constant of the way to a new position
NPG_WHOLE             equ   100000h                     ;dShown of a full bar
NPG_FLUSH_MIN         equ   10                          ;[0.1 ms] A shorter DwmFlush has not waited

NpgFlushProc          typedef proto
PNpgFlushProc         typedef ptr NpgFlushProc

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoProgress.Animate
; Purpose:    Procedure of the thread. It waits for the refresh of the screen and sends WM_NEO_STEP.
; Arguments:  None.
; Return:     eax = Zero.

Method NeoProgress.Animate, uses xbx xsi
  local hDwm:HANDLE, pDwmFlush:PNpgFlushProc, qCounter:QWORD, qFrequency:QWORD, qStart:QWORD, dMissed:DWORD

  SetObject xsi
  m2z pDwmFlush
  m2z dMissed
  invoke QueryPerformanceFrequency, addr qFrequency
  mov hDwm, $invoke(LoadLibraryA, $OfsCStrA("dwmapi.dll"))
  .if xax != 0
    invoke GetProcAddress, hDwm, $OfsCStrA("DwmFlush")
    mov pDwmFlush, xax
  .endif
  .while [xsi].dQuit == FALSE
    .if [xsi].dMoving == FALSE
      invoke WaitForSingleObject, [xsi].hWake, INFINITE
      .continue
    .endif
    invoke IsWindowVisible, [xsi].hWnd
    .if eax == FALSE
      invoke WaitForSingleObject, [xsi].hWake, 200
      .continue
    .endif
    ;A timer has steps of 15.6 ms, the screen e.g. 16.7 ms: the movement would stutter
    mov ebx, 10
    .if pDwmFlush != NULL
      invoke QueryPerformanceCounter, addr qStart
      invoke pDwmFlush
      .if SDWORD ptr eax >= 0
        invoke QueryPerformanceCounter, addr qCounter
        fild qCounter
        fild qStart
        fsubp st(1), st(0)
        fmul $CReal4(10000.0)
        fild qFrequency
        fdivp st(1), st(0)
        fistp qStart
        .if DWORD ptr qStart < NPG_FLUSH_MIN
          inc dMissed
        .else
          m2z dMissed
        .endif
        .if dMissed < 3
          xor ebx, ebx
        .endif
      .endif
    .endif
    .if ebx != 0                                        ;No composition of the desktop
      invoke WaitForSingleObject, [xsi].hWake, ebx
    .endif
    .break .if [xsi].dQuit != FALSE
    .if [xsi].dPending == FALSE
      invoke QueryPerformanceCounter, addr qCounter
      fild qCounter
      fmul $CReal4(10000.0)
      fild qFrequency
      fdivp st(1), st(0)
      fistp qCounter
      mov [xsi].dPending, TRUE
      mov ebx, DWORD ptr qCounter
      invoke PostMessage, [xsi].hWnd, WM_NEO_STEP, 0, xbx
      .if eax == FALSE
        m2z [xsi].dPending
      .endif
    .endif
  .endw
  .if hDwm != 0
    invoke FreeLibrary, hDwm
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoProgress.GetAccess
; Purpose:    Describe the control for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO, zeroed except dPart and pName.
; Return:     Nothing.

Method NeoProgress.GetAccess, uses xbx xsi, pInfo:PNEO_ACCESS_INFO
  SetObject xsi
  mov xbx, pInfo
  assume xbx:ptr NEO_ACCESS_INFO
  ACall xsi.GetAccess, xbx
  mov [xbx].dType, UIA_ProgressBarControlTypeId
  .ifBitClr [xsi].dStyle, PBS_MARQUEE                   ;Otherwise there is no value
    mov [xbx].dPatterns, NAP_RANGE
    m2m [xbx].sdValue, [xsi].sdPos, eax
    m2m [xbx].sdMin, [xsi].sdMin, eax
    m2m [xbx].sdMax, [xsi].sdMax, eax
  .endif
  or [xbx].dFlags, NAF_READONLY
  .if [xbx].pName != NULL
    BitSet [xbx].dFlags, NAF_NAME
    invoke GetWindowTextW, [xsi].hWnd, [xbx].pName, 256 ;Own text first
    .if eax == 0
      OCall xsi.GetLabelName, [xbx].pName
    .endif
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoProgress.GetBar
; Purpose:    Compute the filled part.
; Arguments:  Arg1: -> RECT, inner area of the bar.
;             Arg2: -> POINT that receives start and end, in 1/256 pixel from the left or lower
;             side.
; Return:     Nothing.

Method NeoProgress.GetBar, uses xbx xdi xsi, pRect:PRECT, pSpan:PPOINT
  local dBlock:DWORD

  SetObject xsi
  mov xbx, pRect
  mov eax, [xbx].RECT.right
  sub eax, [xbx].RECT.left
  .ifBitSet [xsi].dStyle, PBS_VERTICAL
    mov eax, [xbx].RECT.bottom
    sub eax, [xbx].RECT.top
  .endif
  sMax eax, 0, eax
  shl eax, 8
  mov edi, eax                                          ;edi = length
  mov xbx, pSpan
  m2z [xbx].POINT.x
  m2z [xbx].POINT.y
  .ifBitSet [xsi].dStyle, PBS_MARQUEE
    ;A block of 30% runs from outside to outside
    .if [xsi].dInterval != 0
      mov dBlock, $32($invoke(MulDiv, edi, 3, 10))
      add eax, edi
      invoke MulDiv, eax, [xsi].dPhase, NPG_PERIOD
      mov ecx, eax
      sub eax, dBlock
      sMax eax, 0, eax
      mov [xbx].POINT.x, eax
      sMin ecx, edi, ecx
      mov [xbx].POINT.y, ecx
    .endif
  .else
    invoke MulDiv, edi, [xsi].dShown, NPG_WHOLE
    mov [xbx].POINT.y, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoProgress.GetBarColor
; Purpose:    Return the color of the filled area.
; Arguments:  None.
; Return:     eax = COLORREF.

Method NeoProgress.GetBarColor, uses xsi
  SetObject xsi
  mov xdx, [xsi].pTheme
  mov ecx, [xdx].$Obj(NeoTheme).dState
  .if [xsi].dCtlState & NEOS_DISABLED
    OCall xsi.GetColor, NTC_BORDER_DISABLED
  .elseif !(ecx & NTS_HIGHCONTRAST) && [xsi].dBarState == PBST_ERROR
    mov eax, $RGB(196,043,028)
    .if ecx & NTS_DARK
      mov eax, $RGB(255,108,096)
    .endif
  .elseif !(ecx & NTS_HIGHCONTRAST) && [xsi].dBarState == PBST_PAUSED
    mov eax, $RGB(202,143,000)
    .if ecx & NTS_DARK
      mov eax, $RGB(252,200,060)
    .endif
  .elseif [xsi].dBarColor != NEO_CLR_DEFAULT
    mov eax, [xsi].dBarColor
  .else
    OCall xsi.GetColor, NTC_ACCENT
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoProgress.GetTarget
; Purpose:    Return the position as part of the whole bar.
; Arguments:  None.
; Return:     eax = 0 to NPG_WHOLE.

Method NeoProgress.GetTarget, uses xbx xsi
  SetObject xsi
  xor eax, eax
  mov ebx, [xsi].sdMax
  sub ebx, [xsi].sdMin                                  ;Unsigned
  .if ebx != 0
    mov eax, [xsi].sdPos
    sub eax, [xsi].sdMin
    mov ecx, NPG_WHOLE
    mul ecx                                             ;64 bit, the whole range is possible
    div ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoProgress.OnDeltaPos
; Purpose:    Event procedure for PBM_DELTAPOS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous position.

Method NeoProgress.OnDeltaPos,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, DWORD ptr wParam
  add eax, [xcx].sdPos
  OCall xcx.SetPos, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoProgress.OnDestroy
; Purpose:    Event procedure for WM_DESTROY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoProgress.OnDestroy, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].hThread != 0
    mov [xsi].dQuit, TRUE
    invoke SetEvent, [xsi].hWake
    invoke WaitForSingleObject, [xsi].hThread, INFINITE
    invoke CloseHandle, [xsi].hThread
    m2z [xsi].hThread
  .endif
  .if [xsi].hWake != 0
    invoke CloseHandle, [xsi].hWake
    m2z [xsi].hWake
  .endif
  m2z [xsi].dMoving
  ACall xsi.OnDestroy, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoProgress.OnGetBarColor
; Purpose:    Event procedure for PBM_GETBARCOLOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Color.

Method NeoProgress.OnGetBarColor,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dBarColor
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoProgress.OnGetBkColor
; Purpose:    Event procedure for PBM_GETBKCOLOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Color.

Method NeoProgress.OnGetBkColor,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dBackBarColor
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoProgress.OnGetPos
; Purpose:    Event procedure for PBM_GETPOS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Position.

Method NeoProgress.OnGetPos,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].sdPos
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoProgress.OnGetRange
; Purpose:    Event procedure for PBM_GETRANGE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Lowest position if the first parameter is TRUE, otherwise the highest.

Method NeoProgress.OnGetRange,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xdx, lParam
  .if xdx != NULL
    m2m [xdx].PBRANGE.iLow, [xcx].sdMin, eax
    m2m [xdx].PBRANGE.iHigh, [xcx].sdMax, eax
  .endif
  mov eax, [xcx].sdMax
  .if wParam != FALSE
    mov eax, [xcx].sdMin
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoProgress.OnGetState
; Purpose:    Event procedure for PBM_GETSTATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = PBST_xxx.

Method NeoProgress.OnGetState,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dBarState
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoProgress.OnGetStep
; Purpose:    Event procedure for PBM_GETSTEP message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Step.

Method NeoProgress.OnGetStep,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].sdStep
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoProgress.OnSetBarColor
; Purpose:    Event procedure for PBM_SETBARCOLOR message. CLR_DEFAULT = color of the theme.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous color.

Method NeoProgress.OnSetBarColor, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].dBarColor
  m2m [xsi].dBarColor, DWORD ptr lParam, eax
  OCall xsi.Invalidate
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoProgress.OnSetBkColor
; Purpose:    Event procedure for PBM_SETBKCOLOR message. CLR_DEFAULT = color of the theme.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous color.

Method NeoProgress.OnSetBkColor, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].dBackBarColor
  m2m [xsi].dBackBarColor, DWORD ptr lParam, eax
  OCall xsi.Invalidate
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoProgress.OnSetMarquee
; Purpose:    Event procedure for PBM_SETMARQUEE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method NeoProgress.OnSetMarquee, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  m2z [xsi].dInterval
  .if wParam != FALSE
    mov eax, DWORD ptr lParam
    .if eax == 0
      mov eax, 30
    .endif
    mov [xsi].dInterval, eax
    OCall xsi.StartMoving
  .else
    m2z [xsi].dPhase
  .endif
  OCall xsi.Invalidate
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoProgress.OnSetPos
; Purpose:    Event procedure for PBM_SETPOS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous position.

Method NeoProgress.OnSetPos,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.SetPos, SDWORD ptr wParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoProgress.OnSetRange
; Purpose:    Event procedure for PBM_SETRANGE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous range.

Method NeoProgress.OnSetRange,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  movzx edx, lParam.DOUBLEWORD.LoWrd
  movzx eax, lParam.DOUBLEWORD.HiWrd
  OCall xcx.SetRange, edx, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoProgress.OnSetRange32
; Purpose:    Event procedure for PBM_SETRANGE32 message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous range.

Method NeoProgress.OnSetRange32,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.SetRange, SDWORD ptr wParam, SDWORD ptr lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoProgress.OnSetState
; Purpose:    Event procedure for PBM_SETSTATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous state.

Method NeoProgress.OnSetState, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].dBarState
  mov eax, DWORD ptr wParam
  .if eax >= PBST_NORMAL && eax <= PBST_PAUSED
    mov [xsi].dBarState, eax
    .if ([xsi].dStyle & PBS_MARQUEE) && [xsi].dInterval != 0
      OCall xsi.StartMoving
    .endif
    OCall xsi.Invalidate
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoProgress.OnSetStep
; Purpose:    Event procedure for PBM_SETSTEP message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous step.

Method NeoProgress.OnSetStep,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov edx, DWORD ptr wParam
  mov eax, [xcx].sdStep
  mov [xcx].sdStep, edx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoProgress.OnStep
; Purpose:    Event procedure for WM_NEO_STEP message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoProgress.OnStep, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  m2z [xsi].dPending
  .if [xsi].dMoving != FALSE
    ;Time since the last step
    mov eax, DWORD ptr lParam
    mov ebx, eax
    sub ebx, [xsi].dLastTick
    .if [xsi].dLastTick == 0 || ebx > 2000              ;The first one, or after a pause
      mov ebx, 160
    .endif
    mov [xsi].dLastTick, eax

    .ifBitSet [xsi].dStyle, PBS_MARQUEE
      .if [xsi].dInterval != 0 && [xsi].dBarState == PBST_NORMAL
        mov eax, ebx
        add eax, [xsi].dPhase
        xor edx, edx
        mov ecx, NPG_PERIOD
        div ecx
        mov [xsi].dPhase, edx
      .else
        m2z [xsi].dMoving                               ;It stands still
      .endif
    .else
      mov edi, $32($OCall(xsi.GetTarget))
      sub edi, [xsi].dShown                             ;The way that is left
      lea eax, [ebx + NPG_GLIDE]
      invoke MulDiv, edi, ebx, eax
      add [xsi].dShown, eax
      sub edi, eax
      .if SDWORD ptr edi < NPG_WHOLE/4096 && SDWORD ptr edi > -NPG_WHOLE/4096
        add [xsi].dShown, edi
        m2z [xsi].dMoving
      .endif
    .endif
    OCall xsi.Invalidate
    invoke UpdateWindow, [xsi].hWnd
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoProgress.OnStepIt
; Purpose:    Event procedure for PBM_STEPIT message. At the end it starts again.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous position.

Method NeoProgress.OnStepIt, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, [xsi].sdPos
  add eax, [xsi].sdStep
  mov ebx, [xsi].sdMax
  sub ebx, [xsi].sdMin
  .if SDWORD ptr ebx > 0
    .if SDWORD ptr eax > [xsi].sdMax
      sub eax, [xsi].sdMin
      xor edx, edx
      div ebx
      mov eax, edx
      add eax, [xsi].sdMin
    .elseif SDWORD ptr eax < [xsi].sdMin
      mov ecx, [xsi].sdMin
      sub ecx, eax
      mov eax, ecx
      xor edx, edx
      div ebx
      mov eax, [xsi].sdMax
      sub eax, edx
    .endif
  .endif
  OCall xsi.SetPos, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoProgress.OnStyleChanged
; Purpose:    Event procedure for WM_STYLECHANGED message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoProgress.OnStyleChanged, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if SDWORD ptr wParam == GWL_STYLE
    mov xax, lParam
    m2m [xsi].dStyle, [xax].STYLESTRUCT.styleNew, ecx
    .if ([xsi].dStyle & PBS_MARQUEE) && [xsi].dInterval != 0
      OCall xsi.StartMoving
    .endif
    OCall xsi.Invalidate
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoProgress.Paint
; Purpose:    Paint the bar.
; Arguments:  Arg1: -> Client RECT.
; Return:     Nothing.

Method NeoProgress.Paint, uses xbx xsi, pRect:PRECT
  local Rct:RECT, Span:POINT, dRadius:DWORD, dPixel:DWORD, BackColor:COLORREF, BarColor:COLORREF

  SetObject xsi
  mov xbx, pRect
  CloneRect Rct, RECT ptr [xbx], xax
  mov dRadius, $32($OCall(xsi.Scale, NEO_RADIUS))
  mov dPixel, $32($OCall(xsi.Scale, 1))
  mov ebx, NTC_BORDER
  .ifBitSet [xsi].dCtlState, NEOS_DISABLED
    mov ebx, NTC_BORDER_DISABLED
  .endif
  OCall xsi.GetColor, ebx
  OCall xsi.FillBox, addr Rct, dRadius, eax
  mov ebx, dPixel
  neg ebx
  GrowRect Rct, ebx
  mov eax, dPixel
  sub dRadius, eax
  mov eax, [xsi].dBackBarColor
  .if eax == NEO_CLR_DEFAULT
    OCall xsi.GetColor, NTC_TRACK
  .endif
  mov BackColor, eax
  OCall xsi.FillBox, addr Rct, dRadius, eax
  OCall xsi.PaintFrameEdge, addr Rct, NEO_EDGE_SUNKEN
  OCall xsi.GetBar, addr Rct, addr Span
  mov BarColor, $32($OCall(xsi.GetBarColor))
  .ifBitSet [xsi].dStyle, PBS_VERTICAL                  ;From the bottom to the top, whole pixels
    mov eax, Span.x
    add eax, 128
    sar eax, 8
    mov ecx, Span.y
    add ecx, 128
    sar ecx, 8
    mov edx, Rct.bottom
    sub edx, ecx
    mov Rct.top, edx
    sub Rct.bottom, eax
    OCall xsi.FillBox, addr Rct, dRadius, BarColor
  .else
    OCall xsi.PaintBar, addr Rct, addr Span, dRadius, BarColor, BackColor
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoProgress.PaintBar
; Purpose:    Paint a horizontal bar. Its ends can be between two pixels.
; Arguments:  Arg1: -> RECT, inner area.
;             Arg2: -> POINT, start and end from GetBar.
;             Arg3: Corner radius.
;             Arg4: Color of the bar.
;             Arg5: Color behind it.
; Return:     Nothing.

Method NeoProgress.PaintBar, uses xbx xdi xsi, pRect:PRECT, pSpan:PPOINT, dRadius:DWORD, \
                                                BarColor:COLORREF, BackColor:COLORREF
  local Rct:RECT, sdStart:SDWORD, sdEnd:SDWORD, sdFirst:SDWORD, sdLast:SDWORD, sdTop:SDWORD, sdBottom:SDWORD
  local r4Left:REAL4, r4Right:REAL4, r4PosY:REAL4, r4Line:REAL4

  SetObject xsi
  mov xbx, pRect
  mov xdi, pSpan
  mov eax, [xbx].RECT.left
  shl eax, 8
  mov ecx, eax
  add eax, [xdi].POINT.x
  add ecx, [xdi].POINT.y
  mov sdStart, eax                                      ;[1/256 pixel]
  mov sdEnd, ecx
  sub ecx, eax
  .if SDWORD ptr ecx <= 0
    ExitMethod
  .endif

  ;Corners, see NeoWindow.FillBox
  sar ecx, 9                                            ;Half of the width
  uMin ecx, dRadius, ecx
  mov eax, [xbx].RECT.bottom
  sub eax, [xbx].RECT.top
  shr eax, 1
  uMin eax, ecx, ecx
  mov xdx, [xsi].pTheme
  uMin ecx, [xdx].$Obj(NeoTheme).dRadius, ecx
  mov edi, ecx                                          ;edi = radius
  m2m sdTop, [xbx].RECT.top, eax
  m2m sdBottom, [xbx].RECT.bottom, eax
  or BarColor, 0FF000000h
  .if edi != 0
    ;Two thick smooth lines with round ends are the upper and the lower part
    add sdTop, edi
    sub sdBottom, edi
    mov eax, edi
    shl eax, 8
    add eax, sdStart
    sub eax, 128
    mov sdFirst, eax
    fild sdFirst
    fmul $CReal4(0.00390625)
    fstp r4Left
    mov eax, edi
    shl eax, 8
    neg eax
    add eax, sdEnd
    sub eax, 128
    mov sdLast, eax
    fild sdLast
    fmul $CReal4(0.00390625)
    fstp r4Right
    mov sdFirst, edi
    fild sdFirst
    fadd st(0), st(0)
    fstp r4Line
    fild sdTop
    fsub $CReal4(0.5)
    fstp r4PosY
    OCall [xsi].Canvas::PixelCanvas.DrawSmoothLine, r4Left, r4PosY, r4Right, r4PosY, r4Line, BarColor
    fild sdBottom
    fsub $CReal4(0.5)
    fstp r4PosY
    OCall [xsi].Canvas::PixelCanvas.DrawSmoothLine, r4Left, r4PosY, r4Right, r4PosY, r4Line, BarColor
  .endif

  ;Middle: whole pixels, and at the ends pixels that are covered in part
  m2m Rct.top, sdTop, eax
  m2m Rct.bottom, sdBottom, eax
  .if SDWORD ptr eax > Rct.top
    mov eax, sdStart
    add eax, 255
    sar eax, 8
    mov sdFirst, eax
    mov ecx, sdEnd
    sar ecx, 8
    mov sdLast, ecx
    .if SDWORD ptr eax < ecx
      mov Rct.left, eax
      mov Rct.right, ecx
      OCall [xsi].Canvas::PixelCanvas.FillArea, addr Rct, BarColor, PXC_OP_COPY
    .endif
    mov eax, sdFirst
    .if SDWORD ptr eax <= sdLast
      mov ebx, sdStart
      neg ebx
      and ebx, 255                                      ;Part of the pixel before the first one
      .if ebx != 0
        mov Rct.right, eax
        dec eax
        mov Rct.left, eax
        OCall [xsi].pTheme::NeoTheme.MixColors, BackColor, BarColor, ebx
        or eax, 0FF000000h
        OCall [xsi].Canvas::PixelCanvas.FillArea, addr Rct, eax, PXC_OP_COPY
      .endif
      mov ebx, sdEnd
      and ebx, 255                                      ;Part of the pixel behind the last one
      .if ebx != 0
        mov eax, sdLast
        mov Rct.left, eax
        inc eax
        mov Rct.right, eax
        OCall [xsi].pTheme::NeoTheme.MixColors, BackColor, BarColor, ebx
        or eax, 0FF000000h
        OCall [xsi].Canvas::PixelCanvas.FillArea, addr Rct, eax, PXC_OP_COPY
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoProgress.PartAt
; Purpose:    A progress bar has no part that can be pressed.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     eax = NEO_PART_NONE.

Method NeoProgress.PartAt,, sdX:SDWORD, sdY:SDWORD
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoProgress.SetPos
; Purpose:    Set the position. It is limited to the range.
; Arguments:  Arg1: New position.
; Return:     eax = Previous position.

Method NeoProgress.SetPos, uses xbx xdi xsi, sdNewPos:SDWORD
  local dAnimate:DWORD

  SetObject xsi
  sMax sdNewPos, [xsi].sdMin, eax
  .if SDWORD ptr eax > [xsi].sdMax
    mov eax, [xsi].sdMax
  .endif
  mov ebx, [xsi].sdPos
  .if eax != ebx
    mov [xsi].sdPos, eax
    mov edi, $32($OCall(xsi.GetTarget))
    ;Glide or jump?
    mov dAnimate, FALSE
    .if edi != NPG_WHOLE && !([xsi].dStyle & PBS_MARQUEE) && \
        (edi > [xsi].dShown || ([xsi].dStyle & PBS_SMOOTHREVERSE))
      invoke IsWindowVisible, [xsi].hWnd
      .if eax != FALSE
        invoke SystemParametersInfo, 1042h, 0, addr dAnimate, 0 ;SPI_GETCLIENTAREAANIMATION
      .endif
    .endif
    .if dAnimate != FALSE
      OCall xsi.StartMoving
    .else
      mov [xsi].dShown, edi
      OCall xsi.Invalidate
    .endif
    OCall xsi.NotifyAccess
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoProgress.SetRange
; Purpose:    Set the range. The position is limited to it.
; Arguments:  Arg1: Lowest position.
;             Arg2: Highest position.
; Return:     eax = Previous range, LOWORD = lowest, HIWORD = highest position.

Method NeoProgress.SetRange, uses xbx xsi, sdNewMin:SDWORD, sdNewMax:SDWORD
  SetObject xsi
  movzx ebx, WORD ptr [xsi].sdMin
  mov eax, [xsi].sdMax
  shl eax, 16
  or ebx, eax
  mov eax, sdNewMin
  mov [xsi].sdMin, eax
  sMax sdNewMax, eax, ecx
  mov [xsi].sdMax, ecx
  OCall xsi.SetPos, [xsi].sdPos
  mov [xsi].dShown, $32($OCall(xsi.GetTarget))
  OCall xsi.Invalidate
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoProgress.StartMoving
; Purpose:    Let the thread send WM_NEO_STEP until dMoving is FALSE.
; Arguments:  None.
; Return:     Nothing.

Method NeoProgress.StartMoving, uses xsi
  SetObject xsi
  .if [xsi].dMoving == FALSE
    m2z [xsi].dLastTick
    mov [xsi].dMoving, TRUE
    .if [xsi].hWake == 0
      mov [xsi].hWake, $invoke(CreateEvent, NULL, FALSE, FALSE, NULL)
    .endif
    .if [xsi].hThread == 0
      invoke CreateThread, NULL, 0, $MethodAddr(NeoProgress.Animate), xsi, 0, NULL
      mov [xsi].hThread, xax
    .endif
    invoke SetEvent, [xsi].hWake
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoProgress.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoProgress.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoProgressClass, $MethodAddr(NeoProgress.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoProgress.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoProgress.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoProgressID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
