; ==================================================================================================
; Title:      h2inc+_RenderEnumMember.inc
; Author:     G. Friedrich
; Version:    See h2inc+.asm
; Purpose:    ObjAsm h2inc+ translation procedures.
; ==================================================================================================


;PP lines inside of an enumeration:
;  1. A value that depends on a condition, e.g. "A = <EoL> #if X <EoL> 5 <EoL> #else <EoL> 6 ..."
;     The enumerator is repeated in each branch: #if X <EoL> A = 5, <EoL> #else <EoL> A = 6, ...
;     This is done in the token stream before it is translated.
;  2. An enumerator without a value behind "#elif", "#else" or "#endif". Its value depends on the
;     lines that the assembler really reads => it is counted with the variable H2I_EnumNext.

.data
dEnumCount        DWORD     0                           ;0: values are known, H2I_EnumNext not used
                                                        ;1: H2I_EnumNext used, first value = 0
                                                        ;2: H2I_EnumNext used for the first value

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  TS_SkipCondBlock
; Purpose:    Skip a conditional block "#if ... #endif".
; Arguments:  Arg1: -> '#' token of the "#if" line.
; Return:     xax -> First token after the "#endif" line or NULL if the stream ends before.

TS_SkipCondBlock proc uses xsi pToken:PTOKEN
  local dDepth:DWORD

  mov dDepth, 0
  mov xsi, pToken
  .while TRUE
    mov xsi, $invoke(TS_SkipNonCode, xsi)
    .if CHRA ptr [xsi] == 0
      xor eax, eax
      ret
    .elseif CHRA ptr [xsi] == '#'
      invoke TS_GetCondType, xsi
      .if eax == COND_IF
        inc dDepth
      .elseif eax == COND_ENDIF
        dec dDepth
      .endif
      mov xsi, $invoke(TS_SkipLine, xsi)
      .break .if dDepth == 0
    .else
      TS_NextToken xsi
    .endif
  .endw
  mov xax, xsi
  ret
TS_SkipCondBlock endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TS_SkipPPLines
; Purpose:    Skip PP lines up to the next code token.
; Arguments:  Arg1: -> Token.
; Return:     xax -> Next code token.
;             edx = Commands found: bit 0 = #if, #ifdef, #ifndef; bit 1 = #elif, #else, #endif.

TS_SkipPPLines proc uses xsi pToken:PTOKEN
  local dFound:DWORD

  mov dFound, 0
  mov xsi, $invoke(TS_SkipNonCode, pToken)
  .while CHRA ptr [xsi] == '#'
    invoke TS_GetCondType, xsi
    .if eax == COND_IF
      or dFound, 1
    .elseif eax != COND_NONE
      or dFound, 2
    .endif
    invoke TS_SkipLine, xsi
    mov xsi, $invoke(TS_SkipNonCode, xax)
  .endw
  mov xax, xsi
  mov edx, dFound
  ret
TS_SkipPPLines endp

; --------------------------------------------------------------------------------------------------
; Procedure:  IsNameChar?
; Purpose:    Check if a character can be part of a name or number.
; Arguments:  Arg1: Character.
; Return:     eax = TRUE or FALSE.

IsNameChar? proc dChar:DWORD
  mov ecx, dChar
  xor eax, eax
  .if cl == '_' || (cl >= 'a' && cl <= 'z') || (cl >= 'A' && cl <= 'Z') || (cl >= '0' && cl <= '9')
    inc eax
  .endif
  ret
IsNameChar? endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EN_FindEnd
; Purpose:    Search the end of an enumerator or a PP line that splits it.
; Arguments:  Arg1: -> Token inside of the enumerator.
;             Arg2: TRUE to skip the conditional blocks that split the enumerator.
; Return:     xax -> ',', '}', first PP line behind a complete enumerator or '#' of the PP line that
;                    splits it. NULL if failed.
;             edx = TRUE if the enumerator is complete, otherwise FALSE.

EN_FindEnd proc uses xdi xsi pToken:PTOKEN, bSkipBlocks:DWORD
  local sdDepth:SDWORD, dLastChar:DWORD

  mov sdDepth, 0                                        ;Can be negative if Arg1 is inside of (...)
  mov dLastChar, 0
  mov xsi, pToken
  .while TRUE
    mov xsi, $invoke(TS_SkipNonCode, xsi)
    movzx edi, CHRA ptr [xsi]
    .if edi == 0 || edi == ';' || edi == '{'
      xor eax, eax
      ret

    .elseif edi == '}' || (edi == ',' && sdDepth <= 0)
      mov xax, xsi
      mov edx, TRUE
      ret

    .elseif edi == '#'
      invoke TS_SkipPPLines, xsi
      movzx edi, CHRA ptr [xax]
      ;Complete if the last token was an operand and the next one can't continue the expression
      .if sdDepth <= 0
        invoke IsNameChar?, dLastChar
        .if eax == FALSE && dLastChar == ')' && (edi == ',' || edi == '}')
          inc eax
        .endif
        .if eax != FALSE
          .if edi != ',' && edi != '}'
            invoke IsNameChar?, edi
          .endif
          .if eax != FALSE
            mov xax, xsi
            mov edx, TRUE
            ret
          .endif
        .endif
      .endif

      invoke TS_GetCondType, xsi
      .if eax == COND_NONE                              ;#pragma, etc.
        mov xsi, $invoke(TS_SkipLine, xsi)
      .elseif eax != COND_IF
        xor eax, eax                                    ;The "#if" is located before the name
        ret
      .elseif bSkipBlocks == FALSE
        mov xax, xsi
        xor edx, edx
        ret
      .else
        invoke TS_SkipCondBlock, xsi
        .if xax == NULL
          ret
        .endif
        mov xsi, xax
        mov dLastChar, '0'                              ;Assume that it ends with an operand
      .endif

    .else
      .if edi == '('
        inc sdDepth
      .elseif edi == ')'
        dec sdDepth
      .endif
      mov dLastChar, edi
      TS_NextToken xsi
    .endif
  .endw
EN_FindEnd endp

; --------------------------------------------------------------------------------------------------
; Procedure:  IsCast?
; Purpose:    Check if a parenthesis is a type cast, e.g. "(DWORD)-1", or part of an expression, e.g.
;             "(A + 1)".
; Arguments:  xbx -> IncFile. The opening parenthesis is already consumed.
; Return:     eax = TRUE if it must be skipped (cast or something with a ','), otherwise FALSE.

IsCast? proc uses xdi xsi
  local dWords:DWORD, pFirstWord:PTOKEN

  mov dWords, 0
  mov xsi, [xbx].$Obj(IncFile).pStmInpPos
  .while TRUE
    mov xsi, $invoke(TS_SkipNonCode, xsi)
    movzx edi, CHRA ptr [xsi]
    .break .if edi == ')'
    .if edi == ','
      mov eax, TRUE
      ret
    .endif
    .if edi != '*'
      invoke IsNameChar?, edi
      .if eax == FALSE || (edi >= '0' && edi <= '9')
        ;Not a type => check only if there is a ',' in the parentheses
        mov edi, 1
        .while TRUE
          mov cl, [xsi]
          .break .if cl == 0
          .if cl == '('
            inc edi
          .elseif cl == ')'
            dec edi
            .break .if ZERO?
          .elseif cl == ',' && edi == 1
            mov eax, TRUE
            ret
          .endif
          TS_NextToken xsi
        .endw
        xor eax, eax
        ret
      .endif
      .if dWords == 0
        mov pFirstWord, xsi
      .endif
      inc dWords
    .endif
    TS_NextToken xsi
  .endw
  .if dWords == 0
    mov eax, TRUE
    ret
  .endif

  ;What follows the closing parenthesis?
  TS_NextToken xsi
  invoke TS_SkipNonCode, xsi
  movzx edi, CHRA ptr [xax]
  .if edi == '(' || edi == '~'
    mov eax, TRUE
    ret
  .endif
  .if edi == '-' || edi == '+'                          ;"(DWORD)-1" or "(A) - 1"
    invoke IsInNameList?, offset BasicTypeWords, pFirstWord
    .if eax == FALSE
      invoke TranslateType, pFirstWord
      invoke GetTypeSize, xax                           ;0 = Not a type
    .endif
    ret
  .endif
  invoke IsNameChar?, edi
  ret
IsCast? endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ExpandEnumIfs
; Purpose:    Repeat an enumerator that is split by a conditional block in each branch.
; Arguments:  Arg1: -> First token of the enumerator (name).
;             Arg2: -> '#' token of the "#if" line.
;             xbx -> IncFile.
; Return:     eax = TRUE if the token stream was changed, otherwise FALSE.

ExpandEnumIfs proc uses xdi xsi pBeg:PTOKEN, pIfBeg:PTOKEN
  local pIfEnd:PTOKEN, pEnd:PTOKEN, pNext:PTOKEN, pBranch:PTOKEN, pBuffer:POINTER
  local dBufSize:DWORD, dCount:DWORD, dDepth:DWORD, bElse:DWORD, bFirst:DWORD

  mov pIfEnd, $invoke(TS_SkipCondBlock, pIfBeg)
  .if xax == NULL
    ret
  .endif
  mov pEnd, $invoke(EN_FindEnd, pIfEnd, TRUE)
  .if xax == NULL
    ret
  .endif
  mov pNext, xax
  .if CHRA ptr [xax] == ','                             ;The ',' is written in each branch
    TS_NextToken xax
    mov pNext, xax
  .endif

  ;Allocate a buffer for the new tokens
  mov dCount, 2                                         ;Number of PP lines + implicit "#else"
  mov xsi, pIfBeg
  .while xsi < pIfEnd
    .if CHRA ptr [xsi] == '#'
      inc dCount
    .endif
    TS_NextToken xsi
  .endw
  mov xax, pNext
  sub xax, pBeg
  add eax, 64
  shl eax, 1
  mul dCount
  .if edx != 0 || eax > 1000000h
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

  mov bElse, FALSE
  mov bFirst, TRUE
  mov xsi, pIfBeg
  .while TRUE                                           ;xsi -> '#' of a line of this block
    invoke TS_GetCondType, xsi
    .if eax == COND_ENDIF
      .if bElse == FALSE                                ;No "#else" => enumerator without the branch
        mov ax, PCT_EOL
        stosw
        FillStringA [xdi], <#>
        add xdi, 2
        FillStringA [xdi], <else>
        add xdi, 5
        mov ax, PCT_EOL
        stosw
        mov xdi, $invoke(BF_CopyTokens, xdi, pBeg, pIfBeg, FALSE)
        mov xdi, $invoke(BF_CopyTokens, xdi, pIfEnd, pEnd, FALSE)
        mov ax, ','
        stosw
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
        .elseif eax == COND_ELSE
          .break .if dDepth == 1
        .endif
        mov xsi, $invoke(TS_SkipLine, xsi)
      .else
        TS_NextToken xsi
      .endif
    .endw

    mov xdi, $invoke(BF_CopyTokens, xdi, pBeg, pIfBeg, bFirst)
    mov xdi, $invoke(BF_CopyTokens, xdi, pBranch, xsi, TRUE)
    mov xdi, $invoke(BF_CopyTokens, xdi, pIfEnd, pEnd, bFirst)
    mov ax, ','
    stosw
    mov bFirst, FALSE
  .endw

  ;Keep the line count, needed for messages
  invoke TS_CountEoL, pBeg, pNext
  mov dCount, eax
  invoke TS_CountEoL, pBuffer, xdi
  sub dCount, eax
  .while SDWORD ptr dCount > 0
    mov ax, PCT_EOL
    stosw
    dec dCount
  .endw

  mov xsi, $invoke(TS_Replace, pBeg, pNext, pBuffer, xdi)
  MemFree pBuffer
  mov eax, esi                                          ;TRUE or FALSE
  ret
ExpandEnumIfs endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PrepareEnum
; Purpose:    Prepare the enumerators of a block for the translation: resolve values that depend on
;             a condition and find out if H2I_EnumNext is needed.
; Arguments:  xbx -> IncFile. The current input position is behind '{'.
; Return:     Nothing.

PrepareEnum proc uses xdi xsi
  mov dEnumCount, 0

  ;Resolve split enumerators
  mov xsi, [xbx].$Obj(IncFile).pStmInpPos
  .while TRUE
    mov xsi, $invoke(TS_SkipPPLines, xsi)
    mov cl, [xsi]
    .break .if cl == 0 || cl == '}'
    .if cl == ','
      TS_NextToken xsi
      .continue
    .endif
    invoke EN_FindEnd, xsi, FALSE
    .break .if xax == NULL
    .if edx != FALSE
      mov xsi, xax
    .else
      mov xdi, xax
      invoke ExpandEnumIfs, xsi, xdi                    ;Continue at the same position, since the
      .if eax == FALSE                                  ;  branches can contain further "#if" lines
        invoke Report, $OfsCStrA("enumerator with #if not translated"), xsi
        .break
      .endif
    .endif
  .endw

  ;Search enumerators without a value behind "#elif", "#else" or "#endif"
  mov xsi, [xbx].$Obj(IncFile).pStmInpPos
  xor edi, edi                                          ;PP commands found
  .while TRUE
    mov xsi, $invoke(TS_SkipPPLines, xsi)
    or edi, edx
    mov cl, [xsi]
    .break .if cl == 0 || cl == '}'
    .if cl == ','
      TS_NextToken xsi
      .continue
    .endif
    .if edi & 2
      mov xcx, xsi
      TS_NextToken xcx
      invoke TS_SkipNonCode, xcx
      .if CHRA ptr [xax] != '='
        mov dEnumCount, 1
        .break
      .endif
    .endif
    xor edi, edi
    invoke EN_FindEnd, xsi, FALSE
    .break .if xax == NULL || edx == FALSE
    mov xsi, xax
  .endw

  ;PP lines before the first enumerator
  .if dEnumCount != 0
    invoke TS_SkipPPLines, [xbx].$Obj(IncFile).pStmInpPos
    .if edx != 0
      .if edx & 2
        mov dEnumCount, 2
      .endif
      OCall xbx::IncFile.StmWrite, $OfsCStrA("H2I_EnumNext = 0")
      OCall xbx::IncFile.StmWriteEoL
    .endif
  .endif
  ret
PrepareEnum endp

; --------------------------------------------------------------------------------------------------
; Procedure:  RenderEnumMember
; Purpose:    Render an enumerator declaration (member of an enumeration).
; Arguments:  Arg1: -> Token.
;             xbx -> IncFile.
; Return:     xax -> Last Token, usually ';' or NULL if failed.

RenderEnumMember proc pToken:PTOKEN
  GED_MacroInvocation macro
    invoke IsMacro?, pToken
    .if eax != 0
      mov edx, ecx
      .if eax == 1
        OCall pNewMacros::List.ItemAt, edx
      .else
        OCall pKnwMacros::List.ItemAt, edx
      .endif
      mov edx, [xax - sizeof(DWORD)]                    ;edx = length
      invoke RenderMacroCall, pToken, DWORD ptr [xax + xdx], FALSE
      mov bFirstToken, FALSE
      add dExprTokens, 2                                ;Not a simple number anymore
      jmp @GetNextToken
    .endif
  endm

  ;Writes the implicit value of the current enumerator. If the last explicit initializer was
  ;a simple number, the value is written as a number, otherwise as "<LastName> + <Offset>".
  GED_WriteImplicitValue macro FormatNumber
    .if cBaseName == 0
      OCall xbx::IncFile.StmWriteF, $OfsCStrA(FormatNumber), sdValue
    .else
      .if dOffset == 0
        OCall xbx::IncFile.StmWrite, addr cBaseName
      .else
        OCall xbx::IncFile.StmWriteF, $OfsCStrA("%hs + %u"), addr cBaseName, dOffset
      .endif
    .endif
    inc sdValue
    inc dOffset
  endm

  ;Gets the next token. If conditional PP lines follow, the value of the next enumerator is saved
  ;in H2I_EnumNext. Behind "#elif", "#else" and "#endif" it is only known by the assembler.
  GED_GetNextToken macro
    .if dEnumCount != 0 && dStep == 0
      invoke TS_SkipPPLines, [xbx].$Obj(IncFile).pStmInpPos
      .if edx != 0
        mov dFound, edx
        .if cBaseName == 0 || dOffset != 0
          OCall xbx::IncFile.StmWrite, $OfsCStrA("H2I_EnumNext = ")
          .if cBaseName == 0
            OCall xbx::IncFile.StmWriteF, $OfsCStrA("%d"), sdValue
          .else
            OCall xbx::IncFile.StmWriteF, $OfsCStrA("%hs + %u"), addr cBaseName, dOffset
          .endif
          OCall xbx::IncFile.StmWriteEoL
          invoke StrCompA, addr cBaseName, $OfsCStrA("H2I_EnumNext")
          .if eax == 0
            mov dOffset, 0
          .endif
        .else
          invoke StrCompA, addr cBaseName, $OfsCStrA("H2I_EnumNext")
          .if eax != 0
            OCall xbx::IncFile.StmWriteF, $OfsCStrA("H2I_EnumNext = %hs"), addr cBaseName
            OCall xbx::IncFile.StmWriteEoL
          .endif
        .endif
        .if dFound & 2
          invoke StrCopyA, addr cBaseName, $OfsCStrA("H2I_EnumNext")
          mov dOffset, 0
        .endif
      .endif
    .endif
    mov pToken, $OCall(xbx::IncFile.GetNextTokenC)
  endm

  ;Ends a line with an explicit value and sets the base for the following enumerators.
  GED_EndExplicitValue macro
    OCall xbx::IncFile.StmDeleteLastSpace
    OCall xbx::IncFile.StmWriteEoL
    .if dExprTokens == 1 && bExprNumeric != FALSE
      mov eax, sdExprValue
      .if bNegative != FALSE
        neg eax
      .endif
      inc eax                                           ;Next value
      mov sdValue, eax
      mov cBaseName, 0
    .else
      invoke StrCopyA, addr cBaseName, addr cName       ;Next = <this enumerator> + 1
      mov dOffset, 1
    .endif
  endm

  local sdValue:SDWORD, dStep:DWORD, bFirstToken:DWORD, bNegative:DWORD, cTransBuffer[128]:CHRA
  local dOffset:DWORD, dExprTokens:DWORD, bExprNumeric:DWORD, sdExprValue:SDWORD
  local cName[128]:CHRA, cBaseName[128]:CHRA, dFound:DWORD

  OCall $ObjTmpl(Application)::Application.ShowInfo, VERBOSITY_DEAFENING, $OfsCStr("RenderEnumMember")
  mov xax, pToken                                       ;Use token passed to this proc
  mov sdValue, 0
  mov dOffset, 0
  mov cBaseName, 0
  mov cName, 0
  .if dEnumCount == 2
    invoke StrCopyA, addr cBaseName, $OfsCStrA("H2I_EnumNext")
    mov xax, pToken
  .endif
  .while TRUE
    mov dStep, 0
    mov bFirstToken, TRUE
    .while TRUE
      test xax, xax
      jz @ErrorEoF
      cmp CHRA ptr [xax], ';'                           ;Statement terminator
      jz @ErrorSyntax

      .if dStep == 0
        .if CHRA ptr [xax] == ',' || CHRA ptr [xax] == '}'  ;Item terminator or end of declaration
          .if bFirstToken == FALSE                      ;A macro invocation was written
            OCall xbx::IncFile.StmWriteEoL
          .endif
          .break
        .endif

        GED_MacroInvocation

        mov xax, pToken
        lea xdx, cTransBuffer
        invoke TranslateReservedWord, xax, xdx
        mov pToken, xax
        invoke StrCCopyA, addr cName, xax, lengthof(cName) - 1  ;Remember the enumerator name
        OCall xbx::IncFile.StmWrite, pToken
        mov dStep, 1
        jmp @GetNextToken
      .endif

      .if dStep == 1
        mov xax, pToken
        .if CHRA ptr [xax] == ',' || CHRA ptr [xax] == '}'  ;Item terminator or end of declaration
          OCall xbx::IncFile.StmWrite, $OfsCStrA(" equ ")
          GED_WriteImplicitValue "%d"
          OCall xbx::IncFile.StmWriteEoL
          .break
        .endif

        .if CHRA ptr [xax] == "="
          OCall xbx::IncFile.StmWrite, $OfsCStrA(" equ ") ;Use equ (unchangeable)
          mov bFirstToken, TRUE
          mov bNegative, FALSE
          mov dExprTokens, 0
          mov bExprNumeric, FALSE
          mov dStep, 2
          jmp @GetNextToken
        .endif
      .endif

      .if dStep == 2
        .if bFirstToken != FALSE
          .if CHRA ptr [xax] == ',' || CHRA ptr [xax] == '}'
            GED_WriteImplicitValue "%d"                 ;Empty initializer
            OCall xbx::IncFile.StmWriteEoL
            .break
          .endif
        .else
          .if CHRA ptr [xax] == ',' || CHRA ptr [xax] == '}'
            GED_EndExplicitValue
            .break
          .endif
        .endif

        GED_MacroInvocation

        mov xax, pToken
        .if CHRA ptr [xax] == '('                     ;On enumerations, we will skip ... = (int) xxxx
          mov bFirstToken, FALSE
          add dExprTokens, 2                            ;Not a simple number anymore
          invoke IsCast?
          .if eax != FALSE
            invoke SkipBraces, '(', ')'
            test xax, xax
            jz @ErrorEoF
          .else
            OCall xbx::IncFile.StmWriteChar, '('        ;Part of an expression
          .endif
          jmp @GetNextToken
        .endif

        .if CHRA ptr [xax] == ')'
          OCall xbx::IncFile.StmDeleteLastSpace
          mov xax, pToken
        .endif

        .if (CHRA ptr [xax] == "-" || CHRA ptr [xax] == "+") && bFirstToken != FALSE
          .if CHRA ptr [xax] == "-"
            mov bNegative, TRUE
          .endif
          OCall xbx::IncFile.StmWrite, xax
          mov bFirstToken, FALSE
          jmp @GetNextToken
        .endif

        invoke TranslateNumOperator, xax
        OCall xbx::IncFile.StmWrite, xax
        OCall xbx::IncFile.StmWriteChar, SPC
        mov bFirstToken, FALSE

        ;Track if the initializer is a single number
        inc dExprTokens
        mov bExprNumeric, FALSE
        mov xax, pToken
        mov cl, [xax]
        .if cl >= "0" && cl <= "9"
          invoke AsmNum2dwordA, pToken                  ;Decimal, hex (..h) or octal (..o)
          .if ecx == 0
            mov sdExprValue, eax
            mov bExprNumeric, TRUE
          .endif
        .endif
      .endif

@GetNextToken:
      ;If a PP line follows and the enumerator is complete, it has to be finished now, since the PP
      ;line writes to the output stream, e.g. "A = 3 <EoL> #endif <EoL> , B"
      .if dStep == 1 || (dStep == 2 && bFirstToken == FALSE)
        invoke TS_SkipNonCode, [xbx].$Obj(IncFile).pStmInpPos
        .if CHRA ptr [xax] == '#'                       ;Complete, see PrepareEnum
          .if dStep == 1
            OCall xbx::IncFile.StmWrite, $OfsCStrA(" equ ")
            GED_WriteImplicitValue "%d"
            OCall xbx::IncFile.StmWriteEoL
          .else
            GED_EndExplicitValue
          .endif
          mov dStep, 0                                  ;The next token is ',', '}' or a new name
          mov bFirstToken, TRUE
        .endif
      .endif
      GED_GetNextToken
    .endw
    mov xax, pToken
    .break .if CHRA ptr [xax] == '}'                    ;Statment terminator
    mov dStep, 0
    GED_GetNextToken
    mov xax, pToken
  .endw

  ;Exit ---------------------------------------------------------------------------------
@Exit:
  mov xax, pToken
  ret

@ErrorSyntax:
  OCall xbx::IncFile.ShowError, $OfsCStr("RenderEnumMember")
  OCall xbx::IncFile.StmWriteError
  invoke GotoNextToken, addr szSemiColon
  ret

@ErrorEoF:
  inc [xbx].$Obj(IncFile).dErrorCount
  xor eax, eax
  ret
RenderEnumMember endp
