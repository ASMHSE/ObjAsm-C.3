; ==================================================================================================
; Title:      h2inc+_RenderContainer.inc
; Author:     G. Friedrich
; Version:    See h2inc+.asm
; Purpose:    ObjAsm h2inc+ translation procedures.
; ==================================================================================================


;#define MEM_EXTENDED_PARAMETER_TYPE_BITS    8
;
;typedef struct DECLSPEC_ALIGN(8) MEM_EXTENDED_PARAMETER {
;
;    struct {
;        DWORD64 Type : MEM_EXTENDED_PARAMETER_TYPE_BITS;
;        DWORD64 Reserved : 64 - MEM_EXTENDED_PARAMETER_TYPE_BITS;
;    } DUMMYSTRUCTNAME;
;
;    union {
;        DWORD64 ULong64;
;        PVOID Pointer;
;        SIZE_T Size;
;        HANDLE Handle;
;        DWORD ULong;
;    } DUMMYUNIONNAME;
;
;} MEM_EXTENDED_PARAMETER, *PMEM_EXTENDED_PARAMETER;

MAX_BASES         equ 8                                 ;C++ base structures of a container

.data
cTopContainer     CHRA      256 dup(0)                  ;Name of the top level container or empty.
                                                        ;Prefix of the RECORD names, see RenderBitField
.code

; --------------------------------------------------------------------------------------------------
; Procedure:  RenderContainer
; Purpose:    Render a structure or union.
; Arguments:  Arg1: -> ContainerType ("struct" or "union").
;             Arg2: TRUE if the container is embedded in another container.
;             xbx -> IncFile.
; Return:     xax -> Last token or NULL if failed.
; Syntax:     struct/union <macro> TagName Name;
;             struct/union <macro> <TagName> {...} Name;
;             struct/union <macro> <TagName> * Name;

RenderContainer proc uses xdi pContainerType:PSTRINGA, dEmbedded:DWORD
  local pName:PSTRINGA, pTagName:PSTRINGA, pEndToken:PTOKEN
  local bSkipName:DWORD
  local cName[256]:CHRA, cTagName[256]:CHRA, cWorkBuffer[MAX_NAME_CHARS]:CHRA
  local pBases[MAX_BASES]:PTOKEN, dBaseCount:DWORD, dIndex:DWORD

  OCall $ObjTmpl(Application)::Application.ShowInfo, VERBOSITY_DEAFENING, $OfsCStr("RenderContainer")
  ;Initialization -----------------------------------------------------------------------
  mov cWorkBuffer, 0
  mov cTagName, 0
  mov cName, 0
  mov pTagName, NULL
  mov pName, NULL
  mov dBaseCount, 0
  .if dEmbedded == FALSE
    mov dRecordCount, 0                                 ;See BF_GetRecordNumber
    mov cTopContainer, 0
  .endif

  OCall xbx::IncFile.GetNextTokenC
  test xax, xax
  jz @ErrorEoF
  invoke SkipAnnotations, xax
  test xax, xax
  jz @ErrorEoF
  invoke SkipMacros, xax
  test xax, xax
  jz @ErrorEoF

  mov cl, [xax]
  .if cl != '{' && cl != '*'
    lea xdx, cTagName
    mov pTagName, $invoke(TranslateReservedWord, xax, xdx)
    mov pName, xax                                      ;Assume for the moment that Name = TagName
    OCall xbx::IncFile.GetNextTokenC
    test xax, xax
    jz @ErrorEoF

    ;C++ base structures: "struct X : public Y {...}" => Y becomes the first (unnamed) member
    .if CHRA ptr [xax] == ':'
      .while TRUE
        OCall xbx::IncFile.GetNextTokenC
        test xax, xax
        jz @ErrorEoF
        .break .if CHRA ptr [xax] == '{'
        .if CHRA ptr [xax] == ';'
          jmp @ErrorSyntax
        .endif
        .continue .if CHRA ptr [xax] == ','
        .continue .if $DoesStringMatchA?([xax], <public>)
        .continue .if $DoesStringMatchA?([xax], <protected>)
        .continue .if $DoesStringMatchA?([xax], <private>)
        .continue .if $DoesStringMatchA?([xax], <struct>)
        mov ecx, dBaseCount
        .if ecx >= MAX_BASES
          jmp @ErrorSyntax
        .endif
        mov pBases[xcx*sizeof(PTOKEN)], xax
        inc dBaseCount
      .endw
    .endif
  .endif

  .if CHRA ptr [xax] == '{'
    invoke GetBlockName, addr cWorkBuffer               ;xax -> Name
    .if xax == NULL                                     ;No block name
      mov bSkipName, FALSE
      mov xax, pTagName
    .else
      mov bSkipName, TRUE
      .if !$DoesTextMatchA?([xax], <DUMMYSTRUCTNAME>)   ;May have a number at the end
        .if !$DoesTextMatchA?([xax], <DUMMYUNIONNAME>)  ;May have a number at the end
          jmp @F
        .endif
      .endif
      mov xax, pTagName
    .endif
@@:
;    ;No name at all?
;    .if xax == NULL
;      lea xdi, cWorkBuffer
;      mov xax, pContainerType
;      .if $DoesStringMatchA?([xax], <struct>)
;        WriteFA xdi, "ANONIMOUS_STRUCT_¦UD", $ObjTmpl(Application).dStrucNameSuffix
;        inc $ObjTmpl(Application).dStrucNameSuffix
;      .else
;        WriteFA xdi, "ANONIMOUS_UNION_¦UD", $ObjTmpl(Application).dUnionNameSuffix
;        inc $ObjTmpl(Application).dUnionNameSuffix
;      .endif
;      lea xax, cWorkBuffer
;    .endif

    ;Start container definition ---------------------------------------------------------
    .if xax == NULL
      OCall xbx::IncFile.StmWriteF, $OfsCStrA("%hs"), pContainerType

    .else
      lea xdx, cName
      mov pName, $invoke(TranslateReservedWord, xax, xdx)
      ;The name can be located behind the block. Use a copy, since the token stream can be moved
      ;while the block is rendered (see ExpandBitFieldIfs).
      lea xcx, cName
      .if xax != xcx
        invoke StrCCopyA, addr cName, pName, lengthof(cName) - 1
        lea xax, cName
        mov pName, xax
      .endif
      .if dEmbedded == FALSE                              ;Embedded containers must be skipped
        invoke StrCCopyA, addr cTopContainer, pName, lengthof(cTopContainer) - 1
        IsStructure? pName
        .if eax == FALSE
          invoke StrLengthA, pName
          invoke InsertStrg, pNewStructs, pName, eax
        .endif
        invoke StrLengthA, pName                          ;Defined in this run
        invoke InsertStrg, pRunStructs, pName, eax
        invoke SymDefine, pName, SYM_TYPE                 ;Run symbol table
      .endif

      ;Hand-written replacement in .\Overrides\<Name>.inc?
      .if dEmbedded == FALSE
        invoke WriteOverride, pName
        .if eax != FALSE
          invoke SkipBraces, '{', '}'                   ;Skip the C definition
          mov pEndToken, xax
          test xax, xax
          jz @ErrorEoF
          OCall xbx::IncFile.GetNextTokenC              ;Token after '}'
          test xax, xax
          jz @ErrorEoF
          mov pEndToken, xax
          invoke EmitPendingAliases, pName
          mov bSkipName, FALSE                          ;pEndToken is the name or ';'
          jmp @SkipName
        .endif
      .endif

      ;MIDL generated COM interface vtable? => COM_INTERFACE_BEG ... COM_INTERFACE_END
      .if dEmbedded == FALSE
        invoke ComScanVtbl, pName
        .if eax != FALSE
          invoke ComWriteHeader, NULL
          inc [xbx].$Obj(IncFile).dIndentation
          OCall xbx::IncFile.StmWriteEoL
          invoke RenderBlock, pName, RBT_CONTAINER
          mov pEndToken, xax
          invoke IL_End                                 ;-f interface list
          dec [xbx].$Obj(IncFile).dIndentation
          mov [xbx].$Obj(IncFile).bComMode, COM_MODE_NONE
          mov [xbx].$Obj(IncFile).bInsideInterface, FALSE
          cmp pEndToken, NULL
          je @ErrorEoF
          OCall xbx::IncFile.GetNextTokenC              ;Consume '}'
          test xax, xax
          jz @ErrorEoF
          mov pEndToken, xax
          OCall xbx::IncFile.StmWrite, $OfsCStrA("COM_INTERFACE_END")
          OCall xbx::IncFile.StmWriteEoL
          jmp @SkipName
        .endif
      .endif

      ;MASM special syntax for embedded containers
      .if dEmbedded != FALSE
        OCall xbx::IncFile.StmWriteF, $OfsCStrA("%hs %hs"), pContainerType, pName
      .else
        OCall xbx::IncFile.StmWriteF, $OfsCStrA("%hs %hs"), pName, pContainerType
      .endif

      ;Get known structure alignment
      OCall pKnwAlignments::List.Search, pName
      .if eax != FALSE
        mov edx, ecx
        OCall pKnwAlignments::List.ItemAt, edx
        mov edx, [xax - sizeof(DWORD)]                    ;edx = length
        mov eax, [xax + xdx]                              ;eax = alignment
      .endif
      .if eax != 0
        OCall xbx::IncFile.StmWriteF, $OfsCStrA(" %u"), eax
      .elseif dEmbedded == FALSE && ($ObjTmpl(Application).Options.bAddAlign != FALSE || \
                                     [xbx].$Obj(IncFile).bPackSeen != FALSE)
        OCall xbx::IncFile.StmWrite, $OfsCStrA(" @Align")
      .endif
    .endif

    inc [xbx].$Obj(IncFile).dIndentation
    OCall xbx::IncFile.StmWriteEoL

    ;Entry: Next token after '{'
    ;Exit: Next Token after '}'
    invoke SL_Begin, pName, pContainerType, dEmbedded   ;-t structure list
    mov dIndex, 0
    .while TRUE
      mov ecx, dIndex
      .break .if ecx >= dBaseCount
      mov xdi, pBases[xcx*sizeof(PTOKEN)]
      OCall xbx::IncFile.StmWriteF, $OfsCStrA("%hs ", 3Ch, 3Eh), xdi
      OCall xbx::IncFile.StmWriteEoL
      invoke UseType, xdi, 0                            ;-r: unresolved types
      invoke SL_AddMember, $OfsCStrA("?"), xdi, NULL, 0 ;-t structure list
      inc dIndex
    .endw
    invoke RenderBlock, pName, RBT_CONTAINER
    mov pEndToken, xax
    invoke SL_End
    mov xax, pEndToken
    test xax, xax
    jz @ErrorEoF
    OCall xbx::IncFile.GetNextTokenC                    ;Consume '}'
    test xax, xax
    jz @ErrorEoF
    mov pEndToken, xax

    ;Terminate container definition -----------------------------------------------------
    dec [xbx].$Obj(IncFile).dIndentation
    .if dEmbedded != FALSE || pName == NULL
      OCall xbx::IncFile.StmWriteF, $OfsCStrA("ends")
    .else
      OCall xbx::IncFile.StmWriteF, $OfsCStrA("%hs ends"), pName
    .endif
    OCall xbx::IncFile.StmWriteEoL

    ;Create a typedef in case that the TageName and Name are different ------------------
    .if pTagName != NULL && pName != NULL
      invoke StrCompA, pTagName, pName
      .if eax != 0
        OCall xbx::IncFile.StmWriteF,$OfsCStrA("%hs typedef %hs"), pTagName, pName
        OCall xbx::IncFile.StmWriteEoL
        .if dEmbedded == FALSE
          invoke SL_Alias, pTagName, 0, pName           ;-t structure list
        .endif
      .endif
    .endif
    .if dEmbedded == FALSE && pName != NULL
      ;Aliases that were declared before the struct was defined
      invoke EmitPendingAliases, pName
      .if pTagName != NULL
        invoke StrCompA, pTagName, pName
        .if eax != 0
          invoke StrLengthA, pTagName
          invoke InsertStrg, pRunStructs, pTagName, eax
          invoke EmitPendingAliases, pTagName
        .endif
      .endif
    .endif

@SkipName:
    .if bSkipName != FALSE
      OCall xbx::IncFile.GetNextTokenC                  ;Skip container name
      test xax, xax
      jz @ErrorEoF
      mov pEndToken, xax
    .endif
  .else
    ; *
    mov pEndToken, xax
  .endif

  .if pEndToken != NULL
    ;"typedef struct X Y, *PY;" with X not (yet) defined in this run? => defer "Y typedef X"
    mov [xbx].$Obj(IncFile).bForwardContainer, FALSE
    .if dEmbedded == FALSE && pTagName != NULL
      mov xax, pEndToken
      .if CHRA ptr [xax] != '{'
        OCall pRunStructs::List.Search, pTagName
        .if eax == FALSE
          mov [xbx].$Obj(IncFile).bForwardContainer, TRUE
        .endif
      .endif
    .endif
    invoke RenderFurtherTypes, pName, pTagName, pEndToken
    mov [xbx].$Obj(IncFile).bForwardContainer, FALSE
    test xax, xax
    jz @ErrorEoF
    mov pEndToken, xax
  .endif

  ;Exit ---------------------------------------------------------------------------------
@Exit:
  mov xax, pEndToken
  ret

@ErrorSyntax:
  OCall xbx::IncFile.ShowError, $OfsCStr("RenderContainer")
  OCall xbx::IncFile.StmWriteError
  invoke GotoNextToken, addr szSemiColon
  ret

@ErrorEoF:
  inc [xbx].$Obj(IncFile).dErrorCount
  xor eax, eax
  ret
RenderContainer endp