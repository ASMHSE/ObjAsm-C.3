; ==================================================================================================
; Title:      MaskedImageList.inc
; Author:     G. Friedrich
; Version:    C.1.2
; Purpose:    ObjAsm support of windows Imagelist GDI objects.
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, November 2026
;               - Append and Replace use the argument lists of SimpleImageList (inherited). The
;                 versions with a mask are now AppendMasked and ReplaceMasked. The different
;                 argument lists corrupted the stack in 32 bit when called via SimpleImageList.
;               - DrawEmbossed: the image is converted to a monochrome bitmap before the MAGICROP
;                 blits. Colored images produced mixed colors. GDI resources are checked.
;               - IconLoadResource: the icon is loaded with the ImageList size using LoadImage.
;                 LoadIcon returned a shared icon that must not be destroyed.
;               - Init: calls the Streamable Init method (skipping SimpleImageList.Init).
;               - DrawDisabled: new method. Draws a gray scale and faded image like the disabled
;                 toolbar buttons (AlphaBlend => Msimg32.lib).
;               - Documentation corrections.
;             Version C.1.2, December 2026
;               - DrawGray: new static method. Like DrawDisabled, but dark images are brightened
;                 on a dark background. DrawDisabled uses it and looks the same as before.
;               - DrawBright: new static method. Like Draw, but dark images are brightened on a dark
;                 background.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Object:     MaskedImageList
; Purpose:    Implement a thin wrapper around the ImageList GDI object with monochrome bitmap masks
;             used to draw images with transparency (icon style).
;             An ImageList is a collection of same-sized images, each of which can be referred
;             to by its index. Image lists are used to efficiently manage large sets of icons or
;             bitmaps. All images in an image list are contained in a single, wide bitmap in screen
;             device format.
; Notes:      - Append and Replace (inherited) add images without a mask. 32 bit bitmaps with
;               alpha channel are drawn using their alpha values.

MIL_DISABLED_ALPHA  equ   128                           ;Opacity of DrawDisabled (0..255)
MIL_DARK_MINIMUM    equ   144                           ;Smallest brightness on a dark background

Object MaskedImageList, MaskedImageListID, SimpleImageList
  VirtualMethod       AppendMasked,     HBITMAP, HBITMAP
  VirtualMethod       DrawDisabled,     DWORD, HDC, DWORD, DWORD
  StaticMethod        DrawBright,       DWORD, HDC, DWORD, DWORD, COLORREF, COLORREF
  StaticMethod        DrawPixels,       DWORD, HDC, DWORD, DWORD, DWORD, DWORD
  StaticMethod        GetMinimum,       COLORREF, COLORREF
  StaticMethod        DrawGray,         DWORD, HDC, DWORD, DWORD, COLORREF, COLORREF
  VirtualMethod       DrawEmbossed,     DWORD, HDC, DWORD, DWORD
  RedefineMethod      Init,             POINTER, DWORD, DWORD, DWORD
  VirtualMethod       ReplaceMasked,    DWORD, HBITMAP, HBITMAP
  VirtualMethod       IconAppend,       HICON
  VirtualMethod       IconCreate,       DWORD, DWORD
  VirtualMethod       IconLoadResource, POINTER
ObjectEnd


; ==================================================================================================

if IMPLEMENT

; --------------------------------------------------------------------------------------------------
; Method:     MaskedImageList.AppendMasked
; Purpose:    Append a new image with its mask to the ImageList. After calling this method, hBmp
;             and hMask may be deleted using the DeleteObject API.
; Arguments:  Arg1: Image handle.
;             Arg2: Mask handle.
; Return:     eax = Image index into the ImageList. -1 if failed.

Method MaskedImageList.AppendMasked,, hBmp:HBITMAP, hMask:HBITMAP
  SetObject xcx
  invoke ImageList_Add, [xcx].hImageList, hBmp, hMask
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MaskedImageList.DrawDisabled
; Purpose:    Draw an image in its disabled form on a DC at the specified coordinates: gray scale
;             and faded with MIL_DISABLED_ALPHA, like the disabled toolbar buttons.
; Arguments:  Arg1: Index of the image to draw.
;             Arg2: Device context handle.
;             Arg3: X position on the device context.
;             Arg4: Y position on the device context.
; Return:     Nothing.

Method MaskedImageList.DrawDisabled,, dIndex:DWORD, hDC:HDC, dPx:DWORD, dPy:DWORD
  SetObject xcx
  DCall xcx::MaskedImageList.DrawGray, dIndex, hDC, dPx, dPy, 0, 0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MaskedImageList.DrawEmbossed
; Purpose:    Draw an embossed image on a DC at the specified coordinates.
; Arguments:  Arg1: Index of the image to draw.
;             Arg2: Device context handle.
;             Arg3: X position on the device context.
;             Arg4: Y position on the device context.
; Return:     Nothing.
; Note:       The image is drawn on a white background and converted to a monochrome bitmap
;             (white => 1, image => 0). MAGICROP keeps the destination where the source is 1 and
;             paints the selected brush where it is 0. The highlight is drawn 1 pixel to the bottom
;             right, the shadow at the original position.

Method MaskedImageList.DrawEmbossed, uses xsi, dIndex:DWORD, hDC:HDC, dPx:DWORD, dPy:DWORD
  local dCx:DWORD, dCy:DWORD, hColorDC:HDC, hMonoDC:HDC
  local hColorBmp:HBITMAP, hMonoBmp:HBITMAP, hPrevColorBmp:HBITMAP, hPrevMonoBmp:HBITMAP
  local dPrevBkColor:DWORD, dPrevTextColor:DWORD
  local hShadowBrush:HBRUSH, hHiliteBrush:HBRUSH, hPrevBrush:HBRUSH

  SetObject xsi
  invoke ImageList_GetIconSize, [xsi].hImageList, addr dCx, addr dCy
  test eax, eax
  jz @@EOM

  xor eax, eax
  mov hMonoDC, xax
  mov hColorBmp, xax
  mov hMonoBmp, xax
  invoke CreateCompatibleDC, hDC
  mov hColorDC, xax
  .if xax != 0
    invoke CreateCompatibleDC, hDC
    mov hMonoDC, xax
  .endif
  .if xax != 0
    invoke CreateCompatibleBitmap, hDC, dCx, dCy
    mov hColorBmp, xax
  .endif
  .if xax != 0
    invoke CreateBitmap, dCx, dCy, 1, 1, NULL           ;Monochrome bitmap
    mov hMonoBmp, xax
  .endif

  .if xax != 0
    invoke SelectObject, hColorDC, hColorBmp
    mov hPrevColorBmp, xax
    invoke SelectObject, hMonoDC, hMonoBmp
    mov hPrevMonoBmp, xax

    ;Draw the image on a white background
    invoke PatBlt, hColorDC, 0, 0, dCx, dCy, WHITENESS
    invoke ImageList_Draw, [xsi].hImageList, dIndex, hColorDC, 0, 0, ILD_TRANSPARENT

    ;Convert to monochrome: pixels with the background color => 1, all others => 0
    invoke SetBkColor, hColorDC, $RGB(255,255,255)
    invoke BitBlt, hMonoDC, 0, 0, dCx, dCy, hColorDC, 0, 0, SRCCOPY

    ;Monochrome to color conversion on hDC: 0 => text color (black), 1 => bk color (white)
    invoke SetBkColor, hDC, $RGB(255,255,255)
    mov dPrevBkColor, eax
    invoke SetTextColor, hDC, $RGB(0,0,0)
    mov dPrevTextColor, eax

    invoke GetSysColor, COLOR_BTNSHADOW
    invoke CreateSolidBrush, eax
    mov hShadowBrush, xax
    invoke GetSysColor, COLOR_BTNHILIGHT
    invoke CreateSolidBrush, eax
    mov hHiliteBrush, xax

    invoke SelectObject, hDC, hHiliteBrush
    mov hPrevBrush, xax
    inc dPx
    inc dPy
    invoke BitBlt, hDC, dPx, dPy, dCx, dCy, hMonoDC, 0, 0, MAGICROP
    invoke SelectObject, hDC, hShadowBrush
    dec dPx
    dec dPy
    invoke BitBlt, hDC, dPx, dPy, dCx, dCy, hMonoDC, 0, 0, MAGICROP

    invoke SelectObject, hDC, hPrevBrush
    invoke SetTextColor, hDC, dPrevTextColor
    invoke SetBkColor, hDC, dPrevBkColor
    invoke SelectObject, hMonoDC, hPrevMonoBmp
    invoke SelectObject, hColorDC, hPrevColorBmp
    invoke DeleteObject, hHiliteBrush
    invoke DeleteObject, hShadowBrush
  .endif

  .if hMonoBmp != 0
    invoke DeleteObject, hMonoBmp
  .endif
  .if hColorBmp != 0
    invoke DeleteObject, hColorBmp
  .endif
  .if hMonoDC != 0
    invoke DeleteDC, hMonoDC
  .endif
  .if hColorDC != 0
    invoke DeleteDC, hColorDC
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MaskedImageList.DrawBright
; Purpose:    Draw an image like Draw. On a dark background its dark pixels are brightened, their colors
;             stay.
; Arguments:  Arg1: Index of the image to draw.
;             Arg2: Device context handle.
;             Arg3: X position on the device context.
;             Arg4: Y position on the device context.
;             Arg5: Color of the background.
;             Arg6: Color of the text on it, see DrawGray.
; Return:     Nothing.

Method MaskedImageList.DrawBright, uses xsi, dIndex:DWORD, hDC:HDC, dPx:DWORD, dPy:DWORD, \
                                   BackColor:COLORREF, TextColor:COLORREF
  local dMinimum:DWORD

  SetObject xsi
  mov dMinimum, $32($DCall(xsi::MaskedImageList.GetMinimum, BackColor, TextColor))
  .if eax == 0
    OCall xsi.Draw, dIndex, hDC, dPx, dPy
  .else
    DCall xsi::MaskedImageList.DrawPixels, dIndex, hDC, dPx, dPy, dMinimum, FALSE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MaskedImageList.DrawGray
; Purpose:    Draw an image in its disabled form on a DC at the specified coordinates: gray scale
;             and faded with MIL_DISABLED_ALPHA, like the disabled toolbar buttons.
; Arguments:  Arg1: Index of the image to draw.
;             Arg2: Device context handle.
;             Arg3: X position on the device context.
;             Arg4: Y position on the device context.
;             Arg5: Color of the background.
;             Arg6: Color of the text on it. If it is brighter than a dark background, dark images are
;                   brightened, otherwise they would disappear. The same color twice = never.
; Return:     Nothing.

Method MaskedImageList.DrawGray, uses xsi, dIndex:DWORD, hDC:HDC, dPx:DWORD, dPy:DWORD, \
                                 BackColor:COLORREF, TextColor:COLORREF
  local dMinimum:DWORD

  SetObject xsi
  mov dMinimum, $32($DCall(xsi::MaskedImageList.GetMinimum, BackColor, TextColor))
  DCall xsi::MaskedImageList.DrawPixels, dIndex, hDC, dPx, dPy, dMinimum, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MaskedImageList.DrawPixels
; Purpose:    Draw an image with changed colors.
; Arguments:  Arg1: Index of the image to draw.
;             Arg2: Device context handle.
;             Arg3: X position on the device context.
;             Arg4: Y position on the device context.
;             Arg5: Smallest brightness, 0..255.
;             Arg6: TRUE = gray and faded with MIL_DISABLED_ALPHA.
; Return:     Nothing.
; Note:       - The image is drawn on a black and on a white 32 bit DIB section. The difference
;               gives the alpha value of each pixel, so masked and alpha channel images are handled
;               the same way. The black result is the premultiplied color, which is changed
;               and drawn with AlphaBlend (Msimg32.lib is needed).
;             - ImageList_DrawIndirect with ILS_SATURATE doesn't desaturate masked images.

Method MaskedImageList.DrawPixels, uses xbx xdi xsi, dIndex:DWORD, hDC:HDC, dPx:DWORD, dPy:DWORD, \
                                dMinimum:DWORD, dGray:DWORD
  local dCx:DWORD, dCy:DWORD, dCount:DWORD, hMemDC:HDC, hPrevBmp:HBITMAP
  local hBmpBlack:HBITMAP, hBmpWhite:HBITMAP, pBitsBlack:POINTER, pBitsWhite:POINTER
  local BmpInfo:BITMAPINFO, bfn:BLENDFUNCTION

  SetObject xsi
  invoke ImageList_GetIconSize, [xsi].hImageList, addr dCx, addr dCy
  test eax, eax
  jz @@EOM

  invoke MemZero, addr BmpInfo, sizeof(BITMAPINFO)
  mov BmpInfo.bmiHeader.biSize, sizeof(BITMAPINFOHEADER)
  m2m BmpInfo.bmiHeader.biWidth, dCx, eax
  mov eax, dCy
  neg eax                                               ;Top-down
  mov BmpInfo.bmiHeader.biHeight, eax
  mov BmpInfo.bmiHeader.biPlanes, 1
  mov BmpInfo.bmiHeader.biBitCount, 32
  mov BmpInfo.bmiHeader.biCompression, BI_RGB

  xor eax, eax
  mov hBmpBlack, xax
  mov hBmpWhite, xax
  invoke CreateCompatibleDC, hDC
  mov hMemDC, xax
  .if xax != 0
    invoke CreateDIBSection, hDC, addr BmpInfo, DIB_RGB_COLORS, addr pBitsBlack, NULL, 0
    mov hBmpBlack, xax
  .endif
  .if xax != 0
    invoke CreateDIBSection, hDC, addr BmpInfo, DIB_RGB_COLORS, addr pBitsWhite, NULL, 0
    mov hBmpWhite, xax
  .endif

  .if xax != 0
    mov eax, dCx
    mul dCy
    mov dCount, eax

    ;Image on black and on white
    invoke SelectObject, hMemDC, hBmpWhite
    mov hPrevBmp, xax
    invoke PatBlt, hMemDC, 0, 0, dCx, dCy, WHITENESS
    invoke ImageList_Draw, [xsi].hImageList, dIndex, hMemDC, 0, 0, ILD_TRANSPARENT
    invoke SelectObject, hMemDC, hBmpBlack
    invoke PatBlt, hMemDC, 0, 0, dCx, dCy, BLACKNESS
    invoke ImageList_Draw, [xsi].hImageList, dIndex, hMemDC, 0, 0, ILD_TRANSPARENT
    invoke GdiFlush

    ;Premultiplied pixels in the black bitmap
    mov xdi, pBitsBlack
    mov xsi, pBitsWhite                                 ;xsi -> Self is no longer needed
    .while dCount != 0
      ;Alpha = 255 - (White - Black), green channel
      movzx eax, BYTE ptr [xsi + 1]
      movzx edx, BYTE ptr [xdi + 1]
      sub eax, edx
      mov ebx, 255
      sub ebx, eax                                      ;ebx = Alpha
      .if ebx > 255                                     ;Rounding of the driver
        mov ebx, 255
      .endif
      ;Smallest brightness * Alpha / 255
      mov ecx, dMinimum
      imul ecx, ebx
      mov edx, ecx
      shr edx, 8
      lea ecx, [ecx + edx + 1]
      shr ecx, 8
      .if dGray == FALSE
        ;The same amount for each channel, (B + 2*G + R)/4 is the brightness
        movzx eax, BYTE ptr [xdi + 1]
        lea eax, [2*eax]
        movzx edx, BYTE ptr [xdi]
        add eax, edx
        movzx edx, BYTE ptr [xdi + 2]
        add eax, edx
        shr eax, 2
        sub ecx, eax
        .if SDWORD ptr ecx < 0
          xor ecx, ecx
        .endif
        movzx eax, BYTE ptr [xdi]
        add eax, ecx
        .if eax > ebx                                   ;Not more than Alpha
          mov eax, ebx
        .endif
        mov BYTE ptr [xdi], al
        movzx eax, BYTE ptr [xdi + 1]
        add eax, ecx
        .if eax > ebx
          mov eax, ebx
        .endif
        mov BYTE ptr [xdi + 1], al
        movzx eax, BYTE ptr [xdi + 2]
        add eax, ecx
        .if eax > ebx
          mov eax, ebx
        .endif
        mov BYTE ptr [xdi + 2], al
        mov BYTE ptr [xdi + 3], bl
      .else
        ;Luminance of the premultiplied color (B G R order)
        movzx eax, BYTE ptr [xdi + 2]
        imul eax, 77
        movzx edx, BYTE ptr [xdi + 1]
        imul edx, 150
        add eax, edx
        movzx edx, BYTE ptr [xdi]
        imul edx, 29
        add eax, edx
        shr eax, 8                                        ;eax = Gray <= Alpha
        .if ecx > eax
          mov eax, ecx
        .endif
        ;Fade
        imul eax, MIL_DISABLED_ALPHA
        shr eax, 8
        imul ebx, MIL_DISABLED_ALPHA
        shr ebx, 8
        ;ARGB
        mov edx, eax
        shl edx, 8
        or edx, eax
        shl edx, 8
        or edx, eax
        shl ebx, 24
        or edx, ebx
        mov [xdi], edx
      .endif
      add xdi, 4
      add xsi, 4
      dec dCount
    .endw

    mov bfn.BlendOp, AC_SRC_OVER
    mov bfn.BlendFlags, 0
    mov bfn.SourceConstantAlpha, 255
    mov bfn.AlphaFormat, AC_SRC_ALPHA
    invoke AlphaBlend, hDC, dPx, dPy, dCx, dCy, hMemDC, 0, 0, dCx, dCy, bfn
    invoke SelectObject, hMemDC, hPrevBmp
  .endif

  .if hBmpWhite != 0
    invoke DeleteObject, hBmpWhite
  .endif
  .if hBmpBlack != 0
    invoke DeleteObject, hBmpBlack
  .endif
  .if hMemDC != 0
    invoke DeleteDC, hMemDC
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MaskedImageList.GetMinimum
; Purpose:    Return the smallest brightness that an image needs on a background.
; Arguments:  Arg1: Color of the background.
;             Arg2: Color of the text on it.
; Return:     eax = 0..255, 0 = the image is not changed.

Method MaskedImageList.GetMinimum, uses xbx, BackColor:COLORREF, TextColor:COLORREF
  mov eax, BackColor
  movzx ecx, al
  movzx edx, ah
  lea ecx, [ecx + 2*edx]
  shr eax, 16
  movzx eax, al
  add ecx, eax                                          ;ecx = R + 2*G + B
  mov eax, TextColor
  movzx ebx, al
  movzx edx, ah
  lea ebx, [ebx + 2*edx]
  shr eax, 16
  movzx eax, al
  add ebx, eax
  xor eax, eax
  .if ebx > ecx && ecx < 4*MIL_DARK_MINIMUM
    mov eax, MIL_DARK_MINIMUM
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MaskedImageList.IconAppend
; Purpose:    Append a new icon to the ImageList. The ImageList copies the icon. An icon loaded
;             with LoadIcon is shared and must not be destroyed; other icons may be destroyed
;             after this call.
; Arguments:  Arg1: Icon handle.
; Return:     eax = Icon index into the ImageList. -1 if failed.

Method MaskedImageList.IconAppend,, hIcon:HICON
  SetObject xcx
  invoke ImageList_ReplaceIcon, [xcx].hImageList, -1, hIcon
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MaskedImageList.IconCreate
; Purpose:    Create a new icon from the ImageList. The created icon must be destroyed
;             (DestroyIcon) if no longer needed.
; Arguments:  Arg1: Index into MaskedImageList.
;             Arg2: Icon creation flags.
; Return:     xax = Icon HANDLE or zero if failed.

Method MaskedImageList.IconCreate,, dIndex:DWORD, dFlags:DWORD
  SetObject xcx
  invoke ImageList_GetIcon, [xcx].hImageList, dIndex, dFlags
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MaskedImageList.IconLoadResource
; Purpose:    Load a new icon from a resource and append it to the ImageList. The icon is loaded
;             with the image size of the ImageList.
; Arguments:  Arg1: -> Resource name.
; Return:     eax = Icon index into the ImageList. -1 if failed.

Method MaskedImageList.IconLoadResource, uses xbx xsi, pResName:POINTER
  local dCx:DWORD, dCy:DWORD

  SetObject xsi
  xor eax, eax
  mov dCx, eax                                          ;0 => resource size, if the next call fails
  mov dCy, eax
  invoke ImageList_GetIconSize, [xsi].hImageList, addr dCx, addr dCy
  invoke LoadImage, hInstance, pResName, IMAGE_ICON, dCx, dCy, LR_DEFAULTCOLOR
  .if xax == 0
    mov eax, -1
    ExitMethod
  .endif
  mov xbx, xax                                          ;Not shared => must be destroyed
  invoke ImageList_ReplaceIcon, [xsi].hImageList, -1, xbx
  mov esi, eax                                          ;xsi -> Self is no longer needed
  invoke DestroyIcon, xbx
  mov eax, esi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MaskedImageList.Init
; Purpose:    Initialize the object and create the ImageList.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Image X size in pixels.
;             Arg3: Image Y size in pixels.
;             Arg4: Number of images that the image list initially may contain.
; Return:     xax = HIMAGELIST or zero if failed.

Method MaskedImageList.Init, uses xsi, pOwner:POINTER, dSX:DWORD, dSY:DWORD, dInitCount:DWORD
  SetObject xsi
  TCall xsi::Streamable.Init, pOwner                    ;Skip SimpleImageList.Init (no mask)
  invoke ImageList_Create, dSX, dSY, ILC_MASK or ILC_COLOR32, dInitCount, IL_GrowFactor
  mov [xsi].hImageList, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     MaskedImageList.ReplaceMasked
; Purpose:    Replace an image with its mask in the ImageList. After calling this method, hBmp
;             and hMask may be deleted using the DeleteObject API.
; Arguments:  Arg1: Index of the image that will be replaced.
;             Arg2: New image handle.
;             Arg3: New mask handle.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method MaskedImageList.ReplaceMasked,, dIndex:DWORD, hBmp:HBITMAP, hMask:HBITMAP
  SetObject xcx
  invoke ImageList_Replace, [xcx].hImageList, dIndex, hBmp, hMask
MethodEnd

endif
