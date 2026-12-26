; ==================================================================================================
; Title:      StrCScan_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code. Replaces the 4 files StrCScanA/W.asm (32 and
;                 64 bit).
;               - The string is only measured up to dMaxCount. The old version measured the whole
;                 string and could crash if it had no ZTC within the limit.
; ==================================================================================================


if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $scas textequ <scasw>
  $StrCLength textequ <StrCLengthW_SCL>
else
  $scas textequ <scasb>
  $StrCLength textequ <StrCLengthA_SCL>
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCScanA / StrCScanW
; Purpose:    Scan from the beginning of a string for a character with length limitation.
; Arguments:  Arg1: -> Source string.
;             Arg2: Maximal character count.
;             Arg3: Character to search for.
; Return:     xax -> Character address or NULL if not found.

if TARGET_BITNESS eq 32

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pString:POINTER, dMaxCount:DWORD, cChar:CHR
  invoke $StrCLength, [esp + 8], [esp + 8]              ;pString, dMaxCount
  test eax, eax
  jz @@Exit                                             ;Return NULL
  mov ecx, eax                                          ;ecx = limited length
  mov eax, [esp + 12]                                   ;cChar
  push edi
  mov edi, [esp + 8]                                    ;edi -> String
  repne $scas
  mov xax, 0                                            ;Don't change flags!
  jne @F
  lea xax, [xdi - sizeof(CHR)]
@@:
  pop edi
@@Exit:
  ret 12
ProcName endp

OPTION PROC:DEFAULT

else

.code
align ALIGN_CODE
ProcName proc uses rdi pString:POINTER, dMaxCount:DWORD, cChar:CHR
  mov rdi, rcx                                          ;rdi -> String
  invoke $StrCLength, rcx, edx
  test eax, eax
  jz @F                                                 ;Return NULL
  mov ecx, eax                                          ;rcx = limited length
  mov $ChrReg(rax), cChar
  repne $scas
  mov xax, 0                                            ;Don't change flags!
  jne @F
  lea xax, [xdi - sizeof(CHR)]
@@:
  ret
ProcName endp

endif
