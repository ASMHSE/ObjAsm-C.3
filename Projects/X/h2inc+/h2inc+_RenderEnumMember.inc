; ==================================================================================================
; Title:      h2inc+_RenderEnumMember.inc
; Author:     G. Friedrich
; Version:    See h2inc+.asm
; Purpose:    ObjAsm h2inc+ translation procedures.
; ==================================================================================================


.code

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
      OCall xbx::IncFile.StmWriteF, $OfsCStrA("%hs + %u"), addr cBaseName, dOffset
    .endif
    inc sdValue
    inc dOffset
  endm

  local sdValue:SDWORD, dStep:DWORD, bFirstToken:DWORD, bNegative:DWORD, cTransBuffer[128]:CHRA
  local dOffset:DWORD, dExprTokens:DWORD, bExprNumeric:DWORD, sdExprValue:SDWORD
  local cName[128]:CHRA, cBaseName[128]:CHRA

  OCall $ObjTmpl(Application)::Application.ShowInfo, VERBOSITY_DEAFENING, $OfsCStr("RenderEnumMember")
  mov xax, pToken                                       ;Use token passed to this proc
  mov sdValue, 0
  mov dOffset, 0
  mov cBaseName, 0
  mov cName, 0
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
            OCall xbx::IncFile.StmDeleteLastSpace
            OCall xbx::IncFile.StmWriteEoL
            ;Set the base for the following enumerators
            .if dExprTokens == 1 && bExprNumeric != FALSE
              mov eax, sdExprValue
              .if bNegative != FALSE
                neg eax
              .endif
              inc eax                                   ;Next value
              mov sdValue, eax
              mov cBaseName, 0
            .else
              invoke StrCopyA, addr cBaseName, addr cName  ;Next = <this enumerator> + 1
              mov dOffset, 1
            .endif
            .break
          .endif
        .endif

        GED_MacroInvocation

        mov xax, pToken
        .if CHRA ptr [xax] == '('                     ;On enumerations, we will skip ... = (int) xxxx
          mov bFirstToken, FALSE
          add dExprTokens, 2                            ;Not a simple number anymore
          invoke SkipBraces, '(', ')'
          test xax, xax
          jz @ErrorEoF
          jmp @GetNextToken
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
      mov pToken, $OCall(xbx::IncFile.GetNextTokenC)
    .endw
    mov xax, pToken
    .break .if CHRA ptr [xax] == '}'                    ;Statment terminator
    mov pToken, $OCall(xbx::IncFile.GetNextTokenC)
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
