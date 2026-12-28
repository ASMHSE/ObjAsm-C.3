; ==================================================================================================
; Title:      NeoHotKey.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoHotKey objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoHotKeyClass, "OAC_NeoHotKey"
else
  externdef szNeoHotKeyClass:CHR                            ;Defined in the object library
endif


; --------------------------------------------------------------------------------------------------
; Object:     NeoHotKey
; Purpose:    Implement a field that shows the key combination that is pressed in it.
; Notes:      - It works like the hot key control of Windows. Messages: HKM_SETHOTKEY, HKM_GETHOTKEY and
;               HKM_SETRULES. The parent gets WM_COMMAND with EN_CHANGE.
;             - Windows gives the names of the keys, in the language of the keyboard.
;             - Del, Backspace and Esc without a modifier clear the field. In a dialog, Tab, Enter and Esc
;               belong to the dialog, unless Ctrl is pressed too.
;             - Dialog resource: CONTROL "", ID, "OAC_NeoHotKey", WS_TABSTOP, x, y, w, h

Object NeoHotKey, NeoHotKeyID, NeoEdit
  VirtualMethod     IsModifier,       DWORD
  VirtualMethod     AppendKey,        PSTRING, DWORD, DWORD
  VirtualMethod     ReadKeys,         DWORD, DWORD
  VirtualMethod     SetKeys,          DWORD
  RedefineMethod    GetAccess,        PNEO_ACCESS_INFO
  RedefineMethod    OnChar,           WPARAM, LPARAM
  RedefineMethod    OnCreate,         WPARAM, LPARAM
  RedefineMethod    OnGetDlgCode,     WPARAM, LPARAM
  RedefineMethod    OnKeyDown,        WPARAM, LPARAM
  RedefineMethod    OnSetCursor,      WPARAM, LPARAM
  RedefineMethod    OnSetText,        WPARAM, LPARAM
  RedefineMethod    PartDrag,         SDWORD, SDWORD
  RedefineMethod    PartPress,        DWORD, SDWORD, SDWORD
  RedefineMethod    PasteText
  RedefineMethod    UpdateCaret
  RedefineMethod    ShowMenu,         SDWORD, SDWORD
  RedefineMethod    Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualEvent      OnKeyUp,        WM_KEYUP
  VirtualEvent      OnSysKeyDown,   WM_SYSKEYDOWN
  VirtualEvent      OnSysKeyUp,     WM_SYSKEYUP
  VirtualEvent      OnGetKeys,      HKM_GETHOTKEY
  VirtualEvent      OnSetKeys,      HKM_SETHOTKEY
  VirtualEvent      OnSetRules,     HKM_SETRULES

  DefineVariable    dKeys,          DWORD,      0       ;Virtual key code, HOTKEYF_xxx * 256
  DefineVariable    dInvalid,       DWORD,      0       ;HKCOMB_xxx
  DefineVariable    dReplace,       DWORD,      0       ;HOTKEYF_xxx

  RedefineVariable  pClassName,     offset szNeoHotKeyClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

.const
;HKCOMB_xxx of each combination of HOTKEYF_SHIFT (1), HOTKEYF_CONTROL (2) and HOTKEYF_ALT (4)
NhkCombination        db    HKCOMB_NONE, HKCOMB_S, HKCOMB_C, HKCOMB_SC
                      db    HKCOMB_A, HKCOMB_SA, HKCOMB_CA, HKCOMB_SCA

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoHotKey.AppendKey
; Purpose:    Append the name of a key to a text.
; Arguments:  Arg1: -> Text with a size of 128 characters.
;             Arg2: Virtual key code.
;             Arg3: TRUE for an extended key, e.g. the arrows.
; Return:     Nothing.

Method NeoHotKey.AppendKey, uses xbx, pBuffer:PSTRING, dKey:DWORD, dExtended:DWORD
  local cName[40]:CHR

  invoke MapVirtualKey, dKey, 0
  shl eax, 16
  .if dExtended != FALSE
    or eax, BIT24
  .endif
  mov ebx, eax
  mov CHR ptr cName, 0
  invoke GetKeyNameText, ebx, addr cName, lengthof cName
  invoke StrCat, pBuffer, addr cName
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHotKey.GetAccess
; Purpose:    Describe the control for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.

Method NeoHotKey.GetAccess, uses xbx xsi, pInfo:PNEO_ACCESS_INFO
  SetObject xsi
  mov xbx, pInfo
  ACall xsi.GetAccess, xbx
  BitSet [xbx].NEO_ACCESS_INFO.dFlags, NAF_READONLY
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHotKey.IsModifier
; Purpose:    Check if a key is Shift, Ctrl or Alt.
; Arguments:  Arg1: Virtual key code.
; Return:     eax = TRUE or FALSE.

Method NeoHotKey.IsModifier,, dKey:DWORD
  xor eax, eax
  .if dKey == VK_SHIFT || dKey == VK_CONTROL || dKey == VK_MENU || dKey == VK_LWIN || dKey == VK_RWIN
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHotKey.OnChar
; Purpose:    Event procedure for WM_CHAR message. The keys are read in OnKeyDown.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoHotKey.OnChar,, wParam:WPARAM, lParam:LPARAM
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHotKey.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoHotKey.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnCreate, wParam, lParam
  and [xsi].dStyle, 0FFFF0000h                          ;No ES_xxx
  OCall xsi.SetKeys, 0
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHotKey.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message. Tab, Enter and Esc alone belong to the dialog.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter, -> MSG or NULL.
; Return:     eax = DLGC_xxx.

Method NeoHotKey.OnGetDlgCode, uses xbx, wParam:WPARAM, lParam:LPARAM
  mov ebx, DLGC_WANTARROWS or DLGC_WANTCHARS
  mov xcx, lParam
  .if xcx != NULL
    .if [xcx].MSG.wParam == VK_TAB || [xcx].MSG.wParam == VK_RETURN || [xcx].MSG.wParam == VK_ESCAPE
      invoke GetKeyState, VK_CONTROL
      .if eax & 8000h
        or ebx, DLGC_WANTMESSAGE
      .endif
    .endif
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHotKey.OnGetKeys
; Purpose:    Event procedure for HKM_GETHOTKEY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Virtual key code (bits 0-7) and HOTKEYF_xxx (bits 8-15).

Method NeoHotKey.OnGetKeys,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dKeys
  .if al == 0
    xor eax, eax                                        ;Not complete
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHotKey.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoHotKey.OnKeyDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.IsModifier, DWORD ptr wParam
  .if eax != FALSE
    OCall xsi.ReadKeys, 0, 0
  .else
    OCall xsi.ReadKeys, DWORD ptr wParam, DWORD ptr lParam
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHotKey.OnKeyUp
; Purpose:    Event procedure for WM_KEYUP message. Modifiers without a key disappear again.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoHotKey.OnKeyUp, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, [xsi].dKeys
  .if al == 0
    OCall xsi.ReadKeys, 0, 0
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHotKey.OnSetCursor
; Purpose:    Event procedure for WM_SETCURSOR message. No text cursor.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Result.

Method NeoHotKey.OnSetCursor,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.DefProc, WM_SETCURSOR, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHotKey.OnSetKeys
; Purpose:    Event procedure for HKM_SETHOTKEY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoHotKey.OnSetKeys,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.SetKeys, DWORD ptr wParam
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHotKey.OnSetRules
; Purpose:    Event procedure for HKM_SETRULES message.
; Arguments:  Arg1: First message parameter, HKCOMB_xxx that are not allowed.
;             Arg2: Second message parameter, HOTKEYF_xxx to use instead.
; Return:     eax = Zero.

Method NeoHotKey.OnSetRules,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  m2m [xcx].dInvalid, DWORD ptr wParam, eax
  mov eax, DWORD ptr lParam
  and eax, 7
  mov [xcx].dReplace, eax
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHotKey.OnSetText
; Purpose:    Event procedure for WM_SETTEXT message. The text can't be set.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoHotKey.OnSetText,, wParam:WPARAM, lParam:LPARAM
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHotKey.OnSysKeyDown
; Purpose:    Event procedure for WM_SYSKEYDOWN message, Alt with a key.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoHotKey.OnSysKeyDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  local PeekMsg:MSG

  SetObject xsi
  ;Not an access key for the dialog
  invoke PeekMessage, addr PeekMsg, [xsi].hWnd, WM_SYSCHAR, WM_SYSCHAR, PM_REMOVE
  OCall xsi.OnKeyDown, wParam, lParam
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHotKey.OnSysKeyUp
; Purpose:    Event procedure for WM_SYSKEYUP message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoHotKey.OnSysKeyUp,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.OnKeyUp, wParam, lParam
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHotKey.PartDrag
; Purpose:    There is no selection.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     Nothing.

Method NeoHotKey.PartDrag,, sdX:SDWORD, sdY:SDWORD

MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHotKey.PartPress
; Purpose:    There is no selection.
; Arguments:  Arg1: Part.
;             Arg2: X position in client coordinates.
;             Arg3: Y position in client coordinates.
; Return:     Nothing.

Method NeoHotKey.PartPress,, dPart:DWORD, sdX:SDWORD, sdY:SDWORD

MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHotKey.PasteText
; Purpose:    Nothing to paste.
; Arguments:  None.
; Return:     Nothing.

Method NeoHotKey.PasteText

MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHotKey.ReadKeys
; Purpose:    Take a new combination from the keyboard.
; Arguments:  Arg1: Virtual key code of the pressed key, 0 = only the modifiers.
;             Arg2: Second parameter of the key message.
; Return:     Nothing.

Method NeoHotKey.ReadKeys, uses xbx xdi xsi, dKey:DWORD, dKeyData:DWORD
  SetObject xsi
  xor ebx, ebx
  invoke GetKeyState, VK_SHIFT
  .if eax & 8000h
    or ebx, HOTKEYF_SHIFT
  .endif
  invoke GetKeyState, VK_CONTROL
  .if eax & 8000h
    or ebx, HOTKEYF_CONTROL
  .endif
  invoke GetKeyState, VK_MENU
  .if eax & 8000h
    or ebx, HOTKEYF_ALT
  .endif
  mov edi, dKey
  .if edi != 0
    ;Replace combinations that are not allowed: bit n of dInvalid = combination n
    lea xcx, NhkCombination
    movzx eax, BYTE ptr [xcx + xbx]
    .if eax & [xsi].dInvalid
      mov ebx, [xsi].dReplace
    .endif
    .if dKeyData & BIT24
      or ebx, HOTKEYF_EXT
    .endif
    .if (edi == VK_DELETE || edi == VK_BACK || edi == VK_ESCAPE) && !(ebx & 7)
      xor edi, edi                                      ;Clear the field
      xor ebx, ebx
    .endif
  .endif
  shl ebx, 8
  or ebx, edi
  OCall xsi.SetKeys, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHotKey.SetKeys
; Purpose:    Set the combination and show it.
; Arguments:  Arg1: Virtual key code (bits 0-7) and HOTKEYF_xxx (bits 8-15).
; Return:     Nothing.

Method NeoHotKey.SetKeys, uses xbx xsi, dNewKeys:DWORD
  local cText[128]:CHR

  SetObject xsi
  mov ebx, dNewKeys
  and ebx, 0FFFFh
  mov [xsi].dKeys, ebx
  mov CHR ptr cText, 0
  .if ebx & (HOTKEYF_CONTROL shl 8)
    OCall xsi.AppendKey, addr cText, VK_CONTROL, FALSE
    invoke StrCat, addr cText, $OfsCStr(" + ")
  .endif
  .if ebx & (HOTKEYF_SHIFT shl 8)
    OCall xsi.AppendKey, addr cText, VK_SHIFT, FALSE
    invoke StrCat, addr cText, $OfsCStr(" + ")
  .endif
  .if ebx & (HOTKEYF_ALT shl 8)
    OCall xsi.AppendKey, addr cText, VK_MENU, FALSE
    invoke StrCat, addr cText, $OfsCStr(" + ")
  .endif
  movzx eax, bl
  .if eax != 0
    and ebx, HOTKEYF_EXT shl 8
    OCall xsi.AppendKey, addr cText, eax, ebx
  .endif
  .if CHR ptr cText == 0
    invoke StrCopy, addr cText, $OfsCStr("None")
  .endif
  OCall xsi.SetValue, addr cText
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHotKey.ShowMenu
; Purpose:    There is no context menu.
; Arguments:  Arg1: X position on the screen.
;             Arg2: Y position on the screen.
; Return:     Nothing.

Method NeoHotKey.ShowMenu,, sdX:SDWORD, sdY:SDWORD

MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHotKey.UpdateCaret
; Purpose:    There is no caret.
; Arguments:  None.
; Return:     Nothing.

Method NeoHotKey.UpdateCaret,
  SetObject xcx
  OCall xcx.Invalidate
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHotKey.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoHotKey.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoHotKeyClass, $MethodAddr(NeoHotKey.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHotKey.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoHotKey.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoHotKeyID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
