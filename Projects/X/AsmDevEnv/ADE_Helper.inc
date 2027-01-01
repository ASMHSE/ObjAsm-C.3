; ==================================================================================================
; Title:      ADE_Helper.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Macro:      GetCharType
; Purpose:    Return the type (CHR_XXX) from a given character.
; Arguments:  Arg1: Character in a 32-bit register.
;             Arg2: 32-bit register containing the character type.
; Return:     Arg2

GetCharType macro CharReg32:req, TypeReg32:req
  .if CharReg32 < CHAR_TABLE_ENTRIES
    lea $SubReg(TypeReg32, sizeof(XWORD)), CharTable
    ;Lookup char type
    movzx TypeReg32, BYTE ptr [$SubReg(TypeReg32, sizeof(XWORD)) + $SubReg(CharReg32, sizeof(XWORD))]
  .else
    mov TypeReg32, CHR_WORD                             ;All other characters are word chars
  .endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      GotoXXXVisLine
; Purpose:    Return the EditorLine pointer of the prev/next visible line.
; Arguments:  Arg1: -> Current EditorLine (Can not be NULL).
;             Arg2: (optional) Register containing the number of lines to skip. Can't be eax.
;             Arg3: (optional) Register returning the number of skipped lines. Can't be eax.
;             Arg4: (optional) Register returning the number of skipped visible lines. Can't be eax.
; Return:     xax -> Prev/Next EditorLine or NULL if the count could not be reached.
;             Arg3 = Number of lines skipped.
;             Arg4 = Number of visible lines skipped.

GotoNextVisEditorLine macro CurrEditorLineReg:req, CounterReg, SkippedLinesReg, SkippedVisLinesReg
ifnb <SkippedLinesReg>
  xor SkippedLinesReg, SkippedLinesReg
endif
ifnb <SkippedVisLinesReg>
  xor SkippedVisLinesReg, SkippedVisLinesReg
endif
ifdifi <CurrEditorLineReg>, <xax>
  mov xax, CurrEditorLineReg
endif
ifnb <CounterReg>
  cmp CounterReg, 0
  jz @F
endif
  mov xax, [xax].$Obj(EditorLine).LineLink.pLinkFwrd
  .While xax != NULL
ifnb <SkippedLinesReg>
    inc SkippedLinesReg
endif
    sub xax, offset $Obj(EditorLine).LineLink
    .ifBitClr [xax].$Obj(EditorLine).dFlags, ELF_HIDDEN
ifnb <SkippedVisLinesReg>
      inc SkippedVisLinesReg
endif
ifb <CounterReg>
      .break
else
      dec CounterReg
      .break .if ZERO?
endif
    .endif
    mov xax, [xax].$Obj(EditorLine).LineLink.pLinkFwrd
  .endw
@@:
endm

GotoPrevVisEditorLine macro CurrEditorLineReg:req, CounterReg, SkippedLinesReg, SkippedVisLinesReg
ifnb <SkippedLinesReg>
  xor SkippedLinesReg, SkippedLinesReg
endif
ifnb <SkippedVisLinesReg>
  xor SkippedVisLinesReg, SkippedVisLinesReg
endif
ifdifi <CurrEditorLineReg>, <xax>
  mov xax, CurrEditorLineReg
endif
ifnb <CounterReg>
  cmp CounterReg, 0
  jz @F
endif
  mov xax, [xax].$Obj(EditorLine).LineLink.pLinkBack
  .While xax != NULL
ifnb <SkippedLinesReg>
    inc SkippedLinesReg
endif
    sub xax, offset $Obj(EditorLine).LineLink
    .ifBitClr [xax].$Obj(EditorLine).dFlags, ELF_HIDDEN
ifnb <SkippedVisLinesReg>
      inc SkippedVisLinesReg
endif
ifb <CounterReg>
      .break
else
      dec CounterReg
      .break .if ZERO?
endif
    .endif
    mov xax, [xax].$Obj(EditorLine).LineLink.pLinkBack
  .endw
@@:
endm

; --------------------------------------------------------------------------------------------------
; Macro:      MoveToNextVisEditorLine / MoveToPrevVisEditorLine
; Purpose:    Return the pointer to the prev/next visible EditorLine.
; Arguments:  Arg1: (Non volatile register) -> Current Editor (Can not be NULL).
;             Arg2: (in, out) Current line index variable.
; Return:     xax -> Prev/Next EditorLine or NULL if not found.

MoveToNextVisEditorLine macro pEditorNoVolReg:req, CurrLineIndex:req
  .While TRUE
    mov edx, CurrLineIndex
    inc edx
    mov CurrLineIndex, edx
    .if edx >= [pEditorNoVolReg].$Obj(Editor).Lines.dCount
      xor eax, eax
      .break
    .endif
    OCall [pEditorNoVolReg].$Obj(Editor).Lines::Collection.ItemAt, edx
    .break .if !([xax].$Obj(EditorLine).dFlags & ELF_HIDDEN)    ;Found
  .endw
endm

MoveToPrevVisEditorLine macro pEditorReg:req, CurrLineIndex:req
  .While TRUE
    dec CurrLineIndex
    .if SIGN?
      xor eax, eax
      .break
    .endif
    OCall [pEditorReg].$Obj(Editor).Lines::Collection.ItemAt, CurrLineIndex
    .break .if !([xax].$Obj(EditorLine).dFlags & ELF_HIDDEN)    ;Found
  .endw
endm

; --------------------------------------------------------------------------------------------------
; Macro:      MoveToNextVisEditorPage / MoveToPrevVisEditorPage
; Purpose:    Return the pointer to the n prev/next visible EditorLine.
; Arguments:  Arg1: (Non volatile register) -> Current Editor (Can not be NULL).
;             Arg2: (in, out) Current Line Index variable.
;             Arg3: (in) Page, number of lines to advance.
;             Arg4: (opt) Visible line acummulator.
;             Arg4: (out) Last visisble line index.
; Return:     xax -> Prev/Next EditorLine or NULL if not found.

MoveToNextVisEditorPage macro pEditorNoVolReg, CurrLineIndex, VisPageSize, VisLineCounter, LastVisLineIndex
  .if VisPageSize != 0
    .while VisPageSize != 0
      m2m LastVisLineIndex, CurrLineIndex, edx          ;Save last vis Line index
      ;Find next vis line
      .While TRUE
        inc CurrLineIndex
        mov edx, CurrLineIndex
        .if [pEditorNoVolReg].$Obj(Editor).Lines.dCount <= edx
          mrm CurrLineIndex, LastVisLineIndex, edx
          jmp @F
        .endif
        OCall [pEditorNoVolReg].$Obj(Editor).Lines::Collection.ItemAt, edx
        .break .if !([xax].$Obj(EditorLine).dFlags & ELF_HIDDEN)     ;Found (bitwise test, not &&)
      .endw
  ifnb <VisLineCounter>
      inc VisLineCounter
  endif
      dec VisPageSize
    .endw
  .else
    mov edx, CurrLineIndex
@@:
    OCall [pEditorNoVolReg].$Obj(Editor).Lines::Collection.ItemAt, edx
  .endif

endm

MoveToPrevVisEditorPage macro pEditorNoVolReg, CurrLineIndex, PageSize, VisLineCounter, LastVisLineIndex
  .while PageSize != 0
    m2m LastVisLineIndex, CurrLineIndex, edx
    .While TRUE
      dec CurrLineIndex
      .if SIGN?
        mrm CurrLineIndex, LastVisLineIndex, edx
        OCall [pEditorNoVolReg].$Obj(Editor).Lines::Collection.ItemAt, edx
        jmp @F
      .endif
      OCall [pEditorNoVolReg].$Obj(Editor).Lines::Collection.ItemAt, CurrLineIndex
      .break .if xax == NULL
      .ifBitClr [xax].$Obj(EditorLine).dFlags, ELF_HIDDEN
        .break
      .endif
    .endw
ifnb <VisLineCounter>
    inc VisLineCounter
endif
    dec PageSize
  .endw
@@:
endm


; --------------------------------------------------------------------------------------------------
; Macro:      MoveToNextEditorLine
; Purpose:    Return the pointer to the prev/next EditorLine.
; Arguments:  Arg1: (Non volatile register) -> Current Editor (Can not be NULL).
;             Arg2: Current Line Index variable.
; Return:     xax -> Prev/Next EditorLine or NULL if not found.

MoveToNextEditorLine macro pEditorReg, CurrLineIndex
  inc CurrLineIndex
  mov edx, CurrLineIndex
  .if edx >= [pEditorReg].$Obj(Editor).Lines.dCount
    xor eax, eax
  .else
    OCall [pEditorReg].$Obj(Editor).Lines::Collection.ItemAt, edx
  .endif
endm

MoveToPrevEditorLine macro pEditorReg, CurrLineIndex
  dec CurrLineIndex
  .if SIGN?
    xor eax, eax
  .else
    OCall [pEditorReg].$Obj(Editor).Lines::Collection.ItemAt, CurrLineIndex
  .endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      GotoXXXLine
; Purpose:    Return the EditorLine pointer of the prev/next regular line.
; Arguments:  Arg1: -> Current EditorLine (Can not be NULL).
;             Arg2: (optional) Register containing the number of lines to skip. Can't be eax.
; Return:     xax -> Prev/Next EditorLine or NULL if the count could not be reached.

GotoNextEditorLine macro CurrEditorLineReg:req, CounterReg
ifdifi <CurrEditorLineReg>, <xax>
  mov xax, CurrEditorLineReg
endif
ifnb <CounterReg>
  cmp CounterReg, 0
  jz @F
  mov xax, [xax].$Obj(EditorLine).LineLink.pLinkFwrd
  .While xax != NULL
    dec CounterReg
    .break .if ZERO?
endif
    sub xax, offset $Obj(EditorLine).LineLink
    mov xax, [xax].$Obj(EditorLine).LineLink.pLinkFwrd
ifnb <CounterReg>
  .endw
@@:
endif
endm

GotoPrevEditorLine macro CurrEditorLineReg:req, CounterReg
ifdifi <CurrEditorLineReg>, <xax>
  mov xax, CurrEditorLineReg
endif
ifnb <CounterReg>
  cmp CounterReg, 0
  jz @F
  mov xax, [xax].$Obj(EditorLine).LineLink.pLinkBack
  .While xax != NULL
    dec CounterReg
    .break .if ZERO?
endif
    sub xax, offset $Obj(EditorLine).LineLink
    mov xax, [xax].$Obj(EditorLine).LineLink.pLinkBack
ifnb <CounterReg>
  .endw
@@:
endif
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  GetColorFromString
; Purpose:    Return a color value from current string pointer.
; Arguments:  Arg1: -> String.
;             Arg2: Default color if no color is specified.
; Return:     eax = color value.
;             xcx -> Last processed char. If no more info is present, xcx = NULL.

align ALIGN_CODE
GetColorFromString proc uses xbx xsi pString:PSTRING, dDefaultColor:DWORD
  mov xsi, pString
  mov ebx, dDefaultColor
  RGB2BGR ebx
  mov xcx, xsi

  .while TRUE
    ;Search begin
    .while TRUE
      movzx eax, CHR ptr [xsi]
      .break .if ax >= '0' && ax <= '9' || ax == ':'
      .if ax == ','
        mov xcx, xsi
        jmp @Exit
      .elseif ax == CR || ax == 0
        xor ecx, ecx
        jmp @Exit
      .else
        jmp @Error
      .endif
      add xsi, sizeof(CHR)
    .endw
    mov xcx, xsi                                        ;xcx -> String begin

    ;Search end
    .while TRUE
      movzx eax, CHR ptr [xsi]
      .break .if ax == ':'
      .if ax == ','
        mov CHR ptr [xsi], 0
        jmp @Last
      .elseif ax == CR || ax == 0
        mov CHR ptr [xsi], 0
        xor esi, esi
        jmp @Last
      .else
        .if !(ax >= '0' && ax <= '9')
          jmp @Error
        .endif
      .endif
      add xsi, sizeof(CHR)
    .endw

    .if xcx != xsi
      mov CHR ptr [xsi], 0
      invoke dec2dword, xcx
      shl ebx, 8
      or ebx, eax
    .endif
    add xsi, sizeof(CHR)
  .endw

@Last:
  invoke dec2dword, xcx
  shl ebx, 8
  or eax, ebx
  and eax, 00FFFFFFh
  RGB2BGR eax
  mov xcx, xsi
  ret

@Error:
  xor eax, eax
  xor ecx, ecx
  ret

@Exit:
  mov eax, ebx
  and eax, 00FFFFFFh
  RGB2BGR eax
  ret
GetColorFromString endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GetStringFromString
; Purpose:    Return a string from current string pointer.
; Arguments:  Arg1: -> String.
; Return:     xax -> String (ZTC, without leading and trailing blanks). An empty field returns an
;                    empty string (never NULL).
;             xcx -> Separator (','). If no more info is present, xcx = NULL.
;             edx = String length.
; Note:       The separator after the string may be overwritten with the ZTC.

.const
cEmptyField   CHR   0
.code
align ALIGN_CODE
GetStringFromString proc uses xsi pString:PSTRING
  mov xsi, pString

  ;Skip leading blanks
  .while CHR ptr [xsi] == SPC || CHR ptr [xsi] == 9
    add xsi, sizeof(CHR)
  .endw

  ;Empty field?
  movzx eax, CHR ptr [xsi]
  .if eax == ','
    mov xcx, xsi                                        ;xcx -> Separator
    jmp @@Empty
  .elseif eax == CR || eax == LF || eax == 0
    xor ecx, ecx                                        ;No more fields
    jmp @@Empty
  .endif
  mov xax, xsi                                          ;xax -> String begin (non blank char)

  ;Search end
  .while TRUE
    movzx ecx, CHR ptr [xsi]
    .break .if ecx == ',' || ecx == CR || ecx == LF || ecx == 0
    add xsi, sizeof(CHR)
  .endw

  ;Trim trailing blanks. The first char is not blank => the loop stops at the string begin.
  mov xdx, xsi
  .while TRUE
    movzx ecx, CHR ptr [xdx - sizeof(CHR)]
    .break .if ecx != SPC && ecx != 9
    sub xdx, sizeof(CHR)
  .endw

  ;Separator position (before it may be overwritten with the ZTC)
  .if CHR ptr [xsi] == ','
    mov xcx, xsi
  .else
    xor ecx, ecx
  .endif
  mov CHR ptr [xdx], 0                                  ;Terminate the string
  sub xdx, xax
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    shr edx, 1
  endif
  ret

@@Empty:
  lea xax, cEmptyField
  xor edx, edx
  ret
GetStringFromString endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GetIntegerFromString
; Purpose:    Return a string from current string pointer.
; Arguments:  Arg1: -> String.
;             Arg2: Default Value.
; Return:     eax = SDWORD.
;             xcx -> Last processed char. If no more info is present, xcx = NULL.

align ALIGN_CODE
GetIntegerFromString proc uses xsi pString:PSTRING, sdDefaultValue:SDWORD
  invoke GetStringFromString, pString
  .if CHR ptr [xax] != 0                                ;Empty field => default value
    mov xsi, xcx
    invoke dec2dword, xax
    mov xcx, xsi
  .else
    mov eax, sdDefaultValue
  .endif
  ret
GetIntegerFromString endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GetFgBgAttrFromString
; Purpose:    Load FGBG_ATTR from current string pointer.
; Arguments:  Arg1: -> String.
;             Arg2: -> FGBG_ATTR.
;             Arg3: Default foreground color.
;             Arg4: Default background color.
;             xcx -> Last processed char. If no more info is present, xcx = NULL.

align ALIGN_CODE
GetFgBgAttrFromString proc uses xbx xdi pString:PSTRING, pFgBgAttr:PFGBG_ATTR, \
                                        DefFgColor:DWORD, DefBgColor:DWORD
  mov xax, pString
  mov xbx, pFgBgAttr
  invoke GetColorFromString, xax, DefFgColor
  mov xdi, xcx
  mov [xbx].FGBG_ATTR.ForeColor, eax
  .if xdi != NULL
    invoke GetColorFromString, addr [xdi + sizeof CHR], DefBgColor
    mov xdi, xcx
    mov [xbx].FGBG_ATTR.Background.Color, eax
    mov [xbx].FGBG_ATTR.Background.hBrush, $invoke(CreateSolidBrush, eax)
  .else
    mrm [xbx].DRAW_ATTR.Background.Color, DefBgColor, eax
    mov [xbx].DRAW_ATTR.Background.hBrush, $invoke(CreateSolidBrush, eax)
  .endif

  mov xcx, xdi
  ret
GetFgBgAttrFromString endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DeleteDrawAttrFont
; Purpose:    Delete the font contained in the DRAW_ATTR structure.
; Arguments:  Arg1: -> DRAW_ATTR.

align ALIGN_CODE
DeleteDrawAttrFont proc uses xbx pDrawAttr:PDRAW_ATTR
  mov xbx, pDrawAttr
  invoke DeleteObject, [xbx].DRAW_ATTR.hFont
  mov [xbx].DRAW_ATTR.hFont, 0
  ret
DeleteDrawAttrFont endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DeleteDrawAttrResources
; Purpose:    Delete the font and backgound brush contained in the in the DRAW_ATTR structure.
; Arguments:  Arg1: -> DRAW_ATTR.

align ALIGN_CODE
DeleteDrawAttrResources proc uses xbx pDrawAttr:PDRAW_ATTR
  mov xbx, pDrawAttr
  invoke DeleteObject, [xbx].DRAW_ATTR.Background.hBrush
  mov [xbx].DRAW_ATTR.Background.hBrush, 0
  invoke DeleteDrawAttrFont, xbx
  ret
DeleteDrawAttrResources endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CreateDrawAttrFont
; Purpose:    Create the font specified in the DRAW_ATTR structure.
; Arguments:  Arg1: -> DRAW_ATTR.

align ALIGN_CODE
CreateDrawAttrFont proc uses xdi xbx pDrawAttr:PDRAW_ATTR
  local hPrevFont:HFONT, CharSize:POINT

  mov xbx, pDrawAttr

  ;Create font for the DPI of ADE (per monitor DPI: LOGPIXELSY is always the system DPI)
  mov xdi, $invoke(GetDC, 0)
  invoke MulDiv, [xbx].DRAW_ATTR.dCurrPointSize, dAdeDpi, -72
  mov [xbx].DRAW_ATTR.LogFont.lfHeight, eax
  invoke CreateFontIndirect, addr [xbx].DRAW_ATTR.LogFont
  mov [xbx].DRAW_ATTR.hFont, xax

  ;Test if the font is monospaced
  mov hPrevFont, $invoke(SelectObject, xdi, [xbx].DRAW_ATTR.hFont)
  invoke GetTextExtentPoint32, xdi, addr szMetricChar, 1, addr [xbx].DRAW_ATTR.FontMetric
  invoke GetTextExtentPoint32, xdi, $OfsCStr("."), 1, addr CharSize
  mov eax, [xbx].DRAW_ATTR.FontMetric.x
  .if eax == CharSize.x
    BitSet [xbx].DRAW_ATTR.dFlags, FONT_MONOSPACED
  .else
    BitClr [xbx].DRAW_ATTR.dFlags, FONT_MONOSPACED
  .endif

  invoke SelectObject, xdi, hPrevFont
  invoke ReleaseDC, 0, xdi
  ret
CreateDrawAttrFont endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GetDrawAttrFromString
; Purpose:    Load DRAW_ATTR from current string pointer.
; Arguments:  Arg1: -> DRAW_ATTR.
;             Arg2: -> String.
;             Arg3: -> FONT_DEF.
;             Arg4: DC HANDLE.
;             Arg5: Default foreground color.
;             Arg6: Default background color.
;Return:      xcx -> Last processed char. If no more info is present, xcx = NULL.

align ALIGN_CODE
GetDrawAttrFromString proc uses xbx xdi xsi pDrawAttr:PDRAW_ATTR, pString:PSTRING, \
                                            pFontDef:PFONT_DEF, hDC:HDC, \
                                            DefFgColor:DWORD, DefBgColor:DWORD
  mov xbx, pDrawAttr

  ;Load FGBG_ATTR
  invoke GetFgBgAttrFromString, pString, xbx, DefFgColor, DefBgColor
  mov xdi, xcx                                          ;Save return value

  ;Copy the previously loaded font definition
  lea xcx, [xbx + sizeof(FGBG_ATTR)]                    ;xcx -> FONT_DEF
  invoke MemClone, xcx, pFontDef, sizeof FONT_DEF

  ;Update the font emphasis values
  .if xdi != NULL
    invoke GetStringFromString, addr [xdi + sizeof CHR]
    mov xdi, xcx
    .if CHR ptr [xax] != 0
      mov xsi, xax
      invoke StrPos, xsi, $OfsCStr("ITALIC")
      .if xax != NULL
        mov [xbx].DRAW_ATTR.LogFont.lfItalic, TRUE
      .endif
      invoke StrPos, xsi, $OfsCStr("UNDERLINE")
      .if xax != NULL
        mov [xbx].DRAW_ATTR.LogFont.lfUnderline, TRUE
      .endif
      invoke StrPos, xsi, $OfsCStr("BOLD")
      .if xax != NULL
        mov [xbx].DRAW_ATTR.LogFont.lfWeight, FW_BOLD
      .endif
    .else
      m2z [xbx].DRAW_ATTR.LogFont.lfItalic
      m2z [xbx].DRAW_ATTR.LogFont.lfUnderline
      mov [xbx].DRAW_ATTR.LogFont.lfWeight, FW_REGULAR
    .endif
  .endif

  invoke CreateDrawAttrFont, xbx

  mov xcx, xdi
  ret
GetDrawAttrFromString endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GetFontDefFromString
; Purpose:    Load FONT_DEF from current string pointer.
; Arguments:  Arg1: -> FONT_DEF.
;             Arg2: -> String.
;             Arg3: Default Font Face.
;             Arg4: Default Font Point Size.
; Return:     Nothing.

align ALIGN_CODE
GetFontDefFromString proc uses xbx xdi xsi pFontDef:PFONT_DEF, pString:PSTRING, \
                                           pDefFontFace:PSTRING, dDefFontPointSize:DWORD
  mov xax, pString
  mov xbx, pFontDef

  ;Fill some default font information
  mov [xbx].FONT_DEF.LogFont.lfWidth, 0
  mov [xbx].FONT_DEF.LogFont.lfEscapement, 0
  mov [xbx].FONT_DEF.LogFont.lfOrientation, 0
  mov [xbx].FONT_DEF.LogFont.lfWeight, FW_NORMAL
  mov [xbx].FONT_DEF.LogFont.lfItalic, FALSE
  mov [xbx].FONT_DEF.LogFont.lfUnderline, FALSE
  mov [xbx].FONT_DEF.LogFont.lfStrikeOut, FALSE
  mov [xbx].FONT_DEF.LogFont.lfCharSet, DEFAULT_CHARSET
  mov [xbx].FONT_DEF.LogFont.lfOutPrecision, OUT_DEFAULT_PRECIS
  mov [xbx].FONT_DEF.LogFont.lfClipPrecision, CLIP_DEFAULT_PRECIS
  mov [xbx].FONT_DEF.LogFont.lfQuality, CLEARTYPE_QUALITY
  mov [xbx].FONT_DEF.LogFont.lfPitchAndFamily, FIXED_PITCH
  .if CHR ptr [xax] == 0
    mov xax, pDefFontFace
    xor ecx, ecx
  .else
    invoke GetStringFromString, xax
    .if CHR ptr [xax] == 0
      mov xax, pDefFontFace
    .endif
  .endif
  mov xdi, xcx
  lea xcx, [xbx].FONT_DEF.LogFont.lfFaceName
  invoke StrCCopy, xcx, xax, LF_FACESIZE
  mov esi, eax
  .if xdi != NULL
    invoke GetIntegerFromString, addr [xdi + sizeof CHR], dDefFontPointSize
  .else
    mov eax, dDefFontPointSize
  .endif
  mov [xbx].FONT_DEF.dInitPointSize, eax
  mov [xbx].FONT_DEF.dCurrPointSize, eax
  ret
GetFontDefFromString endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GetFileFromString
; Purpose:    Allocate an load a PROJECTITEM structure from a string.
; Arguments:  Arg1: -> String (Format: FolderID, Flags, Display name, File path).
; Return:     xax -> PROJECTITEM structure.
;             edx: Parent folder index.

align ALIGN_CODE
GetFileFromString proc uses xbx xdi pString:PSTRING
  local dParentFolderIndex:DWORD

  mov xbx, $MemAlloc(sizeof(PROJECTITEM))
  invoke GetIntegerFromString, pString, 0
  mov dParentFolderIndex, eax
  invoke GetIntegerFromString, addr [xcx + sizeof(CHR)], 0
  mov [xbx].PROJECTITEM.dType, eax
  invoke GetStringFromString, addr [xcx + sizeof(CHR)]
  mov xdi, xcx
  invoke StrCNew, xax, edx
  mov [xbx].PROJECTITEM.pDispName, xax
  invoke GetStringFromString, addr [xdi + sizeof CHR]
  mov xdi, xcx
  invoke StrCNew, xax, edx
  mov [xbx].PROJECTITEM.pFileName, xax
  mov [xbx].PROJECTITEM.hEditor, 0
  mov [xbx].PROJECTITEM.pDirPath, NULL
  mov [xbx].PROJECTITEM.pDescription, NULL
  mov [xbx].PROJECTITEM.dItemFlags, 0
  mov [xbx].PROJECTITEM.dItemKey, 0
  mov xax, xbx
  mov edx, dParentFolderIndex
  ret
GetFileFromString endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GetVersionFromString
; Purpose:    Return the main and subversion numbers.
; Arguments:  Arg1: -> String, e.g. "1.0"
; Return:     eax = Main veriosn number.
;             ecx = Subversion number.

align ALIGN_CODE
GetVersionFromString proc uses xbx pString:PSTRING
  invoke StrLScan, pString, '.'
  xor ecx, ecx
  .if xax != 0
    mov xbx, xax
    mov CHR ptr [xbx], 0
    add xbx, sizeof CHR
    invoke dec2dword, xbx
    mov ebx, eax
    invoke dec2dword, pString
    mov ecx, ebx
  .endif
  ret
GetVersionFromString endp

; --------------------------------------------------------------------------------------------------
; Procedure:  IsBinNumber
; Purpose:    Check if the given string is a binaray number.
; Arguments:  Arg1: -> String
;             Arg2: Character count.
; Return:     eax = TRUE if the string is a binaray number, otherwise FALSE.

align ALIGN_CODE
IsBinNumber proc uses xbx xsi pStart:PSTRING, dCount:DWORD
  mov xsi, pStart
  xor ebx, ebx
  xor eax, eax
  movzx edx, CHR ptr [xsi]
  .if (edx == "+" || edx == '-') && dCount != 0         ;Check for heading sign
    add xsi, sizeof(CHR)                                ;Skip it, at least one digit must follow
    dec dCount
  .endif

  .if ebx < dCount
    .repeat
      movzx edx, CHR ptr [xsi + sizeof(CHR)*xbx]
      GetCharType edx, ecx
      test ecx, CHR_BIN
      .break .if ZERO?
      inc ebx
    .until ebx == dCount

    .if ebx != 0
      inc ebx
      .if ebx == dCount && (edx == 'y' || edx == 'Y' || edx == 'b' || edx == 'B')
        mov eax, TRUE
      .endif
    .endif
  .endif

@@Exit:
  ret
IsBinNumber endp

; --------------------------------------------------------------------------------------------------
; Procedure:  IsDecNumber
; Purpose:    Check if the given string is a decimal number.
; Arguments:  Arg1: -> String
;             Arg2: Character count.
; Return:     eax = TRUE if the string is a decimal number, otherwise FALSE.

align ALIGN_CODE
IsDecNumber proc uses xbx xsi pStart:PSTRING, dCount:DWORD
  mov xsi, pStart
  xor ebx, ebx
  xor eax, eax
  movzx edx, CHR ptr [xsi]
  .if (edx == "+" || edx == '-') && dCount != 0         ;Check for heading sign
    add xsi, sizeof(CHR)                                ;Skip it, at least one digit must follow
    dec dCount
  .endif
  .if ebx < dCount
    .repeat
      movzx edx, CHR ptr [xsi + sizeof(CHR)*xbx]
      GetCharType edx, ecx
      test ecx, CHR_DEC
      .break .if ZERO?
      inc ebx
    .until ebx == dCount

    .if ebx != 0
      .if ebx == dCount
        mov eax, TRUE
      .else
        inc ebx
        .if ebx == dCount && (edx == 'd' || edx == 'D' || edx == 't' || edx == 'T')
          mov eax, TRUE
        .endif
      .endif
    .endif
  .endif

  ret
IsDecNumber endp

; --------------------------------------------------------------------------------------------------
; Procedure:  IsHexNumber
; Purpose:    Check if the given string is a hexadecimal number.
; Arguments:  Arg1: -> String
;             Arg2: Character count.
; Return:     eax = TRUE if the string is a hexadecimal number, otherwise FALSE.

align ALIGN_CODE
IsHexNumber proc uses xbx xsi pStart:PSTRING, dCount:DWORD
  mov xsi, pStart
  xor ebx, ebx
  xor eax, eax
  movzx edx, CHR ptr [xsi]
  .if (edx == "+" || edx == '-') && dCount != 0         ;Check for heading sign
    add xsi, sizeof(CHR)                                ;Skip it, at least one digit must follow
    dec dCount
  .endif

  .if ebx < dCount                                      ;Next char must be decimal
    movzx edx, CHR ptr [xsi]
    GetCharType edx, ecx
    test ecx, CHR_DEC
    jz @@Exit
    inc ebx
  .endif

  .if ebx < dCount
    .repeat
      movzx edx, CHR ptr [xsi + sizeof(CHR)*xbx]
      GetCharType edx, ecx
      test ecx, CHR_HEX
      .break .if ZERO?
      inc ebx
    .until ebx == dCount

    .if ebx != 0
      inc ebx
      .if ebx == dCount && (edx == 'h' || edx == 'H')
        mov eax, TRUE
      .endif
    .endif
  .endif

@@Exit:
  ret
IsHexNumber endp

; --------------------------------------------------------------------------------------------------
; Procedure:  IsOctNumber
; Purpose:    Check if the given string is a octal number.
; Arguments:  Arg1: -> String
;             Arg2: Character count.
; Return:     eax = TRUE if the string is a octal number, otherwise FALSE.

align ALIGN_CODE
IsOctNumber proc uses xbx xsi pStart:PSTRING, dCount:DWORD
  mov xsi, pStart
  xor ebx, ebx
  xor eax, eax
  movzx edx, CHR ptr [xsi]
  .if (edx == "+" || edx == '-') && dCount != 0         ;Check for heading sign
    add xsi, sizeof(CHR)                                ;Skip it, at least one digit must follow
    dec dCount
  .endif

  .if ebx < dCount
    .repeat
      movzx edx, CHR ptr [xsi + sizeof(CHR)*xbx]
      GetCharType edx, ecx
      test ecx, CHR_OCT
      .break .if ZERO?
      inc ebx
    .until ebx == dCount

    .if ebx != 0
      inc ebx
      .if ebx == dCount && (edx == 'o' || edx == 'O' || edx == 'q' || edx == 'Q')
        mov eax, TRUE
      .endif
    .endif
  .endif

@@Exit:
  ret
IsOctNumber endp

; --------------------------------------------------------------------------------------------------
; Procedure:  StrScanCharA
; Purpose:    Scan for a char.
; Arguments:  Arg1: -> StringA
;             Arg2: Character count.
;             Arg3: Searched Char.
; Return:     xax -> CHRA occurence.

align ALIGN_CODE
StrScanCharA proc uses xdi pStringA:PSTRINGA, dCharCount:DWORD, bChar:CHRA
  mov xdi, pStringA
  mov ecx, dCharCount                                   ;rcx (counter) = length
  mov al, bChar                                         ;Search for bCharA
  repne scasb
  mov xax, NULL                                         ;Dont't change flags!
  jne @F
  lea xax, [xdi - sizeof(CHRA)]
@@:
  ret
StrScanCharA endp

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCScanCharW
; Purpose:    Scan for a char.
; Arguments:  Arg1: -> StringW
;             Arg2: Character count.
;             Arg3: Searched Char.
; Return:     xax -> CHRW occurence.

align ALIGN_CODE
StrCScanCharW proc uses xdi pStringW:PSTRINGW, dCharCount:DWORD, wChar:CHRW
  mov xdi, pStringW
  mov ecx, dCharCount                                   ;rcx (counter) = length
  mov ax, wChar                                         ;Search for bCharA
  repne scasw
  mov xax, NULL                                         ;Dont't change flags!
  jne @F
  lea xax, [xdi - sizeof(CHRW)]
@@:
  ret
StrCScanCharW endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ShowKeywords

align ALIGN_CODE
ShowKeywords proc uses xbx xdi pCKW:$ObjPtr(KeywordCollection)
  mov xbx, pCKW
  .ColForEach [xbx], edi
    DbgStr [xax].KEYWORD.pString
  .ColNext
  ret
ShowKeywords endp

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCCPosW
; Purpose:    Search for the first occurence of a given string (case sensitive).
; Arguments:  Arg1: -> Search into string (Haystack).
;             Arg2: Search into string length.
;             Arg3: -> String to search for (Needle).
;             Arg4: String to search for length.
; Return:     xax -> Occurence or NULL if not found.

align ALIGN_CODE
StrCCPos proc uses xbx xdi xsi pHaystackStr:PSTRINGW, dHaystackLen:DWORD, \
                               pNeedleStr:PSTRINGW, dNeedleLen:DWORD
  mov ecx, dHaystackLen
  sub ecx, dNeedleLen
  js @@NotFound
  cmp dNeedleLen, 0
  je @@NotFound                                         ;Empty needle => no match
  mov xdi, pHaystackStr
  inc ecx                                               ;If strings are = long, test at least 1 char

  .repeat
    mov xsi, pNeedleStr
    lodsc
    repne scasc                                         ;Search for first character
    jne @@NotFound                                      ;Not found => Exit

    mov pHaystackStr, xdi                               ;Temp storage
    mov ebx, ecx                                        ;Temp storage
    mov ecx, dNeedleLen
    dec ecx
    repe cmpsc                                          ;Check for the rest of the string
    mov ecx, ebx                                        ;Restore ecx
    mov xdi, pHaystackStr                               ;Restore xdi
  .until ZERO?                                          ;Not equal => try next character
  lea xax, [xdi - sizeof(CHR)]                          ;Found, return position
  jmp @@Exit

@@NotFound:
  xor eax, eax
@@Exit:
  ret
StrCCPos endp

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCCIPosW
; Purpose:    Search for the first occurence of a given string (case insensitive).
; Arguments:  Arg1: -> Search into string (Haystack).
;             Arg2: Search into string length.
;             Arg3: -> String to search for (Needle).
;             Arg4: String to search for length.
; Return:     xax -> Occurence or NULL if not found.

align ALIGN_CODE
StrCCIPos proc uses xbx xdi pHaystackStr:PSTRING, dHaystackLen:DWORD, \
                            pNeedleStr:PSTRING, dNeedleLen:DWORD
  ;Test every start position from left to right => the first occurrence is returned.
  ;  (The previous version first searched an uppercase and then a lowercase first char and
  ;  could return a later occurrence.)
  mov ecx, dHaystackLen
  sub ecx, dNeedleLen
  js @@NotFound
  cmp dNeedleLen, 0
  je @@NotFound                                         ;Empty needle => no match
  inc ecx                                               ;Number of start positions
  mov ebx, ecx
  mov xdi, pHaystackStr
  .repeat
    invoke StrCIComp, xdi, pNeedleStr, dNeedleLen
    .if eax == 0
      mov xax, xdi                                      ;Found, return position
      jmp @@Exit
    .endif
    add xdi, sizeof(CHR)
    dec ebx
  .until ZERO?

@@NotFound:
  xor eax, eax
@@Exit:
  ret
StrCCIPos endp

; --------------------------------------------------------------------------------------------------
; Procedure:  StrRCCPosW
; Purpose:    Reverse search for the first occurence of a given string (case sensitive).
; Arguments:  Arg1: -> Search into string (Haystack).
;             Arg2: Search into string length.
;             Arg3: -> String to search for (Needle).
;             Arg4: String to search for length.
; Return:     xax -> Occurence or NULL if not found.

align ALIGN_CODE
StrRCCPos proc uses xbx xdi xsi pHaystackStr:PSTRINGW, dHaystackLen:DWORD, \
                                pNeedleStr:PSTRINGW, dNeedleLen:DWORD
  mov ecx, dHaystackLen
  sub ecx, dNeedleLen
  js @@NotFound
  cmp dNeedleLen, 0
  je @@NotFound                                         ;Empty needle => no match
  mov xax, pHaystackStr
  lea xdi, [xax + xcx*sizeof(CHR)]
  inc ecx                                               ;If strings are = long, test at least 1 char

  .repeat
    mov xsi, pNeedleStr
    lodsc
    std
    repne scasc                                         ;Search for first character
    cld
    jne @@NotFound                                      ;Not found => Exit

    mov pHaystackStr, xdi                               ;Temp storage
    mov ebx, ecx                                        ;Temp storage
    add xdi, 2*sizeof(CHR)                              ;Before dec ecx: ZF must come from dec
    mov ecx, dNeedleLen
    dec ecx                                             ;1 char needle => ZF = 1 (match)
    repe cmpsc                                          ;Check for the rest of the string
    mov xdi, pHaystackStr                               ;Restore xdi
    mov ecx, ebx                                        ;Restore ecx
  .until ZERO?                                          ;Not equal => try next character
  lea xax, [xdi + sizeof(CHR)]                          ;Found, return position
  jmp @@Exit

@@NotFound:
  xor eax, eax
@@Exit:
  ret
StrRCCPos endp

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCCIPosW
; Purpose:    Reverse search for the first occurence of a given string (case insensitive).
; Arguments:  Arg1: -> Search into string (Haystack).
;             Arg2: Search into string length.
;             Arg3: -> String to search for (Needle).
;             Arg4: String to search for length.
; Return:     xax -> Occurence or NULL if not found.

align ALIGN_CODE
StrRCCIPos proc uses xbx xdi pHaystackStr:PSTRING, dHaystackLen:DWORD, \
                             pNeedleStr:PSTRING, dNeedleLen:DWORD
  ;Test every start position from right to left => the last occurrence is returned.
  mov ecx, dHaystackLen
  sub ecx, dNeedleLen
  js @@NotFound
  cmp dNeedleLen, 0
  je @@NotFound                                         ;Empty needle => no match
  mov xax, pHaystackStr
  lea xdi, [xax + xcx*sizeof(CHR)]                      ;Last start position
  inc ecx                                               ;Number of start positions
  mov ebx, ecx
  .repeat
    invoke StrCIComp, xdi, pNeedleStr, dNeedleLen
    .if eax == 0
      mov xax, xdi                                      ;Found, return position
      jmp @@Exit
    .endif
    sub xdi, sizeof(CHR)
    dec ebx
  .until ZERO?

@@NotFound:
  xor eax, eax
@@Exit:
  ret
StrRCCIPos endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CenterWindowOnPrimaryDisplay
; Purpose:    Calculate the coordinates of a window, based on its size, to center it on the
;             primary monitor.
; Arguments:  Arg1: -> POINT containing on exit the position coordiantes of the window.
;             Arg2: -> POINT containing on entry the size of the window and on exit the updated size.
; Return:     Nothing.

align ALIGN_CODE
CenterWindowOnPrimaryDisplay proc pWndPos:PPOINT, pWndSize:PPOINT
  invoke GetSystemMetrics, SM_CXSCREEN
  mov ecx, eax
  mov xdx, pWndSize
  sub eax, [xdx].POINT.x
  .if SIGN?
    mov [xdx].POINT.x, ecx
    xor eax, eax
  .else
    shr eax, 1
  .endif
  mov xcx, pWndPos
  mov [xcx].POINT.x, eax

  invoke GetSystemMetrics, SM_CYSCREEN
  mov ecx, eax
  mov xdx, pWndSize
  sub eax, [xdx].POINT.y
  .if SIGN?
    mov [xdx].POINT.y, ecx
    xor eax, eax
  .else
    shr eax, 1
  .endif
  mov xcx, pWndPos
  mov [xcx].POINT.y, eax

  ret
CenterWindowOnPrimaryDisplay endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CreateExpFullFileName
; Purpose:    Create a new expandedn full file name.
; Arguments:  Arg1: -> FileName
; Return:     xax -> Expandend file name. Shuld be disposed using StrDispose.

CreateExpFullFileName proc pFileName:PSTRING
  local cExpBuffer[2048]:CHR, cFullFileName[2048]:CHR

  invoke ExpandEnvironmentStrings, pFileName, addr cExpBuffer, lengthof(cExpBuffer)
  invoke GetFullPathName, addr cExpBuffer, lengthof(cFullFileName), addr cFullFileName, NULL
  invoke StrNew, addr cFullFileName
  ret
CreateExpFullFileName endp


; --------------------------------------------------------------------------------------------------
; Procedure:  AdeManualOpen
; Purpose:    Open ADE_Manual.pdf, which is next to ADE.exe, with the associated application. The
;             current directory is not used: commands and file associations change it.
; Arguments:  Arg1: Owner window HANDLE.
; Return:     Nothing. A message is shown if the manual is missing or can not be opened.

AdeManualOpen proc hOwner:HWND
  local cFileName[1024]:CHR

  invoke GetModuleFileName, NULL, addr cFileName, lengthof cFileName - 16
  invoke PathRemoveFileSpec, addr cFileName
  invoke PathAppend, addr cFileName, $OfsCStr("ADE_Manual.pdf")
  invoke FileExist, addr cFileName
  .if eax != FALSE
    invoke ShellExecute, hOwner, $OfsCStr("open"), addr cFileName, NULL, NULL, SW_SHOWNORMAL
    .if xax > 32                                        ;Succeeded
      ret
    .endif
  .endif
  invoke AppMsgBoxF, hOwner, MB_OK or MB_ICONERROR, MSG_FILE_OPEN_FAIL, addr cFileName, NULL, NULL
  ret
AdeManualOpen endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GetExecAssociationOf
; Purpose:    Retrieve the file extension associated executable.
; Arguments:  Arg1: -> File extension (.xxx).
; Return:     xax -> FullFileName of the associated executable or NULL if failed.
;                    Should be disposed using StrDispose when no longer needed.

CStr cOpen,   "open"

GetExecAssociationOf proc pFileExtension:PSTRING
  local pApplication:PSTRING, dCharsInBuffer:DWORD

  mov dCharsInBuffer, 0
  invoke AssocQueryString, ASSOCF_NOTRUNCATE, ASSOCSTR_EXECUTABLE, pFileExtension, \
                           addr cOpen, NULL, addr dCharsInBuffer
  .if eax == S_OK
    invoke StrAlloc, dCharsInBuffer
    .if xax != NULL
      mov pApplication, xax
      invoke AssocQueryString, ASSOCF_NOTRUNCATE, ASSOCSTR_EXECUTABLE, pFileExtension, \
                               addr cOpen, pApplication, addr dCharsInBuffer
      .if eax != S_OK
        invoke StrDispose, pApplication
        xor eax, eax
      .endif
    .else
      xor eax, eax
    .endif
  .else
    xor eax, eax
  .endif
;  DbgStr xax
  ret
GetExecAssociationOf endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SetFileTypeExecAssociation
; Purpose:    Register a file extension on the OS with a application.
; Arguments:  Arg1: -> File extension, inclusive '.'.
;             Arg2: -> Programmatic application ID string.
;             Arg3: -> Programmatic application ID description string. Can be NULL.
;             Arg4: -> Application full file name.
; Return:     eax = S_OK or error code.

.code
align ALIGN_CODE
SetFileTypeExecAssociation proc uses xbx xdi pExtension:PSTRING, pProgID:PSTRING, pDescription:PSTRING, pAppPath:PSTRING
  local hKey:HKEY, cBuffer[1024]:CHR, dSize:DWORD

  ;Step 1: Associate .myext with MyApp.File
  invoke RegCreateKeyEx, HKEY_CLASSES_ROOT, pExtension, 0, NULL, 0, KEY_WRITE, NULL, addr hKey, NULL
  .if eax == ERROR_SUCCESS
    invoke StrLength, pProgID
    lea edi, [eax*sizeof(CHR) + sizeof(CHR)]
    invoke RegSetValueEx, hKey, NULL, 0, REG_SZ, pProgID, edi
    invoke RegCloseKey, hKey

    ;Step 2: Define MyApp.File description
    invoke RegCreateKeyEx, HKEY_CLASSES_ROOT, pProgID, 0, NULL, 0, KEY_WRITE, NULL, addr hKey, NULL
    .if eax == ERROR_SUCCESS
      .if pDescription != NULL                          ;The description is optional
        invoke StrLength, pDescription
        lea edi, [eax*sizeof(CHR) + sizeof(CHR)]
        invoke RegSetValueEx, hKey, NULL, 0, REG_SZ, pDescription, edi
      .endif
      invoke RegCloseKey, hKey

      ;Step 3: Set command to open the file
      lea xbx, cBuffer
      WriteF xbx, "¦ST\shell\open\command", pProgID
      invoke RegCreateKeyEx, HKEY_CLASSES_ROOT, addr cBuffer, 0, NULL, 0, KEY_WRITE, NULL, addr hKey, NULL
      .if eax == ERROR_SUCCESS
        lea xbx, cBuffer
        WriteF xbx, "\=¦ST\= \=%1\=", pAppPath
        lea xax, cBuffer
        sub xbx, xax
        add ebx, sizeof(CHR)                            ;Size in bytes including the ZTC
        mov dSize, ebx
        invoke RegSetValueEx, hKey, NULL, 0, REG_SZ, addr cBuffer, dSize
        invoke RegCloseKey, hKey

        ;Step 4: Notify the shell that file associations have changed
        invoke SHChangeNotify, SHCNE_ASSOCCHANGED, SHCNF_IDLIST, NULL, NULL
        xor eax, eax
      .endif
    .endif
  .endif

  ret
SetFileTypeExecAssociation endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SetFileTypePerception
; Purpose:
; Arguments:  Arg1: -> File extension, inclusive '.'.
;             Arg2: Perceived type.
; Return:     eax = S_OK or error code.

.code
align ALIGN_CODE
SetFileTypePerception proc pExtension:PSTRING, dPerceivedType:DWORD

  ret
SetFileTypePerception endp


; --------------------------------------------------------------------------------------------------
; Procedure:  RegisterApplicationPath
; Purpose:    Register an Application path in the registry.
; Arguments:  Arg1: -> Application file name, e.g. "filezilla.exe"
;             Arg2: -> Application full path, e.g. "C:\Program Files\FileZilla FTP Client\"
; Return:     eax = S_OK or error code.
; Example:
;   Computer\HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Windows\CurrentVersion\App Paths\filezilla.exe
;   Standard = C:\Program Files\FileZilla FTP Client\filezilla.exe
;   Path = C:\Program Files\FileZilla FTP Client

.code
align ALIGN_CODE
RegisterApplicationPath proc uses xbx pApplication:PSTRING, pFullPath:PSTRING
  local cBuffer[4096]:CHR, hKey:HKEY, dResult:DWORD, dSize:DWORD

  ;Note: a subkey name must not start with a backslash. HKLM requires administrator rights.
  lea xbx, cBuffer
  WriteF xbx, "SOFTWARE\Microsoft\Windows\CurrentVersion\App Paths\¦ST", pApplication
  invoke RegCreateKeyEx, HKEY_LOCAL_MACHINE, addr cBuffer, 0, NULL, 0, KEY_WRITE, NULL, addr hKey, NULL
  mov dResult, eax
  .if eax == ERROR_SUCCESS
    ;Default value = full file name of the application
    invoke StrECopy, addr cBuffer, pFullPath            ;xax -> ZTC
    lea xcx, cBuffer
    .if xax != xcx && CHR ptr [xax - sizeof(CHR)] != '\'
      mov CHR ptr [xax], '\'                            ;Append the backslash
      add xax, sizeof(CHR)
    .endif
    invoke StrECopy, xax, pApplication                  ;xax -> ZTC
    lea xcx, cBuffer
    sub xax, xcx
    add eax, sizeof(CHR)                                ;Size in bytes including the ZTC
    mov dSize, eax
    invoke RegSetValueEx, hKey, NULL, 0, REG_SZ, addr cBuffer, dSize
    mov dResult, eax
    .if eax == ERROR_SUCCESS
      ;"Path" value (not a subkey)
      invoke StrLength, pFullPath
      lea eax, [eax*sizeof(CHR) + sizeof(CHR)]          ;Size in bytes including the ZTC
      mov dSize, eax
      invoke RegSetValueEx, hKey, $OfsCStr("Path"), 0, REG_SZ, pFullPath, dSize
      mov dResult, eax
    .endif
    invoke RegCloseKey, hKey
  .endif
  mov eax, dResult
  ret
RegisterApplicationPath endp
; ==================================================================================================
; TAB / column helpers
;   A TAB advances to the next tab stop (multiple of dTabWidth), counted from the line begin.
;   Columns are used for everything that is displayed (drawing, caret, mouse, horizontal scroll),
;   char indices for everything that is stored (caret location, selection, actions).
;   Positions behind the line end are virtual and count 1 column per char.
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  TextColCount
; Purpose:    Count the columns of a text run.
; Arguments:  Arg1: -> Text.
;             Arg2: Char count.
;             Arg3: Column of the first char (needed for the TAB stops).
;             Arg4: TAB width.
; Return:     eax = Number of columns of the run.

TextColCount proc uses xbx xdi pText:PSTRING, dCount:DWORD, dStartCol:DWORD, dTabWidth:DWORD
  .if dTabWidth == 0
    mov dTabWidth, 1
  .endif
  mov eax, dStartCol
  mov xbx, pText
  xor edi, edi
  .if xbx != NULL
    .while edi < dCount
      movzx ecx, CHR ptr [xbx + sizeof(CHR)*xdi]
      .break .if ecx == 0
      .if ecx == TAB
        mov ecx, eax                                    ;ecx = Current column
        xor edx, edx
        div dTabWidth                                   ;edx = Column mod TAB width
        mov eax, ecx
        add eax, dTabWidth
        sub eax, edx                                    ;=> next TAB stop
      .else
        inc eax
      .endif
      inc edi
    .endw
  .endif
  sub eax, dStartCol
  ret
TextColCount endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TextIndex2Col
; Purpose:    Convert a char index of a line into a column.
; Arguments:  Arg1: -> Line buffer (can be NULL).
;             Arg2: Line length in chars.
;             Arg3: Char index (can be behind the line end).
;             Arg4: TAB width.
; Return:     eax = Column.

TextIndex2Col proc pBuffer:PSTRING, dLength:DWORD, dCharIndex:DWORD, dTabWidth:DWORD
  mov edx, dCharIndex
  .if edx > dLength
    mov edx, dLength
  .endif
  invoke TextColCount, pBuffer, edx, 0, dTabWidth
  mov ecx, dCharIndex
  .if ecx > dLength
    sub ecx, dLength
    add eax, ecx                                        ;Virtual chars behind the line end
  .endif
  ret
TextIndex2Col endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TextCol2Index
; Purpose:    Convert a column into the char index of a line. A column inside a TAB returns the
;             nearest char boundary.
; Arguments:  Arg1: -> Line buffer (can be NULL).
;             Arg2: Line length in chars.
;             Arg3: Column.
;             Arg4: TAB width.
;             Arg5: TRUE => the result is limited to the line length, FALSE => virtual chars
;                   behind the line end are returned (block mode).
; Return:     eax = Char index.

TextCol2Index proc uses xbx xdi pBuffer:PSTRING, dLength:DWORD, dColumn:DWORD, dTabWidth:DWORD, \
                                dLimit:DWORD
  .if dTabWidth == 0
    mov dTabWidth, 1
  .endif
  xor eax, eax                                          ;eax = Column of the current char
  xor edi, edi                                          ;edi = Char index
  mov xbx, pBuffer
  .if xbx != NULL
    .while edi < dLength
      movzx ecx, CHR ptr [xbx + sizeof(CHR)*xdi]
      .break .if ecx == 0
      .if ecx == TAB
        mov ecx, eax
        xor edx, edx
        div dTabWidth                                   ;edx = Column mod TAB width
        mov eax, ecx
        mov ecx, dTabWidth
        sub ecx, edx                                    ;ecx = Width of this TAB
      .else
        mov ecx, 1
      .endif
      lea edx, [eax + ecx]                              ;edx = Column after this char
      .if edx > dColumn
        ;The column is inside this char => nearest char boundary
        mov edx, dColumn
        sub edx, eax
        add edx, edx
        .if edx >= ecx && edx != 0
          inc edi
        .endif
        mov eax, edi
        ret
      .endif
      mov eax, edx
      inc edi
    .endw
  .endif
  ;Behind the line end
  .if dLimit == FALSE
    mov edx, dColumn
    .if edx > eax
      sub edx, eax
      add edi, edx
    .endif
  .endif
  mov eax, edi
  ret
TextCol2Index endp

; --------------------------------------------------------------------------------------------------
; Procedure:  WrapNextRow
; Purpose:    Word wrap: find the begin of the next screen row of a line. The row ends after the
;             last blank (space or TAB) that fits, or at the width if there is none. It always
;             takes at least one char. TAB stops are counted from the line begin.
; Arguments:  Arg1: -> Line buffer (can be NULL).
;             Arg2: Line length in chars.
;             Arg3: Char index of the row begin.
;             Arg4: Column of the row begin.
;             Arg5: Row width in columns (0 counts as 1).
;             Arg6: TAB width.
; Return:     eax = Char index of the next row begin. Line length if this is the last row.
;             edx = Column of this char index.

WrapNextRow proc uses xbx xdi xsi pBuffer:PSTRING, dLength:DWORD, dStart:DWORD, dStartCol:DWORD, \
                                  dWidth:DWORD, dTabWidth:DWORD
  local dBreak:DWORD, dBreakCol:DWORD, dEndCol:DWORD

  .if dTabWidth == 0
    mov dTabWidth, 1
  .endif
  mov eax, dWidth
  .if eax == 0
    inc eax
  .endif
  add eax, dStartCol
  mov dEndCol, eax                                      ;First column that does not fit
  mov dBreak, 0                                         ;0 = no blank found in this row
  mov esi, dStartCol                                    ;esi = Column of the current char
  mov edi, dStart                                       ;edi = Char index
  mov xbx, pBuffer
  .if xbx != NULL
    .while edi < dLength
      movzx ecx, CHR ptr [xbx + sizeof(CHR)*xdi]
      .if ecx == TAB
        mov eax, esi
        xor edx, edx
        div dTabWidth                                   ;edx = Column mod TAB width
        mov eax, esi
        sub eax, edx
        add eax, dTabWidth                              ;=> next TAB stop
      .else
        mov eax, esi
        inc eax
      .endif                                            ;eax = Column after this char
      .if eax > dEndCol
        .if dBreak != 0
          mov eax, dBreak                               ;After the last blank
          mov edx, dBreakCol
        .elseif edi == dStart
          mov edx, eax                                  ;At least one char
          mov eax, edi
          inc eax
        .else
          mov eax, edi                                  ;No blank => hard break
          mov edx, esi
        .endif
        ret
      .endif
      mov esi, eax
      inc edi
      .if ecx == " " || ecx == TAB
        mov dBreak, edi
        mov dBreakCol, esi
      .endif
    .endw
  .endif
  mov eax, dLength                                      ;The rest fits
  mov edx, esi
  ret
WrapNextRow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  WrapRowCount
; Purpose:    Word wrap: count the screen rows of a line.
; Arguments:  Arg1: -> Line buffer (can be NULL).
;             Arg2: Line length in chars.
;             Arg3: Row width in columns.
;             Arg4: TAB width.
; Return:     eax = Number of rows. An empty line has 1 row.

WrapRowCount proc uses xbx xdi pBuffer:PSTRING, dLength:DWORD, dWidth:DWORD, dTabWidth:DWORD
  ;A line that fits even if it only has TABs needs no scan
  mov eax, dLength
  mov ecx, dTabWidth
  .if ecx == 0
    inc ecx
  .endif
  mul ecx
  .if edx == 0 && eax <= dWidth
    mov eax, 1
    ret
  .endif

  xor ebx, ebx                                          ;ebx = Row count
  xor edi, edi                                          ;edi = Column of the row begin
  xor eax, eax
  .repeat
    invoke WrapNextRow, pBuffer, dLength, eax, edi, dWidth, dTabWidth
    mov edi, edx
    inc ebx
  .until eax >= dLength
  mov eax, ebx
  ret
WrapRowCount endp

; --------------------------------------------------------------------------------------------------
; Procedure:  WrapIndex2Row
; Purpose:    Word wrap: find the screen row of a char index. The index of a row begin belongs to
;             that row. The line end and everything behind it belongs to the last row.
; Arguments:  Arg1: -> Line buffer (can be NULL).
;             Arg2: Line length in chars.
;             Arg3: Char index.
;             Arg4: Row width in columns.
;             Arg5: TAB width.
; Return:     eax = Row (0 = first).
;             edx = Char index of the row begin.
;             ecx = Column of the row begin.

WrapIndex2Row proc uses xbx xdi xsi pBuffer:PSTRING, dLength:DWORD, dCharIndex:DWORD, \
                                    dWidth:DWORD, dTabWidth:DWORD
  xor ebx, ebx                                          ;ebx = Row
  xor edi, edi                                          ;edi = Row begin
  xor esi, esi                                          ;esi = Column of the row begin
  .while TRUE
    invoke WrapNextRow, pBuffer, dLength, edi, esi, dWidth, dTabWidth
    .break .if eax >= dLength || eax > dCharIndex
    mov edi, eax
    mov esi, edx
    inc ebx
  .endw
  mov eax, ebx
  mov edx, edi
  mov ecx, esi
  ret
WrapIndex2Row endp

; --------------------------------------------------------------------------------------------------
; Procedure:  WrapRow2Index
; Purpose:    Word wrap: find the chars of a screen row. A row behind the last one returns the
;             last row.
; Arguments:  Arg1: -> Line buffer (can be NULL).
;             Arg2: Line length in chars.
;             Arg3: Row (0 = first).
;             Arg4: Row width in columns.
;             Arg5: TAB width.
; Return:     eax = Char index of the row begin.
;             edx = Column of the row begin.
;             ecx = Char index of the row end (= begin of the next row or line length).

WrapRow2Index proc uses xbx xdi xsi pBuffer:PSTRING, dLength:DWORD, dRow:DWORD, \
                                    dWidth:DWORD, dTabWidth:DWORD
  mov ebx, dRow                                         ;ebx = Rows to go
  xor edi, edi                                          ;edi = Row begin
  xor esi, esi                                          ;esi = Column of the row begin
  .while TRUE
    invoke WrapNextRow, pBuffer, dLength, edi, esi, dWidth, dTabWidth
    .break .if ebx == 0 || eax >= dLength
    mov edi, eax
    mov esi, edx
    dec ebx
  .endw
  mov ecx, eax
  mov eax, edi
  mov edx, esi
  ret
WrapRow2Index endp

; --------------------------------------------------------------------------------------------------
; Procedure:  WrapRowColumn
; Purpose:    Word wrap: convert a column of a screen row into the column of the line. A position
;             right of a row that continues is moved to the last char of this row, since the index of
;             the row end belongs to the next row.
; Arguments:  Arg1: -> Line buffer (can be NULL).
;             Arg2: Line length in chars.
;             Arg3: Row (0 = first).
;             Arg4: Column of the row, < 0 counts as 0.
;             Arg5: Row width in columns.
;             Arg6: TAB width.
; Return:     eax = Column of the line.

WrapRowColumn proc uses xbx xdi pBuffer:PSTRING, dLength:DWORD, dRow:DWORD, sdColumn:SDWORD, \
                                dWidth:DWORD, dTabWidth:DWORD
  invoke WrapRow2Index, pBuffer, dLength, dRow, dWidth, dTabWidth
  mov edi, edx
  .if sdColumn > 0
    add edi, sdColumn                                   ;edi = Column of the line
  .endif
  .if ecx < dLength
    mov ebx, ecx
    dec ebx                                             ;Last char of this row
    invoke TextIndex2Col, pBuffer, dLength, ebx, dTabWidth
    .if edi > eax
      mov edi, eax
    .endif
  .endif
  mov eax, edi
  ret
WrapRowColumn endp

; --------------------------------------------------------------------------------------------------
; Procedure:  WrapHomeEnd
; Purpose:    Word wrap: target of <HOME> and <END> inside a screen row. <HOME> goes to the row begin,
;             <END> to the last char of a row that continues. If the caret is already there, or if it
;             is on the first (last) row, the key acts on the whole line.
; Arguments:  Arg1: -> Line buffer (can be NULL).
;             Arg2: Line length in chars.
;             Arg3: Char index of the caret.
;             Arg4: FALSE = <HOME>, TRUE = <END>.
;             Arg5: Row width in columns.
;             Arg6: TAB width.
; Return:     eax = New char index or -1 if the key acts on the whole line.

WrapHomeEnd proc uses xbx xdi pBuffer:PSTRING, dLength:DWORD, dCharIndex:DWORD, dEnd:DWORD, \
                              dWidth:DWORD, dTabWidth:DWORD
  invoke WrapIndex2Row, pBuffer, dLength, dCharIndex, dWidth, dTabWidth
  mov ebx, edx                                          ;ebx = Row begin
  .if dEnd == FALSE
    .if eax == 0
      mov ebx, -1                                       ;First row
    .endif
  .else
    mov edi, ecx                                        ;edi = Column of the row begin
    invoke WrapNextRow, pBuffer, dLength, ebx, edi, dWidth, dTabWidth
    mov ebx, eax
    .if eax >= dLength
      mov ebx, -1                                       ;Last row
    .else
      dec ebx                                           ;Last char of this row
    .endif
  .endif
  .if ebx == dCharIndex
    mov ebx, -1
  .endif
  mov eax, ebx
  ret
WrapHomeEnd endp

DTT_OPAQUE          equ   BIT00                       ;DrawTabbedText fills the background
DTT_DX_MAX          equ   256                         ;Chars drawn per ExtTextOut call (lpDx array)

; --------------------------------------------------------------------------------------------------
; Procedure:  DrawTabbedText
; Purpose:    Draw a text run of a line. TABs advance to the next TAB stop, counted from the line
;             begin. DT_EXPANDTABS can not be used, since it counts from the begin of each run.
; Arguments:  Arg1: Device context.
;             Arg2: -> Text.
;             Arg3: Char count.
;             Arg4: -> RECT. left = x of the first char, top and bottom are used.
;             Arg5: Column of the first char.
;             Arg6: TAB width.
;             Arg7: Char width in pixels (monospaced font).
;             Arg8: DTT_xxx flags.
;                   DTT_OPAQUE: fill the whole RECT (runs and TAB gaps) with the DC background color
;                   (SetBkColor). Otherwise the caller must fill the background.
; Return:     Nothing.
; Note:       ExtTextOut is used instead of DrawText, which formats each run. The text is vertically
;             centered (as DT_VCENTER).
;             Each char is placed in its own cell (lpDx = char width): a font without a bold face
;             (e.g. Lucida Console) is made bold by Windows with wider chars, which would otherwise
;             push the end of the run out of its RECT (clipped).

DrawTabbedText proc uses xbx xdi xsi hDC:HDC, pText:PSTRING, dCount:DWORD, pRect:PRECT, \
                    dStartCol:DWORD, dTabWidth:DWORD, dCharWidth:DWORD, dFormat:DWORD
  local TxtRect:RECT, dCol:DWORD, TM:TEXTMETRIC, sdTextY:SDWORD, dRunLen:DWORD, pRun:PSTRING
  local dOptions:DWORD, dDx[DTT_DX_MAX]:DWORD, ChunkRect:RECT, dChunk:DWORD, dDone:DWORD

  ;ETO_OPAQUE fills the RECT with the background color in the same call as the text
  mov dOptions, ETO_CLIPPED
  .ifBitSet dFormat, DTT_OPAQUE
    BitSet dOptions, ETO_OPAQUE
  .endif

  .if dTabWidth == 0
    mov dTabWidth, 1
  .endif
  mov xcx, pRect
  m2m TxtRect.left, [xcx].RECT.left, eax
  m2m TxtRect.top, [xcx].RECT.top, eax
  m2m TxtRect.bottom, [xcx].RECT.bottom, eax

  ;Fixed char advance for ExtTextOut
  mov eax, dCharWidth
  xor ecx, ecx
  .while ecx < DTT_DX_MAX
    mov dDx[sizeof(DWORD)*xcx], eax
    inc ecx
  .endw

  ;Vertically centered text (as DT_VCENTER) using the font selected into the DC
  invoke GetTextMetrics, hDC, addr TM
  mov eax, TxtRect.bottom
  sub eax, TxtRect.top
  sub eax, TM.tmHeight
  sar eax, 1
  add eax, TxtRect.top
  mov sdTextY, eax

  m2m dCol, dStartCol, eax
  mov xsi, pText
  mov ebx, dCount
  .while ebx != 0
    movzx eax, CHR ptr [xsi]
    .break .if eax == 0
    .if eax == TAB
      ;Advance to the next TAB stop
      mov eax, dCol
      xor edx, edx
      div dTabWidth
      mov eax, dTabWidth
      sub eax, edx                                      ;eax = Width of this TAB in columns
      add dCol, eax
      mul dCharWidth
      add eax, TxtRect.left
      mov TxtRect.right, eax
      .ifBitSet dFormat, DTT_OPAQUE
        mov pRun, xsi
        invoke ExtTextOut, hDC, 0, 0, ETO_OPAQUE, addr TxtRect, NULL, 0, NULL   ;Fill the TAB gap
        mov xsi, pRun
      .endif
      m2m TxtRect.left, TxtRect.right, eax
      add xsi, sizeof(CHR)
      dec ebx
    .else
      ;Run of chars up to the next TAB
      xor edi, edi
      .repeat
        inc edi
        .break .if edi >= ebx
        movzx eax, CHR ptr [xsi + sizeof(CHR)*xdi]
      .until eax == TAB || eax == 0
      add dCol, edi
      mov eax, edi
      mul dCharWidth
      add eax, TxtRect.left
      mov TxtRect.right, eax
      mov dRunLen, edi
      mov pRun, xsi
      ;In chunks of DTT_DX_MAX chars, each char in its cell
      m2m ChunkRect.top, TxtRect.top, eax
      m2m ChunkRect.bottom, TxtRect.bottom, eax
      m2m ChunkRect.left, TxtRect.left, eax
      mov dDone, 0
      .while TRUE
        mov eax, dRunLen
        sub eax, dDone
        .break .if eax == 0
        .if eax > DTT_DX_MAX
          mov eax, DTT_DX_MAX
        .endif
        mov dChunk, eax
        mul dCharWidth
        add eax, ChunkRect.left
        mov ChunkRect.right, eax
        mov eax, dDone
        mov xcx, pRun
        lea xcx, [xcx + sizeof(CHR)*xax]
        mov pText, xcx                                  ;pText is not needed any more
        invoke ExtTextOut, hDC, ChunkRect.left, sdTextY, dOptions, addr ChunkRect, pText, dChunk, addr dDx
        m2m ChunkRect.left, ChunkRect.right, eax
        mov eax, dChunk
        add dDone, eax
      .endw
      mov edi, dRunLen
      mov xsi, pRun
      m2m TxtRect.left, TxtRect.right, eax
      lea xsi, [xsi + sizeof(CHR)*xdi]
      sub ebx, edi
    .endif
  .endw

  ;Fill the rest of the RECT, e.g. if a ZTC ended the text before dCount chars
  .ifBitSet dFormat, DTT_OPAQUE
    mov xcx, pRect
    mov eax, [xcx].RECT.right
    .if SDWORD ptr eax > SDWORD ptr TxtRect.left
      mov TxtRect.right, eax
      invoke ExtTextOut, hDC, 0, 0, ETO_OPAQUE, addr TxtRect, NULL, 0, NULL
    .endif
  .endif
  ret
DrawTabbedText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AdePathRemoveFileSpec
; Purpose:    Remove the last element of a path (like PathRemoveFileSpec, without the MAX_PATH
;             limit). The root separator is kept ("C:\", "\").
; Arguments:  Arg1: -> Path.
; Return:     Nothing.

AdePathRemoveFileSpec proc pPath:PSTRING
  mov xax, pPath
  mov xcx, xax
  xor edx, edx                                          ;xdx -> Last separator or NULL
  .while CHR ptr [xcx] != 0
    .if CHR ptr [xcx] == "\" || CHR ptr [xcx] == "/"
      mov xdx, xcx
    .endif
    add xcx, sizeof(CHR)
  .endw
  .if xdx == NULL
    mov CHR ptr [xax], 0                                ;Only a name
  .elseif xdx == xax
    mov CHR ptr [xdx + sizeof(CHR)], 0                  ;"\name" => "\"
  .else
    lea xcx, [xax + 2*sizeof(CHR)]
    .if xdx == xcx && CHR ptr [xax + sizeof(CHR)] == ":"
      mov CHR ptr [xdx + sizeof(CHR)], 0                ;"C:\name" => "C:\"
    .else
      mov CHR ptr [xdx], 0
    .endif
  .endif
  ret
AdePathRemoveFileSpec endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AdePathCombine
; Purpose:    Combine a directory and a relative path and normalize the result (like PathCombine,
;             without the MAX_PATH limit). An absolute second path is only normalized.
; Arguments:  Arg1: -> Destination buffer (ADE_PATH_CHARS characters).
;             Arg2: -> Directory.
;             Arg3: -> Relative or absolute path.
; Return:     xax -> Destination or NULL if the result does not fit (the destination is empty).

AdePathCombine proc uses xbx xdi pDest:PSTRING, pDir:PSTRING, pRel:PSTRING
  local pTemp:PSTRING, pTail:PSTRING, dDirLen:DWORD

  invoke PathIsRelative, pRel
  .if eax == FALSE
    invoke GetFullPathName, pRel, ADE_PATH_CHARS, pDest, NULL
  .else
    invoke StrLength, pDir
    mov dDirLen, eax
    mov ebx, eax
    invoke StrLength, pRel
    add eax, ebx
    add eax, 2                                          ;Separator + ZTC
    invoke StrAlloc, eax
    .if xax == NULL
      xor eax, eax
    .else
      mov pTemp, xax
      mov xdi, xax
      invoke StrCopy, xdi, pDir
      mov ebx, dDirLen
      .if ebx != 0
        movzx eax, CHR ptr [xdi + sizeof(CHR)*xbx - sizeof(CHR)]
        .if eax != "\" && eax != "/"
          mov CHR ptr [xdi + sizeof(CHR)*xbx], "\"
          inc ebx
        .endif
      .endif
      lea xax, [xdi + sizeof(CHR)*xbx]
      mov pTail, xax
      invoke StrCopy, pTail, pRel
      invoke GetFullPathName, pTemp, ADE_PATH_CHARS, pDest, NULL  ;Resolves ".\" and "..\"
      mov ebx, eax
      invoke StrDispose, pTemp
      mov eax, ebx
    .endif
  .endif
  .if eax == 0 || eax >= ADE_PATH_CHARS
    mov xcx, pDest
    mov CHR ptr [xcx], 0
    xor eax, eax
  .else
    mov xax, pDest
  .endif
  ret
AdePathCombine endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AdePathRelative
; Purpose:    PathRelativePathTo with a length check: the API is limited to MAX_PATH.
; Arguments:  Same as PathRelativePathTo (destination: MAX_PATH characters).
; Return:     eax = TRUE if succeeded, FALSE if a path is too long or no relative path exists.

AdePathRelative proc pDest:PSTRING, pFrom:PSTRING, dAttrFrom:DWORD, pTo:PSTRING, dAttrTo:DWORD
  invoke StrLength, pFrom
  .if eax >= MAX_PATH
    xor eax, eax
    ret
  .endif
  invoke StrLength, pTo
  .if eax >= MAX_PATH
    xor eax, eax
    ret
  .endif
  invoke PathRelativePathTo, pDest, pFrom, dAttrFrom, pTo, dAttrTo
  ret
AdePathRelative endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DrawRingDot
; Purpose:    Draw a filled circle with a 1 pixel ring, antialiased: the coverage of each pixel is
;             computed from 4x4 samples (outer and inner circle) into a premultiplied 32 bit
;             bitmap that is blended onto the DC (AlphaBlend).
;             Change state: Solution Manager dots.
; Arguments:  Arg1: Target DC.
;             Arg2: Left edge.
;             Arg3: Top edge.
;             Arg4: Size of the square bitmap [px]. The ring is 1/4 pixel inside its border.
;             Arg5: Fill color.
;             Arg6: Ring color.
; Return:     Nothing.

DRD_SIZE_MAX        equ   32

DrawRingDot proc uses xbx xdi xsi hDC:HDC, sdLeft:SDWORD, sdTop:SDWORD, dSize:DWORD, \
                                  dFill:DWORD, dRing:DWORD
  local BmpInfo:BITMAPINFO, pBits:POINTER, hMemDC:HDC, hBmp:HBITMAP, hPrvBmp:HBITMAP
  local Blend:BLENDFUNCTION, dPosX:DWORD, dPosY:DWORD, dSubX:DWORD, dSubY:DWORD
  local dOut:DWORD, dIn:DWORD, dDy2:DWORD, dCenter:DWORD, dRo2:DWORD, dRi2:DWORD
  local dFillR:DWORD, dFillG:DWORD, dFillB:DWORD, dRingR:DWORD, dRingG:DWORD, dRingB:DWORD

  .if dSize < 4 || dSize > DRD_SIZE_MAX
    ret
  .endif
  ;Geometry [1/8 px]: center, outer radius (size/2 - 1/4) and inner radius (1 px less)
  mov eax, dSize
  shl eax, 2
  mov dCenter, eax
  sub eax, 2
  mov ecx, eax
  imul ecx, ecx
  mov dRo2, ecx
  sub eax, 8
  imul eax, eax
  mov dRi2, eax
  ;Color components
  mov eax, dFill
  movzx ecx, al
  mov dFillR, ecx
  movzx ecx, ah
  mov dFillG, ecx
  shr eax, 16
  movzx ecx, al
  mov dFillB, ecx
  mov eax, dRing
  movzx ecx, al
  mov dRingR, ecx
  movzx ecx, ah
  mov dRingG, ecx
  shr eax, 16
  movzx ecx, al
  mov dRingB, ecx

  invoke MemZero, addr BmpInfo, sizeof(BITMAPINFO)
  mov BmpInfo.bmiHeader.biSize, sizeof(BITMAPINFOHEADER)
  m2m BmpInfo.bmiHeader.biWidth, dSize, eax
  mov eax, dSize
  neg eax
  mov BmpInfo.bmiHeader.biHeight, eax                   ;Top-down
  mov BmpInfo.bmiHeader.biPlanes, 1
  mov BmpInfo.bmiHeader.biBitCount, 32
  mov BmpInfo.bmiHeader.biCompression, BI_RGB
  mov pBits, NULL
  invoke CreateDIBSection, hDC, addr BmpInfo, DIB_RGB_COLORS, addr pBits, NULL, 0
  .if xax == 0
    ret
  .endif
  mov hBmp, xax
  .if pBits == NULL
    invoke DeleteObject, hBmp
    ret
  .endif
  invoke CreateCompatibleDC, hDC
  .if xax == 0
    invoke DeleteObject, hBmp
    ret
  .endif
  mov hMemDC, xax
  invoke SelectObject, hMemDC, hBmp
  mov hPrvBmp, xax

  mov xdi, pBits
  mov dPosY, 0
  .while TRUE
    mov eax, dPosY
    .break .if eax >= dSize
    mov dPosX, 0
    .while TRUE
      mov eax, dPosX
      .break .if eax >= dSize
      mov dOut, 0
      mov dIn, 0
      mov dSubY, 0
      .while dSubY < 4
        mov eax, dPosY                                  ;dy = 8*y + 2*sub + 1 - center
        shl eax, 3
        mov ecx, dSubY
        shl ecx, 1
        add eax, ecx
        inc eax
        sub eax, dCenter
        imul eax, eax
        mov dDy2, eax
        mov dSubX, 0
        .while dSubX < 4
          mov eax, dPosX                                ;dx = 8*x + 2*sub + 1 - center
          shl eax, 3
          mov ecx, dSubX
          shl ecx, 1
          add eax, ecx
          inc eax
          sub eax, dCenter
          imul eax, eax
          add eax, dDy2
          .if eax <= dRo2
            inc dOut
            .if eax <= dRi2
              inc dIn
            .endif
          .endif
          inc dSubX
        .endw
        inc dSubY
      .endw
      ;Premultiplied BGRA: (ring samples * ring color + inner samples * fill color) / 16
      mov ebx, dOut
      sub ebx, dIn                                      ;ebx = ring samples
      mov eax, dRingR
      imul eax, ebx
      mov ecx, dFillR
      imul ecx, dIn
      add eax, ecx
      shr eax, 4
      shl eax, 16
      mov esi, eax
      mov eax, dRingG
      imul eax, ebx
      mov ecx, dFillG
      imul ecx, dIn
      add eax, ecx
      shr eax, 4
      shl eax, 8
      or esi, eax
      mov eax, dRingB
      imul eax, ebx
      mov ecx, dFillB
      imul ecx, dIn
      add eax, ecx
      shr eax, 4
      or esi, eax
      mov eax, dOut                                     ;Alpha
      imul eax, 255
      shr eax, 4
      shl eax, 24
      or esi, eax
      mov [xdi], esi
      add xdi, 4
      inc dPosX
    .endw
    inc dPosY
  .endw

  mov Blend.BlendOp, AC_SRC_OVER
  mov Blend.BlendFlags, 0
  mov Blend.SourceConstantAlpha, 255
  mov Blend.AlphaFormat, AC_SRC_ALPHA
  invoke AlphaBlend, hDC, sdLeft, sdTop, dSize, dSize, hMemDC, 0, 0, dSize, dSize, Blend
  invoke SelectObject, hMemDC, hPrvBmp
  invoke DeleteDC, hMemDC
  invoke DeleteObject, hBmp
  ret
DrawRingDot endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AdeContrastText
; Purpose:    Text color that is readable on a background color: black or white, whichever gives the
;             higher contrast ratio (WCAG). Relative luminance L = 0.2126 R + 0.7152 G + 0.0722 B
;             of the linear components (sRGB gamma approximated by c^2); black wins if L > 0.179.
;             Example: bright green => black, dark red => white.
; Arguments:  Arg1: Background COLORREF.
; Return:     eax = Black or white COLORREF.

AdeContrastText proc dBackColor:DWORD
  mov ecx, dBackColor
  movzx eax, cl                                         ;R
  imul eax, eax
  imul eax, 2126
  movzx edx, ch                                         ;G
  imul edx, edx
  imul edx, 7152
  add eax, edx
  shr ecx, 16
  movzx edx, cl                                         ;B
  imul edx, edx
  imul edx, 722
  add eax, edx                                          ;L * 255^2 * 10000 (max. 650,250,000)
  .if eax > 116394750                                   ;0.179 * 255^2 * 10000
    xor eax, eax                                        ;Black
  .else
    mov eax, 00FFFFFFh                                  ;White
  .endif
  ret
AdeContrastText endp
