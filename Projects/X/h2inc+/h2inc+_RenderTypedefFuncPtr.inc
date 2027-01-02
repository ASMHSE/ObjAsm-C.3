; ==================================================================================================
; Title:      h2inc+_RenderTypedefFuncPtr.inc
; Author:     G. Friedrich
; Version:    See h2inc+.asm
; Purpose:    ObjAsm h2inc+ translation procedures.
; ==================================================================================================


.code

; --------------------------------------------------------------------------------------------------
; Procedure:  RenderTypedefFuncPtr
; Purpose:    Translate a typedef function pointer.
; Arguments:  Arg1: -> Parent. Prefix of the type names, can be NULL.
;             Arg2: TRUE if it is a member of a struct or union. The member itself is written too:
;                     TYPE_<Parent>_<Name> typedef proto ...
;                     P<Parent>_<Name> typedef ptr TYPE_<Parent>_<Name>
;                     <Name> P<Parent>_<Name> ?
; Return:     xax -> Last Token, usually ';' or NULL if failed.
;             xdx -> Name.
; Syntax:     typedef function pointer
;             typedef <annotations><qualifiers><returntype> ( <qualifiers> * <name> )(<parameters>)
; Notes:      The first '(' has been read already!
;             This procedure has to be reentrant, since a function parameter may have "function ptr"
;             types. That means, that we have to write to an intermediate buffer (szPrototype) until
;             we returned from the last recursive call.

RenderTypedefFuncPtr proc uses xdi pParent:PSTRINGA, bMember:DWORD
  local pToken:PTOKEN, pName:PSTRINGA, pType:PSTRINGA, dTypeCSpec:DWORD
  local dQualifier:DWORD, dPtrCount:DWORD, bFirstParam:DWORD
  local cPrototype[1024*3]:CHRA, cType[512]:CHRA, cTransBuffer[128]:CHRA, dInside:DWORD
  local pInnerName:PSTRINGA, bComMethod:DWORD, pArgName:PSTRINGA, pDupList:POINTER
  local cUniqueParent[MAX_NAME_CHARS + 16]:CHRA

  OCall $ObjTmpl(Application)::Application.ShowInfo, VERBOSITY_DEAFENING, $OfsCStr("RenderTypedefFuncPtr")
  mov dPtrCount, 0
  mov dQualifier, 0
  mov cPrototype, 0
  mov pName, NULL
  mov pDupList, NULL

  ;Get Qualifiers & Name ----------------------------------------------------------------
  .while TRUE
    OCall xbx::IncFile.GetNextTokenC
    test xax, xax
    jz @ErrorEoF
    invoke SkipAnnotations, xax
    test xax, xax
    jz @ErrorEoF
    mov pToken, xax

    cmp CHRA ptr [xax], ';'                             ;Statement terminator
    jz @ErrorSyntax

    cmp CHRA ptr [xax], '}'                             ;block terminator
    jz @Exit

    .break .if CHRA ptr [xax] == ')'
    .if CHRA ptr [xax] == '*'
      inc dPtrCount
    .elseif CHRA ptr [xax] == '['                       ;Array of function pointers: (*Name[4])
      .while TRUE
        OCall xbx::IncFile.GetNextTokenC
        test xax, xax
        jz @ErrorEoF
        .break .if CHRA ptr [xax] == ']'
        mov pToken, xax
        .if pDupList == NULL
          mov pDupList, $Create@Stacklist()
        .endif
        Add@Stacklist pDupList, pToken, xdx
      .endw
      .if pDupList != NULL
        OCall xbx::IncFile.PeekNextTokenC
        .if xax != NULL && CHRA ptr [xax] == '['        ;Multidimensional
          mov xax, $OfsCStrA("*")
          Add@Stacklist pDupList, xax, xdx
        .endif
      .endif
    .else
      invoke GetProtoQualifier, xax
      .if xax != NULL
        mov edx, [xax - sizeof(DWORD)]
        mov eax, [xax + xdx]
        or dQualifier, eax
      .else
        m2m pName, pToken, xax                          ;Ignore any qualifiers
      .endif
    .endif
  .endw

  ;Member of a struct or union: embedded containers have often the same name (e.g. "u"), but the
  ;type names must be unique
  .if bMember != FALSE && pName != NULL && [xbx].$Obj(IncFile).bInsideInterface == FALSE
    invoke wsprintfA, addr cType, $OfsCStrA("P%hs_%hs"), pParent, pName
    OCall pRunTypes::List.Search, addr cType
    .if eax != FALSE
      invoke wsprintfA, addr cUniqueParent, $OfsCStrA("%hs%u"), pParent, \
                        $ObjTmpl(Application).dRecordNameSuffix
      inc $ObjTmpl(Application).dRecordNameSuffix
      lea xax, cUniqueParent
      mov pParent, xax
      invoke wsprintfA, addr cType, $OfsCStrA("P%hs_%hs"), pParent, pName
    .endif
    invoke StrLengthA, addr cType
    invoke InsertStrg, pRunTypes, addr cType, eax
  .endif

  ;Parse function header ----------------------------------------------------------------
  OCall xbx::IncFile.GetNextTokenC
  test xax, xax
  jz @ErrorEoF
  invoke SkipAnnotations, xax
  test xax, xax
  jz @ErrorEoF
  cmp CHRA ptr [xax], '('
  jnz @ErrorSyntax

  lea xdi, cPrototype                                   ;xdi -> Buffer
  xor eax, eax
  mov bComMethod, FALSE
  .if pName != NULL
    .if [xbx].$Obj(IncFile).bComMode != COM_MODE_NONE && [xbx].$Obj(IncFile).bInsideInterface != FALSE
      ;COM interface method => COM_MTD_STD Name, Args (without This)
      lea xax, [xbx].$Obj(IncFile).cComDecl
      .if CHRA ptr [xax] != 0
        lea xdx, [xbx].$Obj(IncFile).cComIfc
        invoke StrCompA, xax, xdx
        mov [xbx].$Obj(IncFile).cComDecl, 0
        .if eax != 0                                    ;Inherited method => skip it
          .repeat
            OCall xbx::IncFile.GetNextTokenC
            test xax, xax
            jz @ErrorEoF
          .until CHRA ptr [xax] == ';'
          mov pToken, xax
          jmp @Exit
        .endif
      .endif
      mov bComMethod, TRUE
      invoke TranslateMethodName, pName, addr cTransBuffer
      mov pInnerName, xax
      .ifBitSet dQualifier, PTQ_CDECL
        invoke wsprintfA, xdi, $OfsCStrA("COM_MTD_CDECL %hs"), pInnerName
      .else
        invoke wsprintfA, xdi, $OfsCStrA("COM_MTD_STD %hs"), pInnerName
      .endif
      add xdi, xax                                      ;Move pointer to the end now, because
      invoke IL_MethodBegin, pInnerName                 ;  IL_MethodBegin (-f interface list)
      xor eax, eax                                      ;  destroys xax. Nothing more to add below
    .elseif ([xbx].$Obj(IncFile).bInsideInterface != FALSE);&& (dQualifier & PTQ_STDCALL || dQualifier & PTQ_FASTCALL)
      invoke TranslateReservedWord, pName, addr cTransBuffer
      invoke wsprintfA, xdi, $OfsCStrA("STD_METHOD %hs, "), xax ;Use asm adhoc macro
    .else
      invoke GetCallConvString, dQualifier
      .if pParent != NULL
        invoke wsprintfA, xdi, $OfsCStrA("TYPE_%hs_%hs typedef proto %hs "), pParent, pName, xax
      .else
        invoke wsprintfA, xdi, $OfsCStrA("TYPE_%hs typedef proto %hs "), pName, xax
      .endif
    .endif
    add xdi, xax                                        ;Move pointer to the end
  .endif

  ;Parse function parameters ------------------------------------------------------------
  mov dPtrCount, 0
  mov pType, NULL
  mov bFirstParam, TRUE
  mov pArgName, NULL
  .while TRUE
    OCall xbx::IncFile.GetNextTokenC
@ProcessToken:
    test xax, xax
    jz @ErrorEoF
    invoke SkipAnnotations, xax
    test xax, xax
    jz @ErrorEoF
    .break .if CHRA ptr [xax] == ';'                    ;Statement terminator

    .if CHRA ptr [xax] == '*'
      inc dPtrCount
      .continue
    .endif

    .if CHRA ptr [xax] == '.'                           ;"..." => variable arguments
      c2m pType, $OfsCStrA("vararg"), xax
      .continue
    .endif

    .continue .if $DoesStringMatchA?([xax], <struct>)   ;Ignore 'struct'
    .continue .if $DoesStringMatchA?([xax], <union>)    ;Ignore 'union'
    .continue .if $DoesStringMatchA?([xax], <enum>)     ;Ignore 'enum'

    .if CHRA ptr [xax] == '['
      inc dPtrCount
      .repeat
        OCall xbx::IncFile.GetNextTokenC
      .until xax == NULL || CHRA ptr [xax] == ']' || CHRA ptr [xax] == ';'
      .continue
    .endif

    .if CHRA ptr [xax] == '('
      ;Function ptr as function parameter?
      invoke IsFunctionPtr?, xax
      .if eax != FALSE
        movzx eax, [xbx].$Obj(IncFile).bInsideInterface ;If we are inside an interface declaration
        mov dInside, eax                                ;  then we want to declare a typedef
        mov [xbx].$Obj(IncFile).bInsideInterface, FALSE
        invoke RenderTypedefFuncPtr, pName, FALSE       ;Possible recursion here!!!
        test xax, xax
        jz @ErrorEoF
        mov pToken, xax
        mov pInnerName, xdx                             ;xdx -> Name of the parameter
        mov eax, dInside
        mov [xbx].$Obj(IncFile).bInsideInterface, al
        ;Use the pointer type declared by the recursive call ("P<Parent>_<Name>" or "<Name>")
        .if pInnerName == NULL
          c2m pType, $OfsCStrA("POINTER"), xax
        .else
          .if pName != NULL
            invoke wsprintfA, addr cType, $OfsCStrA("P%hs_%hs"), pName, pInnerName
          .else
            invoke TranslateReservedWord, pInnerName, addr cTransBuffer
            invoke StrCCopyA, addr cType, xax, lengthof(cType) - 1
          .endif
          lea xax, cType
          mov pType, xax
        .endif
        mov xax, pToken
        .break .if CHRA ptr [xax] == ';'
      .endif
    .endif

    invoke TranslateTypeQualifier, xax
    .continue .if CHRA ptr [xax] == 0

    ;pToken may be a basic C type -------------------------------------------------------
    mov pToken, xax
    .if pType == NULL
      BasicTypeCScan
      mov pToken, xax
      .if dTypeCSpec != 0
        invoke ConvBasicTypeC, dTypeCSpec
        .if xax == NULL
          lea xax, szUnkType
          mov pType, xax
        .else
          mov pType, xax
        .endif
        mov xax, pToken
        test xax, xax
        jmp @ProcessToken
      .else
        mov pType, xax
      .endif
    .endif

    mov xax, pToken                                     ;Needed
    .if CHRA ptr [xax] == ',' || CHRA ptr [xax] == ')'
      .if bFirstParam != FALSE
        mov xcx, pType
        .break .if CHRA ptr [xcx] == 0 && dPtrCount == 0
        .break .if CHRA ptr [xcx] == ')'                ;We have no argument => name()
        .if dPtrCount == 0
          DoesStringMatchA? [xcx], <VOID>               ;name(VOID) has no argument too
          .break .if ZERO?
        .endif
        mov bFirstParam, FALSE
        .if bComMethod != FALSE                         ;COM: skip the "This" argument
          mov xax, pToken
          .break .if CHRA ptr [xax] == ')'
          mov pType, NULL
          mov pArgName, NULL
          mov dPtrCount, 0
          .continue
        .endif
        FillStringA [xdi], <:>
        add xdi, ??StrLen
      .else
        .if bComMethod != FALSE                         ;COM_MTD_STD: no colon needed
          FillStringA [xdi], <, >
          add xdi, ??StrLen                             ;??StrLen is set at assembly time
        .else
          FillStringA [xdi], <, :>
          add xdi, ??StrLen
        .endif
      .endif

      .if bComMethod != FALSE
        invoke IL_Arg, pArgName, dPtrCount, pType       ;-f interface list
      .endif

      invoke UseType, pType, dPtrCount                  ;-r: unresolved types
      mov xax, pType
      .if xax != NULL && $ObjTmpl(Application).Options.bUntypedParams != FALSE  ;-p switch
        mov pType, $invoke(TranslateType, xax)
      .endif
      .while dPtrCount != 0
        FillStringA [xdi], <ptr >
        add xdi, ??StrLen
        dec dPtrCount
      .endw

      mov xax, pType
      .if xax != NULL && CHRA ptr [xax] != 0
        invoke TranslateReservedWord, pType, addr cTransBuffer
        mov xcx, pType
        .if $DoesStringMatchA?([xcx], <vararg>)         ;Reserved, but not a name here
          mov xax, xcx
        .endif
        mov xdi, $invoke(StrECopyA, xdi, xax)
      .else
        mov CHRA ptr [xdi], 0
      .endif

      mov xax, pToken
      .break .if CHRA ptr [xax] == ')'                  ;Exit here with ')'

      .if CHRA ptr [xdi - 1] == SPC
        dec xdi
        mov CHRA ptr [xdi], 0
      .endif

      mov pType, NULL
      mov pArgName, NULL
      mov dPtrCount, 0
      .continue
    .endif

    .if pType == NULL && dPtrCount == 0                 ;After an '*' can't come a type
      mov pType, xax
    .elseif xax != pType                                ;Not the type token itself
      mov pArgName, xax                                 ;Argument name (last name token)
    .endif

  .endw
  .if bComMethod != FALSE
    invoke IL_MethodEnd                                 ;-f interface list
  .endif

  ;Consume the rest up to ';', ',' or ')'
  .while TRUE
    OCall xbx::IncFile.GetNextTokenC
    test xax, xax
    jz @ErrorEoF
    .break .if CHRA ptr [xax] == ';' || CHRA ptr [xax] == ',' || CHRA ptr [xax] == ')'
  .endw
  mov pToken, xax

  .if pName != NULL
    .if [xbx].$Obj(IncFile).bInsideInterface == FALSE
      .if pParent != NULL
        invoke wsprintfA, addr cType, $OfsCStrA("P%hs_%hs"), pParent, pName
        invoke DefType, addr cType
      .else
        invoke DefType, pName
      .endif
    .endif
    OCall xbx::IncFile.StmWrite, addr cPrototype
    OCall xbx::IncFile.StmDeleteLastSpace
    OCall xbx::IncFile.StmWriteEoL

    .if [xbx].$Obj(IncFile).bInsideInterface == FALSE
      .if pParent != NULL
        OCall xbx::IncFile.StmWriteF, $OfsCStrA("P%hs_%hs"), pParent, pName
      .else
        invoke TranslateReservedWord, pName, addr cTransBuffer
        OCall xbx::IncFile.StmWriteF, $OfsCStrA("%hs"), xax
      .endif
      OCall xbx::IncFile.StmWrite, $OfsCStrA(" typedef ptr TYPE_")    ;Must match the
      .if pParent != NULL                                             ;  typedef proto above
        OCall xbx::IncFile.StmWriteF, $OfsCStrA("%hs_%hs"), pParent, pName
      .else
        OCall xbx::IncFile.StmWriteF, $OfsCStrA("%hs"), pName
      .endif
      OCall xbx::IncFile.StmWriteEoL

      .if bMember != FALSE && pParent != NULL           ;The member itself
        invoke TranslateReservedWord, pName, addr cTransBuffer
        OCall xbx::IncFile.StmWriteF, $OfsCStrA("%hs "), xax
        OCall xbx::IncFile.StmWriteF, $OfsCStrA("P%hs_%hs "), pParent, pName
        .if pDupList != NULL
          invoke WriteStackList, pDupList
          OCall xbx::IncFile.StmWrite, $OfsCStrA($Esc(" dup \{?)"))
        .else
          OCall xbx::IncFile.StmWriteChar, "?"
        .endif
      .endif
      OCall xbx::IncFile.StmWriteEoL
    .endif
  .endif

  ;Exit ---------------------------------------------------------------------------------
@Exit:
  Destroy@Stacklist pDupList
  mov xdx, pName
  mov xax, pToken
  ret

@ErrorSyntax:
  Destroy@Stacklist pDupList
  OCall xbx::IncFile.ShowError, $OfsCStr("RenderTypedefFuncPtr")
  OCall xbx::IncFile.StmWriteError
  invoke GotoNextToken, addr szSemiColon
  mov xdx, pName
  ret

@ErrorEoF:
  inc [xbx].$Obj(IncFile).dErrorCount
  OCall xbx::IncFile.StmWriteError
  xor edx, edx
  xor eax, eax
  ret
RenderTypedefFuncPtr endp
