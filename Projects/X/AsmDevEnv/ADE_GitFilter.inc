; ==================================================================================================
; Title:      ADE_GitFilter.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment - filter of the changed files (GitHub tab).
; Notes:      - The filter only changes which rows the list shows (GitView.pIndex). The check marks stay,
;               also those of hidden files: everything that works with the marks must use GvRowAll.
;             - Wildcards, separated by ";", upper and lower case are the same, "\" = "/":
;                 text           without * and ?: the path contains it
;                 *.inc  Gdi*    without "/": the name of the file or of one of its folders
;                 a/b/*.inc      with "/": the path from the main folder of the repository or from any
;                                folder on the way, * and ? stop at "/"
;                 a/**           ** = any number of folders
;                 /text  /a/*.c  only from the main folder
;                 !...           without these files
;                 :new :changed :deleted :ticked   files in this state
;               A file is shown if one pattern and one state fit (if there are any) and no "!" fits.
;             - Regular expressions (PCRE2, see ADE_Regex.inc) are compared with the whole path, its
;               folders are separated by "/". A match limit stops expressions that take forever.
;             - An invalid filter changes nothing: the last valid one stays (cGfValid).
; ==================================================================================================


GF_CHARS            equ   512                           ;Characters of a filter
GF_TERMS            equ   256                           ;GF_CHARS/2: a character and a semicolon each
GF_RECENT           equ   6                             ;Stored filters
GF_MATCH_LIMIT      equ   100000                        ;PCRE2: steps for a file, about 1 ms

;Flags of a term
GFT_EXCLUDE         equ   BIT00                         ;!
GFT_PATH            equ   BIT01                         ;Has a folder: compare up to the end of the path
GFT_WILD            equ   BIT02                         ;Has * or ?
GFT_START           equ   BIT03                         ;Only from the main folder
GFT_NEW             equ   BIT08
GFT_CHANGED         equ   BIT09
GFT_DELETED         equ   BIT10
GFT_TICKED          equ   BIT11
GFT_STATES          equ   GFT_NEW or GFT_CHANGED or GFT_DELETED or GFT_TICKED

GF_TERM struct
  pText             PSTRING   ?
  dFlags            DWORD     ?                         ;GFT_xxx
GF_TERM ends

;Commands of the menu
GFM_ALL             equ   1
GFM_HELP            equ   2
GFM_REGEX           equ   3
GFM_EXAMPLE         equ   100
GFM_RECENT          equ   200

GF_EXAMPLE struct
  pName             PSTRING   ?
  pFilter           PSTRING   ?
  dRegex            DWORD     ?
GF_EXAMPLE ends

GF_RULE struct                                          ;Explained filter of the tooltips and the help
  pFilter           PSTRING   ?                         ;NULL = end of the table
  pNote             PSTRING   ?
  dWhere            DWORD     ?                         ;GFR_xxx
GF_RULE ends

;Where a filter is explained
GFR_TIP             equ   BIT00                         ;Tooltips
GFR_HELP            equ   BIT01                         ;Help: a message box shows only 1023 characters

.data
align ALIGN_DATA
dGfRegex            DWORD     FALSE                     ;cGfValid is a regular expression
dGfActive           DWORD     FALSE                     ;The list is filtered
dGfTerms            DWORD     0
pGfCode             POINTER   NULL                      ;Compiled regular expression
pGfMatch            POINTER   NULL
pGfContext          POINTER   NULL                      ;Match context with GF_MATCH_LIMIT

.data?
align 8
GfTerms             GF_TERM   GF_TERMS dup(<>)
cGfValid            CHR       GF_CHARS dup(?)           ;Filter of the list
cGfError            CHR       256 dup(?)                ;What is wrong with the typed filter or empty
cGfTip              CHR       1400 dup(?)               ;Text of a tooltip
cGfWork             CHR       4*GF_CHARS dup(?)         ;Texts of the terms

.data                                                   ;Not .const: $OfsCStr writes its texts there.
                                                        ;33 = exclamation mark, macros swallow it
align ALIGN_DATA
GfExamples          GF_EXAMPLE  {$OfsCStr("Source files"),             $OfsCStr("*.asm;*.inc;*.rc"), FALSE}
                    GF_EXAMPLE  {$OfsCStr("One folder"),               $OfsCStr("Projects\X\AsmDevEnv\"), FALSE}
                    GF_EXAMPLE  {$OfsCStr("No programs"),              $OfsCStr(33, "*.exe;", 33, "*.dll;", 33, "*.lib"), FALSE}
                    GF_EXAMPLE  {$OfsCStr("New files"),                $OfsCStr(":new"), FALSE}
                    GF_EXAMPLE  {$OfsCStr("Changed files"),            $OfsCStr(":changed"), FALSE}
                    GF_EXAMPLE  {$OfsCStr("Deleted files"),            $OfsCStr(":deleted"), FALSE}
                    GF_EXAMPLE  {$OfsCStr("Ticked files"),             $OfsCStr(":ticked"), FALSE}
                    GF_EXAMPLE  {$OfsCStr("Regex: source files"),      $OfsCStr("\.(asm|inc)$"), TRUE}
                    GF_EXAMPLE  {$OfsCStr("Regex: one folder"),        $OfsCStr("^Projects/X/"), TRUE}
                    GF_EXAMPLE  {$OfsCStr("Regex: number in the name"), $OfsCStr("\d[^/]*$"), TRUE}
GfWildRules         GF_RULE   {$OfsCStr("gdi"),                $OfsCStr("gdi anywhere in the path"), GFR_TIP or GFR_HELP}
                    GF_RULE   {$OfsCStr("Inc\Windows"),        $OfsCStr("this part anywhere in the path"), GFR_TIP or GFR_HELP}
                    GF_RULE   {$OfsCStr("*.inc"),              $OfsCStr("all .inc files"), GFR_TIP or GFR_HELP}
                    GF_RULE   {$OfsCStr("Gdi*"),               $OfsCStr("files and folders that begin with Gdi"), GFR_HELP}
                    GF_RULE   {$OfsCStr("Windows\Gdi*"),       $OfsCStr("Gdi... directly in a folder Windows"), GFR_TIP or GFR_HELP}
                    GF_RULE   {$OfsCStr("Code\Inc\**"),        $OfsCStr("everything below this folder"), GFR_TIP or GFR_HELP}
                    GF_RULE   {$OfsCStr("X\**\*.inc"),         $OfsCStr(".inc files in a folder X or below it"), GFR_HELP}
                    GF_RULE   {$OfsCStr("\Code"),              $OfsCStr("only from the main folder"), GFR_HELP}
                    GF_RULE   {$OfsCStr("*.inc;*.asm"),        $OfsCStr(".inc files and .asm files"), GFR_TIP or GFR_HELP}
                    GF_RULE   {$OfsCStr("*.inc;", 33, "test"), $OfsCStr(".inc files without test in the path"), GFR_TIP or GFR_HELP}
                    GF_RULE   {$OfsCStr(":ticked"),            $OfsCStr("ticked files, also :new :changed :deleted"), GFR_TIP or GFR_HELP}
                    GF_RULE   {NULL, NULL, 0}
GfRegexRules        GF_RULE   {$OfsCStr("gdi"),                $OfsCStr("gdi anywhere in the path"), GFR_TIP}
                    GF_RULE   {$OfsCStr("\.inc$"),             $OfsCStr("ends with .inc"), GFR_TIP}
                    GF_RULE   {$OfsCStr("\.(asm|inc)$"),       $OfsCStr("ends with .asm or .inc"), GFR_TIP or GFR_HELP}
                    GF_RULE   {$OfsCStr("^Code/Inc/Windows/"), $OfsCStr("everything below this folder"), GFR_TIP or GFR_HELP}
                    GF_RULE   {$OfsCStr("Gdi.*\.inc$"),        $OfsCStr("Gdi in the path, .inc at the end"), GFR_TIP or GFR_HELP}
                    GF_RULE   {$OfsCStr("\d[^/]*$"),           $OfsCStr("a number in the file name"), GFR_TIP or GFR_HELP}
                    GF_RULE   {$OfsCStr("^(?", 33, ".*Unit Tests)"), $OfsCStr("without Unit Tests in the path"), GFR_TIP or GFR_HELP}
                    GF_RULE   {NULL, NULL, 0}
CStr szGfWildNote,  "* = any characters, ? = one character. \ and / are the same."
CStr szGfRegexNote, "Write folders with / because \ has another meaning."
GF_EXAMPLES         equ   10
GF_WILD_EXAMPLES    equ   7

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  GfWildMatch
; Purpose:    Compare a text with a pattern. Both have lower case letters and "/" between folders.
; Arguments:  Arg1: -> Text.
;             Arg2: -> Pattern: ? = one character, * = any characters, both not "/", ** = any characters,
;                   **/ at the begin of a folder name = any number of folders, also none.
; Return:     eax = TRUE if the whole text fits.
; Note:       Only the last * and the last ** must be tried again, so the time has a limit.

GfWildMatch proc uses xdi xsi pText:PSTRING, pPattern:PSTRING
  local pStar:PSTRING, pStarText:PSTRING, pDeep:PSTRING, pDeepText:PSTRING, dDeepDir:DWORD

  mov xsi, pText
  mov xdi, pPattern
  m2z pStar
  m2z pDeep
  mov dDeepDir, FALSE
  .while TRUE
    movzx eax, CHR ptr [xdi]
    movzx ecx, CHR ptr [xsi]
    .if eax == "*"
      .if CHR ptr [xdi + sizeof(CHR)] == "*"
        mov xdx, xdi
        .while CHR ptr [xdi] == "*"
          add xdi, sizeof(CHR)
        .endw
        mov dDeepDir, FALSE
        .if CHR ptr [xdi] == "/"
          .if xdx == pPattern || CHR ptr [xdx - sizeof(CHR)] == "/"
            add xdi, sizeof(CHR)
            mov dDeepDir, TRUE
          .endif
        .endif
        mov pDeep, xdi
        mov pDeepText, xsi
        m2z pStar
      .else
        add xdi, sizeof(CHR)
        mov pStar, xdi
        mov pStarText, xsi
      .endif
      .continue
    .endif

    .if ecx == 0                                        ;More text for a star does not help
      .if eax == 0
        mov eax, TRUE
      .else
        xor eax, eax
      .endif
      ret
    .endif
    .if eax == ecx || (eax == "?" && ecx != "/")
      add xsi, sizeof(CHR)
      add xdi, sizeof(CHR)
      .continue
    .endif

    ;Different: the last star takes one character more
    .if pStar != NULL
      mov xsi, pStarText
      .if CHR ptr [xsi] != "/"
        add xsi, sizeof(CHR)
        mov pStarText, xsi
        mov xdi, pStar
        .continue
      .endif
      m2z pStar
    .endif
    .break .if pDeep == NULL
    mov xsi, pDeepText
    .if dDeepDir != FALSE                               ;One folder more
      .while CHR ptr [xsi] != 0 && CHR ptr [xsi] != "/"
        add xsi, sizeof(CHR)
      .endw
    .endif
    .break .if CHR ptr [xsi] == 0
    add xsi, sizeof(CHR)
    mov pDeepText, xsi
    mov xdi, pDeep
  .endw
  xor eax, eax
  ret
GfWildMatch endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GfPathMatch
; Purpose:    Compare a path with a pattern that has * or ?. Without a folder in the pattern, the name of
;             the file or of one of its folders must fit, otherwise the path from one of its folders on.
; Arguments:  Arg1: -> Path, lower case letters and "/". It is the same afterwards.
;             Arg2: -> Pattern, see GfWildMatch.
;             Arg3: GFT_xxx.
; Return:     eax = TRUE or FALSE.

GfPathMatch proc uses xbx xdi pPath:PSTRING, pPattern:PSTRING, dFlags:DWORD
  mov xbx, pPath
  .while TRUE
    mov xdi, xbx                                        ;End of this name
    .while CHR ptr [xdi] != 0 && CHR ptr [xdi] != "/"
      add xdi, sizeof(CHR)
    .endw
    .if (dFlags & GFT_PATH) || CHR ptr [xdi] == 0
      invoke GfWildMatch, xbx, pPattern
    .else
      mov CHR ptr [xdi], 0
      invoke GfWildMatch, xbx, pPattern
      mov CHR ptr [xdi], "/"
    .endif
    .break .if eax != FALSE
    .break .if CHR ptr [xdi] == 0 || (dFlags & GFT_START)
    lea xbx, [xdi + sizeof(CHR)]
  .endw
  ret
GfPathMatch endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GfParse
; Purpose:    Split a filter with wildcards into terms (GfTerms, dGfTerms).
; Arguments:  Arg1: -> Filter.
; Return:     eax = TRUE, or FALSE = unknown word after ":", xcx -> this term.

GfParse proc uses xbx xdi xsi pFilter:PSTRING
  local cText[GF_CHARS]:CHR, pTerm:PSTRING, dFlags:DWORD

  invoke StrCCopy, addr cText, pFilter, GF_CHARS - 1
  invoke CharLowerW, addr cText
  mov dGfTerms, 0
  lea xsi, cText
  lea xdi, cGfWork
  .while CHR ptr [xsi] != 0 && dGfTerms < GF_TERMS
    ;One term without blanks around it
    mov dFlags, 0
    .while CHR ptr [xsi] == " "
      add xsi, sizeof(CHR)
    .endw
    .if CHR ptr [xsi] == "!"
      or dFlags, GFT_EXCLUDE
      add xsi, sizeof(CHR)
      .while CHR ptr [xsi] == " "
        add xsi, sizeof(CHR)
      .endw
    .endif
    .if CHR ptr [xsi] == "/" || CHR ptr [xsi] == "\"
      or dFlags, GFT_PATH or GFT_START
      add xsi, sizeof(CHR)
    .endif
    mov pTerm, xdi
    .while CHR ptr [xsi] != 0 && CHR ptr [xsi] != ";"
      mov ax, CHR ptr [xsi]
      .if ax == "\"
        mov ax, "/"
      .endif
      .if ax == "/"
        or dFlags, GFT_PATH
      .elseif ax == "*" || ax == "?"
        or dFlags, GFT_WILD
      .endif
      mov CHR ptr [xdi], ax
      add xsi, sizeof(CHR)
      add xdi, sizeof(CHR)
    .endw
    .if CHR ptr [xsi] == ";"
      add xsi, sizeof(CHR)
    .endif
    .while xdi > pTerm && CHR ptr [xdi - sizeof(CHR)] == " "
      sub xdi, sizeof(CHR)
    .endw
    .continue .if xdi == pTerm                          ;Nothing between two semicolons
    .if CHR ptr [xdi - sizeof(CHR)] == "/" && (dFlags & GFT_WILD)
      mov CHR ptr [xdi], "*"                            ;A folder = everything in it
      mov CHR ptr [xdi + sizeof(CHR)], "*"
      add xdi, 2*sizeof(CHR)
    .endif
    mov CHR ptr [xdi], 0
    add xdi, sizeof(CHR)

    mov xbx, pTerm
    .if CHR ptr [xbx] == ":"
      invoke StrCompW, xbx, $OfsCStr(":new")
      .if eax == 0
        or dFlags, GFT_NEW
      .endif
      invoke StrCompW, xbx, $OfsCStr(":changed")
      .if eax == 0
        or dFlags, GFT_CHANGED
      .endif
      invoke StrCompW, xbx, $OfsCStr(":deleted")
      .if eax == 0
        or dFlags, GFT_DELETED
      .endif
      invoke StrCompW, xbx, $OfsCStr(":ticked")
      .if eax == 0
        or dFlags, GFT_TICKED
      .endif
      .if !(dFlags & GFT_STATES)
        mov dGfTerms, 0
        mov xcx, xbx
        xor eax, eax
        ret
      .endif
    .endif
    mov eax, dGfTerms
    mov ecx, sizeof(GF_TERM)
    mul ecx
    lea xcx, GfTerms
    add xcx, xax
    mov [xcx].GF_TERM.pText, xbx
    m2m [xcx].GF_TERM.dFlags, dFlags, eax
    inc dGfTerms
  .endw
  mov eax, TRUE
  ret
GfParse endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GfMatch
; Purpose:    Find out if a file fits to the terms.
; Arguments:  Arg1: -> Path in the repository.
;             Arg2: State of the file, GFT_xxx.
; Return:     eax = TRUE or FALSE.

GfMatch proc uses xbx xdi xsi pPath:PSTRING, dState:DWORD
  local cPath[ADE_PATH_CHARS]:CHR, dRest:DWORD, dGot:DWORD, dFit:DWORD

  invoke StrCCopy, addr cPath, pPath, ADE_PATH_CHARS - 1
  invoke CharLowerW, addr cPath
  lea xcx, cPath
  .while CHR ptr [xcx] != 0
    .if CHR ptr [xcx] == "\"
      mov CHR ptr [xcx], "/"
    .endif
    add xcx, sizeof(CHR)
  .endw

  ;Bit 0: patterns, bit 1: states
  mov dRest, 0
  mov dGot, 0
  lea xbx, GfTerms
  m2m dFit, dGfTerms, eax
  mov esi, eax
  .while esi != 0
    mov dFit, FALSE
    mov edi, 1
    .if [xbx].GF_TERM.dFlags & GFT_STATES
      mov edi, 2
      mov eax, [xbx].GF_TERM.dFlags
      and eax, GFT_STATES
      .if eax & dState
        mov dFit, TRUE
      .endif
    .else
      .if [xbx].GF_TERM.dFlags & GFT_WILD
        mov dFit, $32($invoke(GfPathMatch, addr cPath, [xbx].GF_TERM.pText, [xbx].GF_TERM.dFlags))
      .else
        lea xcx, cPath
        mov pPath, xcx
        invoke StrStrW, pPath, [xbx].GF_TERM.pText
        .if xax != NULL
          .if !([xbx].GF_TERM.dFlags & GFT_START) || xax == pPath
            mov dFit, TRUE
          .endif
        .endif
      .endif
    .endif
    .if [xbx].GF_TERM.dFlags & GFT_EXCLUDE
      .if dFit != FALSE
        xor eax, eax
        ret
      .endif
    .else
      or dRest, edi
      .if dFit != FALSE
        or dGot, edi
      .endif
    .endif
    add xbx, sizeof(GF_TERM)
    dec esi
  .endw
  mov ecx, dRest
  xor eax, eax
  .if ecx == dGot
    inc eax
  .endif
  ret
GfMatch endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GfRegexFree
; Purpose:    Release the compiled regular expression.
; Arguments:  None.
; Return:     Nothing.

GfRegexFree proc
  .if pGfCode != NULL
    invoke pcre2_code_free_16, pGfCode
    m2z pGfCode
  .endif
  ret
GfRegexFree endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GfRegexNew
; Purpose:    Compile a regular expression (pGfCode).
; Arguments:  Arg1: -> Expression.
;             Arg2: -> Buffer for the error message, 256 characters.
; Return:     eax = TRUE or FALSE = message in the buffer.

GfRegexNew proc pFilter:PSTRING, pError:PSTRING
  local sdErrCode:SDWORD, xErrOfs:XWORD, cErr[160]:CHR, dOfs:DWORD

  invoke GfRegexFree
  .if pGfMatch == NULL
    mov pGfMatch, $invoke(pcre2_match_data_create_16, 1, NULL)
    mov pGfContext, $invoke(pcre2_match_context_create_16, NULL)
    .if xax != NULL
      invoke pcre2_set_match_limit_16, pGfContext, GF_MATCH_LIMIT
    .endif
  .endif
  .if pGfMatch == NULL || pGfContext == NULL
    invoke StrCopy, pError, $OfsCStr("Not enough memory")
    xor eax, eax
    ret
  .endif
  invoke pcre2_compile_16, pFilter, PCRE2_ZERO_TERMINATED, \
                           PCRE2_UTF or PCRE2_UCP or PCRE2_MATCH_INVALID_UTF or PCRE2_CASELESS, \
                           addr sdErrCode, addr xErrOfs, NULL
  mov pGfCode, xax
  .if xax == NULL
    mov cErr[0], 0
    invoke pcre2_get_error_message_16, sdErrCode, addr cErr, lengthof cErr
    mov xax, xErrOfs
    mov dOfs, eax
    invoke wsprintf, pError, $OfsCStr("Regex: %s (position %u)"), addr cErr, dOfs
    xor eax, eax
    ret
  .endif
  mov eax, TRUE
  ret
GfRegexNew endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GfRegexMatch
; Purpose:    Find out if a file fits to the regular expression.
; Arguments:  Arg1: -> Path in the repository.
; Return:     eax = TRUE, FALSE or -1 = the expression takes too long.

GfRegexMatch proc pPath:PSTRING
  local cPath[ADE_PATH_CHARS]:CHR, xLength:XWORD

  invoke StrCCopy, addr cPath, pPath, ADE_PATH_CHARS - 1
  xor eax, eax
  lea xcx, cPath
  .while CHR ptr [xcx] != 0
    .if CHR ptr [xcx] == "\"
      mov CHR ptr [xcx], "/"
    .endif
    add xcx, sizeof(CHR)
    inc eax
  .endw
  mov xLength, xax
  invoke pcre2_match_16, pGfCode, addr cPath, xLength, 0, 0, pGfMatch, pGfContext
  .if SDWORD ptr eax >= 0
    mov eax, TRUE
  .elseif eax == PCRE2_ERROR_NOMATCH
    xor eax, eax
  .else
    mov eax, -1
  .endif
  ret
GfRegexMatch endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GfBuild
; Purpose:    Apply cGfValid to the list: the shown rows, the numbers of the groups and the selection.
; Arguments:  None.
; Return:     eax = TRUE or FALSE = the filter is not valid (cGfError), the list has not changed.

GfBuild proc uses xbx xdi xsi
  local pIndex:POINTER, dShown:DWORD, dRow:DWORD, pGroup:POINTER, dGroupRow:DWORD, dSel:DWORD, dNewSel:DWORD
  local dState:DWORD, dOk:DWORD, pFits:POINTER

  mov cGfError[0], 0
  mov dOk, TRUE
  mov xsi, pGitList
  m2z pIndex
  m2z pFits
  .if cGfValid[0] != 0
    .if dGfRegex != FALSE
      invoke GfRegexNew, offset cGfValid, offset cGfError
      mov dOk, eax
    .else
      invoke GfParse, offset cGfValid
      mov dOk, eax
      .if eax == FALSE
        mov xbx, xcx
        invoke StrCopy, offset cGfError, $OfsCStr("Unknown word ")
        invoke StrCCat, offset cGfError, xbx, 40
        invoke StrCat, offset cGfError, $OfsCStr(". Use :new, :changed, :deleted or :ticked")
      .endif
    .endif

    ;First only compare
    .if dOk != FALSE
      mov eax, [xsi].$Obj(GitView).dCount
      add eax, 4
      MemAlloc eax, MEM_INIT_ZERO
      mov pFits, xax
      mov dRow, 0
      .while TRUE
        invoke GvRowAll, xsi, dRow
        .break .if xax == NULL
        mov xbx, xax
        .if [xbx].GVROW.dType == GVR_FILE
          .if dGfRegex != FALSE
            invoke GfRegexMatch, [xbx].GVROW.pText
            .if eax == -1
              mov dOk, FALSE
              invoke StrCopy, offset cGfError, $OfsCStr("This expression takes too long")
              .break
            .endif
          .else
            mov ecx, [xbx].GVROW.dMark
            mov dState, GFT_CHANGED
            .if ecx == "?" || ecx == "A"
              mov dState, GFT_NEW
            .elseif ecx == "D"
              mov dState, GFT_DELETED
            .endif
            .if [xbx].GVROW.dState & GVS_CHECKED
              or dState, GFT_TICKED
            .endif
            invoke GfMatch, [xbx].GVROW.pText, dState
          .endif
          mov xcx, pFits
          mov edx, dRow
          mov BYTE ptr [xcx + xdx], al
        .endif
        inc dRow
      .endw
    .endif
    invoke GfRegexFree
    .if dOk == FALSE
      .if pFits != NULL
        MemFree pFits
      .endif
      xor eax, eax
      ret
    .endif
  .endif

  ;Row of the selection in the whole list
  mov eax, [xsi].$Obj(GitView).dSel
  .if [xsi].$Obj(GitView).pIndex != NULL
    .if eax < [xsi].$Obj(GitView).dShown
      mov xcx, [xsi].$Obj(GitView).pIndex
      mov eax, DWORD ptr [xcx + 4*xax]
    .else
      mov eax, -1
    .endif
    mov dSel, eax
    MemFree [xsi].$Obj(GitView).pIndex
    m2z [xsi].$Obj(GitView).pIndex
    mov eax, dSel
  .endif
  mov dSel, eax
  mov dNewSel, eax
  mov dGfActive, FALSE

  .if pFits != NULL
    mov dGfActive, TRUE
    mov dNewSel, -1
    mov eax, [xsi].$Obj(GitView).dCount
    lea eax, [4*eax + 4]
    MemAlloc eax
    mov pIndex, xax
  .endif
  mov dShown, 0
  mov dRow, 0
  m2z pGroup
  .while TRUE
    invoke GvRowAll, xsi, dRow
    .break .if xax == NULL
    mov xbx, xax
    .if [xbx].GVROW.dType == GVR_GROUP
      mov pGroup, xbx
      m2m dGroupRow, dRow, eax
      m2m [xbx].GVROW.dNum1, [xbx].GVROW.dNum2, eax     ;All files are shown
      .if pFits != NULL
        m2z [xbx].GVROW.dNum1
      .endif
    .else
      and [xbx].GVROW.dState, not GVS_HIDDEN
      .if pFits != NULL
        mov xcx, pFits
        mov edx, dRow
        .if BYTE ptr [xcx + xdx] == FALSE
          or [xbx].GVROW.dState, GVS_HIDDEN
        .else
          mov xdi, pIndex
          mov ecx, dShown
          mov xax, pGroup
          .if [xax].GVROW.dNum1 == 0                    ;First shown file of the group
            mov edx, dGroupRow
            mov DWORD ptr [xdi + 4*xcx], edx
            .if edx == dSel
              mov dNewSel, ecx
            .endif
            inc ecx
          .endif
          inc [xax].GVROW.dNum1
          mov edx, dRow
          mov DWORD ptr [xdi + 4*xcx], edx
          .if edx == dSel
            mov dNewSel, ecx
          .endif
          inc ecx
          mov dShown, ecx
        .endif
      .endif
    .endif
    inc dRow
  .endw
  .if pFits != NULL
    MemFree pFits
  .endif
  m2m [xsi].$Obj(GitView).pIndex, pIndex, xax
  m2m [xsi].$Obj(GitView).dShown, dShown, eax
  m2m [xsi].$Obj(GitView).dSel, dNewSel, eax
  ;Why is the list empty?
  mov xax, $OfsCStr("Changed files appear here.")
  .if dGfActive != FALSE && [xsi].$Obj(GitView).dCount != 0
    mov xax, $OfsCStr("No changed file matches the filter. Esc shows all files.")
  .endif
  mov [xsi].$Obj(GitView).pEmptyText, xax
  mov eax, TRUE
  ret
GfBuild endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GfRefresh
; Purpose:    The list has new rows: apply the filter again.
; Arguments:  None.
; Return:     Nothing.

GfRefresh proc
  mov dGvLeftOut, 0
  invoke GfBuild
  .if eax == FALSE                                      ;Only if it takes too long with a new file
    mov cGfValid[0], 0
    invoke StrCCopy, offset cGfWork, offset cGfError, 250
    invoke GfBuild                                      ;Shows all files
    invoke StrCopy, offset cGfError, offset cGfWork
  .endif
  ret
GfRefresh endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GfRules
; Purpose:    Append examples of filters with their explanations to a text, a line for each.
; Arguments:  Arg1: -> Text.
;             Arg2: -> GF_RULE table, its end has no example.
;             Arg3: Tooltip window HANDLE: only the rows for it, the explanations stand in a column.
;                   0 = help, "example: explanation".
; Return:     Nothing.

GfRules proc uses xbx xdi xsi pText:PSTRING, pRules:POINTER, hTip:HWND
  local hDC:HDC, hPrevFont:HFONT, Metric:TEXTMETRIC, Dim:POINT, dTab:DWORD, dStops:DWORD, dPass:DWORD, dChars:DWORD

  m2z hDC
  mov dTab, 1
  .if hTip != 0
    mov hDC, $invoke(GetDC, hTip)
    invoke SendMessage, hTip, WM_GETFONT, 0, 0
    mov hPrevFont, $invoke(SelectObject, hDC, xax)
    invoke GetTextMetrics, hDC, addr Metric
    mov eax, Metric.tmAveCharWidth
    shl eax, 3                                          ;DrawText: a tab stop every 8 average characters
    .if eax != 0
      mov dTab, eax
    .endif
  .endif
  mov dStops, 0                                         ;Tab stop of the explanations
  mov dPass, 0                                          ;0 = find the widest example, 1 = write
  .if hTip == 0
    inc dPass
  .endif
  .while dPass < 2
    mov xsi, pRules
    .while [xsi].GF_RULE.pFilter != NULL
      mov eax, [xsi].GF_RULE.dWhere
      .if hTip == 0
        and eax, GFR_HELP
      .else
        and eax, GFR_TIP
      .endif
      .if eax == 0
        ;Not here
      .elseif hTip == 0
        invoke StrCat, pText, [xsi].GF_RULE.pFilter
        invoke StrCat, pText, $OfsCStr(": ")
        invoke StrCat, pText, [xsi].GF_RULE.pNote
        invoke StrCat, pText, $OfsCStr(13, 10)
      .else
        mov dChars, $32($invoke(StrLength, [xsi].GF_RULE.pFilter))
        invoke GetTextExtentPoint32, hDC, [xsi].GF_RULE.pFilter, dChars, addr Dim
        mov eax, Dim.x
        xor edx, edx
        div dTab
        mov ebx, eax                                    ;Tab stops left of its end
        .if dPass == 0
          mov eax, Dim.x
          add eax, 4                                    ;[pixel] Smallest gap to the explanation
          xor edx, edx
          div dTab
          inc eax
          .if eax > dStops
            mov dStops, eax
          .endif
        .else
          invoke StrCat, pText, [xsi].GF_RULE.pFilter
          .while ebx < dStops
            invoke StrCat, pText, $OfsCStr(9)
            inc ebx
          .endw
          invoke StrCat, pText, [xsi].GF_RULE.pNote
          invoke StrCat, pText, $OfsCStr(13, 10)
        .endif
      .endif
      add xsi, sizeof(GF_RULE)
    .endw
    inc dPass
  .endw
  .if hTip != 0
    invoke SelectObject, hDC, hPrevFont
    invoke ReleaseDC, hTip, hDC
  .endif
  ret
GfRules endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GfTips
; Purpose:    Add the tooltips of the filter controls. They stand below the control. Their texts depend on
;             the state of the filter: the panel is asked for them (GfTipText).
; Arguments:  None.
; Return:     Nothing.

GfTips proc uses xbx
  local Info:TOOLINFO, hTip:HWND

  mov xbx, pGitTip
  m2m hTip, [xbx].$Obj(NeoTooltip).hWnd, xax
  invoke SendMessage, hTip, TTM_SETDELAYTIME, TTDT_AUTOPOP, 30000  ;[ms] Time to read the examples
  invoke MemZero, addr Info, sizeof(TOOLINFO)
  mov Info.cbSize, sizeof(TOOLINFO)
  mov Info.uFlags, TTF_SUBCLASS or TTF_IDISHWND or TTF_CENTERTIP
  m2m Info.hwnd, hGitPanel, xax
  mov Info.lpszText, LPSTR_TEXTCALLBACK
  m2m Info.uId, hGitAll, xax
  invoke SendMessage, hTip, TTM_ADDTOOL, 0, addr Info
  m2m Info.uId, hGitFilter, xax
  invoke SendMessage, hTip, TTM_ADDTOOL, 0, addr Info
  m2m Info.uId, hGitRegex, xax
  invoke SendMessage, hTip, TTM_ADDTOOL, 0, addr Info
  m2m Info.uId, hGitFilterMenu, xax
  invoke SendMessage, hTip, TTM_ADDTOOL, 0, addr Info
  ret
GfTips endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GfTipText
; Purpose:    Build the tooltip text of a filter control for the present state (TTN_GETDISPINFO).
; Arguments:  Arg1: Control HANDLE.
; Return:     xax -> Text or NULL. A tooltip shows up to 1023 characters.

GfTipText proc uses xbx xdi hCtl:HWND
  local hTip:HWND, dRegex:DWORD, Rct:RECT

  mov xbx, pGitTip
  m2m hTip, [xbx].$Obj(NeoTooltip).hWnd, xax
  .if [xbx].$Obj(NeoTooltip).dVisible == FALSE
    ;Go to the monitor of the control first: its scaling counts for the font and the columns
    invoke GetWindowRect, hCtl, addr Rct
    invoke SetWindowPos, hTip, 0, Rct.left, Rct.bottom, 0, 0, SWP_NOSIZE or SWP_NOZORDER or SWP_NOACTIVATE
  .endif
  lea xdi, cGfTip
  mov CHR ptr [xdi], 0
  mov dRegex, $32($invoke(SendMessage, hGitRegex, BM_GETCHECK, 0, 0))
  mov xax, hCtl
  .if xax == hGitAll
    invoke StrCopy, xdi, $OfsCStr("Ticks or unticks all files that the list shows.", 13, 10)
    invoke StrCat, xdi, $OfsCStr("It does not switch the filter on or off.", 13, 10)
    invoke StrCat, xdi, $OfsCStr("Conflicts and files in blocked folders are left out.")
  .elseif xax == hGitRegex
    .if dRegex != FALSE
      invoke StrCopy, xdi, $OfsCStr("Regular expressions are on. Click: back to * and ?", 13, 10)
    .else
      invoke StrCopy, xdi, $OfsCStr("Regular expressions are off. Click: switch them on", 13, 10)
    .endif
    invoke StrCat, xdi, $OfsCStr("Examples, compared with the whole path:", 13, 10)
    invoke GfRules, xdi, offset GfRegexRules, hTip
    invoke StrCat, xdi, addr szGfRegexNote
  .elseif xax == hGitFilter || xax == hGitFilterMenu
    .if xax == hGitFilterMenu
      invoke StrCopy, xdi, $OfsCStr("Click: examples, last filters and help", 13, 10)
    .elseif cGfError[0] != 0
      invoke StrCopy, xdi, offset cGfError
      invoke StrCat, xdi, $OfsCStr(13, 10, 13, 10)
    .endif
    .if dRegex != FALSE
      invoke StrCat, xdi, $OfsCStr("Shows the files whose path fits to the regular expression:", 13, 10)
      invoke GfRules, xdi, offset GfRegexRules, hTip
      invoke StrCat, xdi, addr szGfRegexNote
    .else
      invoke StrCat, xdi, $OfsCStr("Shows the files whose name or folder matches:", 13, 10)
      invoke GfRules, xdi, offset GfWildRules, hTip
      invoke StrCat, xdi, addr szGfWildNote
    .endif
    mov xax, hCtl
    .if xax == hGitFilter
      invoke StrCat, xdi, $OfsCStr(13, 10, "Esc shows all files, ? has more help")
    .endif
  .else
    xor eax, eax
    ret
  .endif
  ;The text must not wrap at a higher scaling
  OCall pGitTip::NeoTooltip.Scale, GIT_TIP_WIDTH
  invoke SendMessage, hTip, TTM_SETMAXTIPWIDTH, 0, eax
  mov xax, xdi
  ret
GfTipText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GfTyped
; Purpose:    The filter was changed: apply it. An invalid one shows a message above the field.
; Arguments:  None.
; Return:     Nothing.

GfTyped proc uses xbx xsi
  local cNew[GF_CHARS]:CHR, cOld[GF_CHARS]:CHR, dOldRegex:DWORD, dNewRegex:DWORD

  invoke KillTimer, hGitPanel, GIT_FILTER_TIMER
  mov cNew[0], 0
  invoke GetWindowText, hGitFilter, addr cNew, lengthof cNew
  mov dNewRegex, $32($invoke(SendMessage, hGitRegex, BM_GETCHECK, 0, 0))
  invoke StrCompW, addr cNew, offset cGfValid
  mov ecx, dNewRegex
  .if eax != 0 || ecx != dGfRegex || cGfError[0] != 0
    invoke StrCopy, addr cOld, offset cGfValid
    m2m dOldRegex, dGfRegex, eax
    invoke StrCopy, offset cGfValid, addr cNew
    m2m dGfRegex, dNewRegex, eax
    mov dGvLeftOut, 0
    invoke GfBuild
    .if eax == FALSE
      invoke StrCopy, offset cGfValid, addr cOld
      m2m dGfRegex, dOldRegex, eax
      invoke GitTitle
    .else
      mov xsi, pGitList
      invoke GvChanged, xsi
      .if [xsi].$Obj(GitView).dSel != -1
        OCall xsi::GitView.ShowRow, [xsi].$Obj(GitView).dSel
      .else
        OCall xsi::GitView.SetTopRow, 0
      .endif
      invoke GitCountChecked
    .endif
  .endif
  ret
GfTyped endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GfSet
; Purpose:    Put a filter into the field and apply it.
; Arguments:  Arg1: -> Filter.
;             Arg2: TRUE = regular expression.
; Return:     Nothing.

GfSet proc pFilter:PSTRING, dRegex:DWORD
  invoke SendMessage, hGitRegex, BM_SETCHECK, dRegex, 0
  invoke SetWindowText, hGitFilter, pFilter
  invoke GfTyped
  ret
GfSet endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GfRecentGet
; Purpose:    Read a stored filter. The first character tells the kind: W = wildcards, R = regular
;             expression, then a colon.
; Arguments:  Arg1: Number, 1 = the last one.
;             Arg2: -> Buffer with GF_CHARS + 2 characters.
; Return:     eax = TRUE if there is one.

GfRecentGet proc dNumber:DWORD, pBuffer:PSTRING
  local cKey[16]:CHR

  invoke wsprintf, addr cKey, $OfsCStr("Filter%u"), dNumber
  mov xcx, pBuffer
  mov CHR ptr [xcx], 0
  invoke GetPrivateProfileString, addr szGitSection, addr cKey, $OfsCStr(" "), pBuffer, GF_CHARS + 2, $ObjTmpl(Application).pIniFile
  mov xcx, pBuffer
  xor eax, eax
  .if (CHR ptr [xcx] == "W" || CHR ptr [xcx] == "R") && CHR ptr [xcx + sizeof(CHR)] == ":" && CHR ptr [xcx + 2*sizeof(CHR)] != 0
    inc eax
  .endif
  ret
GfRecentGet endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GfRemember
; Purpose:    Store the filter of the list as the last one.
; Arguments:  None.
; Return:     Nothing.

GfRemember proc uses xbx xdi
  local cNew[GF_CHARS + 2]:CHR, cItem[GF_CHARS + 2]:CHR, cKey[16]:CHR

  .if cGfValid[0] != 0
    mov cNew[0], "W"
    .if dGfRegex != FALSE
      mov cNew[0], "R"
    .endif
    mov cNew[sizeof(CHR)], ":"
    invoke StrCopy, addr cNew[2*sizeof(CHR)], offset cGfValid
    ;Its old place
    mov ebx, 1
    .while ebx < GF_RECENT
      invoke GfRecentGet, ebx, addr cItem
      .break .if eax == FALSE
      invoke StrCompW, addr cItem, addr cNew
      .break .if eax == 0
      inc ebx
    .endw
    .while ebx > 1                                      ;The ones before it move
      mov edi, ebx
      dec ebx
      invoke GfRecentGet, ebx, addr cItem
      invoke wsprintf, addr cKey, $OfsCStr("Filter%u"), edi
      invoke WritePrivateProfileString, addr szGitSection, addr cKey, addr cItem, $ObjTmpl(Application).pIniFile
    .endw
    invoke GfRecentGet, 1, addr cItem
    invoke StrCompW, addr cItem, addr cNew
    .if eax != 0
      invoke WritePrivateProfileString, addr szGitSection, $OfsCStr("Filter1"), addr cNew, $ObjTmpl(Application).pIniFile
    .endif
  .endif
  ret
GfRemember endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GfHelp
; Purpose:    Explain the filter.
; Arguments:  None.
; Return:     Nothing.

GfHelp proc
  invoke StrCopy, addr cGitText, $OfsCStr("Ticks of hidden files stay. The box at the left ticks all shown files.", 13, 10, 13, 10)
  invoke GfRules, addr cGitText, offset GfWildRules, 0
  invoke StrCat, addr cGitText, addr szGfWildNote
  invoke StrCat, addr cGitText, $OfsCStr(13, 10, 13, 10, "With the button .* on, regular expressions for the whole path:", 13, 10)
  invoke GfRules, addr cGitText, offset GfRegexRules, 0
  invoke StrCat, addr cGitText, addr szGfRegexNote
  invoke StrCat, addr cGitText, $OfsCStr(13, 10, 13, 10, "A and a are the same. Esc shows all files again.")
  invoke GitBox, $OfsCStr("Filter of the changed files"), addr cGitText, NULL, MB_OK or MB_ICONINFORMATION
  ret
GfHelp endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GfMenuText
; Purpose:    Append a filter to the text of a menu item. The characters that NeoMenu interprets are
;             replaced by look-alikes.
; Arguments:  Arg1: -> Menu text.
;             Arg2: -> Filter.
; Return:     Nothing.

GfMenuText proc uses xdi pText:PSTRING, pFilter:PSTRING
  local cFilter[92]:CHR

  invoke StrCCopy, addr cFilter, pFilter, 90
  invoke StrLength, pText
  mov xdi, pText
  lea xdi, [xdi + sizeof(CHR)*xax]
  invoke BmMenuCopy, xdi, addr cFilter, TRUE
  .while CHR ptr [xdi] != 0
    .if CHR ptr [xdi] == "|"
      mov CHR ptr [xdi], 0A6h                           ;Broken bar
    .endif
    add xdi, sizeof(CHR)
  .endw
  ret
GfMenuText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GfMenu
; Purpose:    Button "?": examples, the last filters and help.
; Arguments:  None.
; Return:     Nothing.

GfMenu proc uses xbx xdi
  local hMenu:HMENU, Rct:RECT, cItem[GF_CHARS + 2]:CHR, cLine[256]:CHR, dCommand:DWORD, dId:DWORD

  invoke GfRemember
  mov hMenu, $invoke(CreatePopupMenu)
  invoke AppendMenu, hMenu, MF_STRING, GFM_ALL, $OfsCStr("Show &all files", 9, "Esc")
  invoke AppendMenu, hMenu, MF_SEPARATOR, 0, NULL
  lea xdi, GfExamples
  xor ebx, ebx
  .while ebx < GF_EXAMPLES
    .if ebx == GF_WILD_EXAMPLES
      invoke AppendMenu, hMenu, MF_SEPARATOR, 0, NULL
    .endif
    invoke wsprintf, addr cLine, $OfsCStr("%s", 9), [xdi].GF_EXAMPLE.pName
    invoke GfMenuText, addr cLine, [xdi].GF_EXAMPLE.pFilter
    lea eax, [ebx + GFM_EXAMPLE]
    mov dId, eax
    invoke AppendMenu, hMenu, MF_STRING, dId, addr cLine
    add xdi, sizeof(GF_EXAMPLE)
    inc ebx
  .endw
  mov ebx, 1
  .while ebx <= GF_RECENT
    invoke GfRecentGet, ebx, addr cItem
    .break .if eax == FALSE
    .if ebx == 1
      invoke AppendMenu, hMenu, MF_SEPARATOR, 0, NULL
    .endif
    invoke StrCopy, addr cLine, $OfsCStr("Last filter")
    .if cItem[0] == "R"
      invoke StrCopy, addr cLine, $OfsCStr("Last filter, Regex")
    .endif
    invoke StrCat, addr cLine, $OfsCStr(9)
    invoke GfMenuText, addr cLine, addr cItem[2*sizeof(CHR)]
    lea eax, [ebx + GFM_RECENT]
    mov dId, eax
    invoke AppendMenu, hMenu, MF_STRING, dId, addr cLine
    inc ebx
  .endw
  invoke AppendMenu, hMenu, MF_SEPARATOR, 0, NULL
  invoke AppendMenu, hMenu, MF_STRING, GFM_HELP, $OfsCStr("&Help for the filter...")
  invoke AppendMenu, hMenu, MF_STRING, GFM_REGEX, $OfsCStr("Help for &regular expressions...")
  invoke GetWindowRect, hGitFilter, addr Rct
  invoke BmMenuTrack, addr $ObjTmpl(Application).SlnMgr, hMenu, Rct.left, Rct.bottom
  mov dCommand, eax
  .if eax == GFM_ALL
    invoke GfSet, $OfsCStr(""), dGfRegex
  .elseif eax == GFM_HELP
    invoke GfHelp
  .elseif eax == GFM_REGEX
    invoke DialogBoxParam, hInstance, IDD_DLG_FINDHELP, $ObjTmpl(Application).hWnd, offset FindHelpProc, 0
  .elseif eax >= GFM_RECENT
    sub eax, GFM_RECENT
    invoke GfRecentGet, eax, addr cItem
    .if eax != FALSE
      xor ebx, ebx
      .if cItem[0] == "R"
        inc ebx
      .endif
      invoke GfSet, addr cItem[2*sizeof(CHR)], ebx
    .endif
  .elseif eax >= GFM_EXAMPLE
    sub eax, GFM_EXAMPLE
    mov ecx, sizeof(GF_EXAMPLE)
    mul ecx
    lea xdi, GfExamples
    add xdi, xax
    invoke GfSet, [xdi].GF_EXAMPLE.pFilter, [xdi].GF_EXAMPLE.dRegex
  .endif
  .if dCommand != 0
    invoke SetFocus, hGitFilter
  .endif
  ret
GfMenu endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GfTickShown
; Purpose:    Tick all shown files, or untick them if all are ticked. Files in blocked folders and
;             conflicts are left out.
; Arguments:  None.
; Return:     Nothing.

GfTickShown proc uses xbx xdi
  local dSet:DWORD

  mov dSet, TRUE
  invoke SendMessage, hGitAll, BM_GETCHECK, 0, 0
  .if eax == BST_CHECKED
    mov dSet, FALSE
  .endif
  mov dGvLeftOut, 0
  xor ebx, ebx
  .while TRUE
    invoke GvRow, pGitList, ebx
    .break .if xax == NULL
    .if [xax].GVROW.dType == GVR_FILE
      .if dSet == FALSE
        and [xax].GVROW.dState, not GVS_CHECKED
      .elseif [xax].GVROW.dGroup == GVG_CONFLICT || ([xax].GVROW.dState & GVS_BLOCKED)
        .if !([xax].GVROW.dState & GVS_CHECKED)
          inc dGvLeftOut
        .endif
      .else
        or [xax].GVROW.dState, GVS_CHECKED
      .endif
    .endif
    inc ebx
  .endw
  mov xdi, pGitList
  OCall xdi::GitView.Invalidate
  invoke GitCountChecked
  ret
GfTickShown endp
