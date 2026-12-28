; ==================================================================================================
; Title:      NeoThrobber.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Purpose:    ObjAsm support of NeoThrobber objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             Version C.1.1, December 2026
;               - The turning circle is NeoSpinner now. This control shows running dots or pictures.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoThrobberClass, "OAC_NeoThrobber"
else
  externdef szNeoThrobberClass:CHR                      ;Defined in the object library
endif

DEF_NEOTHROBBER       textequ <DEF_NEOCONTROL>

;Styles and messages: see NeoAnimation


; --------------------------------------------------------------------------------------------------
; Object:     NeoThrobber
; Purpose:    Show with running dots or a series of pictures that something is going on.
; Notes:      - It does what MovingThrobber does, but as a Neo control: no layered window, so no entry in the
;               manifest is needed.
;             - Without pictures: dots run across the width. They come from the left side, slow down in the
;               middle and leave faster on the right side. Make the control wide and low, e.g. as wide as
;               the window and 6 dialog units high.
;             - With pictures: AddImage and AddImages load them, they are shown one after the other.
;               SetInterval sets the time of a picture.
;             - Start, Stop, Freeze, Resume, SetFade, SetColor, styles, messages: see NeoAnimation.
;             - Dialog resource: CONTROL "", ID, "OAC_NeoThrobber", 1, x, y, w, h
;               With pictures:   CONTROL "BUSY1|BUSY2|BUSY3", ID, "OAC_NeoThrobber", 5, x, y, w, h

Object NeoThrobber, NeoThrobberID, NeoAnimation
  RedefineMethod    DrawFrame,      POINTER, PRECT, DWORD, DWORD
  RedefineMethod    GetFrameTime
  RedefineMethod    GetIdealSize,   PPOINT
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  RedefineVariable  pClassName,     offset szNeoThrobberClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NEO_RUN_DOTS          equ   5
NEO_RUN_DOT           equ   4                           ;Diameter at 96 DPI
NEO_RUN_TIME          equ   2000*NEO_ANIM_TICKS         ;Way of a dot, see DrawFrame
NEO_RUN_DELAY         equ   160*NEO_ANIM_TICKS          ;Between two dots
NEO_RUN_CYCLE         equ   3000*NEO_ANIM_TICKS         ;Until the first dot comes again

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoThrobber.DrawFrame
; Purpose:    Draw a picture or the dots.
; Arguments:  Arg1: -> PixelCanvas.
;             Arg2: -> RECT of the control.
;             Arg3: Time since the start, 1 ms = NEO_ANIM_TICKS.
;             Arg4: State of the fading, 1 to 255.
; Return:     Nothing.

Method NeoThrobber.DrawFrame, uses xbx xdi xsi, pCanvas:POINTER, pRect:PRECT, dTime:DWORD, dLevel:DWORD
  local r4X:REAL4, r4X2:REAL4, r4Y:REAL4, r4Size:REAL4
  local dClr:COLORREF, sdWork:SDWORD, sdSize:SDWORD, sdWidth:SDWORD, r4Zero:REAL4

  SetObject xsi
  mov xbx, pRect
  .if [xsi].Images.dCount != 0
    imul ecx, [xsi].dInterval, NEO_ANIM_TICKS
    mov eax, dTime
    xor edx, edx
    div ecx
    xor edx, edx
    div [xsi].Images.dCount
    mov xdi, $OCall([xsi].Images::Collection.ItemAt, edx)
    m2z r4Zero
    OCall xsi.DrawImage, pCanvas, xdi, xbx, r4Zero, dLevel

  .else
    mov eax, dTime
    xor edx, edx
    mov ecx, NEO_RUN_CYCLE
    div ecx
    mov dTime, edx
    mov eax, dLevel
    shl eax, 24
    or eax, [xsi].dClrNow
    mov dClr, eax

    mov eax, [xbx].RECT.right
    sub eax, [xbx].RECT.left
    mov sdWidth, eax
    mov eax, [xbx].RECT.top
    add eax, [xbx].RECT.bottom
    dec eax
    mov sdWork, eax                                     ;x.0 = center of a pixel
    fild sdWork
    fmul $CReal4(0.5)
    fstp r4Y
    OCall xsi.Scale, NEO_RUN_DOT
    mov ecx, [xbx].RECT.bottom
    sub ecx, [xbx].RECT.top
    sMin eax, ecx, eax
    mov sdSize, eax
    fild sdSize
    fstp r4Size

    xor edi, edi
    .while edi < NEO_RUN_DOTS
      ;Time since this dot has started
      imul ecx, edi, NEO_RUN_DELAY
      mov eax, dTime
      sub eax, ecx
      .if SDWORD ptr eax > 0 && SDWORD ptr eax < NEO_RUN_TIME
        ;d = -1/2 to 1/2 is the time, p = 0 to 1 the place. In the middle half of the time a dot makes a
        ;third of its way: p = 1/2 + 2/3*d. Outside, 8/3*s^2 is added, with s = time to the middle
        ;half. So the speed never jumps.
        sub eax, NEO_RUN_TIME/2
        mov sdWork, eax
        fild sdWork
        fmul $CReal4(0.00005)                           ;1/NEO_RUN_TIME
        fld st(0)
        fmul $CReal4(0.66666667)
        fadd $CReal4(0.5)
        fxch st(1)                                      ;st0 = d, st1 = p
        mov eax, sdWork
        .if SDWORD ptr eax > NEO_RUN_TIME/4
          fsub $CReal4(0.25)
          fmul st(0), st(0)
          fmul $CReal4(2.6666667)
          faddp st(1), st(0)
        .elseif SDWORD ptr eax < -NEO_RUN_TIME/4
          fadd $CReal4(0.25)
          fmul st(0), st(0)
          fmul $CReal4(2.6666667)
          fsubp st(1), st(0)
        .else
          fstp st(0)
        .endif
        ;From completely outside to completely outside
        mov eax, sdWidth
        add eax, sdSize
        mov sdWork, eax
        fimul sdWork
        fiadd [xbx].RECT.left
        fld r4Size
        fmul $CReal4(0.5)
        fsubp st(1), st(0)
        fsub $CReal4(0.5)
        fst r4X
        fadd $CReal4(0.01)
        fstp r4X2
        OCall pCanvas::PixelCanvas.DrawSmoothLine, r4X, r4Y, r4X2, r4Y, r4Size, dClr
      .endif
      inc edi
    .endw
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoThrobber.GetFrameTime
; Purpose:    Return the time between two frames.
; Arguments:  None.
; Return:     eax = Time in ms.

Method NeoThrobber.GetFrameTime
  SetObject xcx
  xor eax, eax                                          ;As fast as possible
  .if [xcx].Images.dCount != 0
    mov eax, [xcx].dInterval
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoThrobber.GetIdealSize
; Purpose:    Return the best size of the control. With dots it can be as wide as wanted.
; Arguments:  Arg1: -> POINT that receives width and height in pixels.
; Return:     Nothing.

Method NeoThrobber.GetIdealSize, uses xbx xsi, pSize:PPOINT
  SetObject xsi
  mov xbx, pSize
  OCall xsi.GetImageSize, xbx
  .if eax == FALSE
    OCall xsi.Scale, 160
    mov [xbx].POINT.x, eax
    OCall xsi.Scale, 2*NEO_RUN_DOT
    mov [xbx].POINT.y, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoThrobber.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoThrobber.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoThrobberClass, $MethodAddr(NeoThrobber.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoThrobber.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoThrobber.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoThrobberID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
