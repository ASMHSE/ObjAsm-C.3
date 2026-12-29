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


;Buttons beside the slider, see SoundDraw
SD_SOUND          equ   0
SD_MUTED          equ   1
SD_MINUS          equ   2
SD_PLUS           equ   4
SD_DIM            equ   8                               ;Cannot be used now
SD_CLR_DIM        equ   $RGB(164,176,188)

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
; Procedure:  SoundDraw
; Purpose:    Draw a button beside the slider in the colors of the column titles.
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: -> NMCUSTOMDRAW.
;             Arg3: SD_xxx.
; Return:     eax = TRUE if drawn, the result is in DWLP_MSGRESULT.
; Note:       Without visual styles there is no NM_CUSTOMDRAW. Then Windows draws the button with its text.

SoundDraw proc uses xbx xdi xsi hDlg:HWND, pNotify:POINTER, dKind:DWORD
  local Rct:RECT, Bar:RECT, dThick:DWORD, hIcon:HICON, dIcon:DWORD, dPosX:DWORD, dPosY:DWORD, pID:POINTER
  local dIconCx:DWORD, dBarCx:DWORD

  mov xbx, pNotify
  .if [xbx].NMCUSTOMDRAW.dwDrawStage != CDDS_PREPAINT
    xor eax, eax
    ret
  .endif
  invoke GetClientRect, [xbx].NMHDR.hwndFrom, addr Rct
  mov eax, RH_CLR_BACK
  mov ecx, [xbx].NMCUSTOMDRAW.uItemState
  .if dKind & SD_DIM
  .elseif ecx & CDIS_SELECTED
    mov eax, RH_CLR_DOWN
  .elseif ecx & CDIS_HOT
    mov eax, RH_CLR_HOT
  .endif
  mov esi, eax
  invoke SetDCBrushColor, [xbx].NMCUSTOMDRAW.hdc, esi
  mov xdi, $invoke(GetStockObject, DC_BRUSH)
  invoke FillRect, [xbx].NMCUSTOMDRAW.hdc, addr Rct, xdi
  mov eax, RH_CLR_LINE
  .if dTouchDpi != 0
    mov eax, $RGB(133,147,161)
  .endif
  invoke SetDCBrushColor, [xbx].NMCUSTOMDRAW.hdc, eax
  invoke FrameRect, [xbx].NMCUSTOMDRAW.hdc, addr Rct, xdi

  mov esi, $32($invoke(DpiGetForWindow, hDlg))
  mov dIconCx, RXM_ICON_SIZE
  mov dBarCx, 10
  mov dThick, 2
  .if dTouchDpi != 0                                    ;Larger in the touch mode
    mov esi, dTouchDpi
    mov dIconCx, 24
    mov dBarCx, 20
    mov dThick, 3
  .endif
  .if dKind == SD_SOUND || dKind == SD_MUTED
    mov dIcon, IDI_MENU + RXI_SOUND
    .if dKind == SD_MUTED
      mov dIcon, IDI_MENU + RXI_MUTE
    .endif
    mov esi, $32($invoke(MulDiv, dIconCx, esi, 96))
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
  .else                                                 ;Minus or plus
    mov dThick, $32($invoke(MulDiv, dThick, esi, 96))
    mov esi, $32($invoke(MulDiv, dBarCx, esi, 96))          ;esi = length of the bars
    mov eax, esi
    xor eax, dThick
    and eax, 1
    sub esi, eax                                        ;Both even or odd, otherwise the plus is not even
    mov eax, RH_CLR_TEXT
    .if dKind & SD_DIM
      mov eax, SD_CLR_DIM
    .endif
    invoke SetDCBrushColor, [xbx].NMCUSTOMDRAW.hdc, eax
    mov eax, Rct.right
    sub eax, esi
    sar eax, 1
    mov Bar.left, eax
    add eax, esi
    mov Bar.right, eax
    mov eax, Rct.bottom
    sub eax, dThick
    sar eax, 1
    mov Bar.top, eax
    add eax, dThick
    mov Bar.bottom, eax
    invoke FillRect, [xbx].NMCUSTOMDRAW.hdc, addr Bar, xdi
    .if dKind & SD_PLUS
      mov eax, esi
      sub eax, dThick
      sar eax, 1
      add Bar.left, eax
      sub Bar.right, eax
      sub Bar.top, eax
      add Bar.bottom, eax
      invoke FillRect, [xbx].NMCUSTOMDRAW.hdc, addr Bar, xdi
    .endif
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
SoundDraw endp
