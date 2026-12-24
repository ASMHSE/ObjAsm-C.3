; ==================================================================================================
; Title:      h2inc+_StructList.inc
; Author:     G. Friedrich
; Version:    See h2inc+.asm
; Purpose:    ObjAsm h2inc+ structure list (-t switch => H2I_WinStructs.lst).
; Notes:      Output only list, used by ADE to rebuild the structures. Line format:
;               Key=kind: member:type, member:type, ...
;             kind:   struct | union | alias
;             Key:    Structure name. Nested containers are keyed by their path:
;                       Parent.member   named nested struct/union
;                       Parent.?n       anonymous nested struct/union (n = 1, 2, ...)
;             member: Member name. "?" = unnamed bitfield. "?n" = anonymous nested container.
;             type:   MASM type as written in the inc-file, e.g. DWORD, ptr BYTE, ptr ptr,
;                     WCHAR[MAX_PATH], struct, union. Bitfields: type:width, e.g. Flags:DWORD:3
;             alias:  "PFOO=alias: ptr FOO", "_FOO=alias: FOO"
;             The first definition of a key wins.
; ==================================================================================================


SL_MAX_LEVELS       equ 16                              ;Maximal container nesting depth
SL_KEY_CHARS        equ 512                             ;Maximal key length
SL_MEMBER_CHARS     equ 12000                           ;Maximal member list length (see List.SaveToFile)
SL_ITEM_CHARS       equ 1024                            ;Maximal length of a single member entry

SL_LEVEL struct
  dAnonCount  DWORD     ?                               ;Counter for anonymous children (?n)
  bEnabled    DWORD     ?                               ;FALSE => don't record this container
  pKind       PSTRINGA  ?                               ;-> "struct" or "union"
  cKey        CHRA      SL_KEY_CHARS dup (?)
  cMembers    CHRA      SL_MEMBER_CHARS dup (?)
SL_LEVEL ends

.data?
SL_Levels   SL_LEVEL  SL_MAX_LEVELS dup (<>)
SL_cValue   CHRA      SL_MEMBER_CHARS + 32 dup (?)      ;Line value buffer

.data
SL_dDepth   DWORD     0                                 ;Current container nesting depth

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  SL_GetLevel
; Purpose:    Return the current (innermost) level if it is recorded.
; Arguments:  None.
; Return:     xax -> SL_LEVEL or NULL.

SL_GetLevel proc
  mov eax, SL_dDepth
  .if eax == 0 || eax > SL_MAX_LEVELS
    xor eax, eax
    ret
  .endif
  dec eax
  imul eax, sizeof(SL_LEVEL)
  lea xcx, SL_Levels
  add xax, xcx
  .if [xax].SL_LEVEL.bEnabled == FALSE
    xor eax, eax
  .endif
  ret
SL_GetLevel endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SL_Append
; Purpose:    Append an entry to the member list of a level.
; Arguments:  Arg1: -> SL_LEVEL.
;             Arg2: -> Entry text.
; Return:     Nothing.

SL_Append proc uses xdi xsi pLevel:POINTER, pText:PSTRINGA
  local dLength:DWORD

  mov xsi, pLevel
  lea xdi, [xsi].SL_LEVEL.cMembers
  invoke StrLengthA, xdi
  mov dLength, eax
  invoke StrLengthA, pText
  add eax, dLength
  .if eax < SL_MEMBER_CHARS - 4                         ;Ignore entries that don't fit
    mov eax, dLength
    add xdi, xax
    .if eax != 0
      FillStringA [xdi], <, >
      add xdi, ??StrLen
    .endif
    invoke StrCopyA, xdi, pText
  .endif
  ret
SL_Append endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SL_Begin
; Purpose:    Start recording a struct or union.
; Arguments:  Arg1: -> Container or member name. NULL or empty if anonymous.
;             Arg2: -> Kind ("struct" or "union").
;             Arg3: FALSE for a top level container, TRUE for a nested one.
; Return:     Nothing.
; Note:       Each SL_Begin must be followed by a SL_End.

SL_Begin proc uses xdi xsi pName:PSTRINGA, pKind:PSTRINGA, dEmbedded:DWORD
  local cItem[MAX_NAME_CHARS + 32]:CHRA, dLength:DWORD, pDstKey:PSTRINGA, pSrcKey:PSTRINGA

  .if $ObjTmpl(Application).Options.bStructList == FALSE
    ret
  .endif
  .if dEmbedded == FALSE
    mov SL_dDepth, 0                                    ;Resynchronize on top level containers
  .endif
  mov eax, SL_dDepth
  inc SL_dDepth
  .if eax >= SL_MAX_LEVELS                              ;Too deep => not recorded
    ret
  .endif
  mov esi, eax                                          ;esi = level index
  imul eax, sizeof(SL_LEVEL)
  lea xdi, SL_Levels
  add xdi, xax                                          ;xdi -> new level
  mov [xdi].SL_LEVEL.dAnonCount, 0
  mov [xdi].SL_LEVEL.bEnabled, FALSE
  m2m [xdi].SL_LEVEL.pKind, pKind, xax
  mov [xdi].SL_LEVEL.cKey, 0
  mov [xdi].SL_LEVEL.cMembers, 0

  .if esi == 0
    ;Top level container: Key = name
    mov xax, pName
    .if xax != NULL && CHRA ptr [xax] != 0
      lea xax, [xdi].SL_LEVEL.cKey
      invoke StrCCopyA, xax, pName, SL_KEY_CHARS - 1
      mov [xdi].SL_LEVEL.bEnabled, TRUE
    .endif
  .else
    ;Nested container: Key = Parent.name or Parent.?n
    lea xsi, [xdi - sizeof(SL_LEVEL)]                   ;xsi -> parent level
    .if [xsi].SL_LEVEL.bEnabled != FALSE
      mov xax, pName
      .if xax != NULL && CHRA ptr [xax] != 0
        invoke StrCCopyA, addr cItem, pName, MAX_NAME_CHARS - 1
      .else
        inc [xsi].SL_LEVEL.dAnonCount
        invoke wsprintfA, addr cItem, $OfsCStrA("?%u"), [xsi].SL_LEVEL.dAnonCount
      .endif
      lea xax, [xsi].SL_LEVEL.cKey
      mov pSrcKey, xax
      invoke StrLengthA, xax
      mov dLength, eax
      invoke StrLengthA, addr cItem
      add eax, dLength
      .if eax < SL_KEY_CHARS - 2
        lea xax, [xdi].SL_LEVEL.cKey
        mov pDstKey, xax
        invoke wsprintfA, pDstKey, $OfsCStrA("%hs.%hs"), pSrcKey, addr cItem
        mov [xdi].SL_LEVEL.bEnabled, TRUE
        ;Add "name:kind" to the parent member list
        invoke StrLengthA, addr cItem
        lea xcx, cItem
        add xax, xcx
        invoke wsprintfA, xax, $OfsCStrA(":%hs"), pKind
        invoke SL_Append, xsi, addr cItem
      .endif
    .endif
  .endif
  ret
SL_Begin endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SL_End
; Purpose:    Finish recording a struct or union and add it to the list.
; Arguments:  None.
; Return:     Nothing.

SL_End proc uses xdi xsi
  .if $ObjTmpl(Application).Options.bStructList == FALSE
    ret
  .endif
  invoke SL_GetLevel
  mov xsi, xax
  .if SL_dDepth != 0
    dec SL_dDepth
  .endif
  .if xsi != NULL
    lea xdi, [xsi].SL_LEVEL.cMembers
    .if CHRA ptr [xdi] != 0
      invoke wsprintfA, addr SL_cValue, $OfsCStrA("%hs: "), [xsi].SL_LEVEL.pKind
      invoke StrCatA, addr SL_cValue, xdi
    .else
      invoke wsprintfA, addr SL_cValue, $OfsCStrA("%hs:"), [xsi].SL_LEVEL.pKind
    .endif
    invoke StrLengthA, addr SL_cValue
    inc eax                                             ;Size including ZTC
    mov edi, eax
    lea xsi, [xsi].SL_LEVEL.cKey
    invoke StrLengthA, xsi
    invoke InsertEqui, pNewStructList, xsi, eax, addr SL_cValue, edi
  .endif
  ret
SL_End endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SL_AddMember
; Purpose:    Add a regular member to the current container.
; Arguments:  Arg1: -> Member name.
;             Arg2: -> Member type or NULL.
;             Arg3: -> StackList with the array dimensions or NULL.
;             Arg4: Pointer indirection count.
; Return:     Nothing.

SL_AddMember proc uses xdi xsi pName:PSTRINGA, pType:PSTRINGA, pDupList:POINTER, dPtrCount:DWORD
  local pLevel:POINTER, cItem[SL_ITEM_CHARS]:CHRA, cTransBuffer[128]:CHRA, dCount:DWORD

  .if $ObjTmpl(Application).Options.bStructList == FALSE
    ret
  .endif
  mov xax, pName
  .if xax == NULL || CHRA ptr [xax] == 0
    ret
  .endif
  mov pLevel, $invoke(SL_GetLevel)
  .if xax == NULL
    ret
  .endif

  lea xdi, cItem
  mov xax, pName
  .if CHRA ptr [xax] != '?'                             ;'?' = unnamed member (C++ base structure)
    invoke TranslateReservedWord, xax, addr cTransBuffer
  .endif
  invoke StrCCopyA, xdi, xax, MAX_NAME_CHARS - 1
  invoke StrEndA, xdi
  mov xdi, xax
  mov CHRA ptr [xdi], ':'
  inc xdi
  mov ecx, dPtrCount
  .while ecx != 0 && ecx < 16
    FillStringA [xdi], <ptr >                          ;Doesn't change ecx
    add xdi, ??StrLen
    dec ecx
  .endw
  mov xax, pType
  .if xax != NULL && CHRA ptr [xax] != 0
    invoke TranslateReservedWord, pType, addr cTransBuffer
    invoke StrCCopyA, xdi, xax, MAX_NAME_CHARS - 1
    invoke StrEndA, xdi
    mov xdi, xax
  .else
    .if CHRA ptr [xdi - 1] == ' '
      dec xdi                                           ;"ptr " => "ptr"
    .endif
    mov CHRA ptr [xdi], 0
  .endif

  ;Array dimensions => "[...]"
  .if pDupList != NULL
    mov dCount, $GetCount@Stacklist(pDupList)
    .if eax != 0
      mov CHRA ptr [xdi], '['
      inc xdi
      xor esi, esi
      .while esi < dCount
        lea xax, cItem[SL_ITEM_CHARS - MAX_NAME_CHARS - 8]
        .break .if xdi > xax
        .if esi != 0
          mov CHRA ptr [xdi], ' '
          inc xdi
        .endif
        mov xax, $GetItem@Stacklist(pDupList, esi)
        invoke TranslateNumOperator, xax
        invoke StrCCopyA, xdi, xax, MAX_NAME_CHARS - 1
        invoke StrEndA, xdi
        mov xdi, xax
        inc esi
      .endw
      mov CHRA ptr [xdi], ']'
      mov CHRA ptr [xdi + 1], 0
    .endif
  .endif

  invoke SL_Append, pLevel, addr cItem
  ret
SL_AddMember endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SL_AddField
; Purpose:    Add a bitfield to the current container.
; Arguments:  Arg1: -> Field name or NULL if unnamed.
;             Arg2: -> Field type.
;             Arg3: -> Width expression or NULL.
;             Arg4: Numeric width (if Arg3 is NULL).
; Return:     Nothing.

SL_AddField proc uses xsi pName:PSTRINGA, pType:PSTRINGA, pWidth:PSTRINGA, dWidth:DWORD
  local pLevel:POINTER, cItem[SL_ITEM_CHARS]:CHRA, cTransBuffer[128]:CHRA

  .if $ObjTmpl(Application).Options.bStructList == FALSE
    ret
  .endif
  mov pLevel, $invoke(SL_GetLevel)
  .if xax == NULL
    ret
  .endif
  mov xax, pName
  .if xax == NULL || CHRA ptr [xax] == 0
    c2m pName, $OfsCStrA("?"), xax                      ;Unnamed bitfield
  .else
    mov pName, $invoke(TranslateReservedWord, pName, addr cTransBuffer)
  .endif
  mov xax, pType
  .if xax == NULL
    lea xax, szUnkType
    mov pType, xax
  .endif
  .if pWidth != NULL
    invoke StrLengthA, pWidth
    .if eax < SL_ITEM_CHARS - 2*MAX_NAME_CHARS - 8
      invoke wsprintfA, addr cItem, $OfsCStrA("%hs:%hs:%hs"), pName, pType, pWidth
    .else
      ret
    .endif
  .else
    invoke wsprintfA, addr cItem, $OfsCStrA("%hs:%hs:%u"), pName, pType, dWidth
  .endif
  ;A field can be found more than once if its run contains "#if" lines (see ExpandBitFieldIfs)
  .if cItem != '?'
    mov xsi, pLevel
    lea xsi, [xsi].SL_LEVEL.cMembers
    .while TRUE
      invoke StrPosA, xsi, addr cItem
      .break .if xax == NULL
      mov xsi, xax
      invoke StrLengthA, addr cItem
      mov cl, [xsi + xax]                               ;Char behind
      .if cl == 0 || cl == ','
        mov xax, pLevel
        lea xax, [xax].SL_LEVEL.cMembers
        .if xsi == xax || CHRA ptr [xsi - 1] == ' '
          ret                                           ;Already in the list
        .endif
      .endif
      inc xsi
    .endw
  .endif
  invoke SL_Append, pLevel, addr cItem
  ret
SL_AddField endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SL_Alias
; Purpose:    Add a typedef leading to a structure: "Name=alias: [ptr ]Target".
; Arguments:  Arg1: -> New type name.
;             Arg2: Pointer indirection count.
;             Arg3: -> Target structure name.
; Return:     Nothing.

SL_Alias proc uses xdi pName:PSTRINGA, dPtrCount:DWORD, pTarget:PSTRINGA
  .if $ObjTmpl(Application).Options.bStructList == FALSE
    ret
  .endif
  .if pName == NULL || pTarget == NULL
    ret
  .endif
  .if dPtrCount == 0
    invoke StrCompA, pName, pTarget
    .if eax == 0                                        ;FOO => FOO
      ret
    .endif
  .endif
  invoke StrLengthA, pTarget
  .if eax > MAX_NAME_CHARS
    ret
  .endif
  lea xdi, SL_cValue
  FillStringA [xdi], <alias: >
  add xdi, ??StrLen
  mov ecx, dPtrCount
  .while ecx != 0 && ecx < 16
    FillStringA [xdi], <ptr >                          ;Doesn't change ecx
    add xdi, ??StrLen
    dec ecx
  .endw
  invoke StrCopyA, xdi, pTarget
  invoke StrLengthA, addr SL_cValue
  inc eax                                               ;Size including ZTC
  mov edi, eax
  invoke StrLengthA, pName
  invoke InsertEqui, pNewStructList, pName, eax, addr SL_cValue, edi
  ret
SL_Alias endp
