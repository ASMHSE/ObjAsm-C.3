; ==================================================================================================
; Title:      h2inc+_IncFile_Proc.inc
; Author:     G. Friedrich
; Version:    See h2inc+.asm
; Purpose:    ObjAsm h2inc+ IncFile procs.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  BStrCompA
; Purpose:    Comparison routine for BStrA strings.
; Arguments:  Arg1: -> String 1.
;             Arg2: -> String 2.
; Return:     eax: comparison result. Zero if strings are identical.

BStrCompA proc uses xdi xsi pBStrA:PSTRINGA, pStrA:PSTRINGA
  mov xsi, pBStrA
  mov xdi, pStrA
  mov ecx, [xsi - sizeof(DWORD)]                        ;Load string size
  repz cmpsb
  mov eax, 0
  .if SIGN?
    dec eax
  .elseif !ZERO?
    inc eax
  .endif
  ret
BStrCompA endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GetTypeSize
; Purpose:    Get the BYTE size of a given type.
; Arguments:  Arg1: -> Type
; Return:     eax = BYTE size, zero if not found.

.const
IntrinsicTypeSizeTable label CONV_ATTR_ENTRY
  CONV_ATTR_ENTRY <offset szBYTE,    1>
  CONV_ATTR_ENTRY <offset szSBYTE,   1>
  CONV_ATTR_ENTRY <offset szWORD,    2>
  CONV_ATTR_ENTRY <offset szSWORD,   2>
  CONV_ATTR_ENTRY <offset szDWORD,   4>
  CONV_ATTR_ENTRY <offset szSDWORD,  4>
  CONV_ATTR_ENTRY <offset szQWORD,   8>
  CONV_ATTR_ENTRY <offset szSQWORD,  8>
  CONV_ATTR_ENTRY <offset szOWORD,  16>
  CONV_ATTR_ENTRY <offset szSOWORD, 16>
  CONV_ATTR_ENTRY <offset szREAL4,   4>
  CONV_ATTR_ENTRY <offset szREAL8,   8>
  CONV_ATTR_ENTRY <offset szREAL10, 10>
  POINTER NULL
.code

GetTypeSize proc uses xsi pType:PSTRINGA
  OCall pKnwTypeSize::List.Search, pType
  .if eax == FALSE
    OCall pNewTypeSize::List.Search, pType
    .if eax == FALSE
      ;Last chance: MASM intrinsic types (e.g. REAL8 coming from "double")
      lea xsi, IntrinsicTypeSizeTable
      .while [xsi].CONV_ATTR_ENTRY.pName != NULL
        invoke StrCompA, [xsi].CONV_ATTR_ENTRY.pName, pType
        .if eax == 0
          mov eax, [xsi].CONV_ATTR_ENTRY.dValue
          jmp @Exit
        .endif
        add xsi, sizeof(CONV_ATTR_ENTRY)
      .endw
      xor eax, eax
      jmp @Exit
    .else
      mov edx, ecx
      OCall pNewTypeSize::List.ItemAt, edx
    .endif
  .else
    mov edx, ecx
    OCall pKnwTypeSize::List.ItemAt, edx
  .endif
  mov edx, [xax - sizeof(DWORD)]
  mov eax, [xax + xdx]
@Exit:
  ret
GetTypeSize endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AsmNum2dwordA
; Purpose:    Convert a number token in MASM notation (as produced by ConvertNumber) to a DWORD.
;             Accepted forms: decimal (123), hexadecimal (0FFh) and octal (17o).
; Arguments:  Arg1: -> Number token.
; Return:     eax = Value.
;             ecx = Zero if succeeded, otherwise -1.

AsmNum2dwordA proc uses xbx xdi xsi pStrA:PSTRINGA
  mov xsi, pStrA
  invoke StrLengthA, xsi
  test eax, eax
  jz @Fail
  mov edi, eax                                          ;edi = character count
  movzx ecx, CHRA ptr [xsi + xdi - 1]
  or ecx, 20h                                           ;Lower case
  mov ebx, 10                                           ;Default radix
  .if ecx == 'h'
    mov ebx, 16
    dec edi
  .elseif ecx == 'o'
    mov ebx, 8
    dec edi
  .endif
  test edi, edi
  jz @Fail
  xor eax, eax
  .repeat
    movzx ecx, CHRA ptr [xsi]
    inc xsi
    .if (ecx >= '0') && (ecx <= '9')
      sub ecx, '0'
    .else
      or ecx, 20h
      .if (ecx >= 'a') && (ecx <= 'f')
        sub ecx, 'a' - 10
      .else
        jmp @Fail
      .endif
    .endif
    cmp ecx, ebx
    jae @Fail                                           ;Digit not valid for this radix
    mul ebx                                             ;edx::eax = eax * radix
    add eax, ecx
    dec edi
  .until ZERO?
  xor ecx, ecx
  ret
@Fail:
  xor eax, eax
  mov ecx, -1
  ret
AsmNum2dwordA endp

; --------------------------------------------------------------------------------------------------
; Macro:      LoadOpConst
; Purpose:    Convert the first chars of a token, loaded from memory into eax, into the value of a
;             MASM string constant with the same text (first char in the most significant BYTE),
;             e.g. the token "<=" becomes "<=" (3C3Dh). Only exact token matches are possible,
;             since the token length (1..3) is respected.
; Arguments:  eax = first 4 BYTEs of the token (memory order).
; Return:     eax = MASM string constant value or 0 if the token is empty.

LoadOpConst macro
  .if al == 0
    xor eax, eax
  .elseif ah == 0                                       ;1 char
    movzx eax, al
  .else
    test eax, 0FF0000h
    .if ZERO?                                           ;2 chars
      xchg al, ah
      and eax, 0FFFFh
    .else                                               ;3 or more chars
      bswap eax
      shr eax, 8
    .endif
  .endif
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  InsertStrg, InsertAttr, InsertEqui
; Purpose:    Add an Item to a List.
; Arguments:  Arg1: -> List
;             Arg2: String length (without ZTC)
;             Arg3: ...
;             xbx -> IncFile
; Return:     xax -> Identifier string.

InsertStrg proc pList:POINTER, pStr:PSTRINGA, dLength:DWORD
  local dInsIndex:DWORD

  OCall pList::List.Search, pStr
  .if eax == FALSE
    mov dInsIndex, ecx
    OCall $ObjTmpl(Application).MemHeap::MemoryHeap.AddBStrA, pStr, dLength
    .if xax != NULL
      OCall pList::List.InsertAt, dInsIndex, xax
      ret
    .endif
    OCall xbx::IncFile.ShowError, addr szOutOfSpace
    mov $ObjTmpl(Application).bTerminate, TRUE
    xor eax, eax
  .else
    mov edx, ecx
    OCall pList::List.ItemAt, edx
  .endif
  ret
InsertStrg endp

InsertAttr proc pList:POINTER, pStr:PSTRINGA, dLength:DWORD, dAttr:DWORD
  local dInsIndex:DWORD

  OCall pList::List.Search, pStr
  .if eax == FALSE
    mov dInsIndex, ecx
    OCall $ObjTmpl(Application).MemHeap::MemoryHeap.AddBStrA, pStr, dLength
    .if xax != NULL
      OCall pList::List.InsertAt, dInsIndex, xax
      OCall $ObjTmpl(Application).MemHeap::MemoryHeap.AddDword, dAttr
      .if xax != NULL
        ret
      .endif
    .endif
    OCall xbx::IncFile.ShowError, addr szOutOfSpace
    mov $ObjTmpl(Application).bTerminate, TRUE
    xor eax, eax
  .else
    mov edx, ecx
    OCall pList::List.ItemAt, edx
  .endif
  ret
InsertAttr endp

InsertEqui proc pList:POINTER, pStr:PSTRINGA, dLength:DWORD, pStrEqui:PSTRINGA, dEquSize:DWORD
  local dInsIndex:DWORD

  OCall pList::List.Search, pStr
  .if eax == FALSE
    mov dInsIndex, ecx
    OCall $ObjTmpl(Application).MemHeap::MemoryHeap.AddBStrA, pStr, dLength
    .if xax != NULL
      OCall pList::List.InsertAt, dInsIndex, xax
      OCall $ObjTmpl(Application).MemHeap::MemoryHeap.AddBStrA, pStrEqui, dEquSize
      .if xax != NULL
        ret
      .endif
    .endif
    OCall xbx::IncFile.ShowError, addr szOutOfSpace
    mov $ObjTmpl(Application).bTerminate, TRUE
    xor eax, eax
  .else
    mov edx, ecx
    OCall pList::List.ItemAt, edx
  .endif
  ret
InsertEqui endp

; --------------------------------------------------------------------------------------------------
; Procedure:  InsertDefItem
; Purpose:    Add a prototype to a list.
; Arguments:  Arg1: -> Function Name.
;             Arg2: Parameter bytes.
; Return:     Nothing.

InsertDefItem proc uses xdi xsi pFuncName:PSTRINGA, dParamBytes:DWORD
  local cProto[1024]:CHRA, cMessage[1024]:CHR

  mov cProto, 0
  lea xdi, cProto
  .ifBitSet [xbx].$Obj(IncFile).dQualifiers, PTQ_STDCALL
    WriteFA xdi, "_¦SA@¦UD", pFuncName, dParamBytes
  .elseIfBitSet [xbx].$Obj(IncFile).dQualifiers, PTQ_CDECL
    WriteFA xdi, "_¦SA", pFuncName
  .else
    WriteFA xdi, "¦SA", pFuncName
  .endif
  lea xdx, cProto
  sub xdi, xdx                                          ;Just the length, without the ZTC
  OCall $ObjTmpl(Application).MemHeap::MemoryHeap.AddBStrA, xdx, edi
  .if xax != NULL
    OCall [xbx].$Obj(IncFile).pDefs::List.Insert, xax
;    .if xax == NULL                                    ;The string may be a duplicate!
;      lea xsi, cMessage
;      WriteF xsi, "inserting \-¦SA\- def list failed", addr cProto
;      OCall $ObjTmpl(Application)::Application.ShowWarning, WARNING_MAYOR, addr cMessage
;    .endif
  .endif
  ret
InsertDefItem endp

; --------------------------------------------------------------------------------------------------
; Procedure:  IsLogOperator?
; Purpose:    Check if character in al/ax/eax is a logical operator (comparison & logical)
; Arguments:  al/ax/eax = character(s) to test.
; Return:     eax = TRUE or FALSE.
; Note:       No other register is changed.

IsLogOperator? proc dChars:DWORD
  mov eax, dChars
  LoadOpConst

  cmp eax, "=="
  jz @IsTrue
  cmp eax, "!="
  jz @IsTrue
  cmp eax, "<="
  jz @IsTrue
  cmp eax, ">="
  jz @IsTrue
  cmp eax, "&&"
  jz @IsTrue
  cmp eax, "||"
  jz @IsTrue
  cmp eax, "<"
  jz @IsTrue
  cmp eax, ">"
  jz @IsTrue
  cmp eax, "!"
  jz @IsTrue

  xor eax, eax
  ret
@IsTrue:
  mov eax, TRUE
  ret
IsLogOperator? endp

; --------------------------------------------------------------------------------------------------
; Procedure:  IsNumOperator?
; Purpose:    Check if character in al/ax/eax is a numeric operator (assignment & arithmetic).
; Arguments:  al/ax/eax = character(s) to test.
; Return:     eax = TRUE or FALSE.
; Note:       No other register is changed.

IsNumOperator? proc dChars:DWORD
  mov eax, dChars
  LoadOpConst

  cmp eax, "<<="
  jz @IsTrue
  cmp eax, ">>="
  jz @IsTrue
  cmp eax, ">>"
  jz @IsTrue
  cmp eax, "<<"
  jz @IsTrue
  cmp eax, "--"
  jz @IsTrue
  cmp eax, "++"
  jz @IsTrue
  cmp eax, "-="
  jz @IsTrue
  cmp eax, "+="
  jz @IsTrue
  cmp eax, "*="
  jz @IsTrue
  cmp eax, "/="
  jz @IsTrue
  cmp eax, "&="
  jz @IsTrue
  cmp eax, "%="
  jz @IsTrue
  cmp eax, "|="
  jz @IsTrue
  cmp eax, "^="
  jz @IsTrue
  cmp eax, "="
  jz @IsTrue
  cmp eax, "-"
  jz @IsTrue
  cmp eax, "+"
  jz @IsTrue
  cmp eax, "*"
  jz @IsTrue
  cmp eax, "/"
  jz @IsTrue
  cmp eax, "|"
  jz @IsTrue
  cmp eax, "&"
  jz @IsTrue
  cmp eax, "%"
  jz @IsTrue
  cmp eax, "^"
  jz @IsTrue

  xor eax, eax
  ret
@IsTrue:
  mov eax, TRUE
  ret
IsNumOperator? endp

; --------------------------------------------------------------------------------------------------
; Procedure:  IsReservedWord?
; Purpose:    Check if token is a reserved word.
; Arguments:  Arg1: -> token to check.
; Return:     eax = FALSE if token is not reserved.

IsReservedWord? proc pToken:PTOKEN
  local cWord[128]:CHRA

  invoke StrCCopyA, addr cWord, pToken, lengthof(cWord) - 1
  invoke StrLowerA, addr cWord
  OCall pKnwResvWords::List.Search, xax
  ret
IsReservedWord? endp

; --------------------------------------------------------------------------------------------------
; Procedure:  IsMacro?
; Purpose:    Check if token is a macro.
; Arguments:  Arg1: -> token to check.
; Return:     eax = 0 if FALSE, 1 if macro was previously defined, 2 if it is a known macro.
;             ecx = Index in the range [0..Count].

IsMacro? proc pToken:PTOKEN
  OCall pKnwMacros::List.Search, pToken
  .if eax == FALSE
    OCall pNewMacros::List.Search, pToken
  .else
    inc eax
  .endif
  ret
IsMacro? endp

; --------------------------------------------------------------------------------------------------
; Procedure:  IsEquate
; Purpose:    Check if token is an equate.
; Arguments:  Arg1: -> token to check.
; Return:     eax = 0 if FALSE, 1 if macros was previously defined, 2 if it is a known equate.
;             ecx = Index in the range [0..Count].

IsEquate? proc pToken:PTOKEN
  OCall pKnwEquates::List.Search, pToken
  .if eax == FALSE
    OCall pNewEquates::List.Search, pToken
  .else
    inc eax
  .endif
  ret
IsEquate? endp

; --------------------------------------------------------------------------------------------------
; Procedure:  IsQualifier?
; Purpose:    Check if token is a qualifier.
; Arguments:  Arg1: -> token to check.
; Return:     eax = 0 if FALSE, 1 if qualifier was previously defined, 2 if it is a known qualifier.
;             ecx = Index in the range [0..Count-1].

IsQualifier? proc pToken:PTOKEN
  OCall pKnwQualifiers::List.Search, pToken
  .if eax == FALSE
    OCall pNewQualifiers::List.Search, pToken
  .else
    inc eax
  .endif
  ret
IsQualifier? endp

; --------------------------------------------------------------------------------------------------
; Procedure:  IsString?
; Purpose:    Check if token is a string.
; Arguments:  Arg1: -> token to check.
; Return:     eax = TRUE if token is a string, otherwise FALSE.

IsString? proc pToken:PTOKEN
  mov xcx, pToken
  mov al, [xcx]
  .if al == '"'
    jmp @IsTrue
  .elseif al >= '0' && al <= '9'
    inc xcx
    .while CHRA ptr [xcx] != 0
      .if CHRA ptr [xcx] == ','
        jmp @IsTrue
      .endif
      inc xcx
    .endw
  .endif
  xor eax, eax
  ret
@IsTrue:
  mov eax, TRUE
  ret
IsString? endp

; --------------------------------------------------------------------------------------------------
; Procedure:  IsFunction?
; Purpose:    Determine if current item is a "function" declaration.
;             Required if keyword "struct" has been found in input stream.
;             May be a struct declaration or a function returning a struct (ptr).
;             Workaround:
;               + if '*' is found before next ';' or ',', then it is a function.
;               + if '(' is found before next ';' or ',', then it is a function.
;               + if '{' is found before next ';' or ',', then it is a structure.
; Arguments:  Arg1: TRUE to ignore "__declspec(...)", used for "struct" and "union".
; Return:     eax = TRUE if it is a function, otherwise FALSE.

IsFunction? proc bSkipDeclSpec:DWORD
  local dReturn:DWORD, InpStat:INP_STAT

  OCall xbx::IncFile.InputStatusSave, addr InpStat
  inc [xbx].$Obj(IncFile).bSkipLinePP
  mov dReturn, FALSE
  .while TRUE
    OCall xbx::IncFile.GetNextTokenC
    .break .if xax == NULL
    .continue .if !IsIfLevelActive?(InpStat)
    ;Skip "__declspec(...)", e.g. struct __declspec(deprecated("...")) _EVENTSFORLOGFILE {...};
    .if bSkipDeclSpec != FALSE
      .if $DoesStringMatchA?([xax], <__declspec>)
        OCall xbx::IncFile.GetNextTokenC
        .break .if xax == NULL
        .if CHRA ptr [xax] == '('
          invoke SkipBraces, '(', ')'
          .break .if xax == NULL
        .endif
        .continue
      .endif
    .endif
    mov cl, [xax]
    .break .if cl == ';' || cl == ')' || cl == '{'
    .if cl == ',' || cl == '*' || cl == '('
      mov dReturn, TRUE
      .break
    .endif
  .endw

@Exit:
  dec [xbx].$Obj(IncFile).bSkipLinePP
  OCall xbx::IncFile.InputStatusLoad, addr InpStat
  mov eax, dReturn
  ret
IsFunction? endp

; --------------------------------------------------------------------------------------------------
; Procedure:  IsFunctionPtr?
; Purpose:    Determine if it is a "function" or "function ptr" declaration.
; Arguments:  None.
; Return:     eax = TRUE if present, otherwise FALSE.
; Syntax:     ...(...)(...)

;IsFunctionPtr? proc
;  local dParenthesesCount:DWORD, dReturn:DWORD, InpStat:INP_STAT
;
;  OCall xbx::IncFile.InputStatusSave, addr InpStat
;  inc [xbx].$Obj(IncFile).bSkipLinePP
;  mov dParenthesesCount, 1
;  mov dReturn, FALSE
;  .while dParenthesesCount != 0
;    OCall xbx::IncFile.GetNextTokenC
;    .break .if xax == NULL
;    .continue .if !IsIfLevelActive?(InpStat)
;    .if CHRA ptr [xax] == '('
;      inc dParenthesesCount
;    .elseif CHRA ptr [xax] == ')'
;      dec dParenthesesCount
;    .endif
;  .endw
;  .if xax != NULL                                       ;Last Token != NULL
;    OCall xbx::IncFile.GetNextTokenC
;    .if xax != NULL && CHRA ptr [xax] == '('
;      mov dReturn, TRUE
;    .endif
;  .endif
;
;@Exit:
;  dec [xbx].$Obj(IncFile).bSkipLinePP
;  OCall xbx::IncFile.InputStatusLoad, addr InpStat
;  mov eax, dReturn
;  ret
;IsFunctionPtr? endp

IsFunctionPtr? proc pToken:PTOKEN
  local dParenthesesCount:DWORD, dReturn:DWORD, InpStat:INP_STAT

  OCall xbx::IncFile.InputStatusSave, addr InpStat
  mov dReturn, FALSE
  inc [xbx].$Obj(IncFile).bSkipLinePP
  mov xax, pToken
  test xax, xax
  jz @Exit
  
  ;Search for the first parenthesis
  .while CHRA ptr [xax] != '('
    OCall xbx::IncFile.GetNextTokenC
    test xax, xax
    jz @Exit
    cmp CHRA ptr [xax], ';'
    jz @Exit
    cmp CHRA ptr [xax], '{'                             ;Struct body, its 1st member may be a
    jz @Exit                                            ;  function pointer => don't look inside
  .endw
  
  mov dParenthesesCount, 1
  .while dParenthesesCount != 0
    OCall xbx::IncFile.GetNextTokenC
    test xax, xax
    jz @Exit
    .continue .if !IsIfLevelActive?(InpStat)
    .if CHRA ptr [xax] == '('
      inc dParenthesesCount
    .elseif CHRA ptr [xax] == ')'
      dec dParenthesesCount
    .endif
    cmp CHRA ptr [xax], ';'
    jz @Exit
  .endw

  OCall xbx::IncFile.GetNextTokenC
  test xax, xax
  jz @Exit
  .if CHRA ptr [xax] == '('
    mov dReturn, TRUE
  .endif

@Exit:
  dec [xbx].$Obj(IncFile).bSkipLinePP
  OCall xbx::IncFile.InputStatusLoad, addr InpStat
  mov eax, dReturn
  ret
IsFunctionPtr? endp

; --------------------------------------------------------------------------------------------------
; Procedure:  IsUnionStruct?
; Purpose:    Check if token is "union" or "struct".
; Arguments:  Arg1: -> token.
; Return:     eax = TRUE if found, otherwise FALSE.

IsUnionStruct? proc pToken:PTOKEN
  mov eax, TRUE
  mov xcx, pToken
  .if !$DoesStringMatchA?([xcx], <struct>)
    .if !$DoesStringMatchA?([xcx], <union>)
      xor eax, eax
    .endif
  .endif
  ret
IsUnionStruct? endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TranslateToken
; Purpose:    Translate tokens like "__export" or "__stdcall".
; Arguments:  Arg1: -> Token.
; Return:     xax -> translated Token.
;             edx = FASLE if no translation occured.

TranslateToken proc pToken:PTOKEN
  OCall pKnwConvTokens::List.Search, pToken
  .if eax != FALSE
    mov edx, ecx
    OCall pKnwConvTokens::List.ItemAt, edx
    mov edx, [xax - sizeof(DWORD)]
    lea xax, [xax + xdx + sizeof(DWORD)]
  .else
    xor edx, edx
    mov xax, pToken
  .endif
  ret
TranslateToken endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TranslateReservedWord
; Purpose:    Check if token is a reserved name, if yes, add a "_" suffix.
;             Names like "Byte" are written exactly so in the headers only if they are not a type,
;             e.g. the members of IN6_ADDR. BYTE, WORD, etc. are types and remain unchanged.
; Arguments:  Arg1: -> Token.
;             Arg2: -> Buffer for translation. Holds translated token + suffix.
; Return:     xax -> Translated token.
;             edx: TRUE if translation occured, otherwise FALSE.

TranslateReservedWord proc pToken:PTOKEN, pTransBuffer:PSTRINGA
  invoke IsReservedWord?, pToken
  .if eax == FALSE
    invoke IsInNameList?, addr TypeLikeNames, pToken
  .endif
  .if eax != FALSE
    OCall xbx::IncFile.ShowInfo, VERBOSITY_DEAFENING, $OfsCStr("reserved word '%hs' replaced"), pToken
    invoke StrECopyA, pTransBuffer, pToken
    invoke StrCopyA, xax, addr szResWordSuffix
    mov xax, pTransBuffer
    mov edx, TRUE
    ret
  .endif
  xor edx, edx
  mov xax, pToken
  ret
TranslateReservedWord endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TranslateMethodName
; Purpose:    Same as TranslateReservedWord for the name of a COM method. "Invoke" is not changed,
;             since COM_MTD_xxx adds a prefix to the name and ObjAsm uses IDispatch.Invoke.
; Arguments:  Arg1: -> Token.
;             Arg2: -> Buffer for translation. Holds translated token + suffix.
; Return:     xax -> Translated token.
;             edx: TRUE if translation occured, otherwise FALSE.

TranslateMethodName proc pToken:PTOKEN, pTransBuffer:PSTRINGA
  invoke StrCompA, pToken, $OfsCStrA("Invoke")
  .if eax == 0
    xor edx, edx
    mov xax, pToken
    ret
  .endif
  invoke TranslateReservedWord, pToken, pTransBuffer
  ret
TranslateMethodName endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TranslateStruct
; Purpose:    Translate known struct.
; Arguments:  Arg1: -> Token.
; Return:     xax -> translated structure.
;             edx = FALSE if no macht found.

TranslateStruct proc uses xdi pToken:PTOKEN
  OCall pKnwConvTypes1::List.Search, pToken             ;Common for TYPES & STRUCTS
  .if eax != FALSE
    mov edx, ecx
    OCall pKnwConvTypes1::List.ItemAt, edx
    mov edx, [xax - sizeof(DWORD)]                      ;edx = length
    lea xax, [xax + xdx + sizeof(DWORD)]
  .else
    mov xdi, pKnwConvTypes3                             ;STRUCT
    OCall xdi::List.Search, pToken
    .if eax != FALSE
      mov edx, ecx
      OCall xdi::List.ItemAt, edx
      mov edx, [xax - sizeof(DWORD)]                    ;edx = length
      lea xax, [xax + xdx + sizeof(DWORD)]
    .else
      xor edx, edx
      lea xax, szUnkType
    .endif
  .endif
  ret
TranslateStruct endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TranslateType
; Purpose:    Translate known type.
; Arguments:  Arg1: -> Token.
; Return:     xax -> translated type.
;             edx = FALSE if no macht found.

TranslateType proc uses xdi pToken:PTOKEN
  OCall pKnwConvTypes1::List.Search, pToken             ;Common for TYPES & STRUCTS
  .if eax != FALSE
    mov edx, ecx
    OCall pKnwConvTypes1::List.ItemAt, edx
    mov edx, [xax - sizeof(DWORD)]                      ;edx = length
    lea xax, [xax + xdx + sizeof(DWORD)]
  .else
    mov xdi, pKnwConvTypes2                             ;TYPE
    OCall xdi::List.Search, pToken
    .if eax != FALSE
      mov edx, ecx
      OCall xdi::List.ItemAt, edx
      mov edx, [xax - sizeof(DWORD)]                    ;edx = length
      lea xax, [xax + xdx + sizeof(DWORD)]
    .else
      xor edx, edx
      mov xax, pToken
    .endif
  .endif
  ret
TranslateType endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TranslateTypeQualifier
; Purpose:    Convert type qualifiers.
; Arguments:  Arg1: -> Type qualifier.
; Return:     xax -> Converted type qualifier.

TranslateTypeQualifier proc pTypeQual:PTOKEN
  OCall pKnwConvTypeQual::List.Search, pTypeQual        ;Ret: eax: TRUE/FALSE, ecx: Index [0..Count]
  .if eax != FALSE
    mov edx, ecx
    OCall pKnwConvTypeQual::List.ItemAt, edx
    mov edx, [xax - sizeof(DWORD)]                      ;edx = length
    lea xax, [xax + xdx + sizeof(DWORD)]                ;xax -> converted string
  .else
    mov xax, pTypeQual
  .endif
  ret
TranslateTypeQualifier endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TranslateNumOperator
; Purpose:    Translate operator in #define lines.
; Arguments:  Arg1: -> Token.
; Return:     xax -> translated or original Token.
;             edx: TRUE if translated, otherwise FALSE.

TranslateNumOperator proc pToken:PTOKEN
  mov xax, pToken
  mov eax, [xax]
  LoadOpConst

  mov edx, TRUE
  .if eax == ">>"
    mov xax, $OfsCStrA("shr")
  .elseif eax == "<<"
    mov xax, $OfsCStrA("shl")
  .elseif eax == '-'
    mov xax, $OfsCStrA("-")
  .elseif eax == '+'
    mov xax, $OfsCStrA("+")
  .elseif eax == '*'
    mov xax, $OfsCStrA("*")
  .elseif eax == '/'
    mov xax, $OfsCStrA("/")
  .elseif eax == '|'
    mov xax, $OfsCStrA("or")
  .elseif eax == '&'
    mov xax, $OfsCStrA("and")
  .elseif eax == '~'
    mov xax, $OfsCStrA("not")
  .elseif eax == '%'
    mov xax, $OfsCStrA("mod")
  .elseif eax == '^'
    mov xax, $OfsCStrA("xor")
  .else
    mov xax, pToken
    xor edx, edx
  .endif
  ret
TranslateNumOperator endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TranslateLogOperator
; Purpose:    Translate operator in #define lines.
; Arguments:  Arg1: -> Token.
; Return:     xax -> translated or original Token.
;             edx: TRUE if translated, otherwise FALSE.

TranslateLogOperator proc pToken:PTOKEN
  mov xax, pToken
  mov eax, [xax]
  LoadOpConst

  mov edx, TRUE
  .if eax == "=="
    mov xax, $OfsCStrA("eq")
  .elseif eax == "!="
    mov xax, $OfsCStrA("ne")
  .elseif eax == "<="
    mov xax, $OfsCStrA("le")
  .elseif eax == ">="
    mov xax, $OfsCStrA("ge")
  .elseif eax == "&&"
    mov xax, $OfsCStrA("and")
  .elseif eax == "||"
    mov xax, $OfsCStrA("or")
  .elseif eax == "<"
    mov xax, $OfsCStrA("lt")
  .elseif eax == ">"
    mov xax, $OfsCStrA("gt")
  .elseif eax == "!"                                    ;"not" works bitwise: not 1 = -2 = TRUE
    mov xax, [xbx].$Obj(IncFile).pStmInpPos
    .if WORD ptr [xax] == '!'                           ;"!!X" => "0 ne X"
      OCall xbx::IncFile.GetNextTokenPP                 ;Consume the second "!"
      mov xax, $OfsCStrA("0 ne")
    .else
      mov xax, $OfsCStrA("0 eq")
    .endif
    mov edx, TRUE
  .else
    mov xax, pToken
    xor edx, edx
  .endif
  ret
TranslateLogOperator endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ConvBasicTypeC
; Purpose:    Convert a basic "C" type to an "asm" type.
; Arguments:  Arg1: C type specifier (see CTS_xxx equates)
; Return:     xax -> asm type string or NULL if not found.

ConvBasicTypeC proc dTypeSpecC:DWORD
  lea xcx, ConvertBasicTypeTable
  xor eax, eax
  .while TRUE
    mov edx, [xcx].CONV_BASIC_TYPE_ENTRY.dSpec
    .break .if xdx == NULL
    .if edx == dTypeSpecC
      mov xax, [xcx].CONV_BASIC_TYPE_ENTRY.pName
      ret
    .endif
    add xcx, sizeof(CONV_BASIC_TYPE_ENTRY)
  .endw
  ret
ConvBasicTypeC endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DeleteSimpleParentheses
; Purpose:    Delete surrounding parentheses.
; Arguments:  None.
; Return:     Nothing.

DeleteSimpleParentheses proc uses xsi
  local InpStat:INP_STAT

  OCall xbx::IncFile.InputStatusSave, addr InpStat
  OCall xbx::IncFile.GetNextTokenPP
  .if xax != NULL && CHRA ptr [xax] == '('
    mov xsi, xax
    OCall xbx::IncFile.GetNextTokenPP
    .if xax != NULL
      .if CHRA ptr [xax] == "-"
        OCall xbx::IncFile.GetNextTokenPP
        test xax, xax
        jz @Exit
      .endif
      mov cl, [xax]
      .if cl >= "0" && cl <= "9"
        OCall xbx::IncFile.GetNextTokenPP
        .if xax != NULL && CHRA ptr [xax] == ')'
          mov BYTE ptr [xsi], PCT_IGNORE                ;Ignore opening parenthesis
          mov BYTE ptr [xax], PCT_IGNORE                ;Ignore closing parenthesis
        .endif
      .endif
    .endif
  .endif
@Exit:
  OCall xbx::IncFile.InputStatusLoad, addr InpStat
  ret
DeleteSimpleParentheses endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SkipCasts
; Purpose:    Skip typecasts in preprocessor lines.
; Arguments:  None.
; Return:     Nothing.

SkipCasts proc uses xdi
  local pToken: PTOKEN, pCastStack:POINTER, bIsName:DWORD, InpStat:INP_STAT

  mov pCastStack, NULL
  mov bIsName, FALSE
  OCall xbx::IncFile.InputStatusSave, addr InpStat
  .while TRUE
    OCall xbx::IncFile.GetNextTokenPP
    .break .if xax == NULL
    mov pToken, xax

    ;Skip MACRO(type) patterns ----------------------------------------------
    .if bIsName == FALSE
      IsValidName? pToken
      .if eax != FALSE
        mov bIsName, TRUE
      .endif
    .endif

    mov xax, pToken
    .if CHRA ptr [xax] == '(' && bIsName != FALSE
      mov bIsName, FALSE
      .continue
    .endif

    ;Check for '(' ... <*> ')' pattern --------------------------------------
    mov xax, pToken
    .if CHRA ptr [xax] == '('
      .if pCastStack == NULL
        mov pCastStack, $Create@Stacklist(xcx)          ;xcx aux register
      .else
        Reset@Stacklist pCastStack, xcx                 ;xcx aux register
      .endif
      Add@Stacklist pCastStack, xax, xdx                ;Save '('
      .continue
    .endif

    .if pCastStack != NULL
      .if CHRA ptr [xax] == ')'
        mov BYTE ptr [xax], PCT_IGNORE                  ;Mark ')'
        mov edi, $GetCount@Stacklist(pCastStack)
        .while edi != 0
          dec edi
          mov xax, $GetItem@Stacklist(pCastStack, edi)
          mov BYTE ptr [xax], PCT_IGNORE                ;Mark all tokens in the stack
        .endw
        Destroy@Stacklist pCastStack
        mov pCastStack, NULL
        mov bIsName, FALSE
        .continue
      .endif

      OCall pKnwSimpleTypes::List.Search, pToken
      .if eax == FALSE                                  ;Only Simple Types allowed betw. parentheses
        Destroy@Stacklist pCastStack
        mov pCastStack, NULL
      .else
        Add@Stacklist pCastStack, pToken
      .endif
    .else
      IsValidName? pToken
      mov bIsName, eax
    .endif
  .endw
@Error:
  OCall xbx::IncFile.InputStatusLoad, addr InpStat
  Destroy@Stacklist pCastStack
  ret
SkipCasts endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SkipSimpleBraces
; Purpose:    Skip braces of '(' <number> ')' pattern.
; Arguments:  None.
; Return:     Nothing.

SkipSimpleBraces proc
  local InpStat:INP_STAT

  OCall xbx::IncFile.InputStatusSave, addr InpStat
  .repeat
    IsValidName? [xbx].$Obj(IncFile).pStmInpPos
    .if eax != FALSE
      invoke DeleteSimpleParentheses                    ;Remove them from input stream
    .endif
    OCall xbx::IncFile.GetNextTokenPP
  .until xax == NULL
  OCall xbx::IncFile.InputStatusLoad, addr InpStat
  ret
SkipSimpleBraces endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SkipBraces
; Purpose:    Skip all tokens between braces.
; Arguments:  Arg1: opening brace.
;             Arg2: closing brace.
; Return:     xax -> Last token (closing brace) or NULL.
; Note:       On enter, the opening brace is already consumed.

SkipBraces proc uses xsi cOpenBrace:CHRA, cCloseBrace:CHRA
  mov esi, 1
  .repeat
    OCall xbx::IncFile.GetNextTokenC
    .break .if xax == NULL
    mov cl, [xax]
    .if cl == cOpenBrace
      inc esi
    .elseif cl == cCloseBrace
      dec esi
    .endif
  .until ZERO?
  ret
SkipBraces endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GetInterfaceName
; Purpose:    Get the name of an interface.
; Arguments:  Arg1: -> Source Name.
;             Arg2: -> Destination Interface.
; Return:     Nothing.

GetInterfaceName proc uses xdi xsi pName:PSTRINGA, pInterface:PSTRINGA
  mov xsi, pName
  mov xdi, pInterface
  mov cl, 0
  .repeat
    lodsb
    .if al != "_"
      inc cl
    .elseif cl != 0
      mov al, 0
    .endif
    stosb
  .until al == 0
  ret
GetInterfaceName endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SkipName
; Purpose:    Skip name of a struct/union.
; Arguments:  Arg1: -> Name.
;             Arg2: Name flags. if != 0 => skip parentheses.
; Return:     Nothing.

SkipName proc pName:PSTRINGA, dFlags:DWORD
  .if pName != NULL
    OCall xbx::IncFile.GetNextTokenC                    ;Skip name
    mov eax, dFlags
    .if eax != 0
      OCall xbx::IncFile.PeekNextTokenC
      .if xax != NULL && CHRA ptr [xax] == '('
        .while TRUE
          OCall xbx::IncFile.GetNextTokenC
          .break .if xax == NULL
          .break .if CHRA ptr [xax] == ')'
        .endw
      .endif
    .endif
  .endif
  ret
SkipName endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SkipAnnotations
; Purpose:    Skip all comming annotations.
; Arguments:  Arg1: -> Token.
;             xbx -> IncFile.
; Return:     xax -> Next Token or NULL. If xax == NULL, ZERO is set.

SkipAnnotations proc pToken:PTOKEN
  OCall pKnwAnnotations::List.Search, pToken
  .if eax != FALSE
    OCall xbx::IncFile.GetNextTokenC
    .if xax != NULL
      .if CHRA ptr [xax] == '('
        invoke SkipBraces, '(', ')'
        OCall xbx::IncFile.GetNextTokenC
      .endif
      .if xax != NULL
        invoke SkipAnnotations, xax                     ;Check next Token recursively
      .endif
    .endif
  .else
    mov xax, pToken                                     ;If no annotation found, return old Token
    cmp xax, NULL
  .endif
  ret
SkipAnnotations endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SkipMacros
; Purpose:    Skip all comming macros.
; Arguments:  Arg1: -> Token.
;             xbx -> IncFile.
; Return:     xax -> Next Token or NULL. If xax == NULL, ZERO is set.

SkipMacros proc pToken:PTOKEN
  invoke IsMacro?, pToken
  .if eax != 0
    OCall xbx::IncFile.GetNextTokenC
    .if xax != NULL
      .if CHRA ptr [xax] == '('
        invoke SkipBraces, '(', ')'
        OCall xbx::IncFile.GetNextTokenC
      .endif
      .if xax != NULL
        invoke SkipMacros, xax                          ;Check next Token recursively
      .endif
    .endif
  .else
    mov xax, pToken
    cmp xax, NULL
  .endif
  ret
SkipMacros endp

; --------------------------------------------------------------------------------------------------
; Procedure:  If_ElIf
; Purpose:    Process "#if"/"#elif" lines.
; Arguments:  Arg1: PP conditional type: "#if" or "#elif".
; Return:     Nothing.

If_ElIf proc uses xdi xsi bCondType:DWORD
  local Evtor:$Obj(Evaluator)
  local InpStat:INP_STAT, bCondResult:BYTE
  local cDefNames[1024]:CHRA                            ;Names tested with defined(), ZTC separated

  ;Static evaluation: a condition that is known to be TRUE or FALSE (see "Predefined Symbols")
  ;is resolved here. Only conditions with an unknown result are written as if/elseif.
  movzx esi, [xbx].$Obj(IncFile).bCondIfLevel
  .if bCondType == PCT_ELIF && [xbx].$Obj(IncFile).bCondHistory[xsi - 1] == PPR_TRUE
    mov bCondResult, PPR_FALSE                          ;A previous branch is always taken
    SkipPPLine
    jmp @SetState
  .endif

  OCall xbx::IncFile.InputStatusSave, addr InpStat
  New Evtor::Evaluator
  OCall Evtor::Evaluator.Init, xbx
  OCall Evtor::Evaluator.Evaluate                       ;Evaluate conditional expression
  mov bCondResult, al                                   ;al = PPR_FALSE, PPR_TRUE or PPR_UNKNOWN
  OCall Evtor::Evaluator.Done
  OCall xbx::IncFile.InputStatusLoad, addr InpStat

  ;History: TRUE if a branch is always taken, UNKNOWN if a branch may be taken, otherwise FALSE
  movzx esi, [xbx].$Obj(IncFile).bCondIfLevel
  mov al, bCondResult
  .if bCondType == PCT_IF
    mov [xbx].$Obj(IncFile).bCondHistory[xsi - 1], al
  .elseif al == PPR_TRUE
    mov [xbx].$Obj(IncFile).bCondHistory[xsi - 1], PPR_TRUE
  .elseif al == PPR_UNKNOWN
    mov [xbx].$Obj(IncFile).bCondHistory[xsi - 1], PPR_UNKNOWN
  .endif

  .if bCondResult != PPR_UNKNOWN
    ;Known result => nothing to write, except "else" if this level is already written
    .if bCondResult == PPR_TRUE && bCondType == PCT_ELIF && \
        [xbx].$Obj(IncFile).bCondEmitted[xsi - 1] != FALSE
      dec [xbx].$Obj(IncFile).dIndentation
      OCall xbx::IncFile.StmWrite, $OfsCStrA("else")
      OCall xbx::IncFile.StmWriteEoL
      inc [xbx].$Obj(IncFile).dIndentation
      mov [xbx].$Obj(IncFile).bEnableNFCodeLabel, TRUE
    .endif
    SkipPPLine
    jmp @SetState
  .endif

  ;Collect the names tested with defined() in this expression
  OCall xbx::IncFile.InputStatusSave, addr InpStat
  lea xdi, cDefNames
  .while TRUE
    OCall xbx::IncFile.GetNextTokenPP
    .break .if xax == NULL
    .if $DoesStringMatchA?([xax], <defined>)
      OCall xbx::IncFile.GetNextTokenPP
      .break .if xax == NULL
      .if CHRA ptr [xax] == '('
        OCall xbx::IncFile.GetNextTokenPP
        .break .if xax == NULL
      .endif
      mov xsi, xax
      invoke StrLengthA, xsi
      lea xcx, cDefNames[sizeof(cDefNames) - 2]
      sub xcx, xdi
      .if eax < ecx
        invoke StrECopyA, xdi, xsi
        lea xdi, [xax + 1]                              ;Behind the ZTC
      .endif
    .endif
  .endw
  mov CHRA ptr [xdi], 0                                 ;List terminator
  OCall xbx::IncFile.InputStatusLoad, addr InpStat

  ;Write conditional sentence
  movzx esi, [xbx].$Obj(IncFile).bCondIfLevel
  .if bCondType == PCT_IF || [xbx].$Obj(IncFile).bCondEmitted[xsi - 1] == FALSE
    ;First written condition of this level (previous branches, if any, were FALSE)
    OCall xbx::IncFile.StmWrite, $OfsCStrA("if ")
    movzx esi, [xbx].$Obj(IncFile).bCondIfLevel
    mov [xbx].$Obj(IncFile).bCondEmitted[xsi - 1], TRUE
  .else
    dec [xbx].$Obj(IncFile).dIndentation
    OCall xbx::IncFile.StmWrite, $OfsCStrA("elseif ")
  .endif
  mov [xbx].$Obj(IncFile).bEnableNFCodeLabel, TRUE

  .while TRUE
    OCall xbx::IncFile.GetNextTokenPP
    .break .if xax == NULL
    mov xsi, xax
    .if $DoesStringMatchA?([xsi], <defined>)
      OCall xbx::IncFile.StmWrite, $OfsCBStrA("Defined")
      OCall xbx::IncFile.GetNextTokenPP                 ;Read '('
      .break .if xax == NULL
      mov xsi, xax
      .if CHRA ptr [xsi] == '('                         ;It is written defined or defiend(...)
        OCall xbx::IncFile.StmWrite, xsi
        OCall xbx::IncFile.GetNextTokenPP
        .break .if xax == NULL
        OCall xbx::IncFile.StmWrite, xax
        OCall xbx::IncFile.GetNextTokenPP
        .break .if xax == NULL
        OCall xbx::IncFile.StmWrite, xax
      .else
        OCall xbx::IncFile.StmWriteChar, 28h            ;'('
        OCall xbx::IncFile.StmWrite, xsi
        OCall xbx::IncFile.StmWriteChar, 29h            ;')'
      .endif
    .else
      mov dl, [xsi]
      .if dl >= "0" && dl <= "9"                        ;Check if number (begins with 0..9)
        OCall xbx::IncFile.StmWrite, xsi
      .elseif ((dl >= "A" && dl <= "Z") || (dl >= "a" && dl <= "z") || dl == "_")
        ;Identifier. C evaluates an undefined identifier as 0 and stops evaluating at the first
        ;operand that decides an "&&"/"||". MASM does neither and fails on an undefined symbol,
        ;e.g. "if Defined(X) and X gt 5". => DefinedValue(X) returns X if defined, otherwise 0.
        ;Only names also tested with defined() in the same expression are wrapped, since every
        ;macro call costs an IF nesting level (MASM/UASM limit: 20).
        ;Function-like macro invocations X(...) are written unchanged.
        invoke IsInNameList?, addr cDefNames, xsi
        mov xcx, [xbx].$Obj(IncFile).pStmInpPos
        .if CHRA ptr [xcx] == '(' || eax == FALSE
          OCall xbx::IncFile.StmWrite, xsi
        .else
          OCall xbx::IncFile.StmWrite, $OfsCStrA("DefinedValue(")
          OCall xbx::IncFile.StmWrite, xsi
          OCall xbx::IncFile.StmWriteChar, 29h          ;')'
        .endif
      .else
        ;Logical "!": the MASM operator "not" works bitwise (not 1 = -2 = TRUE) => "0 eq X".
        ;"not Defined(X)" is correct, since Defined returns 0 or -1.
        .if WORD ptr [xsi] == '!'                       ;"!" + ZTC
          mov xax, [xbx].$Obj(IncFile).pStmInpPos
          .if $DoesStringMatchA?([xax], <defined>)
            OCall xbx::IncFile.StmWrite, $OfsCStrA(" not ")
          .else
            invoke TranslateLogOperator, xsi            ;Consumes the second "!" of "!!"
            mov xsi, xax
            OCall xbx::IncFile.StmWriteChar, SPC
            OCall xbx::IncFile.StmWrite, xsi
            OCall xbx::IncFile.StmWriteChar, SPC
          .endif
          .continue
        .endif

        ;Translate operators in an "#if" expression.
        mov ecx, OpConvTabEntries
        lea xax, OpConvTable
        test ecx, ecx
        .while !ZERO?
          mov dx, DCHRA ptr [xax].OP_CONV_ENTRY.wOp
          .if [xsi] == dx
            mov xsi, [xax].OP_CONV_ENTRY.pSubst
            .break
          .endif
          add xax, sizeof(OP_CONV_ENTRY)
          dec ecx
        .endw

        OCall xbx::IncFile.StmWrite, xsi
      .endif
    .endif
  .endw
  OCall xbx::IncFile.StmWriteEoL
  inc [xbx].$Obj(IncFile).dIndentation                  ;Following C-code is indented

@SetState:
  movzx esi, [xbx].$Obj(IncFile).bCondIfLevel
  mrm [xbx].$Obj(IncFile).bCondResult[xsi - 1], bCondResult, al ;Store result
  .if bCondResult == PPR_FALSE
    mov [xbx].$Obj(IncFile).bSkipCondPP, TRUE           ;Swap the PP-command dispatcher tables
    mov [xbx].$Obj(IncFile).bSkipLineC, TRUE
  .else
    mov [xbx].$Obj(IncFile).bSkipCondPP, FALSE
    mov [xbx].$Obj(IncFile).bSkipLineC, FALSE
  .endif

  ret
If_ElIf endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Ifdef_Ifndef
; Purpose:    Process "#ifdef"/"#ifndef" lines.
; Arguments:  Arg1: PP conditional type: "#ifdef" or "#ifndef".
; Return:     Nothing.

Ifdef_Ifndef proc uses xdi xsi bCondType:DWORD
  local pToken:PTOKEN, bCondResult:BYTE, cTransBuffer[128]:CHRA

  OCall xbx::IncFile.GetNextTokenPP
  test xax, xax
  jz @ErrorEoF
  mov pToken, xax

  ;Check if it is a known symbol (see "Predefined Symbols")
  invoke LookupPredefined, pToken
  .if eax == EGN_UNDEF
    mov cl, PPR_FALSE                                   ;Defined? => FALSE
  .elseif eax == EGN_ERROR || eax == EGN_UNKNOWN
    mov cl, PPR_UNKNOWN
  .else
    mov cl, PPR_TRUE
  .endif
  .if cl != PPR_UNKNOWN && bCondType == PCT_IFNDEF
    xor cl, 1                                           ;Swap TRUE <=> FALSE
  .endif
  mov bCondResult, cl

  movzx esi, [xbx].$Obj(IncFile).bCondIfLevel
  mrm [xbx].$Obj(IncFile).bCondResult[xsi - 1], bCondResult, al ;Store result
  mov [xbx].$Obj(IncFile).bCondHistory[xsi - 1], al   ;Store result in history stack

  .if al == PPR_UNKNOWN
    .if bCondType == PCT_IFDEF
      OCall xbx::IncFile.StmWrite, $OfsCStrA("ifdef ")
    .else
      OCall xbx::IncFile.StmWrite, $OfsCStrA("ifndef ")
    .endif
    invoke TranslateReservedWord, pToken, addr cTransBuffer
    OCall xbx::IncFile.StmWrite, xax
    OCall xbx::IncFile.StmCopyRestOfPPLine
    OCall xbx::IncFile.StmWriteEoL
    mov [xbx].$Obj(IncFile).bEnableNFCodeLabel, TRUE
    movzx esi, [xbx].$Obj(IncFile).bCondIfLevel
    mov [xbx].$Obj(IncFile).bCondEmitted[xsi - 1], TRUE
    inc [xbx].$Obj(IncFile).dIndentation                ;Following C-code is indented
  .else
    SkipPPLine                                          ;Known result => nothing to write
  .endif

  .if bCondResult == PPR_FALSE
    mov [xbx].$Obj(IncFile).bSkipCondPP, TRUE           ;Swap the PP-command dispatcher tables
    mov [xbx].$Obj(IncFile).bSkipLineC, TRUE
  .else
    mov [xbx].$Obj(IncFile).bSkipCondPP, FALSE
    mov [xbx].$Obj(IncFile).bSkipLineC, FALSE
  .endif
  ret

@ErrorEoF:
  OCall xbx::IncFile.ShowError, $OfsCStr("unexpected EOL")
  OCall xbx::IncFile.StmWrite, $OfsCStrA("if 0; unexpected EOL")
  OCall xbx::IncFile.StmWriteEoL
  movzx esi, [xbx].$Obj(IncFile).bCondIfLevel
  mov [xbx].$Obj(IncFile).bCondEmitted[xsi - 1], TRUE
  inc [xbx].$Obj(IncFile).dIndentation
  SkipPPLine
  ret
Ifdef_Ifndef endp

; --------------------------------------------------------------------------------------------------
; Procedure:  WriteStackList
; Purpose:    Writes tokens contained in a StackList to the output stream.
; Arguments:  Arg1: -> StackList.
; Return:     Nothing.

WriteStackList proc uses xdi xsi pStackList:POINTER
  local bAddSpace:DWORD, pToken:PTOKEN

  mov edi, $GetCount@Stacklist(pStackList)
  .if edi != 0
    xor esi, esi
    mov bAddSpace, FALSE
    .while edi != 0
      mov xax, $GetItem@Stacklist(pStackList, esi)
      inc esi
      .if CHRA ptr [xax] == '('
        mov bAddSpace, FALSE
      .else
        mov pToken, xax
        mov eax, $GetCount@Stacklist(pStackList)
        .if esi >= eax
          mov bAddSpace, FALSE
        .else
          mov xax, $GetItem@Stacklist(pStackList, esi)
          .if CHRA ptr [xax] == ')' || CHRA ptr [xax] == "."
            mov bAddSpace, FALSE
          .else
            mov bAddSpace, TRUE
          .endif
        .endif
        invoke TranslateNumOperator, pToken
      .endif
      OCall xbx::IncFile.StmWrite, xax
      .if bAddSpace != FALSE
        OCall xbx::IncFile.StmWriteChar, SPC
      .endif
      dec edi
    .endw
  .else
    OCall xbx::IncFile.StmWriteChar, "0"
  .endif
  ret
WriteStackList endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GetCallConvString
; Purpose:    Return the correct calling convention.
; Arguments:  Arg1: -> CallConv qualifier (PTQ_xxx).
; Return:     xax -> CallConv string. Can not be NULL.

GetCallConvString proc dQualifiers:DWORD
  mov ecx, dQualifiers
  .ifBitSet ecx, PTQ_CDECL
    mov xax, $OfsCStrA("c")
  .elseIfBitSet ecx, PTQ_SYSCALL
    mov xax, $OfsCStrA("syscall")
  .elseIfBitSet ecx, PTQ_FASTCALL
    mov xax, $OfsCStrA("fastcall")
  .elseIfBitSet ecx, PTQ_VECTORCALL
    mov xax, $OfsCStrA("vectorcall")
  .elseIfBitSet ecx, PTQ_PASCAL
    mov xax, $OfsCStrA("pascal")
  .elseIfBitSet ecx, PTQ_STDCALL
    mov xax, $OfsCStrA("WIN_STD_CALL_CONV")
  .else
    ;No explicit qualifier => use the -k switch
    mov ecx, $ObjTmpl(Application).Options.dDefaultCallConv
    .if ecx == CALLCONV_CDECL
      mov xax, $OfsCStrA("c")
    .elseif ecx == CALLCONV_PASCAL
      mov xax, $OfsCStrA("pascal")
    .elseif ecx == CALLCONV_SYSCALL
      mov xax, $OfsCStrA("syscall")
    .elseif ecx == CALLCONV_FASTCALL
      mov xax, $OfsCStrA("fastcall")
    .elseif ecx == CALLCONV_VECTORCALL
      mov xax, $OfsCStrA("vectorcall")
    .else                                               ;CALLCONV_STDCALL or not specified
      mov xax, $OfsCStrA("WIN_STD_CALL_CONV")
    .endif
  .endif
  ret
GetCallConvString endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GetProtoQualifier
; Purpose:    Check proto qualifier (E.g. CALLBACK, WINAPI, WINGDIAPI, THEMEAPI, etc.).
; Arguments:  Arg1: -> Token.
; Return:     xax -> List item or NULL if not found.
; Link:       https://learn.microsoft.com/en-us/cpp/cpp/declspec?view=msvc-170

GetProtoQualifier proc pToken:PTOKEN
  local InpStat:INP_STAT, dLevel:DWORD

  mov xax, pToken
  ;Check for MS extended attribute for storage-class information (align, deprecated, noinline, ...)
  .if $DoesStringMatchA?([xax], <__declspec>)
    OCall xbx::IncFile.InputStatusSave, addr InpStat
    OCall xbx::IncFile.GetNextTokenC
    .if xax != NULL && CHRA ptr [xax] == '('
      OCall xbx::IncFile.GetNextTokenC
      .if xax != NULL
        mov pToken, xax                                 ;Remember only the first token
        mov dLevel, 1                                   ;  and ignore the rest up to the closing
        .while dLevel != 0                              ;  parenthesis
          OCall xbx::IncFile.GetNextTokenC
          test xax, xax
          jz @Exit
          mov cl, [xax]
          .if cl == ')'
            dec dLevel
          .elseif cl == '('
            inc dLevel
          .endif
        .endw
      .else
        OCall xbx::IncFile.InputStatusLoad, addr InpStat
      .endif
    .else
@@:
      OCall xbx::IncFile.InputStatusLoad, addr InpStat
    .endif
  .endif

  OCall pKnwQualifiers::List.Search, pToken
  .if eax != FALSE
    mov edx, ecx
    OCall pKnwQualifiers::List.ItemAt, edx
  .else
    OCall pNewQualifiers::List.Search, pToken
    .if eax != FALSE
      mov edx, ecx
      OCall pNewQualifiers::List.ItemAt, edx
    .endif
  .endif

@Exit:
  ret
GetProtoQualifier endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GetBlockName
; Purpose:    Find name of a struct/union, if any.
; Arguments:  Arg1: -> Buffer used when the name is a macro invocation.
; Return:     xax -> Block Name or NULL.
;             edx = flags (if name is a macro).

GetBlockName proc uses xdi xsi pMacroNameBuffer:PSTRINGA
  local dBraceCount:DWORD, dFlags:DWORD
  local pName:PSTRINGA, InpStat:INP_STAT, PrevOutStat:STMOUT_STAT

  mov pName, NULL
  mov dFlags, FALSE
  OCall xbx::IncFile.InputStatusSave, addr InpStat
  inc [xbx].$Obj(IncFile).bSkipLinePP

  ;Skip declaration ---------------------------------------------------------
  mov dBraceCount, 1
  .while dBraceCount != 0
    OCall xbx::IncFile.GetNextTokenC
    .break .if xax == NULL
    .continue .if !IsIfLevelActive?(InpStat)
    .if CHRA ptr [xax] == '{'
      inc dBraceCount
    .elseif CHRA ptr [xax] == '}'
      dec dBraceCount
    .endif
  .endw

  .if xax != NULL
    OCall xbx::IncFile.GetNextTokenC
    .if xax != NULL && CHRA ptr [xax] != ';'            ;Statement terminator
      .if CHRA ptr [xax] == '*'
        jmp @Exit
      .endif
      mov pName, xax

      ;There may come a type qualifier or a '*' in which case there is no name
      invoke TranslateTypeQualifier, xax
      .if CHRA ptr [xax] == 0
        mov pName, NULL
        jmp @Exit
      .endif

      invoke IsMacro?, pName
      .if eax != 0
        mov dFlags, TRUE
        .if eax == 2
          mov edx, ecx
          OCall pKnwMacros::List.ItemAt, edx
          mov edx, [xax - sizeof(DWORD)]                ;edx = length
          mov ecx, [xax + xdx]
          BitSet ecx, MCF_KNOWN                         ;Just in case
        .else
          xor ecx, ecx
        .endif
        
        ;Render the macro into a buffer to get the name
        StmOutSave PrevOutStat                          ;Save output stream status
        mov [xbx].$Obj(IncFile).dIndentation, 0
        m2m [xbx].$Obj(IncFile).pStmOutPos, pMacroNameBuffer, xax   ;Write into this buffer
        mov edx, ecx
        invoke RenderMacroCall, pName, edx, FALSE
        StmOutLoad PrevOutStat                          ;Restore initial output stream status
        m2m pName, pMacroNameBuffer, xax
      .endif

    .endif
  .endif

@Exit:
  dec [xbx].$Obj(IncFile).bSkipLinePP
  OCall xbx::IncFile.InputStatusLoad, addr InpStat
  mov xax, pName
  mov edx, dFlags
  ret
GetBlockName endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ConvertNumber
; Purpose:    Converts number from C syntax to MASM syntax.
; Arguments:  xsi -> Input stream.
;             xdi -> Output stream.
; Return:     Nothing.
; Note:       Must preserve ecx edx.

ConvertNumber proc uses xcx xdx
  local pStart:POINTER

  mov pStart, xdi                                       ;Remember the start of the output
  xor eax, eax
  mov cx, [xsi]
  .if cx == "x0" || cx == "X0"
    add xsi, 2
    .if CHRA ptr [xsi] > "9"
      mov al, "0"
      stosb
    .endif
    mov dl, 1                                           ;Bit 0: hexadecimal
  .elseif cx == "b0" || cx == "B0"                      ;Binary literal (C23, GNU/MSVC extension)
    add xsi, 2
    mov dl, 4                                           ;Bit 2: binary
  .else
    mov dl, 0
  .endif
  xor ecx, ecx
  .while TRUE
    mov al, [xsi]
    ;Is alphanumeric?
    .if al != "?" && al != "@" && al != "_"
      .if al < "A" || al > "Z"
        .if al < "a" || al > "z"
          .if al < "0" || al > "9"
            ;FALSE
            .if al == "."
              or dl, 2
            .else
              .break
            .endif
          .endif
        .endif
      .endif
    .endif
    movsb
    inc ecx
  .endw
  mov dh, 0
  .if ecx > 3
    mov ax, [xdi - 3]
    or ax, 2020h
    .if al == "i"
      mov ax, [xdi - 2]
      .if ax == "46" || ax == "23" || eax == "61"
        lea xdi, [xdi - 3]
        inc dh
      .endif
    .elseif ah == "i" && CHRA ptr [xdi - 1] == "8"
      lea xdi, [xdi - 2]
      inc dh
    .elseif ecx > 4
      mov eax, [xdi - 4]
      or al, 20h
      .if eax == "821i"
        lea xdi, [xdi - 4]
        inc dh
      .endif
    .endif
    .if dh != 0
      mov al, [xdi - 1]
      or al, 20h
      .if al == "u"
        dec xdi
      .endif
      jmp @Skip
    .endif
  .endif
  .if ecx > 1
    mov al, [xdi - 1]
    or al, 20h
    .if al == "l" || al == "u"
      ;Remove all integer suffixes: any combination of u/U and l/L/ll/LL, e.g. 1UL, 1ULL, 1LLU
      .repeat
        dec xdi
        dec ecx
        .break .if ecx < 2
        mov al, [xdi - 1]
        or al, 20h
      .until (al != "l") && (al != "u")
    .elseif al == "e"
      ;Decimal exponent without a decimal point, e.g. 1e+300 => 1.0E+300 (MASM needs a ".")
      test dl, 3                                        ;Neither hex nor float yet?
      .if ZERO?
        mov al, [xsi]
        .if (al == "-") || (al == "+")
          mov CHRA ptr [xdi - 1], "."
          mov al, "0"
          stosb
          mov al, "e"
          stosb
          or dl, 2                                      ;It is a float now
        .endif
      .endif
      test dl, 2
      .if !ZERO?
        mov CHRA ptr [xdi - 1], "E"
        mov al, [xsi]
        .if al == "-" || al == "+"
          movsb
          .while TRUE
            mov al, [xsi]
            .if al >= "A"
              or al, 20h
            .endif
            .if (((al >= "0") && (al <= "9")) || (al == "f") || (al == "l"))
              movsb
            .else
              .break
            .endif
          .endw
        .endif
      .endif
    .endif
    test dl, 2
    .if !ZERO?
      mov al, [xdi - 1]
      or al,20h
      .if (al == "f") || (al == "l")
        dec xdi
      .endif
    .endif
  .endif
@Skip:
  test dl, 1
  .if !ZERO?
    mov al, "h"
    stosb
  .elseif dl & 4                                        ;Binary => MASM "y" suffix
    mov al, "y"
    stosb
  .else
    test dl, 2
    .if ZERO?                                           ;Not a float
      ;C octal literal (leading 0 followed only by octal digits) => add MASM "o" suffix
      mov xcx, pStart
      .if CHRA ptr [xcx] == '0'
        inc xcx
        .if xcx < xdi                                   ;More than one digit
          .repeat
            mov al, [xcx]
            .break .if (al < '0') || (al > '7')
            inc xcx
          .until xcx == xdi
          .if xcx == xdi
            mov al, "o"
            stosb
          .endif
        .endif
      .endif
    .endif
  .endif
  ret
ConvertNumber endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AddEscStr
; Purpose:    Add some chars to the output stream.
; Arguments:  xsi -> Input stream.
;             xdi -> Output stream.
; Return:     Nothing.
; Note:       Must preserve ecx edx.
;             ch: bit 0 = 1: previous item is enclosed in '"'
;                 bit 1 = 1: no previous char

AddEscStr proc
  push xax
  .if ch == 0
    mov al, '"'
    stosb
  .endif
  .if !(ch & 2)
    mov al, ','
    stosb
  .endif
  pop xax
  xchg al, ah
  stosw
  mov al, "h"
  stosb
  ret
AddEscStr endp

; --------------------------------------------------------------------------------------------------
; Procedure: GetStringLiteral
; Purpose:   String processing.
; Arguments: xsi -> Input stream.
;            xdi -> Output stream.
; Return:    Nothing.
; Note:      Must preserve ecx edx.
;            ch: bit 0 = 1: previous item is enclosed in '"'
;                bit 1 = 1: no previous char

GetStringLiteral proc uses xcx
  mov ch, 2
  .repeat
    lodsb
    .if al == '\'
      lodsb
      .if al >= '0' && al <= '7'
        .if ch == 0
          mov al, '"'
          stosb
        .endif
        .if !(ch & 2)                                   ;No leading comma
          mov al, ','
          stosb
        .endif
        dec xsi
        mov cl, 3
        .while cl != 0
          mov al, [xsi]
          .if al >= '0' && al <= '7'
            stosb
          .else
            .break
          .endif
          inc xsi
          dec cl
        .endw
        .if cl != 3
          mov al, 'o'
          stosb
        .endif
      .elseif al == 'a'
        mov ax, "07"
        invoke AddEscStr
      .elseif al == 'b'
        mov ax, "08"
        invoke AddEscStr
      .elseif al == 'f'
        mov ax, "0C"
        invoke AddEscStr
      .elseif al == 'n'
        mov ax, "0A"
        invoke AddEscStr
      .elseif al == 'r'
        mov ax, "0D"
        invoke AddEscStr
      .elseif al == 't'
        mov ax, "09"
        invoke AddEscStr
      .elseif al == 'v'
        mov ax, "0B"
        invoke AddEscStr
      .elseif al == 'x'
        .if ch == 0
          mov al, '"'
          stosb
        .endif
        .if !(ch & 2)                                   ;No leading comma
          mov al, ','
          stosb
        .endif
        mov cl, 3
        .while cl != 0
          mov al, [xsi]
          or al, 20h
          .if al >= '0' && al <= '9'
            stosb
          .elseif al >= 'a' && al <= 'f'
            .if cl == 3
              mov CHRA ptr [xdi], '0'
              inc xdi
            .endif
            stosb
          .else
            .break
          .endif
          inc xsi
          dec cl
        .endw
        .if cl != 3
          mov al, 'h'
          stosb
        .endif
      .elseif al == '"'
        .if ch != 0
          .if !(ch & 2)                                 ;No leading comma
            mov al, ','
            stosb
          .endif
          mov al, '"'
          stosb
        .endif
        stosb
        stosb
        mov ch, 0
        mov al, 0                                       ;.continue jumps to .until => al must not be '"'
        .continue
      .else
        jmp @NormalChar
      .endif
      mov ch, 1
      .continue
    .endif
@NormalChar:
    .if ch != 0
      .if al == '"'
        .break
      .else
        mov ah, al
        .if ch & 1
          mov al, ','
          stosb
        .endif
        mov al, '"'
        stosb
        mov al, ah
      .endif
    .endif
    .if al == 0
      dec xsi
      mov al, '"'
    .endif
    stosb
    mov ch, 0
  .until al == '"'
  ret
GetStringLiteral endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GetCharLiteral
; Purpose:    Convert a C character constant ('A', '\n', '\0', '\x41', '\101', 'LIST', L'\\', ...)
;             into a MASM hexadecimal number (41h, 0Ah, 0h, 41h, 41h, 4C495354h, 5Ch, ...).
;             Multi-character constants are combined like MSVC does (first char = highest BYTE).
; Arguments:  xsi -> Input stream, just after the opening quote.
;             xdi -> Output stream.
; Return:     eax = TRUE if a valid character constant was found, otherwise FALSE (nothing written,
;             xsi undefined). More than 4 characters or a missing closing quote are not valid.
; Note:       Must preserve ecx, edx.

GetCharLiteral proc uses xbx xcx xdx
  xor ebx, ebx                                          ;Value
  xor ecx, ecx                                          ;Character count
  .while TRUE
    lodsb
    .break .if al == "'"                                ;Closing quote
    .if (al == 0) || (ecx == 4)
      xor eax, eax                                      ;Not a valid character constant
      ret
    .endif
    .if al == '\'
      lodsb
      .if (al >= '0') && (al <= '7')                    ;Octal: up to 3 digits
        movzx edx, al
        sub edx, '0'
        mov ah, 2
        .while ah != 0
          mov al, [xsi]
          .break .if (al < '0') || (al > '7')
          shl edx, 3
          sub al, '0'
          or dl, al
          inc xsi
          dec ah
        .endw
        mov al, dl
      .elseif (al == 'x') || (al == 'X')                ;Hexadecimal: any number of digits
        xor edx, edx
        .while TRUE
          mov al, [xsi]
          .if (al >= '0') && (al <= '9')
            sub al, '0'
          .else
            or al, 20h
            .break .if (al < 'a') || (al > 'f')
            sub al, 'a' - 10
          .endif
          shl edx, 4
          or dl, al
          inc xsi
        .endw
        mov al, dl
      .elseif al == 'n'
        mov al, 0Ah
      .elseif al == 'r'
        mov al, 0Dh
      .elseif al == 't'
        mov al, 09h
      .elseif al == 'a'
        mov al, 07h
      .elseif al == 'b'
        mov al, 08h
      .elseif al == 'f'
        mov al, 0Ch
      .elseif al == 'v'
        mov al, 0Bh
      .elseif al == 'e'                                 ;GNU extension
        mov al, 1Bh
      .elseif al == 0
        xor eax, eax
        ret
      .endif                                            ;\\ \' \" \? => the character itself
    .endif
    shl ebx, 8
    mov bl, al
    inc ecx
  .endw
  .if ecx == 0                                          ;'' is not valid
    xor eax, eax
    ret
  .endif

  ;Write ebx as MASM hexadecimal number, e.g. 0Ah, 5Ch, 4C495354h
  mov al, '0'
  stosb
  mov ecx, 8                                            ;Max. 8 nibbles
  mov edx, ebx
  .while ecx > 1                                        ;Skip leading zero nibbles, keep one
    mov eax, edx
    shr eax, 28
    .break .if eax != 0
    shl edx, 4
    dec ecx
  .endw
  .repeat
    mov eax, edx
    shr eax, 28
    .if al < 10
      add al, '0'
    .else
      add al, 'A' - 10
    .endif
    stosb
    shl edx, 4
    dec ecx
  .until ZERO?
  mov al, 'h'
  stosb
  mov eax, TRUE
  ret
GetCharLiteral endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GotoClosingToken
; Purpose:    Move the input pointer to the ending token.
; Arguments:  Arg1: Opening token.
;             Arg2: Closing token.
; Return:     xax -> Closing token or NULL on EoF and SF set.

GotoClosingToken proc uses xsi cOpeningToken:CHRA, cClosingToken:CHRA
  mov xax, [xbx].$Obj(IncFile).pStmInpPos
  mov esi, 1
  .while TRUE                                               ;Search for the next closing token
    mov cl, [xax]
    .if cl ==  cOpeningToken
      inc esi
    .elseif cl == cClosingToken
      dec esi
      .if ZERO?
        test xax, xax                                       ;SF = 0
        .break
      .endif
    .endif
    OCall xbx::IncFile.GetNextTokenC
    test xax, xax
    jz @ErrorEoF
  .endw

@ErrorEoF:
  ret
GotoClosingToken endp

; --------------------------------------------------------------------------------------------------
; Procedure: GotoNextToken
; Purpose:   Move the input pointer to the token.
; Arguments: Arg1: Token.
; Return:    xax -> Token or NULL on EoF.

GotoNextToken proc uses xsi pToken:PTOKEN
  mov xsi, [xbx].$Obj(IncFile).pStmInpPos                   ;pStmInpPos is one token in advance
  cmp CHRA ptr [xsi], 0
  .while !ZERO?
    invoke StrCompA, xsi, pToken
    .if eax == 0
      mov xax, xsi
      .break
    .endif
    OCall xbx::IncFile.GetNextTokenC
    test xax, xax
    mov xsi, xax
  .endw
  ret
GotoNextToken endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GetOnceGuardName
; Purpose:    Build the include guard name for "#pragma once" from the header file name,
;             e.g. "corecrt.h" => "H2I_ONCE_corecrt_h".
; Arguments:  Arg1: -> ANSI buffer (at least MAX_NAME_CHARS + 16 chars).
;             Arg2: -> WIDE header file name.
; Return:     Nothing.

GetOnceGuardName proc uses xdi xsi pBuffer:PSTRINGA, pFileName:PSTRINGW
  mov xdi, pBuffer
  FillStringA [xdi], <H2I_ONCE_>
  add xdi, ??StrLen
  mov xsi, pFileName
  xor ecx, ecx
  .while ecx < MAX_NAME_CHARS - 1
    movzx eax, CHRW ptr [xsi]
    .break .if eax == 0
    .if (eax >= "0" && eax <= "9") || (eax >= "A" && eax <= "Z") || (eax >= "a" && eax <= "z")
      mov [xdi], al
    .else
      mov CHRA ptr [xdi], "_"                           ;'.', '\', '/', '-', ' ', etc.
    .endif
    inc xdi
    add xsi, sizeof(CHRW)
    inc ecx
  .endw
  mov CHRA ptr [xdi], 0
  ret
GetOnceGuardName endp

; --------------------------------------------------------------------------------------------------
; Procedure:  IsInNameList?
; Purpose:    Check if a name is contained in a ZTC separated name list (terminated by an empty
;             string).
; Arguments:  Arg1: -> Name list.
;             Arg2: -> Name.
; Return:     eax = TRUE if found, otherwise FALSE.

IsInNameList? proc uses xdi pList:PSTRINGA, pName:PSTRINGA
  mov xdi, pList
  .while CHRA ptr [xdi] != 0
    invoke StrCompA, xdi, pName
    .if eax == 0
      mov eax, TRUE
      ret
    .endif
    invoke StrEndA, xdi
    lea xdi, [xax + 1]
  .endw
  xor eax, eax
  ret
IsInNameList? endp

; --------------------------------------------------------------------------------------------------
; Procedure:  HasIncludeGuard?
; Purpose:    Check if the translated content is protected by a classic include guard:
;               ifndef NAME             or   if  not Defined(NAME)
;                 NAME equ ...
;               endif
;             Only lines that can be repeated without harm are allowed outside of the guard:
;             "include", "if" / "else" / "endif", ".err" and equates.
; Arguments:  Arg1: -> Translated content (ANSI, CRLF separated lines).
; Return:     eax = TRUE if found, otherwise FALSE.

HasIncludeGuard? proc uses xdi xsi pContent:PSTRINGA
  local cName[MAX_NAME_CHARS]:CHRA, dDepth:DWORD, bFound:DWORD, bInside:DWORD, pLine:PSTRINGA

  mov xsi, pContent
  mov dDepth, 0
  mov bFound, FALSE
  mov bInside, FALSE                                    ;TRUE while xsi is inside the guard
  .while TRUE
    ;Skip blanks and empty lines
    .while CHRA ptr [xsi] == ' ' || CHRA ptr [xsi] == 9 || CHRA ptr [xsi] == 13 || CHRA ptr [xsi] == 10
      inc xsi
    .endw
    .break .if CHRA ptr [xsi] == 0

    .if DWORD ptr [xsi] == "idne" && CHRA ptr [xsi + 4] == 'f'
      .if dDepth != 0
        dec dDepth
        .if ZERO?
          mov bInside, FALSE
        .endif
      .endif

    .elseif WORD ptr [xsi] == "fi" && (CHRA ptr [xsi + 2] == ' ' || CHRA ptr [xsi + 2] == 'n' || CHRA ptr [xsi + 2] == 'd' || CHRA ptr [xsi + 2] == 'b' || CHRA ptr [xsi + 2] == 'i')
      .if dDepth == 0
        ;Get the name
        xor ecx, ecx
        .if DWORD ptr [xsi] == "dnfi" && WORD ptr [xsi + 4] == "fe" && CHRA ptr [xsi + 6] == ' '
          lea xcx, [xsi + 7]                            ;"ifndef NAME"
        .elseif DWORD ptr [xsi + 2] == "on  " && DWORD ptr [xsi + 6] == "eD t" && DWORD ptr [xsi + 10] == "enif" && WORD ptr [xsi + 14] == "(d"
          lea xcx, [xsi + 16]                           ;"if  not Defined(NAME)"
        .endif
        .if xcx != NULL
          mov pLine, xsi
          mov xsi, xcx
          lea xdi, cName
          xor ecx, ecx
          .while ecx < MAX_NAME_CHARS - 1
            mov al, [xsi]
            .break .if al == 13 || al == 10 || al == ' ' || al == 0 || al == ';' || al == ')'
            mov [xdi], al
            inc xsi
            inc xdi
            inc ecx
          .endw
          mov CHRA ptr [xdi], 0
          .if CHRA ptr [xsi] == ')'
            inc xsi
          .endif
          .if ecx != 0 && (CHRA ptr [xsi] == 13 || CHRA ptr [xsi] == 10)
            ;Next line: "NAME equ"
            .while CHRA ptr [xsi] == ' ' || CHRA ptr [xsi] == 13 || CHRA ptr [xsi] == 10
              inc xsi
            .endw
            lea xdi, cName
            .while CHRA ptr [xdi] != 0
              mov al, [xdi]
              .break .if al != [xsi]
              inc xsi
              inc xdi
            .endw
            .if CHRA ptr [xdi] == 0 && CHRA ptr [xsi] == ' ' && DWORD ptr [xsi + 1] == " uqe"
              mov bFound, TRUE
              mov bInside, TRUE
            .endif
          .endif
          mov xsi, pLine
        .endif
      .endif
      inc dDepth

    .elseif bInside == FALSE && CHRA ptr [xsi] != ';'
      .if DWORD ptr [xsi] == "lcni" && DWORD ptr [xsi + 4] == " edu"
      .elseif DWORD ptr [xsi] == "esle"
      .elseif DWORD ptr [xsi] == "rre."
      .else
        ;"NAME equ"?
        mov xdi, xsi
        .while CHRA ptr [xdi] != ' ' && CHRA ptr [xdi] != 13 && CHRA ptr [xdi] != 10 && CHRA ptr [xdi] != 0
          inc xdi
        .endw
        .if CHRA ptr [xdi] != ' ' || DWORD ptr [xdi + 1] != " uqe"
          xor eax, eax                                  ;Code outside of the guard
          ret
        .endif
      .endif
    .endif

    ;Skip the rest of the line
    .while CHRA ptr [xsi] != 10 && CHRA ptr [xsi] != 0
      inc xsi
    .endw
  .endw
  mov eax, bFound
  ret
HasIncludeGuard? endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EmitPendingAliases
; Purpose:    Write the deferred "Alias typedef Struct" lines of a struct that has just been
;             defined (see RenderFurtherTypes).
; Arguments:  Arg1: -> Struct name.
;             xbx -> IncFile.
; Return:     Nothing.

EmitPendingAliases proc uses xdi xsi pStruct:PSTRINGA
  local bGuard:DWORD

  mov xax, pStruct
  .if xax == NULL || CHRA ptr [xax] == 0
    ret
  .endif
  mov xsi, pPendingAliases
  .ColForEach [xsi]
    mov xdi, xax                                        ;xdi -> Alias
    mov edx, [xax - sizeof(DWORD)]
    lea xax, [xax + xdx + sizeof(DWORD)]                ;xax -> Struct
    invoke StrCompA, xax, pStruct
    .if eax == 0
      OCall pRunStructs::List.Search, xdi               ;The structure can have this name already
      mov bGuard, eax
      .if eax != FALSE
        OCall xbx::IncFile.StmWriteF, $OfsCStrA("ifndef %hs"), xdi
        OCall xbx::IncFile.StmWriteEoL
      .endif
      OCall xbx::IncFile.StmWriteF, $OfsCStrA("%hs typedef %hs"), xdi, pStruct
      OCall xbx::IncFile.StmWriteEoL
      .if bGuard != FALSE
        OCall xbx::IncFile.StmWrite, $OfsCStrA("endif")
        OCall xbx::IncFile.StmWriteEoL
      .endif
    .endif
  .ColNext
  ret
EmitPendingAliases endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LookupPredefined
; Purpose:    Look up a symbol in the list "Predefined Symbols" (h2inc+.ini / H2I_KnwPredefined.lst).
;             Values: "undef"   = not defined
;                     "defined" = defined, value not known
;                     "unknown" = may be defined or not (decided when assembling)
;                     number    = defined with this value (decimal, 0x... or ...h)
; Arguments:  Arg1: -> Symbol name.
; Return:     eax = EGN_UNDEF, EGN_STRING, EGN_UNKNOWN, EGN_NUMBER or EGN_ERROR if not listed.
;             ecx = Value if EGN_NUMBER, otherwise 0.

LookupPredefined proc uses xsi pName:PSTRINGA
  OCall pKnwPredefined::List.Search, pName
  .if eax == FALSE
    mov eax, EGN_ERROR
    xor ecx, ecx
    ret
  .endif
  mov edx, ecx
  OCall pKnwPredefined::List.ItemAt, edx
  mov edx, [xax - sizeof(DWORD)]
  lea xsi, [xax + xdx + sizeof(DWORD)]                  ;xsi -> Value
  mov eax, [xsi]
  or eax, 20202020h                                     ;Lower case
  .if eax == "ednu"                                     ;"undef"
    mov eax, EGN_UNDEF
    xor ecx, ecx
    ret
  .endif
  .if eax == "ifed"                                     ;"defined"
    mov eax, EGN_STRING
    xor ecx, ecx
    ret
  .endif
  .if eax == "nknu"                                     ;"unknown"
    mov eax, EGN_UNKNOWN
    xor ecx, ecx
    ret
  .endif
  mov cl, [xsi]
  .if (cl >= "0" && cl <= "9")
    invoke ComParseNum, xsi
    mov ecx, eax
    mov eax, EGN_NUMBER
    ret
  .endif
  mov eax, EGN_STRING                                   ;Anything else: defined
  xor ecx, ecx
  ret
LookupPredefined endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SymDefine
; Purpose:    Record a symbol written in this run (run symbol table) and check for conflicts.
; Arguments:  Arg1: -> Symbol name.
;             Arg2: Symbol kind (SYM_EQU, SYM_MACRO, SYM_PROTO, SYM_TYPE).
;             xbx -> IncFile.
; Return:     eax = TRUE if the symbol already exists with another kind, or as an equate when an
;             equate is defined again (MASM can't redefine numeric equates), otherwise FALSE.

SymDefine proc uses xdi pName:PSTRINGA, dKind:DWORD
  mov xax, pName
  .if xax == NULL || CHRA ptr [xax] == 0
    xor eax, eax
    ret
  .endif
  OCall pRunSymbols::List.Search, pName
  .if eax != FALSE
    mov edx, ecx
    OCall pRunSymbols::List.ItemAt, edx
    mov edx, [xax - sizeof(DWORD)]
    mov ecx, [xax + xdx]                                ;ecx = recorded kind
    xor eax, eax
    .if ecx != dKind || ecx == SYM_EQU
      mov eax, TRUE
    .endif
    ret
  .endif
  invoke StrLengthA, pName
  invoke InsertAttr, pRunSymbols, pName, eax, dKind
  xor eax, eax
  ret
SymDefine endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ClassifyDefine
; Purpose:    Classify the body of an object-like #define (rest of the PP line).
;             DBC_CODE:    contains ';', an assignment '=' or "return".
;             DBC_TYPEPTR: only qualifiers, one known type name and at least one '*',
;                          e.g. "const GUID * __MIDL_CONST".
;             DBC_NORMAL:  everything else.
; Arguments:  xbx -> IncFile. The input stream is positioned after the macro name.
; Return:     eax = DBC_xxx. If DBC_TYPEPTR: xdx -> type name, ecx = pointer count.
;             The input stream is not changed.

ClassifyDefine proc uses xdi xsi
  local InpStat:INP_STAT, dPtrCount:DWORD, pType:PSTRINGA, dOther:DWORD, dResult:DWORD

  OCall xbx::IncFile.InputStatusSave, addr InpStat
  mov dPtrCount, 0
  mov pType, NULL
  mov dOther, 0
  mov dResult, DBC_NORMAL
  .while TRUE
    OCall xbx::IncFile.GetNextTokenPP
    .break .if xax == NULL
    mov xsi, xax
    mov al, [xsi]
    .if al == ';'                                       ;Statement. Note: "{ 0 }" alone is an
      mov dResult, DBC_CODE                             ;  initializer, valid as text equate
      .break
    .endif
    .if al == '{' || al == '}'
      inc dOther
      .continue
    .endif
    .if al == '=' && CHRA ptr [xsi + 1] == 0            ;Assignment, not "=="
      mov dResult, DBC_CODE
      .break
    .endif
    .if $DoesStringMatchA?([xsi], <return>)
      mov dResult, DBC_CODE
      .break
    .endif
    .if al == '*' && CHRA ptr [xsi + 1] == 0
      inc dPtrCount
      .continue
    .endif
    .continue .if $DoesStringMatchA?([xsi], <const>)
    .continue .if $DoesStringMatchA?([xsi], <volatile>)
    .continue .if $DoesStringMatchA?([xsi], <__MIDL_CONST>)
    .continue .if $DoesStringMatchA?([xsi], <FAR>)
    .continue .if $DoesStringMatchA?([xsi], <NEAR>)
    .continue .if $DoesStringMatchA?([xsi], <far>)
    .continue .if $DoesStringMatchA?([xsi], <near>)
    .continue .if $DoesStringMatchA?([xsi], <__unaligned>)
    .continue .if $DoesStringMatchA?([xsi], <UNALIGNED>)
    .continue .if $DoesStringMatchA?([xsi], <struct>)
    .continue .if $DoesStringMatchA?([xsi], <union>)
    IsValidName? xsi
    .if eax != FALSE && pType == NULL
      mov pType, xsi
    .else
      inc dOther
    .endif
  .endw

  .if dResult == DBC_NORMAL && dPtrCount != 0 && pType != NULL && dOther == 0
    ;Is the name a known type?
    IsStructure? pType
    .if eax == FALSE
      OCall pKnwSimpleTypes::List.Search, pType
    .endif
    .if eax == FALSE
      OCall pKnwTypeSize::List.Search, pType
    .endif
    .if eax == FALSE
      OCall pRunSymbols::List.Search, pType
      .if eax != FALSE
        mov edx, ecx
        OCall pRunSymbols::List.ItemAt, edx
        mov edx, [xax - sizeof(DWORD)]
        mov ecx, [xax + xdx]                            ;ecx = symbol kind
        xor eax, eax
        .if ecx == SYM_TYPE
          mov eax, TRUE
        .endif
      .endif
    .endif
    .if eax != FALSE
      mov dResult, DBC_TYPEPTR
    .endif
  .endif

  OCall xbx::IncFile.InputStatusLoad, addr InpStat
  mov eax, dResult
  mov xdx, pType
  mov ecx, dPtrCount
  ret
ClassifyDefine endp

; --------------------------------------------------------------------------------------------------
; Procedure:  StoreFieldList
; Purpose:    Check if the body of a "#define" is a list of structure fields and save its tokens, e.g.
;             prsht.h: #define PROPSHEETPAGEW_V1_FIELDS DWORD dwSize; DWORD dwFlags; ...
; Arguments:  Arg1: -> Name.
;             xbx -> IncFile. pStmInpPos -> first token of the body. It is not changed.
; Return:     eax = TRUE if the tokens were saved in the list RunFields, otherwise FALSE.
; Note:       The tokens are saved as one string, with FLD_SEPARATOR instead of the ZTCs.

FLD_SEPARATOR     equ 1

StoreFieldList proc uses xdi xsi pName:PSTRINGA
  local pBuffer:POINTER, dCount:DWORD, dStatements:DWORD, dSize:DWORD

  invoke IsMacro?, pName                                ;E.g. BEGIN_INTERFACE
  .if eax != 0
    xor eax, eax
    ret
  .endif

  ;Check the tokens ---------------------------------------------------------------------
  mov dCount, 0                                         ;Token number of the statement
  mov dStatements, 0
  mov xsi, [xbx].$Obj(IncFile).pStmInpPos
  .while CHRA ptr [xsi] != PCT_EOL && CHRA ptr [xsi] != 0
    mov al, [xsi]
    .if al != PCT_WEAKEOL && al != PCT_COMMENT && al != PCT_IGNORE
      .if al == '#' || (al == '=' && CHRA ptr [xsi + 1] == 0)
        jmp @NoFields
      .endif
      .if al == ';'
        .if dStatements == 0 && dCount < 2
          jmp @NoFields
        .endif
        inc dStatements
        mov dCount, 0
      .else
        inc dCount
        .if dStatements == 0                            ;"Type Name" or "Type * Name" or "union {"
          .if al == '('
            jmp @NoFields
          .endif
          .if dCount == 1
            IsValidName? xsi
            test eax, eax
            jz @NoFields
            .if $DoesStringMatchA?([xsi], <return>)
              jmp @NoFields
            .endif
            .if $DoesStringMatchA?([xsi], <goto>)
              jmp @NoFields
            .endif
            .if $DoesStringMatchA?([xsi], <do>)
              jmp @NoFields
            .endif
            .if $DoesStringMatchA?([xsi], <extern>)
              jmp @NoFields
            .endif
            .if $DoesStringMatchA?([xsi], <typedef>)
              jmp @NoFields
            .endif
            .if $DoesStringMatchA?([xsi], <static>)
              jmp @NoFields
            .endif
          .elseif dCount == 2
            mov al, [xsi]
            .if al != '*' && al != '{'
              IsValidName? xsi
              test eax, eax
              jz @NoFields
            .endif
          .endif
        .endif
      .endif
    .endif
    TS_NextToken xsi
  .endw
  .if dStatements == 0
    jmp @NoFields
  .endif

  ;Save the tokens ----------------------------------------------------------------------
  mov xax, xsi
  sub xax, [xbx].$Obj(IncFile).pStmInpPos
  add eax, 16
  mov dSize, eax
  MemAlloc dSize
  .if xax == NULL
    jmp @NoFields
  .endif
  mov pBuffer, xax
  mov xdi, xax
  mov xsi, [xbx].$Obj(IncFile).pStmInpPos
  .while CHRA ptr [xsi] != PCT_EOL && CHRA ptr [xsi] != 0
    mov al, [xsi]
    .if al == PCT_WEAKEOL || al == PCT_COMMENT || al == PCT_IGNORE
      TS_NextToken xsi
    .else
      .while CHRA ptr [xsi] != 0
        movsb
      .endw
      inc xsi
      mov al, FLD_SEPARATOR
      stosb
    .endif
  .endw
  dec xdi                                               ;Remove the last separator
  mov CHRA ptr [xdi], 0
  sub xdi, pBuffer                                      ;edi = length

  OCall pRunFields::List.Search, pName                  ;Defined again => use the last one
  .if eax != FALSE
    mov edx, ecx
    OCall pRunFields::List.DeleteAt, edx
  .endif
  invoke StrLengthA, pName
  invoke InsertEqui, pRunFields, pName, eax, pBuffer, edi
  MemFree pBuffer
  mov eax, TRUE
  ret

@NoFields:
  xor eax, eax
  ret
StoreFieldList endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ExpandFieldList
; Purpose:    If the token is the name of a field list (see StoreFieldList), replace it in the token
;             stream by the fields.
; Arguments:  Arg1: -> Token, just read from the token stream.
;             xbx -> IncFile.
; Return:     eax = TRUE if the token was replaced. The next token is then the first inserted one.
; Note:       The tokens behind Arg1 are moved!

ExpandFieldList proc uses xdi xsi pToken:PTOKEN
  local pBuffer:POINTER, dSize:DWORD, pEnd:PTOKEN

  OCall pRunFields::List.Search, pToken
  .if eax == FALSE
    ret
  .endif
  mov edx, ecx
  OCall pRunFields::List.ItemAt, edx
  mov edx, [xax - sizeof(DWORD)]                        ;edx = length of the name incl. ZTC
  lea xsi, [xax + xdx + sizeof(DWORD)]                  ;xsi -> fields

  invoke StrLengthA, xsi
  add eax, 16
  mov dSize, eax
  MemAlloc dSize
  .if xax == NULL
    ret                                                 ;xax = NULL = FALSE
  .endif
  mov pBuffer, xax
  mov xdi, xax
  .while CHRA ptr [xsi] != 0
    lodsb
    .if al == FLD_SEPARATOR
      xor eax, eax
    .endif
    stosb
  .endw
  xor eax, eax                                          ;ZTC of the last token
  stosb

  mov xax, pToken
  TS_NextToken xax
  .if WORD ptr [xax] == ';' && CHRA ptr [xsi - 1] == ';'  ;"X_FIELDS;" => avoid ";;"
    add xax, 2
  .endif
  mov pEnd, xax
  mov xsi, $invoke(TS_Replace, pToken, pEnd, pBuffer, xdi)
  MemFree pBuffer
  .if esi == FALSE
    invoke Report, $OfsCStrA("list of fields not inserted, buffer too small"), pToken
    xor eax, eax
    ret
  .endif
  m2m [xbx].$Obj(IncFile).pStmInpPos, pToken, xax
  mov eax, TRUE
  ret
ExpandFieldList endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ReplaceSizeofStr
; Purpose:    Replace sizeof("text") by its value in the rest of the PP line, since the assembler
;             can't evaluate the size of a string literal, e.g. commctrl.h:
;               #define L_MAX_URL_LENGTH (2048 + 32 + sizeof("://"))
; Arguments:  xbx -> IncFile.
; Return:     Nothing.

ReplaceSizeofStr proc uses xdi xsi
  local dChars:DWORD, dCharSize:DWORD, cNumber[16]:CHRA

  mov xsi, [xbx].$Obj(IncFile).pStmInpPos
  .while CHRA ptr [xsi] != 0 && CHRA ptr [xsi] != PCT_EOL
    .if $DoesStringMatchA?([xsi], <sizeof>)
      lea xdi, [xsi + 7]                                ;Token behind "sizeof"
      .if WORD ptr [xdi] == '('
        add xdi, 2
        mov dChars, 1                                   ;ZTC
        mov dCharSize, sizeof(CHRA)
        .while TRUE                                     ;Adjacent literals are concatenated
          mov ax, [xdi]
          .break .if ax == ')'
          .if al == 'L' && ah == '('                    ;L("text")
            mov dCharSize, sizeof(CHRW)
            add xdi, 2
          .elseif al != '"' && (al < '0' || al > '9')   ;Not a string => leave it unchanged
            jmp @NextToken
          .endif
          ;Count the characters. Format: "text", "a""b", 0Dh,0Ah,"text"
          .while CHRA ptr [xdi] != 0 && CHRA ptr [xdi] != ')'
            .if CHRA ptr [xdi] == '"'
              inc xdi
              .while CHRA ptr [xdi] != 0
                .if CHRA ptr [xdi] == '"'
                  inc xdi
                  .break .if CHRA ptr [xdi] != '"'      ;Closing quotation mark
                .endif
                inc dChars
                inc xdi
              .endw
            .else
              inc dChars                                ;Number
              .while CHRA ptr [xdi] != 0 && CHRA ptr [xdi] != ',' && CHRA ptr [xdi] != ')'
                inc xdi
              .endw
            .endif
            .if CHRA ptr [xdi] == ','
              inc xdi
            .endif
          .endw
          .if CHRA ptr [xdi] == ')'                     ;End of L(...)
            inc xdi
          .endif
          inc xdi                                       ;Skip ZTC
        .endw

        ;Write the number over "sizeof" and ignore the remaining tokens
        mov eax, dChars
        mul dCharSize
        invoke wsprintfA, addr cNumber, $OfsCStrA("%u"), eax
        .if eax < 5
          mov ecx, eax
          lea xdx, cNumber
          push xsi
          push xdi
          mov xdi, xsi
          mov xsi, xdx
          rep movsb
          pop xdi
          pop xsi
          lea xcx, [xsi + xax]
          mov CHRA ptr [xcx], 0
          inc xcx
          mov CHRA ptr [xcx], PCT_IGNORE                ;Rest of the token "sizeof"
          lea xcx, [xsi + 7]
          .while xcx <= xdi
            mov CHRA ptr [xcx], PCT_IGNORE
            .while CHRA ptr [xcx] != 0
              inc xcx
            .endw
            inc xcx
          .endw
        .endif
      .endif
    .endif
@NextToken:
    .while CHRA ptr [xsi] != 0
      inc xsi
    .endw
    inc xsi
  .endw
  ret
ReplaceSizeofStr endp

; --------------------------------------------------------------------------------------------------
; Procedure:  IsMacroBodyC?
; Purpose:    Check if the body of a function-like macro contains C code that the assembler can't
;             evaluate: "->", "?:", assignments, statements, "#", "##", "++", "--", "&x", "*p",
;             pointer casts and C keywords.
; Arguments:  xbx -> IncFile. The input stream is positioned at the macro body.
; Return:     eax = TRUE if C code was found, otherwise FALSE. The input stream is not changed.

IsMacroBodyC? proc uses xdi xsi
  local InpStat:INP_STAT, dResult:DWORD

  OCall xbx::IncFile.InputStatusSave, addr InpStat
  mov dResult, TRUE
  mov edi, '('                                          ;edi = previous single char token
  .while TRUE
    OCall xbx::IncFile.GetNextTokenPP
    .if xax == NULL
      mov dResult, FALSE
      .break
    .endif
    mov xsi, xax
    mov ax, [xsi]
    .if ah == 0                                         ;Single char
      .break .if al == ';' || al == '=' || al == '#' || al == '?'
      .if al == '&' || al == '*'
        .break .if edi == '(' || edi == ','             ;Address of, indirection
      .endif
      .if al == ')'
        .break .if edi == '*'                           ;Pointer cast
      .endif
      movzx edi, al
    .else
      xor edi, edi
      .if CHRA ptr [xsi + 2] == 0                       ;2 chars
        .break .if al == '-' && ah == '>'
        .break .if al == '#' || al == '?'
        .break .if al == ':' && ah == ':'
        .break .if (al == '+' && ah == '+') || (al == '-' && ah == '-')
        .if ah == '='
          .break .if al == '+' || al == '-' || al == '*' || al == '/' || al == '%'
          .break .if al == '&' || al == '|' || al == '^'
        .endif
      .endif
      .break .if $DoesStringMatchA?([xsi], <const>)
      .break .if $DoesStringMatchA?([xsi], <return>)
      .break .if $DoesStringMatchA?([xsi], <do>)
      .break .if $DoesStringMatchA?([xsi], <while>)
      .break .if $DoesStringMatchA?([xsi], <if>)
      .break .if $DoesStringMatchA?([xsi], <for>)
      .break .if $DoesStringMatchA?([xsi], <struct>)
      .break .if $DoesStringMatchA?([xsi], <union>)
      .break .if $DoesStringMatchA?([xsi], <typedef>)
      .break .if $DoesStringMatchA?([xsi], <extern>)
      .break .if $DoesStringMatchA?([xsi], <static>)
      .break .if $DoesStringMatchA?([xsi], <static_cast>)
      .break .if $DoesStringMatchA?([xsi], <reinterpret_cast>)
    .endif
  .endw
  OCall xbx::IncFile.InputStatusLoad, addr InpStat
  mov eax, dResult
  ret
IsMacroBodyC? endp

; --------------------------------------------------------------------------------------------------
; Procedure:  UseType
; Purpose:    Remember where a type is used by value for the first time (-r switch). Pointers to
;             undefined types are not a problem for the assembler and are ignored.
; Arguments:  Arg1: -> Type name or NULL.
;             Arg2: Pointer indirection count.
;             xbx -> IncFile.
; Return:     Nothing.

UseType proc pType:PSTRINGA, dPtrCount:DWORD
  local cPlace[MAX_PATH + 32]:CHRA, dSize:DWORD

  .if hReportFile == INVALID_HANDLE_VALUE || dPtrCount != 0 || pType == NULL
    ret
  .endif
  IsValidName? pType
  .if eax == FALSE
    ret
  .endif
  OCall pUsedTypes::List.Search, pType
  .if eax == FALSE
    invoke wsprintfA, addr cPlace, $OfsCStrA("%.255ls(%u)"), \
                      [xbx].$Obj(IncFile).pHeaderFileName, [xbx].$Obj(IncFile).dLineNumber
    inc eax
    mov dSize, eax                                      ;Size including ZTC
    invoke StrLengthA, pType
    invoke InsertEqui, pUsedTypes, pType, eax, addr cPlace, dSize
  .endif
  ret
UseType endp

; --------------------------------------------------------------------------------------------------
; Procedure:  DefType
; Purpose:    Remember a type definition that is not recorded in the run symbol table (-r switch).
; Arguments:  Arg1: -> Type name.
;             xbx -> IncFile.
; Return:     Nothing.

DefType proc pType:PSTRINGA
  .if hReportFile != INVALID_HANDLE_VALUE && pType != NULL
    invoke StrLengthA, pType
    .if eax != 0
      invoke InsertStrg, pRunTypes, pType, eax
    .endif
  .endif
  ret
DefType endp

; --------------------------------------------------------------------------------------------------
; Procedure:  IsTypeDefined?
; Purpose:    Check if a type is defined in this run or provided by the assembler or WinAsm.inc.
; Arguments:  Arg1: -> Type name.
; Return:     eax = TRUE if defined, otherwise FALSE.

IsTypeDefined? proc pType:PSTRINGA
  OCall pRunSymbols::List.Search, pType
  .if eax == FALSE
    OCall pRunTypes::List.Search, pType
  .endif
  .if eax == FALSE
    OCall pRunStructs::List.Search, pType
  .endif
  .if eax == FALSE
    OCall pKnwTypeSize::List.Search, pType
  .endif
  .if eax == FALSE
    OCall pKnwSkipDefines::List.Search, pType           ;REFIID, REFGUID, etc.
  .endif
  .if eax == FALSE
    invoke IsReservedWord?, pType                       ;Assembler types
  .endif
  .if eax == FALSE
    invoke IsInNameList?, addr WinAsmTypes, pType
  .endif
  ret
IsTypeDefined? endp

; --------------------------------------------------------------------------------------------------
; Procedure:  WriteReportLine
; Purpose:    Write a line to the report file: <Arg1>: <Arg2>: <Arg3>
; Arguments:  Arg1: -> Place.
;             Arg2: -> Message.
;             Arg3: -> Name.
; Return:     Nothing.

WriteReportLine proc pPlace:PSTRINGA, pMessage:PSTRINGA, pName:PSTRINGA
  local cLine[1024]:CHRA, dWritten:DWORD

  invoke wsprintfA, addr cLine, $OfsCStrA("%.300hs: %.200hs: %.400hs", 13, 10), \
                    pPlace, pMessage, pName
  mov dWritten, eax                                     ;Line length
  invoke WriteFile, hReportFile, addr cLine, dWritten, addr dWritten, NULL
  ret
WriteReportLine endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ReportUnresolved
; Purpose:    Report the types used by value that are not defined, and the typedefs that could not
;             be written because their struct is not defined (-r switch).
; Arguments:  None.
; Return:     eax = Number of reported items.

ReportUnresolved proc uses xbx xdi xsi
  local pText:PSTRINGA

  xor ebx, ebx                                          ;Counter
  mov xsi, pPendingAliases
  .ColForEach [xsi]
    mov xdi, xax                                        ;xdi -> Alias
    OCall pRunStructs::List.Search, xdi
    .if eax == FALSE
      mov edx, [xdi - sizeof(DWORD)]
      lea xax, [xdi + xdx + sizeof(DWORD)]
      mov pText, xax                                    ;pText -> Struct
      OCall pRunStructs::List.Search, pText
      .if eax == FALSE
        invoke WriteReportLine, xdi, $OfsCStrA("typedef not written, undefined struct"), pText
        inc ebx
      .endif
    .endif
  .ColNext

  mov xsi, pUsedTypes
  .ColForEach [xsi]
    mov xdi, xax                                        ;xdi -> Type
    invoke IsTypeDefined?, xdi
    .if eax == FALSE
      mov edx, [xdi - sizeof(DWORD)]
      lea xax, [xdi + xdx + sizeof(DWORD)]
      mov pText, xax                                    ;pText -> Place of the first use
      invoke WriteReportLine, pText, $OfsCStrA("unresolved type"), xdi
      inc ebx
    .endif
  .ColNext
  mov eax, ebx
  ret
ReportUnresolved endp

.const
;Types provided by the assembler or WinAsm.inc, ZTC separated
TypeLikeNames label CHRA                                ;Names that the assembler takes for a type
  CHRA "Byte", 0
  CHRA "Word", 0
  CHRA "DWord", 0
  CHRA "Dword", 0
  CHRA "QWord", 0
  CHRA "Qword", 0
  CHRA 0

WinAsmTypes label CHRA
  CHRA "REAL4", 0
  CHRA "REAL8", 0
  CHRA "REAL10", 0
  CHRA "POINTER", 0
  CHRA "HANDLE", 0
  CHRA "XWORD", 0
  CHRA "SXWORD", 0
  CHRA "size_t", 0
  CHRA "__w64", 0
  CHRA "_TP_CALLBACK_INSTANCE", 0
  CHRA "_TP_POOL", 0
  CHRA "_TP_WORK", 0
  CHRA "_TP_CLEANUP_GROUP", 0
  CHRA "_TP_TIMER", 0
  CHRA "_TP_WAIT", 0
  CHRA "_TP_IO", 0
  CHRA 0
.code

; --------------------------------------------------------------------------------------------------
; Procedure:  LoadOverrides
; Purpose:    Collect the names of the hand-written replacements .\Overrides\<Name>.inc.
; Arguments:  None.
; Return:     Nothing.

LoadOverrides proc uses xdi
  local hFind:HANDLE, FindData:WIN32_FIND_DATAA, dInsIndex:DWORD

  invoke FindFirstFileA, $OfsCStrA(".\Overrides\*.inc"), addr FindData
  .if xax != INVALID_HANDLE_VALUE
    mov hFind, xax
    .repeat
      .ifBitClr FindData.dwFileAttributes, FILE_ATTRIBUTE_DIRECTORY
        invoke StrLengthA, addr FindData.cFileName
        .if eax > 4
          sub eax, 4                                    ;Remove ".inc"
          mov FindData.cFileName[xax], 0
          mov edi, eax
          OCall pOverrides::List.Search, addr FindData.cFileName
          .if eax == FALSE
            mov dInsIndex, ecx
            OCall $ObjTmpl(Application).MemHeap::MemoryHeap.AddBStrA, addr FindData.cFileName, edi
            .if xax != NULL
              OCall pOverrides::List.InsertAt, dInsIndex, xax
            .endif
          .endif
        .endif
      .endif
      invoke FindNextFileA, hFind, addr FindData
    .until eax == FALSE
    invoke FindClose, hFind
  .endif
  ret
LoadOverrides endp

; --------------------------------------------------------------------------------------------------
; Procedure:  WriteOverride
; Purpose:    Write the hand-written replacement .\Overrides\<Name>.inc instead of the translation.
; Arguments:  Arg1: -> Symbol name.
;             xbx -> IncFile.
; Return:     eax = TRUE if written, otherwise FALSE.

WriteOverride proc uses xdi xsi pName:PSTRINGA
  local cPath[MAX_PATH]:CHRA, hFile:HANDLE, dSize:DWORD, dRead:DWORD, pContent:POINTER

  mov xax, pName
  .if xax == NULL || CHRA ptr [xax] == 0
    xor eax, eax
    ret
  .endif
  OCall pOverrides::List.Search, pName
  .if eax == FALSE
    ret
  .endif
  invoke StrLengthA, pName
  .if eax > MAX_PATH - 20
    xor eax, eax
    ret
  .endif
  invoke wsprintfA, addr cPath, $OfsCStrA(".\Overrides\%hs.inc"), pName
  invoke CreateFileA, addr cPath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, 0
  .if xax == INVALID_HANDLE_VALUE
    xor eax, eax
    ret
  .endif
  mov hFile, xax
  invoke GetFileSize, hFile, NULL
  mov dSize, eax
  inc eax
  MemAlloc eax
  .if xax == NULL
    invoke CloseHandle, hFile
    xor eax, eax
    ret
  .endif
  mov pContent, xax
  invoke ReadFile, hFile, pContent, dSize, addr dRead, NULL
  invoke CloseHandle, hFile
  mov xsi, pContent
  mov eax, dRead
  ;Remove trailing CR/LF/spaces
  .while eax != 0
    mov cl, [xsi + xax - 1]
    .break .if cl != 13 && cl != 10 && cl != ' ' && cl != 9
    dec eax
  .endw
  mov CHRA ptr [xsi + xax], 0
  OCall xbx::IncFile.StmWriteF, $OfsCStrA(";%hs: Overrides\%hs.inc"), pName, pName
  OCall xbx::IncFile.StmWriteEoL
  OCall xbx::IncFile.StmWrite, pContent
  OCall xbx::IncFile.StmWriteEoL
  MemFree pContent
  invoke Report, $OfsCStrA("replaced by Overrides"), pName
  mov eax, TRUE
  ret
WriteOverride endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Report
; Purpose:    Write a line to the report file H2I_Report.txt (-r switch):
;               <header file>(<line>): <message>: <name>
; Arguments:  Arg1: -> Message.
;             Arg2: -> Name or NULL.
;             xbx -> IncFile.
; Return:     Nothing.

Report proc pMessage:PSTRINGA, pName:PSTRINGA
  local cLine[1024]:CHRA, dWritten:DWORD

  .if hReportFile == INVALID_HANDLE_VALUE
    ret
  .endif
  mov xax, pName
  .if xax == NULL
    lea xax, szEmpty
    mov pName, xax
  .endif
  invoke StrLengthA, pName
  .if eax < 512
    invoke wsprintfA, addr cLine, $OfsCStrA("%ls(%u): %hs: %hs", 13, 10), \
                      [xbx].$Obj(IncFile).pHeaderFileName, [xbx].$Obj(IncFile).dLineNumber, \
                      pMessage, pName
    mov dWritten, eax                                   ;Line length
    invoke WriteFile, hReportFile, addr cLine, dWritten, addr dWritten, NULL
  .endif
  ret
Report endp
