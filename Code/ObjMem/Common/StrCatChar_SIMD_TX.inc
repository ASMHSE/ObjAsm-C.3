; ==================================================================================================
; Title:      StrCatChar_SIMD_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - The including file must define ProcName and the flag CAT_LIMITED: FALSE =
;                 StrCatChar, TRUE = StrCCatChar.
;               - SIMD_SUFFIX must be _SSE2 or _AVX2.
;               - The first 16 BYTEs are checked at once, then aligned blocks up to the next boundary
;                 of 4 blocks and finally 4 blocks at once. AVX2 also starts with 16 BYTE blocks,
;                 because 32 BYTEs cross a cache line more often, which is slow for short strings.
;               - Page safe: the loads are aligned or do not cross a page boundary. 4 aligned
;                 blocks lie in a single page and start within the limit.
; ==================================================================================================

% include &ObjMemPath&Common\StrMacros_X.inc

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCatCharA_SCL / _SSE2 / _AVX2, StrCatCharW_SCL / _SSE2 / _AVX2
; Purpose:    Append a character to the end of a string.
; Arguments:  Arg1: -> Destination string.
;             Arg2: Character.
; Return:     Nothing.

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCCatCharA_SCL / _SSE2 / _AVX2, StrCCatCharW_SCL / _SSE2 / _AVX2
; Purpose:    Append a character to the end of a string with length limitation.
;             Nothing is changed if the string already has dMaxChars or more characters.
; Arguments:  Arg1: -> Destination string.
;             Arg2: Character.
;             Arg3: Maximal number of characters of the destination string, excluding the ZTC.
;                   -1 = no limitation.
; Return:     Nothing.

if CAT_LIMITED
  $RetSize = 12
else
  $RetSize = 8
endif

; --------------------------------------------------------------------------------------------------
; Macro:      $$CheckLimit
; Purpose:    Exit if an address lies beyond the maximal number of characters. ecx is destroyed.
; Arguments:  None. Expects xax -> character and in 64 bit r8 -> first BYTE beyond the limit.

ifndef $$CAT_MACROS
$$CAT_MACROS equ 1
$$CheckLimit macro
if TARGET_BITNESS eq 32
  mov ecx, eax
  sub ecx, [esp + 4]                                    ;;pString
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  shr ecx, 1
endif
  cmp ecx, [esp + 12]                                   ;;dMaxChars
else
  cmp rax, r8                                           ;;End
endif
  jae @@Exit
endm
endif

; --------------------------------------------------------------------------------------------------
; Macro:      $$ZeroMask16
; Purpose:    Search zero characters in 16 BYTEs. xmm1 is destroyed.
; Arguments:  Arg1: Register that receives the mask.
;             Arg2: Load instruction for SSE2 (movdqa or movdqu).
;             Arg3: -> 16 BYTEs. Expects xmm0 = 0.

ifndef $$CAT_SIMD_MACROS
$$CAT_SIMD_MACROS equ 1
$$ZeroMask16 macro Mask:req, SSELoad:req, Address:req
if SIMD_BYTES eq 32
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    vpcmpeqw xmm1, xmm0, xmmword ptr [Address]
  else
    vpcmpeqb xmm1, xmm0, xmmword ptr [Address]
  endif
  vpmovmskb Mask, xmm1
else
  SSELoad xmm1, xmmword ptr [Address]
  $$vEq 1, xmm0
  pmovmskb Mask, xmm1
endif
  test Mask, Mask
endm
endif

OPTION PROC:NONE

.code
align ALIGN_CODE
if CAT_LIMITED
ProcName proc pString:POINTER, cChar:CHR, dMaxChars:DWORD
else
ProcName proc pString:POINTER, cChar:CHR
endif
  ?mov ecx, [esp + 4]                                   ;xcx -> String
if CAT_LIMITED
if TARGET_BITNESS eq 32
  cmp DWORD ptr [esp + 12], 0                           ;dMaxChars
else
  mov r8d, r8d                                          ;Clear the upper DWORD
  lea r8, [rcx + sizeof(CHR)*r8]                        ;r8 -> end = first BYTE beyond the limit
  cmp r8, rcx
endif
  je @@Exit                                             ;dMaxChars = 0
endif
  mov eax, ecx
  and eax, PAGESIZE - 1
  $$vZero 0
  cmp eax, PAGESIZE - 16
  ja @@PageEnd                                          ;16 BYTEs would cross the page boundary
  $$ZeroMask16 eax, movdqu, xcx
  jz @@Next
@@FoundFirst:
  bsf eax, eax
  add xax, xcx                                          ;xax -> ZTC
@@Check:
if CAT_LIMITED
  $$CheckLimit                                          ;No room
endif
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  if TARGET_BITNESS eq 32
    movzx edx, WORD ptr [esp + 8]                       ;cChar
  else
    movzx edx, dx
  endif
  mov DWORD ptr [xax], edx                              ;Write the character and the ZTC
else
  if TARGET_BITNESS eq 32
    movzx edx, BYTE ptr [esp + 8]                       ;cChar
  else
    movzx edx, dl
  endif
  mov WORD ptr [xax], dx                                ;Write the character and the ZTC
endif
@@Exit:
  $$vEnd
if TARGET_BITNESS eq 32
  ret $RetSize
else
  ret
endif

align ALIGN_CODE
@@Next:
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  test cl, 1
  jnz @@Odd
endif
@@NextAligned:
  lea xax, [xcx + 16]
  and xax, -16                                          ;xax -> next aligned 16 BYTEs
if SIMD_BYTES eq 32
  test al, 16
  jz @@Single
if CAT_LIMITED
  $$CheckLimit                                          ;Limit reached
endif
  $$ZeroMask16 ecx, movdqa, xax
  jnz @@Found
  add xax, 16                                           ;xax -> aligned block
endif
@@Single:
if CAT_LIMITED
  $$CheckLimit                                          ;Limit reached
endif
  test al, 4*SIMD_BYTES - 1
  jz @@Block
  $$vLoad 1, <$Vec ptr [xax]>
  $$vEq 1, $V0
  $$vMask ecx, 1
  test ecx, ecx
  jnz @@Found
  add xax, SIMD_BYTES
  jmp @@Single

@@Found:
  bsf ecx, ecx
  add xax, xcx                                          ;xax -> ZTC
  jmp @@Check

align ALIGN_CODE
@@Block:
  $$vLoad 1, <$Vec ptr [xax]>
  $$vLoad 2, <$Vec ptr [xax + SIMD_BYTES]>
  $$vLoad 3, <$Vec ptr [xax + 2*SIMD_BYTES]>
  $$vLoad 4, <$Vec ptr [xax + 3*SIMD_BYTES]>
  $$vEq 1, $V0
  $$vEq 2, $V0
  $$vEq 3, $V0
  $$vEq 4, $V0
  $$vOr 3, $V4
  $$vOr 2, $V1
  $$vOr 3, $V2
  $$vMask ecx, 3
  test ecx, ecx
  jnz @@FoundInBlock
  add xax, 4*SIMD_BYTES
if CAT_LIMITED
  $$CheckLimit                                          ;Limit reached
endif
  jmp @@Block

@@FoundInBlock:
  $$vMask ecx, 1
  test ecx, ecx
  jnz @@Found
  add xax, SIMD_BYTES
  $$vMask ecx, 2                                        ;Blocks 1 and 2
  test ecx, ecx
  jnz @@Found
  add xax, SIMD_BYTES
  $$vLoad 1, <$Vec ptr [xax]>
  $$vEq 1, $V0
  $$vMask ecx, 1
  test ecx, ecx
  jnz @@Found
  add xax, SIMD_BYTES
  $$vMask ecx, 4
  jmp @@Found

align ALIGN_CODE
@@PageEnd:
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  test cl, 1
  jnz @@Odd
endif
  mov xax, xcx
  and xax, -16
  $$ZeroMask16 eax, movdqa, xax
  shl eax, 16                                           ;Bit 4 of the address is always set here
  shr eax, cl                                           ;Discard the BYTEs in front of the string
  jnz @@FoundFirst
  jmp @@NextAligned

if TARGET_STR_TYPE eq STR_TYPE_WIDE
align ALIGN_CODE
@@Odd:                                                  ;WCHARs are never aligned
  mov xax, xcx
@@:
if CAT_LIMITED
  $$CheckLimit                                          ;Limit reached
endif
  cmp WORD ptr [xax], 0
  je @@Check
  add xax, sizeof(CHR)
  jmp @B
endif
ProcName endp

OPTION PROC:DEFAULT
