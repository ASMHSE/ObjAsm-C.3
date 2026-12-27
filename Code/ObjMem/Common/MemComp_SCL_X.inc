; ==================================================================================================
; Title:      MemComp_SCL_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Bitness neutral code.
;               - Compares POINTER sized units, 4 per iteration. The last unit may overlap the one
;                 before it.
;               - Page safe: only BYTEs that belong to the blocks are read.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  MemComp_SCL
; Purpose:    Compare 2 memory blocks.
;             Both memory blocks must be at least as large as the number of BYTEs to compare,
;             otherwise a fault may be triggered.
; Arguments:  Arg1: -> Memory block 1.
;             Arg2: -> Memory block 2.
;             Arg3: Number of BYTEs to compare.
; Return:     If MemBlock1 != MemBlock2, then eax <> 0.
;             If MemBlock1 == MemBlock2, then eax = 0.
; Note:       The value of eax does not tell which block is greater nor where the difference is.

OPTION PROC:NONE

.code
align ALIGN_CODE
MemComp_SCL proc pMemBlock1:POINTER, pMemBlock2:POINTER, dCount:DWORD
  ?mov ecx, [esp + 4]                                   ;xcx -> MemBlock1
  ?mov edx, [esp + 8]                                   ;xdx -> MemBlock2
  ?mov eax, [esp + 12]                                  ;eax = dCount
  ??mov eax, r8d
  cmp xcx, xdx
  je @@Equal                                            ;The memory is not accessed
  cmp eax, sizeof(XWORD)
  jb @@Small
  lea xax, [xcx + xax - sizeof(XWORD)]                  ;xax -> last unit of MemBlock1
if TARGET_BITNESS eq 32
  $Last textequ <DWORD ptr [esp + 12]>                  ;The argument is not needed any more
  $Unit textequ <eax>
else
  $Last textequ <r8>
  $Unit textequ <r9>
endif
  mov $Last, xax
  sub xdx, xcx                                          ;xdx = distance between the blocks
  lea xax, [xcx + 3*sizeof(XWORD)]
  cmp xax, $Last
  ja @@Single                                           ;Less than 4 units

align ALIGN_CODE
@@Block:
$Offset = 0
repeat 4
  mov $Unit, [xcx + xdx + $Offset]
  cmp $Unit, [xcx + $Offset]
  jne @@Different
$Offset = $Offset + sizeof(XWORD)
endm
  add xcx, 4*sizeof(XWORD)
  lea xax, [xcx + 3*sizeof(XWORD)]
  cmp xax, $Last
  jbe @@Block

@@Single:
  cmp xcx, $Last
  jae @@Last
  mov $Unit, [xcx + xdx]
  cmp $Unit, [xcx]
  jne @@Different
  add xcx, sizeof(XWORD)
  jmp @@Single

@@Last:
  mov xcx, $Last
  mov $Unit, [xcx + xdx]
  cmp $Unit, [xcx]
  jne @@Different
@@Equal:
  xor eax, eax
if TARGET_BITNESS eq 32
  ret 12
else
  ret
endif

@@Different:
  mov eax, 1
if TARGET_BITNESS eq 32
  ret 12
else
  ret
endif

align ALIGN_CODE
@@Small:                                                ;0 .. sizeof(XWORD) - 1 BYTEs
if TARGET_BITNESS eq 64
  cmp eax, 4
  jb @F
  mov r9d, [rcx + rax - 4]                              ;4 .. 7 BYTEs: 2 overlapping DWORDs
  xor r9d, [rdx + rax - 4]
  mov eax, [rcx]
  xor eax, [rdx]
  or eax, r9d
  ret
@@:
endif
  test eax, eax
  jz @@Exit                                             ;Nothing to compare: eax = 0
  cmp eax, 2
  jb @@Byte
  je @@Word
  mov al, [xcx + 2]                                     ;3 BYTEs
  cmp al, [xdx + 2]
  jne @@Different
@@Word:
  movzx eax, WORD ptr [xcx]
  cmp ax, [xdx]
  jne @@Different
  xor eax, eax
@@Exit:
if TARGET_BITNESS eq 32
  ret 12
else
  ret
endif

@@Byte:
  mov al, [xcx]
  cmp al, [xdx]
  jne @@Different
  xor eax, eax
if TARGET_BITNESS eq 32
  ret 12
else
  ret
endif
MemComp_SCL endp

OPTION PROC:DEFAULT
