; ==================================================================================================
; Title:      CRC32C_XP.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release. It replaces the code of uCRC32C and aCRC32C.
;               - Bitness and platform independent code.
;               - Long blocks are split into 3 parts that are calculated at the same time. The
;                 results are joined with tables, 4 bits of the CRC per step.
;               - The last BYTEs are calculated in one step, without jumps.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  uCRC32C / aCRC32C
; Purpose:    Compute the CRC-32C (Castagnoli), using the polynomial 11EDC6F41h.
; Arguments:  Arg1: -> Memory block.
;             Arg2: Memory block size in BYTEs.
; Return:     eax = CRC32C.
; Note:       Requires a SSE4.2 capable processor. No memory page is touched that doesn't contain
;             a part of the memory block.
; Link:       https://en.wikipedia.org/wiki/Cyclic_redundancy_check

LARGE_PART equ 1024                                     ;Size of the 3 parts in BYTEs
SMALL_PART equ 64

if TARGET_BITNESS eq 32
  xPos textequ <edi>
  xCrc2 textequ <ebx>
  xCrc3 textequ <esi>
  dCrc2 textequ <ebx>
  dCrc3 textequ <esi>
  dTmp textequ <edi>
  @ArgSize equ 8
else
  xPos textequ <r10>
  xCrc2 textequ <r8>
  xCrc3 textequ <r9>
  dCrc2 textequ <r8d>
  dCrc3 textequ <r9d>
  dTmp textequ <r10d>
  @ArgSize equ 0
endif

;eax = CRC of the following part xor (eax shifted by one part)
JoinCRC macro ShiftTable, dNextCrc
  mov dTmp, eax
  and eax, 0Fh
  if TARGET_BITNESS eq 64
    lea r11, ShiftTable
    mov eax, [r11 + 4*rax]
  else
    mov eax, ShiftTable[4*eax]
  endif
  xor dNextCrc, eax
  ??Row = 64
  repeat 7
    shr dTmp, 4
    mov eax, dTmp
    and eax, 0Fh
    if TARGET_BITNESS eq 64
      xor dNextCrc, [r11 + 4*rax + ??Row]
    else
      xor dNextCrc, ShiftTable[4*eax + ??Row]
    endif
    ??Row = ??Row + 64
  endm
  mov eax, dNextCrc
endm

;Compute the CRC of 3 parts at the same time
Calc3Parts macro PartSize, ShiftTable
  local Loop1
  xor dCrc2, dCrc2
  xor dCrc3, dCrc3
  mov xPos, -PartSize
  add xcx, PartSize
align ALIGN_CODE
Loop1:
  crc32 xax, XWORD ptr [xcx + xPos]
  crc32 xCrc2, XWORD ptr [xcx + xPos + PartSize]
  crc32 xCrc3, XWORD ptr [xcx + xPos + 2*PartSize]
  add xPos, sizeof(XWORD)
  jnz Loop1
  JoinCRC ShiftTable, dCrc2
  JoinCRC ShiftTable, dCrc3
  add xcx, 2*PartSize
endm

.const
align 64
ShiftTableL label DWORD                                 ;Shift by LARGE_PART BYTEs
  dd 000000000h, 0FE314258h, 0F98EF241h, 007BFB019h, 0F6F19273h, 008C0D02Bh, 00F7F6032h, 0F14E226Ah
  dd 0E80F5217h, 0163E104Fh, 01181A056h, 0EFB0E20Eh, 01EFEC064h, 0E0CF823Ch, 0E7703225h, 01941707Dh
  dd 000000000h, 0D5F2D2DFh, 0AE09D34Fh, 07BFB0190h, 059FFD06Fh, 08C0D02B0h, 0F7F60320h, 02204D1FFh
  dd 0B3FFA0DEh, 0660D7201h, 01DF67391h, 0C804A14Eh, 0EA0070B1h, 03FF2A26Eh, 04409A3FEh, 091FB7121h
  dd 000000000h, 06213374Dh, 0C4266E9Ah, 0A63559D7h, 08DA0ABC5h, 0EFB39C88h, 04986C55Fh, 02B95F212h
  dd 01EAD217Bh, 07CBE1636h, 0DA8B4FE1h, 0B89878ACh, 0930D8ABEh, 0F11EBDF3h, 0572BE424h, 03538D369h
  dd 000000000h, 03D5A42F6h, 07AB485ECh, 047EEC71Ah, 0F5690BD8h, 0C833492Eh, 08FDD8E34h, 0B287CCC2h
  dd 0EF3E6141h, 0D26423B7h, 0958AE4ADh, 0A8D0A65Bh, 01A576A99h, 0270D286Fh, 060E3EF75h, 05DB9AD83h
  dd 000000000h, 0DB90B473h, 0B2CD1E17h, 0695DAA64h, 060764ADFh, 0BBE6FEACh, 0D2BB54C8h, 0092BE0BBh
  dd 0C0EC95BEh, 01B7C21CDh, 072218BA9h, 0A9B13FDAh, 0A09ADF61h, 07B0A6B12h, 01257C176h, 0C9C77505h
  dd 000000000h, 084355D8Dh, 00D86CDEBh, 089B39066h, 01B0D9BD6h, 09F38C65Bh, 0168B563Dh, 092BE0BB0h
  dd 0361B37ACh, 0B22E6A21h, 03B9DFA47h, 0BFA8A7CAh, 02D16AC7Ah, 0A923F1F7h, 020906191h, 0A4A53C1Ch
  dd 000000000h, 06C366F58h, 0D86CDEB0h, 0B45AB1E8h, 0B535CB91h, 0D903A4C9h, 06D591521h, 0016F7A79h
  dd 06F87E1D3h, 003B18E8Bh, 0B7EB3F63h, 0DBDD503Bh, 0DAB22A42h, 0B684451Ah, 002DEF4F2h, 06EE89BAAh
  dd 000000000h, 0DF0FC3A6h, 0BBF3F1BDh, 064FC321Bh, 0720B958Bh, 0AD04562Dh, 0C9F86436h, 016F7A790h
  dd 0E4172B16h, 03B18E8B0h, 05FE4DAABh, 080EB190Dh, 0961CBE9Dh, 049137D3Bh, 02DEF4F20h, 0F2E08C86h
ShiftTableS label DWORD                                 ;Shift by SMALL_PART BYTEs
  dd 000000000h, 0740EEF02h, 0E81DDE04h, 09C133106h, 0D5D7CAF9h, 0A1D925FBh, 03DCA14FDh, 049C4FBFFh
  dd 0AE43E303h, 0DA4D0C01h, 0465E3D07h, 03250D205h, 07B9429FAh, 00F9AC6F8h, 09389F7FEh, 0E78718FCh
  dd 000000000h, 0596BB0F7h, 0B2D761EEh, 0EBBCD119h, 06042B52Dh, 0392905DAh, 0D295D4C3h, 08BFE6434h
  dd 0C0856A5Ah, 099EEDAADh, 072520BB4h, 02B39BB43h, 0A0C7DF77h, 0F9AC6F80h, 01210BE99h, 04B7B0E6Eh
  dd 000000000h, 084E6A245h, 00C21327Bh, 088C7903Eh, 0184264F6h, 09CA4C6B3h, 01463568Dh, 09085F4C8h
  dd 03084C9ECh, 0B4626BA9h, 03CA5FB97h, 0B84359D2h, 028C6AD1Ah, 0AC200F5Fh, 024E79F61h, 0A0013D24h
  dd 000000000h, 0610993D8h, 0C21327B0h, 0A31AB468h, 081CA3991h, 0E0C3AA49h, 043D91E21h, 022D08DF9h
  dd 0067805D3h, 06771960Bh, 0C46B2263h, 0A562B1BBh, 087B23C42h, 0E6BBAF9Ah, 045A11BF2h, 024A8882Ah
  dd 000000000h, 00CF00BA6h, 019E0174Ch, 015101CEAh, 033C02E98h, 03F30253Eh, 02A2039D4h, 026D03272h
  dd 067805D30h, 06B705696h, 07E604A7Ch, 0729041DAh, 0544073A8h, 058B0780Eh, 04DA064E4h, 041506F42h
  dd 000000000h, 0CF00BA60h, 09BED0231h, 054EDB851h, 032367293h, 0FD36C8F3h, 0A9DB70A2h, 066DBCAC2h
  dd 0646CE526h, 0AB6C5F46h, 0FF81E717h, 030815D77h, 0565A97B5h, 0995A2DD5h, 0CDB79584h, 002B72FE4h
  dd 000000000h, 0C8D9CA4Ch, 0945FE269h, 05C862825h, 02D53B223h, 0E58A786Fh, 0B90C504Ah, 071D59A06h
  dd 05AA76446h, 0927EAE0Ah, 0CEF8862Fh, 006214C63h, 077F4D665h, 0BF2D1C29h, 0E3AB340Ch, 02B72FE40h
  dd 000000000h, 0B54EC88Ch, 06F71E7E9h, 0DA3F2F65h, 0DEE3CFD2h, 06BAD075Eh, 0B192283Bh, 004DCE0B7h
  dd 0B82BE955h, 00D6521D9h, 0D75A0EBCh, 06214C630h, 066C82687h, 0D386EE0Bh, 009B9C16Eh, 0BCF709E2h

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pMemory:POINTER, dByteCount:DWORD
  ?mov ecx, [esp + 4]                                   ;xcx -> Memory
  ?mov edx, [esp + 8]                                   ;edx = BYTE count
  mov eax, -1                                           ;Set CRC seed value
  cmp edx, 3*SMALL_PART
  jae @@Parts
  cmp edx, sizeof(XWORD)
  jb @@Tiny                                             ;Less than one XWORD
@@Rest:
  sub edx, 4*sizeof(XWORD)
  jb @F
align ALIGN_CODE
@@Next4:                                                ;crc32 uses the same port as add and sub
  crc32 xax, XWORD ptr [xcx]
  crc32 xax, XWORD ptr [xcx + sizeof(XWORD)]
  crc32 xax, XWORD ptr [xcx + 2*sizeof(XWORD)]
  crc32 xax, XWORD ptr [xcx + 3*sizeof(XWORD)]
  add xcx, 4*sizeof(XWORD)
  sub edx, 4*sizeof(XWORD)
  jae @@Next4
@@:
  add edx, 3*sizeof(XWORD)
  jnc @@Tail
@@Next:
  crc32 xax, XWORD ptr [xcx]
  add xcx, sizeof(XWORD)
  sub edx, sizeof(XWORD)
  jae @@Next
@@Tail:
  add edx, sizeof(XWORD)                                ;edx = number of remaining BYTEs
  jz @@Done
@@LastXWord:
  mov xcx, [xcx + xdx - sizeof(XWORD)]                  ;The last XWORD of the block
  shl edx, 3
  neg edx
  xchg xcx, xdx                                         ;cl = number of bits to be discarded
  shr xdx, cl
@@Join:
  ;The remaining BYTEs xor CRC are moved to the upper end of the register. The BYTEs = 0 in front of
  ;them don't change a CRC of 0. The unused BYTEs of the previous CRC are added at the end.
  xor xdx, xax
  shl xdx, cl
  neg ecx
  shr xax, cl
  xor ecx, ecx
  crc32 xcx, xdx
  xor eax, ecx
@@Done:
  not eax                                               ;Finish CRC calculation
  ret @ArgSize

;Less than sizeof(XWORD) BYTEs in total
align ALIGN_CODE
@@Tiny:
  test edx, edx
  jz @@Done
  mov eax, ecx
  and eax, 0FFFh
  cmp eax, 1000h - sizeof(XWORD)
  mov eax, -1
  ja @@LastXWord                                        ;Don't touch the following page
  mov xcx, [xcx]
  shl edx, 3
  neg edx
  xchg xcx, xdx
  jmp @@Join

;3 parts at the same time
align ALIGN_CODE
@@Parts:
if TARGET_BITNESS eq 32
  push ebx
  push esi
  push edi
endif
  sub edx, 3*LARGE_PART
  jb @F
@@Large:
  Calc3Parts LARGE_PART, ShiftTableL
  sub edx, 3*LARGE_PART
  jae @@Large
@@:
  add edx, 3*LARGE_PART
  sub edx, 3*SMALL_PART
  jb @F
@@Small:
  Calc3Parts SMALL_PART, ShiftTableS
  sub edx, 3*SMALL_PART
  jae @@Small
@@:
  add edx, 3*SMALL_PART
if TARGET_BITNESS eq 32
  pop edi
  pop esi
  pop ebx
endif
  jmp @@Rest
ProcName endp

OPTION PROC:DEFAULT
