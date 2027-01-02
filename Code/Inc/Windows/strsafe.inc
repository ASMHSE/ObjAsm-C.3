;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 16:42:51
;(C) G. Friedrich April 2024
;Source file: z:\tmp\run\old\ce\header\10.0.22000.0\shared\strsafe.h
;             Created on (UTC) 11/09/2021 17:28:24
;             Last modified on (UTC) 11/09/2021 17:28:24

ifndef _STRSAFE_H_INCLUDED_
  _STRSAFE_H_INCLUDED_ equ <>
  include stdio.inc ;stdio.h (Header Mapping)
  include string.inc ;string.h (Header Mapping)
  ;include stdarg.h ;skipped (Header Mapping)
  include specstrings.inc
  include winapifamily.inc
  if  not Defined(_W64)
    if  not Defined(__midl) and (Defined(_X86_) or Defined(_M_IX86) or Defined(_ARM_) or Defined(_M_ARM)) and (_MSC_VER ge 1300)
      ifndef _W64
      _W64 equ <__w64>
      endif
    else
      ifndef _W64
      _W64 equ <>
      endif
    endif
  endif
  if Defined(_M_MRX000) or Defined(_M_ALPHA) or Defined(_M_PPC) or Defined(_M_IA64) or Defined(_M_AMD64) or Defined(_M_ARM) or Defined(_M_ARM64)
    ifndef ALIGNMENT_MACHINE
    ALIGNMENT_MACHINE equ <>
    endif
    ifndef UNALIGNED
    UNALIGNED equ <__unaligned>
    endif
    if Defined(_WIN64)
      ifndef UNALIGNED64
      UNALIGNED64 equ <__unaligned>
      endif
    else
      ifndef UNALIGNED64
      UNALIGNED64 equ <>
      endif
    endif
  else
    ifndef UNALIGNED
    UNALIGNED equ <>
    endif
    ifndef UNALIGNED64
    UNALIGNED64 equ <>
    endif
  endif
  ifdef _WIN64
    size_t typedef QWORD
  else
    size_t typedef _W64
  endif
  ifndef _HRESULT_DEFINED
    ifndef _HRESULT_DEFINED
    _HRESULT_DEFINED equ <>
    endif
    HRESULT typedef SDWORD
  endif
  SUCCEEDED macro hr
    exitm <(((hr)) ge 0)>
  endm
  FAILED macro hr
    exitm <(((hr)) lt 0)>
  endm
  ifndef S_OK
  S_OK equ (0)
  endif
  C_ASSERT macro e
    .err <C_ASSERT: C code, not translated>
    exitm <0>
  endm
  ;[...]
  ifndef EXTERN_C
  EXTERN_C equ <extern>
  endif
  ifndef STRSAFE_USE_SECURE_CRT
    if Defined(__GOT_SECURE_LIB__) and (DefinedValue(__GOT_SECURE_LIB__) ge 200402)
      STRSAFE_USE_SECURE_CRT equ 0
    else
      ifndef STRSAFE_USE_SECURE_CRT
      STRSAFE_USE_SECURE_CRT equ 0
      endif
    endif
  endif
  ;[...]
  STRSAFEAPI equ <__inline HRESULT __stdcall>
  if Defined(STRSAFE_LIB_IMPL) or Defined(STRSAFE_LIB)
    STRSAFEWORKERAPI equ <EXTERN_C HRESULT __stdcall>
  else
    ifndef STRSAFEWORKERAPI
    STRSAFEWORKERAPI equ <static STRSAFEAPI>
    endif
  endif
  ifdef STRSAFE_LOCALE_FUNCTIONS
    if Defined(STRSAFE_LOCALE_LIB_IMPL) or Defined(STRSAFE_LIB)
      STRSAFELOCALEWORKERAPI equ <EXTERN_C HRESULT __stdcall>
    else
      ifndef STRSAFELOCALEWORKERAPI
      STRSAFELOCALEWORKERAPI equ <static STRSAFEAPI>
      endif
    endif
  endif
  if Defined(STRSAFE_LIB)
  endif
  if Defined(STRSAFE_NO_CB_FUNCTIONS) and Defined(STRSAFE_NO_CCH_FUNCTIONS)
    .err <cannot specify both STRSAFE_NO_CB_FUNCTIONS and STRSAFE_NO_CCH_FUNCTIONS ! !>
  endif
  ifndef STRSAFE_MAX_CCH
    STRSAFE_MAX_CCH equ 2147483647
  endif
  STRSAFE_MAX_LENGTH equ (STRSAFE_MAX_CCH - 1)
  STRSAFE_IGNORE_NULLS equ 00000100h
  STRSAFE_FILL_BEHIND_NULL equ 00000200h
  STRSAFE_FILL_ON_FAILURE equ 00000400h
  STRSAFE_NULL_ON_FAILURE equ 00000800h
  STRSAFE_NO_TRUNCATION equ 00001000h
  STRSAFE_VALID_FLAGS equ (000000FFh or STRSAFE_IGNORE_NULLS or STRSAFE_FILL_BEHIND_NULL or STRSAFE_FILL_ON_FAILURE or STRSAFE_NULL_ON_FAILURE or STRSAFE_NO_TRUNCATION)
  STRSAFE_FILL_BYTE macro x
    exitm <(((x and 000000FFh) or STRSAFE_FILL_BEHIND_NULL))>
  endm
  STRSAFE_FAILURE_BYTE macro x
    exitm <(((x and 000000FFh) or STRSAFE_FILL_ON_FAILURE))>
  endm
  STRSAFE_GET_FILL_PATTERN macro dwFlags
    exitm <((dwFlags and 000000FFh))>
  endm
  STRSAFE_E_INSUFFICIENT_BUFFER equ (8007007Ah)
  STRSAFE_E_INVALID_PARAMETER equ (80070057h)
  STRSAFE_E_END_OF_FILE equ (80070026h)
  STRSAFE_LPSTR typedef ptr SBYTE
  STRSAFE_LPCSTR typedef ptr SBYTE
  STRSAFE_LPWSTR typedef ptr wchar_t
  STRSAFE_LPCWSTR typedef ptr wchar_t
  STRSAFE_LPCUWSTR typedef ptr wchar_t
  STRSAFE_PCNZCH typedef ptr SBYTE
  STRSAFE_PCNZWCH typedef ptr wchar_t
  STRSAFE_PCUNZWCH typedef ptr wchar_t
  @ProtoOnce StringLengthWorkerA, <WIN_STD_CALL_CONV :STRSAFE_PCNZCH, :size_t, :ptr size_t>
  @ProtoOnce StringLengthWorkerW, <WIN_STD_CALL_CONV :STRSAFE_PCNZWCH, :size_t, :ptr size_t>
  ifdef ALIGNMENT_MACHINE
    @ProtoOnce UnalignedStringLengthWorkerW, <WIN_STD_CALL_CONV :STRSAFE_PCUNZWCH, :size_t, :ptr size_t>
  endif
  @ProtoOnce StringExValidateSrcA, <WIN_STD_CALL_CONV :ptr STRSAFE_PCNZCH, :ptr size_t, :size_t, :DWORD>
  @ProtoOnce StringExValidateSrcW, <WIN_STD_CALL_CONV :ptr STRSAFE_PCNZWCH, :ptr size_t, :size_t, :DWORD>
  @ProtoOnce StringValidateDestA, <WIN_STD_CALL_CONV :STRSAFE_PCNZCH, :size_t, :size_t>
  @ProtoOnce StringValidateDestAndLengthA, <WIN_STD_CALL_CONV :STRSAFE_LPCSTR, :size_t, :ptr size_t, :size_t>
  @ProtoOnce StringValidateDestW, <WIN_STD_CALL_CONV :STRSAFE_PCNZWCH, :size_t, :size_t>
  @ProtoOnce StringValidateDestAndLengthW, <WIN_STD_CALL_CONV :STRSAFE_LPCWSTR, :size_t, :ptr size_t, :size_t>
  @ProtoOnce StringExValidateDestA, <WIN_STD_CALL_CONV :STRSAFE_PCNZCH, :size_t, :size_t, :DWORD>
  @ProtoOnce StringExValidateDestAndLengthA, <WIN_STD_CALL_CONV :STRSAFE_LPCSTR, :size_t, :ptr size_t, :size_t, :DWORD>
  @ProtoOnce StringExValidateDestW, <WIN_STD_CALL_CONV :STRSAFE_PCNZWCH, :size_t, :size_t, :DWORD>
  @ProtoOnce StringExValidateDestAndLengthW, <WIN_STD_CALL_CONV :STRSAFE_LPCWSTR, :size_t, :ptr size_t, :size_t, :DWORD>
  @ProtoOnce StringCopyWorkerA, <WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :ptr size_t, :STRSAFE_PCNZCH, :size_t>
  @ProtoOnce StringCopyWorkerW, <WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :ptr size_t, :STRSAFE_PCNZWCH, :size_t>
  @ProtoOnce StringVPrintfWorkerA, <WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :ptr size_t, :STRSAFE_LPCSTR, :va_list>
  ifdef STRSAFE_LOCALE_FUNCTIONS
    @ProtoOnce StringVPrintf_lWorkerA, <WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :ptr size_t, :STRSAFE_LPCSTR, :_locale_t, :va_list>
  endif
  @ProtoOnce StringVPrintfWorkerW, <WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :ptr size_t, :STRSAFE_LPCWSTR, :va_list>
  ifdef STRSAFE_LOCALE_FUNCTIONS
    @ProtoOnce StringVPrintf_lWorkerW, <WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :ptr size_t, :STRSAFE_LPCWSTR, :_locale_t, :va_list>
  endif
  ifndef STRSAFE_LIB_IMPL
    @ProtoOnce StringGetsWorkerA, <WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :ptr size_t>
    @ProtoOnce StringGetsWorkerW, <WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :ptr size_t>
  endif
  @ProtoOnce StringExHandleFillBehindNullA, <WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :DWORD>
  @ProtoOnce StringExHandleFillBehindNullW, <WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :DWORD>
  @ProtoOnce StringExHandleOtherFlagsA, <WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :size_t, :ptr STRSAFE_LPSTR, :ptr size_t, :DWORD>
  @ProtoOnce StringExHandleOtherFlagsW, <WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :size_t, :ptr STRSAFE_LPWSTR, :ptr size_t, :DWORD>
  __WARNING_CYCLOMATIC_COMPLEXITY equ 28734
  __WARNING_USING_UNINIT_VAR equ 6001
  __WARNING_RETURN_UNINIT_VAR equ 6101
  __WARNING_DEREF_NULL_PTR equ 6011
  __WARNING_MISSING_ZERO_TERMINATION2 equ 6054
  __WARNING_INVALID_PARAM_VALUE_1 equ 6387
  __WARNING_INCORRECT_ANNOTATION equ 26007
  __WARNING_POTENTIAL_BUFFER_OVERFLOW_HIGH_PRIORITY equ 26015
  __WARNING_PRECONDITION_NULLTERMINATION_VIOLATION equ 26035
  __WARNING_POSTCONDITION_NULLTERMINATION_VIOLATION equ 26036
  __WARNING_HIGH_PRIORITY_OVERFLOW_POSTCONDITION equ 26045
  __WARNING_RANGE_POSTCONDITION_VIOLATION equ 26061
  __WARNING_POTENTIAL_RANGE_POSTCONDITION_VIOLATION equ 26071
  __WARNING_INVALID_PARAM_VALUE_3 equ 28183
  __WARNING_RETURNING_BAD_RESULT equ 28196
  __WARNING_BANNED_API_USAGE equ 28719
  __WARNING_POST_EXPECTED equ 28210
  ;[...]
  ifndef STRSAFE_LIB_IMPL
    ifndef STRSAFE_NO_CCH_FUNCTIONS
      ifdef UNICODE
        StringCchCopy equ <StringCchCopyW>
      else
        ifndef StringCchCopy
        StringCchCopy equ <StringCchCopyA>
        endif
      endif
      StringCchCopyA proto WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :STRSAFE_LPCSTR
      StringCchCopyW proto WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :STRSAFE_LPCWSTR
    endif
    ifndef STRSAFE_NO_CB_FUNCTIONS
      ifdef UNICODE
        StringCbCopy equ <StringCbCopyW>
      else
        ifndef StringCbCopy
        StringCbCopy equ <StringCbCopyA>
        endif
      endif
      StringCbCopyA proto WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :STRSAFE_LPCSTR
      StringCbCopyW proto WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :STRSAFE_LPCWSTR
    endif
    ifndef STRSAFE_NO_CCH_FUNCTIONS
      ifdef UNICODE
        StringCchCopyEx equ <StringCchCopyExW>
      else
        ifndef StringCchCopyEx
        StringCchCopyEx equ <StringCchCopyExA>
        endif
      endif
      StringCchCopyExA proto WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :STRSAFE_LPCSTR, :ptr STRSAFE_LPSTR, :ptr size_t, :DWORD
      StringCchCopyExW proto WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :STRSAFE_LPCWSTR, :ptr STRSAFE_LPWSTR, :ptr size_t, :DWORD
    endif
    ifndef STRSAFE_NO_CB_FUNCTIONS
      ifdef UNICODE
        StringCbCopyEx equ <StringCbCopyExW>
      else
        ifndef StringCbCopyEx
        StringCbCopyEx equ <StringCbCopyExA>
        endif
      endif
      StringCbCopyExA proto WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :STRSAFE_LPCSTR, :ptr STRSAFE_LPSTR, :ptr size_t, :DWORD
      StringCbCopyExW proto WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :STRSAFE_LPCWSTR, :ptr STRSAFE_LPWSTR, :ptr size_t, :DWORD
    endif
    ifndef STRSAFE_NO_CCH_FUNCTIONS
      ifdef UNICODE
        StringCchCopyN equ <StringCchCopyNW>
      else
        ifndef StringCchCopyN
        StringCchCopyN equ <StringCchCopyNA>
        endif
      endif
      StringCchCopyNA proto WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :STRSAFE_PCNZCH, :size_t
      StringCchCopyNW proto WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :STRSAFE_PCNZWCH, :size_t
    endif
    ifndef STRSAFE_NO_CB_FUNCTIONS
      ifdef UNICODE
        StringCbCopyN equ <StringCbCopyNW>
      else
        ifndef StringCbCopyN
        StringCbCopyN equ <StringCbCopyNA>
        endif
      endif
      StringCbCopyNA proto WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :STRSAFE_PCNZCH, :size_t
      StringCbCopyNW proto WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :STRSAFE_PCNZWCH, :size_t
    endif
    ifndef STRSAFE_NO_CCH_FUNCTIONS
      ifdef UNICODE
        StringCchCopyNEx equ <StringCchCopyNExW>
      else
        ifndef StringCchCopyNEx
        StringCchCopyNEx equ <StringCchCopyNExA>
        endif
      endif
      StringCchCopyNExA proto WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :STRSAFE_PCNZCH, :size_t, :ptr STRSAFE_LPSTR, :ptr size_t, :DWORD
      StringCchCopyNExW proto WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :STRSAFE_PCNZWCH, :size_t, :ptr STRSAFE_LPWSTR, :ptr size_t, :DWORD
    endif
    ifndef STRSAFE_NO_CB_FUNCTIONS
      ifdef UNICODE
        StringCbCopyNEx equ <StringCbCopyNExW>
      else
        ifndef StringCbCopyNEx
        StringCbCopyNEx equ <StringCbCopyNExA>
        endif
      endif
      StringCbCopyNExA proto WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :STRSAFE_PCNZCH, :size_t, :ptr STRSAFE_LPSTR, :ptr size_t, :DWORD
      StringCbCopyNExW proto WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :STRSAFE_PCNZWCH, :size_t, :ptr STRSAFE_LPWSTR, :ptr size_t, :DWORD
    endif
    ifndef STRSAFE_NO_CCH_FUNCTIONS
      ifdef UNICODE
        StringCchCat equ <StringCchCatW>
      else
        ifndef StringCchCat
        StringCchCat equ <StringCchCatA>
        endif
      endif
      StringCchCatA proto WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :STRSAFE_LPCSTR
      StringCchCatW proto WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :STRSAFE_LPCWSTR
    endif
    ifndef STRSAFE_NO_CB_FUNCTIONS
      ifdef UNICODE
        StringCbCat equ <StringCbCatW>
      else
        ifndef StringCbCat
        StringCbCat equ <StringCbCatA>
        endif
      endif
      StringCbCatA proto WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :STRSAFE_LPCSTR
      StringCbCatW proto WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :STRSAFE_LPCWSTR
    endif
    ifndef STRSAFE_NO_CCH_FUNCTIONS
      ifdef UNICODE
        StringCchCatEx equ <StringCchCatExW>
      else
        ifndef StringCchCatEx
        StringCchCatEx equ <StringCchCatExA>
        endif
      endif
      StringCchCatExA proto WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :STRSAFE_LPCSTR, :ptr STRSAFE_LPSTR, :ptr size_t, :DWORD
      StringCchCatExW proto WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :STRSAFE_LPCWSTR, :ptr STRSAFE_LPWSTR, :ptr size_t, :DWORD
    endif
    ifndef STRSAFE_NO_CB_FUNCTIONS
      ifdef UNICODE
        StringCbCatEx equ <StringCbCatExW>
      else
        ifndef StringCbCatEx
        StringCbCatEx equ <StringCbCatExA>
        endif
      endif
      StringCbCatExA proto WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :STRSAFE_LPCSTR, :ptr STRSAFE_LPSTR, :ptr size_t, :DWORD
      StringCbCatExW proto WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :STRSAFE_LPCWSTR, :ptr STRSAFE_LPWSTR, :ptr size_t, :DWORD
    endif
    ifndef STRSAFE_NO_CCH_FUNCTIONS
      ifdef UNICODE
        StringCchCatN equ <StringCchCatNW>
      else
        ifndef StringCchCatN
        StringCchCatN equ <StringCchCatNA>
        endif
      endif
      StringCchCatNA proto WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :STRSAFE_PCNZCH, :size_t
      StringCchCatNW proto WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :STRSAFE_PCNZWCH, :size_t
    endif
    ifndef STRSAFE_NO_CB_FUNCTIONS
      ifdef UNICODE
        StringCbCatN equ <StringCbCatNW>
      else
        ifndef StringCbCatN
        StringCbCatN equ <StringCbCatNA>
        endif
      endif
      StringCbCatNA proto WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :STRSAFE_PCNZCH, :size_t
      StringCbCatNW proto WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :STRSAFE_PCNZWCH, :size_t
    endif
    ifndef STRSAFE_NO_CCH_FUNCTIONS
      ifdef UNICODE
        StringCchCatNEx equ <StringCchCatNExW>
      else
        ifndef StringCchCatNEx
        StringCchCatNEx equ <StringCchCatNExA>
        endif
      endif
      StringCchCatNExA proto WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :STRSAFE_PCNZCH, :size_t, :ptr STRSAFE_LPSTR, :ptr size_t, :DWORD
      StringCchCatNExW proto WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :STRSAFE_PCNZWCH, :size_t, :ptr STRSAFE_LPWSTR, :ptr size_t, :DWORD
    endif
    ifndef STRSAFE_NO_CB_FUNCTIONS
      ifdef UNICODE
        StringCbCatNEx equ <StringCbCatNExW>
      else
        ifndef StringCbCatNEx
        StringCbCatNEx equ <StringCbCatNExA>
        endif
      endif
      StringCbCatNExA proto WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :STRSAFE_PCNZCH, :size_t, :ptr STRSAFE_LPSTR, :ptr size_t, :DWORD
      StringCbCatNExW proto WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :STRSAFE_PCNZWCH, :size_t, :ptr STRSAFE_LPWSTR, :ptr size_t, :DWORD
    endif
    ifndef STRSAFE_NO_CCH_FUNCTIONS
      ifdef UNICODE
        StringCchVPrintf equ <StringCchVPrintfW>
      else
        ifndef StringCchVPrintf
        StringCchVPrintf equ <StringCchVPrintfA>
        endif
      endif
      StringCchVPrintfA proto WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :STRSAFE_LPCSTR, :va_list
      StringCchVPrintfW proto WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :STRSAFE_LPCWSTR, :va_list
    endif
    if Defined(STRSAFE_LOCALE_FUNCTIONS) and  not Defined(STRSAFE_NO_CCH_FUNCTIONS)
      ifdef UNICODE
        StringCchVPrintf_l equ <StringCchVPrintf_lW>
      else
        ifndef StringCchVPrintf_l
        StringCchVPrintf_l equ <StringCchVPrintf_lA>
        endif
      endif
      StringCchVPrintf_lA proto WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :STRSAFE_LPCSTR, :_locale_t, :va_list
      StringCchVPrintf_lW proto WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :STRSAFE_LPCWSTR, :_locale_t, :va_list
    endif
    ifndef STRSAFE_NO_CB_FUNCTIONS
      ifdef UNICODE
        StringCbVPrintf equ <StringCbVPrintfW>
      else
        ifndef StringCbVPrintf
        StringCbVPrintf equ <StringCbVPrintfA>
        endif
      endif
      StringCbVPrintfA proto WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :STRSAFE_LPCSTR, :va_list
      StringCbVPrintfW proto WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :STRSAFE_LPCWSTR, :va_list
    endif
    if Defined(STRSAFE_LOCALE_FUNCTIONS) and  not Defined(STRSAFE_NO_CB_FUNCTIONS)
      ifdef UNICODE
        StringCbVPrintf_l equ <StringCbVPrintf_lW>
      else
        ifndef StringCbVPrintf_l
        StringCbVPrintf_l equ <StringCbVPrintf_lA>
        endif
      endif
      StringCbVPrintf_lA proto WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :STRSAFE_LPCSTR, :_locale_t, :va_list
      StringCbVPrintf_lW proto WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :STRSAFE_LPCWSTR, :_locale_t, :va_list
    endif
    ifndef STRSAFE_NO_CCH_FUNCTIONS
      ifdef UNICODE
        StringCchPrintf equ <StringCchPrintfW>
      else
        ifndef StringCchPrintf
        StringCchPrintf equ <StringCchPrintfA>
        endif
      endif
      StringCchPrintfA proto WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :STRSAFE_LPCSTR, :vararg
      StringCchPrintfW proto WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :STRSAFE_LPCWSTR, :vararg
    endif
    if Defined(STRSAFE_LOCALE_FUNCTIONS) and  not Defined(STRSAFE_NO_CCH_FUNCTIONS)
      ifdef UNICODE
        StringCchPrintf_l equ <StringCchPrintf_lW>
      else
        ifndef StringCchPrintf_l
        StringCchPrintf_l equ <StringCchPrintf_lA>
        endif
      endif
      StringCchPrintf_lA proto WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :STRSAFE_LPCSTR, :_locale_t, :vararg
      StringCchPrintf_lW proto WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :STRSAFE_LPCWSTR, :_locale_t, :vararg
    endif
    ifndef STRSAFE_NO_CB_FUNCTIONS
      ifdef UNICODE
        StringCbPrintf equ <StringCbPrintfW>
      else
        ifndef StringCbPrintf
        StringCbPrintf equ <StringCbPrintfA>
        endif
      endif
      StringCbPrintfA proto WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :STRSAFE_LPCSTR, :vararg
      StringCbPrintfW proto WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :STRSAFE_LPCWSTR, :vararg
    endif
    if Defined(STRSAFE_LOCALE_FUNCTIONS) and  not Defined(STRSAFE_NO_CB_FUNCTIONS)
      ifdef UNICODE
        StringCbPrintf_l equ <StringCbPrintf_lW>
      else
        ifndef StringCbPrintf_l
        StringCbPrintf_l equ <StringCbPrintf_lA>
        endif
      endif
      StringCbPrintf_lA proto WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :STRSAFE_LPCSTR, :_locale_t, :vararg
      StringCbPrintf_lW proto WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :STRSAFE_LPCWSTR, :_locale_t, :vararg
    endif
    ifndef STRSAFE_NO_CCH_FUNCTIONS
      ifdef UNICODE
        StringCchPrintfEx equ <StringCchPrintfExW>
      else
        ifndef StringCchPrintfEx
        StringCchPrintfEx equ <StringCchPrintfExA>
        endif
      endif
      StringCchPrintfExA proto WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :ptr STRSAFE_LPSTR, :ptr size_t, :DWORD, :STRSAFE_LPCSTR, :vararg
      StringCchPrintfExW proto WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :ptr STRSAFE_LPWSTR, :ptr size_t, :DWORD, :STRSAFE_LPCWSTR, :vararg
    endif
    if Defined(STRSAFE_LOCALE_FUNCTIONS) and  not Defined(STRSAFE_NO_CCH_FUNCTIONS)
      ifdef UNICODE
        StringCchPrintf_lEx equ <StringCchPrintf_lExW>
      else
        ifndef StringCchPrintf_lEx
        StringCchPrintf_lEx equ <StringCchPrintf_lExA>
        endif
      endif
      StringCchPrintf_lExA proto WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :ptr STRSAFE_LPSTR, :ptr size_t, :DWORD, :STRSAFE_LPCSTR, :_locale_t, :vararg
      StringCchPrintf_lExW proto WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :ptr STRSAFE_LPWSTR, :ptr size_t, :DWORD, :STRSAFE_LPCWSTR, :_locale_t, :vararg
    endif
    ifndef STRSAFE_NO_CB_FUNCTIONS
      ifdef UNICODE
        StringCbPrintfEx equ <StringCbPrintfExW>
      else
        ifndef StringCbPrintfEx
        StringCbPrintfEx equ <StringCbPrintfExA>
        endif
      endif
      StringCbPrintfExA proto WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :ptr STRSAFE_LPSTR, :ptr size_t, :DWORD, :STRSAFE_LPCSTR, :vararg
      StringCbPrintfExW proto WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :ptr STRSAFE_LPWSTR, :ptr size_t, :DWORD, :STRSAFE_LPCWSTR, :vararg
    endif
    if Defined(STRSAFE_LOCALE_FUNCTIONS) and  not Defined(STRSAFE_NO_CB_FUNCTIONS)
      ifdef UNICODE
        StringCbPrintf_lEx equ <StringCbPrintf_lExW>
      else
        ifndef StringCbPrintf_lEx
        StringCbPrintf_lEx equ <StringCbPrintf_lExA>
        endif
      endif
      StringCbPrintf_lExA proto WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :ptr STRSAFE_LPSTR, :ptr size_t, :DWORD, :STRSAFE_LPCSTR, :_locale_t, :vararg
      StringCbPrintf_lExW proto WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :ptr STRSAFE_LPWSTR, :ptr size_t, :DWORD, :STRSAFE_LPCWSTR, :_locale_t, :vararg
    endif
    ifndef STRSAFE_NO_CCH_FUNCTIONS
      ifdef UNICODE
        StringCchVPrintfEx equ <StringCchVPrintfExW>
      else
        ifndef StringCchVPrintfEx
        StringCchVPrintfEx equ <StringCchVPrintfExA>
        endif
      endif
      StringCchVPrintfExA proto WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :ptr STRSAFE_LPSTR, :ptr size_t, :DWORD, :STRSAFE_LPCSTR, :va_list
      StringCchVPrintfExW proto WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :ptr STRSAFE_LPWSTR, :ptr size_t, :DWORD, :STRSAFE_LPCWSTR, :va_list
    endif
    if Defined(STRSAFE_LOCALE_FUNCTIONS) and  not Defined(STRSAFE_NO_CCH_FUNCTIONS)
      ifdef UNICODE
        StringCchVPrintf_lEx equ <StringCchVPrintf_lExW>
      else
        ifndef StringCchVPrintf_lEx
        StringCchVPrintf_lEx equ <StringCchVPrintf_lExA>
        endif
      endif
      StringCchVPrintf_lExA proto WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :ptr STRSAFE_LPSTR, :ptr size_t, :DWORD, :STRSAFE_LPCSTR, :_locale_t, :va_list
      StringCchVPrintf_lExW proto WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :ptr STRSAFE_LPWSTR, :ptr size_t, :DWORD, :STRSAFE_LPCWSTR, :_locale_t, :va_list
    endif
    ifndef STRSAFE_NO_CB_FUNCTIONS
      ifdef UNICODE
        StringCbVPrintfEx equ <StringCbVPrintfExW>
      else
        ifndef StringCbVPrintfEx
        StringCbVPrintfEx equ <StringCbVPrintfExA>
        endif
      endif
      StringCbVPrintfExA proto WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :ptr STRSAFE_LPSTR, :ptr size_t, :DWORD, :STRSAFE_LPCSTR, :va_list
      StringCbVPrintfExW proto WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :ptr STRSAFE_LPWSTR, :ptr size_t, :DWORD, :STRSAFE_LPCWSTR, :va_list
    endif
    if Defined(STRSAFE_LOCALE_FUNCTIONS) and  not Defined(STRSAFE_NO_CB_FUNCTIONS)
      ifdef UNICODE
        StringCbVPrintf_lEx equ <StringCbVPrintf_lExW>
      else
        ifndef StringCbVPrintf_lEx
        StringCbVPrintf_lEx equ <StringCbVPrintf_lExA>
        endif
      endif
      StringCbVPrintf_lExA proto WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :ptr STRSAFE_LPSTR, :ptr size_t, :DWORD, :STRSAFE_LPCSTR, :_locale_t, :va_list
      StringCbVPrintf_lExW proto WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :ptr STRSAFE_LPWSTR, :ptr size_t, :DWORD, :STRSAFE_LPCWSTR, :_locale_t, :va_list
    endif
    ifndef STRSAFE_LIB_IMPL
      ifndef STRSAFE_NO_CCH_FUNCTIONS
        ifdef UNICODE
          StringCchGets equ <StringCchGetsW>
        else
          ifndef StringCchGets
          StringCchGets equ <StringCchGetsA>
          endif
        endif
        StringCchGetsA proto WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t
        StringCchGetsW proto WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t
      endif
      ifndef STRSAFE_NO_CB_FUNCTIONS
        ifdef UNICODE
          StringCbGets equ <StringCbGetsW>
        else
          ifndef StringCbGets
          StringCbGets equ <StringCbGetsA>
          endif
        endif
        StringCbGetsA proto WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t
        StringCbGetsW proto WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t
      endif
      ifndef STRSAFE_NO_CCH_FUNCTIONS
        ifdef UNICODE
          StringCchGetsEx equ <StringCchGetsExW>
        else
          ifndef StringCchGetsEx
          StringCchGetsEx equ <StringCchGetsExA>
          endif
        endif
        StringCchGetsExA proto WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :ptr STRSAFE_LPSTR, :ptr size_t, :DWORD
        StringCchGetsExW proto WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :ptr STRSAFE_LPWSTR, :ptr size_t, :DWORD
      endif
      ifndef STRSAFE_NO_CB_FUNCTIONS
        ifdef UNICODE
          StringCbGetsEx equ <StringCbGetsExW>
        else
          ifndef StringCbGetsEx
          StringCbGetsEx equ <StringCbGetsExA>
          endif
        endif
        StringCbGetsExA proto WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :ptr STRSAFE_LPSTR, :ptr size_t, :DWORD
        StringCbGetsExW proto WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :ptr STRSAFE_LPWSTR, :ptr size_t, :DWORD
      endif
    endif
    ifndef STRSAFE_NO_CCH_FUNCTIONS
      ifdef UNICODE
        StringCchLength equ <StringCchLengthW>
      else
        ifndef StringCchLength
        StringCchLength equ <StringCchLengthA>
        endif
      endif
      StringCchLengthA proto WIN_STD_CALL_CONV :STRSAFE_PCNZCH, :size_t, :ptr size_t
      StringCchLengthW proto WIN_STD_CALL_CONV :STRSAFE_PCNZWCH, :size_t, :ptr size_t
    endif
    ifndef STRSAFE_NO_CB_FUNCTIONS
      ifdef UNICODE
        StringCbLength equ <StringCbLengthW>
      else
        ifndef StringCbLength
        StringCbLength equ <StringCbLengthA>
        endif
      endif
      StringCbLengthA proto WIN_STD_CALL_CONV :STRSAFE_PCNZCH, :size_t, :ptr size_t
      StringCbLengthW proto WIN_STD_CALL_CONV :STRSAFE_PCNZWCH, :size_t, :ptr size_t
    endif
    ifndef STRSAFE_NO_CCH_FUNCTIONS
      ifdef UNICODE
        UnalignedStringCchLength equ <UnalignedStringCchLengthW>
      else
        ifndef UnalignedStringCchLength
        UnalignedStringCchLength equ <StringCchLengthA>
        endif
      endif
      ifdef ALIGNMENT_MACHINE
        UnalignedStringCchLengthW proto WIN_STD_CALL_CONV :STRSAFE_PCUNZWCH, :size_t, :ptr size_t
      else
        ifndef UnalignedStringCchLengthW
        UnalignedStringCchLengthW equ <StringCchLengthW>
        endif
      endif
    endif
    ifndef STRSAFE_NO_CB_FUNCTIONS
      ifdef UNICODE
        UnalignedStringCbLength equ <UnalignedStringCbLengthW>
      else
        ifndef UnalignedStringCbLength
        UnalignedStringCbLength equ <StringCbLengthA>
        endif
      endif
      ifdef ALIGNMENT_MACHINE
        UnalignedStringCbLengthW proto WIN_STD_CALL_CONV :STRSAFE_PCUNZWCH, :size_t, :ptr size_t
      else
        ifndef UnalignedStringCbLengthW
        UnalignedStringCbLengthW equ <StringCbLengthW>
        endif
      endif
    endif
  endif
  if Defined(STRSAFE_LIB_IMPL) or  not Defined(STRSAFE_LIB)
    @ProtoOnce StringLengthWorkerA, <WIN_STD_CALL_CONV :STRSAFE_PCNZCH, :size_t, :ptr size_t>
    @ProtoOnce StringLengthWorkerW, <WIN_STD_CALL_CONV :STRSAFE_PCNZWCH, :size_t, :ptr size_t>
    ifdef ALIGNMENT_MACHINE
      @ProtoOnce UnalignedStringLengthWorkerW, <WIN_STD_CALL_CONV :STRSAFE_PCUNZWCH, :size_t, :ptr size_t>
    endif
    @ProtoOnce StringExValidateSrcA, <WIN_STD_CALL_CONV :ptr STRSAFE_PCNZCH, :ptr size_t, :size_t, :DWORD>
    @ProtoOnce StringExValidateSrcW, <WIN_STD_CALL_CONV :ptr STRSAFE_PCNZWCH, :ptr size_t, :size_t, :DWORD>
    @ProtoOnce StringValidateDestA, <WIN_STD_CALL_CONV :STRSAFE_PCNZCH, :size_t, :size_t>
    @ProtoOnce StringValidateDestAndLengthA, <WIN_STD_CALL_CONV :STRSAFE_LPCSTR, :size_t, :ptr size_t, :size_t>
    @ProtoOnce StringValidateDestW, <WIN_STD_CALL_CONV :STRSAFE_PCNZWCH, :size_t, :size_t>
    @ProtoOnce StringValidateDestAndLengthW, <WIN_STD_CALL_CONV :STRSAFE_LPCWSTR, :size_t, :ptr size_t, :size_t>
    @ProtoOnce StringExValidateDestA, <WIN_STD_CALL_CONV :STRSAFE_PCNZCH, :size_t, :size_t, :DWORD>
    @ProtoOnce StringExValidateDestAndLengthA, <WIN_STD_CALL_CONV :STRSAFE_LPCSTR, :size_t, :ptr size_t, :size_t, :DWORD>
    @ProtoOnce StringExValidateDestW, <WIN_STD_CALL_CONV :STRSAFE_PCNZWCH, :size_t, :size_t, :DWORD>
    @ProtoOnce StringExValidateDestAndLengthW, <WIN_STD_CALL_CONV :STRSAFE_LPCWSTR, :size_t, :ptr size_t, :size_t, :DWORD>
    @ProtoOnce StringCopyWorkerA, <WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :ptr size_t, :STRSAFE_PCNZCH, :size_t>
    @ProtoOnce StringCopyWorkerW, <WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :ptr size_t, :STRSAFE_PCNZWCH, :size_t>
    @ProtoOnce StringVPrintfWorkerA, <WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :ptr size_t, :STRSAFE_LPCSTR, :va_list>
    if (STRSAFE_USE_SECURE_CRT eq 1) and  not Defined(STRSAFE_LIB_IMPL)
    else
    endif
    ifdef STRSAFE_LOCALE_FUNCTIONS
      @ProtoOnce StringVPrintf_lWorkerA, <WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :ptr size_t, :STRSAFE_LPCSTR, :_locale_t, :va_list>
      if (STRSAFE_USE_SECURE_CRT eq 1) and  not Defined(STRSAFE_LIB_IMPL)
      else
      endif
    endif
    @ProtoOnce StringVPrintfWorkerW, <WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :ptr size_t, :STRSAFE_LPCWSTR, :va_list>
    if (STRSAFE_USE_SECURE_CRT eq 1) and  not Defined(STRSAFE_LIB_IMPL)
    else
    endif
    ifdef STRSAFE_LOCALE_FUNCTIONS
      @ProtoOnce StringVPrintf_lWorkerW, <WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :ptr size_t, :STRSAFE_LPCWSTR, :_locale_t, :va_list>
      if (STRSAFE_USE_SECURE_CRT eq 1) and  not Defined(STRSAFE_LIB_IMPL)
      else
      endif
    endif
  endif
  ifndef STRSAFE_LIB_IMPL
    @ProtoOnce StringGetsWorkerA, <WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :ptr size_t>
    @ProtoOnce StringGetsWorkerW, <WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :ptr size_t>
  endif
  if Defined(STRSAFE_LIB_IMPL) or  not Defined(STRSAFE_LIB)
    @ProtoOnce StringExHandleFillBehindNullA, <WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :DWORD>
    @ProtoOnce StringExHandleFillBehindNullW, <WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :DWORD>
    @ProtoOnce StringExHandleOtherFlagsA, <WIN_STD_CALL_CONV :STRSAFE_LPSTR, :size_t, :size_t, :ptr STRSAFE_LPSTR, :ptr size_t, :DWORD>
    @ProtoOnce StringExHandleOtherFlagsW, <WIN_STD_CALL_CONV :STRSAFE_LPWSTR, :size_t, :size_t, :ptr STRSAFE_LPWSTR, :ptr size_t, :DWORD>
  endif
  ifdef DEPRECATE_SUPPORTED
  else
    ifndef StringLengthWorkerA
    StringLengthWorkerA equ <StringLengthWorkerA_instead_use_StringCchLengthA_or_StringCbLengthA>
    endif
    ifndef StringLengthWorkerW
    StringLengthWorkerW equ <StringLengthWorkerW_instead_use_StringCchLengthW_or_StringCbLengthW>
    endif
    ifndef UnalignedStringLengthWorkerW
    UnalignedStringLengthWorkerW equ <UnalignedStringLengthWorkerW_instead_use_UnalignedStringCchLengthW>
    endif
    ifndef StringExValidateSrcA
    StringExValidateSrcA equ <StringExValidateSrcA_do_not_call_this_function>
    endif
    ifndef StringExValidateSrcW
    StringExValidateSrcW equ <StringExValidateSrcW_do_not_call_this_function>
    endif
    ifndef StringValidateDestA
    StringValidateDestA equ <StringValidateDestA_do_not_call_this_function>
    endif
    ifndef StringValidateDestAndLengthA
    StringValidateDestAndLengthA equ <StringValidateDestAndLengthA_do_not_call_this_function>
    endif
    ifndef StringValidateDestW
    StringValidateDestW equ <StringValidateDestW_do_not_call_this_function>
    endif
    ifndef StringValidateDestAndLengthW
    StringValidateDestAndLengthW equ <StringValidateDestAndLengthW_do_not_call_this_function>
    endif
    ifndef StringExValidateDestA
    StringExValidateDestA equ <StringExValidateDestA_do_not_call_this_function>
    endif
    ifndef StringExValidateDestAndLengthA
    StringExValidateDestAndLengthA equ <StringExValidateDestAndLengthA_do_not_call_this_function>
    endif
    ifndef StringExValidateDestW
    StringExValidateDestW equ <StringExValidateDestW_do_not_call_this_function>
    endif
    ifndef StringExValidateDestAndLengthW
    StringExValidateDestAndLengthW equ <StringExValidateDestAndLengthW_do_not_call_this_function>
    endif
    ifndef StringCopyWorkerA
    StringCopyWorkerA equ <StringCopyWorkerA_instead_use_StringCchCopyA_or_StringCbCopyA>
    endif
    ifndef StringCopyWorkerW
    StringCopyWorkerW equ <StringCopyWorkerW_instead_use_StringCchCopyW_or_StringCbCopyW>
    endif
    ifndef StringVPrintfWorkerA
    StringVPrintfWorkerA equ <StringVPrintfWorkerA_instead_use_StringCchVPrintfA_or_StringCbVPrintfA>
    endif
    ifndef StringVPrintfWorkerW
    StringVPrintfWorkerW equ <StringVPrintfWorkerW_instead_use_StringCchVPrintfW_or_StringCbVPrintfW>
    endif
    ifndef StringGetsWorkerA
    StringGetsWorkerA equ <StringGetsWorkerA_instead_use_StringCchGetsA_or_StringCbGetsA>
    endif
    ifndef StringGetsWorkerW
    StringGetsWorkerW equ <StringGetsWorkerW_instead_use_StringCchGetsW_or_StringCbGetsW>
    endif
    ifndef StringExHandleFillBehindNullA
    StringExHandleFillBehindNullA equ <StringExHandleFillBehindNullA_do_not_call_this_function>
    endif
    ifndef StringExHandleFillBehindNullW
    StringExHandleFillBehindNullW equ <StringExHandleFillBehindNullW_do_not_call_this_function>
    endif
    ifndef StringExHandleOtherFlagsA
    StringExHandleOtherFlagsA equ <StringExHandleOtherFlagsA_do_not_call_this_function>
    endif
    ifndef StringExHandleOtherFlagsW
    StringExHandleOtherFlagsW equ <StringExHandleOtherFlagsW_do_not_call_this_function>
    endif
  endif
endif
