; ==================================================================================================
; Title:      NeoMessageBox.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Purpose:    ObjAsm support of NeoMessageBox objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             Version C.1.1, December 2026
;               - The icons are those of Windows.
; ==================================================================================================


NEO_BOX struct                                          ;What a NeoMessageBox shows
  pTitle      PSTRING   ?                               ;NULL = title of the parent window
  pHead       PSTRING   ?                               ;First line in bold or NULL
  pText       PSTRING   ?
  pButtons    PSTRING   ?                               ;Own texts for the buttons, "Save|Don't save|Cancel", or NULL
  pCheck      PSTRING   ?                               ;Text of a check box or NULL
  dFlags      DWORD     ?                               ;MB_xxx
  dChecked    DWORD     ?                               ;State of the check box, before and after
NEO_BOX ends
PNEO_BOX typedef ptr NEO_BOX


; --------------------------------------------------------------------------------------------------
; Object:     NeoMessageBox
; Purpose:    Implement a message box, like MessageBox of Windows.
; Notes:      - Ask is used like MessageBox: DCall NULL::NeoMessageBox.Ask, hWnd, pText, pTitle,
;             MB_YESNO. The
;               result is IDOK, IDYES etc.
;             - Popup shows a NEO_BOX: it adds a first line in bold, own button texts and a check
;             box.
;               Own texts don't change the result: with MB_YESNOCANCEL and "&Save|&Don't
;             save|Cancel" the button
;               Save returns IDYES.
;             - MB_xxx: all kinds of buttons, icons and default buttons. MB_TOPMOST and
;             MB_SYSTEMMODAL keep it above
;               the other windows. MB_HELP, MB_RIGHT and MB_RTLREADING are not supported.
;             - NeoTheme.SetBoxAlert gives boxes with the icon of an error or a warning a red or yellow
;               caption, for the whole program.
;             - Esc and the X of the caption are the button Cancel, or OK if it is the only one.
;             Without them
;               the user has to choose a button. Ctrl+C copies the texts.
;             - The program needs NeoButton and NeoLabel, for the check box NeoCheckBox too.

NMB_CHECK             equ   100                         ;Control IDs. The buttons have IDOK, IDYES etc.
NMB_TEXT              equ   101
NMB_MAXBUTTONS        equ   3

Object NeoMessageBox, NeoMessageBoxID, NeoDialog
  StaticMethod      Ask,            HWND, PSTRING, PSTRING, DWORD
  StaticMethod      Popup,          HWND, PNEO_BOX
  VirtualMethod     CopyTexts
  RedefineMethod    Done
  RedefineMethod    FilterMsg,      PMSG
  RedefineMethod    GetIdealSize,   PPOINT
  RedefineMethod    Init,           POINTER, HWND, PNEO_BOX
  RedefineMethod    Layout
  RedefineMethod    Paint,          PRECT

  RedefineMethod    OnCommand,      WPARAM, LPARAM

  Private
  StaticMethod      AddButtons,     PSTRING
  StaticMethod      AddControl,     PSTRING, PSTRING, DWORD, DWORD
  StaticMethod      FreeIcon
  StaticMethod      GetCtlSize,     HWND, PPOINT
  StaticMethod      LoadIcons,      DWORD
  StaticMethod      Measure,        PSTRING, DWORD, DWORD, PPOINT
  PrivateEnd

  DefineVariable    pHead,          PSTRING,    NULL
  DefineVariable    pText,          PSTRING,    NULL
  DefineVariable    dFlags,         DWORD,      0       ;MB_xxx
  DefineVariable    dKind,          DWORD,      NMK_NONE  ;Icon
  DefineVariable    hIcon,          HICON,      0       ;Icon of Windows for dIconSize
  DefineVariable    dIconSize,      DWORD,      0       ;[pixels]
  DefineVariable    dIconOwned,     DWORD,      FALSE   ;TRUE = destroy hIcon
  DefineVariable    dButtons,       DWORD,      0       ;Number of buttons
  DefineVariable    hButtons,       HWND,       NMB_MAXBUTTONS dup(0)
  DefineVariable    hCheck,         HWND,       0
  DefineVariable    hText,          HWND,       0       ;NeoLabel, for screen readers too
  DefineVariable    IconRect,       RECT,       {}      ;Places below the caption
  DefineVariable    HeadRect,       RECT,       {}
  DefineVariable    TextRect,       RECT,       {}
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NBX_MARGIN            equ   20                          ;Metrics at 96 DPI
NBX_ICON              equ   32
NBX_ICON_GAP          equ   16
NBX_HEAD_GAP          equ   6
NBX_CHECK_GAP         equ   14
NBX_BUTTON_GAP        equ   8
NBX_BUTTON            equ   88                          ;Smallest width of a button
NBX_WIDTH             equ   240                         ;Smallest width of the content
NBX_TEXT              equ   400                         ;Largest width of the text
NBX_CLIP_TRIES        equ   10                          ;Tries to open the clipboard
NBX_CLIP_WAIT         equ   20                          ;[ms] between them
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  NBX_CF_TEXT         equ   CF_UNICODETEXT
else
  NBX_CF_TEXT         equ   CF_TEXT
endif

NBX_IDI_FIRST         equ   32512                       ;IDI_APPLICATION, + 1 to 4 = MB_ICONxxx/16

NeoLoadScaledProc     typedef proto :HINSTANCE, :POINTER, :SDWORD, :SDWORD, :POINTER
PNeoLoadScaledProc    typedef ptr NeoLoadScaledProc

.const
;Buttons of MB_OK to MB_CANCELTRYCONTINUE, 0 = none
NeoBoxButtons         BYTE  IDOK, 0, 0
                      BYTE  IDOK, IDCANCEL, 0
                      BYTE  IDABORT, IDRETRY, IDIGNORE
                      BYTE  IDYES, IDNO, IDCANCEL
                      BYTE  IDYES, IDNO, 0
                      BYTE  IDRETRY, IDCANCEL, 0
                      BYTE  IDCANCEL, 10, 11

CStr szNeoBoxTexts, "OK|Cancel|&Abort|&Retry|&Ignore|&Yes|&No|Close|Help|&Try again|&Continue"
szNeoBoxComCtl        BYTE  "comctl32.dll", 0
szNeoBoxLoadScaled    BYTE  "LoadIconWithScaleDown", 0
CStr szNeoBoxLine, 13, 10, "---------------------------", 13, 10
CStr szNeoBoxBreak, 13, 10
CStr szNeoBoxSpace, "   "

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  NeoBoxField
; Purpose:    Copy one field of a text whose fields are separated by |.
; Arguments:  Arg1: -> Text or NULL.
;             Arg2: Index of the field.
;             Arg3: -> Buffer.
;             Arg4: Number of characters in the buffer.
; Return:     eax = TRUE if the field exists.

NeoBoxField proc private uses xbx xdi pString:PSTRING, dIndex:DWORD, pBuffer:PSTRING, dChars:DWORD
  mov xbx, pString
  mov xdi, pBuffer
  mov CHR ptr [xdi], 0
  .if xbx == NULL
    xor eax, eax
    ret
  .endif
  mov ecx, dIndex
  mov edx, dChars
  .while CHR ptr [xbx] != 0
    .if CHR ptr [xbx] == "|"
      .break .if ecx == 0
      dec ecx
    .elseif ecx == 0 && edx > 1
      if TARGET_STR_TYPE eq STR_TYPE_WIDE
        mov ax, [xbx]
        mov [xdi], ax
      else
        mov al, [xbx]
        mov [xdi], al
      endif
      add xdi, sizeof(CHR)
      dec edx
    .endif
    add xbx, sizeof(CHR)
  .endw
  mov CHR ptr [xdi], 0
  xor eax, eax
  .if ecx == 0
    inc eax
  .endif
  ret
NeoBoxField endp

; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBox.AddButtons
; Purpose:    Create the buttons for dFlags.
; Arguments:  Arg1: -> Own texts, separated by 
; Return:     , or NULL.

Method NeoMessageBox.AddButtons, uses xbx xdi xsi, pTexts:PSTRING
  local cText[128]:CHR, dDefault:DWORD, dID:DWORD, dField:DWORD, dStyle:DWORD

  SetObject xsi
  mov eax, [xsi].dFlags
  shr eax, 8
  and eax, 3
  mov dDefault, eax                                     ;MB_DEFBUTTON1 to 4
  mov ebx, [xsi].dFlags
  and ebx, MB_TYPEMASK
  .if ebx > MB_CANCELTRYCONTINUE
    xor ebx, ebx
  .endif
  lea ebx, [ebx + 2*ebx]                                ;3 bytes for each type
  lea xax, NeoBoxButtons
  add xbx, xax
  xor edi, edi
  .while edi < NMB_MAXBUTTONS
    movzx eax, BYTE ptr [xbx + xdi]
    mov dID, eax
    .break .if eax == 0
    invoke NeoBoxField, pTexts, edi, addr cText, lengthof cText
    .if eax == FALSE || cText == 0
      mov ecx, dID
      dec ecx
      mov dField, ecx
      invoke NeoBoxField, offset szNeoBoxTexts, dField, addr cText, lengthof cText
    .endif
    mov eax, WS_TABSTOP or WS_GROUP
    .if edi != 0
      mov eax, WS_TABSTOP
    .endif
    .if edi == dDefault
      mov ecx, dID
      mov [xsi].dDefaultID, ecx
      or eax, BS_DEFPUSHBUTTON
    .endif
    mov dStyle, eax
    OCall xsi.AddControl, $OfsCStr("OAC_NeoButton"), addr cText, dStyle, dID
    mov [xsi].hButtons[sizeof(HWND)*xdi], xax
    inc edi
  .endw
  mov [xsi].dButtons, edi
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBox.AddControl
; Purpose:    Create a control.
; Arguments:  Arg1: -> Class name.
;             Arg2: -> Text.
;             Arg3: Style.
;             Arg4: Control ID.
; Return:     xax = Window HANDLE.

Method NeoMessageBox.AddControl, uses xbx xdi xsi, pClass:PSTRING, pString:PSTRING, dStyle:DWORD, dID:DWORD
  SetObject xsi
  mov ebx, dStyle
  or ebx, WS_CHILD or WS_VISIBLE
  mov edi, dID
  invoke CreateWindowEx, 0, pClass, pString, ebx, 0, 0, 0, 0, [xsi].hWnd, xdi, hInstance, NULL
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBox.Ask
; Purpose:    Show a message box. The arguments are those of MessageBox.
; Arguments:  Arg1: Parent window HANDLE or zero.
;             Arg2: -> Text.
;             Arg3: -> Title or NULL.
;             Arg4: MB_xxx.
; Return:     eax = ID of the button.

Method NeoMessageBox.Ask,, hOwner:HWND, pString:PSTRING, pTitle:PSTRING, dBoxFlags:DWORD
  local Box:NEO_BOX

  invoke MemZero, addr Box, sizeof(NEO_BOX)
  m2m Box.pTitle, pTitle, xax
  m2m Box.pText, pString, xax
  m2m Box.dFlags, dBoxFlags, eax
  DCall NULL::NeoMessageBox.Popup, hOwner, addr Box
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBox.CopyTexts
; Purpose:    Copy title, texts and buttons to the clipboard, like the message box of Windows.
; Arguments:  None.
; Return:     Nothing.

Method NeoMessageBox.CopyTexts, uses xbx xdi xsi
  local cText[256]:CHR, dSize:DWORD, hMem:HANDLE, dIndex:DWORD

  SetObject xsi
  mov ebx, 1024
  .if [xsi].pHead != NULL
    invoke StrLength, [xsi].pHead
    add ebx, eax
  .endif
  invoke StrLength, [xsi].pText
  add ebx, eax
  shl ebx, sizeof(CHR) - 1
  mov hMem, $invoke(GlobalAlloc, GMEM_MOVEABLE or GMEM_ZEROINIT, ebx)
  .if xax != 0
    mov xdi, $invoke(GlobalLock, hMem)
    lea xax, szNeoBoxLine
    add xax, 2*sizeof(CHR)
    mov xdi, $invoke(StrECopy, xdi, xax)
    invoke GetWindowText, [xsi].hWnd, addr cText, lengthof cText
    mov xdi, $invoke(StrECopy, xdi, addr cText)
    mov xdi, $invoke(StrECopy, xdi, offset szNeoBoxLine)
    .if [xsi].pHead != NULL
      mov xdi, $invoke(StrECopy, xdi, [xsi].pHead)
      mov xdi, $invoke(StrECopy, xdi, offset szNeoBoxBreak)
    .endif
    mov xdi, $invoke(StrECopy, xdi, [xsi].pText)
    mov xdi, $invoke(StrECopy, xdi, offset szNeoBoxLine)
    m2z dIndex
    .while TRUE
      mov eax, dIndex
      .break .if eax >= [xsi].dButtons
      mov xbx, [xsi].hButtons[sizeof(HWND)*xax]
      invoke GetWindowText, xbx, addr cText, 128
      lea xbx, cText
      .while CHR ptr [xbx] != 0
        .if CHR ptr [xbx] != "&"
          if TARGET_STR_TYPE eq STR_TYPE_WIDE
            mov ax, [xbx]
            mov [xdi], ax
          else
            mov al, [xbx]
            mov [xdi], al
          endif
          add xdi, sizeof(CHR)
        .endif
        add xbx, sizeof(CHR)
      .endw
      mov xdi, $invoke(StrECopy, xdi, offset szNeoBoxSpace)
      inc dIndex
    .endw
    invoke StrECopy, xdi, offset szNeoBoxLine
    invoke GlobalUnlock, hMem
    m2z dIndex
    .while TRUE                                         ;Another program can have it open for a moment
      invoke OpenClipboard, [xsi].hWnd
      inc dIndex
      .break .if eax != FALSE || dIndex >= NBX_CLIP_TRIES
      invoke Sleep, NBX_CLIP_WAIT
      xor eax, eax
    .endw
    .if eax != FALSE
      invoke EmptyClipboard
      invoke SetClipboardData, NBX_CF_TEXT, hMem        ;Now it belongs to Windows
      .if xax != 0
        m2z hMem
      .endif
      invoke CloseClipboard
    .endif
    .if hMem != 0
      invoke GlobalFree, hMem
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBox.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method NeoMessageBox.Done, uses xsi
  SetObject xsi
  OCall xsi.FreeIcon
  invoke StrDispose, [xsi].pHead
  m2z [xsi].pHead
  invoke StrDispose, [xsi].pText
  m2z [xsi].pText
  ACall xsi.Done
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBox.FilterMsg
; Purpose:    Look at a message before the dialog gets it: Ctrl+C copies the texts.
; Arguments:  Arg1: -> MSG.
; Return:     eax = TRUE if the message is done.

Method NeoMessageBox.FilterMsg, uses xsi, pMsg:PMSG
  SetObject xsi
  mov xcx, pMsg
  .if [xcx].MSG.message == WM_KEYDOWN && [xcx].MSG.wParam == "C"
    invoke GetKeyState, VK_CONTROL
    .if SWORD ptr ax < 0
      OCall xsi.CopyTexts
      mov eax, TRUE
      ExitMethod
    .endif
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBox.FreeIcon
; Purpose:    Release the icon.
; Arguments:  None.
; Return:     Nothing.

Method NeoMessageBox.FreeIcon, uses xsi
  SetObject xsi
  .if [xsi].hIcon != 0 && [xsi].dIconOwned != FALSE
    invoke DestroyIcon, [xsi].hIcon
  .endif
  m2z [xsi].hIcon
  m2z [xsi].dIconOwned
  m2z [xsi].dIconSize
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBox.GetCtlSize
; Purpose:    Return the ideal size of a control.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: -> POINT.
; Return:     Nothing.

Method NeoMessageBox.GetCtlSize, uses xbx, hCtl:HWND, pSize:PPOINT
  mov xbx, pSize
  m2z [xbx].POINT.x
  m2z [xbx].POINT.y
  .if hCtl != 0
    invoke GetWindowLongPtr, hCtl, GWLP_USERDATA
    .if xax != NULL
      OCall xax::NeoControl.GetIdealSize, xbx
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBox.GetIdealSize
; Purpose:    Calculate the places of the texts and return the size of the content.
; Arguments:  Arg1: -> POINT that receives width and height in pixels.
; Return:     Nothing.

Method NeoMessageBox.GetIdealSize, uses xbx xdi xsi, pSize:PPOINT
  local dMargin:DWORD, dMaxText:DWORD, dNeed:DWORD, dWidth:DWORD, Head:POINT, Txt:POINT, CtlSize:POINT
  local WorkRect:RECT, dGap:DWORD, dSmall:DWORD, dTop:DWORD, hButton:HWND

  SetObject xsi
  mov dMargin, $32($OCall(xsi.Scale, NBX_MARGIN))
  mov edi, eax                                          ;edi = left side of the text
  invoke MemZero, addr [xsi].IconRect, sizeof(RECT)
  .if [xsi].dKind != NMK_NONE
    mov [xsi].IconRect.left, edi
    mov [xsi].IconRect.top, edi
    mov ebx, $32($OCall(xsi.Scale, NBX_ICON))
    add ebx, edi
    mov [xsi].IconRect.right, ebx
    mov [xsi].IconRect.bottom, ebx
    mov edi, $32($OCall(xsi.Scale, NBX_ICON_GAP))
    add edi, ebx
  .endif

  ;A long text gets more width
  mov dMaxText, $32($OCall(xsi.Scale, NBX_TEXT))
  OCall xsi.Measure, [xsi].pText, FALSE, dMaxText, addr Txt
  invoke SystemParametersInfo, SPI_GETWORKAREA, 0, addr WorkRect, 0
  mov eax, WorkRect.bottom
  sub eax, WorkRect.top
  shr eax, 1
  .if Txt.y > eax
    shl dMaxText, 1
    OCall xsi.Measure, [xsi].pText, FALSE, dMaxText, addr Txt
  .endif
  m2z Head.x
  m2z Head.y
  .if [xsi].pHead != NULL
    OCall xsi.Measure, [xsi].pHead, TRUE, dMaxText, addr Head
  .endif

  mov ebx, dMargin
  mov [xsi].HeadRect.left, edi
  mov [xsi].TextRect.left, edi
  mov eax, edi
  add eax, Head.x
  mov [xsi].HeadRect.right, eax
  mov eax, edi
  add eax, Txt.x
  mov [xsi].TextRect.right, eax
  sMax eax, [xsi].HeadRect.right, ecx
  mov dNeed, ecx

  ;A single line is in the middle of the icon
  mov dGap, 0
  .if Head.y != 0 && Txt.y != 0
    mov dGap, $32($OCall(xsi.Scale, NBX_HEAD_GAP))
  .endif
  mov eax, Head.y
  add eax, dGap
  add eax, Txt.y
  mov ecx, [xsi].IconRect.bottom
  sub ecx, [xsi].IconRect.top
  sub ecx, eax
  .if SDWORD ptr ecx > 0
    shr ecx, 1
    add ebx, ecx
  .endif
  mov [xsi].HeadRect.top, ebx
  add ebx, Head.y
  mov [xsi].HeadRect.bottom, ebx
  add ebx, dGap
  mov [xsi].TextRect.top, ebx
  add ebx, Txt.y
  mov [xsi].TextRect.bottom, ebx

  .if [xsi].hCheck != 0
    OCall xsi.GetCtlSize, [xsi].hCheck, addr CtlSize
    mov eax, edi
    add eax, CtlSize.x
    .if eax > dNeed
      mov dNeed, eax
    .endif
    mov eax, $32($OCall(xsi.Scale, NBX_CHECK_GAP))
    add ebx, eax
    add ebx, CtlSize.y
  .endif
  .if SDWORD ptr ebx < [xsi].IconRect.bottom
    mov ebx, [xsi].IconRect.bottom
  .endif

  ;Buttons
  mov dSmall, $32($OCall(xsi.Scale, NBX_BUTTON))
  mov dGap, $32($OCall(xsi.Scale, NBX_BUTTON_GAP))
  m2m dWidth, dMargin, eax
  m2z dTop
  xor edi, edi
  .while edi < [xsi].dButtons
    m2m hButton, [xsi].hButtons[sizeof(HWND)*xdi], xax
    OCall xsi.GetCtlSize, hButton, addr CtlSize
    mov eax, CtlSize.x
    .if eax < dSmall
      mov eax, dSmall
    .endif
    .if edi != 0
      add eax, dGap
    .endif
    add dWidth, eax
    m2m dTop, CtlSize.y, eax
    inc edi
  .endw

  mov eax, dNeed
  .if eax < dWidth
    mov eax, dWidth
  .endif
  add eax, dMargin
  mov dWidth, eax
  mov eax, $32($OCall(xsi.Scale, NBX_WIDTH))
  .if eax < dWidth
    mov eax, dWidth
  .endif
  add ebx, dMargin
  add ebx, dTop
  add ebx, dMargin
  mov xcx, pSize
  mov [xcx].POINT.x, eax
  mov [xcx].POINT.y, ebx
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBox.Init
; Purpose:    Create the hidden message box.
; Arguments:  Arg1: -> Owner object or NULL.
;             Arg2: Parent window HANDLE or zero.
;             Arg3: -> NEO_BOX, the texts are copied.
; Return:     Nothing.

Method NeoMessageBox.Init, uses xbx xdi xsi, pOwner:POINTER, hParentWnd:HWND, pBox:PNEO_BOX
  local cTitle[256]:CHR

  SetObject xsi
  mov xbx, pBox
  assume xbx:PNEO_BOX
  m2m [xsi].dFlags, [xbx].dFlags, eax
  .if [xbx].pHead != NULL
    mov [xsi].pHead, $invoke(StrNew, [xbx].pHead)
  .endif
  mov xax, [xbx].pText
  .if xax == NULL
    lea xax, szNeoBoxTexts
    add xax, sizeof(szNeoBoxTexts) - sizeof(CHR)        ;Empty text
  .endif
  mov [xsi].pText, $invoke(StrNew, xax)
  mov eax, [xsi].dFlags
  and eax, MB_ICONMASK
  .if eax == MB_ICONHAND
    mov [xsi].dKind, NMK_ERROR
  .elseif eax == MB_ICONQUESTION
    mov [xsi].dKind, NMK_QUESTION
  .elseif eax == MB_ICONEXCLAMATION
    mov [xsi].dKind, NMK_WARNING
  .elseif eax == MB_ICONASTERISK
    mov [xsi].dKind, NMK_INFO
  .endif

  mov xdi, [xbx].pTitle
  .if xdi == NULL
    mov cTitle, 0
    .if hParentWnd != 0
      invoke GetWindowText, hParentWnd, addr cTitle, lengthof cTitle
    .endif
    lea xdi, cTitle
  .endif
  ACall xsi.Init, pOwner, hParentWnd, xdi
  .if [xsi].hWnd != 0
    ;Caption of an error or a warning, NeoTheme.SetBoxAlert
    mov xcx, [xsi].pTheme
    xor eax, eax
    .if [xsi].dKind == NMK_ERROR
      mov eax, [xcx].$Obj(NeoTheme).dErrorAlert
    .elseif [xsi].dKind == NMK_WARNING
      mov eax, [xcx].$Obj(NeoTheme).dWarnAlert
    .endif
    .if eax != NCA_NONE
      mov edi, eax
      mov ebx, [xsi].dKind
      OCall xsi.SetCaptionAlert, ebx, edi
      mov xbx, pBox
    .endif
    ;Without Cancel there is no X in the caption
    mov eax, [xsi].dFlags
    and eax, MB_TYPEMASK
    .if eax == MB_YESNO || eax == MB_ABORTRETRYIGNORE
      invoke GetWindowLongPtr, [xsi].hWnd, GWL_STYLE
      and eax, not WS_SYSMENU
      mov edi, eax
      invoke SetWindowLongPtr, [xsi].hWnd, GWL_STYLE, xdi
    .endif
    .if [xsi].dFlags & (MB_TOPMOST or MB_SYSTEMMODAL)
      invoke SetWindowPos, [xsi].hWnd, HWND_TOPMOST, 0, 0, 0, 0, \
                           SWP_NOMOVE or SWP_NOSIZE or SWP_NOACTIVATE
    .endif
    OCall xsi.AddControl, $OfsCStr("OAC_NeoLabel"), [xsi].pText, SS_NOPREFIX, NMB_TEXT
    mov [xsi].hText, xax
    OCall xsi.AddButtons, [xbx].pButtons
    .if [xbx].pCheck != NULL
      OCall xsi.AddControl, $OfsCStr("OAC_NeoCheckBox"), [xbx].pCheck, \
                            WS_TABSTOP or WS_GROUP or BS_AUTOCHECKBOX, NMB_CHECK
      mov [xsi].hCheck, xax
      mov edi, [xbx].dChecked
      invoke SendMessage, [xsi].hCheck, BM_SETCHECK, xdi, 0
    .endif
  .endif
  assume xbx:NOTHING
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBox.Layout
; Purpose:    Arrange the controls.
; Arguments:  None.
; Return:     Nothing.

Method NeoMessageBox.Layout, uses xbx xdi xsi
  local WRect:RECT, CtlSize:POINT, dMargin:DWORD, dSmall:DWORD, dGap:DWORD, dIndex:DWORD, sdY:SDWORD
  local sdRight:SDWORD

  SetObject xsi
  .if [xsi].dButtons != 0 && [xsi].hText != 0
    OCall xsi.GetWorkRect, addr WRect
    mov dMargin, $32($OCall(xsi.Scale, NBX_MARGIN))
    mov dSmall, $32($OCall(xsi.Scale, NBX_BUTTON))
    mov dGap, $32($OCall(xsi.Scale, NBX_BUTTON_GAP))

    mov ebx, WRect.top
    add ebx, [xsi].TextRect.top
    mov eax, [xsi].TextRect.right
    sub eax, [xsi].TextRect.left
    mov CtlSize.x, eax
    mov eax, [xsi].TextRect.bottom
    sub eax, [xsi].TextRect.top
    mov CtlSize.y, eax
    invoke SetWindowPos, [xsi].hText, NULL, [xsi].TextRect.left, ebx, CtlSize.x, CtlSize.y, \
                         SWP_NOZORDER or SWP_NOACTIVATE
    .if [xsi].hCheck != 0
      add ebx, CtlSize.y
      mov eax, $32($OCall(xsi.Scale, NBX_CHECK_GAP))
      add ebx, eax
      OCall xsi.GetCtlSize, [xsi].hCheck, addr CtlSize
      OCall xsi.Scale, 4                                ;The mark starts at the text
      mov edi, [xsi].TextRect.left
      sub edi, eax
      invoke SetWindowPos, [xsi].hCheck, NULL, edi, ebx, CtlSize.x, CtlSize.y, \
                           SWP_NOZORDER or SWP_NOACTIVATE
    .endif

    ;Buttons from right to left
    mov eax, WRect.right
    sub eax, dMargin
    mov sdRight, eax
    mov edi, [xsi].dButtons
    .while edi != 0
      dec edi
      mov xbx, [xsi].hButtons[sizeof(HWND)*xdi]
      OCall xsi.GetCtlSize, xbx, addr CtlSize
      mov eax, CtlSize.x
      .if eax < dSmall
        mov eax, dSmall
        mov CtlSize.x, eax
      .endif
      sub sdRight, eax
      mov eax, WRect.bottom
      sub eax, dMargin
      sub eax, CtlSize.y
      mov sdY, eax
      invoke SetWindowPos, xbx, NULL, sdRight, sdY, CtlSize.x, CtlSize.y, \
                           SWP_NOZORDER or SWP_NOACTIVATE
      mov eax, dGap
      sub sdRight, eax
    .endw
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBox.LoadIcons
; Purpose:    Load the icon that MessageBox of Windows shows for MB_ICONxxx.
; Arguments:  Arg1: Size in pixels.
; Return:     Nothing. hIcon is zero if it failed.

Method NeoMessageBox.LoadIcons, uses xbx xsi, dSize:DWORD
  local pLoadScaled:PNeoLoadScaledProc, hLoaded:HICON

  SetObject xsi
  OCall xsi.FreeIcon
  m2m [xsi].dIconSize, dSize, eax
  mov ebx, [xsi].dFlags
  and ebx, MB_ICONMASK
  shr ebx, 4
  add ebx, NBX_IDI_FIRST                                ;IDI_HAND, IDI_QUESTION, IDI_EXCLAMATION, IDI_ASTERISK

  ;Sharp in all sizes, but only in version 6 of ComCtl32
  invoke GetModuleHandleA, offset szNeoBoxComCtl
  .if xax == 0
    invoke LoadLibraryA, offset szNeoBoxComCtl
  .endif
  .if xax != 0
    invoke GetProcAddress, xax, offset szNeoBoxLoadScaled
    .if xax != NULL
      mov pLoadScaled, xax
      m2z hLoaded
      invoke pLoadScaled, 0, xbx, dSize, dSize, addr hLoaded
      .if SDWORD ptr eax >= 0 && hLoaded != 0
        m2m [xsi].hIcon, hLoaded, xax
        mov [xsi].dIconOwned, TRUE
        ExitMethod
      .endif
    .endif
  .endif
  invoke LoadImage, 0, xbx, IMAGE_ICON, 0, 0, LR_SHARED or LR_DEFAULTSIZE
  mov [xsi].hIcon, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBox.Measure
; Purpose:    Return the size of a text.
; Arguments:  Arg1: -> Text.
;             Arg2: TRUE = bold.
;             Arg3: Largest width in pixels.
;             Arg4: -> POINT that receives width and height.
; Return:     Nothing.

Method NeoMessageBox.Measure, uses xbx xdi xsi, pString:PSTRING, dBold:DWORD, dMaxWidth:DWORD, pSize:PPOINT
  local hDC:HDC, Rct:RECT

  SetObject xsi
  m2z Rct.left
  m2z Rct.top
  m2z Rct.bottom
  m2m Rct.right, dMaxWidth, eax
  mov xcx, pString
  .if CHR ptr [xcx] == 0
    m2z Rct.right
  .else
    mov edi, [xsi].dDpi
    .if dBold != FALSE
      OCall [xsi].pTheme::NeoTheme.GetBoldFont, edi
    .else
      OCall [xsi].pTheme::NeoTheme.GetFont, edi
    .endif
    mov xdi, xax
    mov hDC, $invoke(GetDC, [xsi].hWnd)
    mov xbx, $invoke(SelectObject, hDC, xdi)
    invoke DrawText, hDC, pString, -1, addr Rct, DT_CALCRECT or DT_NOPREFIX or DT_WORDBREAK
    invoke SelectObject, hDC, xbx
    invoke ReleaseDC, [xsi].hWnd, hDC
  .endif
  mov xcx, pSize
  m2m [xcx].POINT.x, Rct.right, eax
  m2m [xcx].POINT.y, Rct.bottom, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBox.OnCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoMessageBox.OnCommand, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  movzx eax, wParam.DOUBLEWORD.LoWrd
  .if eax != 0 && eax < NMB_CHECK
    .if eax == IDCANCEL
      mov edx, [xsi].dFlags
      and edx, MB_TYPEMASK
      .if edx == MB_OK
        mov eax, IDOK
      .elseif edx == MB_YESNO || edx == MB_ABORTRETRYIGNORE
        xor eax, eax                                    ;The user has to choose
      .endif
    .endif
    .if eax != 0
      OCall xsi.EndDlg, xax
    .endif
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBox.Paint
; Purpose:    Paint icon and first line. The text is a NeoLabel.
; Arguments:  Arg1: -> Work RECT.
; Return:     Nothing.

Method NeoMessageBox.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, dColor:COLORREF, hPrevFont:HFONT, dSize:DWORD

  SetObject xsi
  mov xbx, pRect
  mov ebx, [xbx].RECT.top
  .if [xsi].dKind != NMK_NONE
    CloneRect Rct, [xsi].IconRect, xax
    add Rct.top, ebx
    add Rct.bottom, ebx
    mov eax, Rct.right
    sub eax, Rct.left
    mov dSize, eax
    .if eax != [xsi].dIconSize                          ;First time or another DPI
      OCall xsi.LoadIcons, dSize
    .endif
    .if [xsi].hIcon != 0
      invoke DrawIconEx, [xsi].Canvas.hDC, Rct.left, Rct.top, [xsi].hIcon, dSize, dSize, 0, 0, DI_NORMAL
      invoke GdiFlush                                   ;PixelCanvas accesses the bitmap directly
    .else
      OCall xsi.DrawMessageIcon, addr Rct, [xsi].dKind
    .endif
  .endif
  .if [xsi].pHead != NULL
    CloneRect Rct, [xsi].HeadRect, xax
    add Rct.top, ebx
    add Rct.bottom, ebx
    OCall xsi.GetColor, NTC_WINDOWTEXT
    mov dColor, eax
    mov edi, [xsi].dDpi
    OCall [xsi].pTheme::NeoTheme.GetBoldFont, edi
    mov hPrevFont, $invoke(SelectObject, [xsi].Canvas.hDC, xax)
    invoke SetBkMode, [xsi].Canvas.hDC, TRANSPARENT
    invoke SetTextColor, [xsi].Canvas.hDC, dColor
    invoke DrawText, [xsi].Canvas.hDC, [xsi].pHead, -1, addr Rct, DT_NOPREFIX or DT_WORDBREAK
    invoke SelectObject, [xsi].Canvas.hDC, hPrevFont
    invoke GdiFlush                                     ;PixelCanvas accesses the bitmap directly
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoMessageBox.Popup
; Purpose:    Show a message box and wait for the answer.
; Arguments:  Arg1: Window HANDLE or zero. Its top-level window is the parent.
;             Arg2: -> NEO_BOX. dChecked receives the state of the check box.
; Return:     eax = ID of the button, zero if it failed.

Method NeoMessageBox.Popup, uses xbx xdi xsi, hOwner:HWND, pBox:PNEO_BOX
  local pObject:POINTER, dResult:DWORD, hPrevFocus:HWND

  m2z dResult
  mov hPrevFocus, $invoke(GetFocus)
  mov xbx, hOwner
  .if xbx != 0
    mov xbx, $invoke(GetAncestor, xbx, GA_ROOT)
  .endif
  mov pObject, $New(NeoMessageBox)
  .if xax != NULL
    mov xsi, xax
    OCall xsi::NeoMessageBox.Init, NULL, xbx, pBox
    .if [xsi].$Obj(NeoMessageBox).hWnd != 0
      mov edi, [xsi].$Obj(NeoMessageBox).dFlags
      and edi, MB_ICONMASK
      invoke MessageBeep, edi
      ;Show gives the focus to the first button
      mov edi, [xsi].$Obj(NeoMessageBox).dDefaultID
      invoke GetDlgItem, [xsi].$Obj(NeoMessageBox).hWnd, edi
      .if xax != 0 && xax != [xsi].$Obj(NeoMessageBox).hButtons
        invoke PostMessage, [xsi].$Obj(NeoMessageBox).hWnd, WM_NEXTDLGCTL, xax, TRUE
      .endif
      mov dResult, $32($OCall(xsi::NeoMessageBox.Show))
      .if [xsi].$Obj(NeoMessageBox).hCheck != 0
        invoke SendMessage, [xsi].$Obj(NeoMessageBox).hCheck, BM_GETCHECK, 0, 0
        mov xcx, pBox
        mov [xcx].NEO_BOX.dChecked, eax
      .endif
    .endif
    Destroy pObject
    .if hPrevFocus != 0
      invoke SetFocus, hPrevFocus
    .endif
  .endif
  mov eax, dResult
MethodEnd

endif
