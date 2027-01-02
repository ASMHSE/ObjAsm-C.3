;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 16:42:51
;(C) G. Friedrich April 2024
;Source file: z:\tmp\run\old\ce\header\10.0.22000.0\um\ocidl.h
;             Created on (UTC) 11/09/2021 17:33:06
;             Last modified on (UTC) 11/09/2021 17:33:06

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
ifndef __ocidl_h__
  __ocidl_h__ equ <>
  ifndef DECLSPEC_XFGVIRT
    ;[...]
    DECLSPEC_XFGVIRT macro base, func
      exitm <>
    endm
  endif
  ifndef __IEnumConnections_FWD_DEFINED__
    __IEnumConnections_FWD_DEFINED__ equ <>
  endif
  ifndef __IConnectionPoint_FWD_DEFINED__
    __IConnectionPoint_FWD_DEFINED__ equ <>
  endif
  ifndef __IEnumConnectionPoints_FWD_DEFINED__
    __IEnumConnectionPoints_FWD_DEFINED__ equ <>
  endif
  ifndef __IConnectionPointContainer_FWD_DEFINED__
    __IConnectionPointContainer_FWD_DEFINED__ equ <>
  endif
  ifndef __IClassFactory2_FWD_DEFINED__
    __IClassFactory2_FWD_DEFINED__ equ <>
  endif
  ifndef __IProvideClassInfo_FWD_DEFINED__
    __IProvideClassInfo_FWD_DEFINED__ equ <>
  endif
  ifndef __IProvideClassInfo2_FWD_DEFINED__
    __IProvideClassInfo2_FWD_DEFINED__ equ <>
  endif
  ifndef __IProvideMultipleClassInfo_FWD_DEFINED__
    __IProvideMultipleClassInfo_FWD_DEFINED__ equ <>
  endif
  ifndef __IOleControl_FWD_DEFINED__
    __IOleControl_FWD_DEFINED__ equ <>
  endif
  ifndef __IOleControlSite_FWD_DEFINED__
    __IOleControlSite_FWD_DEFINED__ equ <>
  endif
  ifndef __IPropertyPage_FWD_DEFINED__
    __IPropertyPage_FWD_DEFINED__ equ <>
  endif
  ifndef __IPropertyPage2_FWD_DEFINED__
    __IPropertyPage2_FWD_DEFINED__ equ <>
  endif
  ifndef __IPropertyPageSite_FWD_DEFINED__
    __IPropertyPageSite_FWD_DEFINED__ equ <>
  endif
  ifndef __IPropertyNotifySink_FWD_DEFINED__
    __IPropertyNotifySink_FWD_DEFINED__ equ <>
  endif
  ifndef __ISpecifyPropertyPages_FWD_DEFINED__
    __ISpecifyPropertyPages_FWD_DEFINED__ equ <>
  endif
  ifndef __IPersistMemory_FWD_DEFINED__
    __IPersistMemory_FWD_DEFINED__ equ <>
  endif
  ifndef __IPersistStreamInit_FWD_DEFINED__
    __IPersistStreamInit_FWD_DEFINED__ equ <>
  endif
  ifndef __IPersistPropertyBag_FWD_DEFINED__
    __IPersistPropertyBag_FWD_DEFINED__ equ <>
  endif
  ifndef __ISimpleFrameSite_FWD_DEFINED__
    __ISimpleFrameSite_FWD_DEFINED__ equ <>
  endif
  ifndef __IFont_FWD_DEFINED__
    __IFont_FWD_DEFINED__ equ <>
  endif
  ifndef __IPicture_FWD_DEFINED__
    __IPicture_FWD_DEFINED__ equ <>
  endif
  ifndef __IPicture2_FWD_DEFINED__
    __IPicture2_FWD_DEFINED__ equ <>
  endif
  ifndef __IFontEventsDisp_FWD_DEFINED__
    __IFontEventsDisp_FWD_DEFINED__ equ <>
  endif
  ifndef __IFontDisp_FWD_DEFINED__
    __IFontDisp_FWD_DEFINED__ equ <>
  endif
  ifndef __IPictureDisp_FWD_DEFINED__
    __IPictureDisp_FWD_DEFINED__ equ <>
  endif
  ifndef __IOleInPlaceObjectWindowless_FWD_DEFINED__
    __IOleInPlaceObjectWindowless_FWD_DEFINED__ equ <>
  endif
  ifndef __IOleInPlaceSiteEx_FWD_DEFINED__
    __IOleInPlaceSiteEx_FWD_DEFINED__ equ <>
  endif
  ifndef __IOleInPlaceSiteWindowless_FWD_DEFINED__
    __IOleInPlaceSiteWindowless_FWD_DEFINED__ equ <>
  endif
  ifndef __IViewObjectEx_FWD_DEFINED__
    __IViewObjectEx_FWD_DEFINED__ equ <>
  endif
  ifndef __IOleUndoUnit_FWD_DEFINED__
    __IOleUndoUnit_FWD_DEFINED__ equ <>
  endif
  ifndef __IOleParentUndoUnit_FWD_DEFINED__
    __IOleParentUndoUnit_FWD_DEFINED__ equ <>
  endif
  ifndef __IEnumOleUndoUnits_FWD_DEFINED__
    __IEnumOleUndoUnits_FWD_DEFINED__ equ <>
  endif
  ifndef __IOleUndoManager_FWD_DEFINED__
    __IOleUndoManager_FWD_DEFINED__ equ <>
  endif
  ifndef __IPointerInactive_FWD_DEFINED__
    __IPointerInactive_FWD_DEFINED__ equ <>
  endif
  ifndef __IObjectWithSite_FWD_DEFINED__
    __IObjectWithSite_FWD_DEFINED__ equ <>
  endif
  ifndef __IPerPropertyBrowsing_FWD_DEFINED__
    __IPerPropertyBrowsing_FWD_DEFINED__ equ <>
  endif
  ifndef __IPropertyBag2_FWD_DEFINED__
    __IPropertyBag2_FWD_DEFINED__ equ <>
  endif
  ifndef __IPersistPropertyBag2_FWD_DEFINED__
    __IPersistPropertyBag2_FWD_DEFINED__ equ <>
  endif
  ifndef __IAdviseSinkEx_FWD_DEFINED__
    __IAdviseSinkEx_FWD_DEFINED__ equ <>
  endif
  ifndef __IQuickActivate_FWD_DEFINED__
    __IQuickActivate_FWD_DEFINED__ equ <>
  endif
  include oleidl.inc
  include oaidl.inc
  include servprov.inc
  include urlmon.inc
  ;[...]
  include winapifamily.inc
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM)
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    externdef __MIDL_itf_ocidl_0000_0000_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_ocidl_0000_0000_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IOleControlTypes_INTERFACE_DEFINED__
      __IOleControlTypes_INTERFACE_DEFINED__ equ <>
      UASFLAGS typedef SDWORD
      UAS_NORMAL equ 0
      UAS_BLOCKED equ 1h
      UAS_NOPARENTENABLE equ 2h
      UAS_MASK equ 3h
      tagUASFLAGS typedef UASFLAGS

      READYSTATE typedef SDWORD
      READYSTATE_UNINITIALIZED equ 0
      READYSTATE_LOADING equ 1
      READYSTATE_LOADED equ 2
      READYSTATE_INTERACTIVE equ 3
      READYSTATE_COMPLETE equ 4
      tagREADYSTATE typedef READYSTATE

      externdef IOleControlTypes_v1_0_c_ifspec:RPC_IF_HANDLE
      externdef IOleControlTypes_v1_0_s_ifspec:RPC_IF_HANDLE
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    externdef __MIDL_itf_ocidl_0000_0001_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_ocidl_0000_0001_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IEnumConnections_INTERFACE_DEFINED__
      __IEnumConnections_INTERFACE_DEFINED__ equ <>
      PENUMCONNECTIONS typedef ptr IEnumConnections
      LPENUMCONNECTIONS typedef ptr IEnumConnections
      CONNECTDATA struct
        pUnk POINTER ?
        dwCookie DWORD ?
      CONNECTDATA ends
      tagCONNECTDATA typedef CONNECTDATA
      PCONNECTDATA typedef ptr CONNECTDATA
      LPCONNECTDATA typedef ptr CONNECTDATA
      externdef IID_IEnumConnections:IID
      ;[...]
      COM_INTERFACE_BEG IEnumConnections, IUnknown, <B196B287-BAB4-101A-B69C-00AA00341D07>
        COM_MTD_STD Next, ULONG, LPCONNECTDATA, ptr ULONG
        COM_MTD_STD Skip, ULONG
        COM_MTD_STD Reset
        COM_MTD_STD Clone, ptr ptr IEnumConnections
      COM_INTERFACE_END
      @ProtoOnce IEnumConnections_RemoteNext_Proxy, <WIN_STD_CALL_CONV :ptr IEnumConnections, :ULONG, :LPCONNECTDATA, :ptr ULONG>
      @ProtoOnce IEnumConnections_RemoteNext_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
    ifndef __IConnectionPoint_INTERFACE_DEFINED__
      __IConnectionPoint_INTERFACE_DEFINED__ equ <>
      PCONNECTIONPOINT typedef ptr IConnectionPoint
      LPCONNECTIONPOINT typedef ptr IConnectionPoint
      externdef IID_IConnectionPoint:IID
      ;[...]
      COM_INTERFACE_BEG IConnectionPoint, IUnknown, <B196B286-BAB4-101A-B69C-00AA00341D07>
        COM_MTD_STD GetConnectionInterface, ptr IID
        COM_MTD_STD GetConnectionPointContainer, ptr ptr IConnectionPointContainer
        COM_MTD_STD Advise, ptr IUnknown, ptr DWORD
        COM_MTD_STD Unadvise, DWORD
        COM_MTD_STD EnumConnections, ptr ptr IEnumConnections
      COM_INTERFACE_END
    endif
    ifndef __IEnumConnectionPoints_INTERFACE_DEFINED__
      __IEnumConnectionPoints_INTERFACE_DEFINED__ equ <>
      PENUMCONNECTIONPOINTS typedef ptr IEnumConnectionPoints
      LPENUMCONNECTIONPOINTS typedef ptr IEnumConnectionPoints
      externdef IID_IEnumConnectionPoints:IID
      ;[...]
      COM_INTERFACE_BEG IEnumConnectionPoints, IUnknown, <B196B285-BAB4-101A-B69C-00AA00341D07>
        COM_MTD_STD Next, ULONG, ptr LPCONNECTIONPOINT, ptr ULONG
        COM_MTD_STD Skip, ULONG
        COM_MTD_STD Reset
        COM_MTD_STD Clone, ptr ptr IEnumConnectionPoints
      COM_INTERFACE_END
      @ProtoOnce IEnumConnectionPoints_RemoteNext_Proxy, <WIN_STD_CALL_CONV :ptr IEnumConnectionPoints, :ULONG, :ptr LPCONNECTIONPOINT, :ptr ULONG>
      @ProtoOnce IEnumConnectionPoints_RemoteNext_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
    ifndef __IConnectionPointContainer_INTERFACE_DEFINED__
      __IConnectionPointContainer_INTERFACE_DEFINED__ equ <>
      PCONNECTIONPOINTCONTAINER typedef ptr IConnectionPointContainer
      LPCONNECTIONPOINTCONTAINER typedef ptr IConnectionPointContainer
      externdef IID_IConnectionPointContainer:IID
      ;[...]
      COM_INTERFACE_BEG IConnectionPointContainer, IUnknown, <B196B284-BAB4-101A-B69C-00AA00341D07>
        COM_MTD_STD EnumConnectionPoints, ptr ptr IEnumConnectionPoints
        COM_MTD_STD FindConnectionPoint, REFIID, ptr ptr IConnectionPoint
      COM_INTERFACE_END
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    externdef __MIDL_itf_ocidl_0000_0005_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_ocidl_0000_0005_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IClassFactory2_INTERFACE_DEFINED__
      __IClassFactory2_INTERFACE_DEFINED__ equ <>
      LPCLASSFACTORY2 typedef ptr IClassFactory2
      LICINFO struct
        cbLicInfo LONG ?
        fRuntimeKeyAvail BOOL ?
        fLicVerified BOOL ?
      LICINFO ends
      tagLICINFO typedef LICINFO
      LPLICINFO typedef ptr LICINFO
      externdef IID_IClassFactory2:IID
      ;[...]
      COM_INTERFACE_BEG IClassFactory2, IClassFactory, <B196B28F-BAB4-101A-B69C-00AA00341D07>
        COM_MTD_STD GetLicInfo, ptr LICINFO
        COM_MTD_STD RequestLicKey, DWORD, ptr BSTR
        COM_MTD_STD CreateInstanceLic, ptr IUnknown, ptr IUnknown, REFIID, BSTR, ptr PVOID
      COM_INTERFACE_END
      @ProtoOnce IClassFactory2_RemoteCreateInstanceLic_Proxy, <WIN_STD_CALL_CONV :ptr IClassFactory2, :REFIID, :BSTR, :ptr ptr IUnknown>
      @ProtoOnce IClassFactory2_RemoteCreateInstanceLic_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
    ifndef __IProvideClassInfo_INTERFACE_DEFINED__
      __IProvideClassInfo_INTERFACE_DEFINED__ equ <>
      LPPROVIDECLASSINFO typedef ptr IProvideClassInfo
      externdef IID_IProvideClassInfo:IID
      ;[...]
      COM_INTERFACE_BEG IProvideClassInfo, IUnknown, <B196B283-BAB4-101A-B69C-00AA00341D07>
        COM_MTD_STD GetClassInfo, ptr ptr ITypeInfo
      COM_INTERFACE_END
    endif
    ifndef __IProvideClassInfo2_INTERFACE_DEFINED__
      __IProvideClassInfo2_INTERFACE_DEFINED__ equ <>
      LPPROVIDECLASSINFO2 typedef ptr IProvideClassInfo2
      GUIDKIND typedef SDWORD
      GUIDKIND_DEFAULT_SOURCE_DISP_IID equ 1
      tagGUIDKIND typedef GUIDKIND

      externdef IID_IProvideClassInfo2:IID
      ;[...]
      COM_INTERFACE_BEG IProvideClassInfo2, IProvideClassInfo, <A6BC3AC0-DBAA-11CE-9DE3-00AA004BB851>
        COM_MTD_STD GetGUID, DWORD, ptr GUID
      COM_INTERFACE_END
    endif
    ifndef __IProvideMultipleClassInfo_INTERFACE_DEFINED__
      __IProvideMultipleClassInfo_INTERFACE_DEFINED__ equ <>
      MULTICLASSINFO_GETTYPEINFO equ 00000001h
      MULTICLASSINFO_GETNUMRESERVEDDISPIDS equ 00000002h
      MULTICLASSINFO_GETIIDPRIMARY equ 00000004h
      MULTICLASSINFO_GETIIDSOURCE equ 00000008h
      TIFLAGS_EXTENDDISPATCHONLY equ 00000001h
      LPPROVIDEMULTIPLECLASSINFO typedef ptr IProvideMultipleClassInfo
      externdef IID_IProvideMultipleClassInfo:IID
      ;[...]
      COM_INTERFACE_BEG IProvideMultipleClassInfo, IProvideClassInfo2, <A7ABA9C1-8983-11cf-8F20-00805F2CD064>
        COM_MTD_STD GetMultiTypeInfoCount, ptr ULONG
        COM_MTD_STD GetInfoOfIndex, ULONG, DWORD, ptr ptr ITypeInfo, ptr DWORD, ptr ULONG, ptr IID, ptr IID
      COM_INTERFACE_END
    endif
    ifndef __IOleControl_INTERFACE_DEFINED__
      __IOleControl_INTERFACE_DEFINED__ equ <>
      LPOLECONTROL typedef ptr IOleControl
      CONTROLINFO struct
        cb ULONG ?
        hAccel HACCEL ?
        cAccel USHORT ?
        dwFlags DWORD ?
      CONTROLINFO ends
      tagCONTROLINFO typedef CONTROLINFO
      LPCONTROLINFO typedef ptr CONTROLINFO
      CTRLINFO typedef SDWORD
      CTRLINFO_EATS_RETURN equ 1
      CTRLINFO_EATS_ESCAPE equ 2
      tagCTRLINFO typedef CTRLINFO

      externdef IID_IOleControl:IID
      ;[...]
      COM_INTERFACE_BEG IOleControl, IUnknown, <B196B288-BAB4-101A-B69C-00AA00341D07>
        COM_MTD_STD GetControlInfo, ptr CONTROLINFO
        COM_MTD_STD OnMnemonic, ptr MSG
        COM_MTD_STD OnAmbientPropertyChange, DISPID
        COM_MTD_STD FreezeEvents, BOOL
      COM_INTERFACE_END
    endif
    ifndef __IOleControlSite_INTERFACE_DEFINED__
      __IOleControlSite_INTERFACE_DEFINED__ equ <>
      LPOLECONTROLSITE typedef ptr IOleControlSite
      POINTF struct
        x FLOAT ?
        y FLOAT ?
      POINTF ends
      tagPOINTF typedef POINTF
      LPPOINTF typedef ptr POINTF
      XFORMCOORDS typedef SDWORD
      XFORMCOORDS_POSITION equ 1h
      XFORMCOORDS_SIZE equ 2h
      XFORMCOORDS_HIMETRICTOCONTAINER equ 4h
      XFORMCOORDS_CONTAINERTOHIMETRIC equ 8h
      XFORMCOORDS_EVENTCOMPAT equ 10h
      tagXFORMCOORDS typedef XFORMCOORDS

      externdef IID_IOleControlSite:IID
      ;[...]
      COM_INTERFACE_BEG IOleControlSite, IUnknown, <B196B289-BAB4-101A-B69C-00AA00341D07>
        COM_MTD_STD OnControlInfoChanged
        COM_MTD_STD LockInPlaceActive, BOOL
        COM_MTD_STD GetExtendedControl, ptr ptr IDispatch
        COM_MTD_STD TransformCoords, ptr POINTL, ptr POINTF, DWORD
        COM_MTD_STD TranslateAccelerator, ptr MSG, DWORD
        COM_MTD_STD OnFocus, BOOL
        COM_MTD_STD ShowPropertyFrame
      COM_INTERFACE_END
    endif
    ifndef __IPropertyPage_INTERFACE_DEFINED__
      __IPropertyPage_INTERFACE_DEFINED__ equ <>
      LPPROPERTYPAGE typedef ptr IPropertyPage
      PROPPAGEINFO struct
        cb ULONG ?
        pszTitle LPOLESTR ?
        size_ SIZE_ <>
        pszDocString LPOLESTR ?
        pszHelpFile LPOLESTR ?
        dwHelpContext DWORD ?
      PROPPAGEINFO ends
      tagPROPPAGEINFO typedef PROPPAGEINFO
      LPPROPPAGEINFO typedef ptr PROPPAGEINFO
      externdef IID_IPropertyPage:IID
      ;[...]
      COM_INTERFACE_BEG IPropertyPage, IUnknown, <B196B28D-BAB4-101A-B69C-00AA00341D07>
        COM_MTD_STD SetPageSite, ptr IPropertyPageSite
        COM_MTD_STD Activate, HWND, LPCRECT, BOOL
        COM_MTD_STD Deactivate
        COM_MTD_STD GetPageInfo, ptr PROPPAGEINFO
        COM_MTD_STD SetObjects, ULONG, ptr ptr IUnknown
        COM_MTD_STD Show, UINT
        COM_MTD_STD Move, LPCRECT
        COM_MTD_STD IsPageDirty
        COM_MTD_STD Apply
        COM_MTD_STD Help, LPCOLESTR
        COM_MTD_STD TranslateAccelerator, ptr MSG
      COM_INTERFACE_END
    endif
    ifndef __IPropertyPage2_INTERFACE_DEFINED__
      __IPropertyPage2_INTERFACE_DEFINED__ equ <>
      LPPROPERTYPAGE2 typedef ptr IPropertyPage2
      externdef IID_IPropertyPage2:IID
      ;[...]
      COM_INTERFACE_BEG IPropertyPage2, IPropertyPage, <01E44665-24AC-101B-84ED-08002B2EC713>
        COM_MTD_STD EditProperty, DISPID
      COM_INTERFACE_END
    endif
    ifndef __IPropertyPageSite_INTERFACE_DEFINED__
      __IPropertyPageSite_INTERFACE_DEFINED__ equ <>
      LPPROPERTYPAGESITE typedef ptr IPropertyPageSite
      PROPPAGESTATUS typedef SDWORD
      PROPPAGESTATUS_DIRTY equ 1h
      PROPPAGESTATUS_VALIDATE equ 2h
      PROPPAGESTATUS_CLEAN equ 4h
      tagPROPPAGESTATUS typedef PROPPAGESTATUS

      externdef IID_IPropertyPageSite:IID
      ;[...]
      COM_INTERFACE_BEG IPropertyPageSite, IUnknown, <B196B28C-BAB4-101A-B69C-00AA00341D07>
        COM_MTD_STD OnStatusChange, DWORD
        COM_MTD_STD GetLocaleID, ptr LCID
        COM_MTD_STD GetPageContainer, ptr ptr IUnknown
        COM_MTD_STD TranslateAccelerator, ptr MSG
      COM_INTERFACE_END
    endif
    ifndef __IPropertyNotifySink_INTERFACE_DEFINED__
      __IPropertyNotifySink_INTERFACE_DEFINED__ equ <>
      LPPROPERTYNOTIFYSINK typedef ptr IPropertyNotifySink
      externdef IID_IPropertyNotifySink:IID
      ;[...]
      COM_INTERFACE_BEG IPropertyNotifySink, IUnknown, <9BFBBC02-EFF1-101A-84ED-00AA00341D07>
        COM_MTD_STD OnChanged, DISPID
        COM_MTD_STD OnRequestEdit, DISPID
      COM_INTERFACE_END
    endif
    ifndef __ISpecifyPropertyPages_INTERFACE_DEFINED__
      __ISpecifyPropertyPages_INTERFACE_DEFINED__ equ <>
      LPSPECIFYPROPERTYPAGES typedef ptr ISpecifyPropertyPages
      CAUUID struct
        cElems ULONG ?
        pElems POINTER ?
      CAUUID ends
      tagCAUUID typedef CAUUID
      LPCAUUID typedef ptr CAUUID
      externdef IID_ISpecifyPropertyPages:IID
      ;[...]
      COM_INTERFACE_BEG ISpecifyPropertyPages, IUnknown, <B196B28B-BAB4-101A-B69C-00AA00341D07>
        COM_MTD_STD GetPages, ptr CAUUID
      COM_INTERFACE_END
    endif
    ifndef __IPersistMemory_INTERFACE_DEFINED__
      __IPersistMemory_INTERFACE_DEFINED__ equ <>
      LPPERSISTMEMORY typedef ptr IPersistMemory
      externdef IID_IPersistMemory:IID
      ;[...]
      COM_INTERFACE_BEG IPersistMemory, IPersist, <BD1AE5E0-A6AE-11CE-BD37-504200C10000>
        COM_MTD_STD IsDirty
        COM_MTD_STD Load, LPVOID, ULONG
        COM_MTD_STD Save, LPVOID, BOOL, ULONG
        COM_MTD_STD GetSizeMax, ptr ULONG
        COM_MTD_STD InitNew
      COM_INTERFACE_END
      @ProtoOnce IPersistMemory_RemoteLoad_Proxy, <WIN_STD_CALL_CONV :ptr IPersistMemory, :ptr BYTE, :ULONG>
      @ProtoOnce IPersistMemory_RemoteLoad_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce IPersistMemory_RemoteSave_Proxy, <WIN_STD_CALL_CONV :ptr IPersistMemory, :ptr BYTE, :BOOL, :ULONG>
      @ProtoOnce IPersistMemory_RemoteSave_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
    ifndef __IPersistStreamInit_INTERFACE_DEFINED__
      __IPersistStreamInit_INTERFACE_DEFINED__ equ <>
      LPPERSISTSTREAMINIT typedef ptr IPersistStreamInit
      externdef IID_IPersistStreamInit:IID
      ;[...]
      COM_INTERFACE_BEG IPersistStreamInit, IPersist, <7FD52380-4E07-101B-AE2D-08002B2EC713>
        COM_MTD_STD IsDirty
        COM_MTD_STD Load, LPSTREAM
        COM_MTD_STD Save, LPSTREAM, BOOL
        COM_MTD_STD GetSizeMax, ptr ULARGE_INTEGER
        COM_MTD_STD InitNew
      COM_INTERFACE_END
    endif
    ifndef __IPersistPropertyBag_INTERFACE_DEFINED__
      __IPersistPropertyBag_INTERFACE_DEFINED__ equ <>
      LPPERSISTPROPERTYBAG typedef ptr IPersistPropertyBag
      externdef IID_IPersistPropertyBag:IID
      ;[...]
      COM_INTERFACE_BEG IPersistPropertyBag, IPersist, <37D84F60-42CB-11CE-8135-00AA004BB851>
        COM_MTD_STD InitNew
        COM_MTD_STD Load, ptr IPropertyBag, ptr IErrorLog
        COM_MTD_STD Save, ptr IPropertyBag, BOOL, BOOL
      COM_INTERFACE_END
    endif
    ifndef __ISimpleFrameSite_INTERFACE_DEFINED__
      __ISimpleFrameSite_INTERFACE_DEFINED__ equ <>
      LPSIMPLEFRAMESITE typedef ptr ISimpleFrameSite
      externdef IID_ISimpleFrameSite:IID
      ;[...]
      COM_INTERFACE_BEG ISimpleFrameSite, IUnknown, <742B0E01-14E6-101B-914E-00AA00300CAB>
        COM_MTD_STD PreMessageFilter, HWND, UINT, WPARAM, LPARAM, ptr LRESULT, ptr DWORD
        COM_MTD_STD PostMessageFilter, HWND, UINT, WPARAM, LPARAM, ptr LRESULT, DWORD
      COM_INTERFACE_END
    endif
    ifndef __IFont_INTERFACE_DEFINED__
      __IFont_INTERFACE_DEFINED__ equ <>
      LPFONT typedef ptr IFont
      if (Defined(_WIN32) or Defined(_WIN64)) and  not Defined(OLE2ANSI)
        TEXTMETRICOLE typedef TEXTMETRICW
      else
        TEXTMETRICOLE typedef TEXTMETRIC
      endif
      LPTEXTMETRICOLE typedef ptr TEXTMETRICOLE
      externdef IID_IFont:IID
      ;[...]
      COM_INTERFACE_BEG IFont, IUnknown, <BEF6E002-A874-101A-8BBA-00AA00300CAB>
        COM_MTD_STD get_Name, ptr BSTR
        COM_MTD_STD put_Name, BSTR
        COM_MTD_STD get_Size, ptr CY
        COM_MTD_STD put_Size, CY
        COM_MTD_STD get_Bold, ptr BOOL
        COM_MTD_STD put_Bold, BOOL
        COM_MTD_STD get_Italic, ptr BOOL
        COM_MTD_STD put_Italic, BOOL
        COM_MTD_STD get_Underline, ptr BOOL
        COM_MTD_STD put_Underline, BOOL
        COM_MTD_STD get_Strikethrough, ptr BOOL
        COM_MTD_STD put_Strikethrough, BOOL
        COM_MTD_STD get_Weight, ptr SHORT_
        COM_MTD_STD put_Weight, SHORT_
        COM_MTD_STD get_Charset, ptr SHORT_
        COM_MTD_STD put_Charset, SHORT_
        COM_MTD_STD get_hFont, ptr HFONT
        COM_MTD_STD Clone, ptr ptr IFont
        COM_MTD_STD IsEqual, ptr IFont
        COM_MTD_STD SetRatio, LONG, LONG
        COM_MTD_STD QueryTextMetrics, ptr TEXTMETRICOLE
        COM_MTD_STD AddRefHfont, HFONT
        COM_MTD_STD ReleaseHfont, HFONT
        COM_MTD_STD SetHdc, HDC
      COM_INTERFACE_END
    endif
    ifndef __IPicture_INTERFACE_DEFINED__
      __IPicture_INTERFACE_DEFINED__ equ <>
      LPPICTURE typedef ptr IPicture
      PICTUREATTRIBUTES typedef SDWORD
      PICTURE_SCALABLE equ 1h
      PICTURE_TRANSPARENT equ 2h
      tagPictureAttributes typedef PICTUREATTRIBUTES

      DECLSPEC_UUID("66504313-BE0F-101A-8BBB-00AA00300CAB")
      OLE_HANDLE typedef UINT
      DECLSPEC_UUID("66504306-BE0F-101A-8BBB-00AA00300CAB")
      OLE_XPOS_HIMETRIC typedef LONG
      DECLSPEC_UUID("66504307-BE0F-101A-8BBB-00AA00300CAB")
      OLE_YPOS_HIMETRIC typedef LONG
      DECLSPEC_UUID("66504308-BE0F-101A-8BBB-00AA00300CAB")
      OLE_XSIZE_HIMETRIC typedef LONG
      DECLSPEC_UUID("66504309-BE0F-101A-8BBB-00AA00300CAB")
      OLE_YSIZE_HIMETRIC typedef LONG
      externdef IID_IPicture:IID
      ;[...]
      COM_INTERFACE_BEG IPicture, IUnknown, <7BF80980-BF32-101A-8BBB-00AA00300CAB>
        COM_MTD_STD get_Handle, ptr OLE_HANDLE
        COM_MTD_STD get_hPal, ptr OLE_HANDLE
        COM_MTD_STD get_Type, ptr SHORT_
        COM_MTD_STD get_Width, ptr OLE_XSIZE_HIMETRIC
        COM_MTD_STD get_Height, ptr OLE_YSIZE_HIMETRIC
        COM_MTD_STD Render, HDC, LONG, LONG, LONG, LONG, OLE_XPOS_HIMETRIC, OLE_YPOS_HIMETRIC, OLE_XSIZE_HIMETRIC, OLE_YSIZE_HIMETRIC, LPCRECT
        COM_MTD_STD set_hPal, OLE_HANDLE
        COM_MTD_STD get_CurDC, ptr HDC
        COM_MTD_STD SelectPicture, HDC, ptr HDC, ptr OLE_HANDLE
        COM_MTD_STD get_KeepOriginalFormat, ptr BOOL
        COM_MTD_STD put_KeepOriginalFormat, BOOL
        COM_MTD_STD PictureChanged
        COM_MTD_STD SaveAsFile, LPSTREAM, BOOL, ptr LONG
        COM_MTD_STD get_Attributes, ptr DWORD
      COM_INTERFACE_END
    endif
    ifndef __IPicture2_INTERFACE_DEFINED__
      __IPicture2_INTERFACE_DEFINED__ equ <>
      LPPICTURE2 typedef ptr IPicture2
      HHANDLE typedef UINT_PTR
      externdef IID_IPicture2:IID
      ;[...]
      COM_INTERFACE_BEG IPicture2, IUnknown, <F5185DD8-2012-4b0b-AAD9-F052C6BD482B>
        COM_MTD_STD get_Handle, ptr HHANDLE
        COM_MTD_STD get_hPal, ptr HHANDLE
        COM_MTD_STD get_Type, ptr SHORT_
        COM_MTD_STD get_Width, ptr OLE_XSIZE_HIMETRIC
        COM_MTD_STD get_Height, ptr OLE_YSIZE_HIMETRIC
        COM_MTD_STD Render, HDC, LONG, LONG, LONG, LONG, OLE_XPOS_HIMETRIC, OLE_YPOS_HIMETRIC, OLE_XSIZE_HIMETRIC, OLE_YSIZE_HIMETRIC, LPCRECT
        COM_MTD_STD set_hPal, HHANDLE
        COM_MTD_STD get_CurDC, ptr HDC
        COM_MTD_STD SelectPicture, HDC, ptr HDC, ptr HHANDLE
        COM_MTD_STD get_KeepOriginalFormat, ptr BOOL
        COM_MTD_STD put_KeepOriginalFormat, BOOL
        COM_MTD_STD PictureChanged
        COM_MTD_STD SaveAsFile, LPSTREAM, BOOL, ptr LONG
        COM_MTD_STD get_Attributes, ptr DWORD
      COM_INTERFACE_END
    endif
    ifndef __IFontEventsDisp_INTERFACE_DEFINED__
      __IFontEventsDisp_INTERFACE_DEFINED__ equ <>
      LPFONTEVENTS typedef ptr IFontEventsDisp
      externdef IID_IFontEventsDisp:IID
      ;[...]
      COM_INTERFACE_BEG IFontEventsDisp, IDispatch, <4EF6100A-AF88-11D0-9846-00C04FC29993>
      COM_INTERFACE_END
    endif
    ifndef __IFontDisp_INTERFACE_DEFINED__
      __IFontDisp_INTERFACE_DEFINED__ equ <>
      LPFONTDISP typedef ptr IFontDisp
      externdef IID_IFontDisp:IID
      ;[...]
      COM_INTERFACE_BEG IFontDisp, IDispatch, <BEF6E003-A874-101A-8BBA-00AA00300CAB>
      COM_INTERFACE_END
    endif
    ifndef __IPictureDisp_INTERFACE_DEFINED__
      __IPictureDisp_INTERFACE_DEFINED__ equ <>
      LPPICTUREDISP typedef ptr IPictureDisp
      externdef IID_IPictureDisp:IID
      ;[...]
      COM_INTERFACE_BEG IPictureDisp, IDispatch, <7BF80981-BF32-101A-8BBB-00AA00300CAB>
      COM_INTERFACE_END
    endif
    ifndef __IOleInPlaceObjectWindowless_INTERFACE_DEFINED__
      __IOleInPlaceObjectWindowless_INTERFACE_DEFINED__ equ <>
      LPOLEINPLACEOBJECTWINDOWLESS typedef ptr IOleInPlaceObjectWindowless
      externdef IID_IOleInPlaceObjectWindowless:IID
      ;[...]
      COM_INTERFACE_BEG IOleInPlaceObjectWindowless, IOleInPlaceObject, <1C2056CC-5EF4-101B-8BC8-00AA003E3B29>
        COM_MTD_STD OnWindowMessage, UINT, WPARAM, LPARAM, ptr LRESULT
        COM_MTD_STD GetDropTarget, ptr ptr IDropTarget
      COM_INTERFACE_END
    endif
    ifndef __IOleInPlaceSiteEx_INTERFACE_DEFINED__
      __IOleInPlaceSiteEx_INTERFACE_DEFINED__ equ <>
      LPOLEINPLACESITEEX typedef ptr IOleInPlaceSiteEx
      ACTIVATEFLAGS typedef SDWORD
      ACTIVATE_WINDOWLESS equ 1
      tagACTIVATEFLAGS typedef ACTIVATEFLAGS

      externdef IID_IOleInPlaceSiteEx:IID
      ;[...]
      COM_INTERFACE_BEG IOleInPlaceSiteEx, IOleInPlaceSite, <9C2CAD80-3424-11CF-B670-00AA004CD6D8>
        COM_MTD_STD OnInPlaceActivateEx, ptr BOOL, DWORD
        COM_MTD_STD OnInPlaceDeactivateEx, BOOL
        COM_MTD_STD RequestUIActivate
      COM_INTERFACE_END
    endif
    ifndef __IOleInPlaceSiteWindowless_INTERFACE_DEFINED__
      __IOleInPlaceSiteWindowless_INTERFACE_DEFINED__ equ <>
      LPOLEINPLACESITEWINDOWLESS typedef ptr IOleInPlaceSiteWindowless
      OLEDCFLAGS typedef SDWORD
      OLEDC_NODRAW equ 1h
      OLEDC_PAINTBKGND equ 2h
      OLEDC_OFFSCREEN equ 4h
      tagOLEDCFLAGS typedef OLEDCFLAGS

      externdef IID_IOleInPlaceSiteWindowless:IID
      ;[...]
      COM_INTERFACE_BEG IOleInPlaceSiteWindowless, IOleInPlaceSiteEx, <922EADA0-3424-11CF-B670-00AA004CD6D8>
        COM_MTD_STD CanWindowlessActivate
        COM_MTD_STD GetCapture
        COM_MTD_STD SetCapture, BOOL
        COM_MTD_STD GetFocus
        COM_MTD_STD SetFocus, BOOL
        COM_MTD_STD GetDC, LPCRECT, DWORD, ptr HDC
        COM_MTD_STD ReleaseDC, HDC
        COM_MTD_STD InvalidateRect, LPCRECT, BOOL
        COM_MTD_STD InvalidateRgn, HRGN, BOOL
        COM_MTD_STD ScrollRect, INT_, INT_, LPCRECT, LPCRECT
        COM_MTD_STD AdjustRect, LPRECT
        COM_MTD_STD OnDefWindowMessage, UINT, WPARAM, LPARAM, ptr LRESULT
      COM_INTERFACE_END
    endif
    ifndef __IViewObjectEx_INTERFACE_DEFINED__
      __IViewObjectEx_INTERFACE_DEFINED__ equ <>
      LPVIEWOBJECTEX typedef ptr IViewObjectEx
      VIEWSTATUS typedef SDWORD
      VIEWSTATUS_OPAQUE equ 1
      VIEWSTATUS_SOLIDBKGND equ 2
      VIEWSTATUS_DVASPECTOPAQUE equ 4
      VIEWSTATUS_DVASPECTTRANSPARENT equ 8
      VIEWSTATUS_SURFACE equ 16
      VIEWSTATUS_3DSURFACE equ 32
      tagVIEWSTATUS typedef VIEWSTATUS

      HITRESULT typedef SDWORD
      HITRESULT_OUTSIDE equ 0
      HITRESULT_TRANSPARENT equ 1
      HITRESULT_CLOSE equ 2
      HITRESULT_HIT equ 3
      tagHITRESULT typedef HITRESULT

      DVASPECT2 typedef SDWORD
      DVASPECT_OPAQUE equ 16
      DVASPECT_TRANSPARENT equ 32
      tagDVASPECT2 typedef DVASPECT2

      DVEXTENTINFO struct
        cb ULONG ?
        dwExtentMode DWORD ?
        sizelProposed SIZEL <>
      DVEXTENTINFO ends
      tagExtentInfo typedef DVEXTENTINFO
      DVEXTENTMODE typedef SDWORD
      DVEXTENT_CONTENT equ 0
      DVEXTENT_INTEGRAL equ (DVEXTENT_CONTENT + 1)
      tagExtentMode typedef DVEXTENTMODE

      DVASPECTINFOFLAG typedef SDWORD
      DVASPECTINFOFLAG_CANOPTIMIZE equ 1
      tagAspectInfoFlag typedef DVASPECTINFOFLAG

      DVASPECTINFO struct
        cb ULONG ?
        dwFlags DWORD ?
      DVASPECTINFO ends
      tagAspectInfo typedef DVASPECTINFO
      externdef IID_IViewObjectEx:IID
      ;[...]
      COM_INTERFACE_BEG IViewObjectEx, IViewObject2, <3AF24292-0C96-11CE-A0CF-00AA00600AB8>
        COM_MTD_STD GetRect, DWORD, LPRECTL
        COM_MTD_STD GetViewStatus, ptr DWORD
        COM_MTD_STD QueryHitPoint, DWORD, LPCRECT, POINT, LONG, ptr DWORD
        COM_MTD_STD QueryHitRect, DWORD, LPCRECT, LPCRECT, LONG, ptr DWORD
        COM_MTD_STD GetNaturalExtent, DWORD, LONG, ptr DVTARGETDEVICE, HDC, ptr DVEXTENTINFO, LPSIZEL
      COM_INTERFACE_END
    endif
    ifndef __IOleUndoUnit_INTERFACE_DEFINED__
      __IOleUndoUnit_INTERFACE_DEFINED__ equ <>
      LPOLEUNDOUNIT typedef ptr IOleUndoUnit
      externdef IID_IOleUndoUnit:IID
      ;[...]
      COM_INTERFACE_BEG IOleUndoUnit, IUnknown, <894AD3B0-EF97-11CE-9BC9-00AA00608E01>
        COM_MTD_STD Do, ptr IOleUndoManager
        COM_MTD_STD GetDescription, ptr BSTR
        COM_MTD_STD GetUnitType, ptr CLSID, ptr LONG
        COM_MTD_STD OnNextAdd
      COM_INTERFACE_END
    endif
    ifndef __IOleParentUndoUnit_INTERFACE_DEFINED__
      __IOleParentUndoUnit_INTERFACE_DEFINED__ equ <>
      LPOLEPARENTUNDOUNIT typedef ptr IOleParentUndoUnit
      externdef IID_IOleParentUndoUnit:IID
      ;[...]
      COM_INTERFACE_BEG IOleParentUndoUnit, IOleUndoUnit, <A1FAF330-EF97-11CE-9BC9-00AA00608E01>
        COM_MTD_STD Open, ptr IOleParentUndoUnit
        COM_MTD_STD Close, ptr IOleParentUndoUnit, BOOL
        COM_MTD_STD Add_, ptr IOleUndoUnit
        COM_MTD_STD FindUnit, ptr IOleUndoUnit
        COM_MTD_STD GetParentState, ptr DWORD
      COM_INTERFACE_END
    endif
    ifndef __IEnumOleUndoUnits_INTERFACE_DEFINED__
      __IEnumOleUndoUnits_INTERFACE_DEFINED__ equ <>
      LPENUMOLEUNDOUNITS typedef ptr IEnumOleUndoUnits
      externdef IID_IEnumOleUndoUnits:IID
      ;[...]
      COM_INTERFACE_BEG IEnumOleUndoUnits, IUnknown, <B3E7C340-EF97-11CE-9BC9-00AA00608E01>
        COM_MTD_STD Next, ULONG, ptr ptr IOleUndoUnit, ptr ULONG
        COM_MTD_STD Skip, ULONG
        COM_MTD_STD Reset
        COM_MTD_STD Clone, ptr ptr IEnumOleUndoUnits
      COM_INTERFACE_END
      @ProtoOnce IEnumOleUndoUnits_RemoteNext_Proxy, <WIN_STD_CALL_CONV :ptr IEnumOleUndoUnits, :ULONG, :ptr ptr IOleUndoUnit, :ptr ULONG>
      @ProtoOnce IEnumOleUndoUnits_RemoteNext_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
    ifndef __IOleUndoManager_INTERFACE_DEFINED__
      __IOleUndoManager_INTERFACE_DEFINED__ equ <>
      SID_SOleUndoManager equ <IID_IOleUndoManager>
      LPOLEUNDOMANAGER typedef ptr IOleUndoManager
      externdef IID_IOleUndoManager:IID
      ;[...]
      COM_INTERFACE_BEG IOleUndoManager, IUnknown, <D001F200-EF97-11CE-9BC9-00AA00608E01>
        COM_MTD_STD Open, ptr IOleParentUndoUnit
        COM_MTD_STD Close, ptr IOleParentUndoUnit, BOOL
        COM_MTD_STD Add_, ptr IOleUndoUnit
        COM_MTD_STD GetOpenParentState, ptr DWORD
        COM_MTD_STD DiscardFrom, ptr IOleUndoUnit
        COM_MTD_STD UndoTo, ptr IOleUndoUnit
        COM_MTD_STD RedoTo, ptr IOleUndoUnit
        COM_MTD_STD EnumUndoable, ptr ptr IEnumOleUndoUnits
        COM_MTD_STD EnumRedoable, ptr ptr IEnumOleUndoUnits
        COM_MTD_STD GetLastUndoDescription, ptr BSTR
        COM_MTD_STD GetLastRedoDescription, ptr BSTR
        COM_MTD_STD Enable, BOOL
      COM_INTERFACE_END
    endif
    ifndef __IPointerInactive_INTERFACE_DEFINED__
      __IPointerInactive_INTERFACE_DEFINED__ equ <>
      LPPOINTERINACTIVE typedef ptr IPointerInactive
      POINTERINACTIVE typedef SDWORD
      POINTERINACTIVE_ACTIVATEONENTRY equ 1
      POINTERINACTIVE_DEACTIVATEONLEAVE equ 2
      POINTERINACTIVE_ACTIVATEONDRAG equ 4
      tagPOINTERINACTIVE typedef POINTERINACTIVE

      externdef IID_IPointerInactive:IID
      ;[...]
      COM_INTERFACE_BEG IPointerInactive, IUnknown, <55980BA0-35AA-11CF-B671-00AA004CD6D8>
        COM_MTD_STD GetActivationPolicy, ptr DWORD
        COM_MTD_STD OnInactiveMouseMove, LPCRECT, LONG, LONG, DWORD
        COM_MTD_STD OnInactiveSetCursor, LPCRECT, LONG, LONG, DWORD, BOOL
      COM_INTERFACE_END
    endif
    ifndef __IObjectWithSite_INTERFACE_DEFINED__
      __IObjectWithSite_INTERFACE_DEFINED__ equ <>
      LPOBJECTWITHSITE typedef ptr IObjectWithSite
      externdef IID_IObjectWithSite:IID
      ;[...]
      COM_INTERFACE_BEG IObjectWithSite, IUnknown, <FC4801A3-2BA9-11CF-A229-00AA003D7352>
        COM_MTD_STD SetSite, ptr IUnknown
        COM_MTD_STD GetSite, REFIID, ptr ptr
      COM_INTERFACE_END
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    externdef __MIDL_itf_ocidl_0000_0036_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_ocidl_0000_0036_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IPerPropertyBrowsing_INTERFACE_DEFINED__
      __IPerPropertyBrowsing_INTERFACE_DEFINED__ equ <>
      LPPERPROPERTYBROWSING typedef ptr IPerPropertyBrowsing
      CALPOLESTR struct
        cElems ULONG ?
        pElems POINTER ?
      CALPOLESTR ends
      tagCALPOLESTR typedef CALPOLESTR
      LPCALPOLESTR typedef ptr CALPOLESTR
      CADWORD struct
        cElems ULONG ?
        pElems POINTER ?
      CADWORD ends
      tagCADWORD typedef CADWORD
      LPCADWORD typedef ptr CADWORD
      externdef IID_IPerPropertyBrowsing:IID
      ;[...]
      COM_INTERFACE_BEG IPerPropertyBrowsing, IUnknown, <376BD3AA-3845-101B-84ED-08002B2EC713>
        COM_MTD_STD GetDisplayString, DISPID, ptr BSTR
        COM_MTD_STD MapPropertyToPage, DISPID, ptr CLSID
        COM_MTD_STD GetPredefinedStrings, DISPID, ptr CALPOLESTR, ptr CADWORD
        COM_MTD_STD GetPredefinedValue, DISPID, DWORD, ptr VARIANT
      COM_INTERFACE_END
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    externdef __MIDL_itf_ocidl_0000_0037_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_ocidl_0000_0037_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IPropertyBag2_INTERFACE_DEFINED__
      __IPropertyBag2_INTERFACE_DEFINED__ equ <>
      LPPROPERTYBAG2 typedef ptr IPropertyBag2
      PROPBAG2_TYPE typedef SDWORD
      PROPBAG2_TYPE_UNDEFINED equ 0
      PROPBAG2_TYPE_DATA equ 1
      PROPBAG2_TYPE_URL equ 2
      PROPBAG2_TYPE_OBJECT equ 3
      PROPBAG2_TYPE_STREAM equ 4
      PROPBAG2_TYPE_STORAGE equ 5
      PROPBAG2_TYPE_MONIKER equ 6
      tagPROPBAG2_TYPE typedef PROPBAG2_TYPE

      PROPBAG2 struct
        dwType DWORD ?
        vt VARTYPE ?
        cfType CLIPFORMAT ?
        dwHint DWORD ?
        pstrName LPOLESTR ?
        clsid CLSID <>
      PROPBAG2 ends
      tagPROPBAG2 typedef PROPBAG2
      externdef IID_IPropertyBag2:IID
      ;[...]
      COM_INTERFACE_BEG IPropertyBag2, IUnknown, <22F55882-280B-11d0-A8A9-00A0C90C2004>
        COM_MTD_STD Read, ULONG, ptr PROPBAG2, ptr IErrorLog, ptr VARIANT, ptr HRESULT
        COM_MTD_STD Write, ULONG, ptr PROPBAG2, ptr VARIANT
        COM_MTD_STD CountProperties, ptr ULONG
        COM_MTD_STD GetPropertyInfo, ULONG, ULONG, ptr PROPBAG2, ptr ULONG
        COM_MTD_STD LoadObject, LPCOLESTR, DWORD, ptr IUnknown, ptr IErrorLog
      COM_INTERFACE_END
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    externdef __MIDL_itf_ocidl_0000_0038_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_ocidl_0000_0038_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IPersistPropertyBag2_INTERFACE_DEFINED__
      __IPersistPropertyBag2_INTERFACE_DEFINED__ equ <>
      LPPERSISTPROPERTYBAG2 typedef ptr IPersistPropertyBag2
      externdef IID_IPersistPropertyBag2:IID
      ;[...]
      COM_INTERFACE_BEG IPersistPropertyBag2, IPersist, <22F55881-280B-11d0-A8A9-00A0C90C2004>
        COM_MTD_STD InitNew
        COM_MTD_STD Load, ptr IPropertyBag2, ptr IErrorLog
        COM_MTD_STD Save, ptr IPropertyBag2, BOOL, BOOL
        COM_MTD_STD IsDirty
      COM_INTERFACE_END
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    externdef __MIDL_itf_ocidl_0000_0039_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_ocidl_0000_0039_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IAdviseSinkEx_INTERFACE_DEFINED__
      __IAdviseSinkEx_INTERFACE_DEFINED__ equ <>
      LPADVISESINKEX typedef ptr IAdviseSinkEx
      externdef IID_IAdviseSinkEx:IID
      ;[...]
      COM_INTERFACE_BEG IAdviseSinkEx, IAdviseSink, <3AF24290-0C96-11CE-A0CF-00AA00600AB8>
        COM_MTD_STD OnViewStatusChange, DWORD
      COM_INTERFACE_END
      @ProtoOnce IAdviseSinkEx_RemoteOnViewStatusChange_Proxy, <WIN_STD_CALL_CONV :ptr IAdviseSinkEx, :DWORD>
      @ProtoOnce IAdviseSinkEx_RemoteOnViewStatusChange_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    externdef __MIDL_itf_ocidl_0000_0040_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_ocidl_0000_0040_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IQuickActivate_INTERFACE_DEFINED__
      __IQuickActivate_INTERFACE_DEFINED__ equ <>
      LPQUICKACTIVATE typedef ptr IQuickActivate
      QACONTAINERFLAGS typedef SDWORD
      QACONTAINER_SHOWHATCHING equ 1h
      QACONTAINER_SHOWGRABHANDLES equ 2h
      QACONTAINER_USERMODE equ 4h
      QACONTAINER_DISPLAYASDEFAULT equ 8h
      QACONTAINER_UIDEAD equ 10h
      QACONTAINER_AUTOCLIP equ 20h
      QACONTAINER_MESSAGEREFLECT equ 40h
      QACONTAINER_SUPPORTSMNEMONICS equ 80h
      tagQACONTAINERFLAGS typedef QACONTAINERFLAGS

      DECLSPEC_UUID("66504301-BE0F-101A-8BBB-00AA00300CAB")
      OLE_COLOR typedef DWORD
      QACONTAINER struct
        cbSize ULONG ?
        pClientSite POINTER ?
        pAdviseSink POINTER ?
        pPropertyNotifySink POINTER ?
        pUnkEventSink POINTER ?
        dwAmbientFlags DWORD ?
        colorFore OLE_COLOR ?
        colorBack OLE_COLOR ?
        pFont POINTER ?
        pUndoMgr POINTER ?
        dwAppearance DWORD ?
        lcid LONG ?
        hpal HPALETTE ?
        pBindHost POINTER ?
        pOleControlSite POINTER ?
        pServiceProvider POINTER ?
      QACONTAINER ends
      tagQACONTAINER typedef QACONTAINER
      QACONTROL struct
        cbSize ULONG ?
        dwMiscStatus DWORD ?
        dwViewStatus DWORD ?
        dwEventCookie DWORD ?
        dwPropNotifyCookie DWORD ?
        dwPointerActivationPolicy DWORD ?
      QACONTROL ends
      tagQACONTROL typedef QACONTROL
      externdef IID_IQuickActivate:IID
      ;[...]
      COM_INTERFACE_BEG IQuickActivate, IUnknown, <CF51ED10-62FE-11CF-BF86-00A0C9034836>
        COM_MTD_STD QuickActivate, ptr QACONTAINER, ptr QACONTROL
        COM_MTD_STD SetContentExtent, LPSIZEL
        COM_MTD_STD GetContentExtent, LPSIZEL
      COM_INTERFACE_END
      @ProtoOnce IQuickActivate_RemoteQuickActivate_Proxy, <WIN_STD_CALL_CONV :ptr IQuickActivate, :ptr QACONTAINER, :ptr QACONTROL>
      @ProtoOnce IQuickActivate_RemoteQuickActivate_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
  endif
  externdef __MIDL_itf_ocidl_0000_0041_v0_0_c_ifspec:RPC_IF_HANDLE
  externdef __MIDL_itf_ocidl_0000_0041_v0_0_s_ifspec:RPC_IF_HANDLE
  @ProtoOnce BSTR_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr BSTR>
  @ProtoOnce BSTR_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr BSTR>
  @ProtoOnce BSTR_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr BSTR>
  @ProtoOnce BSTR_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BSTR>
  @ProtoOnce CLIPFORMAT_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr CLIPFORMAT>
  @ProtoOnce CLIPFORMAT_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr CLIPFORMAT>
  @ProtoOnce CLIPFORMAT_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr CLIPFORMAT>
  @ProtoOnce CLIPFORMAT_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr CLIPFORMAT>
  @ProtoOnce HACCEL_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HACCEL>
  @ProtoOnce HACCEL_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HACCEL>
  @ProtoOnce HACCEL_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HACCEL>
  @ProtoOnce HACCEL_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HACCEL>
  @ProtoOnce HDC_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HDC>
  @ProtoOnce HDC_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HDC>
  @ProtoOnce HDC_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HDC>
  @ProtoOnce HDC_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HDC>
  @ProtoOnce HFONT_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HFONT>
  @ProtoOnce HFONT_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HFONT>
  @ProtoOnce HFONT_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HFONT>
  @ProtoOnce HFONT_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HFONT>
  @ProtoOnce HPALETTE_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HPALETTE>
  @ProtoOnce HPALETTE_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HPALETTE>
  @ProtoOnce HPALETTE_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HPALETTE>
  @ProtoOnce HPALETTE_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HPALETTE>
  @ProtoOnce HRGN_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HRGN>
  @ProtoOnce HRGN_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HRGN>
  @ProtoOnce HRGN_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HRGN>
  @ProtoOnce HRGN_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HRGN>
  @ProtoOnce HWND_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HWND>
  @ProtoOnce HWND_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HWND>
  @ProtoOnce HWND_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HWND>
  @ProtoOnce HWND_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HWND>
  @ProtoOnce VARIANT_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr VARIANT>
  @ProtoOnce VARIANT_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr VARIANT>
  @ProtoOnce VARIANT_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr VARIANT>
  @ProtoOnce VARIANT_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr VARIANT>
  @ProtoOnce BSTR_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr BSTR>
  @ProtoOnce BSTR_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr BSTR>
  @ProtoOnce BSTR_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr BSTR>
  @ProtoOnce BSTR_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BSTR>
  @ProtoOnce CLIPFORMAT_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr CLIPFORMAT>
  @ProtoOnce CLIPFORMAT_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr CLIPFORMAT>
  @ProtoOnce CLIPFORMAT_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr CLIPFORMAT>
  @ProtoOnce CLIPFORMAT_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr CLIPFORMAT>
  @ProtoOnce HACCEL_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HACCEL>
  @ProtoOnce HACCEL_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HACCEL>
  @ProtoOnce HACCEL_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HACCEL>
  @ProtoOnce HACCEL_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HACCEL>
  @ProtoOnce HDC_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HDC>
  @ProtoOnce HDC_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HDC>
  @ProtoOnce HDC_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HDC>
  @ProtoOnce HDC_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HDC>
  @ProtoOnce HFONT_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HFONT>
  @ProtoOnce HFONT_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HFONT>
  @ProtoOnce HFONT_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HFONT>
  @ProtoOnce HFONT_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HFONT>
  @ProtoOnce HPALETTE_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HPALETTE>
  @ProtoOnce HPALETTE_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HPALETTE>
  @ProtoOnce HPALETTE_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HPALETTE>
  @ProtoOnce HPALETTE_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HPALETTE>
  @ProtoOnce HRGN_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HRGN>
  @ProtoOnce HRGN_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HRGN>
  @ProtoOnce HRGN_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HRGN>
  @ProtoOnce HRGN_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HRGN>
  @ProtoOnce HWND_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HWND>
  @ProtoOnce HWND_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HWND>
  @ProtoOnce HWND_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HWND>
  @ProtoOnce HWND_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HWND>
  @ProtoOnce VARIANT_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr VARIANT>
  @ProtoOnce VARIANT_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr VARIANT>
  @ProtoOnce VARIANT_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr VARIANT>
  @ProtoOnce VARIANT_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr VARIANT>
  @ProtoOnce IEnumConnections_Next_Proxy, <WIN_STD_CALL_CONV :ptr IEnumConnections, :ULONG, :LPCONNECTDATA, :ptr ULONG>
  @ProtoOnce IEnumConnections_Next_Stub, <WIN_STD_CALL_CONV :ptr IEnumConnections, :ULONG, :LPCONNECTDATA, :ptr ULONG>
  @ProtoOnce IEnumConnectionPoints_Next_Proxy, <WIN_STD_CALL_CONV :ptr IEnumConnectionPoints, :ULONG, :ptr LPCONNECTIONPOINT, :ptr ULONG>
  @ProtoOnce IEnumConnectionPoints_Next_Stub, <WIN_STD_CALL_CONV :ptr IEnumConnectionPoints, :ULONG, :ptr LPCONNECTIONPOINT, :ptr ULONG>
  @ProtoOnce IClassFactory2_CreateInstanceLic_Proxy, <WIN_STD_CALL_CONV :ptr IClassFactory2, :ptr IUnknown, :ptr IUnknown, :REFIID, :BSTR, :ptr PVOID>
  @ProtoOnce IClassFactory2_CreateInstanceLic_Stub, <WIN_STD_CALL_CONV :ptr IClassFactory2, :REFIID, :BSTR, :ptr ptr IUnknown>
  @ProtoOnce IPersistMemory_Load_Proxy, <WIN_STD_CALL_CONV :ptr IPersistMemory, :LPVOID, :ULONG>
  @ProtoOnce IPersistMemory_Load_Stub, <WIN_STD_CALL_CONV :ptr IPersistMemory, :ptr BYTE, :ULONG>
  @ProtoOnce IPersistMemory_Save_Proxy, <WIN_STD_CALL_CONV :ptr IPersistMemory, :LPVOID, :BOOL, :ULONG>
  @ProtoOnce IPersistMemory_Save_Stub, <WIN_STD_CALL_CONV :ptr IPersistMemory, :ptr BYTE, :BOOL, :ULONG>
  @ProtoOnce IEnumOleUndoUnits_Next_Proxy, <WIN_STD_CALL_CONV :ptr IEnumOleUndoUnits, :ULONG, :ptr ptr IOleUndoUnit, :ptr ULONG>
  @ProtoOnce IEnumOleUndoUnits_Next_Stub, <WIN_STD_CALL_CONV :ptr IEnumOleUndoUnits, :ULONG, :ptr ptr IOleUndoUnit, :ptr ULONG>
  @ProtoOnce IAdviseSinkEx_OnViewStatusChange_Proxy, <WIN_STD_CALL_CONV :ptr IAdviseSinkEx, :DWORD>
  @ProtoOnce IAdviseSinkEx_OnViewStatusChange_Stub, <WIN_STD_CALL_CONV :ptr IAdviseSinkEx, :DWORD>
  @ProtoOnce IQuickActivate_QuickActivate_Proxy, <WIN_STD_CALL_CONV :ptr IQuickActivate, :ptr QACONTAINER, :ptr QACONTROL>
  @ProtoOnce IQuickActivate_QuickActivate_Stub, <WIN_STD_CALL_CONV :ptr IQuickActivate, :ptr QACONTAINER, :ptr QACONTROL>
  ;[...]
endif
