; ==================================================================================================
; Title:    ObjMem.inc
; Author:   G. Friedrich
; Version:  C.1.1
; Purpose:  ObjAsm library procedures and definitions.
; Notes:    Version C.1.0, October 2017
;             - Initial release.
;           Version C.1.1, November 2026
;             - MemBlock and managed string (MStr) procedures added.
;             - QueryCpuBrandStrW prototype name corrected (was QueryCpuBrandStrw).
;             - MemBlock procedures moved to the library: MemBlockAlloc, MemBlockFree, MemBlockClone.
;             - MStrFree added (alias of MemBlockFree).
;             - RegisterFileType and PathSegmentsToEnvVars procedures added.
; ==================================================================================================


xword textequ <XWORD>

;String constants
externdef bCRLF:CHRA
externdef wCRLF:CHRW
cCRLF textequ <szCRLF>
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  szCRLF textequ <bCRLF>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  szCRLF textequ <wCRLF>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

externdef bNULL:CHRA
externdef wNULL:CHRW
cNULL textequ <szNULL>
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  szNULL textequ <bNULL>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  szNULL textequ <wNULL>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

externdef bTAB:CHRA
externdef wTAB:CHRW
cTAB textequ <szTAB>
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  szTAB textequ <bTAB>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  szTAB textequ <wTAB>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

externdef bError:CHRA
externdef wError:CHRW
cError textequ <szError>
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  szError textequ <bError>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  szError textequ <wError>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif


;Memory management procedures
MemFillB_SCL proto :POINTER, :DWORD, :BYTE
MemFillB_SSE2 proto :POINTER, :DWORD, :BYTE
MemFillB_AVX proto :POINTER, :DWORD, :BYTE
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  MemFillB textequ <MemFillB_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  MemFillB textequ <MemFillB_SSE2>
else
  MemFillB textequ <MemFillB_SCL>
endif
MemFillW_SCL proto :POINTER, :DWORD, :WORD
MemFillW_SSE2 proto :POINTER, :DWORD, :WORD
MemFillW_AVX proto :POINTER, :DWORD, :WORD
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  MemFillW textequ <MemFillW_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  MemFillW textequ <MemFillW_SSE2>
else
  MemFillW textequ <MemFillW_SCL>
endif
MemClone_SCL proto :POINTER, :POINTER, :DWORD
MemClone_SSE2 proto :POINTER, :POINTER, :DWORD
MemClone_AVX proto :POINTER, :POINTER, :DWORD
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  MemClone textequ <MemClone_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  MemClone textequ <MemClone_SSE2>
else
  MemClone textequ <MemClone_SCL>
endif
MemComp_SCL proto :POINTER, :POINTER, :DWORD
MemComp_SSE2 proto :POINTER, :POINTER, :DWORD
MemComp_AVX2 proto :POINTER, :POINTER, :DWORD
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  MemComp textequ <MemComp_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  MemComp textequ <MemComp_SSE2>
else
  MemComp textequ <MemComp_SCL>
endif
MemShift_SCL proto :POINTER, :POINTER, :DWORD
MemShift_SSE2 proto :POINTER, :POINTER, :DWORD
MemShift_AVX proto :POINTER, :POINTER, :DWORD
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  MemShift textequ <MemShift_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  MemShift textequ <MemShift_SSE2>
else
  MemShift textequ <MemShift_SCL>
endif
MemSwap_SCL proto :POINTER, :POINTER, :DWORD
MemSwap_SSE2 proto :POINTER, :POINTER, :DWORD
MemSwap_AVX proto :POINTER, :POINTER, :DWORD
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  MemSwap textequ <MemSwap_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  MemSwap textequ <MemSwap_SSE2>
else
  MemSwap textequ <MemSwap_SCL>
endif
MemZero_SCL proto :POINTER, :DWORD
MemZero_SSE2 proto :POINTER, :DWORD
MemZero_AVX proto :POINTER, :DWORD
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  MemZero textequ <MemZero_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  MemZero textequ <MemZero_SSE2>
else
  MemZero textequ <MemZero_SCL>
endif


;String procedures
if TARGET_PLATFORM eq PLATFORM_WINDOWS
  BStrAlloc proto :DWORD
  StrAllocA proto :DWORD
  StrAllocW proto :DWORD
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    StrAlloc textequ <StrAllocA>
  elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
    StrAlloc textequ <StrAllocW>
  else
    echo Warning: incompatible TARGET_STR_TYPE
  endif
elseif TARGET_PLATFORM eq PLATFORM_UEFI
  StrAllocA_UEFI proto :DWORD
  StrAllocW_UEFI proto :DWORD
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    StrAlloc textequ <StrAllocA_UEFI>
  elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
    StrAlloc textequ <StrAllocW_UEFI>
  else
    echo Warning: incompatible TARGET_STR_TYPE
  endif
  StrAllocA textequ <StrAllocA_UEFI>
  StrAllocW textequ <StrAllocW_UEFI>
endif

if TARGET_PLATFORM eq PLATFORM_WINDOWS
  BStrNew_SCL proto :POINTER
  BStrNew_SSE2 proto :POINTER
  BStrNew_AVX proto :POINTER
  if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
    BStrNew textequ <BStrNew_AVX>
  elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
    BStrNew textequ <BStrNew_SSE2>
  else
    BStrNew textequ <BStrNew_SCL>
  endif
  StrNewA_SCL proto :POINTER
  StrNewA_SSE2 proto :POINTER
  StrNewA_AVX proto :POINTER
  StrNewW_SCL proto :POINTER
  StrNewW_SSE2 proto :POINTER
  StrNewW_AVX proto :POINTER
  if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
    StrNewA textequ <StrNewA_AVX>
    StrNewW textequ <StrNewW_AVX>
  elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
    StrNewA textequ <StrNewA_SSE2>
    StrNewW textequ <StrNewW_SSE2>
  else
    StrNewA textequ <StrNewA_SCL>
    StrNewW textequ <StrNewW_SCL>
  endif
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    StrNew textequ <StrNewA>
  elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
    StrNew textequ <StrNewW>
  else
    echo Warning: incompatible TARGET_STR_TYPE
  endif
elseif TARGET_PLATFORM eq PLATFORM_UEFI
  StrNewA_UEFI proto :POINTER
  StrNewW_UEFI proto :POINTER
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    StrNew textequ <StrNewA_UEFI>
  elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
    StrNew textequ <StrNewW_UEFI>
  else
    echo Warning: incompatible TARGET_STR_TYPE
  endif
  StrNewA textequ <StrNewA_UEFI>
  StrNewW textequ <StrNewW_UEFI>
endif

if TARGET_PLATFORM eq PLATFORM_WINDOWS
  BStrCNew_SCL proto :POINTER, :DWORD
  BStrCNew_SSE2 proto :POINTER, :DWORD
  BStrCNew_AVX proto :POINTER, :DWORD
  if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
    BStrCNew textequ <BStrCNew_AVX>
  elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
    BStrCNew textequ <BStrCNew_SSE2>
  else
    BStrCNew textequ <BStrCNew_SCL>
  endif
  StrCNewA_SCL proto :POINTER, :DWORD
  StrCNewA_SSE2 proto :POINTER, :DWORD
  StrCNewA_AVX2 proto :POINTER, :DWORD
  StrCNewW_SCL proto :POINTER, :DWORD
  StrCNewW_SSE2 proto :POINTER, :DWORD
  StrCNewW_AVX2 proto :POINTER, :DWORD
  if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
    StrCNewA textequ <StrCNewA_AVX2>
    StrCNewW textequ <StrCNewW_AVX2>
  elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
    StrCNewA textequ <StrCNewA_SSE2>
    StrCNewW textequ <StrCNewW_SSE2>
  else
    StrCNewA textequ <StrCNewA_SCL>
    StrCNewW textequ <StrCNewW_SCL>
  endif
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    StrCNew textequ <StrCNewA>
  elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
    StrCNew textequ <StrCNewW>
  else
    echo Warning: incompatible TARGET_STR_TYPE
  endif
elseif TARGET_PLATFORM eq PLATFORM_UEFI
  StrCNewA_UEFI proto :POINTER, :DWORD
  StrCNewW_UEFI proto :POINTER, :DWORD
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    StrCNew textequ <StrCNewA_UEFI>
  elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
    StrCNew textequ <StrCNewW_UEFI>
  else
    echo Warning: incompatible TARGET_STR_TYPE
  endif
  StrCNewA textequ <StrCNewA_UEFI>
  StrCNewW textequ <StrCNewW_UEFI>
endif

if TARGET_PLATFORM eq PLATFORM_WINDOWS
  BStrDispose proto :POINTER
  StrDispose proto :POINTER
  StrDisposeA textequ <StrDispose>
  StrDisposeW textequ <StrDispose>
elseif TARGET_PLATFORM eq PLATFORM_UEFI
  StrDispose_UEFI proto :POINTER
  StrDispose textequ <StrDispose_UEFI>
  StrDisposeA textequ <StrDispose_UEFI>
  StrDisposeW textequ <StrDispose_UEFI>
endif

BStrLength proto :POINTER
StrLengthA_SCL proto :POINTER
StrLengthA_SSE2 proto :POINTER
StrLengthA_AVX proto :POINTER
StrLengthA_AVX2 proto :POINTER
StrLengthW_SCL proto :POINTER
StrLengthW_SSE2 proto :POINTER
StrLengthW_AVX proto :POINTER
StrLengthW_AVX2 proto :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrLengthA textequ <StrLengthA_AVX2>
  StrLengthW textequ <StrLengthW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  StrLengthA textequ <StrLengthA_AVX>
  StrLengthW textequ <StrLengthW_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrLengthA textequ <StrLengthA_SSE2>
  StrLengthW textequ <StrLengthW_SSE2>
else
  StrLengthA textequ <StrLengthA_SCL>
  StrLengthW textequ <StrLengthW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrLength textequ <StrLengthA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrLength textequ <StrLengthW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrSize proto :POINTER
StrSizeA_SCL proto :POINTER
StrSizeA_SSE2 proto :POINTER
StrSizeA_AVX proto :POINTER
StrSizeA_AVX2 proto :POINTER
StrSizeW_SCL proto :POINTER
StrSizeW_SSE2 proto :POINTER
StrSizeW_AVX proto :POINTER
StrSizeW_AVX2 proto :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrSizeA textequ <StrSizeA_AVX2>
  StrSizeW textequ <StrSizeW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  StrSizeA textequ <StrSizeA_AVX>
  StrSizeW textequ <StrSizeW_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrSizeA textequ <StrSizeA_SSE2>
  StrSizeW textequ <StrSizeW_SSE2>
else
  StrSizeA textequ <StrSizeA_SCL>
  StrSizeW textequ <StrSizeW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrSize textequ <StrSizeA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrSize textequ <StrSizeW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

StrCLengthA_SCL proto :POINTER, :DWORD
StrCLengthA_SSE2 proto :POINTER, :DWORD
StrCLengthA_AVX2 proto :POINTER, :DWORD
StrCLengthW_SCL proto :POINTER, :DWORD
StrCLengthW_SSE2 proto :POINTER, :DWORD
StrCLengthW_AVX2 proto :POINTER, :DWORD
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrCLengthA textequ <StrCLengthA_AVX2>
  StrCLengthW textequ <StrCLengthW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrCLengthA textequ <StrCLengthA_SSE2>
  StrCLengthW textequ <StrCLengthW_SSE2>
else
  StrCLengthA textequ <StrCLengthA_SCL>
  StrCLengthW textequ <StrCLengthW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrCLength textequ <StrCLengthA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrCLength textequ <StrCLengthW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStr2NewStrA proto :POINTER
BStr2NewStrW_SCL proto :POINTER
BStr2NewStrW_SSE2 proto :POINTER
BStr2NewStrW_AVX proto :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  BStr2NewStrW textequ <BStr2NewStrW_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  BStr2NewStrW textequ <BStr2NewStrW_SSE2>
else
  BStr2NewStrW textequ <BStr2NewStrW_SCL>
endif
StrA2NewBStr_SCL proto :POINTER
StrA2NewBStr_SSE2 proto :POINTER
StrA2NewBStr_AVX proto :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  StrA2NewBStr textequ <StrA2NewBStr_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrA2NewBStr textequ <StrA2NewBStr_SSE2>
else
  StrA2NewBStr textequ <StrA2NewBStr_SCL>
endif
StrW2NewBStr_SCL proto :POINTER
StrW2NewBStr_SSE2 proto :POINTER
StrW2NewBStr_AVX proto :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  StrW2NewBStr textequ <StrW2NewBStr_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrW2NewBStr textequ <StrW2NewBStr_SSE2>
else
  StrW2NewBStr textequ <StrW2NewBStr_SCL>
endif
StrA2NewStrW_SCL proto :POINTER
StrA2NewStrW_SSE2 proto :POINTER
StrA2NewStrW_AVX proto :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  StrA2NewStrW textequ <StrA2NewStrW_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrA2NewStrW textequ <StrA2NewStrW_SSE2>
else
  StrA2NewStrW textequ <StrA2NewStrW_SCL>
endif
StrW2NewStrA_SCL proto :POINTER
StrW2NewStrA_SSE2 proto :POINTER
StrW2NewStrA_AVX proto :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  StrW2NewStrA textequ <StrW2NewStrA_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrW2NewStrA textequ <StrW2NewStrA_SSE2>
else
  StrW2NewStrA textequ <StrW2NewStrA_SCL>
endif

if TARGET_STR_TYPE eq STR_TYPE_ANSI
  Str2NewBStr textequ <StrA2NewBStr>
  BStr2NewStr textequ <BStr2NewStrA>
else
  Str2NewBStr textequ <StrW2NewBStr>
  BStr2NewStr textequ <BStr2NewStrW>
endif

BStrEnd proto :POINTER
StrEndA_SCL proto :POINTER
StrEndA_SSE2 proto :POINTER
StrEndA_AVX2 proto :POINTER
StrEndW_SCL proto :POINTER
StrEndW_SSE2 proto :POINTER
StrEndW_AVX2 proto :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrEndA textequ <StrEndA_AVX2>
  StrEndW textequ <StrEndW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrEndA textequ <StrEndA_SSE2>
  StrEndW textequ <StrEndW_SSE2>
else
  StrEndA textequ <StrEndA_SCL>
  StrEndW textequ <StrEndW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrEnd textequ <StrEndA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrEnd textequ <StrEndW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrMove_SCL proto :POINTER, :POINTER, :DWORD
BStrMove_SSE2 proto :POINTER, :POINTER, :DWORD
BStrMove_AVX proto :POINTER, :POINTER, :DWORD
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  BStrMove textequ <BStrMove_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  BStrMove textequ <BStrMove_SSE2>
else
  BStrMove textequ <BStrMove_SCL>
endif
StrMoveA textequ <MemShift>
StrMoveW_SCL proto :POINTER, :POINTER, :DWORD
StrMoveW_SSE2 proto :POINTER, :POINTER, :DWORD
StrMoveW_AVX proto :POINTER, :POINTER, :DWORD
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  StrMoveW textequ <StrMoveW_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrMoveW textequ <StrMoveW_SSE2>
else
  StrMoveW textequ <StrMoveW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrMove textequ <StrMoveA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrMove textequ <StrMoveW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrCopy_SCL proto :POINTER, :POINTER
BStrCopy_SSE2 proto :POINTER, :POINTER
BStrCopy_AVX proto :POINTER, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  BStrCopy textequ <BStrCopy_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  BStrCopy textequ <BStrCopy_SSE2>
else
  BStrCopy textequ <BStrCopy_SCL>
endif
StrCopyA_SCL proto :POINTER, :POINTER
StrCopyA_SSE2 proto :POINTER, :POINTER
StrCopyA_AVX proto :POINTER, :POINTER
StrCopyW_SCL proto :POINTER, :POINTER
StrCopyW_SSE2 proto :POINTER, :POINTER
StrCopyW_AVX proto :POINTER, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  StrCopyA textequ <StrCopyA_AVX>
  StrCopyW textequ <StrCopyW_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrCopyA textequ <StrCopyA_SSE2>
  StrCopyW textequ <StrCopyW_SSE2>
else
  StrCopyA textequ <StrCopyA_SCL>
  StrCopyW textequ <StrCopyW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrCopy textequ <StrCopyA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrCopy textequ <StrCopyW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrECopy_SCL proto :POINTER, :POINTER
BStrECopy_SSE2 proto :POINTER, :POINTER
BStrECopy_AVX proto :POINTER, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  BStrECopy textequ <BStrECopy_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  BStrECopy textequ <BStrECopy_SSE2>
else
  BStrECopy textequ <BStrECopy_SCL>
endif
StrECopyA_SCL proto :POINTER, :POINTER
StrECopyA_SSE2 proto :POINTER, :POINTER
StrECopyA_AVX proto :POINTER, :POINTER
StrECopyW_SCL proto :POINTER, :POINTER
StrECopyW_SSE2 proto :POINTER, :POINTER
StrECopyW_AVX proto :POINTER, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  StrECopyA textequ <StrECopyA_AVX>
  StrECopyW textequ <StrECopyW_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrECopyA textequ <StrECopyA_SSE2>
  StrECopyW textequ <StrECopyW_SSE2>
else
  StrECopyA textequ <StrECopyA_SCL>
  StrECopyW textequ <StrECopyW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrECopy textequ <StrECopyA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrECopy textequ <StrECopyW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrCECopy_SCL proto :POINTER, :POINTER, :DWORD
BStrCECopy_SSE2 proto :POINTER, :POINTER, :DWORD
BStrCECopy_AVX proto :POINTER, :POINTER, :DWORD
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  BStrCECopy textequ <BStrCECopy_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  BStrCECopy textequ <BStrCECopy_SSE2>
else
  BStrCECopy textequ <BStrCECopy_SCL>
endif
StrCECopyA_SCL proto :POINTER, :POINTER, :DWORD
StrCECopyA_SSE2 proto :POINTER, :POINTER, :DWORD
StrCECopyA_AVX2 proto :POINTER, :POINTER, :DWORD
StrCECopyW_SCL proto :POINTER, :POINTER, :DWORD
StrCECopyW_SSE2 proto :POINTER, :POINTER, :DWORD
StrCECopyW_AVX2 proto :POINTER, :POINTER, :DWORD
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrCECopyA textequ <StrCECopyA_AVX2>
  StrCECopyW textequ <StrCECopyW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrCECopyA textequ <StrCECopyA_SSE2>
  StrCECopyW textequ <StrCECopyW_SSE2>
else
  StrCECopyA textequ <StrCECopyA_SCL>
  StrCECopyW textequ <StrCECopyW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrCECopy textequ <StrCECopyA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrCECopy textequ <StrCECopyW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrCCopy textequ <BStrCECopy>
StrCCopyA_SCL proto :POINTER, :POINTER, :DWORD
StrCCopyA_SSE2 proto :POINTER, :POINTER, :DWORD
StrCCopyA_AVX2 proto :POINTER, :POINTER, :DWORD
StrCCopyW_SCL proto :POINTER, :POINTER, :DWORD
StrCCopyW_SSE2 proto :POINTER, :POINTER, :DWORD
StrCCopyW_AVX2 proto :POINTER, :POINTER, :DWORD
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrCCopyA textequ <StrCCopyA_AVX2>
  StrCCopyW textequ <StrCCopyW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrCCopyA textequ <StrCCopyA_SSE2>
  StrCCopyW textequ <StrCCopyW_SSE2>
else
  StrCCopyA textequ <StrCCopyA_SCL>
  StrCCopyW textequ <StrCCopyW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrCCopy textequ <StrCCopyA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrCCopy textequ <StrCCopyW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrCat_SCL proto :POINTER, :POINTER
BStrCat_SSE2 proto :POINTER, :POINTER
BStrCat_AVX proto :POINTER, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  BStrCat textequ <BStrCat_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  BStrCat textequ <BStrCat_SSE2>
else
  BStrCat textequ <BStrCat_SCL>
endif
StrCatA_SCL proto :POINTER, :POINTER
StrCatA_SSE2 proto :POINTER, :POINTER
StrCatA_AVX proto :POINTER, :POINTER
StrCatW_SCL proto :POINTER, :POINTER
StrCatW_SSE2 proto :POINTER, :POINTER
StrCatW_AVX proto :POINTER, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  StrCatA textequ <StrCatA_AVX>
  StrCatW textequ <StrCatW_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrCatA textequ <StrCatA_SSE2>
  StrCatW textequ <StrCatW_SSE2>
else
  StrCatA textequ <StrCatA_SCL>
  StrCatW textequ <StrCatW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrCat textequ <StrCatA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrCat textequ <StrCatW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrCatChar proto :POINTER, :CHRW
StrCatCharA_SCL proto :POINTER, :CHRA
StrCatCharA_SSE2 proto :POINTER, :CHRA
StrCatCharA_AVX2 proto :POINTER, :CHRA
StrCatCharW_SCL proto :POINTER, :CHRW
StrCatCharW_SSE2 proto :POINTER, :CHRW
StrCatCharW_AVX2 proto :POINTER, :CHRW
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrCatCharA textequ <StrCatCharA_AVX2>
  StrCatCharW textequ <StrCatCharW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrCatCharA textequ <StrCatCharA_SSE2>
  StrCatCharW textequ <StrCatCharW_SSE2>
else
  StrCatCharA textequ <StrCatCharA_SCL>
  StrCatCharW textequ <StrCatCharW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrCatChar textequ <StrCatCharA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrCatChar textequ <StrCatCharW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrECatChar proto :POINTER, :CHRW
StrECatCharA_SCL proto :POINTER, :CHRA
StrECatCharA_SSE2 proto :POINTER, :CHRA
StrECatCharA_AVX2 proto :POINTER, :CHRA
StrECatCharW_SCL proto :POINTER, :CHRW
StrECatCharW_SSE2 proto :POINTER, :CHRW
StrECatCharW_AVX2 proto :POINTER, :CHRW
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrECatCharA textequ <StrECatCharA_AVX2>
  StrECatCharW textequ <StrECatCharW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrECatCharA textequ <StrECatCharA_SSE2>
  StrECatCharW textequ <StrECatCharW_SSE2>
else
  StrECatCharA textequ <StrECatCharA_SCL>
  StrECatCharW textequ <StrECatCharW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrECatChar textequ <StrECatCharA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrECatChar textequ <StrECatCharW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrCCatChar proto :POINTER, :CHRW, :DWORD
StrCCatCharA_SCL proto :POINTER, :CHRA, :DWORD
StrCCatCharA_SSE2 proto :POINTER, :CHRA, :DWORD
StrCCatCharA_AVX2 proto :POINTER, :CHRA, :DWORD
StrCCatCharW_SCL proto :POINTER, :CHRW, :DWORD
StrCCatCharW_SSE2 proto :POINTER, :CHRW, :DWORD
StrCCatCharW_AVX2 proto :POINTER, :CHRW, :DWORD
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrCCatCharA textequ <StrCCatCharA_AVX2>
  StrCCatCharW textequ <StrCCatCharW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrCCatCharA textequ <StrCCatCharA_SSE2>
  StrCCatCharW textequ <StrCCatCharW_SSE2>
else
  StrCCatCharA textequ <StrCCatCharA_SCL>
  StrCCatCharW textequ <StrCCatCharW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrCCatChar textequ <StrCCatCharA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrCCatChar textequ <StrCCatCharW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrECat_SCL proto :POINTER, :POINTER
BStrECat_SSE2 proto :POINTER, :POINTER
BStrECat_AVX proto :POINTER, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  BStrECat textequ <BStrECat_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  BStrECat textequ <BStrECat_SSE2>
else
  BStrECat textequ <BStrECat_SCL>
endif
StrECatA_SCL proto :POINTER, :POINTER
StrECatA_SSE2 proto :POINTER, :POINTER
StrECatA_AVX proto :POINTER, :POINTER
StrECatW_SCL proto :POINTER, :POINTER
StrECatW_SSE2 proto :POINTER, :POINTER
StrECatW_AVX proto :POINTER, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  StrECatA textequ <StrECatA_AVX>
  StrECatW textequ <StrECatW_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrECatA textequ <StrECatA_SSE2>
  StrECatW textequ <StrECatW_SSE2>
else
  StrECatA textequ <StrECatA_SCL>
  StrECatW textequ <StrECatW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrECat textequ <StrECatA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrECat textequ <StrECatW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrCCat_SCL proto :POINTER, :POINTER, :DWORD
BStrCCat_SSE2 proto :POINTER, :POINTER, :DWORD
BStrCCat_AVX proto :POINTER, :POINTER, :DWORD
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  BStrCCat textequ <BStrCCat_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  BStrCCat textequ <BStrCCat_SSE2>
else
  BStrCCat textequ <BStrCCat_SCL>
endif
StrCCatA_SCL proto :POINTER, :POINTER, :DWORD
StrCCatA_SSE2 proto :POINTER, :POINTER, :DWORD
StrCCatA_AVX2 proto :POINTER, :POINTER, :DWORD
StrCCatW_SCL proto :POINTER, :POINTER, :DWORD
StrCCatW_SSE2 proto :POINTER, :POINTER, :DWORD
StrCCatW_AVX2 proto :POINTER, :POINTER, :DWORD
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrCCatA textequ <StrCCatA_AVX2>
  StrCCatW textequ <StrCCatW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrCCatA textequ <StrCCatA_SSE2>
  StrCCatW textequ <StrCCatW_SSE2>
else
  StrCCatA textequ <StrCCatA_SCL>
  StrCCatW textequ <StrCCatW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrCCat textequ <StrCCatA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrCCat textequ <StrCCatW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrCECat_SCL proto :POINTER, :POINTER, :DWORD
BStrCECat_SSE2 proto :POINTER, :POINTER, :DWORD
BStrCECat_AVX proto :POINTER, :POINTER, :DWORD
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  BStrCECat textequ <BStrCECat_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  BStrCECat textequ <BStrCECat_SSE2>
else
  BStrCECat textequ <BStrCECat_SCL>
endif
StrCECatA_SCL proto :POINTER, :POINTER, :DWORD
StrCECatA_SSE2 proto :POINTER, :POINTER, :DWORD
StrCECatA_AVX2 proto :POINTER, :POINTER, :DWORD
StrCECatW_SCL proto :POINTER, :POINTER, :DWORD
StrCECatW_SSE2 proto :POINTER, :POINTER, :DWORD
StrCECatW_AVX2 proto :POINTER, :POINTER, :DWORD
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrCECatA textequ <StrCECatA_AVX2>
  StrCECatW textequ <StrCECatW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrCECatA textequ <StrCECatA_SSE2>
  StrCECatW textequ <StrCECatW_SSE2>
else
  StrCECatA textequ <StrCECatA_SCL>
  StrCECatW textequ <StrCECatW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrCECat textequ <StrCECatA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrCECat textequ <StrCECatW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrComp_SCL proto :POINTER, :POINTER
BStrComp_SSE2 proto :POINTER, :POINTER
BStrComp_AVX2 proto :POINTER, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  BStrComp textequ <BStrComp_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  BStrComp textequ <BStrComp_SSE2>
else
  BStrComp textequ <BStrComp_SCL>
endif

StrCompA_SCL proto :POINTER, :POINTER
StrCompA_SSE2 proto :POINTER, :POINTER
StrCompA_AVX2 proto :POINTER, :POINTER
StrCompW_SCL proto :POINTER, :POINTER
StrCompW_SSE2 proto :POINTER, :POINTER
StrCompW_AVX2 proto :POINTER, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrCompA textequ <StrCompA_AVX2>
  StrCompW textequ <StrCompW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrCompA textequ <StrCompA_SSE2>
  StrCompW textequ <StrCompW_SSE2>
else
  StrCompA textequ <StrCompA_SCL>
  StrCompW textequ <StrCompW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrComp textequ <StrCompA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrComp textequ <StrCompW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrCComp textequ <StrCCompW>
StrCCompA_SCL proto :POINTER, :POINTER, :DWORD
StrCCompA_SSE2 proto :POINTER, :POINTER, :DWORD
StrCCompA_AVX2 proto :POINTER, :POINTER, :DWORD
StrCCompW_SCL proto :POINTER, :POINTER, :DWORD
StrCCompW_SSE2 proto :POINTER, :POINTER, :DWORD
StrCCompW_AVX2 proto :POINTER, :POINTER, :DWORD
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrCCompA textequ <StrCCompA_AVX2>
  StrCCompW textequ <StrCCompW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrCCompA textequ <StrCCompA_SSE2>
  StrCCompW textequ <StrCCompW_SSE2>
else
  StrCCompA textequ <StrCCompA_SCL>
  StrCCompW textequ <StrCCompW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrCComp textequ <StrCCompA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrCComp textequ <StrCCompW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrIComp textequ <StrICompW>
StrICompA_SCL proto :POINTER, :POINTER
StrICompA_SSE2 proto :POINTER, :POINTER
StrICompA_AVX2 proto :POINTER, :POINTER
StrICompW_SCL proto :POINTER, :POINTER
StrICompW_SSE2 proto :POINTER, :POINTER
StrICompW_AVX2 proto :POINTER, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrICompA textequ <StrICompA_AVX2>
  StrICompW textequ <StrICompW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrICompA textequ <StrICompA_SSE2>
  StrICompW textequ <StrICompW_SSE2>
else
  StrICompA textequ <StrICompA_SCL>
  StrICompW textequ <StrICompW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrIComp textequ <StrICompA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrIComp textequ <StrICompW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrCIComp textequ <StrCICompW>
StrCICompA_SCL proto :POINTER, :POINTER, :DWORD
StrCICompA_SSE2 proto :POINTER, :POINTER, :DWORD
StrCICompA_AVX2 proto :POINTER, :POINTER, :DWORD
StrCICompW_SCL proto :POINTER, :POINTER, :DWORD
StrCICompW_SSE2 proto :POINTER, :POINTER, :DWORD
StrCICompW_AVX2 proto :POINTER, :POINTER, :DWORD
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrCICompA textequ <StrCICompA_AVX2>
  StrCICompW textequ <StrCICompW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrCICompA textequ <StrCICompA_SSE2>
  StrCICompW textequ <StrCICompW_SSE2>
else
  StrCICompA textequ <StrCICompA_SCL>
  StrCICompW textequ <StrCICompW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrCIComp textequ <StrCICompA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrCIComp textequ <StrCICompW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrLScan textequ <StrLScanW>
StrLScanA_SCL proto :POINTER, :CHRA
StrLScanA_SSE2 proto :POINTER, :CHRA
StrLScanA_AVX2 proto :POINTER, :CHRA
StrLScanW_SCL proto :POINTER, :CHRW
StrLScanW_SSE2 proto :POINTER, :CHRW
StrLScanW_AVX2 proto :POINTER, :CHRW
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrLScanA textequ <StrLScanA_AVX2>
  StrLScanW textequ <StrLScanW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrLScanA textequ <StrLScanA_SSE2>
  StrLScanW textequ <StrLScanW_SSE2>
else
  StrLScanA textequ <StrLScanA_SCL>
  StrLScanW textequ <StrLScanW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrLScan textequ <StrLScanA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrLScan textequ <StrLScanW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrRScan textequ <StrRScanW>
StrRScanA_SCL proto :POINTER, :CHRA
StrRScanA_SSE2 proto :POINTER, :CHRA
StrRScanA_AVX2 proto :POINTER, :CHRA
StrRScanW_SCL proto :POINTER, :CHRW
StrRScanW_SSE2 proto :POINTER, :CHRW
StrRScanW_AVX2 proto :POINTER, :CHRW
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrRScanA textequ <StrRScanA_AVX2>
  StrRScanW textequ <StrRScanW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrRScanA textequ <StrRScanA_SSE2>
  StrRScanW textequ <StrRScanW_SSE2>
else
  StrRScanA textequ <StrRScanA_SCL>
  StrRScanW textequ <StrRScanW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrRScan textequ <StrRScanA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrRScan textequ <StrRScanW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrCScan_SCL proto :POINTER, :DWORD, :CHRW
BStrCScan_SSE2 proto :POINTER, :DWORD, :CHRW
BStrCScan_AVX2 proto :POINTER, :DWORD, :CHRW
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  BStrCScan textequ <BStrCScan_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  BStrCScan textequ <BStrCScan_SSE2>
else
  BStrCScan textequ <BStrCScan_SCL>
endif
StrCScanA_SCL proto :POINTER, :DWORD, :CHRA
StrCScanA_SSE2 proto :POINTER, :DWORD, :CHRA
StrCScanA_AVX2 proto :POINTER, :DWORD, :CHRA
StrCScanW_SCL proto :POINTER, :DWORD, :CHRW
StrCScanW_SSE2 proto :POINTER, :DWORD, :CHRW
StrCScanW_AVX2 proto :POINTER, :DWORD, :CHRW
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrCScanA textequ <StrCScanA_AVX2>
  StrCScanW textequ <StrCScanW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrCScanA textequ <StrCScanA_SSE2>
  StrCScanW textequ <StrCScanW_SSE2>
else
  StrCScanA textequ <StrCScanA_SCL>
  StrCScanW textequ <StrCScanW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrCScan textequ <StrCScanA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrCScan textequ <StrCScanW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrPos textequ <StrPosW>
StrPosA_SCL proto :POINTER, :POINTER
StrPosA_SSE2 proto :POINTER, :POINTER
StrPosA_AVX2 proto :POINTER, :POINTER
StrPosW_SCL proto :POINTER, :POINTER
StrPosW_SSE2 proto :POINTER, :POINTER
StrPosW_AVX2 proto :POINTER, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrPosA textequ <StrPosA_AVX2>
  StrPosW textequ <StrPosW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrPosA textequ <StrPosA_SSE2>
  StrPosW textequ <StrPosW_SSE2>
else
  StrPosA textequ <StrPosA_SCL>
  StrPosW textequ <StrPosW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrPos textequ <StrPosA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrPos textequ <StrPosW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrCPos textequ <StrCPosW>
StrCPosA_SCL proto :POINTER, :POINTER, :DWORD
StrCPosA_SSE2 proto :POINTER, :POINTER, :DWORD
StrCPosA_AVX2 proto :POINTER, :POINTER, :DWORD
StrCPosW_SCL proto :POINTER, :POINTER, :DWORD
StrCPosW_SSE2 proto :POINTER, :POINTER, :DWORD
StrCPosW_AVX2 proto :POINTER, :POINTER, :DWORD
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrCPosA textequ <StrCPosA_AVX2>
  StrCPosW textequ <StrCPosW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrCPosA textequ <StrCPosA_SSE2>
  StrCPosW textequ <StrCPosW_SSE2>
else
  StrCPosA textequ <StrCPosA_SCL>
  StrCPosW textequ <StrCPosW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrCPos textequ <StrCPosA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrCPos textequ <StrCPosW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrFillChr_SCL proto :POINTER, :DWORD, :CHRW
BStrFillChr_SSE2 proto :POINTER, :DWORD, :CHRW
BStrFillChr_AVX proto :POINTER, :DWORD, :CHRW
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  BStrFillChr textequ <BStrFillChr_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  BStrFillChr textequ <BStrFillChr_SSE2>
else
  BStrFillChr textequ <BStrFillChr_SCL>
endif

StrFillChrA_SCL proto :POINTER, :DWORD, :CHRA
StrFillChrA_SSE2 proto :POINTER, :DWORD, :CHRA
StrFillChrA_AVX proto :POINTER, :DWORD, :CHRA
StrFillChrW_SCL proto :POINTER, :DWORD, :CHRW
StrFillChrW_SSE2 proto :POINTER, :DWORD, :CHRW
StrFillChrW_AVX proto :POINTER, :DWORD, :CHRW
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  StrFillChrA textequ <StrFillChrA_AVX>
  StrFillChrW textequ <StrFillChrW_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrFillChrA textequ <StrFillChrA_SSE2>
  StrFillChrW textequ <StrFillChrW_SSE2>
else
  StrFillChrA textequ <StrFillChrA_SCL>
  StrFillChrW textequ <StrFillChrW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrFillChr textequ <StrFillChrA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrFillChr textequ <StrFillChrW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrFilter textequ <StrFilterW>
StrFilterA proto :POINTER, :POINTER
StrFilterW proto :POINTER, :POINTER
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrFilter textequ <StrFilterA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrFilter textequ <StrFilterW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrIFilter textequ <StrIFilterW>
StrIFilterA proto :POINTER, :POINTER
StrIFilterW proto :POINTER, :POINTER
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrIFilter textequ <StrIFilterA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrIFilter textequ <StrIFilterW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrLRTrim_SCL proto :POINTER, :POINTER
BStrLRTrim_SSE2 proto :POINTER, :POINTER
BStrLRTrim_AVX2 proto :POINTER, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  BStrLRTrim textequ <BStrLRTrim_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  BStrLRTrim textequ <BStrLRTrim_SSE2>
else
  BStrLRTrim textequ <BStrLRTrim_SCL>
endif
StrLRTrimA_SCL proto :POINTER, :POINTER
StrLRTrimA_SSE2 proto :POINTER, :POINTER
StrLRTrimA_AVX2 proto :POINTER, :POINTER
StrLRTrimW_SCL proto :POINTER, :POINTER
StrLRTrimW_SSE2 proto :POINTER, :POINTER
StrLRTrimW_AVX2 proto :POINTER, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrLRTrimA textequ <StrLRTrimA_AVX2>
  StrLRTrimW textequ <StrLRTrimW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrLRTrimA textequ <StrLRTrimA_SSE2>
  StrLRTrimW textequ <StrLRTrimW_SSE2>
else
  StrLRTrimA textequ <StrLRTrimA_SCL>
  StrLRTrimW textequ <StrLRTrimW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrLRTrim textequ <StrLRTrimA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrLRTrim textequ <StrLRTrimW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrLTrim_SCL proto :POINTER, :POINTER
BStrLTrim_SSE2 proto :POINTER, :POINTER
BStrLTrim_AVX2 proto :POINTER, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  BStrLTrim textequ <BStrLTrim_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  BStrLTrim textequ <BStrLTrim_SSE2>
else
  BStrLTrim textequ <BStrLTrim_SCL>
endif
StrLTrimA_SCL proto :POINTER, :POINTER
StrLTrimA_SSE2 proto :POINTER, :POINTER
StrLTrimA_AVX2 proto :POINTER, :POINTER
StrLTrimW_SCL proto :POINTER, :POINTER
StrLTrimW_SSE2 proto :POINTER, :POINTER
StrLTrimW_AVX2 proto :POINTER, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrLTrimA textequ <StrLTrimA_AVX2>
  StrLTrimW textequ <StrLTrimW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrLTrimA textequ <StrLTrimA_SSE2>
  StrLTrimW textequ <StrLTrimW_SSE2>
else
  StrLTrimA textequ <StrLTrimA_SCL>
  StrLTrimW textequ <StrLTrimW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrLTrim textequ <StrLTrimA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrLTrim textequ <StrLTrimW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrRTrim_SCL proto :POINTER, :POINTER
BStrRTrim_SSE2 proto :POINTER, :POINTER
BStrRTrim_AVX2 proto :POINTER, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  BStrRTrim textequ <BStrRTrim_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  BStrRTrim textequ <BStrRTrim_SSE2>
else
  BStrRTrim textequ <BStrRTrim_SCL>
endif
StrRTrimA_SCL proto :POINTER, :POINTER
StrRTrimA_SSE2 proto :POINTER, :POINTER
StrRTrimA_AVX2 proto :POINTER, :POINTER
StrRTrimW_SCL proto :POINTER, :POINTER
StrRTrimW_SSE2 proto :POINTER, :POINTER
StrRTrimW_AVX2 proto :POINTER, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrRTrimA textequ <StrRTrimA_AVX2>
  StrRTrimW textequ <StrRTrimW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrRTrimA textequ <StrRTrimA_SSE2>
  StrRTrimW textequ <StrRTrimW_SSE2>
else
  StrRTrimA textequ <StrRTrimA_SCL>
  StrRTrimW textequ <StrRTrimW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrRTrim textequ <StrRTrimA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrRTrim textequ <StrRTrimW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrUpper textequ <StrUpperW>
StrUpperA_SCL proto :POINTER
StrUpperA_SSE2 proto :POINTER
StrUpperA_AVX2 proto :POINTER
StrUpperW_SCL proto :POINTER
StrUpperW_SSE2 proto :POINTER
StrUpperW_AVX2 proto :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrUpperA textequ <StrUpperA_AVX2>
  StrUpperW textequ <StrUpperW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrUpperA textequ <StrUpperA_SSE2>
  StrUpperW textequ <StrUpperW_SSE2>
else
  StrUpperA textequ <StrUpperA_SCL>
  StrUpperW textequ <StrUpperW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrUpper textequ <StrUpperA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrUpper textequ <StrUpperW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrLower textequ <StrLowerW>
StrLowerA_SCL proto :POINTER
StrLowerA_SSE2 proto :POINTER
StrLowerA_AVX2 proto :POINTER
StrLowerW_SCL proto :POINTER
StrLowerW_SSE2 proto :POINTER
StrLowerW_AVX2 proto :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrLowerA textequ <StrLowerA_AVX2>
  StrLowerW textequ <StrLowerW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrLowerA textequ <StrLowerA_SSE2>
  StrLowerW textequ <StrLowerW_SSE2>
else
  StrLowerA textequ <StrLowerA_SCL>
  StrLowerW textequ <StrLowerW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrLower textequ <StrLowerA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrLower textequ <StrLowerW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrReplace proto :POINTER, :POINTER
StrReplaceA proto :POINTER, :POINTER
StrReplaceW proto :POINTER, :POINTER
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrReplace textequ <StrReplaceA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrReplace textequ <StrReplaceW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrReplaceWithCopy_SCL proto :POINTER, :POINTER
BStrReplaceWithCopy_SSE2 proto :POINTER, :POINTER
BStrReplaceWithCopy_AVX proto :POINTER, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  BStrReplaceWithCopy textequ <BStrReplaceWithCopy_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  BStrReplaceWithCopy textequ <BStrReplaceWithCopy_SSE2>
else
  BStrReplaceWithCopy textequ <BStrReplaceWithCopy_SCL>
endif
StrReplaceWithCopyA_SCL proto :POINTER, :POINTER
StrReplaceWithCopyA_SSE2 proto :POINTER, :POINTER
StrReplaceWithCopyA_AVX proto :POINTER, :POINTER
StrReplaceWithCopyW_SCL proto :POINTER, :POINTER
StrReplaceWithCopyW_SSE2 proto :POINTER, :POINTER
StrReplaceWithCopyW_AVX proto :POINTER, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  StrReplaceWithCopyA textequ <StrReplaceWithCopyA_AVX>
  StrReplaceWithCopyW textequ <StrReplaceWithCopyW_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrReplaceWithCopyA textequ <StrReplaceWithCopyA_SSE2>
  StrReplaceWithCopyW textequ <StrReplaceWithCopyW_SSE2>
else
  StrReplaceWithCopyA textequ <StrReplaceWithCopyA_SCL>
  StrReplaceWithCopyW textequ <StrReplaceWithCopyW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrReplaceWithCopy textequ <StrReplaceWithCopyA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrReplaceWithCopy textequ <StrReplaceWithCopyW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrTitle textequ <StrTitleW>
StrTitleA_SCL proto :POINTER
StrTitleA_SSE2 proto :POINTER
StrTitleA_AVX2 proto :POINTER
StrTitleW_SCL proto :POINTER
StrTitleW_SSE2 proto :POINTER
StrTitleW_AVX2 proto :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrTitleA textequ <StrTitleA_AVX2>
  StrTitleW textequ <StrTitleW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrTitleA textequ <StrTitleA_SSE2>
  StrTitleW textequ <StrTitleW_SSE2>
else
  StrTitleA textequ <StrTitleA_SCL>
  StrTitleW textequ <StrTitleW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrTitle textequ <StrTitleA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrTitle textequ <StrTitleW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrMid_SCL proto :POINTER, :POINTER, :DWORD, :DWORD
BStrMid_SSE2 proto :POINTER, :POINTER, :DWORD, :DWORD
BStrMid_AVX proto :POINTER, :POINTER, :DWORD, :DWORD
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  BStrMid textequ <BStrMid_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  BStrMid textequ <BStrMid_SSE2>
else
  BStrMid textequ <BStrMid_SCL>
endif
StrMidA_SCL proto :POINTER, :POINTER, :DWORD, :DWORD
StrMidA_SSE2 proto :POINTER, :POINTER, :DWORD, :DWORD
StrMidA_AVX proto :POINTER, :POINTER, :DWORD, :DWORD
StrMidW_SCL proto :POINTER, :POINTER, :DWORD, :DWORD
StrMidW_SSE2 proto :POINTER, :POINTER, :DWORD, :DWORD
StrMidW_AVX proto :POINTER, :POINTER, :DWORD, :DWORD
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  StrMidA textequ <StrMidA_AVX>
  StrMidW textequ <StrMidW_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrMidA textequ <StrMidA_SSE2>
  StrMidW textequ <StrMidW_SSE2>
else
  StrMidA textequ <StrMidA_SCL>
  StrMidW textequ <StrMidW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrMid textequ <StrMidA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrMid textequ <StrMidW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrLeft_SCL proto :POINTER, :POINTER, :DWORD
BStrLeft_SSE2 proto :POINTER, :POINTER, :DWORD
BStrLeft_AVX proto :POINTER, :POINTER, :DWORD
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  BStrLeft textequ <BStrLeft_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  BStrLeft textequ <BStrLeft_SSE2>
else
  BStrLeft textequ <BStrLeft_SCL>
endif
StrLeftA_SCL proto :POINTER, :POINTER, :DWORD
StrLeftA_SSE2 proto :POINTER, :POINTER, :DWORD
StrLeftA_AVX2 proto :POINTER, :POINTER, :DWORD
StrLeftW_SCL proto :POINTER, :POINTER, :DWORD
StrLeftW_SSE2 proto :POINTER, :POINTER, :DWORD
StrLeftW_AVX2 proto :POINTER, :POINTER, :DWORD
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrLeftA textequ <StrLeftA_AVX2>
  StrLeftW textequ <StrLeftW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrLeftA textequ <StrLeftA_SSE2>
  StrLeftW textequ <StrLeftW_SSE2>
else
  StrLeftA textequ <StrLeftA_SCL>
  StrLeftW textequ <StrLeftW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrLeft textequ <StrLeftA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrLeft textequ <StrLeftW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrRight_SCL proto :POINTER, :POINTER, :DWORD
BStrRight_SSE2 proto :POINTER, :POINTER, :DWORD
BStrRight_AVX proto :POINTER, :POINTER, :DWORD
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  BStrRight textequ <BStrRight_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  BStrRight textequ <BStrRight_SSE2>
else
  BStrRight textequ <BStrRight_SCL>
endif
StrRightA_SCL proto :POINTER, :POINTER, :DWORD
StrRightA_SSE2 proto :POINTER, :POINTER, :DWORD
StrRightA_AVX proto :POINTER, :POINTER, :DWORD
StrRightW_SCL proto :POINTER, :POINTER, :DWORD
StrRightW_SSE2 proto :POINTER, :POINTER, :DWORD
StrRightW_AVX proto :POINTER, :POINTER, :DWORD
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  StrRightA textequ <StrRightA_AVX>
  StrRightW textequ <StrRightW_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrRightA textequ <StrRightA_SSE2>
  StrRightW textequ <StrRightW_SSE2>
else
  StrRightA textequ <StrRightA_SCL>
  StrRightW textequ <StrRightW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrRight textequ <StrRightA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrRight textequ <StrRightW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrStartsWith_SCL proto :POINTER, :POINTER
BStrStartsWith_SSE2 proto :POINTER, :POINTER
BStrStartsWith_AVX2 proto :POINTER, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  BStrStartsWith textequ <BStrStartsWith_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  BStrStartsWith textequ <BStrStartsWith_SSE2>
else
  BStrStartsWith textequ <BStrStartsWith_SCL>
endif
StrStartsWithA_SCL proto :POINTER, :POINTER
StrStartsWithA_SSE2 proto :POINTER, :POINTER
StrStartsWithA_AVX2 proto :POINTER, :POINTER
StrStartsWithW_SCL proto :POINTER, :POINTER
StrStartsWithW_SSE2 proto :POINTER, :POINTER
StrStartsWithW_AVX2 proto :POINTER, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrStartsWithA textequ <StrStartsWithA_AVX2>
  StrStartsWithW textequ <StrStartsWithW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrStartsWithA textequ <StrStartsWithA_SSE2>
  StrStartsWithW textequ <StrStartsWithW_SSE2>
else
  StrStartsWithA textequ <StrStartsWithA_SCL>
  StrStartsWithW textequ <StrStartsWithW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrStartsWith textequ <StrStartsWithA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrStartsWith textequ <StrStartsWithW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrEndsWith_SCL proto :POINTER, :POINTER
BStrEndsWith_SSE2 proto :POINTER, :POINTER
BStrEndsWith_AVX2 proto :POINTER, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  BStrEndsWith textequ <BStrEndsWith_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  BStrEndsWith textequ <BStrEndsWith_SSE2>
else
  BStrEndsWith textequ <BStrEndsWith_SCL>
endif
StrEndsWithA_SCL proto :POINTER, :POINTER
StrEndsWithA_SSE2 proto :POINTER, :POINTER
StrEndsWithA_AVX2 proto :POINTER, :POINTER
StrEndsWithW_SCL proto :POINTER, :POINTER
StrEndsWithW_SSE2 proto :POINTER, :POINTER
StrEndsWithW_AVX2 proto :POINTER, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrEndsWithA textequ <StrEndsWithA_AVX2>
  StrEndsWithW textequ <StrEndsWithW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrEndsWithA textequ <StrEndsWithA_SSE2>
  StrEndsWithW textequ <StrEndsWithW_SSE2>
else
  StrEndsWithA textequ <StrEndsWithA_SCL>
  StrEndsWithW textequ <StrEndsWithW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrEndsWith textequ <StrEndsWithA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrEndsWith textequ <StrEndsWithW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

StrLIScanA_SCL proto :POINTER, :CHRA
StrLIScanA_SSE2 proto :POINTER, :CHRA
StrLIScanA_AVX2 proto :POINTER, :CHRA
StrLIScanW_SCL proto :POINTER, :CHRW
StrLIScanW_SSE2 proto :POINTER, :CHRW
StrLIScanW_AVX2 proto :POINTER, :CHRW
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrLIScanA textequ <StrLIScanA_AVX2>
  StrLIScanW textequ <StrLIScanW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrLIScanA textequ <StrLIScanA_SSE2>
  StrLIScanW textequ <StrLIScanW_SSE2>
else
  StrLIScanA textequ <StrLIScanA_SCL>
  StrLIScanW textequ <StrLIScanW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrLIScan textequ <StrLIScanA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrLIScan textequ <StrLIScanW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

StrRIScanA_SCL proto :POINTER, :CHRA
StrRIScanA_SSE2 proto :POINTER, :CHRA
StrRIScanA_AVX2 proto :POINTER, :CHRA
StrRIScanW_SCL proto :POINTER, :CHRW
StrRIScanW_SSE2 proto :POINTER, :CHRW
StrRIScanW_AVX2 proto :POINTER, :CHRW
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrRIScanA textequ <StrRIScanA_AVX2>
  StrRIScanW textequ <StrRIScanW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrRIScanA textequ <StrRIScanA_SSE2>
  StrRIScanW textequ <StrRIScanW_SSE2>
else
  StrRIScanA textequ <StrRIScanA_SCL>
  StrRIScanW textequ <StrRIScanW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrRIScan textequ <StrRIScanA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrRIScan textequ <StrRIScanW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

StrSpanA_SCL proto :POINTER, :POINTER
StrSpanA_SSE2 proto :POINTER, :POINTER
StrSpanA_AVX2 proto :POINTER, :POINTER
StrSpanW_SCL proto :POINTER, :POINTER
StrSpanW_SSE2 proto :POINTER, :POINTER
StrSpanW_AVX2 proto :POINTER, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrSpanA textequ <StrSpanA_AVX2>
  StrSpanW textequ <StrSpanW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrSpanA textequ <StrSpanA_SSE2>
  StrSpanW textequ <StrSpanW_SSE2>
else
  StrSpanA textequ <StrSpanA_SCL>
  StrSpanW textequ <StrSpanW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrSpan textequ <StrSpanA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrSpan textequ <StrSpanW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

StrCSpanA_SCL proto :POINTER, :POINTER
StrCSpanA_SSE2 proto :POINTER, :POINTER
StrCSpanA_AVX2 proto :POINTER, :POINTER
StrCSpanW_SCL proto :POINTER, :POINTER
StrCSpanW_SSE2 proto :POINTER, :POINTER
StrCSpanW_AVX2 proto :POINTER, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrCSpanA textequ <StrCSpanA_AVX2>
  StrCSpanW textequ <StrCSpanW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrCSpanA textequ <StrCSpanA_SSE2>
  StrCSpanW textequ <StrCSpanW_SSE2>
else
  StrCSpanA textequ <StrCSpanA_SCL>
  StrCSpanW textequ <StrCSpanW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrCSpan textequ <StrCSpanA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrCSpan textequ <StrCSpanW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

StrIPosA_SCL proto :POINTER, :POINTER
StrIPosA_SSE2 proto :POINTER, :POINTER
StrIPosA_AVX2 proto :POINTER, :POINTER
StrIPosW_SCL proto :POINTER, :POINTER
StrIPosW_SSE2 proto :POINTER, :POINTER
StrIPosW_AVX2 proto :POINTER, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrIPosA textequ <StrIPosA_AVX2>
  StrIPosW textequ <StrIPosW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrIPosA textequ <StrIPosA_SSE2>
  StrIPosW textequ <StrIPosW_SSE2>
else
  StrIPosA textequ <StrIPosA_SCL>
  StrIPosW textequ <StrIPosW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrIPos textequ <StrIPosA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrIPos textequ <StrIPosW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

StrCIPosA_SCL proto :POINTER, :POINTER, :DWORD
StrCIPosA_SSE2 proto :POINTER, :POINTER, :DWORD
StrCIPosA_AVX2 proto :POINTER, :POINTER, :DWORD
StrCIPosW_SCL proto :POINTER, :POINTER, :DWORD
StrCIPosW_SSE2 proto :POINTER, :POINTER, :DWORD
StrCIPosW_AVX2 proto :POINTER, :POINTER, :DWORD
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrCIPosA textequ <StrCIPosA_AVX2>
  StrCIPosW textequ <StrCIPosW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrCIPosA textequ <StrCIPosA_SSE2>
  StrCIPosW textequ <StrCIPosW_SSE2>
else
  StrCIPosA textequ <StrCIPosA_SCL>
  StrCIPosW textequ <StrCIPosW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrCIPos textequ <StrCIPosA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrCIPos textequ <StrCIPosW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

StrRPosA_SCL proto :POINTER, :POINTER
StrRPosA_SSE2 proto :POINTER, :POINTER
StrRPosA_AVX2 proto :POINTER, :POINTER
StrRPosW_SCL proto :POINTER, :POINTER
StrRPosW_SSE2 proto :POINTER, :POINTER
StrRPosW_AVX2 proto :POINTER, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrRPosA textequ <StrRPosA_AVX2>
  StrRPosW textequ <StrRPosW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrRPosA textequ <StrRPosA_SSE2>
  StrRPosW textequ <StrRPosW_SSE2>
else
  StrRPosA textequ <StrRPosA_SCL>
  StrRPosW textequ <StrRPosW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrRPos textequ <StrRPosA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrRPos textequ <StrRPosW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

StrCountA_SCL proto :POINTER, :POINTER
StrCountA_SSE2 proto :POINTER, :POINTER
StrCountA_AVX2 proto :POINTER, :POINTER
StrCountW_SCL proto :POINTER, :POINTER
StrCountW_SSE2 proto :POINTER, :POINTER
StrCountW_AVX2 proto :POINTER, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrCountA textequ <StrCountA_AVX2>
  StrCountW textequ <StrCountW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrCountA textequ <StrCountA_SSE2>
  StrCountW textequ <StrCountW_SSE2>
else
  StrCountA textequ <StrCountA_SCL>
  StrCountW textequ <StrCountW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrCount textequ <StrCountA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrCount textequ <StrCountW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

StrIStartsWithA_SCL proto :POINTER, :POINTER
StrIStartsWithA_SSE2 proto :POINTER, :POINTER
StrIStartsWithA_AVX2 proto :POINTER, :POINTER
StrIStartsWithW_SCL proto :POINTER, :POINTER
StrIStartsWithW_SSE2 proto :POINTER, :POINTER
StrIStartsWithW_AVX2 proto :POINTER, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrIStartsWithA textequ <StrIStartsWithA_AVX2>
  StrIStartsWithW textequ <StrIStartsWithW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrIStartsWithA textequ <StrIStartsWithA_SSE2>
  StrIStartsWithW textequ <StrIStartsWithW_SSE2>
else
  StrIStartsWithA textequ <StrIStartsWithA_SCL>
  StrIStartsWithW textequ <StrIStartsWithW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrIStartsWith textequ <StrIStartsWithA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrIStartsWith textequ <StrIStartsWithW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

StrIEndsWithA_SCL proto :POINTER, :POINTER
StrIEndsWithA_SSE2 proto :POINTER, :POINTER
StrIEndsWithA_AVX2 proto :POINTER, :POINTER
StrIEndsWithW_SCL proto :POINTER, :POINTER
StrIEndsWithW_SSE2 proto :POINTER, :POINTER
StrIEndsWithW_AVX2 proto :POINTER, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrIEndsWithA textequ <StrIEndsWithA_AVX2>
  StrIEndsWithW textequ <StrIEndsWithW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrIEndsWithA textequ <StrIEndsWithA_SSE2>
  StrIEndsWithW textequ <StrIEndsWithW_SSE2>
else
  StrIEndsWithA textequ <StrIEndsWithA_SCL>
  StrIEndsWithW textequ <StrIEndsWithW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrIEndsWith textequ <StrIEndsWithA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrIEndsWith textequ <StrIEndsWithW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

StrRevA_SCL proto :POINTER
StrRevA_SSE2 proto :POINTER
StrRevA_AVX2 proto :POINTER
StrRevW_SCL proto :POINTER
StrRevW_SSE2 proto :POINTER
StrRevW_AVX2 proto :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrRevA textequ <StrRevA_AVX2>
  StrRevW textequ <StrRevW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrRevA textequ <StrRevA_SSE2>
  StrRevW textequ <StrRevW_SSE2>
else
  StrRevA textequ <StrRevA_SCL>
  StrRevW textequ <StrRevW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrRev textequ <StrRevA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrRev textequ <StrRevW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

StrInsertA_SCL proto :POINTER, :POINTER, :DWORD
StrInsertA_SSE2 proto :POINTER, :POINTER, :DWORD
StrInsertA_AVX2 proto :POINTER, :POINTER, :DWORD
StrInsertW_SCL proto :POINTER, :POINTER, :DWORD
StrInsertW_SSE2 proto :POINTER, :POINTER, :DWORD
StrInsertW_AVX2 proto :POINTER, :POINTER, :DWORD
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrInsertA textequ <StrInsertA_AVX2>
  StrInsertW textequ <StrInsertW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrInsertA textequ <StrInsertA_SSE2>
  StrInsertW textequ <StrInsertW_SSE2>
else
  StrInsertA textequ <StrInsertA_SCL>
  StrInsertW textequ <StrInsertW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrInsert textequ <StrInsertA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrInsert textequ <StrInsertW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

StrDeleteA_SCL proto :POINTER, :DWORD, :DWORD
StrDeleteA_SSE2 proto :POINTER, :DWORD, :DWORD
StrDeleteA_AVX2 proto :POINTER, :DWORD, :DWORD
StrDeleteW_SCL proto :POINTER, :DWORD, :DWORD
StrDeleteW_SSE2 proto :POINTER, :DWORD, :DWORD
StrDeleteW_AVX2 proto :POINTER, :DWORD, :DWORD
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrDeleteA textequ <StrDeleteA_AVX2>
  StrDeleteW textequ <StrDeleteW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrDeleteA textequ <StrDeleteA_SSE2>
  StrDeleteW textequ <StrDeleteW_SSE2>
else
  StrDeleteA textequ <StrDeleteA_SCL>
  StrDeleteW textequ <StrDeleteW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrDelete textequ <StrDeleteA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrDelete textequ <StrDeleteW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

StrSubstA_SCL proto :POINTER, :POINTER, :POINTER, :POINTER
StrSubstA_SSE2 proto :POINTER, :POINTER, :POINTER, :POINTER
StrSubstA_AVX2 proto :POINTER, :POINTER, :POINTER, :POINTER
StrSubstW_SCL proto :POINTER, :POINTER, :POINTER, :POINTER
StrSubstW_SSE2 proto :POINTER, :POINTER, :POINTER, :POINTER
StrSubstW_AVX2 proto :POINTER, :POINTER, :POINTER, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrSubstA textequ <StrSubstA_AVX2>
  StrSubstW textequ <StrSubstW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrSubstA textequ <StrSubstA_SSE2>
  StrSubstW textequ <StrSubstW_SSE2>
else
  StrSubstA textequ <StrSubstA_SCL>
  StrSubstW textequ <StrSubstW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrSubst textequ <StrSubstA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrSubst textequ <StrSubstW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

StrTokenA_SCL proto :POINTER, :POINTER, :POINTER
StrTokenA_SSE2 proto :POINTER, :POINTER, :POINTER
StrTokenA_AVX2 proto :POINTER, :POINTER, :POINTER
StrTokenW_SCL proto :POINTER, :POINTER, :POINTER
StrTokenW_SSE2 proto :POINTER, :POINTER, :POINTER
StrTokenW_AVX2 proto :POINTER, :POINTER, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrTokenA textequ <StrTokenA_AVX2>
  StrTokenW textequ <StrTokenW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrTokenA textequ <StrTokenA_SSE2>
  StrTokenW textequ <StrTokenW_SSE2>
else
  StrTokenA textequ <StrTokenA_SCL>
  StrTokenW textequ <StrTokenW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrToken textequ <StrTokenA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrToken textequ <StrTokenW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

BStrRepChr_SCL proto :CHRW, :DWORD
BStrRepChr_SSE2 proto :CHRW, :DWORD
BStrRepChr_AVX proto :CHRW, :DWORD
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  BStrRepChr textequ <BStrRepChr_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  BStrRepChr textequ <BStrRepChr_SSE2>
else
  BStrRepChr textequ <BStrRepChr_SCL>
endif
StrRepChrA_SCL proto :CHRA, :DWORD
StrRepChrA_SSE2 proto :CHRA, :DWORD
StrRepChrA_AVX proto :CHRA, :DWORD
StrRepChrW_SCL proto :CHRW, :DWORD
StrRepChrW_SSE2 proto :CHRW, :DWORD
StrRepChrW_AVX proto :CHRW, :DWORD
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  StrRepChrA textequ <StrRepChrA_AVX>
  StrRepChrW textequ <StrRepChrW_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrRepChrA textequ <StrRepChrA_SSE2>
  StrRepChrW textequ <StrRepChrW_SSE2>
else
  StrRepChrA textequ <StrRepChrA_SCL>
  StrRepChrW textequ <StrRepChrW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrRepChr textequ <StrRepChrA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrRepChr textequ <StrRepChrW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

StrW2StrA_SCL proto :POINTER, :POINTER
StrW2StrA_SSE2 proto :POINTER, :POINTER
StrW2StrA_AVX2 proto :POINTER, :POINTER
StrA2StrW_SCL proto :POINTER, :POINTER
StrA2StrW_SSE2 proto :POINTER, :POINTER
StrA2StrW_AVX2 proto :POINTER, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  StrW2StrA textequ <StrW2StrA_AVX2>
  StrA2StrW textequ <StrA2StrW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrW2StrA textequ <StrW2StrA_SSE2>
  StrA2StrW textequ <StrA2StrW_SSE2>
else
  StrW2StrA textequ <StrW2StrA_SCL>
  StrA2StrW textequ <StrA2StrW_SCL>
endif

BStr2StrA textequ <StrW2StrA>
BStr2StrW textequ <StrCopyW>
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  BStr2Str textequ <BStr2StrA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  BStr2Str textequ <BStr2StrW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

StrA2BStr_SCL proto :POINTER, :POINTER
StrA2BStr_SSE2 proto :POINTER, :POINTER
StrA2BStr_AVX proto :POINTER, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  StrA2BStr textequ <StrA2BStr_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrA2BStr textequ <StrA2BStr_SSE2>
else
  StrA2BStr textequ <StrA2BStr_SCL>
endif
StrW2BStr_SCL proto :POINTER, :POINTER
StrW2BStr_SSE2 proto :POINTER, :POINTER
StrW2BStr_AVX proto :POINTER, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  StrW2BStr textequ <StrW2BStr_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  StrW2BStr textequ <StrW2BStr_SSE2>
else
  StrW2BStr textequ <StrW2BStr_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  Str2BStr textequ <StrA2BStr>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  Str2BStr textequ <StrW2BStr>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

St0ToBStr proto :POINTER, :DWORD, :DWORD, :DWORD
St0ToStrA proto :POINTER, :DWORD, :DWORD, :DWORD
St0ToStrW proto :POINTER, :DWORD, :DWORD, :DWORD
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  St0ToStr textequ <St0ToStrA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  St0ToStr textequ <St0ToStrW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif
ST0TOSTR_MAX_CHARS equ 35                               ;ZTC included

BStrToSt0 proto :POINTER
StrToSt0A proto :POINTER
StrToSt0W proto :POINTER
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  StrToSt0 textequ <StrToSt0A>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  StrToSt0 textequ <StrToSt0W>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

GUID2BStr proto :POINTER, :POINTER
GUID2StrA proto :POINTER, :POINTER
GUID2StrW proto :POINTER, :POINTER
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  GUID2Str textequ <GUID2StrA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  GUID2Str textequ <GUID2StrW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif
GUID2STR_MAX_CHARS equ 37                               ;ZTC included

sdword2decA proto :POINTER, :SDWORD
sdword2decW proto :POINTER, :SDWORD
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  sdword2dec textequ <sdword2decA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  sdword2dec textequ <sdword2decW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif
SDWORD2DEC_MAX_CHARS equ 12                             ;ZTC included

udword2decA proto :POINTER, :DWORD
udword2decW proto :POINTER, :DWORD
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  dword2dec textequ <udword2decA>
  udword2dec textequ <udword2decA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  dword2dec textequ <udword2decW>
  udword2dec textequ <udword2decW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif
dword2decA textequ <udword2decA>                        ;Compatibility
dword2decW textequ <udword2decW>                        ;Compatibility
UDWORD2DEC_MAX_CHARS equ 11                             ;ZTC included

sqword2decA proto :POINTER, :SQWORD
sqword2decW proto :POINTER, :SQWORD
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  sqword2dec textequ <sqword2decA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  sqword2dec textequ <sqword2decW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif
SQWORD2DEC_MAX_CHARS equ 21                             ;ZTC included

uqword2decA proto :POINTER, :QWORD
uqword2decW proto :POINTER, :QWORD
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  qword2dec textequ <uqword2decA>
  uqword2dec textequ <uqword2decA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  qword2dec textequ <uqword2decW>
  uqword2dec textequ <uqword2decW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif
qword2decA textequ <uqword2decA>                        ;Compatibility
qword2decW textequ <uqword2decW>                        ;Compatibility
UQWORD2DEC_MAX_CHARS equ 21                             ;ZTC included

byte2binA proto :POINTER, :BYTE
byte2binW proto :POINTER, :BYTE
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  byte2bin textequ <byte2binA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  byte2bin textequ <byte2binW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif
BYTE2BIN_MAX_CHARS equ 9                                ;ZTC included

word2binA proto :POINTER, :WORD
word2binW proto :POINTER, :WORD
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  word2bin textequ <word2binA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  word2bin textequ <word2binW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif
WORD2BIN_MAX_CHARS equ 17                               ;ZTC included

dword2binA proto :POINTER, :DWORD
dword2binW proto :POINTER, :DWORD
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  dword2bin textequ <dword2binA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  dword2bin textequ <dword2binW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif
DWORD2BIN_MAX_CHARS equ 33                              ;ZTC included

qword2binA proto :POINTER, :QWORD
qword2binW proto :POINTER, :QWORD
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  qword2bin textequ <qword2binA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  qword2bin textequ <qword2binW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif
QWORD2BIN_MAX_CHARS equ 65                              ;ZTC included

byte2hexA proto :POINTER, :BYTE
byte2hexW proto :POINTER, :BYTE
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  byte2hex textequ <byte2hexA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  byte2hex textequ <byte2hexW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif
BYTE2HEX_MAX_CHARS equ 3                                ;ZTC included

word2hexA proto :POINTER, :WORD
word2hexW proto :POINTER, :WORD
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  word2hex textequ <word2hexA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  word2hex textequ <word2hexW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif
WORD2HEX_MAX_CHARS equ 5                                ;ZTC included

dword2hexA proto :POINTER, :DWORD
dword2hexW proto :POINTER, :DWORD
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  dword2hex textequ <dword2hexA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  dword2hex textequ <dword2hexW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif
DWORD2HEX_MAX_CHARS equ 9                               ;ZTC included

qword2hexA proto :POINTER, :QWORD
qword2hexW proto :POINTER, :QWORD
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  qword2hex textequ <qword2hexA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  qword2hex textequ <qword2hexW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif
QWORD2HEX_MAX_CHARS equ 17                              ;ZTC included

dec2dwordA proto :POINTER
dec2dwordW proto :POINTER
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  dec2dword textequ <dec2dwordA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  dec2dword textequ <dec2dwordW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

dec2qwordA proto :POINTER
dec2qwordW proto :POINTER
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  dec2qword textequ <dec2qwordA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  dec2qword textequ <dec2qwordW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

bin2byteA proto :POINTER
bin2byteW proto :POINTER
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  bin2byte textequ <bin2byteA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  bin2byte textequ <bin2byteW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

bin2wordA proto :POINTER
bin2wordW proto :POINTER
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  bin2word textequ <bin2wordA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  bin2word textequ <bin2wordW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

bin2dwordA proto :POINTER
bin2dwordW proto :POINTER
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  bin2dword textequ <bin2dwordA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  bin2dword textequ <bin2dwordW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

bin2qwordA proto :POINTER
bin2qwordW proto :POINTER
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  bin2qword textequ <bin2qwordA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  bin2qword textequ <bin2qwordW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

sqword2baseA proto :POINTER, :QWORD, :DWORD
sqword2baseW proto :POINTER, :QWORD, :DWORD
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  sqword2base textequ <sqword2baseA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  sqword2base textequ <sqword2baseW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

uqword2baseA proto :POINTER, :QWORD, :DWORD
uqword2baseW proto :POINTER, :QWORD, :DWORD
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  uqword2base textequ <uqword2baseA>
  qword2base textequ <uqword2baseA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  uqword2base textequ <uqword2baseW>
  qword2base textequ <uqword2baseW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

sdword2baseA proto :POINTER, :DWORD, :DWORD
sdword2baseW proto :POINTER, :DWORD, :DWORD
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  sdword2base textequ <sdword2baseA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  sdword2base textequ <sdword2baseW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

udword2baseA proto :POINTER, :DWORD, :DWORD
udword2baseW proto :POINTER, :DWORD, :DWORD
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  udword2base textequ <udword2baseA>
  dword2base textequ <udword2baseA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  udword2base textequ <udword2baseW>
  dword2base textequ <udword2baseW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

Mem2HexA_SCL proto :POINTER, :POINTER, :DWORD
Mem2HexA_SSE2 proto :POINTER, :POINTER, :DWORD
Mem2HexA_AVX2 proto :POINTER, :POINTER, :DWORD
Mem2HexW_SCL proto :POINTER, :POINTER, :DWORD
Mem2HexW_SSE2 proto :POINTER, :POINTER, :DWORD
Mem2HexW_AVX2 proto :POINTER, :POINTER, :DWORD
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  Mem2HexA textequ <Mem2HexA_AVX2>
  Mem2HexW textequ <Mem2HexW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  Mem2HexA textequ <Mem2HexA_SSE2>
  Mem2HexW textequ <Mem2HexW_SSE2>
else
  Mem2HexA textequ <Mem2HexA_SCL>
  Mem2HexW textequ <Mem2HexW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  Mem2Hex textequ <Mem2HexA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  Mem2Hex textequ <Mem2HexW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

hex2dwordA proto :POINTER
hex2dwordW proto :POINTER
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  hex2dword textequ <hex2dwordA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  hex2dword textequ <hex2dwordW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

hex2qwordA proto :POINTER
hex2qwordW proto :POINTER
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  hex2qword textequ <hex2qwordA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  hex2qword textequ <hex2qwordW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

RGB24To16ColorIndex proto :DWORD
DrawRoundedRect proto :HANDLE, :SDWORD, :SDWORD, :DWORD, :DWORD, :DWORD, :DWORD

DWORD2DEC_MAX_CHARS textequ <UDWORD2DEC_MAX_CHARS>
QWORD2DEC_MAX_CHARS textequ <UQWORD2DEC_MAX_CHARS>

sqqqDiv proto :SDWORD, :SDWORD, :SDWORD, :SDWORD
sqqqMul proto :SDWORD, :SDWORD, :SDWORD, :SDWORD
sqqqDivRem proto :SDWORD, :SDWORD, :SDWORD, :SDWORD
sqqqRem proto :SDWORD, :SDWORD, :SDWORD, :SDWORD
sqShl proto
sqShr proto
sqoqDivRem proto :SDWORD, :SDWORD, :SDWORD, :SDWORD, :SDWORD, :SDWORD
soqqMul proto :SDWORD, :SDWORD, :SDWORD, :SDWORD

uqqqDiv proto :DWORD, :DWORD, :DWORD, :DWORD
uqqqMul proto :DWORD, :DWORD, :DWORD, :DWORD
uqqqDivRem proto :DWORD, :DWORD, :DWORD, :DWORD
uqqqRem proto :DWORD, :DWORD, :DWORD, :DWORD
uqShl proto
uqShr proto
uqoqDivRem proto :DWORD, :DWORD, :DWORD, :DWORD, :DWORD, :DWORD
uoqqMul proto :DWORD, :DWORD, :DWORD, :DWORD

soooDiv proto :SQWORD, :SQWORD, :SQWORD, :SQWORD
soooMul proto :SQWORD, :SQWORD, :SQWORD, :SQWORD
soooDivRem proto :SQWORD, :SQWORD, :SQWORD, :SQWORD
soooRem proto :SQWORD, :SQWORD, :SQWORD, :SQWORD
soShl proto
soShr proto
soyoDivRem proto :SQWORD, :SQWORD, :SQWORD, :SQWORD, :SQWORD, :SQWORD
syooMul proto :SQWORD, :SQWORD, :SQWORD, :SQWORD

uoooDiv proto :QWORD, :QWORD, :QWORD, :QWORD
uoooMul proto :QWORD, :QWORD, :QWORD, :QWORD
uoooDivRem proto :QWORD, :QWORD, :QWORD, :QWORD
uoooRem proto :QWORD, :QWORD, :QWORD, :QWORD
uoShl proto
uoShr proto
uoyoDivRem proto :QWORD, :QWORD, :QWORD, :QWORD, :QWORD, :QWORD
uyooMul proto :QWORD, :QWORD, :QWORD, :QWORD

MulDiv64 proto :SQWORD, :SQWORD, :SQWORD

if TARGET_BITNESS eq 32
  xword2hex textequ <dword2hex>
  hex2xword textequ <hex2dword>
  bin2xword textequ <bin2dword>
  xword2bin textequ <dword2bin>
  sxword2dec textequ <sdword2dec>
  uxword2dec textequ <udword2dec>

  xword2hexA textequ <dword2hexA>
  hex2xwordA textequ <hex2dwordA>
  bin2xwordA textequ <bin2dwordA>
  xword2binA textequ <dword2binA>
  sxword2decA textequ <sdword2decA>
  uxword2decA textequ <udword2decA>
  xword2decA textequ <udword2decA>

  xword2hexW textequ <dword2hexW>
  hex2xwordW textequ <hex2dwordW>
  bin2xwordW textequ <bin2dwordW>
  xword2binW textequ <dword2binW>
  sxword2decW textequ <sdword2decW>
  uxword2decW textequ <udword2decW>
  xword2decW textequ <udword2decW>

  dec2xwordA textequ <dec2dwordA>
  dec2xwordW textequ <dec2dwordW>

  XWORD2HEX_MAX_CHARS textequ <DWORD2HEX_MAX_CHARS>
  XWORD2BIN_MAX_CHARS textequ <DWORD2BIN_MAX_CHARS>
  XWORD2DEC_MAX_CHARS textequ <UDWORD2DEC_MAX_CHARS>
  UXWORD2DEC_MAX_CHARS textequ <UDWORD2DEC_MAX_CHARS>
  SXWORD2DEC_MAX_CHARS textequ <SDWORD2DEC_MAX_CHARS>

  uxMulEx textequ <uqqqMul>
  sxMulEx textequ <sqqqMul>
  uxDivRemEx textequ <uqqqDivRem>
  sxDivRemEx textequ <sqqqDivRem>
  uxDivRemExEx textequ <uqoqDivRem>
  sxDivRemExEx textequ <sqoqDivRem>
  uxShl textequ <uqShl>
  sxShl textequ <sqShl>
  uxShr textequ <uqShr>
  sxShr textequ <sqShr>

  uxword2base textequ <udword2base>
  sxword2base textequ <sdword2base>
  xword2base textequ <udword2base>

elseif TARGET_BITNESS eq 64
  xword2hex textequ <qword2hex>
  hex2xword textequ <hex2qword>
  bin2xword textequ <bin2qword>
  xword2bin textequ <qword2bin>
  sxword2dec textequ <sqword2dec>
  uxword2dec textequ <uqword2dec>

  xword2hexA textequ <qword2hexA>
  hex2xwordA textequ <hex2qwordA>
  bin2xwordA textequ <bin2qwordA>
  xword2binA textequ <qword2binA>
  sxword2decA textequ <sqword2decA>
  uxword2decA textequ <uqword2decA>
  xword2decA textequ <uqword2decA>

  xword2hexW textequ <qword2hexW>
  hex2xwordW textequ <hex2qwordW>
  bin2xwordW textequ <bin2qwordW>
  xword2binW textequ <qword2binW>
  sxword2decW textequ <sqword2decW>
  uxword2decW textequ <uqword2decW>
  xword2decW textequ <uqword2decW>

  dec2xwordA textequ <dec2qwordA>
  dec2xwordW textequ <dec2qwordW>

  XWORD2HEX_MAX_CHARS textequ <QWORD2HEX_MAX_CHARS>
  XWORD2BIN_MAX_CHARS textequ <QWORD2BIN_MAX_CHARS>
  XWORD2DEC_MAX_CHARS textequ <QWORD2DEC_MAX_CHARS>
  UXWORD2DEC_MAX_CHARS textequ <QWORD2DEC_MAX_CHARS>
  SXWORD2DEC_MAX_CHARS textequ <SQWORD2DEC_MAX_CHARS>

  uxMulEx textequ <uoooMul>
  sxMulEx textequ <soooMul>
  uxDivRemEx textequ <uoooDivRem>
  sxDivRemEx textequ <soooDivRem>
  uxDivRemExEx textequ <uoyoDivRem>
  sxDivRemExEx textequ <soyoDivRem>
  uxShl textequ <uoShl>
  sxShl textequ <soShl>
  uxShr textequ <uoShr>
  sxShr textequ <soShr>

  uxword2base textequ <uqword2base>
  sxword2base textequ <sqword2base>
  xword2base textequ <uqword2base>
else
  %echo Warning: incompatible Bitness: $ToStr(%TARGET_BITNESS)
endif

if TARGET_STR_TYPE eq STR_TYPE_ANSI
  dec2xword textequ <dec2xwordA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  dec2xword textequ <dec2xwordW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif


if TARGET_PLATFORM eq PLATFORM_WINDOWS
; COM related procedures
  ComEventsAdvice proto :POINTER, :POINTER, :POINTER, :POINTER, :POINTER
  ComEventsUnadvice proto :POINTER, :DWORD
  ComPtrAssign proto :POINTER, :POINTER

  ComGetErrStrA proto :DWORD
  ComGetErrStrW proto :DWORD
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    ComGetErrStr textequ <ComGetErrStrA>
  elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
    ComGetErrStr textequ <ComGetErrStrW>
  else
    echo Warning: incompatible TARGET_STR_TYPE
  endif

; DebugCenter procedures
  DbgOpenWnd proto
  DbgOpenCon proto
  DbgOpenLog proto
  DbgPostServer proto :POINTER, :DWORD
  DbgCloseDevice proto
  DbgBuildCmdMsg proto :BYTE, :DWORD, :DWORD, :POINTER, :DWORD, :POINTER
  DbgBuildBmpMsg proto :HANDLE, :DWORD, :POINTER
  DbgOutCmd proto :BYTE, :DWORD, :DWORD, :POINTER
  DbgOutBitmap proto :HANDLE, :DWORD, :POINTER
  DbgOutApiErr proto :DWORD, :DWORD, :DWORD, :POINTER
  DbgOutComErr proto :DWORD, :DWORD, :DWORD, :POINTER
  DbgShowTraceMethod proto :POINTER, :DWORD, :POINTER, :DWORD, :DWORD, :POINTER

  DbgOutInterfaceName proto :ptr GUID, :DWORD, :DWORD, :POINTER
  DbgOutInterface proto :ptr GUID, :DWORD, :DWORD, :POINTER
  DbgOutComponentName proto :ptr GUID, :DWORD, :DWORD, :POINTER
  DbgOutComponent proto :ptr GUID, :DWORD, :DWORD, :POINTER

  DbgOutMsg proto :DWORD, :DWORD, :DWORD, :POINTER

elseif TARGET_PLATFORM eq PLATFORM_UEFI
  MemAlloc_UEFI proto :DWORD, :DWORD, :DWORD
  MemReAlloc_UEFI proto :POINTER, :DWORD, :DWORD, :DWORD
  MemFree_UEFI proto :POINTER

  UefiGetErrStrA proto :XWORD
  UefiGetErrStrW proto :XWORD
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    UefiGetErrStr textequ <UefiGetErrStrA>
  elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
    UefiGetErrStr textequ <UefiGetErrStrW>
  else
    echo Warning: incompatible TARGET_STR_TYPE
  endif

  DbgOutTextA textequ <DbgOutTextA_UEFI>
  DbgOutTextW textequ <DbgOutTextW_UEFI>
  DbgOutMem textequ <DbgOutMem_UEFI>
  DbgOutFPU textequ <DbgOutFPU_UEFI>
  DbgShowObjectHeader textequ <DbgShowObjectHeader_UEFI>
endif

DbgOutMem proto :POINTER, :DWORD, :DWORD, :DWORD, :DWORD, :DWORD, :POINTER
DbgOutFPU proto :POINTER, :DWORD, :DWORD
DbgOutChartOption proto :BYTE, :POINTER, :DWORD, :POINTER
DbgShowObjectHeader proto :POINTER, :POINTER, :DWORD, :DWORD, :POINTER

DbgOutTextA proto :POINTER, :DWORD, :DWORD, :DWORD, :POINTER
DbgOutTextW proto :POINTER, :DWORD, :DWORD, :DWORD, :POINTER
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  DbgOutText textequ <DbgOutTextA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  DbgOutText textequ <DbgOutTextW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

DbgOutTextCA proto :POINTER, :DWORD, :DWORD, :DWORD, :DWORD, :POINTER
DbgOutTextCW proto :POINTER, :DWORD, :DWORD, :DWORD, :DWORD, :POINTER
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  DbgOutTextC textequ <DbgOutTextCA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  DbgOutTextC textequ <DbgOutTextCW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

DbgBuildStrMsgA proto :POINTER, :DWORD, :DWORD, :DWORD, :POINTER
DbgBuildStrMsgW proto :POINTER, :DWORD, :DWORD, :DWORD, :POINTER
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  DbgBuildStrMsg textequ <DbgBuildStrMsgA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  DbgBuildStrMsg textequ <DbgBuildStrMsgW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

DbgBuildChtMsg proto :BYTE, :POINTER, :DWORD, :POINTER

;OOP model procedures
GetObjectID proto :POINTER
GetAncestorID proto :DWORD
GetObjectTemplate proto :DWORD


;General purpose procedures
if TARGET_PLATFORM eq PLATFORM_WINDOWS
  GetWinVersion proto :POINTER, :POINTER, :POINTER
  AppsUseLightTheme proto
  SystemUsesLightTheme proto
  LoadCommonControls proto :DWORD
  CenterForm proto :DWORD, :DWORD
  GetRawClientRect proto :HANDLE, :PRECT
  GetBottomWindow proto :HANDLE
  MoveWindowVisible proto :HANDLE, :SDWORD, :SDWORD
  WndFadeIn proto :HANDLE, :DWORD, :DWORD, :DWORD, :DWORD
  WndFadeOut proto :HANDLE, :DWORD, :DWORD, :DWORD, :DWORD
  DrawTransparentBitmap proto :HANDLE, :HANDLE, :DWORD, :DWORD, :DWORD
  CreateBitmapFromFileInMem proto :POINTER
  CreateBitmapFromCompressedFileInRes proto :HINSTANCE, :XWORD
  WriteBitmapToFile proto :HANDLE, :HANDLE, :HANDLE
  SaveBitmapAsFileA proto :HANDLE, :HANDLE, :POINTER
  SaveBitmapAsFileW proto :HANDLE, :HANDLE, :POINTER
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    SaveBitmapAsFile textequ <SaveBitmapAsFileA>
  elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
    SaveBitmapAsFile textequ <SaveBitmapAsFileW>
  else
    echo Warning: incompatible TARGET_STR_TYPE
  endif
  CreateCursorFromCompressedFileInRes proto :HINSTANCE, :XWORD, :DWORD, :DWORD
  CreateIconFromCompressedFileInRes proto :HINSTANCE, :XWORD, :DWORD, :DWORD
  Bmp2Rgn proto :HANDLE, :DWORD
  AreVisualStylesEnabled proto
  SetClientSize proto :HANDLE, :DWORD, :DWORD
  SysShutdown proto :DWORD, :DWORD
  SysStandby proto
  WaitForProcess proto :DWORD, :DWORD
  IsProcessElevated proto :HANDLE
  IsWinNT proto
  IsAdmin proto
  GetLogProcCount proto :POINTER
  IsScrollBarVisible proto :HANDLE, :DWORD
  GetDlgBaseUnits proto :HANDLE
  SendChildrenMessage proto :HANDLE, :DWORD, :WPARAM, :LPARAM
  CompressMem proto :POINTER, :DWORD, :DWORD
  CompressMemToFile proto :POINTER, :DWORD, :DWORD, :HANDLE
  DecompressFromFile proto :HANDLE
  DecompressMem proto :POINTER, :DWORD, :DWORD
  DecompressFileFromRes proto :HINSTANCE, :XWORD
  DecompressFileInMem proto :POINTER, :DWORD
  ErrorMessageBoxA proto :HANDLE, :POINTER, :WORD, :DWORD
  ErrorMessageBoxW proto :HANDLE, :POINTER, :WORD, :DWORD
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    ErrorMessageBox textequ <ErrorMessageBoxA>
  elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
    ErrorMessageBox textequ <ErrorMessageBoxW>
  else
    echo Warning: incompatible TARGET_STR_TYPE
  endif

  SetPrivilegeTokenA proto :HANDLE, :POINTER, :DWORD
  SetPrivilegeTokenW proto :HANDLE, :POINTER, :DWORD
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    SetPrivilegeToken textequ <SetPrivilegeTokenA>
  elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
    SetPrivilegeToken textequ <SetPrivilegeTokenW>
  else
    echo Warning: incompatible TARGET_STR_TYPE
  endif

  ParseA proto :POINTER, :POINTER, :DWORD
  ParseW proto :POINTER, :POINTER, :DWORD
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    Parse textequ <ParseA>
  elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
    Parse textequ <ParseW>
  else
    echo Warning: incompatible TARGET_STR_TYPE
  endif

  ShortToLongPathNameA proto :POINTER
  ShortToLongPathNameW proto :POINTER
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    ShortToLongPathName textequ <ShortToLongPathNameA>
  elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
    ShortToLongPathName textequ <ShortToLongPathNameW>
  else
    echo Warning: incompatible TARGET_STR_TYPE
  endif

  FileExistA proto :POINTER
  FileExistW proto :POINTER
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    FileExist textequ <FileExistA>
  elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
    FileExist textequ <FileExistW>
  else
    echo Warning: incompatible TARGET_STR_TYPE
  endif

  FindFileA proto :POINTER, :POINTER, :POINTER
  FindFileW proto :POINTER, :POINTER, :POINTER
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    FindFile textequ <FindFileA>
  elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
    FindFile textequ <FindFileW>
  else
    echo Warning: incompatible TARGET_STR_TYPE
  endif

  CreatePathA proto :POINTER
  CreatePathW proto :POINTER
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    CreatePath textequ <CreatePathA>
  elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
    CreatePath textequ <CreatePathW>
  else
    echo Warning: incompatible TARGET_STR_TYPE
  endif

  GetSingletonHandleA proto :POINTER
  GetSingletonHandleW proto :POINTER
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    GetSingletonHandle textequ <GetSingletonHandleA>
  elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
    GetSingletonHandle textequ <GetSingletonHandleW>
  else
    echo Warning: incompatible TARGET_STR_TYPE
  endif

  GetPrevInstanceA proto :POINTER, :POINTER
  GetPrevInstanceW proto :POINTER, :POINTER
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    GetPrevInstance textequ <GetPrevInstanceA>
  elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
    GetPrevInstance textequ <GetPrevInstanceW>
  else
    echo Warning: incompatible TARGET_STR_TYPE
  endif

  ActivatePrevInstanceA proto :POINTER, :POINTER
  ActivatePrevInstanceW proto :POINTER, :POINTER
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    ActivatePrevInstance textequ <ActivatePrevInstanceA>
  elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
    ActivatePrevInstance textequ <ActivatePrevInstanceW>
  else
    echo Warning: incompatible TARGET_STR_TYPE
  endif

  FindModuleByAddrA proto :POINTER, :POINTER
  FindModuleByAddrW proto :POINTER, :POINTER
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    FindModuleByAddr textequ <FindModuleByAddrA>
  elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
    FindModuleByAddr textequ <FindModuleByAddrW>
  else
    echo Warning: incompatible TARGET_STR_TYPE
  endif

  SetExceptionMessageA proto :POINTER, :POINTER, :POINTER
  SetExceptionMessageW proto :POINTER, :POINTER, :POINTER
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    SetExceptionMessage textequ <SetExceptionMessageA>
  elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
    SetExceptionMessage textequ <SetExceptionMessageW>
  else
    echo Warning: incompatible TARGET_STR_TYPE
  endif

  GetFileLinesA_SCL proto :HANDLE
  GetFileLinesA_SSE2 proto :HANDLE
  GetFileLinesA_AVX2 proto :HANDLE
  GetFileLinesW_SCL proto :HANDLE
  GetFileLinesW_SSE2 proto :HANDLE
  GetFileLinesW_AVX2 proto :HANDLE
  if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
    GetFileLinesA textequ <GetFileLinesA_AVX2>
    GetFileLinesW textequ <GetFileLinesW_AVX2>
  elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
    GetFileLinesA textequ <GetFileLinesA_SSE2>
    GetFileLinesW textequ <GetFileLinesW_SSE2>
  else
    GetFileLinesA textequ <GetFileLinesA_SCL>
    GetFileLinesW textequ <GetFileLinesW_SCL>
  endif
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    GetFileLines textequ <GetFileLinesA>
  elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
    GetFileLines textequ <GetFileLinesW>
  else
    echo Warning: incompatible TARGET_STR_TYPE
  endif

  ;Net procedures. Programs that use them must link WinInet.lib
  NetReadUrlToFile proto :HANDLE, :HANDLE, :DWORD
  NetDownloadFileA proto :POINTER, :POINTER
  NetDownloadFileW proto :POINTER, :POINTER
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    NetDownloadFile textequ <NetDownloadFileA>
  elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
    NetDownloadFile textequ <NetDownloadFileW>
  else
    echo Warning: incompatible TARGET_STR_TYPE
  endif

  NetErr2StrA proto :DWORD, :POINTER, :DWORD
  NetErr2StrW proto :DWORD, :POINTER, :DWORD
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    NetErr2Str textequ <NetErr2StrA>
  elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
    NetErr2Str textequ <NetErr2StrW>
  else
    echo Warning: incompatible TARGET_STR_TYPE
  endif

  DllErr2StrA proto :DWORD, :POINTER, :DWORD, :POINTER
  DllErr2StrW proto :DWORD, :POINTER, :DWORD, :POINTER
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    DllErr2Str textequ <DllErr2StrA>
  elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
    DllErr2Str textequ <DllErr2StrW>
  else
    echo Warning: incompatible TARGET_STR_TYPE
  endif

  Err2StrA proto :DWORD, :POINTER, :DWORD
  Err2StrW proto :DWORD, :POINTER, :DWORD
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    Err2Str textequ <Err2StrA>
  elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
    Err2Str textequ <Err2StrW>
  else
    echo Warning: incompatible TARGET_STR_TYPE
  endif

  GetExceptionStrA proto :DWORD
  GetExceptionStrW proto :DWORD
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    GetExceptionStr textequ <GetExceptionStrA>
  elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
    GetExceptionStr textequ <GetExceptionStrW>
  else
    echo Warning: incompatible TARGET_STR_TYPE
  endif

  LoadPngFromResourceA proto :PSTRING
  LoadPngFromResourceW proto :PSTRING
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    LoadPngFromResource textequ <LoadPngFromResourceA>
  elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
    LoadPngFromResource textequ <LoadPngFromResourceW>
  else
    echo Warning: incompatible TARGET_STR_TYPE
  endif

  MsgBoxA proto :HANDLE, :POINTER, :POINTER, :DWORD
  MsgBoxW proto :HANDLE, :POINTER, :POINTER, :DWORD
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    MsgBox textequ <MsgBoxA>
  elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
    MsgBox textequ <MsgBoxW>
  else
    echo Warning: incompatible TARGET_STR_TYPE
  endif

  SetMsgBoxThemes proto :POINTER, :POINTER, :POINTER
  SetMsgBoxFlash proto :DWORD, :DWORD, :DWORD, :DWORD

  MB_TEXTVIEW              equ 00400000h        ;BIT22, MsgBox renders the text as TextView markup

  MBXNC_DEFAULT            equ 0                ;Used when no icon flag matches
  MBXNC_WARNING            equ 1                ;MB_ICONWARNING / MB_ICONEXCLAMATION
  MBXNC_ERROR              equ 2                ;MB_ICONERROR / MB_ICONSTOP / MB_ICONHAND

; File hash procedures
  GFH_MD2   equ   08001h
  GFH_MD4   equ   08002h
  GFH_MD5   equ   08003h
  GFH_SHA   equ   08004h
  GFH_SHA1  equ   08004h       ;Same as GFH_SHA
  GFH_MAC   equ   08005h

  GetFileHashA proto :POINTER, :POINTER, :DWORD
  GetFileHashW proto :POINTER, :POINTER, :DWORD
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    GetFileHash textequ <GetFileHashA>
  elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
    GetFileHash textequ <GetFileHashW>
  else
    echo Warning: incompatible TARGET_STR_TYPE
  endif

; ROP operators
;
; Reverse Polish notation
;
; Operand Meaning:                             Operator Meaning:
; D Destination bitmap                         a Bitwise AND
; P Selected brush (also called pattern)       n Bitwise NOT (inverse)
; S Source bitmap                              o Bitwise OR
;                                              x Bitwise exclusive OR (XOR)

  ROP_0           equ   00000042h   ;BLACKNESS
  ROP_DPSoon      equ   00010289h
  ROP_DPSona      equ   00020C89h
  ROP_PSon        equ   000300AAh
  ROP_SDPona      equ   00040C88h
  ROP_DPon        equ   000500A9h
  ROP_PDSxnon     equ   00060865h
  ROP_PDSaon      equ   000702C5h
  ROP_SDPnaa      equ   00080F08h
  ROP_PDSxon      equ   00090245h
  ROP_DPna        equ   000A0329h
  ROP_PSDnaon     equ   000B0B2Ah
  ROP_SPna        equ   000C0324h
  ROP_PDSnaon     equ   000D0B25h
  ROP_PDSonon     equ   000E08A5h
  ROP_Pn          equ   000F0001h
  ROP_PDSona      equ   00100C85h
  ROP_DSon        equ   001100A6h   ;NOTSRCERASE
  ROP_SDPxnon     equ   00120868h
  ROP_SDPaon      equ   001302C8h
  ROP_DPSxnon     equ   00140869h
  ROP_DPSaon      equ   001502C9h
  ROP_PSDPSanaxx  equ   00165CCAh
  ROP_SSPxDSxaxn  equ   00171D54h
  ROP_SPxPDxa     equ   00180D59h
  ROP_SDPSanaxn   equ   00191CC8h
  ROP_PDSPaox     equ   001A06C5h
  ROP_SDPSxaxn    equ   001B0768h
  ROP_PSDPaox     equ   001C06CAh
  ROP_DSPDxaxn    equ   001D0766h
  ROP_PDSox       equ   001E01A5h
  ROP_PDSoan      equ   001F0385h
  ROP_DPSnaa      equ   00200F09h
  ROP_SDPxon      equ   00210248h
  ROP_DSna        equ   00220326h
  ROP_SPDnaon     equ   00230B24h
  ROP_SPxDSxa     equ   00240D55h
  ROP_PDSPanaxn   equ   00251CC5h
  ROP_SDPSaox     equ   002606C8h
  ROP_SDPSxnox    equ   00271868h
  ROP_DPSxa       equ   00280369h
  ROP_PSDPSaoxxn  equ   002916CAh
  ROP_DPSana      equ   002A0CC9h
  ROP_SSPxPDxaxn  equ   002B1D58h
  ROP_SPDSoax     equ   002C0784h
  ROP_PSDnox      equ   002D060Ah
  ROP_PSDPxox     equ   002E064Ah
  ROP_PSDnoan     equ   002F0E2Ah
  ROP_PSna        equ   0030032Ah
  ROP_SDPnaon     equ   00310B28h
  ROP_SDPSoox     equ   00320688h
  ROP_Sn          equ   00330008h   ;NOTSRCCOPY
  ROP_SPDSaox     equ   003406C4h
  ROP_SPDSxnox    equ   00351864h
  ROP_SDPox       equ   003601A8h
  ROP_SDPoan      equ   00370388h
  ROP_PSDPoax     equ   0038078Ah
  ROP_SPDnox      equ   00390604h
  ROP_SPDSxox     equ   003A0644h
  ROP_SPDnoan     equ   003B0E24h
  ROP_PSx         equ   003C004Ah
  ROP_SPDSonox    equ   003D18A4h
  ROP_SPDSnaox    equ   003E1B24h
  ROP_PSan        equ   003F00EAh
  ROP_PSDnaa      equ   00400F0Ah
  ROP_DPSxon      equ   00410249h
  ROP_SDxPDxa     equ   00420D5Dh
  ROP_SPDSanaxn   equ   00431CC4h
  ROP_SDna        equ   00440328h   ;SRCERASE
  ROP_DPSnaon     equ   00450B29h
  ROP_DSPDaox     equ   004606C6h
  ROP_PSDPxaxn    equ   0047076Ah
  ROP_SDPxa       equ   00480368h
  ROP_PDSPDaoxxn  equ   004916C5h
  ROP_DPSDoax     equ   004A0789h
  ROP_PDSnox      equ   004B0605h
  ROP_SDPana      equ   004C0CC8h
  ROP_SSPxDSxoxn  equ   004D1954h
  ROP_PDSPxox     equ   004E0645h
  ROP_PDSnoan     equ   004F0E25h
  ROP_PDna        equ   00500325h
  ROP_DSPnaon     equ   00510B26h
  ROP_DPSDaox     equ   005206C9h
  ROP_SPDSxaxn    equ   00530764h
  ROP_DPSonon     equ   005408A9h
  ROP_Dn          equ   00550009h   ;DSTINVERT
  ROP_DPSox       equ   005601A9h
  ROP_DPSoan      equ   00570389h
  ROP_PDSPoax     equ   00580785h
  ROP_DPSnox      equ   00590609h
  ROP_DPx         equ   005A0049h   ;PATINVERT
  ROP_DPSDonox    equ   005B18A9h
  ROP_DPSDxox     equ   005C0649h
  ROP_DPSnoan     equ   005D0E29h
  ROP_DPSDnaox    equ   005E1B29h
  ROP_DPan        equ   005F00E9h
  ROP_PDSxa       equ   00600365h
  ROP_DSPDSaoxxn  equ   006116C6h
  ROP_DSPDoax     equ   00620786h
  ROP_SDPnox      equ   00630608h
  ROP_SDPSoax     equ   00640788h
  ROP_DSPnox      equ   00650606h
  ROP_DSx         equ   00660046h   ;SRCINVERT
  ROP_SDPSonox    equ   006718A8h
  ROP_DSPDSonoxxn equ   006858A6h
  ROP_PDSxxn      equ   00690145h
  ROP_DPSax       equ   006A01E9h
  ROP_PSDPSoaxxn  equ   006B178Ah
  ROP_SDPax       equ   006C01E8h
  ROP_PDSPDoaxxn  equ   006D1785h
  ROP_SDPSnoax    equ   006E1E28h
  ROP_PDSxnan     equ   006F0C65h
  ROP_PDSana      equ   00700CC5h
  ROP_SSDxPDxaxn  equ   00711D5Ch
  ROP_SDPSxox     equ   00720648h
  ROP_SDPnoan     equ   00730E28h
  ROP_DSPDxox     equ   00740646h
  ROP_DSPnoan     equ   00750E26h
  ROP_SDPSnaox    equ   00761B28h
  ROP_DSan        equ   007700E6h
  ROP_PDSax       equ   007801E5h
  ROP_DSPDSoaxxn  equ   00791786h
  ROP_DPSDnoax    equ   007A1E29h
  ROP_SDPxnan     equ   007B0C68h
  ROP_SPDSnoax    equ   007C1E24h
  ROP_DPSxnan     equ   007D0C69h
  ROP_SPxDSxo     equ   007E0955h
  ROP_DPSaan      equ   007F03C9h
  ROP_DPSaa       equ   008003E9h
  ROP_SPxDSxon    equ   00810975h
  ROP_DPSxna      equ   00820C49h
  ROP_SPDSnoaxn   equ   00831E04h
  ROP_SDPxna      equ   00840C48h
  ROP_PDSPnoaxn   equ   00851E05h
  ROP_DSPDSoaxx   equ   008617A6h
  ROP_PDSaxn      equ   008701C5h
  ROP_DSa         equ   008800C6h   ;SRCAND
  ROP_SDPSnaoxn   equ   00891B08h
  ROP_DSPnoa      equ   008A0E06h
  ROP_DSPDxoxn    equ   008B0666h
  ROP_SDPnoa      equ   008C0E08h
  ROP_SDPSxoxn    equ   008D0668h
  ROP_SSDxPDxax   equ   008E1D7Ch
  ROP_PDSanan     equ   008F0CE5h
  ROP_PDSxna      equ   00900C45h
  ROP_SDPSnoaxn   equ   00911E08h
  ROP_DPSDPoaxx   equ   009217A9h
  ROP_SPDaxn      equ   009301C4h
  ROP_PSDPSoaxx   equ   009417AAh
  ROP_DPSaxn      equ   009501C9h
  ROP_DPSxx       equ   00960169h
  ROP_PSDPSonoxx  equ   0097588Ah
  ROP_SDPSonoxn   equ   00981888h
  ROP_DSxn        equ   00990066h
  ROP_DPSnax      equ   009A0709h
  ROP_SDPSoaxn    equ   009B07A8h
  ROP_SPDnax      equ   009C0704h
  ROP_DSPDoaxn    equ   009D07A6h
  ROP_DSPDSaoxx   equ   009E16E6h
  ROP_PDSxan      equ   009F0345h
  ROP_DPa         equ   00A000C9h
  ROP_PDSPnaoxn   equ   00A11B05h
  ROP_DPSnoa      equ   00A20E09h
  ROP_DPSDxoxn    equ   00A30669h
  ROP_PDSPonoxn   equ   00A41885h
  ROP_PDxn        equ   00A50065h
  ROP_DSPnax      equ   00A60706h
  ROP_PDSPoaxn    equ   00A707A5h
  ROP_DPSoa       equ   00A803A9h
  ROP_DPSoxn      equ   00A90189h
  ROP_D           equ   00AA0029h
  ROP_DPSono      equ   00AB0889h
  ROP_SPDSxax     equ   00AC0744h
  ROP_DPSDaoxn    equ   00AD06E9h
  ROP_DSPnao      equ   00AE0B06h
  ROP_DPno        equ   00AF0229h
  ROP_PDSnoa      equ   00B00E05h
  ROP_PDSPxoxn    equ   00B10665h
  ROP_SSPxDSxox   equ   00B21974h
  ROP_SDPanan     equ   00B30CE8h
  ROP_PSDnax      equ   00B4070Ah
  ROP_DPSDoaxn    equ   00B507A9h
  ROP_DPSDPaoxx   equ   00B616E9h
  ROP_SDPxan      equ   00B70348h
  ROP_PSDPxax     equ   00B8074Ah   ;MAGICROP => Halftone
  ROP_DSPDaoxn    equ   00B906E6h
  ROP_DPSnao      equ   00BA0B09h
  ROP_DSno        equ   00BB0226h   ;MERGEPAINT
  ROP_SPDSanax    equ   00BC1CE4h
  ROP_SDxPDxan    equ   00BD0D7Dh
  ROP_DPSxo       equ   00BE0269h
  ROP_DPSano      equ   00BF08C9h
  ROP_PSa         equ   00C000CAh   ;MERGECOPY
  ROP_SPDSnaoxn   equ   00C11B04h
  ROP_SPDSonoxn   equ   00C21884h
  ROP_PSxn        equ   00C3006Ah
  ROP_SPDnoa      equ   00C40E04h
  ROP_SPDSxoxn    equ   00C50664h
  ROP_SDPnax      equ   00C60708h
  ROP_PSDPoaxn    equ   00C707AAh
  ROP_SDPoa       equ   00C803A8h
  ROP_SPDoxn      equ   00C90184h
  ROP_DPSDxax     equ   00CA0749h
  ROP_SPDSaoxn    equ   00CB06E4h
  ROP_S           equ   00CC0020h   ;SRCCOPY
  ROP_SDPono      equ   00CD0888h
  ROP_SDPnao      equ   00CE0B08h
  ROP_SPno        equ   00CF0224h
  ROP_PSDnoa      equ   00D00E0Ah
  ROP_PSDPxoxn    equ   00D1066Ah
  ROP_PDSnax      equ   00D20705h
  ROP_SPDSoaxn    equ   00D307A4h
  ROP_SSPxPDxax   equ   00D41D78h
  ROP_DPSanan     equ   00D50CE9h
  ROP_PSDPSaoxx   equ   00D616EAh
  ROP_DPSxan      equ   00D70349h
  ROP_PDSPxax     equ   00D80745h
  ROP_SDPSaoxn    equ   00D906E8h
  ROP_DPSDanax    equ   00DA1CE9h
  ROP_SPxDSxan    equ   00DB0D75h
  ROP_SPDnao      equ   00DC0B04h
  ROP_SDno        equ   00DD0228h
  ROP_SDPxo       equ   00DE0268h
  ROP_SDPano      equ   00DF08C8h
  ROP_PDSoa       equ   00E003A5h
  ROP_PDSoxn      equ   00E10185h
  ROP_DSPDxax     equ   00E20746h   ;MAGICROP_2
  ROP_PSDPaoxn    equ   00E306EAh
  ROP_SDPSxax     equ   00E40748h
  ROP_PDSPaoxn    equ   00E506E5h
  ROP_SDPSanax    equ   00E61CE8h
  ROP_SPxPDxan    equ   00E70D79h
  ROP_SSPxDSxax   equ   00E81D74h
  ROP_DSPDSanaxxn equ   00E95CE6h
  ROP_DPSao       equ   00EA02E9h
  ROP_DPSxno      equ   00EB0849h
  ROP_SDPao       equ   00EC02E8h
  ROP_SDPxno      equ   00ED0848h
  ROP_DSo         equ   00EE0086h   ;SRCPAINT
  ROP_SDPnoo      equ   00EF0A08h
  ROP_P           equ   00F00021h   ;PATCOPY
  ROP_PDSono      equ   00F10885h
  ROP_PDSnao      equ   00F20B05h
  ROP_PSno        equ   00F3022Ah
  ROP_PSDnao      equ   00F40B0Ah
  ROP_PDno        equ   00F50225h
  ROP_PDSxo       equ   00F60265h
  ROP_PDSano      equ   00F708C5h
  ROP_PDSao       equ   00F802E5h
  ROP_PDSxno      equ   00F90845h
  ROP_DPo         equ   00FA0089h
  ROP_DPSnoo      equ   00FB0A09h   ;PATPAINT
  ROP_PSo         equ   00FC008Ah
  ROP_PSDnoo      equ   00FD0A0Ah
  ROP_DPSoo       equ   00FE02A9h
  ROP_1           equ   00FF0062h   ;WHITENESS

  SetShellAssociationA proto :DWORD, :POINTER, :POINTER, :POINTER, :POINTER
  SetShellAssociationW proto :DWORD, :POINTER, :POINTER, :POINTER, :POINTER
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    SetShellAssociation textequ <SetShellAssociationA>
  elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
    SetShellAssociation textequ <SetShellAssociationW>
  else
    echo Warning: incompatible TARGET_STR_TYPE
  endif

  SetShellPerceivedTypeA proto :DWORD, :POINTER, :POINTER
  SetShellPerceivedTypeW proto :DWORD, :POINTER, :POINTER
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    SetShellPerceivedType textequ <SetShellPerceivedTypeA>
  elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
    SetShellPerceivedType textequ <SetShellPerceivedTypeW>
  else
    echo Warning: incompatible TARGET_STR_TYPE
  endif

  RegisterFileTypeA proto :POINTER, :POINTER, :POINTER, :POINTER
  RegisterFileTypeW proto :POINTER, :POINTER, :POINTER, :POINTER
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    RegisterFileType textequ <RegisterFileTypeA>
  elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
    RegisterFileType textequ <RegisterFileTypeW>
  else
    echo Warning: incompatible TARGET_STR_TYPE
  endif

  PathSegmentsToEnvVarsA proto :POINTER
  PathSegmentsToEnvVarsW proto :POINTER
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    PathSegmentsToEnvVars textequ <PathSegmentsToEnvVarsA>
  elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
    PathSegmentsToEnvVars textequ <PathSegmentsToEnvVarsW>
  else
    echo Warning: incompatible TARGET_STR_TYPE
  endif

  EHandler proto :POINTER, :POINTER, :POINTER, :POINTER
endif

IsPntInRect proto :POINTER, :POINTER
Random32 proto :DWORD
IsGUIDEqual proto :POINTER, :POINTER
IsHardwareFeaturePresent proto :BYTE
NewObjInst_SCL proto :DWORD
NewObjInst_SSE2 proto :DWORD
NewObjInst_AVX proto :DWORD
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  NewObjInst textequ <NewObjInst_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  NewObjInst textequ <NewObjInst_SSE2>
else
  NewObjInst textequ <NewObjInst_SCL>
endif
UTF8ToWide_SCL proto :POINTER, :POINTER, :DWORD
UTF8ToWide_SSE2 proto :POINTER, :POINTER, :DWORD
UTF8ToWide_AVX2 proto :POINTER, :POINTER, :DWORD
UTF8ToWideSize_SCL proto :POINTER
UTF8ToWideSize_SSE2 proto :POINTER
UTF8ToWideSize_AVX2 proto :POINTER
WideToUTF8_SCL proto :POINTER, :POINTER, :DWORD
WideToUTF8_SSE2 proto :POINTER, :POINTER, :DWORD
WideToUTF8_AVX2 proto :POINTER, :POINTER, :DWORD
WideToUTF8Size_SCL proto :POINTER
WideToUTF8Size_SSE2 proto :POINTER
WideToUTF8Size_AVX2 proto :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  UTF8ToWide textequ <UTF8ToWide_AVX2>
  UTF8ToWideSize textequ <UTF8ToWideSize_AVX2>
  WideToUTF8 textequ <WideToUTF8_AVX2>
  WideToUTF8Size textequ <WideToUTF8Size_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  UTF8ToWide textequ <UTF8ToWide_SSE2>
  UTF8ToWideSize textequ <UTF8ToWideSize_SSE2>
  WideToUTF8 textequ <WideToUTF8_SSE2>
  WideToUTF8Size textequ <WideToUTF8Size_SSE2>
else
  UTF8ToWide textequ <UTF8ToWide_SCL>
  UTF8ToWideSize textequ <UTF8ToWideSize_SCL>
  WideToUTF8 textequ <WideToUTF8_SCL>
  WideToUTF8Size textequ <WideToUTF8Size_SCL>
endif
Real4ToHalf proto :REAL4


;Radix Sort procedures
RadixSortI32 proto :POINTER, :DWORD, :POINTER
RadixSortPtrI32 proto :POINTER, :DWORD, :DWORD, :POINTER
RadixSortUI32 proto :POINTER, :DWORD, :POINTER
RadixSortPtrUI32 proto :POINTER, :DWORD, :DWORD, :POINTER
RadixSortF32 proto :POINTER, :DWORD, :POINTER
RadixSortPtrF32 proto :POINTER, :DWORD, :DWORD, :POINTER
RadixSortF64 proto :POINTER, :DWORD, :POINTER
RadixSortPtrF64 proto :POINTER, :DWORD, :DWORD, :POINTER


;CRC32 procedures
aCRC32C proto :POINTER, :DWORD
uCRC32C proto :POINTER, :DWORD

;PDF View
PdfViewA proto :HANDLE, :POINTER, :POINTER
PdfViewW proto :HANDLE, :POINTER, :POINTER
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  PdfView textequ <PdfViewA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  PdfView textequ <PdfViewW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

;Simple Linear Regression
SLR_DATA struc
  pData       POINTER   ?   ;In
  xCount      XWORD     ?   ;In
  r8Slope     REAL8     ?   ;Out
  r8Intercept REAL8     ?   ;Out
  r8MSE       REAL8     ?   ;Out
  r8X         REAL8     ?   ;Internal use
  r8X2        REAL8     ?   ;Internal use
  r8Q         REAL8     ?   ;Internal use
SLR_DATA ends
PSLR_DATA typedef ptr SLR_DATA

SLR_Init            proto :PSLR_DATA
SLR_Calc_AB_DW_SCL proto :PSLR_DATA
SLR_Calc_AB_DW_SSE2 proto :PSLR_DATA
SLR_Calc_AB_DW_AVX proto :PSLR_DATA
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  SLR_Calc_AB_DW textequ <SLR_Calc_AB_DW_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  SLR_Calc_AB_DW textequ <SLR_Calc_AB_DW_SSE2>
else
  SLR_Calc_AB_DW textequ <SLR_Calc_AB_DW_SCL>
endif
SLR_Calc_AB_QW_SCL proto :PSLR_DATA
SLR_Calc_AB_QW_SSE2 proto :PSLR_DATA
SLR_Calc_AB_QW_AVX proto :PSLR_DATA
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  SLR_Calc_AB_QW textequ <SLR_Calc_AB_QW_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  SLR_Calc_AB_QW textequ <SLR_Calc_AB_QW_SSE2>
else
  SLR_Calc_AB_QW textequ <SLR_Calc_AB_QW_SCL>
endif
SLR_Calc_AB_R4_SCL proto :PSLR_DATA
SLR_Calc_AB_R4_SSE2 proto :PSLR_DATA
SLR_Calc_AB_R4_AVX proto :PSLR_DATA
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  SLR_Calc_AB_R4 textequ <SLR_Calc_AB_R4_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  SLR_Calc_AB_R4 textequ <SLR_Calc_AB_R4_SSE2>
else
  SLR_Calc_AB_R4 textequ <SLR_Calc_AB_R4_SCL>
endif
SLR_Calc_AB_R8_SCL proto :PSLR_DATA
SLR_Calc_AB_R8_SSE2 proto :PSLR_DATA
SLR_Calc_AB_R8_AVX proto :PSLR_DATA
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  SLR_Calc_AB_R8 textequ <SLR_Calc_AB_R8_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  SLR_Calc_AB_R8 textequ <SLR_Calc_AB_R8_SSE2>
else
  SLR_Calc_AB_R8 textequ <SLR_Calc_AB_R8_SCL>
endif
SLR_Calc_AB_MSE_DW_SCL proto :PSLR_DATA
SLR_Calc_AB_MSE_DW_SSE2 proto :PSLR_DATA
SLR_Calc_AB_MSE_DW_AVX proto :PSLR_DATA
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  SLR_Calc_AB_MSE_DW textequ <SLR_Calc_AB_MSE_DW_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  SLR_Calc_AB_MSE_DW textequ <SLR_Calc_AB_MSE_DW_SSE2>
else
  SLR_Calc_AB_MSE_DW textequ <SLR_Calc_AB_MSE_DW_SCL>
endif
SLR_Calc_AB_MSE_QW_SCL proto :PSLR_DATA
SLR_Calc_AB_MSE_QW_SSE2 proto :PSLR_DATA
SLR_Calc_AB_MSE_QW_AVX proto :PSLR_DATA
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  SLR_Calc_AB_MSE_QW textequ <SLR_Calc_AB_MSE_QW_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  SLR_Calc_AB_MSE_QW textequ <SLR_Calc_AB_MSE_QW_SSE2>
else
  SLR_Calc_AB_MSE_QW textequ <SLR_Calc_AB_MSE_QW_SCL>
endif
SLR_Calc_AB_MSE_R4_SCL proto :PSLR_DATA
SLR_Calc_AB_MSE_R4_SSE2 proto :PSLR_DATA
SLR_Calc_AB_MSE_R4_AVX proto :PSLR_DATA
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  SLR_Calc_AB_MSE_R4 textequ <SLR_Calc_AB_MSE_R4_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  SLR_Calc_AB_MSE_R4 textequ <SLR_Calc_AB_MSE_R4_SSE2>
else
  SLR_Calc_AB_MSE_R4 textequ <SLR_Calc_AB_MSE_R4_SCL>
endif
SLR_Calc_AB_MSE_R8_SCL proto :PSLR_DATA
SLR_Calc_AB_MSE_R8_SSE2 proto :PSLR_DATA
SLR_Calc_AB_MSE_R8_AVX proto :PSLR_DATA
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  SLR_Calc_AB_MSE_R8 textequ <SLR_Calc_AB_MSE_R8_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  SLR_Calc_AB_MSE_R8 textequ <SLR_Calc_AB_MSE_R8_SSE2>
else
  SLR_Calc_AB_MSE_R8 textequ <SLR_Calc_AB_MSE_R8_SCL>
endif

CalcVarianceDW_SCL proto :POINTER, :XWORD, :POINTER
CalcVarianceDW_SSE2 proto :POINTER, :XWORD, :POINTER
CalcVarianceDW_AVX proto :POINTER, :XWORD, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  CalcVarianceDW textequ <CalcVarianceDW_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  CalcVarianceDW textequ <CalcVarianceDW_SSE2>
else
  CalcVarianceDW textequ <CalcVarianceDW_SCL>
endif
CalcVarianceQW_SCL proto :POINTER, :XWORD, :POINTER
CalcVarianceQW_SSE2 proto :POINTER, :XWORD, :POINTER
CalcVarianceQW_AVX proto :POINTER, :XWORD, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  CalcVarianceQW textequ <CalcVarianceQW_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  CalcVarianceQW textequ <CalcVarianceQW_SSE2>
else
  CalcVarianceQW textequ <CalcVarianceQW_SCL>
endif
CalcVarianceR4_SCL proto :POINTER, :XWORD, :POINTER
CalcVarianceR4_SSE2 proto :POINTER, :XWORD, :POINTER
CalcVarianceR4_AVX proto :POINTER, :XWORD, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  CalcVarianceR4 textequ <CalcVarianceR4_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  CalcVarianceR4 textequ <CalcVarianceR4_SSE2>
else
  CalcVarianceR4 textequ <CalcVarianceR4_SCL>
endif
CalcVarianceR8_SCL proto :POINTER, :XWORD, :POINTER
CalcVarianceR8_SSE2 proto :POINTER, :XWORD, :POINTER
CalcVarianceR8_AVX proto :POINTER, :XWORD, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  CalcVarianceR8 textequ <CalcVarianceR8_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  CalcVarianceR8 textequ <CalcVarianceR8_SSE2>
else
  CalcVarianceR8 textequ <CalcVarianceR8_SCL>
endif

externdef BASE32_DEFAULT_ALPHABET:CHRA
externdef BASE32_DEFAULT_DECODE_TABLE:BYTE
externdef BASE32_HEX_ALPHABET:CHRA
externdef BASE32_HEX_DECODE_TABLE:BYTE
externdef BASE64_DEFAULT_ALPHABET:CHRA
externdef BASE64_DEFAULT_DECODE_TABLE:BYTE
externdef BASE64_URL_ALPHABET:CHRA
externdef BASE64_URL_DECODE_TABLE:BYTE

Base32EncodeA  proto :POINTER, :DWORD, :POINTER
Base32EncodeW  proto :POINTER, :DWORD, :POINTER
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  Base32Encode textequ <Base32EncodeA>
else
  Base32Encode textequ <Base32EncodeW>
endif

Base32DecodeA  proto :POINTER, :DWORD, :POINTER
Base32DecodeW  proto :POINTER, :DWORD, :POINTER
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  Base32Decode textequ <Base32DecodeA>
else
  Base32Decode textequ <Base32DecodeW>
endif

Base64EncodeA_SCL proto :POINTER, :DWORD, :POINTER
Base64EncodeA_SSE2 proto :POINTER, :DWORD, :POINTER
Base64EncodeA_AVX2 proto :POINTER, :DWORD, :POINTER
Base64EncodeW_SCL proto :POINTER, :DWORD, :POINTER
Base64EncodeW_SSE2 proto :POINTER, :DWORD, :POINTER
Base64EncodeW_AVX2 proto :POINTER, :DWORD, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  Base64EncodeA textequ <Base64EncodeA_AVX2>
  Base64EncodeW textequ <Base64EncodeW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  Base64EncodeA textequ <Base64EncodeA_SSE2>
  Base64EncodeW textequ <Base64EncodeW_SSE2>
else
  Base64EncodeA textequ <Base64EncodeA_SCL>
  Base64EncodeW textequ <Base64EncodeW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  Base64Encode textequ <Base64EncodeA>
else
  Base64Encode textequ <Base64EncodeW>
endif

Base64DecodeA_SCL proto :POINTER, :DWORD, :POINTER
Base64DecodeA_SSE2 proto :POINTER, :DWORD, :POINTER
Base64DecodeA_AVX2 proto :POINTER, :DWORD, :POINTER
Base64DecodeW_SCL proto :POINTER, :DWORD, :POINTER
Base64DecodeW_SSE2 proto :POINTER, :DWORD, :POINTER
Base64DecodeW_AVX2 proto :POINTER, :DWORD, :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX2
  Base64DecodeA textequ <Base64DecodeA_AVX2>
  Base64DecodeW textequ <Base64DecodeW_AVX2>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  Base64DecodeA textequ <Base64DecodeA_SSE2>
  Base64DecodeW textequ <Base64DecodeW_SSE2>
else
  Base64DecodeA textequ <Base64DecodeA_SCL>
  Base64DecodeW textequ <Base64DecodeW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  Base64Decode textequ <Base64DecodeA>
else
  Base64Decode textequ <Base64DecodeW>
endif

;MemBlock procedures. The MemBlock layout and definitions are in MemBlock.inc.
MemBlockAlloc proto :DWORD
MemBlockFree proto :POINTER
MemBlockClone_SCL proto :POINTER
MemBlockClone_SSE2 proto :POINTER
MemBlockClone_AVX proto :POINTER
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  MemBlockClone textequ <MemBlockClone_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  MemBlockClone textequ <MemBlockClone_SSE2>
else
  MemBlockClone textequ <MemBlockClone_SCL>
endif

;A managed string points to a MemBlock payload, so it is freed like a MemBlock (NULL accepted).
MStrFree textequ <MemBlockFree>

;Managed string (MStr) procedures. The MStr layout and macros are defined in MStr.inc.
MStrNewFromMem_SCL proto :DWORD, :POINTER, :DWORD
MStrNewFromMem_SSE2 proto :DWORD, :POINTER, :DWORD
MStrNewFromMem_AVX proto :DWORD, :POINTER, :DWORD
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  MStrNewFromMem textequ <MStrNewFromMem_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  MStrNewFromMem textequ <MStrNewFromMem_SSE2>
else
  MStrNewFromMem textequ <MStrNewFromMem_SCL>
endif
MStrNew_SCL proto :DWORD, :PSTRING
MStrNew_SSE2 proto :DWORD, :PSTRING
MStrNew_AVX proto :DWORD, :PSTRING
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  MStrNew textequ <MStrNew_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  MStrNew textequ <MStrNew_SSE2>
else
  MStrNew textequ <MStrNew_SCL>
endif
MStrSize proto :PSTRING

MStrNewFromStrA_SCL proto :DWORD, :PSTRING
MStrNewFromStrA_SSE2 proto :DWORD, :PSTRING
MStrNewFromStrA_AVX proto :DWORD, :PSTRING
MStrNewFromStrW_SCL proto :DWORD, :PSTRING
MStrNewFromStrW_SSE2 proto :DWORD, :PSTRING
MStrNewFromStrW_AVX proto :DWORD, :PSTRING
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  MStrNewFromStrA textequ <MStrNewFromStrA_AVX>
  MStrNewFromStrW textequ <MStrNewFromStrW_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  MStrNewFromStrA textequ <MStrNewFromStrA_SSE2>
  MStrNewFromStrW textequ <MStrNewFromStrW_SSE2>
else
  MStrNewFromStrA textequ <MStrNewFromStrA_SCL>
  MStrNewFromStrW textequ <MStrNewFromStrW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  MStrNewFromStr textequ <MStrNewFromStrA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  MStrNewFromStr textequ <MStrNewFromStrW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

MStrCatStrA_SCL proto :PSTRING, :PSTRING
MStrCatStrA_SSE2 proto :PSTRING, :PSTRING
MStrCatStrA_AVX proto :PSTRING, :PSTRING
MStrCatStrW_SCL proto :PSTRING, :PSTRING
MStrCatStrW_SSE2 proto :PSTRING, :PSTRING
MStrCatStrW_AVX proto :PSTRING, :PSTRING
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  MStrCatStrA textequ <MStrCatStrA_AVX>
  MStrCatStrW textequ <MStrCatStrW_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  MStrCatStrA textequ <MStrCatStrA_SSE2>
  MStrCatStrW textequ <MStrCatStrW_SSE2>
else
  MStrCatStrA textequ <MStrCatStrA_SCL>
  MStrCatStrW textequ <MStrCatStrW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  MStrCatStr textequ <MStrCatStrA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  MStrCatStr textequ <MStrCatStrW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

MStrCatA_SCL proto :PSTRING, :PSTRING
MStrCatA_SSE2 proto :PSTRING, :PSTRING
MStrCatA_AVX proto :PSTRING, :PSTRING
MStrCatW_SCL proto :PSTRING, :PSTRING
MStrCatW_SSE2 proto :PSTRING, :PSTRING
MStrCatW_AVX proto :PSTRING, :PSTRING
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  MStrCatA textequ <MStrCatA_AVX>
  MStrCatW textequ <MStrCatW_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  MStrCatA textequ <MStrCatA_SSE2>
  MStrCatW textequ <MStrCatW_SSE2>
else
  MStrCatA textequ <MStrCatA_SCL>
  MStrCatW textequ <MStrCatW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  MStrCat textequ <MStrCatA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  MStrCat textequ <MStrCatW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

MStrCatChrA_SCL proto :PSTRING, :CHRA
MStrCatChrA_SSE2 proto :PSTRING, :CHRA
MStrCatChrA_AVX proto :PSTRING, :CHRA
MStrCatChrW_SCL proto :PSTRING, :CHRW
MStrCatChrW_SSE2 proto :PSTRING, :CHRW
MStrCatChrW_AVX proto :PSTRING, :CHRW
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  MStrCatChrA textequ <MStrCatChrA_AVX>
  MStrCatChrW textequ <MStrCatChrW_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  MStrCatChrA textequ <MStrCatChrA_SSE2>
  MStrCatChrW textequ <MStrCatChrW_SSE2>
else
  MStrCatChrA textequ <MStrCatChrA_SCL>
  MStrCatChrW textequ <MStrCatChrW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  MStrCatChr textequ <MStrCatChrA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  MStrCatChr textequ <MStrCatChrW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

MStrMidA_SCL proto :PSTRING, :SDWORD, :DWORD
MStrMidA_SSE2 proto :PSTRING, :SDWORD, :DWORD
MStrMidA_AVX proto :PSTRING, :SDWORD, :DWORD
MStrMidW_SCL proto :PSTRING, :SDWORD, :DWORD
MStrMidW_SSE2 proto :PSTRING, :SDWORD, :DWORD
MStrMidW_AVX proto :PSTRING, :SDWORD, :DWORD
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  MStrMidA textequ <MStrMidA_AVX>
  MStrMidW textequ <MStrMidW_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  MStrMidA textequ <MStrMidA_SSE2>
  MStrMidW textequ <MStrMidW_SSE2>
else
  MStrMidA textequ <MStrMidA_SCL>
  MStrMidW textequ <MStrMidW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  MStrMid textequ <MStrMidA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  MStrMid textequ <MStrMidW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

MStrLengthA proto :PSTRING
MStrLengthW proto :PSTRING
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  MStrLength textequ <MStrLengthA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  MStrLength textequ <MStrLengthW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

MStrLTrimA_SCL proto :PSTRING
MStrLTrimA_SSE2 proto :PSTRING
MStrLTrimA_AVX proto :PSTRING
MStrLTrimW_SCL proto :PSTRING
MStrLTrimW_SSE2 proto :PSTRING
MStrLTrimW_AVX proto :PSTRING
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  MStrLTrimA textequ <MStrLTrimA_AVX>
  MStrLTrimW textequ <MStrLTrimW_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  MStrLTrimA textequ <MStrLTrimA_SSE2>
  MStrLTrimW textequ <MStrLTrimW_SSE2>
else
  MStrLTrimA textequ <MStrLTrimA_SCL>
  MStrLTrimW textequ <MStrLTrimW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  MStrLTrim textequ <MStrLTrimA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  MStrLTrim textequ <MStrLTrimW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

MStrRTrimA_SCL proto :PSTRING
MStrRTrimA_SSE2 proto :PSTRING
MStrRTrimA_AVX proto :PSTRING
MStrRTrimW_SCL proto :PSTRING
MStrRTrimW_SSE2 proto :PSTRING
MStrRTrimW_AVX proto :PSTRING
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  MStrRTrimA textequ <MStrRTrimA_AVX>
  MStrRTrimW textequ <MStrRTrimW_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  MStrRTrimA textequ <MStrRTrimA_SSE2>
  MStrRTrimW textequ <MStrRTrimW_SSE2>
else
  MStrRTrimA textequ <MStrRTrimA_SCL>
  MStrRTrimW textequ <MStrRTrimW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  MStrRTrim textequ <MStrRTrimA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  MStrRTrim textequ <MStrRTrimW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

MStrTrimA_SCL proto :PSTRING
MStrTrimA_SSE2 proto :PSTRING
MStrTrimA_AVX proto :PSTRING
MStrTrimW_SCL proto :PSTRING
MStrTrimW_SSE2 proto :PSTRING
MStrTrimW_AVX proto :PSTRING
if TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_AVX
  MStrTrimA textequ <MStrTrimA_AVX>
  MStrTrimW textequ <MStrTrimW_AVX>
elseif TARGET_CPU_SIMD_FEATURES ge CPU_FEATURE_SIMD_SSE2
  MStrTrimA textequ <MStrTrimA_SSE2>
  MStrTrimW textequ <MStrTrimW_SSE2>
else
  MStrTrimA textequ <MStrTrimA_SCL>
  MStrTrimW textequ <MStrTrimW_SCL>
endif
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  MStrTrim textequ <MStrTrimA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  MStrTrim textequ <MStrTrimW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif


_chkstk proto c
_alloca_probe_8 proto c
_alloca_probe_16 proto c
_alloca_8  equ _alloca_probe_8
_alloca_16 equ _alloca_probe_16


OPT_IS_BOOL     equ 0
OPT_IS_BIT      equ 1
OPT_IS_CHAR     equ 2
OPT_IS_DECIMAL  equ 3
OPT_IS_STRING   equ 4

;Option table entry
OPTION_ENTRY struct
  pSwitch   PSTRINGW  ?       ;-> BSTR
  bType     BYTE      ?
  xOffset   XWORD     ?
OPTION_ENTRY ends
POPTION_ENTRY typedef ptr OPTION_ENTRY

GetOption         proto :POPTION_ENTRY, :POINTER, :PSTRINGW
GetOptions        proto :POPTION_ENTRY, :POINTER, :PSTRINGW
ParseCmdLineArgs  proto :PSTRINGW

% include &IncPath&ObjAsm\DateTime.inc

DateToStrA        proto :PSTRINGA, :DWORD, :PDTL_DATE
DateToStrW        proto :PSTRINGW, :DWORD, :PDTL_DATE
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  DateToStr textequ <DateToStrA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  DateToStr textequ <DateToStrW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

TimeToStrA        proto :PSTRINGA, :DWORD, :PDTL_TIME
TimeToStrW        proto :PSTRINGW, :DWORD, :PDTL_TIME
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  TimeToStr textequ <TimeToStrA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  TimeToStr textequ <TimeToStrW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

DateTimeToStrA    proto :PSTRINGA, :DWORD, :PDTL_DATE, :DWORD, :PDTL_TIME
DateTimeToStrW    proto :PSTRINGW, :DWORD, :PDTL_DATE, :DWORD, :PDTL_TIME
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  DateTimeToStr textequ <DateTimeToStrA>
elseif TARGET_STR_TYPE eq STR_TYPE_WIDE
  DateTimeToStr textequ <DateTimeToStrW>
else
  echo Warning: incompatible TARGET_STR_TYPE
endif

IsLeapYear        proto :DWORD
GetSystemMillis   proto :PDTL_MILLIS

GetUtcHnsecs      proto :PDTL_HNSECS
GetLocHnsecs      proto :PDTL_HNSECS
GetSysHnsecs      proto :PDTL_HNSECS
TimeToHnsecs      proto :PDTL_HNSECS, :PDTL_TIME

HnsecsToTime      proto :PDTL_TIME, :PDTL_HNSECS
HnsecsToDate      proto :PDTL_DATE, :PDTL_HNSECS
HnsecsToDateTime  proto :PDTL_DATETIME, :PDTL_HNSECS

QueryCpuidSupported   proto
QueryCpuBrandStrA     proto :PSTRINGA
QueryCpuBrandStrW     proto :PSTRINGW
QueryCpuVendorStrA    proto :PSTRINGA
QueryCpuVendorStrW    proto :PSTRINGW
QueryCpuHypervisorVendorStrA proto :PSTRINGA
QueryCpuHypervisorVendorStrW proto :PSTRINGW
QueryCpuFeature       proto :WORD
QueryCpuStruct        proto :DWORD, :POINTER
QueryCpuValue         proto :DWORD, :POINTER

