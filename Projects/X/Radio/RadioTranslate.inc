; ==================================================================================================
; Title:      RadioTranslate.inc
; Author:     G. Friedrich
; Version:    See Radio.asm
; Purpose:    Texts of the program in several languages.
; Notes:      - Same idea as ADE_Translate.inc of the ObjAsm editor: the English text is the key. The
;               program calls AppTrStr with the English text and gets the one in the present language.
;               If there is no translation, it gets its own text back.
;             - All texts are in Radio_Lang.rc, see there how to correct or add one.
;             - A language is loaded when it is used for the first time and kept until the end, so the
;               returned pointers are always valid.
;             - AppTrAgain translates a text that is already on the screen, also if it contains numbers
;               and names. It is used when the user selects another language.
;             - AppTrDialog translates a dialog and makes room for longer texts.
; ==================================================================================================


LANG_COUNT        equ   7
TR_FIRST          equ   10000                           ;ID of the first English text
TR_STEP           equ   1000                            ;Distance to the next language
TR_MAX            equ   999                             ;Texts of a language, number 0 is its name
TR_ARGS           equ   4                               ;Most values in a text
TR_TEXT           equ   512                             ;Longest text on the screen, characters
ROW_ELASTIC       equ   8000h                           ;This control gives the space for the others
ROW_RIGHT         equ   0FFFEh                          ;First ID: the row stays at its right side

TR_ARG struc
  pText           PSTRING     ?
  dLength         DWORD       ?
TR_ARG ends

AppTrAgain        proto :DWORD, :PSTRING, :PSTRING, :DWORD
AppTrBox          proto :HWND, :PSTRING, :PSTRING, :DWORD
AppTrCopy         proto :PSTRING, :PSTRING
AppTrDialog       proto :HWND, :POINTER
AppTrFind         proto :DWORD, :PSTRING
AppTrGet          proto :DWORD, :DWORD
AppTrGrow         proto :HWND, :DWORD
AppTrLang         proto :DWORD
AppTrName         proto :PSTRING
AppTrRow          proto :HWND, :POINTER
AppTrRows         proto :HWND, :POINTER
AppTrStr          proto :PSTRING
AppTrWindow       proto :HWND, :DWORD
TrLoad            proto :DWORD
TrMatch           proto :PSTRING, :PSTRING
TrControl         proto :HWND, :DWORD
TrExtent          proto :HWND, :DWORD
TrWidth           proto :HWND

.const
;Names for "Language" in Radio.ini and the primary language IDs of Windows, in the order of the tables
CStr szTrEN,  "EN"
CStr szTrDE,  "DE"
CStr szTrES,  "ES"
CStr szTrPT,  "PT"
CStr szTrIT,  "IT"
CStr szTrRU,  "RU"
CStr szTrZH,  "ZH"
align @WordSize
TrCodes           POINTER szTrEN, szTrDE, szTrES, szTrPT, szTrIT, szTrRU, szTrZH
TrPrimary         dd    09h, 07h, 0Ah, 16h, 10h, 19h, 04h

.data
align @WordSize
TrTables          POINTER LANG_COUNT dup(NULL)          ;Each: pointers to the texts, then the texts
pTrFormat         PSTRING NULL                          ;Translated format for wsprintf
TrArgs            TR_ARG  TR_ARGS dup({})               ;Values found by TrMatch
cTrName           CHR     MAX_NAME_CHARS dup(0)           ;See AppTrName
align 4
dTrLang           dd    0                               ;Present language
dTrCount          dd    0                               ;Number of English texts

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  TrLoad
; Purpose:    Load the texts of a language.
; Arguments:  Arg1: Language, 0 = English, must be the first one.
; Return:     xax -> Table or NULL.

TrLoad proc uses xbx xdi xsi dLang:DWORD
  local pRes:POINTER, dFirstID:DWORD, dMax:DWORD, dSize:DWORD, dID:DWORD

  mov eax, dLang
  lea xcx, TrTables
  mov xax, [xcx + sizeof(POINTER)*xax]
  .if xax != NULL
    ret
  .endif
  imul eax, dLang, TR_STEP
  add eax, TR_FIRST
  mov dFirstID, eax
  m2m dMax, dTrCount, eax
  .if dLang == 0
    mov dMax, TR_MAX
  .endif

  xor edi, edi                                          ;edi = characters
  xor ebx, ebx
  .while ebx < dMax
    mov eax, dFirstID
    add eax, ebx
    mov dID, eax
    invoke LoadString, hInstance, dID, addr pRes, 0     ;Only returns a pointer to the resource
    .break .if eax == 0 && dLang == 0
    lea edi, [edi + eax + 1]
    inc ebx
  .endw
  mov dMax, ebx
  imul eax, ebx, sizeof(POINTER)
  lea eax, [eax + sizeof(CHR)*edi]
  mov dSize, eax
  MemAlloc dSize, MEM_INIT_ZERO
  .if xax != NULL
    mov xsi, xax
    imul eax, dMax, sizeof(POINTER)
    lea xdi, [xsi + xax]                                ;xdi -> next text
    xor ebx, ebx
    .while ebx < dMax
      mov eax, dFirstID
      add eax, ebx
      mov dID, eax
      invoke LoadString, hInstance, dID, addr pRes, 0
      .if eax != 0
        mov [xsi + sizeof(POINTER)*xbx], xdi
        mov ecx, eax
        mov xdx, pRes
        .while ecx != 0
          mov ax, [xdx]
          mov [xdi], ax
          add xdx, sizeof(CHR)
          add xdi, sizeof(CHR)
          dec ecx
        .endw
        add xdi, sizeof(CHR)                            ;ZTC, the memory is zero
      .endif
      inc ebx
    .endw
    .if dLang == 0
      m2m dTrCount, dMax, eax
    .endif
    mov eax, dLang
    lea xcx, TrTables
    mov [xcx + sizeof(POINTER)*xax], xsi
    mov xax, xsi
  .endif
  ret
TrLoad endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppTrDone
; Purpose:    Release the texts at the end of the program.
; Arguments:  None.
; Return:     Nothing.

AppTrDone proc uses xbx xdi
  mov dTrLang, 0
  xor ebx, ebx
  .while ebx < LANG_COUNT
    lea xcx, TrTables
    mov xdi, [xcx + sizeof(POINTER)*xbx]
    m2z POINTER ptr [xcx + sizeof(POINTER)*xbx]
    .if xdi != NULL
      MemFree xdi
    .endif
    inc ebx
  .endw
  ret
AppTrDone endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppTrLang
; Purpose:    Select a language.
; Arguments:  Arg1: Language.
; Return:     eax = TRUE if it is available.

AppTrLang proc dLang:DWORD
  xor eax, eax
  .if dLang < LANG_COUNT
    invoke TrLoad, 0
    .if xax != NULL
      invoke TrLoad, dLang
      .if xax != NULL
        m2m dTrLang, dLang, eax
        mov eax, TRUE
      .endif
    .endif
  .endif
  ret
AppTrLang endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppTrGet
; Purpose:    Return a text by its number.
; Arguments:  Arg1: Language.
;             Arg2: Number, less than dTrCount.
; Return:     xax -> Text, the English one if there is no translation.

AppTrGet proc dLang:DWORD, dIndex:DWORD
  mov eax, dLang
  lea xcx, TrTables
  mov xax, [xcx + sizeof(POINTER)*xax]
  mov edx, dIndex
  .if xax != NULL
    mov xax, [xax + sizeof(POINTER)*xdx]
  .endif
  .if xax == NULL
    mov xcx, TrTables[0]
    mov xax, [xcx + sizeof(POINTER)*xdx]
  .endif
  ret
AppTrGet endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppTrFind
; Purpose:    Return the number of a text.
; Arguments:  Arg1: Language of the text.
;             Arg2: -> Text.
; Return:     eax = Number or -1.
; Note:       From the end to the begin: some menu items have the same text as a button, but not in all
;             languages. The buttons come later in the table.

AppTrFind proc uses xbx xdi dLang:DWORD, pText:PSTRING
  mov xdi, pText
  mov ebx, dTrCount
  .if xdi != NULL && ebx != 0
    .while TRUE
      dec ebx
      .break .if ebx == 0                               ;The name of the language is no key
      invoke AppTrGet, dLang, ebx
      movzx ecx, CHR ptr [xax]
      .if cx == CHR ptr [xdi]
        invoke StrComp, xax, xdi
        .if eax == 0
          mov eax, ebx
          ret
        .endif
      .endif
    .endw
  .endif
  mov eax, -1
  ret
AppTrFind endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppTrStr
; Purpose:    Translate a text.
; Arguments:  Arg1: -> English text.
; Return:     xax -> Text in the present language, or Arg1 if there is no translation.

AppTrStr proc pText:PSTRING
  .if dTrLang != 0
    invoke AppTrFind, 0, pText
    .if eax != -1
      invoke AppTrGet, dTrLang, eax
      ret
    .endif
  .endif
  mov xax, pText
  ret
AppTrStr endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppTrCopy
; Purpose:    Copy a translated text.
; Arguments:  Arg1: -> Buffer.
;             Arg2: -> English text.
; Return:     Nothing.

AppTrCopy proc pBuffer:PSTRING, pText:PSTRING
  invoke AppTrStr, pText
  invoke StrCopy, pBuffer, xax
  ret
AppTrCopy endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppTrBox
; Purpose:    MessageBox with translated text and title. Windows translates its buttons.
; Arguments:  Like MessageBox.
; Return:     Like MessageBox.

AppTrBox proc uses xbx hOwner:HWND, pText:PSTRING, pTitle:PSTRING, dFlags:DWORD
  mov xbx, $invoke(AppTrStr, pText)
  invoke AppTrStr, pTitle
  invoke MessageBox, hOwner, xbx, xax, dFlags
  ret
AppTrBox endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppTrName
; Purpose:    Translate the name of a device, but only if it was made by this program.
; Arguments:  Arg1: -> Name as in Radio.ini.
; Return:     xax -> Name, valid until the next call.

AppTrName proc uses xbx pName:PSTRING
  local cPart[8]:CHR

  xor ebx, ebx
  invoke StrComp, pName, $OfsCStr("Windows default")
  .if eax != 0
    invoke StrComp, pName, $OfsCStr("Cast device")
  .endif
  .if eax == 0
    invoke AppTrCopy, addr cTrName, pName
  .else
    invoke StrCCopy, addr cPart, pName, 6
    invoke StrComp, addr cPart, $OfsCStr("TV at ")
    .if eax == 0
      mov pTrFormat, $invoke(AppTrStr, $OfsCStr("TV at %s"))
      mov xbx, pName
      add xbx, 6*sizeof(CHR)
      invoke wsprintf, addr cTrName, pTrFormat, xbx
    .else
      invoke StrCCopy, addr cTrName, pName, MAX_NAME_CHARS - 1
    .endif
  .endif
  lea xax, cTrName
  ret
AppTrName endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TrMatch
; Purpose:    Check if a text was made with a format, and find its values.
; Arguments:  Arg1: -> Format with %s, %u, %i and %%.
;             Arg2: -> Text.
; Return:     eax = Number of equal characters + 1, or 0 if it does not match. TrArgs has the values.

TrMatch proc uses xbx xdi xsi pFormat:PSTRING, pText:PSTRING
  local dArgs:DWORD, pStart:PSTRING, dPart:DWORD, dRest:DWORD

  mov xsi, pFormat
  mov xdi, pText
  xor ebx, ebx
  mov dArgs, ebx
  .while TRUE
    movzx eax, CHR ptr [xsi]
    .if eax == 0
      .if CHR ptr [xdi] != 0
        jmp @@Fail
      .endif
      lea eax, [ebx + 1]
      ret
    .elseif eax != "%"
      .if ax != CHR ptr [xdi]
        jmp @@Fail
      .endif
      inc ebx
      add xsi, sizeof(CHR)
      add xdi, sizeof(CHR)
    .else
      movzx ecx, CHR ptr [xsi + sizeof(CHR)]
      add xsi, 2*sizeof(CHR)
      .if ecx == "%"
        .if CHR ptr [xdi] != "%"
          jmp @@Fail
        .endif
        inc ebx
        add xdi, sizeof(CHR)
      .else
        .if dArgs >= TR_ARGS
          jmp @@Fail
        .endif
        mov pStart, xdi
        .if ecx == "s"
          xor eax, eax                                  ;Characters of the format up to the next value
          .while CHR ptr [xsi + sizeof(CHR)*xax] != 0 && CHR ptr [xsi + sizeof(CHR)*xax] != "%"
            inc eax
          .endw
          mov dPart, eax
          movzx ecx, CHR ptr [xsi + sizeof(CHR)*xax]
          .if ecx == 0                                  ;The last part: it is at the end of the text
            invoke StrLength, xdi
            sub eax, dPart
            .if SDWORD ptr eax <= 0
              jmp @@Fail
            .endif
            lea xdi, [xdi + sizeof(CHR)*xax]
          .else
            .if dPart == 0
              jmp @@Fail
            .endif
            .while TRUE                                 ;The first place with this part
              .if CHR ptr [xdi] == 0
                jmp @@Fail
              .endif
              xor ecx, ecx
              .while ecx < dPart
                mov ax, [xsi + sizeof(CHR)*xcx]
                .break .if ax != CHR ptr [xdi + sizeof(CHR)*xcx]
                inc ecx
              .endw
              .break .if ecx == dPart
              add xdi, sizeof(CHR)
            .endw
          .endif
        .else
          .while (CHR ptr [xdi] >= "0" && CHR ptr [xdi] <= "9") || CHR ptr [xdi] == "-"
            add xdi, sizeof(CHR)
          .endw
          .if xdi == pStart
            jmp @@Fail
          .endif
        .endif
        imul eax, dArgs, sizeof(TR_ARG)
        lea xcx, TrArgs
        add xcx, xax
        m2m [xcx].TR_ARG.pText, pStart, xax
        mov xax, xdi
        sub xax, pStart
        shr eax, sizeof(CHR)/2
        mov [xcx].TR_ARG.dLength, eax
        inc dArgs
      .endif
    .endif
  .endw
@@Fail:
  xor eax, eax
  ret
TrMatch endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppTrAgain
; Purpose:    Translate a text of the screen from another language to the present one.
; Arguments:  Arg1: Language of the text.
;             Arg2: -> Text.
;             Arg3: -> Buffer, not the text.
;             Arg4: Size of the buffer in characters.
; Return:     eax = TRUE if done, FALSE: this text is not known, the buffer is not used.

AppTrAgain proc uses xbx xdi xsi dOld:DWORD, pText:PSTRING, pBuffer:PSTRING, dSize:DWORD
  local dBest:DWORD, dIndex:DWORD, pEnd:PSTRING, dArg:DWORD, cPart[128]:CHR

  m2z dBest
  mov dIndex, -1
  mov xcx, pText
  .if CHR ptr [xcx] != 0
    mov ebx, dTrCount
    .while ebx > 1
      dec ebx
      invoke AppTrGet, dOld, ebx
      invoke TrMatch, xax, pText
      .if eax > dBest                                   ;The one with the fewest open parts
        mov dBest, eax
        mov dIndex, ebx
      .endif
    .endw
  .endif
  .if dIndex == -1
    xor eax, eax
    ret
  .endif
  invoke AppTrGet, dOld, dIndex
  invoke TrMatch, xax, pText                            ;Its values again

  mov xsi, $invoke(AppTrGet, dTrLang, dIndex)
  mov xdi, pBuffer
  mov eax, dSize
  lea xax, [xdi + sizeof(CHR)*xax - sizeof(CHR)]
  mov pEnd, xax
  m2z dArg
  .while CHR ptr [xsi] != 0 && xdi < pEnd
    movzx eax, CHR ptr [xsi]
    add xsi, sizeof(CHR)
    .if eax == "%"
      movzx eax, CHR ptr [xsi]
      add xsi, sizeof(CHR)
      .if eax != "%"
        mov ecx, eax                                    ;ecx = kind
        imul eax, dArg, sizeof(TR_ARG)
        lea xdx, TrArgs
        add xdx, xax
        inc dArg
        mov xbx, [xdx].TR_ARG.pText
        mov edx, [xdx].TR_ARG.dLength
        .if ecx == "s" && edx < lengthof(cPart)         ;Also this may be a text of the program
          mov dBest, edx
          imul eax, edx, sizeof(CHR)
          invoke MemClone, addr cPart, xbx, eax
          mov eax, dBest
          m2z cPart[sizeof(CHR)*xax]
          invoke StrLScan, addr cPart, " "              ;One word can be the name of a device
          .if xax != NULL
            invoke AppTrFind, dOld, addr cPart
            .if eax != -1
              mov xbx, $invoke(AppTrGet, dTrLang, eax)
              mov dBest, $32($invoke(StrLength, xbx))
            .endif
          .endif
          mov edx, dBest
        .endif
        .while edx != 0 && xdi < pEnd
          mov ax, [xbx]
          mov [xdi], ax
          add xbx, sizeof(CHR)
          add xdi, sizeof(CHR)
          dec edx
        .endw
        .continue
      .endif
    .endif
    mov [xdi], ax
    add xdi, sizeof(CHR)
  .endw
  m2z CHR ptr [xdi]
  mov eax, TRUE
  ret
AppTrAgain endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TrControl
; Purpose:    Translate the text of a window.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: Language of its text.
; Return:     Nothing.

TrControl proc hCtl:HWND, dOld:DWORD
  local cText[TR_TEXT]:CHR, cNew[TR_TEXT]:CHR

  invoke GetWindowText, hCtl, addr cText, lengthof(cText)
  .if eax != 0
    invoke AppTrAgain, dOld, addr cText, addr cNew, lengthof(cNew)
    .if eax != FALSE
      invoke SetWindowText, hCtl, addr cNew
    .endif
  .endif
  ret
TrControl endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppTrWindow
; Purpose:    Translate the labels, the buttons and the names of the lists of a dialog.
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: Language of the texts.
; Return:     Nothing.

AppTrWindow proc uses xbx hDlg:HWND, dOld:DWORD
  local cClass[32]:CHR

  mov xbx, $invoke(GetWindow, hDlg, GW_CHILD)
  .while xbx != 0
    invoke GetClassName, xbx, addr cClass, lengthof(cClass)
    invoke StrIComp, addr cClass, $OfsCStr("Static")
    .if eax != 0
      invoke StrIComp, addr cClass, $OfsCStr("Button")
      .if eax != 0
        invoke StrIComp, addr cClass, $OfsCStr("SysListView32")
      .endif
    .endif
    .if eax == 0
      invoke TrControl, xbx, dOld
    .endif
    mov xbx, $invoke(GetWindow, xbx, GW_HWNDNEXT)
  .endw
  ret
AppTrWindow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TrExtent
; Purpose:    Measure the text of a control.
; Arguments:  Arg1: Control HANDLE.
;             Arg2: Width for several lines, 0 = one line.
; Return:     eax = Width, ecx = height in pixels.

TrExtent proc uses xbx xdi hCtl:HWND, dWidth:DWORD
  local Rct:RECT, cText[TR_TEXT]:CHR, hDC:HDC

  invoke GetWindowText, hCtl, addr cText, lengthof(cText)
  mov hDC, $invoke(GetDC, hCtl)
  invoke SendMessage, hCtl, WM_GETFONT, 0, 0
  mov xbx, $invoke(SelectObject, hDC, xax)
  invoke SetRectEmpty, addr Rct
  m2m Rct.right, dWidth, eax
  mov edi, DT_CALCRECT or DT_SINGLELINE
  .if dWidth != 0
    mov edi, DT_CALCRECT or DT_WORDBREAK
  .endif
  invoke DrawText, hDC, addr cText, -1, addr Rct, edi
  invoke SelectObject, hDC, xbx
  invoke ReleaseDC, hCtl, hDC
  mov eax, Rct.right
  mov ecx, Rct.bottom
  ret
TrExtent endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TrWidth
; Purpose:    Return the width that a label or a button needs for its text.
; Arguments:  Arg1: Control HANDLE.
; Return:     eax = Pixels.

TrWidth proc uses xbx xdi hCtl:HWND
  local cClass[32]:CHR

  invoke TrExtent, hCtl, 0
  mov ebx, eax
  mov edi, ecx                                          ;Height of the text, follows the scaling
  invoke GetClassName, hCtl, addr cClass, lengthof(cClass)
  invoke StrIComp, addr cClass, $OfsCStr("Button")
  .if eax == 0
    invoke GetWindowLong, hCtl, GWL_STYLE
    and eax, BS_TYPEMASK
    add ebx, edi
    .if eax > BS_DEFPUSHBUTTON                          ;Space for the box, too
      shr edi, 1
      add ebx, edi
    .endif
  .else
    add ebx, 6
  .endif
  mov eax, ebx
  ret
TrWidth endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppTrRow
; Purpose:    Make the controls of a row wide enough for their texts. Nothing gets smaller than it is.
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: -> WORD IDs from left to right, 0 = end. ROW_ELASTIC marks the control that gives the
;                      space. Without it, the others move to the right, or to the left if the first WORD
;                      is ROW_RIGHT.
; Return:     Nothing.

AppTrRow proc uses xbx xdi xsi hDlg:HWND, pRow:POINTER
  local Rct:RECT, dSum:DWORD, dRight:DWORD, dShift:DWORD, dGrow:DWORD, hCtl:HWND, dRound:DWORD

  mov dRight, FALSE
  mov xsi, pRow
  .if WORD ptr [xsi] == ROW_RIGHT
    mov dRight, TRUE
    add xsi, sizeof(WORD)
  .endif
  m2z dSum
  m2z dShift
  m2z dRound
  .while dRound < 2                                     ;First round: sum. Second round: move
    mov xdi, xsi
    .while WORD ptr [xdi] != 0
      movzx ebx, WORD ptr [xdi]
      and ebx, not ROW_ELASTIC
      mov hCtl, $invoke(GetDlgItem, hDlg, ebx)
      invoke GetWindowRect, hCtl, addr Rct
      invoke MapWindowPoints, HWND_DESKTOP, hDlg, addr Rct, 2
      mov eax, Rct.left
      sub Rct.right, eax                                ;Width
      mov eax, Rct.top
      sub Rct.bottom, eax                               ;Height
      m2z dGrow
      .if WORD ptr [xdi] & ROW_ELASTIC
        .if dRound != 0
          mov eax, dSum
          neg eax
          mov dGrow, eax
        .endif
      .else
        invoke TrWidth, hCtl
        sub eax, Rct.right
        .if SDWORD ptr eax > 0
          mov dGrow, eax
        .endif
      .endif
      .if dRound == 0
        mov eax, dGrow
        add dSum, eax
      .else
        mov eax, Rct.left
        add eax, dShift
        .if dRight != FALSE
          sub eax, dSum
        .endif
        mov ecx, Rct.right
        add ecx, dGrow
        mov Rct.left, eax
        mov Rct.right, ecx
        invoke SetWindowPos, hCtl, 0, Rct.left, Rct.top, Rct.right, Rct.bottom, \
                             SWP_NOZORDER or SWP_NOACTIVATE
        mov eax, dGrow
        add dShift, eax
      .endif
      add xdi, sizeof(WORD)
    .endw
    .break .if dSum == 0
    inc dRound
  .endw
  ret
AppTrRow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppTrGrow
; Purpose:    Make a label high enough for its text. All below goes down and the dialog gets higher.
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: Control ID.
; Return:     Nothing.

AppTrGrow proc uses xbx xdi hDlg:HWND, dID:DWORD
  local Rct:RECT, Pos:RECT, hCtl:HWND

  mov hCtl, $invoke(GetDlgItem, hDlg, dID)
  invoke GetWindowRect, hCtl, addr Rct
  mov eax, Rct.right
  sub eax, Rct.left
  invoke TrExtent, hCtl, eax
  mov edi, ecx
  add edi, Rct.top
  sub edi, Rct.bottom                                   ;edi = missing height
  .if SDWORD ptr edi > 0
    mov xbx, $invoke(GetWindow, hDlg, GW_CHILD)
    .while xbx != 0
      invoke GetWindowRect, xbx, addr Pos
      mov eax, Pos.top
      .if xbx == hCtl
        mov eax, Pos.right
        sub eax, Pos.left
        mov ecx, Pos.bottom
        sub ecx, Pos.top
        add ecx, edi
        mov Pos.right, eax
        mov Pos.bottom, ecx
        invoke SetWindowPos, xbx, 0, 0, 0, Pos.right, Pos.bottom, SWP_NOMOVE or SWP_NOZORDER or SWP_NOACTIVATE
      .elseif SDWORD ptr eax >= Rct.bottom
        invoke MapWindowPoints, HWND_DESKTOP, hDlg, addr Pos, 2
        add Pos.top, edi
        invoke SetWindowPos, xbx, 0, Pos.left, Pos.top, 0, 0, SWP_NOSIZE or SWP_NOZORDER or SWP_NOACTIVATE
      .endif
      mov xbx, $invoke(GetWindow, xbx, GW_HWNDNEXT)
    .endw
    invoke GetWindowRect, hDlg, addr Pos
    mov eax, Pos.left
    sub Pos.right, eax
    mov eax, Pos.top
    sub Pos.bottom, eax
    add Pos.bottom, edi
    invoke SetWindowPos, hDlg, 0, 0, 0, Pos.right, Pos.bottom, SWP_NOMOVE or SWP_NOZORDER or SWP_NOACTIVATE
  .endif
  ret
AppTrGrow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppTrRows
; Purpose:    Fit several rows. Can be called again, for example after a change of the scaling.
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: -> Rows for AppTrRow, one after the other, 0 = end.
; Return:     Nothing.

AppTrRows proc uses xbx hDlg:HWND, pRows:POINTER
  mov xbx, pRows
  .while WORD ptr [xbx] != 0
    invoke AppTrRow, hDlg, xbx
    .while WORD ptr [xbx] != 0
      add xbx, sizeof(WORD)
    .endw
    add xbx, sizeof(WORD)
  .endw
  ret
AppTrRows endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppTrDialog
; Purpose:    Translate a new dialog and fit its rows.
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: -> Rows, see AppTrRows. Can be NULL.
; Return:     Nothing.

AppTrDialog proc hDlg:HWND, pRows:POINTER
  invoke TrControl, hDlg, 0
  invoke AppTrWindow, hDlg, 0
  .if pRows != NULL
    invoke AppTrRows, hDlg, pRows
  .endif
  ret
AppTrDialog endp
