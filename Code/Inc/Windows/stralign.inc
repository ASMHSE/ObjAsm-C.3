;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 16:42:51
;(C) G. Friedrich April 2024
;Source file: z:\tmp\run\old\ce\header\10.0.22000.0\shared\stralign.h
;             Created on (UTC) 21/06/2021 18:00:20
;             Last modified on (UTC) 21/06/2021 18:00:20

include winapifamily.inc
if  not Defined(__STRALIGN_H_) and  not Defined(MIDL_PASS)
  __STRALIGN_H_ equ <>
  ifndef _STRALIGN_USE_SECURE_CRT
    if Defined(__GOT_SECURE_LIB__) and DefinedValue(__GOT_SECURE_LIB__) ge 200402
      _STRALIGN_USE_SECURE_CRT equ 1
    else
      ifndef _STRALIGN_USE_SECURE_CRT
      _STRALIGN_USE_SECURE_CRT equ 0
      endif
    endif
  endif
  if  not Defined(_WINDOWS_INSECURE_DEPRECATE)
    if Defined(_WINDOWS_SECURE_NO_DEPRECATE) or  0 eq _STRALIGN_USE_SECURE_CRT
      _WINDOWS_INSECURE_DEPRECATE equ <>
    else
      ifndef _WINDOWS_INSECURE_DEPRECATE
      _WINDOWS_INSECURE_DEPRECATE equ <__declspec(deprecated)>
      endif
    endif
  endif
  ;[...]
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    if Defined(_AMD64_) or Defined(_ARM_) or Defined(_ARM64_)
    endif
    if Defined(_X86_)
      WSTR_ALIGNED macro s
        exitm <TRUE>
      endm
      ua_CharUpperW equ <CharUpperW>
      ua_lstrcmpiW equ <lstrcmpiW>
      ua_lstrcmpW equ <lstrcmpW>
      ua_lstrlenW equ <lstrlenW>
      ua_wcschr equ <wcschr>
      ua_wcsicmp equ <wcsicmp>
      ua_wcslen equ <wcslen>
      ua_wcsrchr equ <wcsrchr>
      if _STRALIGN_USE_SECURE_CRT
        ua_wcscpy_s equ <wcscpy_s>
      endif
      @ProtoOnce ua_wcscpy, <WIN_STD_CALL_CONV :PUWSTR, :PCUWSTR>
      ;[...]
    else
      if Defined(_AMD64_) or Defined(_ARM_) or Defined(_ARM64_)
        WSTR_ALIGNED macro s
          exitm <TRUE>
        endm
      else
        WSTR_ALIGNED macro s
          exitm <(((s) and (sizeof(WCHAR) - 1)) eq 0)>
        endm
      endif
      uaw_CharUpperW proto WIN_STD_CALL_CONV :LPUWSTR
      uaw_lstrcmpW proto WIN_STD_CALL_CONV :PCUWSTR, :PCUWSTR
      uaw_lstrcmpiW proto WIN_STD_CALL_CONV :PCUWSTR, :PCUWSTR
      uaw_lstrlenW proto WIN_STD_CALL_CONV :LPCUWSTR
      uaw_wcschr proto c :PCUWSTR, :WCHAR
      uaw_wcscpy proto c :PUWSTR, :PCUWSTR
      uaw_wcsicmp proto c :PCUWSTR, :PCUWSTR
      uaw_wcslen proto c :PCUWSTR
      uaw_wcsrchr proto c :PCUWSTR, :WCHAR
      if Defined(CharUpper)
        ua_CharUpperW proto WIN_STD_CALL_CONV :LPUWSTR
      endif
      if Defined(lstrcmp)
        ua_lstrcmpW proto WIN_STD_CALL_CONV :LPCUWSTR, :LPCUWSTR
      endif
      if Defined(lstrcmpi)
        ua_lstrcmpiW proto WIN_STD_CALL_CONV :LPCUWSTR, :LPCUWSTR
      endif
      if Defined(lstrlen)
        ua_lstrlenW proto WIN_STD_CALL_CONV :LPCUWSTR
      endif
      if Defined(_INC_STRING) or Defined(_INC_WCHAR)
        if Defined(_WConst_return)
          PUWSTR_C typedef ptr _WConst_return
        else
          PUWSTR_C typedef ptr WCHAR
        endif
        ua_wcschr proto WIN_STD_CALL_CONV :PCUWSTR, :WCHAR
        ua_wcsrchr proto WIN_STD_CALL_CONV :PCUWSTR, :WCHAR
        ;[...]
        @ProtoOnce ua_wcscpy, <WIN_STD_CALL_CONV :PUWSTR, :PCUWSTR>
        if _STRALIGN_USE_SECURE_CRT
          ua_wcscpy_s proto WIN_STD_CALL_CONV :PUWSTR, :size_t, :PCUWSTR
        endif
        ua_wcslen proto WIN_STD_CALL_CONV :PCUWSTR
      endif
      ua_wcsicmp proto WIN_STD_CALL_CONV :PCUWSTR, :PCUWSTR
    endif
    if  not Defined(__UA_WCSLEN)
      __UA_WCSLEN equ <ua_wcslen>
    endif
    __UA_WSTRSIZE macro s
      exitm <((__UA_WCSLEN (s) + 1) * sizeof(WCHAR))>
    endm
    __UA_STACKCOPY macro p, s
      exitm <memcpy_s (_alloca (s), s, p, s)>
    endm
    if Defined(_AMD64_) or Defined(_ARM_) or Defined(_ARM64_) or Defined(_X86_)
      WSTR_ALIGNED_STACK_COPY macro d, s
        .err <WSTR_ALIGNED_STACK_COPY: C code, not translated>
        exitm <0>
      endm
    else
      WSTR_ALIGNED_STACK_COPY macro d, s
        .err <WSTR_ALIGNED_STACK_COPY: C code, not translated>
        exitm <0>
      endm
    endif
    ASTR_ALIGNED_STACK_COPY macro d, s
      .err <ASTR_ALIGNED_STACK_COPY: C code, not translated>
      exitm <0>
    endm
    if  not Defined(_AMD64_) and  not Defined(_ARM_) and  not Defined(_ARM64_) and  not Defined(_X86_)
      __UA_STRUC_ALIGNED macro t, s
        exitm <(((s) and (TYPE_ALIGNMENT(t) - 1)) eq 0)>
      endm
      STRUC_ALIGNED_STACK_COPY macro t, s
        .err <STRUC_ALIGNED_STACK_COPY: C code, not translated>
        exitm <0>
      endm
    else
      STRUC_ALIGNED_STACK_COPY macro t, s
        .err <STRUC_ALIGNED_STACK_COPY: C code, not translated>
        exitm <0>
      endm
    endif
    if Defined(UNICODE)
      TSTR_ALIGNED_STACK_COPY macro d, s
        exitm <WSTR_ALIGNED_STACK_COPY(d, s)>
      endm
      TSTR_ALIGNED macro x
        exitm <WSTR_ALIGNED(x)>
      endm
      ua_CharUpper equ <ua_CharUpperW>
      ua_lstrcmp equ <ua_lstrcmpW>
      ua_lstrcmpi equ <ua_lstrcmpiW>
      ua_lstrlen equ <ua_lstrlenW>
      ua_tcscpy equ <ua_wcscpy>
      if _STRALIGN_USE_SECURE_CRT
        ua_tcscpy_s equ <ua_wcscpy_s>
      endif
    else
      TSTR_ALIGNED_STACK_COPY macro d, s
        exitm <ASTR_ALIGNED_STACK_COPY(d, s)>
      endm
      TSTR_ALIGNED macro x
        exitm <TRUE>
      endm
      ifndef ua_CharUpper
      ua_CharUpper equ <CharUpperA>
      endif
      ifndef ua_lstrcmp
      ua_lstrcmp equ <lstrcmpA>
      endif
      ifndef ua_lstrcmpi
      ua_lstrcmpi equ <lstrcmpiA>
      endif
      ifndef ua_lstrlen
      ua_lstrlen equ <lstrlenA>
      endif
      ifndef ua_tcscpy
      ua_tcscpy equ <strcpy>
      endif
      if _STRALIGN_USE_SECURE_CRT
        ifndef ua_tcscpy_s
        ua_tcscpy_s equ <strcpy_s>
        endif
      endif
    endif
    if Defined(_AMD64_) or Defined(_ARM_) or Defined(_ARM64_)
    endif
  endif
  ;[...]
endif
