;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\shared\apisetcconv.h
;             Created on (UTC) 27/11/2026 12:29:05
;             Last modified on (UTC) 01/09/2021 16:14:10

ifndef _APISETCCONV_
  _APISETCCONV_ equ <>
  if  not Defined(WINADVAPI)
    if  not Defined(_ADVAPI32_)
      WINADVAPI equ <DECLSPEC_IMPORT>
    else
      ifndef WINADVAPI
      WINADVAPI equ <>
      endif
    endif
  endif
  if  not Defined(WINBASEAPI)
    if  not Defined(_KERNEL32_)
      WINBASEAPI equ <DECLSPEC_IMPORT>
    else
      ifndef WINBASEAPI
      WINBASEAPI equ <>
      endif
    endif
  endif
  if  not Defined(ZAWPROXYAPI)
    if  not Defined(_ZAWPROXY_)
      ZAWPROXYAPI equ <DECLSPEC_IMPORT>
    else
      ifndef ZAWPROXYAPI
      ZAWPROXYAPI equ <>
      endif
    endif
  endif
  if  not Defined(WINUSERAPI)
    if  not Defined(_USER32_)
      WINUSERAPI equ <DECLSPEC_IMPORT>
      WINABLEAPI equ <DECLSPEC_IMPORT>
    else
      ifndef WINUSERAPI
      WINUSERAPI equ <>
      endif
      ifndef WINABLEAPI
      WINABLEAPI equ <>
      endif
    endif
  endif
  if  not Defined(WINABLEAPI)
    if  not Defined(_USER32_)
      ifndef WINABLEAPI
      WINABLEAPI equ <DECLSPEC_IMPORT>
      endif
    else
      ifndef WINABLEAPI
      WINABLEAPI equ <>
      endif
    endif
  endif
  if  not Defined(WINCFGMGR32API)
    if  not Defined(_SETUPAPI_)
      WINCFGMGR32API equ <DECLSPEC_IMPORT>
    else
      ifndef WINCFGMGR32API
      WINCFGMGR32API equ <>
      endif
    endif
  endif
  if  not Defined(WINDEVQUERYAPI)
    if  not Defined(_CFGMGR32_)
      WINDEVQUERYAPI equ <DECLSPEC_IMPORT>
    else
      ifndef WINDEVQUERYAPI
      WINDEVQUERYAPI equ <>
      endif
    endif
  endif
  if  not Defined(WINSWDEVICEAPI)
    if  not Defined(_CFGMGR32_)
      WINSWDEVICEAPI equ <DECLSPEC_IMPORT>
    else
      ifndef WINSWDEVICEAPI
      WINSWDEVICEAPI equ <>
      endif
    endif
  endif
  if  not Defined(CMAPI)
    if  not Defined(_CFGMGR32_)
      CMAPI equ <DECLSPEC_IMPORT>
    else
      ifndef CMAPI
      CMAPI equ <>
      endif
    endif
  endif
  if  not Defined(WINPATHCCHAPI)
    if  not Defined(STATIC_PATHCCH)
      WINPATHCCHAPI equ <WINBASEAPI>
    else
      ifndef WINPATHCCHAPI
      WINPATHCCHAPI equ <>
      endif
    endif
  endif
  if  not Defined(WINSTORAGEAPI)
    if  not Defined(_WINSTORAGEAPI_)
      WINSTORAGEAPI equ <DECLSPEC_IMPORT>
    else
      ifndef WINSTORAGEAPI
      WINSTORAGEAPI equ <>
      endif
    endif
  endif
endif
