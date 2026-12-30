; ==================================================================================================
; Title:      NeoBar.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoBar objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================

NEO_IMAGE_BRIGHT      equ   144                         ;Smallest brightness of images on a dark background


; --------------------------------------------------------------------------------------------------
; Object:     NeoBar
; Purpose:    Implement what the bars have in common: place at the border of the window, tooltip and mouse
;             notifications. Base of NeoStatusBar, NeoToolbar and NeoRebar.
; Notes:      - It is not a control itself. A descendant redefines GetBarSize and Arrange.
;             - The bar places itself when it gets WM_SIZE. The parent sends it from its own Layout:
;                 invoke SendMessage, hBar, WM_SIZE, 0, 0
;               In a NeoWindow with a caption, the bar is below the caption and the menu bar.
;             - Styles: CCS_TOP, CCS_BOTTOM, CCS_VERT, CCS_NOMOVEY, CCS_NORESIZE, CCS_NOPARENTALIGN.
;             - WM_COMMAND and WM_NOTIFY of controls in the bar are given to the parent.

Object NeoBar, NeoBarID, NeoControl
  VirtualMethod     GetBarSize,       PPOINT
  VirtualMethod     GetParentWork,    PRECT
  VirtualMethod     Align
  VirtualMethod     Arrange
  VirtualMethod     GetTip
  VirtualMethod     SendMouse,        DWORD, XWORD, XWORD, LPARAM
  VirtualMethod     PaintImage,       HIMAGELIST, SDWORD, SDWORD, SDWORD, DWORD
  VirtualMethod     GetImageSize,     HIMAGELIST, PPOINT
  StaticMethod      ComposeImage,     POINTER, POINTER, SDWORD, SDWORD, PPOINT, PPOINT, DWORD, DWORD
  StaticMethod      GrayImage,        POINTER, DWORD
  StaticMethod      MergeImages,      POINTER, POINTER, DWORD
  StaticMethod      SaveArea,         SDWORD, SDWORD, SDWORD, SDWORD
  RedefineMethod    Done
  RedefineMethod    OnSize,           WPARAM, LPARAM
  RedefineMethod    OnDpiParent,      WPARAM, LPARAM
  VirtualMethod     RightClick,       LPARAM
  RedefineMethod    OnSettingChange,  WPARAM, LPARAM
  RedefineMethod    OnSetFont,        WPARAM, LPARAM

  VirtualEvent      OnNotify,       WM_NOTIFY
  VirtualEvent      OnCommand,      WM_COMMAND
  VirtualEvent      OnRButtonUp,    WM_RBUTTONUP

  Embed             Tip,            NeoTooltip
  DefineVariable    dTipReady,      DWORD,      FALSE
  DefineVariable    dDefDock,       DWORD,      CCS_TOP ;Without a CCS_xxx style
  DefineVariable    dAligning,      DWORD,      FALSE   ;Align is running

  RedefineVariable  dBackColor,     NTC_FACE
ObjectEnd


; ==================================================================================================

if IMPLEMENT


.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoBar.Align
; Purpose:    Place the bar at the border of the parent window, see CCS_xxx.
; Arguments:  None.
; Return:     Nothing.

Method NeoBar.Align, uses xbx xdi xsi
  local Work:RECT, Rct:RECT, dMode:DWORD, BarSize:POINT, hParentWnd:HWND

  SetObject xsi
  invoke GetWindowLongPtr, [xsi].hWnd, GWL_STYLE
  mov ebx, eax
  .if !(eax & CCS_NORESIZE) && [xsi].dAligning == FALSE
    mov [xsi].dAligning, TRUE
    mov hParentWnd, $invoke(GetParent, [xsi].hWnd)
    mov eax, ebx
    and eax, CCS_BOTTOM
    .if eax == 0
      mov eax, [xsi].dDefDock
    .endif
    mov dMode, eax
    invoke GetWindowRect, [xsi].hWnd, addr Rct
    invoke MapWindowPoints, 0, hParentWnd, addr Rct, 2
    OCall xsi.GetParentWork, addr Work
    mov eax, Work.right
    sub eax, Work.left
    mov ecx, Work.bottom
    sub ecx, Work.top
    .ifBitSet ebx, CCS_NOPARENTALIGN                    ;It keeps its place and its length
      mov eax, Rct.right
      sub eax, Rct.left
      mov ecx, Rct.bottom
      sub ecx, Rct.top
    .endif
    mov BarSize.x, eax
    mov BarSize.y, ecx
    OCall xsi.GetBarSize, addr BarSize
    .ifBitSet ebx, CCS_VERT
      .ifBitClr ebx, CCS_NOPARENTALIGN
        m2m Rct.top, Work.top, eax
        m2m Rct.bottom, Work.bottom, eax
        .if dMode == CCS_TOP
          m2m Rct.left, Work.left, eax
        .elseif dMode == CCS_BOTTOM
          mov eax, Work.right
          sub eax, BarSize.x
          mov Rct.left, eax
        .endif
      .endif
      mov eax, Rct.left
      add eax, BarSize.x
      mov Rct.right, eax
    .else
      .ifBitClr ebx, CCS_NOPARENTALIGN
        m2m Rct.left, Work.left, eax
        m2m Rct.right, Work.right, eax
        .if dMode == CCS_TOP
          m2m Rct.top, Work.top, eax
        .elseif dMode == CCS_BOTTOM
          mov eax, Work.bottom
          sub eax, BarSize.y
          mov Rct.top, eax
        .endif
      .endif
      mov eax, Rct.top
      add eax, BarSize.y
      mov Rct.bottom, eax
    .endif
    mov eax, Rct.left
    sub Rct.right, eax
    mov eax, Rct.top
    sub Rct.bottom, eax
    invoke SetWindowPos, [xsi].hWnd, 0, Rct.left, Rct.top, Rct.right, Rct.bottom, \
                         SWP_NOZORDER or SWP_NOACTIVATE
    m2z [xsi].dAligning
  .endif
  OCall xsi.Arrange
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoBar.Arrange
; Purpose:    Compute the places inside of the bar again. Redefine it.
; Arguments:  None.
; Return:     Nothing.

Method NeoBar.Arrange

MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoBar.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method NeoBar.Done, uses xsi
  SetObject xsi
  .if [xsi].dTipReady != FALSE
    m2z [xsi].dTipReady
    OCall [xsi].Tip::NeoTooltip.Done
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoBar.GetBarSize
; Purpose:    Compute the size of the bar.
; Arguments:  Arg1: -> POINT, in: space of the parent, out: size.
; Return:     Nothing.

Method NeoBar.GetBarSize,, pSize:PPOINT
  SetObject xcx
  OCall xcx.GetIdealSize, pSize
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoBar.GetParentWork
; Purpose:    Return the area of the parent window for bars and content.
; Arguments:  Arg1: -> RECT, client coordinates of the parent.
; Return:     Nothing.

Method NeoBar.GetParentWork, uses xbx xdi, pRect:PRECT
  SetObject xcx
  mov xbx, $invoke(GetParent, [xcx].hWnd)
  mov xdi, pRect
  invoke GetClientRect, xbx, xdi
  invoke SendMessage, xbx, WM_NEO_FRAME, 0, 0           ;Its client area includes the caption
  .if eax == TRUE
    invoke SendMessage, xbx, WM_GETOBJECTINSTANCE, 0, 0
    .if xax != NULL
      OCall xax::NeoWindow.GetWorkRect, xdi
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoBar.GetTip
; Purpose:    Return the tooltip of the bar, it is created on demand.
; Arguments:  None.
; Return:     xax -> NeoTooltip.

Method NeoBar.GetTip, uses xsi
  SetObject xsi
  .if [xsi].dTipReady == FALSE
    mov [xsi].dTipReady, TRUE
    OCall [xsi].Tip::NeoTooltip.Init, xsi, [xsi].hWnd, TTS_ALWAYSTIP
  .endif
  lea xax, [xsi].Tip
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoBar.OnCommand
; Purpose:    Event procedure for WM_COMMAND message. Controls in the bar talk to the parent.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of the parent.

Method NeoBar.OnCommand, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke GetParent, [xsi].hWnd
  mov xdx, xax
  invoke SendMessage, xdx, WM_COMMAND, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoBar.OnDpiParent
; Purpose:    Event procedure for WM_DPICHANGED_AFTERPARENT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoBar.OnDpiParent, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnDpiParent, wParam, lParam
  OCall xsi.Align
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoBar.OnNotify
; Purpose:    Event procedure for WM_NOTIFY message. Notifications of the tooltip and of controls in the bar go to the parent.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of the parent.

Method NeoBar.OnNotify, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke GetParent, [xsi].hWnd
  mov xdx, xax
  invoke SendMessage, xdx, WM_NOTIFY, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoBar.OnRButtonUp
; Purpose:    Event procedure for WM_RBUTTONUP message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoBar.OnRButtonUp, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.RightClick, lParam
  .if eax == 0
    OCall xsi.DefProc, WM_RBUTTONUP, wParam, lParam     ;WM_CONTEXTMENU for the parent
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoBar.OnSetFont
; Purpose:    Event procedure for WM_SETFONT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoBar.OnSetFont, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnSetFont, wParam, lParam
  OCall xsi.Align
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoBar.OnSettingChange
; Purpose:    Event procedure for WM_SETTINGCHANGE message. Font and touch mode can be other ones.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoBar.OnSettingChange, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnSettingChange, wParam, lParam
  OCall xsi.Align
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoBar.OnSize
; Purpose:    Event procedure for WM_SIZE message. The parent sends it too, when its size has changed.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoBar.OnSize, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.Align
  OCall xsi.Invalidate
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoBar.GetImageSize
; Purpose:    Return the size in which the images of an image list are painted.
; Arguments:  Arg1: Image list HANDLE.
;             Arg2: -> POINT.
; Return:     eax = TRUE if succeeded.
; Note:       Images that are smaller than a small icon at the present DPI were made for 96 DPI, they are
;             scaled. Larger ones are used as they are.

Method NeoBar.GetImageSize, uses xbx xsi, hImages:HIMAGELIST, pSize:PPOINT
  SetObject xsi
  mov xbx, pSize
  m2z [xbx].POINT.x
  m2z [xbx].POINT.y
  invoke ImageList_GetIconSize, hImages, addr [xbx].POINT.x, addr [xbx].POINT.y
  .if eax != FALSE
    OCall xsi.Scale, 16
    .if SDWORD ptr eax > [xbx].POINT.x
      mov [xbx].POINT.x, $32($OCall(xsi.Scale, [xbx].POINT.x))
      mov [xbx].POINT.y, $32($OCall(xsi.Scale, [xbx].POINT.y))
    .endif
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoBar.PaintImage
; Purpose:    Paint an image of an image list in the size of GetImageSize.
; Arguments:  Arg1: Image list HANDLE.
;             Arg2: Index of the image.
;             Arg3: X position.
;             Arg4: Y position.
;             Arg5: TRUE = gray and half transparent, for a disabled item. It looks like the images of
;                   disabled items in a NeoMenu (MaskedImageList.DrawGray).
; Return:     Nothing.
; Note:       Images are mostly made for a light background. On a dark one their dark pixels are brightened.
;             The image is painted on black and on white, the difference is the transparency of each pixel.

Method NeoBar.PaintImage, uses xbx xdi xsi, hImages:HIMAGELIST, sdImage:SDWORD, sdX:SDWORD, sdY:SDWORD, dPale:DWORD
  local dBack:DWORD, Own:POINT, Dest:POINT, Rct:RECT, pBack:POINTER, pBlack:POINTER, pWhite:POINTER
  local dBright:DWORD

  SetObject xsi
  .if hImages != 0 && sdImage >= 0
    invoke GdiFlush
    mov dBack, $32($OCall(xsi.GetColor, [xsi].dBackColor))
    m2z pBack
    m2z dBright
    ;(R + 2*G + B)/4
    movzx ecx, al
    movzx edx, ah
    lea ecx, [ecx + 2*edx]
    shr eax, 16
    movzx eax, al
    add eax, ecx
    .if eax < 4*NEO_IMAGE_BRIGHT
      ;Only if the text is brighter than the background too
      mov ebx, eax
      OCall xsi.GetColor, NTC_WINDOWTEXT
      movzx ecx, al
      movzx edx, ah
      lea ecx, [ecx + 2*edx]
      shr eax, 16
      movzx eax, al
      add eax, ecx
      .if eax > ebx
        inc dBright
      .endif
    .endif
    m2z Own.x
    m2z Own.y
    invoke ImageList_GetIconSize, hImages, addr Own.x, addr Own.y
    OCall xsi.GetImageSize, hImages, addr Dest
    mov eax, Dest.x
    .if dBright != FALSE || dPale != FALSE || eax != Own.x
      OCall xsi.SaveArea, sdX, sdY, Dest.x, Dest.y
      mov pBack, xax
    .endif
    .if pBack != NULL
      mov eax, sdX
      mov Rct.left, eax
      add eax, Own.x
      mov Rct.right, eax
      mov eax, sdY
      mov Rct.top, eax
      add eax, Own.y
      mov Rct.bottom, eax
      OCall xsi.FillBox, addr Rct, 0, 0
      invoke ImageList_Draw, hImages, sdImage, [xsi].Canvas.hDC, sdX, sdY, ILD_TRANSPARENT
      invoke GdiFlush
      OCall xsi.SaveArea, sdX, sdY, Own.x, Own.y
      mov pBlack, xax
      OCall xsi.FillBox, addr Rct, 0, 0FFFFFFh
      invoke ImageList_Draw, hImages, sdImage, [xsi].Canvas.hDC, sdX, sdY, ILD_TRANSPARENT
      invoke GdiFlush
      OCall xsi.SaveArea, sdX, sdY, Own.x, Own.y
      mov pWhite, xax
      .if pBlack != NULL && xax != NULL
        mov eax, Own.x
        mul Own.y
        mov ebx, eax
        OCall xsi.MergeImages, pBlack, pWhite, ebx
        .if dPale != FALSE
          OCall xsi.GrayImage, pBlack, ebx
        .endif
      .endif
      OCall xsi.ComposeImage, pBlack, pBack, sdX, sdY, addr Own, addr Dest, dBright, dPale
      MemFree pWhite, MEM_SAFE_FREE
      MemFree pBlack, MEM_SAFE_FREE
      MemFree pBack
    .elseif dPale == FALSE
      invoke ImageList_Draw, hImages, sdImage, [xsi].Canvas.hDC, sdX, sdY, ILD_TRANSPARENT
    .else
      invoke ImageList_DrawEx, hImages, sdImage, [xsi].Canvas.hDC, sdX, sdY, 0, 0, CLR_NONE, dBack, \
                               ILD_TRANSPARENT or ILD_BLEND50
    .endif
    invoke GdiFlush
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoBar.SaveArea
; Purpose:    Copy pixels of the canvas.
; Arguments:  Arg1: X position.
;             Arg2: Y position.
;             Arg3: Width.
;             Arg4: Height.
; Return:     xax -> Copy or NULL if the area is not completely on the canvas. Free it with MemFree.

Method NeoBar.SaveArea, uses xbx xdi xsi, sdX:SDWORD, sdY:SDWORD, sdWidth:SDWORD, sdHeight:SDWORD
  local pCopy:POINTER

  SetObject xsi
  m2z pCopy
  mov eax, sdX
  mov ecx, sdY
  mov ebx, eax
  mov edi, ecx
  add ebx, sdWidth
  add edi, sdHeight
  .if SDWORD ptr eax >= 0 && SDWORD ptr ecx >= 0 && ebx <= [xsi].Canvas.dWidth && \
      edi <= [xsi].Canvas.dHeight && [xsi].Canvas.pPixels != NULL
    mov ebx, sdWidth
    imul ebx, sdHeight
    shl ebx, 2
    MemAlloc xbx
    mov pCopy, xax
    .if xax != NULL
      mov xdi, xax
      mov eax, sdY
      mul [xsi].Canvas.dWidth
      add eax, sdX
      mov ebx, eax                                      ;First pixel of the row
      .while sdHeight != 0
        mov xcx, [xsi].Canvas.pPixels
        lea xcx, [xcx + 4*xbx]
        xor edx, edx
        .while edx < sdWidth
          mov eax, [xcx + 4*xdx]
          mov [xdi], eax
          add xdi, 4
          inc edx
        .endw
        add ebx, [xsi].Canvas.dWidth
        dec sdHeight
      .endw
    .endif
  .endif
  mov xax, pCopy
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoBar.MergeImages
; Purpose:    Find the transparency of an image that was painted on black and on white.
; Arguments:  Arg1: -> Pixels of the image on black. They get the opacity in the highest byte.
;             Arg2: -> Pixels of the image on white.
;             Arg3: Number of pixels.
; Return:     Nothing.

Method NeoBar.MergeImages, uses xbx xdi, pBlack:POINTER, pWhite:POINTER, dCount:DWORD
  mov xdi, pBlack
  mov xbx, pWhite
  .while dCount != 0
    movzx eax, BYTE ptr [xbx + 1]                       ;Green
    movzx ecx, BYTE ptr [xdi + 1]
    sub eax, ecx                                        ;0 = opaque, 255 = transparent
    .if SDWORD ptr eax < 0
      xor eax, eax
    .endif
    mov ecx, 255
    sub ecx, eax
    mov BYTE ptr [xdi + 3], cl
    add xdi, 4
    add xbx, 4
    dec dCount
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoBar.GrayImage
; Purpose:    Convert colors to their luminance, with the same weights as MaskedImageList.DrawGray.
; Arguments:  Arg1: -> Pixels, colors multiplied by the opacity.
;             Arg2: Number of pixels.
; Return:     Nothing.

Method NeoBar.GrayImage, uses xdi, pImage:POINTER, dCount:DWORD
  mov xdi, pImage
  .while dCount != 0
    movzx eax, BYTE ptr [xdi + 2]
    imul eax, 77
    movzx edx, BYTE ptr [xdi + 1]
    imul edx, 150
    add eax, edx
    movzx edx, BYTE ptr [xdi]
    imul edx, 29
    add eax, edx
    shr eax, 8
    mov BYTE ptr [xdi], al
    mov BYTE ptr [xdi + 1], al
    mov BYTE ptr [xdi + 2], al
    add xdi, 4
    dec dCount
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoBar.ComposeImage
; Purpose:    Paint an image of MergeImages in another size on the saved background.
; Arguments:  Arg1: -> Pixels of the image or NULL, then only the background is restored.
;             Arg2: -> Background, a copy of SaveArea in the new size.
;             Arg3: X position.
;             Arg4: Y position.
;             Arg5: -> POINT, size of the image.
;             Arg6: -> POINT, new size.
;             Arg7: TRUE = brighten dark pixels, the hue stays.
;             Arg8: TRUE = pale.
; Return:     Nothing.

Method NeoBar.ComposeImage, uses xbx xdi xsi, pImage:POINTER, pBack:POINTER, sdX:SDWORD, sdY:SDWORD, \
                            pOwn:PPOINT, pDest:PPOINT, dBright:DWORD, dPale:DWORD
  local Own:POINT, Dest:POINT, dRow:DWORD, dColumn:DWORD, dPartX:DWORD, dPartY:DWORD, dStep:DWORD
  local pRow1:POINTER, pRow2:POINTER, dLeft:DWORD, dRight:DWORD, Channel[4]:DWORD, dOver:DWORD

  SetObject xsi
  mov xbx, pOwn
  m2m Own.x, [xbx].POINT.x, eax
  m2m Own.y, [xbx].POINT.y, eax
  mov xbx, pDest
  m2m Dest.x, [xbx].POINT.x, eax
  m2m Dest.y, [xbx].POINT.y, eax

  ;xdi -> pixel of the canvas
  mov eax, sdY
  mul [xsi].Canvas.dWidth
  add eax, sdX
  mov ecx, [xsi].Canvas.dWidth
  sub ecx, Dest.x
  shl ecx, 2
  mov dStep, ecx                                        ;From the end of a row to the next one
  mov xdi, [xsi].Canvas.pPixels
  lea xdi, [xdi + 4*xax]
  mov xsi, pBack

  m2z dRow
  .while TRUE
    mov eax, dRow
    .break .if eax >= Dest.y
    ;Both rows of the image and the part of the second one, 256 = 1
    lea eax, [2*eax + 1]
    mul Own.y
    shl eax, 7
    xor edx, edx
    div Dest.y
    sub eax, 128
    .if SDWORD ptr eax < 0
      xor eax, eax
    .endif
    mov ecx, eax
    and ecx, 255
    mov dPartY, ecx
    shr eax, 8
    mov ebx, eax                                        ;First row
    mul Own.x
    shl eax, 2
    mov xcx, pImage
    add xcx, xax
    mov pRow1, xcx
    inc ebx
    .if ebx < Own.y
      mov eax, Own.x
      shl eax, 2
      add xcx, xax
    .endif
    mov pRow2, xcx

    m2z dColumn
    .while TRUE
      mov eax, dColumn
      .break .if eax >= Dest.x
      .if pImage == NULL
        m2z Channel[3*sizeof(DWORD)]
      .else
        lea eax, [2*eax + 1]
        mul Own.x
        shl eax, 7
        xor edx, edx
        div Dest.x
        sub eax, 128
        .if SDWORD ptr eax < 0
          xor eax, eax
        .endif
        mov ecx, eax
        and ecx, 255
        mov dPartX, ecx
        shr eax, 8
        lea ecx, [4*eax]
        mov dLeft, ecx
        inc eax
        .if eax < Own.x
          add ecx, 4
        .endif
        mov dRight, ecx

        ;Mix 4 pixels
        xor ebx, ebx
        .while ebx < 4
          mov xcx, pRow1
          add xcx, xbx
          mov eax, dLeft
          movzx edx, BYTE ptr [xcx + xax]
          mov eax, dRight
          movzx eax, BYTE ptr [xcx + xax]
          sub eax, edx
          imul eax, dPartX
          shl edx, 8
          add eax, edx
          mov dOver, eax                                ;Upper row * 256
          mov xcx, pRow2
          add xcx, xbx
          mov eax, dLeft
          movzx edx, BYTE ptr [xcx + xax]
          mov eax, dRight
          movzx eax, BYTE ptr [xcx + xax]
          sub eax, edx
          imul eax, dPartX
          shl edx, 8
          add eax, edx
          sub eax, dOver
          imul eax, dPartY
          mov edx, dOver
          shl edx, 8
          add eax, edx
          add eax, 8000h
          shr eax, 16
          mov Channel[sizeof(DWORD)*xbx], eax
          inc ebx
        .endw
      .endif

      .if Channel[3*sizeof(DWORD)] != 0
        .if dBright != FALSE
          ;Smallest brightness * opacity - (B + 2*G + R)/4
          mov eax, NEO_IMAGE_BRIGHT
          mul Channel[3*sizeof(DWORD)]
          xor edx, edx
          mov ecx, 255
          div ecx
          mov ecx, Channel[1*sizeof(DWORD)]
          shl ecx, 1
          add ecx, Channel[0*sizeof(DWORD)]
          add ecx, Channel[2*sizeof(DWORD)]
          shr ecx, 2
          sub eax, ecx
          .if SDWORD ptr eax > 0
            xor ebx, ebx
            .while ebx < 3
              mov ecx, Channel[sizeof(DWORD)*xbx]
              add ecx, eax
              .if ecx > Channel[3*sizeof(DWORD)]
                mov ecx, Channel[3*sizeof(DWORD)]
              .endif
              mov Channel[sizeof(DWORD)*xbx], ecx
              inc ebx
            .endw
          .endif
        .endif
        .if dPale != FALSE
          xor ebx, ebx
          .while ebx < 4
            shr Channel[sizeof(DWORD)*xbx], 1
            inc ebx
          .endw
        .endif
      .else
        m2z Channel[0*sizeof(DWORD)]
        m2z Channel[1*sizeof(DWORD)]
        m2z Channel[2*sizeof(DWORD)]
      .endif

      ;Image + background * transparency
      mov eax, [xsi]
      mov [xdi], eax
      xor ebx, ebx
      .while ebx < 3
        movzx eax, BYTE ptr [xsi + xbx]
        mov ecx, 255
        sub ecx, Channel[3*sizeof(DWORD)]
        mul ecx
        add eax, 127
        xor edx, edx
        mov ecx, 255
        div ecx
        add eax, Channel[sizeof(DWORD)*xbx]
        .if eax > 255
          mov eax, 255
        .endif
        mov BYTE ptr [xdi + xbx], al
        inc ebx
      .endw
      add xdi, 4
      add xsi, 4
      inc dColumn
    .endw
    mov eax, dStep
    add xdi, xax
    inc dRow
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoBar.RightClick
; Purpose:    Tell the parent that the right mouse button was used.
; Arguments:  Arg1: Position, lParam of the mouse message.
; Return:     eax = TRUE if the parent has done everything.

Method NeoBar.RightClick,, lParam:LPARAM
  SetObject xcx
  OCall xcx.SendMouse, NM_RCLICK, -1, 0, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoBar.SendMouse
; Purpose:    Send WM_NOTIFY with NMMOUSE to the parent.
; Arguments:  Arg1: NM_xxx.
;             Arg2: Item.
;             Arg3: Value of the item.
;             Arg4: Position, lParam of the mouse message.
; Return:     eax = Result of the parent.

Method NeoBar.SendMouse,, dCode:DWORD, xItem:XWORD, xItemData:XWORD, lParam:LPARAM
  local Mouse:NMMOUSE

  SetObject xcx
  m2m Mouse.dwItemSpec, xItem, xax
  m2m Mouse.dwItemData, xItemData, xax
  PntS2Pnt Mouse.pt, lParam
  m2z Mouse.dwHitInfo
  OCall xcx.SendNotify, addr Mouse, dCode               ;Last call, it can destroy the object
MethodEnd

endif
