; ==================================================================================================
; Title:      h2inc+_RenderBitField.inc
; Author:     G. Friedrich
; Version:    See h2inc+.asm
; Purpose:    ObjAsm h2inc+ translation procedures.
; ==================================================================================================

;Example 1:
;typedef struct DISPLAYCONFIG_TARGET_DEVICE_NAME_FLAGS
;{
;    union
;    {
;        struct
;        {
;            UINT32  friendlyNameFromEdid : 1;
;            UINT32  friendlyNameForced : 1;
;            UINT32  edidIdsValid : 1;
;            UINT32  reserved : 29;
;        } DUMMYSTRUCTNAME;
;        UINT32  value;
;    } DUMMYUNIONNAME;
;} DISPLAYCONFIG_TARGET_DEVICE_NAME_FLAGS;

;Example 2:
;typedef struct {
;  unsigned short bAppReturnCode:8,
;                 reserved:6,
;                 fBusy:1,
;                 fAck:1;
;} DDEACK;
;
;Example 3:
;typedef struct {
;#ifndef _MAC
;  unsigned short reserved:14,
;                 fDeferUpd:1,
;                  fAckReq:1;
;#else
;  unsigned short usFlags;
;#endif
;  short     cfFormat;
;} DDEADVISE;
;
;Example 4:
;typedef struct _COMSTAT {
;    DWORD fCtsHold : 1;
;    DWORD fDsrHold : 1;
;    DWORD fRlsdHold : 1;
;    DWORD fXoffHold : 1;
;    DWORD fXoffSent : 1;
;    DWORD fEof : 1;
;    DWORD fTxim : 1;
;    DWORD fReserved : 25;
;    DWORD cbInQue;
;    DWORD cbOutQue;
;} COMSTAT, *LPCOMSTAT;



;Strategy:
;1. Determine the size of the allocation unit (BYTE, WORD, DWORD, QWORD) that is the largest of
;   all field types (signed or unsigned).
;2. Fill the allocation unit with the fields in the reverse order in which they appear, until the
;   total size exceeds the size of the allocation unit.
;3. Fill the rest of the allocation unit with a dummy filler.
;4. Start a new allocation unit and repeat the process from step 2 to the first field.


;Conditional PP lines inside of a bitfield run:
;  A bitfield run is a sequence of bitfields that shares allocation units, e.g. psapi.h
;    ULONG_PTR Protection : 5;
;    ULONG_PTR Reserved : 7;
;  #if defined(_WIN64)
;    ULONG_PTR VirtualPage : 52;
;  #else
;    ULONG_PTR VirtualPage : 20;
;  #endif
;  A RECORD can't contain conditional lines and closing it at the "#if" would start a new
;  allocation unit. => The fields before and after the conditional block are repeated in each
;  branch, so that each branch contains the complete run:
;  #if defined(_WIN64)
;    ULONG_PTR Protection : 5; ULONG_PTR Reserved : 7; ULONG_PTR VirtualPage : 52;
;  #else
;    ULONG_PTR Protection : 5; ULONG_PTR Reserved : 7; ULONG_PTR VirtualPage : 20;
;  #endif
;  This is done in the token stream before it is translated. Only the first conditional block of
;  a run is resolved. The following and the nested ones are resolved when their branch is reached.

MAX_ASM_LINE      equ 1000                              ;UASM limit is 1023 characters
COND_NONE   equ 0                                       ;Not a conditional PP command
COND_IF     equ 1                                       ;#if, #ifdef, #ifndef
COND_ELSE   equ 2                                       ;#elif, #else
COND_ENDIF  equ 3                                       ;#endif

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  TS_SkipNonCode
; Purpose:    Skip end of line, comment and ignored tokens.
; Arguments:  Arg1: -> Token.
; Return:     xax -> Token.

TS_SkipNonCode proc pToken:PTOKEN
  mov xax, pToken
  .while TRUE
    mov cl, [xax]
    .break .if cl != PCT_EOL && cl != PCT_WEAKEOL && cl != PCT_COMMENT && cl != PCT_IGNORE
    TS_NextToken xax
  .endw
  ret
TS_SkipNonCode endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TS_SkipLine
; Purpose:    Skip all tokens up to the end of the line.
; Arguments:  Arg1: -> Token.
; Return:     xax -> First token of the next line or the stream terminator.

TS_SkipLine proc pToken:PTOKEN
  mov xax, pToken
  .while CHRA ptr [xax] != 0
    mov cl, [xax]
    TS_NextToken xax
    .break .if cl == PCT_EOL
  .endw
  ret
TS_SkipLine endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TS_CountEoL
; Purpose:    Count the source lines between two tokens.
; Arguments:  Arg1: -> First token.
;             Arg2: -> End token (not included).
; Return:     eax = Line count.

TS_CountEoL proc pToken:PTOKEN, pEnd:PTOKEN
  xor eax, eax
  mov xdx, pToken
  .while xdx < pEnd
    mov cl, [xdx]
    .if cl == PCT_EOL || cl == PCT_WEAKEOL
      inc eax
    .endif
    TS_NextToken xdx
  .endw
  ret
TS_CountEoL endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TS_GetCondType
; Purpose:    Check if a PP line is a conditional command.
; Arguments:  Arg1: -> '#' token.
; Return:     eax = COND_xxx.

TS_GetCondType proc uses xsi pToken:PTOKEN
  mov xsi, pToken
  TS_NextToken xsi                                      ;xsi -> PP command
  .if $DoesStringMatchA?([xsi], <if>)
    mov eax, COND_IF
    ret
  .endif
  .if $DoesStringMatchA?([xsi], <ifdef>)
    mov eax, COND_IF
    ret
  .endif
  .if $DoesStringMatchA?([xsi], <ifndef>)
    mov eax, COND_IF
    ret
  .endif
  .if $DoesStringMatchA?([xsi], <elif>)
    mov eax, COND_ELSE
    ret
  .endif
  .if $DoesStringMatchA?([xsi], <else>)
    mov eax, COND_ELSE
    ret
  .endif
  .if $DoesStringMatchA?([xsi], <endif>)
    mov eax, COND_ENDIF
    ret
  .endif
  mov eax, COND_NONE
  ret
TS_GetCondType endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BF_SkipField
; Purpose:    Check if a declaration is a bitfield and skip it, e.g. "DWORD a : 1, b : 2;".
; Arguments:  Arg1: -> First token of the declaration.
; Return:     xax -> Token after ';' or NULL if it is something else.

BF_SkipField proc uses xsi pToken:PTOKEN
  local bColon:DWORD

  mov bColon, FALSE
  mov xsi, pToken
  .while TRUE
    mov cl, [xsi]
    .if cl == 0 || cl == '#' || cl == '{' || cl == '}' || cl == '['
      jmp @NoBitField
    .endif
    .if cl == ';'
      cmp bColon, FALSE
      je @NoBitField
      TS_NextToken xsi
      mov xax, xsi
      ret
    .endif
    .if bColon == FALSE
      .if cl == '(' || cl == '*'                        ;Function, macro, pointer, etc.
        jmp @NoBitField
      .endif
      .if cl == ':' && CHRA ptr [xsi + 1] == 0
        mov bColon, TRUE
      .endif
    .endif
    TS_NextToken xsi
  .endw
@NoBitField:
  xor eax, eax
  ret
BF_SkipField endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BF_SkipCondBlock
; Purpose:    Skip a conditional block "#if ... #endif" that contains only bitfields.
; Arguments:  Arg1: -> '#' token of the "#if" line.
; Return:     xax -> First token after the "#endif" line or NULL if it contains something else.
;             edx = Number of bitfield declarations found.

BF_SkipCondBlock proc uses xsi pToken:PTOKEN
  local dDepth:DWORD, dFields:DWORD

  mov dDepth, 0
  mov dFields, 0
  mov xsi, pToken
  .while TRUE
    mov xsi, $invoke(TS_SkipNonCode, xsi)
    .if CHRA ptr [xsi] == '#'
      invoke TS_GetCondType, xsi
      .if eax == COND_NONE                              ;#define, #pragma, etc.
        xor eax, eax
        ret
      .elseif eax == COND_IF
        inc dDepth
      .elseif eax == COND_ENDIF
        dec dDepth
      .endif
      mov xsi, $invoke(TS_SkipLine, xsi)
      .break .if dDepth == 0
    .else
      invoke BF_SkipField, xsi
      .if xax == NULL
        ret
      .endif
      mov xsi, xax
      inc dFields
    .endif
  .endw
  mov xax, xsi
  mov edx, dFields
  ret
BF_SkipCondBlock endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TS_Replace
; Purpose:    Replace tokens of the token stream.
; Arguments:  Arg1: -> First token to replace.
;             Arg2: -> End token (not included).
;             Arg3: -> New tokens.
;             Arg4: -> End of the new tokens.
;             xbx -> IncFile.
; Return:     eax = TRUE if succeeded, FALSE if the stream buffer is too small.
; Note:       The tokens behind Arg2 are moved!

TS_Replace proc uses xdi xsi pBeg:PTOKEN, pEnd:PTOKEN, pNew:POINTER, pNewEnd:POINTER
  local dLength:DWORD, dTail:DWORD

  mov xax, pNewEnd
  sub xax, pNew
  mov dLength, eax                                      ;Size of the new tokens
  mov xsi, pEnd
  .while CHRA ptr [xsi] != 0                            ;Search the stream terminator
    TS_NextToken xsi
  .endw
  inc xsi
  sub xsi, pEnd
  mov dTail, esi                                        ;Size of the remaining stream

  mov eax, dLength
  add xax, pBeg
  mov xdi, xax                                          ;xdi -> new position of the tail
  mov ecx, dTail
  add xax, xcx
  mov ecx, [xbx].$Obj(IncFile).dStmBufSize1
  add xcx, [xbx].$Obj(IncFile).pStmBuffer1
  sub xcx, 16
  .if xax > xcx
    xor eax, eax
    ret
  .endif
  invoke MemShift, xdi, pEnd, dTail
  invoke MemClone, pBeg, pNew, dLength
  mov eax, TRUE
  ret
TS_Replace endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BF_Is32BitPtrUnit?
; Purpose:    Check if the bitfields of a pointer sized type belong to the 32-bit variant of a
;             structure, e.g. PSAPI_WORKING_SET_BLOCK. The size of the type is listed as 8 bytes
;             (64-bit), but the fields of the 32-bit variant fill exactly 32 bits.
; Arguments:  Arg1: -> Type name of the last field.
;             Arg2: -> StackList with 3 items per field: -> name, numeric width, -> expression.
; Return:     eax = TRUE or FALSE.

BF_Is32BitPtrUnit? proc uses xdi xsi pType:PSTRINGA, pFieldStackList:POINTER
  invoke StrLengthA, pType
  .if eax < 5
    xor eax, eax
    ret
  .endif
  mov ecx, eax
  add xcx, pType
  .if DWORD ptr [xcx - 4] != 'RTP_'                     ;"_PTR"
    xor eax, eax
    ret
  .endif
  xor edi, edi                                          ;Total width
  mov esi, 1                                            ;-> Numeric width
  .while TRUE
    mov eax, $GetCount@Stacklist(pFieldStackList)
    .break .if esi >= eax
    mov xdx, $GetItem@Stacklist(pFieldStackList, esi)
    add edi, edx
    add esi, 3
  .endw
  xor eax, eax
  .if edi == 32
    inc eax
  .endif
  ret
BF_Is32BitPtrUnit? endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BF_GetRecordNumber
; Purpose:    Get the number of a RECORD, needed if a container has several RECORDs with the same
;             name, e.g. "DWORD a:3; DWORD b:29; UINT c; DWORD d:32;". RECORDs located in different
;             branches of the same "#if" block get the same number, since only one is assembled.
; Arguments:  Arg1: -> RECORD name.
;             xbx -> IncFile.
; Return:     eax = Number, starting with 1.

MAX_RECORDS       equ 128                               ;RECORDs of a top level container

RECORD_INFO struct
  dNumber         DWORD     ?
  dLevel          DWORD     ?                           ;"#if" nesting level
  dCondId         DWORD     MAX_COND_LEVEL dup(?)
  bBranch         BYTE      MAX_COND_LEVEL dup(?)
  cName           CHRA      256 dup(?)
RECORD_INFO ends

.data?
RecordTable       RECORD_INFO   MAX_RECORDS dup({})

.data
dRecordCount      DWORD     0

.code

BF_GetRecordNumber proc uses xdi xsi pRecName:PSTRINGA
  local dNumber:DWORD, dIndex:DWORD, dLevel:DWORD

  movzx eax, [xbx].$Obj(IncFile).bCondIfLevel
  mov dLevel, eax
  mov dNumber, 1

@Retry:
  mov dIndex, 0
  lea xsi, RecordTable
  .while TRUE
    mov eax, dIndex
    .break .if eax >= dRecordCount
    mov eax, dNumber
    .if eax == [xsi].RECORD_INFO.dNumber
      invoke StrCompA, addr [xsi].RECORD_INFO.cName, pRecName
      .if eax == 0
        ;Same name and number. Are they located in different branches of the same block?
        xor ecx, ecx
        .while ecx < dLevel && ecx < [xsi].RECORD_INFO.dLevel
          mov eax, [xbx].$Obj(IncFile).dCondId[4*xcx]
          .break .if eax != [xsi].RECORD_INFO.dCondId[4*xcx]
          mov al, [xbx].$Obj(IncFile).bCondElseLevel[xcx]
          cmp al, [xsi].RECORD_INFO.bBranch[xcx]
          jne @Next
          inc ecx
        .endw
        inc dNumber
        jmp @Retry
      .endif
    .endif
@Next:
    add xsi, sizeof(RECORD_INFO)
    inc dIndex
  .endw

  ;xsi -> free entry
  .if dRecordCount < MAX_RECORDS
    inc dRecordCount
    m2m [xsi].RECORD_INFO.dNumber, dNumber, eax
    m2m [xsi].RECORD_INFO.dLevel, dLevel, eax
    xor ecx, ecx
    .while ecx < dLevel
      mov eax, [xbx].$Obj(IncFile).dCondId[4*xcx]
      mov [xsi].RECORD_INFO.dCondId[4*xcx], eax
      mov al, [xbx].$Obj(IncFile).bCondElseLevel[xcx]
      mov [xsi].RECORD_INFO.bBranch[xcx], al
      inc ecx
    .endw
    invoke StrCCopyA, addr [xsi].RECORD_INFO.cName, pRecName, 255
  .endif
  mov eax, dNumber
  ret
BF_GetRecordNumber endp

; --------------------------------------------------------------------------------------------------
; Procedure:  BF_CopyTokens
; Purpose:    Copy tokens. End of line tokens are only copied for PP lines, where they are needed.
; Arguments:  Arg1: -> Destination.
;             Arg2: -> First token.
;             Arg3: -> End token (not included).
;             Arg4: TRUE to copy the comments too.
; Return:     xax -> End of the destination.

BF_CopyTokens proc uses xdi xsi pDest:POINTER, pToken:PTOKEN, pEnd:PTOKEN, bComments:DWORD
  local bInsidePP:DWORD

  mov bInsidePP, FALSE
  mov xdi, pDest
  mov xsi, pToken
  .while xsi < pEnd
    mov cl, [xsi]
    .if cl == PCT_EOL
      .if bInsidePP != FALSE
        mov bInsidePP, FALSE
        mov ax, PCT_EOL
        stosw
      .endif
      TS_NextToken xsi
    .elseif cl == PCT_COMMENT && bComments == FALSE
      TS_NextToken xsi
    .else
      .if cl == '#' && bInsidePP == FALSE
        mov bInsidePP, TRUE
        mov ax, PCT_EOL                                 ;A PP line must start on a new line
        stosw
      .endif
      .repeat
        lodsb
        stosb
      .until al == 0
    .endif
  .endw
  mov xax, xdi
  ret
BF_CopyTokens endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ExpandBitFieldIfs
; Purpose:    Resolve the first conditional block of the bitfield run that starts at the current
;             input position or behind the PP lines located there, by repeating the surrounding bitfields in each branch (see above).
; Arguments:  Arg1: -> Container name or NULL.
;             xbx -> IncFile.
; Return:     eax = TRUE if the token stream was changed, otherwise FALSE.

ExpandBitFieldIfs proc uses xdi xsi pBlockName:PSTRINGA
  local pRunBeg:PTOKEN, pRunEnd:PTOKEN, pIfBeg:PTOKEN, pIfEnd:PTOKEN, pBranch:PTOKEN
  local pBuffer:POINTER, dBufSize:DWORD, bElse:DWORD, dDepth:DWORD, dCondType:DWORD
  local dCount:DWORD

  mov pRunBeg, $invoke(TS_SkipNonCode, [xbx].$Obj(IncFile).pStmInpPos)
@TryRun:
  ;Fields before the conditional block --------------------------------------------------
  mov xsi, pRunBeg
  .while TRUE
    mov xsi, $invoke(TS_SkipNonCode, xsi)
    .break .if CHRA ptr [xsi] == '#'
    invoke BF_SkipField, xsi
    .if xax == NULL
      ret                                               ;No conditional block in this run
    .endif
    mov xsi, xax
  .endw
  mov pIfBeg, xsi

  ;Conditional block --------------------------------------------------------------------
  invoke TS_GetCondType, xsi
  cmp eax, COND_IF
  jne @NoCondBlock
  invoke BF_SkipCondBlock, xsi
  test xax, xax
  jz @NoCondBlock
  test edx, edx
  jz @NoCondBlock
  mov pIfEnd, xax
  mov xsi, xax

  ;Fields and further conditional blocks behind -----------------------------------------
  .while TRUE
    mov pRunEnd, xsi
    mov xsi, $invoke(TS_SkipNonCode, xsi)
    .if CHRA ptr [xsi] == '#'
      invoke TS_GetCondType, xsi
      .break .if eax != COND_IF
      invoke BF_SkipCondBlock, xsi
      .break .if xax == NULL || edx == 0
    .else
      invoke BF_SkipField, xsi
      .break .if xax == NULL
    .endif
    mov xsi, xax
  .endw

  mov xax, pRunBeg
  mov xcx, pRunEnd
  .if xax == pIfBeg && xcx == pIfEnd                    ;Nothing to repeat
@NoCondBlock:
    mov xax, pRunBeg
    .if xax == pIfBeg                                   ;The next run can start behind a PP line
      invoke TS_SkipLine, xax
      mov pRunBeg, $invoke(TS_SkipNonCode, xax)
      jmp @TryRun
    .endif
    xor eax, eax
    ret
  .endif

  ;Allocate a buffer for the new tokens -------------------------------------------------
  mov dCount, 2                                         ;Number of PP lines + implicit "#else"
  mov xsi, pIfBeg
  .while xsi < pIfEnd
    .if CHRA ptr [xsi] == '#'
      inc dCount
    .endif
    TS_NextToken xsi
  .endw
  mov xax, pRunEnd
  sub xax, pRunBeg
  add eax, 64
  shl eax, 1                                            ;Reserve for additional EOL tokens
  mul dCount
  .if edx != 0 || eax > 1000000h
    invoke Report, $OfsCStrA("bitfield with too many #if, not merged"), NULL
    xor eax, eax
    ret
  .endif
  mov dBufSize, eax
  MemAlloc dBufSize
  .if xax == NULL
    ret
  .endif
  mov pBuffer, xax
  mov xdi, xax

  ;Write "#if" + fields before + branch + fields behind, "#else" + ... ------------------
  mov bElse, FALSE
  mov xsi, pIfBeg
  .while TRUE                                           ;xsi -> '#' of a line of this block
    invoke TS_GetCondType, xsi
    mov dCondType, eax
    .if eax == COND_ENDIF
      .if bElse == FALSE                                ;No "#else" => the run without the branch
        mov ax, PCT_EOL
        stosw
        FillStringA [xdi], <#>
        add xdi, 2
        FillStringA [xdi], <else>
        add xdi, 5
        mov ax, PCT_EOL
        stosw
        mov xdi, $invoke(BF_CopyTokens, xdi, pRunBeg, pIfBeg, FALSE)
        mov xdi, $invoke(BF_CopyTokens, xdi, pIfEnd, pRunEnd, FALSE)
      .endif
      mov xdi, $invoke(BF_CopyTokens, xdi, xsi, pIfEnd, TRUE)
      .break
    .endif
    .if eax == COND_ELSE
      mov xcx, xsi
      TS_NextToken xcx
      .if $DoesStringMatchA?([xcx], <else>)
        mov bElse, TRUE
      .endif
    .endif

    ;Search the end of this branch
    mov pBranch, $invoke(TS_SkipLine, xsi)
    mov xdi, $invoke(BF_CopyTokens, xdi, xsi, pBranch, TRUE)
    mov xsi, pBranch
    mov dDepth, 1
    .while TRUE
      mov xsi, $invoke(TS_SkipNonCode, xsi)
      .if CHRA ptr [xsi] == '#'
        invoke TS_GetCondType, xsi
        .if eax == COND_IF
          inc dDepth
        .elseif eax == COND_ENDIF
          dec dDepth
          .break .if ZERO?
        .else
          .break .if dDepth == 1
        .endif
        mov xsi, $invoke(TS_SkipLine, xsi)
      .else
        TS_NextToken xsi
      .endif
    .endw

    xor ecx, ecx
    .if dCondType == COND_IF
      inc ecx                                           ;Write the comments only once
    .endif
    mov dCondType, ecx
    mov xdi, $invoke(BF_CopyTokens, xdi, pRunBeg, pIfBeg, dCondType)
    mov xdi, $invoke(BF_CopyTokens, xdi, pBranch, xsi, TRUE)
    mov xdi, $invoke(BF_CopyTokens, xdi, pIfEnd, pRunEnd, dCondType)
  .endw

  ;Keep the line count, needed for messages
  invoke TS_CountEoL, pRunBeg, pRunEnd
  mov dCount, eax
  invoke TS_CountEoL, pBuffer, xdi
  sub dCount, eax
  .while SDWORD ptr dCount > 0
    mov ax, PCT_EOL
    stosw
    dec dCount
  .endw

  mov xsi, $invoke(TS_Replace, pRunBeg, pRunEnd, pBuffer, xdi)
  MemFree pBuffer
  .if esi == FALSE
    invoke Report, $OfsCStrA("bitfield with #if not merged, buffer too small"), NULL
    xor eax, eax
    ret
  .endif
  invoke Report, $OfsCStrA("bitfield with #if, fields repeated in each branch"), \
                 pBlockName
  mov eax, TRUE
  ret
ExpandBitFieldIfs endp

.const
;Words of the basic C types, ZTC separated
BasicTypeWords label CHRA
  CHRA "unsigned", 0
  CHRA "signed", 0
  CHRA "long", 0
  CHRA "short", 0
  CHRA "int", 0
  CHRA "char", 0
  CHRA "__int8", 0
  CHRA "__int16", 0
  CHRA "__int32", 0
  CHRA "__int64", 0
  CHRA 0

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  RenderBitField
; Purpose:    Parse a BitField into a RECORD.
; Arguments:  Arg1: -> Container name
;             Arg2: -> First field type
;             Arg3: -> First field name
;             Arg4: -> Record Suffix
;             xbx -> IncFile
; Return:     xax -> Last token or NULL.
; Note:       On entry, first ':' is consumed.


RenderBitField proc uses xdi xsi, pContainerName:PSTRINGA, pType:PSTRINGA, pToken:PTOKEN, pSuffix:PSTRINGA
  local dAllocUnitSize:DWORD, dCummulatedSize:DWORD, cLineBuffer[8192]:CHRA
  local pFieldStackList:POINTER, dAllocUnitCounter:DWORD, cRecName[1024]:CHRA
  local dIndexUpper:DWORD, dIndexLower:DWORD, bMultipleAllocUnits:BYTE
  local cSeparator:CHRA, InpStat:INP_STAT, dAnonymousFieldCounter:DWORD
  local dNextTypeSize:DWORD, bInpStatSaved:DWORD, pEndToken:PTOKEN
  local cExprBuffer[4096]:CHRA, pExprFree:PSTRINGA, pExprStart:PSTRINGA, dExprTokens:DWORD
  local bSymbolicWidth:DWORD, OutStat:STMOUT_STAT
  local cTypeBuffer[128]:CHRA
  local bSplit:DWORD, dUnitNumber:DWORD, cBaseName[1024]:CHRA
  local bShortName:DWORD, cReport[256]:CHRA
  local pFieldType:PSTRINGA, pNextFieldType:PSTRINGA, dFirstChar:DWORD

  OCall $ObjTmpl(Application)::Application.ShowInfo, VERBOSITY_DEAFENING, $OfsCStr("RenderBitField")
  ;Build the RECORD name ----------------------------------------------------------------
  lea xdi, cRecName
  .if pContainerName != NULL
    ;RECORD names are global. Embedded containers often have common names, e.g. "Flags", so the
    ;name of the top level container is needed to make them unique.
    .if cTopContainer != 0
      invoke StrCompA, addr cTopContainer, pContainerName
      .if eax != 0
        WriteFA xdi, "吁A_", addr cTopContainer
      .endif
    .endif
    WriteFA xdi, "吁A", pContainerName
  .endif
  WriteFA xdi, "吁A", pSuffix

  ;Initialization -----------------------------------------------------------------------
  mov dAnonymousFieldCounter, 0
  mov pEndToken, NULL
  mov bSymbolicWidth, FALSE
  mov bShortName, FALSE
  lea xax, cExprBuffer
  mov pExprFree, xax
  mov cSeparator, ';'
  m2m pFieldType, pType, xax
  mov bMultipleAllocUnits, FALSE
  mov pFieldStackList, $Create@Stacklist()
  mov xax, pType
  invoke GetTypeSize, pType
  shl eax, 3                                            ;Convert to bit size
  .if eax == 0
    OCall xbx::IncFile.ShowWarning, WARNING_MAYOR, $OfsCStr("Unknown type '%hs' in bitfield"), pType
    mov eax, sizeof(DWORD)*8                            ;Default 32-bit
  .endif
  mov dAllocUnitSize, eax                               ;First value

  ;Gatter field informaton into the StackList -------------------------------------------
  .while TRUE
    ;3 StackList items per field: -> name, numeric width, -> width expression or NULL
    Add@Stacklist pFieldStackList, pToken               ;Bitfield name

    ;Collect the width up to ';' or ','. It can be a number, a symbol or an expression,
    ;e.g. "DWORD64 Reserved : 64 - MEM_EXTENDED_PARAMETER_TYPE_BITS;"
    m2m pExprStart, pExprFree, xax
    mov dExprTokens, 0
    .while TRUE
      OCall xbx::IncFile.GetNextTokenC
      test xax, xax
      jz @ErrorEoF
      .break .if CHRA ptr [xax] == ';' || CHRA ptr [xax] == ','
      mov pToken, xax
      lea xcx, cExprBuffer[sizeof(cExprBuffer) - 256]
      .if pExprFree > xcx
        jmp @ErrorTooLong
      .endif
      .if dExprTokens != 0
        mov xcx, pExprFree
        mov CHRA ptr [xcx], SPC
        inc pExprFree
      .endif
      invoke TranslateNumOperator, pToken               ;e.g. "<<" => "shl"
      invoke StrECopyA, pExprFree, xax                  ;xax -> ZTC
      mov pExprFree, xax
      inc dExprTokens
    .endw
    mov pToken, xax                                     ;pToken -> ';' or ','
    inc pExprFree                                       ;Skip the ZTC of the expression

    .if dExprTokens == 1
      invoke AsmNum2dwordA, pExprStart                  ;Decimal, hex or octal
    .else
      mov ecx, -1
    .endif
    .if ecx == 0                                        ;Simple number
      .if eax == 0
        ;Zero-width bitfield ("type : 0;") has no bits, it only moves the next field to a new
        ;allocation unit. A RECORD field can't have 0 bits => drop it (name already saved).
        sub StackListPtr, sizeof(XWORD)
        OCall xbx::IncFile.ShowWarning, WARNING_MINOR, \
              $OfsCStr("zero-width bitfield ignored, the following fields may be misplaced")
      .else
        Add@Stacklist pFieldStackList, xax, xcx         ;Numeric width
        Add@Stacklist pFieldStackList, NULL, xcx        ;No expression
        mov eax, $GetCount@Stacklist(pFieldStackList)
        lea edx, [eax - 3]
        mov xax, $GetItem@Stacklist(pFieldStackList, edx)  ;-> Name or NULL
        mov pExprStart, xax
        mov eax, $GetCount@Stacklist(pFieldStackList)
        lea edx, [eax - 2]
        mov xax, $GetItem@Stacklist(pFieldStackList, edx)  ;Numeric width
        invoke SL_AddField, pExprStart, pFieldType, NULL, eax ;-t structure list
      .endif
    .else
      .if dExprTokens == 0
        OCall xbx::IncFile.ShowWarning, WARNING_MAYOR, $OfsCStr("Missing bitfield width")
        jmp @ErrorSyntax
      .endif
      mov bSymbolicWidth, TRUE                          ;MASM has to evaluate it
      Add@Stacklist pFieldStackList, 0, xcx
      Add@Stacklist pFieldStackList, pExprStart, xcx
      mov eax, $GetCount@Stacklist(pFieldStackList)
      lea edx, [eax - 3]
      mov xax, $GetItem@Stacklist(pFieldStackList, edx)    ;-> Name or NULL
      invoke SL_AddField, xax, pFieldType, pExprStart, 0   ;-t structure list
    .endif

    mov xax, pToken                                     ;';' or ','
    mov bInpStatSaved, FALSE
    mov dNextTypeSize, 0
    m2m pNextFieldType, pFieldType, xcx
    mov cl, [xax]
    .if cl == ';'
      mov pEndToken, xax                                ;Save token for exit
      .break .if cSeparator == ','
      ;The run ends at the end of a conditional branch (see ExpandBitFieldIfs)
      invoke TS_SkipNonCode, [xbx].$Obj(IncFile).pStmInpPos
      .if CHRA ptr [xax] == '#'
        invoke TS_GetCondType, xax
        .break .if eax == COND_ELSE || eax == COND_ENDIF
      .endif
      OCall xbx::IncFile.PeekNextTokenLogicC
      test xax, xax
      jz @ErrorEoF
      .break .if CHRA ptr [xax] == '}'                  ;End of block detected
      OCall xbx::IncFile.InputStatusSave, addr InpStat
      mov bInpStatSaved, TRUE
      StmOutSave OutStat                                ;PP lines can write to the output stream
      OCall xbx::IncFile.GetNextTokenC
      test xax, xax
      jz @ErrorEoF
      movzx ecx, [xbx].$Obj(IncFile).bCondIfLevel
      .if cl > InpStat.bCondIfLevel && [xbx].$Obj(IncFile).bCondEmitted[xcx - 1] != FALSE
        ;An "if" was written, that can't be part of a RECORD => the run ends here
        OCall xbx::IncFile.InputStatusLoad, addr InpStat
        StmOutLoad OutStat
        mov CHRA ptr [xax], 0
        .break
      .endif
      invoke SkipAnnotations, xax                       ;e.g. __WRAPPED__ in winioctl.h
      test xax, xax
      jz @ErrorEoF
      mov pNextFieldType, xax
      movzx ecx, CHRA ptr [xax]
      mov dFirstChar, ecx
      invoke IsInNameList?, offset BasicTypeWords, xax
      .if eax != FALSE
        ;C type with one or more words, e.g. "unsigned long long"
        invoke StrECopyA, addr cTypeBuffer, pNextFieldType
        mov xdi, xax                                    ;xdi -> ZTC
        .while TRUE
          mov xsi, $invoke(TS_SkipNonCode, [xbx].$Obj(IncFile).pStmInpPos)
          invoke IsInNameList?, offset BasicTypeWords, xsi
          .break .if eax == FALSE
          lea xcx, cTypeBuffer[sizeof(cTypeBuffer) - 16]
          .if xdi > xcx
            jmp @ErrorSyntax
          .endif
          OCall xbx::IncFile.GetNextTokenC
          test xax, xax
          jz @ErrorEoF
          mov CHRA ptr [xdi], SPC
          inc xdi
          mov xdi, $invoke(StrECopyA, xdi, xax)
        .endw
        invoke TranslateType, addr cTypeBuffer
        mov pNextFieldType, xax
      .else
        invoke TranslateType, pNextFieldType
        .if dFirstChar >= 'a'                           ;C type, e.g. int => SDWORD
          mov pNextFieldType, xax
        .endif
      .endif
      invoke GetTypeSize, xax
      shl eax, 3                                        ;Convert to bit size
      mov dNextTypeSize, eax                            ;Used only if it is a bitfield
    .elseif cl == ','
      mov cSeparator, cl
    .else
      jmp @ErrorSyntax
    .endif
    OCall xbx::IncFile.GetNextTokenC                    ;New name
    test xax, xax
    jz @ErrorEoF
    .if CHRA ptr [xax] == ':'                           ;Anonymous fieldname
      mov pToken, NULL
    .else
      mov pToken, xax
      OCall xbx::IncFile.GetNextTokenC                  ;Consume ':'
      test xax, xax
      jz @ErrorEoF
      .if CHRA ptr [xax] != ':'                         ;Not a bitfield
        .if bInpStatSaved != FALSE
          OCall xbx::IncFile.InputStatusLoad, addr InpStat  ;Restore => regular member
          StmOutLoad OutStat                                ;The PP lines are processed again
          mov CHRA ptr [xax], 0
        .else
          mov pEndToken, xax                            ;e.g. "a:1, b;" => b is lost
        .endif
        .break
      .endif
    .endif
    ;It is a bitfield => now the allocation unit can be enlarged
    m2m pFieldType, pNextFieldType, xax
    mov eax, dNextTypeSize
    .if eax > dAllocUnitSize
      mov dAllocUnitSize, eax
    .endif
  .endw

  ;Create the RECORD in memory ----------------------------------------------------------

  ;A RECORD is written for each allocation unit. The first one keeps its name, the others get the
  ;suffix _2, _3, ... A single RECORD for several units would be wrong: the assembler can't handle
  ;more than 64 bits and aligns e.g. two DWORD units like a QWORD (see TOUCHPAD_PARAMETERS_V1).
  mov bSplit, FALSE
  mov dUnitNumber, 1
  mov dIndexLower, 0
  invoke BF_Is32BitPtrUnit?, pFieldType, pFieldStackList
  .if eax != FALSE && bSymbolicWidth == FALSE
    mov dAllocUnitSize, 32
  .endif
  .if bSymbolicWidth == FALSE
    mov dCummulatedSize, 0
    mov esi, 1                                          ;-> Numeric width
    .while TRUE
      mov eax, $GetCount@Stacklist(pFieldStackList)
      .break .if esi >= eax
      mov xdx, $GetItem@Stacklist(pFieldStackList, esi)
      mov eax, dCummulatedSize
      add eax, edx
      .if eax > dAllocUnitSize && dCummulatedSize != 0
        inc dUnitNumber
        mov eax, edx
      .endif
      mov dCummulatedSize, eax
      add esi, 3
    .endw
    .if dUnitNumber > 1
      mov bSplit, TRUE
    .endif
  .endif
  invoke StrCopyA, addr cBaseName, addr cRecName

@NextRecord:
  invoke BF_GetRecordNumber, addr cBaseName
  mov dUnitNumber, eax
  .if eax > 1
    lea xdi, cRecName
    WriteFA xdi, "吁A_各D", addr cBaseName, dUnitNumber
  .endif

@WriteRecord:
  lea xdi, cLineBuffer
  WriteFA xdi, "吁A record ", addr cRecName

  ;Write a single field (esi = StackList index of its name)
  BF_WriteField macro
    lea xax, cLineBuffer[sizeof(cLineBuffer) - 2048]
    .if xdi > xax                                       ;Avoid a buffer overflow
      jmp @ErrorTooLong
    .endif
    WriteFA xdi, "吁A_", addr cRecName
    mov xdx, $GetItem@Stacklist(pFieldStackList, esi)   ;-> Name
    .if xdx == NULL
      WriteFA xdi, "FLD各D:", dAnonymousFieldCounter
      inc dAnonymousFieldCounter
    .else
      WriteFA xdi, "吁A:", xdx
    .endif
    lea xdx, [xsi + 2]
    mov xdx, $GetItem@Stacklist(pFieldStackList, edx)   ;-> Width expression
    .if xdx != NULL
      WriteFA xdi, "吁A, ", xdx
    .else
      lea xdx, [xsi + 1]
      mov xdx, $GetItem@Stacklist(pFieldStackList, edx) ;Numeric width
      WriteFA xdi, "各D, ", edx
    .endif
  endm

  .if bSplit != FALSE
    ;Find the fields of this allocation unit
    mov dCummulatedSize, 0
    mov esi, dIndexLower
    .while TRUE
      mov eax, $GetCount@Stacklist(pFieldStackList)
      .break .if esi >= eax
      lea edx, [esi + 1]
      mov xdx, $GetItem@Stacklist(pFieldStackList, edx) ;Numeric width
      add edx, dCummulatedSize
      .break .if edx > dAllocUnitSize && dCummulatedSize != 0
      mov dCummulatedSize, edx
      add esi, 3
    .endw
    mov dIndexUpper, esi
    mov esi, dAllocUnitSize
    .if esi > dCummulatedSize
      sub esi, dCummulatedSize
      WriteFA xdi, "吁A_Filler:各D, ", addr cRecName, esi
    .endif
    mov esi, dIndexUpper
    .while esi != dIndexLower
      sub esi, 3
      BF_WriteField
    .endw
    jmp @RecordReady
  .endif

  mov esi, $GetCount@Stacklist(pFieldStackList)        ;3 items per field
  mov dIndexUpper, esi
  mov dAllocUnitCounter, 0

  .if bSymbolicWidth != FALSE
    ;At least one width is a symbol or an expression that only MASM can evaluate. Allocation
    ;units and fillers can not be calculated => all fields go into the RECORD, the last C field
    ;first (MASM RECORD fields are defined from the MSB to the LSB).
    OCall xbx::IncFile.ShowInfo, VERBOSITY_NORMAL, \
          $OfsCStr("bitfield '%hs' has symbolic widths, no filler generated"), addr cRecName
    mov esi, dIndexUpper
    .while esi != 0
      sub esi, 3
      BF_WriteField
    .endw

  .else
    ;Start finding how to fill the allocation unit
    .repeat
      mov esi, dIndexUpper
      mov dCummulatedSize, 0
      .while esi != 0
        sub esi, 2                                      ;-> Numeric width
        mov xdx, $GetItem@Stacklist(pFieldStackList, esi)
        add edx, dCummulatedSize
        ;A field that doesn't fit starts a new unit. A field that is larger than an allocation
        ;unit is taken anyway, otherwise this loop would never end.
        .if (edx > dAllocUnitSize) && (dCummulatedSize != 0)
          add esi, 2                                    ;Back to the field boundary
          .break
        .endif
        mov dCummulatedSize, edx
        dec esi                                         ;-> Name = field boundary
      .endw
      mov dIndexLower, esi
      .if esi != 0
        mov bMultipleAllocUnits, TRUE                   ;If we are not at the end then more
      .endif                                            ;   Allocation Units must exist

      ;Process the filler
      mov esi, dAllocUnitSize
      sub esi, dCummulatedSize
      .if !ZERO?                                        ;Filler needed?
        .if bMultipleAllocUnits
          WriteFA xdi, "吁A_Filler各D:各D, ", addr cRecName, dAllocUnitCounter, esi
        .else
          WriteFA xdi, "吁A_Filler:各D, ", addr cRecName, esi
        .endif
      .endif

      mov esi, dIndexUpper
      .while esi != dIndexLower
        sub esi, 3                                      ;-> Name
        BF_WriteField
      .endw

      inc dAllocUnitCounter
      mov eax, dIndexLower
      mov dIndexUpper, eax
    .until eax == 0
  .endif
@RecordReady:
  mov DCHRA ptr [xdi - 2*sizeof(CHRA)], 0               ;Delete last comma and SPC

  ;UASM can't read lines longer than MAX_ASM_LINE characters (A2061), and a line continuation
  ;doesn't help. In this case the RECORD is written again with a short name.
  lea xax, cLineBuffer
  sub xdi, xax
  mov eax, [xbx].$Obj(IncFile).dIndentation
  lea eax, [edi + 2*eax]
  .if eax > MAX_ASM_LINE && bShortName == FALSE
    mov bShortName, TRUE
    lea xdi, cReport
    WriteFA xdi, "record line too long, name shortened to REC各D", $ObjTmpl(Application).dRecordNameSuffix
    invoke Report, addr cReport, addr cRecName
    lea xdi, cRecName
    WriteFA xdi, "REC各D", $ObjTmpl(Application).dRecordNameSuffix ;Make unique
    inc $ObjTmpl(Application).dRecordNameSuffix
    mov dAnonymousFieldCounter, 0
    mov bMultipleAllocUnits, FALSE
    jmp @WriteRecord
  .endif

  ;Declare the RECORD -------------------------------------------------------------------
  OCall xbx::IncFile.StmWrite, addr cLineBuffer
  OCall xbx::IncFile.StmWriteComment
  OCall xbx::IncFile.StmWriteEoL

  ;Declare the member
  lea xdi, cLineBuffer
  .if pContainerName == NULL
    WriteFA xdi, "吁A \[\]", addr cRecName
  .else
    .if dUnitNumber == 1
      WriteFA xdi, "吁A_BITS 吁A \[\]", pContainerName, addr cRecName
    .else
      WriteFA xdi, "吁A_BITS_各D 吁A \[\]", pContainerName, dUnitNumber, addr cRecName
    .endif
  .endif
  OCall xbx::IncFile.StmWrite, addr cLineBuffer
  OCall xbx::IncFile.StmWriteComment
  OCall xbx::IncFile.StmWriteEoL

  .if bSplit != FALSE
    mov eax, $GetCount@Stacklist(pFieldStackList)
    .if dIndexUpper < eax                               ;Next allocation unit
      m2m dIndexLower, dIndexUpper, eax
      mov bShortName, FALSE
      jmp @NextRecord
    .endif
  .endif

  ;Exit ---------------------------------------------------------------------------------
  Destroy@Stacklist pFieldStackList
  mov xax, pEndToken                                    ;xax -> last ';'
  test xax, xax
  ret

@ErrorTooLong:
  OCall xbx::IncFile.ShowError, $OfsCStr("RenderBitField - record definition too long")

@ErrorSyntax:
  OCall xbx::IncFile.ShowError, $OfsCStr("RenderBitField")
  OCall xbx::IncFile.StmWriteError
  Destroy@Stacklist pFieldStackList, xcx                ;Preserve xax and ZF
  invoke GotoClosingToken, '{', '}'
  ret

@ErrorEoF:
  inc [xbx].$Obj(IncFile).dErrorCount
  Destroy@Stacklist pFieldStackList
  xor xax, xax                                          ;xax = NULL and ZF set
  ret
RenderBitField endp
