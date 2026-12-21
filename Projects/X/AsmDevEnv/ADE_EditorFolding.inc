; ==================================================================================================
; Title:      ADE_EditorFolding.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment.
;             Code folding: rule parsing, block detection and collapsing/expanding.
; ==================================================================================================
;
; Folding rules are read from the "[xxx Folding Rules]" section of the configuration file:
;   CFRn = start sequences, end sequences, in-between sequences, flags
;
; Sequence format: [{C}|{X}|{?}] Keyword, several alternatives separated by "|".
;   {C} = The word before the keyword is copied (e.g. the name of a proc).
;   {X} = The word before the keyword is required but ignored.
;   {?} = The word before the keyword must match the copied word of the start sequence.
;   A sequence matches if it is found at the beginning of a line (leading blanks are skipped).
;   If the keyword ends with a word character, the next character in the line must not be one.
;
; Flags (FRF_xxx):
;    2 = The end line remains visible when the block is collapsed.
;    4 = The block can not be nested in a block of the same rule (e.g. proc, Method, Object).
;        A new start closes an unterminated block of the same rule.
;    8 = No nested blocks are detected inside the block (e.g. macro body).
;   16 = Open ended section. It lasts until the next section or the end of the text.
;   32 = MASM COMMENT block. It ends at the line that contains the delimiter character.
;   64 = Split at the in-between sequences. An in-between line (e.g. .elseif, .else) ends the
;        current segment and starts a new one: each segment is folded on its own and the
;        in-between lines stay visible. With flag 2, the end line (.endif) stays visible too.
;
; Line state (EditorLine.dFlags, see ADE_EditorLine.inc):
;   ELF_FOLD_HEAD_EXPAND    Head line of an expanded block.
;   ELF_FOLD_HEAD_COLLAPSE  Head line of a collapsed block.
;   ELF_FOLD_LINE           Line inside a block (scope line from the top to the middle).
;   ELF_FOLD_DOWN           The scope line continues to the next line.
;   ELF_FOLD_END            Last line of a block (horizontal tick).
;   ELF_FOLD_SHOW_END       Head line: the end line stays visible when collapsed.
;   EditorLine.dFoldEnd     Head line: index of the last line hidden when collapsed, otherwise -1.
;
; The fold information is rebuilt lazily (Editor.FoldingUpdate) before painting, whenever the text
; has changed (Editor.dFoldsDirty is set by Editor.SetDirty).
; The same pass stores the multiline comment state at the begin of each line (EditorLine.dCommentIn),
; so EditorView.DrawEditorLines can start drawing at any line without scanning the lines above.


FRF_SHOW_END        equ   BIT01                         ;2
FRF_NO_SELF_NEST    equ   BIT02                         ;4
FRF_NO_NESTING      equ   BIT03                         ;8
FRF_SECTION         equ   BIT04                         ;16
FRF_COMMENT         equ   BIT05                         ;32
FRF_SPLIT           equ   BIT06                         ;64

FOLD_NAME_MAX       equ   32                            ;Max. chars of a copied name incl. ZTC
FOLD_STACK_MAX      equ   32                            ;Max. nesting depth

FOLD_OPEN struc
  pRule             PFOLDING_RULE   ?
  dHead             DWORD           ?
  cName             CHR             FOLD_NAME_MAX dup(?)
FOLD_OPEN ends
PFOLD_OPEN typedef ptr FOLD_OPEN

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  FoldTrim
; Purpose:    Remove leading and trailing blanks of a string (in place).
; Arguments:  Arg1: -> String.
; Return:     xax -> Trimmed string or NULL if empty.

FoldTrim proc uses xsi pString:PSTRING
  mov xsi, pString
  .while CHR ptr [xsi] == ' ' || CHR ptr [xsi] == 9
    add xsi, sizeof(CHR)
  .endw
  .if CHR ptr [xsi] == 0
    xor eax, eax
    ret
  .endif
  mov xax, xsi
  ;Find the end
  .while CHR ptr [xax] != 0
    add xax, sizeof(CHR)
  .endw
  ;Remove trailing blanks
  .while xax > xsi
    sub xax, sizeof(CHR)
    .if CHR ptr [xax] != ' ' && CHR ptr [xax] != 9
      add xax, sizeof(CHR)
      .break
    .endif
  .endw
  mov CHR ptr [xax], 0
  mov xax, xsi
  ret
FoldTrim endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FoldRuleNew
; Purpose:    Create a FOLDING_RULE from a configuration string.
; Arguments:  Arg1: -> Rule definition "start,end,between,flags".
; Return:     xax -> FOLDING_RULE or NULL if failed.
; Note:       The FOLDING_RULE and its strings are a single memory block (freed with MemFree).

FoldRuleNew proc uses xbx xdi xsi pDef:PSTRING
  local dLength:DWORD, dField:DWORD, dChar:DWORD, pFlagStr:PSTRING

  invoke StrLength, pDef
  mov dLength, eax
  lea eax, [sizeof(CHR)*eax + sizeof(CHR) + sizeof(FOLDING_RULE)]
  MemAlloc eax
  .if xax == NULL
    ret
  .endif
  mov xbx, xax                                          ;xbx -> FOLDING_RULE
  mov [xbx].FOLDING_RULE.pStart, NULL
  mov [xbx].FOLDING_RULE.pEnd, NULL
  mov [xbx].FOLDING_RULE.pBetween, NULL
  mov [xbx].FOLDING_RULE.dFlags, 0
  lea xdi, [xbx + sizeof(FOLDING_RULE)]                 ;xdi -> Field begin
  invoke StrCCopy, xdi, pDef, dLength

  ;Split the comma separated fields
  m2z pFlagStr
  mov dField, 0
  mov xsi, xdi
  .while TRUE
    movzx eax, CHR ptr [xsi]
    mov dChar, eax
    .if eax == ',' || eax == 0
      mov CHR ptr [xsi], 0                              ;Terminate the field
      invoke FoldTrim, xdi
      mov ecx, dField
      .if ecx == 0
        mov [xbx].FOLDING_RULE.pStart, xax
      .elseif ecx == 1
        mov [xbx].FOLDING_RULE.pEnd, xax
      .elseif ecx == 2
        mov [xbx].FOLDING_RULE.pBetween, xax
      .elseif ecx == 3
        mov pFlagStr, xax
      .endif
      inc dField
      .break .if dChar == 0
      lea xdi, [xsi + sizeof(CHR)]                      ;Next field begin
    .endif
    add xsi, sizeof(CHR)
  .endw

  ;Decode the flags (decimal, trailing garbage is ignored)
  xor eax, eax
  mov xsi, pFlagStr
  .if xsi != NULL
    .while TRUE
      movzx ecx, CHR ptr [xsi]
      .break .if ecx < '0' || ecx > '9'
      imul eax, eax, 10
      sub ecx, '0'
      add eax, ecx
      add xsi, sizeof(CHR)
    .endw
  .endif
  mov [xbx].FOLDING_RULE.dFlags, eax

  ;A rule needs a start sequence
  .if [xbx].FOLDING_RULE.pStart == NULL
    MemFree xbx
    xor eax, eax
    ret
  .endif
  mov xax, xbx
  ret
FoldRuleNew endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FoldMatchSeq
; Purpose:    Check if a single sequence matches the beginning of a line.
; Arguments:  Arg1: -> Line text (ZTC).
;             Arg2: Placeholder kind: 0, 'C', 'X' or '?'.
;             Arg3: -> Keyword (not ZTC).
;             Arg4: Keyword length in chars.
;             Arg5: -> Name buffer (FOLD_NAME_MAX chars). {C} writes it, {?} compares against it.
; Return:     eax = TRUE if the sequence matches, otherwise FALSE.

FoldMatchSeq proc uses xbx xdi xsi pText:PSTRING, dKind:DWORD, pKey:PSTRING, dKeyLen:DWORD, \
                                   pName:PSTRING
  mov xsi, pText
  .if xsi == NULL
    jmp @@Fail
  .endif
  ;Skip leading blanks
  .while CHR ptr [xsi] == ' ' || CHR ptr [xsi] == 9
    add xsi, sizeof(CHR)
  .endw

  .if dKind != 0
    ;Get the word before the keyword
    mov xdi, xsi                                        ;xdi -> Word begin
    .while TRUE
      movzx eax, CHR ptr [xsi]
      .break .if eax == 0
      GetCharType eax, ecx
      .break .if !(ecx & CHR_WORD)
      add xsi, sizeof(CHR)
    .endw
    mov xbx, xsi
    sub xbx, xdi
  if sizeof(CHR) eq 2
    shr ebx, 1
  endif
    test ebx, ebx                                       ;ebx = Word length
    jz @@Fail

    mov eax, dKind
    .if eax == 'C'
      .if ebx > FOLD_NAME_MAX - 1
        mov ebx, FOLD_NAME_MAX - 1
      .endif
      invoke StrCCopy, pName, xdi, ebx
    .elseif eax == '?'
      invoke StrLength, pName
      cmp eax, ebx
      jne @@Fail
      invoke StrCIComp, xdi, pName, ebx
      test eax, eax
      jnz @@Fail
    .endif

    ;At least one blank between the word and the keyword
    movzx eax, CHR ptr [xsi]
    .if eax != ' ' && eax != 9
      jmp @@Fail
    .endif
    .while CHR ptr [xsi] == ' ' || CHR ptr [xsi] == 9
      add xsi, sizeof(CHR)
    .endw
  .endif

  ;Compare the keyword
  invoke StrCIComp, xsi, pKey, dKeyLen
  test eax, eax
  jnz @@Fail

  ;Word boundary: if the keyword ends with a word char, the next char must not be one
  mov ecx, dKeyLen
  mov xdx, pKey
  movzx eax, CHR ptr [xdx + sizeof(CHR)*xcx - sizeof(CHR)]
  GetCharType eax, edx
  .if edx & CHR_WORD
    mov ecx, dKeyLen
    movzx eax, CHR ptr [xsi + sizeof(CHR)*xcx]
    .if eax != 0
      GetCharType eax, edx
      .if edx & CHR_WORD
        jmp @@Fail
      .endif
    .endif
  .endif
  mov eax, TRUE
  ret

@@Fail:
  xor eax, eax
  ret
FoldMatchSeq endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FoldMatchSeqList
; Purpose:    Check if one of the "|" separated sequences matches the beginning of a line.
; Arguments:  Arg1: -> Line text (ZTC).
;             Arg2: -> Sequence list (ZTC) or NULL.
;             Arg3: -> Name buffer (FOLD_NAME_MAX chars).
; Return:     eax = TRUE if a sequence matches, otherwise FALSE.

FoldMatchSeqList proc uses xsi pText:PSTRING, pList:PSTRING, pName:PSTRING
  local dKind:DWORD, pKey:PSTRING, dKeyLen:DWORD

  mov xsi, pList
  .if xsi == NULL
    xor eax, eax
    ret
  .endif

  .while TRUE
    ;Skip blanks before the sequence
    .while CHR ptr [xsi] == ' ' || CHR ptr [xsi] == 9
      add xsi, sizeof(CHR)
    .endw
    .break .if CHR ptr [xsi] == 0                       ;No more sequences

    ;Placeholder?
    mov dKind, 0
    .if CHR ptr [xsi] == '{' && CHR ptr [xsi + sizeof(CHR)] != 0 && \
        CHR ptr [xsi + 2*sizeof(CHR)] == '}'
      movzx eax, CHR ptr [xsi + sizeof(CHR)]
      .if eax == 'c'
        mov eax, 'C'
      .elseif eax == 'x'
        mov eax, 'X'
      .endif
      mov dKind, eax
      add xsi, 3*sizeof(CHR)
      .while CHR ptr [xsi] == ' ' || CHR ptr [xsi] == 9
        add xsi, sizeof(CHR)
      .endw
    .endif

    ;Keyword up to a blank, "|" or the ZTC
    mov pKey, xsi
    .while CHR ptr [xsi] != 0 && CHR ptr [xsi] != '|' && CHR ptr [xsi] != ' ' && CHR ptr [xsi] != 9
      add xsi, sizeof(CHR)
    .endw
    mov xax, xsi
    sub xax, pKey
  if sizeof(CHR) eq 2
    shr eax, 1
  endif
    mov dKeyLen, eax

    ;Move to the next sequence
    .while CHR ptr [xsi] != 0 && CHR ptr [xsi] != '|'
      add xsi, sizeof(CHR)
    .endw
    .if CHR ptr [xsi] == '|'
      add xsi, sizeof(CHR)
    .endif

    .if dKeyLen != 0
      invoke FoldMatchSeq, pText, dKind, pKey, dKeyLen, pName
      .if eax != FALSE
        ret                                             ;eax = TRUE
      .endif
    .endif
  .endw
  xor eax, eax
  ret
FoldMatchSeqList endp

; --------------------------------------------------------------------------------------------------
; Method:     Editor.FoldMark
; Purpose:    Store a detected block in the EditorLines.
; Arguments:  Arg1: Head line index.
;             Arg2: End line index.
;             Arg3: Rule flags (FRF_xxx).
; Return:     Nothing.

Method Editor.FoldMark, uses xbx xsi, dHead:DWORD, dEnd:DWORD, dRuleFlags:DWORD
  local dHideEnd:DWORD

  SetObject xsi
  mov eax, dEnd
  .if eax >= [xsi].Lines.dCount
    ExitMethod
  .endif
  .ifBitSet dRuleFlags, FRF_SHOW_END
    dec eax                                             ;The end line stays visible
  .endif
  mov ecx, dHead
  .if SDWORD ptr eax <= SDWORD ptr ecx
    ExitMethod                                          ;Nothing to hide => no fold
  .endif
  mov dHideEnd, eax

  ;Head line
  OCall [xsi].Lines::Collection.ItemAt, dHead
  .if xax != NULL
    m2m [xax].$Obj(EditorLine).dFoldEnd, dHideEnd, ecx
    .ifBitClr [xax].$Obj(EditorLine).dFlags, ELF_FOLD_HEAD_COLLAPSE
      BitSet [xax].$Obj(EditorLine).dFlags, ELF_FOLD_HEAD_EXPAND
    .endif
    .ifBitSet dRuleFlags, FRF_SHOW_END
      BitSet [xax].$Obj(EditorLine).dFlags, ELF_FOLD_SHOW_END
    .endif
  .endif

  ;Scope lines
  mov ebx, dHead
  .while TRUE
    inc ebx
    .break .if ebx > dEnd
    OCall [xsi].Lines::Collection.ItemAt, ebx
    .break .if xax == NULL
    BitSet [xax].$Obj(EditorLine).dFlags, ELF_FOLD_LINE
    .if ebx < dEnd
      BitSet [xax].$Obj(EditorLine).dFlags, ELF_FOLD_DOWN
    .else
      BitSet [xax].$Obj(EditorLine).dFlags, ELF_FOLD_END
    .endif
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.FoldingUpdate
; Purpose:    Detect all foldable blocks using the folding rules, if the text has changed.
; Arguments:  None.
; Return:     Nothing.

;Get the address of a FOLD_OPEN stack entry (uses eax)
GetFoldItem macro Reg:req, Index:req
  mov eax, Index
  imul eax, eax, sizeof(FOLD_OPEN)
  lea Reg, Stack
  add Reg, xax
endm

Method Editor.FoldingUpdate, uses xbx xdi xsi
  local dLine:DWORD, dCount:DWORD, dTop:DWORD, dK:DWORD
  local dMLC:DWORD, dMLCNext:DWORD, dNoNesting:DWORD
  local pRules:POINTER, pRule:PFOLDING_RULE, pCommentRule:PFOLDING_RULE
  local pText:PSTRING, pSeq:PSTRING, pName:PSTRING
  local dHead:DWORD, dEnd:DWORD, dRuleFlags:DWORD
  local cTmpName[FOLD_NAME_MAX]:CHR
  local Stack[FOLD_STACK_MAX]:FOLD_OPEN

  SetObject xsi
  .if [xsi].dFoldsDirty == FALSE
    ExitMethod
  .endif
  mov [xsi].dFoldsDirty, FALSE

  mov xax, [xsi].pResources
  lea xcx, [xax].$Obj(EditorResources).FoldingRules
  mov pRules, xcx
  mrm dCount, [xsi].Lines.dCount, eax

  ;1. Reset the fold information. The collapsed state is kept and reapplied to the heads.
  ;   The longest line is recomputed too (deleting text never reduced dMaxLineCharCount).
  mov ebx, ELF_FOLD_HEAD_EXPAND or ELF_FOLD_LINE or ELF_FOLD_END or ELF_FOLD_DOWN or ELF_FOLD_SHOW_END
  not ebx
  xor edi, edi                                          ;edi = Longest line (columns)
  mov dLine, 0
  .while TRUE
    mov eax, dLine
    .break .if eax >= dCount
    OCall [xsi].Lines::Collection.ItemAt, eax
    and [xax].$Obj(EditorLine).dFlags, ebx
    mov [xax].$Obj(EditorLine).dFoldEnd, -1
    OCall xax::EditorLine.GetColumnCount                ;Columns (TABs expanded)
    .if edi < eax
      mov edi, eax
    .endif
    inc dLine
  .endw
  mov [xsi].dMaxLineCharCount, edi

  ;2. Find the COMMENT rule (detected using the multiline comment state)
  m2z pCommentRule
  mov dK, 0
  .while TRUE
    mov eax, dK
    mov xcx, pRules
    .break .if eax >= [xcx].$Obj(DataCollection).dCount
    OCall pRules::DataCollection.ItemAt, dK
    .ifBitSet [xax].FOLDING_RULE.dFlags, FRF_COMMENT
      mov pCommentRule, xax
      .break
    .endif
    inc dK
  .endw

  ;3. Detect the blocks
  mov dTop, 0
  mov dMLC, 0
  mov dLine, 0
  .while TRUE
    mov eax, dLine
    .break .if eax >= dCount
    OCall [xsi].Lines::Collection.ItemAt, eax
    mov xbx, xax                                        ;xbx -> EditorLine
    mrm pText, [xbx].$Obj(EditorLine).pBuffer, xcx
    m2m [xbx].$Obj(EditorLine).dCommentIn, dMLC, eax    ;Used by EditorView.DrawEditorLines
    OCall xbx::EditorLine.ScanMultilineComment, dMLC
    mov dMLCNext, eax

    ;--- Multiline comment handling
    .if dMLC != 0
      ;The line starts inside a COMMENT block
      .if dMLCNext == 0 && dTop != 0
        mov ecx, dTop
        dec ecx
        GetFoldItem xdi, ecx
        mov xax, [xdi].FOLD_OPEN.pRule
        .if xax == pCommentRule
          m2m dHead, [xdi].FOLD_OPEN.dHead, ecx
          m2m dRuleFlags, [xax].FOLDING_RULE.dFlags, ecx
          OCall xsi.FoldMark, dHead, dLine, dRuleFlags
          dec dTop
        .endif
      .endif
      jmp @@NextLine
    .endif
    .if dMLCNext != 0
      ;A COMMENT block starts on this line
      .if pCommentRule != NULL && dTop < FOLD_STACK_MAX
        GetFoldItem xdi, dTop
        m2m [xdi].FOLD_OPEN.pRule, pCommentRule, xax
        m2m [xdi].FOLD_OPEN.dHead, dLine, eax
        mov CHR ptr [xdi].FOLD_OPEN.cName, 0
        inc dTop
      .endif
      jmp @@NextLine
    .endif
    .if pText == NULL
      jmp @@NextLine                                    ;Empty line
    .endif

    ;--- End of an open block? Search from the innermost block outwards.
    mrm dK, dTop, eax
    .while dK != 0
      dec dK
      GetFoldItem xdi, dK
      mov xax, [xdi].FOLD_OPEN.pRule
      mov xcx, [xax].FOLDING_RULE.pEnd
      .if xcx != NULL
        mov pSeq, xcx
        lea xdx, [xdi].FOLD_OPEN.cName
        mov pName, xdx
        invoke FoldMatchSeqList, pText, pSeq, pName
        .if eax != FALSE
          GetFoldItem xdi, dK
          mov xax, [xdi].FOLD_OPEN.pRule
          m2m dHead, [xdi].FOLD_OPEN.dHead, ecx
          m2m dRuleFlags, [xax].FOLDING_RULE.dFlags, ecx
          OCall xsi.FoldMark, dHead, dLine, dRuleFlags
          mrm dTop, dK, eax                             ;Discard unterminated inner blocks
          jmp @@NextLine
        .endif
      .endif
      ;The ends of outer blocks are not searched inside a block without nesting
      GetFoldItem xdi, dK
      mov xax, [xdi].FOLD_OPEN.pRule
      .ifBitSet [xax].FOLDING_RULE.dFlags, FRF_NO_NESTING
        .break
      .endif
    .endw

    ;--- In-between line of the innermost block (FRF_SPLIT)? It ends the current segment, which
    ;    keeps the in-between line visible, and starts the next segment of the same block.
    .if dTop != 0
      mov ecx, dTop
      dec ecx
      GetFoldItem xdi, ecx
      mov xax, [xdi].FOLD_OPEN.pRule
      .ifBitSet [xax].FOLDING_RULE.dFlags, FRF_SPLIT
        mov xcx, [xax].FOLDING_RULE.pBetween
        .if xcx != NULL
          mov pSeq, xcx
          lea xdx, [xdi].FOLD_OPEN.cName
          mov pName, xdx
          invoke FoldMatchSeqList, pText, pSeq, pName
          .if eax != FALSE
            mov ecx, dTop
            dec ecx
            GetFoldItem xdi, ecx
            mov xax, [xdi].FOLD_OPEN.pRule
            m2m dHead, [xdi].FOLD_OPEN.dHead, ecx
            mov eax, [xax].FOLDING_RULE.dFlags
            or eax, FRF_SHOW_END                        ;The in-between line stays visible
            mov dRuleFlags, eax
            OCall xsi.FoldMark, dHead, dLine, dRuleFlags
            mov ecx, dTop
            dec ecx
            GetFoldItem xdi, ecx
            m2m [xdi].FOLD_OPEN.dHead, dLine, eax       ;Next segment
            jmp @@NextLine
          .endif
        .endif
      .endif
    .endif

    ;--- Start of a new block? Not inside a block without nesting.
    mov dNoNesting, FALSE
    mov dK, 0
    .while TRUE
      mov eax, dK
      .break .if eax >= dTop
      GetFoldItem xdi, dK
      mov xax, [xdi].FOLD_OPEN.pRule
      .ifBitSet [xax].FOLDING_RULE.dFlags, FRF_NO_NESTING
        mov dNoNesting, TRUE
        .break
      .endif
      inc dK
    .endw
    .if dNoNesting != FALSE
      jmp @@NextLine
    .endif

    mov dK, 0
    .while TRUE
      mov eax, dK
      mov xcx, pRules
      .break .if eax >= [xcx].$Obj(DataCollection).dCount
      OCall pRules::DataCollection.ItemAt, dK
      mov pRule, xax
      .ifBitClr [xax].FOLDING_RULE.dFlags, FRF_COMMENT  ;COMMENT is detected separately
        mrm pSeq, [xax].FOLDING_RULE.pStart, xcx
        lea xdx, cTmpName
        mov pName, xdx
        invoke FoldMatchSeqList, pText, pSeq, pName
        .if eax != FALSE
          mov xax, pRule
          ;A new section ends the previous section on the line before
          .ifBitSet [xax].FOLDING_RULE.dFlags, FRF_SECTION
            mov dK, 0
            .while TRUE
              mov eax, dK
              .break .if eax >= dTop
              GetFoldItem xdi, dK
              mov xax, [xdi].FOLD_OPEN.pRule
              .ifBitSet [xax].FOLDING_RULE.dFlags, FRF_SECTION
                m2m dHead, [xdi].FOLD_OPEN.dHead, ecx
                m2m dRuleFlags, [xax].FOLDING_RULE.dFlags, ecx
                mov eax, dLine
                dec eax
                mov dEnd, eax
                OCall xsi.FoldMark, dHead, dEnd, dRuleFlags
                mrm dTop, dK, eax
                .break
              .endif
              inc dK
            .endw
          .endif
          ;A block of the same rule can not be nested => discard the unterminated one
          mov xax, pRule
          .ifBitSet [xax].FOLDING_RULE.dFlags, FRF_NO_SELF_NEST
            mov dK, 0
            .while TRUE
              mov eax, dK
              .break .if eax >= dTop
              GetFoldItem xdi, dK
              mov xax, [xdi].FOLD_OPEN.pRule
              .if xax == pRule
                mrm dTop, dK, eax
                .break
              .endif
              inc dK
            .endw
          .endif
          ;Open the new block
          .if dTop < FOLD_STACK_MAX
            GetFoldItem xdi, dTop
            m2m [xdi].FOLD_OPEN.pRule, pRule, xax
            m2m [xdi].FOLD_OPEN.dHead, dLine, eax
            lea xax, [xdi].FOLD_OPEN.cName
            mov pName, xax
            invoke StrCCopy, pName, addr cTmpName, FOLD_NAME_MAX - 1
            inc dTop
          .endif
          .break
        .endif
      .endif
      inc dK
    .endw

@@NextLine:
    m2m dMLC, dMLCNext, eax
    inc dLine
  .endw

  ;4. Open sections end with the text, all other unterminated blocks are discarded
  mov dK, 0
  .while TRUE
    mov eax, dK
    .break .if eax >= dTop
    GetFoldItem xdi, dK
    mov xax, [xdi].FOLD_OPEN.pRule
    .ifBitSet [xax].FOLDING_RULE.dFlags, FRF_SECTION
      m2m dHead, [xdi].FOLD_OPEN.dHead, ecx
      m2m dRuleFlags, [xax].FOLDING_RULE.dFlags, ecx
      mov eax, dCount
      dec eax
      mov dEnd, eax
      OCall xsi.FoldMark, dHead, dEnd, dRuleFlags
    .endif
    inc dK
  .endw

  OCall xsi.FoldingApplyHidden
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.FoldingApplyHidden
; Purpose:    Hide the lines of all collapsed blocks and keep the Views consistent.
; Arguments:  None.
; Return:     Nothing.

Method Editor.FoldingApplyHidden, uses xbx xdi xsi
  local dCount:DWORD, dIndex:DWORD, dLineIndex:DWORD

  SetObject xsi
  mrm dCount, [xsi].Lines.dCount, eax

  ;Show all lines; a collapsed state without a block is dropped
  xor ebx, ebx
  .while ebx < dCount
    OCall [xsi].Lines::Collection.ItemAt, ebx
    BitClr [xax].$Obj(EditorLine).dFlags, ELF_HIDDEN
    .if [xax].$Obj(EditorLine).dFoldEnd == -1
      BitClr [xax].$Obj(EditorLine).dFlags, ELF_FOLD_HEAD_COLLAPSE
    .endif
    inc ebx
  .endw

  ;Hide the lines of the collapsed blocks. Nested blocks lie inside => skip them.
  xor ebx, ebx
  .while ebx < dCount
    OCall [xsi].Lines::Collection.ItemAt, ebx
    .ifBitSet [xax].$Obj(EditorLine).dFlags, ELF_FOLD_HEAD_COLLAPSE
      mov edi, [xax].$Obj(EditorLine).dFoldEnd
      mov eax, dCount
      dec eax
      .if edi > eax
        mov edi, eax
      .endif
      .while ebx < edi
        inc ebx
        OCall [xsi].Lines::Collection.ItemAt, ebx
        BitSet [xax].$Obj(EditorLine).dFlags, ELF_HIDDEN
      .endw
    .endif
    inc ebx
  .endw

  mov [xsi].dVisCountsDirty, TRUE                       ;The hidden state has changed

  ;Keep the first visible line and the caret of each View on visible lines
  mov dIndex, 0
  .while TRUE
    mov eax, dIndex
    .break .if eax >= [xsi].Displays.dCount
    OCall [xsi].Displays::Collection.ItemAt, eax
    lea xdi, [xax].$Obj(EditorDisplay).View             ;xdi -> EditorView

    ;First visible line
    mov ebx, [xdi].$Obj(EditorView).FirstVisChar.dLineIndex
    .while ebx != 0 && ebx < dCount
      OCall [xsi].Lines::Collection.ItemAt, ebx
      .ifBitClr [xax].$Obj(EditorLine).dFlags, ELF_HIDDEN
        .break
      .endif
      dec ebx
    .endw
    mov [xdi].$Obj(EditorView).FirstVisChar.dLineIndex, ebx

    ;Caret: move it to the head of the collapsed block
    mov ebx, [xdi].$Obj(EditorView).CaretLocation.dLineIndex
    mov dLineIndex, ebx
    .while ebx != 0 && ebx < dCount
      OCall [xsi].Lines::Collection.ItemAt, ebx
      .ifBitClr [xax].$Obj(EditorLine).dFlags, ELF_HIDDEN
        .break
      .endif
      dec ebx
    .endw
    .if ebx != dLineIndex
      mov [xdi].$Obj(EditorView).CaretLocation.dLineIndex, ebx
      mov [xdi].$Obj(EditorView).dLockedCharIndex, -1
      .ifBitClr [xsi].dFlags, EDF_BLOCK_MODE
        OCall [xsi].Lines::Collection.ItemAt, ebx
        .if xax != NULL
          mov ecx, [xax].$Obj(EditorLine).dLength
          .if [xdi].$Obj(EditorView).CaretLocation.dCharIndex > ecx
            mov [xdi].$Obj(EditorView).CaretLocation.dCharIndex, ecx
          .endif
        .endif
      .endif
    .endif

    ;Recount the visible lines (dVisLineCount & dFirstVisLineCount)
    OCall xdi::EditorView.GetCodeData, [xdi].$Obj(EditorView).FirstVisChar.dLineIndex
    inc dIndex
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.FoldToggle
; Purpose:    Collapse or expand the block starting at a line.
; Arguments:  Arg1: Head line index.
; Return:     eax = TRUE if a block was toggled, otherwise FALSE.

Method Editor.FoldToggle, uses xsi, dLineIndex:DWORD
  SetObject xsi
  OCall xsi.FoldingUpdate                               ;Make sure the fold info is current
  mov edx, dLineIndex
  .if edx < [xsi].Lines.dCount
    OCall [xsi].Lines::Collection.ItemAt, edx
    .if xax != NULL && [xax].$Obj(EditorLine).dFoldEnd != -1
      ;A head has exactly one of both flags set => swap them
      xor [xax].$Obj(EditorLine).dFlags, ELF_FOLD_HEAD_EXPAND or ELF_FOLD_HEAD_COLLAPSE
      OCall xsi.FoldingApplyHidden
      mov eax, TRUE
      ExitMethod
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.FoldAll
; Purpose:    Collapse or expand all blocks.
; Arguments:  Arg1: FOLD_ALL_COLLAPSE, FOLD_ALL_EXPAND or FOLD_ALL_AUTO (collapse all; if no block
;                   is expanded, expand them all).
; Return:     Nothing.

Method Editor.FoldAll, uses xbx xdi xsi, dMode:DWORD
  local dCount:DWORD, dCollapse:DWORD

  SetObject xsi
  OCall xsi.FoldingUpdate                               ;Make sure the fold info is current
  mrm dCount, [xsi].Lines.dCount, eax

  .if dMode == FOLD_ALL_COLLAPSE
    mov dCollapse, TRUE
  .elseif dMode == FOLD_ALL_EXPAND
    mov dCollapse, FALSE
  .else
    ;Is there an expanded block? => collapse all, otherwise expand all
    mov dCollapse, FALSE
    xor ebx, ebx
    .while ebx < dCount
      OCall [xsi].Lines::Collection.ItemAt, ebx
      .if [xax].$Obj(EditorLine).dFoldEnd != -1
        .ifBitSet [xax].$Obj(EditorLine).dFlags, ELF_FOLD_HEAD_EXPAND
          mov dCollapse, TRUE
          .break
        .endif
      .endif
      inc ebx
    .endw
  .endif

  ;Set the state of all heads
  xor ebx, ebx
  .while ebx < dCount
    OCall [xsi].Lines::Collection.ItemAt, ebx
    .if [xax].$Obj(EditorLine).dFoldEnd != -1
      .if dCollapse != FALSE
        BitClr [xax].$Obj(EditorLine).dFlags, ELF_FOLD_HEAD_EXPAND
        BitSet [xax].$Obj(EditorLine).dFlags, ELF_FOLD_HEAD_COLLAPSE
      .else
        BitClr [xax].$Obj(EditorLine).dFlags, ELF_FOLD_HEAD_COLLAPSE
        BitSet [xax].$Obj(EditorLine).dFlags, ELF_FOLD_HEAD_EXPAND
      .endif
    .endif
    inc ebx
  .endw

  OCall xsi.FoldingApplyHidden                          ;Hide/show the lines, fix the Views
  OCall xsi.SelectionResetAll

  ;Update all panes
  mov xdi, [xsi].pFocusedView
  .if xdi != NULL
    OCall xdi::EditorView.CaretSet
  .endif
  .ColForEach [xsi].Displays, ebx
    invoke RedrawWindow, [xax].$Obj(EditorDisplay).hWnd, NULL, 0, \
                         RDW_INVALIDATE or RDW_ALLCHILDREN
  .ColNext
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.FoldToggleTree
; Purpose:    Collapse or expand a block together with all blocks inside it (<CTRL>+Click on the
;             [+]/[-] box). The new state is the opposite of the current state of the head line.
; Arguments:  Arg1: Head line index.
; Return:     eax = TRUE if blocks were changed, otherwise FALSE.

Method Editor.FoldToggleTree, uses xbx xdi xsi, dLineIndex:DWORD
  local dCollapse:DWORD, dLast:DWORD

  SetObject xsi
  OCall xsi.FoldingUpdate                               ;Make sure the fold info is current
  mov edx, dLineIndex
  .if edx >= [xsi].Lines.dCount
    xor eax, eax
    ExitMethod
  .endif
  OCall [xsi].Lines::Collection.ItemAt, dLineIndex
  .if xax == NULL || [xax].$Obj(EditorLine).dFoldEnd == -1
    xor eax, eax                                        ;Not a head line
    ExitMethod
  .endif
  mov dCollapse, TRUE
  .ifBitSet [xax].$Obj(EditorLine).dFlags, ELF_FOLD_HEAD_COLLAPSE
    mov dCollapse, FALSE                                ;Collapsed => expand all
  .endif
  m2m dLast, [xax].$Obj(EditorLine).dFoldEnd, ecx

  ;All heads from the clicked one up to the last line of its block
  mov ebx, dLineIndex
  .while TRUE
    .break .if ebx > dLast
    .break .if ebx >= [xsi].Lines.dCount
    OCall [xsi].Lines::Collection.ItemAt, ebx
    .if xax != NULL && [xax].$Obj(EditorLine).dFoldEnd != -1
      .if dCollapse != FALSE
        BitClr [xax].$Obj(EditorLine).dFlags, ELF_FOLD_HEAD_EXPAND
        BitSet [xax].$Obj(EditorLine).dFlags, ELF_FOLD_HEAD_COLLAPSE
      .else
        BitClr [xax].$Obj(EditorLine).dFlags, ELF_FOLD_HEAD_COLLAPSE
        BitSet [xax].$Obj(EditorLine).dFlags, ELF_FOLD_HEAD_EXPAND
      .endif
    .endif
    inc ebx
  .endw

  OCall xsi.FoldingApplyHidden
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Editor.FoldReveal
; Purpose:    Expand all collapsed blocks that hide a line.
; Arguments:  Arg1: Line index.
; Return:     eax = TRUE if a block was expanded, otherwise FALSE.

Method Editor.FoldReveal, uses xbx xsi, dLineIndex:DWORD
  local dChanged:DWORD

  SetObject xsi
  OCall xsi.FoldingUpdate                               ;Make sure the fold info is current
  mov dChanged, FALSE
  mov ebx, dLineIndex
  .if ebx < [xsi].Lines.dCount
    OCall [xsi].Lines::Collection.ItemAt, ebx
    .ifBitSet [xax].$Obj(EditorLine).dFlags, ELF_HIDDEN
      ;Expand every collapsed head above whose block contains the line
      .while ebx != 0
        dec ebx
        OCall [xsi].Lines::Collection.ItemAt, ebx
        .ifBitSet [xax].$Obj(EditorLine).dFlags, ELF_FOLD_HEAD_COLLAPSE
          mov ecx, [xax].$Obj(EditorLine).dFoldEnd
          .if ecx != -1 && ecx >= dLineIndex
            BitClr [xax].$Obj(EditorLine).dFlags, ELF_FOLD_HEAD_COLLAPSE
            BitSet [xax].$Obj(EditorLine).dFlags, ELF_FOLD_HEAD_EXPAND
            mov dChanged, TRUE
          .endif
        .endif
      .endw
      .if dChanged != FALSE
        OCall xsi.FoldingApplyHidden
      .endif
    .endif
  .endif
  mov eax, dChanged
MethodEnd
