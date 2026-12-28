; ==================================================================================================
; Title:      NeoAbout.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoAbout objects: About dialog of a NeoUX application.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Object:     NeoAbout
; Purpose:    Show the icon and a text of the application.
; Notes:      - Same Init arguments as DialogAbout. No dialog resource is needed.
;             - The size follows the text. Lines are separated with CR LF.

Object NeoAbout, NeoAboutID, NeoDialog
  RedefineMethod    Done
  RedefineMethod    GetIdealSize,   PPOINT
  RedefineMethod    Init,           POINTER, HWND, HICON, PSTRING
  RedefineMethod    Layout
  RedefineMethod    Paint,          PRECT

  DefineVariable    hIcon,          HICON,      0
  DefineVariable    pText,          PSTRING,    NULL
  Embed             BtnOK,          NeoButton
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NEO_ABOUT_MARGIN      equ   20                          ;Sizes at 96 DPI
NEO_ABOUT_ICON        equ   48
NEO_ABOUT_BUTTON      equ   96                          ;Smallest width of the button
NEO_ABOUT_FORMAT      equ   DT_LEFT or DT_NOPREFIX

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoAbout.Done
; Purpose:    Finalize the NeoAbout object.
; Arguments:  None.
; Return:     Nothing.

Method NeoAbout.Done, uses xsi
  SetObject xsi
  OCall [xsi].BtnOK::NeoButton.Done
  invoke StrDispose, [xsi].pText
  m2z [xsi].pText
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAbout.GetIdealSize
; Purpose:    Return the size of the content.
; Arguments:  Arg1: -> POINT that receives width and height in pixels.
; Return:     Nothing.

Method NeoAbout.GetIdealSize, uses xbx xdi xsi, pSize:PPOINT
  local hDC:HDC, hPrevFont:HFONT, Rct:RECT, BtnSize:POINT

  SetObject xsi
  mov xbx, pSize
  invoke MemZero, addr Rct, sizeof(RECT)
  mov hDC, $invoke(GetDC, [xsi].hWnd)
  OCall [xsi].pTheme::NeoTheme.GetFont, [xsi].dDpi
  mov hPrevFont, $invoke(SelectObject, hDC, xax)
  invoke DrawText, hDC, [xsi].pText, -1, addr Rct, NEO_ABOUT_FORMAT or DT_CALCRECT
  invoke SelectObject, hDC, hPrevFont
  invoke ReleaseDC, [xsi].hWnd, hDC

  ;Width: margin, icon, margin, text, margin
  OCall xsi.Scale, NEO_ABOUT_MARGIN
  mov edi, eax                                          ;edi = margin
  OCall xsi.Scale, NEO_ABOUT_ICON
  sMax Rct.bottom, eax, ecx
  mov Rct.bottom, ecx
  add eax, Rct.right
  lea ecx, [2*edi + edi]
  add eax, ecx
  mov [xbx].POINT.x, eax

  ;Height: margin, text, margin, button, margin
  OCall [xsi].BtnOK::NeoButton.GetIdealSize, addr BtnSize
  mov eax, Rct.bottom
  add eax, BtnSize.y
  lea ecx, [2*edi + edi]
  add eax, ecx
  mov [xbx].POINT.y, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAbout.Init
; Purpose:    Initialize the About dialog.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Parent window HANDLE.
;             Arg3: Icon HANDLE. It belongs to the caller.
;             Arg4: -> Text. The object keeps a copy.
; Return:     Nothing.

Method NeoAbout.Init, uses xsi, pOwner:POINTER, hParentWnd:HWND, hAppIcon:HICON, pAboutText:PSTRING
  local Def:DEF_NEOCONTROL

  SetObject xsi
  m2m [xsi].hIcon, hAppIcon, xax
  mov [xsi].pText, $invoke(StrNew, pAboutText)
  ACall xsi.Init, pOwner, hParentWnd, $OfsCStr("About")

  invoke MemZero, addr Def, sizeof(DEF_NEOCONTROL)
  mov Def.dStyle, WS_TABSTOP or BS_DEFPUSHBUTTON
  mov Def.xCtlID, IDOK
  c2m Def.pTitle, $OfsCStr("&OK"), xax
  OCall [xsi].BtnOK::NeoButton.Init, xsi, [xsi].hWnd, addr Def
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAbout.Layout
; Purpose:    Move the button to the right bottom corner.
; Arguments:  None.
; Return:     Nothing.

Method NeoAbout.Layout, uses xbx xdi xsi
  local Rct:RECT, BtnSize:POINT

  SetObject xsi
  .if [xsi].BtnOK.hWnd != 0
    OCall xsi.GetWorkRect, addr Rct
    OCall [xsi].BtnOK::NeoButton.GetIdealSize, addr BtnSize
    OCall xsi.Scale, NEO_ABOUT_BUTTON
    sMax eax, BtnSize.x, ecx
    mov BtnSize.x, ecx
    OCall xsi.Scale, NEO_ABOUT_MARGIN
    mov ebx, Rct.right
    sub ebx, eax
    sub ebx, BtnSize.x
    mov edi, Rct.bottom
    sub edi, eax
    sub edi, BtnSize.y
    invoke SetWindowPos, [xsi].BtnOK.hWnd, NULL, ebx, edi, BtnSize.x, BtnSize.y, \
                         SWP_NOZORDER or SWP_NOACTIVATE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAbout.Paint
; Purpose:    Paint icon and text.
; Arguments:  Arg1: -> Work RECT.
; Return:     Nothing.

Method NeoAbout.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, dMargin:DWORD, dColor:COLORREF, hPrevFont:HFONT

  SetObject xsi
  mov xbx, pRect
  CloneRect Rct, RECT ptr [xbx], xax
  mov dMargin, $32($OCall(xsi.Scale, NEO_ABOUT_MARGIN))
  neg eax
  GrowRect Rct, eax
  mov edi, $32($OCall(xsi.Scale, NEO_ABOUT_ICON))
  .if [xsi].hIcon != 0
    invoke DrawIconEx, [xsi].Canvas.hDC, Rct.left, Rct.top, [xsi].hIcon, edi, edi, 0, 0, DI_NORMAL
  .endif
  add edi, dMargin
  add Rct.left, edi

  OCall xsi.GetColor, NTC_WINDOWTEXT
  mov dColor, eax
  OCall [xsi].pTheme::NeoTheme.GetFont, [xsi].dDpi
  mov hPrevFont, $invoke(SelectObject, [xsi].Canvas.hDC, xax)
  invoke SetBkMode, [xsi].Canvas.hDC, TRANSPARENT
  invoke SetTextColor, [xsi].Canvas.hDC, dColor
  invoke DrawText, [xsi].Canvas.hDC, [xsi].pText, -1, addr Rct, NEO_ABOUT_FORMAT
  invoke SelectObject, [xsi].Canvas.hDC, hPrevFont
  invoke GdiFlush                                       ;PixelCanvas accesses the bitmap directly
MethodEnd

endif
