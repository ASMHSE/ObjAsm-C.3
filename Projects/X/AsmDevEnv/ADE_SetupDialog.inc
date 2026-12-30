; ==================================================================================================
; Title:      ADE_SetupDialog.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment - setup dialog (File > Setup) to edit the
;             settings of ADE.ini (Res\ADE_SetupDlg.rc).
; Notes:      - One tab per logical group: General, Solution Manager, File types and one tab per
;               editor type (ASM, RES, TXT, OUT = output pane), all made by the same SetupPage object.
;               The tab GitHub has the colors of the Changes window and the blocked folders.
;             - Each page has a table of SETUPITEMs: INI section + key <=> control(s). The editor
;               pages use the same table, their section names get the prefix "ASM ", "RES " or
;               "TXT ".
;             - Only changed values are written (formats are compared after normalization), so the
;               layout and the comments of ADE.ini are kept.
;             - The changes take effect after a restart of ADE (keys, colors and print font size at
;               once, see Application.ColorsReload).
;             - Long lists (keywords, folding and autocomplete rules) are edited in ADE.ini itself:
;               the buttons save the changes, close the dialog and open ADE.ini at the section.
; ==================================================================================================


;Controls of DIALOGSETUP (see Res\ADE_SetupDlg.rc)
IDC_SETUP_NOTE      equ   1001
IDC_SETUP_OPENINI   equ   1002
;IDC_SETUP_JUMP (dialog result: open ADE.ini) is defined in ADE_Main.inc
IDC_SETUP_TAB       equ   100

;SETUPITEM kinds
SIK_END             equ   0
SIK_EDIT            equ   1                             ;Edit control, text as is
SIK_CHECK           equ   2                             ;Check box, ON/OFF, xExtra = TRUE: missing = ON
SIK_COMBO           equ   3                             ;Drop down list, xExtra -> choices
SIK_COLOR           equ   4                             ;Color button, RRR:GGG:BBB
SIK_STYLE           equ   5                             ;Fore (+0), back (+1, optional), B/I/U (+2..+4)
SIK_COLORLIST       equ   6                             ;xExtra color buttons, comma separated
SIK_FONT            equ   7                             ;Font button, "Name,Size"
SIK_ALIGN           equ   8                             ;Check box (+0) + edit (+1): "ON,57,101"
SIK_KEYLIST         equ   9                             ;Multiline edit <=> keys pKey & N, N >= xExtra
SIK_FTLIST          equ   10                            ;As SIK_KEYLIST, file types in sorted columns

SIK_FOLDERS         equ   11                            ;List box, folders separated by | (ADE_GitHub.inc)

SUP_FT_MAX          equ   256                           ;File types shown in the setup
SUP_FT_EXT_COL      equ   10                            ;Column width of the extension
SUP_FT_TYPE_COL     equ   7                             ;Column width of the content type

SETUPITEM struct
  dKind             DWORD     ?
  dCtlID            DWORD     ?
  pSection          PSTRING   ?                         ;Section (or its suffix on editor pages)
  pKey              PSTRING   ?                         ;Key (SIK_KEYLIST: key prefix)
  xExtra            XWORD     ?
SETUPITEM ends
PSETUPITEM typedef ptr SETUPITEM

;Color button data (GWLP_USERDATA)
SCB_SET             equ   BIT24                         ;A color is set (otherwise: default)
SCB_OPTIONAL        equ   BIT25                         ;Right click => default

SETUP_VALUE_CHARS   equ   1024
SETUP_LIST_CHARS    equ   32768                         ;Multiline lists

.const
CStr szSupGroups,       "Groups"
CStr szSupSlnGroups,    "SolutionGroups"
CStr szSupFileTypes,    "File Types"
CStr szSupEditor,       "Editor"
CStr szSupSelBar,       "Selection Bar"
CStr szSupStatus,       "Status Panel"
CStr szSupKeywords,     "Keywords"
CStr szSupFolding,      "Folding Rules"
CStr szSupAutocomplete, "Autocomplete Rules"
CStr szSupZero,         "0"
CStr szSupFT,           "FT"
CStr szSupOn,           "ON"
CStr szSupOff,          "OFF"
CStr szSupBold,         "BOLD"
CStr szSupItalic,       "ITALIC"
CStr szSupUnderline,    "UNDERLINE"

CStr szSupEN,           "EN"
CStr szSupDE,           "DE"
CStr szSupIT,           "IT"
CStr szSupRU,           "RU"
CStr szSupES,           "ES"
CStr szSupZH,           "ZH"
CStr szSupASM,          "ASM"
CStr szSupRES,          "RES"
CStr szSupTXT,          "TXT"
CStr szSupCRLF,         "CRLF"
CStr szSupTemp,         "Temp"
CStr szSupSolution,     "Solution"
CStr szSupProject,      "Project"
CStr szSupLF,           "LF"
CStr szSupCR,           "CR"
CStr szSupNULL,         "NULL"
CStr szSupLeft,         "Left"
CStr szSupRight,        "Right"
CStr szGitSection,      "GitHub"
CStr szGitKeyBlocked,   "Blocked"
CStr szGitKeyAddBack,   "AddedBackground"
CStr szGitKeyAddSign,   "AddedSign"
CStr szGitKeyDelBack,   "RemovedBackground"
CStr szGitKeyDelSign,   "RemovedSign"
CStr szGitKeyLineBack,  "LineBarBackground"
CStr szGitKeyLineText,  "LineBarText"

;Choices of the drop down lists: NULL terminated arrays of string pointers
align ALIGN_DATA
SupLanguages        POINTER   offset szSupEN, offset szSupDE, offset szSupIT, offset szSupRU, \
                              offset szSupES, offset szSupZH, NULL
SupFileTypes        POINTER   offset szSupASM, offset szSupRES, offset szSupTXT, NULL
SupTerminations     POINTER   offset szSupCRLF, offset szSupLF, offset szSupCR, offset szSupNULL, NULL
SupOutLocations     POINTER   offset szSupProject, offset szSupSolution, offset szSupTemp, NULL
SupSlnAligns        POINTER   offset szSupLeft, offset szSupRight, NULL
SupTouchModes       POINTER   offset szTouchAuto, offset szTouchOn, offset szTouchOff, NULL

SetupItem macro Kind:req, CtlID:req, Section:req, Key:req, Extra:=<0>
  DWORD     Kind                                        ;SETUPITEM.dKind
  DWORD     CtlID                                       ;SETUPITEM.dCtlID
  POINTER   offset Section                              ;SETUPITEM.pSection
  POINTER   offset Key                                  ;SETUPITEM.pKey
  XWORD     Extra                                       ;SETUPITEM.xExtra
endm

SetupItemEnd macro
  BYTE      sizeof(SETUPITEM) dup(0)                    ;dKind = SIK_END
endm

.data
dSupStartTab        DWORD     0                         ;Tab shown first (IDX), reset after use

align ALIGN_DATA
SupGitHubItems label SETUPITEM
  SetupItem SIK_COLOR,     1701, szGitSection, szGitKeyAddBack, TRUE
  SetupItem SIK_COLOR,     1702, szGitSection, szGitKeyAddSign, TRUE
  SetupItem SIK_COLOR,     1703, szGitSection, szGitKeyDelBack, TRUE
  SetupItem SIK_COLOR,     1704, szGitSection, szGitKeyDelSign, TRUE
  SetupItem SIK_COLOR,     1705, szGitSection, szGitKeyLineBack, TRUE
  SetupItem SIK_COLOR,     1706, szGitSection, szGitKeyLineText, TRUE
  SetupItem SIK_FOLDERS,   1710, szGitSection, szGitKeyBlocked
  SetupItemEnd

SupGeneralItems label SETUPITEM
  SetupItem SIK_COMBO,     1101, szAppSection, szLanguage, <offset SupLanguages>
  SetupItem SIK_COMBO,     1102, szAppSection, szNewFileTypeDefault, <offset SupFileTypes>
  SetupItem SIK_EDIT,      1103, szAppSection, szMruSize
  SetupItem SIK_COMBO,     1108, szAppSection, szOutputLocation, <offset SupOutLocations>
  SetupItem SIK_COMBO,     1109, szAppSection, szTouchMode, <offset SupTouchModes>
  SetupItem SIK_EDIT,      1104, szAppSection, szBackupIntv
  SetupItem SIK_EDIT,      1105, szAppSection, szBackupDir
  SetupItem SIK_EDIT,      1107, szAppSection, szPrintFontSize
  SetupItemEnd

SupSolutionItems label SETUPITEM
  SetupItem SIK_COLORLIST, 1201, szAppSection, szSlnMgrColors, 3
  SetupItem SIK_EDIT,      1204, szAppSection, szSlnMgrWidth
  SetupItem SIK_COMBO,     1208, szAppSection, szSlnMgrAlign, <offset SupSlnAligns>
  SetupItem SIK_EDIT,      1205, szSupGroups, szSupZero      ;Default project name
  SetupItem SIK_KEYLIST,   1206, szSupGroups, szSupEmpty, 1  ;Project groups 1..n
  SetupItem SIK_KEYLIST,   1207, szSupSlnGroups, szSupEmpty, 0
  SetupItemEnd

SupFileTypeItems label SETUPITEM
  SetupItem SIK_FTLIST,    1301, szSupFileTypes, szSupFT, 1
  SetupItem SIK_EDIT,      1302, szSupFileTypes, szPerceived
  SetupItemEnd

SupEditorItems label SETUPITEM
  SetupItem SIK_FONT,      1401, szSupEditor, szFont
  SetupItem SIK_COLOR,     1402, szSupEditor, szBackground
  SetupItem SIK_CHECK,     1403, szSupEditor, szSyntaxColors, TRUE
  SetupItem SIK_STYLE,     1410, szSupEditor, szRegular
  SetupItem SIK_STYLE,     1420, szSupEditor, szSelect
  SetupItem SIK_STYLE,     1430, szSupEditor, szHighlight
  SetupItem SIK_STYLE,     1440, szSupEditor, szQuote
  SetupItem SIK_STYLE,     1450, szSupEditor, szComment
  SetupItem SIK_STYLE,     1460, szSupEditor, szNumber
  SetupItem SIK_STYLE,     1470, szSupEditor, szOperator
  SetupItem SIK_EDIT,      1480, szSupEditor, szLineSpace
  SetupItem SIK_EDIT,      1481, szSupEditor, szTabWidth
  SetupItem SIK_CHECK,     1482, szSupEditor, szTab2Spaces
  SetupItem SIK_CHECK,     1483, szSupEditor, szDrawBlanks
  SetupItem SIK_ALIGN,     1484, szSupEditor, szAlignmentLines
  SetupItem SIK_COLOR,     1486, szSupEditor, szAlignmentLinesColor
  SetupItem SIK_CHECK,     1487, szSupEditor, szRevHorzMouseWheelRot
  SetupItem SIK_CHECK,     1488, szSupEditor, szRevVertMouseWheelRot
  SetupItem SIK_COMBO,     1489, szSupEditor, szLineTermination, <offset SupTerminations>
  SetupItem SIK_FONT,      1490, szSupSelBar, szFont
  SetupItem SIK_STYLE,     1500, szSupSelBar, szRegular
  SetupItem SIK_STYLE,     1510, szSupSelBar, szSelect
  SetupItem SIK_COLORLIST, 1520, szSupSelBar, szBookmarkColors, 3
  SetupItem SIK_COLORLIST, 1525, szSupSelBar, szChangeColors, 2
  SetupItem SIK_FONT,      1530, szSupStatus, szFont
  SetupItem SIK_STYLE,     1540, szSupStatus, szRegular
  SetupItemEnd

SupCustColors       COLORREF  16 dup(00FFFFFFh)         ;ChooseColor custom colors

.data?
cSetupJumpSection   CHR   64 dup(?)                     ;"[ASM Keywords]" or "" (top of ADE.ini)
szSupEmpty          CHR   2 dup(?)                      ;Empty string (zero initialized)
hSupFtFont          HFONT ?                             ;Fixed pitch font of the file type list

.code

; ==================================================================================================
;    Helpers
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  SupSkipBlanks
; Purpose:    Skip blanks and TABs.
; Arguments:  Arg1: -> String.
; Return:     xax -> First other char.

SupSkipBlanks proc pStr:PSTRING
  mov xax, pStr
  .while CHR ptr [xax] == " " || CHR ptr [xax] == 9
    add xax, sizeof(CHR)
  .endw
  ret
SupSkipBlanks endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SupParseNum
; Purpose:    Read a decimal number.
; Arguments:  Arg1: -> String.
; Return:     eax = Value, ecx = Number of digits, xdx -> Char after the digits.

SupParseNum proc uses xbx pStr:PSTRING
  xor eax, eax
  xor ecx, ecx
  mov xdx, pStr
  .while TRUE
    movzx ebx, CHR ptr [xdx]
    .break .if ebx < "0" || ebx > "9"
    imul eax, eax, 10
    sub ebx, "0"
    add eax, ebx
    inc ecx
    add xdx, sizeof(CHR)
  .endw
  ret
SupParseNum endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SupParseColor
; Purpose:    Read a color "RRR:GGG:BBB" (blanks allowed before).
; Arguments:  Arg1: -> String.
; Return:     eax = COLORREF, ecx = TRUE if a color was found, xdx -> Char after it.

SupParseColor proc uses xbx xdi pStr:PSTRING
  local dColor:DWORD, dShift:DWORD

  invoke SupSkipBlanks, pStr
  mov xdi, xax
  mov dColor, 0
  mov dShift, 0
  xor ebx, ebx                                          ;Components found
  .while ebx < 3
    invoke SupParseNum, xdi
    .break .if ecx == 0
    mov xdi, xdx
    .if eax > 255
      mov eax, 255
    .endif
    mov ecx, dShift
    shl eax, cl
    or dColor, eax
    add dShift, 8
    inc ebx
    .break .if ebx == 3
    .break .if CHR ptr [xdi] != ":"
    add xdi, sizeof(CHR)
  .endw
  xor ecx, ecx
  .if ebx == 3
    inc ecx
  .endif
  mov eax, dColor
  mov xdx, xdi
  ret
SupParseColor endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SupFmtColor
; Purpose:    Write a color as "RRR:GGG:BBB".
; Arguments:  Arg1: -> Destination.
;             Arg2: COLORREF.
; Return:     xax -> ZTC.

SupFmtColor proc uses xbx xdi pDest:PSTRING, dColor:DWORD
  mov xdi, pDest
  xor ebx, ebx
  .while ebx < 3
    .if ebx != 0
      mov CHR ptr [xdi], ":"
      add xdi, sizeof(CHR)
    .endif
    mov eax, dColor
    lea ecx, [8*ebx]
    shr eax, cl
    and eax, 0FFh
    xor edx, edx
    mov ecx, 100
    div ecx
    add eax, "0"
    mov CHR ptr [xdi], $SubReg(xax, sizeof(CHR))
    mov eax, edx
    xor edx, edx
    mov ecx, 10
    div ecx
    add eax, "0"
    mov CHR ptr [xdi + sizeof(CHR)], $SubReg(xax, sizeof(CHR))
    add edx, "0"
    mov CHR ptr [xdi + 2*sizeof(CHR)], $SubReg(xdx, sizeof(CHR))
    add xdi, 3*sizeof(CHR)
    inc ebx
  .endw
  mov CHR ptr [xdi], 0
  mov xax, xdi
  ret
SupFmtColor endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SupHasWord
; Purpose:    Check if a string contains an upper case ASCII word (case insensitive).
; Arguments:  Arg1: -> String.
;             Arg2: -> Word (upper case).
; Return:     eax = TRUE if found.

SupHasWord proc uses xbx xdi xsi pStr:PSTRING, pWord:PSTRING
  mov xsi, pStr
  .while CHR ptr [xsi] != 0
    mov xbx, xsi
    mov xdi, pWord
    .while TRUE
      movzx eax, CHR ptr [xdi]
      .if eax == 0
        mov eax, TRUE                                   ;Whole word matched
        ret
      .endif
      movzx ecx, CHR ptr [xbx]
      .if ecx >= "a" && ecx <= "z"
        sub ecx, "a" - "A"
      .endif
      .break .if ecx != eax
      add xbx, sizeof(CHR)
      add xdi, sizeof(CHR)
    .endw
    add xsi, sizeof(CHR)
  .endw
  xor eax, eax
  ret
SupHasWord endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SupFmtStyle
; Purpose:    Write a text style "Fore,Back,Emphasis" (empty back = default background).
; Arguments:  Arg1: -> Destination.
;             Arg2: Fore color (SCB_SET if set).
;             Arg3: Back color (SCB_SET if set).
;             Arg4: Emphasis bits (1 = BOLD, 2 = ITALIC, 4 = UNDERLINE).
; Return:     Nothing.

SupFmtStyle proc uses xbx pDest:PSTRING, dFore:DWORD, dBack:DWORD, dEmph:DWORD
  local dSep:DWORD, dColor:DWORD

  mov xbx, pDest
  mov CHR ptr [xbx], 0
  .ifBitSet dFore, SCB_SET
    mov eax, dFore
    and eax, 0FFFFFFh
    mov dColor, eax
    invoke SupFmtColor, xbx, dColor
    mov xbx, xax
  .endif
  mov CHR ptr [xbx], ","
  add xbx, sizeof(CHR)
  mov CHR ptr [xbx], 0
  .ifBitSet dBack, SCB_SET
    mov eax, dBack
    and eax, 0FFFFFFh
    mov dColor, eax
    invoke SupFmtColor, xbx, dColor
    mov xbx, xax
  .endif
  mov CHR ptr [xbx], ","
  add xbx, sizeof(CHR)
  mov CHR ptr [xbx], 0
  mov dSep, FALSE
  .ifBitSet dEmph, BIT00
    invoke StrECopy, xbx, addr szSupBold
    mov xbx, xax
    mov dSep, TRUE
  .endif
  .ifBitSet dEmph, BIT01
    .if dSep != FALSE
      mov CHR ptr [xbx], "|"
      add xbx, sizeof(CHR)
    .endif
    invoke StrECopy, xbx, addr szSupItalic
    mov xbx, xax
    mov dSep, TRUE
  .endif
  .ifBitSet dEmph, BIT02
    .if dSep != FALSE
      mov CHR ptr [xbx], "|"
      add xbx, sizeof(CHR)
    .endif
    invoke StrECopy, xbx, addr szSupUnderline
  .endif
  ret
SupFmtStyle endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SupParseStyle
; Purpose:    Read a text style "Fore,Back,Emphasis".
; Arguments:  Arg1: -> String.
;             Arg2: -> DWORD: fore color (SCB_SET if found).
;             Arg3: -> DWORD: back color (SCB_SET if found).
;             Arg4: -> DWORD: emphasis bits.
; Return:     Nothing.

SupParseStyle proc uses xbx xdi pStr:PSTRING, pFore:POINTER, pBack:POINTER, pEmph:POINTER
  mov xdi, pStr
  xor eax, eax
  mov xcx, pFore
  mov [xcx], eax
  mov xcx, pBack
  mov [xcx], eax
  mov xcx, pEmph
  mov [xcx], eax
  invoke SupParseColor, xdi
  .if ecx != FALSE
    or eax, SCB_SET
    mov xcx, pFore
    mov [xcx], eax
  .endif
  mov xdi, xdx
  invoke SupSkipBlanks, xdi
  mov xdi, xax
  .if CHR ptr [xdi] == ","
    add xdi, sizeof(CHR)
    invoke SupParseColor, xdi
    .if ecx != FALSE
      or eax, SCB_SET
      mov xcx, pBack
      mov [xcx], eax
      mov xdi, xdx
    .endif
    invoke SupSkipBlanks, xdi
    mov xdi, xax
    .if CHR ptr [xdi] == ","
      add xdi, sizeof(CHR)
      xor ebx, ebx
      invoke SupHasWord, xdi, addr szSupBold
      .if eax != FALSE
        or ebx, BIT00
      .endif
      invoke SupHasWord, xdi, addr szSupItalic
      .if eax != FALSE
        or ebx, BIT01
      .endif
      invoke SupHasWord, xdi, addr szSupUnderline
      .if eax != FALSE
        or ebx, BIT02
      .endif
      mov xcx, pEmph
      mov [xcx], ebx
    .endif
  .endif
  ret
SupParseStyle endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SupColorSet / SupColorGet
; Purpose:    Set or get the color of a color button (GWLP_USERDATA: COLORREF + SCB_xxx flags).

SupColorSet proc uses xbx hDlg:HWND, dCtlID:DWORD, dValue:DWORD
  local xValue:XWORD

  invoke GetDlgItem, hDlg, dCtlID
  .if xax != 0
    mov xbx, xax
    mov eax, dValue                                     ;Zero extended
    mov xValue, xax
    invoke SetWindowLongPtr, xbx, GWLP_USERDATA, xValue
    invoke InvalidateRect, xbx, NULL, TRUE
  .endif
  ret
SupColorSet endp

SupColorGet proc hDlg:HWND, dCtlID:DWORD
  invoke GetDlgItem, hDlg, dCtlID
  .if xax != 0
    invoke GetWindowLongPtr, xax, GWLP_USERDATA
  .endif
  ret
SupColorGet endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SupCheck
; Purpose:    Set a check box.
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: Control ID.
;             Arg3: TRUE to check it.
; Return:     Nothing.

SupCheck proc hDlg:HWND, dCtlID:DWORD, dState:DWORD
  .if dState != FALSE
    mov dState, BST_CHECKED
  .else
    mov dState, BST_UNCHECKED
  .endif
  invoke CheckDlgButton, hDlg, dCtlID, dState
  ret
SupCheck endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SupIsChecked
; Purpose:    Read a check box.
; Return:     eax = TRUE if checked.

SupIsChecked proc hDlg:HWND, dCtlID:DWORD
  invoke IsDlgButtonChecked, hDlg, dCtlID
  .if eax == BST_CHECKED
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
  ret
SupIsChecked endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SupIniFile
; Purpose:    Get the full name of ADE.ini.
; Return:     xax -> File name.

SupIniFile proc
  mov xax, $ObjTmpl(Application).pIniFile
  .if xax == NULL
    lea xax, szConfigurationFile
  .endif
  ret
SupIniFile endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SupSection
; Purpose:    Build the section name of an item ("ASM Editor" on the editor pages).
; Arguments:  Arg1: -> Prefix or NULL.
;             Arg2: -> SETUPITEM.
;             Arg3: -> Buffer (64 CHRs).
; Return:     Nothing.

SupSection proc uses xbx pPrefix:PSTRING, pItem:POINTER, pBuffer:PSTRING
  mov xbx, pBuffer
  mov CHR ptr [xbx], 0
  .if pPrefix != NULL
    invoke StrECopy, xbx, pPrefix
    mov xbx, xax
    mov CHR ptr [xbx], " "
    add xbx, sizeof(CHR)
  .endif
  mov xcx, pItem
  m2m pItem, [xcx].SETUPITEM.pSection, xax              ;Reused: -> section (suffix)
  invoke StrCopy, xbx, pItem
  ret
SupSection endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SupReadValue
; Purpose:    Read a value of ADE.ini (trimmed).
; Arguments:  Arg1: -> Section.
;             Arg2: -> Key.
;             Arg3: -> Buffer.
;             Arg4: Buffer size in CHRs.
; Return:     Nothing.

SupReadValue proc pSection:PSTRING, pKey:PSTRING, pBuffer:PSTRING, dChars:DWORD
  local pIni:PSTRING

  mov pIni, $invoke(SupIniFile)
  invoke GetPrivateProfileString, pSection, pKey, addr szSupEmpty, pBuffer, dChars, pIni
  invoke StrLRTrim, pBuffer, pBuffer
  ret
SupReadValue endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SupWriteIfChanged
; Purpose:    Write a value if it differs from the (normalized) current value.
; Arguments:  Arg1: -> Section.
;             Arg2: -> Key.
;             Arg3: -> New value.
;             Arg4: -> Normalized current value.
; Return:     Nothing.

SupWriteIfChanged proc pSection:PSTRING, pKey:PSTRING, pNew:PSTRING, pOld:PSTRING
  local pIni:PSTRING

  invoke StrComp, pNew, pOld
  .if eax != 0
    mov pIni, $invoke(SupIniFile)
    invoke WritePrivateProfileString, pSection, pKey, pNew, pIni
  .endif
  ret
SupWriteIfChanged endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SupNumberedKey
; Purpose:    Build a numbered key name (prefix & number).
; Arguments:  Arg1: -> Buffer (32 CHRs).
;             Arg2: -> Prefix.
;             Arg3: Number.
; Return:     Nothing.

SupNumberedKey proc uses xdi pBuffer:PSTRING, pPrefix:PSTRING, dNumber:DWORD
  invoke StrCopy, pBuffer, pPrefix
  invoke StrLength, pBuffer
  mov xdi, pBuffer
  lea xdi, [xdi + sizeof(CHR)*xax]
  WriteF xdi, "¦UD", dNumber
  ret
SupNumberedKey endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SupListLoad
; Purpose:    Load numbered keys into a multiline edit control, one per line.
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: -> SETUPITEM.
;             Arg3: -> Section.
; Return:     Nothing.

SupListLoad proc uses xbx xdi xsi hDlg:HWND, pItem:POINTER, pSection:PSTRING
  local cKey[32]:CHR, cValue[SETUP_VALUE_CHARS]:CHR, dNumber:DWORD, pText:POINTER

  mov xsi, pItem
  MemAlloc SETUP_LIST_CHARS*sizeof(CHR)
  .if xax == NULL
    ret
  .endif
  mov pText, xax
  mov xbx, xax                                          ;Write position
  mov CHR ptr [xbx], 0
  mov eax, DWORD ptr [xsi].SETUPITEM.xExtra
  mov dNumber, eax
  .while TRUE
    invoke SupNumberedKey, addr cKey, [xsi].SETUPITEM.pKey, dNumber
    invoke SupReadValue, pSection, addr cKey, addr cValue, lengthof cValue
    .break .if cValue == 0
    invoke StrLength, addr cValue
    mov xcx, xbx
    sub xcx, pText
    shr ecx, sizeof(CHR) - 1                            ;Chars written so far
    add eax, ecx
    .break .if eax >= SETUP_LIST_CHARS - 4
    invoke StrECopy, xbx, addr cValue
    mov xbx, xax
    mov CHR ptr [xbx], 13
    mov CHR ptr [xbx + sizeof(CHR)], 10
    mov CHR ptr [xbx + 2*sizeof(CHR)], 0
    add xbx, 2*sizeof(CHR)
    inc dNumber
  .endw
  invoke SetDlgItemText, hDlg, [xsi].SETUPITEM.dCtlID, pText
  MemFree pText
  ret
SupListLoad endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SupListSave
; Purpose:    Save a multiline edit control to numbered keys (empty lines are skipped). Only keys
;             with a different value are written, surplus keys are deleted. The keys are never
;             deleted and written again: re-inserting keys corrupts the UTF-16 ADE.ini (bare CRs
;             and empty lines, see SupIniNormalize).
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: -> SETUPITEM.
;             Arg3: -> Section.
; Return:     Nothing.

SupListSave proc uses xbx xdi xsi hDlg:HWND, pItem:POINTER, pSection:PSTRING
  local cKey[32]:CHR, cValue[SETUP_VALUE_CHARS]:CHR, cOld[SETUP_VALUE_CHARS]:CHR
  local dNumber:DWORD, pText:POINTER, dChanged:DWORD, pLine:PSTRING, dCount:DWORD, pIni:PSTRING

  mov xsi, pItem
  mov pIni, $invoke(SupIniFile)
  MemAlloc SETUP_LIST_CHARS*sizeof(CHR)
  .if xax == NULL
    ret
  .endif
  mov pText, xax
  invoke GetDlgItemText, hDlg, [xsi].SETUPITEM.dCtlID, pText, SETUP_LIST_CHARS

  ;Pass 1: compare the non empty lines with the keys
  mov dChanged, FALSE
  mov eax, DWORD ptr [xsi].SETUPITEM.xExtra
  mov dNumber, eax
  mov xbx, pText
  .while CHR ptr [xbx] != 0
    mov pLine, xbx
    .while CHR ptr [xbx] != 0 && CHR ptr [xbx] != 13 && CHR ptr [xbx] != 10
      add xbx, sizeof(CHR)
    .endw
    mov xax, xbx
    sub xax, pLine
    shr eax, sizeof(CHR) - 1
    .if eax >= lengthof cValue
      mov eax, lengthof cValue - 1
    .endif
    inc eax                                             ;Including the ZTC
    mov dCount, eax
    invoke StrCCopy, addr cValue, pLine, dCount
    .while CHR ptr [xbx] == 13 || CHR ptr [xbx] == 10
      add xbx, sizeof(CHR)
    .endw
    invoke StrLRTrim, addr cValue, addr cValue
    .continue .if cValue == 0                           ;Empty line
    invoke SupNumberedKey, addr cKey, [xsi].SETUPITEM.pKey, dNumber
    invoke SupReadValue, pSection, addr cKey, addr cOld, lengthof cOld
    invoke StrComp, addr cOld, addr cValue
    .if eax != 0
      mov dChanged, TRUE
    .endif
    inc dNumber
  .endw
  ;An old key after the new list => the list is shorter now
  invoke SupNumberedKey, addr cKey, [xsi].SETUPITEM.pKey, dNumber
  invoke SupReadValue, pSection, addr cKey, addr cOld, lengthof cOld
  .if cOld != 0
    mov dChanged, TRUE
  .endif

  .if dChanged != FALSE
    ;Write the keys that differ (in place or new), then delete the surplus keys
    mov eax, DWORD ptr [xsi].SETUPITEM.xExtra
    mov dNumber, eax
    mov xbx, pText
    .while CHR ptr [xbx] != 0
      mov pLine, xbx
      .while CHR ptr [xbx] != 0 && CHR ptr [xbx] != 13 && CHR ptr [xbx] != 10
        add xbx, sizeof(CHR)
      .endw
      mov xax, xbx
      sub xax, pLine
      shr eax, sizeof(CHR) - 1
      .if eax >= lengthof cValue
        mov eax, lengthof cValue - 1
      .endif
      inc eax
      mov dCount, eax
      invoke StrCCopy, addr cValue, pLine, dCount
      .while CHR ptr [xbx] == 13 || CHR ptr [xbx] == 10
        add xbx, sizeof(CHR)
      .endw
      invoke StrLRTrim, addr cValue, addr cValue
      .continue .if cValue == 0
      invoke SupNumberedKey, addr cKey, [xsi].SETUPITEM.pKey, dNumber
      invoke SupReadValue, pSection, addr cKey, addr cOld, lengthof cOld
      invoke SupWriteIfChanged, pSection, addr cKey, addr cValue, addr cOld
      inc dNumber
    .endw
    .while TRUE                                         ;Surplus keys (until the first missing one)
      invoke SupNumberedKey, addr cKey, [xsi].SETUPITEM.pKey, dNumber
      invoke SupReadValue, pSection, addr cKey, addr cOld, lengthof cOld
      .break .if cOld == 0
      invoke WritePrivateProfileString, pSection, addr cKey, NULL, pIni   ;Delete
      inc dNumber
    .endw
  .endif
  MemFree pText
  ret
SupListSave endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SupFtRank
; Purpose:    Sort rank of a file type "ext,TYPE,ENCODINGS" by its content type.
; Arguments:  Arg1: -> File type string.
; Return:     eax = 0 ASM, 1 RES, 2 TXT, 3 OUT, 4 other, 5 no content type.

SupFtRank proc uses xbx pValue:PSTRING
  local cType[16]:CHR

  invoke StrLScan, pValue, ","
  .if xax == NULL
    mov eax, 5
    ret
  .endif
  add xax, sizeof(CHR)
  invoke StrCCopy, addr cType, xax, lengthof cType - 1
  invoke StrLScan, addr cType, ","
  .if xax != NULL
    mov CHR ptr [xax], 0
  .endif
  invoke StrLRTrim, addr cType, addr cType
  xor ebx, ebx
  invoke StrIComp, addr cType, $OfsCStr("ASM")
  .if eax != 0
    inc ebx
    invoke StrIComp, addr cType, $OfsCStr("RES")
    .if eax != 0
      inc ebx
      invoke StrIComp, addr cType, $OfsCStr("TXT")
      .if eax != 0
        inc ebx
        invoke StrIComp, addr cType, $OfsCStr("OUT")
        .if eax != 0
          inc ebx
        .endif
      .endif
    .endif
  .endif
  mov eax, ebx
  ret
SupFtRank endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SupFtCompare
; Purpose:    Compare 2 file types: content type first (ASM, RES, TXT, OUT, other), then extension.
; Arguments:  Arg1: -> File type string 1.
;             Arg2: -> File type string 2.
; Return:     eax < 0, 0 or > 0.

SupFtCompare proc uses xbx pA:PSTRING, pB:PSTRING
  invoke SupFtRank, pA
  mov ebx, eax
  invoke SupFtRank, pB
  .if ebx != eax
    sub ebx, eax
    mov eax, ebx
    ret
  .endif
  invoke StrIComp, pA, pB
  ret
SupFtCompare endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SupFtFormat
; Purpose:    Write a file type "ext,TYPE,ENCODINGS" in aligned columns "ext       TYPE   ENCODINGS".
; Arguments:  Arg1: -> Destination.
;             Arg2: -> File type string.
; Return:     xax -> New ZTC.

SupFtFormat proc uses xbx xdi xsi pDest:PSTRING, pValue:PSTRING
  mov xdi, pDest
  mov xsi, pValue
  xor ebx, ebx                                          ;Column
  .while ebx < 2
    xor ecx, ecx                                        ;Chars of the field
    .while TRUE
      movzx eax, CHR ptr [xsi]
      .break .if eax == 0 || eax == ","
      mov CHR ptr [xdi], ax
      add xsi, sizeof(CHR)
      add xdi, sizeof(CHR)
      inc ecx
    .endw
    mov edx, SUP_FT_EXT_COL
    .if ebx != 0
      mov edx, SUP_FT_TYPE_COL
    .endif
    .repeat                                             ;At least one blank
      mov CHR ptr [xdi], " "
      add xdi, sizeof(CHR)
      inc ecx
    .until ecx >= edx
    .if CHR ptr [xsi] == ","
      add xsi, sizeof(CHR)
    .endif
    inc ebx
  .endw
  invoke StrECopy, xdi, xsi                            ;Encodings
  ret
SupFtFormat endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SupFtNormalize
; Purpose:    Convert a line of the file type list back to "ext,TYPE,ENCODINGS": blanks, tabs and
;             commas between the columns become one comma, blanks around "|" are removed.
; Arguments:  Arg1: -> Line (trimmed), converted in place.
; Return:     Nothing.

SupFtNormalize proc uses xdi xsi pLine:PSTRING
  local cTemp[SETUP_VALUE_CHARS]:CHR, dSep:DWORD, dBar:DWORD

  mov xsi, pLine
  lea xdi, cTemp
  mov dSep, FALSE
  mov dBar, FALSE
  .while TRUE
    movzx eax, CHR ptr [xsi]
    .break .if eax == 0
    add xsi, sizeof(CHR)
    .if eax == " " || eax == 9 || eax == ","
      .if dBar == FALSE
        mov dSep, TRUE
      .endif
    .elseif eax == "|"
      mov dSep, FALSE
      mov dBar, TRUE
      mov CHR ptr [xdi], ax
      add xdi, sizeof(CHR)
    .else
      lea xcx, cTemp
      .if dSep != FALSE && xdi != xcx
        mov CHR ptr [xdi], ","
        add xdi, sizeof(CHR)
      .endif
      mov dSep, FALSE
      mov dBar, FALSE
      mov CHR ptr [xdi], ax
      add xdi, sizeof(CHR)
    .endif
  .endw
  mov CHR ptr [xdi], 0
  invoke StrCopy, pLine, addr cTemp
  ret
SupFtNormalize endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SupFtListLoad
; Purpose:    Show the file types (numbered keys) in the multiline edit control: sorted by content
;             type and extension, in aligned columns with a fixed pitch font, a blank line between
;             the content types and a header line.
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: -> SETUPITEM.
;             Arg3: -> Section.
; Return:     Nothing.

SupFtListLoad proc uses xbx xdi xsi hDlg:HWND, pItem:POINTER, pSection:PSTRING
  local cKey[32]:CHR, cValue[SETUP_VALUE_CHARS]:CHR, dNumber:DWORD, pText:POINTER
  local pList:POINTER, dCount:DWORD, dIndex:DWORD, dRank:DWORD, hCtl:HWND, LogFont:LOGFONT

  mov xsi, pItem
  MemAlloc SUP_FT_MAX*sizeof(POINTER)
  .if xax == NULL
    ret
  .endif
  mov pList, xax
  MemAlloc SETUP_LIST_CHARS*sizeof(CHR)
  .if xax == NULL
    MemFree pList
    ret
  .endif
  mov pText, xax

  ;Read the keys
  mov dCount, 0
  mov eax, DWORD ptr [xsi].SETUPITEM.xExtra
  mov dNumber, eax
  .while dCount < SUP_FT_MAX
    invoke SupNumberedKey, addr cKey, [xsi].SETUPITEM.pKey, dNumber
    invoke SupReadValue, pSection, addr cKey, addr cValue, lengthof cValue
    .break .if cValue == 0
    invoke StrLRTrim, addr cValue, addr cValue
    invoke StrNew, addr cValue
    .break .if xax == NULL
    mov ecx, dCount
    mov xdx, pList
    mov [xdx + sizeof(POINTER)*xcx], xax
    inc dCount
    inc dNumber
  .endw

  ;Insertion sort
  mov dIndex, 1
  .while TRUE
    mov eax, dIndex
    .break .if eax >= dCount
    mov xdx, pList
    mov xbx, [xdx + sizeof(POINTER)*xax]                ;Item to insert
    mov edi, eax                                        ;Its position
    .while edi > 0
      mov xdx, pList
      mov xcx, [xdx + sizeof(POINTER)*xdi - sizeof(POINTER)]
      invoke SupFtCompare, xcx, xbx
      .break .if SDWORD ptr eax <= 0
      mov xdx, pList
      mov xax, [xdx + sizeof(POINTER)*xdi - sizeof(POINTER)]
      mov [xdx + sizeof(POINTER)*xdi], xax
      dec edi
    .endw
    mov xdx, pList
    mov [xdx + sizeof(POINTER)*xdi], xbx
    inc dIndex
  .endw

  ;Text: header, then one line per file type, a blank line between the content types
  invoke StrECopy, pText, $OfsCStr("; Ext      Type   Encodings (the first one is the default)", CR, LF)
  mov xdi, xax
  mov dRank, -1
  mov dIndex, 0
  .while TRUE
    mov eax, dIndex
    .break .if eax >= dCount
    mov xdx, pList
    mov xbx, [xdx + sizeof(POINTER)*xax]
    mov xax, xdi
    sub xax, pText
    shr eax, sizeof(CHR) - 1                            ;Chars written so far
    .break .if eax >= SETUP_LIST_CHARS - SETUP_VALUE_CHARS - 64
    invoke SupFtRank, xbx
    .if eax != dRank
      .if dRank != -1
        mov CHR ptr [xdi], 13
        mov CHR ptr [xdi + sizeof(CHR)], 10
        add xdi, 2*sizeof(CHR)
      .endif
      mov dRank, eax
    .endif
    invoke SupFtFormat, xdi, xbx
    mov xdi, xax
    mov CHR ptr [xdi], 13
    mov CHR ptr [xdi + sizeof(CHR)], 10
    mov CHR ptr [xdi + 2*sizeof(CHR)], 0
    add xdi, 2*sizeof(CHR)
    inc dIndex
  .endw

  ;Fixed pitch font of the same size as the dialog font, created once
  mov hCtl, $invoke(GetDlgItem, hDlg, [xsi].SETUPITEM.dCtlID)
  .if hSupFtFont == 0
    invoke SendMessage, hCtl, WM_GETFONT, 0, 0
    .if xax == 0
      invoke GetStockObject, DEFAULT_GUI_FONT
    .endif
    mov xcx, xax
    invoke GetObject, xcx, sizeof(LOGFONT), addr LogFont
    mov LogFont.lfWeight, FW_NORMAL
    mov LogFont.lfItalic, 0
    mov LogFont.lfPitchAndFamily, FIXED_PITCH or FF_MODERN
    invoke StrCCopy, addr LogFont.lfFaceName, $OfsCStr("Consolas"), LF_FACESIZE - 1
    mov hSupFtFont, $invoke(CreateFontIndirect, addr LogFont)
  .endif
  .if hSupFtFont != 0
    invoke SendMessage, hCtl, WM_SETFONT, hSupFtFont, FALSE
  .endif
  invoke SetDlgItemText, hDlg, [xsi].SETUPITEM.dCtlID, pText

  ;Free
  mov dIndex, 0
  .while TRUE
    mov eax, dIndex
    .break .if eax >= dCount
    mov xdx, pList
    invoke StrDispose, POINTER ptr [xdx + sizeof(POINTER)*xax]
    inc dIndex
  .endw
  MemFree pList
  MemFree pText
  ret
SupFtListLoad endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SupFtListSave
; Purpose:    Save the file type list to numbered keys. Empty lines and lines starting with ";" are
;             skipped, the columns are converted back to "ext,TYPE,ENCODINGS". The keys are only
;             rewritten if the set of file types changed (the sorting alone is no change).
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: -> SETUPITEM.
;             Arg3: -> Section.
; Return:     Nothing.

SupFtListSave proc uses xbx xdi xsi hDlg:HWND, pItem:POINTER, pSection:PSTRING
  local cKey[32]:CHR, cValue[SETUP_VALUE_CHARS]:CHR, dNumber:DWORD, pText:POINTER
  local pLine:PSTRING, dCount:DWORD, pIni:PSTRING, pOld:POINTER, dOldCount:DWORD
  local dNewCount:DWORD, dIndex:DWORD, dPass:DWORD, dChanged:DWORD
  local cOldValue[SETUP_VALUE_CHARS]:CHR

  mov xsi, pItem
  mov pIni, $invoke(SupIniFile)
  MemAlloc SUP_FT_MAX*sizeof(POINTER)
  .if xax == NULL
    ret
  .endif
  mov pOld, xax
  MemAlloc SETUP_LIST_CHARS*sizeof(CHR)
  .if xax == NULL
    MemFree pOld
    ret
  .endif
  mov pText, xax
  invoke GetDlgItemText, hDlg, [xsi].SETUPITEM.dCtlID, pText, SETUP_LIST_CHARS

  ;Current keys
  mov dOldCount, 0
  mov eax, DWORD ptr [xsi].SETUPITEM.xExtra
  mov dNumber, eax
  .while dOldCount < SUP_FT_MAX
    invoke SupNumberedKey, addr cKey, [xsi].SETUPITEM.pKey, dNumber
    invoke SupReadValue, pSection, addr cKey, addr cValue, lengthof cValue
    .break .if cValue == 0
    invoke StrLRTrim, addr cValue, addr cValue
    invoke StrNew, addr cValue
    .break .if xax == NULL
    mov ecx, dOldCount
    mov xdx, pOld
    mov [xdx + sizeof(POINTER)*xcx], xax
    inc dOldCount
    inc dNumber
  .endw

  ;Pass 0: compare with the current keys, pass 1: write the keys (only if something changed)
  mov dChanged, FALSE
  mov dPass, 0
  .while dPass < 2
    .if dPass == 1
      .break .if dChanged == FALSE                      ;Keys are written in place (no delete)
    .endif
    mov eax, DWORD ptr [xsi].SETUPITEM.xExtra
    mov dNumber, eax
    mov dNewCount, 0
    mov xbx, pText
    .while CHR ptr [xbx] != 0
      mov pLine, xbx
      .while CHR ptr [xbx] != 0 && CHR ptr [xbx] != 13 && CHR ptr [xbx] != 10
        add xbx, sizeof(CHR)
      .endw
      mov xax, xbx
      sub xax, pLine
      shr eax, sizeof(CHR) - 1
      .if eax >= lengthof cValue
        mov eax, lengthof cValue - 1
      .endif
      inc eax                                           ;Including the ZTC
      mov dCount, eax
      invoke StrCCopy, addr cValue, pLine, dCount
      .while CHR ptr [xbx] == 13 || CHR ptr [xbx] == 10
        add xbx, sizeof(CHR)
      .endw
      invoke StrLRTrim, addr cValue, addr cValue
      .continue .if cValue == 0                         ;Empty line
      .continue .if cValue == ";"                       ;Comment (header line)
      invoke SupFtNormalize, addr cValue
      .continue .if cValue == 0
      .if dPass == 0
        ;Is it one of the current file types?
        xor edi, edi                                    ;Found
        mov dIndex, 0
        .while TRUE
          mov eax, dIndex
          .break .if eax >= dOldCount
          mov xdx, pOld
          mov xcx, [xdx + sizeof(POINTER)*xax]
          invoke StrComp, xcx, addr cValue
          .if eax == 0
            inc edi
            .break
          .endif
          inc dIndex
        .endw
        .if edi == 0
          mov dChanged, TRUE
        .endif
        inc dNewCount
      .else
        invoke SupNumberedKey, addr cKey, [xsi].SETUPITEM.pKey, dNumber
        invoke SupReadValue, pSection, addr cKey, addr cOldValue, lengthof cOldValue
        invoke SupWriteIfChanged, pSection, addr cKey, addr cValue, addr cOldValue
        inc dNumber
      .endif
    .endw
    .if dPass == 0
      mov eax, dNewCount
      .if eax != dOldCount
        mov dChanged, TRUE
      .endif
    .else
      .while TRUE                                       ;Surplus keys (until the first missing one)
        invoke SupNumberedKey, addr cKey, [xsi].SETUPITEM.pKey, dNumber
        invoke SupReadValue, pSection, addr cKey, addr cOldValue, lengthof cOldValue
        .break .if cOldValue == 0
        invoke WritePrivateProfileString, pSection, addr cKey, NULL, pIni
        inc dNumber
      .endw
    .endif
    inc dPass
  .endw

  ;Free
  mov dIndex, 0
  .while TRUE
    mov eax, dIndex
    .break .if eax >= dOldCount
    mov xdx, pOld
    invoke StrDispose, POINTER ptr [xdx + sizeof(POINTER)*xax]
    inc dIndex
  .endw
  MemFree pOld
  MemFree pText
  ret
SupFtListSave endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SupIniNormalize
; Purpose:    Repair the line structure of the UTF-16 ADE.ini after the INI APIs wrote to it:
;             bare CR or LF => CRLF, at most one empty line in a row. The file is only rewritten
;             if something changed. ANSI files are not touched.
; Arguments:  None.
; Return:     Nothing.
; Note:       Inserting keys into an existing section of a UTF-16 file with WritePrivateProfileString
;             leaves bare CRs and empty lines behind.

SupIniNormalize proc uses xbx xdi xsi
  local hFile:HANDLE, dSize:DWORD, dDone:DWORD, pData:POINTER, pOut:POINTER, pIni:PSTRING
  local pEnd:POINTER, dLineStart:DWORD, dEmpty:DWORD, dOutSize:DWORD, dOk:DWORD

  mov pIni, $invoke(SupIniFile)
  invoke WritePrivateProfileString, NULL, NULL, NULL, pIni   ;Flush the cached file
  invoke CreateFile, pIni, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, \
                     FILE_ATTRIBUTE_NORMAL, 0
  .if xax == INVALID_HANDLE_VALUE
    ret
  .endif
  mov hFile, xax
  invoke GetFileSize, hFile, NULL
  mov dSize, eax
  .if eax < 4 || eax > 16*1024*1024                     ;Includes INVALID_FILE_SIZE
    invoke CloseHandle, hFile
    ret
  .endif
  add eax, 4
  MemAlloc eax
  .if xax == NULL
    invoke CloseHandle, hFile
    ret
  .endif
  mov pData, xax
  mov dDone, 0
  invoke ReadFile, hFile, pData, dSize, addr dDone, NULL
  mov dOk, eax
  invoke CloseHandle, hFile
  mov eax, dDone
  mov xsi, pData
  .if dOk == FALSE || eax != dSize || WORD ptr [xsi] != 0FEFFh   ;Only UTF-16 LE with BOM
    MemFree pData
    ret
  .endif

  ;Worst case: every char is a bare CR => 2 chars
  mov eax, dSize
  add eax, eax
  add eax, 8
  MemAlloc eax
  .if xax == NULL
    MemFree pData
    ret
  .endif
  mov pOut, xax
  mov xdi, xax
  mov WORD ptr [xdi], 0FEFFh                            ;BOM
  add xdi, sizeof(WORD)
  mov eax, dSize
  and eax, -2                                           ;Whole WORDs
  lea xax, [xsi + xax]
  mov pEnd, xax
  add xsi, sizeof(WORD)
  mov dLineStart, TRUE
  mov dEmpty, 0
  .while xsi < pEnd
    movzx eax, WORD ptr [xsi]
    add xsi, sizeof(WORD)
    .if eax == CR || eax == LF
      .if eax == CR && xsi < pEnd && WORD ptr [xsi] == LF
        add xsi, sizeof(WORD)                           ;CRLF
      .endif
      .if dLineStart != FALSE
        inc dEmpty                                      ;An empty line
      .endif
      .if dEmpty < 2                                    ;At most one empty line in a row
        mov DWORD ptr [xdi], (LF shl 16) or CR
        add xdi, 2*sizeof(WORD)
      .endif
      mov dLineStart, TRUE
    .else
      mov WORD ptr [xdi], ax
      add xdi, sizeof(WORD)
      mov dLineStart, FALSE
      mov dEmpty, 0
    .endif
  .endw
  mov xax, xdi
  sub xax, pOut
  mov dOutSize, eax

  ;Rewrite only if something changed
  mov eax, dOutSize
  .if eax == dSize
    invoke MemComp, pOut, pData, dSize
  .else
    mov eax, 1
  .endif
  .if eax != 0
    invoke CreateFile, pIni, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0
    .if xax != INVALID_HANDLE_VALUE
      mov hFile, xax
      invoke WriteFile, hFile, pOut, dOutSize, addr dDone, NULL
      invoke CloseHandle, hFile
    .endif
  .endif
  MemFree pOut
  MemFree pData
  ret
SupIniNormalize endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SupItemLoad
; Purpose:    Set the control(s) of a SETUPITEM from ADE.ini.
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: -> SETUPITEM.
;             Arg3: -> Section prefix or NULL.
; Return:     Nothing.

SupItemLoad proc uses xbx xdi xsi hDlg:HWND, pItem:POINTER, pPrefix:PSTRING
  local cSection[64]:CHR, cValue[SETUP_VALUE_CHARS]:CHR, dFore:DWORD, dBack:DWORD, dEmph:DWORD
  local dCtlID:DWORD, dIndex:DWORD, hCtl:HWND, dArgID:DWORD, dArgVal:DWORD, xArg:XWORD

  mov xsi, pItem
  invoke SupSection, pPrefix, xsi, addr cSection
  m2m dCtlID, [xsi].SETUPITEM.dCtlID, eax
  mov eax, [xsi].SETUPITEM.dKind
  .if eax == SIK_KEYLIST
    invoke SupListLoad, hDlg, xsi, addr cSection
    ret
  .elseif eax == SIK_FTLIST
    invoke SupFtListLoad, hDlg, xsi, addr cSection
    ret
  .elseif eax == SIK_FOLDERS
    invoke GitSupFoldersLoad, hDlg, dCtlID
    ret
  .endif
  invoke SupReadValue, addr cSection, [xsi].SETUPITEM.pKey, addr cValue, lengthof cValue

  mov eax, [xsi].SETUPITEM.dKind
  .if eax == SIK_EDIT || eax == SIK_FONT                ;Font: button text "Name,Size"
    invoke SetDlgItemText, hDlg, dCtlID, addr cValue

  .elseif eax == SIK_CHECK
    .if cValue == 0 && [xsi].SETUPITEM.xExtra != 0
      invoke StrCopy, addr cValue, addr szSupOn         ;Missing key: ON
    .endif
    invoke StrIComp, addr cValue, addr szSupOn
    mov dArgVal, FALSE
    .if eax == 0
      mov dArgVal, TRUE
    .endif
    invoke SupCheck, hDlg, dCtlID, dArgVal

  .elseif eax == SIK_COMBO
    mov hCtl, $invoke(GetDlgItem, hDlg, dCtlID)
    mov xbx, [xsi].SETUPITEM.xExtra                     ;-> NULL terminated string pointers
    .while POINTER ptr [xbx] != NULL
      invoke SendMessage, hCtl, CB_ADDSTRING, 0, POINTER ptr [xbx]
      add xbx, sizeof(POINTER)
    .endw
    invoke SendMessage, hCtl, CB_FINDSTRINGEXACT, -1, addr cValue
    .if eax == CB_ERR && cValue != 0
      invoke SendMessage, hCtl, CB_ADDSTRING, 0, addr cValue   ;Unknown value: keep it
    .elseif eax == CB_ERR && dCtlID == 1109
      xor eax, eax                                      ;Touch mode, missing key: Auto
    .endif
    .if eax != CB_ERR
      mov xArg, xax
      invoke SendMessage, hCtl, CB_SETCURSEL, xArg, 0
    .endif

  .elseif eax == SIK_COLOR
    invoke SupParseColor, addr cValue
    .if ecx != FALSE
      or eax, SCB_SET
    .endif
    .if [xsi].SETUPITEM.xExtra != 0
      or eax, SCB_OPTIONAL                              ;Right click => automatic
    .endif
    mov dArgVal, eax
    invoke SupColorSet, hDlg, dCtlID, dArgVal

  .elseif eax == SIK_STYLE
    invoke SupParseStyle, addr cValue, addr dFore, addr dBack, addr dEmph
    invoke SupColorSet, hDlg, dCtlID, dFore
    or dBack, SCB_OPTIONAL                              ;Right click => default background
    mov eax, dCtlID
    inc eax
    mov dArgID, eax
    invoke SupColorSet, hDlg, dArgID, dBack
    mov dIndex, 0
    .while dIndex < 3                                   ;BOLD, ITALIC, UNDERLINE
      mov ecx, dIndex
      mov eax, 1
      shl eax, cl
      and eax, dEmph
      mov dArgVal, eax
      mov eax, dCtlID
      add eax, 2
      add eax, dIndex
      mov dArgID, eax
      invoke SupCheck, hDlg, dArgID, dArgVal
      inc dIndex
    .endw

  .elseif eax == SIK_COLORLIST
    lea xdi, cValue
    mov dIndex, 0
    .while TRUE
      mov eax, dIndex
      .break .if eax >= DWORD ptr [xsi].SETUPITEM.xExtra
      invoke SupParseColor, xdi
      mov xdi, xdx
      .if ecx != FALSE
        or eax, SCB_SET
      .endif
      mov dArgVal, eax
      mov eax, dCtlID
      add eax, dIndex
      mov dArgID, eax
      invoke SupColorSet, hDlg, dArgID, dArgVal
      invoke SupSkipBlanks, xdi
      mov xdi, xax
      .if CHR ptr [xdi] == ","
        add xdi, sizeof(CHR)
      .endif
      inc dIndex
    .endw

  .elseif eax == SIK_ALIGN
    ;"ON,57,101" => check box + "57,101"
    invoke SupHasWord, addr cValue, addr szSupOn
    mov dArgVal, eax
    invoke SupCheck, hDlg, dCtlID, dArgVal
    invoke StrLScan, addr cValue, ","
    .if xax != NULL
      add xax, sizeof(CHR)
    .else
      lea xax, szSupEmpty
    .endif
    mov xbx, xax
    mov eax, dCtlID
    inc eax
    mov dArgID, eax
    invoke SetDlgItemText, hDlg, dArgID, xbx
  .endif
  ret
SupItemLoad endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SupItemSave
; Purpose:    Write the value of a SETUPITEM to ADE.ini if it changed.
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: -> SETUPITEM.
;             Arg3: -> Section prefix or NULL.
; Return:     Nothing.

SupItemSave proc uses xbx xdi xsi hDlg:HWND, pItem:POINTER, pPrefix:PSTRING
  local cSection[64]:CHR, cOld[SETUP_VALUE_CHARS]:CHR, cNew[SETUP_VALUE_CHARS]:CHR
  local cTemp[SETUP_VALUE_CHARS]:CHR, dFore:DWORD, dBack:DWORD, dEmph:DWORD
  local dCtlID:DWORD, dIndex:DWORD, dArgID:DWORD, dArgVal:DWORD, pArg:PSTRING

  mov xsi, pItem
  invoke SupSection, pPrefix, xsi, addr cSection
  m2m dCtlID, [xsi].SETUPITEM.dCtlID, eax
  mov eax, [xsi].SETUPITEM.dKind
  .if eax == SIK_KEYLIST
    invoke SupListSave, hDlg, xsi, addr cSection
    ret
  .elseif eax == SIK_FTLIST
    invoke SupFtListSave, hDlg, xsi, addr cSection
    ret
  .elseif eax == SIK_FOLDERS
    invoke GitSupFoldersSave, hDlg, dCtlID
    ret
  .endif
  invoke SupReadValue, addr cSection, [xsi].SETUPITEM.pKey, addr cOld, lengthof cOld
  mov cNew, 0

  mov eax, [xsi].SETUPITEM.dKind
  .if eax == SIK_EDIT || eax == SIK_FONT || eax == SIK_COMBO
    invoke GetDlgItemText, hDlg, dCtlID, addr cNew, lengthof cNew
    invoke StrLRTrim, addr cNew, addr cNew
    .if [xsi].SETUPITEM.dKind == SIK_COMBO
      invoke StrIComp, addr cNew, addr cOld
      .if eax == 0
        ret                                             ;Same choice (case insensitive)
      .endif
    .endif

  .elseif eax == SIK_CHECK
    invoke SupIsChecked, hDlg, dCtlID
    lea xcx, szSupOff
    .if eax != FALSE
      lea xcx, szSupOn
    .endif
    mov pArg, xcx
    invoke StrCopy, addr cNew, pArg
    ;Normalize the old value
    .if cOld == 0 && [xsi].SETUPITEM.xExtra != 0
      invoke StrCopy, addr cOld, addr szSupOn           ;Missing key: ON
    .endif
    invoke StrIComp, addr cOld, addr szSupOn
    lea xcx, szSupOff
    .if eax == 0
      lea xcx, szSupOn
    .endif
    mov pArg, xcx
    invoke StrCopy, addr cOld, pArg

  .elseif eax == SIK_COLOR
    invoke SupColorGet, hDlg, dCtlID
    .ifBitSet eax, SCB_SET
      and eax, 0FFFFFFh
      mov dArgVal, eax
      invoke SupFmtColor, addr cNew, dArgVal
    .endif
    invoke SupParseColor, addr cOld
    .if ecx != FALSE
      mov dArgVal, eax
      invoke SupFmtColor, addr cOld, dArgVal
    .endif

  .elseif eax == SIK_STYLE
    invoke SupColorGet, hDlg, dCtlID
    mov dFore, eax
    mov eax, dCtlID
    inc eax
    mov dArgID, eax
    invoke SupColorGet, hDlg, dArgID
    mov dBack, eax
    mov dEmph, 0
    mov dIndex, 0
    .while dIndex < 3                                   ;BOLD, ITALIC, UNDERLINE
      mov eax, dCtlID
      add eax, 2
      add eax, dIndex
      mov dArgID, eax
      invoke SupIsChecked, hDlg, dArgID
      .if eax != FALSE
        mov ecx, dIndex
        mov eax, 1
        shl eax, cl
        or dEmph, eax
      .endif
      inc dIndex
    .endw
    invoke SupFmtStyle, addr cNew, dFore, dBack, dEmph
    ;Normalize the old value
    invoke SupParseStyle, addr cOld, addr dFore, addr dBack, addr dEmph
    invoke SupFmtStyle, addr cOld, dFore, dBack, dEmph

  .elseif eax == SIK_COLORLIST
    ;New value
    lea xdi, cNew
    mov dIndex, 0
    .while TRUE
      mov eax, dIndex
      .break .if eax >= DWORD ptr [xsi].SETUPITEM.xExtra
      .if eax != 0
        mov CHR ptr [xdi], ","
        add xdi, sizeof(CHR)
        mov CHR ptr [xdi], 0
      .endif
      mov eax, dCtlID
      add eax, dIndex
      mov dArgID, eax
      invoke SupColorGet, hDlg, dArgID
      and eax, 0FFFFFFh
      mov dArgVal, eax
      invoke SupFmtColor, xdi, dArgVal
      mov xdi, xax
      inc dIndex
    .endw
    ;Normalized old value
    lea xbx, cOld
    lea xdi, cTemp
    mov cTemp, 0
    mov dIndex, 0
    .while TRUE
      mov eax, dIndex
      .break .if eax >= DWORD ptr [xsi].SETUPITEM.xExtra
      .if eax != 0
        mov CHR ptr [xdi], ","
        add xdi, sizeof(CHR)
        mov CHR ptr [xdi], 0
      .endif
      invoke SupParseColor, xbx
      mov xbx, xdx
      mov dArgVal, eax
      invoke SupFmtColor, xdi, dArgVal
      mov xdi, xax
      invoke SupSkipBlanks, xbx
      mov xbx, xax
      .if CHR ptr [xbx] == ","
        add xbx, sizeof(CHR)
      .endif
      inc dIndex
    .endw
    invoke StrCopy, addr cOld, addr cTemp

  .elseif eax == SIK_ALIGN
    invoke SupIsChecked, hDlg, dCtlID
    lea xcx, szSupOff
    .if eax != FALSE
      lea xcx, szSupOn
    .endif
    mov pArg, xcx
    invoke StrCopy, addr cNew, pArg
    mov eax, dCtlID
    inc eax
    mov dArgID, eax
    invoke GetDlgItemText, hDlg, dArgID, addr cTemp, lengthof cTemp
    invoke StrLRTrim, addr cTemp, addr cTemp
    .if cTemp != 0
      invoke StrLength, addr cNew
      lea xcx, cNew
      lea xdi, [xcx + sizeof(CHR)*xax]
      mov CHR ptr [xdi], ","
      add xdi, sizeof(CHR)
      invoke StrCopy, xdi, addr cTemp
    .endif
    ;Old value: only the blanks are removed
    lea xbx, cOld
    lea xdi, cTemp
    .while CHR ptr [xbx] != 0
      movzx eax, CHR ptr [xbx]
      .if eax != " " && eax != 9
        mov CHR ptr [xdi], $SubReg(xax, sizeof(CHR))
        add xdi, sizeof(CHR)
      .endif
      add xbx, sizeof(CHR)
    .endw
    mov CHR ptr [xdi], 0
    invoke StrCopy, addr cOld, addr cTemp
  .endif

  invoke SupWriteIfChanged, addr cSection, [xsi].SETUPITEM.pKey, addr cNew, addr cOld
  ret
SupItemSave endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SupFindItem
; Purpose:    Find the SETUPITEM of a control.
; Arguments:  Arg1: -> SETUPITEM table.
;             Arg2: Control ID.
; Return:     xax -> SETUPITEM or NULL, ecx = Control index inside the item.

SupFindItem proc pItems:POINTER, dCtlID:DWORD
  mov xax, pItems
  .if xax != NULL
    .while [xax].SETUPITEM.dKind != SIK_END
      mov ecx, dCtlID
      sub ecx, [xax].SETUPITEM.dCtlID
      .if SDWORD ptr ecx >= 0
        mov edx, [xax].SETUPITEM.dKind
        .if ecx == 0
          ret
        .elseif edx == SIK_STYLE && ecx <= 4
          ret
        .elseif edx == SIK_ALIGN && ecx <= 1
          ret
        .elseif edx == SIK_COLORLIST && ecx < DWORD ptr [xax].SETUPITEM.xExtra
          ret
        .endif
      .endif
      add xax, sizeof(SETUPITEM)
    .endw
  .endif
  xor eax, eax
  xor ecx, ecx
  ret
SupFindItem endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SupChooseColor
; Purpose:    Let the user choose the color of a color button.
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: Control ID.
; Return:     Nothing.

SupChooseColor proc uses xbx hDlg:HWND, dCtlID:DWORD
  local CC:CHOOSECOLOR

  invoke SupColorGet, hDlg, dCtlID
  mov ebx, eax                                          ;Flags + color
  invoke MemZero, addr CC, sizeof(CHOOSECOLOR)
  mov CC.lStructSize, sizeof(CHOOSECOLOR)
  m2m CC.hwndOwner, hDlg, xax
  mov eax, ebx
  and eax, 0FFFFFFh
  mov CC.rgbResult, eax
  lea xax, SupCustColors
  mov CC.lpCustColors, xax
  mov CC.Flags, CC_RGBINIT or CC_FULLOPEN
  invoke ChooseColor, addr CC
  .if eax != FALSE
    and ebx, SCB_OPTIONAL
    or ebx, SCB_SET
    or ebx, CC.rgbResult
    invoke SupColorSet, hDlg, dCtlID, ebx
  .endif
  ret
SupChooseColor endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SupChooseFont
; Purpose:    Let the user choose a (fixed pitch) font. The button text is "Name,Size".
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: Control ID.
; Return:     Nothing.

SupChooseFont proc uses xbx xdi hDlg:HWND, dCtlID:DWORD
  local CF:CHOOSEFONT, LogFnt:LOGFONT, cText[LF_FACESIZE + 16]:CHR, hDC:HDC, dSize:DWORD

  invoke MemZero, addr LogFnt, sizeof(LOGFONT)
  invoke GetDlgItemText, hDlg, dCtlID, addr cText, lengthof cText
  ;"Name,Size"
  mov dSize, 10
  invoke StrLScan, addr cText, ","
  .if xax != NULL
    mov CHR ptr [xax], 0
    add xax, sizeof(CHR)
    invoke SupSkipBlanks, xax
    invoke SupParseNum, xax
    .if ecx != 0 && eax != 0
      mov dSize, eax
    .endif
  .endif
  invoke StrLRTrim, addr cText, addr cText
  invoke StrCCopy, addr LogFnt.lfFaceName, addr cText, LF_FACESIZE - 1
  mov hDC, $invoke(GetDC, NULL)
  invoke GetDeviceCaps, hDC, LOGPIXELSY
  mov ebx, eax
  invoke ReleaseDC, NULL, hDC
  invoke MulDiv, dSize, ebx, -72
  mov LogFnt.lfHeight, eax
  mov LogFnt.lfWeight, FW_NORMAL
  mov LogFnt.lfCharSet, DEFAULT_CHARSET

  invoke MemZero, addr CF, sizeof(CHOOSEFONT)
  mov CF.lStructSize, sizeof(CHOOSEFONT)
  m2m CF.hwndOwner, hDlg, xax
  lea xax, LogFnt
  mov CF.lpLogFont, xax
  mov CF.Flags, CF_SCREENFONTS or CF_FIXEDPITCHONLY or CF_INITTOLOGFONTSTRUCT or CF_NOVERTFONTS
  invoke ChooseFont, addr CF
  .if eax != FALSE
    mov eax, CF.iPointSize
    xor edx, edx
    mov ecx, 10
    div ecx
    mov dSize, eax
    lea xdi, cText
    invoke StrCopy, xdi, addr LogFnt.lfFaceName
    invoke StrLength, xdi
    lea xdi, [xdi + sizeof(CHR)*xax]
    WriteF xdi, ",¦UD", dSize
    invoke SetDlgItemText, hDlg, dCtlID, addr cText
  .endif
  ret
SupChooseFont endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SupPickFolder
; Purpose:    Let the user pick a folder for an edit control.
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: Edit control ID.
; Return:     Nothing.

SupPickFolder proc hDlg:HWND, dCtlID:DWORD
  local pIFODlg:POINTER, pIShellItem:POINTER, pDirName:PSTRING

  invoke CoCreateInstance, offset CLSID_FileOpenDialog, NULL, CLSCTX_INPROC_SERVER, \
                           offset IID_IFileOpenDialog, addr pIFODlg
  .if SUCCEEDED(eax)
    ICall pIFODlg::IFileOpenDialog.SetOptions, FOS_PICKFOLDERS or FOS_PATHMUSTEXIST
    ICall pIFODlg::IFileOpenDialog.Show, hDlg
    .if SUCCEEDED(eax)
      m2z pIShellItem
      ICall pIFODlg::IFileOpenDialog.GetResult, addr pIShellItem
      .if SUCCEEDED(eax) && pIShellItem != NULL
        ICall pIShellItem::IShellItem.GetDisplayName, SIGDN_FILESYSPATH, addr pDirName
        .if SUCCEEDED(eax)
          invoke SetDlgItemText, hDlg, dCtlID, pDirName
          invoke CoTaskMemFree, pDirName
        .endif
        ICall pIShellItem::IShellItem.Release
      .endif
    .endif
    ICall pIFODlg::IFileOpenDialog.Release
  .endif
  ret
SupPickFolder endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SetupJump
; Purpose:    Open ADE.ini in an Editor and show the section of cSetupJumpSection.
; Arguments:  Arg1: -> Application.
; Return:     Nothing.

SetupJump proc uses xbx xdi xsi pApp:POINTER
  local dLine:DWORD, dLen:DWORD, cLine[64]:CHR, pBuf:PSTRING, dCount:DWORD, pIni:PSTRING

  mov xsi, pApp
  mov pIni, $invoke(SupIniFile)
  OCall xsi::Application.LaunchEditor, pIni, SW_SHOW
  .if xax == NULL
    ret
  .endif
  mov xbx, xax                                          ;xbx -> Editor
  mov dLine, 0
  .if cSetupJumpSection != 0
    invoke StrLength, addr cSetupJumpSection
    mov dLen, eax
    xor edi, edi
    .while edi < [xbx].$Obj(Editor).Lines.dCount
      mov dCount, edi
      OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, dCount
      .if xax != NULL && [xax].$Obj(EditorLine).pBuffer != NULL
        mov ecx, [xax].$Obj(EditorLine).dLength
        .if ecx >= dLen
          m2m pBuf, [xax].$Obj(EditorLine).pBuffer, xcx
          mov ecx, dLen
          inc ecx                                       ;Including the ZTC
          mov dCount, ecx
          invoke StrCCopy, addr cLine, pBuf, dCount
          invoke StrIComp, addr cLine, addr cSetupJumpSection
          .if eax == 0
            mov dLine, edi
            .break
          .endif
        .endif
      .endif
      inc edi
    .endw
  .endif
  invoke EditorGotoLine, xbx, dLine, 0
  ret
SetupJump endp



; ==================================================================================================
;    SetupPage implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     SetupPage.CtlsGet
; Purpose:    Write the changed settings of the page to ADE.ini.
; Arguments:  None.
; Return:     eax = TRUE.

Method SetupPage.CtlsGet, uses xbx xsi
  SetObject xsi
  mov xbx, [xsi].pItems
  .if xbx != NULL && [xsi].hWnd != 0
    .while [xbx].SETUPITEM.dKind != SIK_END
      invoke SupItemSave, [xsi].hWnd, xbx, [xsi].pPrefix
      add xbx, sizeof(SETUPITEM)
    .endw
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SetupPage.CtlsSet
; Purpose:    Set the controls of the page from ADE.ini.
; Arguments:  None.
; Return:     eax = TRUE.

Method SetupPage.CtlsSet, uses xbx xsi
  SetObject xsi
  mov xbx, [xsi].pItems
  .if xbx != NULL
    .while [xbx].SETUPITEM.dKind != SIK_END
      invoke SupItemLoad, [xsi].hWnd, xbx, [xsi].pPrefix
      add xbx, sizeof(SETUPITEM)
    .endw
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SetupPage.OnCommand
; Purpose:    Event procedure for WM_COMMAND message: color and font buttons, folder search and
;             the buttons that open ADE.ini.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method SetupPage.OnCommand, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local dCtlID:DWORD, pName:PSTRING

  ANNOTATION use:lParam

  SetObject xsi
  mov eax, DWORD ptr wParam
  shr eax, 16
  .if eax != BN_CLICKED
    movzx ecx, WORD ptr wParam
    .if ecx == 1710 && eax == LBN_SELCHANGE             ;Blocked folders: Remove needs a selection
      invoke GitSupFolderState, [xsi].hWnd
    .endif
    mov eax, 1
    ExitMethod
  .endif
  movzx eax, WORD ptr wParam
  mov dCtlID, eax

  .if eax == 1106                                       ;Backup directory
    invoke SupPickFolder, [xsi].hWnd, 1105
  .elseif eax == 1707                                   ;GitHub: all colors automatic
    mov ebx, 1701
    .while ebx <= 1706
      invoke SupColorSet, [xsi].hWnd, ebx, SCB_OPTIONAL
      inc ebx
    .endw
  .elseif eax == 1711                                   ;GitHub: blocked folders
    invoke GitSupFolderAdd, [xsi].hWnd
  .elseif eax == 1712
    invoke GitSupFolderRemove, [xsi].hWnd
  .elseif eax >= 1550 && eax <= 1552                    ;Keywords, folding and autocomplete rules
    .if eax == 1550
      lea xcx, szSupKeywords
    .elseif eax == 1551
      lea xcx, szSupFolding
    .else
      lea xcx, szSupAutocomplete
    .endif
    mov pName, xcx
    lea xdi, cSetupJumpSection
    mov CHR ptr [xdi], "["
    add xdi, sizeof(CHR)
    .if [xsi].pPrefix != NULL
      invoke StrECopy, xdi, [xsi].pPrefix
      mov xdi, xax
      mov CHR ptr [xdi], " "
      add xdi, sizeof(CHR)
    .endif
    invoke StrECopy, xdi, pName
    mov CHR ptr [xax], "]"
    mov CHR ptr [xax + sizeof(CHR)], 0
    mov xax, [xsi].pOwner                               ;xax -> SetupDialog
    invoke PostMessage, [xax].$Obj(SetupDialog).hWnd, WM_COMMAND, IDC_SETUP_JUMP, 0
  .else
    invoke SupFindItem, [xsi].pItems, dCtlID
    .if xax != NULL
      mov edx, [xax].SETUPITEM.dKind
      .if edx == SIK_COLOR || edx == SIK_COLORLIST || (edx == SIK_STYLE && ecx <= 1)
        invoke SupChooseColor, [xsi].hWnd, dCtlID
      .elseif edx == SIK_FONT
        invoke SupChooseFont, [xsi].hWnd, dCtlID
      .endif
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SetupPage.OnContextMenu
; Purpose:    Event procedure for WM_CONTEXTMENU message: a right click on an optional color
;             button (background of a text style) resets it to the default.
; Arguments:  Arg1: First message parameter (window HANDLE).
;             Arg2: Second message parameter.
; Return:     eax = TRUE if handled.

Method SetupPage.OnContextMenu, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local dCtlID:DWORD

  ANNOTATION use:lParam

  SetObject xsi
  invoke GetWindowLongPtr, wParam, GWLP_USERDATA
  .ifBitSet eax, SCB_OPTIONAL
    mov ebx, eax
    BitClr ebx, SCB_SET
    mov dCtlID, $32($invoke(GetDlgCtrlID, wParam))
    invoke SupColorSet, [xsi].hWnd, dCtlID, ebx
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SetupPage.OnDrawItem
; Purpose:    Event procedure for WM_DRAWITEM message: draw a color button (BS_OWNERDRAW). A button
;             without color (default) is hatched.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter (-> DRAWITEMSTRUCT).
; Return:     eax = TRUE.

Method SetupPage.OnDrawItem, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Rect:RECT, hBrush:HBRUSH, dState:DWORD

  ANNOTATION use:wParam

  SetObject xsi
  mov xbx, lParam
  .if [xbx].DRAWITEMSTRUCT.CtlType != ODT_BUTTON
    xor eax, eax
    ExitMethod
  .endif
  s2s Rect, [xbx].DRAWITEMSTRUCT.rcItem, xax, xcx
  mov dState, DFCS_BUTTONPUSH
  .ifBitSet [xbx].DRAWITEMSTRUCT.itemState, ODS_SELECTED
    BitSet dState, DFCS_PUSHED
  .endif
  invoke DrawFrameControl, [xbx].DRAWITEMSTRUCT.hDC, addr Rect, DFC_BUTTON, dState
  invoke InflateRect, addr Rect, -3, -3
  invoke GetWindowLongPtr, [xbx].DRAWITEMSTRUCT.hwndItem, GWLP_USERDATA
  .ifBitSet eax, SCB_SET
    and eax, 0FFFFFFh
    mov dState, eax                                     ;Reused: color
    invoke CreateSolidBrush, dState
  .else
    invoke CreateHatchBrush, HS_BDIAGONAL, $RGB(128,128,128)   ;Default
  .endif
  mov hBrush, xax
  invoke FillRect, [xbx].DRAWITEMSTRUCT.hDC, addr Rect, hBrush
  invoke DeleteObject, hBrush
  mov hBrush, $invoke(GetStockObject, BLACK_BRUSH)
  invoke FrameRect, [xbx].DRAWITEMSTRUCT.hDC, addr Rect, hBrush
  .ifBitSet [xbx].DRAWITEMSTRUCT.itemState, ODS_FOCUS
    invoke InflateRect, addr Rect, 2, 2
    invoke DrawFocusRect, [xbx].DRAWITEMSTRUCT.hDC, addr Rect
  .endif
  mov eax, TRUE
MethodEnd



; ==================================================================================================
;    SetupDialog implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     SetupDialog.CtlsGet
; Purpose:    Write the changed settings of all pages to ADE.ini.
; Arguments:  None.
; Return:     eax = TRUE.

Method SetupDialog.CtlsGet, uses xsi
  SetObject xsi
  OCall [xsi].PageGeneral::SetupPage.CtlsGet
  OCall [xsi].PageSolution::SetupPage.CtlsGet
  OCall [xsi].PageFileTypes::SetupPage.CtlsGet
  OCall [xsi].PageAsm::SetupPage.CtlsGet
  OCall [xsi].PageRes::SetupPage.CtlsGet
  OCall [xsi].PageTxt::SetupPage.CtlsGet
  OCall [xsi].PageOut::SetupPage.CtlsGet
  OCall [xsi].PageGitHub::SetupPage.CtlsGet
  OCall [xsi].PageKeys::KeysPage.CtlsGet                 ;Applied immediately
  invoke SupIniNormalize                                ;Repair what the INI APIs did to ADE.ini
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SetupDialog.CtlsSet
; Purpose:    Nothing to set: the pages set their own controls.
; Arguments:  None.
; Return:     eax = TRUE.

Method SetupDialog.CtlsSet
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SetupDialog.Done
; Purpose:    Finalize the SetupDialog object.
; Arguments:  None.
; Return:     Nothing.

Method SetupDialog.Done, uses xsi
  SetObject xsi
  OCall [xsi].PageGeneral::SetupPage.Done
  OCall [xsi].PageSolution::SetupPage.Done
  OCall [xsi].PageFileTypes::SetupPage.Done
  OCall [xsi].PageAsm::SetupPage.Done
  OCall [xsi].PageRes::SetupPage.Done
  OCall [xsi].PageTxt::SetupPage.Done
  OCall [xsi].PageOut::SetupPage.Done
  invoke GitSupTipsDone
  OCall [xsi].PageGitHub::SetupPage.Done
  OCall [xsi].PageKeys::KeysPage.Done
  OCall [xsi].TabControl::WinPrimer.Done
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SetupDialog.Init
; Purpose:    Initialize a SetupDialog object.
; Arguments:  Arg1: -> Owner object.
;             Arg2: -> Parent window HANDLE.
; Return:     Nothing.

Method SetupDialog.Init, uses xsi, pOwner:POINTER, hParent:HWND
  SetObject xsi
  ACall xsi.Init, pOwner, hParent, $OfsCStr("DIALOGSETUP")
  mov cSetupJumpSection, 0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SetupDialog.OnCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method SetupDialog.OnCommand, uses xsi, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use:lParam

  SetObject xsi
  LoWord(wParam)
  .if ax == IDOK
    OCall xsi.CtlsGet
    OCall xsi.DestroyDialog, IDOK
  .elseif ax == IDCANCEL
    OCall xsi.DestroyDialog, IDCANCEL
  .elseif ax == IDC_SETUP_OPENINI || ax == IDC_SETUP_JUMP
    .if ax == IDC_SETUP_OPENINI
      mov cSetupJumpSection, 0                          ;Top of ADE.ini
    .endif
    OCall xsi.CtlsGet                                   ;Save first, ADE.ini is opened next
    OCall xsi.DestroyDialog, IDC_SETUP_JUMP
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  SetupTabInsert
; Purpose:    Insert a tab. Its lParam is the window of the page.
; Arguments:  Arg1: Tab control HANDLE.
;             Arg2: Index.
;             Arg3: Page window HANDLE.
;             Arg4: -> Text.
; Return:     Nothing.

SetupTabInsert proc hTab:HWND, dIndex:DWORD, hPage:HWND, pText:PSTRING
  local TCI:TC_ITEM

  mov TCI.mask_, TCIF_PARAM or TCIF_TEXT or TCIF_IMAGE
  m2m TCI.pszText, pText, xax
  mov TCI.iImage, -1
  m2m TCI.lParam, hPage, xax
  invoke SendMessage, hTab, TCM_INSERTITEM, dIndex, addr TCI
  ret
SetupTabInsert endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SetupTabShow
; Purpose:    Show or hide the page of the selected tab.
; Arguments:  Arg1: Tab control HANDLE.
;             Arg2: SW_xxx.
; Return:     Nothing.

SetupTabShow proc hTab:HWND, dShow:DWORD
  local TCI:TC_ITEM, dIndex:DWORD

  mov TCI.mask_, TCIF_PARAM
  m2z TCI.lParam
  mov dIndex, $32($invoke(SendMessage, hTab, TCM_GETCURSEL, 0, 0))
  invoke SendMessage, hTab, TCM_GETITEM, dIndex, addr TCI
  .if TCI.lParam != 0
    invoke ShowWindow, TCI.lParam, dShow
  .endif
  ret
SetupTabShow endp

; --------------------------------------------------------------------------------------------------
; Method:     SetupDialog.OnNotify
; Purpose:    Event procedure for WM_NOTIFY message: show the page of the selected tab.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero, the selection may change.

Method SetupDialog.OnNotify, uses xbx, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use:wParam

  SetObject xcx
  mov xbx, lParam
  mov xax, [xbx].NMHDR.hwndFrom
  .if xax != 0 && xax == [xcx].TabControl.hWnd
    .if [xbx].NMHDR.code == TCN_SELCHANGING
      invoke SetupTabShow, [xbx].NMHDR.hwndFrom, SW_HIDE
    .elseif [xbx].NMHDR.code == TCN_SELCHANGE
      invoke SetupTabShow, [xbx].NMHDR.hwndFrom, SW_SHOWDEFAULT
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SetupDialog.OnInitDialog
; Purpose:    Event procedure for WM_INITDIALOG message: create the tab control and the pages.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = FALSE.

SupAddPage macro Page:req, Index:req, Template:req, Items:req, Prefix:req, Title:req
  lea xdi, [xsi].Page
  m2m [xdi].$Obj(SetupPage).pItems, Items, xax
  m2m [xdi].$Obj(SetupPage).pPrefix, Prefix, xax
  OCall xdi::SetupPage.Init, xsi, [xbx].$Obj(WinPrimer).hWnd, $OfsCStr(Template), NULL
  OCall xdi::SetupPage.Show
  if Index eq 0
    invoke ShowWindow, [xdi].$Obj(SetupPage).hWnd, SW_SHOWDEFAULT
  else
    invoke ShowWindow, [xdi].$Obj(SetupPage).hWnd, SW_HIDE
  endif
  invoke AppTrStr, $OfsCStr(Title)
  invoke SetupTabInsert, [xbx].$Obj(WinPrimer).hWnd, Index, [xdi].$Obj(SetupPage).hWnd, xax
endm

SupPlacePage macro Page:req
  invoke SetWindowPos, [xsi].Page.hWnd, HWND_TOP, PageRect.left, PageRect.top, dPageW, dPageH, \
                       SWP_NOACTIVATE
endm

SupShowCtl macro CtlID:req
  invoke GetDlgItem, [xsi].hWnd, CtlID
  .if xax != 0
    mov xdi, xax
    invoke SetWindowPos, xdi, HWND_TOP, 0, 0, 0, 0, \
                         SWP_NOMOVE or SWP_NOSIZE or SWP_NOACTIVATE or SWP_SHOWWINDOW
    invoke InvalidateRect, xdi, NULL, TRUE
  .endif
endm

Method SetupDialog.OnInitDialog, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local ClientRect:RECT, BtnRect:RECT, PageRect:RECT, dPageW:DWORD, dPageH:DWORD
  local sdTabTop:SDWORD, dTabWidth:DWORD, dTabHeight:DWORD
  local ICCE:INITCOMMONCONTROLSEX

  SetObject xsi
  ;Tab control: the client area above the buttons
  invoke GetClientRect, [xsi].hWnd, addr ClientRect
  invoke GetDlgItem, [xsi].hWnd, IDOK
  mov xcx, xax
  invoke GetWindowRect, xcx, addr BtnRect
  invoke ScreenToClient, [xsi].hWnd, addr BtnRect
  invoke NdtTop, [xsi].hWnd                             ;Below the Neo caption
  mov ebx, eax
  add eax, 6
  mov sdTabTop, eax
  mov eax, ClientRect.right
  sub eax, 12
  mov dTabWidth, eax
  mov eax, BtnRect.top
  sub eax, 12
  sub eax, ebx
  mov dTabHeight, eax
  ;WS_EX_CONTROLPARENT: TAB key into the pages
  invoke CreateWindowEx, WS_EX_CONTROLPARENT, offset szNeoTabClass, NULL, STSTYLE, \
                         6, sdTabTop, dTabWidth, dTabHeight, [xsi].hWnd, IDC_SETUP_TAB, hInstance, NULL
  lea xbx, [xsi].TabControl
  OCall xbx::WinPrimer.Init, xsi, xax
  ;Behind the buttons of the dialog (it is created last => it would be on top)
  invoke SetWindowPos, [xbx].$Obj(WinPrimer).hWnd, HWND_BOTTOM, 0, 0, 0, 0, \
                       SWP_NOMOVE or SWP_NOSIZE or SWP_NOACTIVATE

  SupAddPage PageGeneral,   0, "SETUP_GENERAL",   <offset SupGeneralItems>,  NULL, "General"
  SupAddPage PageSolution,  1, "SETUP_SOLUTION",  <offset SupSolutionItems>, NULL, "Solution Manager"
  SupAddPage PageFileTypes, 2, "SETUP_FILETYPES", <offset SupFileTypeItems>, NULL, "File types"
  ;Keys: list view and hotkey control (the dialog is not created if a class is not registered)
  mov ICCE.dwSize, sizeof(INITCOMMONCONTROLSEX)
  mov ICCE.dwICC, ICC_LISTVIEW_CLASSES or ICC_HOTKEY_CLASS
  invoke InitCommonControlsEx, addr ICCE
  lea xdi, [xsi].PageKeys
  OCall xdi::KeysPage.Init, xsi, [xbx].$Obj(WinPrimer).hWnd, $OfsCStr("SETUP_KEYS"), NULL
  OCall xdi::KeysPage.Show
  invoke ShowWindow, [xdi].$Obj(KeysPage).hWnd, SW_HIDE
  invoke AppTrStr, $OfsCStr("Keys")
  invoke SetupTabInsert, [xbx].$Obj(WinPrimer).hWnd, 3, [xdi].$Obj(KeysPage).hWnd, xax
  SupAddPage PageAsm,       4, "SETUP_EDITOR",    <offset SupEditorItems>, <$OfsCStr("ASM")>, "ASM editor"
  SupAddPage PageRes,       5, "SETUP_EDITOR",    <offset SupEditorItems>, <$OfsCStr("RES")>, "RES editor"
  SupAddPage PageTxt,       6, "SETUP_EDITOR",    <offset SupEditorItems>, <$OfsCStr("TXT")>, "TXT editor"
  SupAddPage PageOut,       7, "SETUP_EDITOR",    <offset SupEditorItems>, <$OfsCStr("OUT")>, "Output"
  SupAddPage PageGitHub,    8, "SETUP_GITHUB",    <offset SupGitHubItems>, NULL, "GitHub"
  invoke GitSupTipsNew, [xdi].$Obj(SetupPage).hWnd

  ;Page area inside the tab control, below the tab strip. It is only known now that the tabs
  ;  exist (client coordinates of the tab control).
  invoke GetClientRect, [xbx].$Obj(WinPrimer).hWnd, addr PageRect
  invoke SendMessage, [xbx].$Obj(WinPrimer).hWnd, TCM_ADJUSTRECT, FALSE, addr PageRect
  mov eax, PageRect.right
  sub eax, PageRect.left
  mov dPageW, eax
  mov eax, PageRect.bottom
  sub eax, PageRect.top
  mov dPageH, eax
  SupPlacePage PageGeneral
  SupPlacePage PageSolution
  SupPlacePage PageFileTypes
  SupPlacePage PageAsm
  SupPlacePage PageRes
  SupPlacePage PageTxt
  SupPlacePage PageOut
  SupPlacePage PageGitHub
  SupPlacePage PageKeys
  invoke SendMessage, [xbx].$Obj(WinPrimer).hWnd, TCM_SETCURSEL, 0, 0
  .if dSupStartTab != 0
    invoke SetupTabShow, [xbx].$Obj(WinPrimer).hWnd, SW_HIDE
    invoke SendMessage, [xbx].$Obj(WinPrimer).hWnd, TCM_SETCURSEL, dSupStartTab, 0
    invoke SetupTabShow, [xbx].$Obj(WinPrimer).hWnd, SW_SHOWDEFAULT
    mov dSupStartTab, 0
  .endif

  ;The controls of the dialog stay visible above the tab control and the pages
  SupShowCtl IDOK
  SupShowCtl IDCANCEL
  SupShowCtl IDC_SETUP_OPENINI
  SupShowCtl IDC_SETUP_NOTE

  invoke AppTrDialog, [xsi].hWnd                        ;Dialog, buttons and all pages
  ACall xsi.OnInitDialog, wParam, lParam
MethodEnd
