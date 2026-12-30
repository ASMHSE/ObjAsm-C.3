; ==================================================================================================
; Title:      NeoPopupMenu.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Purpose:    ObjAsm support of NeoPopupMenu objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             Version C.1.1, December 2026
;               - Images of the items.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoPopupMenuClass, "OAC_NeoPopupMenu"
else
  externdef szNeoPopupMenuClass:CHR                         ;Defined in the object library
endif


ifndef MSAA_MENU_SIG
MSAA_MENU_SIG         equ   0AA0DF00Dh                  ;Tells MSAA and UI Automation that owner-drawn
                                                        ;  items start with a NEO_MSAA_MENUINFO
endif

ifndef NEO_MSAA_MENUINFO
NEO_MSAA_MENUINFO struct                                ;MSAAMENUINFO of oleacc.h
  dSignature  DWORD     ?                               ;MSAA_MENU_SIG
  dLength     DWORD     ?                               ;Characters without the zero
  pText       PSTRINGW  ?
NEO_MSAA_MENUINFO ends
endif

NEO_PMENU_TEXT        equ   128

NEO_PMENU_ITEM struct                                   ;Data of an item
  Msaa        NEO_MSAA_MENUINFO <>                      ;First member, read by screen readers
  dIndex      DWORD     ?
  hSource     HMENU     ?                               ;Menu of the caller that has the item
  hBitmap     HBITMAP   ?                               ;Image or 0
  cText       CHRW      NEO_PMENU_TEXT dup(?)
NEO_PMENU_ITEM ends


; --------------------------------------------------------------------------------------------------
; Object:     NeoPopupMenu
; Purpose:    Show a popup menu in the colors of a NeoTheme, e.g. the context menu of a text field or the
;             system menu of a window. For the menu bar and the menus of an application see NeoMenu.
; Notes:      - Use only Track, no instance is needed:
;                 DCall hWnd::NeoPopupMenu.Track, pTheme, hMenu, sdX, sdY
;             - The items are copied, the menu stays as it is. Text, shortcut (after a tab character),
;               separators, submenus, check marks, round marks and the gray state are shown, the
;               default item in bold.
;             - An item can have an image: MENUITEMINFO.hbmpItem, a bitmap in the size in which it is
;               shown, best with 32 bits per pixel and colors multiplied by the opacity. A checked item
;               with an image has a box around it instead of a mark. The bitmap belongs to the caller.

Object NeoPopupMenu, NeoPopupMenuID, WinPrimer
  RedefineMethod    Done
  VirtualMethod     GetLeft
  VirtualMethod     GetText,        HMENU, DWORD
  RedefineMethod    Init,           POINTER, HWND
  VirtualMethod     OnDraw,         LPARAM
  VirtualMethod     OnMeasure,      LPARAM
  VirtualMethod     OnMenuChar,     DWORD, HMENU
  StaticMethod      Build,          HMENU, HBRUSH
  StaticMethod      DrawImage,      PDRAWITEMSTRUCT, HBITMAP, DWORD
  StaticMethod      DrawMark,       PDRAWITEMSTRUCT, DWORD, COLORREF, COLORREF
  StaticMethod      SelectItemFont, HDC, HMENU, DWORD
  StaticMethod      Startup
  StaticMethod      Track,          $ObjPtr(NeoTheme), HMENU, SDWORD, SDWORD
  StaticMethod      WndProc,        DWORD, WPARAM, LPARAM

  DefineVariable    pTheme,         $ObjPtr(NeoTheme), NULL
  DefineVariable    dDpi,           DWORD,      96
  DefineVariable    hBoldFont,      HFONT,      0       ;Default item
  DefineVariable    dImageWidth,    DWORD,      0       ;Largest image
  DefineVariable    dImageHeight,   DWORD,      0
  DefineVariable    cText,          CHR,        128 dup(0) ;Result of GetText
  Embed             Items,          DataCollection      ;NEO_PMENU_ITEM
  Embed             Canvas,         PixelCanvas         ;For the marks
ObjectEnd


; ==================================================================================================

if IMPLEMENT

% include &ObjPath&DpiSupport.inc

NEO_PMENU_LEFT        equ   28                          ;Space beside the text at 96 DPI
NEO_PMENU_RIGHT       equ   24
NEO_PMENU_GAP         equ   24                          ;Between text and shortcut
NEO_PMENU_HEIGHT      equ   24                          ;Height of an item at 96 DPI
NEO_PMENU_SEPARATOR   equ   9
NEO_PMENU_TOUCH       equ   12                          ;Extra height in touch mode
NEO_PMENU_IMAGE       equ   6                           ;Space on each side of an image
NEO_PMENU_WINDOWS     equ   13                          ;Windows adds this to the width
NEO_PMENU_MARK        equ   16                          ;Size of a mark at 96 DPI
NEO_PMARK_CHECK       equ   0
NEO_PMARK_ARROW       equ   1
NEO_PMARK_RADIO       equ   2

.const
align 4
;3 points (x, y) of each mark in pixels at 96 DPI around the center, thickness of the line
NeoPopupMarks         REAL4 -4.0, 0.0, -1.0, 3.0, 4.0, -3.0, 1.5
                      REAL4 -2.0, -4.0, 2.0, 0.0, -2.0, 4.0, 1.5
                      REAL4 0.0, 0.0, 0.05, 0.0, 0.1, 0.0, 6.0

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoPopupMenu.Build
; Purpose:    Copy a menu with its submenus, the items are painted by the window.
; Arguments:  Arg1: Menu HANDLE of the caller.
;             Arg2: Brush of the background.
; Return:     xax = Menu HANDLE of the copy.

Method NeoPopupMenu.Build, uses xbx xdi xsi, hSource:HMENU, hBrush:HBRUSH
  local hPopup:HMENU, ItemInfo:MENUITEMINFO, MenuInfo:MENUINFO, dCount:DWORD
  local Bmp:BITMAP

  SetObject xsi
  mov hPopup, $invoke(CreatePopupMenu)
  mov dCount, $32($invoke(GetMenuItemCount, hSource))
  xor ebx, ebx
  .while SDWORD ptr ebx < dCount
    MemAlloc sizeof(NEO_PMENU_ITEM), MEM_INIT_ZERO
    .break .if xax == NULL
    mov xdi, xax
    OCall [xsi].Items::DataCollection.Insert, xdi
    invoke MemZero, addr ItemInfo, sizeof(MENUITEMINFO)
    mov ItemInfo.cbSize, sizeof(MENUITEMINFO)
    mov ItemInfo.fMask, MIIM_FTYPE or MIIM_STATE or MIIM_ID or MIIM_SUBMENU or MIIM_BITMAP
    invoke GetMenuItemInfo, hSource, ebx, TRUE, addr ItemInfo
    mov xax, ItemInfo.hbmpItem
    .if xax > HBMMENU_POPUP_MINIMIZE && xax != HBMMENU_CALLBACK
      invoke GetObject, ItemInfo.hbmpItem, sizeof(BITMAP), addr Bmp
      .if eax != 0
        m2m [xdi].NEO_PMENU_ITEM.hBitmap, ItemInfo.hbmpItem, xax
        uMax [xsi].dImageWidth, Bmp.bmWidth, eax
        mov [xsi].dImageWidth, eax
        uMax [xsi].dImageHeight, Bmp.bmHeight, eax
        mov [xsi].dImageHeight, eax
      .endif
    .endif
    and ItemInfo.fType, MFT_SEPARATOR or MFT_RADIOCHECK
    or ItemInfo.fType, MFT_OWNERDRAW
    mov ItemInfo.fMask, MIIM_FTYPE or MIIM_STATE or MIIM_ID or MIIM_DATA
    .if ItemInfo.hSubMenu != 0
      OCall xsi.Build, ItemInfo.hSubMenu, hBrush
      mov ItemInfo.hSubMenu, xax
      or ItemInfo.fMask, MIIM_SUBMENU
    .endif
    mov ItemInfo.dwItemData, xdi
    mov [xdi].NEO_PMENU_ITEM.dIndex, ebx
    m2m [xdi].NEO_PMENU_ITEM.hSource, hSource, xax
    invoke GetMenuStringW, hSource, ebx, addr [xdi].NEO_PMENU_ITEM.cText, NEO_PMENU_TEXT, \
                           MF_BYPOSITION
    mov [xdi].NEO_PMENU_ITEM.Msaa.dLength, eax
    mov [xdi].NEO_PMENU_ITEM.Msaa.dSignature, MSAA_MENU_SIG
    lea xax, [xdi].NEO_PMENU_ITEM.cText
    mov [xdi].NEO_PMENU_ITEM.Msaa.pText, xax
    invoke InsertMenuItem, hPopup, ebx, TRUE, addr ItemInfo
    inc ebx
  .endw
  invoke MemZero, addr MenuInfo, sizeof(MENUINFO)
  mov MenuInfo.cbSize, sizeof(MENUINFO)
  mov MenuInfo.fMask, MIM_BACKGROUND
  m2m MenuInfo.hbrBack, hBrush, xax
  invoke SetMenuInfo, hPopup, addr MenuInfo
  mov xax, hPopup
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPopupMenu.Done
; Purpose:    Destroy the window.
; Arguments:  None.
; Return:     Nothing.

Method NeoPopupMenu.Done, uses xsi
  SetObject xsi
  .if [xsi].hWnd != 0
    invoke SetWindowLongPtr, [xsi].hWnd, GWLP_USERDATA, NULL
    invoke DestroyWindow, [xsi].hWnd
  .endif
  .if [xsi].hBoldFont != 0
    invoke DeleteObject, [xsi].hBoldFont
    m2z [xsi].hBoldFont
  .endif
  OCall [xsi].Items::DataCollection.Done
  OCall [xsi].Canvas::PixelCanvas.Done
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPopupMenu.DrawImage
; Purpose:    Paint the image of an item.
; Arguments:  Arg1: -> DRAWITEMSTRUCT.
;             Arg2: Bitmap HANDLE.
;             Arg3: TRUE = the item is checked, a box is painted behind the image.
; Return:     Nothing.

Method NeoPopupMenu.DrawImage, uses xbx xdi xsi, pDIS:PDRAWITEMSTRUCT, hBitmap:HBITMAP, dChecked:DWORD
  local Bmp:BITMAP, Blend:BLENDFUNCTION, hMemDC:HDC, hPrevBmp:HBITMAP, sdPosX:SDWORD, sdPosY:SDWORD
  local Rct:RECT, hBrush:HBRUSH, sdSpace:SDWORD

  SetObject xsi
  mov xdi, pDIS
  invoke GetObject, hBitmap, sizeof(BITMAP), addr Bmp
  OCall xsi.GetLeft
  sub eax, Bmp.bmWidth
  sar eax, 1
  add eax, [xdi].DRAWITEMSTRUCT.rcItem.left
  mov sdPosX, eax
  mov eax, [xdi].DRAWITEMSTRUCT.rcItem.top
  add eax, [xdi].DRAWITEMSTRUCT.rcItem.bottom
  sub eax, Bmp.bmHeight
  sar eax, 1
  mov sdPosY, eax
  .if dChecked != FALSE
    invoke DpiScale, 3, [xsi].dDpi
    mov sdSpace, eax
    mov ecx, sdPosX
    sub ecx, eax
    mov Rct.left, ecx
    add ecx, Bmp.bmWidth
    lea ecx, [ecx + 2*eax]
    mov Rct.right, ecx
    mov ecx, sdPosY
    sub ecx, eax
    mov Rct.top, ecx
    add ecx, Bmp.bmHeight
    lea ecx, [ecx + 2*eax]
    mov Rct.bottom, ecx
    OCall [xsi].pTheme::NeoTheme.GetColor, NTC_ACCENT
    mov hBrush, $invoke(CreateSolidBrush, eax)
    invoke FillRect, [xdi].DRAWITEMSTRUCT.hDC, addr Rct, hBrush
    invoke DeleteObject, hBrush
    invoke InflateRect, addr Rct, -1, -1
    OCall [xsi].pTheme::NeoTheme.GetColor, NTC_SELECTION
    mov hBrush, $invoke(CreateSolidBrush, eax)
    invoke FillRect, [xdi].DRAWITEMSTRUCT.hDC, addr Rct, hBrush
    invoke DeleteObject, hBrush
  .endif
  mov hMemDC, $invoke(CreateCompatibleDC, [xdi].DRAWITEMSTRUCT.hDC)
  mov hPrevBmp, $invoke(SelectObject, hMemDC, hBitmap)
  .if Bmp.bmBitsPixel == 32
    mov Blend.BlendOp, AC_SRC_OVER
    mov Blend.BlendFlags, 0
    mov Blend.SourceConstantAlpha, 255
    mov Blend.AlphaFormat, AC_SRC_ALPHA
    invoke GdiAlphaBlend, [xdi].DRAWITEMSTRUCT.hDC, sdPosX, sdPosY, Bmp.bmWidth, Bmp.bmHeight, \
                          hMemDC, 0, 0, Bmp.bmWidth, Bmp.bmHeight, Blend ;In Gdi32.lib
  .else
    invoke BitBlt, [xdi].DRAWITEMSTRUCT.hDC, sdPosX, sdPosY, Bmp.bmWidth, Bmp.bmHeight, \
                   hMemDC, 0, 0, SRCCOPY
  .endif
  invoke SelectObject, hMemDC, hPrevBmp
  invoke DeleteDC, hMemDC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPopupMenu.DrawMark
; Purpose:    Paint a check mark or the arrow of a submenu.
; Arguments:  Arg1: -> DRAWITEMSTRUCT.
;             Arg2: NEO_PMARK_xxx.
;             Arg3: Color.
;             Arg4: Background.
; Return:     Nothing.

Method NeoPopupMenu.DrawMark, uses xbx xdi xsi, pDIS:PDRAWITEMSTRUCT, dMark:DWORD, dColor:COLORREF, dBack:COLORREF
  local Points[3]:PXC_POINT, r4Unit:REAL4, r4Center:REAL4, r4Line:REAL4, dSize:DWORD
  local sdPosX:SDWORD, sdPosY:SDWORD

  SetObject xsi
  mov xdi, pDIS
  invoke DpiScale, NEO_PMENU_MARK, [xsi].dDpi
  mov dSize, eax
  mov ebx, eax
  mov eax, [xdi].DRAWITEMSTRUCT.rcItem.top
  add eax, [xdi].DRAWITEMSTRUCT.rcItem.bottom
  sub eax, ebx
  sar eax, 1
  mov sdPosY, eax
  .if dMark == NEO_PMARK_ARROW
    mov eax, [xdi].DRAWITEMSTRUCT.rcItem.right
    sub eax, ebx
    mov sdPosX, eax
  .else
    OCall xsi.GetLeft
    sub eax, ebx
    sar eax, 1
    add eax, [xdi].DRAWITEMSTRUCT.rcItem.left
    mov sdPosX, eax
  .endif
  .if ebx != [xsi].Canvas.dWidth
    OCall [xsi].Canvas::PixelCanvas.Init, xsi, ebx, ebx
  .endif
  or dBack, 0FF000000h
  or dColor, 0FF000000h
  OCall [xsi].Canvas::PixelCanvas.FillArea, NULL, dBack, PXC_OP_COPY

  fild [xsi].dDpi
  fmul $CReal4(0.010416667)                             ;1/96
  fstp r4Unit
  fild dSize
  fmul $CReal4(0.5)
  fsub $CReal4(0.5)                                     ;PixelCanvas: x.0 = center of a pixel
  fstp r4Center
  mov eax, dMark
  imul eax, eax, 7*sizeof(REAL4)
  lea xbx, NeoPopupMarks
  add xbx, xax
  lea xdx, Points
  mov ecx, 6
  .while ecx != 0                                       ;x and y have the same center
    fld REAL4 ptr [xbx]
    fmul r4Unit
    fadd r4Center
    fstp REAL4 ptr [xdx]
    add xbx, sizeof(REAL4)
    add xdx, sizeof(REAL4)
    dec ecx
  .endw
  fld REAL4 ptr [xbx]
  fmul r4Unit
  fstp r4Line
  OCall [xsi].Canvas::PixelCanvas.DrawSmoothPolyline, addr Points, 3, r4Line, dColor
  invoke BitBlt, [xdi].DRAWITEMSTRUCT.hDC, sdPosX, sdPosY, dSize, dSize, \
                 [xsi].Canvas.hDC, 0, 0, SRCCOPY
  invoke GdiFlush                                       ;PixelCanvas accesses the bitmap directly
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPopupMenu.GetLeft
; Purpose:    Return the space on the left side of the texts, for marks and images.
; Arguments:  None.
; Return:     eax = Width in pixels.

Method NeoPopupMenu.GetLeft, uses xbx xsi
  SetObject xsi
  mov ebx, $32($invoke(DpiScale, NEO_PMENU_LEFT, [xsi].dDpi))
  .if [xsi].dImageWidth != 0
    invoke DpiScale, 2*NEO_PMENU_IMAGE, [xsi].dDpi
    add eax, [xsi].dImageWidth
    uMax ebx, eax, ebx
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPopupMenu.GetText
; Purpose:    Get the text of an item in cText and split it at the tab character.
; Arguments:  Arg1: Menu HANDLE of the caller.
;             Arg2: Index.
; Return:     xax -> Shortcut or NULL.

Method NeoPopupMenu.GetText, uses xsi, hSource:HMENU, dIndex:DWORD
  SetObject xsi
  invoke GetMenuString, hSource, dIndex, addr [xsi].cText, 128, MF_BYPOSITION
  xor eax, eax
  lea xcx, [xsi].cText
  .while CHR ptr [xcx] != 0
    .if CHR ptr [xcx] == 9
      mov CHR ptr [xcx], 0
      lea xax, [xcx + sizeof(CHR)]
      .break
    .endif
    add xcx, sizeof(CHR)
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPopupMenu.Init
; Purpose:    Create the hidden window that paints the items.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Window HANDLE that owns the menu.
; Return:     Nothing.

Method NeoPopupMenu.Init, uses xsi, pOwner:POINTER, hOwnerWnd:HWND
  SetObject xsi
  invoke CreateWindowEx, WS_EX_TOOLWINDOW, offset szNeoPopupMenuClass, NULL, WS_POPUP, \
                         0, 0, 0, 0, hOwnerWnd, 0, hInstance, NULL
  ACall xsi.Init, pOwner, xax
  OCall [xsi].Items::DataCollection.Init, xsi, 16, 16, COL_MAX_CAPACITY
  invoke SetWindowLongPtr, [xsi].hWnd, GWLP_USERDATA, xsi
  invoke DpiGetForWindow, hOwnerWnd
  mov [xsi].dDpi, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPopupMenu.OnDraw
; Purpose:    Paint an item.
; Arguments:  Arg1: -> DRAWITEMSTRUCT.
; Return:     Nothing.

Method NeoPopupMenu.OnDraw, uses xbx xdi xsi, lParam:LPARAM
  local Rct:RECT, dClrBack:DWORD, dClrText:DWORD, hDC:HDC, hBrush:HBRUSH, dFlags:DWORD
  local pShortCut:PSTRING, dPrevDC:DWORD, dState:DWORD, dIndex:DWORD, hSource:HMENU, dBack:COLORREF
  local hSubMenu:HMENU, dMark:DWORD

  SetObject xsi
  mov xbx, lParam
  m2m hDC, [xbx].DRAWITEMSTRUCT.hDC, xax
  mov dPrevDC, $32($invoke(SaveDC, hDC))
  mov edi, [xbx].DRAWITEMSTRUCT.itemState
  mov dClrBack, NTC_FACE
  mov dClrText, NTC_TEXT
  .if edi & (ODS_GRAYED or ODS_DISABLED)
    mov dClrText, NTC_TEXT_DISABLED
    .if edi & ODS_SELECTED
      mov dClrBack, NTC_FACE_DISABLED
    .endif
  .elseif edi & ODS_SELECTED
    mov dClrBack, NTC_ACCENT
    mov dClrText, NTC_ACCENT_TEXT
  .endif
  CloneRect Rct, [xbx].DRAWITEMSTRUCT.rcItem, xax
  OCall [xsi].pTheme::NeoTheme.GetColor, dClrBack
  mov dBack, eax
  mov hBrush, $invoke(CreateSolidBrush, eax)
  invoke FillRect, hDC, addr Rct, hBrush
  invoke DeleteObject, hBrush

  mov xax, [xbx].DRAWITEMSTRUCT.itemData
  m2m dIndex, [xax].NEO_PMENU_ITEM.dIndex, ecx
  m2m hSource, [xax].NEO_PMENU_ITEM.hSource, xcx
  invoke GetSubMenu, hSource, dIndex
  mov hSubMenu, xax
  .if xax == 0                                          ;Otherwise the state contains a number
    invoke GetMenuState, hSource, dIndex, MF_BYPOSITION
  .else
    xor eax, eax
  .endif
  mov dState, eax
  .if eax & MF_SEPARATOR
    mov eax, Rct.top
    add eax, Rct.bottom
    sar eax, 1
    mov Rct.top, eax
    inc eax
    mov Rct.bottom, eax
    OCall [xsi].pTheme::NeoTheme.GetColor, NTC_BORDER_DISABLED
    mov hBrush, $invoke(CreateSolidBrush, eax)
    invoke FillRect, hDC, addr Rct, hBrush
    invoke DeleteObject, hBrush
  .else
    OCall xsi.SelectItemFont, hDC, hSource, dIndex
    invoke SetBkMode, hDC, TRANSPARENT
    OCall [xsi].pTheme::NeoTheme.GetColor, dClrText
    invoke SetTextColor, hDC, eax
    mov xax, [xbx].DRAWITEMSTRUCT.itemData
    mov ecx, dState
    and ecx, MF_CHECKED
    mov dMark, ecx
    mov xax, [xax].NEO_PMENU_ITEM.hBitmap
    .if xax != 0
      OCall xsi.DrawImage, xbx, xax, dMark
    .elseif dState & MF_CHECKED
      OCall [xsi].pTheme::NeoTheme.GetColor, dClrText
      mov ecx, NEO_PMARK_CHECK
      .if dState & MFT_RADIOCHECK
        mov ecx, NEO_PMARK_RADIO
      .endif
      mov dClrText, eax
      mov dMark, ecx
      OCall xsi.DrawMark, xbx, dMark, dClrText, dBack
    .endif
    mov pShortCut, $OCall(xsi.GetText, hSource, dIndex)
    OCall xsi.GetLeft
    add Rct.left, eax
    mov dFlags, DT_SINGLELINE or DT_VCENTER
    .if edi & ODS_NOACCEL
      or dFlags, DT_HIDEPREFIX
    .endif
    invoke DrawText, hDC, addr [xsi].cText, -1, addr Rct, dFlags
    .if pShortCut != NULL
      invoke DpiScale, NEO_PMENU_RIGHT, [xsi].dDpi
      sub Rct.right, eax
      invoke DrawText, hDC, pShortCut, -1, addr Rct, DT_SINGLELINE or DT_VCENTER or DT_RIGHT
    .endif
  .endif
  invoke RestoreDC, hDC, dPrevDC
  .if hSubMenu != 0
    OCall [xsi].pTheme::NeoTheme.GetColor, dClrText
    mov dClrText, eax
    OCall xsi.DrawMark, xbx, NEO_PMARK_ARROW, dClrText, dBack
    invoke ExcludeClipRect, hDC, [xbx].DRAWITEMSTRUCT.rcItem.left, [xbx].DRAWITEMSTRUCT.rcItem.top, \
                            [xbx].DRAWITEMSTRUCT.rcItem.right, [xbx].DRAWITEMSTRUCT.rcItem.bottom
  .endif                                                ;Windows can't paint its own arrow now
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPopupMenu.OnMeasure
; Purpose:    Return the size of an item.
; Arguments:  Arg1: -> MEASUREITEMSTRUCT.
; Return:     Nothing.

Method NeoPopupMenu.OnMeasure, uses xbx xdi xsi, lParam:LPARAM
  local Rct:RECT, hDC:HDC, hPrevFont:HFONT, dIndex:DWORD, pShortCut:PSTRING, hSource:HMENU

  SetObject xsi
  mov xbx, lParam
  mov xax, [xbx].MEASUREITEMSTRUCT.itemData
  m2m dIndex, [xax].NEO_PMENU_ITEM.dIndex, ecx
  m2m hSource, [xax].NEO_PMENU_ITEM.hSource, xcx
  invoke GetSubMenu, hSource, dIndex
  .if xax == 0
    invoke GetMenuState, hSource, dIndex, MF_BYPOSITION
  .else
    xor eax, eax
  .endif
  .if eax & MF_SEPARATOR
    m2z [xbx].MEASUREITEMSTRUCT.itemWidth
    invoke DpiScale, NEO_PMENU_SEPARATOR, [xsi].dDpi
    mov [xbx].MEASUREITEMSTRUCT.itemHeight, eax
  .else
    mov pShortCut, $OCall(xsi.GetText, hSource, dIndex)
    mov hDC, $invoke(GetDC, [xsi].hWnd)
    mov hPrevFont, $OCall(xsi.SelectItemFont, hDC, hSource, dIndex)
    invoke MemZero, addr Rct, sizeof(RECT)
    invoke DrawText, hDC, addr [xsi].cText, -1, addr Rct, DT_CALCRECT or DT_SINGLELINE
    mov edi, Rct.right
    .if pShortCut != NULL
      invoke DrawText, hDC, pShortCut, -1, addr Rct, DT_CALCRECT or DT_SINGLELINE
      add edi, Rct.right
      invoke DpiScale, NEO_PMENU_GAP, [xsi].dDpi
      add edi, eax
    .endif
    invoke SelectObject, hDC, hPrevFont
    invoke ReleaseDC, [xsi].hWnd, hDC
    OCall xsi.GetLeft
    add edi, eax
    invoke DpiScale, NEO_PMENU_RIGHT, [xsi].dDpi
    lea eax, [eax + edi - NEO_PMENU_WINDOWS]
    mov [xbx].MEASUREITEMSTRUCT.itemWidth, eax
    mov ecx, NEO_PMENU_HEIGHT
    mov xax, [xsi].pTheme
    .ifBitSet [xax].$Obj(NeoTheme).dState, NTS_TOUCH
      add ecx, NEO_PMENU_TOUCH
    .endif
    invoke DpiScale, ecx, [xsi].dDpi
    mov edi, eax
    .if [xsi].dImageHeight != 0
      invoke DpiScale, NEO_PMENU_IMAGE, [xsi].dDpi
      add eax, [xsi].dImageHeight
      uMax edi, eax, edi
    .endif
    mov [xbx].MEASUREITEMSTRUCT.itemHeight, edi
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPopupMenu.OnMenuChar
; Purpose:    Find the item of an access key. Windows can't do it, it doesn't know the texts.
; Arguments:  Arg1: Character.
;             Arg2: Menu HANDLE of the copy.
; Return:     eax = MNC_xxx and index.

Method NeoPopupMenu.OnMenuChar, uses xbx xdi xsi, dChar:DWORD, hPopup:HMENU
  local ItemInfo:MENUITEMINFO, hSource:HMENU

  SetObject xsi
  invoke MemZero, addr ItemInfo, sizeof(MENUITEMINFO)
  mov ItemInfo.cbSize, sizeof(MENUITEMINFO)
  mov ItemInfo.fMask, MIIM_DATA
  invoke GetMenuItemInfo, hPopup, 0, TRUE, addr ItemInfo
  mov xax, ItemInfo.dwItemData
  .if xax == NULL
    ExitMethod
  .endif
  m2m hSource, [xax].NEO_PMENU_ITEM.hSource, xcx
  mov eax, dChar
  invoke CharUpper, xax                                 ;A character, not a POINTER
  mov edi, eax
  mov ebx, $32($invoke(GetMenuItemCount, hSource))
  .while ebx != 0
    dec ebx
    OCall xsi.GetText, hSource, ebx
    lea xcx, [xsi].cText
    .while CHR ptr [xcx] != 0
      .if CHR ptr [xcx] == "&"
        movzx eax, CHR ptr [xcx + sizeof(CHR)]
        invoke CharUpper, xax
        .if eax == edi
          mov eax, ebx
          or eax, MNC_EXECUTE shl 16
          ExitMethod
        .endif
        .break
      .endif
      add xcx, sizeof(CHR)
    .endw
  .endw
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPopupMenu.SelectItemFont
; Purpose:    Select the font of an item, bold for the default item.
; Arguments:  Arg1: Device context HANDLE.
;             Arg2: Menu HANDLE of the caller.
;             Arg3: Index.
; Return:     xax = Previous font.

Method NeoPopupMenu.SelectItemFont, uses xbx xsi, hDC:HDC, hSource:HMENU, dIndex:DWORD
  local LogFnt:LOGFONT

  SetObject xsi
  mov edx, [xsi].dDpi
  mov xbx, $OCall([xsi].pTheme::NeoTheme.GetFont, edx)
  invoke GetMenuDefaultItem, hSource, TRUE, GMDI_USEDISABLED
  .if eax == dIndex
    .if [xsi].hBoldFont == 0
      invoke GetObject, xbx, sizeof(LOGFONT), addr LogFnt
      mov LogFnt.lfWeight, FW_BOLD
      mov [xsi].hBoldFont, $invoke(CreateFontIndirect, addr LogFnt)
    .endif
    .if [xsi].hBoldFont != 0
      mov xbx, [xsi].hBoldFont
    .endif
  .endif
  invoke SelectObject, hDC, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPopupMenu.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoPopupMenu.Startup
  local WC:WNDCLASSEX

  invoke MemZero, addr WC, sizeof(WNDCLASSEX)
  mov WC.cbSize, sizeof(WNDCLASSEX)
  mov xax, $MethodAddr(NeoPopupMenu.WndProc)
  mov WC.lpfnWndProc, xax
  m2m WC.hInstance, hInstance, xax
  c2m WC.lpszClassName, offset szNeoPopupMenuClass, xax
  invoke RegisterClassEx, addr WC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPopupMenu.Track
; Purpose:    Show the menu and wait for a choice. pSelf is the window HANDLE that owns the menu.
; Arguments:  Arg1: -> NeoTheme.
;             Arg2: Menu HANDLE.
;             Arg3: X position on the screen.
;             Arg4: Y position on the screen.
; Return:     eax = ID of the item, 0 = canceled.

Method NeoPopupMenu.Track, uses xdi, pMenuTheme:$ObjPtr(NeoTheme), hMenu:HMENU, sdX:SDWORD, sdY:SDWORD
  local Menu:$Obj(NeoPopupMenu), hPopup:HMENU, dResult:DWORD

  New Menu::NeoPopupMenu
  OCall Menu::NeoPopupMenu.Init, NULL, HWND ptr pSelf
  m2m Menu.pTheme, pMenuTheme, xax
  OCall pMenuTheme::NeoTheme.GetColor, NTC_FACE
  mov xdi, $invoke(CreateSolidBrush, eax)
  mov hPopup, $OCall(Menu::NeoPopupMenu.Build, hMenu, xdi)
  mov dResult, $32($invoke(TrackPopupMenuEx, hPopup, TPM_RETURNCMD or TPM_RIGHTBUTTON, sdX, sdY, \
                                             Menu.hWnd, NULL))
  invoke DestroyMenu, hPopup                            ;The submenus too
  invoke DeleteObject, xdi
  OCall Menu::NeoPopupMenu.Done
  mov eax, dResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPopupMenu.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoPopupMenu.WndProc, uses xbx, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  mov xbx, $invoke(GetWindowLongPtr, HWND ptr pSelf, GWLP_USERDATA)
  .if xbx != NULL
    .if uMsg == WM_MEASUREITEM
      OCall xbx::NeoPopupMenu.OnMeasure, lParam
      mov eax, TRUE
      ExitMethod
    .elseif uMsg == WM_DRAWITEM
      OCall xbx::NeoPopupMenu.OnDraw, lParam
      mov eax, TRUE
      ExitMethod
    .elseif uMsg == WM_MENUCHAR
      movzx eax, wParam.DOUBLEWORD.LoWrd
      OCall xbx::NeoPopupMenu.OnMenuChar, eax, lParam
      ExitMethod
    .endif
  .endif
  invoke DefWindowProc, HWND ptr pSelf, uMsg, wParam, lParam
MethodEnd


endif
