;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 15:37:33
;(C) G. Friedrich April 2024
;Source file: z:\tmp\run\old\ce\header\10.0.22000.0\um\exdisp.h
;             Created on (UTC) 11/09/2021 17:30:34
;             Last modified on (UTC) 11/09/2021 17:30:34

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
ifndef __exdisp_h__
  __exdisp_h__ equ <>
  ifndef DECLSPEC_XFGVIRT
    ;[...]
    DECLSPEC_XFGVIRT macro base, func
      exitm <>
    endm
  endif
  ifndef __IWebBrowser_FWD_DEFINED__
    __IWebBrowser_FWD_DEFINED__ equ <>
  endif
  ifndef __DWebBrowserEvents_FWD_DEFINED__
    __DWebBrowserEvents_FWD_DEFINED__ equ <>
  endif
  ifndef __IWebBrowserApp_FWD_DEFINED__
    __IWebBrowserApp_FWD_DEFINED__ equ <>
  endif
  ifndef __IWebBrowser2_FWD_DEFINED__
    __IWebBrowser2_FWD_DEFINED__ equ <>
  endif
  ifndef __DWebBrowserEvents2_FWD_DEFINED__
    __DWebBrowserEvents2_FWD_DEFINED__ equ <>
  endif
  ifndef __WebBrowser_V1_FWD_DEFINED__
    __WebBrowser_V1_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __WebBrowser_FWD_DEFINED__
    __WebBrowser_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __InternetExplorer_FWD_DEFINED__
    __InternetExplorer_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __InternetExplorerMedium_FWD_DEFINED__
    __InternetExplorerMedium_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __ShellBrowserWindow_FWD_DEFINED__
    __ShellBrowserWindow_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __DShellWindowsEvents_FWD_DEFINED__
    __DShellWindowsEvents_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellWindows_FWD_DEFINED__
    __IShellWindows_FWD_DEFINED__ equ <>
  endif
  ifndef __ShellWindows_FWD_DEFINED__
    __ShellWindows_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __IShellUIHelper_FWD_DEFINED__
    __IShellUIHelper_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellUIHelper2_FWD_DEFINED__
    __IShellUIHelper2_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellUIHelper3_FWD_DEFINED__
    __IShellUIHelper3_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellUIHelper4_FWD_DEFINED__
    __IShellUIHelper4_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellUIHelper5_FWD_DEFINED__
    __IShellUIHelper5_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellUIHelper6_FWD_DEFINED__
    __IShellUIHelper6_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellUIHelper7_FWD_DEFINED__
    __IShellUIHelper7_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellUIHelper8_FWD_DEFINED__
    __IShellUIHelper8_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellUIHelper9_FWD_DEFINED__
    __IShellUIHelper9_FWD_DEFINED__ equ <>
  endif
  ifndef __ShellUIHelper_FWD_DEFINED__
    __ShellUIHelper_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __DShellNameSpaceEvents_FWD_DEFINED__
    __DShellNameSpaceEvents_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellFavoritesNameSpace_FWD_DEFINED__
    __IShellFavoritesNameSpace_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellNameSpace_FWD_DEFINED__
    __IShellNameSpace_FWD_DEFINED__ equ <>
  endif
  ifndef __ShellNameSpace_FWD_DEFINED__
    __ShellNameSpace_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __IScriptErrorList_FWD_DEFINED__
    __IScriptErrorList_FWD_DEFINED__ equ <>
  endif
  ifndef __CScriptErrorList_FWD_DEFINED__
    __CScriptErrorList_FWD_DEFINED__ equ <>
    ;[...]
  endif
  include ocidl.inc
  include docobj.inc
  ;[...]
  include winapifamily.inc
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    SID_SkipHung equ <IID_IEnumVARIANT>
    externdef __MIDL_itf_exdisp_0000_0000_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_exdisp_0000_0000_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __SHDocVw_LIBRARY_DEFINED__
      __SHDocVw_LIBRARY_DEFINED__ equ <>
      DECLSPEC_UUID("34A226E0-DF30-11CF-89A9-00A0C9054129")
      CommandStateChangeConstants typedef SDWORD
      CSC_UPDATECOMMANDS equ 0ffffffffh
      CSC_NAVIGATEFORWARD equ 1h
      CSC_NAVIGATEBACK equ 2h

      DECLSPEC_UUID("65507BE0-91A8-11d3-A845-009027220E6D")
      SecureLockIconConstants typedef SDWORD
      secureLockIconUnsecure equ 0
      secureLockIconMixed equ 1h
      secureLockIconSecureUnknownBits equ 2h
      secureLockIconSecure40Bit equ 3h
      secureLockIconSecure56Bit equ 4h
      secureLockIconSecureFortezza equ 5h
      secureLockIconSecure128Bit equ 6h

      DECLSPEC_UUID("a8317d46-03cb-4975-ae94-85e9f2e1d020")
      NewProcessCauseConstants typedef SDWORD
      ProtectedModeRedirect equ 1h

      DECLSPEC_UUID("F41E6981-28E5-11d0-82B4-00A0C90C29C5")
      ShellWindowTypeConstants typedef SDWORD
      SWC_EXPLORER equ 0
      SWC_BROWSER equ 1h
      SWC_3RDPARTY equ 2h
      SWC_CALLBACK equ 4h
      SWC_DESKTOP equ 8h

      DECLSPEC_UUID("7716a370-38ca-11d0-a48b-00a0c90a8f39")
      ShellWindowFindWindowOptions typedef SDWORD
      SWFO_NEEDDISPATCH equ 1h
      SWFO_INCLUDEPENDING equ 2h
      SWFO_COOKIEPASSED equ 4h

      externdef LIBID_SHDocVw:IID
      ifndef __IWebBrowser_INTERFACE_DEFINED__
        __IWebBrowser_INTERFACE_DEFINED__ equ <>
        DECLSPEC_UUID("14EE5380-A378-11cf-A731-00A0C9082637")
        BrowserNavConstants typedef SDWORD
        navOpenInNewWindow equ 1h
        navNoHistory equ 2h
        navNoReadFromCache equ 4h
        navNoWriteToCache equ 8h
        navAllowAutosearch equ 10h
        navBrowserBar equ 20h
        navHyperlink equ 40h
        navEnforceRestricted equ 80h
        navNewWindowsManaged equ 100h
        navUntrustedForDownload equ 200h
        navTrustedForActiveX equ 400h
        navOpenInNewTab equ 800h
        navOpenInBackgroundTab equ 1000h
        navKeepWordWheelText equ 2000h
        navVirtualTab equ 4000h
        navBlockRedirectsXDomain equ 8000h
        navOpenNewForegroundTab equ 10000h
        navTravelLogScreenshot equ 20000h
        navDeferUnload equ 40000h
        navSpeculative equ 80000h
        navSuggestNewWindow equ 100000h
        navSuggestNewTab equ 200000h
        navReserved1 equ 400000h
        navHomepageNavigate equ 800000h
        navRefresh equ 1000000h
        navHostNavigation equ 2000000h
        navReserved2 equ 4000000h
        navReserved3 equ 8000000h
        navReserved4 equ 10000000h
        navReserved5 equ 20000000h
        navReserved6 equ 40000000h
        navReserved7 equ 80000000h

        navUserInitiatedAction equ <navReserved1>
        navDisableDownloadSave equ <navReserved2>
        navServerRedirectedVtabSwitch equ <navReserved3>
        navVtabSwitchNotUserInitiatedAction equ <navReserved4>
        navCheckDontShowNeedIE equ <navReserved5>
        navCheckDontShowNeedHVSI equ <navReserved6>
        navCheckDontShowHVSINeedHost equ <navReserved7>
        DECLSPEC_UUID("C317C261-A991-11cf-A731-00A0C9082637")
        RefreshConstants typedef SDWORD
        REFRESH_NORMAL equ 0
        REFRESH_IFEXPIRED equ 1
        REFRESH_COMPLETELY equ 3

        externdef IID_IWebBrowser:IID
        ;[...]
        COM_INTERFACE_BEG IWebBrowser, IDispatch, <EAB22AC1-30C1-11CF-A7EB-0000C05BAE0B>
          COM_MTD_STD GoBack
          COM_MTD_STD GoForward
          COM_MTD_STD GoHome
          COM_MTD_STD GoSearch
          COM_MTD_STD Navigate, BSTR, ptr VARIANT, ptr VARIANT, ptr VARIANT, ptr VARIANT
          COM_MTD_STD Refresh
          COM_MTD_STD Refresh2, ptr VARIANT
          COM_MTD_STD Stop
          COM_MTD_STD get_Application, ptr ptr IDispatch
          COM_MTD_STD get_Parent, ptr ptr IDispatch
          COM_MTD_STD get_Container, ptr ptr IDispatch
          COM_MTD_STD get_Document, ptr ptr IDispatch
          COM_MTD_STD get_TopLevelContainer, ptr VARIANT_BOOL
          COM_MTD_STD get_Type, ptr BSTR
          COM_MTD_STD get_Left, ptr SDWORD
          COM_MTD_STD put_Left, SDWORD
          COM_MTD_STD get_Top, ptr SDWORD
          COM_MTD_STD put_Top, SDWORD
          COM_MTD_STD get_Width, ptr SDWORD
          COM_MTD_STD put_Width, SDWORD
          COM_MTD_STD get_Height, ptr SDWORD
          COM_MTD_STD put_Height, SDWORD
          COM_MTD_STD get_LocationName, ptr BSTR
          COM_MTD_STD get_LocationURL, ptr BSTR
          COM_MTD_STD get_Busy, ptr VARIANT_BOOL
        COM_INTERFACE_END
      endif
      ifndef __DWebBrowserEvents_DISPINTERFACE_DEFINED__
        __DWebBrowserEvents_DISPINTERFACE_DEFINED__ equ <>
        externdef DIID_DWebBrowserEvents:IID
        ;[...]
        COM_INTERFACE_BEG DWebBrowserEvents, IDispatch, <EAB22AC2-30C1-11CF-A7EB-0000C05BAE0B>
        COM_INTERFACE_END
      endif
      ifndef __IWebBrowserApp_INTERFACE_DEFINED__
        __IWebBrowserApp_INTERFACE_DEFINED__ equ <>
        externdef IID_IWebBrowserApp:IID
        ;[...]
        COM_INTERFACE_BEG IWebBrowserApp, IWebBrowser, <0002DF05-0000-0000-C000-000000000046>
          COM_MTD_STD Quit
          COM_MTD_STD ClientToWindow, ptr SDWORD, ptr SDWORD
          COM_MTD_STD PutProperty, BSTR, VARIANT
          COM_MTD_STD GetProperty, BSTR, ptr VARIANT
          COM_MTD_STD get_Name, ptr BSTR
          COM_MTD_STD get_HWND, ptr SHANDLE_PTR
          COM_MTD_STD get_FullName, ptr BSTR
          COM_MTD_STD get_Path, ptr BSTR
          COM_MTD_STD get_Visible, ptr VARIANT_BOOL
          COM_MTD_STD put_Visible, VARIANT_BOOL
          COM_MTD_STD get_StatusBar, ptr VARIANT_BOOL
          COM_MTD_STD put_StatusBar, VARIANT_BOOL
          COM_MTD_STD get_StatusText, ptr BSTR
          COM_MTD_STD put_StatusText, BSTR
          COM_MTD_STD get_ToolBar, ptr SDWORD
          COM_MTD_STD put_ToolBar, SDWORD
          COM_MTD_STD get_MenuBar, ptr VARIANT_BOOL
          COM_MTD_STD put_MenuBar, VARIANT_BOOL
          COM_MTD_STD get_FullScreen, ptr VARIANT_BOOL
          COM_MTD_STD put_FullScreen, VARIANT_BOOL
        COM_INTERFACE_END
      endif
      ifndef __IWebBrowser2_INTERFACE_DEFINED__
        __IWebBrowser2_INTERFACE_DEFINED__ equ <>
        externdef IID_IWebBrowser2:IID
        ;[...]
        COM_INTERFACE_BEG IWebBrowser2, IWebBrowserApp, <D30C1661-CDAF-11d0-8A3E-00C04FC9E26E>
          COM_MTD_STD Navigate2, ptr VARIANT, ptr VARIANT, ptr VARIANT, ptr VARIANT, ptr VARIANT
          COM_MTD_STD QueryStatusWB, OLECMDID, ptr OLECMDF
          COM_MTD_STD ExecWB, OLECMDID, OLECMDEXECOPT, ptr VARIANT, ptr VARIANT
          COM_MTD_STD ShowBrowserBar, ptr VARIANT, ptr VARIANT, ptr VARIANT
          COM_MTD_STD get_ReadyState, ptr READYSTATE
          COM_MTD_STD get_Offline, ptr VARIANT_BOOL
          COM_MTD_STD put_Offline, VARIANT_BOOL
          COM_MTD_STD get_Silent, ptr VARIANT_BOOL
          COM_MTD_STD put_Silent, VARIANT_BOOL
          COM_MTD_STD get_RegisterAsBrowser, ptr VARIANT_BOOL
          COM_MTD_STD put_RegisterAsBrowser, VARIANT_BOOL
          COM_MTD_STD get_RegisterAsDropTarget, ptr VARIANT_BOOL
          COM_MTD_STD put_RegisterAsDropTarget, VARIANT_BOOL
          COM_MTD_STD get_TheaterMode, ptr VARIANT_BOOL
          COM_MTD_STD put_TheaterMode, VARIANT_BOOL
          COM_MTD_STD get_AddressBar, ptr VARIANT_BOOL
          COM_MTD_STD put_AddressBar, VARIANT_BOOL
          COM_MTD_STD get_Resizable, ptr VARIANT_BOOL
          COM_MTD_STD put_Resizable, VARIANT_BOOL
        COM_INTERFACE_END
      endif
      ifndef __DWebBrowserEvents2_DISPINTERFACE_DEFINED__
        __DWebBrowserEvents2_DISPINTERFACE_DEFINED__ equ <>
        externdef DIID_DWebBrowserEvents2:IID
        ;[...]
        COM_INTERFACE_BEG DWebBrowserEvents2, IDispatch, <34A715A0-6587-11D0-924A-0020AFC7AC4D>
        COM_INTERFACE_END
      endif
      externdef CLSID_WebBrowser_V1:CLSID
      ;[...]
      externdef CLSID_WebBrowser:CLSID
      externdef CLSID_InternetExplorer:CLSID
      externdef CLSID_InternetExplorerMedium:CLSID
      externdef CLSID_ShellBrowserWindow:CLSID
      ifndef __DShellWindowsEvents_DISPINTERFACE_DEFINED__
        __DShellWindowsEvents_DISPINTERFACE_DEFINED__ equ <>
        externdef DIID_DShellWindowsEvents:IID
        ;[...]
        COM_INTERFACE_BEG DShellWindowsEvents, IDispatch, <fe4106e0-399a-11d0-a48c-00a0c90a8f39>
        COM_INTERFACE_END
      endif
      ifndef __IShellWindows_INTERFACE_DEFINED__
        __IShellWindows_INTERFACE_DEFINED__ equ <>
        externdef IID_IShellWindows:IID
        ;[...]
        COM_INTERFACE_BEG IShellWindows, IDispatch, <85CB6900-4D95-11CF-960C-0080C7F4EE85>
          COM_MTD_STD get_Count, ptr SDWORD
          COM_MTD_STD Item, VARIANT, ptr ptr IDispatch
          COM_MTD_STD _NewEnum, ptr ptr IUnknown
          COM_MTD_STD Register, ptr IDispatch, SDWORD, SDWORD, ptr SDWORD
          COM_MTD_STD RegisterPending, SDWORD, ptr VARIANT, ptr VARIANT, SDWORD, ptr SDWORD
          COM_MTD_STD Revoke, SDWORD
          COM_MTD_STD OnNavigate, SDWORD, ptr VARIANT
          COM_MTD_STD OnActivated, SDWORD, VARIANT_BOOL
          COM_MTD_STD FindWindowSW, ptr VARIANT, ptr VARIANT, SDWORD, ptr SDWORD, SDWORD, ptr ptr IDispatch
          COM_MTD_STD OnCreated, SDWORD, ptr IUnknown
          COM_MTD_STD ProcessAttachDetach, VARIANT_BOOL
        COM_INTERFACE_END
      endif
      externdef CLSID_ShellWindows:CLSID
      ;[...]
      ifndef __IShellUIHelper_INTERFACE_DEFINED__
        __IShellUIHelper_INTERFACE_DEFINED__ equ <>
        externdef IID_IShellUIHelper:IID
        ;[...]
        COM_INTERFACE_BEG IShellUIHelper, IDispatch, <729FE2F8-1EA8-11d1-8F85-00C04FC2FBE1>
          COM_MTD_STD ResetFirstBootMode
          COM_MTD_STD ResetSafeMode
          COM_MTD_STD RefreshOfflineDesktop
          COM_MTD_STD AddFavorite, BSTR, ptr VARIANT
          COM_MTD_STD AddChannel, BSTR
          COM_MTD_STD AddDesktopComponent, BSTR, BSTR, ptr VARIANT, ptr VARIANT, ptr VARIANT, ptr VARIANT
          COM_MTD_STD IsSubscribed, BSTR, ptr VARIANT_BOOL
          COM_MTD_STD NavigateAndFind, BSTR, BSTR, ptr VARIANT
          COM_MTD_STD ImportExportFavorites, VARIANT_BOOL, BSTR
          COM_MTD_STD AutoCompleteSaveForm, ptr VARIANT
          COM_MTD_STD AutoScan, BSTR, BSTR, ptr VARIANT
          COM_MTD_STD AutoCompleteAttach, ptr VARIANT
          COM_MTD_STD ShowBrowserUI, BSTR, ptr VARIANT, ptr VARIANT
        COM_INTERFACE_END
      endif
      ifndef __IShellUIHelper2_INTERFACE_DEFINED__
        __IShellUIHelper2_INTERFACE_DEFINED__ equ <>
        externdef IID_IShellUIHelper2:IID
        ;[...]
        COM_INTERFACE_BEG IShellUIHelper2, IShellUIHelper, <a7fe6eda-1932-4281-b881-87b31b8bc52c>
          COM_MTD_STD AddSearchProvider, BSTR
          COM_MTD_STD RunOnceShown
          COM_MTD_STD SkipRunOnce
          COM_MTD_STD CustomizeSettings, VARIANT_BOOL, VARIANT_BOOL, BSTR
          COM_MTD_STD SqmEnabled, ptr VARIANT_BOOL
          COM_MTD_STD PhishingEnabled, ptr VARIANT_BOOL
          COM_MTD_STD BrandImageUri, ptr BSTR
          COM_MTD_STD SkipTabsWelcome
          COM_MTD_STD DiagnoseConnection
          COM_MTD_STD CustomizeClearType, VARIANT_BOOL
          COM_MTD_STD IsSearchProviderInstalled, BSTR, ptr DWORD
          COM_MTD_STD IsSearchMigrated, ptr VARIANT_BOOL
          COM_MTD_STD DefaultSearchProvider, ptr BSTR
          COM_MTD_STD RunOnceRequiredSettingsComplete, VARIANT_BOOL
          COM_MTD_STD RunOnceHasShown, ptr VARIANT_BOOL
          COM_MTD_STD SearchGuideUrl, ptr BSTR
        COM_INTERFACE_END
      endif
      ifndef __IShellUIHelper3_INTERFACE_DEFINED__
        __IShellUIHelper3_INTERFACE_DEFINED__ equ <>
        externdef IID_IShellUIHelper3:IID
        ;[...]
        COM_INTERFACE_BEG IShellUIHelper3, IShellUIHelper2, <528DF2EC-D419-40bc-9B6D-DCDBF9C1B25D>
          COM_MTD_STD AddService, BSTR
          COM_MTD_STD IsServiceInstalled, BSTR, BSTR, ptr DWORD
          COM_MTD_STD InPrivateFilteringEnabled, ptr VARIANT_BOOL
          COM_MTD_STD AddToFavoritesBar, BSTR, BSTR, ptr VARIANT
          COM_MTD_STD BuildNewTabPage
          COM_MTD_STD SetRecentlyClosedVisible, VARIANT_BOOL
          COM_MTD_STD SetActivitiesVisible, VARIANT_BOOL
          COM_MTD_STD ContentDiscoveryReset
          COM_MTD_STD IsSuggestedSitesEnabled, ptr VARIANT_BOOL
          COM_MTD_STD EnableSuggestedSites, VARIANT_BOOL
          COM_MTD_STD NavigateToSuggestedSites, BSTR
          COM_MTD_STD ShowTabsHelp
          COM_MTD_STD ShowInPrivateHelp
        COM_INTERFACE_END
      endif
      ifndef __IShellUIHelper4_INTERFACE_DEFINED__
        __IShellUIHelper4_INTERFACE_DEFINED__ equ <>
        externdef IID_IShellUIHelper4:IID
        ;[...]
        COM_INTERFACE_BEG IShellUIHelper4, IShellUIHelper3, <B36E6A53-8073-499E-824C-D776330A333E>
          COM_MTD_STD msIsSiteMode, ptr VARIANT_BOOL
          COM_MTD_STD msSiteModeShowThumbBar
          COM_MTD_STD msSiteModeAddThumbBarButton, BSTR, BSTR, ptr VARIANT
          COM_MTD_STD msSiteModeUpdateThumbBarButton, VARIANT, VARIANT_BOOL, VARIANT_BOOL
          COM_MTD_STD msSiteModeSetIconOverlay, BSTR, ptr VARIANT
          COM_MTD_STD msSiteModeClearIconOverlay
          COM_MTD_STD msAddSiteMode
          COM_MTD_STD msSiteModeCreateJumpList, BSTR
          COM_MTD_STD msSiteModeAddJumpListItem, BSTR, BSTR, BSTR, ptr VARIANT
          COM_MTD_STD msSiteModeClearJumpList
          COM_MTD_STD msSiteModeShowJumpList
          COM_MTD_STD msSiteModeAddButtonStyle, VARIANT, BSTR, BSTR, ptr VARIANT
          COM_MTD_STD msSiteModeShowButtonStyle, VARIANT, VARIANT
          COM_MTD_STD msSiteModeActivate
          COM_MTD_STD msIsSiteModeFirstRun, VARIANT_BOOL, ptr VARIANT
          COM_MTD_STD msAddTrackingProtectionList, BSTR, BSTR
          COM_MTD_STD msTrackingProtectionEnabled, ptr VARIANT_BOOL
          COM_MTD_STD msActiveXFilteringEnabled, ptr VARIANT_BOOL
        COM_INTERFACE_END
      endif
      ifndef __IShellUIHelper5_INTERFACE_DEFINED__
        __IShellUIHelper5_INTERFACE_DEFINED__ equ <>
        externdef IID_IShellUIHelper5:IID
        ;[...]
        COM_INTERFACE_BEG IShellUIHelper5, IShellUIHelper4, <A2A08B09-103D-4D3F-B91C-EA455CA82EFA>
          COM_MTD_STD msProvisionNetworks, BSTR, ptr VARIANT
          COM_MTD_STD msReportSafeUrl
          COM_MTD_STD msSiteModeRefreshBadge
          COM_MTD_STD msSiteModeClearBadge
          COM_MTD_STD msDiagnoseConnectionUILess
          COM_MTD_STD msLaunchNetworkClientHelp
          COM_MTD_STD msChangeDefaultBrowser, VARIANT_BOOL
        COM_INTERFACE_END
      endif
      ifndef __IShellUIHelper6_INTERFACE_DEFINED__
        __IShellUIHelper6_INTERFACE_DEFINED__ equ <>
        externdef IID_IShellUIHelper6:IID
        ;[...]
        COM_INTERFACE_BEG IShellUIHelper6, IShellUIHelper5, <987A573E-46EE-4E89-96AB-DDF7F8FDC98C>
          COM_MTD_STD msStopPeriodicTileUpdate
          COM_MTD_STD msStartPeriodicTileUpdate, VARIANT, VARIANT, VARIANT
          COM_MTD_STD msStartPeriodicTileUpdateBatch, VARIANT, VARIANT, VARIANT
          COM_MTD_STD msClearTile
          COM_MTD_STD msEnableTileNotificationQueue, VARIANT_BOOL
          COM_MTD_STD msPinnedSiteState, ptr VARIANT
          COM_MTD_STD msEnableTileNotificationQueueForSquare150x150, VARIANT_BOOL
          COM_MTD_STD msEnableTileNotificationQueueForWide310x150, VARIANT_BOOL
          COM_MTD_STD msEnableTileNotificationQueueForSquare310x310, VARIANT_BOOL
          COM_MTD_STD msScheduledTileNotification, BSTR, BSTR, BSTR, VARIANT, VARIANT
          COM_MTD_STD msRemoveScheduledTileNotification, BSTR
          COM_MTD_STD msStartPeriodicBadgeUpdate, BSTR, VARIANT, VARIANT
          COM_MTD_STD msStopPeriodicBadgeUpdate
          COM_MTD_STD msLaunchInternetOptions
        COM_INTERFACE_END
      endif
      ifndef __IShellUIHelper7_INTERFACE_DEFINED__
        __IShellUIHelper7_INTERFACE_DEFINED__ equ <>
        externdef IID_IShellUIHelper7:IID
        ;[...]
        COM_INTERFACE_BEG IShellUIHelper7, IShellUIHelper6, <60E567C8-9573-4AB2-A264-637C6C161CB1>
          COM_MTD_STD SetExperimentalFlag, BSTR, VARIANT_BOOL
          COM_MTD_STD GetExperimentalFlag, BSTR, ptr VARIANT_BOOL
          COM_MTD_STD SetExperimentalValue, BSTR, DWORD
          COM_MTD_STD GetExperimentalValue, BSTR, ptr DWORD
          COM_MTD_STD ResetAllExperimentalFlagsAndValues
          COM_MTD_STD GetNeedIEAutoLaunchFlag, BSTR, ptr VARIANT_BOOL
          COM_MTD_STD SetNeedIEAutoLaunchFlag, BSTR, VARIANT_BOOL
          COM_MTD_STD HasNeedIEAutoLaunchFlag, BSTR, ptr VARIANT_BOOL
          COM_MTD_STD LaunchIE, BSTR, VARIANT_BOOL
        COM_INTERFACE_END
      endif
      ifndef __IShellUIHelper8_INTERFACE_DEFINED__
        __IShellUIHelper8_INTERFACE_DEFINED__ equ <>
        externdef IID_IShellUIHelper8:IID
        ;[...]
        COM_INTERFACE_BEG IShellUIHelper8, IShellUIHelper7, <66DEBCF2-05B0-4F07-B49B-B96241A65DB2>
          COM_MTD_STD GetCVListData, ptr BSTR
          COM_MTD_STD GetCVListLocalData, ptr BSTR
          COM_MTD_STD GetEMIEListData, ptr BSTR
          COM_MTD_STD GetEMIEListLocalData, ptr BSTR
          COM_MTD_STD OpenFavoritesPane
          COM_MTD_STD OpenFavoritesSettings
          COM_MTD_STD LaunchInHVSI, BSTR
        COM_INTERFACE_END
      endif
      ifndef __IShellUIHelper9_INTERFACE_DEFINED__
        __IShellUIHelper9_INTERFACE_DEFINED__ equ <>
        externdef IID_IShellUIHelper9:IID
        ;[...]
        COM_INTERFACE_BEG IShellUIHelper9, IShellUIHelper8, <6cdf73b0-7f2f-451f-bc0f-63e0f3284e54>
          COM_MTD_STD GetOSSku, ptr DWORD
        COM_INTERFACE_END
      endif
      externdef CLSID_ShellUIHelper:CLSID
      ;[...]
      ifndef __DShellNameSpaceEvents_DISPINTERFACE_DEFINED__
        __DShellNameSpaceEvents_DISPINTERFACE_DEFINED__ equ <>
        externdef DIID_DShellNameSpaceEvents:IID
        ;[...]
        COM_INTERFACE_BEG DShellNameSpaceEvents, IDispatch, <55136806-B2DE-11D1-B9F2-00A0C98BC547>
        COM_INTERFACE_END
      endif
      ifndef __IShellFavoritesNameSpace_INTERFACE_DEFINED__
        __IShellFavoritesNameSpace_INTERFACE_DEFINED__ equ <>
        externdef IID_IShellFavoritesNameSpace:IID
        ;[...]
        COM_INTERFACE_BEG IShellFavoritesNameSpace, IDispatch, <55136804-B2DE-11D1-B9F2-00A0C98BC547>
          COM_MTD_STD MoveSelectionUp
          COM_MTD_STD MoveSelectionDown
          COM_MTD_STD ResetSort
          COM_MTD_STD NewFolder
          COM_MTD_STD Synchronize
          COM_MTD_STD Import
          COM_MTD_STD Export_
          COM_MTD_STD InvokeContextMenuCommand, BSTR
          COM_MTD_STD MoveSelectionTo
          COM_MTD_STD get_SubscriptionsEnabled, ptr VARIANT_BOOL
          COM_MTD_STD CreateSubscriptionForSelection, ptr VARIANT_BOOL
          COM_MTD_STD DeleteSubscriptionForSelection, ptr VARIANT_BOOL
          COM_MTD_STD SetRoot, BSTR
        COM_INTERFACE_END
      endif
      ifndef __IShellNameSpace_INTERFACE_DEFINED__
        __IShellNameSpace_INTERFACE_DEFINED__ equ <>
        externdef IID_IShellNameSpace:IID
        ;[...]
        COM_INTERFACE_BEG IShellNameSpace, IShellFavoritesNameSpace, <e572d3c9-37be-4ae2-825d-d521763e3108>
          COM_MTD_STD get_EnumOptions, ptr LONG
          COM_MTD_STD put_EnumOptions, LONG
          COM_MTD_STD get_SelectedItem, ptr ptr IDispatch
          COM_MTD_STD put_SelectedItem, ptr IDispatch
          COM_MTD_STD get_Root, ptr VARIANT
          COM_MTD_STD put_Root, VARIANT
          COM_MTD_STD get_Depth, ptr SDWORD
          COM_MTD_STD put_Depth, SDWORD
          COM_MTD_STD get_Mode, ptr UINT
          COM_MTD_STD put_Mode, UINT
          COM_MTD_STD get_Flags, ptr DWORD
          COM_MTD_STD put_Flags, DWORD
          COM_MTD_STD put_TVFlags, DWORD
          COM_MTD_STD get_TVFlags, ptr DWORD
          COM_MTD_STD get_Columns, ptr BSTR
          COM_MTD_STD put_Columns, BSTR
          COM_MTD_STD get_CountViewTypes, ptr SDWORD
          COM_MTD_STD SetViewType, SDWORD
          COM_MTD_STD SelectedItems, ptr ptr IDispatch
          COM_MTD_STD Expand, VARIANT, SDWORD
          COM_MTD_STD UnselectAll
        COM_INTERFACE_END
      endif
      externdef CLSID_ShellNameSpace:CLSID
      ;[...]
      ifndef __IScriptErrorList_INTERFACE_DEFINED__
        __IScriptErrorList_INTERFACE_DEFINED__ equ <>
        externdef IID_IScriptErrorList:IID
        ;[...]
        COM_INTERFACE_BEG IScriptErrorList, IDispatch, <F3470F24-15FD-11d2-BB2E-00805FF7EFCA>
          COM_MTD_STD advanceError
          COM_MTD_STD retreatError
          COM_MTD_STD canAdvanceError, ptr BOOL
          COM_MTD_STD canRetreatError, ptr BOOL
          COM_MTD_STD getErrorLine, ptr LONG
          COM_MTD_STD getErrorChar, ptr LONG
          COM_MTD_STD getErrorCode, ptr LONG
          COM_MTD_STD getErrorMsg, ptr BSTR
          COM_MTD_STD getErrorUrl, ptr BSTR
          COM_MTD_STD getAlwaysShowLockState, ptr BOOL
          COM_MTD_STD getDetailsPaneOpen, ptr BOOL
          COM_MTD_STD setDetailsPaneOpen, BOOL
          COM_MTD_STD getPerErrorDisplay, ptr BOOL
          COM_MTD_STD setPerErrorDisplay, BOOL
        COM_INTERFACE_END
      endif
      externdef CLSID_CScriptErrorList:CLSID
      ;[...]
    endif
  endif
  externdef __MIDL_itf_exdisp_0000_0001_v0_0_c_ifspec:RPC_IF_HANDLE
  externdef __MIDL_itf_exdisp_0000_0001_v0_0_s_ifspec:RPC_IF_HANDLE
  ;[...]
endif
