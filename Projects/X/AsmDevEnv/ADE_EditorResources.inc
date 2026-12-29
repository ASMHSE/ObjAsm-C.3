; ==================================================================================================
; Title:      ACE_EditorResources.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment.
; ==================================================================================================


;General Editor Options (EditorResources)
ERF_REVERSE_MOUSE_WHEEL_VERT  equ   BIT00     ;Reverse vertical mouse wheel rotation
ERF_REVERSE_MOUSE_WHEEL_HORZ  equ   BIT01     ;Reverse horizontal mouse wheel rotation
ERF_TAB_2_SPACES              equ   BIT02
ERF_SHOW_ALIGN_LINES          equ   BIT03
ERF_TAB_TO_SPACE              equ   BIT04
ERF_DRAW_BLANKS               equ   BIT05     ;Dot for spaces, arrow for TABs
ERF_NO_SYNTAX_COLORS          equ   BIT06     ;SyntaxColors=OFF: all text uses "Regular"

;Editor File Format
EFF_UNKNOWN                   equ   0
EFF_ANSI                      equ   1
EFF_UTF8                      equ   2         ;Without BOM
EFF_UTF8BOM                   equ   3         ;With BOM
EFF_UTF16BOM                  equ   4         ;UTF-16 LE with BOM
EFF_UTF16                     equ   5         ;UTF-16 LE without BOM (detected on load)

;FILETYPEINFO.dFileFormat of the FileTypeCollection holds the encodings allowed for a file type:
;  bits 0..7 = default encoding (new files, data without BOM), bit (8 + EFF_xxx) = EFF_xxx allowed.
;  The Editor's own FILETYPEINFO.dFileFormat holds only the encoding of the loaded file (EFF_xxx).
EFF_DEFAULT_MASK              equ   0FFh
EFF_ALLOWED_SHIFT             equ   8

;Editor Content Type
ECT_TXT                       equ   0
ECT_ASM                       equ   1
ECT_RES                       equ   2
ECT_OUT                       equ   3         ;Output (script and build output)

;Editor Line Termination
ELT_CRLF                      equ   0         ;Windows
ELT_LF                        equ   1         ;Unix
ELT_CR                        equ   2         ;Macintosh
ELT_NULL                      equ   3         ;


; ==================================================================================================
; EditorResources implementation
; ==================================================================================================

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  ChangeColorEntry
; Purpose:    Parse one entry of a comma separated color list.
; Arguments:  Arg1: -> Entry (terminated by "," or ZTC).
;             Arg2: Default color (used if the entry is not a valid color).
; Return:     eax = COLORREF.
;             ecx = TRUE if the entry holds a color, FALSE if it is empty.
;             xdx -> Next entry or NULL.

ChangeColorEntry proc uses xbx xdi pEntry:PSTRING, dDefault:DWORD
  local cPart[40]:CHR

  ;Copy the entry, look for a digit
  mov xbx, pEntry
  .while CHR ptr [xbx] == " " || CHR ptr [xbx] == TAB   ;Leading blanks
    add xbx, sizeof(CHR)
  .endw
  lea xdi, cPart
  xor ecx, ecx                                          ;Number of chars
  xor edx, edx                                          ;Digit found
  .while ecx < lengthof cPart - 1
    movzx eax, CHR ptr [xbx]
    .break .if eax == 0 || eax == ","
    .break .if eax == " " || eax == TAB || eax == ";"   ;Trailing blanks or comment
    .if eax >= "0" && eax <= "9"
      inc edx
    .endif
    mov CHR ptr [xdi + sizeof(CHR)*xcx], ax
    inc ecx
    add xbx, sizeof(CHR)
  .endw
  mov CHR ptr [xdi + sizeof(CHR)*xcx], 0
  .while CHR ptr [xbx] != 0 && CHR ptr [xbx] != ","     ;Rest of a too long entry
    add xbx, sizeof(CHR)
  .endw
  .if CHR ptr [xbx] == ","
    add xbx, sizeof(CHR)                                ;Next entry
  .else
    xor ebx, ebx
  .endif
  .if edx == 0
    mov eax, dDefault
    xor ecx, ecx                                        ;Empty => not shown
  .else
    invoke GetColorFromString, addr cPart, dDefault
    mov ecx, TRUE
  .endif
  mov xdx, xbx
  ret
ChangeColorEntry endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ChangeColorsLoad
; Purpose:    Create the brushes of the change markers from the ChangeColors value.
; Arguments:  Arg1: -> EditorResources.
;             Arg2: -> Value ("not saved, saved") or NULL (key missing => defaults).
; Return:     Nothing.

ChangeColorsLoad proc uses xbx xsi pRes:POINTER, pValue:PSTRING
  local dDirty:DWORD, dSaved:DWORD, dShowDirty:DWORD, dShowSaved:DWORD

  mov xsi, pRes
  mov dDirty, DefaultChangeDirty
  mov dSaved, DefaultChangeSaved
  mov dShowDirty, TRUE
  mov dShowSaved, TRUE
  mov xbx, pValue
  .if xbx != NULL && CHR ptr [xbx] == 0
    xor ebx, ebx                                        ;Empty value = key missing => defaults
  .endif
  .if xbx != NULL
    invoke ChangeColorEntry, xbx, DefaultChangeDirty
    mov dDirty, eax
    mov dShowDirty, ecx
    mov xbx, xdx
    .if xbx != NULL
      invoke ChangeColorEntry, xbx, DefaultChangeSaved
      mov dSaved, eax
      mov dShowSaved, ecx
    .else
      mov dShowSaved, FALSE                             ;Only one entry
    .endif
  .endif
  .if [xsi].$Obj(EditorResources).hBrushChangeDirty != 0
    invoke DeleteObject, [xsi].$Obj(EditorResources).hBrushChangeDirty
    mov [xsi].$Obj(EditorResources).hBrushChangeDirty, 0
  .endif
  .if [xsi].$Obj(EditorResources).hBrushChangeSaved != 0
    invoke DeleteObject, [xsi].$Obj(EditorResources).hBrushChangeSaved
    mov [xsi].$Obj(EditorResources).hBrushChangeSaved, 0
  .endif
  m2m [xsi].$Obj(EditorResources).dClrChangeDirty, dDirty, eax
  m2m [xsi].$Obj(EditorResources).dClrChangeSaved, dSaved, eax
  .if dShowDirty != FALSE
    mov [xsi].$Obj(EditorResources).hBrushChangeDirty, $invoke(CreateSolidBrush, dDirty)
  .endif
  .if dShowSaved != FALSE
    mov [xsi].$Obj(EditorResources).hBrushChangeSaved, $invoke(CreateSolidBrush, dSaved)
  .endif
  ret
ChangeColorsLoad endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LineMarksFree
; Purpose:    Release the stripe brushes of the line marks and clear the list.
; Arguments:  Arg1: -> EditorResources.
; Return:     Nothing.

LineMarksFree proc uses xbx xsi pRes:POINTER
  mov xsi, pRes
  mov xbx, [xsi].$Obj(EditorResources).pLineMarks
  .if xbx != NULL
    .while [xsi].$Obj(EditorResources).dLineMarkCount != 0
      dec [xsi].$Obj(EditorResources).dLineMarkCount
      .if [xbx].LINEMARK.hStripeBrush != 0
        invoke DeleteObject, [xbx].LINEMARK.hStripeBrush
        mov [xbx].LINEMARK.hStripeBrush, 0
      .endif
      add xbx, sizeof(LINEMARK)
    .endw
  .endif
  mov [xsi].$Obj(EditorResources).dLineMarkCount, 0
  ret
LineMarksFree endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LineMarkParse
; Purpose:    Parse a line mark: "Text", line color, stripe color [, opacity]
;             The text can be quoted to keep blanks (e.g. "Error "). An empty color is not used.
; Arguments:  Arg1: -> LINEMARK.
;             Arg2: -> Value.
; Return:     eax = TRUE if the line mark is valid (it has a text).

LineMarkParse proc uses xbx xdi xsi pMark:POINTER, pValue:PSTRING
  local dStripe:DWORD, dHasStripe:DWORD

  mov xdi, pMark
  mov xsi, pValue
  .while CHR ptr [xsi] == " " || CHR ptr [xsi] == TAB
    add xsi, sizeof(CHR)
  .endw
  ;Text
  xor ebx, ebx                                          ;Chars
  .if CHR ptr [xsi] == '"'
    add xsi, sizeof(CHR)
    .while CHR ptr [xsi] != 0 && CHR ptr [xsi] != '"'
      .if ebx < LINEMARK_CHARS - 1
        movzx eax, CHR ptr [xsi]
        mov [xdi + sizeof(CHR)*xbx].LINEMARK.cText, ax
        inc ebx
      .endif
      add xsi, sizeof(CHR)
    .endw
    .if CHR ptr [xsi] == '"'
      add xsi, sizeof(CHR)
    .endif
  .else
    .while CHR ptr [xsi] != 0 && CHR ptr [xsi] != ","
      .if ebx < LINEMARK_CHARS - 1
        movzx eax, CHR ptr [xsi]
        mov [xdi + sizeof(CHR)*xbx].LINEMARK.cText, ax
        inc ebx
      .endif
      add xsi, sizeof(CHR)
    .endw
    .while ebx != 0                                     ;Trailing blanks
      movzx eax, [xdi + sizeof(CHR)*xbx - sizeof(CHR)].LINEMARK.cText
      .break .if eax != " " && eax != TAB
      dec ebx
    .endw
  .endif
  mov [xdi + sizeof(CHR)*xbx].LINEMARK.cText, 0
  mov [xdi].LINEMARK.dLength, ebx
  mov [xdi].LINEMARK.dAlpha, 0
  mov [xdi].LINEMARK.hStripeBrush, 0
  .if ebx == 0
    xor eax, eax
    ret
  .endif
  ;Up to the first comma
  .while CHR ptr [xsi] != 0 && CHR ptr [xsi] != ","
    add xsi, sizeof(CHR)
  .endw
  .if CHR ptr [xsi] == 0
    mov eax, TRUE                                       ;Text only: nothing drawn
    ret
  .endif
  add xsi, sizeof(CHR)

  ;Line color
  invoke ChangeColorEntry, xsi, 0
  mov [xdi].LINEMARK.dTint, eax
  .if ecx != FALSE
    mov [xdi].LINEMARK.dAlpha, 64                       ;Default opacity
  .endif
  mov xsi, xdx
  ;Stripe color
  .if xsi != NULL
    invoke ChangeColorEntry, xsi, 0
    mov dStripe, eax
    mov dHasStripe, ecx
    mov xsi, xdx
    .if dHasStripe != FALSE
      mov [xdi].LINEMARK.hStripeBrush, $invoke(CreateSolidBrush, dStripe)
    .endif
  .endif
  ;Opacity
  .if xsi != NULL && [xdi].LINEMARK.dAlpha != 0
    .while CHR ptr [xsi] == " " || CHR ptr [xsi] == TAB
      add xsi, sizeof(CHR)
    .endw
    xor ebx, ebx
    xor ecx, ecx                                        ;Digits
    .while TRUE
      movzx eax, CHR ptr [xsi]
      .break .if eax < "0" || eax > "9"
      sub eax, "0"
      imul ebx, ebx, 10
      add ebx, eax
      inc ecx
      add xsi, sizeof(CHR)
    .endw
    .if ecx != 0
      .if ebx > 255
        mov ebx, 255
      .endif
      mov [xdi].LINEMARK.dAlpha, ebx
    .endif
  .endif
  mov eax, TRUE
  ret
LineMarkParse endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LineMarksLoad
; Purpose:    Load the line marks of an editor type ("[xxx Line Marks]": LM0, LM1, ...).
; Arguments:  Arg1: -> EditorResources.
;             Arg2: -> Ini-File Name.
;             Arg3: -> Section prefix ("ASM", "RES", "TXT", "OUT").
;             Arg4: hDC used to create resources.
; Return:     Nothing.

LineMarksLoad proc uses xbx xdi xsi pRes:POINTER, pIniFullFileName:PSTRING, pSectionPrefix:PSTRING, hDC:HDC
  local cSectionName[50]:CHR, cItemName[20]:CHR, pItem:PSTRING, dIndex:DWORD

  mov xsi, pRes
  invoke LineMarksFree, xsi
  .if [xsi].$Obj(EditorResources).pLineMarks == NULL
    MemAlloc LINEMARK_MAX*sizeof(LINEMARK), MEM_INIT_ZERO
    mov [xsi].$Obj(EditorResources).pLineMarks, xax
    .if xax == NULL
      ret
    .endif
  .endif
  m2z pItem
  lea xdi, cSectionName
  WriteF xdi, "¦ST Line Marks", pSectionPrefix
  mov dIndex, 0
  .while dIndex < LINEMARK_MAX
    lea xdi, cItemName
    WriteF xdi, "LM¦UD", dIndex
    invoke IniReadMStr, addr pItem, addr cSectionName, addr cItemName, NULL, pIniFullFileName
    .break .if eax == 0                                 ;The numbering must be continuous
    mov eax, [xsi].$Obj(EditorResources).dLineMarkCount
    imul eax, eax, sizeof(LINEMARK)
    mov xbx, [xsi].$Obj(EditorResources).pLineMarks
    add xbx, xax
    invoke LineMarkParse, xbx, pItem
    .if eax != FALSE
      inc [xsi].$Obj(EditorResources).dLineMarkCount
    .endif
    inc dIndex
  .endw
  invoke IniFreeMStr, addr pItem

  ;1x1 pixel source DC for the line colors (AlphaBlend)
  .if [xsi].$Obj(EditorResources).dLineMarkCount != 0 && [xsi].$Obj(EditorResources).hMarkDC == 0
    mov [xsi].$Obj(EditorResources).hMarkDC, $invoke(CreateCompatibleDC, hDC)
    mov [xsi].$Obj(EditorResources).hMarkBmp, $invoke(CreateCompatibleBitmap, hDC, 1, 1)
    invoke SelectObject, [xsi].$Obj(EditorResources).hMarkDC, [xsi].$Obj(EditorResources).hMarkBmp
    mov [xsi].$Obj(EditorResources).hMarkPrvBmp, xax
  .endif
  ret
LineMarksLoad endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LineMarkAtEnd
; Purpose:    Check if a line ends with the text of a line mark without its trailing blank.
; Arguments:  Arg1: -> LINEMARK.
;             Arg2: -> EditorLine.
; Return:     eax = TRUE if it does.

LineMarkAtEnd proc uses xbx xdi xsi pMark:POINTER, pLine:POINTER
  mov xbx, pMark
  mov xdi, pLine
  mov ecx, [xbx].LINEMARK.dLength
  .if ecx < 2
    xor eax, eax
    ret
  .endif
  movzx eax, [xbx + sizeof(CHR)*xcx - sizeof(CHR)].LINEMARK.cText
  .if eax != " "
    xor eax, eax
    ret
  .endif
  dec ecx                                               ;Text without the blank
  mov edx, [xdi].$Obj(EditorLine).dLength
  .if edx < ecx
    xor eax, eax
    ret
  .endif
  sub edx, ecx                                          ;Start index in the line
  mov xsi, [xdi].$Obj(EditorLine).pBuffer
  lea xsi, [xsi + sizeof(CHR)*xdx]
  xor edx, edx
  .while edx < ecx
    movzx eax, CHR ptr [xsi + sizeof(CHR)*xdx]
    .if ax != [xbx + sizeof(CHR)*xdx].LINEMARK.cText
      xor eax, eax
      ret
    .endif
    inc edx
  .endw
  mov eax, TRUE
  ret
LineMarkAtEnd endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LineMarkFind
; Purpose:    Find the first line mark whose text is contained in an EditorLine.
; Arguments:  Arg1: -> EditorResources.
;             Arg2: -> EditorLine.
; Return:     xax -> LINEMARK or NULL.

LineMarkFind proc uses xbx xdi xsi pRes:POINTER, pLine:POINTER
  local dCount:DWORD

  mov xsi, pRes
  mov eax, [xsi].$Obj(EditorResources).dLineMarkCount
  mov xbx, [xsi].$Obj(EditorResources).pLineMarks
  .if eax == 0 || xbx == NULL
    xor eax, eax
    ret
  .endif
  mov dCount, eax
  mov xdi, pLine
  .if [xdi].$Obj(EditorLine).pBuffer == NULL || [xdi].$Obj(EditorLine).dLength == 0
    xor eax, eax
    ret
  .endif
  .while dCount != 0
    mov eax, [xbx].LINEMARK.dLength
    .if eax <= [xdi].$Obj(EditorLine).dLength
      invoke StrCCPos, [xdi].$Obj(EditorLine).pBuffer, [xdi].$Obj(EditorLine).dLength, \
                       addr [xbx].LINEMARK.cText, [xbx].LINEMARK.dLength
      .if xax != NULL
        mov xax, xbx
        ret
      .endif
    .endif
    ;A trailing blank of the text ("Error ") also matches the end of the line ("... ERROR")
    invoke LineMarkAtEnd, xbx, xdi
    .if eax != FALSE
      mov xax, xbx
      ret
    .endif
    add xbx, sizeof(LINEMARK)
    dec dCount
  .endw
  xor eax, eax
  ret
LineMarkFind endp

; --------------------------------------------------------------------------------------------------
; Popup colors: "[xxx Popups]" sections of ADE.ini (member list, interface, argument and structure
; tips). Keys and the number of colors they hold, in the order of POPUP_COLORS:
;   Background, Border, Text, Dim, Type, Accent, Match       1 color each
;   Select, Section, Footer                                  text, background
;   Badges   interface, inherited, own/method, API, proc, struct, letter
; Missing keys or colors keep the defaults (PopupDefaults).

CStr szPcBackground,  "Background"
CStr szPcBorder,      "Border"
CStr szPcText,        "Text"
CStr szPcDim,         "Dim"
CStr szPcType,        "Type"
CStr szPcAccent,      "Accent"
CStr szPcMatch,       "Match"
CStr szPcSelect,      "Select"
CStr szPcSection,     "Section"
CStr szPcFooter,      "Footer"
CStr szPcBadges,      "Badges"

.const
PopupKeyNames       POINTER   offset szPcBackground, offset szPcBorder, offset szPcText
                    POINTER   offset szPcDim, offset szPcType, offset szPcAccent, offset szPcMatch
                    POINTER   offset szPcSelect, offset szPcSection, offset szPcFooter
                    POINTER   offset szPcBadges
PopupKeyCounts      DWORD     1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 7
POPUP_KEYS          equ       11
;Defaults (COLORREF = 00BBGGRRh), dark blue
PopupDefaults       DWORD     00461414h                 ;Background  020:020:070
                    DWORD     00965A5Ah                 ;Border      090:090:150
                    DWORD     00FFEBEBh                 ;Text        235:235:255
                    DWORD     00C89696h                 ;Dim         150:150:200
                    DWORD     005AA0FFh                 ;Type        255:160:090
                    DWORD     00FFBEBEh                 ;Accent      190:190:255
                    DWORD     0078F0FFh                 ;Match       255:240:120
                    DWORD     00FFFFFFh, 00964628h      ;Select      255:255:255, 040:070:150
                    DWORD     00EBC8C8h, 00642424h      ;Section     200:200:235, 036:036:100
                    DWORD     00D7AFAFh, 002D0C0Ch      ;Footer      175:175:215, 012:012:045
                    DWORD     00D2D200h, 00DC8C8Ch, 005ADC5Ah, 0054A9FFh, 0050C850h, 00C8C800h
                    DWORD     002D0C0Ch                 ;Badges
.code

; --------------------------------------------------------------------------------------------------
; Procedure:  PopupColorsLoad
; Purpose:    Load the popup colors of an editor class from the "[xxx Popups]" section.
; Arguments:  Arg1: -> EditorResources.
;             Arg2: -> Ini file name.
;             Arg3: -> Section prefix (ASM, RES, TXT, OUT).
; Return:     Nothing.

PopupColorsLoad proc uses xbx xdi xsi pRes:POINTER, pIniFullFileName:PSTRING, pSectionPrefix:PSTRING
  local cSectionName[50]:CHR, pItem:PSTRING, dKey:DWORD, dCount:DWORD, pPos:POINTER

  m2z pItem
  lea xdi, cSectionName
  WriteF xdi, "¦ST Popups", pSectionPrefix

  ;Defaults
  mov xbx, pRes
  lea xdi, [xbx].$Obj(EditorResources).PopupColors
  lea xsi, PopupDefaults
  mov ecx, sizeof(POPUP_COLORS)/sizeof(DWORD)
  rep movsd

  lea xdi, [xbx].$Obj(EditorResources).PopupColors
  mov dKey, 0
  .while dKey < POPUP_KEYS
    mov ecx, dKey
    lea xax, PopupKeyCounts
    mov eax, [xax + sizeof(DWORD)*xcx]
    mov dCount, eax
    lea xax, PopupKeyNames
    mov xsi, [xax + sizeof(POINTER)*xcx]
    invoke IniReadMStr, addr pItem, addr cSectionName, xsi, NULL, pIniFullFileName
    .if eax != 0 && pItem != NULL
      m2m pPos, pItem, xax
      xor ebx, ebx
      .while ebx < dCount
        invoke GetColorFromString, pPos, DWORD ptr [xdi + sizeof(DWORD)*xbx]
        mov DWORD ptr [xdi + sizeof(DWORD)*xbx], eax
        .break .if xcx == NULL
        add xcx, sizeof(CHR)                            ;Behind ","
        mov pPos, xcx
        inc ebx
      .endw
    .endif
    mov eax, dCount
    lea xdi, [xdi + sizeof(DWORD)*xax]
    inc dKey
  .endw
  invoke IniFreeMStr, addr pItem
  ret
PopupColorsLoad endp

; ==================================================================================================
; High contrast (ADE_Contrast.inc): the colors of ADE.ini are kept in CfgColors (ErColorsSave).
; HcApply replaces them by system colors while high contrast is on and restores them afterwards.
; ==================================================================================================

.const
;System colors of the DRAW_ATTRs in high contrast (order of ErAttrAt): foreground, background
ErHcAttrColors      BYTE      COLOR_WINDOWTEXT,    COLOR_WINDOW       ;EditorTextRegular
                    BYTE      COLOR_HIGHLIGHTTEXT, COLOR_HIGHLIGHT    ;EditorTextSelect
                    BYTE      COLOR_WINDOW,        COLOR_HOTLIGHT     ;EditorTextHighlight
                    BYTE      COLOR_HOTLIGHT,      COLOR_WINDOW       ;EditorTextQuote
                    BYTE      COLOR_GRAYTEXT,      COLOR_WINDOW       ;EditorTextComment
                    BYTE      COLOR_WINDOWTEXT,    COLOR_WINDOW       ;EditorTextNumber
                    BYTE      COLOR_WINDOWTEXT,    COLOR_WINDOW       ;EditorTextOperator
                    BYTE      COLOR_BTNTEXT,       COLOR_BTNFACE      ;SelBarTextRegular
                    BYTE      COLOR_HIGHLIGHTTEXT, COLOR_HIGHLIGHT    ;SelBarTextSelect
                    BYTE      COLOR_BTNTEXT,       COLOR_BTNFACE      ;StatusPanelText
;System colors of the popups in high contrast (order of POPUP_COLORS)
ErHcPopupColors     BYTE      COLOR_WINDOW, COLOR_WINDOWTEXT, COLOR_WINDOWTEXT  ;Back, border, text
                    BYTE      COLOR_GRAYTEXT, COLOR_HOTLIGHT, COLOR_HOTLIGHT    ;Dim, type, accent
                    BYTE      COLOR_HOTLIGHT                                    ;Match
                    BYTE      COLOR_HIGHLIGHTTEXT, COLOR_HIGHLIGHT              ;Select
                    BYTE      COLOR_BTNTEXT, COLOR_BTNFACE                      ;Section
                    BYTE      COLOR_BTNTEXT, COLOR_BTNFACE                      ;Footer
                    BYTE      COLOR_BTNTEXT, COLOR_BTNTEXT, COLOR_BTNTEXT       ;Badges
                    BYTE      COLOR_BTNTEXT, COLOR_BTNTEXT, COLOR_BTNTEXT
                    BYTE      COLOR_BTNFACE                                     ;Badge letter
ER_HC_POPUP_COLORS  equ       $ - ErHcPopupColors
if ER_HC_POPUP_COLORS ne (sizeof(POPUP_COLORS)/sizeof(COLORREF))
  .err <ErHcPopupColors does not match POPUP_COLORS>
endif
.code

; --------------------------------------------------------------------------------------------------
; Procedure:  ErAttrAt
; Purpose:    Address of a DRAW_ATTR of EditorResources by its number.
; Arguments:  Arg1: -> EditorResources.
;             Arg2: Number 0 .. ER_HC_ATTRS - 1.
; Return:     xax -> DRAW_ATTR.

ErAttrAt proc pRes:POINTER, dIndex:DWORD
  mov xdx, pRes
  mov eax, dIndex
  .if eax == 0
    lea xax, [xdx].$Obj(EditorResources).EditorTextRegular
  .elseif eax == 1
    lea xax, [xdx].$Obj(EditorResources).EditorTextSelect
  .elseif eax == 2
    lea xax, [xdx].$Obj(EditorResources).EditorTextHighlight
  .elseif eax == 3
    lea xax, [xdx].$Obj(EditorResources).EditorTextQuote
  .elseif eax == 4
    lea xax, [xdx].$Obj(EditorResources).EditorTextComment
  .elseif eax == 5
    lea xax, [xdx].$Obj(EditorResources).EditorTextNumber
  .elseif eax == 6
    lea xax, [xdx].$Obj(EditorResources).EditorTextOperator
  .elseif eax == 7
    lea xax, [xdx].$Obj(EditorResources).SelBarTextRegular
  .elseif eax == 8
    lea xax, [xdx].$Obj(EditorResources).SelBarTextSelect
  .else
    lea xax, [xdx].$Obj(EditorResources).StatusPanelText
  .endif
  ret
ErAttrAt endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ErSetColorSet
; Purpose:    Set the color of a COLORSET and create its brush again.
; Arguments:  Arg1: -> COLORSET.
;             Arg2: COLORREF.
; Return:     Nothing.

ErSetColorSet proc uses xbx pSet:POINTER, dColor:DWORD
  mov xbx, pSet
  mov eax, dColor
  .if eax != [xbx].COLORSET.Color || [xbx].COLORSET.hBrush == 0
    mov [xbx].COLORSET.Color, eax
    .if [xbx].COLORSET.hBrush != 0
      invoke DeleteObject, [xbx].COLORSET.hBrush
    .endif
    mov [xbx].COLORSET.hBrush, $invoke(CreateSolidBrush, dColor)
  .endif
  ret
ErSetColorSet endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ErSetAttrColors
; Purpose:    Set the colors of a FGBG_ATTR (DRAW_ATTR, KEYWORDGROUP) and its background brush.
; Arguments:  Arg1: -> FGBG_ATTR.
;             Arg2: Foreground COLORREF.
;             Arg3: Background COLORREF.
; Return:     Nothing.

ErSetAttrColors proc pAttr:POINTER, dFore:DWORD, dBack:DWORD
  mov xax, pAttr
  m2m [xax].FGBG_ATTR.ForeColor, dFore, ecx
  invoke ErSetColorSet, addr [xax].FGBG_ATTR.Background, dBack
  ret
ErSetAttrColors endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ErSetMarkerColors
; Purpose:    Set the colors of the bookmarks, the change markers and the alignment lines and
;             create their brushes and pen again. A hidden change marker (no brush) stays hidden.
; Arguments:  Arg1: -> EditorResources.
;             Arg2: -> 6 COLORREFs: bookmark text, background, frame, change not saved, saved,
;                   alignment lines (order of ER_CFGCOLORS).
; Return:     Nothing.

ErSetMarkerColors proc uses xbx xsi pRes:POINTER, pColors:POINTER
  mov xsi, pRes
  mov xbx, pColors
  m2m [xsi].$Obj(EditorResources).dBookmarkForeColor, DWORD ptr [xbx + 0*sizeof(COLORREF)], eax
  m2m [xsi].$Obj(EditorResources).dBookmarkBackColor, DWORD ptr [xbx + 1*sizeof(COLORREF)], eax
  m2m [xsi].$Obj(EditorResources).dBookmarkLineColor, DWORD ptr [xbx + 2*sizeof(COLORREF)], eax
  .if [xsi].$Obj(EditorResources).hBookmarkBrush != 0
    invoke DeleteObject, [xsi].$Obj(EditorResources).hBookmarkBrush
  .endif
  mov [xsi].$Obj(EditorResources).hBookmarkBrush, $invoke(CreateSolidBrush, [xsi].$Obj(EditorResources).dBookmarkBackColor)
  .if [xsi].$Obj(EditorResources).hBookmarkPen != 0
    invoke DeleteObject, [xsi].$Obj(EditorResources).hBookmarkPen
  .endif
  mov [xsi].$Obj(EditorResources).hBookmarkPen, $invoke(CreatePen, PS_SOLID, 1, [xsi].$Obj(EditorResources).dBookmarkLineColor)

  m2m [xsi].$Obj(EditorResources).dClrChangeDirty, DWORD ptr [xbx + 3*sizeof(COLORREF)], eax
  .if [xsi].$Obj(EditorResources).hBrushChangeDirty != 0
    invoke DeleteObject, [xsi].$Obj(EditorResources).hBrushChangeDirty
    mov [xsi].$Obj(EditorResources).hBrushChangeDirty, $invoke(CreateSolidBrush, [xsi].$Obj(EditorResources).dClrChangeDirty)
  .endif
  m2m [xsi].$Obj(EditorResources).dClrChangeSaved, DWORD ptr [xbx + 4*sizeof(COLORREF)], eax
  .if [xsi].$Obj(EditorResources).hBrushChangeSaved != 0
    invoke DeleteObject, [xsi].$Obj(EditorResources).hBrushChangeSaved
    mov [xsi].$Obj(EditorResources).hBrushChangeSaved, $invoke(CreateSolidBrush, [xsi].$Obj(EditorResources).dClrChangeSaved)
  .endif
  m2m [xsi].$Obj(EditorResources).dAlignLinesColor, DWORD ptr [xbx + 5*sizeof(COLORREF)], eax
  ret
ErSetMarkerColors endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ErColorsSave
; Purpose:    Keep the colors of ADE.ini (end of ConfigLoad) for HcApply.
; Arguments:  Arg1: -> EditorResources.
; Return:     Nothing.

ErColorsSave proc uses xbx xdi xsi pRes:POINTER
  mov xsi, pRes
  lea xdi, [xsi].$Obj(EditorResources).CfgColors
  m2m [xdi].ER_CFGCOLORS.dEditorBG, [xsi].$Obj(EditorResources).EditorBG.Color, eax
  xor ebx, ebx
  .while ebx < ER_HC_ATTRS
    invoke ErAttrAt, xsi, ebx
    mov ecx, [xax].FGBG_ATTR.ForeColor
    mov [xdi + sizeof(COLORREF)*xbx].ER_CFGCOLORS.dAttrFore, ecx
    mov ecx, [xax].FGBG_ATTR.Background.Color
    mov [xdi + sizeof(COLORREF)*xbx].ER_CFGCOLORS.dAttrBack, ecx
    inc ebx
  .endw
  m2m [xdi].ER_CFGCOLORS.dBookmarkFore, [xsi].$Obj(EditorResources).dBookmarkForeColor, eax
  m2m [xdi].ER_CFGCOLORS.dBookmarkBack, [xsi].$Obj(EditorResources).dBookmarkBackColor, eax
  m2m [xdi].ER_CFGCOLORS.dBookmarkLine, [xsi].$Obj(EditorResources).dBookmarkLineColor, eax
  m2m [xdi].ER_CFGCOLORS.dChangeDirty, [xsi].$Obj(EditorResources).dClrChangeDirty, eax
  m2m [xdi].ER_CFGCOLORS.dChangeSaved, [xsi].$Obj(EditorResources).dClrChangeSaved, eax
  m2m [xdi].ER_CFGCOLORS.dAlignLines, [xsi].$Obj(EditorResources).dAlignLinesColor, eax
  xor ecx, ecx
  .while ecx < sizeof(POPUP_COLORS)/sizeof(COLORREF)
    mov eax, DWORD ptr [xsi + sizeof(COLORREF)*xcx].$Obj(EditorResources).PopupColors
    mov DWORD ptr [xdi + sizeof(COLORREF)*xcx].ER_CFGCOLORS.Popup, eax
    inc ecx
  .endw

  ;Keyword groups
  .ColForEach [xsi].$Obj(EditorResources).KeywordGroups
    m2m [xax].KEYWORDGROUP.dCfgFore, [xax].KEYWORDGROUP.ForeColor, ecx
    m2m [xax].KEYWORDGROUP.dCfgBack, [xax].KEYWORDGROUP.Background.Color, ecx
  .ColNext

  ;Line marks
  mov xax, [xsi].$Obj(EditorResources).pLineMarks
  .if xax != NULL
    xor ecx, ecx
    .while ecx < [xsi].$Obj(EditorResources).dLineMarkCount
      m2m [xax].LINEMARK.dAlphaCfg, [xax].LINEMARK.dAlpha, edx
      add xax, sizeof(LINEMARK)
      inc ecx
    .endw
  .endif
  ret
ErColorsSave endp

; --------------------------------------------------------------------------------------------------
; Method:     EditorResources.HcApply
; Purpose:    Colors for the high contrast state (dAdeHighContrast): system colors while it is on,
;             the colors of ADE.ini (CfgColors) otherwise. Brushes and pens are created again.
; Arguments:  None.
; Return:     Nothing.
; Note:       The editor windows need ClientWnd.UpdateEditors afterwards (AppHighContrastApply).

Method EditorResources.HcApply, uses xbx xdi xsi
  local dFore:DWORD, dBack:DWORD, Markers[6]:COLORREF

  SetObject xsi
  lea xdi, [xsi].CfgColors

  .if dAdeHighContrast != FALSE
    ;--- System colors ---------------------------------------------------------------------------
    mov dBack, $32($invoke(GetSysColor, COLOR_WINDOW))
    invoke ErSetColorSet, addr [xsi].EditorBG, dBack
    xor ebx, ebx
    .while ebx < ER_HC_ATTRS
      lea xax, ErHcAttrColors
      movzx eax, BYTE ptr [xax + 2*xbx]
      mov dFore, $32($invoke(GetSysColor, eax))
      lea xax, ErHcAttrColors
      movzx eax, BYTE ptr [xax + 2*xbx + 1]
      mov dBack, $32($invoke(GetSysColor, eax))
      invoke ErAttrAt, xsi, ebx
      invoke ErSetAttrColors, xax, dFore, dBack
      inc ebx
    .endw

    ;Keywords: regular text, the font emphasis stays
    mov dFore, $32($invoke(GetSysColor, COLOR_WINDOWTEXT))
    mov dBack, $32($invoke(GetSysColor, COLOR_WINDOW))
    .ColForEach [xsi].KeywordGroups
      invoke ErSetAttrColors, xax, dFore, dBack
    .ColNext

    ;Bookmarks, change markers, alignment lines
    mov Markers[0*sizeof(COLORREF)], $32($invoke(GetSysColor, COLOR_HIGHLIGHTTEXT))
    mov Markers[1*sizeof(COLORREF)], $32($invoke(GetSysColor, COLOR_HIGHLIGHT))
    mov Markers[2*sizeof(COLORREF)], $32($invoke(GetSysColor, COLOR_WINDOWTEXT))
    mov Markers[3*sizeof(COLORREF)], $32($invoke(GetSysColor, COLOR_HOTLIGHT))
    mov Markers[4*sizeof(COLORREF)], $32($invoke(GetSysColor, COLOR_GRAYTEXT))
    mov Markers[5*sizeof(COLORREF)], $32($invoke(GetSysColor, COLOR_GRAYTEXT))
    invoke ErSetMarkerColors, xsi, addr Markers

    ;Popups
    xor ebx, ebx
    .while ebx < sizeof(POPUP_COLORS)/sizeof(COLORREF)
      lea xax, ErHcPopupColors
      movzx eax, BYTE ptr [xax + xbx]
      invoke GetSysColor, eax
      mov DWORD ptr [xsi + sizeof(COLORREF)*xbx].$Obj(EditorResources).PopupColors, eax
      inc ebx
    .endw

    ;Line marks: no tint over the text
    mov xax, [xsi].pLineMarks
    .if xax != NULL
      xor ecx, ecx
      .while ecx < [xsi].dLineMarkCount
        mov [xax].LINEMARK.dAlpha, 0
        add xax, sizeof(LINEMARK)
        inc ecx
      .endw
    .endif

  .else
    ;--- Colors of ADE.ini -----------------------------------------------------------------------
    invoke ErSetColorSet, addr [xsi].EditorBG, [xdi].ER_CFGCOLORS.dEditorBG
    xor ebx, ebx
    .while ebx < ER_HC_ATTRS
      m2m dFore, [xdi + sizeof(COLORREF)*xbx].ER_CFGCOLORS.dAttrFore, eax
      m2m dBack, [xdi + sizeof(COLORREF)*xbx].ER_CFGCOLORS.dAttrBack, eax
      invoke ErAttrAt, xsi, ebx
      invoke ErSetAttrColors, xax, dFore, dBack
      inc ebx
    .endw

    .ColForEach [xsi].KeywordGroups
      mov xbx, xax
      invoke ErSetAttrColors, xbx, [xbx].KEYWORDGROUP.dCfgFore, [xbx].KEYWORDGROUP.dCfgBack
    .ColNext

    invoke ErSetMarkerColors, xsi, addr [xdi].ER_CFGCOLORS.dBookmarkFore

    xor ecx, ecx
    .while ecx < sizeof(POPUP_COLORS)/sizeof(COLORREF)
      mov eax, DWORD ptr [xdi + sizeof(COLORREF)*xcx].ER_CFGCOLORS.Popup
      mov DWORD ptr [xsi + sizeof(COLORREF)*xcx].$Obj(EditorResources).PopupColors, eax
      inc ecx
    .endw

    mov xax, [xsi].pLineMarks
    .if xax != NULL
      xor ecx, ecx
      .while ecx < [xsi].dLineMarkCount
        m2m [xax].LINEMARK.dAlpha, [xax].LINEMARK.dAlphaCfg, edx
        add xax, sizeof(LINEMARK)
        inc ecx
      .endw
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  ErReadAttrColors
; Purpose:    Read "fore, back, ..." like GetFgBgAttrFromString (same defaults) and set only the
;             colors of a FGBG_ATTR (DRAW_ATTR, KEYWORDGROUP). The font is not touched.
; Arguments:  Arg1: -> FGBG_ATTR or NULL (only parse).
;             Arg2: -> String.
;             Arg3: Default foreground color.
;             Arg4: Default background color.
; Return:     xcx -> Separator behind the background color or NULL.

ErReadAttrColors proc uses xbx pAttr:POINTER, pString:PSTRING, dDefFore:DWORD, dDefBack:DWORD
  local FgBg:FGBG_ATTR

  invoke GetFgBgAttrFromString, pString, addr FgBg, dDefFore, dDefBack
  mov xbx, xcx
  .if pAttr != NULL
    invoke ErSetAttrColors, pAttr, FgBg.ForeColor, FgBg.Background.Color
  .endif
  invoke DeleteObject, FgBg.Background.hBrush           ;Temporary brush of the parser
  mov xcx, xbx
  ret
ErReadAttrColors endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ErSyntaxColorsLoad
; Purpose:    Read SyntaxColors = ON|OFF of an editor section. OFF: keywords, quotes, comments,
;             numbers and operators are drawn like regular text, their settings are kept. The
;             selection, the highlighted word and the line marks are still shown. Missing key: ON.
; Arguments:  Arg1: -> EditorResources.
;             Arg2: -> Section name.
;             Arg3: -> Ini-File Name.
; Return:     Nothing.

ErSyntaxColorsLoad proc uses xsi pRes:POINTER, pSection:PSTRING, pIniFullFileName:PSTRING
  local pItem:PSTRING

  mov xsi, pRes
  m2z pItem
  BitClr [xsi].$Obj(EditorResources).dFlags, ERF_NO_SYNTAX_COLORS
  invoke IniReadMStr, addr pItem, pSection, addr szSyntaxColors, NULL, pIniFullFileName
  .if eax != 0
    invoke StrIComp, pItem, $OfsCStr("OFF")
    .if eax == 0
      BitSet [xsi].$Obj(EditorResources).dFlags, ERF_NO_SYNTAX_COLORS
    .endif
  .endif
  invoke IniFreeMStr, addr pItem
  ret
ErSyntaxColorsLoad endp

; --------------------------------------------------------------------------------------------------
; Method:     EditorResources.ColorsReload
; Purpose:    Read the colors of ADE.ini again and apply them at runtime (Setup > OK). Same keys
;             and defaults as ConfigLoad. Fonts, font emphasis, keyword lists, folding and
;             autocomplete rules and all other settings stay as they were loaded at startup.
;             The line marks are loaded again completely (text + colors, LineMarksLoad).
; Arguments:  Arg1: -> Ini-File Name.
;             Arg2: -> Ini-File Section Prefix.
;             Arg3: hDC used to create resources (line marks).
; Return:     Nothing.
; Note:       The editor windows need ClientWnd.UpdateEditors afterwards (Application.ColorsReload).

Method EditorResources.ColorsReload, uses xbx xdi xsi, pIniFullFileName:PSTRING, pSectionPrefix:PSTRING, hDC:HDC
  local cSectionName[50]:CHR, cItemName[20]:CHR, pItem:PSTRING, dIndex:DWORD, dGroup:DWORD
  local FgBg:FGBG_ATTR

  SetObject xsi
  m2z pItem                                             ;MStr returned by IniReadMStr

  ;Selection bar: text, bookmarks, change markers
  lea xdi, cSectionName
  WriteF xdi, "¦ST Selection Bar", pSectionPrefix
  invoke IniReadMStr, addr pItem, addr cSectionName, addr szRegular, NULL, pIniFullFileName
  invoke ErReadAttrColors, addr [xsi].SelBarTextRegular, pItem, \
                           DefaultSelBarTextRegFG, DefaultSelBarTextRegBG
  invoke IniReadMStr, addr pItem, addr cSectionName, addr szSelect, NULL, pIniFullFileName
  invoke ErReadAttrColors, addr [xsi].SelBarTextSelect, pItem, \
                           DefaultSelBarTextSelFG, DefaultSelBarTextSelBG

  invoke IniReadMStr, addr pItem, addr cSectionName, addr szBookmarkColors, NULL, pIniFullFileName
  mov [xsi].dBookmarkBackColor, DefaultBookmarkBG
  mov [xsi].dBookmarkLineColor, DefaultBookmarkLN
  invoke GetColorFromString, pItem, DefaultBookmarkFG
  mov [xsi].dBookmarkForeColor, eax
  .if xcx != NULL
    mov xdi, xcx
    invoke GetColorFromString, addr [xdi + sizeof(CHR)], DefaultBookmarkBG
    mov [xsi].dBookmarkBackColor, eax
    .if xcx != NULL
      mov xdi, xcx
      invoke GetColorFromString, addr [xdi + sizeof(CHR)], DefaultBookmarkLN
      mov [xsi].dBookmarkLineColor, eax
    .endif
  .endif
  .if [xsi].hBookmarkBrush != 0
    invoke DeleteObject, [xsi].hBookmarkBrush
  .endif
  mov [xsi].hBookmarkBrush, $invoke(CreateSolidBrush, [xsi].dBookmarkBackColor)
  .if [xsi].hBookmarkPen != 0
    invoke DeleteObject, [xsi].hBookmarkPen
  .endif
  mov [xsi].hBookmarkPen, $invoke(CreatePen, PS_SOLID, 1, [xsi].dBookmarkLineColor)

  invoke IniReadMStr, addr pItem, addr cSectionName, addr szChangeColors, NULL, pIniFullFileName
  invoke ChangeColorsLoad, xsi, pItem                   ;Shown/hidden state too

  ;Line marks (found at paint time by LineMarkFind, so a reload is safe)
  invoke LineMarksLoad, xsi, pIniFullFileName, pSectionPrefix, hDC

  ;Status panel
  lea xdi, cSectionName
  WriteF xdi, "¦ST Status Panel", pSectionPrefix
  invoke IniReadMStr, addr pItem, addr cSectionName, addr szRegular, NULL, pIniFullFileName
  invoke ErReadAttrColors, addr [xsi].StatusPanelText, pItem, \
                           DefaultStatusPanelTextFG, DefaultStatusPanelTextBG

  ;Editor: background first, it is the default background of other attributes
  lea xdi, cSectionName
  WriteF xdi, "¦ST Editor", pSectionPrefix
  invoke IniReadMStr, addr pItem, addr cSectionName, addr szBackground, NULL, pIniFullFileName
  invoke GetColorFromString, pItem, DefaultEditorBG
  invoke ErSetColorSet, addr [xsi].EditorBG, eax

  invoke IniReadMStr, addr pItem, addr cSectionName, addr szRegular, NULL, pIniFullFileName
  invoke ErReadAttrColors, addr [xsi].EditorTextRegular, pItem, \
                           DefaultEditorTextRegularFG, [xsi].EditorBG.Color
  invoke IniReadMStr, addr pItem, addr cSectionName, addr szSelect, NULL, pIniFullFileName
  invoke ErReadAttrColors, addr [xsi].EditorTextSelect, pItem, \
                           DefaultEditorTextSelectFG, DefaultEditorTextSelectBG
  invoke IniReadMStr, addr pItem, addr cSectionName, addr szHighlight, NULL, pIniFullFileName
  invoke ErReadAttrColors, addr [xsi].EditorTextHighlight, pItem, \
                           DefaultEditorTextHilightFG, DefaultEditorTextHilightBG
  invoke IniReadMStr, addr pItem, addr cSectionName, addr szQuote, NULL, pIniFullFileName
  invoke ErReadAttrColors, addr [xsi].EditorTextQuote, pItem, \
                           DefaultEditorTextQuoteFG, [xsi].EditorBG.Color   ;Empty BG => editor background
  invoke IniReadMStr, addr pItem, addr cSectionName, addr szComment, NULL, pIniFullFileName
  invoke ErReadAttrColors, addr [xsi].EditorTextComment, pItem, \
                           DefaultEditorTextCommentFG, [xsi].EditorBG.Color ;Empty BG => editor background
  invoke IniReadMStr, addr pItem, addr cSectionName, addr szNumber, NULL, pIniFullFileName
  invoke ErReadAttrColors, addr [xsi].EditorTextNumber, pItem, \
                           DefaultEditorTextNumberFG, [xsi].EditorBG.Color
  invoke IniReadMStr, addr pItem, addr cSectionName, addr szOperator, NULL, pIniFullFileName
  invoke ErReadAttrColors, addr [xsi].EditorTextOperator, pItem, \
                           DefaultEditorTextOperatorFG, [xsi].EditorBG.Color
  invoke ErSyntaxColorsLoad, xsi, addr cSectionName, pIniFullFileName

  invoke IniReadMStr, addr pItem, addr cSectionName, addr szAlignmentLinesColor, NULL, pIniFullFileName
  invoke GetColorFromString, pItem, DefaultAlignLinesColor
  mov [xsi].dAlignLinesColor, eax

  ;Keyword groups: ConfigLoad inserted a group only for "fore, back, emphasis, description",
  ;  so the same entries are counted here to find the matching group.
  lea xdi, cSectionName
  WriteF xdi, "¦ST Keywords", pSectionPrefix
  mov dIndex, 0
  mov dGroup, 0
  .while TRUE
    lea xdi, cItemName
    WriteF xdi, "KWG¦UD_ATTR", dIndex
    invoke IniReadMStr, addr pItem, addr cSectionName, addr cItemName, NULL, pIniFullFileName
    .break .if eax == 0
    ;The parser writes ZTCs into the string, so it is parsed only once
    invoke GetFgBgAttrFromString, pItem, addr FgBg, DefaultEditorTextRegularFG, [xsi].EditorBG.Color
    mov xbx, xcx
    invoke DeleteObject, FgBg.Background.hBrush         ;Temporary brush of the parser
    .if xbx != NULL
      invoke GetStringFromString, addr [xbx + sizeof(CHR)] ;Font emphasis
      .if xcx != NULL                                   ;Description follows => group exists
        mov eax, dGroup
        .break .if eax >= [xsi].KeywordGroups.dCount
        OCall [xsi].KeywordGroups::DataCollection.ItemAt, dGroup
        .if xax != NULL
          invoke ErSetAttrColors, xax, FgBg.ForeColor, FgBg.Background.Color
        .endif
        inc dGroup
      .endif
    .endif
    inc dIndex
  .endw

  invoke IniFreeMStr, addr pItem
  invoke PopupColorsLoad, xsi, pIniFullFileName, pSectionPrefix

  ;High contrast: keep the colors of ADE.ini, then use the system colors (ADE_Contrast.inc)
  invoke ErColorsSave, xsi
  .if dAdeHighContrast != FALSE
    OCall xsi.HcApply
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorResources.ConfigLoad
; Purpose:    Load configuration and create matching resources.
; Arguments:  Arg1: -> Ini-File Name.
;             Arg2: -> Ini-File Section Prefix.
;             Arg3: hDC used to create resources.
; Return:     Nothing.

Method EditorResources.ConfigLoad, uses xdi xsi, pIniFullFileName:PSTRING, pSectionPrefix:PSTRING, hDC:HDC
  local DrawAttr:DRAW_ATTR, FontDef:FONT_DEF
  local pDescription:PSTRING, dIndex:DWORD, pGroup:PKEYWORDGROUP
  local pLastChar:PCHR, dLength:DWORD, dFlags:DWORD
  local cSectionName[50]:CHR, cItemName[20]:CHR, pItem:PSTRING

  SetObject xsi
  m2z pItem                                             ;MStr returned by IniReadMStr

  invoke IniReadMStr, addr pItem, addr szIdentification, addr szVersion, NULL, pIniFullFileName

  ;Load element attributes
  ;Code Selection Bar Section
  lea xdi, cSectionName
  WriteF xdi, "¦ST Selection Bar", pSectionPrefix
  invoke IniReadMStr, addr pItem, addr cSectionName, addr szFont, NULL, pIniFullFileName
  invoke GetFontDefFromString, addr FontDef, pItem, \
                      addr szDefaultSelBarFontFace, DefaultSelBarFontPointSize

  invoke IniReadMStr, addr pItem, addr cSectionName, addr szRegular, NULL, pIniFullFileName
  invoke GetDrawAttrFromString, addr [xsi].SelBarTextRegular, pItem, \
                      addr FontDef, hDC, DefaultSelBarTextRegFG, DefaultSelBarTextRegBG

  invoke IniReadMStr, addr pItem, addr cSectionName, addr szSelect, NULL, pIniFullFileName
  invoke GetDrawAttrFromString, addr [xsi].SelBarTextSelect, pItem, \
                      addr FontDef, hDC, DefaultSelBarTextSelFG, DefaultSelBarTextSelBG

  ;Bookmark markers: text, background, frame
  invoke IniReadMStr, addr pItem, addr cSectionName, addr szBookmarkColors, NULL, pIniFullFileName
  mov [xsi].dBookmarkBackColor, DefaultBookmarkBG
  mov [xsi].dBookmarkLineColor, DefaultBookmarkLN
  invoke GetColorFromString, pItem, DefaultBookmarkFG
  mov [xsi].dBookmarkForeColor, eax
  .if xcx != NULL
    mov xdi, xcx
    invoke GetColorFromString, addr [xdi + sizeof(CHR)], DefaultBookmarkBG
    mov [xsi].dBookmarkBackColor, eax
    .if xcx != NULL
      mov xdi, xcx
      invoke GetColorFromString, addr [xdi + sizeof(CHR)], DefaultBookmarkLN
      mov [xsi].dBookmarkLineColor, eax
    .endif
  .endif
  .if [xsi].hBookmarkBrush != 0
    invoke DeleteObject, [xsi].hBookmarkBrush
  .endif
  mov [xsi].hBookmarkBrush, $invoke(CreateSolidBrush, [xsi].dBookmarkBackColor)
  .if [xsi].hBookmarkPen != 0
    invoke DeleteObject, [xsi].hBookmarkPen
  .endif
  mov [xsi].hBookmarkPen, $invoke(CreatePen, PS_SOLID, 1, [xsi].dBookmarkLineColor)

  ;Change markers: "not saved, saved". A missing key uses the defaults, an empty entry
  ;  (e.g. "ChangeColors= ," or ",000:255:000") hides that state.
  invoke IniReadMStr, addr pItem, addr cSectionName, addr szChangeColors, NULL, pIniFullFileName
  invoke ChangeColorsLoad, xsi, pItem

  ;Line marks: "[xxx Line Marks]", LM0, LM1, ...
  invoke LineMarksLoad, xsi, pIniFullFileName, pSectionPrefix, hDC
  ;Code Status Panel Section
  lea xdi, cSectionName
  WriteF xdi, "¦ST Status Panel", pSectionPrefix
  invoke IniReadMStr, addr pItem, addr cSectionName, addr szFont, NULL, pIniFullFileName
  invoke GetFontDefFromString, addr FontDef, pItem, \
                      addr szDefaultStatusFontFace, DefaultStatusTextPointSize

  invoke IniReadMStr, addr pItem, addr cSectionName, addr szRegular, NULL, pIniFullFileName
  invoke GetDrawAttrFromString, addr [xsi].StatusPanelText, pItem, \
                      addr FontDef, hDC, DefaultStatusPanelTextFG, DefaultStatusPanelTextBG

  ;Code Editor Section
  lea xdi, cSectionName
  WriteF xdi, "¦ST Editor", pSectionPrefix
  invoke IniReadMStr, addr pItem, addr cSectionName, addr szFont, NULL, pIniFullFileName
  invoke GetFontDefFromString, addr FontDef, pItem, \
                      addr szDefaultEditorFontFace, DefaultEditorFontPointSize

  invoke IniReadMStr, addr pItem, addr cSectionName, addr szBackground, NULL, pIniFullFileName
  invoke GetColorFromString, pItem, DefaultEditorBG
  mov [xsi].EditorBG.Color, eax
  mov [xsi].EditorBG.hBrush, $invoke(CreateSolidBrush, [xsi].EditorBG.Color)

  invoke IniReadMStr, addr pItem, addr cSectionName, addr szRegular, NULL, pIniFullFileName
  invoke GetDrawAttrFromString, addr [xsi].EditorTextRegular, pItem, \
                      addr FontDef, hDC, DefaultEditorTextRegularFG, [xsi].EditorBG.Color

  invoke IniReadMStr, addr pItem, addr cSectionName, addr szSelect, NULL, pIniFullFileName
  invoke GetDrawAttrFromString, addr [xsi].EditorTextSelect, pItem, \
                      addr FontDef, hDC, DefaultEditorTextSelectFG, DefaultEditorTextSelectBG

  invoke IniReadMStr, addr pItem, addr cSectionName, addr szHighlight, NULL, pIniFullFileName
  invoke GetDrawAttrFromString, addr [xsi].EditorTextHighlight, pItem, \
                      addr FontDef, hDC, DefaultEditorTextHilightFG, DefaultEditorTextHilightBG

  invoke IniReadMStr, addr pItem, addr cSectionName, addr szQuote, NULL, pIniFullFileName
  invoke GetDrawAttrFromString, addr [xsi].EditorTextQuote, pItem, \
                      addr FontDef, hDC, DefaultEditorTextQuoteFG, [xsi].EditorBG.Color   ;Empty BG => editor background

  invoke IniReadMStr, addr pItem, addr cSectionName, addr szComment, NULL, pIniFullFileName
  invoke GetDrawAttrFromString, addr [xsi].EditorTextComment, pItem, \
                      addr FontDef, hDC, DefaultEditorTextCommentFG, [xsi].EditorBG.Color ;Empty BG => editor background

  invoke IniReadMStr, addr pItem, addr cSectionName, addr szNumber, NULL, pIniFullFileName
  invoke GetDrawAttrFromString, addr [xsi].EditorTextNumber, pItem, \
                      addr FontDef, hDC, DefaultEditorTextNumberFG, [xsi].EditorBG.Color   ;Empty BG => editor background

  invoke IniReadMStr, addr pItem, addr cSectionName, addr szOperator, NULL, pIniFullFileName
  invoke GetDrawAttrFromString, addr [xsi].EditorTextOperator, pItem, \
                      addr FontDef, hDC, DefaultEditorTextOperatorFG, [xsi].EditorBG.Color ;Empty BG => editor background

  invoke ErSyntaxColorsLoad, xsi, addr cSectionName, pIniFullFileName

  invoke IniReadMStr, addr pItem, addr cSectionName, addr szLineSpace, NULL, pIniFullFileName
  mov [xsi].dCodeLineSpace, $32($invoke(GetIntegerFromString, pItem, DefaultLineSpace))

  invoke IniReadMStr, addr pItem, addr cSectionName, addr szTabWidth, NULL, pIniFullFileName
  mov [xsi].dTabWidth, $32($invoke(GetIntegerFromString, pItem, DefaultTabWidth))

  invoke IniReadMStr, addr pItem, addr cSectionName, addr szTab2Spaces, NULL, pIniFullFileName
  invoke StrIComp, pItem, addr szON
  .if eax == 0
    BitSet [xsi].dFlags, ERF_TAB_2_SPACES
  .endif

  ;DrawBlanks = ON|OFF
  invoke IniReadMStr, addr pItem, addr cSectionName, addr szDrawBlanks, NULL, pIniFullFileName
  invoke StrIComp, pItem, addr szON
  .if eax == 0
    BitSet [xsi].dFlags, ERF_DRAW_BLANKS
  .endif

  ;AlignmentLines = ON|OFF [, column]... ON: indentation guides at the TAB stops of the leading
  ;  blanks and lines at the given columns (1-based, as shown on the statusbar). The line is
  ;  drawn on the left side of the column. <SHIFT>+<TAB> moves the caret to the next one.
  mov [xsi].AlignCols.dCount, 0
  invoke IniReadMStr, addr pItem, addr cSectionName, addr szAlignmentLines, NULL, pIniFullFileName
  invoke GetStringFromString, pItem                     ;xax -> "ON"/"OFF", xcx -> separator
  mov xdi, xcx
  invoke StrIComp, xax, addr szON
  .if eax == 0
    BitSet [xsi].dFlags, ERF_SHOW_ALIGN_LINES
  .endif
  .while xdi != NULL
    mov eax, [xsi].AlignCols.dCount
    .break .if eax >= ALIGN_COLS_MAX
    invoke GetIntegerFromString, addr [xdi + sizeof(CHR)], -1
    mov xdi, xcx                                        ;Next separator or NULL
    .if SDWORD ptr eax > 0
      dec eax                                           ;1-based column (statusbar) => 0-based
      mov ecx, [xsi].AlignCols.dCount
      mov [xsi + sizeof(DWORD)*xcx].AlignCols.dCol, eax
      inc [xsi].AlignCols.dCount
    .endif
  .endw

  ;AlignmentLinesColor (also used for the blanks)
  invoke IniReadMStr, addr pItem, addr cSectionName, addr szAlignmentLinesColor, NULL, pIniFullFileName
  invoke GetColorFromString, pItem, DefaultAlignLinesColor
  mov [xsi].dAlignLinesColor, eax

  invoke IniReadMStr, addr pItem, addr cSectionName, addr szRevHorzMouseWheelRot, NULL, pIniFullFileName
  invoke StrIComp, pItem, addr szON
  .if eax == 0
    BitSet [xsi].dFlags, ERF_REVERSE_MOUSE_WHEEL_HORZ
  .endif

  invoke IniReadMStr, addr pItem, addr cSectionName, addr szRevVertMouseWheelRot, NULL, pIniFullFileName
  invoke StrIComp, pItem, addr szON
  .if eax == 0
    BitSet [xsi].dFlags, ERF_REVERSE_MOUSE_WHEEL_VERT
  .endif

  mov [xsi].dLineTermination, ELT_CRLF
  invoke IniReadMStr, addr pItem, addr cSectionName, addr szLineTermination, addr szStrCRLF, pIniFullFileName
  invoke StrIComp, pItem, addr szStrLF
  .if eax == 0
    mov [xsi].dLineTermination, ELT_LF
  .else
    invoke StrIComp, pItem, $OfsCStr("CR")
    .if eax == 0
      mov [xsi].dLineTermination, ELT_CR
    .else
      invoke StrIComp, pItem, addr cNULL
      .if eax == 0
        mov [xsi].dLineTermination, ELT_NULL
      .endif
    .endif
  .endif

  ;Load Keywords and Groups
  lea xdi, cSectionName
  WriteF xdi, "¦ST Keywords", pSectionPrefix
  mov dIndex, 0
  .while TRUE
    lea xdi, cItemName
    WriteF xdi, "KWG¦UD_ATTR", dIndex
    invoke IniReadMStr, addr pItem, addr cSectionName, addr cItemName, NULL, pIniFullFileName
    .break .if eax == 0
    invoke GetDrawAttrFromString, addr DrawAttr, pItem, addr FontDef, hDC, \
                                  DefaultEditorTextRegularFG, [xsi].EditorBG.Color
    .if xcx != NULL
      lea xdi, [xcx + sizeof(CHR)]
      MemAlloc sizeof(KEYWORDGROUP)
      .if xax != NULL
        mov pGroup, $OCall([xsi].KeywordGroups::DataCollection.Insert, xax)
        invoke GetStringFromString, xdi                 ;xax -> String, edx = length
        mov pDescription, xax
        mov xdi, pGroup
        mov [xdi].KEYWORDGROUP.dDescLength, edx
        mov [xdi].KEYWORDGROUP.pDescription, $invoke(StrAlloc, edx)
        invoke StrCCopy, xax, pDescription, [xdi].KEYWORDGROUP.dDescLength
        s2s DRAW_ATTR ptr [xdi], DrawAttr, xmm0, xmm1, xmm2, xmm3, xmm4, xmm5, xax

        lea xdi, cItemName
        WriteF xdi, "KWG¦UD_CONT", dIndex
        invoke IniReadMStr, addr pItem, addr cSectionName, addr cItemName, NULL, pIniFullFileName
        .if eax != 0
          invoke StrNew, pItem
          mov xcx, pGroup
          mov [xcx].KEYWORDGROUP.pKeyWords, xax         ;Ownership passed to KEYWORDGROUP
          .while TRUE
            invoke GetStringFromString, xax
            mov pLastChar, xcx
            mov dLength, edx
            mov dFlags, 0
            .if CHR ptr [xax] != 0
              .if CHR ptr [xax] == '^'
                BitSet dFlags, KWF_CASE_SENSITIVE
                add xax, sizeof CHR
                dec dLength
              .elseif CHR ptr [xax] == '~'
                BitSet dFlags, KWF_CASE_CONVERT
                add xax, sizeof CHR
                dec dLength
              .endif
              OCall [xsi].Keywords::KeywordCollection.Insert, pGroup, dFlags, dLength, xax
            .endif
            mov xax, pLastChar
            .break .if xax == NULL
            add xax, sizeof(CHR)
          .endw
        .else
          mov xcx, pGroup
          mov [xcx].KEYWORDGROUP.pKeyWords, NULL
        .endif
      .endif
    .endif
    inc dIndex
  .endw

  ;Load Folding Rules: CFR0, CFR1, ... (the numbering must be continuous)
  lea xdi, cSectionName
  WriteF xdi, "¦ST Folding Rules", pSectionPrefix
  mov dIndex, 0
  .while TRUE
    lea xdi, cItemName
    WriteF xdi, "CFR¦UD", dIndex
    invoke IniReadMStr, addr pItem, addr cSectionName, addr cItemName, NULL, pIniFullFileName
    .break .if eax == 0
    invoke FoldRuleNew, pItem
    .if xax != NULL
      OCall [xsi].FoldingRules::DataCollection.Insert, xax   ;Ownership passed to the collection
    .endif
    inc dIndex
  .endw

  ;Load Autocomplete Rules: ACR1, ACR2, ... (ACR0 is optional, the numbering must be continuous)
  lea xdi, cSectionName
  WriteF xdi, "¦ST Autocomplete Rules", pSectionPrefix
  mov dIndex, 0
  .while TRUE
    lea xdi, cItemName
    WriteF xdi, "ACR¦UD", dIndex
    invoke IniReadMStr, addr pItem, addr cSectionName, addr cItemName, NULL, pIniFullFileName
    .if eax == 0
      .break .if dIndex != 0
    .else
      invoke AcRuleNew, pItem
      .if xax != NULL
        OCall [xsi].AutocompleteRules::DataCollection.Insert, xax   ;Ownership passed
      .endif
    .endif
    inc dIndex
  .endw

  invoke IniFreeMStr, addr pItem
  invoke PopupColorsLoad, xsi, pIniFullFileName, pSectionPrefix
  invoke ErScaleMetrics, xsi                            ;Pixel metrics for dAdeDpi

  ;High contrast: keep the colors of ADE.ini, then use the system colors (ADE_Contrast.inc)
  invoke ErColorsSave, xsi
  .if dAdeHighContrast != FALSE
    OCall xsi.HcApply
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorResources.ProjectSave
; Purpose:    Save configuration values.
; Arguments:  None.
; Return:     Nothing.

Method EditorResources.ProjectSave
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorResources.Done
; Purpose:    Finalize the EditorResources object.
; Arguments:  None.
; Return:     Nothing.

Method EditorResources.Done, uses xsi
  SetObject xsi
  invoke DeleteObject, [xsi].EditorBG.hBrush
  .if [xsi].hBrushChangeDirty != 0
    invoke DeleteObject, [xsi].hBrushChangeDirty
  .endif
  .if [xsi].hBrushChangeSaved != 0
    invoke DeleteObject, [xsi].hBrushChangeSaved
  .endif
  invoke LineMarksFree, xsi
  .if [xsi].pLineMarks != NULL
    mov xax, [xsi].pLineMarks
    MemFree xax
    mov [xsi].pLineMarks, NULL
  .endif
  .if [xsi].hMarkDC != 0
    invoke SelectObject, [xsi].hMarkDC, [xsi].hMarkPrvBmp
    invoke DeleteObject, [xsi].hMarkBmp
    invoke DeleteDC, [xsi].hMarkDC
    mov [xsi].hMarkDC, 0
  .endif
  .if [xsi].hBookmarkBrush != 0
    invoke DeleteObject, [xsi].hBookmarkBrush
  .endif
  .if [xsi].hBookmarkPen != 0
    invoke DeleteObject, [xsi].hBookmarkPen
  .endif

  invoke DeleteDrawAttrResources, addr [xsi].EditorTextRegular
  invoke DeleteDrawAttrResources, addr [xsi].EditorTextSelect
  invoke DeleteDrawAttrResources, addr [xsi].EditorTextHighlight
  invoke DeleteDrawAttrResources, addr [xsi].EditorTextQuote
  invoke DeleteDrawAttrResources, addr [xsi].EditorTextComment
  invoke DeleteDrawAttrResources, addr [xsi].EditorTextNumber
  invoke DeleteDrawAttrResources, addr [xsi].EditorTextOperator

  invoke DeleteDrawAttrResources, addr [xsi].SelBarTextRegular
  invoke DeleteDrawAttrResources, addr [xsi].SelBarTextSelect
  invoke DeleteDrawAttrResources, addr [xsi].StatusPanelText

  ;Destroy Keywords and Groups
  OCall [xsi].KeywordGroups::KeywordGroupCollection.Done
  OCall [xsi].Keywords::KeywordCollection.Done

  OCall [xsi].FoldingRules::DataCollection.Done
  OCall [xsi].AutocompleteRules::DataCollection.Done

  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorResources.Init
; Purpose:    Initialize the EditorResources object.
; Arguments:  Arg1: -> Owner object.
;             Arg5: -> EditorSharedResources.
; Return:     Nothing.

Method EditorResources.Init, uses xbx xsi, pOwner:POINTER, pEditorSharedResources:$ObjPtr(EditorSharedResources)
  SetObject xsi

  ACall xsi.Init, pOwner
  OCall [xsi].KeywordGroups::KeywordGroupCollection.Init, xsi, 20, 10, COL_MAX_CAPACITY
  OCall [xsi].Keywords::KeywordCollection.Init, xsi, 1500, 500, COL_MAX_CAPACITY

  OCall [xsi].FoldingRules::DataCollection.Init, xsi, 20, 10, COL_MAX_CAPACITY
  OCall [xsi].AutocompleteRules::DataCollection.Init, xsi, 20, 10, COL_MAX_CAPACITY

  ;Copy shared resource HANDLEs
  mov xbx, pEditorSharedResources
  ;Load cursors
  m2m [xsi].hCursorArrow,       [xbx].$Obj(EditorSharedResources).hCursorArrow, xax
  m2m [xsi].hCursorIBeam,       [xbx].$Obj(EditorSharedResources).hCursorIBeam, xax
  m2m [xsi].hCursorSelect,      [xbx].$Obj(EditorSharedResources).hCursorSelect, xax
  m2m [xsi].hCursorHand,        [xbx].$Obj(EditorSharedResources).hCursorHand, xax

  ;Load bitmaps
  m2m [xsi].hBmpStatusIndRed,   [xbx].$Obj(EditorSharedResources).hBmpStatusIndRed, xax
  m2m [xsi].hBmpStatusIndYellow,[xbx].$Obj(EditorSharedResources).hBmpStatusIndYellow, xax
  m2m [xsi].hBmpStatusIndGreen, [xbx].$Obj(EditorSharedResources).hBmpStatusIndGreen, xax

  ;Load Brushes
  m2m [xsi].hBrushLineIndRed,   [xbx].$Obj(EditorSharedResources).hBrushLineIndRed, xax
  m2m [xsi].hBrushLineIndYellow,[xbx].$Obj(EditorSharedResources).hBrushLineIndYellow, xax
  m2m [xsi].hBrushLineIndGreen, [xbx].$Obj(EditorSharedResources).hBrushLineIndGreen, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  ErScaleMetrics
; Purpose:    Set the pixel metrics of the editor for dAdeDpi (ADE_Dpi.inc).
; Arguments:  Arg1: -> EditorResources.
; Return:     Nothing.

ER_SELBAR_WIDTH_MIN     equ   60                        ;Pixel values at 96 dpi
ER_LINE_INDICATOR_WIDTH equ   3
ER_LINE_FOLDING_WIDTH   equ   35

ErScaleMetrics proc uses xsi pRes:POINTER
  local dWidth:DWORD

  mov xsi, pRes
  invoke AdeScale, ER_SELBAR_WIDTH_MIN
  mov [xsi].$Obj(EditorResources).dSelBarWidthMin, eax
  ;Change, breakpoint and line marks: the width follows the zoom of the text
  invoke AdeScale, ER_LINE_INDICATOR_WIDTH
  mov dWidth, eax
  invoke MulDiv, dWidth, [xsi].$Obj(EditorResources).dZoomFactor, ZOOM_FACTOR_INIT
  .if SDWORD ptr eax < 2
    mov eax, 2
  .endif
  mov [xsi].$Obj(EditorResources).dLineIndicatorWidth, eax
  invoke AdeScale, ER_LINE_FOLDING_WIDTH
  mov [xsi].$Obj(EditorResources).dLineFoldingWidth, eax
  invoke AdeMetric, SM_CXVSCROLL
  mov [xsi].$Obj(EditorResources).ScrollBarMetric.x, eax
  invoke AdeMetric, SM_CYHSCROLL
  mov [xsi].$Obj(EditorResources).ScrollBarMetric.y, eax
  ret
ErScaleMetrics endp

; --------------------------------------------------------------------------------------------------
; Method:     EditorResources.DpiApply
; Purpose:    Recreate all fonts and pixel metrics for a new dAdeDpi (Application.DpiApply).
;             The point sizes and the zoom stay, the pixel heights change.
; Arguments:  None.
; Return:     Nothing.
; Note:       The editor windows need ClientWnd.UpdateEditors afterwards.

ReDpiFont macro DrawAttr
  .if &DrawAttr&.DRAW_ATTR.hFont != 0
    invoke DeleteDrawAttrFont, addr &DrawAttr
    invoke CreateDrawAttrFont, addr &DrawAttr
  .endif
endm

Method EditorResources.DpiApply, uses xbx xsi
  SetObject xsi
  ;Cursors of the new DPI (EditorSharedResources.DpiApply runs first)
  m2m [xsi].hCursorSelect, $ObjTmpl(Application).SharedResources.hCursorSelect, xax
  m2m [xsi].hCursorHand, $ObjTmpl(Application).SharedResources.hCursorHand, xax
  ReDpiFont [xsi].EditorTextRegular
  ReDpiFont [xsi].EditorTextSelect
  ReDpiFont [xsi].EditorTextHighlight
  ReDpiFont [xsi].EditorTextQuote
  ReDpiFont [xsi].EditorTextComment
  ReDpiFont [xsi].EditorTextNumber
  ReDpiFont [xsi].EditorTextOperator
  ReDpiFont [xsi].SelBarTextRegular
  ReDpiFont [xsi].SelBarTextSelect
  ReDpiFont [xsi].StatusPanelText
  .ColForEach [xsi].KeywordGroups
    lea xbx, [xax].KEYWORDGROUP
    ReDpiFont [xbx]
  .ColNext

  ;Line height of the new font
  mov eax, [xsi].dCodeLineSpace
  add eax, [xsi].EditorTextRegular.FontMetric.y
  mov [xsi].dLineHeight, eax

  invoke ErScaleMetrics, xsi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorResources.Zoom
; Purpose:    Manipulate the editor fonts to create the illusion of zooming in and out.
; Arguments:  Arg1: ZoomFactor.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

ZoomFont macro DrawAttr
  ;Compute the new Font PointSize
  mov eax, &DrawAttr&.DRAW_ATTR.dInitPointSize
  mul edi                                               ;edi = dZoomFactor
  cdiv ZOOM_FACTOR_INIT
  .if edx != &DrawAttr&.DRAW_ATTR.dCurrPointSize        ;Check if the PointSize has really changed
    mov &DrawAttr&.DRAW_ATTR.dCurrPointSize, edx
    ;Recreate  the font
    invoke DeleteDrawAttrFont, addr &DrawAttr
    invoke CreateDrawAttrFont, addr &DrawAttr
  .endif
endm

Method EditorResources.Zoom, uses xbx xdi xsi, dZoomFactor:DWORD
  SetObject xsi
  mov edi, dZoomFactor
  xor eax, eax
  .if SDWORD ptr edi >= ZOOM_FACTOR_MIN && SDWORD ptr edi <= ZOOM_FACTOR_MAX ;Check bounds
    mov [xsi].dZoomFactor, edi

    ;Update the fonts
    ZoomFont [xsi].EditorTextRegular
    ZoomFont [xsi].EditorTextSelect
    ZoomFont [xsi].EditorTextHighlight
    ZoomFont [xsi].EditorTextQuote
    ZoomFont [xsi].EditorTextComment
    ZoomFont [xsi].EditorTextNumber
    ZoomFont [xsi].EditorTextOperator
    ZoomFont [xsi].SelBarTextRegular
    ZoomFont [xsi].SelBarTextSelect
    .ColForEach [xsi].KeywordGroups
      lea xbx, [xax].KEYWORDGROUP
      ZoomFont [xbx]
    .ColNext

    ;Compute the new line height
    mov eax, [xsi].dCodeLineSpace
    add eax, [xsi].EditorTextRegular.FontMetric.y
    mov [xsi].dLineHeight, eax
    invoke ErScaleMetrics, xsi                          ;Width of the markers
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorResources.AlignColFind
; Purpose:    Search an AlignmentLines column.
; Arguments:  Arg1: Column (0-based, TABs expanded).
; Return:     eax = Index in AlignCols or -1 if not found.

Method EditorResources.AlignColFind,, dCol:DWORD
  SetObject xcx
  mov edx, dCol
  xor eax, eax
  .while eax < [xcx].AlignCols.dCount
    .break .if edx == [xcx + sizeof(DWORD)*xax].AlignCols.dCol
    inc eax
  .endw
  .if eax == [xcx].AlignCols.dCount
    mov eax, -1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorResources.AlignColAdd
; Purpose:    Add a temporary AlignmentLines column (editor context menu). It is not stored in
;             ADE.ini and is lost when the configuration is loaded again (Setup, restart).
;             The alignment lines are switched on for this session if AlignmentLines = OFF.
; Arguments:  Arg1: Column (0-based, TABs expanded).
; Return:     eax = TRUE if added, FALSE if already present or the list is full.

Method EditorResources.AlignColAdd, uses xsi, dCol:DWORD
  SetObject xsi
  xor eax, eax
  .if [xsi].AlignCols.dCount < ALIGN_COLS_MAX
    OCall xsi.AlignColFind, dCol
    .if eax == -1
      mov ecx, [xsi].AlignCols.dCount
      mov edx, dCol
      mov [xsi + sizeof(DWORD)*xcx].AlignCols.dCol, edx
      inc [xsi].AlignCols.dCount
      BitSet [xsi].dFlags, ERF_SHOW_ALIGN_LINES         ;Make the new line visible
      mov eax, TRUE
    .else
      xor eax, eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorResources.AlignColDelete
; Purpose:    Remove an AlignmentLines column (editor context menu) for this session only.
;             ADE.ini is not changed.
; Arguments:  Arg1: Column (0-based, TABs expanded).
; Return:     eax = TRUE if removed, FALSE if not found.

Method EditorResources.AlignColDelete, uses xsi, dCol:DWORD
  SetObject xsi
  OCall xsi.AlignColFind, dCol
  .if eax == -1
    xor eax, eax
  .else
    ;Close the gap, keeping the order
    mov ecx, eax
    .while TRUE
      lea edx, [ecx + 1]
      .break .if edx >= [xsi].AlignCols.dCount
      mov eax, [xsi + sizeof(DWORD)*xdx].AlignCols.dCol
      mov [xsi + sizeof(DWORD)*xcx].AlignCols.dCol, eax
      mov ecx, edx
    .endw
    dec [xsi].AlignCols.dCount
    mov eax, TRUE
  .endif
MethodEnd
