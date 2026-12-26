; ==================================================================================================
; Title:      StrCopy_AVX_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - 16 BYTE blocks, since 32 BYTE integer compares need AVX2.
;               - Strings up to 16 BYTEs are copied directly, longer ones by MemShift_AVX.
;               - Page safe: the loads are 16 BYTE aligned or don't cross a page boundary. Only
;                 BYTEs that belong to the string are written.
; ==================================================================================================


if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $vpcmpeq textequ <vpcmpeqw>
else
  $vpcmpeq textequ <vpcmpeqb>
endif
if TARGET_BITNESS eq 32
  $Mask textequ <ecx>
  $xMask textequ <ecx>
else
  $Mask textequ <r8d>
  $xMask textequ <r8>
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCopyA_AVX / StrCopyW_AVX
; Purpose:    Copy a string to a destination buffer. Source and destination may overlap.
; Arguments:  Arg1: -> Destination buffer.
;             Arg2: -> Source string.
; Return:     eax = Number of BYTEs copied, including the ZTC.

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pDstStr:POINTER, pSrcStr:POINTER
  ?mov ecx, [esp + 4]                                   ;xcx -> DstStr
  ?mov edx, [esp + 8]                                   ;xdx -> SrcStr
  mov eax, edx
  and eax, PAGESIZE - 1
  cmp eax, PAGESIZE - 16
  ja @@CharScan                                         ;16 BYTEs would cross the page boundary
  vmovdqu xmm0, xmmword ptr [xdx]
  vpxor xmm2, xmm2, xmm2
  $vpcmpeq xmm1, xmm2, xmm0
  vpmovmskb eax, xmm1
  test eax, eax
  jz @@Above16
  bsf eax, eax
  add eax, sizeof(CHR)                                  ;eax = string size, 1..16 BYTEs
  cmp eax, 8
  jae @@Size8to16
  cmp eax, 4
  jae @@Size4to7
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  mov WORD ptr [xcx], 0                                 ;Empty string
else
  cmp eax, 1
  je @F
  vmovd edx, xmm0                                       ;Size = 2..3 BYTEs
  mov WORD ptr [xcx], dx
@@:
  mov BYTE ptr [xcx + xax - 1], 0                       ;Set ZTC
endif
if TARGET_BITNESS eq 32
  ret 8
else
  ret
endif

align ALIGN_CODE
@@Size4to7:
  vmovd xmm1, DWORD ptr [xdx + xax - 4]
  vmovd DWORD ptr [xcx], xmm0
  vmovd DWORD ptr [xcx + xax - 4], xmm1
if TARGET_BITNESS eq 32
  ret 8
else
  ret
endif

align ALIGN_CODE
@@Size8to16:
  vmovq xmm1, QWORD ptr [xdx + xax - 8]
  vmovq QWORD ptr [xcx], xmm0
  vmovq QWORD ptr [xcx + xax - 8], xmm1
if TARGET_BITNESS eq 32
  ret 8
else
  ret
endif

align ALIGN_CODE
@@Above16:
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  test dl, 1                                            ;Odd address => WCHARs are never aligned
  jnz @@CharScan
endif
  ;Continue with aligned blocks
  mov xax, xdx
  and xax, -16
align ALIGN_CODE
@@Scan:
repeat 3
  add xax, 16
  $vpcmpeq xmm1, xmm2, xmmword ptr [xax]
  vpmovmskb $Mask, xmm1
  test $Mask, $Mask
  jnz @@Found
endm
  add xax, 16
  $vpcmpeq xmm1, xmm2, xmmword ptr [xax]
  vpmovmskb $Mask, xmm1
  test $Mask, $Mask
  jz @@Scan

@@Found:
  bsf $Mask, $Mask
  add xax, $xMask                                       ;xax -> ZTC
@@Copy:
  sub xax, xdx
  add eax, sizeof(CHR)                                  ;eax = string size in BYTEs
if TARGET_BITNESS eq 32
  invoke MemShift_AVX, [esp + 12], [esp + 12], eax     ;pDstStr, pSrcStr
  ret 8
else
  mov r8d, eax                                          ;rcx -> DstStr, rdx -> SrcStr
  jmp MemShift_AVX
endif

align ALIGN_CODE
@@CharScan:
  ;Check single characters up to the next aligned block, WIDE strings on odd addresses completely
  vpxor xmm2, xmm2, xmm2
  mov xax, xdx
@@:
  cmp CHR ptr [xax], 0
  je @@Copy
  add xax, sizeof(CHR)
  test al, 15
  jnz @B
  sub xax, 16                                           ;@@Scan starts with the next block
  jmp @@Scan
ProcName endp

OPTION PROC:DEFAULT
