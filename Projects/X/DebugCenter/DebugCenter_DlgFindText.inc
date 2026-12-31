; ==================================================================================================
; Title:      DebugCenter_DlgFindText.inc
; Author:     G. Friedrich
; Version:    See DebugCenter.asm
; Purpose:    ObjAsm support of Find Text dialog objects.
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Object:     DialogFindText
; Purpose:    This object is a modeless dialog with Neo controls. It implements a text search
;             dialog.
; Notes:      These objects are destroyed by the OS when a WM_DESTROY is received.
;             They should NOT be destroyed directly by the user!

IDD_FINDTEXT              equ   1001                    ;Dialog resource

Object DialogFindText, DialogFindTextID, DcDialogModeless
  RedefineMethod    CtlsGet
  RedefineMethod    CtlsSet
  RedefineMethod    Done
  RedefineMethod    Init,           POINTER, HWND, DWORD, $ObjPtr(Stream)
  RedefineMethod    OnCommand,      WPARAM, LPARAM
  RedefineMethod    OnInitDialog,   WPARAM, LPARAM

  DefineVariable    pStream,        $ObjPtr(Stream),    NULL
  DefineVariable    dLanguage,      DWORD,              0
ObjectEnd


; ==================================================================================================

if IMPLEMENT

IDC_FTXT_FIND             equ   IDOK
IDC_FTXT_COMBO            equ   201
IDC_FTXT_MATCHCASECHECK   equ   202
IDC_FTXT_WHOLEWORDCHECK   equ   203
IDC_FTXT_FINDDOWNRADIO    equ   204
IDC_FTXT_FINDUPRADIO      equ   205

.const
CStr szNotification, "Notification"


.code
; --------------------------------------------------------------------------------------------------
; Method:     DialogFindText.CtlsGet
; Purpose:    Read the controls of the FindText dialog.
; Arguments:  None.
; Return:     Nothing.

Method DialogFindText.CtlsGet, uses xbx xdi xsi
  local dValue:DWORD, pBuffer:POINTER

  SetObject xsi
  .if [xsi].pStream != NULL
    mov dValue, $32($invoke(IsDlgButtonChecked, [xsi].hWnd, IDC_FTXT_MATCHCASECHECK))
    OCall [xsi].pStream::Stream.BinWrite, addr dValue, 4
    mov dValue, $32($invoke(IsDlgButtonChecked, [xsi].hWnd, IDC_FTXT_WHOLEWORDCHECK))
    OCall [xsi].pStream::Stream.BinWrite, addr dValue, 4

    .if $invoke(IsDlgButtonChecked, [xsi].hWnd, IDC_FTXT_FINDDOWNRADIO) == BST_CHECKED
      mov edx, IDC_FTXT_FINDDOWNRADIO
    .else
      mov edx, IDC_FTXT_FINDUPRADIO
    .endif
    OCall [xsi].pStream::Stream.BinWrite32, edx

    mov xbx, $invoke(GetDlgItem, [xsi].hWnd, IDC_FTXT_COMBO)
    mov dValue, $32($invoke(SendMessage, xbx, CB_GETCOUNT, 0, eax))
    OCall [xsi].pStream::Stream.BinWrite32, dValue
    xor edi, edi
    .while edi < dValue
      invoke SendMessage, xbx, CB_GETLBTEXTLEN, xdi, 0
      add eax, sizeof(CHR)                              ;Add room for the ZTC
      mov pBuffer, $MemAlloc(eax)
      invoke SendMessage, xbx, CB_GETLBTEXT, edi, pBuffer
      OCall [xsi].pStream::Stream.StrWrite, pBuffer
      MemFree pBuffer
      inc edi
    .endw
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DialogFindText.CtlsSet
; Purpose:    Setup the controls of the FindText dialog.
; Arguments:  None.
; Return:     Nothing.

Method DialogFindText.CtlsSet, uses xbx xdi xsi
  local dValue:DWORD, dSelBeg:DWORD, dSelEnd:DWORD

  SetObject xsi
  mov xbx, $invoke(GetDlgItem, [xsi].hWnd, IDC_FTXT_COMBO)
  .if [xsi].pStream == NULL
    invoke CheckDlgButton, [xsi].hWnd, IDC_FTXT_MATCHCASECHECK, BST_UNCHECKED
    invoke CheckDlgButton, [xsi].hWnd, IDC_FTXT_WHOLEWORDCHECK, BST_UNCHECKED

    invoke CheckRadioButton, [xsi].hWnd, IDC_FTXT_FINDDOWNRADIO, IDC_FTXT_FINDUPRADIO, \
                                         IDC_FTXT_FINDDOWNRADIO
  .else
    OCall [xsi].pStream::Stream.BinRead, addr dValue, 4
    invoke CheckDlgButton, [xsi].hWnd, IDC_FTXT_MATCHCASECHECK, dValue
    OCall [xsi].pStream::Stream.BinRead, addr dValue, 4
    invoke CheckDlgButton, [xsi].hWnd, IDC_FTXT_WHOLEWORDCHECK, dValue

    OCall [xsi].pStream::Stream.BinRead, addr dValue, 4
    invoke CheckRadioButton, [xsi].hWnd, IDC_FTXT_FINDDOWNRADIO, IDC_FTXT_FINDUPRADIO, dValue

    OCall [xsi].pStream::Stream.BinRead, addr dValue, 4
    .while dValue > 0
      OCall [xsi].pStream::Stream.StrRead
      invoke SendMessage, xbx, CB_ADDSTRING, 0, eax
      dec dValue
    .endw
  .endif

  ;Add current selection
  invoke SendMessage, [xsi].hParent, EM_GETSEL, addr dSelBeg, addr dSelEnd
  mov eax, dSelEnd
  sub eax, dSelBeg
  .if eax == 0
    invoke SendMessage, xbx, CB_SETCURSEL, 0, -1
  .else
    inc eax                                             ;Add room for the zero terminator
    mov xdi, $MemAlloc(eax)
    invoke SendMessage, [xsi].hParent, EM_GETSELTEXT, 0, xdi
    invoke SendMessage, xbx, CB_ADDSTRING, 0, xdi
    invoke SendMessage, xbx, CB_SETCURSEL, 0, eax
    MemFree xdi
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DialogFindText.Done
; Purpose:    Finalize the DialogFindText dialog object.
; Arguments:  None.
; Return:     Nothing.

Method DialogFindText.Done, uses xsi
;  DbgText "DialogFindText.Done"
  SetObject xsi
  m2z hDcFindDlg                                        ;See AppThemeApply
  OCall xsi.CtlsGet
  invoke SetFocus, [xsi].hParent
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DialogFindText.Init
; Purpose:    Initialize the DialogFindText dialog object.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Parent window HANDLE.
;             Arg3: Language.
;             Arg: -> Stream object.
; Return:     Nothing.

Method DialogFindText.Init,, pOwner:POINTER, hParent:HWND, dLanguage:DWORD, pStream:$ObjPtr(Stream)
;  DbgText "DialogFindText.Init"
  SetObject xcx
  m2m [xcx].pStream, pStream, xdx
  m2m [xcx].dLanguage, dLanguage, eax
  mov xdx, pOwner
  lea xax, [xdx].$Obj(Application).hActiveMlsDlg
  ACall Init, xdx, hParent, IDD_FINDTEXT, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DialogFindText.OnCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     Nothing.

Method DialogFindText.OnCommand, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local FindTxt:FINDTEXTEX, dSelBeg:DWORD, dSelEnd:DWORD, dFlags:DWORD, dSize:dWORD
  local dComboIndex:DWORD, cMsg[1024]:CHR

  SetObject xsi
  LoWord(wParam)
  .if ax == IDC_FTXT_FIND
    mov xbx, $invoke(GetDlgItem, [xsi].hWnd, IDC_FTXT_COMBO)
    invoke SendMessage, [xsi].hParent, EM_GETSEL, addr dSelBeg, addr dSelEnd
    .if $invoke(IsDlgButtonChecked, [xsi].hWnd, IDC_FTXT_FINDDOWNRADIO) == BST_CHECKED
      m2m FindTxt.chrg.cpMin, dSelEnd, edx
      mov FindTxt.chrg.cpMax, -1
      mov dFlags, FR_DOWN
    .else
      m2m FindTxt.chrg.cpMin, dSelBeg, edx
      m2z FindTxt.chrg.cpMax
      m2z dFlags
    .endif

    .if $invoke(IsDlgButtonChecked, [xsi].hWnd, IDC_FTXT_MATCHCASECHECK) == BST_CHECKED
      or dFlags, FR_MATCHCASE
    .endif
    .if $invoke(IsDlgButtonChecked, [xsi].hWnd, IDC_FTXT_WHOLEWORDCHECK) == BST_CHECKED
      or dFlags, FR_WHOLEWORD
    .endif

    invoke SendMessage, xbx, CB_GETCURSEL, 0, 0
    .if eax == -1                                       ;NeoComboBox returns 0FFFFFFFFh in 64 bit too
      invoke SendMessage, xbx, WM_GETTEXTLENGTH, 0, 0
      .if xax == 0
        mov edx, [xsi].dLanguage
        add edx, 127
        invoke LoadString, hInstance, edx, addr cMsg, lengthof cMsg - 1
        invoke AppMsgBox, [xsi].hWnd, addr cMsg, offset szNotification, MB_OK or MB_ICONEXCLAMATION
        ExitMethod
      .endif
      .if eax < 80
        mov eax, 80                                     ;At least 80 chars
      .endif
      lea xax, [sizeof(CHR)*xax + sizeof(CHR)]          ;Add room for the ZTC
      mov dSize, eax
      MemAlloc dSize
      .if xax != NULL
        mov xdi, xax
        invoke SendMessage, xbx, WM_GETTEXT, dSize, xax
        invoke SendMessage, xbx, CB_FINDSTRINGEXACT, -1, xdi
        .if eax == CB_ERR
          invoke SendMessage, xbx, CB_ADDSTRING, 0, xdi
        .endif
        mov dComboIndex, eax
        MemFree xdi
      .endif
      invoke SendMessage, xbx, CB_SETCURSEL, dComboIndex, 0
    .else
      mov dComboIndex, eax
    .endif

    invoke SendMessage, xbx, CB_GETLBTEXTLEN, dComboIndex, 0
    invoke StrAlloc, eax
    .if xax != NULL 
      mov FindTxt.lpstrText, xax
      invoke SendMessage, xbx, CB_GETLBTEXT, dComboIndex, xax
      invoke SendMessage, [xsi].hParent, EM_FINDTEXTEX, dFlags, addr FindTxt
      .if eax == -1
        mov edx, [xsi].dLanguage
        add edx, 128
        invoke LoadString, hInstance, edx, addr cMsg, lengthof cMsg - 1
        invoke AppMsgBox, [xsi].hWnd, addr cMsg, offset szNotification, MB_OK or MB_ICONEXCLAMATION
      .else
        invoke SendMessage, [xsi].hParent, EM_SETSEL, FindTxt.chrgText.cpMin, FindTxt.chrgText.cpMax
        invoke SetFocus, [xsi].hParent
      .endif
      invoke StrDispose, FindTxt.lpstrText
    .endif

  .elseif ax == IDCANCEL
    OCall xsi.DestroyDialog, wParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     DialogFindText.OnInitDialog
; Purpose:    Event procedure for WM_INITDIALOG message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method DialogFindText.OnInitDialog, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  m2m hDcFindDlg, [xsi].hWnd, xax

  .if ([xsi].StartPos.x != -1) || ([xsi].StartPos.y != -1)
    ;Check if the dialog will be fully visible
    invoke MoveWindowVisible, [xsi].hWnd, [xsi].StartPos.x, [xsi].StartPos.y
  .endif

  invoke WndFadeIn, [xsi].hWnd, 0, 255, 15, 20

  invoke SetFocus, $invoke(GetDlgItem, [xsi].hWnd, IDC_FTXT_COMBO)
  OCall xsi.CtlsSet

  invoke SetForegroundWindow, [xsi].hWnd
  xor eax, eax                                          ;Return zero
MethodEnd

endif
