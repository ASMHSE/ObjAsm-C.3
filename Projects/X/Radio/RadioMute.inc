; ==================================================================================================
; Title:      RadioMute.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm Radio, application object: mute.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             - Application.dMute is the state of Radio. The button beside the slider, the one of the
;               compact view, the menu, Ctrl+M and the text "Muted" all show it.
;             - Muted, the station plays on, so the sound is back at once. The volume and Radio.ini do not
;               change.
;             - PC: all selected devices are silent, see RadioOutput.ApplyVolume.
;             - TV: the device itself is muted while Radio plays on it, see CaMute in RadioCastNet.inc. If
;               somebody mutes it with a phone, Radio shows that. The state goes along when the user
;               changes between PC and TV, so no output starts with sound while Radio is muted.
; ==================================================================================================


.code
; --------------------------------------------------------------------------------------------------
; Method:     Application.SetMute
; Purpose:    Switch the sound off or on.
; Arguments:  Arg1: TRUE = muted.
; Return:     Nothing.

Method Application.SetMute, uses xsi, dOn:DWORD
  SetObject xsi
  OCall [xsi].Cast::RadioCast.SetMute, dOn
  OCall xsi.MuteNews
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.MuteNews
; Purpose:    Show the state of RadioCast and use it for the PC, too.
; Arguments:  None.
; Return:     Nothing.

Method Application.MuteNews, uses xbx xsi
  SetObject xsi
  mov eax, [xsi].Cast.dMute
  .if eax != [xsi].dMute
    mov [xsi].dMute, eax
    OCall [xsi].Player::RadioPlayer.SetMute, eax
    .if [xsi].dClosing == FALSE
      OCall [xsi].Display::RadioDisplay.SetMute, [xsi].dMute
      lea xbx, $OfsCStr("Mute")                         ;For screen readers
      .if [xsi].dMute != FALSE
        lea xbx, $OfsCStr("Unmute")
      .endif
      invoke AppTrStr, xbx
      invoke SetDlgItemText, [xsi].hWnd, IDC_BTN_MUTE, xax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  MuteDraw
; Purpose:    Draw the button beside the slider in the colors of the column titles.
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: -> NMCUSTOMDRAW.
;             Arg3: TRUE = muted.
; Return:     eax = TRUE if drawn, the result is in DWLP_MSGRESULT.
; Note:       Without visual styles there is no NM_CUSTOMDRAW. Then Windows draws the button with its text.

MuteDraw proc uses xbx xdi xsi hDlg:HWND, pNotify:POINTER, dMute:DWORD
  local Rct:RECT, hIcon:HICON, dIcon:DWORD, dPosX:DWORD, dPosY:DWORD, pID:POINTER

  mov xbx, pNotify
  .if [xbx].NMCUSTOMDRAW.dwDrawStage != CDDS_PREPAINT
    xor eax, eax
    ret
  .endif
  invoke GetClientRect, [xbx].NMHDR.hwndFrom, addr Rct
  mov eax, RH_CLR_BACK
  mov ecx, [xbx].NMCUSTOMDRAW.uItemState
  .if ecx & CDIS_SELECTED
    mov eax, RH_CLR_DOWN
  .elseif ecx & CDIS_HOT
    mov eax, RH_CLR_HOT
  .endif
  mov esi, eax
  invoke SetDCBrushColor, [xbx].NMCUSTOMDRAW.hdc, esi
  mov xdi, $invoke(GetStockObject, DC_BRUSH)
  invoke FillRect, [xbx].NMCUSTOMDRAW.hdc, addr Rct, xdi
  invoke SetDCBrushColor, [xbx].NMCUSTOMDRAW.hdc, RH_CLR_LINE
  invoke FrameRect, [xbx].NMCUSTOMDRAW.hdc, addr Rct, xdi

  mov dIcon, IDI_MENU + RXI_SOUND
  .if dMute != FALSE
    mov dIcon, IDI_MENU + RXI_MUTE
  .endif
  mov esi, $32($invoke(DpiGetForWindow, hDlg))
  mov esi, $32($invoke(MulDiv, RXM_ICON_SIZE, esi, 96))
  mov hIcon, 0
  mov eax, dIcon
  mov pID, xax
  invoke LoadIconWithScaleDown, hInstance, pID, esi, esi, addr hIcon
  .if hIcon != 0
    mov eax, Rct.right
    sub eax, esi
    sar eax, 1
    mov dPosX, eax
    mov eax, Rct.bottom
    sub eax, esi
    sar eax, 1
    mov dPosY, eax
    invoke DrawIconEx, [xbx].NMCUSTOMDRAW.hdc, dPosX, dPosY, hIcon, esi, esi, 0, 0, DI_NORMAL
    invoke DestroyIcon, hIcon
  .endif

  invoke SendMessage, [xbx].NMHDR.hwndFrom, WM_QUERYUISTATE, 0, 0
  .if ([xbx].NMCUSTOMDRAW.uItemState & CDIS_FOCUS) && !(eax & UISF_HIDEFOCUS)
    invoke InflateRect, addr Rct, -2, -2
    invoke SetTextColor, [xbx].NMCUSTOMDRAW.hdc, 0      ;The rectangle is an XOR pattern
    invoke SetBkColor, [xbx].NMCUSTOMDRAW.hdc, $RGB(255,255,255)
    invoke DrawFocusRect, [xbx].NMCUSTOMDRAW.hdc, addr Rct
  .endif
  invoke SetWindowLongPtr, hDlg, DWLP_MSGRESULT, CDRF_SKIPDEFAULT
  mov eax, TRUE
  ret
MuteDraw endp
