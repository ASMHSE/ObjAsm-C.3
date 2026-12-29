; ==================================================================================================
; Title:      HnsecsToDate_X.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2023
;               - Initial release.
;             Version C.1.1, December 2026
;               - Own calculation instead of FileTimeToSystemTime.
; ==================================================================================================


% include &ObjMemPath&Common\HnsecsMacros_X.inc

; --------------------------------------------------------------------------------------------------
; Procedure:  HnsecsToDate
; Purpose:    Convert hecto-nano-seconds into DTL_DATE information.
; Arguments:  Arg1: -> DTL_DATE
;             Arg2: -> hecto-nano-seconds
; Return:     eax = TRUE if succeeded, otherwise FALSE.

if TARGET_BITNESS eq 32
  @ArgSize equ 8                                        ;Stack space of the arguments
else
  @ArgSize equ 0
endif

OPTION PROC:NONE

.code
align ALIGN_CODE
HnsecsToDate proc pDate:PDTL_DATE, pHnsecs:PDTL_HNSECS
if TARGET_BITNESS eq 32
  push ebx
  push esi
  mov ecx, [esp + 16]                                   ;ecx -> Hnsecs
  mov esi, [esp + 12]                                   ;esi -> Destination
  mov eax, [ecx].DTL_HNSECS.dLow
  mov edx, [ecx].DTL_HNSECS.dHigh
  test edx, edx
  js @@Error
  shrd eax, edx, 14
  shr edx, 14
  mov ecx, 52734375                                     ;Hnsecs per day/2^14
  div ecx                                               ;eax = days
else
  mov rax, [rdx]
  mov r9, rcx                                           ;r9 -> Destination
  test rax, rax
  js @@Error
  mov rcx, 0A2E3FF1DE20581E3h                           ;2^103/(Hnsecs per day) + 1
  mul rcx
  shr rdx, 39                                           ;edx = days
  mov eax, edx
endif
  DaysToDate
  shl $Year, 16
  shl ecx, 16
  or $Year, CAL_GREGORIAN
  or ecx, eax
if TARGET_BITNESS eq 32
  mov DWORD ptr [esi].DTL_DATE.wCalID, ebx              ;Year and calendar
  mov DWORD ptr [esi].DTL_DATE.wMonth, ecx              ;Day and month
else
  mov DWORD ptr [r9].DTL_DATE.wCalID, r8d               ;Year and calendar
  mov DWORD ptr [r9].DTL_DATE.wMonth, ecx               ;Day and month
endif
  mov eax, TRUE
if TARGET_BITNESS eq 32
  pop esi
  pop ebx
endif
  ret @ArgSize

@@Error:                                                ;Highest bit set
  xor eax, eax
if TARGET_BITNESS eq 32
  mov [esi + 0], eax
  mov [esi + 4], eax
  pop esi
  pop ebx
else
  mov [r9 + 0], rax
endif
  ret @ArgSize
HnsecsToDate endp

OPTION PROC:DEFAULT
