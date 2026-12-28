; ==================================================================================================
; Title:      NeoSpinner.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoSpinner objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoSpinnerClass, "OAC_NeoSpinner"
else
  externdef szNeoSpinnerClass:CHR                       ;Defined in the object library
endif

DEF_NEOSPINNER        textequ <DEF_NEOCONTROL>

;Styles and messages: see NeoAnimation

NSNM_SETTURN          equ   WM_USER + 20                ;wParam = ms for a turn, lParam = steps, see SetTurn


; --------------------------------------------------------------------------------------------------
; Object:     NeoSpinner
; Purpose:    Show with a turning circle of dots or a turning picture that something is going on.
; Notes:      - It does what SpinningThrobber does, but as a Neo control: no layered window, so no entry in
;               the manifest is needed.
;             - SetImage loads the picture. Without a picture it is a circle of 8 dots.
;             - SetTurn sets the time for a turn and the number of steps, 0 = the picture turns smoothly.
;             - Start, Stop, Freeze, Resume, SetFade, SetColor, styles, messages: see NeoAnimation.
;             - Dialog resource: CONTROL "", ID, "OAC_NeoSpinner", 1, x, y, w, h
;               With a picture:  CONTROL "BUSY", ID, "OAC_NeoSpinner", 5, x, y, w, h

Object NeoSpinner, NeoSpinnerID, NeoAnimation
  RedefineMethod    DrawFrame,      POINTER, PRECT, DWORD, DWORD
  RedefineMethod    GetFrameTime
  RedefineMethod    GetIdealSize,   PPOINT
  VirtualMethod     SetImage,       PSTRING, DWORD
  VirtualMethod     SetTurn,        DWORD, DWORD
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualEvent      OnSetTurn,      NSNM_SETTURN

  DefineVariable    dTurnTime,      DWORD,      1000    ;[ms]
  DefineVariable    dSteps,         DWORD,      0       ;Of the picture, 0 = smooth

  RedefineVariable  pClassName,     offset szNeoSpinnerClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NEO_SPIN_DOTS         equ   8

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoSpinner.DrawFrame
; Purpose:    Draw the picture or the dots. The first dot is the largest.
; Arguments:  Arg1: -> PixelCanvas.
;             Arg2: -> RECT of the control.
;             Arg3: Time since the start, 1 ms = NEO_ANIM_TICKS.
;             Arg4: State of the fading, 1 to 255.
; Return:     Nothing.

Method NeoSpinner.DrawFrame, uses xbx xdi xsi, pCanvas:POINTER, pRect:PRECT, dTime:DWORD, dLevel:DWORD
  local r4Angle:REAL4, r4Radius:REAL4, r4Unit:REAL4, r4MidX:REAL4, r4MidY:REAL4, sdWork:SDWORD, dTurn:DWORD
  local r4X:REAL4, r4X2:REAL4, r4Y:REAL4, r4Size:REAL4, dClr:COLORREF, dPhase:DWORD

  SetObject xsi
  mov xbx, pRect
  imul eax, [xsi].dTurnTime, NEO_ANIM_TICKS
  mov dTurn, eax
  mov eax, dTime
  xor edx, edx
  div dTurn
  mov dPhase, edx                                       ;Time in this turn

  .if [xsi].Images.dCount != 0
    fild dPhase
    fidiv dTurn
    .if [xsi].dSteps != 0
      mov eax, dPhase
      mul [xsi].dSteps
      div dTurn
      mov sdWork, eax
      fstp st(0)
      fild sdWork
      fidiv [xsi].dSteps
    .endif
    fmul $CReal4(6.2831853)
    fstp r4Angle
    mov xdi, $OCall([xsi].Images::Collection.ItemAt, 0)
    OCall xsi.DrawImage, pCanvas, xdi, xbx, r4Angle, dLevel

  .else
    mov eax, dPhase
    shl eax, $Log2(NEO_SPIN_DOTS)
    xor edx, edx
    div dTurn
    mov dPhase, eax                                     ;Place of the first dot
    mov eax, dLevel
    shl eax, 24
    or eax, [xsi].dClrNow
    mov dClr, eax

    mov eax, [xbx].RECT.left
    add eax, [xbx].RECT.right
    dec eax
    mov sdWork, eax
    fild sdWork
    fmul $CReal4(0.5)
    fstp r4MidX
    mov eax, [xbx].RECT.top
    add eax, [xbx].RECT.bottom
    dec eax
    mov sdWork, eax
    fild sdWork
    fmul $CReal4(0.5)
    fstp r4MidY
    mov eax, [xbx].RECT.right
    sub eax, [xbx].RECT.left
    mov ecx, [xbx].RECT.bottom
    sub ecx, [xbx].RECT.top
    sMin eax, ecx, eax
    mov sdWork, eax
    fild sdWork
    fimul dLevel
    fmul $CReal4(0.0039215686)
    fst r4Radius
    fmul $CReal4(0.025)                                 ;Largest dot: 1/5 of the size
    fstp r4Unit
    fld r4Radius
    fmul $CReal4(0.4)
    fstp r4Radius

    xor edi, edi
    .while edi < NEO_SPIN_DOTS
      ;Angle: from the first dot against the direction of the movement
      mov eax, dPhase
      sub eax, edi
      mov sdWork, eax
      fild sdWork
      fmul $CReal4(0.78539816)                          ;Pi/4
      fsincos
      fmul r4Radius
      fsubr r4MidY
      fstp r4Y
      fmul r4Radius
      fadd r4MidX
      fst r4X
      fadd $CReal4(0.01)
      fstp r4X2
      mov ecx, NEO_SPIN_DOTS
      sub ecx, edi
      mov sdWork, ecx
      fild sdWork
      fmul r4Unit
      fstp r4Size
      OCall pCanvas::PixelCanvas.DrawSmoothLine, r4X, r4Y, r4X2, r4Y, r4Size, dClr
      inc edi
    .endw
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSpinner.GetFrameTime
; Purpose:    Return the time between two frames.
; Arguments:  None.
; Return:     eax = Time in ms.

Method NeoSpinner.GetFrameTime
  SetObject xcx
  mov eax, [xcx].dTurnTime
  .if [xcx].Images.dCount == 0
    shr eax, $Log2(NEO_SPIN_DOTS)
  .elseif [xcx].dSteps != 0
    xor edx, edx
    div [xcx].dSteps
  .else
    xor eax, eax                                        ;As fast as possible
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSpinner.GetIdealSize
; Purpose:    Return the best size of the control.
; Arguments:  Arg1: -> POINT that receives width and height in pixels.
; Return:     Nothing.

Method NeoSpinner.GetIdealSize, uses xbx xsi, pSize:PPOINT
  SetObject xsi
  mov xbx, pSize
  OCall xsi.GetImageSize, xbx
  .if eax == FALSE
    OCall xsi.Scale, NEO_TARGET_MOUSE
    mov [xbx].POINT.x, eax
    mov [xbx].POINT.y, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSpinner.OnSetTurn
; Purpose:    Event procedure for NSNM_SETTURN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoSpinner.OnSetTurn,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, DWORD ptr lParam
  OCall xcx.SetTurn, DWORD ptr wParam, eax
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSpinner.SetImage
; Purpose:    Show a turning picture instead of the dots.
; Arguments:  Arg1: -> Resource name or NULL = dots.
;             Arg2: NAMS_BMP or NAMS_PNG.
; Return:     eax = TRUE if succeeded.

Method NeoSpinner.SetImage, uses xsi, pName:PSTRING, dType:DWORD
  SetObject xsi
  OCall xsi.ClearImages
  mov eax, TRUE
  .if pName != NULL
    OCall xsi.AddImage, pName, dType
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSpinner.SetTurn
; Purpose:    Set the speed.
; Arguments:  Arg1: Time for a turn in ms, 100 or more.
;             Arg2: Number of steps of the picture, e.g. 12, or 0 = it turns smoothly.
; Return:     Nothing.

Method NeoSpinner.SetTurn, uses xsi, dTime:DWORD, dNumber:DWORD
  SetObject xsi
  invoke EnterCriticalSection, addr [xsi].Lock1
  mov eax, dTime
  .if eax < 100
    mov eax, 100
  .endif
  mov [xsi].dTurnTime, eax
  m2m [xsi].dSteps, dNumber, eax
  invoke LeaveCriticalSection, addr [xsi].Lock1
  OCall xsi.WakeUp
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSpinner.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoSpinner.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoSpinnerClass, $MethodAddr(NeoSpinner.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSpinner.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoSpinner.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoSpinnerID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
