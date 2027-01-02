; ==================================================================================================
; Title:      h2inc+_RenderPrototype.inc
; Author:     G. Friedrich
; Version:    See h2inc+.asm
; Purpose:    ObjAsm h2inc+ translation procedures.
; ==================================================================================================


.code

; --------------------------------------------------------------------------------------------------
; Procedure:  AppendArgName
; Purpose:    Append an argument name to a comma separated argument name list (-n switch).
; Arguments:  Arg1: -> Argument name list buffer (MAX_ARG_NAMES_CHARS).
;             Arg2: -> Argument name or NULL.
;             Arg3: -> Argument type or NULL.
;             Arg4: 1-based argument index, used for unnamed arguments ("Arg1", "Arg2", ...).
;             xbx -> IncFile.
; Return:     Nothing.

AppendArgName proc uses xdi pBuffer:PSTRINGA, pName:PSTRINGA, pType:PSTRINGA, dIndex:DWORD
  invoke StrLengthA, pBuffer
  .if eax > MAX_ARG_NAMES_CHARS - MAX_NAME_CHARS - 8   ;No more space
    ret
  .endif
  mov xdi, pBuffer
  add xdi, xax                                          ;xdi -> ZTC
  .if eax != 0
    FillStringA [xdi], <, >
    add xdi, ??StrLen
  .endif
  mov xax, pName
  .if xax != NULL && CHRA ptr [xax] != 0
    invoke StrCCopyA, xdi, pName, MAX_NAME_CHARS - 1
  .else
    mov xax, pType
    .if xax != NULL
      .if $DoesStringMatchA?([xax], <vararg>)
        FillStringA [xdi], <...>
        ret
      .endif
    .endif
    invoke wsprintfA, xdi, $OfsCStrA("Arg%u"), dIndex   ;Unnamed argument
  .endif
  ret
AppendArgName endp

; --------------------------------------------------------------------------------------------------
; Procedure:  RenderPrototype
; Purpose:    Translate a function prototype.
; Arguments:  Arg1: -> Function name.
;             Arg2: -> Import specification (for example WINOLEAPI). Can be NULL.
;             xbx -> IncFile.
; Return:     Nothing.
; Link:       https://msdn.microsoft.com/en-us/library/zw3za17w.aspx
; Format:     [Annotation] [Import-Spec] return-type [Call-Conv] Function-Name[(Argument-List)]

RenderPrototype proc uses xdi pProcName:PSTRINGA, pImportSpec:PSTRINGA
  local pName:PSTRINGA, pToken:PTOKEN, pPrefix:PSTRINGA, pCallConvStr:PSTRINGA
  local dPtrCount:DWORD, dParenthesisCount:DWORD, dParamBytes:DWORD
  local InpStat:INP_STAT, szSuffix[8]:CHRA
  local dTypeCSpec:DWORD, pType:PSTRINGA, cTransBuffer[128]:CHRA, cNameBuffer[128]:CHRA
  local cArgNames[MAX_ARG_NAMES_CHARS]:CHRA, dArgIndex:DWORD

  OCall $ObjTmpl(Application)::Application.ShowInfo, VERBOSITY_DEAFENING, \
                                                     $OfsCStr("RenderPrototype")
  ;Hand-written replacement in .\Overrides\<Name>.inc?
  invoke WriteOverride, pProcName
  .if eax != FALSE
    invoke GotoNextToken, addr szSemiColon              ;Skip the C prototype
    ret
  .endif

  ;Parse function header ----------------------------------------------------
  mov pCallConvStr, $invoke(GetCallConvString, [xbx].$Obj(IncFile).dQualifiers)
  ;-d1 / -d2 override the __declspec(dllimport) information coming from the header file
  .if $ObjTmpl(Application).Options.dDllImport == DLLIMPORT_ASSUME
    or [xbx].$Obj(IncFile).dQualifiers, PTQ_IMPORT
  .elseif $ObjTmpl(Application).Options.dDllImport == DLLIMPORT_IGNORE
    and [xbx].$Obj(IncFile).dQualifiers, not PTQ_IMPORT
  .endif

  .if $ObjTmpl(Application).Options.dDllImport == DLLIMPORT_DEFPROTO && pImportSpec != NULL
    OCall xbx::IncFile.StmWriteF, $OfsCStrA("@DefProto %hs, %hs, %hs,"), \
                                  pImportSpec, pProcName, pCallConvStr
    invoke IsReservedWord?, pProcName
    .if eax != FALSE
      OCall xbx::IncFile.StmWriteF, $OfsCStrA(" %hs"), addr szResWordSuffix    ;ProcName suffix
    .endif
    OCall xbx::IncFile.StmWrite, $OfsCStrA(", ", 3Ch)  ;", <"
  .else
    .if ([xbx].$Obj(IncFile).dQualifiers & PTQ_IMPORT)
      OCall xbx::IncFile.StmWriteF, $OfsCStrA("TYPE_%hs typedef proto %hs"), pProcName, pCallConvStr
    .else
      invoke TranslateReservedWord, pProcName, addr cTransBuffer
      OCall xbx::IncFile.StmWriteF, $OfsCStrA("%hs proto %hs"), xax, pCallConvStr
    .endif
  .endif

  ;Parse function parameters ------------------------------------------------
  mov [xbx].$Obj(IncFile).pPrevToken, NULL
  mov pType, NULL
  mov pName, NULL
  mov dPtrCount, 0
  mov dParamBytes, 0
  mov dParenthesisCount, 1
  mov cArgNames, 0
  mov dArgIndex, 0
  .while dParenthesisCount != 0
    OCall xbx::IncFile.GetNextTokenC
@ProcessToken:
    .break .if xax == NULL || CHRA ptr [xax] == ';'     ;Statement terminator
    invoke SkipAnnotations, xax
    .break .if xax == NULL

    .if CHRA ptr [xax] == ',' || CHRA ptr [xax] == ')'
      mov pToken, xax
      .if pType != NULL || dPtrCount != 0
        mov xax, pType
        .if xax == NULL && dPtrCount != 0
          lea xax, szEmpty                              ;Make sure it is a valid PSTRINGA
        .else
          .if dPtrCount == 0 && pName == NULL
            DoesStringMatchA? [xax], <void>
            .break .if ZERO?
            DoesStringMatchA? [xax], <VOID>
            .break .if ZERO?
          .endif
        .endif
                                                        ;Don't interpret xxx(void) as parameter
        .if dPtrCount != 0 || CHRA ptr [xax] != 0
          .if dParamBytes != 0 || \
              $ObjTmpl(Application).Options.dDllImport != DLLIMPORT_DEFPROTO || \
              pImportSpec == NULL
            OCall xbx::IncFile.StmWrite, addr szSpace
          .endif
          OCall xbx::IncFile.StmWrite, addr szColon
          .if dPtrCount != 0
            mov eax, sizeof(DWORD)                      ;Size of a 32-bit POINTER
          .else
            ;Get type sizes (for structures used as parameters). Only relevant for 32-bit!
            ;GetTypeSize searches the known and the new type size lists.
            invoke GetTypeSize, pType
            .if eax == 0
              mov eax, sizeof(DWORD)                    ;Default for 32-bit!
            .else
              add eax, sizeof(DWORD) - 1                ;Each parameter occupies a multiple
              and eax, not (sizeof(DWORD) - 1)          ;  of 4 BYTEs on the 32-bit stack
              .if eax == sizeof(QWORD)
                invoke ML_EndsWith?, pType, $OfsCStrA("_PTR")   ;DWORD_PTR, LONG_PTR, ULONG_PTR
                .if eax != FALSE
                  mov eax, sizeof(DWORD)                ;The size list has the 64-bit size
                .else
                  mov eax, sizeof(QWORD)
                .endif
              .endif
            .endif
          .endif
          add dParamBytes, eax
        .endif
        invoke UseType, pType, dPtrCount                ;-r: unresolved types
        WritePtr                                        ;On exit, dPtrCount = 0
        mov xax, pType
        .if xax != NULL && CHRA ptr [xax] != 0 && \
            $ObjTmpl(Application).Options.bUntypedParams != FALSE   ;-p switch
          invoke TranslateType, pType
        .endif
        .if xax != NULL && CHRA ptr [xax] != 0
          OCall xbx::IncFile.StmWrite, xax
        .else
          OCall xbx::IncFile.StmDeleteLastSpace
        .endif
        .if $ObjTmpl(Application).Options.bArgNames != FALSE   ;-n
          inc dArgIndex
          invoke AppendArgName, addr cArgNames, pName, pType, dArgIndex
        .endif
        mov pType, NULL
        mov pName, NULL
      .endif

      mov xax, pToken
      .if CHRA ptr [xax] == ')'
        dec dParenthesisCount
      .else
        OCall xbx::IncFile.StmWrite, xax
      .endif

    .elseif CHRA ptr [xax] == '*' || CHRA ptr [xax] == '&'
      inc dPtrCount

    .elseif CHRA ptr [xax] == '['
      inc dPtrCount
      .repeat
        OCall xbx::IncFile.GetNextTokenC
      .until xax == NULL || CHRA ptr [xax] == ']' || CHRA ptr [xax] == ';'

    .elseif CHRA ptr [xax] == '('
      ;Function ptr as function parameter?
      invoke IsFunctionPtr?, xax
      .if eax != FALSE
        invoke SkipBraces, '(', ')'
        test xax, xax
        jz @ErrorEoF
        OCall xbx::IncFile.GetNextTokenC
        test xax, xax
        jz @ErrorEoF
        invoke SkipBraces, '(', ')'
        test xax, xax
        jz @ErrorEoF
        OCall xbx::IncFile.PeekNextTokenC
        test xax, xax
        jz @ErrorEoF
        .if CHRA ptr [xax] == '{'
          invoke SkipBraces, '{', '}'
          test xax, xax
          jz @ErrorEoF
        .endif
        mov dPtrCount, 0
        mov pName, NULL
        m2m pType, $OfsCStrA("POINTER"), xdx
      .else
        inc dParenthesisCount
      .endif

    .else
      invoke TranslateTypeQualifier, xax
      .continue .if CHRA ptr [xax] == 0
      .continue .if $DoesStringMatchA?([xax], <struct>) ;Ignore 'struct'
      .continue .if $DoesStringMatchA?([xax], <union>)  ;Ignore 'union'
      .continue .if $DoesStringMatchA?([xax], <enum>)   ;Ignore 'enum'

      .if $DoesStringMatchA?([xax], <...>)
        c2m pType, $OfsCStrA("vararg"), xax
        lea xax, szEmpty
        mov pName, xax
        .continue
      .endif

      ;pToken may be a basic C type
      mov pToken, xax
      .if pType == NULL
        BasicTypeCScan
        mov pToken, xax
        .if dTypeCSpec != 0
          invoke ConvBasicTypeC, dTypeCSpec
          .if xax == NULL                             ;If conversion failed
            lea xax, szUnkType
            mov pType, xax
          .else
            mov pType, xax
            mov xax, pToken
            test xax, xax
            jmp @ProcessToken
          .endif
          mov xax, pToken
        .endif
      .endif

      lea xdx, cTransBuffer
      .if pType != NULL                                 ;Type and name need separate buffers, since
        lea xdx, cNameBuffer                            ;  both can be reserved, e.g. "INT length"
      .endif
      invoke TranslateReservedWord, xax, xdx
      .if pType == NULL
        mov pType, xax
      .elseif pName == NULL
        mov pName, xax
      .endif
    .endif
  .endw

  .if $ObjTmpl(Application).Options.dDllImport == DLLIMPORT_DEFPROTO
    .if pImportSpec != NULL
      OCall xbx::IncFile.StmWriteChar, 3Eh              ;">"
      mov xax, pCallConvStr
      .if CHRA ptr [xax] != "c"                         ;cdecl doesn't need decoration suffix
        OCall xbx::IncFile.StmWriteF, $OfsCStrA(", %u"), dParamBytes
      .endif
    .endif
  .endif
  OCall xbx::IncFile.StmWriteEoL

  .if !($ObjTmpl(Application).Options.dDllImport == DLLIMPORT_DEFPROTO && pImportSpec != NULL)
    .ifBitSet [xbx].$Obj(IncFile).dQualifiers, PTQ_IMPORT
      .if ([xbx].$Obj(IncFile).dQualifiers & PTQ_STDCALL)
        lea xax, szUnderscore
        mov pPrefix, xax
        lea xdi, szSuffix
        WriteFA xdi, "@¦UD", dParamBytes
      .elseif ([xbx].$Obj(IncFile).dQualifiers & PTQ_CDECL)
        lea xax, szUnderscore
        mov pPrefix, xax
        mov szSuffix, 0
      .else
        lea xax, szEmpty
        mov pPrefix, xax
        mov szSuffix, 0
      .endif

      OCall xbx::IncFile.StmWriteF, $OfsCStrA("externdef stdcall _imp_%hs%hs%hs: ptr TYPE_%hs"), \
                                    pPrefix, pProcName, addr szSuffix, pProcName
      OCall xbx::IncFile.StmWriteEoL
      invoke TranslateReservedWord, pProcName, addr cTransBuffer
      mov xcx, xax
      OCall xbx::IncFile.StmWriteF, $OfsCStrA("%hs equ ", 3Ch, "_imp_%hs%hs%hs", 3Eh), \   ;"<" ">"
                                    xcx, pPrefix, pProcName, addr szSuffix
      OCall xbx::IncFile.StmWriteEoL
    .endif
  .endif
  invoke StrLengthA, pProcName
  invoke InsertStrg, pNewPrototypes, pProcName, eax
  invoke SymDefine, pProcName, SYM_PROTO                ;Run symbol table

  .if $ObjTmpl(Application).Options.bArgNames != FALSE     ;-n => "ApiName=Arg1, Arg2, ..."
    invoke StrLengthA, addr cArgNames
    inc eax                                             ;Size including ZTC (see List.LoadFromFile)
    mov dParenthesisCount, eax                          ;Reuse local
    invoke StrLengthA, pProcName
    invoke InsertEqui, pNewArgNames, pProcName, eax, addr cArgNames, dParenthesisCount
  .endif

  .if $ObjTmpl(Application).Options.bCreateDefs != FALSE
    invoke InsertDefItem, pProcName, dParamBytes
  .endif
  ;Skip the C-code block of a function definition. Not only if PTQ_INLINE was found, since
  ;"inline" is often hidden in a macro, e.g. corecrt_memcpy_s.h: _CRT_MEMCPY_S_INLINE
  OCall xbx::IncFile.InputStatusSave, addr InpStat
  OCall xbx::IncFile.GetNextTokenC
  .if xax != NULL && CHRA ptr [xax] == '{'
    invoke SkipBraces, '{', '}'
    invoke Report, $OfsCStrA("function body skipped"), pProcName
  .else
    OCall xbx::IncFile.InputStatusLoad, addr InpStat
  .endif

  ;Exit ---------------------------------------------------------------------------------
@Exit:
  ret

@ErrorSyntax:
  OCall xbx::IncFile.ShowError, $OfsCStr("RenderPrototype")
  OCall xbx::IncFile.StmWriteError
  invoke GotoNextToken, addr szSemiColon
  ret

@ErrorEoF:
  inc [xbx].$Obj(IncFile).dErrorCount
  OCall xbx::IncFile.StmWriteError
  xor eax, eax
  ret
RenderPrototype endp
