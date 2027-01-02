;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 16:42:51
;(C) G. Friedrich April 2024
;Source file: z:\tmp\run\old\ce\header\10.0.22000.0\um\dbgprop.h
;             Created on (UTC) 11/09/2021 17:30:42
;             Last modified on (UTC) 11/09/2021 17:30:42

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
ifndef __dbgprop_h__
  __dbgprop_h__ equ <>
  ifndef DECLSPEC_XFGVIRT
    ;[...]
    DECLSPEC_XFGVIRT macro base, func
      exitm <>
    endm
  endif
  ifndef __IDebugProperty_FWD_DEFINED__
    __IDebugProperty_FWD_DEFINED__ equ <>
  endif
  ifndef __IEnumDebugPropertyInfo_FWD_DEFINED__
    __IEnumDebugPropertyInfo_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugExtendedProperty_FWD_DEFINED__
    __IDebugExtendedProperty_FWD_DEFINED__ equ <>
  endif
  ifndef __IEnumDebugExtendedPropertyInfo_FWD_DEFINED__
    __IEnumDebugExtendedPropertyInfo_FWD_DEFINED__ equ <>
  endif
  ifndef __IPerPropertyBrowsing2_FWD_DEFINED__
    __IPerPropertyBrowsing2_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugPropertyEnumType_All_FWD_DEFINED__
    __IDebugPropertyEnumType_All_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugPropertyEnumType_Locals_FWD_DEFINED__
    __IDebugPropertyEnumType_Locals_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugPropertyEnumType_Arguments_FWD_DEFINED__
    __IDebugPropertyEnumType_Arguments_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugPropertyEnumType_LocalsPlusArgs_FWD_DEFINED__
    __IDebugPropertyEnumType_LocalsPlusArgs_FWD_DEFINED__ equ <>
  endif
  ifndef __IDebugPropertyEnumType_Registers_FWD_DEFINED__
    __IDebugPropertyEnumType_Registers_FWD_DEFINED__ equ <>
  endif
  include ocidl.inc
  ;[...]
  include winapifamily.inc
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    externdef guidDocument:GUID
    externdef guidCodeContext:GUID
    __MIDL___MIDL_itf_dbgprop_0000_0000_0001 typedef SDWORD
    DBGPROP_ATTRIB_NO_ATTRIB equ 0
    DBGPROP_ATTRIB_VALUE_IS_INVALID equ 8h
    DBGPROP_ATTRIB_VALUE_IS_EXPANDABLE equ 10h
    DBGPROP_ATTRIB_VALUE_IS_FAKE equ 20h
    DBGPROP_ATTRIB_VALUE_IS_METHOD equ 100h
    DBGPROP_ATTRIB_VALUE_IS_EVENT equ 200h
    DBGPROP_ATTRIB_VALUE_IS_RAW_STRING equ 400h
    DBGPROP_ATTRIB_VALUE_READONLY equ 800h
    DBGPROP_ATTRIB_ACCESS_PUBLIC equ 1000h
    DBGPROP_ATTRIB_ACCESS_PRIVATE equ 2000h
    DBGPROP_ATTRIB_ACCESS_PROTECTED equ 4000h
    DBGPROP_ATTRIB_ACCESS_FINAL equ 8000h
    DBGPROP_ATTRIB_STORAGE_GLOBAL equ 10000h
    DBGPROP_ATTRIB_STORAGE_STATIC equ 20000h
    DBGPROP_ATTRIB_STORAGE_FIELD equ 40000h
    DBGPROP_ATTRIB_STORAGE_VIRTUAL equ 80000h
    DBGPROP_ATTRIB_TYPE_IS_CONSTANT equ 100000h
    DBGPROP_ATTRIB_TYPE_IS_SYNCHRONIZED equ 200000h
    DBGPROP_ATTRIB_TYPE_IS_VOLATILE equ 400000h
    DBGPROP_ATTRIB_HAS_EXTENDED_ATTRIBS equ 800000h
    DBGPROP_ATTRIB_FRAME_INTRYBLOCK equ 1000000h
    DBGPROP_ATTRIB_FRAME_INCATCHBLOCK equ 2000000h
    DBGPROP_ATTRIB_FRAME_INFINALLYBLOCK equ 4000000h
    DBGPROP_ATTRIB_VALUE_IS_RETURN_VALUE equ 8000000h
    DBGPROP_ATTRIB_VALUE_PENDING_MUTATION equ 10000000h

    DBGPROP_ATTRIB_FLAGS typedef DWORD
    __MIDL___MIDL_itf_dbgprop_0000_0000_0002 typedef SDWORD
    DBGPROP_INFO_NAME equ 1h
    DBGPROP_INFO_TYPE equ 2h
    DBGPROP_INFO_VALUE equ 4h
    DBGPROP_INFO_FULLNAME equ 20h
    DBGPROP_INFO_ATTRIBUTES equ 8h
    DBGPROP_INFO_DEBUGPROP equ 10h
    DBGPROP_INFO_BEAUTIFY equ 2000000h
    DBGPROP_INFO_CALLTOSTRING equ 4000000h
    DBGPROP_INFO_AUTOEXPAND equ 8000000h

    DBGPROP_INFO_FLAGS typedef DWORD
    DBGPROP_INFO_STANDARD equ ((((DBGPROP_INFO_NAME or DBGPROP_INFO_TYPE) or DBGPROP_INFO_VALUE) or DBGPROP_INFO_ATTRIBUTES))
    DBGPROP_INFO_ALL equ ((((((DBGPROP_INFO_NAME or DBGPROP_INFO_TYPE) or DBGPROP_INFO_VALUE) or DBGPROP_INFO_FULLNAME) or DBGPROP_INFO_ATTRIBUTES) or DBGPROP_INFO_DEBUGPROP))
    OBJECT_ATTRIB_FLAGS typedef SDWORD
    OBJECT_ATTRIB_NO_ATTRIB equ 0
    OBJECT_ATTRIB_NO_NAME equ 1h
    OBJECT_ATTRIB_NO_TYPE equ 2h
    OBJECT_ATTRIB_NO_VALUE equ 4h
    OBJECT_ATTRIB_VALUE_IS_INVALID equ 8h
    OBJECT_ATTRIB_VALUE_IS_OBJECT equ 10h
    OBJECT_ATTRIB_VALUE_IS_ENUM equ 20h
    OBJECT_ATTRIB_VALUE_IS_CUSTOM equ 40h
    OBJECT_ATTRIB_OBJECT_IS_EXPANDABLE equ 70h
    OBJECT_ATTRIB_VALUE_HAS_CODE equ 80h
    OBJECT_ATTRIB_TYPE_IS_OBJECT equ 100h
    OBJECT_ATTRIB_TYPE_HAS_CODE equ 200h
    OBJECT_ATTRIB_TYPE_IS_EXPANDABLE equ 100h
    OBJECT_ATTRIB_SLOT_IS_CATEGORY equ 400h
    OBJECT_ATTRIB_VALUE_READONLY equ 800h
    OBJECT_ATTRIB_ACCESS_PUBLIC equ 1000h
    OBJECT_ATTRIB_ACCESS_PRIVATE equ 2000h
    OBJECT_ATTRIB_ACCESS_PROTECTED equ 4000h
    OBJECT_ATTRIB_ACCESS_FINAL equ 8000h
    OBJECT_ATTRIB_STORAGE_GLOBAL equ 10000h
    OBJECT_ATTRIB_STORAGE_STATIC equ 20000h
    OBJECT_ATTRIB_STORAGE_FIELD equ 40000h
    OBJECT_ATTRIB_STORAGE_VIRTUAL equ 80000h
    OBJECT_ATTRIB_TYPE_IS_CONSTANT equ 100000h
    OBJECT_ATTRIB_TYPE_IS_SYNCHRONIZED equ 200000h
    OBJECT_ATTRIB_TYPE_IS_VOLATILE equ 400000h
    OBJECT_ATTRIB_HAS_EXTENDED_ATTRIBS equ 800000h
    OBJECT_ATTRIB_IS_CLASS equ 1000000h
    OBJECT_ATTRIB_IS_FUNCTION equ 2000000h
    OBJECT_ATTRIB_IS_VARIABLE equ 4000000h
    OBJECT_ATTRIB_IS_PROPERTY equ 8000000h
    OBJECT_ATTRIB_IS_MACRO equ 10000000h
    OBJECT_ATTRIB_IS_TYPE equ 20000000h
    OBJECT_ATTRIB_IS_INHERITED equ 40000000h
    OBJECT_ATTRIB_IS_INTERFACE equ 80000000h
    tagOBJECT_ATTRIB_FLAG typedef OBJECT_ATTRIB_FLAGS

    PROP_INFO_FLAGS typedef SDWORD
    PROP_INFO_NAME equ 1h
    PROP_INFO_TYPE equ 2h
    PROP_INFO_VALUE equ 4h
    PROP_INFO_FULLNAME equ 20h
    PROP_INFO_ATTRIBUTES equ 8h
    PROP_INFO_DEBUGPROP equ 10h
    PROP_INFO_AUTOEXPAND equ 8000000h
    tagPROP_INFO_FLAGS typedef PROP_INFO_FLAGS

    PROP_INFO_STANDARD equ ((((PROP_INFO_NAME or PROP_INFO_TYPE) or PROP_INFO_VALUE) or PROP_INFO_ATTRIBUTES))
    PROP_INFO_ALL equ ((((((PROP_INFO_NAME or PROP_INFO_TYPE) or PROP_INFO_VALUE) or PROP_INFO_FULLNAME) or PROP_INFO_ATTRIBUTES) or PROP_INFO_DEBUGPROP))
    DebugPropertyInfo struct
      m_dwValidFields DWORD ?
      m_bstrName BSTR ?
      m_bstrType BSTR ?
      m_bstrValue BSTR ?
      m_bstrFullName BSTR ?
      m_dwAttrib DWORD ?
      m_pDebugProp POINTER ?
    DebugPropertyInfo ends
    tagDebugPropertyInfo typedef DebugPropertyInfo
    EX_PROP_INFO_FLAGS typedef SDWORD
    EX_PROP_INFO_ID equ 100h
    EX_PROP_INFO_NTYPE equ 200h
    EX_PROP_INFO_NVALUE equ 400h
    EX_PROP_INFO_LOCKBYTES equ 800h
    EX_PROP_INFO_DEBUGEXTPROP equ 1000h
    tagEX_PROP_INFO_FLAGS typedef EX_PROP_INFO_FLAGS

    ExtendedDebugPropertyInfo struct
      dwValidFields DWORD ?
      pszName LPOLESTR ?
      pszType LPOLESTR ?
      pszValue LPOLESTR ?
      pszFullName LPOLESTR ?
      dwAttrib DWORD ?
      pDebugProp POINTER ?
      nDISPID DWORD ?
      nType DWORD ?
      varValue VARIANT <>
      plbValue POINTER ?
      pDebugExtProp POINTER ?
    ExtendedDebugPropertyInfo ends
    tagExtendedDebugPropertyInfo typedef ExtendedDebugPropertyInfo
    externdef __MIDL_itf_dbgprop_0000_0000_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_dbgprop_0000_0000_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IDebugProperty_INTERFACE_DEFINED__
      __IDebugProperty_INTERFACE_DEFINED__ equ <>
      externdef IID_IDebugProperty:IID
      ;[...]
      COM_INTERFACE_BEG IDebugProperty, IUnknown, <51973C50-CB0C-11d0-B5C9-00A0244A0E7A>
        COM_MTD_STD GetPropertyInfo, DWORD, UINT, ptr DebugPropertyInfo
        COM_MTD_STD GetExtendedInfo, ULONG, ptr GUID, ptr VARIANT
        COM_MTD_STD SetValueAsString, LPCOLESTR, UINT
        COM_MTD_STD EnumMembers, DWORD, UINT, REFIID, ptr ptr IEnumDebugPropertyInfo
        COM_MTD_STD GetParent, ptr ptr IDebugProperty
      COM_INTERFACE_END
      @ProtoOnce IDebugProperty_RemoteGetPropertyInfo_Proxy, <WIN_STD_CALL_CONV :ptr IDebugProperty, :DWORD, :UINT, :ptr DWORD, :ptr BSTR, :ptr BSTR, :ptr BSTR, :ptr BSTR, :ptr DWORD, :ptr ptr IDebugProperty>
      @ProtoOnce IDebugProperty_RemoteGetPropertyInfo_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
    ifndef __IEnumDebugPropertyInfo_INTERFACE_DEFINED__
      __IEnumDebugPropertyInfo_INTERFACE_DEFINED__ equ <>
      externdef IID_IEnumDebugPropertyInfo:IID
      ;[...]
      COM_INTERFACE_BEG IEnumDebugPropertyInfo, IUnknown, <51973C51-CB0C-11d0-B5C9-00A0244A0E7A>
        COM_MTD_STD Next, ULONG, ptr DebugPropertyInfo, ptr ULONG
        COM_MTD_STD Skip, ULONG
        COM_MTD_STD Reset
        COM_MTD_STD Clone, ptr ptr IEnumDebugPropertyInfo
        COM_MTD_STD GetCount, ptr ULONG
      COM_INTERFACE_END
      @ProtoOnce IEnumDebugPropertyInfo_RemoteNext_Proxy, <WIN_STD_CALL_CONV :ptr IEnumDebugPropertyInfo, :ULONG, :ptr DebugPropertyInfo, :ptr ULONG>
      @ProtoOnce IEnumDebugPropertyInfo_RemoteNext_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
    ifndef __IDebugExtendedProperty_INTERFACE_DEFINED__
      __IDebugExtendedProperty_INTERFACE_DEFINED__ equ <>
      externdef IID_IDebugExtendedProperty:IID
      ;[...]
      COM_INTERFACE_BEG IDebugExtendedProperty, IDebugProperty, <51973C52-CB0C-11d0-B5C9-00A0244A0E7A>
        COM_MTD_STD GetExtendedPropertyInfo, DWORD, UINT, ptr ExtendedDebugPropertyInfo
        COM_MTD_STD EnumExtendedMembers, DWORD, UINT, ptr ptr IEnumDebugExtendedPropertyInfo
      COM_INTERFACE_END
    endif
    ifndef __IEnumDebugExtendedPropertyInfo_INTERFACE_DEFINED__
      __IEnumDebugExtendedPropertyInfo_INTERFACE_DEFINED__ equ <>
      externdef IID_IEnumDebugExtendedPropertyInfo:IID
      ;[...]
      COM_INTERFACE_BEG IEnumDebugExtendedPropertyInfo, IUnknown, <51973C53-CB0C-11d0-B5C9-00A0244A0E7A>
        COM_MTD_STD Next, ULONG, ptr ExtendedDebugPropertyInfo, ptr ULONG
        COM_MTD_STD Skip, ULONG
        COM_MTD_STD Reset
        COM_MTD_STD Clone, ptr ptr IEnumDebugExtendedPropertyInfo
        COM_MTD_STD GetCount, ptr ULONG
      COM_INTERFACE_END
    endif
    ifndef __IPerPropertyBrowsing2_INTERFACE_DEFINED__
      __IPerPropertyBrowsing2_INTERFACE_DEFINED__ equ <>
      externdef IID_IPerPropertyBrowsing2:IID
      ;[...]
      COM_INTERFACE_BEG IPerPropertyBrowsing2, IUnknown, <51973C54-CB0C-11d0-B5C9-00A0244A0E7A>
        COM_MTD_STD GetDisplayString, DISPID, ptr BSTR
        COM_MTD_STD MapPropertyToPage, DISPID, ptr CLSID
        COM_MTD_STD GetPredefinedStrings, DISPID, ptr CALPOLESTR, ptr CADWORD
        COM_MTD_STD SetPredefinedValue, DISPID, DWORD
      COM_INTERFACE_END
    endif
    ifndef __IDebugPropertyEnumType_All_INTERFACE_DEFINED__
      __IDebugPropertyEnumType_All_INTERFACE_DEFINED__ equ <>
      externdef IID_IDebugPropertyEnumType_All:IID
      ;[...]
      COM_INTERFACE_BEG IDebugPropertyEnumType_All, IUnknown, <51973C55-CB0C-11d0-B5C9-00A0244A0E7A>
        COM_MTD_STD GetName, ptr BSTR
      COM_INTERFACE_END
    endif
    ifndef __IDebugPropertyEnumType_Locals_INTERFACE_DEFINED__
      __IDebugPropertyEnumType_Locals_INTERFACE_DEFINED__ equ <>
      externdef IID_IDebugPropertyEnumType_Locals:IID
      ;[...]
      COM_INTERFACE_BEG IDebugPropertyEnumType_Locals, IDebugPropertyEnumType_All, <51973C56-CB0C-11d0-B5C9-00A0244A0E7A>
      COM_INTERFACE_END
    endif
    ifndef __IDebugPropertyEnumType_Arguments_INTERFACE_DEFINED__
      __IDebugPropertyEnumType_Arguments_INTERFACE_DEFINED__ equ <>
      externdef IID_IDebugPropertyEnumType_Arguments:IID
      ;[...]
      COM_INTERFACE_BEG IDebugPropertyEnumType_Arguments, IDebugPropertyEnumType_All, <51973C57-CB0C-11d0-B5C9-00A0244A0E7A>
      COM_INTERFACE_END
    endif
    ifndef __IDebugPropertyEnumType_LocalsPlusArgs_INTERFACE_DEFINED__
      __IDebugPropertyEnumType_LocalsPlusArgs_INTERFACE_DEFINED__ equ <>
      externdef IID_IDebugPropertyEnumType_LocalsPlusArgs:IID
      ;[...]
      COM_INTERFACE_BEG IDebugPropertyEnumType_LocalsPlusArgs, IDebugPropertyEnumType_All, <51973C58-CB0C-11d0-B5C9-00A0244A0E7A>
      COM_INTERFACE_END
    endif
    ifndef __IDebugPropertyEnumType_Registers_INTERFACE_DEFINED__
      __IDebugPropertyEnumType_Registers_INTERFACE_DEFINED__ equ <>
      externdef IID_IDebugPropertyEnumType_Registers:IID
      ;[...]
      COM_INTERFACE_BEG IDebugPropertyEnumType_Registers, IDebugPropertyEnumType_All, <51973C59-CB0C-11d0-B5C9-00A0244A0E7A>
      COM_INTERFACE_END
    endif
  endif
  externdef __MIDL_itf_dbgprop_0000_0010_v0_0_c_ifspec:RPC_IF_HANDLE
  externdef __MIDL_itf_dbgprop_0000_0010_v0_0_s_ifspec:RPC_IF_HANDLE
  @ProtoOnce BSTR_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr BSTR>
  @ProtoOnce BSTR_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr BSTR>
  @ProtoOnce BSTR_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr BSTR>
  @ProtoOnce BSTR_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BSTR>
  @ProtoOnce VARIANT_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr VARIANT>
  @ProtoOnce VARIANT_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr VARIANT>
  @ProtoOnce VARIANT_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr VARIANT>
  @ProtoOnce VARIANT_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr VARIANT>
  @ProtoOnce BSTR_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr BSTR>
  @ProtoOnce BSTR_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr BSTR>
  @ProtoOnce BSTR_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr BSTR>
  @ProtoOnce BSTR_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BSTR>
  @ProtoOnce VARIANT_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr VARIANT>
  @ProtoOnce VARIANT_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr VARIANT>
  @ProtoOnce VARIANT_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr VARIANT>
  @ProtoOnce VARIANT_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr VARIANT>
  @ProtoOnce IDebugProperty_GetPropertyInfo_Proxy, <WIN_STD_CALL_CONV :ptr IDebugProperty, :DWORD, :UINT, :ptr DebugPropertyInfo>
  @ProtoOnce IDebugProperty_GetPropertyInfo_Stub, <WIN_STD_CALL_CONV :ptr IDebugProperty, :DWORD, :UINT, :ptr DWORD, :ptr BSTR, :ptr BSTR, :ptr BSTR, :ptr BSTR, :ptr DWORD, :ptr ptr IDebugProperty>
  @ProtoOnce IEnumDebugPropertyInfo_Next_Proxy, <WIN_STD_CALL_CONV :ptr IEnumDebugPropertyInfo, :ULONG, :ptr DebugPropertyInfo, :ptr ULONG>
  @ProtoOnce IEnumDebugPropertyInfo_Next_Stub, <WIN_STD_CALL_CONV :ptr IEnumDebugPropertyInfo, :ULONG, :ptr DebugPropertyInfo, :ptr ULONG>
  ;[...]
endif
