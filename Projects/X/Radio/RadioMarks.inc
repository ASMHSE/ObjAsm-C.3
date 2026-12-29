; ==================================================================================================
; Title:      RadioMarks.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    Check boxes of Radio in the size of the display scaling.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             - The controls of Windows open their theme data once, for the scaling they start with.
;               They don't open it again when the window comes to a monitor with an other scaling,
;               and the box keeps its old size. MarksReset lets the controls open it again
;               (arrows, sliders).
;             - The check boxes are drawn here with the theme data for the DPI of the window. So
;               their size doesn't depend on the moment the control has opened its own data.
;             - Without visual styles (high contrast, old Windows) the controls draw themselves.
; ==================================================================================================


BP_RADIO_         equ   2                               ;Parts of the class "Button"
BP_CHECKBOX_      equ   3
CBS_NORMAL        equ   1                               ;+1 hot, +2 pressed, +3 disabled; +4 if checked

.data
pOpenThemeForDpi  POINTER   0                           ;Windows 10 version 1703 and later
dMarksReady       DWORD     FALSE

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  MarksOpen
; Purpose:    Open the theme data of the check boxes for the DPI of a window.
; Arguments:  Arg1: Window HANDLE.
; Return:     xax = theme HANDLE or NULL. Close it with CloseThemeData.

MarksOpen proc uses xbx hWnd:HWND
  .if dMarksReady == FALSE
    mov dMarksReady, TRUE
    mov xbx, $invoke(GetModuleHandle, $OfsCStr("uxtheme.dll"))
    .if xax != 0
      mov pOpenThemeForDpi, $invoke(GetProcAddress, xbx, $OfsCStrA("OpenThemeDataForDpi"))
    .endif
  .endif
  .if pOpenThemeForDpi == NULL
    xor eax, eax
  .else
    mov ebx, $32($invoke(DpiGetForWindow, hWnd))
    .if dTouchDpi != 0                                  ;Twice as large in the touch mode
      mov ebx, dTouchDpi
      add ebx, ebx
    .endif
    if TARGET_BITNESS eq 64
      mov rcx, hWnd
      lea rdx, szMarksClass
      mov r8d, ebx
      sub rsp, 32
      call pOpenThemeForDpi
      add rsp, 32
    else
      push ebx
      push offset szMarksClass
      push hWnd
      call pOpenThemeForDpi
    endif
  .endif
  ret
MarksOpen endp

.const
CStrW szMarksClass, "Button"

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  MarksCustomDraw
; Purpose:    Draw a check box. Call it for each WM_NOTIFY.
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: -> NMHDR.
; Return:     eax = TRUE if drawn. Then DWLP_MSGRESULT is set and the dialog must return TRUE.

MarksCustomDraw proc uses xbx xdi xsi hDlg:HWND, pNotify:POINTER
  local Rct:RECT, Box:RECT, TxtRct:RECT, BoxSize:SIZE_, TxtSize:SIZE_, hTheme:HANDLE, dState:DWORD
  local dFormat:DWORD, dUI:DWORD, hPrvFont:HANDLE, dPart:DWORD, cText[128]:CHR

  mov xbx, pNotify
  .if [xbx].NMHDR.code != NM_CUSTOMDRAW || [xbx].NMCUSTOMDRAW.dwDrawStage != CDDS_PREPAINT
    xor eax, eax
    ret
  .endif
  invoke GetClassName, [xbx].NMHDR.hwndFrom, addr cText, lengthof(cText)
  invoke lstrcmpi, addr cText, $OfsCStr("Button")
  .if eax != 0
    xor eax, eax
    ret
  .endif
  invoke GetWindowLong, [xbx].NMHDR.hwndFrom, GWL_STYLE
  and eax, BS_TYPEMASK
  mov dPart, BP_CHECKBOX_
  .if eax == BS_AUTORADIOBUTTON && dTouchDpi != 0
    mov dPart, BP_RADIO_                                ;The states have the same numbers
  .elseif eax != BS_AUTOCHECKBOX
    xor eax, eax
    ret
  .endif
  mov hTheme, $invoke(MarksOpen, [xbx].NMHDR.hwndFrom)
  .if xax == 0
    ret
  .endif

  ;State
  mov edi, [xbx].NMCUSTOMDRAW.uItemState
  mov esi, CBS_NORMAL
  .if edi & CDIS_DISABLED
    add esi, 3
  .elseif edi & CDIS_SELECTED
    add esi, 2
  .elseif edi & CDIS_HOT
    add esi, 1
  .endif
  invoke SendMessage, [xbx].NMHDR.hwndFrom, BM_GETCHECK, 0, 0
  .if eax == BST_CHECKED
    add esi, 4
  .endif
  mov dState, esi

  ;Box, in the middle of the height
  invoke GetClientRect, [xbx].NMHDR.hwndFrom, addr Rct
  invoke DrawThemeParentBackground, [xbx].NMHDR.hwndFrom, [xbx].NMCUSTOMDRAW.hdc, addr Rct
  invoke GetThemePartSize, hTheme, [xbx].NMCUSTOMDRAW.hdc, dPart, dState, NULL, TS_DRAW, addr BoxSize
  mov eax, Rct.bottom
  sub eax, BoxSize.cy
  sar eax, 1
  mov Box.top, eax
  add eax, BoxSize.cy
  mov Box.bottom, eax
  mov Box.left, 0
  m2m Box.right, BoxSize.cx_, eax
  invoke DrawThemeBackground, hTheme, [xbx].NMCUSTOMDRAW.hdc, dPart, dState, addr Box, NULL

  ;Text, half a digit beside the box
  invoke SendMessage, [xbx].NMHDR.hwndFrom, WM_GETFONT, 0, 0
  mov xdi, xax
  mov hPrvFont, $invoke(SelectObject, [xbx].NMCUSTOMDRAW.hdc, xdi)
  invoke GetTextExtentPoint32, [xbx].NMCUSTOMDRAW.hdc, $OfsCStr("0"), 1, addr TxtSize
  mov eax, TxtSize.cx_
  shr eax, 1
  add eax, BoxSize.cx_
  mov TxtRct.left, eax
  .if dTouchDpi != 0
    invoke TouchPix, 4
    add TxtRct.left, eax
  .endif
  m2m TxtRct.right, Rct.right, eax
  invoke GetWindowText, [xbx].NMHDR.hwndFrom, addr cText, lengthof(cText)
  mov dUI, $32($invoke(SendMessage, [xbx].NMHDR.hwndFrom, WM_QUERYUISTATE, 0, 0))
  mov dFormat, DT_SINGLELINE or DT_LEFT
  .if dUI & UISF_HIDEACCEL
    or dFormat, DT_HIDEPREFIX
  .endif
  mov TxtRct.top, 0
  mov TxtRct.bottom, 0
  invoke DrawText, [xbx].NMCUSTOMDRAW.hdc, addr cText, -1, addr TxtRct, DT_SINGLELINE or DT_CALCRECT
  mov eax, Rct.bottom
  sub eax, TxtRct.bottom
  sar eax, 1
  mov TxtRct.top, eax
  add TxtRct.bottom, eax
  mov eax, Rct.right
  .if SDWORD ptr eax < TxtRct.right
    mov TxtRct.right, eax
  .endif
  invoke SetBkMode, [xbx].NMCUSTOMDRAW.hdc, TRANSPARENT
  .if [xbx].NMCUSTOMDRAW.uItemState & CDIS_DISABLED
    invoke GetSysColor, COLOR_GRAYTEXT
  .else
    invoke GetSysColor, COLOR_BTNTEXT
  .endif
  mov edi, eax
  invoke SetTextColor, [xbx].NMCUSTOMDRAW.hdc, edi
  invoke DrawText, [xbx].NMCUSTOMDRAW.hdc, addr cText, -1, addr TxtRct, dFormat
  .if ([xbx].NMCUSTOMDRAW.uItemState & CDIS_FOCUS) && !(dUI & UISF_HIDEFOCUS)
    invoke InflateRect, addr TxtRct, 1, 1
    invoke SetTextColor, [xbx].NMCUSTOMDRAW.hdc, 0
    invoke GetSysColor, COLOR_BTNFACE                   ;The rectangle is an XOR pattern
    mov edi, eax
    invoke SetBkColor, [xbx].NMCUSTOMDRAW.hdc, edi
    invoke DrawFocusRect, [xbx].NMCUSTOMDRAW.hdc, addr TxtRct
  .endif
  invoke SelectObject, [xbx].NMCUSTOMDRAW.hdc, hPrvFont
  invoke CloseThemeData, hTheme
  invoke SetWindowLongPtr, hDlg, DWLP_MSGRESULT, CDRF_SKIPDEFAULT
  mov eax, TRUE
  ret
MarksCustomDraw endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MarksReset
; Purpose:    The DPI has changed: all controls of a dialog must open their theme data again.
; Arguments:  Arg1: Dialog HANDLE.
; Return:     Nothing.

MarksReset proc uses xbx hDlg:HWND
  mov xbx, $invoke(GetWindow, hDlg, GW_CHILD)
  .while xbx != 0
    invoke SendMessage, xbx, WM_THEMECHANGED, 0, 0
    mov xbx, $invoke(GetWindow, xbx, GW_HWNDNEXT)
  .endw
  ret
MarksReset endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MarksSetList
; Purpose:    Give a ListView check boxes for the DPI of its window. Call it after setting
;             LVS_EX_CHECKBOXES and after each change of the DPI.
; Arguments:  Arg1: ListView HANDLE.
; Return:     Nothing. Without visual styles the boxes of the ListView stay.

MarksSetList proc uses xbx xdi xsi hList:HWND
  local hTheme:HANDLE, hDC:HDC, hBmp:HANDLE, hPrvBmp:HANDLE, hImages:HANDLE, pBits:POINTER, BoxSize:SIZE_
  local Rct:RECT, Info:BITMAPINFO, dGap:DWORD, dCell:DWORD, dAlpha:DWORD, dEnd:DWORD

  mov hTheme, $invoke(MarksOpen, hList)
  .if xax == 0
    ret
  .endif
  invoke GetThemePartSize, hTheme, 0, BP_CHECKBOX_, CBS_NORMAL, NULL, TS_DRAW, addr BoxSize
  mov ebx, $32($invoke(DpiGetForWindow, hList))
  mov dGap, $32($invoke(MulDiv, 3, ebx, 96))
  .if dTouchDpi != 0                                    ;Space at both sides, the tap counts there
    mov dGap, $32($invoke(TouchPix, 10))
  .endif
  add eax, BoxSize.cx_
  mov dEnd, eax
  .if dTouchDpi != 0
    add eax, dGap
  .endif
  mov dCell, eax
  mov hImages, $invoke(ImageList_Create, dCell, BoxSize.cy, ILC_COLOR32, 2, 0)
  mov hDC, $invoke(CreateCompatibleDC, 0)
  lea xdi, Info
  mov ecx, sizeof(Info)/4
  xor eax, eax
  rep stosd
  mov Info.bmiHeader.biSize, sizeof(BITMAPINFOHEADER)
  mov eax, dCell
  shl eax, 1
  mov Info.bmiHeader.biWidth, eax
  m2m Info.bmiHeader.biHeight, BoxSize.cy, eax
  mov Info.bmiHeader.biPlanes, 1
  mov Info.bmiHeader.biBitCount, 32
  mov hBmp, $invoke(CreateDIBSection, hDC, addr Info, DIB_RGB_COLORS, addr pBits, 0, 0)
  .if xax != 0 && hImages != 0
    mov hPrvBmp, $invoke(SelectObject, hDC, hBmp)
    xor ebx, ebx
    .while ebx < 2                                      ;Not checked, checked
      mov eax, ebx
      mul dCell
      add eax, dGap
      mov Rct.left, eax
      add eax, BoxSize.cx_
      mov Rct.right, eax
      mov Rct.top, 0
      m2m Rct.bottom, BoxSize.cy, eax
      mov ecx, CBS_NORMAL
      .if ebx != 0
        add ecx, 4
      .endif
      mov edi, ecx
      invoke DrawThemeBackground, hTheme, hDC, BP_CHECKBOX_, edi, addr Rct, NULL
      inc ebx
    .endw
    invoke GdiFlush
    ;The theme may have drawn opaque boxes without alpha values
    mov eax, dCell
    mul BoxSize.cy
    shl eax, 1
    mov esi, eax                                        ;Pixels
    mov xdi, pBits
    mov ecx, esi
    xor eax, eax
    .while ecx != 0
      or eax, [xdi]
      add xdi, 4
      dec ecx
    .endw
    and eax, 0FF000000h
    mov dAlpha, eax
    .if eax == 0
      mov xdi, pBits
      xor ebx, ebx
      .while ebx < esi
        mov eax, ebx
        xor edx, edx
        div dCell
        .if edx >= dGap && edx < dEnd                   ;Not the gap
          or DWORD ptr [xdi], 0FF000000h
        .endif
        add xdi, 4
        inc ebx
      .endw
    .endif
    invoke SelectObject, hDC, hPrvBmp
    invoke ImageList_Add, hImages, hBmp, 0
    invoke SendMessage, hList, LVM_SETIMAGELIST, LVSIL_STATE, hImages
    .if xax != 0 && xax != hImages
      mov xcx, xax
      invoke ImageList_Destroy, xcx
    .endif
    m2z hImages
  .endif
  .if hImages != 0
    invoke ImageList_Destroy, hImages
  .endif
  .if hBmp != 0
    invoke DeleteObject, hBmp
  .endif
  invoke DeleteDC, hDC
  invoke CloseThemeData, hTheme
  ret
MarksSetList endp
