; ==================================================================================================
; Title:      h2inc+_RenderFurtherTypes.inc
; Author:     G. Friedrich
; Version:    See h2inc+.asm
; Purpose:    ObjAsm h2inc+ translation procedures.
; ==================================================================================================


.code

; --------------------------------------------------------------------------------------------------
; Procedure:  RenderFurtherTypes
; Purpose:    Check out if there come some pointer definitions behind.
; Arguments:  Arg1: -> Container Type.
;             Arg2: -> Container Tag.
;             Arg3: -> Last token
;             xbx -> IncFile.
; Return:     xax -> Next token or NULL if failed.

RenderFurtherTypes proc uses xdi pType:PSTRINGA, pTag:PSTRINGA, pToken:PTOKEN
  local dPtrCount:DWORD, pName:PSTRINGA, pCurrToken:PTOKEN, cTransBuffer[128]:CHRA, dEquSize:DWORD
  local bGuard:DWORD

  OCall $ObjTmpl(Application)::Application.ShowInfo, VERBOSITY_DEAFENING, $OfsCStr("RenderFurtherTypes")
  mov dPtrCount, 0
  mov pName, NULL
  mov xax, pToken
  .while TRUE
    .if CHRA ptr [xax] == '['
      inc dPtrCount
      invoke SkipBraces, '[', ']'
      test xax, xax
      jz @ErrorEoF
      OCall xbx::IncFile.GetNextTokenC                  ;Get the next token
      test xax, xax
      jz @ErrorEoF
    .endif

    .if CHRA ptr [xax] == ',' || CHRA ptr [xax] == ';'  ;Statement terminator
      .if pName != NULL
        mov xdi, pType
        .if xdi == NULL
          mov xdi, pTag
          .if xdi == NULL
            mov pToken, xax                             ;Return the current token
            jmp @Exit
          .endif
        .endif

        mov pCurrToken, xax
        invoke StrCompA, pName, xdi
        .if eax != 0
          invoke TranslateReservedWord, pName, addr cTransBuffer
          mov pName, xax
          .if dPtrCount == 0
            IsStructure? xdi                              ;If the type is a structure,
            .if eax != FALSE                              ;  then the new type is it too
              IsStructure? pName                          ;Check if it already exist
              .if eax == FALSE
                invoke StrLengthA, pName
                invoke InsertStrg, pNewStructs, pName, eax
              .endif
            .endif
          .endif
          IsStructure? xdi                              ;-t structure list
          .if eax != FALSE
            invoke SL_Alias, pName, dPtrCount, xdi
          .endif
          .if [xbx].$Obj(IncFile).bForwardContainer != FALSE && dPtrCount == 0
            ;The struct is not defined yet. MASM can't typedef an undefined type (pointers
            ;are fine). => The typedef is written when the struct is defined.
            OCall xbx::IncFile.StmWriteF, $OfsCStrA(";%hs typedef %hs (written after %hs)"), \
                                          pName, xdi, xdi
            OCall xbx::IncFile.StmWriteEoL
            invoke StrLengthA, xdi
            inc eax
            mov dEquSize, eax                           ;Size incl. ZTC
            invoke StrLengthA, pName
            invoke InsertEqui, pPendingAliases, pName, eax, xdi, dEquSize
            invoke Report, $OfsCStrA("typedef deferred until the struct is defined"), pName
            jmp @NextAlias
          .endif
          invoke SymDefine, pName, SYM_TYPE             ;Run symbol table
          invoke UseType, xdi, dPtrCount                ;-r: unresolved types
          ;The structure itself can have this name already, e.g. rpcndr.h:
          ;  typedef struct _X {...} X; typedef struct _X X;
          mov bGuard, FALSE
          .if dPtrCount == 0
            OCall pRunStructs::List.Search, pName
            mov bGuard, eax
          .endif
          .if bGuard != FALSE
            OCall xbx::IncFile.StmWriteF, $OfsCStrA("ifndef %hs"), pName
            OCall xbx::IncFile.StmWriteEoL
          .endif
          OCall xbx::IncFile.StmWrite, pName
          OCall xbx::IncFile.StmWrite, $OfsCStrA(" typedef ")
          WritePtr
          OCall xbx::IncFile.StmWrite, xdi
          OCall xbx::IncFile.StmWriteEoL
          .if bGuard != FALSE
            OCall xbx::IncFile.StmWrite, $OfsCStrA("endif")
            OCall xbx::IncFile.StmWriteEoL
          .endif
        .endif
@NextAlias:
        mov xax, pCurrToken
      .endif
      .if CHRA ptr [xax] == ';'                         ;Statement terminator
        mov pToken, xax                                 ;Return the last token (';')
        .break
      .endif
      mov pName, NULL
      mov dPtrCount, 0
    .elseif CHRA ptr [xax] == '*'
      inc dPtrCount
    .else
      invoke TranslateTypeQualifier, xax
      .if CHRA ptr [xax] != 0
        mov pName, xax
      .endif
    .endif
    OCall xbx::IncFile.GetNextTokenC
    test xax, xax
    jz @ErrorEoF
  .endw

  ;Exit ---------------------------------------------------------------------------------
@Exit:
  mov xax, pToken
  ret

@ErrorSyntax:
  OCall xbx::IncFile.ShowError, $OfsCStr("RenderFurtherTypes")
  OCall xbx::IncFile.StmWriteError
  invoke GotoNextToken, addr szSemiColon
  ret

@ErrorEoF:
  inc [xbx].$Obj(IncFile).dErrorCount
  OCall xbx::IncFile.StmWriteError
  xor eax, eax
  ret
RenderFurtherTypes endp
