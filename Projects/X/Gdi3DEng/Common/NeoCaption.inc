; ==================================================================================================
; Title:      NeoCaption.inc
; Author:     G. Friedrich
; Version:    1.0.0
; Purpose:    The caption of a NeoUX window follows the settings of Windows: light or dark mode and
;             the accent color. Shared by Canyon3D, Flight3D, Hover3D, Maze3D and Pinball3D.
; Notes:      Version 1.0.0, December 2026
;               - First release.
;             - Use: call NeoCaptionFollow once before the main window is created.
;             - Windows shows the accent color only on the active window and only if this is chosen
;               in the settings (Colors, "Title bars and window borders").
;             - NeoTheme follows the light and dark mode itself. The accent color is added here after
;               each Refresh of the theme, so a change is seen at once, in dialogs too.
;             - High contrast keeps the system colors.
; ==================================================================================================


NCP_HOT             equ   40                            ;Part of the text color in a button, 256 = all
NCP_PRESSED         equ   80
NCP_SELECT          equ   60                            ;Open menu
NCP_BRIGHT          equ   8*128                         ;From this brightness on the text is black

NeoCaptionRefreshProc   typedef proto :POINTER
PNeoCaptionRefreshProc  typedef ptr NeoCaptionRefreshProc

.data
align @WordSize
pNeoThemeRefresh        PNeoCaptionRefreshProc  NULL    ;-> NeoTheme.Refresh

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  NeoCaptionAccent
; Purpose:    Read the color that Windows gives to the caption of an active window.
; Arguments:  None.
; Return:     eax = COLORREF, CLR_INVALID if the captions have no accent color.

NeoCaptionAccent proc uses xbx
  local hKey:HKEY, dShow:DWORD, dColor:DWORD, dBytes:DWORD

  mov ebx, CLR_INVALID
  m2z dShow
  invoke RegOpenKeyEx, HKEY_CURRENT_USER, $OfsCStr("Software\Microsoft\Windows\DWM"), 0, \
                       KEY_QUERY_VALUE, addr hKey
  .if eax == ERROR_SUCCESS
    mov dBytes, sizeof(DWORD)
    invoke RegQueryValueEx, hKey, $OfsCStr("ColorPrevalence"), NULL, NULL, addr dShow, addr dBytes
    .if eax == ERROR_SUCCESS && dShow != FALSE
      mov dBytes, sizeof(DWORD)
      invoke RegQueryValueEx, hKey, $OfsCStr("AccentColor"), NULL, NULL, addr dColor, addr dBytes
      .if eax == ERROR_SUCCESS
        mov ebx, dColor                                 ;0AABBGGRRh
        and ebx, 00FFFFFFh
      .endif
    .endif
    invoke RegCloseKey, hKey
  .endif
  mov eax, ebx
  ret
NeoCaptionAccent endp

; --------------------------------------------------------------------------------------------------
; Method:     NeoCaption.Refresh
; Purpose:    Replacement of NeoTheme.Refresh: does the same, then sets the accent color.
; Arguments:  None.
; Return:     eax = TRUE if something has changed.

Method NeoCaption.Refresh, uses xbx xdi xsi
  local dChanged:DWORD, dText:DWORD

  SetObject xsi, NeoTheme
  invoke pNeoThemeRefresh, xsi
  mov dChanged, eax
  .ifBitClr [xsi].dState, NTS_HIGHCONTRAST
    invoke NeoCaptionAccent
    .if eax != CLR_INVALID
      mov ebx, eax

      ;Brightness = (2*R + 5*G + B)/8
      movzx ecx, bl
      add ecx, ecx
      movzx eax, bh
      lea eax, [eax + 4*eax]
      add ecx, eax
      mov eax, ebx
      shr eax, 16
      add ecx, eax
      mov dText, $RGB(255,255,255)
      .if ecx > NCP_BRIGHT
        m2z dText
      .endif

      lea xdi, [xsi].Colors
      mov [xdi + sizeof(COLORREF)*NTC_CAPTION], ebx
      mov eax, dText
      mov [xdi + sizeof(COLORREF)*NTC_CAPTION_TEXT], eax
      mov [xdi + sizeof(COLORREF)*NTC_CAPTION_HOTTEXT], eax
      mov [xdi + sizeof(COLORREF)*NTC_CAPTION_PRESTEXT], eax
      mov [xdi + sizeof(COLORREF)*NTC_CAPTION_SELTEXT], eax
      OCall xsi.MixColors, ebx, dText, NCP_HOT
      mov [xdi + sizeof(COLORREF)*NTC_CAPTION_HOT], eax
      OCall xsi.MixColors, ebx, dText, NCP_PRESSED
      mov [xdi + sizeof(COLORREF)*NTC_CAPTION_PRESSED], eax
      OCall xsi.MixColors, ebx, dText, NCP_SELECT
      mov [xdi + sizeof(COLORREF)*NTC_CAPTION_SELECT], eax
      mov [xdi + sizeof(COLORREF)*NTC_CAPTION_CHECK], eax

      ;The whole caption is colored now: no stripe
      BitClr [xsi].dState, NTS_STRIPE
      BitSet [xsi].dState, NTS_CAPTION
      OCall xsi.Repaint
      mov dChanged, TRUE
    .endif
  .endif
  mov eax, dChanged
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  NeoCaptionFollow
; Purpose:    From now on the shared theme of the application follows Windows.
; Arguments:  None.
; Return:     Nothing.

NeoCaptionFollow proc
  .if pNeoThemeRefresh == NULL
    mov xax, $MethodAddr(NeoTheme.Refresh)              ;Before Override, it reads the method table
    mov pNeoThemeRefresh, xax
    Override $ObjTmpl(NeoTheme)::NeoTheme.Refresh, NeoCaption.Refresh
  .endif
  OCall $ObjTmpl(NeoTheme)::NeoTheme.SetMode, NTM_AUTO
  ret
NeoCaptionFollow endp
