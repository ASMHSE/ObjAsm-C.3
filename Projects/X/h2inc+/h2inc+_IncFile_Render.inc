; ==================================================================================================
; Title:      h2inc+_IncFile_Render.inc
; Author:     G. Friedrich
; Version:    See h2inc+.asm
; Purpose:    ObjAsm h2inc+ IncFile render procedures.
; ==================================================================================================


include h2inc+_RenderBitField.inc
include h2inc+_RenderBlock.inc
include h2inc+_RenderComInterface.inc
include h2inc+_StructList.inc
include h2inc+_IfcList.inc
include h2inc+_RenderCxxInterface.inc
include h2inc+_RenderContainer.inc
include h2inc+_RenderContainerMember.inc
include h2inc+_RenderDefineConst.inc
include h2inc+_RenderEnum.inc
include h2inc+_RenderEnumMember.inc
include h2inc+_RenderExtern.inc
include h2inc+_RenderExternMember.inc
include h2inc+_RenderFurtherTypes.inc
include h2inc+_RenderInterfaceBlock.inc
include h2inc+_RenderMacroCall.inc
include h2inc+_RenderPrototype.inc
include h2inc+_RenderTypedef.inc
include h2inc+_RenderTypedefFunction.inc
include h2inc+_RenderTypedefFuncPtr.inc
include h2inc+_RenderTypedefEnum.inc

.const
;Name lists, ZTC separated
ConstWords label CHRA
  CHRA "const", 0
  CHRA "constexpr", 0
  CHRA 0

FloatTypeWords label CHRA
  CHRA "float", 0
  CHRA "double", 0
  CHRA "FLOAT", 0
  CHRA "DOUBLE", 0
  CHRA "REAL", 0
  CHRA 0

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  RenderTypedConst
; Purpose:    Translate a typed constant, e.g. "const long UIA_NamePropertyId = 30005;", to an equate.
;             Only integer constants with a value on the global level are translated.
; Arguments:  xbx -> IncFile. The token "const" or "constexpr" is already consumed.
; Return:     eax = TRUE if the declaration was translated, otherwise FALSE (nothing is consumed).

RenderTypedConst proc uses xdi xsi
  local dWords:DWORD, pName:PTOKEN, pEnd:PTOKEN, PrevOutStat:STMOUT_STAT

  .if [xbx].$Obj(IncFile).dBraces != 0                  ;E.g. a local constant of an inline function
    xor eax, eax
    ret
  .endif

  ;Only names up to '=': the type and the name of the constant
  mov dWords, 0
  mov pName, NULL
  mov xsi, [xbx].$Obj(IncFile).pStmInpPos
  .while TRUE
    mov xsi, $invoke(TS_SkipNonCode, xsi)
    movzx edi, CHRA ptr [xsi]
    .break .if edi == '='
    invoke IsNameChar?, edi
    .if eax == FALSE
      ret
    .endif
    invoke IsInNameList?, offset FloatTypeWords, xsi
    .if eax != FALSE                                    ;Not an integer constant
      xor eax, eax
      ret
    .endif
    mov pName, xsi
    inc dWords
    TS_NextToken xsi
  .endw
  .if dWords < 2
    xor eax, eax
    ret
  .endif

  ;The value must be a simple expression
  TS_NextToken xsi
  .while TRUE
    mov xsi, $invoke(TS_SkipNonCode, xsi)
    mov cl, [xsi]
    .break .if cl == ';'
    .if cl == 0 || cl == '#' || cl == '{' || cl == '}' || cl == '[' || cl == '.'
      xor eax, eax
      ret
    .endif
    mov xdx, xsi
    .while CHRA ptr [xdx] != 0
      .if CHRA ptr [xdx] == '"' || (CHRA ptr [xdx] == '.' && cl >= '0' && cl <= '9')
        xor eax, eax                                    ;Text or floating point number
        ret
      .endif
      inc xdx
    .endw
    TS_NextToken xsi
  .endw
  mov pEnd, xsi

  ;Go to the name, then translate the rest like the last enumerator of an enumeration
  .repeat
    OCall xbx::IncFile.GetNextTokenC
    .if xax == NULL
      ret
    .endif
  .until xax == pName
  mov xcx, pEnd
  mov CHRA ptr [xcx], '}'
  mov dEnumCount, 0
  StmOutSave PrevOutStat                                ;Save output stream status
  invoke RenderEnumMember, pName
  .ifBitClr $ObjTmpl(Application).Options.dSelectiveOutput, OUTPUT_CONSTANTS
    StmOutLoad PrevOutStat                              ;Restore initial output stream status
    mov CHRA ptr [xax], 0
  .endif

  ;The statement terminator is consumed => reset all
  mov [xbx].$Obj(IncFile).pPrevToken, NULL
  mov [xbx].$Obj(IncFile).pImportSpec, NULL
  mov [xbx].$Obj(IncFile).pCallConv, NULL
  mov [xbx].$Obj(IncFile).dQualifiers, 0
  mov eax, TRUE
  ret
RenderTypedConst endp

; --------------------------------------------------------------------------------------------------
; Procedure:  RenderC
; Purpose:    Translate from C to MASM syntax.
;             The following types of C declarations are known:
;               1. typedef (struct, union, enum)
;               2. struct, union
;               3. extern
;               4. prototypes
;               5. enum
;               6. typed constants
; Arguments:  xbx -> IncFile.
; Return:     eax = TRUE if succeeded, otherwise FALSE.
; Links:      http://www.inf.fu-berlin.de/lehre/WS11/OS/slides/OS_Declarations_in_C_.pdf
;             https://en.wikipedia.org/wiki/C_syntax
;             https://msdn.microsoft.com/en-us/library/bz4heb45.aspx

RenderC proc uses xdi xsi
  local pToken:PTOKEN, pMacroToken:PTOKEN, bAddSpace:DWORD, PrevOutStat:STMOUT_STAT
  local cMacroBuffer[2048]:CHRA, dProtoQualifier:DWORD, .xdi:XWORD, .xsi:XWORD
  local InpStat:INP_STAT

  ;Set Initial state
  mov [xbx].$Obj(IncFile).bEOF, FALSE
  mov [xbx].$Obj(IncFile).bComment, FALSE
  mov [xbx].$Obj(IncFile).bSkipLineC, 0
  mov [xbx].$Obj(IncFile).bSkipLinePP, 0
  mov [xbx].$Obj(IncFile).dLineNumber, 1
  mov [xbx].$Obj(IncFile).bNewLine, TRUE
  mov [xbx].$Obj(IncFile).pPrevToken, NULL
  mov [xbx].$Obj(IncFile).pImportSpec, NULL
  mov [xbx].$Obj(IncFile).pCallConv, NULL
  mov [xbx].$Obj(IncFile).dQualifiers, 0

  .while TRUE
    OCall xbx::IncFile.GetNextTokenC
@ProcessToken:
    test xax, xax
    jz @Exit
    mov pToken, xax
    OCall xbx::IncFile.StmWriteComment

    mov xax, pToken
    .if CHRA ptr [xax] == ';'                           ;Statement terminator => reset all
      mov [xbx].$Obj(IncFile).pPrevToken, NULL
      mov [xbx].$Obj(IncFile).pImportSpec, NULL
      mov [xbx].$Obj(IncFile).pCallConv, NULL
      mov [xbx].$Obj(IncFile).dQualifiers, 0
      .continue
    .endif

    ;Check annotation ---------------------------------------------------------
    invoke SkipAnnotations, pToken
    test xax, xax
    jz @Exit
    mov pToken, xax

    ;Typed constant, e.g. "const long X = 5;" --------------------------------
    invoke IsInNameList?, offset ConstWords, xax
    .if eax != FALSE
      invoke RenderTypedConst
      .continue .if eax != FALSE
    .endif
    mov xax, pToken

    ;MIDL "interface IFoo {CONST_VTBL struct IFooVtbl *lpVtbl;};" => drop it --------
    .if $DoesStringMatchA?([xax], <interface>)
      invoke SkipComInterfaceStruct
      .continue .if eax != FALSE
      mov xax, pToken
    .endif

    mov pToken, $invoke(TranslateToken, xax)

    ;'typedef' test -----------------------------------------------------------
    DoesStringMatchA? [xax], <typedef>
    jnz @F
    StmOutSave PrevOutStat                               ;Save output stream status
    invoke RenderTypedef
    test xax, xax
    jz @Exit
    .ifBitClr $ObjTmpl(Application).Options.dSelectiveOutput, OUTPUT_TYPEDEFS
      StmOutLoad PrevOutStat                             ;Restore initial output stream status
      mov CHRA ptr [xax], 0                              ;Set ZTC on output stream
    .endif
    .continue
@@:

    ;'union', 'struct' test ---------------------------------------------------
    .if !$DoesStringMatchA?([xax], <struct>)
      DoesStringMatchA? [xax], <union>
      jnz @F
    .endif
    ;C++ interface, e.g. struct IFoo : public IUnknown {...};
    .if $DoesStringMatchA?([xax], <struct>)
      StmOutSave PrevOutStat                            ;Save output stream status
      invoke RenderCxxInterface
      .if eax != FALSE
        .ifBitClr $ObjTmpl(Application).Options.dSelectiveOutput, OUTPUT_CONTAINERS
          StmOutLoad PrevOutStat                        ;Restore initial output stream status
          mov CHRA ptr [xax], 0
        .endif
        .continue
      .endif
    .endif
    ;'struct/union' may be a struct/union declaration, but may be a function returning it as well
    ; In that case, ignore struct/union and continue rendering as a proto
    invoke IsFunction?, TRUE
    .if eax == FALSE
      StmOutSave PrevOutStat                            ;Save output stream status
      invoke RenderContainer, pToken, FALSE             ;Returns last token
      test xax, xax
      jz @Exit
      mov pToken, xax
      OCall xbx::IncFile.PeekNextTokenC
      .if xax != NULL && CHRA ptr [xax] == '{'
        OCall xbx::IncFile.StmWriteEoL                  ;Only on top level containers
      .endif
      .ifBitClr $ObjTmpl(Application).Options.dSelectiveOutput, OUTPUT_CONTAINERS
        StmOutLoad PrevOutStat                          ;Restore initial output stream status
        mov CHRA ptr [xax], 0
      .endif
      mov xax, pToken
      jmp @ProcessToken
    .endif
    mov xax, pToken
@@:

    ;'extern' test ------------------------------------------------------------
    DoesStringMatchA? [xax], <extern>
    jnz @F
    ;'extern' may be a extern declaration, but may be a function returning it as well
    ; In that case, ignore extern and continue rendering as a proto
    invoke IsFunction?, FALSE
    .if eax == FALSE
      StmOutSave PrevOutStat                            ;Save output stream status
      invoke RenderExtern
      test xax, xax
      jz @Exit
      .ifBitClr $ObjTmpl(Application).Options.dSelectiveOutput, OUTPUT_EXTERNALS
        StmOutLoad PrevOutStat                          ;Restore initial output stream status
        mov CHRA ptr [xax], 0
      .endif
      .continue
    .endif
    mov xax, pToken
@@:

    ;'enum' test --------------------------------------------------------------
    .if !$DoesStringMatchA?([xax], <enum>)
      DoesStringMatchA? [xax], <ENUM>
      jnz @F
    .endif
    StmOutSave PrevOutStat                              ;Save output stream status
    invoke RenderEnum, NULL
    test eax, eax
    jz @Exit
    .ifBitClr $ObjTmpl(Application).Options.dSelectiveOutput, OUTPUT_CONSTANTS
      StmOutLoad PrevOutStat                            ;Restore initial output stream status
      mov CHRA ptr [xax], 0
    .endif
    .continue
@@:

    ;C++ interface: "MIDL_INTERFACE("<IID>") Name : public Ancestor {...};", e.g. gdiplusimaging.h
    .if $DoesStringMatchA?([xax], <MIDL_INTERFACE>)
      OCall xbx::IncFile.InputStatusSave, addr InpStat
      OCall xbx::IncFile.GetNextTokenC                  ;'('
      .if xax != NULL && CHRA ptr [xax] == '('
        invoke SkipBraces, '(', ')'
        .if xax != NULL
          StmOutSave PrevOutStat                        ;Save output stream status
          invoke RenderCxxInterface
          .if eax != FALSE
            .ifBitClr $ObjTmpl(Application).Options.dSelectiveOutput, OUTPUT_CONTAINERS
              StmOutLoad PrevOutStat                    ;Restore initial output stream status
              mov CHRA ptr [xax], 0
            .endif
            .continue
          .endif
        .endif
      .endif
      OCall xbx::IncFile.InputStatusLoad, addr InpStat
      mov xax, pToken
    .endif

    ;'class' test ------------------------------------------------------------
    DoesStringMatchA? [xax], <class>
    jnz @F
    StmOutSave PrevOutStat                              ;Save output stream status
    invoke RenderCxxInterface
    .if eax != FALSE
      .ifBitClr $ObjTmpl(Application).Options.dSelectiveOutput, OUTPUT_CONTAINERS
        StmOutLoad PrevOutStat                          ;Restore initial output stream status
        mov CHRA ptr [xax], 0
      .endif
      .continue
    .endif
    .while TRUE                                         ;Not an interface => skip it
      OCall xbx::IncFile.GetNextTokenC
      test xax, xax
      jz @Exit
      .break .if CHRA ptr [xax] == '{' || CHRA ptr [xax] == ';'   ;';' => forward declaration
    .endw
    .if CHRA ptr [xax] == '{'
      invoke GotoClosingToken, '{', '}'
    .endif
    .continue

@@:
    ;Check qualifier ----------------------------------------------------------

    ;First check if name is a known prototype qualifier.
    ;This may also be a macro. In that case, no macro invocation should be generated.

    invoke GetProtoQualifier, pToken                    ;cdecl, stdcall, declspec(dllimport), ...
    .if xax != NULL
      mov edx, [xax - sizeof(DWORD)]
      mov ecx, [xax + xdx]
      mov dProtoQualifier, ecx                          ;E.g. PTQ_CDECL
      invoke IsMacro?, pToken
      .if eax != 0
        ;OK, it is a macro, check for args in parenthesis
        OCall xbx::IncFile.PeekNextTokenC
        .if xax != NULL && CHRA ptr [xax] == '('
          mov .xsi, xsi
          mov .xdi, xdi
          mov bAddSpace, FALSE
          invoke StrECopyA, addr cMacroBuffer, pToken   ;Macro name
          mov xdi, xax                                  ;End of buffer
          OCall xbx::IncFile.GetNextTokenC              ;Get '('
          test xax, xax
          jz @Exit
          invoke StrECopyA, xdi, xax
          mov xdi, xax                                  ;End of buffer
          mov esi, 1                                    ;esi = parenthesis level
          .repeat
            OCall xbx::IncFile.GetNextTokenC
            .break .if xax == NULL
            invoke SkipAnnotations, xax
            .break .if xax == NULL
            mov pMacroToken, xax
            .if CHRA ptr [xax] == '('
              inc xsi
              mov bAddSpace, FALSE
            .elseif CHRA ptr [xax] == ')'
              dec xsi
              mov bAddSpace, TRUE
            .else
              .if bAddSpace != FALSE
                WriteFA xdi, " "
              .endif
              mov bAddSpace, TRUE                       ;Add space always
            .endif
            invoke StrECopyA, xdi, pMacroToken
            mov xdi, xax
          .until xsi == 0
          mov xsi, .xsi
          mov xdi, .xdi
          lea xax, cMacroBuffer
        .else
          mov xax, pToken
        .endif
      .else
        mov xax, pToken
      .endif
      mov ecx, dProtoQualifier

      .ifBitSet ecx, PTQ_IMPORT
        lea xdx, szDllImport
        mov [xbx].$Obj(IncFile).pImportSpec, xdx
      .endif
      .ifBitSet ecx, (PTQ_STDCALL or PTQ_CDECL or PTQ_SYSCALL or PTQ_PASCAL or \
                      PTQ_FASTCALL or PTQ_VECTORCALL)
        mov [xbx].$Obj(IncFile).pCallConv, xax
      .endif
      or [xbx].$Obj(IncFile).dQualifiers, ecx
      .continue
    .endif

    ;Check for macro invocation -----------------------------------------------
    .if [xbx].$Obj(IncFile).dQualifiers == 0              ;No previous qualifiers => it is a macro invocation
      invoke IsMacro?, pToken
      .if eax != 0                                        ;Found in the Macro lists
        mov edx, ecx
        .if eax == 1
          OCall pNewMacros::List.ItemAt, edx
        .else
          OCall pKnwMacros::List.ItemAt, edx
        .endif
        mov edx, [xax - sizeof(DWORD)]
        invoke RenderMacroCall, pToken, DWORD ptr [xax + xdx], TRUE
        .if eax != FALSE
          .continue
        .endif
      .endif
    .endif

    ;Check known types --------------------------------------------------------
    .if [xbx].$Obj(IncFile).dQualifiers == 0              ;No previous qualifiers!
      OCall pNewTypedefs::List.Search, pToken
      .if eax != 0
        .continue                                         ;Ignore it
      .endif
    .endif

    ;Check for prototypes -----------------------------------------------------
    mov xax, pToken
    .if CHRA ptr [xax] == '('
      .if [xbx].$Obj(IncFile).pPrevToken != NULL
        StmOutSave PrevOutStat                            ;Save output stream status
        invoke RenderPrototype, [xbx].$Obj(IncFile).pPrevToken, [xbx].$Obj(IncFile).pImportSpec
        .ifBitClr $ObjTmpl(Application).Options.dSelectiveOutput, OUTPUT_PROTOTYPES
          StmOutLoad PrevOutStat                          ;Restore initial output stream status
          mov CHRA ptr [xax], 0
        .endif
        mov [xbx].$Obj(IncFile).dQualifiers, 0
        .continue
      .endif
    .endif

    ;Check for names ----------------------------------------------------------
    IsValidName? pToken
    .if eax != FALSE
      mov xax, pToken
      mov [xbx].$Obj(IncFile).pPrevToken, xax
      .continue
    .endif

    ;Check for a block  -------------------------------------------------------
    mov xax, pToken
    .if CHRA ptr [xax] == '{'
      inc [xbx].$Obj(IncFile).dBraces
;      mov xax, [xbx].$Obj(IncFile).pStmOutPos
;      .if CHRA ptr [xax - 1] == LF
;        OCall xbx::IncFile.StmWrite, $OfsCStrA(";{")
;        OCall xbx::IncFile.StmWriteEoL
;      .endif
    .elseif CHRA ptr [xax] == '}'
      dec [xbx].$Obj(IncFile).dBraces
;      mov xax, [xbx].$Obj(IncFile).pStmOutPos
;      .if CHRA ptr [xax - 1] == LF
;        OCall xbx::IncFile.StmWrite, $OfsCStrA(";}")
;        OCall xbx::IncFile.StmWriteEoL
;      .endif
      mov eax, [xbx].$Obj(IncFile).dBraces
      .if [xbx].$Obj(IncFile).pEndMacro != NULL && eax == [xbx].$Obj(IncFile).dBlockLevel
        dec [xbx].$Obj(IncFile).dIndentation
        OCall xbx::IncFile.StmWriteF, $OfsCStrA("%hs_END", CRLF), [xbx].$Obj(IncFile).pEndMacro
        OCall xbx::IncFile.StmWriteEoL
        mov [xbx].$Obj(IncFile).dBlockLevel, 0
        mov [xbx].$Obj(IncFile).pEndMacro, NULL
        .if [xbx].$Obj(IncFile).bComMode == COM_MODE_CLASSIC
          invoke IL_End                                 ;-f interface list
          lea xax, [xbx].$Obj(IncFile).cComIfc
          invoke ComSetMethodCount, xax, [xbx].$Obj(IncFile).dComCount
          mov [xbx].$Obj(IncFile).bComMode, COM_MODE_NONE
          mov [xbx].$Obj(IncFile).bInsideInterface, FALSE
        .endif
      .endif
    .endif
    OCall xbx::IncFile.StmWriteComment
  .endw

@Exit:
  ret
RenderC endp

; --------------------------------------------------------------------------------------------------
; Procedure:  RenderPP
; Purpose:    Render PreProcessor lines.
; Arguments:  xbx -> IncFile.
;             Behaviour modifiers: bSkipLineC, bSkipLinePP, bSkipCondPP
; Return:     Nothing.

RenderPP proc uses xdi
  local pToken:PTOKEN

  OCall xbx::IncFile.GetNextTokenPP
  .if xax != NULL
    mov pToken, xax
    .if [xbx].$Obj(IncFile).bSkipLinePP == 0            ;0 = No
      ;Find and execute the matching handler for the input Token ------------------------
      mov xax, pToken
      .if [xbx].$Obj(IncFile).bSkipCondPP == FALSE
;        .if [xbx].$Obj(IncFile).dStmOutEoL == FALSE     ;If no EoL was issued, then
;          OCall xbx::IncFile.StmWriteEoL                ;  start a new line
;        .endif
        lea xdi, PreProcCmdHandlerTable
      .else
        lea xdi, PreProcCmdNPHandlerTable
      .endif

      .while [xdi].PP_CMD_HANDLER_ENTRY.pCmd != NULL
        invoke BStrCompA, [xdi].PP_CMD_HANDLER_ENTRY.pCmd, pToken
        .if eax == 0
          call [xdi].PP_CMD_HANDLER_ENTRY.pHandler
          jmp @F
        .endif
        add xdi, sizeof(PP_CMD_HANDLER_ENTRY)
      .endw

      ;If no handler found
      .if [xbx].$Obj(IncFile).bSkipLinePP != 0 || [xbx].$Obj(IncFile).bSkipCondPP == TRUE
        SkipPPLine
      .else
        OCall xbx::IncFile.StmWriteF, $OfsCStrA(";#%hs "), pToken
        OCall xbx::IncFile.StmCopyRestOfPPLine
        OCall xbx::IncFile.StmWriteEoL
      .endif
    .else
      SkipPPLine
    .endif

@@:
    ;Skip non-functional C code ---------------------------------------------------------
    .if [xbx].$Obj(IncFile).bSkipLineC != FALSE
      ;Consume C-Tokens until the next PP-Line is found
      mov xdi, [xbx].$Obj(IncFile).pStmInpPos
      .while CHRA ptr [xdi] != '#'                      ;Always a single character
        .if DCHRA ptr [xdi] == PCT_EOL || DCHRA ptr [xdi] == PCT_WEAKEOL
          inc [xbx].$Obj(IncFile).dLineNumber
        .endif
        mov ecx, -1
        mov al, 0
        repnz scasb
        not ecx
        dec ecx                                         ;ecx = character count
        .if ZERO?                                       ;End of stream reached
          dec xdi                                       ;xdi -> final empty token
          .break                                        ;  => pStmInpPos is set below
        .endif
      .endw
      .if [xbx].$Obj(IncFile).bEnableNFCodeLabel == TRUE
        OCall xbx::IncFile.StmWrite, $OfsCStrA(";[...]")  ;Visualize that we skipped the NF-code
        OCall xbx::IncFile.StmWriteEoL
        mov [xbx].$Obj(IncFile).bEnableNFCodeLabel, FALSE
      .endif
      mov [xbx].$Obj(IncFile).pStmInpPos, xdi
    .endif
  .endif

@Exit:
  ret
RenderPP endp
