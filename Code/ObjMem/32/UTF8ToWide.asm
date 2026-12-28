; ==================================================================================================
; Title:      UTF8ToWide.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.1, February 2020
;               - Initial release.
;             Version C.1.2, December 2026
;               - Replaced by UTF8ToWide_SCL, UTF8ToWide_SSE2 and UTF8ToWide_AVX2.
;                 ObjMem.inc selects one of them for the base name UTF8ToWide.
;               - Only the symbol UTF8ToWide is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; Links:      https://en.wikipedia.org/wiki/UTF-8
;             https://en.wikipedia.org/wiki/UTF-16
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

UTF8ToWide_SCL proto :PTR, :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  UTF8ToWide
; Purpose:    Convert an UTF8 byte stream to a WIDE (UTF16) string.
; Arguments:  Arg1: -> Destination WIDE buffer.
;             Arg2: -> Source UTF8 BYTE stream. Must be zero terminated.
;             Arg3: Destination buffer size in BYTEs.
; Return:     eax = Number of BYTEs written.
;             ecx = 0: succeeded
;                   1: buffer full
;                   2: conversion error
; Notes:      - The destination WIDE string is always terminated with a ZTC
;               (only if buffer size >= 2).

OPTION PROC:NONE

.code
align 16
UTF8ToWide proc p1:PTR, p2:PTR, dSize:DWORD
  jmp UTF8ToWide_SCL
UTF8ToWide endp

OPTION PROC:DEFAULT

end
