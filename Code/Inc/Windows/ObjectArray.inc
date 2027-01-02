;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 15:37:33
;(C) G. Friedrich April 2024
;Source file: z:\tmp\run\old\ce\header\10.0.22000.0\um\objectarray.h
;             Created on (UTC) 11/09/2021 17:32:32
;             Last modified on (UTC) 11/09/2021 17:32:32

ifndef __REQUIRED_RPCNDR_H_VERSION__
  ifndef __REQUIRED_RPCNDR_H_VERSION__
  __REQUIRED_RPCNDR_H_VERSION__ equ 500
  endif
endif
ifndef __REQUIRED_RPCSAL_H_VERSION__
  ifndef __REQUIRED_RPCSAL_H_VERSION__
  __REQUIRED_RPCSAL_H_VERSION__ equ 100
  endif
endif
include rpc.inc
include rpcndr.inc
ifndef __RPCNDR_H_VERSION__
  .err <this stub requires an updated version of < rpcndr.h >>
endif
ifndef COM_NO_WINDOWS_H
  include windows.inc
  include ole2.inc
endif
ifndef __objectarray_h__
  __objectarray_h__ equ <>
  ifndef DECLSPEC_XFGVIRT
    ;[...]
    DECLSPEC_XFGVIRT macro base, func
      exitm <>
    endm
  endif
  ifndef __IObjectArray_FWD_DEFINED__
    __IObjectArray_FWD_DEFINED__ equ <>
  endif
  ifndef __IObjectCollection_FWD_DEFINED__
    __IObjectCollection_FWD_DEFINED__ equ <>
  endif
  include oaidl.inc
  include ocidl.inc
  ;[...]
  include winapifamily.inc
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    externdef __MIDL_itf_objectarray_0000_0000_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_objectarray_0000_0000_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IObjectArray_INTERFACE_DEFINED__
      __IObjectArray_INTERFACE_DEFINED__ equ <>
      externdef IID_IObjectArray:IID
      ;[...]
      COM_INTERFACE_BEG IObjectArray, IUnknown, <92CA9DCD-5622-4bba-A805-5E9F541BD8C9>
        COM_MTD_STD GetCount, ptr UINT
        COM_MTD_STD GetAt, UINT, REFIID, ptr ptr
      COM_INTERFACE_END
    endif
    ifndef __IObjectCollection_INTERFACE_DEFINED__
      __IObjectCollection_INTERFACE_DEFINED__ equ <>
      externdef IID_IObjectCollection:IID
      ;[...]
      COM_INTERFACE_BEG IObjectCollection, IObjectArray, <5632b1a4-e38a-400a-928a-d4cd63230295>
        COM_MTD_STD AddObject, ptr IUnknown
        COM_MTD_STD AddFromArray, ptr IObjectArray
        COM_MTD_STD RemoveObjectAt, UINT
        COM_MTD_STD Clear
      COM_INTERFACE_END
    endif
  endif
  externdef __MIDL_itf_objectarray_0000_0002_v0_0_c_ifspec:RPC_IF_HANDLE
  externdef __MIDL_itf_objectarray_0000_0002_v0_0_s_ifspec:RPC_IF_HANDLE
  ;[...]
endif
