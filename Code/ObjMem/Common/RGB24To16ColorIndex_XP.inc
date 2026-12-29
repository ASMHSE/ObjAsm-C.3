; ==================================================================================================
; Title:      RGB24To16ColorIndex_XP.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, June 2022.
;               - Initial release.
;               - Bitness and platform independent code.
;             Version C.1.1, December 2026
;               - Table instead of comparisons and jumps.
; ==================================================================================================


COLOR_BLACK         equ 0x00
COLOR_BLUE          equ 0x01
COLOR_GREEN         equ 0x02
COLOR_CYAN          equ 0x03
COLOR_RED           equ 0x04
COLOR_MAGENTA       equ 0x05
COLOR_BROWN         equ 0x06
COLOR_LIGHTGRAY     equ 0x07
COLOR_DARKGRAY      equ 0x08
COLOR_LIGHTBLUE     equ 0x09
COLOR_LIGHTGREEN    equ 0x0A
COLOR_LIGHTCYAN     equ 0x0B
COLOR_LIGHTRED      equ 0x0C
COLOR_LIGHTMAGENTA  equ 0x0D
COLOR_YELLOW        equ 0x0E
COLOR_WHITE         equ 0x0F

; --------------------------------------------------------------------------------------------------
; Procedure:  RGB24To16ColorIndex
; Purpose:    Map a 24 bit RGB color to a 16 color palette index.
; Arguments:  Arg1: RGB color.
; Return:     eax = Palette index.
; Rules:
;              0   +  0   +  0    =  COLOR_BLACK
;              0   +  0   + BlHi  =  COLOR_LIGHTBLUE
;              0   +  0   + BlLo  =  COLOR_BLUE
;              0   + GrHi +  0    =  COLOR_LIGHTGREEN
;              0   + GrHi + BlHi  =  COLOR_LIGHTCYAN
;              0   + GrHi + BlLo  =  COLOR_LIGHTGREEN
;              0   + GrLo +  0    =  COLOR_GREEN
;              0   + GrLo + BlHi  =  COLOR_LIGHTBLUE
;              0   + GrLo + BlLo  =  COLOR_CYAN
;
;             RdLo +  0   +  0    =  COLOR_RED
;             RdLo +  0   + BlHi  =  COLOR_LIGHTBLUE
;             RdLo +  0   + BlLo  =  COLOR_MAGENTA
;             RdLo + GrHi +  0    =  COLOR_LIGHTGREEN
;             RdLo + GrHi + BlHi  =  COLOR_LIGHTGRAY
;             RdLo + GrHi + BlLo  =  COLOR_DARKGRAY
;             RdLo + GrLo +  0    =  COLOR_BROWN
;             RdLo + GrLo + BlHi  =  COLOR_DARKGRAY
;             RdLo + GrLo + BlLo  =  COLOR_DARKGRAY
;
;             RdHi +  0   +  0    =  COLOR_LIGHTRED
;             RdHi +  0   + BlHi  =  COLOR_LIGHTMAGENTA
;             RdHi +  0   + BlLo  =  COLOR_LIGHTMAGENTA
;             RdHi + GrHi +  0    =  COLOR_YELLOW
;             RdHi + GrHi + BlHi  =  COLOR_WHITE
;             RdHi + GrHi + BlLo  =  COLOR_LIGHTGRAY
;             RdHi + GrLo +  0    =  COLOR_BROWN
;             RdHi + GrLo + BlHi  =  COLOR_LIGHTGRAY
;             RdHi + GrLo + BlLo  =  COLOR_DARKGRAY

.const
;Index: 2 bits per color component, red = bits 0 and 1, green = bits 2 and 3, blue = bits 4 and 5
;       0 = zero, 1 = 1..7Fh, 3 = 80h..0FFh (2 is not used)
RGB24To16Table label BYTE
  BYTE COLOR_BLACK, COLOR_RED, COLOR_BLACK, COLOR_LIGHTRED
  BYTE COLOR_GREEN, COLOR_BROWN, COLOR_BLACK, COLOR_BROWN
  BYTE COLOR_BLACK, COLOR_BLACK, COLOR_BLACK, COLOR_BLACK
  BYTE COLOR_LIGHTGREEN, COLOR_LIGHTGREEN, COLOR_BLACK, COLOR_YELLOW
  BYTE COLOR_BLUE, COLOR_MAGENTA, COLOR_BLACK, COLOR_LIGHTMAGENTA
  BYTE COLOR_CYAN, COLOR_DARKGRAY, COLOR_BLACK, COLOR_DARKGRAY
  BYTE COLOR_BLACK, COLOR_BLACK, COLOR_BLACK, COLOR_BLACK
  BYTE COLOR_LIGHTGREEN, COLOR_DARKGRAY, COLOR_BLACK, COLOR_LIGHTGRAY
  BYTE COLOR_BLACK, COLOR_BLACK, COLOR_BLACK, COLOR_BLACK
  BYTE COLOR_BLACK, COLOR_BLACK, COLOR_BLACK, COLOR_BLACK
  BYTE COLOR_BLACK, COLOR_BLACK, COLOR_BLACK, COLOR_BLACK
  BYTE COLOR_BLACK, COLOR_BLACK, COLOR_BLACK, COLOR_BLACK
  BYTE COLOR_LIGHTBLUE, COLOR_LIGHTBLUE, COLOR_BLACK, COLOR_LIGHTMAGENTA
  BYTE COLOR_LIGHTBLUE, COLOR_DARKGRAY, COLOR_BLACK, COLOR_LIGHTGRAY
  BYTE COLOR_BLACK, COLOR_BLACK, COLOR_BLACK, COLOR_BLACK
  BYTE COLOR_LIGHTCYAN, COLOR_LIGHTGRAY, COLOR_BLACK, COLOR_WHITE

if TARGET_BITNESS eq 32
  @ArgSize equ 4                                        ;Stack space of the arguments
else
  @ArgSize equ 0
endif

OPTION PROC:NONE

.code
align ALIGN_CODE
RGB24To16ColorIndex proc dColor:DWORD
  ?mov ecx, [esp + 4]                                   ;ecx = RGB color
  mov eax, ecx
  and ecx, 7F7F7Fh
  and eax, 808080h                                      ;Bit 7 of the components
  add ecx, 7F7F7Fh                                      ;Bit 7 is set if one of the bits 0..6 is set
  or ecx, eax
  and ecx, 808080h                                      ;Components that are not zero
  shr eax, 6                                            ;=> bit 1
  shr ecx, 7                                            ;=> bit 0
  or eax, ecx
  mov ecx, eax
  shr ecx, 6                                            ;Green => bits 2 and 3
  or ecx, eax
  shr eax, 12                                           ;Blue => bits 4 and 5
  or eax, ecx
  and eax, 3Fh
if TARGET_BITNESS eq 64
  lea rcx, RGB24To16Table
  movzx eax, BYTE ptr [rcx + rax]
else
  movzx eax, RGB24To16Table[eax]
endif
  ret @ArgSize
RGB24To16ColorIndex endp

OPTION PROC:DEFAULT
