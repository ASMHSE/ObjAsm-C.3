; ==================================================================================================
; Title:      Mem2Hex_TX.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Character and bitness neutral code.
;             Version C.1.1, December 2026
;               - SCL, SSE2 and AVX2 code.
; ==================================================================================================


%externdef HexCharTable&TARGET_STR_AFFIX:CHR

SIMD_BYTES = 0
ifidn SIMD_SUFFIX, <_SSE2>
  SIMD_BYTES = 16
endif
ifidn SIMD_SUFFIX, <_AVX2>
  SIMD_BYTES = 32
endif

if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $DChr textequ <eax>
else
  $DChr textequ <ax>
endif

;Convert BYTE Index of the source. The scalar registers are: xcx -> buffer, xdx -> source.
HexByte macro Index:req
  movzx eax, BYTE ptr [xdx + Index]
  if TARGET_BITNESS eq 32
    %mov $DChr, DCHR ptr HexCharTable&TARGET_STR_AFFIX[sizeof(DCHR)*eax]
  else
    mov $DChr, DCHR ptr [r10 + sizeof(DCHR)*rax]
  endif
  mov DCHR ptr [xcx + sizeof(DCHR)*Index], $DChr
endm

if SIMD_BYTES ne 0
.const
align 16
M2H_Mask     db 32 dup(0Fh)
M2H_Digits   db "0123456789ABCDEF"
M2H_30       db 16 dup("0")
M2H_9        db 16 dup(9)
M2H_7        db 16 dup(7)

;Convert 16 BYTEs from Src to Dst
HexBlock macro Dst:req, Src:req
  if SIMD_BYTES eq 32
    vpmovzxbw ymm0, XMMWORD ptr [Src]
    vpsllw ymm1, ymm0, 8
    vpsrlw ymm0, ymm0, 4
    vpor ymm0, ymm0, ymm1
    vpand ymm0, ymm0, ymm4                              ;;upper half, lower half of each BYTE
    vpshufb ymm0, ymm5, ymm0
    if TARGET_STR_TYPE eq STR_TYPE_WIDE
      vextracti128 xmm1, ymm0, 1
      vpmovzxbw ymm0, xmm0
      vpmovzxbw ymm1, xmm1
      vmovdqu YMMWORD ptr [Dst], ymm0
      vmovdqu YMMWORD ptr [Dst + 32], ymm1
    else
      vmovdqu YMMWORD ptr [Dst], ymm0
    endif
  else
    movdqu xmm0, XMMWORD ptr [Src]
    movdqa xmm1, xmm0
    psrlw xmm0, 4
    pand xmm1, xmm4
    pand xmm0, xmm4
    movdqa xmm2, xmm0
    punpcklbw xmm0, xmm1
    punpckhbw xmm2, xmm1
    movdqa xmm1, xmm0
    movdqa xmm3, xmm2
    pcmpgtb xmm1, XMMWORD ptr M2H_9
    pcmpgtb xmm3, XMMWORD ptr M2H_9
    pand xmm1, XMMWORD ptr M2H_7
    pand xmm3, XMMWORD ptr M2H_7
    paddb xmm0, xmm5
    paddb xmm2, xmm5
    paddb xmm0, xmm1
    paddb xmm2, xmm3
    if TARGET_STR_TYPE eq STR_TYPE_WIDE
      pxor xmm3, xmm3
      movdqa xmm1, xmm0
      punpcklbw xmm0, xmm3
      punpckhbw xmm1, xmm3
      movdqu XMMWORD ptr [Dst], xmm0
      movdqu XMMWORD ptr [Dst + 16], xmm1
      movdqa xmm1, xmm2
      punpcklbw xmm2, xmm3
      punpckhbw xmm1, xmm3
      movdqu XMMWORD ptr [Dst + 32], xmm2
      movdqu XMMWORD ptr [Dst + 48], xmm1
    else
      movdqu XMMWORD ptr [Dst], xmm0
      movdqu XMMWORD ptr [Dst + 16], xmm2
    endif
  endif
endm
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  Mem2HexA / Mem2HexW (_SCL, _SSE2, _AVX2)
; Purpose:    Convert the memory content into a hex string representation.
; Arguments:  Arg1: -> character buffer.
;             Arg2: -> Source memory.
;             Arg3: Byte count.
; Return:     Nothing.

.code
align ALIGN_CODE
if TARGET_BITNESS eq 32
ProcName proc uses ebx pBuffer:POINTER, pMem:POINTER, dCount:DWORD
  mov ecx, pBuffer
  mov edx, pMem
  mov ebx, dCount
  $Count textequ <ebx>
else
OPTION PROC:NONE
ProcName proc pBuffer:POINTER, pMem:POINTER, dCount:DWORD
  $Count textequ <r8d>
  %lea r10, HexCharTable&TARGET_STR_AFFIX
endif

if SIMD_BYTES ne 0
  cmp $Count, 16
  jb @@Short
  if TARGET_BITNESS eq 32
    push esi
    push edi
    lea esi, [edx + ebx - 16]                           ;esi -> last 16 BYTEs
    lea edi, [ebx - 16]
    imul edi, edi, sizeof(DCHR)
    add edi, ecx                                        ;edi -> their destination
    $LastSrc textequ <esi>
    $LastDst textequ <edi>
  else
    lea r9, [rdx + r8 - 16]
    lea r11, [r8 - 16]
    imul r11, r11, sizeof(DCHR)
    add r11, rcx
    $LastSrc textequ <r9>
    $LastDst textequ <r11>
  endif
  if SIMD_BYTES eq 32
    vmovdqu ymm4, YMMWORD ptr M2H_Mask
    vbroadcasti128 ymm5, OWORD ptr M2H_Digits
  else
    movdqa xmm4, XMMWORD ptr M2H_Mask
    movdqa xmm5, XMMWORD ptr M2H_30
  endif
  cmp xdx, $LastSrc
  jae @@LastBlock
align ALIGN_CODE
@@Block:
  HexBlock xcx, xdx
  add xdx, 16
  add xcx, 16*sizeof(DCHR)
  cmp xdx, $LastSrc
  jb @@Block
@@LastBlock:                                            ;May overlap the previous block
  HexBlock $LastDst, $LastSrc
  m2z CHR ptr [$LastDst + 16*sizeof(DCHR)]              ;Set ZTC
  if TARGET_BITNESS eq 32
    pop edi
    pop esi
  endif
  if SIMD_BYTES eq 32
    vzeroupper
  endif
  ret
@@Short:
endif

  sub $Count, 4
  jb @F
align ALIGN_CODE
@@Next4:
  HexByte 0
  HexByte 1
  HexByte 2
  HexByte 3
  add xdx, 4
  add xcx, 4*sizeof(DCHR)
  sub $Count, 4
  jae @@Next4
@@:
  add $Count, 4
  jz @F
@@Next1:
  HexByte 0
  add xdx, 1
  add xcx, sizeof(DCHR)
  sub $Count, 1
  jnz @@Next1
@@:
  m2z CHR ptr [xcx]                                     ;Set ZTC
  ret
ProcName endp
if TARGET_BITNESS eq 64
OPTION PROC:DEFAULT
endif
