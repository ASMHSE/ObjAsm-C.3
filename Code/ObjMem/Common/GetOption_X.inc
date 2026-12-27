; ==================================================================================================
; Title:      GetOption_X.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, July 2024
;               - Initial release.
;               - Bitness neutral code.
;             Version C.1.1, December 2026
;               - Nothing is read beyond the ZTC of the argument.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  GetOption
; Purpose:    Process a single option.
; Arguments:  Arg1: -> Option definition table. See OPTION_ENTRY definition.
;             Arg2: -> Application options storage.
;             Arg3: -> Argument (WIDE string), e.g. "/Verbosity:1"
; Return:     eax: TRUE if succeeded, otherwise FALSE.
; Note:       String options are WIDE and must be disposed using StrDispose when no longer needed.
;             Char options are of type CHRW.

.code
align ALIGN_CODE
GetOption proc uses xbx xdi xsi, pOptDefTable:POPTION_ENTRY, pStorage:POINTER, pOption:PSTRINGW
  .const
  GetOptionJumpTable label POINTER                      ;Build a jump table
  POINTER @CatStr(<@@>, OPT_IS_BOOL)
  POINTER @CatStr(<@@>, OPT_IS_BIT)
  POINTER @CatStr(<@@>, OPT_IS_CHAR)
  POINTER @CatStr(<@@>, OPT_IS_DECIMAL)
  POINTER @CatStr(<@@>, OPT_IS_STRING)

  .code
  mov xsi, pOptDefTable
  .while TRUE
    mov xdx, [xsi].OPTION_ENTRY.pSwitch                 ;E.g.: "/Verbosity:" 
    cmp xdx, NULL
    jz @@Error                                          ;Not found!
    mov ebx, [xdx - sizeof(DWORD)]                      ;Get switch size in bytes, not including the ZTC
    .if [xsi].OPTION_ENTRY.bType == OPT_IS_BOOL
      add ebx, sizeof CHRW                              ;Include the ZTC to make sure that nothing
    .endif                                              ;   else comes after it
    mov xax, pOption
    mov ecx, ebx
    .while ecx != 0                                     ;Compare the switch with the argument, but
      movzx edi, CHRW ptr [xax]                         ;  don't read beyond the ZTC of the argument
      .break .if di != [xdx]
      add xax, sizeof CHRW
      add xdx, sizeof CHRW
      sub ecx, sizeof CHRW
    .endw
    .break .if ecx == 0                                 ;All characters are equal => found
    add xsi, sizeof(OPTION_ENTRY)
  .endw

  movzx eax, [xsi].OPTION_ENTRY.bType
  mov xdi, [xsi].OPTION_ENTRY.xOffset
  add xdi, pStorage
  lea xcx, GetOptionJumpTable
  mov xsi, pOption
  jmp POINTER ptr [xcx + xax*sizeof(POINTER)]

  @CatStr(<@@>, OPT_IS_BOOL):
    mov BYTE ptr [xdi], TRUE
    mov eax, TRUE
    jmp @@Exit

  @CatStr(<@@>, OPT_IS_BIT):
    movzx ecx, CHRW ptr [xsi + xbx]
    sub ecx, "0"
    cmp ecx, 10
    jae @@Error                                         ;Unsigned
    cmp CHRW ptr [xsi + xbx + sizeof CHRW], 0           ;Only a single digit is allowed
    jne @@Error
    mov eax, 1
    shl eax, cl
    or DWORD ptr [xdi], eax
    mov eax, TRUE
    jmp @@Exit

  @CatStr(<@@>, OPT_IS_CHAR):
    m2m CHRW ptr [xdi], [xsi + xbx], cx
    mov eax, TRUE
    jmp @@Exit

  @CatStr(<@@>, OPT_IS_DECIMAL):
    invoke dec2dwordW, addr [xsi + xbx]
    mov DWORD ptr [xdi], eax
    mov eax, TRUE
    jmp @@Exit

  @CatStr(<@@>, OPT_IS_STRING):
    invoke PathUnquoteSpacesW, addr [xsi + xbx]
    invoke StrNewW, addr [xsi + xbx]                    ;Create a copy
    mov POINTER ptr [xdi], xax
    mov eax, TRUE
    jmp @@Exit

@@Error:
  xor eax, eax
@@Exit:
  ret
GetOption endp
