; ==================================================================================================
; Title:      h2inc+_Handler.inc
; Author:     G. Friedrich
; Version:    See h2inc+.asm
; Purpose:    ObjAsm h2inc+ Handler routines.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  PPCH_Define
; Purpose:    PP Command Handler for "#define".
; Arguments:  xsi -> input token stream.
; Return:     Nothing.
; Note:       If a macro is defined and an argument name is a reseved word, it is converted. In the
;             following exitm, only reserved words are converted that were converted previously.

PPCH_Define proc uses xdi xsi
  local pName:PSTRINGA, pToken:PTOKEN, dSize:DWORD
  local dParams:DWORD, bMacro:BYTE, bAddSpace:BYTE, pArgStack:POINTER, bFirstParam:DWORD
  local PrevOutStat:STMOUT_STAT, cTransBuffer[128]:CHRA, bUndefGuard:DWORD
  local dClass:DWORD, pDefType:PSTRINGA, dDefPtrs:DWORD

  OCall $ObjTmpl(Application)::Application.ShowInfo, VERBOSITY_DEAFENING, $OfsCStr("PPCH-Define")
  StmOutSave PrevOutStat                                ;Save output stream status
  mov bUndefGuard, FALSE
  OCall xbx::IncFile.GetNextTokenPP                     ;Get the name of constant/macro
  .if xax != NULL
    mov pName, xax
    invoke ReplaceSizeofStr                             ;sizeof("text") => number

    ;Names provided by WinAsm.inc (list "Skip Defines") are not translated
    OCall pKnwSkipDefines::List.Search, pName
    .if eax != FALSE
      OCall xbx::IncFile.StmWriteF, $OfsCStrA(";%hs: see WinAsm.inc"), pName
      OCall xbx::IncFile.StmWriteEoL
      invoke Report, $OfsCStrA("#define skipped (Skip Defines)"), pName
      SkipPPLine
      jmp @Exit
    .endif

    ;Hand-written replacement in .\Overrides\<Name>.inc?
    invoke WriteOverride, pName
    .if eax != FALSE
      mov xax, [xbx].$Obj(IncFile).pStmInpPos
      .if WORD ptr [xax] == PCT_MACRO                   ;Other lines can use this macro
        invoke IsMacro?, pName
        .if eax == 0
          invoke StrLengthA, pName
          invoke InsertAttr, pNewMacros, pName, eax, MCF_HAS_PARAMS
        .endif
        invoke SymDefine, pName, SYM_MACRO
      .endif
      SkipPPLine
      jmp @Exit
    .endif

    ;Classify the body of an object-like macro
    mov dClass, DBC_NORMAL
    mov xax, [xbx].$Obj(IncFile).pStmInpPos
    .if WORD ptr [xax] != PCT_MACRO
      invoke ClassifyDefine
      mov dClass, eax
      mov pDefType, xdx
      mov dDefPtrs, ecx
      .if eax == DBC_CODE                               ;C code can't be translated
        invoke StoreFieldList, pName
        .if eax != FALSE                                ;E.g. "DWORD dwSize; DWORD dwFlags;"
          OCall xbx::IncFile.StmWriteF, $OfsCStrA(";%hs: list of fields, inserted where it is used"), pName
          OCall xbx::IncFile.StmWriteEoL
          invoke Report, $OfsCStrA("#define with a list of fields"), pName
          SkipPPLine
          jmp @Exit
        .endif
        OCall xbx::IncFile.StmWriteF, $OfsCStrA(";%hs: C code, not translated"), pName
        OCall xbx::IncFile.StmWriteEoL
        invoke Report, $OfsCStrA("#define with C code skipped"), pName
        SkipPPLine
        jmp @Exit
      .endif
    .endif

    ;Name already defined in this run as something else (prototype, type, equate) or
    ;function-like macro after "#undef Name"? => "ifndef Name" ... "endif".
    ;MASM can't redefine a symbol as another kind, e.g. winnt.h:
    ;  DWORD64 UnsignedMultiply128(...); #define UnsignedMultiply128 _umul128
    mov xax, [xbx].$Obj(IncFile).pStmInpPos
    .if WORD ptr [xax] == PCT_MACRO
      mov edx, SYM_MACRO
    .elseif dClass == DBC_TYPEPTR
      mov edx, SYM_TYPE
    .else
      mov edx, SYM_EQU
    .endif
    invoke SymDefine, pName, edx
    mov bUndefGuard, eax
    .if eax == FALSE
      mov xax, [xbx].$Obj(IncFile).pStmInpPos
      .if WORD ptr [xax] == PCT_MACRO
        OCall pUndefNames::List.Search, pName           ;See PPCH_Undef
        mov bUndefGuard, eax
      .endif
    .endif
    .if bUndefGuard != FALSE
      invoke TranslateReservedWord, pName, addr cTransBuffer
      OCall xbx::IncFile.StmWriteF, $OfsCStrA("ifndef %hs"), xax
      OCall xbx::IncFile.StmWriteEoL
      invoke Report, $OfsCStrA("guarded redefinition"), pName
    .endif
    invoke TranslateReservedWord, pName, addr cTransBuffer
    OCall xbx::IncFile.StmWrite, xax
    mov xax, [xbx].$Obj(IncFile).pStmInpPos
    .if WORD ptr [xax] == PCT_MACRO
      mov bMacro, TRUE
    .else
      mov bMacro, FALSE
    .endif
    .if bMacro != FALSE
      OCall xbx::IncFile.GetNextTokenPP                 ;Skip PCT_MACRO
      test xax, xax
      jz @Exit
      OCall xbx::IncFile.GetNextTokenPP                 ;Skip '('
      test xax, xax
      jz @Exit

      OCall xbx::IncFile.StmWrite, $OfsCStrA(" macro ")

      ;Write the macro params
      invoke SkipSimpleBraces

      mov pArgStack, $Create@Stacklist()
      mov dParams, 0
      .while TRUE
        OCall xbx::IncFile.GetNextTokenPP
        .break .if xax == NULL
        .break .if CHRA ptr [xax] == ')'
        mov pToken, xax
        .if CHRA ptr [xax] == ','
          mov xax, $OfsCStrA(", ")
        .else
          inc dParams
          lea xdx, cTransBuffer
          invoke TranslateReservedWord, xax, xdx
          .if edx != 0
            ;Translation occurred
            Add@Stacklist pArgStack, pToken, xcx        ;Does NOT change xax
          .endif
        .endif
        OCall xbx::IncFile.StmWrite, xax
      .endw
      OCall xbx::IncFile.StmWriteEoL

      ;Save macro name in new macros list
      invoke IsMacro?, pName                            ;Check if we know this macro
      .if eax == 0
        invoke StrLengthA, pName                        ;Length without ZTC
        mov dSize, eax
        .if dParams > 0
          mov eax, MCF_HAS_PARAMS
        .else
          xor eax, eax
        .endif
        invoke InsertAttr, pNewMacros, pName, dSize, eax
      .endif

      invoke SkipCasts
      invoke IsMacroBodyC?
      .if eax != FALSE
        ;MASM can't evaluate this C expression => keep the name defined, but stop with a clear
        ;message if the macro is used. A hand-written version can be placed in .\Overrides.
        OCall xbx::IncFile.StmWriteF, $OfsCStrA("  .err ", 3Ch, "%hs: C code, not translated", 3Eh), \
                                      pName
        OCall xbx::IncFile.StmWriteEoL
        invoke Report, $OfsCStrA("macro with C code not translated"), pName
        OCall xbx::IncFile.StmWrite, $OfsCStrA("  exitm ", 3Ch, "0")
        SkipPPLine
        jmp @EndOfMacro
      .endif
      OCall xbx::IncFile.StmWrite, $OfsCStrA("  exitm ", 3Ch)   ;"  exitm <", incl. 2 spc 4 indent.

      mov bAddSpace, TRUE
      mov bFirstParam, TRUE
      .while TRUE
        OCall xbx::IncFile.GetNextTokenPP
        .break .if xax == NULL
        mov xsi, xax
        .if bFirstParam == FALSE && CHRA ptr [xsi] != ')' && CHRA ptr [xsi] != ',' && \
            bAddSpace != FALSE && CHRA ptr [xax] != "."
          OCall xbx::IncFile.StmWriteChar, SPC
        .endif
        invoke IsMacro?, xsi
        .if eax != 0
          OCall xbx::IncFile.PeekNextTokenC
          .if xax != NULL && CHRA ptr [xax] == '('
            mov bAddSpace, FALSE
          .else
            mov bAddSpace, TRUE
          .endif
        .else
          mov bAddSpace, FALSE
          cmp CHRA ptr [xsi], '('
          setne bAddSpace
        .endif

        ;Check if the reserved word is an argument
        mov edi, $GetCount@Stacklist(pArgStack)
        .while edi != 0
          dec edi
          mov xax, $GetItem@Stacklist(pArgStack, edi)
          invoke StrCompA, xax, xsi
          .if eax == 0
            invoke TranslateReservedWord, xsi, addr cTransBuffer   ;Yes => translate it
            mov xsi, xax
            .break
          .endif
        .endw
        .if edx == FALSE || edi == 0                    ;No translation
          invoke TranslateNumOperator, xsi              ;  => try to handle it as an numeric operator
          .if edx == FALSE
            invoke TranslateLogOperator, xax            ;  or as a logical operator
          .endif
        .endif
        OCall xbx::IncFile.StmWrite, xax
        mov bFirstParam, FALSE
      .endw
@EndOfMacro:
      Destroy@Stacklist pArgStack

      OCall xbx::IncFile.StmWriteChar, 3Eh              ;>
      OCall xbx::IncFile.StmWriteEoL
      OCall xbx::IncFile.StmWrite, $OfsCStrA("endm")
      OCall xbx::IncFile.StmWriteEoL
      .if bUndefGuard != FALSE
        OCall xbx::IncFile.StmWrite, $OfsCStrA("endif")
        OCall xbx::IncFile.StmWriteEoL
      .endif

    .elseif dClass == DBC_TYPEPTR
      ;Type expression, e.g. guiddef.h: #define REFGUID const GUID * => REFGUID typedef ptr GUID
      OCall xbx::IncFile.StmWrite, $OfsCStrA(" typedef")
      .while dDefPtrs != 0
        OCall xbx::IncFile.StmWrite, $OfsCStrA(" ptr")
        dec dDefPtrs
      .endw
      invoke TranslateReservedWord, pDefType, addr cTransBuffer
      OCall xbx::IncFile.StmWriteF, $OfsCStrA(" %hs"), xax
      OCall xbx::IncFile.StmWriteEoL
      .if bUndefGuard != FALSE
        OCall xbx::IncFile.StmWrite, $OfsCStrA("endif")
        OCall xbx::IncFile.StmWriteEoL
      .endif
      SkipPPLine
    .else
      invoke IsEquate?, pName                           ;Check if it already exist
      .if eax == FALSE
        invoke StrLengthA, pName                        ;Length without ZTC
        invoke InsertAttr, pNewEquates, pName, eax, 0
      .endif
      OCall xbx::IncFile.StmWrite, $OfsCStrA(" equ ")
      invoke SkipSimpleBraces
      invoke RenderDefineConst, pName
      OCall xbx::IncFile.StmWriteEoL
      .if bUndefGuard != FALSE
        OCall xbx::IncFile.StmWrite, $OfsCStrA("endif")
        OCall xbx::IncFile.StmWriteEoL
      .endif
    .endif
  .endif

@Exit:
  .ifBitClr $ObjTmpl(Application).Options.dSelectiveOutput, OUTPUT_CONSTANTS
    StmOutLoad PrevOutStat                              ;Restore initial output stream status
    mov CHRA ptr [xax], 0
  .endif
  ret
PPCH_Define endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PPCH_Undef
; Purpose:    PP Command Handler for "#undef".
; Arguments:  xsi -> Input token stream.
; Return:     Nothing.

PPCH_Undef proc
  local pName:PTOKEN

  OCall $ObjTmpl(Application)::Application.ShowInfo, VERBOSITY_DEAFENING, $OfsCStr("PPCH-Undef")
  ;MASM can't undefine a symbol. Remember the name: if it is redefined later as a function-like
  ;macro, the macro is guarded with "ifndef", since MASM can't turn a text equate into a macro.
  OCall xbx::IncFile.GetNextTokenPP
  .if xax != NULL
    mov pName, xax
    invoke StrLengthA, xax
    invoke InsertStrg, pUndefNames, pName, eax
    ;Consume tokens until EOL
    SkipPPLine
  .endif
  ret
PPCH_Undef endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PPCH_Include
; Purpose:    PP Command Handler for "#include".
; Arguments:  xsi -> input token stream.
;             xbx -> IncFile.
; Return:     Nothing

PPCH_Include proc uses xsi xdi
  local cIncludeFile[1024]:CHRW, bLineConsumed:DWORD
  local .xdi:XWORD, .xsi:XWORD
  local cHdrName[MAX_PATH]:CHRA, cHdrKey[MAX_PATH]:CHRA, pMapValue:PSTRINGA

  OCall $ObjTmpl(Application)::Application.ShowInfo, VERBOSITY_DEAFENING, $OfsCStr("PPCH-Include")
  mov bLineConsumed, FALSE
  OCall xbx::IncFile.StmWrite, $OfsCStrA("include ")
  mov xdi, [xbx].$Obj(IncFile).pStmOutPos
  OCall xbx::IncFile.GetNextTokenPP
  .if xax == NULL
    mov bLineConsumed, TRUE                             ;EOL already consumed
    jmp @Exit
  .endif

  .if CHRA ptr [xax] == "<"
    ;<path> => concatenate all tokens up to '>', e.g. <sys/types.h> = "sys", "/", "types.h"
    .while TRUE
      OCall xbx::IncFile.GetNextTokenPP
      .if xax == NULL
        mov bLineConsumed, TRUE
        .break
      .endif
      .break .if CHRA ptr [xax] == ">"
      invoke StrECopyA, xdi, xax
      mov xdi, xax
    .endw
  .else
    ;"path" => strip the quotation marks
    mov xsi, xax
    .if CHRA ptr [xsi] == '"'
      inc xsi
    .endif
    .while CHRA ptr [xsi] != 0
      lodsb
      .break .if al == '"'
      stosb
    .endw
  .endif

  ;Header mapping: "skip" or a replacement inc-file (list "Header Mapping")
  mov xax, [xbx].$Obj(IncFile).pStmOutPos
  .if xdi != xax
    mov CHRA ptr [xdi], 0
    invoke StrCCopyA, addr cHdrName, [xbx].$Obj(IncFile).pStmOutPos, lengthof(cHdrName) - 1
    invoke StrCopyA, addr cHdrKey, addr cHdrName
    invoke CharLowerA, addr cHdrKey
    lea xax, cHdrKey                                    ;"sys\types.h" => "sys/types.h"
    .while CHRA ptr [xax] != 0
      .if CHRA ptr [xax] == '\'
        mov CHRA ptr [xax], '/'
      .endif
      inc xax
    .endw

    ;pshpackN.h and poppack.h change only the packing => @PackPush N and @PackPop (WinAsm.inc)
    lea xax, cHdrKey
    .if DWORD ptr [xax] == "phsp" && DWORD ptr [xax + 3] == "kcap" && DWORD ptr [xax + 7] != 0
      movzx ecx, CHRA ptr [xax + 7]
      .if cl >= '1' && cl <= '8' && CHRA ptr [xax + 8] == '.'
        mov xdi, [xbx].$Obj(IncFile).pStmOutPos
        sub xdi, 8                                      ;xdi -> "include "
        invoke wsprintfA, xdi, $OfsCStrA("@PackPush %c"), ecx
        mov ecx, eax                                    ;Zero extended
        add xdi, xcx
        mov [xbx].$Obj(IncFile).bPackSeen, TRUE
        jmp @IncludeEoL
      .endif
    .endif
    invoke StrCompA, addr cHdrKey, $OfsCStrA("poppack.h")
    .if eax == 0
      mov xdi, [xbx].$Obj(IncFile).pStmOutPos
      sub xdi, 8                                        ;xdi -> "include "
      invoke wsprintfA, xdi, $OfsCStrA("@PackPop")
      mov ecx, eax                                      ;Zero extended
      add xdi, xcx
      mov [xbx].$Obj(IncFile).bPackSeen, TRUE
      jmp @IncludeEoL
    .endif

    OCall pKnwHeaderMap::List.Search, addr cHdrKey
    .if eax != FALSE
      mov edx, ecx
      OCall pKnwHeaderMap::List.ItemAt, edx
      mov edx, [xax - sizeof(DWORD)]
      lea xax, [xax + xdx + sizeof(DWORD)]
      mov pMapValue, xax
      mov xdi, [xbx].$Obj(IncFile).pStmOutPos
      sub xdi, 8                                        ;xdi -> "include "
      mov eax, [xax]
      or eax, 20202020h
      .if eax == "piks"                                 ;"skip"
        invoke wsprintfA, xdi, $OfsCStrA(";include %hs ;skipped (Header Mapping)"), addr cHdrName
        mov ecx, eax                                    ;Zero extended
        add xdi, xcx
        invoke Report, $OfsCStrA("header skipped (Header Mapping)"), addr cHdrName
      .else
        invoke wsprintfA, xdi, $OfsCStrA("include %hs ;%hs (Header Mapping)"), \
                          pMapValue, addr cHdrName
        mov ecx, eax                                    ;Zero extended
        add xdi, xcx
        invoke Report, $OfsCStrA("header replaced (Header Mapping)"), addr cHdrName
      .endif
      jmp @IncludeEoL
    .endif
  .endif

  mov xax, [xbx].$Obj(IncFile).pStmOutPos
  .if xdi != xax                                        ;Something written?
    mov ax, [xdi - 2]
    or ah, 20h
    .if ax == "h."
      .if $ObjTmpl(Application).Options.bProcessInclude != FALSE
        mov .xdi, xdi
        mov .xsi, xsi
        mov al, 0
        stosb
        invoke StrA2StrW, addr cIncludeFile, [xbx].$Obj(IncFile).pStmOutPos
        OCall $ObjTmpl(Application)::Application.ProcessFile, [xbx].$Obj(IncFile).pHeaderFilePath, \
                addr cIncludeFile, xbx                  ;Ignore result and continue
        mov xdi, .xdi
        mov xsi, .xsi
      .endif
      dec xdi
      dec xdi
      mov eax, "cni."
      stosd
    .endif
  .endif
@IncludeEoL:
  mov ax, 0A0Dh
  stosw
  mov [xbx].$Obj(IncFile).dStmOutEoL, TRUE

@Exit:
  mov [xbx].$Obj(IncFile).pStmOutPos, xdi
  mov al, 0
  stosb
  .if bLineConsumed == FALSE
    SkipPPLine                                          ;Consume the rest of the PP line
  .endif
  ret
PPCH_Include endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PPCH_Error
; Purpose:    PP Command Handler for "#error".
; Arguments:  None.
; Return:     Nothing.

PPCH_Error proc uses xsi
  local pToken:PTOKEN

  OCall $ObjTmpl(Application)::Application.ShowInfo, VERBOSITY_DEAFENING, $OfsCStr("PPCH-Error")
  OCall xbx::IncFile.StmWrite, $OfsCStrA(".err ", 3Ch)   ;"<"
  xor esi, esi
  .while TRUE
    OCall xbx::IncFile.GetNextTokenPP
    .break .if xax == NULL
    mov pToken, xax
    .if esi != 0
      OCall xbx::IncFile.StmWriteChar, " "
    .endif
    OCall xbx::IncFile.StmWrite, pToken
    inc esi
  .endw
  OCall xbx::IncFile.StmWriteChar, 3Eh                ;">"
  OCall xbx::IncFile.StmWriteEoL
  ret
PPCH_Error endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PPCH_Pragma
; Purpose:    PP Command Handler for "#pragma".
; Arguments:  None.
; Return:     Nothing.

PPCH_Pragma proc uses xsi
  local InpStat:INP_STAT, dParenthesesCount:DWORD, pToken:PTOKEN
  local dPackMode:DWORD, pPackValue:PTOKEN

  OCall $ObjTmpl(Application)::Application.ShowInfo, VERBOSITY_DEAFENING, $OfsCStr("PPCH-Pragma")
  OCall xbx::IncFile.InputStatusSave, addr InpStat
  OCall xbx::IncFile.GetNextTokenPP
  test xax, xax
  jz @Exit
  .if !$DoesStringMatchA?([xax], <message>)
    OCall xbx::IncFile.InputStatusLoad, addr InpStat
    jmp @NotMessage
  .endif

  ;Handle "#pragma message(...)"
  OCall xbx::IncFile.GetNextTokenPP                     ;skip '('
  .if xax != NULL
    OCall xbx::IncFile.StmWrite, $OfsCStrA("echo ")
    mov dParenthesesCount, 1
    xor esi, esi
    .while TRUE
      OCall xbx::IncFile.GetNextTokenPP
      test xax, xax
      jz @Exit
      .if CHRA ptr [xax] == '('
        inc dParenthesesCount
      .elseif CHRA ptr [xax] == ')'
        dec dParenthesesCount
      .endif
      .break .if ZERO? || xax == NULL
      .if esi == 0
        mov pToken, xax
        OCall xbx::IncFile.StmWriteChar, " "
        mov xax, pToken
      .endif
      .if CHRA ptr [xax] == '"'
        inc xax
        mov pToken, xax
        invoke StrLengthA, xax
        mov xcx, pToken
        mov CHRA ptr [xcx + xax - 1], 0
        mov xax, xcx
      .endif
      OCall xbx::IncFile.StmWrite, xax
      inc esi
    .endw
    .if xax != NULL
      SkipPPLine
    .endif
    mov xcx, [xbx].$Obj(IncFile).pStmOutPos
    ;Check if last character is a ','. This causes %echo to continue with next line!
    mov al, CHRA ptr [xcx - 1]
    .if al == ','
      OCall xbx::IncFile.StmWriteChar, "'"
    .endif
@Exit:
    OCall xbx::IncFile.StmWriteEoL
  .endif
  ret

@NotMessage:
;    OCall xbx::IncFile.StmWrite, $OfsCStrA(";#pragma")
;    OCall xbx::IncFile.StmCopyRestOfPPLine
  OCall xbx::IncFile.GetNextTokenPP
  .if xax != NULL
    ;"#pragma once" => include guard around the whole inc-file (see IncFile.Save)
    mov pToken, xax
    .if $DoesStringMatchA?([xax], <once>)
      mov [xbx].$Obj(IncFile).bPragmaOnce, TRUE
    .endif

    mov xax, pToken
    .if $DoesStringMatchA?([xax], <pack>)
      ;"#pragma pack([push|pop][, identifier][, n])" => @PackPush, @PackPop, @PackSet (WinAsm.inc)
      ;Identifiers are ignored, since push and pop are used in pairs.
      mov dPackMode, 0
      mov pPackValue, NULL
      .while TRUE
        OCall xbx::IncFile.GetNextTokenPP
        .break .if xax == NULL
        mov pToken, xax
        .if $DoesStringMatchA?([xax], <push>)
          mov dPackMode, 1
        .else
          mov xax, pToken
          .if $DoesStringMatchA?([xax], <pop>)
            mov dPackMode, 2
          .else
            mov xax, pToken
            .if CHRA ptr [xax] >= '0' && CHRA ptr [xax] <= '9'
              mov pPackValue, xax
            .endif
          .endif
        .endif
      .endw
      mov [xbx].$Obj(IncFile).bPackSeen, TRUE
      .if dPackMode == 2
        OCall xbx::IncFile.StmWrite, $OfsCStrA("@PackPop")
        .if pPackValue != NULL                          ;"pop, n" => pop and set
          OCall xbx::IncFile.StmWriteEoL
          mov dPackMode, 0
        .endif
      .endif
      .if dPackMode != 2
        .if dPackMode == 1
          OCall xbx::IncFile.StmWrite, $OfsCStrA("@PackPush")
        .else
          OCall xbx::IncFile.StmWrite, $OfsCStrA("@PackSet")
        .endif
        .if pPackValue != NULL
          OCall xbx::IncFile.StmWriteF, $OfsCStrA(" %hs"), pPackValue
        .endif
      .endif
      OCall xbx::IncFile.StmWriteEoL
      ret                                               ;The whole line is consumed
    .endif
    .while TRUE
      OCall xbx::IncFile.GetNextTokenPP
      .break .if xax == NULL
    .endw
  .endif
  ret
PPCH_Pragma endp

; --------------------------------------------------------------------------------------------------

PPCH_Beg macro
;    int 3
;    DbgHex [xbx].$Obj(IncFile).bSkipLinePP
;    DbgHex [xbx].$Obj(IncFile).bSkipCondPP
;    DbgHex [xbx].$Obj(IncFile).dIndentation
;    DbgHex [xbx].$Obj(IncFile).bCondIfLevel
endm

PPCH_End macro
;    int 3
;    DbgHex [xbx].$Obj(IncFile).bSkipLinePP
;    DbgHex [xbx].$Obj(IncFile).bSkipCondPP
;    DbgHex [xbx].$Obj(IncFile).dIndentation
;    DbgHex [xbx].$Obj(IncFile).bCondIfLevel
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  PPCH_If
; Purpose:    PP Command Handler for "#if".
; Arguments:  None.
; Return:     Nothing.

PPCH_If proc
;  DbgText "if"
  OCall $ObjTmpl(Application)::Application.ShowInfo, VERBOSITY_DEAFENING, $OfsCStr("PPCH-If")
  PPCH_Beg
  movzx ecx, [xbx].$Obj(IncFile).bCondIfLevel
  .if ecx == 0 || (ecx != 0 && [xbx].$Obj(IncFile).bCondResult[xcx - 1] != PPR_FALSE)
    IncIfLevel
    invoke If_ElIf, PCT_IF                              ;Handles the indentation
  .else
    SkipPPLine                                          ;CondResut = FALSE => skip the PP-Line
  .endif
  PPCH_End
  ret
PPCH_If endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PPCH_ElIf
; Purpose:    PP Command Handler for "#elif".
; Arguments:  None.
; Return:     Nothing.

PPCH_ElIf proc uses xsi
;    DbgText "elif"
  OCall $ObjTmpl(Application)::Application.ShowInfo, VERBOSITY_DEAFENING, $OfsCStr("PPCH-Elif")
  PPCH_Beg
  movzx esi, [xbx].$Obj(IncFile).bCondIfLevel
  .if (esi == 1) || (esi > 1 && [xbx].$Obj(IncFile).bCondResult[xsi - 2] != PPR_FALSE)
    IncElseLevel
    invoke If_ElIf, PCT_ELIF                            ;Handles the indentation
  .else
    SkipPPLine
    mov [xbx].$Obj(IncFile).bSkipCondPP, TRUE
    mov [xbx].$Obj(IncFile).bSkipLineC, TRUE
  .endif
  PPCH_End
  ret
PPCH_ElIf endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PPCH_Else
; Purpose:    PP Command Handler for "#else".
; Arguments:  None.
; Return:     Nothing.

PPCH_Else proc uses xsi
;    DbgText "else"
  OCall $ObjTmpl(Application)::Application.ShowInfo, VERBOSITY_DEAFENING, $OfsCStr("PPCH-Else")
  PPCH_Beg
  movzx esi, [xbx].$Obj(IncFile).bCondIfLevel
  .if (esi == 1) || (esi > 1 && [xbx].$Obj(IncFile).bCondResult[xsi - 2] != PPR_FALSE)
    IncElseLevel
    OCall xbx::IncFile.StmSkipRestOfPPLine
    .if [xbx].$Obj(IncFile).bCondHistory[xsi - 1] == PPR_TRUE
      ;A previous branch is always taken => this one is dead
      mov [xbx].$Obj(IncFile).bCondResult[xsi - 1], PPR_FALSE
      mov [xbx].$Obj(IncFile).bSkipCondPP, TRUE
      mov [xbx].$Obj(IncFile).bSkipLineC, TRUE
    .else
      ;"else" is only written if this level was written as "if"
      .if [xbx].$Obj(IncFile).bCondEmitted[xsi - 1] != FALSE
        dec [xbx].$Obj(IncFile).dIndentation
        OCall xbx::IncFile.StmWrite, $OfsCStrA("else")
        OCall xbx::IncFile.StmWriteEoL
        inc [xbx].$Obj(IncFile).dIndentation
        mov [xbx].$Obj(IncFile).bEnableNFCodeLabel, TRUE
      .endif
      .if [xbx].$Obj(IncFile).bCondHistory[xsi - 1] == PPR_FALSE
        mov [xbx].$Obj(IncFile).bCondResult[xsi - 1], PPR_TRUE
        mov [xbx].$Obj(IncFile).bCondHistory[xsi - 1], PPR_TRUE
      .else
        mov [xbx].$Obj(IncFile).bCondResult[xsi - 1], PPR_UNKNOWN
        mov [xbx].$Obj(IncFile).bCondHistory[xsi - 1], PPR_UNKNOWN
      .endif
      mov [xbx].$Obj(IncFile).bSkipCondPP, FALSE
      mov [xbx].$Obj(IncFile).bSkipLineC, FALSE
    .endif
  .else
    SkipPPLine
    mov [xbx].$Obj(IncFile).bSkipCondPP, TRUE
    mov [xbx].$Obj(IncFile).bSkipLineC, TRUE
  .endif
  PPCH_End
  ret
PPCH_Else endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PPCH_Endif
; Purpose:    PP Command Handler for "#endif".
; Arguments:  None.
; Return:     Nothing.

PPCH_Endif proc uses xsi
;  DbgText "endif"
  OCall $ObjTmpl(Application)::Application.ShowInfo, VERBOSITY_DEAFENING, $OfsCStr("PPCH-Endif")
  PPCH_Beg
  ;"endif" is only written if this level was written as "if"
  movzx esi, [xbx].$Obj(IncFile).bCondIfLevel
  .if esi != 0 && [xbx].$Obj(IncFile).bCondEmitted[xsi - 1] != FALSE
    dec [xbx].$Obj(IncFile).dIndentation
    OCall xbx::IncFile.StmWrite, $OfsCStrA("endif")
    OCall xbx::IncFile.StmWriteEoL
    mov [xbx].$Obj(IncFile).bEnableNFCodeLabel, TRUE
  .endif
  DecIfLevel

  movzx esi, [xbx].$Obj(IncFile).bCondIfLevel
  .if (esi == 0) || (esi > 0) && ([xbx].$Obj(IncFile).bCondResult[xsi - 1] != PPR_FALSE)
    OCall xbx::IncFile.StmSkipRestOfPPLine
    mov [xbx].$Obj(IncFile).bSkipCondPP, FALSE
    mov [xbx].$Obj(IncFile).bSkipLineC, FALSE
  .else
    SkipPPLine
    mov [xbx].$Obj(IncFile).bSkipCondPP, TRUE
    mov [xbx].$Obj(IncFile).bSkipLineC, TRUE
  .endif
  PPCH_End
  ret
PPCH_Endif endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PPCH_Ifdef
; Purpose:    PP Command Handler for "#ifdef".
; Arguments:  None.
; Return:     Nothing.

PPCH_Ifdef proc
  OCall $ObjTmpl(Application)::Application.ShowInfo, VERBOSITY_DEAFENING, $OfsCStr("PPCH-Ifdef")
  PPCH_Beg
  movzx ecx, [xbx].$Obj(IncFile).bCondIfLevel
  .if ecx == 0 || (ecx != 0 && [xbx].$Obj(IncFile).bCondResult[xcx - 1] != PPR_FALSE)
    IncIfLevel
    invoke Ifdef_Ifndef, PCT_IFDEF                     ;Handles the indentation
  .else
    SkipPPLine
  .endif
  PPCH_End
  ret
PPCH_Ifdef endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PPCH_Ifndef
; Purpose:    PP Command Handler for "#ifndef".
; Arguments:  None.
; Return:     Nothing.

PPCH_Ifndef proc
  OCall $ObjTmpl(Application)::Application.ShowInfo, VERBOSITY_DEAFENING, $OfsCStr("PPCH-Ifndef")
  PPCH_Beg
  movzx ecx, [xbx].$Obj(IncFile).bCondIfLevel
  .if ecx == 0 || (ecx != 0 && [xbx].$Obj(IncFile).bCondResult[xcx - 1] != PPR_FALSE)
    IncIfLevel
    invoke Ifdef_Ifndef, PCT_IFNDEF                     ;Handles the indentation
  .else
    SkipPPLine
  .endif
  PPCH_End
  ret
PPCH_Ifndef endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PPCH_IfNP
; Purpose:    PP Command Handler for "#if" only when IncFile.bSkipCondPP == TRUE.
; Arguments:  None.
; Return:     Nothing.

PPCH_IfNP proc uses xsi
;  DbgText "ifNP"
  OCall $ObjTmpl(Application)::Application.ShowInfo, VERBOSITY_DEAFENING, $OfsCStr("PPCH-IfNP")
  PPCH_Beg
  IncIfLevel                                            ;bCondEmitted = FALSE
  movzx esi, [xbx].$Obj(IncFile).bCondIfLevel
  mov [xbx].$Obj(IncFile).bCondResult[xsi - 1], PPR_FALSE
  mov [xbx].$Obj(IncFile).bCondHistory[xsi - 1], PPR_TRUE  ;=> following #elif/#else are dead too
  mov [xbx].$Obj(IncFile).bSkipCondPP, TRUE
  mov [xbx].$Obj(IncFile).bSkipLineC, TRUE
  SkipPPLine
  PPCH_End
  ret
PPCH_IfNP endp
