;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 16:42:51
;(C) G. Friedrich April 2024
;Source file: z:\tmp\run\old\ce\header\10.0.22000.0\um\propsys.h
;             Created on (UTC) 11/09/2021 17:32:08
;             Last modified on (UTC) 11/09/2021 17:32:08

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
ifndef __propsys_h__
  __propsys_h__ equ <>
  ifndef DECLSPEC_XFGVIRT
    ;[...]
    DECLSPEC_XFGVIRT macro base, func
      exitm <>
    endm
  endif
  ifndef __IInitializeWithFile_FWD_DEFINED__
    __IInitializeWithFile_FWD_DEFINED__ equ <>
  endif
  ifndef __IInitializeWithStream_FWD_DEFINED__
    __IInitializeWithStream_FWD_DEFINED__ equ <>
  endif
  ifndef __IPropertyStore_FWD_DEFINED__
    __IPropertyStore_FWD_DEFINED__ equ <>
  endif
  ifndef __INamedPropertyStore_FWD_DEFINED__
    __INamedPropertyStore_FWD_DEFINED__ equ <>
  endif
  ifndef __IObjectWithPropertyKey_FWD_DEFINED__
    __IObjectWithPropertyKey_FWD_DEFINED__ equ <>
  endif
  ifndef __IPropertyChange_FWD_DEFINED__
    __IPropertyChange_FWD_DEFINED__ equ <>
  endif
  ifndef __IPropertyChangeArray_FWD_DEFINED__
    __IPropertyChangeArray_FWD_DEFINED__ equ <>
  endif
  ifndef __IPropertyStoreCapabilities_FWD_DEFINED__
    __IPropertyStoreCapabilities_FWD_DEFINED__ equ <>
  endif
  ifndef __IPropertyStoreCache_FWD_DEFINED__
    __IPropertyStoreCache_FWD_DEFINED__ equ <>
  endif
  ifndef __IPropertyEnumType_FWD_DEFINED__
    __IPropertyEnumType_FWD_DEFINED__ equ <>
  endif
  ifndef __IPropertyEnumType2_FWD_DEFINED__
    __IPropertyEnumType2_FWD_DEFINED__ equ <>
  endif
  ifndef __IPropertyEnumTypeList_FWD_DEFINED__
    __IPropertyEnumTypeList_FWD_DEFINED__ equ <>
  endif
  ifndef __IPropertyDescription_FWD_DEFINED__
    __IPropertyDescription_FWD_DEFINED__ equ <>
  endif
  ifndef __IPropertyDescription2_FWD_DEFINED__
    __IPropertyDescription2_FWD_DEFINED__ equ <>
  endif
  ifndef __IPropertyDescriptionAliasInfo_FWD_DEFINED__
    __IPropertyDescriptionAliasInfo_FWD_DEFINED__ equ <>
  endif
  ifndef __IPropertyDescriptionSearchInfo_FWD_DEFINED__
    __IPropertyDescriptionSearchInfo_FWD_DEFINED__ equ <>
  endif
  ifndef __IPropertyDescriptionRelatedPropertyInfo_FWD_DEFINED__
    __IPropertyDescriptionRelatedPropertyInfo_FWD_DEFINED__ equ <>
  endif
  ifndef __IPropertySystem_FWD_DEFINED__
    __IPropertySystem_FWD_DEFINED__ equ <>
  endif
  ifndef __IPropertyDescriptionList_FWD_DEFINED__
    __IPropertyDescriptionList_FWD_DEFINED__ equ <>
  endif
  ifndef __IPropertyStoreFactory_FWD_DEFINED__
    __IPropertyStoreFactory_FWD_DEFINED__ equ <>
  endif
  ifndef __IDelayedPropertyStoreFactory_FWD_DEFINED__
    __IDelayedPropertyStoreFactory_FWD_DEFINED__ equ <>
  endif
  ifndef __IPersistSerializedPropStorage_FWD_DEFINED__
    __IPersistSerializedPropStorage_FWD_DEFINED__ equ <>
  endif
  ifndef __IPersistSerializedPropStorage2_FWD_DEFINED__
    __IPersistSerializedPropStorage2_FWD_DEFINED__ equ <>
  endif
  ifndef __IPropertySystemChangeNotify_FWD_DEFINED__
    __IPropertySystemChangeNotify_FWD_DEFINED__ equ <>
  endif
  ifndef __ICreateObject_FWD_DEFINED__
    __ICreateObject_FWD_DEFINED__ equ <>
  endif
  ifndef __InMemoryPropertyStore_FWD_DEFINED__
    __InMemoryPropertyStore_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __InMemoryPropertyStoreMarshalByValue_FWD_DEFINED__
    __InMemoryPropertyStoreMarshalByValue_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __PropertySystem_FWD_DEFINED__
    __PropertySystem_FWD_DEFINED__ equ <>
    ;[...]
  endif
  include objidl.inc
  include oleidl.inc
  include ocidl.inc
  include shtypes.inc
  include StructuredQueryCondition.inc
  ;[...]
  include winapifamily.inc
  ifndef PSSTDAPI
    if Defined(_PROPSYS_)
      PSSTDAPI equ <STDAPI>
      PSSTDAPI_ macro type_
        exitm <STDAPI_(type_)>
      endm
    else
      ifndef PSSTDAPI
      PSSTDAPI equ <EXTERN_C DECLSPEC_IMPORT HRESULT STDAPICALLTYPE>
      endif
      PSSTDAPI_ macro type_
        exitm <EXTERN_C DECLSPEC_IMPORT type_ STDAPICALLTYPE>
      endm
    endif
  endif
  ;[...]
  include propkeydef.inc
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    ifndef _MSC_EXTENSIONS
    endif
    externdef __MIDL_itf_propsys_0000_0000_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_propsys_0000_0000_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IInitializeWithFile_INTERFACE_DEFINED__
      __IInitializeWithFile_INTERFACE_DEFINED__ equ <>
      externdef IID_IInitializeWithFile:IID
      ;[...]
      COM_INTERFACE_BEG IInitializeWithFile, IUnknown, <b7d14566-0509-4cce-a71f-0a554233bd9b>
        COM_MTD_STD Initialize, LPCWSTR, DWORD
      COM_INTERFACE_END
    endif
    ifndef __IInitializeWithStream_INTERFACE_DEFINED__
      __IInitializeWithStream_INTERFACE_DEFINED__ equ <>
      externdef IID_IInitializeWithStream:IID
      ;[...]
      COM_INTERFACE_BEG IInitializeWithStream, IUnknown, <b824b49d-22ac-4161-ac8a-9916e8fa3f7f>
        COM_MTD_STD Initialize, ptr IStream, DWORD
      COM_INTERFACE_END
      @ProtoOnce IInitializeWithStream_RemoteInitialize_Proxy, <WIN_STD_CALL_CONV :ptr IInitializeWithStream, :ptr IStream, :DWORD>
      @ProtoOnce IInitializeWithStream_RemoteInitialize_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_GAMES)
    externdef __MIDL_itf_propsys_0000_0002_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_propsys_0000_0002_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IPropertyStore_INTERFACE_DEFINED__
      __IPropertyStore_INTERFACE_DEFINED__ equ <>
      externdef IID_IPropertyStore:IID
      ;[...]
      COM_INTERFACE_BEG IPropertyStore, IUnknown, <886d8eeb-8cf2-4446-8d02-cdba1dbdcf99>
        COM_MTD_STD GetCount, ptr DWORD
        COM_MTD_STD GetAt, DWORD, ptr PROPERTYKEY
        COM_MTD_STD GetValue, REFPROPERTYKEY, ptr PROPVARIANT
        COM_MTD_STD SetValue, REFPROPERTYKEY, REFPROPVARIANT
        COM_MTD_STD Commit
      COM_INTERFACE_END
    endif
    LPPROPERTYSTORE typedef ptr IPropertyStore
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP)
    @DefProto DllImport, PropVariantToWinRTPropertyValue, WIN_STD_CALL_CONV,, <:REFPROPVARIANT, :REFIID, :ptr ptr>, 12
    @DefProto DllImport, WinRTPropertyValueToPropVariant, WIN_STD_CALL_CONV,, <:ptr IUnknown, :ptr PROPVARIANT>, 8
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    externdef __MIDL_itf_propsys_0000_0003_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_propsys_0000_0003_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __INamedPropertyStore_INTERFACE_DEFINED__
      __INamedPropertyStore_INTERFACE_DEFINED__ equ <>
      externdef IID_INamedPropertyStore:IID
      ;[...]
      COM_INTERFACE_BEG INamedPropertyStore, IUnknown, <71604b0f-97b0-4764-8577-2f13e98a1422>
        COM_MTD_STD GetNamedValue, LPCWSTR, ptr PROPVARIANT
        COM_MTD_STD SetNamedValue, LPCWSTR, REFPROPVARIANT
        COM_MTD_STD GetNameCount, ptr DWORD
        COM_MTD_STD GetNameAt, DWORD, ptr BSTR
      COM_INTERFACE_END
    endif
    GETPROPERTYSTOREFLAGS typedef SDWORD
    GPS_DEFAULT equ 0
    GPS_HANDLERPROPERTIESONLY equ 1h
    GPS_READWRITE equ 2h
    GPS_TEMPORARY equ 4h
    GPS_FASTPROPERTIESONLY equ 8h
    GPS_OPENSLOWITEM equ 10h
    GPS_DELAYCREATION equ 20h
    GPS_BESTEFFORT equ 40h
    GPS_NO_OPLOCK equ 80h
    GPS_PREFERQUERYPROPERTIES equ 100h
    GPS_EXTRINSICPROPERTIES equ 200h
    GPS_EXTRINSICPROPERTIESONLY equ 400h
    GPS_VOLATILEPROPERTIES equ 800h
    GPS_VOLATILEPROPERTIESONLY equ 1000h
    GPS_MASK_VALID equ 1fffh

    DEFINE_ENUM_FLAG_OPERATORS(GETPROPERTYSTOREFLAGS)
    externdef __MIDL_itf_propsys_0000_0004_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_propsys_0000_0004_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IObjectWithPropertyKey_INTERFACE_DEFINED__
      __IObjectWithPropertyKey_INTERFACE_DEFINED__ equ <>
      externdef IID_IObjectWithPropertyKey:IID
      ;[...]
      COM_INTERFACE_BEG IObjectWithPropertyKey, IUnknown, <fc0ca0a7-c316-4fd2-9031-3e628e6d4f23>
        COM_MTD_STD SetPropertyKey, REFPROPERTYKEY
        COM_MTD_STD GetPropertyKey, ptr PROPERTYKEY
      COM_INTERFACE_END
    endif
    PKA_FLAGS typedef SDWORD
    PKA_SET equ 0
    PKA_APPEND equ (PKA_SET + 1)
    PKA_DELETE equ (PKA_APPEND + 1)

    externdef __MIDL_itf_propsys_0000_0005_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_propsys_0000_0005_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IPropertyChange_INTERFACE_DEFINED__
      __IPropertyChange_INTERFACE_DEFINED__ equ <>
      externdef IID_IPropertyChange:IID
      ;[...]
      COM_INTERFACE_BEG IPropertyChange, IObjectWithPropertyKey, <f917bc8a-1bba-4478-a245-1bde03eb9431>
        COM_MTD_STD ApplyToPropVariant, REFPROPVARIANT, ptr PROPVARIANT
      COM_INTERFACE_END
    endif
    ifndef __IPropertyChangeArray_INTERFACE_DEFINED__
      __IPropertyChangeArray_INTERFACE_DEFINED__ equ <>
      externdef IID_IPropertyChangeArray:IID
      ;[...]
      COM_INTERFACE_BEG IPropertyChangeArray, IUnknown, <380f5cad-1b5e-42f2-805d-637fd392d31e>
        COM_MTD_STD GetCount, ptr UINT
        COM_MTD_STD GetAt, UINT, REFIID, ptr ptr
        COM_MTD_STD InsertAt, UINT, ptr IPropertyChange
        COM_MTD_STD Append, ptr IPropertyChange
        COM_MTD_STD AppendOrReplace, ptr IPropertyChange
        COM_MTD_STD RemoveAt, UINT
        COM_MTD_STD IsKeyInArray, REFPROPERTYKEY
      COM_INTERFACE_END
    endif
    ifndef __IPropertyStoreCapabilities_INTERFACE_DEFINED__
      __IPropertyStoreCapabilities_INTERFACE_DEFINED__ equ <>
      externdef IID_IPropertyStoreCapabilities:IID
      ;[...]
      COM_INTERFACE_BEG IPropertyStoreCapabilities, IUnknown, <c8e2d566-186e-4d49-bf41-6909ead56acc>
        COM_MTD_STD IsPropertyWritable, REFPROPERTYKEY
      COM_INTERFACE_END
    endif
    ifndef __IPropertyStoreCache_INTERFACE_DEFINED__
      __IPropertyStoreCache_INTERFACE_DEFINED__ equ <>
      PSC_STATE typedef SDWORD
      PSC_NORMAL equ 0
      PSC_NOTINSOURCE equ 1
      PSC_DIRTY equ 2
      PSC_READONLY equ 3

      externdef IID_IPropertyStoreCache:IID
      ;[...]
      COM_INTERFACE_BEG IPropertyStoreCache, IPropertyStore, <3017056d-9a91-4e90-937d-746c72abbf4f>
        COM_MTD_STD GetState, REFPROPERTYKEY, ptr PSC_STATE
        COM_MTD_STD GetValueAndState, REFPROPERTYKEY, ptr PROPVARIANT, ptr PSC_STATE
        COM_MTD_STD SetState, REFPROPERTYKEY, PSC_STATE
        COM_MTD_STD SetValueAndState, REFPROPERTYKEY, ptr PROPVARIANT, PSC_STATE
      COM_INTERFACE_END
    endif
    ifndef __IPropertyEnumType_INTERFACE_DEFINED__
      __IPropertyEnumType_INTERFACE_DEFINED__ equ <>
      PROPENUMTYPE typedef SDWORD
      PET_DISCRETEVALUE equ 0
      PET_RANGEDVALUE equ 1
      PET_DEFAULTVALUE equ 2
      PET_ENDRANGE equ 3

      externdef IID_IPropertyEnumType:IID
      ;[...]
      COM_INTERFACE_BEG IPropertyEnumType, IUnknown, <11e1fbf9-2d56-4a6b-8db3-7cd193a471f2>
        COM_MTD_STD GetEnumType, ptr PROPENUMTYPE
        COM_MTD_STD GetValue, ptr PROPVARIANT
        COM_MTD_STD GetRangeMinValue, ptr PROPVARIANT
        COM_MTD_STD GetRangeSetValue, ptr PROPVARIANT
        COM_MTD_STD GetDisplayText, ptr LPWSTR
      COM_INTERFACE_END
    endif
    ifndef __IPropertyEnumType2_INTERFACE_DEFINED__
      __IPropertyEnumType2_INTERFACE_DEFINED__ equ <>
      externdef IID_IPropertyEnumType2:IID
      ;[...]
      COM_INTERFACE_BEG IPropertyEnumType2, IPropertyEnumType, <9b6e051c-5ddd-4321-9070-fe2acb55e794>
        COM_MTD_STD GetImageReference, ptr LPWSTR
      COM_INTERFACE_END
    endif
    ifndef __IPropertyEnumTypeList_INTERFACE_DEFINED__
      __IPropertyEnumTypeList_INTERFACE_DEFINED__ equ <>
      externdef IID_IPropertyEnumTypeList:IID
      ;[...]
      COM_INTERFACE_BEG IPropertyEnumTypeList, IUnknown, <a99400f4-3d84-4557-94ba-1242fb2cc9a6>
        COM_MTD_STD GetCount, ptr UINT
        COM_MTD_STD GetAt, UINT, REFIID, ptr ptr
        COM_MTD_STD GetConditionAt, UINT, REFIID, ptr ptr
        COM_MTD_STD FindMatchingIndex, REFPROPVARIANT, ptr UINT
      COM_INTERFACE_END
    endif
    ifndef __IPropertyDescription_INTERFACE_DEFINED__
      __IPropertyDescription_INTERFACE_DEFINED__ equ <>
      PROPDESC_TYPE_FLAGS typedef SDWORD
      PDTF_DEFAULT equ 0
      PDTF_MULTIPLEVALUES equ 1h
      PDTF_ISINNATE equ 2h
      PDTF_ISGROUP equ 4h
      PDTF_CANGROUPBY equ 8h
      PDTF_CANSTACKBY equ 10h
      PDTF_ISTREEPROPERTY equ 20h
      PDTF_INCLUDEINFULLTEXTQUERY equ 40h
      PDTF_ISVIEWABLE equ 80h
      PDTF_ISQUERYABLE equ 100h
      PDTF_CANBEPURGED equ 200h
      PDTF_SEARCHRAWVALUE equ 400h
      PDTF_DONTCOERCEEMPTYSTRINGS equ 800h
      PDTF_ALWAYSINSUPPLEMENTALSTORE equ 1000h
      PDTF_ISSYSTEMPROPERTY equ 80000000h
      PDTF_MASK_ALL equ 80001fffh

      DEFINE_ENUM_FLAG_OPERATORS(PROPDESC_TYPE_FLAGS)
      PROPDESC_VIEW_FLAGS typedef SDWORD
      PDVF_DEFAULT equ 0
      PDVF_CENTERALIGN equ 1h
      PDVF_RIGHTALIGN equ 2h
      PDVF_BEGINNEWGROUP equ 4h
      PDVF_FILLAREA equ 8h
      PDVF_SORTDESCENDING equ 10h
      PDVF_SHOWONLYIFPRESENT equ 20h
      PDVF_SHOWBYDEFAULT equ 40h
      PDVF_SHOWINPRIMARYLIST equ 80h
      PDVF_SHOWINSECONDARYLIST equ 100h
      PDVF_HIDELABEL equ 200h
      PDVF_HIDDEN equ 800h
      PDVF_CANWRAP equ 1000h
      PDVF_MASK_ALL equ 1bffh

      DEFINE_ENUM_FLAG_OPERATORS(PROPDESC_VIEW_FLAGS)
      PROPDESC_DISPLAYTYPE typedef SDWORD
      PDDT_STRING equ 0
      PDDT_NUMBER equ 1
      PDDT_BOOLEAN equ 2
      PDDT_DATETIME equ 3
      PDDT_ENUMERATED equ 4

      PROPDESC_GROUPING_RANGE typedef SDWORD
      PDGR_DISCRETE equ 0
      PDGR_ALPHANUMERIC equ 1
      PDGR_SIZE equ 2
      PDGR_DYNAMIC equ 3
      PDGR_DATE equ 4
      PDGR_PERCENT equ 5
      PDGR_ENUMERATED equ 6

      PROPDESC_FORMAT_FLAGS typedef SDWORD
      PDFF_DEFAULT equ 0
      PDFF_PREFIXNAME equ 1h
      PDFF_FILENAME equ 2h
      PDFF_ALWAYSKB equ 4h
      PDFF_RESERVED_RIGHTTOLEFT equ 8h
      PDFF_SHORTTIME equ 10h
      PDFF_LONGTIME equ 20h
      PDFF_HIDETIME equ 40h
      PDFF_SHORTDATE equ 80h
      PDFF_LONGDATE equ 100h
      PDFF_HIDEDATE equ 200h
      PDFF_RELATIVEDATE equ 400h
      PDFF_USEEDITINVITATION equ 800h
      PDFF_READONLY equ 1000h
      PDFF_NOAUTOREADINGORDER equ 2000h

      PDFF_PREFERFRIENDLY equ static_cast lt PROPDESC_FORMAT_FLAGS gt (10000000h)
      DEFINE_ENUM_FLAG_OPERATORS(PROPDESC_FORMAT_FLAGS)
      PROPDESC_SORTDESCRIPTION typedef SDWORD
      PDSD_GENERAL equ 0
      PDSD_A_Z equ 1
      PDSD_LOWEST_HIGHEST equ 2
      PDSD_SMALLEST_BIGGEST equ 3
      PDSD_OLDEST_NEWEST equ 4

      PROPDESC_RELATIVEDESCRIPTION_TYPE typedef SDWORD
      PDRDT_GENERAL equ 0
      PDRDT_DATE equ 1
      PDRDT_SIZE equ 2
      PDRDT_COUNT equ 3
      PDRDT_REVISION equ 4
      PDRDT_LENGTH equ 5
      PDRDT_DURATION equ 6
      PDRDT_SPEED equ 7
      PDRDT_RATE equ 8
      PDRDT_RATING equ 9
      PDRDT_PRIORITY equ 10

      PROPDESC_AGGREGATION_TYPE typedef SDWORD
      PDAT_DEFAULT equ 0
      PDAT_FIRST equ 1
      PDAT_SUM equ 2
      PDAT_AVERAGE equ 3
      PDAT_DATERANGE equ 4
      PDAT_UNION equ 5
      PDAT_MAX equ 6
      PDAT_MIN equ 7

      PROPDESC_CONDITION_TYPE typedef SDWORD
      PDCOT_NONE equ 0
      PDCOT_STRING equ 1
      PDCOT_SIZE equ 2
      PDCOT_DATETIME equ 3
      PDCOT_BOOLEAN equ 4
      PDCOT_NUMBER equ 5

      externdef IID_IPropertyDescription:IID
      ;[...]
      COM_INTERFACE_BEG IPropertyDescription, IUnknown, <6f79d558-3e96-4549-a1d1-7d75d2288814>
        COM_MTD_STD GetPropertyKey, ptr PROPERTYKEY
        COM_MTD_STD GetCanonicalName, ptr LPWSTR
        COM_MTD_STD GetPropertyType, ptr VARTYPE
        COM_MTD_STD GetDisplayName, ptr LPWSTR
        COM_MTD_STD GetEditInvitation, ptr LPWSTR
        COM_MTD_STD GetTypeFlags, PROPDESC_TYPE_FLAGS, ptr PROPDESC_TYPE_FLAGS
        COM_MTD_STD GetViewFlags, ptr PROPDESC_VIEW_FLAGS
        COM_MTD_STD GetDefaultColumnWidth, ptr UINT
        COM_MTD_STD GetDisplayType, ptr PROPDESC_DISPLAYTYPE
        COM_MTD_STD GetColumnState, ptr SHCOLSTATEF
        COM_MTD_STD GetGroupingRange, ptr PROPDESC_GROUPING_RANGE
        COM_MTD_STD GetRelativeDescriptionType, ptr PROPDESC_RELATIVEDESCRIPTION_TYPE
        COM_MTD_STD GetRelativeDescription, REFPROPVARIANT, REFPROPVARIANT, ptr LPWSTR, ptr LPWSTR
        COM_MTD_STD GetSortDescription, ptr PROPDESC_SORTDESCRIPTION
        COM_MTD_STD GetSortDescriptionLabel, BOOL, ptr LPWSTR
        COM_MTD_STD GetAggregationType, ptr PROPDESC_AGGREGATION_TYPE
        COM_MTD_STD GetConditionType, ptr PROPDESC_CONDITION_TYPE, ptr CONDITION_OPERATION
        COM_MTD_STD GetEnumTypeList, REFIID, ptr ptr
        COM_MTD_STD CoerceToCanonicalValue, ptr PROPVARIANT
        COM_MTD_STD FormatForDisplay, REFPROPVARIANT, PROPDESC_FORMAT_FLAGS, ptr LPWSTR
        COM_MTD_STD IsValueCanonical, REFPROPVARIANT
      COM_INTERFACE_END
      @ProtoOnce IPropertyDescription_RemoteCoerceToCanonicalValue_Proxy, <WIN_STD_CALL_CONV :ptr IPropertyDescription, :REFPROPVARIANT, :ptr PROPVARIANT>
      @ProtoOnce IPropertyDescription_RemoteCoerceToCanonicalValue_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
    ifndef __IPropertyDescription2_INTERFACE_DEFINED__
      __IPropertyDescription2_INTERFACE_DEFINED__ equ <>
      externdef IID_IPropertyDescription2:IID
      ;[...]
      COM_INTERFACE_BEG IPropertyDescription2, IPropertyDescription, <57d2eded-5062-400e-b107-5dae79fe57a6>
        COM_MTD_STD GetImageReferenceForValue, REFPROPVARIANT, ptr LPWSTR
      COM_INTERFACE_END
    endif
    ifndef __IPropertyDescriptionAliasInfo_INTERFACE_DEFINED__
      __IPropertyDescriptionAliasInfo_INTERFACE_DEFINED__ equ <>
      externdef IID_IPropertyDescriptionAliasInfo:IID
      ;[...]
      COM_INTERFACE_BEG IPropertyDescriptionAliasInfo, IPropertyDescription, <f67104fc-2af9-46fd-b32d-243c1404f3d1>
        COM_MTD_STD GetSortByAlias, REFIID, ptr ptr
        COM_MTD_STD GetAdditionalSortByAliases, REFIID, ptr ptr
      COM_INTERFACE_END
    endif
    ifndef __IPropertyDescriptionSearchInfo_INTERFACE_DEFINED__
      __IPropertyDescriptionSearchInfo_INTERFACE_DEFINED__ equ <>
      PROPDESC_SEARCHINFO_FLAGS typedef SDWORD
      PDSIF_DEFAULT equ 0
      PDSIF_ININVERTEDINDEX equ 1h
      PDSIF_ISCOLUMN equ 2h
      PDSIF_ISCOLUMNSPARSE equ 4h
      PDSIF_ALWAYSINCLUDE equ 8h
      PDSIF_USEFORTYPEAHEAD equ 10h

      DEFINE_ENUM_FLAG_OPERATORS(PROPDESC_SEARCHINFO_FLAGS)
      PROPDESC_COLUMNINDEX_TYPE typedef SDWORD
      PDCIT_NONE equ 0
      PDCIT_ONDISK equ 1
      PDCIT_INMEMORY equ 2
      PDCIT_ONDEMAND equ 3
      PDCIT_ONDISKALL equ 4
      PDCIT_ONDISKVECTOR equ 5

      externdef IID_IPropertyDescriptionSearchInfo:IID
      ;[...]
      COM_INTERFACE_BEG IPropertyDescriptionSearchInfo, IPropertyDescription, <078f91bd-29a2-440f-924e-46a291524520>
        COM_MTD_STD GetSearchInfoFlags, ptr PROPDESC_SEARCHINFO_FLAGS
        COM_MTD_STD GetColumnIndexType, ptr PROPDESC_COLUMNINDEX_TYPE
        COM_MTD_STD GetProjectionString, ptr LPWSTR
        COM_MTD_STD GetMaxSize, ptr UINT
      COM_INTERFACE_END
    endif
    ifndef __IPropertyDescriptionRelatedPropertyInfo_INTERFACE_DEFINED__
      __IPropertyDescriptionRelatedPropertyInfo_INTERFACE_DEFINED__ equ <>
      externdef IID_IPropertyDescriptionRelatedPropertyInfo:IID
      ;[...]
      COM_INTERFACE_BEG IPropertyDescriptionRelatedPropertyInfo, IPropertyDescription, <507393f4-2a3d-4a60-b59e-d9c75716c2dd>
        COM_MTD_STD GetRelatedProperty, LPCWSTR, REFIID, ptr ptr
      COM_INTERFACE_END
    endif
    PROPDESC_ENUMFILTER typedef SDWORD
    PDEF_ALL equ 0
    PDEF_SYSTEM equ 1
    PDEF_NONSYSTEM equ 2
    PDEF_VIEWABLE equ 3
    PDEF_QUERYABLE equ 4
    PDEF_INFULLTEXTQUERY equ 5
    PDEF_COLUMN equ 6

    externdef __MIDL_itf_propsys_0000_0017_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_propsys_0000_0017_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IPropertySystem_INTERFACE_DEFINED__
      __IPropertySystem_INTERFACE_DEFINED__ equ <>
      externdef IID_IPropertySystem:IID
      ;[...]
      COM_INTERFACE_BEG IPropertySystem, IUnknown, <ca724e8a-c3e6-442b-88a4-6fb0db8035a3>
        COM_MTD_STD GetPropertyDescription, REFPROPERTYKEY, REFIID, ptr ptr
        COM_MTD_STD GetPropertyDescriptionByName, LPCWSTR, REFIID, ptr ptr
        COM_MTD_STD GetPropertyDescriptionListFromString, LPCWSTR, REFIID, ptr ptr
        COM_MTD_STD EnumeratePropertyDescriptions, PROPDESC_ENUMFILTER, REFIID, ptr ptr
        COM_MTD_STD FormatForDisplay, REFPROPERTYKEY, REFPROPVARIANT, PROPDESC_FORMAT_FLAGS, LPWSTR, DWORD
        COM_MTD_STD FormatForDisplayAlloc, REFPROPERTYKEY, REFPROPVARIANT, PROPDESC_FORMAT_FLAGS, ptr LPWSTR
        COM_MTD_STD RegisterPropertySchema, LPCWSTR
        COM_MTD_STD UnregisterPropertySchema, LPCWSTR
        COM_MTD_STD RefreshPropertySchema
      COM_INTERFACE_END
    endif
    ifndef __IPropertyDescriptionList_INTERFACE_DEFINED__
      __IPropertyDescriptionList_INTERFACE_DEFINED__ equ <>
      externdef IID_IPropertyDescriptionList:IID
      ;[...]
      COM_INTERFACE_BEG IPropertyDescriptionList, IUnknown, <1f9fc1d0-c39b-4b26-817f-011967d3440e>
        COM_MTD_STD GetCount, ptr UINT
        COM_MTD_STD GetAt, UINT, REFIID, ptr ptr
      COM_INTERFACE_END
    endif
    ifndef __IPropertyStoreFactory_INTERFACE_DEFINED__
      __IPropertyStoreFactory_INTERFACE_DEFINED__ equ <>
      externdef IID_IPropertyStoreFactory:IID
      ;[...]
      COM_INTERFACE_BEG IPropertyStoreFactory, IUnknown, <bc110b6d-57e8-4148-a9c6-91015ab2f3a5>
        COM_MTD_STD GetPropertyStore, GETPROPERTYSTOREFLAGS, ptr IUnknown, REFIID, ptr ptr
        COM_MTD_STD GetPropertyStoreForKeys, ptr PROPERTYKEY, UINT, GETPROPERTYSTOREFLAGS, REFIID, ptr ptr
      COM_INTERFACE_END
    endif
    ifndef __IDelayedPropertyStoreFactory_INTERFACE_DEFINED__
      __IDelayedPropertyStoreFactory_INTERFACE_DEFINED__ equ <>
      externdef IID_IDelayedPropertyStoreFactory:IID
      ;[...]
      COM_INTERFACE_BEG IDelayedPropertyStoreFactory, IPropertyStoreFactory, <40d4577f-e237-4bdb-bd69-58f089431b6a>
        COM_MTD_STD GetDelayedPropertyStore, GETPROPERTYSTOREFLAGS, DWORD, REFIID, ptr ptr
      COM_INTERFACE_END
    endif
    _PERSIST_SPROPSTORE_FLAGS typedef SDWORD
    FPSPS_DEFAULT equ 0
    FPSPS_READONLY equ 1h
    FPSPS_TREAT_NEW_VALUES_AS_DIRTY equ 2h

    PERSIST_SPROPSTORE_FLAGS typedef SDWORD
    ;SERIALIZEDPROPSTORAGE typedef tagSERIALIZEDPROPSTORAGE (written after tagSERIALIZEDPROPSTORAGE)
    PUSERIALIZEDPROPSTORAGE typedef ptr SERIALIZEDPROPSTORAGE
    PCUSERIALIZEDPROPSTORAGE typedef ptr SERIALIZEDPROPSTORAGE
    externdef __MIDL_itf_propsys_0000_0021_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_propsys_0000_0021_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IPersistSerializedPropStorage_INTERFACE_DEFINED__
      __IPersistSerializedPropStorage_INTERFACE_DEFINED__ equ <>
      externdef IID_IPersistSerializedPropStorage:IID
      ;[...]
      COM_INTERFACE_BEG IPersistSerializedPropStorage, IUnknown, <e318ad57-0aa0-450f-aca5-6fab7103d917>
        COM_MTD_STD SetFlags, PERSIST_SPROPSTORE_FLAGS
        COM_MTD_STD SetPropertyStorage, PCUSERIALIZEDPROPSTORAGE, DWORD
        COM_MTD_STD GetPropertyStorage, ptr ptr SERIALIZEDPROPSTORAGE, ptr DWORD
      COM_INTERFACE_END
    endif
    ifndef __IPersistSerializedPropStorage2_INTERFACE_DEFINED__
      __IPersistSerializedPropStorage2_INTERFACE_DEFINED__ equ <>
      externdef IID_IPersistSerializedPropStorage2:IID
      ;[...]
      COM_INTERFACE_BEG IPersistSerializedPropStorage2, IPersistSerializedPropStorage, <77effa68-4f98-4366-ba72-573b3d880571>
        COM_MTD_STD GetPropertyStorageSize, ptr DWORD
        COM_MTD_STD GetPropertyStorageBuffer, ptr SERIALIZEDPROPSTORAGE, DWORD, ptr DWORD
      COM_INTERFACE_END
    endif
    ifndef __IPropertySystemChangeNotify_INTERFACE_DEFINED__
      __IPropertySystemChangeNotify_INTERFACE_DEFINED__ equ <>
      externdef IID_IPropertySystemChangeNotify:IID
      ;[...]
      COM_INTERFACE_BEG IPropertySystemChangeNotify, IUnknown, <fa955fd9-38be-4879-a6ce-824cf52d609f>
        COM_MTD_STD SchemaRefreshed
      COM_INTERFACE_END
    endif
    ifndef __ICreateObject_INTERFACE_DEFINED__
      __ICreateObject_INTERFACE_DEFINED__ equ <>
      externdef IID_ICreateObject:IID
      ;[...]
      COM_INTERFACE_BEG ICreateObject, IUnknown, <75121952-e0d0-43e5-9380-1d80483acf72>
        COM_MTD_STD CreateObject, REFCLSID, ptr IUnknown, REFIID, ptr ptr
      COM_INTERFACE_END
    endif
    @DefProto DllImport, PSFormatForDisplay, WIN_STD_CALL_CONV,, <:REFPROPERTYKEY, :REFPROPVARIANT, :PROPDESC_FORMAT_FLAGS, :LPWSTR, :DWORD>, 20
    @DefProto DllImport, PSFormatForDisplayAlloc, WIN_STD_CALL_CONV,, <:REFPROPERTYKEY, :REFPROPVARIANT, :PROPDESC_FORMAT_FLAGS, :ptr PWSTR>, 16
    @DefProto DllImport, PSFormatPropertyValue, WIN_STD_CALL_CONV,, <:ptr IPropertyStore, :ptr IPropertyDescription, :PROPDESC_FORMAT_FLAGS, :ptr LPWSTR>, 16
    @DefProto DllImport, PSGetImageReferenceForValue, WIN_STD_CALL_CONV,, <:REFPROPERTYKEY, :REFPROPVARIANT, :ptr PWSTR>, 12
    PKEY_PIDSTR_MAX equ 10
    GUIDSTRING_MAX equ (1 + 8 + 1 + 4 + 1 + 4 + 1 + 4 + 1 + 12 + 1 + 1)
    PKEYSTR_MAX equ (GUIDSTRING_MAX + 1 + PKEY_PIDSTR_MAX)
    @DefProto DllImport, PSStringFromPropertyKey, WIN_STD_CALL_CONV,, <:REFPROPERTYKEY, :LPWSTR, :UINT>, 12
    @DefProto DllImport, PSPropertyKeyFromString, WIN_STD_CALL_CONV,, <:LPCWSTR, :ptr PROPERTYKEY>, 8
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP)
    @DefProto DllImport, PSCreateMemoryPropertyStore, WIN_STD_CALL_CONV,, <:REFIID, :ptr ptr>, 8
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    @DefProto DllImport, PSCreateDelayedMultiplexPropertyStore, WIN_STD_CALL_CONV,, <:GETPROPERTYSTOREFLAGS, :ptr IDelayedPropertyStoreFactory, :ptr DWORD, :DWORD, :REFIID, :ptr ptr>, 24
    @DefProto DllImport, PSCreateMultiplexPropertyStore, WIN_STD_CALL_CONV,, <:ptr ptr IUnknown, :DWORD, :REFIID, :ptr ptr>, 16
    @DefProto DllImport, PSCreatePropertyChangeArray, WIN_STD_CALL_CONV,, <:ptr PROPERTYKEY, :ptr PKA_FLAGS, :ptr PROPVARIANT, :UINT, :REFIID, :ptr ptr>, 24
    @DefProto DllImport, PSCreateSimplePropertyChange, WIN_STD_CALL_CONV,, <:PKA_FLAGS, :REFPROPERTYKEY, :REFPROPVARIANT, :REFIID, :ptr ptr>, 20
    @DefProto DllImport, PSGetPropertyDescription, WIN_STD_CALL_CONV,, <:REFPROPERTYKEY, :REFIID, :ptr ptr>, 12
    @DefProto DllImport, PSGetPropertyDescriptionByName, WIN_STD_CALL_CONV,, <:LPCWSTR, :REFIID, :ptr ptr>, 12
    @DefProto DllImport, PSLookupPropertyHandlerCLSID, WIN_STD_CALL_CONV,, <:PCWSTR, :ptr CLSID>, 8
    @DefProto DllImport, PSGetItemPropertyHandler, WIN_STD_CALL_CONV,, <:ptr IUnknown, :BOOL, :REFIID, :ptr ptr>, 16
    @DefProto DllImport, PSGetItemPropertyHandlerWithCreateObject, WIN_STD_CALL_CONV,, <:ptr IUnknown, :BOOL, :ptr IUnknown, :REFIID, :ptr ptr>, 20
    @DefProto DllImport, PSGetPropertyValue, WIN_STD_CALL_CONV,, <:ptr IPropertyStore, :ptr IPropertyDescription, :ptr PROPVARIANT>, 12
    @DefProto DllImport, PSSetPropertyValue, WIN_STD_CALL_CONV,, <:ptr IPropertyStore, :ptr IPropertyDescription, :REFPROPVARIANT>, 12
    @DefProto DllImport, PSRegisterPropertySchema, WIN_STD_CALL_CONV,, <:PCWSTR>, 4
    @DefProto DllImport, PSUnregisterPropertySchema, WIN_STD_CALL_CONV,, <:PCWSTR>, 4
    @DefProto DllImport, PSRefreshPropertySchema, WIN_STD_CALL_CONV,, <>, 0
    @DefProto DllImport, PSEnumeratePropertyDescriptions, WIN_STD_CALL_CONV,, <:PROPDESC_ENUMFILTER, :REFIID, :ptr ptr>, 12
    @DefProto DllImport, PSGetPropertyKeyFromName, WIN_STD_CALL_CONV,, <:PCWSTR, :ptr PROPERTYKEY>, 8
    @DefProto DllImport, PSGetNameFromPropertyKey, WIN_STD_CALL_CONV,, <:REFPROPERTYKEY, :ptr PWSTR>, 8
    @DefProto DllImport, PSCoerceToCanonicalValue, WIN_STD_CALL_CONV,, <:REFPROPERTYKEY, :ptr PROPVARIANT>, 8
    @DefProto DllImport, PSGetPropertyDescriptionListFromString, WIN_STD_CALL_CONV,, <:LPCWSTR, :REFIID, :ptr ptr>, 12
    @DefProto DllImport, PSCreatePropertyStoreFromPropertySetStorage, WIN_STD_CALL_CONV,, <:ptr IPropertySetStorage, :DWORD, :REFIID, :ptr ptr>, 16
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP)
    @DefProto DllImport, PSCreatePropertyStoreFromObject, WIN_STD_CALL_CONV,, <:ptr IUnknown, :DWORD, :REFIID, :ptr ptr>, 16
    @DefProto DllImport, PSCreateAdapterFromPropertyStore, WIN_STD_CALL_CONV,, <:ptr IPropertyStore, :REFIID, :ptr ptr>, 12
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    @DefProto DllImport, PSGetPropertySystem, WIN_STD_CALL_CONV,, <:REFIID, :ptr ptr>, 8
    @DefProto DllImport, PSGetPropertyFromPropertyStorage, WIN_STD_CALL_CONV,, <:PCUSERIALIZEDPROPSTORAGE, :DWORD, :REFPROPERTYKEY, :ptr PROPVARIANT>, 16
    @DefProto DllImport, PSGetNamedPropertyFromPropertyStorage, WIN_STD_CALL_CONV,, <:PCUSERIALIZEDPROPSTORAGE, :DWORD, :LPCWSTR, :ptr PROPVARIANT>, 16
    @DefProto DllImport, PSPropertyBag_ReadType, WIN_STD_CALL_CONV,, <:ptr IPropertyBag, :LPCWSTR, :ptr VARIANT, :VARTYPE>, 16
    @DefProto DllImport, PSPropertyBag_ReadStr, WIN_STD_CALL_CONV,, <:ptr IPropertyBag, :LPCWSTR, :LPWSTR, :SDWORD>, 16
    @DefProto DllImport, PSPropertyBag_ReadStrAlloc, WIN_STD_CALL_CONV,, <:ptr IPropertyBag, :LPCWSTR, :ptr PWSTR>, 12
    @DefProto DllImport, PSPropertyBag_ReadBSTR, WIN_STD_CALL_CONV,, <:ptr IPropertyBag, :LPCWSTR, :ptr BSTR>, 12
    @DefProto DllImport, PSPropertyBag_WriteStr, WIN_STD_CALL_CONV,, <:ptr IPropertyBag, :LPCWSTR, :LPCWSTR>, 12
    @DefProto DllImport, PSPropertyBag_WriteBSTR, WIN_STD_CALL_CONV,, <:ptr IPropertyBag, :LPCWSTR, :BSTR>, 12
    @DefProto DllImport, PSPropertyBag_ReadInt, WIN_STD_CALL_CONV,, <:ptr IPropertyBag, :LPCWSTR, :ptr INT_>, 12
    @DefProto DllImport, PSPropertyBag_WriteInt, WIN_STD_CALL_CONV,, <:ptr IPropertyBag, :LPCWSTR, :INT_>, 12
    @DefProto DllImport, PSPropertyBag_ReadSHORT, WIN_STD_CALL_CONV,, <:ptr IPropertyBag, :LPCWSTR, :ptr SHORT_>, 12
    @DefProto DllImport, PSPropertyBag_WriteSHORT, WIN_STD_CALL_CONV,, <:ptr IPropertyBag, :LPCWSTR, :SHORT_>, 12
    @DefProto DllImport, PSPropertyBag_ReadLONG, WIN_STD_CALL_CONV,, <:ptr IPropertyBag, :LPCWSTR, :ptr LONG>, 12
    @DefProto DllImport, PSPropertyBag_WriteLONG, WIN_STD_CALL_CONV,, <:ptr IPropertyBag, :LPCWSTR, :LONG>, 12
    @DefProto DllImport, PSPropertyBag_ReadDWORD, WIN_STD_CALL_CONV,, <:ptr IPropertyBag, :LPCWSTR, :ptr DWORD>, 12
    @DefProto DllImport, PSPropertyBag_WriteDWORD, WIN_STD_CALL_CONV,, <:ptr IPropertyBag, :LPCWSTR, :DWORD>, 12
    @DefProto DllImport, PSPropertyBag_ReadBOOL, WIN_STD_CALL_CONV,, <:ptr IPropertyBag, :LPCWSTR, :ptr BOOL>, 12
    @DefProto DllImport, PSPropertyBag_WriteBOOL, WIN_STD_CALL_CONV,, <:ptr IPropertyBag, :LPCWSTR, :BOOL>, 12
    @DefProto DllImport, PSPropertyBag_ReadPOINTL, WIN_STD_CALL_CONV,, <:ptr IPropertyBag, :LPCWSTR, :ptr POINTL>, 12
    @DefProto DllImport, PSPropertyBag_WritePOINTL, WIN_STD_CALL_CONV,, <:ptr IPropertyBag, :LPCWSTR, :ptr POINTL>, 12
    @DefProto DllImport, PSPropertyBag_ReadPOINTS, WIN_STD_CALL_CONV,, <:ptr IPropertyBag, :LPCWSTR, :ptr POINTS>, 12
    @DefProto DllImport, PSPropertyBag_WritePOINTS, WIN_STD_CALL_CONV,, <:ptr IPropertyBag, :LPCWSTR, :ptr POINTS>, 12
    @DefProto DllImport, PSPropertyBag_ReadRECTL, WIN_STD_CALL_CONV,, <:ptr IPropertyBag, :LPCWSTR, :ptr RECTL>, 12
    @DefProto DllImport, PSPropertyBag_WriteRECTL, WIN_STD_CALL_CONV,, <:ptr IPropertyBag, :LPCWSTR, :ptr RECTL>, 12
    @DefProto DllImport, PSPropertyBag_ReadStream, WIN_STD_CALL_CONV,, <:ptr IPropertyBag, :LPCWSTR, :ptr ptr IStream>, 12
    @DefProto DllImport, PSPropertyBag_WriteStream, WIN_STD_CALL_CONV,, <:ptr IPropertyBag, :LPCWSTR, :ptr IStream>, 12
    @DefProto DllImport, PSPropertyBag_Delete, WIN_STD_CALL_CONV,, <:ptr IPropertyBag, :LPCWSTR>, 8
    @DefProto DllImport, PSPropertyBag_ReadULONGLONG, WIN_STD_CALL_CONV,, <:ptr IPropertyBag, :LPCWSTR, :ptr ULONGLONG>, 12
    @DefProto DllImport, PSPropertyBag_WriteULONGLONG, WIN_STD_CALL_CONV,, <:ptr IPropertyBag, :LPCWSTR, :ULONGLONG>, 16
    @DefProto DllImport, PSPropertyBag_ReadUnknown, WIN_STD_CALL_CONV,, <:ptr IPropertyBag, :LPCWSTR, :REFIID, :ptr ptr>, 16
    @DefProto DllImport, PSPropertyBag_WriteUnknown, WIN_STD_CALL_CONV,, <:ptr IPropertyBag, :LPCWSTR, :ptr IUnknown>, 12
    @DefProto DllImport, PSPropertyBag_ReadGUID, WIN_STD_CALL_CONV,, <:ptr IPropertyBag, :LPCWSTR, :ptr GUID>, 12
    @DefProto DllImport, PSPropertyBag_WriteGUID, WIN_STD_CALL_CONV,, <:ptr IPropertyBag, :LPCWSTR, :ptr GUID>, 12
    @DefProto DllImport, PSPropertyBag_ReadPropertyKey, WIN_STD_CALL_CONV,, <:ptr IPropertyBag, :LPCWSTR, :ptr PROPERTYKEY>, 12
    @DefProto DllImport, PSPropertyBag_WritePropertyKey, WIN_STD_CALL_CONV,, <:ptr IPropertyBag, :LPCWSTR, :REFPROPERTYKEY>, 12
    externdef __MIDL_itf_propsys_0000_0025_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_propsys_0000_0025_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __PropSysObjects_LIBRARY_DEFINED__
      __PropSysObjects_LIBRARY_DEFINED__ equ <>
      externdef LIBID_PropSysObjects:IID
      externdef CLSID_InMemoryPropertyStore:CLSID
      ;[...]
      externdef CLSID_InMemoryPropertyStoreMarshalByValue:CLSID
      externdef CLSID_PropertySystem:CLSID
    endif
  endif
  externdef __MIDL_itf_propsys_0000_0026_v0_0_c_ifspec:RPC_IF_HANDLE
  externdef __MIDL_itf_propsys_0000_0026_v0_0_s_ifspec:RPC_IF_HANDLE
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
  @ProtoOnce IInitializeWithStream_Initialize_Proxy, <WIN_STD_CALL_CONV :ptr IInitializeWithStream, :ptr IStream, :DWORD>
  @ProtoOnce IInitializeWithStream_Initialize_Stub, <WIN_STD_CALL_CONV :ptr IInitializeWithStream, :ptr IStream, :DWORD>
  @ProtoOnce IPropertyDescription_CoerceToCanonicalValue_Proxy, <WIN_STD_CALL_CONV :ptr IPropertyDescription, :ptr PROPVARIANT>
  @ProtoOnce IPropertyDescription_CoerceToCanonicalValue_Stub, <WIN_STD_CALL_CONV :ptr IPropertyDescription, :REFPROPVARIANT, :ptr PROPVARIANT>
  ;[...]
endif
