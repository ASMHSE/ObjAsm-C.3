;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 15:37:33
;(C) G. Friedrich April 2024
;Source file: z:\tmp\run\old\ce\header\10.0.22000.0\um\shldisp.h
;             Created on (UTC) 11/09/2021 17:39:48
;             Last modified on (UTC) 11/09/2021 17:39:48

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
ifndef __shldisp_h__
  __shldisp_h__ equ <>
  ifndef DECLSPEC_XFGVIRT
    ;[...]
    DECLSPEC_XFGVIRT macro base, func
      exitm <>
    endm
  endif
  ifndef __IFolderViewOC_FWD_DEFINED__
    __IFolderViewOC_FWD_DEFINED__ equ <>
  endif
  ifndef __DShellFolderViewEvents_FWD_DEFINED__
    __DShellFolderViewEvents_FWD_DEFINED__ equ <>
  endif
  ifndef __ShellFolderViewOC_FWD_DEFINED__
    __ShellFolderViewOC_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __DFConstraint_FWD_DEFINED__
    __DFConstraint_FWD_DEFINED__ equ <>
  endif
  ifndef __FolderItem_FWD_DEFINED__
    __FolderItem_FWD_DEFINED__ equ <>
  endif
  ifndef __FolderItems_FWD_DEFINED__
    __FolderItems_FWD_DEFINED__ equ <>
  endif
  ifndef __FolderItemVerb_FWD_DEFINED__
    __FolderItemVerb_FWD_DEFINED__ equ <>
  endif
  ifndef __FolderItemVerbs_FWD_DEFINED__
    __FolderItemVerbs_FWD_DEFINED__ equ <>
  endif
  ifndef __Folder_FWD_DEFINED__
    __Folder_FWD_DEFINED__ equ <>
  endif
  ifndef __Folder2_FWD_DEFINED__
    __Folder2_FWD_DEFINED__ equ <>
  endif
  ifndef __Folder3_FWD_DEFINED__
    __Folder3_FWD_DEFINED__ equ <>
  endif
  ifndef __FolderItem2_FWD_DEFINED__
    __FolderItem2_FWD_DEFINED__ equ <>
  endif
  ifndef __ShellFolderItem_FWD_DEFINED__
    __ShellFolderItem_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __FolderItems2_FWD_DEFINED__
    __FolderItems2_FWD_DEFINED__ equ <>
  endif
  ifndef __FolderItems3_FWD_DEFINED__
    __FolderItems3_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellLinkDual_FWD_DEFINED__
    __IShellLinkDual_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellLinkDual2_FWD_DEFINED__
    __IShellLinkDual2_FWD_DEFINED__ equ <>
  endif
  ifndef __ShellLinkObject_FWD_DEFINED__
    __ShellLinkObject_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __IShellFolderViewDual_FWD_DEFINED__
    __IShellFolderViewDual_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellFolderViewDual2_FWD_DEFINED__
    __IShellFolderViewDual2_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellFolderViewDual3_FWD_DEFINED__
    __IShellFolderViewDual3_FWD_DEFINED__ equ <>
  endif
  ifndef __ShellFolderView_FWD_DEFINED__
    __ShellFolderView_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __IShellDispatch_FWD_DEFINED__
    __IShellDispatch_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellDispatch2_FWD_DEFINED__
    __IShellDispatch2_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellDispatch3_FWD_DEFINED__
    __IShellDispatch3_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellDispatch4_FWD_DEFINED__
    __IShellDispatch4_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellDispatch5_FWD_DEFINED__
    __IShellDispatch5_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellDispatch6_FWD_DEFINED__
    __IShellDispatch6_FWD_DEFINED__ equ <>
  endif
  ifndef __Shell_FWD_DEFINED__
    __Shell_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __ShellDispatchInproc_FWD_DEFINED__
    __ShellDispatchInproc_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __IFileSearchBand_FWD_DEFINED__
    __IFileSearchBand_FWD_DEFINED__ equ <>
  endif
  ifndef __FileSearchBand_FWD_DEFINED__
    __FileSearchBand_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __IWebWizardHost_FWD_DEFINED__
    __IWebWizardHost_FWD_DEFINED__ equ <>
  endif
  ifndef __IWebWizardHost2_FWD_DEFINED__
    __IWebWizardHost2_FWD_DEFINED__ equ <>
  endif
  ifndef __INewWDEvents_FWD_DEFINED__
    __INewWDEvents_FWD_DEFINED__ equ <>
  endif
  ifndef __IAutoComplete_FWD_DEFINED__
    __IAutoComplete_FWD_DEFINED__ equ <>
  endif
  ifndef __IAutoComplete2_FWD_DEFINED__
    __IAutoComplete2_FWD_DEFINED__ equ <>
  endif
  ifndef __IEnumACString_FWD_DEFINED__
    __IEnumACString_FWD_DEFINED__ equ <>
  endif
  ifndef __IDataObjectAsyncCapability_FWD_DEFINED__
    __IDataObjectAsyncCapability_FWD_DEFINED__ equ <>
  endif
  include ocidl.inc
  ;[...]
  include winapifamily.inc
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    externdef __MIDL_itf_shldisp_0000_0000_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shldisp_0000_0000_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __Shell32_LIBRARY_DEFINED__
      __Shell32_LIBRARY_DEFINED__ equ <>
      DECLSPEC_UUID("35f1a0d0-3e9a-11d2-8499-005345000000")
      OfflineFolderStatus typedef SDWORD
      OFS_INACTIVE equ -1
      OFS_ONLINE equ (OFS_INACTIVE + 1)
      OFS_OFFLINE equ (OFS_ONLINE + 1)
      OFS_SERVERBACK equ (OFS_OFFLINE + 1)
      OFS_DIRTYCACHE equ (OFS_SERVERBACK + 1)

      DECLSPEC_UUID("742A99A0-C77E-11D0-A32C-00A0C91EEDBA")
      ShellFolderViewOptions typedef SDWORD
      SFVVO_SHOWALLOBJECTS equ 1h
      SFVVO_SHOWEXTENSIONS equ 2h
      SFVVO_SHOWCOMPCOLOR equ 8h
      SFVVO_SHOWSYSFILES equ 20h
      SFVVO_WIN95CLASSIC equ 40h
      SFVVO_DOUBLECLICKINWEBVIEW equ 80h
      SFVVO_DESKTOPHTML equ 200h

      if (NTDDI_VERSION ge NTDDI_WIN8)
      endif
      DECLSPEC_UUID("CA31EA20-48D0-11CF-8350-444553540000")
      ShellSpecialFolderConstants typedef SDWORD
      ssfDESKTOP equ 0
      ssfPROGRAMS equ 2h
      ssfCONTROLS equ 3h
      ssfPRINTERS equ 4h
      ssfPERSONAL equ 5h
      ssfFAVORITES equ 6h
      ssfSTARTUP equ 7h
      ssfRECENT equ 8h
      ssfSENDTO equ 9h
      ssfBITBUCKET equ 0ah
      ssfSTARTMENU equ 0bh
      ssfDESKTOPDIRECTORY equ 10h
      ssfDRIVES equ 11h
      ssfNETWORK equ 12h
      ssfNETHOOD equ 13h
      ssfFONTS equ 14h
      ssfTEMPLATES equ 15h
      ssfCOMMONSTARTMENU equ 16h
      ssfCOMMONPROGRAMS equ 17h
      ssfCOMMONSTARTUP equ 18h
      ssfCOMMONDESKTOPDIR equ 19h
      ssfAPPDATA equ 1ah
      ssfPRINTHOOD equ 1bh
      ssfLOCALAPPDATA equ 1ch
      ssfALTSTARTUP equ 1dh
      ssfCOMMONALTSTARTUP equ 1eh
      ssfCOMMONFAVORITES equ 1fh
      ssfINTERNETCACHE equ 20h
      ssfCOOKIES equ 21h
      ssfHISTORY equ 22h
      ssfCOMMONAPPDATA equ 23h
      ssfWINDOWS equ 24h
      ssfSYSTEM equ 25h
      ssfPROGRAMFILES equ 26h
      ssfMYPICTURES equ 27h
      ssfPROFILE equ 28h
      ssfSYSTEMx86 equ 29h
      ssfPROGRAMFILESx86 equ 30h

      externdef LIBID_Shell32:IID
      ifndef __IFolderViewOC_INTERFACE_DEFINED__
        __IFolderViewOC_INTERFACE_DEFINED__ equ <>
        externdef IID_IFolderViewOC:IID
        ;[...]
        COM_INTERFACE_BEG IFolderViewOC, IDispatch, <9BA05970-F6A8-11CF-A442-00A0C90A8F39>
          COM_MTD_STD SetFolderView, ptr IDispatch
        COM_INTERFACE_END
      endif
      ifndef __DShellFolderViewEvents_DISPINTERFACE_DEFINED__
        __DShellFolderViewEvents_DISPINTERFACE_DEFINED__ equ <>
        externdef DIID_DShellFolderViewEvents:IID
        ;[...]
        COM_INTERFACE_BEG DShellFolderViewEvents, IDispatch, <62112AA2-EBE4-11cf-A5FB-0020AFE7292D>
        COM_INTERFACE_END
      endif
      externdef CLSID_ShellFolderViewOC:CLSID
      ;[...]
      ifndef __DFConstraint_INTERFACE_DEFINED__
        __DFConstraint_INTERFACE_DEFINED__ equ <>
        externdef IID_DFConstraint:IID
        ;[...]
        COM_INTERFACE_BEG DFConstraint, IDispatch, <4a3df050-23bd-11d2-939f-00a0c91eedba>
          COM_MTD_STD get_Name, ptr BSTR
          COM_MTD_STD get_Value, ptr VARIANT
        COM_INTERFACE_END
      endif
      ifndef __FolderItem_INTERFACE_DEFINED__
        __FolderItem_INTERFACE_DEFINED__ equ <>
        LPFOLDERITEM typedef ptr FolderItem
        externdef IID_FolderItem:IID
        ;[...]
        COM_INTERFACE_BEG FolderItem, IDispatch, <FAC32C80-CBE4-11CE-8350-444553540000>
          COM_MTD_STD get_Application, ptr ptr IDispatch
          COM_MTD_STD get_Parent, ptr ptr IDispatch
          COM_MTD_STD get_Name, ptr BSTR
          COM_MTD_STD put_Name, BSTR
          COM_MTD_STD get_Path, ptr BSTR
          COM_MTD_STD get_GetLink, ptr ptr IDispatch
          COM_MTD_STD get_GetFolder, ptr ptr IDispatch
          COM_MTD_STD get_IsLink, ptr VARIANT_BOOL
          COM_MTD_STD get_IsFolder, ptr VARIANT_BOOL
          COM_MTD_STD get_IsFileSystem, ptr VARIANT_BOOL
          COM_MTD_STD get_IsBrowsable, ptr VARIANT_BOOL
          COM_MTD_STD get_ModifyDate, ptr DATE
          COM_MTD_STD put_ModifyDate, DATE
          COM_MTD_STD get_Size, ptr LONG
          COM_MTD_STD get_Type, ptr BSTR
          COM_MTD_STD Verbs, ptr ptr FolderItemVerbs
          COM_MTD_STD InvokeVerb, VARIANT
        COM_INTERFACE_END
      endif
      ifndef __FolderItems_INTERFACE_DEFINED__
        __FolderItems_INTERFACE_DEFINED__ equ <>
        externdef IID_FolderItems:IID
        ;[...]
        COM_INTERFACE_BEG FolderItems, IDispatch, <744129E0-CBE5-11CE-8350-444553540000>
          COM_MTD_STD get_Count, ptr SDWORD
          COM_MTD_STD get_Application, ptr ptr IDispatch
          COM_MTD_STD get_Parent, ptr ptr IDispatch
          COM_MTD_STD Item, VARIANT, ptr ptr FolderItem
          COM_MTD_STD _NewEnum, ptr ptr IUnknown
        COM_INTERFACE_END
      endif
      ifndef __FolderItemVerb_INTERFACE_DEFINED__
        __FolderItemVerb_INTERFACE_DEFINED__ equ <>
        externdef IID_FolderItemVerb:IID
        ;[...]
        COM_INTERFACE_BEG FolderItemVerb, IDispatch, <08EC3E00-50B0-11CF-960C-0080C7F4EE85>
          COM_MTD_STD get_Application, ptr ptr IDispatch
          COM_MTD_STD get_Parent, ptr ptr IDispatch
          COM_MTD_STD get_Name, ptr BSTR
          COM_MTD_STD DoIt
        COM_INTERFACE_END
      endif
      ifndef __FolderItemVerbs_INTERFACE_DEFINED__
        __FolderItemVerbs_INTERFACE_DEFINED__ equ <>
        externdef IID_FolderItemVerbs:IID
        ;[...]
        COM_INTERFACE_BEG FolderItemVerbs, IDispatch, <1F8352C0-50B0-11CF-960C-0080C7F4EE85>
          COM_MTD_STD get_Count, ptr SDWORD
          COM_MTD_STD get_Application, ptr ptr IDispatch
          COM_MTD_STD get_Parent, ptr ptr IDispatch
          COM_MTD_STD Item, VARIANT, ptr ptr FolderItemVerb
          COM_MTD_STD _NewEnum, ptr ptr IUnknown
        COM_INTERFACE_END
      endif
      ifndef __Folder_INTERFACE_DEFINED__
        __Folder_INTERFACE_DEFINED__ equ <>
        externdef IID_Folder:IID
        ;[...]
        COM_INTERFACE_BEG Folder, IDispatch, <BBCBDE60-C3FF-11CE-8350-444553540000>
          COM_MTD_STD get_Title, ptr BSTR
          COM_MTD_STD get_Application, ptr ptr IDispatch
          COM_MTD_STD get_Parent, ptr ptr IDispatch
          COM_MTD_STD get_ParentFolder, ptr ptr Folder
          COM_MTD_STD Items, ptr ptr FolderItems
          COM_MTD_STD ParseName, BSTR, ptr ptr FolderItem
          COM_MTD_STD NewFolder, BSTR, VARIANT
          COM_MTD_STD MoveHere, VARIANT, VARIANT
          COM_MTD_STD CopyHere, VARIANT, VARIANT
          COM_MTD_STD GetDetailsOf, VARIANT, SDWORD, ptr BSTR
        COM_INTERFACE_END
      endif
      ifndef __Folder2_INTERFACE_DEFINED__
        __Folder2_INTERFACE_DEFINED__ equ <>
        externdef IID_Folder2:IID
        ;[...]
        COM_INTERFACE_BEG Folder2, Folder, <f0d2d8ef-3890-11d2-bf8b-00c04fb93661>
          COM_MTD_STD get_Self, ptr ptr FolderItem
          COM_MTD_STD get_OfflineStatus, ptr LONG
          COM_MTD_STD Synchronize
          COM_MTD_STD get_HaveToShowWebViewBarricade, ptr VARIANT_BOOL
          COM_MTD_STD DismissedWebViewBarricade
        COM_INTERFACE_END
      endif
      ifndef __Folder3_INTERFACE_DEFINED__
        __Folder3_INTERFACE_DEFINED__ equ <>
        externdef IID_Folder3:IID
        ;[...]
        COM_INTERFACE_BEG Folder3, Folder2, <A7AE5F64-C4D7-4d7f-9307-4D24EE54B841>
          COM_MTD_STD get_ShowWebViewBarricade, ptr VARIANT_BOOL
          COM_MTD_STD put_ShowWebViewBarricade, VARIANT_BOOL
        COM_INTERFACE_END
      endif
      ifndef __FolderItem2_INTERFACE_DEFINED__
        __FolderItem2_INTERFACE_DEFINED__ equ <>
        externdef IID_FolderItem2:IID
        ;[...]
        COM_INTERFACE_BEG FolderItem2, FolderItem, <edc817aa-92b8-11d1-b075-00c04fc33aa5>
          COM_MTD_STD InvokeVerbEx, VARIANT, VARIANT
          COM_MTD_STD ExtendedProperty, BSTR, ptr VARIANT
        COM_INTERFACE_END
      endif
      externdef CLSID_ShellFolderItem:CLSID
      ;[...]
      ifndef __FolderItems2_INTERFACE_DEFINED__
        __FolderItems2_INTERFACE_DEFINED__ equ <>
        externdef IID_FolderItems2:IID
        ;[...]
        COM_INTERFACE_BEG FolderItems2, FolderItems, <C94F0AD0-F363-11d2-A327-00C04F8EEC7F>
          COM_MTD_STD InvokeVerbEx, VARIANT, VARIANT
        COM_INTERFACE_END
      endif
      ifndef __FolderItems3_INTERFACE_DEFINED__
        __FolderItems3_INTERFACE_DEFINED__ equ <>
        externdef IID_FolderItems3:IID
        ;[...]
        COM_INTERFACE_BEG FolderItems3, FolderItems2, <eaa7c309-bbec-49d5-821d-64d966cb667f>
          COM_MTD_STD Filter, SDWORD, BSTR
          COM_MTD_STD get_Verbs, ptr ptr FolderItemVerbs
        COM_INTERFACE_END
      endif
      ifndef __IShellLinkDual_INTERFACE_DEFINED__
        __IShellLinkDual_INTERFACE_DEFINED__ equ <>
        externdef IID_IShellLinkDual:IID
        ;[...]
        COM_INTERFACE_BEG IShellLinkDual, IDispatch, <88A05C00-F000-11CE-8350-444553540000>
          COM_MTD_STD get_Path, ptr BSTR
          COM_MTD_STD put_Path, BSTR
          COM_MTD_STD get_Description, ptr BSTR
          COM_MTD_STD put_Description, BSTR
          COM_MTD_STD get_WorkingDirectory, ptr BSTR
          COM_MTD_STD put_WorkingDirectory, BSTR
          COM_MTD_STD get_Arguments, ptr BSTR
          COM_MTD_STD put_Arguments, BSTR
          COM_MTD_STD get_Hotkey, ptr SDWORD
          COM_MTD_STD put_Hotkey, SDWORD
          COM_MTD_STD get_ShowCommand, ptr SDWORD
          COM_MTD_STD put_ShowCommand, SDWORD
          COM_MTD_STD Resolve, SDWORD
          COM_MTD_STD GetIconLocation, ptr BSTR, ptr SDWORD
          COM_MTD_STD SetIconLocation, BSTR, SDWORD
          COM_MTD_STD Save, VARIANT
        COM_INTERFACE_END
      endif
      ifndef __IShellLinkDual2_INTERFACE_DEFINED__
        __IShellLinkDual2_INTERFACE_DEFINED__ equ <>
        externdef IID_IShellLinkDual2:IID
        ;[...]
        COM_INTERFACE_BEG IShellLinkDual2, IShellLinkDual, <317EE249-F12E-11d2-B1E4-00C04F8EEB3E>
          COM_MTD_STD get_Target, ptr ptr FolderItem
        COM_INTERFACE_END
      endif
      externdef CLSID_ShellLinkObject:CLSID
      ;[...]
      ifndef __IShellFolderViewDual_INTERFACE_DEFINED__
        __IShellFolderViewDual_INTERFACE_DEFINED__ equ <>
        externdef IID_IShellFolderViewDual:IID
        ;[...]
        COM_INTERFACE_BEG IShellFolderViewDual, IDispatch, <E7A1AF80-4D96-11CF-960C-0080C7F4EE85>
          COM_MTD_STD get_Application, ptr ptr IDispatch
          COM_MTD_STD get_Parent, ptr ptr IDispatch
          COM_MTD_STD get_Folder, ptr ptr Folder
          COM_MTD_STD SelectedItems, ptr ptr FolderItems
          COM_MTD_STD get_FocusedItem, ptr ptr FolderItem
          COM_MTD_STD SelectItem, ptr VARIANT, SDWORD
          COM_MTD_STD PopupItemMenu, ptr FolderItem, VARIANT, VARIANT, ptr BSTR
          COM_MTD_STD get_Script, ptr ptr IDispatch
          COM_MTD_STD get_ViewOptions, ptr SDWORD
        COM_INTERFACE_END
      endif
      ifndef __IShellFolderViewDual2_INTERFACE_DEFINED__
        __IShellFolderViewDual2_INTERFACE_DEFINED__ equ <>
        externdef IID_IShellFolderViewDual2:IID
        ;[...]
        COM_INTERFACE_BEG IShellFolderViewDual2, IShellFolderViewDual, <31C147b6-0ADE-4A3C-B514-DDF932EF6D17>
          COM_MTD_STD get_CurrentViewMode, ptr UINT
          COM_MTD_STD put_CurrentViewMode, UINT
          COM_MTD_STD SelectItemRelative, SDWORD
        COM_INTERFACE_END
      endif
      ifndef __IShellFolderViewDual3_INTERFACE_DEFINED__
        __IShellFolderViewDual3_INTERFACE_DEFINED__ equ <>
        externdef IID_IShellFolderViewDual3:IID
        ;[...]
        COM_INTERFACE_BEG IShellFolderViewDual3, IShellFolderViewDual2, <29EC8E6C-46D3-411f-BAAA-611A6C9CAC66>
          COM_MTD_STD get_GroupBy, ptr BSTR
          COM_MTD_STD put_GroupBy, BSTR
          COM_MTD_STD get_FolderFlags, ptr DWORD
          COM_MTD_STD put_FolderFlags, DWORD
          COM_MTD_STD get_SortColumns, ptr BSTR
          COM_MTD_STD put_SortColumns, BSTR
          COM_MTD_STD put_IconSize, SDWORD
          COM_MTD_STD get_IconSize, ptr SDWORD
          COM_MTD_STD FilterView, BSTR
        COM_INTERFACE_END
      endif
      externdef CLSID_ShellFolderView:CLSID
      ;[...]
      ifndef __IShellDispatch_INTERFACE_DEFINED__
        __IShellDispatch_INTERFACE_DEFINED__ equ <>
        externdef IID_IShellDispatch:IID
        ;[...]
        COM_INTERFACE_BEG IShellDispatch, IDispatch, <D8F015C0-C278-11CE-A49E-444553540000>
          COM_MTD_STD get_Application, ptr ptr IDispatch
          COM_MTD_STD get_Parent, ptr ptr IDispatch
          COM_MTD_STD NameSpace, VARIANT, ptr ptr Folder
          COM_MTD_STD BrowseForFolder, SDWORD, BSTR, SDWORD, VARIANT, ptr ptr Folder
          COM_MTD_STD Windows, ptr ptr IDispatch
          COM_MTD_STD Open, VARIANT
          COM_MTD_STD Explore, VARIANT
          COM_MTD_STD MinimizeAll
          COM_MTD_STD UndoMinimizeALL
          COM_MTD_STD FileRun
          COM_MTD_STD CascadeWindows
          COM_MTD_STD TileVertically
          COM_MTD_STD TileHorizontally
          COM_MTD_STD ShutdownWindows
          COM_MTD_STD Suspend
          COM_MTD_STD EjectPC
          COM_MTD_STD SetTime
          COM_MTD_STD TrayProperties
          COM_MTD_STD Help
          COM_MTD_STD FindFiles
          COM_MTD_STD FindComputer
          COM_MTD_STD RefreshMenu
          COM_MTD_STD ControlPanelItem, BSTR
        COM_INTERFACE_END
      endif
      ifndef __IShellDispatch2_INTERFACE_DEFINED__
        __IShellDispatch2_INTERFACE_DEFINED__ equ <>
        externdef IID_IShellDispatch2:IID
        ;[...]
        COM_INTERFACE_BEG IShellDispatch2, IShellDispatch, <A4C6892C-3BA9-11d2-9DEA-00C04FB16162>
          COM_MTD_STD IsRestricted, BSTR, BSTR, ptr SDWORD
          COM_MTD_STD ShellExecute, BSTR, VARIANT, VARIANT, VARIANT, VARIANT
          COM_MTD_STD FindPrinter, BSTR, BSTR, BSTR
          COM_MTD_STD GetSystemInformation, BSTR, ptr VARIANT
          COM_MTD_STD ServiceStart, BSTR, VARIANT, ptr VARIANT
          COM_MTD_STD ServiceStop, BSTR, VARIANT, ptr VARIANT
          COM_MTD_STD IsServiceRunning, BSTR, ptr VARIANT
          COM_MTD_STD CanStartStopService, BSTR, ptr VARIANT
          COM_MTD_STD ShowBrowserBar, BSTR, VARIANT, ptr VARIANT
        COM_INTERFACE_END
      endif
      ifndef __IShellDispatch3_INTERFACE_DEFINED__
        __IShellDispatch3_INTERFACE_DEFINED__ equ <>
        externdef IID_IShellDispatch3:IID
        ;[...]
        COM_INTERFACE_BEG IShellDispatch3, IShellDispatch2, <177160ca-bb5a-411c-841d-bd38facdeaa0>
          COM_MTD_STD AddToRecent, VARIANT, BSTR
        COM_INTERFACE_END
      endif
      ifndef __IShellDispatch4_INTERFACE_DEFINED__
        __IShellDispatch4_INTERFACE_DEFINED__ equ <>
        externdef IID_IShellDispatch4:IID
        ;[...]
        COM_INTERFACE_BEG IShellDispatch4, IShellDispatch3, <efd84b2d-4bcf-4298-be25-eb542a59fbda>
          COM_MTD_STD WindowsSecurity
          COM_MTD_STD ToggleDesktop
          COM_MTD_STD ExplorerPolicy, BSTR, ptr VARIANT
          COM_MTD_STD GetSetting, SDWORD, ptr VARIANT_BOOL
        COM_INTERFACE_END
      endif
      ifndef __IShellDispatch5_INTERFACE_DEFINED__
        __IShellDispatch5_INTERFACE_DEFINED__ equ <>
        externdef IID_IShellDispatch5:IID
        ;[...]
        COM_INTERFACE_BEG IShellDispatch5, IShellDispatch4, <866738b9-6cf2-4de8-8767-f794ebe74f4e>
          COM_MTD_STD WindowSwitcher
        COM_INTERFACE_END
      endif
      ifndef __IShellDispatch6_INTERFACE_DEFINED__
        __IShellDispatch6_INTERFACE_DEFINED__ equ <>
        externdef IID_IShellDispatch6:IID
        ;[...]
        COM_INTERFACE_BEG IShellDispatch6, IShellDispatch5, <286e6f1b-7113-4355-9562-96b7e9d64c54>
          COM_MTD_STD SearchCommand
        COM_INTERFACE_END
      endif
      externdef CLSID_Shell:CLSID
      ;[...]
      externdef CLSID_ShellDispatchInproc:CLSID
      ifndef __IFileSearchBand_INTERFACE_DEFINED__
        __IFileSearchBand_INTERFACE_DEFINED__ equ <>
        externdef IID_IFileSearchBand:IID
        ;[...]
        COM_INTERFACE_BEG IFileSearchBand, IDispatch, <2D91EEA1-9932-11d2-BE86-00A0C9A83DA1>
          COM_MTD_STD SetFocus
          COM_MTD_STD SetSearchParameters, ptr BSTR, VARIANT_BOOL, ptr VARIANT, ptr VARIANT
          COM_MTD_STD get_SearchID, ptr BSTR
          COM_MTD_STD get_Scope, ptr VARIANT
          COM_MTD_STD get_QueryFile, ptr VARIANT
        COM_INTERFACE_END
      endif
      externdef CLSID_FileSearchBand:CLSID
      ;[...]
      ifndef __IWebWizardHost_INTERFACE_DEFINED__
        __IWebWizardHost_INTERFACE_DEFINED__ equ <>
        externdef IID_IWebWizardHost:IID
        ;[...]
        COM_INTERFACE_BEG IWebWizardHost, IDispatch, <18bcc359-4990-4bfb-b951-3c83702be5f9>
          COM_MTD_STD FinalBack
          COM_MTD_STD FinalNext
          COM_MTD_STD Cancel
          COM_MTD_STD put_Caption, BSTR
          COM_MTD_STD get_Caption, ptr BSTR
          COM_MTD_STD put_Property, BSTR, ptr VARIANT
          COM_MTD_STD get_Property, BSTR, ptr VARIANT
          COM_MTD_STD SetWizardButtons, VARIANT_BOOL, VARIANT_BOOL, VARIANT_BOOL
          COM_MTD_STD SetHeaderText, BSTR, BSTR
        COM_INTERFACE_END
      endif
      ifndef __IWebWizardHost2_INTERFACE_DEFINED__
        __IWebWizardHost2_INTERFACE_DEFINED__ equ <>
        externdef IID_IWebWizardHost2:IID
        ;[...]
        COM_INTERFACE_BEG IWebWizardHost2, IWebWizardHost, <F9C013DC-3C23-4041-8E39-CFB402F7EA59>
          COM_MTD_STD SignString, BSTR, ptr BSTR
        COM_INTERFACE_END
      endif
      ifndef __INewWDEvents_INTERFACE_DEFINED__
        __INewWDEvents_INTERFACE_DEFINED__ equ <>
        externdef IID_INewWDEvents:IID
        ;[...]
        COM_INTERFACE_BEG INewWDEvents, IWebWizardHost, <0751c551-7568-41c9-8e5b-e22e38919236>
          COM_MTD_STD PassportAuthenticate, BSTR, ptr VARIANT_BOOL
        COM_INTERFACE_END
      endif
    endif
    externdef __MIDL_itf_shldisp_0000_0001_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shldisp_0000_0001_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IAutoComplete_INTERFACE_DEFINED__
      __IAutoComplete_INTERFACE_DEFINED__ equ <>
      LPAUTOCOMPLETE typedef ptr IAutoComplete
      externdef IID_IAutoComplete:IID
      ;[...]
      COM_INTERFACE_BEG IAutoComplete, IUnknown, <00bb2762-6a77-11d0-a535-00c04fd7d062>
        COM_MTD_STD Init, HWND, ptr IUnknown, LPCWSTR, LPCWSTR
        COM_MTD_STD Enable, BOOL
      COM_INTERFACE_END
    endif
    ifndef __IAutoComplete2_INTERFACE_DEFINED__
      __IAutoComplete2_INTERFACE_DEFINED__ equ <>
      LPAUTOCOMPLETE2 typedef ptr IAutoComplete2
      AUTOCOMPLETEOPTIONS typedef SDWORD
      ACO_NONE equ 0
      ACO_AUTOSUGGEST equ 1h
      ACO_AUTOAPPEND equ 2h
      ACO_SEARCH equ 4h
      ACO_FILTERPREFIXES equ 8h
      ACO_USETAB equ 10h
      ACO_UPDOWNKEYDROPSLIST equ 20h
      ACO_RTLREADING equ 40h
      ACO_WORD_FILTER equ 80h
      ACO_NOPREFIXFILTERING equ 100h
      _tagAUTOCOMPLETEOPTIONS typedef AUTOCOMPLETEOPTIONS

      externdef IID_IAutoComplete2:IID
      ;[...]
      COM_INTERFACE_BEG IAutoComplete2, IAutoComplete, <EAC04BC0-3791-11d2-BB95-0060977B464C>
        COM_MTD_STD SetOptions, DWORD
        COM_MTD_STD GetOptions, ptr DWORD
      COM_INTERFACE_END
    endif
    externdef __MIDL_itf_shldisp_0000_0003_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shldisp_0000_0003_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IEnumACString_INTERFACE_DEFINED__
      __IEnumACString_INTERFACE_DEFINED__ equ <>
      PENUMACSTRING typedef ptr IEnumACString
      LPENUMACSTRING typedef ptr IEnumACString
      ACENUMOPTION typedef SDWORD
      ACEO_NONE equ 0
      ACEO_MOSTRECENTFIRST equ 1h
      ACEO_FIRSTUNUSED equ 10000h
      _tagACENUMOPTION typedef ACENUMOPTION

      externdef IID_IEnumACString:IID
      ;[...]
      COM_INTERFACE_BEG IEnumACString, IEnumString, <8E74C210-CF9D-4eaf-A403-7356428F0A5A>
        COM_MTD_STD NextItem, LPWSTR, ULONG, ptr ULONG
        COM_MTD_STD SetEnumOptions, DWORD
        COM_MTD_STD GetEnumOptions, ptr DWORD
      COM_INTERFACE_END
    endif
    ifndef __IDataObjectAsyncCapability_INTERFACE_DEFINED__
      __IDataObjectAsyncCapability_INTERFACE_DEFINED__ equ <>
      externdef IID_IDataObjectAsyncCapability:IID
      ;[...]
      COM_INTERFACE_BEG IDataObjectAsyncCapability, IUnknown, <3D8B0590-F691-11d2-8EA9-006097DF5BD4>
        COM_MTD_STD SetAsyncMode, BOOL
        COM_MTD_STD GetAsyncMode, ptr BOOL
        COM_MTD_STD StartOperation, ptr IBindCtx
        COM_MTD_STD InOperation, ptr BOOL
        COM_MTD_STD EndOperation, HRESULT, ptr IBindCtx, DWORD
      COM_INTERFACE_END
    endif
  endif
  externdef __MIDL_itf_shldisp_0000_0005_v0_0_c_ifspec:RPC_IF_HANDLE
  externdef __MIDL_itf_shldisp_0000_0005_v0_0_s_ifspec:RPC_IF_HANDLE
  ;[...]
endif
