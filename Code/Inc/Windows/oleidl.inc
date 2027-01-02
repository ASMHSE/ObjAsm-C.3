;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 16:42:51
;(C) G. Friedrich April 2024
;Source file: z:\tmp\run\old\ce\header\10.0.22000.0\um\oleidl.h
;             Created on (UTC) 11/09/2021 17:33:08
;             Last modified on (UTC) 11/09/2021 17:33:08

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
ifndef __oleidl_h__
  __oleidl_h__ equ <>
  ifndef DECLSPEC_XFGVIRT
    ;[...]
    DECLSPEC_XFGVIRT macro base, func
      exitm <>
    endm
  endif
  ifndef __IOleAdviseHolder_FWD_DEFINED__
    __IOleAdviseHolder_FWD_DEFINED__ equ <>
  endif
  ifndef __IOleCache_FWD_DEFINED__
    __IOleCache_FWD_DEFINED__ equ <>
  endif
  ifndef __IOleCache2_FWD_DEFINED__
    __IOleCache2_FWD_DEFINED__ equ <>
  endif
  ifndef __IOleCacheControl_FWD_DEFINED__
    __IOleCacheControl_FWD_DEFINED__ equ <>
  endif
  ifndef __IParseDisplayName_FWD_DEFINED__
    __IParseDisplayName_FWD_DEFINED__ equ <>
  endif
  ifndef __IOleContainer_FWD_DEFINED__
    __IOleContainer_FWD_DEFINED__ equ <>
  endif
  ifndef __IOleClientSite_FWD_DEFINED__
    __IOleClientSite_FWD_DEFINED__ equ <>
  endif
  ifndef __IOleObject_FWD_DEFINED__
    __IOleObject_FWD_DEFINED__ equ <>
  endif
  ifndef __IOleWindow_FWD_DEFINED__
    __IOleWindow_FWD_DEFINED__ equ <>
  endif
  ifndef __IOleLink_FWD_DEFINED__
    __IOleLink_FWD_DEFINED__ equ <>
  endif
  ifndef __IOleItemContainer_FWD_DEFINED__
    __IOleItemContainer_FWD_DEFINED__ equ <>
  endif
  ifndef __IOleInPlaceUIWindow_FWD_DEFINED__
    __IOleInPlaceUIWindow_FWD_DEFINED__ equ <>
  endif
  ifndef __IOleInPlaceActiveObject_FWD_DEFINED__
    __IOleInPlaceActiveObject_FWD_DEFINED__ equ <>
  endif
  ifndef __IOleInPlaceFrame_FWD_DEFINED__
    __IOleInPlaceFrame_FWD_DEFINED__ equ <>
  endif
  ifndef __IOleInPlaceObject_FWD_DEFINED__
    __IOleInPlaceObject_FWD_DEFINED__ equ <>
  endif
  ifndef __IOleInPlaceSite_FWD_DEFINED__
    __IOleInPlaceSite_FWD_DEFINED__ equ <>
  endif
  ifndef __IContinue_FWD_DEFINED__
    __IContinue_FWD_DEFINED__ equ <>
  endif
  ifndef __IViewObject_FWD_DEFINED__
    __IViewObject_FWD_DEFINED__ equ <>
  endif
  ifndef __IViewObject2_FWD_DEFINED__
    __IViewObject2_FWD_DEFINED__ equ <>
  endif
  ifndef __IDropSource_FWD_DEFINED__
    __IDropSource_FWD_DEFINED__ equ <>
  endif
  ifndef __IDropTarget_FWD_DEFINED__
    __IDropTarget_FWD_DEFINED__ equ <>
  endif
  ifndef __IDropSourceNotify_FWD_DEFINED__
    __IDropSourceNotify_FWD_DEFINED__ equ <>
  endif
  ifndef __IEnterpriseDropTarget_FWD_DEFINED__
    __IEnterpriseDropTarget_FWD_DEFINED__ equ <>
  endif
  ifndef __IEnumOLEVERB_FWD_DEFINED__
    __IEnumOLEVERB_FWD_DEFINED__ equ <>
  endif
  include objidl.inc
  ;[...]
  include winapifamily.inc
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    externdef __MIDL_itf_oleidl_0000_0000_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_oleidl_0000_0000_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IOleAdviseHolder_INTERFACE_DEFINED__
      __IOleAdviseHolder_INTERFACE_DEFINED__ equ <>
      LPOLEADVISEHOLDER typedef ptr IOleAdviseHolder
      externdef IID_IOleAdviseHolder:IID
      ;[...]
      COM_INTERFACE_BEG IOleAdviseHolder, IUnknown, <00000111-0000-0000-C000-000000000046>
        COM_MTD_STD Advise, ptr IAdviseSink, ptr DWORD
        COM_MTD_STD Unadvise, DWORD
        COM_MTD_STD EnumAdvise, ptr ptr IEnumSTATDATA
        COM_MTD_STD SendOnRename, ptr IMoniker
        COM_MTD_STD SendOnSave
        COM_MTD_STD SendOnClose
      COM_INTERFACE_END
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM)
    externdef __MIDL_itf_oleidl_0000_0001_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_oleidl_0000_0001_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IOleCache_INTERFACE_DEFINED__
      __IOleCache_INTERFACE_DEFINED__ equ <>
      LPOLECACHE typedef ptr IOleCache
      externdef IID_IOleCache:IID
      ;[...]
      COM_INTERFACE_BEG IOleCache, IUnknown, <0000011e-0000-0000-C000-000000000046>
        COM_MTD_STD Cache, ptr FORMATETC, DWORD, ptr DWORD
        COM_MTD_STD Uncache, DWORD
        COM_MTD_STD EnumCache, ptr ptr IEnumSTATDATA
        COM_MTD_STD InitCache, ptr IDataObject
        COM_MTD_STD SetData, ptr FORMATETC, ptr STGMEDIUM, BOOL
      COM_INTERFACE_END
    endif
    ifndef __IOleCache2_INTERFACE_DEFINED__
      __IOleCache2_INTERFACE_DEFINED__ equ <>
      LPOLECACHE2 typedef ptr IOleCache2
      UPDFCACHE_NODATACACHE equ (1h)
      UPDFCACHE_ONSAVECACHE equ (2h)
      UPDFCACHE_ONSTOPCACHE equ (4h)
      UPDFCACHE_NORMALCACHE equ (8h)
      UPDFCACHE_IFBLANK equ (10h)
      UPDFCACHE_ONLYIFBLANK equ (80000000h)
      UPDFCACHE_IFBLANKORONSAVECACHE equ ((UPDFCACHE_IFBLANK or UPDFCACHE_ONSAVECACHE))
      UPDFCACHE_ALL equ <(not UPDFCACHE_ONLYIFBLANK)>
      UPDFCACHE_ALLBUTNODATACACHE equ ((UPDFCACHE_ALL and not UPDFCACHE_NODATACACHE))
      DISCARDCACHE typedef SDWORD
      DISCARDCACHE_SAVEIFDIRTY equ 0
      DISCARDCACHE_NOSAVE equ 1
      tagDISCARDCACHE typedef DISCARDCACHE

      externdef IID_IOleCache2:IID
      ;[...]
      COM_INTERFACE_BEG IOleCache2, IOleCache, <00000128-0000-0000-C000-000000000046>
        COM_MTD_STD UpdateCache, LPDATAOBJECT, DWORD, LPVOID
        COM_MTD_STD DiscardCache, DWORD
      COM_INTERFACE_END
      @ProtoOnce IOleCache2_RemoteUpdateCache_Proxy, <WIN_STD_CALL_CONV :ptr IOleCache2, :LPDATAOBJECT, :DWORD, :LONG_PTR>
      @ProtoOnce IOleCache2_RemoteUpdateCache_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM)
    externdef __MIDL_itf_oleidl_0000_0003_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_oleidl_0000_0003_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IOleCacheControl_INTERFACE_DEFINED__
      __IOleCacheControl_INTERFACE_DEFINED__ equ <>
      LPOLECACHECONTROL typedef ptr IOleCacheControl
      externdef IID_IOleCacheControl:IID
      ;[...]
      COM_INTERFACE_BEG IOleCacheControl, IUnknown, <00000129-0000-0000-C000-000000000046>
        COM_MTD_STD OnRun, LPDATAOBJECT
        COM_MTD_STD OnStop
      COM_INTERFACE_END
    endif
    ifndef __IParseDisplayName_INTERFACE_DEFINED__
      __IParseDisplayName_INTERFACE_DEFINED__ equ <>
      LPPARSEDISPLAYNAME typedef ptr IParseDisplayName
      externdef IID_IParseDisplayName:IID
      ;[...]
      COM_INTERFACE_BEG IParseDisplayName, IUnknown, <0000011a-0000-0000-C000-000000000046>
        COM_MTD_STD ParseDisplayName, ptr IBindCtx, LPOLESTR, ptr ULONG, ptr ptr IMoniker
      COM_INTERFACE_END
    endif
    ifndef __IOleContainer_INTERFACE_DEFINED__
      __IOleContainer_INTERFACE_DEFINED__ equ <>
      LPOLECONTAINER typedef ptr IOleContainer
      externdef IID_IOleContainer:IID
      ;[...]
      COM_INTERFACE_BEG IOleContainer, IParseDisplayName, <0000011b-0000-0000-C000-000000000046>
        COM_MTD_STD EnumObjects, DWORD, ptr ptr IEnumUnknown
        COM_MTD_STD LockContainer, BOOL
      COM_INTERFACE_END
    endif
    ifndef __IOleClientSite_INTERFACE_DEFINED__
      __IOleClientSite_INTERFACE_DEFINED__ equ <>
      LPOLECLIENTSITE typedef ptr IOleClientSite
      externdef IID_IOleClientSite:IID
      ;[...]
      COM_INTERFACE_BEG IOleClientSite, IUnknown, <00000118-0000-0000-C000-000000000046>
        COM_MTD_STD SaveObject
        COM_MTD_STD GetMoniker, DWORD, DWORD, ptr ptr IMoniker
        COM_MTD_STD GetContainer, ptr ptr IOleContainer
        COM_MTD_STD ShowObject
        COM_MTD_STD OnShowWindow, BOOL
        COM_MTD_STD RequestNewObjectLayout
      COM_INTERFACE_END
    endif
    ifndef __IOleObject_INTERFACE_DEFINED__
      __IOleObject_INTERFACE_DEFINED__ equ <>
      LPOLEOBJECT typedef ptr IOleObject
      OLEGETMONIKER typedef SDWORD
      OLEGETMONIKER_ONLYIFTHERE equ 1
      OLEGETMONIKER_FORCEASSIGN equ 2
      OLEGETMONIKER_UNASSIGN equ 3
      OLEGETMONIKER_TEMPFORUSER equ 4
      tagOLEGETMONIKER typedef OLEGETMONIKER

      OLEWHICHMK typedef SDWORD
      OLEWHICHMK_CONTAINER equ 1
      OLEWHICHMK_OBJREL equ 2
      OLEWHICHMK_OBJFULL equ 3
      tagOLEWHICHMK typedef OLEWHICHMK

      USERCLASSTYPE typedef SDWORD
      USERCLASSTYPE_FULL equ 1
      USERCLASSTYPE_SHORT equ 2
      USERCLASSTYPE_APPNAME equ 3
      tagUSERCLASSTYPE typedef USERCLASSTYPE

      OLEMISC typedef SDWORD
      OLEMISC_RECOMPOSEONRESIZE equ 1h
      OLEMISC_ONLYICONIC equ 2h
      OLEMISC_INSERTNOTREPLACE equ 4h
      OLEMISC_STATIC equ 8h
      OLEMISC_CANTLINKINSIDE equ 10h
      OLEMISC_CANLINKBYOLE1 equ 20h
      OLEMISC_ISLINKOBJECT equ 40h
      OLEMISC_INSIDEOUT equ 80h
      OLEMISC_ACTIVATEWHENVISIBLE equ 100h
      OLEMISC_RENDERINGISDEVICEINDEPENDENT equ 200h
      OLEMISC_INVISIBLEATRUNTIME equ 400h
      OLEMISC_ALWAYSRUN equ 800h
      OLEMISC_ACTSLIKEBUTTON equ 1000h
      OLEMISC_ACTSLIKELABEL equ 2000h
      OLEMISC_NOUIACTIVATE equ 4000h
      OLEMISC_ALIGNABLE equ 8000h
      OLEMISC_SIMPLEFRAME equ 10000h
      OLEMISC_SETCLIENTSITEFIRST equ 20000h
      OLEMISC_IMEMODE equ 40000h
      OLEMISC_IGNOREACTIVATEWHENVISIBLE equ 80000h
      OLEMISC_WANTSTOMENUMERGE equ 100000h
      OLEMISC_SUPPORTSMULTILEVELUNDO equ 200000h
      tagOLEMISC typedef OLEMISC

      OLECLOSE typedef SDWORD
      OLECLOSE_SAVEIFDIRTY equ 0
      OLECLOSE_NOSAVE equ 1
      OLECLOSE_PROMPTSAVE equ 2
      tagOLECLOSE typedef OLECLOSE

      externdef IID_IOleObject:IID
      ;[...]
      COM_INTERFACE_BEG IOleObject, IUnknown, <00000112-0000-0000-C000-000000000046>
        COM_MTD_STD SetClientSite, ptr IOleClientSite
        COM_MTD_STD GetClientSite, ptr ptr IOleClientSite
        COM_MTD_STD SetHostNames, LPCOLESTR, LPCOLESTR
        COM_MTD_STD Close, DWORD
        COM_MTD_STD SetMoniker, DWORD, ptr IMoniker
        COM_MTD_STD GetMoniker, DWORD, DWORD, ptr ptr IMoniker
        COM_MTD_STD InitFromData, ptr IDataObject, BOOL, DWORD
        COM_MTD_STD GetClipboardData, DWORD, ptr ptr IDataObject
        COM_MTD_STD DoVerb, LONG, LPMSG, ptr IOleClientSite, LONG, HWND, LPCRECT
        COM_MTD_STD EnumVerbs, ptr ptr IEnumOLEVERB
        COM_MTD_STD Update
        COM_MTD_STD IsUpToDate
        COM_MTD_STD GetUserClassID, ptr CLSID
        COM_MTD_STD GetUserType, DWORD, ptr LPOLESTR
        COM_MTD_STD SetExtent, DWORD, ptr SIZEL
        COM_MTD_STD GetExtent, DWORD, ptr SIZEL
        COM_MTD_STD Advise, ptr IAdviseSink, ptr DWORD
        COM_MTD_STD Unadvise, DWORD
        COM_MTD_STD EnumAdvise, ptr ptr IEnumSTATDATA
        COM_MTD_STD GetMiscStatus, DWORD, ptr DWORD
        COM_MTD_STD SetColorScheme, ptr LOGPALETTE
      COM_INTERFACE_END
    endif
    ifndef __IOLETypes_INTERFACE_DEFINED__
      __IOLETypes_INTERFACE_DEFINED__ equ <>
      OLERENDER typedef SDWORD
      OLERENDER_NONE equ 0
      OLERENDER_DRAW equ 1
      OLERENDER_FORMAT equ 2
      OLERENDER_ASIS equ 3
      tagOLERENDER typedef OLERENDER

      LPOLERENDER typedef ptr OLERENDER
      OBJECTDESCRIPTOR struct @Align
        cbSize ULONG ?
        clsid CLSID <>
        dwDrawAspect DWORD ?
        sizel SIZEL <>
        pointl POINTL <>
        dwStatus DWORD ?
        dwFullUserTypeName DWORD ?
        dwSrcOfCopy DWORD ?
      OBJECTDESCRIPTOR ends
      tagOBJECTDESCRIPTOR typedef OBJECTDESCRIPTOR
      POBJECTDESCRIPTOR typedef ptr OBJECTDESCRIPTOR
      LPOBJECTDESCRIPTOR typedef ptr OBJECTDESCRIPTOR
      LINKSRCDESCRIPTOR typedef OBJECTDESCRIPTOR
      PLINKSRCDESCRIPTOR typedef ptr OBJECTDESCRIPTOR
      LPLINKSRCDESCRIPTOR typedef ptr OBJECTDESCRIPTOR
      externdef IOLETypes_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef IOLETypes_v0_0_s_ifspec:RPC_IF_HANDLE
    endif
    ifndef __IOleWindow_INTERFACE_DEFINED__
      __IOleWindow_INTERFACE_DEFINED__ equ <>
      LPOLEWINDOW typedef ptr IOleWindow
      externdef IID_IOleWindow:IID
      ;[...]
      COM_INTERFACE_BEG IOleWindow, IUnknown, <00000114-0000-0000-C000-000000000046>
        COM_MTD_STD GetWindow, ptr HWND
        COM_MTD_STD ContextSensitiveHelp, BOOL
      COM_INTERFACE_END
    endif
    ifndef __IOleLink_INTERFACE_DEFINED__
      __IOleLink_INTERFACE_DEFINED__ equ <>
      LPOLELINK typedef ptr IOleLink
      OLEUPDATE typedef SDWORD
      OLEUPDATE_ALWAYS equ 1
      OLEUPDATE_ONCALL equ 3
      tagOLEUPDATE typedef OLEUPDATE

      LPOLEUPDATE typedef ptr OLEUPDATE
      POLEUPDATE typedef ptr OLEUPDATE
      OLELINKBIND typedef SDWORD
      OLELINKBIND_EVENIFCLASSDIFF equ 1
      tagOLELINKBIND typedef OLELINKBIND

      externdef IID_IOleLink:IID
      ;[...]
      COM_INTERFACE_BEG IOleLink, IUnknown, <0000011d-0000-0000-C000-000000000046>
        COM_MTD_STD SetUpdateOptions, DWORD
        COM_MTD_STD GetUpdateOptions, ptr DWORD
        COM_MTD_STD SetSourceMoniker, ptr IMoniker, REFCLSID
        COM_MTD_STD GetSourceMoniker, ptr ptr IMoniker
        COM_MTD_STD SetSourceDisplayName, LPCOLESTR
        COM_MTD_STD GetSourceDisplayName, ptr LPOLESTR
        COM_MTD_STD BindToSource, DWORD, ptr IBindCtx
        COM_MTD_STD BindIfRunning
        COM_MTD_STD GetBoundSource, ptr ptr IUnknown
        COM_MTD_STD UnbindSource
        COM_MTD_STD Update, ptr IBindCtx
      COM_INTERFACE_END
    endif
    ifndef __IOleItemContainer_INTERFACE_DEFINED__
      __IOleItemContainer_INTERFACE_DEFINED__ equ <>
      LPOLEITEMCONTAINER typedef ptr IOleItemContainer
      BINDSPEED typedef SDWORD
      BINDSPEED_INDEFINITE equ 1
      BINDSPEED_MODERATE equ 2
      BINDSPEED_IMMEDIATE equ 3
      tagBINDSPEED typedef BINDSPEED

      OLECONTF typedef SDWORD
      OLECONTF_EMBEDDINGS equ 1
      OLECONTF_LINKS equ 2
      OLECONTF_OTHERS equ 4
      OLECONTF_ONLYUSER equ 8
      OLECONTF_ONLYIFRUNNING equ 16
      tagOLECONTF typedef OLECONTF

      externdef IID_IOleItemContainer:IID
      ;[...]
      COM_INTERFACE_BEG IOleItemContainer, IOleContainer, <0000011c-0000-0000-C000-000000000046>
        COM_MTD_STD GetObject, LPOLESTR, DWORD, ptr IBindCtx, REFIID, ptr ptr
        COM_MTD_STD GetObjectStorage, LPOLESTR, ptr IBindCtx, REFIID, ptr ptr
        COM_MTD_STD IsRunning, LPOLESTR
      COM_INTERFACE_END
    endif
    ifndef __IOleInPlaceUIWindow_INTERFACE_DEFINED__
      __IOleInPlaceUIWindow_INTERFACE_DEFINED__ equ <>
      LPOLEINPLACEUIWINDOW typedef ptr IOleInPlaceUIWindow
      BORDERWIDTHS typedef RECT
      LPBORDERWIDTHS typedef LPRECT
      LPCBORDERWIDTHS typedef LPCRECT
      externdef IID_IOleInPlaceUIWindow:IID
      ;[...]
      COM_INTERFACE_BEG IOleInPlaceUIWindow, IOleWindow, <00000115-0000-0000-C000-000000000046>
        COM_MTD_STD GetBorder, LPRECT
        COM_MTD_STD RequestBorderSpace, LPCBORDERWIDTHS
        COM_MTD_STD SetBorderSpace, LPCBORDERWIDTHS
        COM_MTD_STD SetActiveObject, ptr IOleInPlaceActiveObject, LPCOLESTR
      COM_INTERFACE_END
    endif
    ifndef __IOleInPlaceActiveObject_INTERFACE_DEFINED__
      __IOleInPlaceActiveObject_INTERFACE_DEFINED__ equ <>
      LPOLEINPLACEACTIVEOBJECT typedef ptr IOleInPlaceActiveObject
      externdef IID_IOleInPlaceActiveObject:IID
      ;[...]
      COM_INTERFACE_BEG IOleInPlaceActiveObject, IOleWindow, <00000117-0000-0000-C000-000000000046>
        COM_MTD_STD TranslateAccelerator, LPMSG
        COM_MTD_STD OnFrameWindowActivate, BOOL
        COM_MTD_STD OnDocWindowActivate, BOOL
        COM_MTD_STD ResizeBorder, LPCRECT, ptr IOleInPlaceUIWindow, BOOL
        COM_MTD_STD EnableModeless, BOOL
      COM_INTERFACE_END
      @ProtoOnce IOleInPlaceActiveObject_RemoteTranslateAccelerator_Proxy, <WIN_STD_CALL_CONV :ptr IOleInPlaceActiveObject>
      @ProtoOnce IOleInPlaceActiveObject_RemoteTranslateAccelerator_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce IOleInPlaceActiveObject_RemoteResizeBorder_Proxy, <WIN_STD_CALL_CONV :ptr IOleInPlaceActiveObject, :LPCRECT, :REFIID, :ptr IOleInPlaceUIWindow, :BOOL>
      @ProtoOnce IOleInPlaceActiveObject_RemoteResizeBorder_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
    ifndef __IOleInPlaceFrame_INTERFACE_DEFINED__
      __IOleInPlaceFrame_INTERFACE_DEFINED__ equ <>
      LPOLEINPLACEFRAME typedef ptr IOleInPlaceFrame
      OLEINPLACEFRAMEINFO struct @Align
        cb UINT ?
        fMDIApp BOOL ?
        hwndFrame HWND ?
        haccel HACCEL ?
        cAccelEntries UINT ?
      OLEINPLACEFRAMEINFO ends
      tagOIFI typedef OLEINPLACEFRAMEINFO
      LPOLEINPLACEFRAMEINFO typedef ptr OLEINPLACEFRAMEINFO
      OLEMENUGROUPWIDTHS struct @Align
        width_ LONG 6 dup (?)
      OLEMENUGROUPWIDTHS ends
      tagOleMenuGroupWidths typedef OLEMENUGROUPWIDTHS
      LPOLEMENUGROUPWIDTHS typedef ptr OLEMENUGROUPWIDTHS
      HOLEMENU typedef HGLOBAL
      externdef IID_IOleInPlaceFrame:IID
      ;[...]
      COM_INTERFACE_BEG IOleInPlaceFrame, IOleInPlaceUIWindow, <00000116-0000-0000-C000-000000000046>
        COM_MTD_STD InsertMenus, HMENU, LPOLEMENUGROUPWIDTHS
        COM_MTD_STD SetMenu, HMENU, HOLEMENU, HWND
        COM_MTD_STD RemoveMenus, HMENU
        COM_MTD_STD SetStatusText, LPCOLESTR
        COM_MTD_STD EnableModeless, BOOL
        COM_MTD_STD TranslateAccelerator, LPMSG, WORD
      COM_INTERFACE_END
    endif
    ifndef __IOleInPlaceObject_INTERFACE_DEFINED__
      __IOleInPlaceObject_INTERFACE_DEFINED__ equ <>
      LPOLEINPLACEOBJECT typedef ptr IOleInPlaceObject
      externdef IID_IOleInPlaceObject:IID
      ;[...]
      COM_INTERFACE_BEG IOleInPlaceObject, IOleWindow, <00000113-0000-0000-C000-000000000046>
        COM_MTD_STD InPlaceDeactivate
        COM_MTD_STD UIDeactivate
        COM_MTD_STD SetObjectRects, LPCRECT, LPCRECT
        COM_MTD_STD ReactivateAndUndo
      COM_INTERFACE_END
    endif
    ifndef __IOleInPlaceSite_INTERFACE_DEFINED__
      __IOleInPlaceSite_INTERFACE_DEFINED__ equ <>
      LPOLEINPLACESITE typedef ptr IOleInPlaceSite
      externdef IID_IOleInPlaceSite:IID
      ;[...]
      COM_INTERFACE_BEG IOleInPlaceSite, IOleWindow, <00000119-0000-0000-C000-000000000046>
        COM_MTD_STD CanInPlaceActivate
        COM_MTD_STD OnInPlaceActivate
        COM_MTD_STD OnUIActivate
        COM_MTD_STD GetWindowContext, ptr ptr IOleInPlaceFrame, ptr ptr IOleInPlaceUIWindow, LPRECT, LPRECT, LPOLEINPLACEFRAMEINFO
        COM_MTD_STD Scroll, SIZE_
        COM_MTD_STD OnUIDeactivate, BOOL
        COM_MTD_STD OnInPlaceDeactivate
        COM_MTD_STD DiscardUndoState
        COM_MTD_STD DeactivateAndUndo
        COM_MTD_STD OnPosRectChange, LPCRECT
      COM_INTERFACE_END
    endif
    ifndef __IContinue_INTERFACE_DEFINED__
      __IContinue_INTERFACE_DEFINED__ equ <>
      externdef IID_IContinue:IID
      ;[...]
      COM_INTERFACE_BEG IContinue, IUnknown, <0000012a-0000-0000-C000-000000000046>
        COM_MTD_STD FContinue
      COM_INTERFACE_END
    endif
    ifndef __IViewObject_INTERFACE_DEFINED__
      __IViewObject_INTERFACE_DEFINED__ equ <>
      LPVIEWOBJECT typedef ptr IViewObject
      externdef IID_IViewObject:IID
      ;[...]
      COM_INTERFACE_BEG IViewObject, IUnknown, <0000010d-0000-0000-C000-000000000046>
        TYPE_Draw_pfnContinue typedef proto WIN_STD_CALL_CONV :ULONG_PTR
        PDraw_pfnContinue typedef ptr TYPE_Draw_pfnContinue

        COM_MTD_STD Draw, DWORD, LONG, ptr, ptr DVTARGETDEVICE, HDC, HDC, LPCRECTL, LPCRECTL, PDraw_pfnContinue, ULONG_PTR
        COM_MTD_STD GetColorSet, DWORD, LONG, ptr, ptr DVTARGETDEVICE, HDC, ptr ptr LOGPALETTE
        COM_MTD_STD Freeze, DWORD, LONG, ptr, ptr DWORD
        COM_MTD_STD Unfreeze, DWORD
        COM_MTD_STD SetAdvise, DWORD, DWORD, ptr IAdviseSink
        COM_MTD_STD GetAdvise, ptr DWORD, ptr DWORD, ptr ptr IAdviseSink
      COM_INTERFACE_END
      @ProtoOnce IViewObject_RemoteDraw_Proxy, <WIN_STD_CALL_CONV :ptr IViewObject, :DWORD, :LONG, :ULONG_PTR, :ptr DVTARGETDEVICE, :HDC, :HDC, :LPCRECTL, :LPCRECTL, :ptr IContinue>
      @ProtoOnce IViewObject_RemoteDraw_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce IViewObject_RemoteGetColorSet_Proxy, <WIN_STD_CALL_CONV :ptr IViewObject, :DWORD, :LONG, :ULONG_PTR, :ptr DVTARGETDEVICE, :ULONG_PTR, :ptr ptr LOGPALETTE>
      @ProtoOnce IViewObject_RemoteGetColorSet_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce IViewObject_RemoteFreeze_Proxy, <WIN_STD_CALL_CONV :ptr IViewObject, :DWORD, :LONG, :ULONG_PTR, :ptr DWORD>
      @ProtoOnce IViewObject_RemoteFreeze_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce IViewObject_RemoteGetAdvise_Proxy, <WIN_STD_CALL_CONV :ptr IViewObject, :ptr DWORD, :ptr DWORD, :ptr ptr IAdviseSink>
      @ProtoOnce IViewObject_RemoteGetAdvise_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
    ifndef __IViewObject2_INTERFACE_DEFINED__
      __IViewObject2_INTERFACE_DEFINED__ equ <>
      LPVIEWOBJECT2 typedef ptr IViewObject2
      externdef IID_IViewObject2:IID
      ;[...]
      COM_INTERFACE_BEG IViewObject2, IViewObject, <00000127-0000-0000-C000-000000000046>
        COM_MTD_STD GetExtent, DWORD, LONG, ptr DVTARGETDEVICE, LPSIZEL
      COM_INTERFACE_END
    endif
    ifndef __IDropSource_INTERFACE_DEFINED__
      __IDropSource_INTERFACE_DEFINED__ equ <>
      LPDROPSOURCE typedef ptr IDropSource
      externdef IID_IDropSource:IID
      ;[...]
      COM_INTERFACE_BEG IDropSource, IUnknown, <00000121-0000-0000-C000-000000000046>
        COM_MTD_STD QueryContinueDrag, BOOL, DWORD
        COM_MTD_STD GiveFeedback, DWORD
      COM_INTERFACE_END
    endif
    ifndef __IDropTarget_INTERFACE_DEFINED__
      __IDropTarget_INTERFACE_DEFINED__ equ <>
      LPDROPTARGET typedef ptr IDropTarget
      MK_ALT equ (20h)
      DROPEFFECT_NONE equ (0)
      DROPEFFECT_COPY equ (1)
      DROPEFFECT_MOVE equ (2)
      DROPEFFECT_LINK equ (4)
      DROPEFFECT_SCROLL equ (80000000h)
      DD_DEFSCROLLINSET equ (11)
      DD_DEFSCROLLDELAY equ (50)
      DD_DEFSCROLLINTERVAL equ (50)
      DD_DEFDRAGDELAY equ (200)
      DD_DEFDRAGMINDIST equ (2)
      externdef IID_IDropTarget:IID
      ;[...]
      COM_INTERFACE_BEG IDropTarget, IUnknown, <00000122-0000-0000-C000-000000000046>
        COM_MTD_STD DragEnter, ptr IDataObject, DWORD, POINTL, ptr DWORD
        COM_MTD_STD DragOver, DWORD, POINTL, ptr DWORD
        COM_MTD_STD DragLeave
        COM_MTD_STD Drop, ptr IDataObject, DWORD, POINTL, ptr DWORD
      COM_INTERFACE_END
    endif
    ifndef __IDropSourceNotify_INTERFACE_DEFINED__
      __IDropSourceNotify_INTERFACE_DEFINED__ equ <>
      externdef IID_IDropSourceNotify:IID
      ;[...]
      COM_INTERFACE_BEG IDropSourceNotify, IUnknown, <0000012B-0000-0000-C000-000000000046>
        COM_MTD_STD DragEnterTarget, HWND
        COM_MTD_STD DragLeaveTarget
      COM_INTERFACE_END
    endif
    ifndef __IEnterpriseDropTarget_INTERFACE_DEFINED__
      __IEnterpriseDropTarget_INTERFACE_DEFINED__ equ <>
      externdef IID_IEnterpriseDropTarget:IID
      ;[...]
      COM_INTERFACE_BEG IEnterpriseDropTarget, IUnknown, <390E3878-FD55-4E18-819D-4682081C0CFD>
        COM_MTD_STD SetDropSourceEnterpriseId, LPCWSTR
        COM_MTD_STD IsEvaluatingEdpPolicy, ptr BOOL
      COM_INTERFACE_END
    endif
    CFSTR_ENTERPRISE_ID equ <(TEXT("EnterpriseDataProtectionId"))>
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    externdef __MIDL_itf_oleidl_0000_0024_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_oleidl_0000_0024_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IEnumOLEVERB_INTERFACE_DEFINED__
      __IEnumOLEVERB_INTERFACE_DEFINED__ equ <>
      LPENUMOLEVERB typedef ptr IEnumOLEVERB
      OLEVERB struct @Align
        lVerb LONG ?
        lpszVerbName LPOLESTR ?
        fuFlags DWORD ?
        grfAttribs DWORD ?
      OLEVERB ends
      tagOLEVERB typedef OLEVERB
      LPOLEVERB typedef ptr OLEVERB
      OLEVERBATTRIB typedef SDWORD
      OLEVERBATTRIB_NEVERDIRTIES equ 1
      OLEVERBATTRIB_ONCONTAINERMENU equ 2
      tagOLEVERBATTRIB typedef OLEVERBATTRIB

      externdef IID_IEnumOLEVERB:IID
      ;[...]
      COM_INTERFACE_BEG IEnumOLEVERB, IUnknown, <00000104-0000-0000-C000-000000000046>
        COM_MTD_STD Next, ULONG, LPOLEVERB, ptr ULONG
        COM_MTD_STD Skip, ULONG
        COM_MTD_STD Reset
        COM_MTD_STD Clone, ptr ptr IEnumOLEVERB
      COM_INTERFACE_END
      @ProtoOnce IEnumOLEVERB_RemoteNext_Proxy, <WIN_STD_CALL_CONV :ptr IEnumOLEVERB, :ULONG, :LPOLEVERB, :ptr ULONG>
      @ProtoOnce IEnumOLEVERB_RemoteNext_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
  endif
  externdef __MIDL_itf_oleidl_0000_0025_v0_0_c_ifspec:RPC_IF_HANDLE
  externdef __MIDL_itf_oleidl_0000_0025_v0_0_s_ifspec:RPC_IF_HANDLE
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
  @ProtoOnce HGLOBAL_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HGLOBAL>
  @ProtoOnce HGLOBAL_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HGLOBAL>
  @ProtoOnce HGLOBAL_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HGLOBAL>
  @ProtoOnce HGLOBAL_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HGLOBAL>
  @ProtoOnce HMENU_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HMENU>
  @ProtoOnce HMENU_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HMENU>
  @ProtoOnce HMENU_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HMENU>
  @ProtoOnce HMENU_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HMENU>
  @ProtoOnce HWND_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HWND>
  @ProtoOnce HWND_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HWND>
  @ProtoOnce HWND_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HWND>
  @ProtoOnce HWND_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HWND>
  @ProtoOnce STGMEDIUM_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr STGMEDIUM>
  @ProtoOnce STGMEDIUM_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr STGMEDIUM>
  @ProtoOnce STGMEDIUM_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr STGMEDIUM>
  @ProtoOnce STGMEDIUM_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr STGMEDIUM>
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
  @ProtoOnce HGLOBAL_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HGLOBAL>
  @ProtoOnce HGLOBAL_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HGLOBAL>
  @ProtoOnce HGLOBAL_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HGLOBAL>
  @ProtoOnce HGLOBAL_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HGLOBAL>
  @ProtoOnce HMENU_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HMENU>
  @ProtoOnce HMENU_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HMENU>
  @ProtoOnce HMENU_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HMENU>
  @ProtoOnce HMENU_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HMENU>
  @ProtoOnce HWND_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HWND>
  @ProtoOnce HWND_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HWND>
  @ProtoOnce HWND_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HWND>
  @ProtoOnce HWND_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HWND>
  @ProtoOnce STGMEDIUM_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr STGMEDIUM>
  @ProtoOnce STGMEDIUM_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr STGMEDIUM>
  @ProtoOnce STGMEDIUM_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr STGMEDIUM>
  @ProtoOnce STGMEDIUM_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr STGMEDIUM>
  @ProtoOnce IOleCache2_UpdateCache_Proxy, <WIN_STD_CALL_CONV :ptr IOleCache2, :LPDATAOBJECT, :DWORD, :LPVOID>
  @ProtoOnce IOleCache2_UpdateCache_Stub, <WIN_STD_CALL_CONV :ptr IOleCache2, :LPDATAOBJECT, :DWORD, :LONG_PTR>
  @ProtoOnce IOleInPlaceActiveObject_TranslateAccelerator_Proxy, <WIN_STD_CALL_CONV :ptr IOleInPlaceActiveObject, :LPMSG>
  @ProtoOnce IOleInPlaceActiveObject_TranslateAccelerator_Stub, <WIN_STD_CALL_CONV :ptr IOleInPlaceActiveObject>
  @ProtoOnce IOleInPlaceActiveObject_ResizeBorder_Proxy, <WIN_STD_CALL_CONV :ptr IOleInPlaceActiveObject, :LPCRECT, :ptr IOleInPlaceUIWindow, :BOOL>
  @ProtoOnce IOleInPlaceActiveObject_ResizeBorder_Stub, <WIN_STD_CALL_CONV :ptr IOleInPlaceActiveObject, :LPCRECT, :REFIID, :ptr IOleInPlaceUIWindow, :BOOL>
  @ProtoOnce IViewObject_Draw_Proxy, <WIN_STD_CALL_CONV :ptr IViewObject, :DWORD, :LONG, :ptr, :ptr DVTARGETDEVICE, :HDC, :HDC, :LPCRECTL, :LPCRECTL, :POINTER, :ULONG_PTR>
  @ProtoOnce IViewObject_Draw_Stub, <WIN_STD_CALL_CONV :ptr IViewObject, :DWORD, :LONG, :ULONG_PTR, :ptr DVTARGETDEVICE, :HDC, :HDC, :LPCRECTL, :LPCRECTL, :ptr IContinue>
  @ProtoOnce IViewObject_GetColorSet_Proxy, <WIN_STD_CALL_CONV :ptr IViewObject, :DWORD, :LONG, :ptr, :ptr DVTARGETDEVICE, :HDC, :ptr ptr LOGPALETTE>
  @ProtoOnce IViewObject_GetColorSet_Stub, <WIN_STD_CALL_CONV :ptr IViewObject, :DWORD, :LONG, :ULONG_PTR, :ptr DVTARGETDEVICE, :ULONG_PTR, :ptr ptr LOGPALETTE>
  @ProtoOnce IViewObject_Freeze_Proxy, <WIN_STD_CALL_CONV :ptr IViewObject, :DWORD, :LONG, :ptr, :ptr DWORD>
  @ProtoOnce IViewObject_Freeze_Stub, <WIN_STD_CALL_CONV :ptr IViewObject, :DWORD, :LONG, :ULONG_PTR, :ptr DWORD>
  @ProtoOnce IViewObject_GetAdvise_Proxy, <WIN_STD_CALL_CONV :ptr IViewObject, :ptr DWORD, :ptr DWORD, :ptr ptr IAdviseSink>
  @ProtoOnce IViewObject_GetAdvise_Stub, <WIN_STD_CALL_CONV :ptr IViewObject, :ptr DWORD, :ptr DWORD, :ptr ptr IAdviseSink>
  @ProtoOnce IEnumOLEVERB_Next_Proxy, <WIN_STD_CALL_CONV :ptr IEnumOLEVERB, :ULONG, :LPOLEVERB, :ptr ULONG>
  @ProtoOnce IEnumOLEVERB_Next_Stub, <WIN_STD_CALL_CONV :ptr IEnumOLEVERB, :ULONG, :LPOLEVERB, :ptr ULONG>
  ;[...]
endif
