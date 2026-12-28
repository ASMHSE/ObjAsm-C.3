; ==================================================================================================
; Title:      NeoColorDialog.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoColorDialog objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


;Messages, notifications and fields: see NeoColorPanel


; --------------------------------------------------------------------------------------------------
; Object:     NeoColorDialog
; Purpose:    Implement a dialog to choose any color, like the color dialog of Windows.
; Notes:      - It has a NeoColorPanel and fields for the hexadecimal number, red, green, blue and
;             alpha.
;             - Choose does everything: it shows the dialog and changes the color if the user
;             clicks OK.
;             - The 16 saved colors belong to the caller, like the custom colors of the Windows
;             dialog. Unused ones
;               are white.
;             - The texts are English. They can be changed after Init, the control IDs are NCD_xxx.
;             - The program needs NeoLabel, NeoEdit, NeoUpDown and NeoButton.

NCD_PANEL             equ   100                         ;Control IDs
NCD_HEX               equ   101
NCD_RED               equ   102
NCD_GREEN             equ   103
NCD_BLUE              equ   104
NCD_ALPHA             equ   105
NCD_SAVE              equ   106
NCD_HEX_LABEL         equ   111                         ;Label = ID of the field + 10
NCD_RED_LABEL         equ   112
NCD_GREEN_LABEL       equ   113
NCD_BLUE_LABEL        equ   114
NCD_ALPHA_LABEL       equ   115
NCD_RED_SPIN          equ   122                         ;Arrows = ID of the field + 20
NCD_GREEN_SPIN        equ   123
NCD_BLUE_SPIN         equ   124
NCD_ALPHA_SPIN        equ   125

Object NeoColorDialog, NeoColorDialogID, NeoDialog
  VirtualMethod     Choose,         ptr COLORREF, ptr DWORD, POINTER
  RedefineMethod    Init,           POINTER, HWND, PSTRING
  RedefineMethod    OnCommand,      WPARAM, LPARAM

  Private
  StaticMethod      ReadHex
  StaticMethod      ReadNumbers
  StaticMethod      ShowNumbers,    DWORD
  PrivateEnd

  DefineVariable    dUpdating,      DWORD,      FALSE   ;The fields are written by the program
ObjectEnd


; ==================================================================================================

if IMPLEMENT

.const
align ALIGN_DATA
NeoColorTemplate label DWORD                           ;DLGTEMPLATEEX, in dialog units
  dw 1, 0FFFFh
  dd 0, 0, 80C80000h                                    ;WS_POPUP, WS_CAPTION, WS_SYSMENU
  dw 18, 0, 0, 262, 157
  dw 0, 0
  dw 'C','o','l','o','r','s',0
  dd 0, 0, 050010000h
  dw 7, 7, 170, 120
  dd NCD_PANEL
  dw 'O','A','C','_','N','e','o','C','o','l','o','r','P','a','n','e'
  dw 'l',0
  dw 'C','o','l','o','r',0
  dw 0
  dw 0                                                  ;The next one starts at a DWORD
  dd 0, 0, 050000000h
  dw 186, 10, 26, 8
  dd NCD_HEX_LABEL
  dw 'O','A','C','_','N','e','o','L','a','b','e','l',0
  dw '&','H','e','x',0
  dw 0
  dw 0                                                  ;The next one starts at a DWORD
  dd 0, 0, 050010080h
  dw 214, 7, 41, 14
  dd NCD_HEX
  dw 'O','A','C','_','N','e','o','E','d','i','t',0
  dw 0
  dw 0
  dd 0, 0, 050000000h
  dw 186, 28, 26, 8
  dd NCD_RED_LABEL
  dw 'O','A','C','_','N','e','o','L','a','b','e','l',0
  dw '&','R','e','d',0
  dw 0
  dw 0                                                  ;The next one starts at a DWORD
  dd 0, 0, 050012080h
  dw 214, 25, 41, 14
  dd NCD_RED
  dw 'O','A','C','_','N','e','o','E','d','i','t',0
  dw 0
  dw 0
  dd 0, 0, 0500000B6h
  dw 0, 0, 0, 0
  dd NCD_RED_SPIN
  dw 'O','A','C','_','N','e','o','U','p','D','o','w','n',0
  dw 0
  dw 0
  dd 0, 0, 050000000h
  dw 186, 46, 26, 8
  dd NCD_GREEN_LABEL
  dw 'O','A','C','_','N','e','o','L','a','b','e','l',0
  dw '&','G','r','e','e','n',0
  dw 0
  dw 0                                                  ;The next one starts at a DWORD
  dd 0, 0, 050012080h
  dw 214, 43, 41, 14
  dd NCD_GREEN
  dw 'O','A','C','_','N','e','o','E','d','i','t',0
  dw 0
  dw 0
  dd 0, 0, 0500000B6h
  dw 0, 0, 0, 0
  dd NCD_GREEN_SPIN
  dw 'O','A','C','_','N','e','o','U','p','D','o','w','n',0
  dw 0
  dw 0
  dd 0, 0, 050000000h
  dw 186, 64, 26, 8
  dd NCD_BLUE_LABEL
  dw 'O','A','C','_','N','e','o','L','a','b','e','l',0
  dw '&','B','l','u','e',0
  dw 0
  dd 0, 0, 050012080h
  dw 214, 61, 41, 14
  dd NCD_BLUE
  dw 'O','A','C','_','N','e','o','E','d','i','t',0
  dw 0
  dw 0
  dd 0, 0, 0500000B6h
  dw 0, 0, 0, 0
  dd NCD_BLUE_SPIN
  dw 'O','A','C','_','N','e','o','U','p','D','o','w','n',0
  dw 0
  dw 0
  dd 0, 0, 050000000h
  dw 186, 82, 26, 8
  dd NCD_ALPHA_LABEL
  dw 'O','A','C','_','N','e','o','L','a','b','e','l',0
  dw '&','A','l','p','h','a',0
  dw 0
  dw 0                                                  ;The next one starts at a DWORD
  dd 0, 0, 050012080h
  dw 214, 79, 41, 14
  dd NCD_ALPHA
  dw 'O','A','C','_','N','e','o','E','d','i','t',0
  dw 0
  dw 0
  dd 0, 0, 0500000B6h
  dw 0, 0, 0, 0
  dd NCD_ALPHA_SPIN
  dw 'O','A','C','_','N','e','o','U','p','D','o','w','n',0
  dw 0
  dw 0
  dd 0, 0, 050010000h
  dw 186, 113, 69, 14
  dd NCD_SAVE
  dw 'O','A','C','_','N','e','o','B','u','t','t','o','n',0
  dw '&','S','a','v','e',' ','c','o','l','o','r',0
  dw 0
  dw 0                                                  ;The next one starts at a DWORD
  dd 0, 0, 050010001h
  dw 151, 136, 50, 14
  dd IDOK
  dw 'O','A','C','_','N','e','o','B','u','t','t','o','n',0
  dw 'O','K',0
  dw 0
  dd 0, 0, 050010000h
  dw 205, 136, 50, 14
  dd IDCANCEL
  dw 'O','A','C','_','N','e','o','B','u','t','t','o','n',0
  dw 'C','a','n','c','e','l',0
  dw 0

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoColorDialog.Choose
; Purpose:    Show the dialog.
; Arguments:  Arg1: -> COLORREF, the first color and the result.
;             Arg2: -> Alpha, 0 to 255, or NULL if there is no transparency.
;             Arg3: -> 16 saved COLORREFs or NULL.
; Return:     eax = TRUE if the user clicked OK.

Method NeoColorDialog.Choose, uses xbx xdi xsi, pColor:ptr COLORREF, pAlpha:ptr DWORD, pSaved:POINTER
  SetObject xsi
  .if [xsi].hWnd == 0
    xor eax, eax
    ExitMethod
  .endif
  mov xbx, $invoke(GetDlgItem, [xsi].hWnd, NCD_PANEL)
  invoke SendMessage, xbx, NCPM_SETSAVED, 0, pSaved
  mov xcx, pColor
  mov edi, [xcx]
  invoke SendMessage, xbx, BM_SETCOLOR, 0, xdi
  invoke SendMessage, xbx, NCPM_SETOLDCOLOR, 0, xdi
  mov xcx, pAlpha
  .if xcx != NULL
    mov edi, [xcx]
    invoke SendMessage, xbx, NCPM_SETALPHA, xdi, 0
    invoke SendMessage, xbx, NCPM_SHOWALPHA, TRUE, 0
  .else
    mov edi, NCD_ALPHA
    .while edi <= NCD_ALPHA_SPIN
      invoke GetDlgItem, [xsi].hWnd, edi
      invoke ShowWindow, xax, SW_HIDE
      add edi, 10
    .endw
  .endif
  .if pSaved == NULL
    invoke GetDlgItem, [xsi].hWnd, NCD_SAVE
    invoke ShowWindow, xax, SW_HIDE
  .endif
  OCall xsi.ShowNumbers, 0

  OCall xsi.Show
  .if eax == IDOK
    mov edi, $32($invoke(SendMessage, xbx, BM_GETCOLOR, 0, 0))
    mov xcx, pColor
    mov [xcx], edi
    .if pAlpha != NULL
      mov edi, $32($invoke(SendMessage, xbx, NCPM_GETALPHA, 0, 0))
      mov xcx, pAlpha
      mov [xcx], edi
    .endif
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoColorDialog.Init
; Purpose:    Create the dialog.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Parent window HANDLE.
;             Arg3: -> Title or NULL.
; Return:     eax = TRUE if succeeded.

Method NeoColorDialog.Init, uses xbx xsi, pOwner:POINTER, hParentWnd:HWND, pTitle:PSTRING
  local dResult:DWORD

  SetObject xsi
  m2z dResult
  ACall xsi.Init, pOwner, hParentWnd, NULL
  .if [xsi].hWnd != 0
    mov [xsi].dUpdating, TRUE
    mov dResult, $32($OCall(xsi.LoadTemplate, offset NeoColorTemplate))
    .if pTitle != NULL
      invoke SetWindowText, [xsi].hWnd, pTitle
    .endif
    invoke SendDlgItemMessage, [xsi].hWnd, NCD_HEX, EM_LIMITTEXT, 7, 0
    mov ebx, NCD_RED
    .while ebx <= NCD_ALPHA
      invoke SendDlgItemMessage, [xsi].hWnd, ebx, EM_LIMITTEXT, 3, 0
      lea eax, [ebx + 20]
      invoke SendDlgItemMessage, [xsi].hWnd, eax, UDM_SETRANGE32, 0, 255
      inc ebx
    .endw
    m2z [xsi].dUpdating
  .endif
  mov eax, dResult
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoColorDialog.OnCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoColorDialog.OnCommand, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  movzx eax, wParam.DOUBLEWORD.LoWrd
  movzx ecx, wParam.DOUBLEWORD.HiWrd
  .if eax == NCD_PANEL
    OCall xsi.ShowNumbers, 0
  .elseif eax == NCD_SAVE
    invoke SendDlgItemMessage, [xsi].hWnd, NCD_PANEL, NCPM_SAVECOLOR, 0, 0
  .elseif eax >= NCD_HEX && eax <= NCD_ALPHA
    .if ecx == EN_CHANGE && [xsi].dUpdating == FALSE
      .if eax == NCD_HEX
        OCall xsi.ReadHex
      .else
        OCall xsi.ReadNumbers
      .endif
    .elseif ecx == EN_KILLFOCUS
      OCall xsi.ShowNumbers, 0                          ;An unfinished number gets complete
    .endif
  .else
    ACall xsi.OnCommand, wParam, lParam
    ExitMethod
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoColorDialog.ReadHex
; Purpose:    Take the color from the hexadecimal field: RRGGBB or RGB, with or without #.
; Arguments:  None.
; Return:     Nothing.

Method NeoColorDialog.ReadHex, uses xbx xdi xsi
  local cText[16]:CHR

  SetObject xsi
  invoke GetDlgItemText, [xsi].hWnd, NCD_HEX, addr cText, lengthof cText
  lea xdx, cText
  .if CHR ptr [xdx] == "#"
    add xdx, sizeof(CHR)
  .endif
  xor ebx, ebx                                          ;Color
  xor ecx, ecx                                          ;Number of digits
  .while TRUE
    if TARGET_STR_TYPE eq STR_TYPE_WIDE
      movzx eax, WORD ptr [xdx]
    else
      movzx eax, BYTE ptr [xdx]
    endif
    .break .if eax == 0
    .if eax >= "a"
      sub eax, 20h
    .endif
    .if eax >= "0" && eax <= "9"
      sub eax, "0"
    .elseif eax >= "A" && eax <= "F"
      sub eax, "A" - 10
    .else
      ExitMethod                                        ;Not a number
    .endif
    shl ebx, 4
    or ebx, eax
    inc ecx
    add xdx, sizeof(CHR)
  .endw
  .if ecx == 3                                          ;RGB => RRGGBB
    mov eax, ebx
    and eax, 0F00h
    shl eax, 8
    mov edx, ebx
    and edx, 0F0h
    shl edx, 4
    or eax, edx
    and ebx, 0Fh
    or ebx, eax
    mov eax, ebx
    shl eax, 4
    or ebx, eax
  .elseif ecx != 6
    ExitMethod                                          ;Not finished
  .endif
  bswap ebx
  shr ebx, 8                                            ;COLORREF
  invoke SendDlgItemMessage, [xsi].hWnd, NCD_PANEL, BM_SETCOLOR, 0, xbx
  OCall xsi.ShowNumbers, NCD_HEX
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoColorDialog.ReadNumbers
; Purpose:    Take the color from the fields red, green, blue and alpha.
; Arguments:  None.
; Return:     Nothing.

Method NeoColorDialog.ReadNumbers, uses xbx xdi xsi
  local dValue:DWORD

  SetObject xsi
  xor ebx, ebx
  mov edi, NCD_ALPHA
  .while edi >= NCD_RED
    invoke GetDlgItemInt, [xsi].hWnd, edi, NULL, FALSE
    .if eax > 255
      mov eax, 255
    .endif
    .if edi == NCD_ALPHA
      mov dValue, eax
      invoke SendDlgItemMessage, [xsi].hWnd, NCD_PANEL, NCPM_SETALPHA, dValue, 0
    .else
      shl ebx, 8
      or ebx, eax
    .endif
    dec edi
  .endw
  invoke SendDlgItemMessage, [xsi].hWnd, NCD_PANEL, BM_SETCOLOR, 0, xbx
  OCall xsi.ShowNumbers, NCD_RED
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoColorDialog.ShowNumbers
; Purpose:    Write the color of the panel into the fields.
; Arguments:  Arg1: 0 = all fields, NCD_HEX = not the hexadecimal one, NCD_RED = only the
;             hexadecimal one.
; Return:     Nothing.

Method NeoColorDialog.ShowNumbers, uses xbx xdi xsi, dSkip:DWORD
  local cText[16]:CHR, dValue:DWORD

  SetObject xsi
  .if [xsi].dUpdating == FALSE
    mov [xsi].dUpdating, TRUE
    mov ebx, $32($invoke(SendDlgItemMessage, [xsi].hWnd, NCD_PANEL, BM_GETCOLOR, 0, 0))
    .if dSkip != NCD_HEX
      mov edi, ebx
      bswap edi
      shr edi, 8
      invoke wsprintf, addr cText, $OfsCStr("#%06X"), edi
      invoke SetDlgItemText, [xsi].hWnd, NCD_HEX, addr cText
    .endif
    .if dSkip != NCD_RED
      mov edi, NCD_RED
      .while edi <= NCD_BLUE
        movzx eax, bl
        mov dValue, eax
        invoke SetDlgItemInt, [xsi].hWnd, edi, dValue, FALSE
        shr ebx, 8
        inc edi
      .endw
      mov ebx, $32($invoke(SendDlgItemMessage, [xsi].hWnd, NCD_PANEL, NCPM_GETALPHA, 0, 0))
      invoke SetDlgItemInt, [xsi].hWnd, NCD_ALPHA, ebx, FALSE
    .endif
    m2z [xsi].dUpdating
  .endif
MethodEnd

endif
