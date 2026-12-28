; ==================================================================================================
; Title:      NeoAnimation.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoAnimation objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


DEF_NEOANIMATION      textequ <DEF_NEOCONTROL>

;Styles
NAMS_AUTOSTART        equ   BIT00                       ;It runs at once
NAMS_BMP              equ   BIT01                       ;The window text has the names of BMP resources
NAMS_PNG              equ   BIT02                       ;The window text has the names of PNG resources

;Messages
NAMM_START            equ   WM_USER + 1
NAMM_STOP             equ   WM_USER + 2
NAMM_ISRUNNING        equ   WM_USER + 3                 ;Returns TRUE if it runs
NAMM_SETCOLOR         equ   WM_USER + 4                 ;lParam = COLORREF or NEO_CLR_DEFAULT
NAMM_SETINTERVAL      equ   WM_USER + 5                 ;wParam = ms, see SetInterval
NAMM_SETFADE          equ   WM_USER + 6                 ;wParam = ms, 0 = no fading
NAMM_FREEZE           equ   WM_USER + 7                 ;wParam = TRUE: stand still, FALSE: go on
NAMM_ADDIMAGE         equ   WM_USER + 8                 ;wParam = NAMS_BMP or NAMS_PNG, lParam -> Resource name
NAMM_CLEARIMAGES      equ   WM_USER + 9

NEO_ANIM_TICKS        equ   10                          ;Units of time in a ms, for DrawFrame

ifndef NEO_CLR_DEFAULT
NEO_CLR_DEFAULT       equ   0FF000000h                  ;CLR_DEFAULT, color of the theme
endif

; --------------------------------------------------------------------------------------------------
; Object:     NeoAnimation
; Purpose:    Base of NeoSpinner and NeoThrobber: an animation that shows that something is going on.
; Notes:      - It runs in an own thread, so it goes on while the thread of the window is busy.
;             - Start and Stop fade in and out. SetFade sets the time. The size changes too.
;             - Freeze holds the animation, Resume goes on at the same place.
;             - Pictures come from the resources of the program: BMP or PNG (resource type "PNG"), with
;               transparency. A BMP with 32 bits uses its alpha channel. Without pictures, dots are shown in
;               the accent color of the theme or in the color of SetColor.
;             - A picture is shown in the center. Its size is meant for 96 DPI. It becomes smaller if the
;               control is too small for it.
;             - Dialog resource: with NAMS_BMP or NAMS_PNG the window text has the resource name of the
;               picture, several names are separated by |. NAMS_AUTOSTART starts it.
;             - The background is the background color of the theme.
;             - Programs need GdiPlus.lib and Ole32.lib (used by LoadPngFromResource).
;             - A static text before it gives the name for screen readers.
;             - Movements are in step with the screen refresh (DwmFlush). Without the desktop composition a frame
;               is drawn every 10 to 16 ms.
;             - Descendants redefine DrawFrame and GetFrameTime. Both are called by the thread too: they
;               must not send messages, and they only draw on the canvas of the argument.

Object NeoAnimation, NeoAnimationID, NeoControl
  RedefineMethod    Done
  RedefineMethod    GetAccess,        PNEO_ACCESS_INFO
  RedefineMethod    PartAt,           SDWORD, SDWORD
  RedefineMethod    Paint,            PRECT
  RedefineMethod    OnCreate,         WPARAM, LPARAM
  RedefineMethod    OnDestroy,        WPARAM, LPARAM

  ;For descendants
  VirtualMethod     DrawFrame,        POINTER, PRECT, DWORD, DWORD
  VirtualMethod     GetFrameTime

  VirtualMethod     AddImage,         PSTRING, DWORD
  VirtualMethod     AddImages,        POINTER, DWORD, DWORD
  VirtualMethod     ClearImages
  VirtualMethod     Freeze
  VirtualMethod     IsRunning
  VirtualMethod     Resume
  VirtualMethod     SetColor,         COLORREF
  VirtualMethod     SetFade,          DWORD
  VirtualMethod     SetInterval,      DWORD
  VirtualMethod     Start
  VirtualMethod     Stop

  VirtualEvent      OnAddImage,       NAMM_ADDIMAGE
  VirtualEvent      OnClearImages,    NAMM_CLEARIMAGES
  VirtualEvent      OnFreeze,         NAMM_FREEZE
  VirtualEvent      OnGetDlgCode,     WM_GETDLGCODE
  VirtualEvent      OnIsRunning,      NAMM_ISRUNNING
  VirtualEvent      OnSetColor,       NAMM_SETCOLOR
  VirtualEvent      OnSetFade,        NAMM_SETFADE
  VirtualEvent      OnSetInterval,    NAMM_SETINTERVAL
  VirtualEvent      OnStart,          NAMM_START
  VirtualEvent      OnStop,           NAMM_STOP

  Private
  StaticMethod      Animate
  StaticMethod      AddNames,         DWORD
  StaticMethod      DrawImage,        POINTER, POINTER, PRECT, REAL4, DWORD
  StaticMethod      GetImageSize,     PPOINT
  StaticMethod      GetLevel,         DWORD
  StaticMethod      GetTime
  StaticMethod      RenderFrame,      POINTER, PRECT, DWORD
  StaticMethod      StopThread
  StaticMethod      ToTicks,          POINTER
  StaticMethod      UpdateColors
  StaticMethod      WakeUp
  PrivateEnd

  DefineVariable    dClrDots,         COLORREF,   NEO_CLR_DEFAULT
  DefineVariable    dClrNow,          COLORREF,   0     ;Colors of the last Paint, for the thread
  DefineVariable    dClrBack,         COLORREF,   0
  DefineVariable    dInterval,        DWORD,      50    ;[ms] Time of a picture
  DefineVariable    dFadeTime,        DWORD,      250   ;[ms]
  DefineVariable    dFadeFrom,        DWORD,      0     ;0 to 255, state at dFadeStart
  DefineVariable    dFadeStart,       DWORD,      0     ;See GetTime
  DefineVariable    dMoveStart,       DWORD,      0     ;See GetTime
  DefineVariable    dFreezeTime,      DWORD,      0     ;See GetTime
  DefineVariable    dRunning,         DWORD,      FALSE ;Start was called, FALSE = Stop
  DefineVariable    dFrozen,          DWORD,      FALSE
  DefineVariable    dPainted,         DWORD,      FALSE ;The colors are known
  DefineVariable    dReady,           DWORD,      FALSE ;Lock, hWake and Images are initialized
  DefineVariable    dQuit,            DWORD,      FALSE ;Command for the thread
  DefineVariable    hThread,          HANDLE,     0
  DefineVariable    hWake,            HANDLE,     0     ;Event
  DefineVariable    Lock1,            CRITICAL_SECTION, {}  ;For all variables that the thread reads
  Embed             Images,           Collection        ;Pixelmaps with premultiplied alpha
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NEO_ANIM_SMOOTH       equ   10                          ;[ms] Between two frames of a movement
NEO_DWM_TIMING struct 1                                 ;Start of DWM_TIMING_INFO, it is packed
  dSize           DWORD     ?
  qRateRefresh    QWORD     ?
  qPeriod         QWORD     ?                           ;Time between two refreshes, unit as qVBlank
  qRateCompose    QWORD     ?
  qVBlank         QWORD     ?                           ;Last refresh, unit of QueryPerformanceCounter
  bRest           BYTE      256 dup(?)
NEO_DWM_TIMING ends

NeoDwmFlushProc       typedef proto
PNeoDwmFlushProc      typedef ptr NeoDwmFlushProc
NeoDwmTimingProc      typedef proto :HWND, :POINTER
PNeoDwmTimingProc     typedef ptr NeoDwmTimingProc

NEO_ANIM_HIDDEN       equ   200                         ;[ms] The window is not visible
NEO_ANIM_TYPES        equ   NAMS_BMP or NAMS_PNG
NEO_ANIM_NAMES        equ   1024                        ;Characters of all names in the window text

DrawImageChannel macro dSum:req, dChannel:req            ;;Only for DrawImage
  mov ecx, dShift
  lea ecx, [2*ecx + 16]
  mov eax, dSum
  shr eax, cl
  imul eax, dLevel
  movzx ecx, BYTE ptr [xbx + dChannel]
  imul ecx, dWeight
  add eax, ecx
  add eax, 127
  xor edx, edx
  mov ecx, 255
  div ecx
  .if eax > 255
    mov eax, 255
  .endif
  mov [xbx + dChannel], al
endm

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.AddImage
; Purpose:    Load a picture from the resources and add it at the end.
; Arguments:  Arg1: -> Resource name.
;             Arg2: NAMS_BMP or NAMS_PNG.
; Return:     eax = TRUE if succeeded.

Method NeoAnimation.AddImage, uses xbx xdi xsi, pName:PSTRING, dType:DWORD
  local hBitmap:HBITMAP, hDC:HDC, dAlpha:DWORD, dStraight:DWORD

  SetObject xsi
  .if dType == NAMS_PNG
    mov hBitmap, $invoke(LoadPngFromResource, pName)
  .else
    mov hBitmap, $invoke(LoadImage, hInstance, pName, IMAGE_BITMAP, 0, 0, LR_CREATEDIBSECTION)
  .endif
  .if hBitmap == 0
    xor eax, eax
    ExitMethod
  .endif

  mov xdi, $New(Pixelmap)
  mov hDC, $invoke(GetDC, 0)
  OCall xdi::Pixelmap.LoadBmp, NULL, hDC, hBitmap
  invoke ReleaseDC, 0, hDC
  invoke DeleteObject, hBitmap
  .if [xdi].$Obj(Pixelmap).pPixels == NULL
    Destroy xdi
    xor eax, eax
    ExitMethod
  .endif

  ;Which kind of alpha channel is it?
  m2z dAlpha
  m2z dStraight
  mov eax, [xdi].$Obj(Pixelmap).dWidth
  mul [xdi].$Obj(Pixelmap).dHeight
  mov ebx, eax
  mov xcx, [xdi].$Obj(Pixelmap).pPixels
  .while eax != 0
    mov edx, [xcx]
    shr edx, 24
    or dAlpha, edx
    .if dl < BYTE ptr [xcx] || dl < BYTE ptr [xcx + 1] || dl < BYTE ptr [xcx + 2]
      mov dStraight, TRUE
    .endif
    add xcx, 4
    dec eax
  .endw
  mov xcx, [xdi].$Obj(Pixelmap).pPixels
  .if dAlpha == 0                                       ;None: the picture is opaque
    .while ebx != 0
      mov BYTE ptr [xcx + 3], 255
      add xcx, 4
      dec ebx
    .endw
  .elseif dStraight != FALSE                            ;Premultiply it
    .while ebx != 0
      movzx edx, BYTE ptr [xcx + 3]
      mov dAlpha, edx
      xor edx, edx
      .while edx < 3
        movzx eax, BYTE ptr [xcx + xdx]
        imul eax, dAlpha
        add eax, 128                                    ;/255
        mov dStraight, eax
        shr eax, 8
        add eax, dStraight
        shr eax, 8
        mov [xcx + xdx], al
        inc edx
      .endw
      add xcx, 4
      dec ebx
    .endw
  .endif

  invoke EnterCriticalSection, addr [xsi].Lock1
  OCall [xsi].Images::Collection.Insert, xdi
  invoke LeaveCriticalSection, addr [xsi].Lock1
  OCall xsi.WakeUp
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.AddImages
; Purpose:    Load several pictures from the resources.
; Arguments:  Arg1: -> List of PSTRINGs, the resource names.
;             Arg2: Number of PSTRINGs in the list.
;             Arg3: NAMS_BMP or NAMS_PNG.
; Return:     eax = Number of loaded pictures.

Method NeoAnimation.AddImages, uses xbx xdi xsi, pList:POINTER, dCount:DWORD, dType:DWORD
  local dLoaded:DWORD

  SetObject xsi
  m2z dLoaded
  mov xdi, pList
  .if xdi != NULL
    mov ebx, dCount
    .while ebx != 0
      OCall xsi.AddImage, PSTRING ptr [xdi], dType
      .if eax != FALSE
        inc dLoaded
      .endif
      add xdi, sizeof(PSTRING)
      dec ebx
    .endw
  .endif
  mov eax, dLoaded
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.AddNames
; Purpose:    Load the pictures whose names are in the window text. The text is removed, it is no
;             name for screen readers.
; Arguments:  Arg1: NAMS_BMP or NAMS_PNG.
; Return:     Nothing.

Method NeoAnimation.AddNames, uses xbx xdi xsi, dType:DWORD
  local cNames[NEO_ANIM_NAMES]:CHR, dLast:DWORD

  SetObject xsi
  invoke GetWindowText, [xsi].hWnd, addr cNames, NEO_ANIM_NAMES
  .if eax != 0
    lea xbx, cNames
    .repeat
      mov xdi, xbx                                      ;Start of the name
      .while CHR ptr [xbx] != 0 && CHR ptr [xbx] != '|'
        add xbx, sizeof(CHR)
      .endw
      mov dLast, TRUE
      .if CHR ptr [xbx] != 0
        mov CHR ptr [xbx], 0
        add xbx, sizeof(CHR)
        mov dLast, FALSE
      .endif
      .if CHR ptr [xdi] != 0
        OCall xsi.AddImage, xdi, dType
      .endif
    .until dLast != FALSE
    mov cNames, 0
    invoke SetWindowText, [xsi].hWnd, addr cNames
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.Animate
; Purpose:    Procedure of the thread. It ends with dQuit.
; Arguments:  None.
; Return:     eax = Zero.

Method NeoAnimation.Animate, uses xbx xdi xsi
  local Rct:RECT, hDC:HDC, dWait:DWORD, dTime:DWORD, dStart:DWORD, dSync:DWORD, dMissed:DWORD
  local hDwm:HANDLE
  local pDwmFlush:PNeoDwmFlushProc, pDwmTiming:PNeoDwmTimingProc, Timing:NEO_DWM_TIMING
  local qLimit:QWORD, qNow:QWORD

  SetObject xsi
  mov xdi, $New(PixelCanvas)
  m2z dWait
  m2z dSync
  m2z dMissed
  m2z pDwmFlush
  m2z pDwmTiming
  mov hDwm, $invoke(LoadLibraryA, $OfsCStrA("dwmapi.dll"))
  .if xax != 0
    invoke GetProcAddress, hDwm, $OfsCStrA("DwmFlush")
    mov pDwmFlush, xax
    invoke GetProcAddress, hDwm, $OfsCStrA("DwmGetCompositionTimingInfo")
    mov pDwmTiming, xax
  .endif
  .while TRUE
    ;A timer has steps of 15.6 ms, the screen e.g. 16.7 ms: a movement would stutter. So it waits for the
    ;refresh of the screen and uses its time.
    m2z dSync
    .if dWait == NEO_ANIM_SMOOTH && pDwmFlush != NULL && pDwmTiming != NULL
      mov dStart, $32($OCall(xsi.GetTime))
      invoke pDwmFlush
      .if SDWORD ptr eax >= 0
        OCall xsi.GetTime
        sub eax, dStart
        .if eax >= NEO_ANIM_TICKS || dMissed < 3        ;It must have waited, but not each time
          mov dSync, TRUE
        .endif
        .if eax >= NEO_ANIM_TICKS
          m2z dMissed
        .else
          inc dMissed
        .endif
      .endif
      .if dSync != FALSE
        m2z dWait
      .endif
    .endif
    invoke WaitForSingleObject, [xsi].hWake, dWait
    .break .if [xsi].dQuit != FALSE
    mov dTime, $32($OCall(xsi.GetTime))
    .if dSync != FALSE
      ;The frame is shown at the next refresh
      mov Timing.dSize, sizeof(NEO_DWM_TIMING)
      invoke pDwmTiming, NULL, addr Timing
      .if eax == S_OK
        invoke QueryPerformanceCounter, addr qNow
        fild qNow
        fild Timing.qVBlank
        fsubp st(1), st(0)
        fild Timing.qPeriod
        fdivp st(1), st(0)
        fmul $CReal4(1000.0)
        fistp qLimit
        mov eax, DWORD ptr qLimit                       ;Time since the refresh, 1000 = 1 period
        .if SDWORD ptr eax > -1500 && SDWORD ptr eax < 1500
          fild Timing.qVBlank
          fild Timing.qPeriod
          faddp st(1), st(0)
          fistp qNow
          mov dTime, $32($OCall(xsi.ToTicks, addr qNow))
        .endif
      .endif
    .endif
    mov dWait, NEO_ANIM_HIDDEN
    invoke IsWindowVisible, [xsi].hWnd
    .if eax != FALSE && [xsi].dPainted != FALSE
      invoke GetClientRect, [xsi].hWnd, addr Rct
      .if Rct.right != 0 && Rct.bottom != 0
        mov eax, Rct.right
        mov ecx, Rct.bottom
        .if eax != [xdi].$Obj(PixelCanvas).dWidth || ecx != [xdi].$Obj(PixelCanvas).dHeight
          OCall xdi::PixelCanvas.Init, NULL, Rct.right, Rct.bottom
        .endif
        .if [xdi].$Obj(PixelCanvas).hDIBSection != 0
          mov ebx, [xsi].dClrBack
          OCall xdi::PixelCanvas.FillArea, addr Rct, ebx, PXC_OP_COPY
          mov dWait, $32($OCall(xsi.RenderFrame, xdi, addr Rct, dTime))
          mov hDC, $invoke(GetDC, [xsi].hWnd)
          .if xax != 0
            invoke BitBlt, hDC, 0, 0, Rct.right, Rct.bottom, [xdi].$Obj(PixelCanvas).hDC, 0, 0, SRCCOPY
            invoke ReleaseDC, [xsi].hWnd, hDC
            invoke GdiFlush
          .endif
        .endif
      .endif
    .endif
  .endw
  Destroy xdi                                           ;The thread that created it
  .if hDwm != 0
    invoke FreeLibrary, hDwm
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.ClearImages
; Purpose:    Remove all pictures.
; Arguments:  None.
; Return:     Nothing.

Method NeoAnimation.ClearImages, uses xsi
  SetObject xsi
  invoke EnterCriticalSection, addr [xsi].Lock1
  OCall [xsi].Images::Collection.DisposeAll
  invoke LeaveCriticalSection, addr [xsi].Lock1
  OCall xsi.WakeUp
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.Done
; Purpose:    End the thread and finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method NeoAnimation.Done, uses xsi
  SetObject xsi
  OCall xsi.StopThread
  .if [xsi].dReady != FALSE
    m2z [xsi].dReady
    invoke CloseHandle, [xsi].hWake
    invoke DeleteCriticalSection, addr [xsi].Lock1
    OCall [xsi].Images::Collection.Done
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.DrawFrame
; Purpose:    Draw the animation. Descendants redefine it.
; Arguments:  Arg1: -> PixelCanvas, the background is painted.
;             Arg2: -> RECT of the control.
;             Arg3: Time since the start, 1 ms = NEO_ANIM_TICKS.
;             Arg4: State of the fading, 1 to 255 = complete.
; Return:     Nothing.

Method NeoAnimation.DrawFrame,, pCanvas:POINTER, pRect:PRECT, dTime:DWORD, dLevel:DWORD
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.DrawImage
; Purpose:    Draw a turned picture in the center.
; Arguments:  Arg1: -> PixelCanvas.
;             Arg2: -> Pixelmap, a picture of Images.
;             Arg3: -> RECT of the control.
;             Arg4: Angle in radians, clockwise.
;             Arg5: State of the fading, 1 to 255. It changes the size and the opacity.
; Return:     Nothing.

Method NeoAnimation.DrawImage, uses xbx xdi xsi, pCanvas:POINTER, pImage:POINTER, pRect:PRECT, \
                               r4Angle:REAL4, dLevel:DWORD
  local r4Zoom:REAL4, r4MidX:REAL4, r4MidY:REAL4, r4Radius:REAL4, r4Cos:REAL4, r4Sin:REAL4
  local r4X:REAL4, r4Y:REAL4, r4Work:REAL4, sdWork:SDWORD, dParts:DWORD, dShift:DWORD, Area:RECT
  local sdCos:SDWORD, sdSin:SDWORD, sdRowU:SDWORD, sdRowV:SDWORD, sdPixU:SDWORD, sdPixV:SDWORD
  local sdLineU:SDWORD, sdLineV:SDWORD, sdU:SDWORD, sdV:SDWORD, dSubX:DWORD, dSubY:DWORD
  local sdX:SDWORD, sdY:SDWORD, sdPosU:SDWORD, sdPosV:SDWORD, dFracU:DWORD, dFracV:DWORD
  local dWeight:DWORD, dBlue:DWORD, dGreen:DWORD, dRed:DWORD, dAlpha:DWORD, pPixel:POINTER

  SetObject xsi
  mov xbx, pRect

  ;Size for the DPI, but not larger than the control
  mov xdi, pImage
  fild [xsi].dDpi
  fmul $CReal4(0.010416667)
  fstp r4Zoom
  mov eax, [xbx].RECT.right
  sub eax, [xbx].RECT.left
  mov sdWork, eax
  fild sdWork
  fidiv [xdi].$Obj(Pixelmap).dWidth
  fstp r4Work
  fMin r4Zoom, r4Work
  fstp r4Zoom
  mov eax, [xbx].RECT.bottom
  sub eax, [xbx].RECT.top
  mov sdWork, eax
  fild sdWork
  fidiv [xdi].$Obj(Pixelmap).dHeight
  fstp r4Work
  fMin r4Zoom, r4Work
  fimul dLevel
  fmul $CReal4(0.0039215686)
  fst r4Zoom

  ;A small picture needs several samples for each pixel
  fmul $CReal4(100.0)
  fistp sdWork
  .if sdWork < 4                                        ;Nothing to see
    ExitMethod
  .endif
  mov eax, 1
  xor ecx, ecx
  .if sdWork < 30
    mov eax, 4
    mov ecx, 2
  .elseif sdWork < 60
    mov eax, 2
    mov ecx, 1
  .endif
  mov dParts, eax
  mov dShift, ecx

  ;Center, x.0 = center of a pixel, and the area that can be touched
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
  fild [xdi].$Obj(Pixelmap).dWidth
  fmul st(0), st(0)
  fild [xdi].$Obj(Pixelmap).dHeight
  fmul st(0), st(0)
  faddp st(1), st(0)
  fsqrt
  fmul $CReal4(0.5)
  fmul r4Zoom
  fadd $CReal4(1.5)
  fstp r4Radius
  fld r4MidX
  fsub r4Radius
  fistp Area.left
  fld r4MidX
  fadd r4Radius
  fistp Area.right
  fld r4MidY
  fsub r4Radius
  fistp Area.top
  fld r4MidY
  fadd r4Radius
  fistp Area.bottom
  sMax Area.left, [xbx].RECT.left, eax
  mov Area.left, eax
  sMax Area.top, [xbx].RECT.top, eax
  mov Area.top, eax
  sMin Area.right, [xbx].RECT.right, eax
  mov Area.right, eax
  sMin Area.bottom, [xbx].RECT.bottom, eax
  mov Area.bottom, eax

  ;Steps in the picture for one pixel, 16.16
  fld r4Angle
  fsincos                                               ;st0 = cos, st1 = sin
  fmul $CReal4(65536.0)
  fdiv r4Zoom
  fst r4Cos
  fistp sdCos
  fmul $CReal4(65536.0)
  fdiv r4Zoom
  fst r4Sin
  fistp sdSin

  ;First sample of the first pixel: (left, top) - (n - 1)/(2*n)
  fld1
  fidiv dParts
  fsub $CReal4(1.0)
  fmul $CReal4(0.5)
  fst r4Work
  fiadd Area.left
  fsub r4MidX
  fstp r4X
  fld r4Work
  fiadd Area.top
  fsub r4MidY
  fstp r4Y
  ;U = x*cos + y*sin + (width - 1)/2
  fild [xdi].$Obj(Pixelmap).dWidth
  fsub $CReal4(1.0)
  fmul $CReal4(32768.0)
  fld r4X
  fmul r4Cos
  faddp st(1), st(0)
  fld r4Y
  fmul r4Sin
  faddp st(1), st(0)
  fistp sdRowU
  ;V = y*cos - x*sin + (height - 1)/2
  fild [xdi].$Obj(Pixelmap).dHeight
  fsub $CReal4(1.0)
  fmul $CReal4(32768.0)
  fld r4Y
  fmul r4Cos
  faddp st(1), st(0)
  fld r4X
  fmul r4Sin
  fsubp st(1), st(0)
  fistp sdRowV

  m2m sdY, Area.top, eax
  .while TRUE
    mov eax, sdY
    .break .if SDWORD ptr eax >= Area.bottom
    m2m sdPixU, sdRowU, eax
    m2m sdPixV, sdRowV, eax
    ;Pixel in the canvas
    mov xdx, pCanvas
    mov eax, sdY
    imul eax, [xdx].$Obj(PixelCanvas).dWidth
    add eax, Area.left
    mov xcx, [xdx].$Obj(PixelCanvas).pPixels
    lea xcx, [xcx + 4*xax]
    mov pPixel, xcx
    m2m sdX, Area.left, eax
    .while TRUE
      mov eax, sdX
      .break .if SDWORD ptr eax >= Area.right
      xor eax, eax
      mov dBlue, eax
      mov dGreen, eax
      mov dRed, eax
      mov dAlpha, eax

      m2m sdLineU, sdPixU, eax
      m2m sdLineV, sdPixV, eax
      m2m dSubY, dParts, eax
      .while dSubY != 0
        m2m sdU, sdLineU, eax
        m2m sdV, sdLineV, eax
        m2m dSubX, dParts, eax
        .while dSubX != 0
          ;Between 4 pixels of the picture
          mov eax, sdU
          movzx ecx, ah
          mov dFracU, ecx
          sar eax, 16
          mov sdPosU, eax
          inc eax
          mov edx, sdV
          movzx ecx, dh
          mov dFracV, ecx
          sar edx, 16
          mov sdPosV, edx
          inc edx
          .if eax <= [xdi].$Obj(Pixelmap).dWidth && edx <= [xdi].$Obj(Pixelmap).dHeight ;Unsigned
            xor ebx, ebx
            .while ebx < 4
              mov edx, dFracU
              mov eax, ebx
              and eax, 1
              .if ZERO?
                neg edx
                add edx, 256
              .endif
              mov dWeight, edx
              mov edx, dFracV
              mov ecx, ebx
              shr ecx, 1
              .if ZERO?
                neg edx
                add edx, 256
              .endif
              imul edx, dWeight
              add eax, sdPosU
              add ecx, sdPosV
              .if edx != 0 && eax < [xdi].$Obj(Pixelmap).dWidth && ecx < [xdi].$Obj(Pixelmap).dHeight
                imul ecx, [xdi].$Obj(Pixelmap).dWidth
                add eax, ecx
                mov xcx, [xdi].$Obj(Pixelmap).pPixels
                lea xcx, [xcx + 4*xax]
                movzx eax, BYTE ptr [xcx]
                imul eax, edx
                add dBlue, eax
                movzx eax, BYTE ptr [xcx + 1]
                imul eax, edx
                add dGreen, eax
                movzx eax, BYTE ptr [xcx + 2]
                imul eax, edx
                add dRed, eax
                movzx eax, BYTE ptr [xcx + 3]
                imul eax, edx
                add dAlpha, eax
              .endif
              inc ebx
            .endw
          .endif
          mov ecx, dShift
          mov eax, sdCos
          sar eax, cl
          add sdU, eax
          mov eax, sdSin
          sar eax, cl
          sub sdV, eax
          dec dSubX
        .endw
        mov ecx, dShift
        mov eax, sdSin
        sar eax, cl
        add sdLineU, eax
        mov eax, sdCos
        sar eax, cl
        add sdLineV, eax
        dec dSubY
      .endw

      .if dAlpha != 0
        ;Mean value * opacity + background * (1 - alpha)
        mov ecx, dShift
        lea ecx, [2*ecx + 16]
        mov eax, dAlpha
        shr eax, cl
        imul eax, dLevel
        xor edx, edx
        mov ebx, 255
        div ebx
        sub ebx, eax
        mov dWeight, ebx                                ;255 - alpha
        mov xbx, pPixel
        DrawImageChannel dBlue, 0
        DrawImageChannel dGreen, 1
        DrawImageChannel dRed, 2
      .endif

      add pPixel, 4
      mov eax, sdCos
      add sdPixU, eax
      mov eax, sdSin
      sub sdPixV, eax
      inc sdX
    .endw
    mov eax, sdSin
    add sdRowU, eax
    mov eax, sdCos
    add sdRowV, eax
    inc sdY
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.GetAccess
; Purpose:    Describe the control for screen readers: progress without a value.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.

Method NeoAnimation.GetAccess, uses xbx xsi, pInfo:PNEO_ACCESS_INFO
  SetObject xsi
  mov xbx, pInfo
  ACall xsi.GetAccess, xbx
  mov [xbx].NEO_ACCESS_INFO.dType, UIA_ProgressBarControlTypeId
  or [xbx].NEO_ACCESS_INFO.dFlags, NAF_READONLY
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.GetFrameTime
; Purpose:    Return the time between two frames. Descendants redefine it.
; Arguments:  None.
; Return:     eax = Time in ms.

Method NeoAnimation.GetFrameTime
  SetObject xcx
  mov eax, [xcx].dInterval
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.GetImageSize
; Purpose:    Return the size of the first picture for the DPI of the control.
; Arguments:  Arg1: -> POINT that receives width and height in pixels.
; Return:     eax = FALSE if there is no picture.

Method NeoAnimation.GetImageSize, uses xbx xdi xsi, pSize:PPOINT
  SetObject xsi
  xor eax, eax
  .if [xsi].Images.dCount != 0
    mov xbx, pSize
    mov xdi, $OCall([xsi].Images::Collection.ItemAt, 0)
    OCall xsi.Scale, [xdi].$Obj(Pixelmap).dWidth
    mov [xbx].POINT.x, eax
    OCall xsi.Scale, [xdi].$Obj(Pixelmap).dHeight
    mov [xbx].POINT.y, eax
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.GetLevel
; Purpose:    Return the state of the fading.
; Arguments:  Arg1: Time, see GetTime.
; Return:     eax = 0 (nothing to see) to 255 (complete).

Method NeoAnimation.GetLevel, uses xsi, dTime:DWORD
  SetObject xsi
  mov eax, dTime
  sub eax, [xsi].dFadeStart
  .if SDWORD ptr eax < 0
    xor eax, eax
  .endif
  imul ecx, [xsi].dFadeTime, NEO_ANIM_TICKS
  .if eax >= ecx
    mov eax, 255
  .else
    mov edx, 255
    mul edx
    div ecx
  .endif
  mov ecx, [xsi].dFadeFrom
  .if [xsi].dRunning != FALSE
    add eax, ecx
    .if eax > 255
      mov eax, 255
    .endif
  .else
    sub ecx, eax
    mov eax, ecx
    .if SDWORD ptr eax < 0
      xor eax, eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.GetTime
; Purpose:    Return the time of the animation. It stands still while the animation is frozen.
; Arguments:  None.
; Return:     eax = Time, 1 ms = NEO_ANIM_TICKS.

Method NeoAnimation.GetTime, uses xsi
  local qCounter:QWORD

  SetObject xsi
  mov eax, [xsi].dFreezeTime
  .if [xsi].dFrozen == FALSE
    ;GetTickCount counts in steps of 16 ms, that is visible
    invoke QueryPerformanceCounter, addr qCounter
    OCall xsi.ToTicks, addr qCounter
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.Freeze
; Purpose:    Hold the animation.
; Arguments:  None.
; Return:     Nothing.

Method NeoAnimation.Freeze, uses xsi
  SetObject xsi
  invoke EnterCriticalSection, addr [xsi].Lock1
  .if [xsi].dFrozen == FALSE
    OCall xsi.GetTime
    mov [xsi].dFreezeTime, eax
    mov [xsi].dFrozen, TRUE
  .endif
  invoke LeaveCriticalSection, addr [xsi].Lock1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.IsRunning
; Purpose:    Return the state of the animation.
; Arguments:  None.
; Return:     eax = TRUE after Start, FALSE after Stop.

Method NeoAnimation.IsRunning
  SetObject xcx
  mov eax, [xcx].dRunning
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.OnAddImage
; Purpose:    Event procedure for NAMM_ADDIMAGE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoAnimation.OnAddImage,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, DWORD ptr wParam
  OCall xcx.AddImage, lParam, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.OnClearImages
; Purpose:    Event procedure for NAMM_CLEARIMAGES message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoAnimation.OnClearImages,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.ClearImages
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoAnimation.OnCreate, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke InitializeCriticalSection, addr [xsi].Lock1
  mov [xsi].hWake, $invoke(CreateEvent, NULL, FALSE, FALSE, NULL)
  OCall [xsi].Images::Collection.Init, xsi, 8, 8, COL_MAX_CAPACITY
  mov [xsi].dReady, TRUE
  ACall xsi.OnCreate, wParam, lParam
  mov ebx, [xsi].dStyle
  and ebx, NEO_ANIM_TYPES
  .if ebx != 0
    OCall xsi.AddNames, ebx
  .endif
  .ifBitSet [xsi].dStyle, NAMS_AUTOSTART
    OCall xsi.Start
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.OnDestroy
; Purpose:    Event procedure for WM_DESTROY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoAnimation.OnDestroy, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.StopThread
  ACall xsi.OnDestroy, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.OnFreeze
; Purpose:    Event procedure for NAMM_FREEZE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoAnimation.OnFreeze,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  .if wParam != FALSE
    OCall xcx.Freeze
  .else
    OCall xcx.Resume
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = DLGC_STATIC.

Method NeoAnimation.OnGetDlgCode,, wParam:WPARAM, lParam:LPARAM
  mov eax, DLGC_STATIC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.OnIsRunning
; Purpose:    Event procedure for NAMM_ISRUNNING message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if it runs.

Method NeoAnimation.OnIsRunning,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.IsRunning
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.OnSetColor
; Purpose:    Event procedure for NAMM_SETCOLOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous color.

Method NeoAnimation.OnSetColor, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].dClrDots
  OCall xsi.SetColor, DWORD ptr lParam
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.OnSetFade
; Purpose:    Event procedure for NAMM_SETFADE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoAnimation.OnSetFade,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.SetFade, DWORD ptr wParam
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.OnSetInterval
; Purpose:    Event procedure for NAMM_SETINTERVAL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoAnimation.OnSetInterval,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.SetInterval, DWORD ptr wParam
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.OnStart
; Purpose:    Event procedure for NAMM_START message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoAnimation.OnStart,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.Start
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.OnStop
; Purpose:    Event procedure for NAMM_STOP message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoAnimation.OnStop,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.Stop
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.Paint
; Purpose:    Paint the current frame. The thread paints the following ones.
; Arguments:  Arg1: -> RECT.
; Return:     Nothing.

Method NeoAnimation.Paint, uses xbx xsi, pRect:PRECT
  SetObject xsi
  OCall xsi.UpdateColors
  mov ebx, $32($OCall(xsi.GetTime))
  OCall xsi.RenderFrame, addr [xsi].Canvas, pRect, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.PartAt
; Purpose:    The mouse has no function here.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     eax = NEO_PART_NONE.

Method NeoAnimation.PartAt,, sdX:SDWORD, sdY:SDWORD
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.RenderFrame
; Purpose:    Draw the frame of this moment. Called by the thread and by Paint.
; Arguments:  Arg1: -> PixelCanvas, the background is painted.
;             Arg2: -> RECT of the control.
;             Arg3: Time, see GetTime.
; Return:     eax = Time until the next frame in ms or INFINITE.

Method NeoAnimation.RenderFrame, uses xbx xdi xsi, pCanvas:POINTER, pRect:PRECT, dTime:DWORD
  local dLevel:DWORD

  SetObject xsi
  invoke EnterCriticalSection, addr [xsi].Lock1
  .if [xsi].dFrozen != FALSE
    m2m dTime, [xsi].dFreezeTime, eax
  .endif
  OCall xsi.GetLevel, dTime
  mov dLevel, eax
  .if (eax == 255 && [xsi].dRunning != FALSE) || (eax == 0 && [xsi].dRunning == FALSE)
    mov [xsi].dFadeFrom, eax                            ;Completed, dFadeStart has no meaning any more
  .endif
  mov eax, dTime
  sub eax, [xsi].dMoveStart
  .if SDWORD ptr eax < 0 && SDWORD ptr eax > -1000*NEO_ANIM_TICKS
    xor eax, eax                                        ;Refresh before the start
  .endif
  mov edi, eax
  .if dLevel != 0
    OCall xsi.DrawFrame, pCanvas, pRect, edi, dLevel
  .endif

  mov ebx, INFINITE
  .if [xsi].dFrozen == FALSE && (dLevel != 0 || [xsi].dRunning != FALSE)
    mov ebx, NEO_ANIM_SMOOTH
    .if dLevel == 255 && [xsi].dRunning != FALSE
      OCall xsi.GetFrameTime
      .if eax > NEO_ANIM_SMOOTH
        imul ebx, eax, NEO_ANIM_TICKS
        mov eax, edi
        xor edx, edx
        div ebx
        sub ebx, edx                                    ;Exactly to the next frame
        lea eax, [ebx + NEO_ANIM_TICKS - 1]
        xor edx, edx
        mov ecx, NEO_ANIM_TICKS
        div ecx
        mov ebx, eax
        .if ebx == NEO_ANIM_SMOOTH                      ;This value is for movements
          inc ebx
        .endif
      .endif
    .endif
  .endif
  invoke LeaveCriticalSection, addr [xsi].Lock1
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.Resume
; Purpose:    Go on after Freeze.
; Arguments:  None.
; Return:     Nothing.

Method NeoAnimation.Resume, uses xsi
  SetObject xsi
  invoke EnterCriticalSection, addr [xsi].Lock1
  .if [xsi].dFrozen != FALSE
    mov [xsi].dFrozen, FALSE
    OCall xsi.GetTime
    sub eax, [xsi].dFreezeTime
    add [xsi].dMoveStart, eax
    add [xsi].dFadeStart, eax
  .endif
  invoke LeaveCriticalSection, addr [xsi].Lock1
  OCall xsi.WakeUp
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.SetColor
; Purpose:    Set the color of the dots.
; Arguments:  Arg1: COLORREF or NEO_CLR_DEFAULT.
; Return:     Nothing.

Method NeoAnimation.SetColor, uses xsi, dColor:COLORREF
  SetObject xsi
  m2m [xsi].dClrDots, dColor, eax
  OCall xsi.Invalidate
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.SetFade
; Purpose:    Set the time for fading in and out.
; Arguments:  Arg1: Time in ms, 0 = no fading.
; Return:     Nothing.

Method NeoAnimation.SetFade, uses xsi, dTime:DWORD
  SetObject xsi
  invoke EnterCriticalSection, addr [xsi].Lock1
  m2m [xsi].dFadeTime, dTime, eax
  invoke LeaveCriticalSection, addr [xsi].Lock1
  OCall xsi.WakeUp
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.SetInterval
; Purpose:    Set the time of a picture.
; Arguments:  Arg1: Time in ms, 10 or more.
; Return:     Nothing.

Method NeoAnimation.SetInterval, uses xsi, dTime:DWORD
  SetObject xsi
  invoke EnterCriticalSection, addr [xsi].Lock1
  mov eax, dTime
  .if eax < NEO_ANIM_SMOOTH
    mov eax, NEO_ANIM_SMOOTH
  .endif
  mov [xsi].dInterval, eax
  invoke LeaveCriticalSection, addr [xsi].Lock1
  OCall xsi.WakeUp
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.Start
; Purpose:    Start the animation. It fades in.
; Arguments:  None.
; Return:     Nothing.

Method NeoAnimation.Start, uses xbx xsi
  SetObject xsi
  .if [xsi].dRunning == FALSE
    OCall xsi.UpdateColors
    invoke EnterCriticalSection, addr [xsi].Lock1
    mov ebx, $32($OCall(xsi.GetTime))
    OCall xsi.GetLevel, ebx
    .if eax == 0
      mov [xsi].dMoveStart, ebx
    .endif
    mov [xsi].dFadeFrom, eax
    mov [xsi].dFadeStart, ebx
    mov [xsi].dRunning, TRUE
    invoke LeaveCriticalSection, addr [xsi].Lock1
    .if [xsi].hThread == 0
      invoke CreateThread, NULL, 0, $MethodAddr(NeoAnimation.Animate), xsi, 0, NULL
      mov [xsi].hThread, xax
    .endif
    OCall xsi.WakeUp
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.Stop
; Purpose:    Stop the animation. It fades out, then the control is empty.
; Arguments:  None.
; Return:     Nothing.

Method NeoAnimation.Stop, uses xbx xsi
  SetObject xsi
  .if [xsi].dRunning != FALSE
    invoke EnterCriticalSection, addr [xsi].Lock1
    mov ebx, $32($OCall(xsi.GetTime))
    OCall xsi.GetLevel, ebx
    mov [xsi].dFadeFrom, eax
    mov [xsi].dFadeStart, ebx
    mov [xsi].dRunning, FALSE
    invoke LeaveCriticalSection, addr [xsi].Lock1
    OCall xsi.WakeUp
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.StopThread
; Purpose:    End the thread and wait for it.
; Arguments:  None.
; Return:     Nothing.

Method NeoAnimation.StopThread, uses xsi
  SetObject xsi
  .if [xsi].hThread != 0
    mov [xsi].dQuit, TRUE
    invoke SetEvent, [xsi].hWake
    invoke WaitForSingleObject, [xsi].hThread, INFINITE
    invoke CloseHandle, [xsi].hThread
    m2z [xsi].hThread
    m2z [xsi].dQuit
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.ToTicks
; Purpose:    Convert a value of QueryPerformanceCounter.
; Arguments:  Arg1: -> QWORD.
; Return:     eax = Time, 1 ms = NEO_ANIM_TICKS. It starts again at 0 after 5 days.

Method NeoAnimation.ToTicks, uses xbx, pCounter:POINTER
  local qFrequency:QWORD

  invoke QueryPerformanceFrequency, addr qFrequency
  mov xbx, pCounter
  fild QWORD ptr [xbx]
  fmul $CReal4(10000.0)                                 ;1000*NEO_ANIM_TICKS
  fild qFrequency
  fdivp st(1), st(0)
  fistp qFrequency
  mov eax, DWORD ptr qFrequency
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.UpdateColors
; Purpose:    Get the colors of the theme for the thread.
; Arguments:  None.
; Return:     Nothing.

Method NeoAnimation.UpdateColors, uses xbx xdi xsi
  SetObject xsi
  mov ebx, $32($OCall(xsi.GetColor, [xsi].dBackColor))
  or ebx, 0FF000000h
  mov edi, [xsi].dClrDots
  .if edi == NEO_CLR_DEFAULT
    mov edi, $32($OCall(xsi.GetColor, NTC_ACCENT))
  .endif
  and edi, 0FFFFFFh
  .if ebx != [xsi].dClrBack || edi != [xsi].dClrNow || [xsi].dPainted == FALSE
    mov [xsi].dClrBack, ebx
    mov [xsi].dClrNow, edi
    mov [xsi].dPainted, TRUE
    OCall xsi.WakeUp                                    ;It could show the old colors
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAnimation.WakeUp
; Purpose:    Show the next frame at once, something has changed.
; Arguments:  None.
; Return:     Nothing.

Method NeoAnimation.WakeUp
  SetObject xcx
  .if [xcx].hThread != 0
    invoke SetEvent, [xcx].hWake
  .endif
MethodEnd

endif
