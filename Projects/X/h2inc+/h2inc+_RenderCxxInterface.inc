; ==================================================================================================
; Title:      h2inc+_RenderCxxInterface.inc
; Author:     G. Friedrich
; Version:    See h2inc+.asm
; Purpose:    ObjAsm h2inc+ translation of C++ interface classes.
; Notes:      class __declspec(uuid("...")) IFoo : public IUnknown
;             {
;             public:
;               virtual HRESULT STDMETHODCALLTYPE MtdA(DWORD dArg) = 0;   => COM_MTD_STD
;               virtual HRESULT MtdB(DWORD dArg) = 0;                     => COM_MTD_THIS
;               virtual HRESULT __cdecl MtdC(PCSTR pFormat, ...) = 0;     => COM_MTD_CDECL
;               STDMETHOD(MtdD)(DWORD dArg) PURE;                         => COM_MTD_STD
;             };
;             - A class or struct is an interface if it has no data members and if all its virtual
;               methods are pure. Other classes are not translated.
;             - Not translated (with a warning): classes with overloaded methods, since the C++
;               compiler reorders them in the vtable, with a virtual destructor or with an unknown
;               ancestor.
;             - QueryInterface, AddRef and Release are skipped if there is an ancestor.
;             - A method that returns a structure by value gets a pointer to it as 1st argument.
; ==================================================================================================


MAX_CXX_METHODS     equ 512                             ;Max. number of methods of an interface

.data?
CXX_pNames    POINTER   MAX_CXX_METHODS dup (?)         ;Method names of the scanned class

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  CxxMethodMacro
; Purpose:    Check if a token is one of the method declaration macros STDMETHOD, etc.
; Arguments:  Arg1: -> Token.
; Return:     eax = PTQ_STDCALL or PTQ_CDECL (STDMETHODV, STDMETHODV_), otherwise 0.

CxxMethodMacro proc pToken:PTOKEN
  mov xcx, pToken
  .if $DoesStringMatchA?([xcx], <STDMETHOD>)
    mov eax, PTQ_STDCALL
    ret
  .endif
  .if $DoesStringMatchA?([xcx], <STDMETHOD_>)
    mov eax, PTQ_STDCALL
    ret
  .endif
  .if $DoesStringMatchA?([xcx], <STDMETHODV>)
    mov eax, PTQ_CDECL
    ret
  .endif
  .if $DoesStringMatchA?([xcx], <STDMETHODV_>)
    mov eax, PTQ_CDECL
    ret
  .endif
  xor eax, eax
  ret
CxxMethodMacro endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CxxIsDeclspec?
; Purpose:    Check if a token is __declspec or DECLSPEC_UUID. Both have an argument in parenthesis.
; Arguments:  Arg1: -> Token.
; Return:     eax = TRUE if found, otherwise FALSE.

CxxIsDeclspec? proc pToken:PTOKEN
  mov xcx, pToken
  .if $DoesStringMatchA?([xcx], <__declspec>)
    mov eax, TRUE
    ret
  .endif
  .if $DoesStringMatchA?([xcx], <DECLSPEC_UUID>)
    mov eax, TRUE
    ret
  .endif
  xor eax, eax
  ret
CxxIsDeclspec? endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CxxIsUnknownMethod?
; Purpose:    Check if a name is a method of IUnknown.
; Arguments:  Arg1: -> Name.
; Return:     eax = TRUE if found, otherwise FALSE.

CxxIsUnknownMethod? proc pName:PSTRINGA
  mov xcx, pName
  .if $DoesStringMatchA?([xcx], <QueryInterface>)
    mov eax, TRUE
    ret
  .endif
  .if $DoesStringMatchA?([xcx], <AddRef>)
    mov eax, TRUE
    ret
  .endif
  .if $DoesStringMatchA?([xcx], <Release>)
    mov eax, TRUE
    ret
  .endif
  xor eax, eax
  ret
CxxIsUnknownMethod? endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CxxIsVariadic?
; Purpose:    Check if a parameter list contains "...".
; Arguments:  Arg1: -> '(' token.
; Return:     eax = TRUE if found, otherwise FALSE.

CxxIsVariadic? proc uses xdi pToken:PTOKEN
  mov edi, 1                                            ;edi = parenthesis level
  .while edi != 0
    invoke ComNextToken, pToken
    .break .if xax == NULL
    mov pToken, xax
    .if CHRA ptr [xax] == '('
      inc edi
    .elseif CHRA ptr [xax] == ')'
      dec edi
    .elseif CHRA ptr [xax] == '.'
      mov eax, TRUE
      ret
    .endif
  .endw
  xor eax, eax
  ret
CxxIsVariadic? endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CxxRenderParams
; Purpose:    Write the parameters of a method as ", Type, ptr Type, ...".
; Arguments:  xbx -> IncFile. The input stream is positioned after '('.
; Return:     xax -> ')' or NULL if failed.

CxxRenderParams proc uses xsi
  local pToken:PTOKEN, pType:PSTRINGA, pName:PSTRINGA, dPtrCount:DWORD, dTypeCSpec:DWORD
  local cTransBuffer[128]:CHRA

  mov pType, NULL
  mov pName, NULL
  mov dPtrCount, 0
  .while TRUE
    OCall xbx::IncFile.GetNextTokenC
@ProcessToken:
    test xax, xax
    jz @ErrorEoF
    invoke SkipAnnotations, xax
    test xax, xax
    jz @ErrorEoF
    mov pToken, xax
    mov xsi, xax
    mov cl, [xsi]

    ;End of a parameter -----------------------------------------------------------------
    .if cl == ',' || cl == ')'
      .if pType == NULL && dPtrCount != 0
        lea xax, szEmpty                                ;Make sure it is a valid PSTRINGA
        mov pType, xax
      .endif
      .if pType != NULL
        mov xsi, pType
        .if dPtrCount == 0                              ;No parameters: xxx(void)
          cmp CHRA ptr [xsi], 0
          je @NextParam
          .if $DoesStringMatchA?([xsi], <void>)
            jmp @NextParam
          .endif
          .if $DoesStringMatchA?([xsi], <VOID>)
            jmp @NextParam
          .endif
        .endif
        invoke IL_Arg, pName, dPtrCount, pType          ;-f interface list
        OCall xbx::IncFile.StmWrite, $OfsCStrA(", ")    ;COM_MTD_xxx: no colon needed
        WritePtr                                        ;On exit, dPtrCount = 0
        .if CHRA ptr [xsi] != 0
          .if $ObjTmpl(Application).Options.bUntypedParams
            invoke TranslateType, xsi
            mov xsi, xax
          .endif
          invoke TranslateReservedWord, xsi, addr cTransBuffer
          .if $DoesStringMatchA?([xsi], <vararg>)       ;Reserved, but not a name here
            mov xax, xsi
          .endif
          OCall xbx::IncFile.StmWrite, xax
        .else
          OCall xbx::IncFile.StmDeleteLastSpace         ;"ptr " => "ptr"
        .endif
      .endif
@NextParam:
      mov pType, NULL
      mov pName, NULL
      mov dPtrCount, 0
      mov xax, pToken
      .break .if CHRA ptr [xax] == ')'
      .continue
    .endif

    ;Pointers, references and arrays ----------------------------------------------------
    .if cl == '*' || cl == '&'
      inc dPtrCount
      .continue
    .endif
    .if cl == '['
      inc dPtrCount
      invoke SkipBraces, '[', ']'
      test xax, xax
      jz @ErrorEoF
      .continue
    .endif

    ;Function pointer -------------------------------------------------------------------
    .if cl == '('
      invoke IsFunctionPtr?, xsi
      mov esi, eax
      invoke SkipBraces, '(', ')'
      test xax, xax
      jz @ErrorEoF
      .if esi != FALSE
        OCall xbx::IncFile.GetNextTokenC                ;'(' of the parameter list
        test xax, xax
        jz @ErrorEoF
        invoke SkipBraces, '(', ')'
        test xax, xax
        jz @ErrorEoF
        mov dPtrCount, 0
        c2m pType, $OfsCStrA("POINTER"), xax
      .endif
      .continue
    .endif

    ;Default value: skip it -------------------------------------------------------------
    .if cl == '='
      .while TRUE
        OCall xbx::IncFile.GetNextTokenC
        test xax, xax
        jz @ErrorEoF
        .break .if CHRA ptr [xax] == ',' || CHRA ptr [xax] == ')'
        .if CHRA ptr [xax] == '('
          invoke SkipBraces, '(', ')'
          test xax, xax
          jz @ErrorEoF
        .endif
      .endw
      jmp @ProcessToken
    .endif

    ;Variable arguments -----------------------------------------------------------------
    .if cl == '.'
      c2m pType, $OfsCStrA("vararg"), xax
      .continue
    .endif

    ;Type and name ----------------------------------------------------------------------
    invoke TranslateTypeQualifier, xsi
    .continue .if CHRA ptr [xax] == 0
    .continue .if $DoesStringMatchA?([xax], <struct>)
    .continue .if $DoesStringMatchA?([xax], <union>)
    .continue .if $DoesStringMatchA?([xax], <enum>)
    .continue .if $DoesStringMatchA?([xax], <class>)
    mov pToken, xax

    .if pType == NULL
      BasicTypeCScan                                    ;Sets dTypeCSpec
      mov pToken, xax
      .if dTypeCSpec != 0
        invoke ConvBasicTypeC, dTypeCSpec
        .if xax == NULL                                 ;If conversion failed
          lea xax, szUnkType
        .endif
        mov pType, xax
        mov xax, pToken
        jmp @ProcessToken                               ;Process the last gathered token
      .endif
      mov xax, pToken
      mov pType, xax
    .elseif pName == NULL
      mov xax, pToken
      mov pName, xax
    .endif
  .endw
  ret

@ErrorEoF:
  xor eax, eax
  ret
CxxRenderParams endp

; --------------------------------------------------------------------------------------------------
; Procedure:  RenderCxxInterface
; Purpose:    Translate a C++ interface class.
; Arguments:  xbx -> IncFile. The input stream is positioned after "class" or "struct".
; Return:     eax = TRUE if translated. The input stream is positioned after '}'.
;             eax = FALSE if it is not an interface (input stream unchanged).

RenderCxxInterface proc uses xdi xsi
  local InpStat:INP_STAT, bEOF:DWORD, bIsIfc:DWORD, bWarn:DWORD, bBase:DWORD
  local pName:PSTRINGA, pAnc:PSTRINGA, pIID:PSTRINGA, dCount:DWORD, dAncCount:DWORD
  local pMtd:PSTRINGA, pRet:PSTRINGA, dRetPtr:DWORD, dQualifier:DWORD
  local bVirtual:DWORD, bParams:DWORD, bPure:DWORD, bDtor:DWORD
  local cIID[64]:CHRA, cTransBuffer[128]:CHRA

  ;Scan the declaration without writing anything ----------------------------------------
  OCall xbx::IncFile.InputStatusSave, addr InpStat
  movzx eax, [xbx].$Obj(IncFile).bEOF
  mov bEOF, eax
  inc [xbx].$Obj(IncFile).bSkipLinePP
  mov bIsIfc, FALSE
  mov bWarn, FALSE
  mov bBase, FALSE
  mov pName, NULL
  mov pAnc, NULL
  mov pIID, NULL
  mov dCount, 0
  mov dAncCount, 0

  ;Header: <declspec> Name <: public Ancestor> {
  .while TRUE
    OCall xbx::IncFile.GetNextTokenC
    test xax, xax
    jz @ScanDone
    invoke SkipAnnotations, xax
    test xax, xax
    jz @ScanDone
    mov xsi, xax
    .break .if CHRA ptr [xsi] == '{'
    .if CHRA ptr [xsi] == ':'
      cmp CHRA ptr [xsi + 1], 0                         ;"::"
      jne @ScanDone
      mov bBase, TRUE
      .continue
    .endif

    invoke CxxIsDeclspec?, xsi
    .if eax != FALSE
      OCall xbx::IncFile.GetNextTokenC
      test xax, xax
      jz @ScanDone
      cmp CHRA ptr [xax], '('
      jne @ScanDone
      mov edi, 1                                        ;edi = parenthesis level
      .while edi != 0
        OCall xbx::IncFile.GetNextTokenC
        test xax, xax
        jz @ScanDone
        .if CHRA ptr [xax] == '('
          inc edi
        .elseif CHRA ptr [xax] == ')'
          dec edi
        .elseif CHRA ptr [xax] == '"'
          mov pIID, xax
        .endif
      .endw
      .continue
    .endif

    IsValidName? xsi
    test eax, eax
    jz @ScanDone
    .continue .if $DoesStringMatchA?([xsi], <final>)
    .if bBase == FALSE
      mov pName, xsi
    .else
      .if $DoesStringMatchA?([xsi], <virtual>)
        jmp @ScanDone
      .endif
      IsPublicPrivateProtected? xsi
      .continue .if eax != FALSE
      cmp pAnc, NULL                                    ;Only one ancestor is possible
      jne @ScanDone
      mov pAnc, xsi
    .endif
  .endw
  cmp pName, NULL
  je @ScanDone

  ;Members
  .while TRUE
    OCall xbx::IncFile.GetNextTokenC
    test xax, xax
    jz @ScanDone
    mov xsi, xax
    .if CHRA ptr [xsi] == '}'
      mov bIsIfc, TRUE
      .break
    .endif
    .continue .if CHRA ptr [xsi] == ';'
    IsPublicPrivateProtected? xsi
    .if eax != FALSE
      OCall xbx::IncFile.GetNextTokenC                  ;':'
      test xax, xax
      jz @ScanDone
      cmp CHRA ptr [xax], ':'
      jne @ScanDone
      .continue
    .endif

    mov pMtd, NULL
    mov bVirtual, FALSE
    mov bParams, FALSE
    mov bPure, FALSE
    mov bDtor, FALSE
    .while TRUE                                         ;Scan one member
      .if $DoesStringMatchA?([xsi], <PURE>)             ;It is also in the annotation list
        mov bPure, TRUE
        jmp @NextToken
      .endif
      invoke SkipAnnotations, xsi
      test xax, xax
      jz @ScanDone
      mov xsi, xax
      mov cl, [xsi]
      .break .if cl == ';'
      cmp cl, '}'
      je @ScanDone
      .if cl == '('
        cmp pMtd, NULL
        je @ScanDone
        invoke SkipBraces, '(', ')'
        test xax, xax
        jz @ScanDone
        mov bParams, TRUE
      .elseif cl == '{'
        cmp bParams, FALSE                              ;Nested type
        je @ScanDone
        invoke SkipBraces, '{', '}'                     ;Method body
        test xax, xax
        jz @ScanDone
        .break
      .elseif cl == '='
        cmp bParams, FALSE
        je @ScanDone
        OCall xbx::IncFile.GetNextTokenC
        test xax, xax
        jz @ScanDone
        .if CHRA ptr [xax] == '0'
          mov bPure, TRUE
        .endif
      .elseif cl == '~'
        mov bDtor, TRUE
        mov pMtd, xsi
      .else
        .if $DoesStringMatchA?([xsi], <virtual>)
          mov bVirtual, TRUE
          jmp @NextToken
        .endif
        invoke CxxIsDeclspec?, xsi
        .if eax != FALSE
          OCall xbx::IncFile.GetNextTokenC              ;'('
          test xax, xax
          jz @ScanDone
          invoke SkipBraces, '(', ')'
          test xax, xax
          jz @ScanDone
          jmp @NextToken
        .endif
        .if bParams == FALSE
          invoke CxxMethodMacro, xsi
          .if eax != 0                                  ;STDMETHOD(Name) or STDMETHOD_(Type, Name)
            mov bVirtual, TRUE
            OCall xbx::IncFile.GetNextTokenC
            test xax, xax
            jz @ScanDone
            cmp CHRA ptr [xax], '('
            jne @ScanDone
            .while TRUE
              OCall xbx::IncFile.GetNextTokenC
              test xax, xax
              jz @ScanDone
              .break .if CHRA ptr [xax] == ')'
              mov pMtd, xax                             ;The last token is the name
            .endw
          .else
            mov pMtd, xsi                               ;The last token before '(' is the name
          .endif
        .endif
      .endif
@NextToken:
      OCall xbx::IncFile.GetNextTokenC
      test xax, xax
      jz @ScanDone
      mov xsi, xax
    .endw

    .if bVirtual == FALSE
      cmp bParams, FALSE                                ;Data member => not an interface
      je @ScanDone
      .continue                                         ;Other methods are not in the vtable
    .endif
    .if bParams == FALSE || bPure == FALSE
      jmp @ScanDone
    .endif
    .if bDtor != FALSE
      mov bWarn, TRUE
      jmp @ScanDone
    .endif
    .if pAnc != NULL
      invoke CxxIsUnknownMethod?, pMtd
      .continue .if eax != FALSE
    .endif

    ;Overloaded?
    lea xsi, CXX_pNames
    xor edi, edi
    .while edi < dCount
      invoke StrCompA, POINTER ptr [xsi], pMtd
      .if eax == 0
        mov bWarn, TRUE
        jmp @ScanDone
      .endif
      add xsi, sizeof(POINTER)
      inc edi
    .endw
    cmp edi, MAX_CXX_METHODS
    jae @ScanDone
    mov xax, pMtd
    mov POINTER ptr [xsi], xax
    inc dCount
  .endw

@ScanDone:
  dec [xbx].$Obj(IncFile).bSkipLinePP
  OCall xbx::IncFile.InputStatusLoad, addr InpStat
  mov eax, bEOF
  mov [xbx].$Obj(IncFile).bEOF, al

  .if bIsIfc != FALSE
    .if pAnc != NULL
      invoke ComGetMethodCount, pAnc
      mov dAncCount, eax
      .if eax == -1                                     ;The vtable slots would be wrong
        mov bIsIfc, FALSE
        .if dCount != 0
          mov bWarn, TRUE
        .endif
      .endif
    .elseif dCount == 0
      mov bIsIfc, FALSE                                 ;No virtual methods => normal struct
    .endif
  .endif
  .if bIsIfc == FALSE
    .if bWarn != FALSE
      OCall xbx::IncFile.ShowWarning, WARNING_MAYOR, \
            $OfsCStr("C++ interface '%hs' skipped: overloaded methods, virtual destructor or unknown ancestor"), \
            pName
    .endif
    xor eax, eax
    ret
  .endif

  ;Write the interface ------------------------------------------------------------------
  .repeat
    OCall xbx::IncFile.GetNextTokenC                    ;Skip the header
    test xax, xax
    jz @ErrorEoF
  .until CHRA ptr [xax] == '{'

  mov cIID, 0
  mov xsi, pIID
  .if xsi != NULL
    inc xsi                                             ;Skip leading quote
    invoke StrCCopyA, addr cIID, xsi, lengthof(cIID) - 1
    invoke StrLengthA, addr cIID
    .if eax != 0 && cIID[xax - 1] == '"'
      mov cIID[xax - 1], 0                              ;Remove trailing quote
    .endif
  .endif
  lea xdi, [xbx].$Obj(IncFile).cComIfc
  invoke StrCCopyA, xdi, pName, MAX_NAME_CHARS - 1
  lea xdi, [xbx].$Obj(IncFile).cComAnc
  mov CHRA ptr [xdi], 0
  .if pAnc != NULL
    invoke StrCCopyA, xdi, pAnc, MAX_NAME_CHARS - 1
  .endif
  invoke ComWriteHeader, addr cIID
  OCall xbx::IncFile.StmWriteEoL
  inc [xbx].$Obj(IncFile).dIndentation

  .while TRUE
    OCall xbx::IncFile.GetNextTokenC
    test xax, xax
    jz @ErrorEoF
    mov xsi, xax
    .break .if CHRA ptr [xsi] == '}'
    .continue .if CHRA ptr [xsi] == ';'
    IsPublicPrivateProtected? xsi
    .if eax != FALSE
      OCall xbx::IncFile.GetNextTokenC                  ;':'
      .continue
    .endif

    ;Everything up to the '(' of the parameter list
    mov pMtd, NULL
    mov pRet, NULL
    mov dRetPtr, 0
    mov dQualifier, 0
    mov bVirtual, FALSE
    .while TRUE
      invoke SkipAnnotations, xsi
      test xax, xax
      jz @ErrorEoF
      mov xsi, xax
      .break .if CHRA ptr [xsi] == '('
      .if CHRA ptr [xsi] == '*' || CHRA ptr [xsi] == '&'
        inc dRetPtr
        jmp @NextToken2
      .endif
      .if $DoesStringMatchA?([xsi], <virtual>)
        mov bVirtual, TRUE
        jmp @NextToken2
      .endif
      invoke CxxIsDeclspec?, xsi
      .if eax != FALSE
        OCall xbx::IncFile.GetNextTokenC                ;'('
        test xax, xax
        jz @ErrorEoF
        invoke SkipBraces, '(', ')'
        test xax, xax
        jz @ErrorEoF
        jmp @NextToken2
      .endif
      invoke CxxMethodMacro, xsi
      .if eax != 0
        mov bVirtual, TRUE
        or dQualifier, eax
        OCall xbx::IncFile.GetNextTokenC                ;'('
        test xax, xax
        jz @ErrorEoF
        .while TRUE
          OCall xbx::IncFile.GetNextTokenC
          test xax, xax
          jz @ErrorEoF
          .break .if CHRA ptr [xax] == ')'
          .if CHRA ptr [xax] == '*' || CHRA ptr [xax] == '&'
            inc dRetPtr
          .elseif CHRA ptr [xax] != ','
            mov xcx, pMtd
            mov pRet, xcx
            mov pMtd, xax
          .endif
        .endw
        jmp @NextToken2
      .endif
      invoke GetProtoQualifier, xsi
      .if xax != NULL
        mov edx, [xax - sizeof(DWORD)]
        mov eax, [xax + xdx]
        or dQualifier, eax
        jmp @NextToken2
      .endif
      mov xcx, pMtd
      mov pRet, xcx
      mov pMtd, xsi
@NextToken2:
      OCall xbx::IncFile.GetNextTokenC
      test xax, xax
      jz @ErrorEoF
      mov xsi, xax
    .endw

    ;Inherited methods and methods that are not in the vtable are not written
    xor edi, edi                                        ;edi = TRUE => write it
    .if bVirtual != FALSE
      inc edi
      .if pAnc != NULL
        invoke CxxIsUnknownMethod?, pMtd
        .if eax != FALSE
          xor edi, edi
        .endif
      .endif
    .endif

    .if edi == 0
      invoke SkipBraces, '(', ')'
    .else
      invoke CxxIsVariadic?, xsi                        ;Always __cdecl
      .if eax != FALSE
        or dQualifier, PTQ_CDECL
      .endif
      c2m pIID, $OfsCStrA("COM_MTD_THIS"), xax          ;Reuse local. No calling convention
      .ifBitSet dQualifier, PTQ_CDECL
        c2m pIID, $OfsCStrA("COM_MTD_CDECL"), xax
      .elseIfBitSet dQualifier, PTQ_STDCALL
        c2m pIID, $OfsCStrA("COM_MTD_STD"), xax
      .endif
      invoke TranslateReservedWord, pMtd, addr cTransBuffer
      mov pMtd, xax
      OCall xbx::IncFile.StmWriteF, $OfsCStrA("%hs %hs"), pIID, pMtd
      invoke IL_MethodBegin, pMtd                       ;-f interface list
      .if pRet != NULL && dRetPtr == 0
        IsStructure? pRet
        .if eax != FALSE                                ;Returned through a hidden pointer
          invoke IL_Arg, $OfsCStrA("pRetVal"), 1, pRet
          OCall xbx::IncFile.StmWriteF, $OfsCStrA(", ptr %hs"), pRet
        .endif
      .endif
      invoke CxxRenderParams
      mov xsi, xax
      invoke IL_MethodEnd                               ;-f interface list
      OCall xbx::IncFile.StmWriteEoL
      mov xax, xsi
    .endif
    test xax, xax
    jz @ErrorEoF

    ;Rest of the declaration: "= 0;", "PURE;", "const = 0;" or a method body
    .while TRUE
      OCall xbx::IncFile.GetNextTokenC
      test xax, xax
      jz @ErrorEoF
      .break .if CHRA ptr [xax] == ';'
      .if CHRA ptr [xax] == '{'
        invoke SkipBraces, '{', '}'
        test xax, xax
        jz @ErrorEoF
        .break
      .endif
    .endw
  .endw

  invoke IL_End                                         ;-f interface list
  dec [xbx].$Obj(IncFile).dIndentation
  OCall xbx::IncFile.StmWrite, $OfsCStrA("COM_INTERFACE_END", CRLF)
  OCall xbx::IncFile.StmWriteEoL
  mov edi, dCount
  add edi, dAncCount
  lea xsi, [xbx].$Obj(IncFile).cComIfc
  invoke ComSetMethodCount, xsi, edi
  mov [xbx].$Obj(IncFile).pPrevToken, NULL
  mov [xbx].$Obj(IncFile).dQualifiers, 0
  mov eax, TRUE
  ret

@ErrorEoF:
  inc [xbx].$Obj(IncFile).dErrorCount
  OCall xbx::IncFile.StmWriteError
  mov eax, TRUE
  ret
RenderCxxInterface endp
