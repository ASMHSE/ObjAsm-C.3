;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 16:42:51
;(C) G. Friedrich April 2024
;Source file: z:\tmp\run\old\ce\header\10.0.22000.0\um\structuredquerycondition.h
;             Created on (UTC) 11/09/2021 17:32:06
;             Last modified on (UTC) 11/09/2021 17:32:06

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
ifndef __structuredquerycondition_h__
  __structuredquerycondition_h__ equ <>
  ifndef DECLSPEC_XFGVIRT
    ;[...]
    DECLSPEC_XFGVIRT macro base, func
      exitm <>
    endm
  endif
  ifndef __IRichChunk_FWD_DEFINED__
    __IRichChunk_FWD_DEFINED__ equ <>
  endif
  ifndef __ICondition_FWD_DEFINED__
    __ICondition_FWD_DEFINED__ equ <>
  endif
  ifndef __ICondition2_FWD_DEFINED__
    __ICondition2_FWD_DEFINED__ equ <>
  endif
  include oaidl.inc
  include ocidl.inc
  include propidl.inc
  ;[...]
  include winapifamily.inc
  CONDITION_TYPE typedef SDWORD
  CT_AND_CONDITION equ 0
  CT_OR_CONDITION equ (CT_AND_CONDITION + 1)
  CT_NOT_CONDITION equ (CT_OR_CONDITION + 1)
  CT_LEAF_CONDITION equ (CT_NOT_CONDITION + 1)
  tagCONDITION_TYPE typedef CONDITION_TYPE

  CONDITION_OPERATION typedef SDWORD
  COP_IMPLICIT equ 0
  COP_EQUAL equ (COP_IMPLICIT + 1)
  COP_NOTEQUAL equ (COP_EQUAL + 1)
  COP_LESSTHAN equ (COP_NOTEQUAL + 1)
  COP_GREATERTHAN equ (COP_LESSTHAN + 1)
  COP_LESSTHANOREQUAL equ (COP_GREATERTHAN + 1)
  COP_GREATERTHANOREQUAL equ (COP_LESSTHANOREQUAL + 1)
  COP_VALUE_STARTSWITH equ (COP_GREATERTHANOREQUAL + 1)
  COP_VALUE_ENDSWITH equ (COP_VALUE_STARTSWITH + 1)
  COP_VALUE_CONTAINS equ (COP_VALUE_ENDSWITH + 1)
  COP_VALUE_NOTCONTAINS equ (COP_VALUE_CONTAINS + 1)
  COP_DOSWILDCARDS equ (COP_VALUE_NOTCONTAINS + 1)
  COP_WORD_EQUAL equ (COP_DOSWILDCARDS + 1)
  COP_WORD_STARTSWITH equ (COP_WORD_EQUAL + 1)
  COP_APPLICATION_SPECIFIC equ (COP_WORD_STARTSWITH + 1)
  tagCONDITION_OPERATION typedef CONDITION_OPERATION

  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    externdef __MIDL_itf_structuredquerycondition_0000_0000_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_structuredquerycondition_0000_0000_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IRichChunk_INTERFACE_DEFINED__
      __IRichChunk_INTERFACE_DEFINED__ equ <>
      externdef IID_IRichChunk:IID
      ;[...]
      COM_INTERFACE_BEG IRichChunk, IUnknown, <4FDEF69C-DBC9-454e-9910-B34F3C64B510>
        COM_MTD_STD GetData, ptr ULONG, ptr ULONG, ptr LPWSTR, ptr PROPVARIANT
      COM_INTERFACE_END
      @ProtoOnce IRichChunk_RemoteGetData_Proxy, <WIN_STD_CALL_CONV :ptr IRichChunk, :ptr ULONG, :ptr ULONG, :ptr LPWSTR, :ptr PROPVARIANT>
      @ProtoOnce IRichChunk_RemoteGetData_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
    ifndef __ICondition_INTERFACE_DEFINED__
      __ICondition_INTERFACE_DEFINED__ equ <>
      externdef IID_ICondition:IID
      ;[...]
      COM_INTERFACE_BEG ICondition, IPersistStream, <0FC988D4-C935-4b97-A973-46282EA175C8>
        COM_MTD_STD GetConditionType, ptr CONDITION_TYPE
        COM_MTD_STD GetSubConditions, REFIID, ptr ptr
        COM_MTD_STD GetComparisonInfo, ptr LPWSTR, ptr CONDITION_OPERATION, ptr PROPVARIANT
        COM_MTD_STD GetValueType, ptr LPWSTR
        COM_MTD_STD GetValueNormalization, ptr LPWSTR
        COM_MTD_STD GetInputTerms, ptr ptr IRichChunk, ptr ptr IRichChunk, ptr ptr IRichChunk
        COM_MTD_STD Clone, ptr ptr ICondition
      COM_INTERFACE_END
      @ProtoOnce ICondition_RemoteGetComparisonInfo_Proxy, <WIN_STD_CALL_CONV :ptr ICondition, :ptr LPWSTR, :ptr CONDITION_OPERATION, :ptr PROPVARIANT>
      @ProtoOnce ICondition_RemoteGetComparisonInfo_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce ICondition_RemoteGetInputTerms_Proxy, <WIN_STD_CALL_CONV :ptr ICondition, :ptr ptr IRichChunk, :ptr ptr IRichChunk, :ptr ptr IRichChunk>
      @ProtoOnce ICondition_RemoteGetInputTerms_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
    ifndef __ICondition2_INTERFACE_DEFINED__
      __ICondition2_INTERFACE_DEFINED__ equ <>
      externdef IID_ICondition2:IID
      ;[...]
      COM_INTERFACE_BEG ICondition2, ICondition, <0DB8851D-2E5B-47eb-9208-D28C325A01D7>
        COM_MTD_STD GetLocale, ptr LPWSTR
        COM_MTD_STD GetLeafConditionInfo, ptr PROPERTYKEY, ptr CONDITION_OPERATION, ptr PROPVARIANT
      COM_INTERFACE_END
      @ProtoOnce ICondition2_RemoteGetLeafConditionInfo_Proxy, <WIN_STD_CALL_CONV :ptr ICondition2, :ptr PROPERTYKEY, :ptr CONDITION_OPERATION, :ptr PROPVARIANT>
      @ProtoOnce ICondition2_RemoteGetLeafConditionInfo_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
  endif
  externdef __MIDL_itf_structuredquerycondition_0000_0003_v0_0_c_ifspec:RPC_IF_HANDLE
  externdef __MIDL_itf_structuredquerycondition_0000_0003_v0_0_s_ifspec:RPC_IF_HANDLE
  @ProtoOnce BSTR_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr BSTR>
  @ProtoOnce BSTR_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr BSTR>
  @ProtoOnce BSTR_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr BSTR>
  @ProtoOnce BSTR_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BSTR>
  @ProtoOnce LPSAFEARRAY_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr LPSAFEARRAY>
  @ProtoOnce LPSAFEARRAY_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr LPSAFEARRAY>
  @ProtoOnce LPSAFEARRAY_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr LPSAFEARRAY>
  @ProtoOnce LPSAFEARRAY_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr LPSAFEARRAY>
  @ProtoOnce BSTR_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr BSTR>
  @ProtoOnce BSTR_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr BSTR>
  @ProtoOnce BSTR_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr BSTR>
  @ProtoOnce BSTR_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BSTR>
  @ProtoOnce LPSAFEARRAY_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr LPSAFEARRAY>
  @ProtoOnce LPSAFEARRAY_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr LPSAFEARRAY>
  @ProtoOnce LPSAFEARRAY_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr LPSAFEARRAY>
  @ProtoOnce LPSAFEARRAY_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr LPSAFEARRAY>
  @ProtoOnce IRichChunk_GetData_Proxy, <WIN_STD_CALL_CONV :ptr IRichChunk, :ptr ULONG, :ptr ULONG, :ptr LPWSTR, :ptr PROPVARIANT>
  @ProtoOnce IRichChunk_GetData_Stub, <WIN_STD_CALL_CONV :ptr IRichChunk, :ptr ULONG, :ptr ULONG, :ptr LPWSTR, :ptr PROPVARIANT>
  @ProtoOnce ICondition_GetComparisonInfo_Proxy, <WIN_STD_CALL_CONV :ptr ICondition, :ptr LPWSTR, :ptr CONDITION_OPERATION, :ptr PROPVARIANT>
  @ProtoOnce ICondition_GetComparisonInfo_Stub, <WIN_STD_CALL_CONV :ptr ICondition, :ptr LPWSTR, :ptr CONDITION_OPERATION, :ptr PROPVARIANT>
  @ProtoOnce ICondition_GetInputTerms_Proxy, <WIN_STD_CALL_CONV :ptr ICondition, :ptr ptr IRichChunk, :ptr ptr IRichChunk, :ptr ptr IRichChunk>
  @ProtoOnce ICondition_GetInputTerms_Stub, <WIN_STD_CALL_CONV :ptr ICondition, :ptr ptr IRichChunk, :ptr ptr IRichChunk, :ptr ptr IRichChunk>
  @ProtoOnce ICondition2_GetLeafConditionInfo_Proxy, <WIN_STD_CALL_CONV :ptr ICondition2, :ptr PROPERTYKEY, :ptr CONDITION_OPERATION, :ptr PROPVARIANT>
  @ProtoOnce ICondition2_GetLeafConditionInfo_Stub, <WIN_STD_CALL_CONV :ptr ICondition2, :ptr PROPERTYKEY, :ptr CONDITION_OPERATION, :ptr PROPVARIANT>
  ;[...]
endif
