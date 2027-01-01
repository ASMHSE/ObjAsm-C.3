; ==================================================================================================
; Title:      ADE_CodeComplete.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment - member completion list (Application.Compl).
; Notes:      - Typing "." behind a structure expression opens a list of its members. The member
;               types come from the code tips (Application.Tips): project definitions and
;               ADE_WinStructs.adelst.
;             - Recognized expressions in front of the dot:
;                 RECT.                   Structure name
;                 [xsi].RECT.             Structure behind a memory operand
;                 (RECT ptr [xsi]).       Type cast
;                 wc.                     Local or argument of the enclosing proc/Method
;                 wc.hIcon. / li.u.       Member chains (named nested blocks and member types)
;               Typedefs without "ptr" are followed, pointer types are not (MASM can't dereference).
;               Locals are searched in the editor content (also unsaved): "local" lines and the
;               arguments of the proc/Method line, upwards from the caret up to the proc start.
;             - Anonymous nested blocks are flattened: their members are listed directly.
;             - The list follows the typed prefix (case-insensitive) and closes when the caret
;               leaves the member name.
;             - Keys: <UP>/<DOWN>/<PGUP>/<PGDN> select, <ENTER>/<TAB> insert, "." inserts and opens
;               the next level, <ESC> closes, <CTRL>+<SPACE> opens the list at a "member." position.
;               Double-click inserts. Other characters close the list without inserting.
;             - The insertion is an own Undo group.
;             - API list: typing a name behind "invoke" or "$invoke(" (CC_API_MIN characters, or
;               <CTRL>+<SPACE>) lists the project procs/protos (p) and the Windows APIs (f) that
;               start with it. A/W pairs are listed once without the suffix. The type column shows
;               the arguments. The inserted name gets ", " if it has arguments, then the argument
;               tip opens.
;             - The list window never takes the focus: the editor keeps it and passes the keys.
;             - The popup ("[xxx Popups]" colors) holds an owner drawn list box and a footer. Rows show a kind badge
;               (f field, s struct, u union, a array, p pointer), the name with the typed prefix
;               highlighted and the type. The footer shows "NAME � struct|union � n members"
;               ("m of n members" while filtering). Byte sizes are not shown: the code tip data
;               has no sizes.
; ==================================================================================================


CC_ITEMS_MAX        equ   256                           ;Listed members
CC_LINE_MAX         equ   4096                          ;Characters of a (joined) editor line
CC_LIST_LINES       equ   10                            ;Visible list lines
CC_SCAN_LINES       equ   3000                          ;Lines searched upwards for locals
CC_CHAIN_MAX        equ   8                             ;Elements of a member chain
CC_PREFIX_MAX       equ   64                            ;Characters of the typed prefix
CC_NEST_MAX         equ   8                             ;Nesting of anonymous blocks

;Member kinds (badges)
CCK_FIELD           equ   0                             ;Plain field
CCK_STRUCT          equ   1                             ;Structure (member type or nested block)
CCK_UNION           equ   2                             ;Union (member type or nested block)
CCK_ARRAY           equ   3                             ;Array ("type[n]")
CCK_PTR             equ   4                             ;Pointer ("ptr ..." or pointer typedef)
CCK_API             equ   5                             ;Windows API (invoke list)
CCK_PROC            equ   6                             ;Project proc/proto (invoke list)

;List modes
CCM_MEMBER          equ   0                             ;Members of a structure
CCM_API             equ   1                             ;APIs/procs behind "invoke"
CC_API_MIN          equ   2                             ;Typed characters that open the API list
CC_API_TYPE_MAX     equ   40                            ;Shown characters of the arguments

;Popup layout in pixels
CC_PAD_LEFT         equ   10                            ;Left border to the badge
CC_PAD_BADGE        equ   8                             ;Badge to the member name
CC_PAD_RIGHT        equ   14                            ;Type to the right border
CC_ROW_EXTRA        equ   6                             ;Row height = font height + CC_ROW_EXTRA
CC_FOOT_EXTRA       equ   8                             ;Footer height = font height + CC_FOOT_EXTRA

;Colors: "[xxx Popups]" of ADE.ini (CtClr, loaded by CtThemeLoad in Fill)

CCITEM struct
  pName             PSTRING   ?                         ;-> Member name (in a CTENTRY value)
  pType             PSTRING   ?                         ;-> Member type
  dNameLen          DWORD     ?
  dTypeLen          DWORD     ?
  dKind             DWORD     ?                         ;CCK_xxx
CCITEM ends

CStr szCcPopupClass, "ADE_CcPopup"

.const
;Badge letters and colors, indexed by CCK_xxx
CcBadgeChar         DWORD     "f", "s", "u", "a", "p", "f", "p"

.data?
CcItems             CCITEM    CC_ITEMS_MAX dup (<>)     ;Members of the resolved structure
CcCount             DWORD     ?                         ;Number of CcItems
CcNameW             DWORD     ?                         ;Longest member name
CcTypeW             DWORD     ?                         ;Longest member type
CcFoundKeyLen       DWORD     ?                         ;CcFindMember: key length of the member
CcPrevListProc      POINTER   ?                         ;Original list box window procedure
CcKey               CHR       CT_KEY_MAX dup (?)        ;Key of the current (nested) block
CcLine              CHR       CC_LINE_MAX dup (?)       ;Editor line copy (FindLocal)
CcItemText          CHR       512 dup (?)               ;Text of a list item
CcEntry             POINTER   ?                         ;-> CTENTRY of the listed struct/union
CcShown             DWORD     ?                         ;Number of listed (filtered) members
CcPrefixLen         DWORD     ?                         ;Typed prefix length (highlighted)
CcCharW             DWORD     ?                         ;Character width of the list font
CcCharH             DWORD     ?                         ;Character height of the list font
CcItemH             DWORD     ?                         ;Row height
CcFootH             DWORD     ?                         ;Footer height
CcFont              HFONT     ?                         ;List font
CcBgBrush           HBRUSH    ?                         ;Background brush
CcBgColor           COLORREF  ?                         ;Color of CcBgBrush
CcMode              DWORD     ?                         ;CCM_xxx
CcMore              DWORD     ?                         ;CCM_API: more matches than CC_ITEMS_MAX
CcClassAtom         DWORD     ?                         ;Popup window class

.code

; ==================================================================================================
; Helper procedures
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  CcCopyLine
; Purpose:    Copy an editor line to CcLine without its comment. Optionally the following lines
;             are joined while a line ends with "\".
; Arguments:  Arg1: -> Editor.
;             Arg2: Line index.
;             Arg3: TRUE = join continuation lines.
; Return:     eax = Number of characters in CcLine.

CcCopyLine proc uses xbx xdi xsi pEditor:POINTER, dLineIndex:DWORD, dJoin:DWORD
  local dLine:DWORD, dQuote:DWORD, dLeft:DWORD, pLimit:POINTER

  lea xdi, CcLine
  lea xax, [xdi + sizeof(CHR)*(CC_LINE_MAX - 4)]
  mov pLimit, xax
  m2m dLine, dLineIndex, eax
  .while TRUE
    mov xbx, pEditor
    mov eax, dLine
    .break .if eax >= [xbx].$Obj(Editor).Lines.dCount
    OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, dLine
    mov xsi, [xax].$Obj(EditorLine).pBuffer
    m2m dLeft, [xax].$Obj(EditorLine).dLength, ecx
    .if xsi == NULL
      mov dLeft, 0
    .endif
    mov dQuote, 0
    .while dLeft != 0 && xdi < pLimit
      movzx eax, CHR ptr [xsi]
      .if dQuote != 0
        .if eax == dQuote
          mov dQuote, 0
        .endif
      .elseif eax == 22h || eax == 27h
        mov dQuote, eax
      .elseif eax == ";"
        .break                                          ;Comment
      .endif
      mov CHR ptr [xdi], ax
      add xsi, sizeof(CHR)
      add xdi, sizeof(CHR)
      dec dLeft
    .endw
    ;Trailing blanks
    lea xcx, CcLine
    .while xdi > xcx
      movzx eax, CHR ptr [xdi - sizeof(CHR)]
      .break .if eax != SPC && eax != TAB
      sub xdi, sizeof(CHR)
    .endw
    .break .if dJoin == FALSE || xdi == xcx
    .break .if CHR ptr [xdi - sizeof(CHR)] != "\"
    mov CHR ptr [xdi - sizeof(CHR)], SPC                ;"\" => blank
    inc dLine
  .endw
  mov CHR ptr [xdi], 0
  mov xax, xdi
  lea xcx, CcLine
  sub xax, xcx
  shr eax, 1
  ret
CcCopyLine endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CcFindParam
; Purpose:    Find "name[dim]:type" in a comma separated list (local line, proc arguments).
;             Segments without such an item (e.g. "uses xbx xsi") are skipped.
; Arguments:  Arg1: -> List (ZTC).
;             Arg2: -> Name characters.
;             Arg3: Name length.
; Return:     xax -> Type identifier or NULL, ecx = Type length.

CcFindParam proc uses xbx xdi xsi pList:POINTER, pName:POINTER, dNameLen:DWORD
  local pSeg:POINTER, pColon:POINTER

  mov xsi, pList
  .while CHR ptr [xsi] != 0
    mov pSeg, xsi
    ;Segment end and the last ":" in it
    mov pColon, NULL
    .while CHR ptr [xsi] != 0 && CHR ptr [xsi] != ","
      .if CHR ptr [xsi] == ":"
        mov pColon, xsi
      .endif
      add xsi, sizeof(CHR)
    .endw
    mov xdi, pColon
    .if xdi != NULL
      ;Name in front of ":" (blanks and [dim] skipped)
      .while xdi > pSeg && (CHR ptr [xdi - sizeof(CHR)] == SPC || CHR ptr [xdi - sizeof(CHR)] == TAB)
        sub xdi, sizeof(CHR)
      .endw
      .if xdi > pSeg && CHR ptr [xdi - sizeof(CHR)] == "]"
        .while xdi > pSeg && CHR ptr [xdi - sizeof(CHR)] != "["
          sub xdi, sizeof(CHR)
        .endw
        .if xdi > pSeg
          sub xdi, sizeof(CHR)                          ;"["
        .endif
      .endif
      mov xbx, xdi                                      ;xbx -> Name end
      .while xdi > pSeg
        movzx eax, CHR ptr [xdi - sizeof(CHR)]
        invoke CtIsIdent, eax
        .break .if eax == FALSE
        sub xdi, sizeof(CHR)
      .endw
      mov xax, xbx
      sub xax, xdi
      shr eax, 1
      .if eax == dNameLen && eax != 0
        invoke CtCompare, xdi, pName, dNameLen, TRUE
        .if eax != FALSE
          ;Type behind ":"
          mov xax, pColon
          add xax, sizeof(CHR)
          invoke CtSkipBlanks, xax
          mov xbx, xax
          invoke CtIdentLen, xbx
          mov ecx, eax
          mov xax, xbx
          ret
        .endif
      .endif
    .endif
    .break .if CHR ptr [xsi] == 0
    add xsi, sizeof(CHR)                                ;Skip ","
  .endw
  xor eax, eax
  xor ecx, ecx
  ret
CcFindParam endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CcKindLen
; Purpose:    Length of "struct" or "union" at the beginning of a structure value.
; Arguments:  Arg1: -> Value.
; Return:     eax = 6, 5 or 0 (no structure).

CcKindLen proc pValue:POINTER
  invoke CtCompare, pValue, $OfsCStr("struct"), 6, TRUE
  .if eax != FALSE
    mov eax, 6
    ret
  .endif
  invoke CtCompare, pValue, $OfsCStr("union"), 5, TRUE
  .if eax != FALSE
    mov eax, 5
  .endif
  ret
CcKindLen endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CcIsNested
; Purpose:    Check if a member type is "struct" or "union" (nested block).
; Arguments:  Arg1: -> Type.
;             Arg2: Type length.
; Return:     eax = TRUE if it is.

CcIsNested proc pType:POINTER, dTypeLen:DWORD
  xor eax, eax
  .if dTypeLen == 6
    invoke CtCompare, pType, $OfsCStr("struct"), 6, TRUE
  .elseif dTypeLen == 5
    invoke CtCompare, pType, $OfsCStr("union"), 5, TRUE
  .endif
  ret
CcIsNested endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CcKeyAppend
; Purpose:    Append ".Name" to CcKey.
; Arguments:  Arg1: Current key length.
;             Arg2: -> Name characters.
;             Arg3: Name length.
; Return:     eax = New key length or 0 if it doesn't fit.

CcKeyAppend proc uses xdi xsi dKeyLen:DWORD, pName:POINTER, dNameLen:DWORD
  mov eax, dKeyLen
  add eax, dNameLen
  inc eax
  .if eax >= CT_KEY_MAX
    xor eax, eax
    ret
  .endif
  lea xdi, CcKey
  mov ecx, dKeyLen
  lea xdi, [xdi + sizeof(CHR)*xcx]
  mov CHR ptr [xdi], "."
  add xdi, sizeof(CHR)
  mov xsi, pName
  mov ecx, dNameLen
  .while ecx != 0
    mov dx, CHR ptr [xsi]
    mov CHR ptr [xdi], dx
    add xsi, sizeof(CHR)
    add xdi, sizeof(CHR)
    dec ecx
  .endw
  ret
CcKeyAppend endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CcKeySet
; Purpose:    Copy the key of a CTENTRY to CcKey.
; Arguments:  Arg1: -> CTENTRY.
; Return:     eax = Key length or 0 if it doesn't fit.

CcKeySet proc uses xdi xsi pEntry:POINTER
  mov xax, pEntry
  mov ecx, [xax].CTENTRY.dKeyLen
  mov xsi, [xax].CTENTRY.pKey
  .if ecx >= CT_KEY_MAX
    xor eax, eax
    ret
  .endif
  mov eax, ecx
  lea xdi, CcKey
  .while ecx != 0
    mov dx, CHR ptr [xsi]
    mov CHR ptr [xdi], dx
    add xsi, sizeof(CHR)
    add xdi, sizeof(CHR)
    dec ecx
  .endw
  ret
CcKeySet endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CcIsPtr
; Purpose:    Check if a type starts with the "ptr" keyword.
; Arguments:  Arg1: -> Type.
;             Arg2: Type length (a ZTC terminated type may pass any value >= 4).
; Return:     eax = TRUE if it does.

CcIsPtr proc pType:POINTER, dTypeLen:DWORD
  xor eax, eax
  .if dTypeLen >= 3
    invoke CtCompare, pType, $OfsCStr("ptr"), 3, FALSE
    .if eax != FALSE && dTypeLen != 3
      mov xcx, pType
      movzx ecx, CHR ptr [xcx + 3*sizeof(CHR)]
      .if ecx != SPC && ecx != TAB && ecx != 0
        xor eax, eax
      .endif
    .endif
  .endif
  ret
CcIsPtr endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CcTypeKind
; Purpose:    Classify a member type for the badge of the list.
; Arguments:  Arg1: -> Type.
;             Arg2: Type length.
; Return:     eax = CCK_xxx.

CcTypeKind proc uses xbx xsi pType:POINTER, dTypeLen:DWORD
  local pName:POINTER, dLen:DWORD, dDepth:DWORD

  ;Named nested block
  invoke CcIsNested, pType, dTypeLen
  .if eax != FALSE
    mov eax, CCK_STRUCT
    .if dTypeLen == 5
      mov eax, CCK_UNION
    .endif
    ret
  .endif
  ;Array
  xor ecx, ecx
  mov xdx, pType
  .while ecx < dTypeLen
    .if CHR ptr [xdx + sizeof(CHR)*xcx] == "["
      mov eax, CCK_ARRAY
      ret
    .endif
    inc ecx
  .endw
  ;Pointer
  invoke CcIsPtr, pType, dTypeLen
  .if eax != FALSE
    mov eax, CCK_PTR
    ret
  .endif
  ;Named type: struct/union or a typedef (followed)
  m2m pName, pType, xax
  m2m dLen, dTypeLen, eax
  mov dDepth, 0
  .while dLen != 0
    OCall $ObjTmpl(Application).Tips::CodeTips.FindStruct, pName, dLen, FALSE
    .break .if xax == NULL
    mov xbx, xax
    invoke CcKindLen, [xbx].CTENTRY.pValue
    .if eax == 6
      mov eax, CCK_STRUCT
      ret
    .elseif eax == 5
      mov eax, CCK_UNION
      ret
    .endif
    invoke CtCompare, [xbx].CTENTRY.pValue, $OfsCStr("alias:"), 6, TRUE
    .break .if eax == FALSE
    mov xsi, [xbx].CTENTRY.pValue
    add xsi, 6*sizeof(CHR)
    invoke CtSkipBlanks, xsi
    invoke CcIsPtr, xax, 4
    .if eax != FALSE
      mov eax, CCK_PTR                                  ;Pointer typedef
      ret
    .endif
    inc dDepth
    .break .if dDepth > CT_ALIAS_DEPTH
    invoke CtAliasTarget, [xbx].CTENTRY.pValue, addr dLen
    mov pName, xax
  .endw
  mov eax, CCK_FIELD
  ret
CcTypeKind endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CcAppendSep
; Purpose:    Append the footer separator " · ".
; Arguments:  Arg1: -> Destination.
; Return:     xax -> New ZTC position.

CcAppendSep proc pDest:POINTER
  mov xax, pDest
  mov CHR ptr [xax], SPC
  mov CHR ptr [xax + sizeof(CHR)], 0B7h                 ;Middle dot
  mov CHR ptr [xax + 2*sizeof(CHR)], SPC
  mov CHR ptr [xax + 3*sizeof(CHR)], 0
  add xax, 3*sizeof(CHR)
  ret
CcAppendSep endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CcFootText
; Purpose:    Build the footer text, e.g. "RECT · struct · 4 members" or "... · 2 of 4 members".
; Arguments:  Arg1: -> Buffer (CT_KEY_MAX + 64 characters).
; Return:     eax = Number of characters.

CcFootText proc uses xbx xdi xsi pBuffer:POINTER
  local cNum[16]:CHR

  mov xdi, pBuffer
  .if CcMode == CCM_API
    invoke StrECopy, xdi, $OfsCStr("invoke")
    invoke CcAppendSep, xax
    mov xdi, xax
    mov eax, CcShown
    .if eax != CcCount
      invoke dword2dec, addr cNum, CcShown
      invoke StrECopy, xdi, addr cNum
      mov xdi, xax
      invoke AppTrStr, $OfsCStr(" of ")
      invoke StrECopy, xdi, xax
      mov xdi, xax
    .endif
    invoke dword2dec, addr cNum, CcCount
    invoke StrECopy, xdi, addr cNum
    .if CcMore != FALSE
      invoke StrECopy, xax, $OfsCStr("+")
    .endif
    mov xdi, xax
    invoke AppTrStr, $OfsCStr(" matches")
    invoke StrECopy, xdi, xax
    sub xax, pBuffer
    shr eax, 1
    ret
  .endif
  mov xbx, CcEntry
  .if xbx != NULL
    mov ecx, [xbx].CTENTRY.dKeyLen
    .if ecx > CT_KEY_MAX - 1
      mov ecx, CT_KEY_MAX - 1
    .endif
    mov xsi, [xbx].CTENTRY.pKey
    .while ecx != 0
      movzx eax, CHR ptr [xsi]
      .break .if eax == 0
      mov CHR ptr [xdi], ax
      add xsi, sizeof(CHR)
      add xdi, sizeof(CHR)
      dec ecx
    .endw
    invoke CcAppendSep, xdi
    mov xdi, xax
    invoke CcKindLen, [xbx].CTENTRY.pValue
    .if eax == 5
      invoke StrECopy, xdi, $OfsCStr("union")
    .else
      invoke StrECopy, xdi, $OfsCStr("struct")
    .endif
    invoke CcAppendSep, xax
    mov xdi, xax
  .endif
  mov eax, CcShown
  .if eax != CcCount
    invoke dword2dec, addr cNum, CcShown
    invoke StrECopy, xdi, addr cNum
    mov xdi, xax
    invoke AppTrStr, $OfsCStr(" of ")
    invoke StrECopy, xdi, xax
    mov xdi, xax
  .endif
  invoke dword2dec, addr cNum, CcCount
  invoke StrECopy, xdi, addr cNum
  mov xdi, xax
  .if CcCount != 1
    invoke AppTrStr, $OfsCStr(" members")
  .else
    invoke AppTrStr, $OfsCStr(" member")
  .endif
  invoke StrECopy, xdi, xax
  sub xax, pBuffer
  shr eax, 1                                            ;sizeof(CHR) = 2
  ret
CcFootText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CcIsInvokeBefore
; Purpose:    Check if "invoke" or "$invoke(" stands in front of a name.
; Arguments:  Arg1: -> Line characters.
;             Arg2: Char index of the name.
; Return:     eax = TRUE if it does.

CcIsInvokeBefore proc uses xbx xsi pText:POINTER, dStart:DWORD
  mov xsi, pText
  mov ebx, dStart
  .while ebx != 0 && (CHR ptr [xsi + sizeof(CHR)*xbx - sizeof(CHR)] == SPC || \
                      CHR ptr [xsi + sizeof(CHR)*xbx - sizeof(CHR)] == TAB)
    dec ebx
  .endw
  .if ebx != 0 && CHR ptr [xsi + sizeof(CHR)*xbx - sizeof(CHR)] == "("
    dec ebx
    .while ebx != 0 && (CHR ptr [xsi + sizeof(CHR)*xbx - sizeof(CHR)] == SPC || \
                        CHR ptr [xsi + sizeof(CHR)*xbx - sizeof(CHR)] == TAB)
      dec ebx
    .endw
  .endif
  .if ebx < 6
    xor eax, eax
    ret
  .endif
  sub ebx, 6
  lea xax, [xsi + sizeof(CHR)*xbx]
  invoke CtCompare, xax, $OfsCStr("invoke"), 6, FALSE
  .if eax != FALSE && ebx != 0
    movzx ecx, CHR ptr [xsi + sizeof(CHR)*xbx - sizeof(CHR)]
    .if ecx != "$"
      invoke CtIsIdent, ecx
      .if eax != FALSE
        xor eax, eax                                    ;Part of a longer name
      .else
        mov eax, TRUE
      .endif
    .endif
  .endif
  ret
CcIsInvokeBefore endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CcAddApi
; Purpose:    Add an API, proc or proto to CcItems (names are added once).
; Arguments:  Arg1: -> CTENTRY.
;             Arg2: Name length (shorter than the key for A/W pairs).
;             Arg3: CCK_API or CCK_PROC.
; Return:     Nothing.

CcAddApi proc uses xbx xdi xsi pEntry:POINTER, dNameLen:DWORD, dKind:DWORD
  mov xbx, pEntry

  ;Already listed?
  lea xdi, CcItems
  xor esi, esi
  .while esi < CcCount
    mov eax, [xdi].CCITEM.dNameLen
    .if eax == dNameLen
      invoke CtCompare, [xdi].CCITEM.pName, [xbx].CTENTRY.pKey, dNameLen, TRUE
      .if eax != FALSE
        ret
      .endif
    .endif
    add xdi, sizeof(CCITEM)
    inc esi
  .endw
  .if CcCount >= CC_ITEMS_MAX
    mov CcMore, TRUE
    ret
  .endif
  m2m [xdi].CCITEM.pName, [xbx].CTENTRY.pKey, xax
  m2m [xdi].CCITEM.dNameLen, dNameLen, eax
  m2m [xdi].CCITEM.pType, [xbx].CTENTRY.pValue, xax
  invoke StrLength, [xbx].CTENTRY.pValue
  .if eax > CC_API_TYPE_MAX
    mov eax, CC_API_TYPE_MAX
  .endif
  mov [xdi].CCITEM.dTypeLen, eax
  .if eax > CcTypeW
    mov CcTypeW, eax
  .endif
  m2m [xdi].CCITEM.dKind, dKind, eax
  mov eax, dNameLen
  .if eax > CcNameW
    mov CcNameW, eax
  .endif
  inc CcCount
  ret
CcAddApi endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CcCollectApi
; Purpose:    Collect the procs/protos of the project and the APIs of ADE_WinAPI.adelst starting with
;             a prefix (case-insensitive). A/W pairs are listed once without the suffix.
; Arguments:  Arg1: -> Prefix characters.
;             Arg2: Prefix length.
; Return:     Nothing.

CcCollectApi proc uses xbx xdi xsi pPrefix:POINTER, dLen:DWORD
  local dIdx:DWORD, dEnt:DWORD, dNameLen:DWORD, dLast:DWORD

  mov CcCount, 0
  mov CcNameW, 0
  mov CcTypeW, 0
  mov CcMore, FALSE
  lea xsi, $ObjTmpl(Application).Tips

  ;Project procs and protos
  mov dIdx, 0
  .while TRUE
    mov eax, dIdx
    .break .if eax >= [xsi].$Obj(CodeTips).Files.dCount
    OCall [xsi].$Obj(CodeTips).Files::Collection.ItemAt, dIdx
    .if xax != NULL
      mov xbx, [xax].$Obj(CodeTipFile).pEntries
      m2m dEnt, [xax].$Obj(CodeTipFile).dCount, ecx
      .while dEnt != 0 && xbx != NULL
        mov eax, [xbx].CTENTRY.dKind
        .if eax == CTK_API || eax == CTK_PROTO
          mov eax, [xbx].CTENTRY.dKeyLen
          .if eax >= dLen
            invoke CtCompare, [xbx].CTENTRY.pKey, pPrefix, dLen, FALSE
            .if eax != FALSE
              invoke CcAddApi, xbx, [xbx].CTENTRY.dKeyLen, CCK_PROC
            .endif
          .endif
        .endif
        add xbx, sizeof(CTENTRY)
        dec dEnt
      .endw
    .endif
    inc dIdx
  .endw

  ;Windows APIs
  mov xbx, [xsi].$Obj(CodeTips).ApiList.pEntries
  m2m dEnt, [xsi].$Obj(CodeTips).ApiList.dCount, eax
  .while dEnt != 0 && xbx != NULL && CcMore == FALSE
    mov eax, [xbx].CTENTRY.dKeyLen
    .if eax >= dLen
      invoke CtCompare, [xbx].CTENTRY.pKey, pPrefix, dLen, FALSE
      .if eax != FALSE
        mov ecx, [xbx].CTENTRY.dKeyLen
        mov dNameLen, ecx
        mov xax, [xbx].CTENTRY.pKey
        movzx eax, CHR ptr [xax + sizeof(CHR)*xcx - sizeof(CHR)]
        mov dLast, eax
        .if (eax == "A" || eax == "W") && ecx > 1 && ecx < CT_KEY_MAX
          ;Is there the other variant?
          lea xdi, CtKey
          push xsi
          mov xsi, [xbx].CTENTRY.pKey
          rep movsw
          pop xsi
          .if dLast == "A"
            mov CHR ptr [xdi - sizeof(CHR)], "W"
          .else
            mov CHR ptr [xdi - sizeof(CHR)], "A"
          .endif
          OCall [xsi].$Obj(CodeTips).ApiList::CodeTipList.Find, addr CtKey, dNameLen, TRUE, CTK_LIST
          .if xax != NULL
            .if dLast == "A"
              mov dNameLen, 0                           ;Listed with the W variant
            .else
              dec dNameLen                              ;Without the suffix
            .endif
          .endif
        .endif
        mov eax, dNameLen
        .if eax >= dLen && eax != 0
          invoke CcAddApi, xbx, dNameLen, CCK_API
        .endif
      .endif
    .endif
    add xbx, sizeof(CTENTRY)
    dec dEnt
  .endw
  ret
CcCollectApi endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CcDrawItem
; Purpose:    Draw a list row: kind badge, member name (typed prefix highlighted) and type.
; Arguments:  Arg1: -> DRAWITEMSTRUCT.
; Return:     Nothing.

CcDrawItem proc uses xbx xdi xsi pDIS:POINTER
  local hDC:HDC, Rect:RECT, hBrush:HBRUSH, hPrvBrush:HBRUSH, hPrvPen:HPEN, hPrvFont:HFONT
  local dPosX:DWORD, dPosY:DWORD, dTextColor:DWORD, dTypeColor:DWORD, pText:POINTER, dCount:DWORD
  local cBadge[2]:CHR

  mov xbx, pDIS
  .if [xbx].DRAWITEMSTRUCT.itemID == -1
    ret
  .endif
  test [xbx].DRAWITEMSTRUCT.itemAction, ODA_DRAWENTIRE or ODA_SELECT
  .if ZERO?
    ret
  .endif
  mov xax, [xbx].DRAWITEMSTRUCT.itemData
  .if eax >= CcCount
    ret
  .endif
  mov ecx, sizeof(CCITEM)
  mul ecx
  lea xsi, CcItems
  add xsi, xax                                          ;xsi -> CCITEM
  m2m hDC, [xbx].DRAWITEMSTRUCT.hDC, xax

  ;Background
  lea xdi, [xbx].DRAWITEMSTRUCT.rcItem
  test [xbx].DRAWITEMSTRUCT.itemState, ODS_SELECTED
  .if !ZERO?
    invoke CreateSolidBrush, CtClr.dSelBack
    mov hBrush, xax
    invoke FillRect, hDC, xdi, hBrush
    invoke DeleteObject, hBrush
    m2m dTextColor, CtClr.dSelText, eax
    m2m dTypeColor, CtClr.dSelText, eax
  .else
    invoke FillRect, hDC, xdi, CcBgBrush
    m2m dTextColor, CtClr.dText, eax
    m2m dTypeColor, CtClr.dType, eax
  .endif
  invoke SelectObject, hDC, CcFont
  mov hPrvFont, xax
  invoke SetBkMode, hDC, TRANSPARENT

  ;Badge: square of the font height, vertically centered
  mov eax, [xbx].DRAWITEMSTRUCT.rcItem.left
  add eax, CC_PAD_LEFT
  mov Rect.left, eax
  add eax, CcCharH
  mov Rect.right, eax
  mov eax, CcItemH
  sub eax, CcCharH
  shr eax, 1
  add eax, [xbx].DRAWITEMSTRUCT.rcItem.top
  mov Rect.top, eax
  mov dPosY, eax
  add eax, CcCharH
  mov Rect.bottom, eax
  mov edi, [xsi].CCITEM.dKind
  .if edi > CCK_PROC
    mov edi, CCK_FIELD
  .endif
  .if edi == CCK_STRUCT
    mov eax, CtClr.dBadgeStruct
  .elseif edi == CCK_UNION
    mov eax, CtClr.dBadgeProc
  .elseif edi == CCK_ARRAY
    mov eax, CtClr.dBadgeApi
  .elseif edi == CCK_PTR
    mov eax, CtClr.dBadgeIfc
  .elseif edi == CCK_API
    mov eax, CtClr.dBadgeApi
  .elseif edi == CCK_PROC
    mov eax, CtClr.dBadgeProc
  .else
    mov eax, CtClr.dBadgeInh
  .endif
  invoke CreateSolidBrush, eax
  mov hBrush, xax
  invoke SelectObject, hDC, hBrush
  mov hPrvBrush, xax
  invoke GetStockObject, NULL_PEN
  invoke SelectObject, hDC, xax
  mov hPrvPen, xax
  mov eax, Rect.right
  inc eax                                               ;NULL_PEN: right/bottom are excluded
  mov ecx, Rect.bottom
  inc ecx
  mov dPosX, eax
  mov dCount, ecx
  invoke RoundRect, hDC, Rect.left, Rect.top, dPosX, dCount, 4, 4
  invoke SelectObject, hDC, hPrvPen
  invoke SelectObject, hDC, hPrvBrush
  invoke DeleteObject, hBrush
  lea xcx, CcBadgeChar
  mov eax, [xcx + sizeof(DWORD)*xdi]
  mov cBadge[0], ax
  mov cBadge[sizeof(CHR)], 0
  invoke SetTextColor, hDC, CtClr.dBadgeText
  invoke DrawText, hDC, addr cBadge, 1, addr Rect, DT_CENTER or DT_VCENTER or DT_SINGLELINE or DT_NOPREFIX

  ;Name: typed prefix in the match color, the rest in the text color
  mov eax, Rect.right
  add eax, CC_PAD_BADGE
  mov dPosX, eax
  mov edi, CcPrefixLen
  .if edi > [xsi].CCITEM.dNameLen
    mov edi, [xsi].CCITEM.dNameLen
  .endif
  .if edi != 0
    invoke SetTextColor, hDC, CtClr.dMatch
    invoke TextOut, hDC, dPosX, dPosY, [xsi].CCITEM.pName, edi
  .endif
  mov eax, [xsi].CCITEM.dNameLen
  sub eax, edi
  mov dCount, eax
  mov xax, [xsi].CCITEM.pName
  lea xax, [xax + sizeof(CHR)*xdi]
  mov pText, xax
  mov eax, edi
  mul CcCharW
  add eax, dPosX
  mov Rect.left, eax                                    ;Rect.left = x of the name rest
  invoke SetTextColor, hDC, dTextColor
  invoke TextOut, hDC, Rect.left, dPosY, pText, dCount

  ;Type column
  mov eax, CcNameW
  add eax, 2
  mul CcCharW
  add dPosX, eax
  invoke SetTextColor, hDC, dTypeColor
  invoke TextOut, hDC, dPosX, dPosY, [xsi].CCITEM.pType, [xsi].CCITEM.dTypeLen

  invoke SelectObject, hDC, hPrvFont
  ret
CcDrawItem endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CcPaint
; Purpose:    Paint the popup frame and the footer (the list box covers the rest).
; Arguments:  Arg1: Popup HWND.
; Return:     Nothing.

CcPaint proc uses xbx hWnd:HWND
  local PS:PAINTSTRUCT, Rect:RECT, FootRect:RECT, hBrush:HBRUSH, hPrvFont:HFONT
  local dPosX:DWORD, dPosY:DWORD, dCount:DWORD, cFoot[CT_KEY_MAX + 64]:CHR

  invoke BeginPaint, hWnd, addr PS
  mov xbx, xax                                          ;xbx = HDC
  invoke GetClientRect, hWnd, addr Rect
  invoke FillRect, xbx, addr Rect, CcBgBrush

  ;Footer area
  mov eax, Rect.left
  inc eax
  mov FootRect.left, eax
  mov eax, Rect.right
  dec eax
  mov FootRect.right, eax
  mov eax, Rect.bottom
  dec eax
  mov FootRect.bottom, eax
  sub eax, CcFootH
  mov FootRect.top, eax
  invoke CreateSolidBrush, CtClr.dFootBack
  mov hBrush, xax
  invoke FillRect, xbx, addr FootRect, hBrush
  invoke DeleteObject, hBrush

  ;Separator and frame
  invoke CreateSolidBrush, CtClr.dBorder
  mov hBrush, xax
  invoke FrameRect, xbx, addr Rect, hBrush
  mov eax, FootRect.top
  mov FootRect.bottom, eax
  dec eax
  mov FootRect.top, eax
  invoke FillRect, xbx, addr FootRect, hBrush
  invoke DeleteObject, hBrush

  ;Footer text
  invoke SelectObject, xbx, CcFont
  mov hPrvFont, xax
  invoke SetBkMode, xbx, TRANSPARENT
  invoke SetTextColor, xbx, CtClr.dFootText
  invoke CcFootText, addr cFoot
  mov dCount, eax
  mov eax, Rect.left
  add eax, 1 + CC_PAD_LEFT
  mov dPosX, eax
  mov eax, CcFootH
  sub eax, CcCharH
  shr eax, 1
  add eax, FootRect.bottom
  mov dPosY, eax
  invoke TextOut, xbx, dPosX, dPosY, addr cFoot, dCount
  invoke SelectObject, xbx, hPrvFont

  invoke EndPaint, hWnd, addr PS
  ret
CcPaint endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CcPopupProc
; Purpose:    Window procedure of the popup that holds the owner drawn list box and the footer.
;             It never activates.
; Arguments:  Window procedure arguments.
; Return:     Message result.

CcPopupProc proc hWnd:HWND, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_MOUSEACTIVATE
    mov eax, MA_NOACTIVATE
    ret
  .elseif uMsg == WM_DRAWITEM
    invoke CcDrawItem, lParam
    mov eax, TRUE
    ret
  .elseif uMsg == WM_MEASUREITEM
    mov xax, lParam
    mov ecx, CcItemH
    .if ecx == 0
      mov ecx, 16
    .endif
    mov [xax].MEASUREITEMSTRUCT.itemHeight, ecx
    mov eax, TRUE
    ret
  .elseif uMsg == WM_CTLCOLORLISTBOX
    mov xax, wParam
    invoke SetBkColor, xax, CtClr.dBack
    mov xax, CcBgBrush
    ret
  .elseif uMsg == WM_ERASEBKGND
    mov eax, 1
    ret
  .elseif uMsg == WM_PAINT
    invoke CcPaint, hWnd
    xor eax, eax
    ret
  .endif
  invoke DefWindowProc, hWnd, uMsg, wParam, lParam
  ret
CcPopupProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CcCollect
; Purpose:    Add the members of a structure value to CcItems. Anonymous nested blocks are
;             flattened (their key is CcKey + ".?n").
; Arguments:  Arg1: -> Value ("struct: ..." or "union: ...").
;             Arg2: Length of the block key in CcKey.
;             Arg3: Nesting depth.
; Return:     Nothing.

CcCollect proc uses xbx xdi xsi pValue:POINTER, dKeyLen:DWORD, dDepth:DWORD
  local pMem:POINTER, dMemLen:DWORD, pType:POINTER, dTypeLen:DWORD, dNewLen:DWORD, dSubDepth:DWORD
  local pSubValue:POINTER

  invoke CcKindLen, pValue
  .if eax == 0
    ret
  .endif
  mov xsi, pValue
  lea xsi, [xsi + sizeof(CHR)*xax]
  .if CHR ptr [xsi] == ":"
    add xsi, sizeof(CHR)
  .endif
  mov eax, dDepth
  inc eax
  mov dSubDepth, eax
  .while TRUE
    invoke CtNextMember, xsi, addr pMem, addr dMemLen, addr pType, addr dTypeLen
    .break .if xax == NULL
    mov xsi, xax
    .continue .if dMemLen == 0
    mov xcx, pMem
    .if CHR ptr [xcx] == "?"                            ;Anonymous nested block
      invoke CcIsNested, pType, dTypeLen
      .if eax != FALSE && dDepth < CC_NEST_MAX
        invoke CcKeyAppend, dKeyLen, pMem, dMemLen
        .if eax != 0
          mov dNewLen, eax
          OCall $ObjTmpl(Application).Tips::CodeTips.FindStruct, addr CcKey, dNewLen, TRUE
          .if xax != NULL
            mov xcx, [xax].CTENTRY.pValue
            mov pSubValue, xcx
            invoke CcCollect, pSubValue, dNewLen, dSubDepth
          .endif
        .endif
      .endif
      .continue
    .endif
    mov eax, CcCount
    .break .if eax >= CC_ITEMS_MAX
    mov ecx, sizeof(CCITEM)
    mul ecx
    lea xdi, CcItems
    add xdi, xax
    m2m [xdi].CCITEM.pName, pMem, xax
    m2m [xdi].CCITEM.dNameLen, dMemLen, eax
    m2m [xdi].CCITEM.pType, pType, xax
    m2m [xdi].CCITEM.dTypeLen, dTypeLen, eax
    invoke CcTypeKind, pType, dTypeLen
    mov [xdi].CCITEM.dKind, eax
    inc CcCount
    mov eax, dMemLen
    .if eax > CcNameW
      mov CcNameW, eax
    .endif
    mov eax, dTypeLen
    .if eax > CcTypeW
      mov CcTypeW, eax
    .endif
  .endw
  ret
CcCollect endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CcFindMember
; Purpose:    Find a member of a structure value, also inside anonymous nested blocks.
; Arguments:  Arg1: -> Value ("struct: ..." or "union: ...").
;             Arg2: Length of the block key in CcKey.
;             Arg3: -> Member name.
;             Arg4: Name length.
;             Arg5: Nesting depth.
; Return:     xax -> Member type or NULL, ecx = Type length.
;             CcKey/CcFoundKeyLen = key of the member (used for named nested blocks).

CcFindMember proc uses xbx xdi xsi pValue:POINTER, dKeyLen:DWORD, pName:POINTER, dNameLen:DWORD, \
                                   dDepth:DWORD
  local pMem:POINTER, dMemLen:DWORD, pType:POINTER, dTypeLen:DWORD, dNewLen:DWORD, dSubDepth:DWORD
  local pSubValue:POINTER

  invoke CcKindLen, pValue
  .if eax == 0
    jmp @@NotFound
  .endif
  mov xsi, pValue
  lea xsi, [xsi + sizeof(CHR)*xax]
  .if CHR ptr [xsi] == ":"
    add xsi, sizeof(CHR)
  .endif
  mov eax, dDepth
  inc eax
  mov dSubDepth, eax
  .while TRUE
    invoke CtNextMember, xsi, addr pMem, addr dMemLen, addr pType, addr dTypeLen
    .break .if xax == NULL
    mov xsi, xax
    .continue .if dMemLen == 0
    mov xcx, pMem
    .if CHR ptr [xcx] == "?"                            ;Anonymous nested block
      invoke CcIsNested, pType, dTypeLen
      .if eax != FALSE && dDepth < CC_NEST_MAX
        invoke CcKeyAppend, dKeyLen, pMem, dMemLen
        .if eax != 0
          mov dNewLen, eax
          OCall $ObjTmpl(Application).Tips::CodeTips.FindStruct, addr CcKey, dNewLen, TRUE
          .if xax != NULL
            mov xcx, [xax].CTENTRY.pValue
            mov pSubValue, xcx
            invoke CcFindMember, pSubValue, dNewLen, pName, dNameLen, dSubDepth
            .if xax != NULL
              ret                                       ;xax, ecx, CcKey set
            .endif
          .endif
        .endif
      .endif
      .continue
    .endif
    mov eax, dMemLen
    .if eax == dNameLen
      invoke CtCompare, pMem, pName, dNameLen, TRUE
      .if eax != FALSE
        invoke CcKeyAppend, dKeyLen, pMem, dMemLen
        mov CcFoundKeyLen, eax
        mov ecx, dTypeLen
        mov xax, pType
        ret
      .endif
    .endif
  .endw
@@NotFound:
  xor eax, eax
  xor ecx, ecx
  ret
CcFindMember endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CcListProc
; Purpose:    Subclass procedure of the list box: it must never take the focus or activate.
; Arguments:  Window procedure arguments.
; Return:     Message result.

CcListProc proc hWnd:HWND, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_GESTURENOTIFY || uMsg == WM_GESTURE
    invoke TouchCcMsg, hWnd, uMsg, wParam, lParam      ;Pan, swipe (ADE_Touch.inc)
    .if eax != FALSE
      xor eax, eax
      ret
    .endif
  .elseif uMsg == WM_MOUSEACTIVATE
    mov eax, MA_NOACTIVATE
    ret
  .elseif uMsg == WM_LBUTTONDOWN || uMsg == WM_LBUTTONDBLCLK
    ;Select without the default handling (it would set the focus to the list box)
    invoke SendMessage, hWnd, LB_ITEMFROMPOINT, 0, lParam
    .if eax < 10000h                                    ;HIWORD = 0 => inside the client area
      and eax, 0FFFFh
      invoke SendMessage, hWnd, LB_SETCURSEL, eax, 0
      .if uMsg == WM_LBUTTONDBLCLK
        OCall $ObjTmpl(Application).Compl::CodeComplete.Commit
      .else
        invoke TouchIsTouchMsg
        .if eax != FALSE
          OCall $ObjTmpl(Application).Compl::CodeComplete.Commit   ;Tap: insert at once
        .endif
      .endif
    .endif
    xor eax, eax
    ret
  .endif
  invoke CallWindowProc, CcPrevListProc, hWnd, uMsg, wParam, lParam
  ret
CcListProc endp

; ==================================================================================================
; CodeComplete implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     CodeComplete.Close
; Purpose:    Close the completion list.
; Arguments:  None.
; Return:     Nothing.

Method CodeComplete.Close, uses xsi
  SetObject xsi
  .if [xsi].hPopup != 0 && [xsi].dActive != FALSE
    invoke ShowWindow, [xsi].hPopup, SW_HIDE
  .endif
  mov [xsi].dActive, FALSE
  mov [xsi].pView, NULL
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CodeComplete.Commit
; Purpose:    Replace the typed prefix with the selected member.
; Arguments:  None.
; Return:     eax = TRUE if a member was inserted.

Method CodeComplete.Commit, uses xbx xdi xsi
  local dSel:DWORD, pName:POINTER, dNameLen:DWORD, dLine:DWORD, dStart:DWORD, dDelLen:DWORD
  local dActionGroup:DWORD, pLine:POINTER, dArgs:DWORD, dPos:DWORD, dApi:DWORD

  SetObject xsi
  xor eax, eax
  .if [xsi].dActive == FALSE
    ExitMethod
  .endif
  invoke SendMessage, [xsi].hList, LB_GETCURSEL, 0, 0
  .if eax == LB_ERR
    OCall xsi.Close
    xor eax, eax
    ExitMethod
  .endif
  mov dSel, eax
  invoke SendMessage, [xsi].hList, LB_GETITEMDATA, dSel, 0
  .if eax >= CcCount
    OCall xsi.Close
    xor eax, eax
    ExitMethod
  .endif
  mov ecx, sizeof(CCITEM)
  mul ecx
  lea xcx, CcItems
  add xcx, xax
  m2m pName, [xcx].CCITEM.pName, xax
  m2m dNameLen, [xcx].CCITEM.dNameLen, eax
  mov dArgs, FALSE                                      ;API list: the name gets ", "
  mov dApi, FALSE
  .if CcMode == CCM_API
    mov dApi, TRUE
    .if [xcx].CCITEM.dTypeLen != 0
      mov dArgs, TRUE
    .endif
  .endif

  mov xdi, [xsi].pView                                  ;xdi -> EditorView
  mov xbx, [xdi].$Obj(EditorView).pEditor               ;xbx -> Editor
  m2m dLine, [xsi].dLine, eax
  m2m dStart, [xsi].dStart, eax
  mov eax, [xdi].$Obj(EditorView).CaretLocation.dCharIndex
  sub eax, dStart
  mov dDelLen, eax
  OCall xsi.Close                                       ;Before CaretSet (Update)

  mov eax, dLine
  .if eax >= [xbx].$Obj(Editor).Lines.dCount
    xor eax, eax
    ExitMethod
  .endif
  mov dActionGroup, $32($OCall([xbx].$Obj(Editor).Actions::ActionCollection.GetNewActionGroup))
  OCall xbx::Editor.CreateSelAction, dActionGroup
  OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, dLine
  mov pLine, xax
  .if dDelLen != 0
    OCall pLine::EditorLine.CharDelete, dStart, dDelLen, dLine, dActionGroup
  .endif
  OCall pLine::EditorLine.CharInsert, dStart, dNameLen, pName, dLine, dActionGroup

  ;", " behind a name with arguments (an existing "," is skipped)
  mov eax, dStart
  add eax, dNameLen
  mov dPos, eax
  .if dArgs != FALSE
    mov xax, pLine
    mov ecx, dPos
    mov xdx, [xax].$Obj(EditorLine).pBuffer
    .if ecx < [xax].$Obj(EditorLine).dLength && xdx != NULL && CHR ptr [xdx + sizeof(CHR)*xcx] == ","
      inc dPos
      inc ecx
      .if ecx < [xax].$Obj(EditorLine).dLength && CHR ptr [xdx + sizeof(CHR)*xcx] == SPC
        inc dPos
      .endif
    .else
      OCall pLine::EditorLine.CharInsert, dPos, 2, $OfsCStr(", "), dLine, dActionGroup
      add dPos, 2
    .endif
  .endif

  mov eax, dPos
  mov [xdi].$Obj(EditorView).CaretLocation.dCharIndex, eax
  mov [xdi].$Obj(EditorView).dLockedCharIndex, -1
  OCall xdi::EditorView.CaretSet
  OCall xdi::EditorView.ScrollCaretInViewRight
  OCall xdi::EditorView.SelectBeginAtCaretLocation
  OCall xbx::Editor.ManageEditCmds
  mov xax, [xdi].$Obj(EditorView).pOwner
  invoke RedrawWindow, [xax].$Obj(EditorDisplay).hWnd, NULL, 0, RDW_ALLCHILDREN or RDW_INVALIDATE
  .if dApi != FALSE
    OCall $ObjTmpl(Application).Tips::CodeTips.TipUpdate, xdi, SPC   ;Argument tip
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CodeComplete.Done
; Purpose:    Finalize the CodeComplete object.
; Arguments:  None.
; Return:     Nothing.

Method CodeComplete.Done, uses xsi
  SetObject xsi
  OCall xsi.Close
  .if [xsi].hPopup != 0
    invoke IsWindow, [xsi].hPopup
    .if eax != FALSE
      invoke DestroyWindow, [xsi].hPopup                ;Also destroys the list box
    .endif
    mov [xsi].hPopup, 0
    mov [xsi].hList, 0
  .endif
  .if CcBgBrush != 0
    invoke DeleteObject, CcBgBrush
    mov CcBgBrush, 0
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CodeComplete.Fill
; Purpose:    Fill the list with the members matching the typed prefix, size and position it.
; Arguments:  None.
; Return:     Nothing.

Method CodeComplete.Fill, uses xbx xdi xsi
  local pPrefix:POINTER, dPrefix:DWORD, dSel:DWORD, dShown:DWORD, dIndex:DWORD, dItem:DWORD
  local dRows:DWORD, sdLineTop:SDWORD, pLineBeg:POINTER, pRes:POINTER
  local Pt:POINT, MonInfo:MONITORINFO, dWidth:DWORD, dHeight:DWORD, dListW:DWORD, dListH:DWORD
  local pIName:POINTER, dINameLen:DWORD, WC:WNDCLASSEX, cFoot[CT_KEY_MAX + 64]:CHR

  SetObject xsi
  mov xdi, [xsi].pView                                  ;xdi -> EditorView
  mov xbx, [xdi].$Obj(EditorView).pEditor
  m2m pRes, [xdi].$Obj(EditorView).pResources, xax

  ;Typed prefix
  mov eax, [xsi].dLine
  .if eax >= [xbx].$Obj(Editor).Lines.dCount
    jmp @@Close
  .endif
  OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, [xsi].dLine
  mov xcx, [xax].$Obj(EditorLine).pBuffer
  mov eax, [xsi].dStart
  lea xcx, [xcx + sizeof(CHR)*xax]
  mov pPrefix, xcx
  mov eax, [xdi].$Obj(EditorView).CaretLocation.dCharIndex
  sub eax, [xsi].dStart
  mov dPrefix, eax
  mov CcPrefixLen, eax

  ;Colors of the editor class and background brush
  invoke CtThemeLoad, pRes
  mov eax, CtClr.dBack
  .if CcBgBrush == 0 || eax != CcBgColor
    .if CcBgBrush != 0
      invoke DeleteObject, CcBgBrush
    .endif
    mov CcBgColor, eax
    invoke CreateSolidBrush, eax
    mov CcBgBrush, xax
  .endif

  ;Metrics of the list font
  mov xcx, pRes
  m2m CcFont, [xcx].$Obj(EditorResources).EditorTextRegular.hFont, xax
  m2m CcCharW, [xcx].$Obj(EditorResources).EditorTextRegular.FontMetric.x, eax
  m2m CcCharH, [xcx].$Obj(EditorResources).EditorTextRegular.FontMetric.y, eax
  mov eax, CcCharH
  add eax, CC_ROW_EXTRA
  mov CcItemH, eax
  mov eax, CcCharH
  add eax, CC_FOOT_EXTRA
  mov CcFootH, eax

  ;Popup window with the owner drawn list box
  .if [xsi].hPopup == 0
    .if CcClassAtom == 0
      mov WC.cbSize, sizeof(WNDCLASSEX)
      mov WC.style, CS_DROPSHADOW
      mov xax, offset CcPopupProc
      mov WC.lpfnWndProc, xax
      mov WC.cbClsExtra, 0
      mov WC.cbWndExtra, 0
      m2m WC.hInstance, hInstance, xax
      mov WC.hIcon, 0
      invoke LoadCursor, 0, IDC_ARROW
      mov WC.hCursor, xax
      mov WC.hbrBackground, 0
      mov WC.lpszMenuName, NULL
      mov xax, offset szCcPopupClass
      mov WC.lpszClassName, xax
      mov WC.hIconSm, 0
      invoke RegisterClassEx, addr WC
      .if eax == 0
        jmp @@Close
      .endif
      mov CcClassAtom, eax
    .endif
    invoke CreateWindowEx, WS_EX_TOOLWINDOW or WS_EX_NOACTIVATE, offset szCcPopupClass, NULL, \
                           WS_POPUP or WS_CLIPCHILDREN, 0, 0, 10, 10, \
                           $ObjTmpl(Application).hWnd, 0, hInstance, NULL
    .if xax == 0
      jmp @@Close
    .endif
    mov [xsi].hPopup, xax
    invoke CreateWindowEx, 0, $OfsCStr("LISTBOX"), NULL, \
                           WS_CHILD or WS_VISIBLE or WS_VSCROLL or LBS_NOTIFY or LBS_HASSTRINGS or \
                           LBS_NOINTEGRALHEIGHT or LBS_OWNERDRAWFIXED, 0, 0, 10, 10, \
                           [xsi].hPopup, 0, hInstance, NULL
    .if xax == 0
      invoke DestroyWindow, [xsi].hPopup
      mov [xsi].hPopup, 0
      jmp @@Close
    .endif
    mov [xsi].hList, xax
    mov [xsi].hListFont, 0
    invoke SetWindowLongPtr, [xsi].hList, GWLP_WNDPROC, offset CcListProc
    mov CcPrevListProc, xax
    invoke SetWindowTheme, [xsi].hList, $OfsCStr("DarkMode_Explorer"), NULL  ;Dark scroll bar
  .endif
  mov xax, CcFont
  .if xax != [xsi].hListFont
    mov [xsi].hListFont, xax
    invoke SendMessage, [xsi].hList, WM_SETFONT, xax, FALSE
  .endif
  invoke SendMessage, [xsi].hList, LB_SETITEMHEIGHT, 0, CcItemH

  ;Items (owner drawn from CcItems, the item data is the CcItems index)
  invoke SendMessage, [xsi].hList, WM_SETREDRAW, FALSE, 0
  invoke SendMessage, [xsi].hList, LB_RESETCONTENT, 0, 0
  mov dSel, -1
  mov dShown, 0
  mov dItem, 0
  .while TRUE
    mov eax, dItem
    .break .if eax >= CcCount
    mov ecx, sizeof(CCITEM)
    mul ecx
    lea xcx, CcItems
    add xax, xcx
    m2m pIName, [xax].CCITEM.pName, xcx
    m2m dINameLen, [xax].CCITEM.dNameLen, ecx
    .if dPrefix != 0
      mov eax, dINameLen
      .if eax < dPrefix
        inc dItem
        .continue
      .endif
      invoke CtCompare, pIName, pPrefix, dPrefix, FALSE
      .if eax == FALSE
        inc dItem
        .continue
      .endif
    .endif
    lea xax, CtText                                     ;CtCat writes to CtText
    mov pLineBeg, xax
    invoke CtCat, pLineBeg, pIName, dINameLen
    invoke SendMessage, [xsi].hList, LB_ADDSTRING, 0, pLineBeg
    .if SDWORD ptr eax >= 0
      mov dIndex, eax
      invoke SendMessage, [xsi].hList, LB_SETITEMDATA, dIndex, dItem
      .if dSel == -1
        m2m dSel, dIndex, eax
      .endif
      mov eax, dINameLen
      .if dPrefix != 0 && eax == dPrefix                ;Complete name typed => select it
        m2m dSel, dIndex, eax
      .endif
      inc dShown
    .endif
    inc dItem
  .endw
  invoke SendMessage, [xsi].hList, WM_SETREDRAW, TRUE, 0
  m2m CcShown, dShown, eax
  .if dShown == 0
    jmp @@Close
  .endif
  invoke SendMessage, [xsi].hList, LB_SETCURSEL, dSel, 0

  ;Size: frame, list rows (badge, name, 2 blanks, type), separator and footer
  mov eax, dShown
  .if eax > CC_LIST_LINES
    mov eax, CC_LIST_LINES
  .endif
  mov dRows, eax
  mul CcItemH
  mov dListH, eax
  mov eax, CcNameW
  add eax, CcTypeW
  add eax, 2
  mul CcCharW
  add eax, CC_PAD_LEFT + CC_PAD_BADGE + CC_PAD_RIGHT
  add eax, CcCharH                                      ;Badge
  mov dListW, eax
  mov eax, dShown
  .if eax > dRows
    invoke AdeMetric, SM_CXVSCROLL
    add dListW, eax
  .endif
  invoke CcFootText, addr cFoot                         ;The footer text must fit
  mul CcCharW
  add eax, CC_PAD_LEFT + CC_PAD_RIGHT
  .if eax > dListW
    mov dListW, eax
  .endif
  mov eax, dListW
  add eax, 2
  mov dWidth, eax
  mov eax, dListH
  add eax, CcFootH
  add eax, 3
  mov dHeight, eax

  ;Position below the caret line at the member column
  OCall xdi::EditorView.CaretVertIndex
  .if eax == -1
    jmp @@Close
  .endif
  inc eax
  mov xcx, pRes
  mul [xcx].$Obj(EditorResources).dLineHeight
  add eax, [xdi].$Obj(EditorView).TextRect.top
  mov Pt.y, eax
  invoke HorzIndex2Pos, xbx, [xsi].dStart, [xsi].dLine
  .if [xdi].$Obj(EditorView).pWrapTab != NULL
    mov Pt.x, eax
    invoke EvWrapCaretRow, xdi                          ;Word wrap: column of the row
    mov eax, Pt.x
    sub eax, ecx
  .endif
  sub eax, [xdi].$Obj(EditorView).FirstVisChar.dCharIndex
  .if SIGN?
    xor eax, eax
  .endif
  mov xcx, pRes
  mul [xcx].$Obj(EditorResources).EditorTextRegular.FontMetric.x
  add eax, [xdi].$Obj(EditorView).TextRect.left
  sub eax, CC_PAD_LEFT + CC_PAD_BADGE + 1               ;Member names under the typed name
  sub eax, CcCharH
  mov Pt.x, eax
  invoke ClientToScreen, [xdi].$Obj(EditorView).hWnd, addr Pt
  mov eax, Pt.y
  mov xcx, pRes
  sub eax, [xcx].$Obj(EditorResources).dLineHeight
  mov sdLineTop, eax

  ;Keep it on the monitor: above the line if there is no room below
  mov MonInfo.cbSize, sizeof(MONITORINFO)
  invoke MonitorFromWindow, [xdi].$Obj(EditorView).hWnd, MONITOR_DEFAULTTONEAREST
  mov xcx, xax
  invoke GetMonitorInfo, xcx, addr MonInfo
  .if eax != FALSE
    mov eax, Pt.y
    add eax, dHeight
    .if SDWORD ptr eax > MonInfo.rcWork.bottom
      mov eax, sdLineTop
      sub eax, dHeight
      mov Pt.y, eax
    .endif
    mov eax, Pt.x
    add eax, dWidth
    .if SDWORD ptr eax > MonInfo.rcWork.right
      mov eax, MonInfo.rcWork.right
      sub eax, dWidth
      mov Pt.x, eax
    .endif
    mov eax, MonInfo.rcWork.left
    .if SDWORD ptr Pt.x < eax
      mov Pt.x, eax
    .endif
  .endif
  invoke MoveWindow, [xsi].hList, 1, 1, dListW, dListH, TRUE
  invoke SetWindowPos, [xsi].hPopup, HWND_TOP, Pt.x, Pt.y, dWidth, dHeight, \
                       SWP_NOACTIVATE or SWP_SHOWWINDOW
  invoke InvalidateRect, [xsi].hPopup, NULL, FALSE      ;Footer
  OCall $ObjTmpl(Application).Tips::CodeTips.TipHide   ;No tooltip over the list
  ExitMethod

@@Close:
  OCall xsi.Close
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CodeComplete.FindLocal
; Purpose:    Find the declared type of a local or argument of the proc/Method at the caret.
; Arguments:  Arg1: -> EditorView.
;             Arg2: -> Name characters.
;             Arg3: Name length.
; Return:     xax -> Type identifier (in CcLine) or NULL, ecx = Type length.

Method CodeComplete.FindLocal, uses xbx xdi xsi, pView:POINTER, pName:POINTER, dNameLen:DWORD
  local pEditor:POINTER, dLine:DWORD, dStop:DWORD, pT1:POINTER, dT1:DWORD, pT2:POINTER, dT2:DWORD
  local pAfterT1:POINTER

  mov xax, pView
  m2m pEditor, [xax].$Obj(EditorView).pEditor, xcx
  mov ecx, [xax].$Obj(EditorView).CaretLocation.dLineIndex
  mov dLine, ecx
  xor eax, eax
  .if ecx > CC_SCAN_LINES
    lea eax, [ecx - CC_SCAN_LINES]
  .endif
  mov dStop, eax

  .while TRUE
    invoke CcCopyLine, pEditor, dLine, FALSE
    invoke CtSkipBlanks, addr CcLine
    mov pT1, xax
    invoke CtIdentLen, pT1
    mov dT1, eax
    .if eax != 0
      mov xcx, pT1
      lea xax, [xcx + sizeof(CHR)*xax]
      invoke CtSkipBlanks, xax
      mov pAfterT1, xax
      mov pT2, xax
      invoke CtIdentLen, pT2
      mov dT2, eax

      ;local a:T, b[n]:T, ...
      invoke CtKw, pT1, dT1, $OfsCStr("local")
      .if eax != FALSE
        invoke CcCopyLine, pEditor, dLine, TRUE         ;With continuation lines
        invoke CtSkipBlanks, addr CcLine
        add xax, 5*sizeof(CHR)                          ;Behind "local"
        invoke CcFindParam, xax, pName, dNameLen
        .if xax != NULL
          ExitMethod                                    ;xax, ecx
        .endif
      .else
        ;Start of the proc/Method: its arguments, then stop
        invoke CtKw, pT2, dT2, $OfsCStr("proc")
        mov ebx, eax
        invoke CtKw, pT1, dT1, $OfsCStr("Method")
        .if eax != FALSE || ebx != FALSE
          mov edi, eax                                  ;edi = Method
          invoke CcCopyLine, pEditor, dLine, TRUE
          invoke CtSkipBlanks, addr CcLine
          mov xsi, xax
          .if edi != FALSE
            ;Method Obj.Name, uses ..., a:T => behind the first ","
            .while CHR ptr [xsi] != 0 && CHR ptr [xsi] != ","
              add xsi, sizeof(CHR)
            .endw
          .else
            ;Name proc ... a:T => behind "proc"
            invoke CtIdentLen, xsi
            lea xsi, [xsi + sizeof(CHR)*xax]
            invoke CtSkipBlanks, xsi
            lea xsi, [xax + 4*sizeof(CHR)]
          .endif
          invoke CcFindParam, xsi, pName, dNameLen
          ExitMethod                                    ;xax, ecx (NULL if not an argument)
        .endif
        ;End of a proc: the caret is not inside a proc
        invoke CtKw, pT1, dT1, $OfsCStr("MethodEnd")
        .if eax == FALSE
          invoke CtKw, pT2, dT2, $OfsCStr("endp")
        .endif
        .break .if eax != FALSE
      .endif
    .endif
    mov eax, dLine
    .break .if eax == 0 || eax <= dStop
    dec dLine
  .endw
  xor eax, eax
  xor ecx, ecx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CodeComplete.OnDot
; Purpose:    A "." is typed while the list is open: insert the selected member first.
; Arguments:  Arg1: -> EditorView.
; Return:     Nothing.

Method CodeComplete.OnDot, uses xsi, pView:POINTER
  SetObject xsi
  mov xax, pView
  .if [xsi].dActive != FALSE && xax == [xsi].pView
    OCall xsi.Commit
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CodeComplete.OnKey
; Purpose:    Key handling while the list is open and <CTRL>+<SPACE>. Called by EditorView.OnKeyDown.
; Arguments:  Arg1: -> EditorView.
;             Arg2: Virtual key code.
;             Arg3: TRUE if <CTRL> is pressed.
; Return:     eax = TRUE if the key was handled (the editor ignores it).

Method CodeComplete.OnKey, uses xbx xdi xsi, pView:POINTER, dVirtKey:DWORD, dControl:DWORD
  local dSel:DWORD, dCount:DWORD, dDot:DWORD

  SetObject xsi
  mov xdi, pView

  ;<CTRL>+<SPACE>: open the list at "expression.prefix"
  .if dVirtKey == VK_SPACE && dControl != FALSE
    mov xbx, [xdi].$Obj(EditorView).pEditor
    mov eax, [xdi].$Obj(EditorView).CaretLocation.dLineIndex
    .if eax < [xbx].$Obj(Editor).Lines.dCount
      OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, [xdi].$Obj(EditorView).CaretLocation.dLineIndex
      mov xbx, [xax].$Obj(EditorLine).pBuffer
      .if xbx != NULL
        mov eax, [xdi].$Obj(EditorView).CaretLocation.dCharIndex
        mov dDot, eax
        .while dDot != 0
          mov eax, dDot
          movzx eax, CHR ptr [xbx + sizeof(CHR)*xax - sizeof(CHR)]
          invoke CtIsIdent, eax
          .break .if eax == FALSE
          dec dDot
        .endw
        .if dDot != 0
          mov eax, dDot
          .if CHR ptr [xbx + sizeof(CHR)*xax - sizeof(CHR)] == "."
            dec dDot
            OCall xsi.Open, xdi, dDot
            mov [xsi].dEatSpace, TRUE                   ;Its WM_CHAR must not insert a blank
            mov eax, TRUE
            ExitMethod
          .endif
        .endif
      .endif
    .endif
    ;"invoke prefix": API list
    OCall xsi.OnIdent, xdi, 1
    .if [xsi].dActive != FALSE
      mov [xsi].dEatSpace, TRUE                         ;Its WM_CHAR must not insert a blank
      mov eax, TRUE
      ExitMethod
    .endif
    xor eax, eax
    ExitMethod
  .endif

  xor eax, eax
  .if [xsi].dActive == FALSE || xdi != [xsi].pView
    ExitMethod
  .endif

  mov eax, dVirtKey
  .if eax == VK_UP || eax == VK_DOWN || eax == VK_PRIOR || eax == VK_NEXT
    invoke SendMessage, [xsi].hList, LB_GETCOUNT, 0, 0
    mov dCount, eax
    invoke SendMessage, [xsi].hList, LB_GETCURSEL, 0, 0
    .if eax == LB_ERR
      xor eax, eax
    .endif
    mov dSel, eax
    mov eax, dVirtKey
    .if eax == VK_UP
      .if dSel != 0
        dec dSel
      .endif
    .elseif eax == VK_DOWN
      inc dSel
    .elseif eax == VK_PRIOR
      .if dSel > CC_LIST_LINES - 1
        sub dSel, CC_LIST_LINES - 1
      .else
        mov dSel, 0
      .endif
    .else
      add dSel, CC_LIST_LINES - 1
    .endif
    mov eax, dCount
    .if eax != 0
      dec eax
      .if dSel > eax
        mov dSel, eax
      .endif
      invoke SendMessage, [xsi].hList, LB_SETCURSEL, dSel, 0
    .endif
    mov eax, TRUE
  .elseif eax == VK_RETURN || eax == VK_TAB
    OCall xsi.Commit
    mov eax, TRUE
  .elseif eax == VK_ESCAPE
    OCall xsi.Close
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CodeComplete.OnIdent
; Purpose:    Open the API list while a name is typed behind "invoke" or "$invoke(".
;             Called by EditorView.OnChar and for <CTRL>+<SPACE>.
; Arguments:  Arg1: -> EditorView.
;             Arg2: Minimum number of typed characters.
; Return:     Nothing.

Method CodeComplete.OnIdent, uses xbx xdi xsi, pView:POINTER, dMinLen:DWORD
  local pText:POINTER, dLength:DWORD, dCaret:DWORD, dStart:DWORD

  SetObject xsi
  .if [xsi].dActive != FALSE
    ExitMethod
  .endif
  mov xdi, pView

  ;MASM editor with the focus and a single caret
  lea xax, $ObjTmpl(Application).AsmEditorResources
  .if [xdi].$Obj(EditorView).pResources != xax || [xdi].$Obj(EditorView).dCursorCount != 0
    ExitMethod
  .endif
  invoke GetFocus
  .if xax != [xdi].$Obj(EditorView).hWnd
    ExitMethod
  .endif

  ;Name in front of the caret
  mov xbx, [xdi].$Obj(EditorView).pEditor
  mov eax, [xdi].$Obj(EditorView).CaretLocation.dLineIndex
  .if eax >= [xbx].$Obj(Editor).Lines.dCount
    ExitMethod
  .endif
  OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, [xdi].$Obj(EditorView).CaretLocation.dLineIndex
  mov xcx, [xax].$Obj(EditorLine).pBuffer
  mov pText, xcx
  m2m dLength, [xax].$Obj(EditorLine).dLength, edx
  mov eax, [xdi].$Obj(EditorView).CaretLocation.dCharIndex
  mov dCaret, eax
  .if pText == NULL || eax > dLength
    ExitMethod
  .endif
  mov ebx, dCaret
  .while ebx != 0
    mov xcx, pText
    movzx eax, CHR ptr [xcx + sizeof(CHR)*xbx - sizeof(CHR)]
    invoke CtIsIdent, eax
    .break .if eax == FALSE
    dec ebx
  .endw
  mov dStart, ebx
  mov eax, dCaret
  sub eax, ebx
  .if eax < dMinLen || eax == 0 || eax > CC_PREFIX_MAX
    ExitMethod
  .endif
  invoke CtInCode, pText, dStart
  .if eax == FALSE
    ExitMethod
  .endif
  invoke CcIsInvokeBefore, pText, dStart
  .if eax == FALSE
    ExitMethod
  .endif

  ;Matches
  mov eax, dCaret
  sub eax, dStart
  mov dLength, eax
  mov eax, dStart
  mov xcx, pText
  lea xcx, [xcx + sizeof(CHR)*xax]
  mov pText, xcx
  invoke CcCollectApi, pText, dLength
  .if CcCount == 0
    ExitMethod
  .endif
  mov CcMode, CCM_API
  mov CcEntry, NULL
  mov [xsi].pView, xdi
  m2m [xsi].dLine, [xdi].$Obj(EditorView).CaretLocation.dLineIndex, eax
  m2m [xsi].dStart, dStart, eax
  mov [xsi].dActive, TRUE
  OCall xsi.Fill
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CodeComplete.Open
; Purpose:    Open the member list for the expression in front of a ".".
; Arguments:  Arg1: -> EditorView.
;             Arg2: Char index of the ".".
; Return:     Nothing.

Method CodeComplete.Open, uses xbx xdi xsi, pView:POINTER, dDot:DWORD
  local pText:POINTER, dLength:DWORD, pEntry:POINTER, dKeyLen:DWORD

  SetObject xsi
  OCall xsi.Close
  mov xdi, pView

  ;MASM editor with the focus and a single caret
  lea xax, $ObjTmpl(Application).AsmEditorResources
  .if [xdi].$Obj(EditorView).pResources != xax || [xdi].$Obj(EditorView).dCursorCount != 0
    ExitMethod
  .endif
  invoke GetFocus
  .if xax != [xdi].$Obj(EditorView).hWnd
    ExitMethod
  .endif

  ;Caret line with the "."
  mov xbx, [xdi].$Obj(EditorView).pEditor
  mov eax, [xdi].$Obj(EditorView).CaretLocation.dLineIndex
  .if eax >= [xbx].$Obj(Editor).Lines.dCount
    ExitMethod
  .endif
  OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, [xdi].$Obj(EditorView).CaretLocation.dLineIndex
  mov xcx, [xax].$Obj(EditorLine).pBuffer
  mov pText, xcx
  m2m dLength, [xax].$Obj(EditorLine).dLength, edx
  mov eax, dDot
  .if pText == NULL || eax >= dLength
    ExitMethod
  .endif
  mov xcx, pText
  .if CHR ptr [xcx + sizeof(CHR)*xax] != "."
    ExitMethod
  .endif
  mov eax, [xdi].$Obj(EditorView).CaretLocation.dCharIndex
  .if eax <= dDot
    ExitMethod
  .endif
  invoke CtInCode, pText, dDot
  .if eax == FALSE
    ExitMethod
  .endif

  ;Structure of the expression
  OCall xsi.Resolve, xdi, pText, dDot
  .if xax == NULL
    ExitMethod
  .endif
  mov pEntry, xax
  invoke CcKeySet, pEntry
  .if eax == 0
    ExitMethod
  .endif
  mov dKeyLen, eax
  mov CcMode, CCM_MEMBER
  mov CcCount, 0
  mov CcNameW, 0
  mov CcTypeW, 0
  mov xax, pEntry
  invoke CcCollect, [xax].CTENTRY.pValue, dKeyLen, 0
  .if CcCount == 0
    ExitMethod
  .endif
  m2m CcEntry, pEntry, xax                              ;Footer

  mov [xsi].pView, xdi
  m2m [xsi].dLine, [xdi].$Obj(EditorView).CaretLocation.dLineIndex, eax
  mov eax, dDot
  inc eax
  mov [xsi].dStart, eax
  mov [xsi].dActive, TRUE
  OCall xsi.Fill
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CodeComplete.Resolve
; Purpose:    Determine the structure of the expression in front of a ".".
; Arguments:  Arg1: -> EditorView.
;             Arg2: -> Line characters.
;             Arg3: Char index of the ".".
; Return:     xax -> CTENTRY of the struct/union or NULL.

Method CodeComplete.Resolve, uses xbx xdi xsi, pView:POINTER, pText:POINTER, dDot:DWORD
  local dCount:DWORD, dRootType:DWORD, apBeg[CC_CHAIN_MAX]:POINTER, adLen[CC_CHAIN_MAX]:DWORD
  local pEntry:POINTER, dIndex:DWORD, pType:POINTER, dTypeLen:DWORD, dKeyLen:DWORD, pCast:POINTER
  local pElem:POINTER, dElemLen:DWORD

  mov xsi, pText
  mov ebx, dDot                                         ;ebx = End of the next element
  mov dCount, 0
  mov dRootType, FALSE

  ;Elements from right to left: name.name.name, (TYPE ptr ...). and [reg].TYPE.
  .while dCount < CC_CHAIN_MAX
    .break .if ebx == 0
    movzx eax, CHR ptr [xsi + sizeof(CHR)*xbx - sizeof(CHR)]
    .if eax == ")"
      ;(TYPE ptr expression)
      lea edx, [ebx - 1]                                ;edx -> ")"
      xor ecx, ecx                                      ;ecx = Depth
      .while TRUE
        movzx eax, CHR ptr [xsi + sizeof(CHR)*xdx]
        .if eax == ")"
          inc ecx
        .elseif eax == "("
          dec ecx
          .break .if ecx == 0
        .endif
        .if edx == 0
          jmp @@Fail
        .endif
        dec edx
      .endw
      lea xax, [xsi + sizeof(CHR)*xdx + sizeof(CHR)]    ;Behind "("
      invoke CtSkipBlanks, xax
      mov pCast, xax
      invoke CtIdentLen, pCast
      .if eax == 0
        jmp @@Fail
      .endif
      mov ecx, dCount
      mov adLen[sizeof(DWORD)*xcx], eax
      mov xdx, pCast
      mov apBeg[sizeof(POINTER)*xcx], xdx
      lea xax, [xdx + sizeof(CHR)*xax]
      invoke CtSkipBlanks, xax
      mov xdi, xax
      invoke CtIdentLen, xdi
      invoke CtKw, xdi, eax, $OfsCStr("ptr")
      .if eax == FALSE
        jmp @@Fail
      .endif
      inc dCount
      mov dRootType, TRUE
      .break
    .elseif eax == "]"
      mov dRootType, TRUE                               ;[reg].TYPE.member
      .break
    .endif
    ;Identifier
    mov edi, ebx
    .while edi != 0
      movzx eax, CHR ptr [xsi + sizeof(CHR)*xdi - sizeof(CHR)]
      invoke CtIsIdent, eax
      .break .if eax == FALSE
      dec edi
    .endw
    .if edi == ebx
      jmp @@Fail
    .endif
    mov ecx, dCount
    lea xax, [xsi + sizeof(CHR)*xdi]
    mov apBeg[sizeof(POINTER)*xcx], xax
    mov eax, ebx
    sub eax, edi
    mov adLen[sizeof(DWORD)*xcx], eax
    inc dCount
    .break .if edi == 0
    .break .if CHR ptr [xsi + sizeof(CHR)*xdi - sizeof(CHR)] != "."
    lea ebx, [edi - 1]
  .endw
  .if dCount == 0
    jmp @@Fail
  .endif

  ;Root (leftmost element): local/argument or structure name
  mov eax, dCount
  dec eax
  mov dIndex, eax
  mov ecx, dIndex
  mov xax, apBeg[sizeof(POINTER)*xcx]
  mov pElem, xax
  mov eax, adLen[sizeof(DWORD)*xcx]
  mov dElemLen, eax
  xor eax, eax
  .if dRootType == FALSE
    OCall pSelf::CodeComplete.FindLocal, pView, pElem, dElemLen
    .if xax != NULL
      mov pType, xax
      mov dTypeLen, ecx
      OCall pSelf::CodeComplete.ResolveType, pType, dTypeLen
      .if xax == NULL
        jmp @@Fail                                      ;Known local, but not a structure
      .endif
    .endif
  .endif
  .if xax == NULL
    OCall pSelf::CodeComplete.ResolveType, pElem, dElemLen
    .if xax == NULL
      jmp @@Fail
    .endif
  .endif
  mov pEntry, xax

  ;Members from left to right
  .while dIndex != 0
    dec dIndex
    invoke CcKeySet, pEntry
    .if eax == 0
      jmp @@Fail
    .endif
    mov dKeyLen, eax
    mov ecx, dIndex
    mov xax, apBeg[sizeof(POINTER)*xcx]
    mov pElem, xax
    mov eax, adLen[sizeof(DWORD)*xcx]
    mov dElemLen, eax
    mov xax, pEntry
    mov xax, [xax].CTENTRY.pValue
    mov pType, xax
    invoke CcFindMember, pType, dKeyLen, pElem, dElemLen, 0
    .if xax == NULL
      jmp @@Fail
    .endif
    mov pType, xax
    mov dTypeLen, ecx
    invoke CcIsNested, pType, dTypeLen
    .if eax != FALSE
      ;Named nested block: key "Parent.member"
      OCall $ObjTmpl(Application).Tips::CodeTips.FindStruct, addr CcKey, CcFoundKeyLen, TRUE
    .else
      ;Member type, an array dimension is ignored
      xor ecx, ecx
      mov xdx, pType
      .while ecx < dTypeLen
        .break .if CHR ptr [xdx + sizeof(CHR)*xcx] == "["
        inc ecx
      .endw
      mov dTypeLen, ecx
      OCall pSelf::CodeComplete.ResolveType, pType, dTypeLen
    .endif
    .if xax == NULL
      jmp @@Fail
    .endif
    mov pEntry, xax
  .endw
  mov xax, pEntry
  ExitMethod

@@Fail:
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CodeComplete.ResolveType
; Purpose:    Get the struct/union entry of a type name. Typedefs without "ptr" are followed.
; Arguments:  Arg1: -> Type name characters.
;             Arg2: Type name length.
; Return:     xax -> CTENTRY or NULL.

Method CodeComplete.ResolveType, uses xbx xdi xsi, pType:POINTER, dTypeLen:DWORD
  local pName:POINTER, dLen:DWORD, dDepth:DWORD

  lea xdi, $ObjTmpl(Application).Tips
  m2m pName, pType, xax
  m2m dLen, dTypeLen, eax
  mov dDepth, 0
  .while TRUE
    .break .if dLen == 0
    OCall xdi::CodeTips.FindStruct, pName, dLen, FALSE
    .break .if xax == NULL
    mov xbx, xax
    invoke CcKindLen, [xbx].CTENTRY.pValue
    .if eax != 0
      mov xax, xbx                                      ;struct or union
      ExitMethod
    .endif
    invoke CtCompare, [xbx].CTENTRY.pValue, $OfsCStr("alias:"), 6, TRUE
    .break .if eax == FALSE
    mov xsi, [xbx].CTENTRY.pValue
    add xsi, 6*sizeof(CHR)
    invoke CtSkipBlanks, xsi
    mov xsi, xax
    invoke CtCompare, xsi, $OfsCStr("ptr"), 3, FALSE
    .if eax != FALSE
      movzx eax, CHR ptr [xsi + 3*sizeof(CHR)]
      .break .if eax == SPC || eax == TAB || eax == 0   ;Pointer type
    .endif
    inc dDepth
    .break .if dDepth > CT_ALIAS_DEPTH
    invoke CtAliasTarget, [xbx].CTENTRY.pValue, addr dLen
    mov pName, xax
  .endw
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CodeComplete.Update
; Purpose:    Follow the caret: refilter the list or close it when the caret left the member name.
;             Called by EditorView.CaretSet.
; Arguments:  Arg1: -> EditorView.
; Return:     Nothing.

Method CodeComplete.Update, uses xbx xdi xsi, pView:POINTER
  local pPrefix:POINTER, dPrefix:DWORD

  SetObject xsi
  mov xdi, pView
  .if [xsi].dActive == FALSE || xdi != [xsi].pView
    ExitMethod
  .endif
  mov eax, [xdi].$Obj(EditorView).CaretLocation.dLineIndex
  .if eax != [xsi].dLine
    jmp @@Close
  .endif
  mov ecx, [xdi].$Obj(EditorView).CaretLocation.dCharIndex
  sub ecx, [xsi].dStart
  .if SIGN? || ecx > CC_PREFIX_MAX
    jmp @@Close
  .endif
  ;The prefix must be an identifier
  mov xbx, [xdi].$Obj(EditorView).pEditor
  OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, [xsi].dLine
  mov xbx, [xax].$Obj(EditorLine).pBuffer
  mov ecx, [xsi].dStart
  lea xbx, [xbx + sizeof(CHR)*xcx]
  mov edi, [xdi].$Obj(EditorView).CaretLocation.dCharIndex
  sub edi, [xsi].dStart                                 ;edi = Prefix length
  .while edi != 0
    movzx eax, CHR ptr [xbx]
    invoke CtIsIdent, eax
    .if eax == FALSE
      jmp @@Close
    .endif
    add xbx, sizeof(CHR)
    dec edi
  .endw
  .if CcMode == CCM_API
    ;API list: collect the matches of the new prefix
    mov xdi, pView
    mov eax, [xdi].$Obj(EditorView).CaretLocation.dCharIndex
    sub eax, [xsi].dStart
    .if eax == 0
      jmp @@Close
    .endif
    mov dPrefix, eax
    mov xbx, [xdi].$Obj(EditorView).pEditor
    OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, [xsi].dLine
    mov xcx, [xax].$Obj(EditorLine).pBuffer
    mov eax, [xsi].dStart
    lea xcx, [xcx + sizeof(CHR)*xax]
    mov pPrefix, xcx
    invoke CcCollectApi, pPrefix, dPrefix
    .if CcCount == 0
      jmp @@Close
    .endif
  .endif
  OCall xsi.Fill
  ExitMethod

@@Close:
  OCall xsi.Close
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     CodeComplete.ViewGone
; Purpose:    Close the list if it belongs to an EditorView (focus loss, destruction).
; Arguments:  Arg1: -> EditorView.
; Return:     Nothing.

Method CodeComplete.ViewGone, uses xsi, pView:POINTER
  SetObject xsi
  mov xax, pView
  .if xax == [xsi].pView
    OCall xsi.Close
  .endif
MethodEnd
