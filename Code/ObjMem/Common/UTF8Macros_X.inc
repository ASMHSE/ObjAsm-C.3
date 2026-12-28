; ==================================================================================================
; Title:      UTF8Macros_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Macros and constants used by the UTF-8 procedures.
;               - Bitness neutral code.
;               - The including file must define SIMD_SUFFIX (_SCL, _SSE2 or _AVX2).
; ==================================================================================================


ifndef $$UTF8_MACROS
$$UTF8_MACROS equ 1

; --------------------------------------------------------------------------------------------------
; Macros:     $$xOp, $$xMov
; Purpose:    Instructions with xmm registers for SSE2 and AVX2. $$xOp Instr, Dst, Src performs
;             Dst = Dst Instr Src, $$xMov is used for instructions with 2 operands.

$$xOp macro Instr:req, Dst:req, Src:req
if SIMD_BYTES eq 32
  v&Instr Dst, Dst, Src
else
  Instr Dst, Src
endif
endm

$$xMov macro Instr:req, Dst:req, Src:req
if SIMD_BYTES eq 32
  v&Instr Dst, Src
else
  Instr Dst, Src
endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$PageCheck
; Purpose:    Jump if a number of BYTEs at an address crosses a page boundary.
; Arguments:  Arg1: 32 bit register with the lower part of the address.
;             Arg2: Number of BYTEs.
;             Arg3: Label to jump to.
;             Arg4: 32 bit register that is destroyed.

$$PageCheck macro Address:req, Bytes:req, Target:req, Reg32:req
  mov Reg32, Address
  and Reg32, PAGESIZE - 1
  cmp Reg32, PAGESIZE - Bytes
  ja Target
endm

.const
align 16
$$UTF8_W7F      dw 16 dup(007Fh)                        ;;Last character with 1 BYTE
$$UTF8_W7FF     dw 16 dup(07FFh)                        ;;Last character with 2 BYTEs
$$UTF8_WD800    dw 16 dup(0D800h)                       ;;First surrogate
$$UTF8_W3       dw 16 dup(3)
$$UTF8_B1       db 16 dup(1)
$$UTF8_BC0      db 16 dup(0C0h)                         ;;First BYTE of 2, 3 or 4
$$UTF8_BE0      db 16 dup(0E0h)                         ;;First BYTE of 3 or 4
$$UTF8_BF0      db 16 dup(0F0h)                         ;;First BYTE of 4
$$UTF8_BF8      db 16 dup(0F8h)                         ;;Wrong first BYTE
$$UTF8_Prefix   dw 8 dup(0FFFFh), 8 dup(0)              ;;Masks for the first n characters
$$UTF8_W3F00    dw 8 dup(3F00h)
$$UTF8_W80C0    dw 8 dup(80C0h)
$$UTF8_W3F3F    dw 8 dup(3F3Fh)
$$UTF8_W4001    dw 8 dup(4001h)
$$UTF8_W7Fb     dw 8 dup(007Fh)
$$UTF8_W07C0    dw 8 dup(07C0h)
$$UTF8_D3F      dd 8 dup(3Fh)
$$UTF8_D40      dd 8 dup(40h)
$$UTF8_D80      dd 8 dup(80h)
$$UTF8_DE0      dd 8 dup(0E0h)
$$UTF8_D800     dd 8 dup(800h)
$$UTF8_Pack3a   db 2, 1, 5, 4, 8, 7, 11, 10, 8 dup(80h)
$$UTF8_Pack3b   db 0, 80h, 3, 80h, 6, 80h, 9, 80h, 8 dup(80h)
.code

; --------------------------------------------------------------------------------------------------
; Macros:     $$Table1, $$Table2, $$Table3
; Purpose:    Create tables for pshufb, 256 entries of 16 BYTEs.
;             - $$Table1 (WideToUTF8, up to 2 BYTEs per character): bit n of the index is set if
;               WORD n is an ASCII character. Its upper BYTE is left out.
;             - $$Table2 (WideToUTF8, up to 3 BYTEs per character): bits 0..3 of the index are set
;               if DWORD n is an ASCII character, bits 4..7 if it is below 0800h. The last 1, 2 or 3
;               of its lower 3 BYTEs remain.
;             - $$Table3 (UTF8ToWide, up to 2 BYTEs per character): bit n of the index is set if
;               BYTE n is the last one of a character. The result are WORDs with BYTE n and the
;               previous one. The source starts 1 BYTE in front of BYTE 0.

$$FillEntry macro
  repeat 16 - $Count
    db 80h                                              ;;pshufb sets the BYTE to 0
  endm
endm

$$Table1 macro
  $Entry = 0
  repeat 256
    $Count = 0
    $Pos = 0
    repeat 8
      db 2*$Pos
      $Count = $Count + 1
      if (($Entry shr $Pos) and 1) eq 0
        db 2*$Pos + 1
        $Count = $Count + 1
      endif
      $Pos = $Pos + 1
    endm
    $$FillEntry
    $Entry = $Entry + 1
  endm
endm

$$Table2 macro
  $Entry = 0
  repeat 256
    $Count = 0
    $Pos = 0
    repeat 4
      if (($Entry shr ($Pos + 4)) and 1) eq 0
        db 4*$Pos
        $Count = $Count + 1
      endif
      if (($Entry shr $Pos) and 1) eq 0
        db 4*$Pos + 1
        $Count = $Count + 1
      endif
      db 4*$Pos + 2
      $Count = $Count + 1
      $Pos = $Pos + 1
    endm
    $$FillEntry
    $Entry = $Entry + 1
  endm
endm

$$Table3 macro
  $Entry = 0
  repeat 256
    $Count = 0
    $Pos = 0
    repeat 8
      if (($Entry shr $Pos) and 1) ne 0
        db $Pos + 1
        db $Pos
        $Count = $Count + 2
      endif
      $Pos = $Pos + 1
    endm
    $$FillEntry
    $Entry = $Entry + 1
  endm
endm

endif                                                   ;$$UTF8_MACROS

SIMD_BYTES = 0
ifidn SIMD_SUFFIX, <_SSE2>
  SIMD_BYTES = 16
endif
ifidn SIMD_SUFFIX, <_AVX2>
  SIMD_BYTES = 32
endif
