;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 16:42:51
;(C) G. Friedrich April 2024
;Source file: z:\tmp\run\old\ce\header\10.0.22000.0\um\comcat.h
;             Created on (UTC) 11/09/2021 17:29:48
;             Last modified on (UTC) 11/09/2021 17:29:48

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
ifndef __comcat_h__
  __comcat_h__ equ <>
  ifndef DECLSPEC_XFGVIRT
    ;[...]
    DECLSPEC_XFGVIRT macro base, func
      exitm <>
    endm
  endif
  ifndef __IEnumGUID_FWD_DEFINED__
    __IEnumGUID_FWD_DEFINED__ equ <>
  endif
  ifndef __IEnumCATEGORYINFO_FWD_DEFINED__
    __IEnumCATEGORYINFO_FWD_DEFINED__ equ <>
  endif
  ifndef __ICatRegister_FWD_DEFINED__
    __ICatRegister_FWD_DEFINED__ equ <>
  endif
  ifndef __ICatInformation_FWD_DEFINED__
    __ICatInformation_FWD_DEFINED__ equ <>
  endif
  include unknwn.inc
  ;[...]
  include winapifamily.inc
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP)
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    externdef CLSID_StdComponentCategoriesMgr:CLSID
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM)
    CATID typedef GUID
    REFCATID typedef REFGUID
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    IID_IEnumCLSID equ <IID_IEnumGUID>
    IEnumCLSID equ <IEnumGUID>
    LPENUMCLSID equ <LPENUMGUID>
    CATID_NULL equ <GUID_NULL>
    IsEqualCATID macro rcatid1, rcatid2
      exitm <IsEqualGUID(rcatid1, rcatid2)>
    endm
    IID_IEnumCATID equ <IID_IEnumGUID>
    IEnumCATID equ <IEnumGUID>
    externdef CATID_Insertable:CATID
    externdef CATID_Control:CATID
    externdef CATID_Programmable:CATID
    externdef CATID_IsShortcut:CATID
    externdef CATID_NeverShowExt:CATID
    externdef CATID_DocObject:CATID
    externdef CATID_Printable:CATID
    externdef CATID_RequiresDataPathHost:CATID
    externdef CATID_PersistsToMoniker:CATID
    externdef CATID_PersistsToStorage:CATID
    externdef CATID_PersistsToStreamInit:CATID
    externdef CATID_PersistsToStream:CATID
    externdef CATID_PersistsToMemory:CATID
    externdef CATID_PersistsToFile:CATID
    externdef CATID_PersistsToPropertyBag:CATID
    externdef CATID_InternetAware:CATID
    externdef CATID_DesignTimeUIActivatableControl:CATID
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP)
    ifndef _LPENUMGUID_DEFINED
      _LPENUMGUID_DEFINED equ <>
      externdef __MIDL_itf_comcat_0000_0000_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_comcat_0000_0000_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IEnumGUID_INTERFACE_DEFINED__
        __IEnumGUID_INTERFACE_DEFINED__ equ <>
        LPENUMGUID typedef ptr IEnumGUID
        externdef IID_IEnumGUID:IID
        ;[...]
        COM_INTERFACE_BEG IEnumGUID, IUnknown, <0002E000-0000-0000-C000-000000000046>
          COM_MTD_STD Next, ULONG, ptr GUID, ptr ULONG
          COM_MTD_STD Skip, ULONG
          COM_MTD_STD Reset
          COM_MTD_STD Clone, ptr ptr IEnumGUID
        COM_INTERFACE_END
        @ProtoOnce IEnumGUID_RemoteNext_Proxy, <WIN_STD_CALL_CONV :ptr IEnumGUID, :ULONG, :ptr GUID, :ptr ULONG>
        @ProtoOnce IEnumGUID_RemoteNext_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      endif
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    ifndef _LPENUMCATEGORYINFO_DEFINED
      _LPENUMCATEGORYINFO_DEFINED equ <>
      externdef __MIDL_itf_comcat_0000_0001_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_comcat_0000_0001_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IEnumCATEGORYINFO_INTERFACE_DEFINED__
        __IEnumCATEGORYINFO_INTERFACE_DEFINED__ equ <>
        LPENUMCATEGORYINFO typedef ptr IEnumCATEGORYINFO
        CATEGORYINFO struct
          catid CATID <>
          lcid LCID ?
          szDescription OLECHAR 128 dup (?)
        CATEGORYINFO ends
        tagCATEGORYINFO typedef CATEGORYINFO
        LPCATEGORYINFO typedef ptr CATEGORYINFO
        externdef IID_IEnumCATEGORYINFO:IID
        ;[...]
        COM_INTERFACE_BEG IEnumCATEGORYINFO, IUnknown, <0002E011-0000-0000-C000-000000000046>
          COM_MTD_STD Next, ULONG, ptr CATEGORYINFO, ptr ULONG
          COM_MTD_STD Skip, ULONG
          COM_MTD_STD Reset
          COM_MTD_STD Clone, ptr ptr IEnumCATEGORYINFO
        COM_INTERFACE_END
      endif
    endif
    ifndef _LPCATREGISTER_DEFINED
      _LPCATREGISTER_DEFINED equ <>
      externdef __MIDL_itf_comcat_0000_0002_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_comcat_0000_0002_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __ICatRegister_INTERFACE_DEFINED__
        __ICatRegister_INTERFACE_DEFINED__ equ <>
        LPCATREGISTER typedef ptr ICatRegister
        externdef IID_ICatRegister:IID
        ;[...]
        COM_INTERFACE_BEG ICatRegister, IUnknown, <0002E012-0000-0000-C000-000000000046>
          COM_MTD_STD RegisterCategories, ULONG, ptr CATEGORYINFO
          COM_MTD_STD UnRegisterCategories, ULONG, ptr CATID
          COM_MTD_STD RegisterClassImplCategories, REFCLSID, ULONG, ptr CATID
          COM_MTD_STD UnRegisterClassImplCategories, REFCLSID, ULONG, ptr CATID
          COM_MTD_STD RegisterClassReqCategories, REFCLSID, ULONG, ptr CATID
          COM_MTD_STD UnRegisterClassReqCategories, REFCLSID, ULONG, ptr CATID
        COM_INTERFACE_END
      endif
    endif
    ifndef _LPCATINFORMATION_DEFINED
      _LPCATINFORMATION_DEFINED equ <>
      externdef __MIDL_itf_comcat_0000_0003_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_comcat_0000_0003_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __ICatInformation_INTERFACE_DEFINED__
        __ICatInformation_INTERFACE_DEFINED__ equ <>
        LPCATINFORMATION typedef ptr ICatInformation
        externdef IID_ICatInformation:IID
        ;[...]
        COM_INTERFACE_BEG ICatInformation, IUnknown, <0002E013-0000-0000-C000-000000000046>
          COM_MTD_STD EnumCategories, LCID, ptr ptr IEnumCATEGORYINFO
          COM_MTD_STD GetCategoryDesc, REFCATID, LCID, ptr LPWSTR
          COM_MTD_STD EnumClassesOfCategories, ULONG, ptr CATID, ULONG, ptr CATID, ptr ptr IEnumGUID
          COM_MTD_STD IsClassOfCategories, REFCLSID, ULONG, ptr CATID, ULONG, ptr CATID
          COM_MTD_STD EnumImplCategoriesOfClass, REFCLSID, ptr ptr IEnumGUID
          COM_MTD_STD EnumReqCategoriesOfClass, REFCLSID, ptr ptr IEnumGUID
        COM_INTERFACE_END
        @ProtoOnce ICatInformation_RemoteEnumClassesOfCategories_Proxy, <WIN_STD_CALL_CONV :ptr ICatInformation, :ULONG, :ptr CATID, :ULONG, :ptr CATID, :ptr ptr IEnumGUID>
        @ProtoOnce ICatInformation_RemoteEnumClassesOfCategories_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
        @ProtoOnce ICatInformation_RemoteIsClassOfCategories_Proxy, <WIN_STD_CALL_CONV :ptr ICatInformation, :REFCLSID, :ULONG, :ptr CATID, :ULONG, :ptr CATID>
        @ProtoOnce ICatInformation_RemoteIsClassOfCategories_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      endif
    endif
  endif
  externdef __MIDL_itf_comcat_0000_0004_v0_0_c_ifspec:RPC_IF_HANDLE
  externdef __MIDL_itf_comcat_0000_0004_v0_0_s_ifspec:RPC_IF_HANDLE
  @ProtoOnce IEnumGUID_Next_Proxy, <WIN_STD_CALL_CONV :ptr IEnumGUID, :ULONG, :ptr GUID, :ptr ULONG>
  @ProtoOnce IEnumGUID_Next_Stub, <WIN_STD_CALL_CONV :ptr IEnumGUID, :ULONG, :ptr GUID, :ptr ULONG>
  @ProtoOnce ICatInformation_EnumClassesOfCategories_Proxy, <WIN_STD_CALL_CONV :ptr ICatInformation, :ULONG, :ptr CATID, :ULONG, :ptr CATID, :ptr ptr IEnumGUID>
  @ProtoOnce ICatInformation_EnumClassesOfCategories_Stub, <WIN_STD_CALL_CONV :ptr ICatInformation, :ULONG, :ptr CATID, :ULONG, :ptr CATID, :ptr ptr IEnumGUID>
  @ProtoOnce ICatInformation_IsClassOfCategories_Proxy, <WIN_STD_CALL_CONV :ptr ICatInformation, :REFCLSID, :ULONG, :ptr CATID, :ULONG, :ptr CATID>
  @ProtoOnce ICatInformation_IsClassOfCategories_Stub, <WIN_STD_CALL_CONV :ptr ICatInformation, :REFCLSID, :ULONG, :ptr CATID, :ULONG, :ptr CATID>
  ;[...]
endif
