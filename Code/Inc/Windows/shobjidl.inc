;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 16:42:51
;(C) G. Friedrich April 2024
;Source file: z:\tmp\run\old\ce\header\10.0.22000.0\um\shobjidl.h
;             Created on (UTC) 11/09/2021 17:40:36
;             Last modified on (UTC) 11/09/2021 17:40:36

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
ifndef __shobjidl_h__
  __shobjidl_h__ equ <>
  ifndef DECLSPEC_XFGVIRT
    ;[...]
    DECLSPEC_XFGVIRT macro base, func
      exitm <>
    endm
  endif
  ifndef __IQueryCodePage_FWD_DEFINED__
    __IQueryCodePage_FWD_DEFINED__ equ <>
  endif
  ifndef __IFolderViewOptions_FWD_DEFINED__
    __IFolderViewOptions_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellView3_FWD_DEFINED__
    __IShellView3_FWD_DEFINED__ equ <>
  endif
  ifndef __ISearchBoxInfo_FWD_DEFINED__
    __ISearchBoxInfo_FWD_DEFINED__ equ <>
  endif
  ifndef __IVisualProperties_FWD_DEFINED__
    __IVisualProperties_FWD_DEFINED__ equ <>
  endif
  ifndef __ICommDlgBrowser3_FWD_DEFINED__
    __ICommDlgBrowser3_FWD_DEFINED__ equ <>
  endif
  ifndef __IUserAccountChangeCallback_FWD_DEFINED__
    __IUserAccountChangeCallback_FWD_DEFINED__ equ <>
  endif
  ifndef __IStreamAsync_FWD_DEFINED__
    __IStreamAsync_FWD_DEFINED__ equ <>
  endif
  ifndef __IStreamUnbufferedInfo_FWD_DEFINED__
    __IStreamUnbufferedInfo_FWD_DEFINED__ equ <>
  endif
  ifndef __IDragSourceHelper2_FWD_DEFINED__
    __IDragSourceHelper2_FWD_DEFINED__ equ <>
  endif
  ifndef __IHWEventHandler_FWD_DEFINED__
    __IHWEventHandler_FWD_DEFINED__ equ <>
  endif
  ifndef __IHWEventHandler2_FWD_DEFINED__
    __IHWEventHandler2_FWD_DEFINED__ equ <>
  endif
  ifndef __IQueryCancelAutoPlay_FWD_DEFINED__
    __IQueryCancelAutoPlay_FWD_DEFINED__ equ <>
  endif
  ifndef __IDynamicHWHandler_FWD_DEFINED__
    __IDynamicHWHandler_FWD_DEFINED__ equ <>
  endif
  ifndef __IUserNotificationCallback_FWD_DEFINED__
    __IUserNotificationCallback_FWD_DEFINED__ equ <>
  endif
  ifndef __IUserNotification2_FWD_DEFINED__
    __IUserNotification2_FWD_DEFINED__ equ <>
  endif
  ifndef __IDeskBand2_FWD_DEFINED__
    __IDeskBand2_FWD_DEFINED__ equ <>
  endif
  ifndef __IStartMenuPinnedList_FWD_DEFINED__
    __IStartMenuPinnedList_FWD_DEFINED__ equ <>
  endif
  ifndef __ICDBurn_FWD_DEFINED__
    __ICDBurn_FWD_DEFINED__ equ <>
  endif
  ifndef __IWizardSite_FWD_DEFINED__
    __IWizardSite_FWD_DEFINED__ equ <>
  endif
  ifndef __IWizardExtension_FWD_DEFINED__
    __IWizardExtension_FWD_DEFINED__ equ <>
  endif
  ifndef __IWebWizardExtension_FWD_DEFINED__
    __IWebWizardExtension_FWD_DEFINED__ equ <>
  endif
  ifndef __IPublishingWizard_FWD_DEFINED__
    __IPublishingWizard_FWD_DEFINED__ equ <>
  endif
  ifndef __IFolderViewHost_FWD_DEFINED__
    __IFolderViewHost_FWD_DEFINED__ equ <>
  endif
  ifndef __IAccessibleObject_FWD_DEFINED__
    __IAccessibleObject_FWD_DEFINED__ equ <>
  endif
  ifndef __IResultsFolder_FWD_DEFINED__
    __IResultsFolder_FWD_DEFINED__ equ <>
  endif
  ifndef __IAutoCompleteDropDown_FWD_DEFINED__
    __IAutoCompleteDropDown_FWD_DEFINED__ equ <>
  endif
  ifndef __ICDBurnExt_FWD_DEFINED__
    __ICDBurnExt_FWD_DEFINED__ equ <>
  endif
  ifndef __IEnumReadyCallback_FWD_DEFINED__
    __IEnumReadyCallback_FWD_DEFINED__ equ <>
  endif
  ifndef __IEnumerableView_FWD_DEFINED__
    __IEnumerableView_FWD_DEFINED__ equ <>
  endif
  ifndef __IInsertItem_FWD_DEFINED__
    __IInsertItem_FWD_DEFINED__ equ <>
  endif
  ifndef __IFolderBandPriv_FWD_DEFINED__
    __IFolderBandPriv_FWD_DEFINED__ equ <>
  endif
  ifndef __IImageRecompress_FWD_DEFINED__
    __IImageRecompress_FWD_DEFINED__ equ <>
  endif
  ifndef __IFileDialogControlEvents_FWD_DEFINED__
    __IFileDialogControlEvents_FWD_DEFINED__ equ <>
  endif
  ifndef __IFileDialog2_FWD_DEFINED__
    __IFileDialog2_FWD_DEFINED__ equ <>
  endif
  ifndef __IApplicationAssociationRegistrationUI_FWD_DEFINED__
    __IApplicationAssociationRegistrationUI_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellRunDll_FWD_DEFINED__
    __IShellRunDll_FWD_DEFINED__ equ <>
  endif
  ifndef __IPreviousVersionsInfo_FWD_DEFINED__
    __IPreviousVersionsInfo_FWD_DEFINED__ equ <>
  endif
  ifndef __IUseToBrowseItem_FWD_DEFINED__
    __IUseToBrowseItem_FWD_DEFINED__ equ <>
  endif
  ifndef __INameSpaceTreeControl2_FWD_DEFINED__
    __INameSpaceTreeControl2_FWD_DEFINED__ equ <>
  endif
  ifndef __INameSpaceTreeControlEvents_FWD_DEFINED__
    __INameSpaceTreeControlEvents_FWD_DEFINED__ equ <>
  endif
  ifndef __INameSpaceTreeControlDropHandler_FWD_DEFINED__
    __INameSpaceTreeControlDropHandler_FWD_DEFINED__ equ <>
  endif
  ifndef __INameSpaceTreeAccessible_FWD_DEFINED__
    __INameSpaceTreeAccessible_FWD_DEFINED__ equ <>
  endif
  ifndef __INameSpaceTreeControlCustomDraw_FWD_DEFINED__
    __INameSpaceTreeControlCustomDraw_FWD_DEFINED__ equ <>
  endif
  ifndef __ITrayDeskBand_FWD_DEFINED__
    __ITrayDeskBand_FWD_DEFINED__ equ <>
  endif
  ifndef __IBandHost_FWD_DEFINED__
    __IBandHost_FWD_DEFINED__ equ <>
  endif
  ifndef __IMarkupCallback_FWD_DEFINED__
    __IMarkupCallback_FWD_DEFINED__ equ <>
  endif
  ifndef __IControlMarkup_FWD_DEFINED__
    __IControlMarkup_FWD_DEFINED__ equ <>
  endif
  ifndef __IComputerInfoChangeNotify_FWD_DEFINED__
    __IComputerInfoChangeNotify_FWD_DEFINED__ equ <>
  endif
  ifndef __IDesktopGadget_FWD_DEFINED__
    __IDesktopGadget_FWD_DEFINED__ equ <>
  endif
  ifndef __QueryCancelAutoPlay_FWD_DEFINED__
    __QueryCancelAutoPlay_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __TimeCategorizer_FWD_DEFINED__
    __TimeCategorizer_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __AlphabeticalCategorizer_FWD_DEFINED__
    __AlphabeticalCategorizer_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __MergedCategorizer_FWD_DEFINED__
    __MergedCategorizer_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __ImageProperties_FWD_DEFINED__
    __ImageProperties_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __CDBurn_FWD_DEFINED__
    __CDBurn_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __StartMenuPin_FWD_DEFINED__
    __StartMenuPin_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __WebWizardHost_FWD_DEFINED__
    __WebWizardHost_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __PublishDropTarget_FWD_DEFINED__
    __PublishDropTarget_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __PublishingWizard_FWD_DEFINED__
    __PublishingWizard_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __InternetPrintOrdering_FWD_DEFINED__
    __InternetPrintOrdering_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __FolderViewHost_FWD_DEFINED__
    __FolderViewHost_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __ExplorerBrowser_FWD_DEFINED__
    __ExplorerBrowser_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __ImageRecompress_FWD_DEFINED__
    __ImageRecompress_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __TrayBandSiteService_FWD_DEFINED__
    __TrayBandSiteService_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __TrayDeskBand_FWD_DEFINED__
    __TrayDeskBand_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __AttachmentServices_FWD_DEFINED__
    __AttachmentServices_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __DocPropShellExtension_FWD_DEFINED__
    __DocPropShellExtension_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __FSCopyHandler_FWD_DEFINED__
    __FSCopyHandler_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __PreviousVersions_FWD_DEFINED__
    __PreviousVersions_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __NamespaceTreeControl_FWD_DEFINED__
    __NamespaceTreeControl_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __IENamespaceTreeControl_FWD_DEFINED__
    __IENamespaceTreeControl_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __ApplicationAssociationRegistrationUI_FWD_DEFINED__
    __ApplicationAssociationRegistrationUI_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __DesktopGadget_FWD_DEFINED__
    __DesktopGadget_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __AccessibilityDockingService_FWD_DEFINED__
    __AccessibilityDockingService_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __ExecuteFolder_FWD_DEFINED__
    __ExecuteFolder_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __VirtualDesktopManager_FWD_DEFINED__
    __VirtualDesktopManager_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __StorageProviderBanners_FWD_DEFINED__
    __StorageProviderBanners_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __IAccessibilityDockingServiceCallback_FWD_DEFINED__
    __IAccessibilityDockingServiceCallback_FWD_DEFINED__ equ <>
  endif
  ifndef __IAccessibilityDockingService_FWD_DEFINED__
    __IAccessibilityDockingService_FWD_DEFINED__ equ <>
  endif
  ifndef __IStorageProviderBanners_FWD_DEFINED__
    __IStorageProviderBanners_FWD_DEFINED__ equ <>
  endif
  ifndef __IStorageProviderCopyHook_FWD_DEFINED__
    __IStorageProviderCopyHook_FWD_DEFINED__ equ <>
  endif
  include objidl.inc
  include oleidl.inc
  include oaidl.inc
  include docobj.inc
  include shtypes.inc
  include comcat.inc
  include propidl.inc
  include prsht.inc
  include propsys.inc
  include ObjectArray.inc
  include shobjidl_core.inc
  ;[...]
  include winapifamily.inc
  ifndef _MSC_EXTENSIONS
  endif
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    include sherrors.inc
    externdef __MIDL_itf_shobjidl_0000_0000_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_0000_0000_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IQueryCodePage_INTERFACE_DEFINED__
      __IQueryCodePage_INTERFACE_DEFINED__ equ <>
      externdef IID_IQueryCodePage:IID
      ;[...]
      COM_INTERFACE_BEG IQueryCodePage, IUnknown, <C7B236CE-EE80-11D0-985F-006008059382>
        COM_MTD_STD GetCodePage, ptr UINT
        COM_MTD_STD SetCodePage, UINT
      COM_INTERFACE_END
    endif
    SYNC_ENGINE_STATE_FLAGS typedef SDWORD
    SESF_NONE equ 0
    SESF_SERVICE_QUOTA_NEARING_LIMIT equ 1h
    SESF_SERVICE_QUOTA_EXCEEDED_LIMIT equ 2h
    SESF_AUTHENTICATION_ERROR equ 4h
    SESF_PAUSED_DUE_TO_METERED_NETWORK equ 8h
    SESF_PAUSED_DUE_TO_DISK_SPACE_FULL equ 10h
    SESF_PAUSED_DUE_TO_CLIENT_POLICY equ 20h
    SESF_PAUSED_DUE_TO_SERVICE_POLICY equ 40h
    SESF_SERVICE_UNAVAILABLE equ 80h
    SESF_PAUSED_DUE_TO_USER_REQUEST equ 100h
    SESF_ALL_FLAGS = (((((((((SESF_NONE or SESF_SERVICE_QUOTA_NEARING_LIMIT) or SESF_SERVICE_QUOTA_EXCEEDED_LIMIT) or SESF_AUTHENTICATION_ERROR) or SESF_PAUSED_DUE_TO_METERED_NETWORK) or SESF_PAUSED_DUE_TO_DISK_SPACE_FULL) or SESF_PAUSED_DUE_TO_CLIENT_POLICY) or SESF_PAUSED_DUE_TO_SERVICE_POLICY) or SESF_SERVICE_UNAVAILABLE) or SESF_PAUSED_DUE_TO_USER_REQUEST)

    DEFINE_ENUM_FLAG_OPERATORS(SYNC_ENGINE_STATE_FLAGS)
    LPVIEWSETTINGS typedef ptr SBYTE
    externdef __MIDL_itf_shobjidl_0000_0001_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_0000_0001_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IFolderViewOptions_INTERFACE_DEFINED__
      __IFolderViewOptions_INTERFACE_DEFINED__ equ <>
      FOLDERVIEWOPTIONS typedef SDWORD
      FVO_DEFAULT equ 0
      FVO_VISTALAYOUT equ 1h
      FVO_CUSTOMPOSITION equ 2h
      FVO_CUSTOMORDERING equ 4h
      FVO_SUPPORTHYPERLINKS equ 8h
      FVO_NOANIMATIONS equ 10h
      FVO_NOSCROLLTIPS equ 20h

      DEFINE_ENUM_FLAG_OPERATORS(FOLDERVIEWOPTIONS)
      externdef IID_IFolderViewOptions:IID
      ;[...]
      COM_INTERFACE_BEG IFolderViewOptions, IUnknown, <3cc974d2-b302-4d36-ad3e-06d93f695d3f>
        COM_MTD_STD SetFolderViewOptions, FOLDERVIEWOPTIONS, FOLDERVIEWOPTIONS
        COM_MTD_STD GetFolderViewOptions, ptr FOLDERVIEWOPTIONS
      COM_INTERFACE_END
    endif
    if (NTDDI_VERSION ge NTDDI_VISTA)
      externdef __MIDL_itf_shobjidl_0000_0002_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_0000_0002_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IShellView3_INTERFACE_DEFINED__
        __IShellView3_INTERFACE_DEFINED__ equ <>
        _SV3CVW3_FLAGS typedef SDWORD
        SV3CVW3_DEFAULT equ 0
        SV3CVW3_NONINTERACTIVE equ 1h
        SV3CVW3_FORCEVIEWMODE equ 2h
        SV3CVW3_FORCEFOLDERFLAGS equ 4h

        SV3CVW3_FLAGS typedef DWORD
        externdef IID_IShellView3:IID
        ;[...]
        COM_INTERFACE_BEG IShellView3, IShellView2, <ec39fa88-f8af-41c5-8421-38bed28f4673>
          COM_MTD_STD CreateViewWindow3, ptr IShellBrowser, ptr IShellView, SV3CVW3_FLAGS, FOLDERFLAGS, FOLDERFLAGS, FOLDERVIEWMODE, ptr SHELLVIEWID, ptr RECT, ptr HWND
        COM_INTERFACE_END
      endif
    endif
    if (NTDDI_VERSION ge NTDDI_WIN7)
      externdef __MIDL_itf_shobjidl_0000_0003_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_0000_0003_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __ISearchBoxInfo_INTERFACE_DEFINED__
        __ISearchBoxInfo_INTERFACE_DEFINED__ equ <>
        externdef IID_ISearchBoxInfo:IID
        ;[...]
        COM_INTERFACE_BEG ISearchBoxInfo, IUnknown, <6af6e03f-d664-4ef4-9626-f7e0ed36755e>
          COM_MTD_STD GetCondition, REFIID, ptr ptr
          COM_MTD_STD GetText, ptr LPWSTR
        COM_INTERFACE_END
      endif
    endif
    if (_WIN32_IE ge _WIN32_IE_IE70)
      externdef __MIDL_itf_shobjidl_0000_0004_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_0000_0004_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IVisualProperties_INTERFACE_DEFINED__
        __IVisualProperties_INTERFACE_DEFINED__ equ <>
        VPWATERMARKFLAGS typedef SDWORD
        VPWF_DEFAULT equ 0
        VPWF_ALPHABLEND equ 1h

        DEFINE_ENUM_FLAG_OPERATORS(VPWATERMARKFLAGS)
        VPCOLORFLAGS typedef SDWORD
        VPCF_TEXT equ 1
        VPCF_BACKGROUND equ 2
        VPCF_SORTCOLUMN equ 3
        VPCF_SUBTEXT equ 4
        VPCF_TEXTBACKGROUND equ 5

        externdef IID_IVisualProperties:IID
        ;[...]
        COM_INTERFACE_BEG IVisualProperties, IUnknown, <e693cf68-d967-4112-8763-99172aee5e5a>
          COM_MTD_STD SetWatermark, HBITMAP, VPWATERMARKFLAGS
          COM_MTD_STD SetColor, VPCOLORFLAGS, COLORREF
          COM_MTD_STD GetColor, VPCOLORFLAGS, ptr COLORREF
          COM_MTD_STD SetItemHeight, SDWORD
          COM_MTD_STD GetItemHeight, ptr SDWORD
          COM_MTD_STD SetFont, ptr LOGFONTW, BOOL
          COM_MTD_STD GetFont, ptr LOGFONTW
          COM_MTD_STD SetTheme, LPCWSTR, LPCWSTR
        COM_INTERFACE_END
      endif
    endif
    if (_WIN32_IE ge _WIN32_IE_IE70)
      externdef __MIDL_itf_shobjidl_0000_0005_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_0000_0005_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __ICommDlgBrowser3_INTERFACE_DEFINED__
        __ICommDlgBrowser3_INTERFACE_DEFINED__ equ <>
        externdef IID_ICommDlgBrowser3:IID
        ;[...]
        COM_INTERFACE_BEG ICommDlgBrowser3, ICommDlgBrowser2, <c8ad25a1-3294-41ee-8165-71174bd01c57>
          COM_MTD_STD OnColumnClicked, ptr IShellView, SDWORD
          COM_MTD_STD GetCurrentFilter, LPWSTR, SDWORD
          COM_MTD_STD OnPreViewCreated, ptr IShellView
        COM_INTERFACE_END
      endif
    endif
    externdef __MIDL_itf_shobjidl_0000_0006_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_0000_0006_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IUserAccountChangeCallback_INTERFACE_DEFINED__
      __IUserAccountChangeCallback_INTERFACE_DEFINED__ equ <>
      externdef IID_IUserAccountChangeCallback:IID
      ;[...]
      COM_INTERFACE_BEG IUserAccountChangeCallback, IUnknown, <a561e69a-b4b8-4113-91a5-64c6bcca3430>
        COM_MTD_STD OnPictureChange, LPCWSTR
      COM_INTERFACE_END
    endif
    ;[...]
    externdef __MIDL_itf_shobjidl_0000_0007_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_0000_0007_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IStreamAsync_INTERFACE_DEFINED__
      __IStreamAsync_INTERFACE_DEFINED__ equ <>
      externdef IID_IStreamAsync:IID
      ;[...]
      COM_INTERFACE_BEG IStreamAsync, IStream, <fe0b6665-e0ca-49b9-a178-2b5cb48d92a5>
        COM_MTD_STD ReadAsync, ptr, DWORD, LPDWORD, LPOVERLAPPED
        COM_MTD_STD WriteAsync, ptr, DWORD, LPDWORD, LPOVERLAPPED
        COM_MTD_STD OverlappedResult, LPOVERLAPPED, LPDWORD, BOOL
        COM_MTD_STD CancelIo
      COM_INTERFACE_END
    endif
    ifndef __IStreamUnbufferedInfo_INTERFACE_DEFINED__
      __IStreamUnbufferedInfo_INTERFACE_DEFINED__ equ <>
      externdef IID_IStreamUnbufferedInfo:IID
      ;[...]
      COM_INTERFACE_BEG IStreamUnbufferedInfo, IUnknown, <8a68fdda-1fdc-4c20-8ceb-416643b5a625>
        COM_MTD_STD GetSectorSize, ptr ULONG
      COM_INTERFACE_END
    endif
    if (_WIN32_IE ge _WIN32_IE_IE70)
      @DefProto DllImport, SHRemovePersonalPropertyValues, WIN_STD_CALL_CONV,, <:ptr IShellItemArray>, 4
      @DefProto DllImport, SHAddDefaultPropertiesByExt, WIN_STD_CALL_CONV,, <:PCWSTR, :ptr IPropertyStore>, 8
      @DefProto DllImport, SHCreateDefaultPropertiesOp, WIN_STD_CALL_CONV,, <:ptr IShellItem, :ptr ptr IFileOperation>, 8
      @DefProto DllImport, SHSetDefaultProperties, WIN_STD_CALL_CONV,, <:HWND, :ptr IShellItem, :DWORD, :ptr IFileOperationProgressSink>, 16
    endif
    if (NTDDI_VERSION ge NTDDI_WIN2K)
      if (NTDDI_VERSION ge NTDDI_VISTA)
        DSH_FLAGS typedef SDWORD
        DSH_ALLOWDROPDESCRIPTIONTEXT equ 1h

        DEFINE_ENUM_FLAG_OPERATORS(DSH_FLAGS)
        externdef __MIDL_itf_shobjidl_0000_0009_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_shobjidl_0000_0009_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IDragSourceHelper2_INTERFACE_DEFINED__
          __IDragSourceHelper2_INTERFACE_DEFINED__ equ <>
          externdef IID_IDragSourceHelper2:IID
          ;[...]
          COM_INTERFACE_BEG IDragSourceHelper2, IDragSourceHelper, <83E07D0D-0C5F-4163-BF1A-60B274051E40>
            COM_MTD_STD SetFlags, DWORD
          COM_INTERFACE_END
        endif
      endif
    endif
    externdef __MIDL_itf_shobjidl_0000_0010_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_0000_0010_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IHWEventHandler_INTERFACE_DEFINED__
      __IHWEventHandler_INTERFACE_DEFINED__ equ <>
      externdef IID_IHWEventHandler:IID
      ;[...]
      COM_INTERFACE_BEG IHWEventHandler, IUnknown, <C1FB73D0-EC3A-4ba2-B512-8CDB9187B6D1>
        COM_MTD_STD Initialize, LPCWSTR
        COM_MTD_STD HandleEvent, LPCWSTR, LPCWSTR, LPCWSTR
        COM_MTD_STD HandleEventWithContent, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, ptr IDataObject
      COM_INTERFACE_END
    endif
    ifndef __IHWEventHandler2_INTERFACE_DEFINED__
      __IHWEventHandler2_INTERFACE_DEFINED__ equ <>
      externdef IID_IHWEventHandler2:IID
      ;[...]
      COM_INTERFACE_BEG IHWEventHandler2, IHWEventHandler, <CFCC809F-295D-42e8-9FFC-424B33C487E6>
        COM_MTD_STD HandleEventWithHWND, LPCWSTR, LPCWSTR, LPCWSTR, HWND
      COM_INTERFACE_END
    endif
    ifndef __IQueryCancelAutoPlay_INTERFACE_DEFINED__
      __IQueryCancelAutoPlay_INTERFACE_DEFINED__ equ <>
      externdef IID_IQueryCancelAutoPlay:IID
      ;[...]
      COM_INTERFACE_BEG IQueryCancelAutoPlay, IUnknown, <DDEFE873-6997-4e68-BE26-39B633ADBE12>
        COM_MTD_STD AllowAutoPlay, LPCWSTR, DWORD, LPCWSTR, DWORD
      COM_INTERFACE_END
    endif
    if (NTDDI_VERSION ge NTDDI_VISTA)
      externdef __MIDL_itf_shobjidl_0000_0013_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_0000_0013_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IDynamicHWHandler_INTERFACE_DEFINED__
        __IDynamicHWHandler_INTERFACE_DEFINED__ equ <>
        externdef IID_IDynamicHWHandler:IID
        ;[...]
        COM_INTERFACE_BEG IDynamicHWHandler, IUnknown, <DC2601D7-059E-42fc-A09D-2AFD21B6D5F7>
          COM_MTD_STD GetDynamicInfo, LPCWSTR, DWORD, ptr LPWSTR
        COM_INTERFACE_END
      endif
    endif
    externdef __MIDL_itf_shobjidl_0000_0014_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_0000_0014_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IUserNotificationCallback_INTERFACE_DEFINED__
      __IUserNotificationCallback_INTERFACE_DEFINED__ equ <>
      externdef IID_IUserNotificationCallback:IID
      ;[...]
      COM_INTERFACE_BEG IUserNotificationCallback, IUnknown, <19108294-0441-4AFF-8013-FA0A730B0BEA>
        COM_MTD_STD OnBalloonUserClick, ptr POINT
        COM_MTD_STD OnLeftClick, ptr POINT
        COM_MTD_STD OnContextMenu, ptr POINT
      COM_INTERFACE_END
    endif
    ifndef __IUserNotification2_INTERFACE_DEFINED__
      __IUserNotification2_INTERFACE_DEFINED__ equ <>
      externdef IID_IUserNotification2:IID
      ;[...]
      COM_INTERFACE_BEG IUserNotification2, IUnknown, <215913CC-57EB-4FAB-AB5A-E5FA7BEA2A6C>
        COM_MTD_STD SetBalloonInfo, LPCWSTR, LPCWSTR, DWORD
        COM_MTD_STD SetBalloonRetry, DWORD, DWORD, UINT
        COM_MTD_STD SetIconInfo, HICON, LPCWSTR
        COM_MTD_STD Show, ptr IQueryContinue, DWORD, ptr IUserNotificationCallback
        COM_MTD_STD PlaySound, LPCWSTR
      COM_INTERFACE_END
    endif
    if (NTDDI_VERSION ge NTDDI_VISTA)
      externdef __MIDL_itf_shobjidl_0000_0016_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_0000_0016_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IDeskBand2_INTERFACE_DEFINED__
        __IDeskBand2_INTERFACE_DEFINED__ equ <>
        externdef IID_IDeskBand2:IID
        ;[...]
        COM_INTERFACE_BEG IDeskBand2, IDeskBand, <79D16DE4-ABEE-4021-8D9D-9169B261D657>
          COM_MTD_STD CanRenderComposited, ptr BOOL
          COM_MTD_STD SetCompositionState, BOOL
          COM_MTD_STD GetCompositionState, ptr BOOL
        COM_INTERFACE_END
      endif
    endif
    externdef __MIDL_itf_shobjidl_0000_0017_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_0000_0017_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IStartMenuPinnedList_INTERFACE_DEFINED__
      __IStartMenuPinnedList_INTERFACE_DEFINED__ equ <>
      externdef IID_IStartMenuPinnedList:IID
      ;[...]
      COM_INTERFACE_BEG IStartMenuPinnedList, IUnknown, <4CD19ADA-25A5-4A32-B3B7-347BEE5BE36B>
        COM_MTD_STD RemoveFromList, ptr IShellItem
      COM_INTERFACE_END
    endif
    ifndef __ICDBurn_INTERFACE_DEFINED__
      __ICDBurn_INTERFACE_DEFINED__ equ <>
      externdef IID_ICDBurn:IID
      ;[...]
      COM_INTERFACE_BEG ICDBurn, IUnknown, <3d73a659-e5d0-4d42-afc0-5121ba425c8d>
        COM_MTD_STD GetRecorderDriveLetter, LPWSTR, UINT
        COM_MTD_STD Burn, HWND
        COM_MTD_STD HasRecordableDrive, ptr BOOL
      COM_INTERFACE_END
    endif
    IDD_WIZEXTN_FIRST equ 5000h
    IDD_WIZEXTN_LAST equ 5100h
    externdef __MIDL_itf_shobjidl_0000_0019_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_0000_0019_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IWizardSite_INTERFACE_DEFINED__
      __IWizardSite_INTERFACE_DEFINED__ equ <>
      externdef IID_IWizardSite:IID
      ;[...]
      COM_INTERFACE_BEG IWizardSite, IUnknown, <88960f5b-422f-4e7b-8013-73415381c3c3>
        COM_MTD_STD GetPreviousPage, ptr HPROPSHEETPAGE
        COM_MTD_STD GetNextPage, ptr HPROPSHEETPAGE
        COM_MTD_STD GetCancelledPage, ptr HPROPSHEETPAGE
      COM_INTERFACE_END
    endif
    SID_WizardSite equ <IID_IWizardSite>
    externdef __MIDL_itf_shobjidl_0000_0020_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_0000_0020_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IWizardExtension_INTERFACE_DEFINED__
      __IWizardExtension_INTERFACE_DEFINED__ equ <>
      externdef IID_IWizardExtension:IID
      ;[...]
      COM_INTERFACE_BEG IWizardExtension, IUnknown, <c02ea696-86cc-491e-9b23-74394a0444a8>
        COM_MTD_STD AddPages, ptr HPROPSHEETPAGE, UINT, ptr UINT
        COM_MTD_STD GetFirstPage, ptr HPROPSHEETPAGE
        COM_MTD_STD GetLastPage, ptr HPROPSHEETPAGE
      COM_INTERFACE_END
    endif
    ifndef __IWebWizardExtension_INTERFACE_DEFINED__
      __IWebWizardExtension_INTERFACE_DEFINED__ equ <>
      externdef IID_IWebWizardExtension:IID
      ;[...]
      COM_INTERFACE_BEG IWebWizardExtension, IWizardExtension, <0e6b3f66-98d1-48c0-a222-fbde74e2fbc5>
        COM_MTD_STD SetInitialURL, LPCWSTR
        COM_MTD_STD SetErrorURL, LPCWSTR
      COM_INTERFACE_END
    endif
    SID_WebWizardHost equ <IID_IWebWizardExtension>
    SHPWHF_NORECOMPRESS equ 00000001h
    SHPWHF_NONETPLACECREATE equ 00000002h
    SHPWHF_NOFILESELECTOR equ 00000004h
    SHPWHF_USEMRU equ 00000008h
    if (NTDDI_VERSION ge NTDDI_VISTA)
      SHPWHF_ANYLOCATION equ 00000100h
    endif
    SHPWHF_VALIDATEVIAWEBFOLDERS equ 00010000h
    externdef __MIDL_itf_shobjidl_0000_0022_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_0000_0022_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IPublishingWizard_INTERFACE_DEFINED__
      __IPublishingWizard_INTERFACE_DEFINED__ equ <>
      externdef IID_IPublishingWizard:IID
      ;[...]
      COM_INTERFACE_BEG IPublishingWizard, IWizardExtension, <aa9198bb-ccec-472d-beed-19a4f6733f7a>
        COM_MTD_STD Initialize, ptr IDataObject, DWORD, LPCWSTR
        COM_MTD_STD GetTransferManifest, ptr HRESULT, ptr ptr IXMLDOMDocument
      COM_INTERFACE_END
    endif
    if (NTDDI_VERSION ge NTDDI_WINXP) or (_WIN32_IE ge _WIN32_IE_IE70)
      externdef __MIDL_itf_shobjidl_0000_0023_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_0000_0023_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IFolderViewHost_INTERFACE_DEFINED__
        __IFolderViewHost_INTERFACE_DEFINED__ equ <>
        externdef IID_IFolderViewHost:IID
        ;[...]
        COM_INTERFACE_BEG IFolderViewHost, IUnknown, <1ea58f02-d55a-411d-b09e-9e65ac21605b>
          COM_MTD_STD Initialize, HWND, ptr IDataObject, ptr RECT
        COM_INTERFACE_END
      endif
      if (_WIN32_IE ge _WIN32_IE_IE70)
        externdef __MIDL_itf_shobjidl_0000_0024_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_shobjidl_0000_0024_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IAccessibleObject_INTERFACE_DEFINED__
          __IAccessibleObject_INTERFACE_DEFINED__ equ <>
          externdef IID_IAccessibleObject:IID
          ;[...]
          COM_INTERFACE_BEG IAccessibleObject, IUnknown, <95A391C5-9ED4-4c28-8401-AB9E06719E11>
            COM_MTD_STD SetAccessibleName, LPCWSTR
          COM_INTERFACE_END
        endif
      endif
      externdef __MIDL_itf_shobjidl_0000_0025_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_0000_0025_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IResultsFolder_INTERFACE_DEFINED__
        __IResultsFolder_INTERFACE_DEFINED__ equ <>
        externdef IID_IResultsFolder:IID
        ;[...]
        COM_INTERFACE_BEG IResultsFolder, IUnknown, <96E5AE6D-6AE1-4b1c-900C-C6480EAA8828>
          COM_MTD_STD AddItem, ptr IShellItem
          COM_MTD_STD AddIDList, PCIDLIST_ABSOLUTE, ptr PITEMID_CHILD
          COM_MTD_STD RemoveItem, ptr IShellItem
          COM_MTD_STD RemoveIDList, PCIDLIST_ABSOLUTE
          COM_MTD_STD RemoveAll
        COM_INTERFACE_END
        @ProtoOnce IResultsFolder_RemoteAddIDList_Proxy, <WIN_STD_CALL_CONV :ptr IResultsFolder, :PCIDLIST_ABSOLUTE, :ptr PITEMID_CHILD>
        @ProtoOnce IResultsFolder_RemoteAddIDList_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      endif
      if (_WIN32_IE ge _WIN32_IE_IE70)
      endif
    endif
    ACDD_VISIBLE equ 0001h
    externdef __MIDL_itf_shobjidl_0000_0026_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_0000_0026_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IAutoCompleteDropDown_INTERFACE_DEFINED__
      __IAutoCompleteDropDown_INTERFACE_DEFINED__ equ <>
      externdef IID_IAutoCompleteDropDown:IID
      ;[...]
      COM_INTERFACE_BEG IAutoCompleteDropDown, IUnknown, <3CD141F4-3C6A-11d2-BCAA-00C04FD929DB>
        COM_MTD_STD GetDropDownStatus, ptr DWORD, ptr LPWSTR
        COM_MTD_STD ResetEnumerator
      COM_INTERFACE_END
    endif
    if (NTDDI_VERSION ge NTDDI_WINXP)
      PROPSTR_EXTENSIONCOMPLETIONSTATE equ <L("ExtensionCompletionState")>
      tagCDBURNINGEXTENSIONRET typedef SDWORD
      CDBE_RET_DEFAULT equ 0
      CDBE_RET_DONTRUNOTHEREXTS equ 1h
      CDBE_RET_STOPWIZARD equ 2h

      SID_CDWizardHost equ <IID_ICDBurnExt>
      _CDBE_ACTIONS typedef SDWORD
      CDBE_TYPE_MUSIC equ 1h
      CDBE_TYPE_DATA equ 2h
      CDBE_TYPE_ALL equ 0ffffffffh

      CDBE_ACTIONS typedef DWORD
      externdef __MIDL_itf_shobjidl_0000_0027_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_0000_0027_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __ICDBurnExt_INTERFACE_DEFINED__
        __ICDBurnExt_INTERFACE_DEFINED__ equ <>
        externdef IID_ICDBurnExt:IID
        ;[...]
        COM_INTERFACE_BEG ICDBurnExt, IUnknown, <2271dcca-74fc-4414-8fb7-c56b05ace2d7>
          COM_MTD_STD GetSupportedActionTypes, ptr CDBE_ACTIONS
        COM_INTERFACE_END
      endif
    endif
    externdef __MIDL_itf_shobjidl_0000_0028_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_0000_0028_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IEnumReadyCallback_INTERFACE_DEFINED__
      __IEnumReadyCallback_INTERFACE_DEFINED__ equ <>
      externdef IID_IEnumReadyCallback:IID
      ;[...]
      COM_INTERFACE_BEG IEnumReadyCallback, IUnknown, <61E00D45-8FFF-4e60-924E-6537B61612DD>
        COM_MTD_STD EnumReady
      COM_INTERFACE_END
    endif
    ifndef __IEnumerableView_INTERFACE_DEFINED__
      __IEnumerableView_INTERFACE_DEFINED__ equ <>
      externdef IID_IEnumerableView:IID
      ;[...]
      COM_INTERFACE_BEG IEnumerableView, IUnknown, <8C8BF236-1AEC-495f-9894-91D57C3C686F>
        COM_MTD_STD SetEnumReadyCallback, ptr IEnumReadyCallback
        COM_MTD_STD CreateEnumIDListFromContents, PCIDLIST_ABSOLUTE, DWORD, ptr ptr IEnumIDList
      COM_INTERFACE_END
    endif
    SID_EnumerableView equ <IID_IEnumerableView>
    if (NTDDI_VERSION ge NTDDI_WINXP) or (_WIN32_IE ge _WIN32_IE_IE70)
      externdef __MIDL_itf_shobjidl_0000_0030_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_0000_0030_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IInsertItem_INTERFACE_DEFINED__
        __IInsertItem_INTERFACE_DEFINED__ equ <>
        externdef IID_IInsertItem:IID
        ;[...]
        COM_INTERFACE_BEG IInsertItem, IUnknown, <D2B57227-3D23-4b95-93C0-492BD454C356>
          COM_MTD_STD InsertItem, PCUIDLIST_RELATIVE
        COM_INTERFACE_END
      endif
      if (NTDDI_VERSION ge NTDDI_WINXP)
        externdef __MIDL_itf_shobjidl_0000_0031_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_shobjidl_0000_0031_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IFolderBandPriv_INTERFACE_DEFINED__
          __IFolderBandPriv_INTERFACE_DEFINED__ equ <>
          externdef IID_IFolderBandPriv:IID
          ;[...]
          COM_INTERFACE_BEG IFolderBandPriv, IUnknown, <47c01f95-e185-412c-b5c5-4f27df965aea>
            COM_MTD_STD SetCascade, BOOL
            COM_MTD_STD SetAccelerators, BOOL
            COM_MTD_STD SetNoIcons, BOOL
            COM_MTD_STD SetNoText, BOOL
          COM_INTERFACE_END
        endif
        ifndef __IImageRecompress_INTERFACE_DEFINED__
          __IImageRecompress_INTERFACE_DEFINED__ equ <>
          externdef IID_IImageRecompress:IID
          ;[...]
          COM_INTERFACE_BEG IImageRecompress, IUnknown, <505f1513-6b3e-4892-a272-59f8889a4d3e>
            COM_MTD_STD RecompressImage, ptr IShellItem, SDWORD, SDWORD, SDWORD, ptr IStorage, ptr ptr IStream
          COM_INTERFACE_END
        endif
      endif
    endif
    if (NTDDI_VERSION ge NTDDI_VISTA)
      externdef __MIDL_itf_shobjidl_0000_0033_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_0000_0033_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IFileDialogControlEvents_INTERFACE_DEFINED__
        __IFileDialogControlEvents_INTERFACE_DEFINED__ equ <>
        externdef IID_IFileDialogControlEvents:IID
        ;[...]
        COM_INTERFACE_BEG IFileDialogControlEvents, IUnknown, <36116642-D713-4b97-9B83-7484A9D00433>
          COM_MTD_STD OnItemSelected, ptr IFileDialogCustomize, DWORD, DWORD
          COM_MTD_STD OnButtonClicked, ptr IFileDialogCustomize, DWORD
          COM_MTD_STD OnCheckButtonToggled, ptr IFileDialogCustomize, DWORD, BOOL
          COM_MTD_STD OnControlActivating, ptr IFileDialogCustomize, DWORD
        COM_INTERFACE_END
      endif
      ifndef __IFileDialog2_INTERFACE_DEFINED__
        __IFileDialog2_INTERFACE_DEFINED__ equ <>
        externdef IID_IFileDialog2:IID
        ;[...]
        COM_INTERFACE_BEG IFileDialog2, IFileDialog, <61744fc7-85b5-4791-a9b0-272276309b13>
          COM_MTD_STD SetCancelButtonLabel, LPCWSTR
          COM_MTD_STD SetNavigationRoot, ptr IShellItem
        COM_INTERFACE_END
      endif
      ifndef __IApplicationAssociationRegistrationUI_INTERFACE_DEFINED__
        __IApplicationAssociationRegistrationUI_INTERFACE_DEFINED__ equ <>
        externdef IID_IApplicationAssociationRegistrationUI:IID
        ;[...]
        COM_INTERFACE_BEG IApplicationAssociationRegistrationUI, IUnknown, <1f76a169-f994-40ac-8fc8-0959e8874710>
          COM_MTD_STD LaunchAdvancedAssociationUI, LPCWSTR
        COM_INTERFACE_END
      endif
    endif
    externdef __MIDL_itf_shobjidl_0000_0036_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_0000_0036_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IShellRunDll_INTERFACE_DEFINED__
      __IShellRunDll_INTERFACE_DEFINED__ equ <>
      externdef IID_IShellRunDll:IID
      ;[...]
      COM_INTERFACE_BEG IShellRunDll, IUnknown, <fce4bde0-4b68-4b80-8e9c-7426315a7388>
        COM_MTD_STD Run, LPCWSTR
      COM_INTERFACE_END
    endif
    ifndef __IPreviousVersionsInfo_INTERFACE_DEFINED__
      __IPreviousVersionsInfo_INTERFACE_DEFINED__ equ <>
      externdef IID_IPreviousVersionsInfo:IID
      ;[...]
      COM_INTERFACE_BEG IPreviousVersionsInfo, IUnknown, <76e54780-ad74-48e3-a695-3ba9a0aff10d>
        COM_MTD_STD AreSnapshotsAvailable, LPCWSTR, BOOL, ptr BOOL
      COM_INTERFACE_END
    endif
    if (NTDDI_VERSION ge NTDDI_VISTA)
      externdef __MIDL_itf_shobjidl_0000_0038_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_0000_0038_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IUseToBrowseItem_INTERFACE_DEFINED__
        __IUseToBrowseItem_INTERFACE_DEFINED__ equ <>
        externdef IID_IUseToBrowseItem:IID
        ;[...]
        COM_INTERFACE_BEG IUseToBrowseItem, IRelatedItem, <05edda5c-98a3-4717-8adb-c5e7da991eb1>
        COM_INTERFACE_END
      endif
    endif
    DEFINE_GUID SID_SCommandBarState, 0B99EAA5Ch, 3850h, 4400h, 0BCh, 33h, 2Ch, 0E5h, 34h, 04h, 8Bh, 0F8h
    externdef __MIDL_itf_shobjidl_0000_0039_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_0000_0039_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __INameSpaceTreeControl2_INTERFACE_DEFINED__
      __INameSpaceTreeControl2_INTERFACE_DEFINED__ equ <>
      NSTCSTYLE2 typedef SDWORD
      NSTCS2_DEFAULT equ 0
      NSTCS2_INTERRUPTNOTIFICATIONS equ 1h
      NSTCS2_SHOWNULLSPACEMENU equ 2h
      NSTCS2_DISPLAYPADDING equ 4h
      NSTCS2_DISPLAYPINNEDONLY equ 8h
      NTSCS2_NOSINGLETONAUTOEXPAND equ 10h
      NTSCS2_NEVERINSERTNONENUMERATED equ 20h

      DEFINE_ENUM_FLAG_OPERATORS(NSTCSTYLE2)
      externdef IID_INameSpaceTreeControl2:IID
      ;[...]
      COM_INTERFACE_BEG INameSpaceTreeControl2, INameSpaceTreeControl, <7cc7aed8-290e-49bc-8945-c1401cc9306c>
        COM_MTD_STD SetControlStyle, NSTCSTYLE, NSTCSTYLE
        COM_MTD_STD GetControlStyle, NSTCSTYLE, ptr NSTCSTYLE
        COM_MTD_STD SetControlStyle2, NSTCSTYLE2, NSTCSTYLE2
        COM_MTD_STD GetControlStyle2, NSTCSTYLE2, ptr NSTCSTYLE2
      COM_INTERFACE_END
    endif
    NSTCS2_ALLMASK equ (NSTCS2_INTERRUPTNOTIFICATIONS or NSTCS2_SHOWNULLSPACEMENU or NSTCS2_DISPLAYPADDING)
    ISLBUTTON macro x
      exitm <(NSTCECT_LBUTTON eq ((x) and NSTCECT_BUTTON))>
    endm
    ISMBUTTON macro x
      exitm <(NSTCECT_MBUTTON eq ((x) and NSTCECT_BUTTON))>
    endm
    ISRBUTTON macro x
      exitm <(NSTCECT_RBUTTON eq ((x) and NSTCECT_BUTTON))>
    endm
    ISDBLCLICK macro x
      exitm <(NSTCECT_DBLCLICK eq ((x) and NSTCECT_DBLCLICK))>
    endm
    externdef __MIDL_itf_shobjidl_0000_0040_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_0000_0040_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __INameSpaceTreeControlEvents_INTERFACE_DEFINED__
      __INameSpaceTreeControlEvents_INTERFACE_DEFINED__ equ <>
      _NSTCEHITTEST typedef SDWORD
      NSTCEHT_NOWHERE equ 1h
      NSTCEHT_ONITEMICON equ 2h
      NSTCEHT_ONITEMLABEL equ 4h
      NSTCEHT_ONITEMINDENT equ 8h
      NSTCEHT_ONITEMBUTTON equ 10h
      NSTCEHT_ONITEMRIGHT equ 20h
      NSTCEHT_ONITEMSTATEICON equ 40h
      NSTCEHT_ONITEM equ 46h
      NSTCEHT_ONITEMTABBUTTON equ 1000h

      NSTCEHITTEST typedef DWORD
      _NSTCECLICKTYPE typedef SDWORD
      NSTCECT_LBUTTON equ 1h
      NSTCECT_MBUTTON equ 2h
      NSTCECT_RBUTTON equ 3h
      NSTCECT_BUTTON equ 3h
      NSTCECT_DBLCLICK equ 4h

      NSTCECLICKTYPE typedef DWORD
      externdef IID_INameSpaceTreeControlEvents:IID
      ;[...]
      COM_INTERFACE_BEG INameSpaceTreeControlEvents, IUnknown, <93D77985-B3D8-4484-8318-672CDDA002CE>
        COM_MTD_STD OnItemClick, ptr IShellItem, NSTCEHITTEST, NSTCECLICKTYPE
        COM_MTD_STD OnPropertyItemCommit, ptr IShellItem
        COM_MTD_STD OnItemStateChanging, ptr IShellItem, NSTCITEMSTATE, NSTCITEMSTATE
        COM_MTD_STD OnItemStateChanged, ptr IShellItem, NSTCITEMSTATE, NSTCITEMSTATE
        COM_MTD_STD OnSelectionChanged, ptr IShellItemArray
        COM_MTD_STD OnKeyboardInput, UINT, WPARAM, LPARAM
        COM_MTD_STD OnBeforeExpand, ptr IShellItem
        COM_MTD_STD OnAfterExpand, ptr IShellItem
        COM_MTD_STD OnBeginLabelEdit, ptr IShellItem
        COM_MTD_STD OnEndLabelEdit, ptr IShellItem
        COM_MTD_STD OnGetToolTip, ptr IShellItem, LPWSTR, SDWORD
        COM_MTD_STD OnBeforeItemDelete, ptr IShellItem
        COM_MTD_STD OnItemAdded, ptr IShellItem, BOOL
        COM_MTD_STD OnItemDeleted, ptr IShellItem, BOOL
        COM_MTD_STD OnBeforeContextMenu, ptr IShellItem, REFIID, ptr ptr
        COM_MTD_STD OnAfterContextMenu, ptr IShellItem, ptr IContextMenu, REFIID, ptr ptr
        COM_MTD_STD OnBeforeStateImageChange, ptr IShellItem
        COM_MTD_STD OnGetDefaultIconIndex, ptr IShellItem, ptr SDWORD, ptr SDWORD
      COM_INTERFACE_END
    endif
    NSTCDHPOS_ONTOP equ -1
    externdef __MIDL_itf_shobjidl_0000_0041_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_0000_0041_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __INameSpaceTreeControlDropHandler_INTERFACE_DEFINED__
      __INameSpaceTreeControlDropHandler_INTERFACE_DEFINED__ equ <>
      externdef IID_INameSpaceTreeControlDropHandler:IID
      ;[...]
      COM_INTERFACE_BEG INameSpaceTreeControlDropHandler, IUnknown, <F9C665D6-C2F2-4c19-BF33-8322D7352F51>
        COM_MTD_STD OnDragEnter, ptr IShellItem, ptr IShellItemArray, BOOL, DWORD, ptr DWORD
        COM_MTD_STD OnDragOver, ptr IShellItem, ptr IShellItemArray, DWORD, ptr DWORD
        COM_MTD_STD OnDragPosition, ptr IShellItem, ptr IShellItemArray, SDWORD, SDWORD
        COM_MTD_STD OnDrop, ptr IShellItem, ptr IShellItemArray, SDWORD, DWORD, ptr DWORD
        COM_MTD_STD OnDropPosition, ptr IShellItem, ptr IShellItemArray, SDWORD, SDWORD
        COM_MTD_STD OnDragLeave, ptr IShellItem
      COM_INTERFACE_END
    endif
    ifndef __INameSpaceTreeAccessible_INTERFACE_DEFINED__
      __INameSpaceTreeAccessible_INTERFACE_DEFINED__ equ <>
      externdef IID_INameSpaceTreeAccessible:IID
      ;[...]
      COM_INTERFACE_BEG INameSpaceTreeAccessible, IUnknown, <71f312de-43ed-4190-8477-e9536b82350b>
        COM_MTD_STD OnGetDefaultAccessibilityAction, ptr IShellItem, ptr BSTR
        COM_MTD_STD OnDoDefaultAccessibilityAction, ptr IShellItem
        COM_MTD_STD OnGetAccessibilityRole, ptr IShellItem, ptr VARIANT
      COM_INTERFACE_END
    endif
    ifndef __INameSpaceTreeControlCustomDraw_INTERFACE_DEFINED__
      __INameSpaceTreeControlCustomDraw_INTERFACE_DEFINED__ equ <>
      NSTCCUSTOMDRAW struct
        psi POINTER ?
        uItemState UINT ?
        nstcis NSTCITEMSTATE ?
        pszText LPCWSTR ?
        iImage SDWORD ?
        himl HIMAGELIST ?
        iLevel SDWORD ?
        iIndent SDWORD ?
      NSTCCUSTOMDRAW ends
      externdef IID_INameSpaceTreeControlCustomDraw:IID
      ;[...]
      COM_INTERFACE_BEG INameSpaceTreeControlCustomDraw, IUnknown, <2D3BA758-33EE-42d5-BB7B-5F3431D86C78>
        COM_MTD_STD PrePaint, HDC, ptr RECT, ptr LRESULT
        COM_MTD_STD PostPaint, HDC, ptr RECT
        COM_MTD_STD ItemPrePaint, HDC, ptr RECT, ptr NSTCCUSTOMDRAW, ptr COLORREF, ptr COLORREF, ptr LRESULT
        COM_MTD_STD ItemPostPaint, HDC, ptr RECT, ptr NSTCCUSTOMDRAW
      COM_INTERFACE_END
    endif
    if (NTDDI_VERSION ge NTDDI_VISTA)
      externdef __MIDL_itf_shobjidl_0000_0044_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_0000_0044_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __ITrayDeskBand_INTERFACE_DEFINED__
        __ITrayDeskBand_INTERFACE_DEFINED__ equ <>
        externdef IID_ITrayDeskBand:IID
        ;[...]
        COM_INTERFACE_BEG ITrayDeskBand, IUnknown, <6D67E846-5B9C-4db8-9CBC-DDE12F4254F1>
          COM_MTD_STD ShowDeskBand, REFCLSID
          COM_MTD_STD HideDeskBand, REFCLSID
          COM_MTD_STD IsDeskBandShown, REFCLSID
          COM_MTD_STD DeskBandRegistrationChanged
        COM_INTERFACE_END
      endif
      ifndef __IBandHost_INTERFACE_DEFINED__
        __IBandHost_INTERFACE_DEFINED__ equ <>
        externdef IID_IBandHost:IID
        ;[...]
        COM_INTERFACE_BEG IBandHost, IUnknown, <B9075C7C-D48E-403f-AB99-D6C77A1084AC>
          COM_MTD_STD CreateBand, REFCLSID, BOOL, BOOL, REFIID, ptr ptr
          COM_MTD_STD SetBandAvailability, REFCLSID, BOOL
          COM_MTD_STD DestroyBand, REFCLSID
        COM_INTERFACE_END
      endif
      SID_SBandHost equ <IID_IBandHost>
    endif
    externdef __MIDL_itf_shobjidl_0000_0048_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_0000_0048_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IComputerInfoChangeNotify_INTERFACE_DEFINED__
      __IComputerInfoChangeNotify_INTERFACE_DEFINED__ equ <>
      externdef IID_IComputerInfoChangeNotify:IID
      ;[...]
      COM_INTERFACE_BEG IComputerInfoChangeNotify, IUnknown, <0DF60D92-6818-46d6-B358-D66170DDE466>
        COM_MTD_STD ComputerInfoChanged
      COM_INTERFACE_END
    endif
    if (NTDDI_VERSION ge NTDDI_WIN7)
    endif
    externdef __MIDL_itf_shobjidl_0000_0049_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_0000_0049_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IDesktopGadget_INTERFACE_DEFINED__
      __IDesktopGadget_INTERFACE_DEFINED__ equ <>
      externdef IID_IDesktopGadget:IID
      ;[...]
      COM_INTERFACE_BEG IDesktopGadget, IUnknown, <c1646bc4-f298-4f91-a204-eb2dd1709d1a>
        COM_MTD_STD RunGadget, LPCWSTR
      COM_INTERFACE_END
    endif
    if (NTDDI_VERSION ge NTDDI_WINTHRESHOLD)
    endif
    externdef __MIDL_itf_shobjidl_0000_0050_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_0000_0050_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ShellObjects_LIBRARY_DEFINED__
      __ShellObjects_LIBRARY_DEFINED__ equ <>
      SID_PublishingWizard equ <CLSID_PublishingWizard>
      externdef LIBID_ShellObjects:IID
      externdef CLSID_QueryCancelAutoPlay:CLSID
      ;[...]
      externdef CLSID_TimeCategorizer:CLSID
      externdef CLSID_AlphabeticalCategorizer:CLSID
      externdef CLSID_MergedCategorizer:CLSID
      externdef CLSID_ImageProperties:CLSID
      externdef CLSID_CDBurn:CLSID
      externdef CLSID_StartMenuPin:CLSID
      externdef CLSID_WebWizardHost:CLSID
      externdef CLSID_PublishDropTarget:CLSID
      externdef CLSID_PublishingWizard:CLSID
      externdef CLSID_InternetPrintOrdering:CLSID
      externdef CLSID_FolderViewHost:CLSID
      externdef CLSID_ExplorerBrowser:CLSID
      externdef CLSID_ImageRecompress:CLSID
      externdef CLSID_TrayBandSiteService:CLSID
      externdef CLSID_TrayDeskBand:CLSID
      externdef CLSID_AttachmentServices:CLSID
      externdef CLSID_DocPropShellExtension:CLSID
      externdef CLSID_FSCopyHandler:CLSID
      externdef CLSID_PreviousVersions:CLSID
      externdef CLSID_NamespaceTreeControl:CLSID
      externdef CLSID_IENamespaceTreeControl:CLSID
      externdef CLSID_ApplicationAssociationRegistrationUI:CLSID
      externdef CLSID_DesktopGadget:CLSID
      externdef CLSID_AccessibilityDockingService:CLSID
      externdef CLSID_ExecuteFolder:CLSID
      externdef CLSID_VirtualDesktopManager:CLSID
      externdef CLSID_StorageProviderBanners:CLSID
    endif
    if (NTDDI_VERSION ge NTDDI_WIN7)
      if (_WIN32_IE ge _WIN32_IE_IE70)
        ;[...]
      endif
    endif
    if (NTDDI_VERSION ge NTDDI_WIN8)
      UNDOCK_REASON typedef SDWORD
      UR_RESOLUTION_CHANGE equ 0
      UR_MONITOR_DISCONNECT equ 1

      externdef __MIDL_itf_shobjidl_0000_0051_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_0000_0051_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IAccessibilityDockingServiceCallback_INTERFACE_DEFINED__
        __IAccessibilityDockingServiceCallback_INTERFACE_DEFINED__ equ <>
        externdef IID_IAccessibilityDockingServiceCallback:IID
        ;[...]
        COM_INTERFACE_BEG IAccessibilityDockingServiceCallback, IUnknown, <157733FD-A592-42E5-B594-248468C5A81B>
          COM_MTD_STD Undocked, UNDOCK_REASON
        COM_INTERFACE_END
      endif
      ifndef __IAccessibilityDockingService_INTERFACE_DEFINED__
        __IAccessibilityDockingService_INTERFACE_DEFINED__ equ <>
        externdef IID_IAccessibilityDockingService:IID
        ;[...]
        COM_INTERFACE_BEG IAccessibilityDockingService, IUnknown, <8849DC22-CEDF-4C95-998D-051419DD3F76>
          COM_MTD_STD GetAvailableSize, HMONITOR, ptr UINT, ptr UINT
          COM_MTD_STD DockWindow, HWND, HMONITOR, UINT, ptr IAccessibilityDockingServiceCallback
          COM_MTD_STD UndockWindow, HWND
        COM_INTERFACE_END
      endif
    endif
    if (NTDDI_VERSION ge NTDDI_WIN10_RS4)
      externdef __MIDL_itf_shobjidl_0000_0053_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_0000_0053_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IStorageProviderBanners_INTERFACE_DEFINED__
        __IStorageProviderBanners_INTERFACE_DEFINED__ equ <>
        externdef IID_IStorageProviderBanners:IID
        ;[...]
        COM_INTERFACE_BEG IStorageProviderBanners, IUnknown, <5efb46d7-47C0-4b68-acda-ded47c90ec91>
          COM_MTD_STD SetBanner, LPCWSTR, LPCWSTR, LPCWSTR
          COM_MTD_STD ClearBanner, LPCWSTR, LPCWSTR
          COM_MTD_STD ClearAllBanners, LPCWSTR
          COM_MTD_STD GetBanner, LPCWSTR, LPCWSTR, ptr LPWSTR
        COM_INTERFACE_END
      endif
    endif
    externdef __MIDL_itf_shobjidl_0000_0054_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_0000_0054_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IStorageProviderCopyHook_INTERFACE_DEFINED__
      __IStorageProviderCopyHook_INTERFACE_DEFINED__ equ <>
      externdef IID_IStorageProviderCopyHook:IID
      ;[...]
      COM_INTERFACE_BEG IStorageProviderCopyHook, IUnknown, <7bf992a9-af7a-4dba-b2e5-4d080b1ecbc6>
        COM_MTD_STD CopyCallback, HWND, UINT, UINT, LPCWSTR, DWORD, LPCWSTR, DWORD, ptr UINT
      COM_INTERFACE_END
    endif
  endif
  externdef __MIDL_itf_shobjidl_0000_0055_v0_0_c_ifspec:RPC_IF_HANDLE
  externdef __MIDL_itf_shobjidl_0000_0055_v0_0_s_ifspec:RPC_IF_HANDLE
  @ProtoOnce HBITMAP_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HBITMAP>
  @ProtoOnce HBITMAP_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HBITMAP>
  @ProtoOnce HBITMAP_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HBITMAP>
  @ProtoOnce HBITMAP_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HBITMAP>
  @ProtoOnce HICON_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HICON>
  @ProtoOnce HICON_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HICON>
  @ProtoOnce HICON_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HICON>
  @ProtoOnce HICON_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HICON>
  @ProtoOnce HMONITOR_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HMONITOR>
  @ProtoOnce HMONITOR_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HMONITOR>
  @ProtoOnce HMONITOR_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HMONITOR>
  @ProtoOnce HMONITOR_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HMONITOR>
  @ProtoOnce HWND_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HWND>
  @ProtoOnce HWND_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HWND>
  @ProtoOnce HWND_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HWND>
  @ProtoOnce HWND_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HWND>
  @ProtoOnce PCIDLIST_ABSOLUTE_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr PCIDLIST_ABSOLUTE>
  @ProtoOnce PCIDLIST_ABSOLUTE_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr PCIDLIST_ABSOLUTE>
  @ProtoOnce PCIDLIST_ABSOLUTE_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr PCIDLIST_ABSOLUTE>
  @ProtoOnce PCIDLIST_ABSOLUTE_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr PCIDLIST_ABSOLUTE>
  @ProtoOnce PITEMID_CHILD_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr PITEMID_CHILD>
  @ProtoOnce PITEMID_CHILD_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr PITEMID_CHILD>
  @ProtoOnce PITEMID_CHILD_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr PITEMID_CHILD>
  @ProtoOnce PITEMID_CHILD_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr PITEMID_CHILD>
  @ProtoOnce HBITMAP_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HBITMAP>
  @ProtoOnce HBITMAP_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HBITMAP>
  @ProtoOnce HBITMAP_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HBITMAP>
  @ProtoOnce HBITMAP_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HBITMAP>
  @ProtoOnce HICON_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HICON>
  @ProtoOnce HICON_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HICON>
  @ProtoOnce HICON_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HICON>
  @ProtoOnce HICON_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HICON>
  @ProtoOnce HMONITOR_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HMONITOR>
  @ProtoOnce HMONITOR_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HMONITOR>
  @ProtoOnce HMONITOR_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HMONITOR>
  @ProtoOnce HMONITOR_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HMONITOR>
  @ProtoOnce HWND_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HWND>
  @ProtoOnce HWND_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HWND>
  @ProtoOnce HWND_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HWND>
  @ProtoOnce HWND_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HWND>
  @ProtoOnce PCIDLIST_ABSOLUTE_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr PCIDLIST_ABSOLUTE>
  @ProtoOnce PCIDLIST_ABSOLUTE_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr PCIDLIST_ABSOLUTE>
  @ProtoOnce PCIDLIST_ABSOLUTE_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr PCIDLIST_ABSOLUTE>
  @ProtoOnce PCIDLIST_ABSOLUTE_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr PCIDLIST_ABSOLUTE>
  @ProtoOnce PITEMID_CHILD_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr PITEMID_CHILD>
  @ProtoOnce PITEMID_CHILD_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr PITEMID_CHILD>
  @ProtoOnce PITEMID_CHILD_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr PITEMID_CHILD>
  @ProtoOnce PITEMID_CHILD_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr PITEMID_CHILD>
  @ProtoOnce IResultsFolder_AddIDList_Proxy, <WIN_STD_CALL_CONV :ptr IResultsFolder, :PCIDLIST_ABSOLUTE, :ptr PITEMID_CHILD>
  @ProtoOnce IResultsFolder_AddIDList_Stub, <WIN_STD_CALL_CONV :ptr IResultsFolder, :PCIDLIST_ABSOLUTE, :ptr PITEMID_CHILD>
  ;[...]
endif
