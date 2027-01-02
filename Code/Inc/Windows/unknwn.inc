;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 16:42:51
;(C) G. Friedrich April 2024
;Source file: z:\tmp\run\old\ce\header\10.0.22000.0\um\unknwn.h
;             Created on (UTC) 11/09/2021 17:33:12
;             Last modified on (UTC) 11/09/2021 17:33:12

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
ifndef __unknwn_h__
  __unknwn_h__ equ <>
  ifndef DECLSPEC_XFGVIRT
    ;[...]
    DECLSPEC_XFGVIRT macro base, func
      exitm <>
    endm
  endif
  ifndef __IUnknown_FWD_DEFINED__
    ifndef __IUnknown_FWD_DEFINED__
    __IUnknown_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __AsyncIUnknown_FWD_DEFINED__
    ifndef __AsyncIUnknown_FWD_DEFINED__
    __AsyncIUnknown_FWD_DEFINED__ equ <>
    endif
  endif
  ifndef __IClassFactory_FWD_DEFINED__
    ifndef __IClassFactory_FWD_DEFINED__
    __IClassFactory_FWD_DEFINED__ equ <>
    endif
  endif
  include wtypes.inc
  ;[...]
  include winapifamily.inc
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    externdef __MIDL_itf_unknwn_0000_0000_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_unknwn_0000_0000_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IUnknown_INTERFACE_DEFINED__
      ifndef __IUnknown_INTERFACE_DEFINED__
      __IUnknown_INTERFACE_DEFINED__ equ <>
      endif
      LPUNKNOWN typedef ptr IUnknown
      ;[...]
      externdef IID_IUnknown:IID
      COM_INTERFACE_BEG IUnknown,, <00000000-0000-0000-C000-000000000046>
        COM_MTD_STD QueryInterface, REFIID, ptr ptr
        COM_MTD_STD AddRef
        COM_MTD_STD Release
      COM_INTERFACE_END
      @ProtoOnce IUnknown_QueryInterface_Proxy, <WIN_STD_CALL_CONV :ptr IUnknown, :REFIID, :ptr ptr>
      @ProtoOnce IUnknown_QueryInterface_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce IUnknown_AddRef_Proxy, <WIN_STD_CALL_CONV :ptr IUnknown>
      @ProtoOnce IUnknown_AddRef_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce IUnknown_Release_Proxy, <WIN_STD_CALL_CONV :ptr IUnknown>
      @ProtoOnce IUnknown_Release_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    externdef __MIDL_itf_unknwn_0000_0001_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_unknwn_0000_0001_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __AsyncIUnknown_INTERFACE_DEFINED__
      ifndef __AsyncIUnknown_INTERFACE_DEFINED__
      __AsyncIUnknown_INTERFACE_DEFINED__ equ <>
      endif
      externdef IID_AsyncIUnknown:IID
      ;[...]
      COM_INTERFACE_BEG AsyncIUnknown, IUnknown, <000e0000-0000-0000-C000-000000000046>
        COM_MTD_STD Begin_QueryInterface, REFIID
        COM_MTD_STD Finish_QueryInterface, ptr ptr
        COM_MTD_STD Begin_AddRef
        COM_MTD_STD Finish_AddRef
        COM_MTD_STD Begin_Release
        COM_MTD_STD Finish_Release
      COM_INTERFACE_END
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    externdef __MIDL_itf_unknwn_0000_0002_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_unknwn_0000_0002_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IClassFactory_INTERFACE_DEFINED__
      ifndef __IClassFactory_INTERFACE_DEFINED__
      __IClassFactory_INTERFACE_DEFINED__ equ <>
      endif
      LPCLASSFACTORY typedef ptr IClassFactory
      externdef IID_IClassFactory:IID
      ;[...]
      COM_INTERFACE_BEG IClassFactory, IUnknown, <00000001-0000-0000-C000-000000000046>
        COM_MTD_STD CreateInstance, ptr IUnknown, REFIID, ptr ptr
        COM_MTD_STD LockServer, BOOL
      COM_INTERFACE_END
      @ProtoOnce IClassFactory_RemoteCreateInstance_Proxy, <WIN_STD_CALL_CONV :ptr IClassFactory, :REFIID, :ptr ptr IUnknown>
      @ProtoOnce IClassFactory_RemoteCreateInstance_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce IClassFactory_RemoteLockServer_Proxy, <WIN_STD_CALL_CONV :ptr IClassFactory, :BOOL>
      @ProtoOnce IClassFactory_RemoteLockServer_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
  endif
  externdef __MIDL_itf_unknwn_0000_0003_v0_0_c_ifspec:RPC_IF_HANDLE
  externdef __MIDL_itf_unknwn_0000_0003_v0_0_s_ifspec:RPC_IF_HANDLE
  @ProtoOnce IClassFactory_CreateInstance_Proxy, <WIN_STD_CALL_CONV :ptr IClassFactory, :ptr IUnknown, :REFIID, :ptr ptr>
  @ProtoOnce IClassFactory_CreateInstance_Stub, <WIN_STD_CALL_CONV :ptr IClassFactory, :REFIID, :ptr ptr IUnknown>
  @ProtoOnce IClassFactory_LockServer_Proxy, <WIN_STD_CALL_CONV :ptr IClassFactory, :BOOL>
  @ProtoOnce IClassFactory_LockServer_Stub, <WIN_STD_CALL_CONV :ptr IClassFactory, :BOOL>
  ;[...]
endif
