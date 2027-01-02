;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\um\isguids.h
;             Created on (UTC) 27/11/2026 12:29:21
;             Last modified on (UTC) 21/06/2021 16:00:18

ifndef _ISGUIDS_H_
  _ISGUIDS_H_ equ <>
  include winapifamily.inc
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    DEFINE_GUID CLSID_InternetShortcut, 0FBF23B40h, 0E3F0h, 101Bh, 84h, 88h, 00h, 0AAh, 00h, 3Eh, 56h, 0F8h
    DEFINE_GUID IID_IUniformResourceLocatorA, 0FBF23B80h, 0E3F0h, 101Bh, 84h, 88h, 00h, 0AAh, 00h, 3Eh, 56h, 0F8h
    DEFINE_GUID IID_IUniformResourceLocatorW, 0CABB0DA0h, 0DA57h, 11CFh, 99h, 74h, 00h, 20h, 0AFh, 0D7h, 97h, 62h
    ifdef UNICODE
      IID_IUniformResourceLocator equ <IID_IUniformResourceLocatorW>
    else
      ifndef IID_IUniformResourceLocator
      IID_IUniformResourceLocator equ <IID_IUniformResourceLocatorA>
      endif
    endif
  endif
endif
