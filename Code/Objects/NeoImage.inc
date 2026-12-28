; ==================================================================================================
; Title:      NeoImage.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoImage objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoImageClass, "OAC_NeoImage"
else
  externdef szNeoImageClass:CHR                             ;Defined in the object library
endif

DEF_NEOIMAGE          textequ <DEF_NEOCONTROL>


; --------------------------------------------------------------------------------------------------
; Object:     NeoImage
; Purpose:    Implement an icon, a bitmap or a simple shape: line, frame, area.
; Notes:      - Styles and messages like a static control of Windows: SS_ICON, SS_BITMAP, SS_ENHMETAFILE,
;               SS_xxxRECT, SS_xxxFRAME, SS_ETCHEDxxx, STM_xxx. The shapes get the colors of the theme.
;             - The text at creation is the name of the icon or bitmap in the resource, e.g. #100. After that
;               the text is the description for screen readers.
;             - An image from the resource follows the DPI. An image that comes with STM_SETIMAGE keeps its
;               size and belongs to the program. SS_REALSIZECONTROL stretches both to the control,
;               SS_CENTERIMAGE puts them into its middle.
;             - A 32 bit bitmap (DIB section) can have premultiplied alpha values, e.g. the one that
;               LoadPngFromResource returns.
;             - SS_NOTIFY sends STN_CLICKED. Without it the mouse goes through to the parent.
;             - Dialog resource: CONTROL "#100", ID, "OAC_NeoImage", SS_ICON, x, y, w, h

Object NeoImage, NeoImageID, NeoControl
  VirtualMethod     LoadRes
  VirtualMethod     GetKind
  VirtualMethod     FreeImage
  VirtualMethod     SetImage,         HANDLE
  RedefineMethod    Done
  RedefineMethod    GetIdealSize,     PPOINT
  RedefineMethod    GetAccess,        PNEO_ACCESS_INFO
  RedefineMethod    DoAccess,         DWORD, SDWORD
  VirtualMethod     PaintImage,       PRECT
  RedefineMethod    Paint,            PRECT
  VirtualMethod     PaintFrame,       PRECT, DWORD
  RedefineMethod    PartAt,           SDWORD, SDWORD
  RedefineMethod    PartRelease,      DWORD, DWORD
  RedefineMethod    OnCreate,         WPARAM, LPARAM
  RedefineMethod    OnDpiParent,      WPARAM, LPARAM
  RedefineMethod    OnSize,           WPARAM, LPARAM
  RedefineMethod    OnNcHitTest,      WPARAM, LPARAM
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualEvent      OnGetDlgCode,   WM_GETDLGCODE
  VirtualEvent      OnSetImage,     STM_SETIMAGE
  VirtualEvent      OnGetImage,     STM_GETIMAGE
  VirtualEvent      OnSetIcon2,     STM_SETICON
  VirtualEvent      OnGetIcon2,     STM_GETICON

  DefineVariable    hImage,         HANDLE,     0
  DefineVariable    pResName,       PSTRING,    NULL    ;-> Name in the resource
  DefineVariable    dOwned,         DWORD,      FALSE   ;The control has loaded the image
  DefineVariable    dAlpha,         DWORD,      FALSE   ;The bitmap has alpha values
  DefineVariable    dWidth,         DWORD,      0       ;Size of the image
  DefineVariable    dHeight,        DWORD,      0

  RedefineVariable  pClassName,     offset szNeoImageClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT


.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoImage.DoAccess
; Purpose:    Do an action for a screen reader.
; Arguments:  Arg1: NAX_xxx.
;             Arg2: Value.
; Return:     eax = NAR_xxx.

Method NeoImage.DoAccess,, dAction:DWORD, sdValue:SDWORD
  SetObject xcx
  mov eax, NAR_INVALID
  .if dAction == NAX_INVOKE
    OCall xcx.SendCommand, STN_CLICKED                  ;It can destroy the object
    mov eax, NAR_OK
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoImage.Done
; Purpose:    Finalize the NeoImage object.
; Arguments:  None.
; Return:     Nothing.

Method NeoImage.Done, uses xsi
  SetObject xsi
  OCall xsi.FreeImage
  .if [xsi].pResName != NULL
    invoke StrDispose, [xsi].pResName
    m2z [xsi].pResName
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoImage.FreeImage
; Purpose:    Release the image. It is only destroyed if the control has loaded it.
; Arguments:  None.
; Return:     Nothing.

Method NeoImage.FreeImage, uses xsi
  SetObject xsi
  .if [xsi].hImage != 0 && [xsi].dOwned != FALSE
    OCall xsi.GetKind
    .if eax == IMAGE_ICON
      invoke DestroyIcon, [xsi].hImage
    .else
      invoke DeleteObject, [xsi].hImage
    .endif
  .endif
  m2z [xsi].hImage
  m2z [xsi].dOwned
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoImage.GetAccess
; Purpose:    Describe the control for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO, zeroed except dPart and pName.
; Return:     Nothing.

Method NeoImage.GetAccess, uses xbx xsi, pInfo:PNEO_ACCESS_INFO
  SetObject xsi
  mov xbx, pInfo
  assume xbx:ptr NEO_ACCESS_INFO
  ACall xsi.GetAccess, xbx
  mov [xbx].dType, UIA_ImageControlTypeId
  mov eax, [xsi].dStyle
  and eax, SS_TYPEMASK
  .if eax == SS_ETCHEDHORZ || eax == SS_ETCHEDVERT
    mov [xbx].dType, UIA_SeparatorControlTypeId
  .endif
  .ifBitSet [xsi].dStyle, SS_NOTIFY
    mov [xbx].dPatterns, NAP_INVOKE
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoImage.GetIdealSize
; Purpose:    Return the size of the image for the DPI.
; Arguments:  Arg1: -> POINT that receives width and height in pixels.
; Return:     Nothing.

Method NeoImage.GetIdealSize, uses xbx xsi, pSize:PPOINT
  SetObject xsi
  mov xbx, pSize
  m2m [xbx].POINT.x, [xsi].dWidth, eax
  m2m [xbx].POINT.y, [xsi].dHeight, eax
  OCall xsi.GetKind
  .if eax == IMAGE_ENHMETAFILE || (eax == IMAGE_BITMAP && [xsi].dOwned != FALSE)
    mov [xbx].POINT.x, $32($OCall(xsi.Scale, [xbx].POINT.x))
    mov [xbx].POINT.y, $32($OCall(xsi.Scale, [xbx].POINT.y))
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoImage.GetKind
; Purpose:    Return the kind of the image that the style asks for.
; Arguments:  None.
; Return:     eax = IMAGE_xxx or -1 = shape.

Method NeoImage.GetKind
  SetObject xcx
  mov ecx, [xcx].dStyle
  and ecx, SS_TYPEMASK
  mov eax, -1
  .if ecx == SS_ICON
    mov eax, IMAGE_ICON
  .elseif ecx == SS_BITMAP
    mov eax, IMAGE_BITMAP
  .elseif ecx == SS_ENHMETAFILE
    mov eax, IMAGE_ENHMETAFILE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoImage.LoadRes
; Purpose:    Load the image from the resource of the program. An icon gets the size for the DPI.
; Arguments:  None.
; Return:     Nothing.

Method NeoImage.LoadRes, uses xbx xsi
  local CRect:RECT, dSize:DWORD, dKind:DWORD, dFlags:DWORD

  SetObject xsi
  .if [xsi].pResName != NULL
    m2z dSize
    mov dKind, IMAGE_BITMAP
    mov dFlags, LR_CREATEDIBSECTION
    OCall xsi.GetKind
    .if eax == IMAGE_ICON
      mov dKind, eax
      m2z dFlags
      mov dSize, $32($OCall(xsi.Scale, 32))
      .ifBitSet [xsi].dStyle, SS_REALSIZECONTROL
        invoke GetClientRect, [xsi].hWnd, addr CRect
        sMin CRect.right, CRect.bottom, eax
        sMax eax, 16, eax
        mov dSize, eax
      .endif
    .endif
    .if dSize == 0 || eax != [xsi].dWidth
      invoke LoadImage, hInstance, [xsi].pResName, dKind, dSize, dSize, dFlags
      .if xax != 0
        mov xbx, xax
        OCall xsi.FreeImage
        OCall xsi.SetImage, xbx
        mov [xsi].dOwned, TRUE
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoImage.OnCreate
; Purpose:    Event procedure for WM_CREATE message. The text is the name of the image.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoImage.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  local cName[256]:CHR

  SetObject xsi
  ACall xsi.OnCreate, wParam, lParam
  OCall xsi.GetKind
  .if eax == IMAGE_ICON || eax == IMAGE_BITMAP
    invoke GetWindowText, [xsi].hWnd, addr cName, lengthof cName
    .if eax != 0
      mov [xsi].pResName, $invoke(StrNew, addr cName)
      invoke SetWindowText, [xsi].hWnd, $OfsCStr("")    ;From now on the name for screen readers
      OCall xsi.LoadRes
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoImage.OnDpiParent
; Purpose:    Event procedure for WM_DPICHANGED_AFTERPARENT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoImage.OnDpiParent, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnDpiParent, wParam, lParam
  OCall xsi.GetKind
  .if eax == IMAGE_ICON
    OCall xsi.LoadRes
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoImage.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = DLGC_STATIC.

Method NeoImage.OnGetDlgCode,, wParam:WPARAM, lParam:LPARAM
  mov eax, DLGC_STATIC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoImage.OnGetIcon2
; Purpose:    Event procedure for STM_GETICON message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Icon HANDLE or zero.

Method NeoImage.OnGetIcon2,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xax, [xcx].hImage
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoImage.OnGetImage
; Purpose:    Event procedure for STM_GETIMAGE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Image HANDLE or zero.

Method NeoImage.OnGetImage,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xax, [xcx].hImage
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoImage.OnNcHitTest
; Purpose:    Event procedure for WM_NCHITTEST message. The mouse goes through to the parent.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = HTTRANSPARENT, or HTCLIENT with SS_NOTIFY.

Method NeoImage.OnNcHitTest,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xax, HTTRANSPARENT
  .ifBitSet [xcx].dStyle, SS_NOTIFY
    mov eax, HTCLIENT
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoImage.OnSetIcon2
; Purpose:    Event procedure for STM_SETICON message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Previous icon.

Method NeoImage.OnSetIcon2,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.OnSetImage, IMAGE_ICON, wParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoImage.OnSetImage
; Purpose:    Event procedure for STM_SETIMAGE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Previous image. The program has to destroy it.

Method NeoImage.OnSetImage, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, DWORD ptr wParam
  .if ebx == IMAGE_CURSOR
    mov ebx, IMAGE_ICON
  .endif
  OCall xsi.GetKind
  .if eax == ebx
    .if [xsi].pResName != NULL
      invoke StrDispose, [xsi].pResName                 ;The image is not loaded again
      m2z [xsi].pResName
    .endif
    OCall xsi.SetImage, lParam
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoImage.OnSize
; Purpose:    Event procedure for WM_SIZE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoImage.OnSize, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnSize, wParam, lParam
  OCall xsi.GetKind
  .if eax == IMAGE_ICON && ([xsi].dStyle & SS_REALSIZECONTROL)
    OCall xsi.LoadRes
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoImage.Paint
; Purpose:    Paint the image or the shape.
; Arguments:  Arg1: -> Client RECT.
; Return:     Nothing.

Method NeoImage.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, dPixel:DWORD

  SetObject xsi
  mov xbx, pRect
  CloneRect Rct, RECT ptr [xbx], xax
  mov dPixel, $32($OCall(xsi.Scale, 1))
  .ifBitSet [xsi].dStyle, SS_SUNKEN
    OCall xsi.PaintFrame, addr Rct, NTC_BORDER
    mov edi, dPixel
    neg edi
    GrowRect Rct, edi
  .endif

  mov ebx, [xsi].dStyle
  and ebx, SS_TYPEMASK
  .if [xsi].hImage != 0
    OCall xsi.PaintImage, addr Rct
  .elseif ebx == SS_ETCHEDHORZ
    mov eax, Rct.top
    add eax, dPixel
    mov Rct.bottom, eax
    OCall xsi.GetColor, NTC_BORDER
    OCall xsi.FillBox, addr Rct, 0, eax
  .elseif ebx == SS_ETCHEDVERT
    mov eax, Rct.left
    add eax, dPixel
    mov Rct.right, eax
    OCall xsi.GetColor, NTC_BORDER
    OCall xsi.FillBox, addr Rct, 0, eax
  .elseif ebx == SS_ETCHEDFRAME || ebx == SS_GRAYFRAME
    OCall xsi.PaintFrame, addr Rct, NTC_BORDER
  .elseif ebx == SS_BLACKFRAME
    OCall xsi.PaintFrame, addr Rct, NTC_WINDOWTEXT
  .elseif ebx == SS_WHITEFRAME
    OCall xsi.PaintFrame, addr Rct, NTC_FACE
  .elseif ebx >= SS_BLACKRECT && ebx <= SS_WHITERECT
    mov edi, NTC_WINDOWTEXT
    .if ebx == SS_GRAYRECT
      mov edi, NTC_BORDER
    .elseif ebx == SS_WHITERECT
      mov edi, NTC_FACE
    .endif
    OCall xsi.GetColor, edi
    OCall xsi.FillBox, addr Rct, 0, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoImage.PaintFrame
; Purpose:    Paint a thin frame.
; Arguments:  Arg1: -> RECT.
;             Arg2: Color, NTC_xxx.
; Return:     Nothing.

Method NeoImage.PaintFrame, uses xbx xsi, pRect:PRECT, dColor:DWORD
  local Rct:RECT

  SetObject xsi
  mov xbx, pRect
  CloneRect Rct, RECT ptr [xbx], xax
  OCall xsi.GetColor, dColor
  OCall xsi.FillBox, addr Rct, 0, eax
  mov ebx, $32($OCall(xsi.Scale, 1))
  neg ebx
  GrowRect Rct, ebx
  OCall xsi.GetColor, [xsi].dBackColor
  OCall xsi.FillBox, addr Rct, 0, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoImage.PaintImage
; Purpose:    Paint the image.
; Arguments:  Arg1: -> Client RECT.
; Return:     Nothing.

Method NeoImage.PaintImage, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, Dim:POINT, dKind:DWORD, hDC:HDC, hPrevious:HANDLE, BlendFunc:BLENDFUNCTION

  SetObject xsi
  mov xbx, pRect
  OCall xsi.GetIdealSize, addr Dim
  mov dKind, $32($OCall(xsi.GetKind))
  CloneRect Rct, RECT ptr [xbx], xax
  .ifBitSet [xsi].dStyle, SS_REALSIZECONTROL
    mov eax, Rct.right
    sub eax, Rct.left
    mov Dim.x, eax
    mov eax, Rct.bottom
    sub eax, Rct.top
    mov Dim.y, eax
  .elseif [xsi].dStyle & SS_CENTERIMAGE
    mov eax, Rct.left
    add eax, Rct.right
    sub eax, Dim.x
    sar eax, 1
    mov Rct.left, eax
    mov eax, Rct.top
    add eax, Rct.bottom
    sub eax, Dim.y
    sar eax, 1
    mov Rct.top, eax
  .endif
  mov eax, Rct.left
  add eax, Dim.x
  mov Rct.right, eax
  mov eax, Rct.top
  add eax, Dim.y
  mov Rct.bottom, eax

  invoke GdiFlush
  .if dKind == IMAGE_ICON
    invoke DrawIconEx, [xsi].Canvas.hDC, Rct.left, Rct.top, [xsi].hImage, Dim.x, Dim.y, 0, 0, \
                       DI_NORMAL
  .elseif dKind == IMAGE_ENHMETAFILE
    invoke PlayEnhMetaFile, [xsi].Canvas.hDC, [xsi].hImage, addr Rct
  .else
    mov hDC, $invoke(CreateCompatibleDC, [xsi].Canvas.hDC)
    mov hPrevious, $invoke(SelectObject, hDC, [xsi].hImage)
    .if [xsi].dAlpha != FALSE
      mov DWORD ptr BlendFunc, AC_SRC_OVER or (255 shl 16) or (AC_SRC_ALPHA shl 24)
      invoke AlphaBlend, [xsi].Canvas.hDC, Rct.left, Rct.top, Dim.x, Dim.y, \
                         hDC, 0, 0, [xsi].dWidth, [xsi].dHeight, BlendFunc
    .else
      invoke SetStretchBltMode, [xsi].Canvas.hDC, HALFTONE
      mov edi, eax
      invoke SetBrushOrgEx, [xsi].Canvas.hDC, 0, 0, NULL
      invoke StretchBlt, [xsi].Canvas.hDC, Rct.left, Rct.top, Dim.x, Dim.y, \
                         hDC, 0, 0, [xsi].dWidth, [xsi].dHeight, SRCCOPY
      invoke SetStretchBltMode, [xsi].Canvas.hDC, edi
    .endif
    invoke SelectObject, hDC, hPrevious
    invoke DeleteDC, hDC
  .endif
  invoke GdiFlush
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoImage.PartAt
; Purpose:    With SS_NOTIFY the whole control can be pressed.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     eax = 1 or NEO_PART_NONE.

Method NeoImage.PartAt, uses xbx, sdX:SDWORD, sdY:SDWORD
  local CRect:RECT

  SetObject xcx
  xor ebx, ebx
  .ifBitSet [xcx].dStyle, SS_NOTIFY
    invoke GetClientRect, [xcx].hWnd, addr CRect
    mov eax, sdX
    mov ecx, sdY
    .if eax < CRect.right && ecx < CRect.bottom         ;Unsigned: negative values are outside too
      inc ebx
    .endif
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoImage.PartRelease
; Purpose:    Tell the parent about a click.
; Arguments:  Arg1: Part.
;             Arg2: TRUE = the mouse is still over the part.
; Return:     Nothing.

Method NeoImage.PartRelease,, dPart:DWORD, dInside:DWORD
  SetObject xcx
  .if dInside != FALSE
    OCall xcx.SendCommand, STN_CLICKED                  ;Last call, it can destroy the object
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoImage.SetImage
; Purpose:    Set the image and read its size.
; Arguments:  Arg1: Image HANDLE, 0 = no image.
; Return:     xax = Previous image. It belongs to the caller now.

Method NeoImage.SetImage, uses xbx xdi xsi, hNewImage:HANDLE
  local hPrevious:HANDLE, IInfo:ICONINFO, BInfo:DIBSECTION, EInfo:ENHMETAHEADER

  SetObject xsi
  m2m hPrevious, [xsi].hImage, xax
  m2m [xsi].hImage, hNewImage, xax
  m2z [xsi].dOwned
  m2z [xsi].dAlpha
  m2z [xsi].dWidth
  m2z [xsi].dHeight
  .if xax != 0
    OCall xsi.GetKind
    .if eax == IMAGE_ICON
      invoke GetIconInfo, hNewImage, addr IInfo
      .if eax != FALSE
        mov xbx, IInfo.hbmColor
        .if xbx == 0
          mov xbx, IInfo.hbmMask
        .endif
        invoke GetObject, xbx, sizeof(BITMAP), addr BInfo
        m2m [xsi].dWidth, BInfo.dsBm.bmWidth, eax
        mov eax, BInfo.dsBm.bmHeight
        .if IInfo.hbmColor == 0
          shr eax, 1                                    ;Two masks
        .endif
        mov [xsi].dHeight, eax
        .if IInfo.hbmColor != 0
          invoke DeleteObject, IInfo.hbmColor
        .endif
        invoke DeleteObject, IInfo.hbmMask
      .endif
    .elseif eax == IMAGE_ENHMETAFILE
      invoke GetEnhMetaFileHeader, hNewImage, sizeof(ENHMETAHEADER), addr EInfo
      .if eax != 0                                      ;0.01 mm => pixels at 96 DPI
        mov eax, EInfo.rclFrame.right
        sub eax, EInfo.rclFrame.left
        mov [xsi].dWidth, $32($invoke(MulDiv, eax, 96, 2540))
        mov eax, EInfo.rclFrame.bottom
        sub eax, EInfo.rclFrame.top
        mov [xsi].dHeight, $32($invoke(MulDiv, eax, 96, 2540))
      .endif
    .else
      invoke GetObject, hNewImage, sizeof(DIBSECTION), addr BInfo
      .if eax != 0
        mov ebx, eax
        m2m [xsi].dWidth, BInfo.dsBm.bmWidth, eax
        mov ecx, BInfo.dsBm.bmHeight
        mov [xsi].dHeight, ecx
        .if ebx == sizeof(DIBSECTION) && BInfo.dsBm.bmBitsPixel == 32 && BInfo.dsBm.bmBits != NULL
          ;Without any alpha value it is an opaque image
          mul ecx
          mov xdx, BInfo.dsBm.bmBits
          .while eax != 0
            .if BYTE ptr [xdx + 3] != 0
              mov [xsi].dAlpha, TRUE
              .break
            .endif
            add xdx, 4
            dec eax
          .endw
        .endif
      .endif
    .endif
  .endif
  OCall xsi.Invalidate
  mov xax, hPrevious
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoImage.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoImage.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoImageClass, $MethodAddr(NeoImage.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoImage.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoImage.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoImageID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
