; ==================================================================================================
; Title:      xqword2base_T32.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - 32-bit version, the 64-bit code is in xword2base_TX.inc.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  sqword2baseA/W, uqword2baseA/W
; Purpose:    Convert a signed or unsigned QWORD to a defined base.
; Arguments:  Arg1: -> Buffer. It must have room for 64 digits, the sign and the ZTC.
;             Arg2: Number.
;             Arg3: Base, 2 to 36.
; Return:     eax -> Transformed number to base x.
;             ecx = BYTEs contained in the buffer, including the ZTC.

.const
align ALIGN_DATA
DIGIT_TABLE CHR '0','1','2','3','4','5','6','7','8','9'
            CHR 'A','B','C','D','E','F','G','H','I','J','K','L','M'
            CHR 'N','O','P','Q','R','S','T','U','V','W','X','Y','Z'

.code
align ALIGN_CODE
ProcName proc uses ebx edi esi pBuffer:POINTER, qInput:QWORD, dBase:DWORD
  local cDigits[66]:CHR                                 ;Digits, written from the end

  mov edi, pBuffer
  mov eax, dBase
  sub eax, 2
  cmp eax, 34
  ja @@BadBase
  mov ecx, DWORD ptr [qInput]                           ;ebx::ecx = number
  mov ebx, DWORD ptr [qInput + 4]
if Signed
  test ebx, ebx
  jns @F
  mov CHR ptr [edi], "-"
  add edi, sizeof(CHR)
  neg ecx
  adc ebx, 0
  neg ebx
@@:
endif
  lea esi, cDigits[65*sizeof(CHR)]
  m2z CHR ptr [esi]                                     ;ZTC
align ALIGN_CODE
@@Next:
  xor edx, edx
  test ebx, ebx
  jz @F
  mov eax, ebx                                          ;High DWORD
  div dBase
  mov ebx, eax
@@:
  mov eax, ecx
  div dBase
  mov ecx, eax                                          ;edx = digit
  sub esi, sizeof(CHR)
  movzx edx, CHR ptr [DIGIT_TABLE + sizeof(CHR)*edx]
  mov [esi], $SubReg(edx, sizeof(CHR))
  or eax, ebx
  jnz @@Next

  lea ecx, cDigits[66*sizeof(CHR)]                      ;Copy the digits and the ZTC
  sub ecx, esi
  add esi, ecx
  add edi, ecx
  neg ecx
@@:
  movzx eax, CHR ptr [esi + ecx]
  mov [edi + ecx], $SubReg(eax, sizeof(CHR))
  add ecx, sizeof(CHR)
  jnz @B
@@Exit:
  mov eax, pBuffer                                      ;Return -> Buffer
  mov ecx, edi
  sub ecx, eax
  ret
@@BadBase:
  m2z CHR ptr [edi]
  add edi, sizeof(CHR)
  jmp @@Exit
ProcName endp
