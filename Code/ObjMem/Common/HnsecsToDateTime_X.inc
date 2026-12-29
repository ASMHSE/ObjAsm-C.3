; ==================================================================================================
; Title:      HnsecsToDateTime_X.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2023
;               - Initial release.
;             Version C.1.1, December 2026
;               - Own calculation instead of FileTimeToSystemTime.
; ==================================================================================================


% include &ObjMemPath&Common\HnsecsMacros_X.inc

; --------------------------------------------------------------------------------------------------
; Procedure:  HnsecsToDateTime
; Purpose:    Convert hecto-nano-seconds into DTL_DATETIME information.
; Arguments:  Arg1: -> DTL_DATETIME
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
HnsecsToDateTime proc pDateTime:PDTL_DATETIME, pHnsecs:PDTL_HNSECS
if TARGET_BITNESS eq 32
  push ebx
  push esi
  mov ecx, [esp + 16]                                   ;ecx -> Hnsecs
  mov esi, [esp + 12]                                   ;esi -> Destination
  mov eax, [ecx].DTL_HNSECS.dLow
  mov edx, [ecx].DTL_HNSECS.dHigh
  test edx, edx
  js @@Error
  mov ecx, eax
  and ecx, 3FFFh                                        ;Hnsecs modulo 2^14
  push ecx
  shrd eax, edx, 14
  shr edx, 14
  mov ecx, 52734375                                     ;Hnsecs per day/2^14
  div ecx                                               ;eax = days
  pop ecx
  push eax
  mov eax, edx
  shr edx, 18
  shl eax, 14
  or eax, ecx                                           ;edx::eax = hnsecs of the day
  mov ecx, 10000
  div ecx
  MillisToTime esi + sizeof(DTL_DATE)
  pop eax
else
  mov rax, [rdx]
  mov r9, rcx                                           ;r9 -> Destination
  test rax, rax
  js @@Error
  mov r10, rax
  mov rcx, 0A2E3FF1DE20581E3h                           ;2^103/(Hnsecs per day) + 1
  mul rcx
  shr rdx, 39                                           ;edx = days
  mov eax, edx
  mov r11, rdx
  mov rcx, 864000000000                                 ;Hnsecs per day
  imul rdx, rcx
  sub r10, rdx                                          ;r10 = hnsecs of the day
  mov rax, 1844674407370956                             ;2^64/10000 + 1
  mul r10
  mov eax, edx
  MillisToTime r9 + sizeof(DTL_DATE)
  mov eax, r11d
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
  mov [esi + 8], eax
  mov [esi + 12], eax
  pop esi
  pop ebx
else
  mov [r9 + 0], rax
  mov [r9 + 8], rax
endif
  ret @ArgSize
HnsecsToDateTime endp

OPTION PROC:DEFAULT
