; ==================================================================================================
; Title:      NeoIPAddress.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoIPAddress objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoIPAddressClass, "OAC_NeoIPAddress"
else
  externdef szNeoIPAddressClass:CHR                         ;Defined in the object library
endif


; --------------------------------------------------------------------------------------------------
; Object:     NeoIPAddress
; Purpose:    Implement a field for an IPv4 address.
; Notes:      - It works like the IP address control of Windows. Messages: IPM_xxx. The parent gets WM_NOTIFY
;               with IPN_FIELDCHANGED and WM_COMMAND with EN_CHANGE.
;             - It is one text field, so an address can be copied and pasted. Only numbers with 3 digits and
;               dots can be typed. The dot after a full number is written automatically.
;             - Numbers outside of their range (0 to 255, or IPM_SETRANGE) are corrected when the field loses
;               the focus.
;             - Dialog resource: CONTROL "", ID, "OAC_NeoIPAddress", WS_TABSTOP, x, y, w, h

Object NeoIPAddress, NeoIPAddressID, NeoEdit
  VirtualMethod     Check,            PSTRING
  VirtualMethod     Limit
  VirtualMethod     Parse,            POINTER
  VirtualMethod     SetFields,        POINTER
  VirtualMethod     SelectField,      DWORD
  RedefineMethod    Changed
  RedefineMethod    OnChar,           WPARAM, LPARAM
  RedefineMethod    OnCreate,         WPARAM, LPARAM
  RedefineMethod    OnKillFocus,      WPARAM, LPARAM
  RedefineMethod    ReplaceSel,       PSTRING, DWORD, DWORD
  RedefineMethod    SetValue,         PSTRING
  RedefineMethod    SetAccessText,    PSTRINGW
  RedefineMethod    Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualEvent      OnIpClear,      IPM_CLEARADDRESS
  VirtualEvent      OnIpGet,        IPM_GETADDRESS
  VirtualEvent      OnIpIsBlank,    IPM_ISBLANK
  VirtualEvent      OnIpSet,        IPM_SETADDRESS
  VirtualEvent      OnIpSetFocus,   IPM_SETFOCUS
  VirtualEvent      OnIpSetRange,   IPM_SETRANGE

  DefineVariable    Fields,         SDWORD,     4 dup(-1) ;Last numbers that were sent to the parent
  DefineVariable    wRange,         WORD,       4 dup(0FF00h) ;Lower limit, upper limit * 256

  RedefineVariable  pClassName,     offset szNeoIPAddressClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT


.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoIPAddress.Changed
; Purpose:    The text was changed: tell the parent which fields are different.
; Arguments:  None.
; Return:     Nothing.

Method NeoIPAddress.Changed, uses xbx xdi xsi
  local Fields[4]:SDWORD, Info:NMIPADDRESS, hParentWnd:HWND, hThis:HWND

  SetObject xsi
  m2m hThis, [xsi].hWnd, xax
  mov hParentWnd, $invoke(GetParent, hThis)
  OCall xsi.Parse, addr Fields
  xor ebx, ebx
  .while ebx < 4
    lea xdi, Fields
    mov eax, [xdi + sizeof(SDWORD)*xbx]
    lea xdx, [xsi].Fields
    .if eax != [xdx + sizeof(SDWORD)*xbx]
      mov [xdx + sizeof(SDWORD)*xbx], eax
      mov Info.iValue, eax
      mov Info.iField, ebx
      m2m Info.hdr.hwndFrom, hThis, xax
      invoke GetWindowLongPtr, hThis, GWL_ID
      mov Info.hdr.idFrom, xax
      mov Info.hdr.code, IPN_FIELDCHANGED
      invoke SendMessage, hParentWnd, WM_NOTIFY, Info.hdr.idFrom, addr Info
      invoke IsWindow, hThis                            ;The parent can destroy the object
      .if eax == FALSE
        ExitMethod
      .endif
    .endif
    inc ebx
  .endw
  ACall xsi.Changed                                     ;Last call, it can destroy the object
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIPAddress.Check
; Purpose:    Check a text: 4 numbers with 3 digits at most, dots between them.
; Arguments:  Arg1: -> Text.
; Return:     eax = TRUE if it is allowed.

Method NeoIPAddress.Check,, pNewText:PSTRING
  mov xcx, pNewText
  xor edx, edx                                          ;dl = digits, dh = dots
  .while CHR ptr [xcx] != 0
    .if CHR ptr [xcx] == '.'
      inc dh
      xor dl, dl
    .elseif CHR ptr [xcx] >= '0' && CHR ptr [xcx] <= '9'
      inc dl
    .else
      mov dl, 4
    .endif
    .if dl > 3 || dh > 3
      xor eax, eax
      ExitMethod
    .endif
    add xcx, sizeof(CHR)
  .endw
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIPAddress.Limit
; Purpose:    Correct the numbers outside of their range.
; Arguments:  None.
; Return:     eax = TRUE or FALSE if the parent has destroyed the object.

Method NeoIPAddress.Limit, uses xbx xdi xsi
  local Fields[4]:SDWORD, dFixed:DWORD, hThis:HWND

  SetObject xsi
  m2z dFixed
  OCall xsi.Parse, addr Fields
  xor ebx, ebx
  .while ebx < 4
    lea xdi, Fields
    mov eax, [xdi + sizeof(SDWORD)*xbx]
    .if eax != -1
      lea xdx, [xsi].wRange
      movzx ecx, BYTE ptr [xdx + 2*xbx]
      movzx edx, BYTE ptr [xdx + 2*xbx + 1]
      sMax eax, ecx, eax
      sMin eax, edx, eax
      .if eax != [xdi + sizeof(SDWORD)*xbx]
        mov [xdi + sizeof(SDWORD)*xbx], eax
        inc dFixed
      .endif
    .endif
    inc ebx
  .endw
  mov eax, TRUE
  .if dFixed != 0
    m2m hThis, [xsi].hWnd, xax
    OCall xsi.SetFields, addr Fields
    invoke IsWindow, hThis
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIPAddress.OnChar
; Purpose:    Event procedure for WM_CHAR message. Comma and space are dots too, the dot after a full number is
;             written automatically.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoIPAddress.OnChar, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local dStart:DWORD, dEnd:DWORD, dDots:DWORD, dDigits:DWORD

  SetObject xsi
  movzx ebx, wParam.DOUBLEWORD.LoWrd
  .if ebx == ',' || ebx == ' '
    mov ebx, '.'
  .endif
  OCall xsi.GetSel, addr dStart, addr dEnd
  .if ebx == '.' && [xsi].pText != NULL
    mov xcx, [xsi].pText
    mov edi, dStart
    .if edi == dEnd
      .if edi != 0 && CHR ptr [xcx + sizeof(CHR)*xdi - sizeof(CHR)] == '.'
        xor eax, eax                                    ;The dot is already there
        ExitMethod
      .elseif CHR ptr [xcx + sizeof(CHR)*xdi] == '.'
        inc edi
        OCall xsi.SetSel, edi, edi
        xor eax, eax
        ExitMethod
      .endif
    .endif
  .endif
  ACall xsi.OnChar, xbx, lParam

  .if ebx >= '0' && ebx <= '9' && [xsi].pText != NULL
    ;Value of the number before the caret, if the caret is at the end
    mov eax, [xsi].dCaret
    .if eax == [xsi].dLength
      mov xcx, [xsi].pText
      m2z dDots
      m2z dDigits
      .while CHR ptr [xcx] != 0
        movzx eax, CHR ptr [xcx]
        .if eax == '.'
          inc dDots
          m2z dDigits
        .else
          inc dDigits
        .endif
        add xcx, sizeof(CHR)
      .endw
      .if dDots < 3 && dDigits == 3
        OCall xsi.ReplaceSel, $OfsCStr("."), 1, TRUE
      .endif
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIPAddress.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoIPAddress.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnCreate, wParam, lParam
  and [xsi].dStyle, 0FFFF0000h                          ;No ES_xxx
  mov [xsi].dLimit, 15
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIPAddress.OnIpClear
; Purpose:    Event procedure for IPM_CLEARADDRESS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoIPAddress.OnIpClear,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.SetValue, NULL
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIPAddress.OnIpGet
; Purpose:    Event procedure for IPM_GETADDRESS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter, -> DWORD for the address.
; Return:     eax = Number of fields that are not empty.

Method NeoIPAddress.OnIpGet, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Fields[4]:SDWORD, dCount:DWORD

  SetObject xsi
  mov dCount, $32($OCall(xsi.Parse, addr Fields))
  xor ebx, ebx
  xor eax, eax
  .while ebx < 4
    lea xdx, Fields
    mov ecx, [xdx + sizeof(SDWORD)*xbx]
    .if ecx == -1
      xor ecx, ecx
    .endif
    shl eax, 8
    or eax, ecx
    inc ebx
  .endw
  mov xcx, lParam
  .if xcx != NULL
    mov [xcx], eax
  .endif
  mov eax, dCount
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIPAddress.OnIpIsBlank
; Purpose:    Event procedure for IPM_ISBLANK message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if all fields are empty.

Method NeoIPAddress.OnIpIsBlank,, wParam:WPARAM, lParam:LPARAM
  local Fields[4]:SDWORD

  SetObject xcx
  OCall xcx.Parse, addr Fields
  .if eax == 0
    inc eax
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIPAddress.OnIpSet
; Purpose:    Event procedure for IPM_SETADDRESS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter, address.
; Return:     eax = Zero.

Method NeoIPAddress.OnIpSet, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Fields[4]:SDWORD

  SetObject xsi
  mov eax, DWORD ptr lParam
  movzx ecx, al
  mov Fields[12], ecx
  movzx ecx, ah
  mov Fields[8], ecx
  shr eax, 16
  movzx ecx, al
  mov Fields[4], ecx
  movzx ecx, ah
  mov Fields[0], ecx
  OCall xsi.SetFields, addr Fields
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIPAddress.OnIpSetFocus
; Purpose:    Event procedure for IPM_SETFOCUS message.
; Arguments:  Arg1: First message parameter, index of the field.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoIPAddress.OnIpSetFocus, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke SetFocus, [xsi].hWnd
  OCall xsi.SelectField, DWORD ptr wParam
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIPAddress.OnIpSetRange
; Purpose:    Event procedure for IPM_SETRANGE message.
; Arguments:  Arg1: First message parameter, index of the field.
;             Arg2: Second message parameter, MAKEIPRANGE.
; Return:     eax = TRUE if succeeded.

Method NeoIPAddress.OnIpSetRange,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  xor eax, eax
  .if wParam < 4
    mov xax, wParam
    lea xdx, [xcx].wRange
    movzx ecx, lParam.DOUBLEWORD.LoWrd                  ;Lower limit, upper limit * 256
    mov WORD ptr [xdx + 2*xax], cx
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIPAddress.OnKillFocus
; Purpose:    Event procedure for WM_KILLFOCUS message. Numbers outside of their range are corrected.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoIPAddress.OnKillFocus, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.Limit
  .if eax != FALSE
    ACall xsi.OnKillFocus, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIPAddress.Parse
; Purpose:    Read the numbers.
; Arguments:  Arg1: -> 4 SDWORDs, -1 = empty.
; Return:     eax = Number of fields that are not empty.

Method NeoIPAddress.Parse, uses xbx xdi, pFields:POINTER
  SetObject xcx
  mov xdi, pFields
  mov eax, -1
  mov DWORD ptr [xdi], eax
  mov DWORD ptr [xdi + 4], eax
  mov DWORD ptr [xdi + 8], eax
  mov DWORD ptr [xdi + 12], eax
  xor ebx, ebx
  mov xcx, [xcx].pText
  .if xcx != NULL
    .while CHR ptr [xcx] != 0
      movzx eax, CHR ptr [xcx]
      .if eax == '.'
        add xdi, sizeof(SDWORD)
      .else
        mov edx, [xdi]
        .if edx == -1
          xor edx, edx
          inc ebx
        .endif
        imul edx, edx, 10
        lea edx, [edx + eax - '0']
        mov [xdi], edx
      .endif
      add xcx, sizeof(CHR)
    .endw
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIPAddress.ReplaceSel
; Purpose:    Replace the selection, if the result can be an address.
; Arguments:  Arg1: -> Text or NULL.
;             Arg2: Number of characters.
;             Arg3: TRUE if it was typed.
; Return:     Nothing.

Method NeoIPAddress.ReplaceSel, uses xbx xdi xsi, pNew:PSTRING, dCount:DWORD, dTyping:DWORD
  local cText[64]:CHR, dStart:DWORD, dEnd:DWORD

  SetObject xsi
  .if dCount > 15
    mov dCount, 15                                      ;Pasted: the rest is too long
  .endif
  .if [xsi].pText != NULL && [xsi].dLength <= 15
    OCall xsi.GetSel, addr dStart, addr dEnd
    invoke StrCCopy, addr cText, [xsi].pText, dStart
    .if dCount != 0
      mov eax, dStart
      lea xcx, cText
      lea xdi, [xcx + sizeof(CHR)*xax]
      invoke StrCCopy, xdi, pNew, dCount
    .endif
    mov eax, dEnd
    mov xcx, [xsi].pText
    lea xdi, [xcx + sizeof(CHR)*xax]
    invoke StrCat, addr cText, xdi
    OCall xsi.Check, addr cText
    .if eax == FALSE
      invoke MessageBeep, MB_OK
      ExitMethod
    .endif
  .endif
  ACall xsi.ReplaceSel, pNew, dCount, dTyping           ;Last call, it can destroy the object
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIPAddress.SelectField
; Purpose:    Select a field.
; Arguments:  Arg1: Index 0 to 3, larger = the whole address.
; Return:     Nothing.

Method NeoIPAddress.SelectField, uses xbx xdi xsi, dField:DWORD
  SetObject xsi
  .if dField > 3
    OCall xsi.SetSel, 0, -1
  .elseif [xsi].pText != NULL
    mov xcx, [xsi].pText
    xor ebx, ebx                                        ;Start
    xor edi, edi
    mov edx, dField
    .while CHR ptr [xcx + sizeof(CHR)*xdi] != 0
      .if CHR ptr [xcx + sizeof(CHR)*xdi] == '.'
        .break .if edx == 0
        dec edx
        lea ebx, [edi + 1]
      .endif
      inc edi
    .endw
    OCall xsi.SetSel, ebx, edi
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIPAddress.SetAccessText
; Purpose:    A screen reader sets the text.
; Arguments:  Arg1: -> Text, WIDE.
; Return:     eax = NAR_OK or NAR_INVALID.

Method NeoIPAddress.SetAccessText, uses xbx xsi, pNewText:PSTRINGW
  SetObject xsi
  ACall xsi.SetAccessText, pNewText
  mov ebx, eax
  invoke GetWindowTextLengthW, [xsi].hWnd
  .if ebx == NAR_OK && pNewText != NULL
    mov ebx, eax
    invoke StrLengthW, pNewText
    .if eax == ebx
      OCall xsi.Limit                                   ;Can destroy the object
      mov ebx, NAR_OK
    .else
      mov ebx, NAR_INVALID                              ;SetValue refused it
    .endif
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIPAddress.SetFields
; Purpose:    Show an address.
; Arguments:  Arg1: -> 4 SDWORDs, -1 = empty.
; Return:     Nothing.

Method NeoIPAddress.SetFields, uses xbx xdi xsi, pFields:POINTER
  local cText[32]:CHR, cField[12]:CHR, dCount:DWORD

  SetObject xsi
  mov xdi, pFields
  mov CHR ptr cText, 0
  mov ecx, 4                                            ;No dots for empty fields at the end
  .while ecx != 0
    .break .if SDWORD ptr [xdi + sizeof(SDWORD)*xcx - sizeof(SDWORD)] != -1
    dec ecx
  .endw
  mov dCount, ecx
  xor ebx, ebx
  .while ebx < dCount
    .if ebx != 0
      invoke StrCat, addr cText, $OfsCStr(".")
    .endif
    mov eax, [xdi + sizeof(SDWORD)*xbx]
    .if eax != -1
      invoke wsprintf, addr cField, $OfsCStr("%u"), eax
      invoke StrCat, addr cText, addr cField
    .endif
    inc ebx
  .endw
  OCall xsi.SetValue, addr cText
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIPAddress.SetValue
; Purpose:    Set the text, if it can be an address.
; Arguments:  Arg1: -> Text or NULL.
; Return:     Nothing.

Method NeoIPAddress.SetValue, uses xsi, pValue:PSTRING
  SetObject xsi
  mov eax, TRUE
  .if pValue != NULL
    OCall xsi.Check, pValue
  .endif
  .if eax != FALSE
    ACall xsi.SetValue, pValue                          ;Last call, it can destroy the object
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIPAddress.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoIPAddress.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoIPAddressClass, $MethodAddr(NeoIPAddress.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoIPAddress.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoIPAddress.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoIPAddressID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
