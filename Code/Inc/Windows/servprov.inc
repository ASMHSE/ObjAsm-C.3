;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 16:42:51
;(C) G. Friedrich April 2024
;Source file: z:\tmp\run\old\ce\header\10.0.22000.0\um\servprov.h
;             Created on (UTC) 11/09/2021 17:31:46
;             Last modified on (UTC) 11/09/2021 17:31:46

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
ifndef __servprov_h__
  __servprov_h__ equ <>
  ifndef DECLSPEC_XFGVIRT
    ;[...]
    DECLSPEC_XFGVIRT macro base, func
      exitm <>
    endm
  endif
  ifndef __IServiceProvider_FWD_DEFINED__
    __IServiceProvider_FWD_DEFINED__ equ <>
  endif
  include objidl.inc
  ;[...]
  include winapifamily.inc
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    externdef __MIDL_itf_servprov_0000_0000_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_servprov_0000_0000_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IServiceProvider_INTERFACE_DEFINED__
      __IServiceProvider_INTERFACE_DEFINED__ equ <>
      LPSERVICEPROVIDER typedef ptr IServiceProvider
      ;[...]
      externdef IID_IServiceProvider:IID
      COM_INTERFACE_BEG IServiceProvider, IUnknown, <6d5140c1-7436-11ce-8034-00aa006009fa>
        COM_MTD_STD QueryService, REFGUID, REFIID, ptr ptr
      COM_INTERFACE_END
      @ProtoOnce IServiceProvider_RemoteQueryService_Proxy, <WIN_STD_CALL_CONV :ptr IServiceProvider, :REFGUID, :REFIID, :ptr ptr IUnknown>
      @ProtoOnce IServiceProvider_RemoteQueryService_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
  endif
  externdef __MIDL_itf_servprov_0000_0001_v0_0_c_ifspec:RPC_IF_HANDLE
  externdef __MIDL_itf_servprov_0000_0001_v0_0_s_ifspec:RPC_IF_HANDLE
  @ProtoOnce IServiceProvider_QueryService_Proxy, <WIN_STD_CALL_CONV :ptr IServiceProvider, :REFGUID, :REFIID, :ptr ptr>
  @ProtoOnce IServiceProvider_QueryService_Stub, <WIN_STD_CALL_CONV :ptr IServiceProvider, :REFGUID, :REFIID, :ptr ptr IUnknown>
  ;[...]
endif
