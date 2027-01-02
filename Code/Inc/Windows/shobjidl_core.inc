;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 20:52:12
;(C) G. Friedrich April 2024
;Source file: z:\fx\gen2\header\10.0.22000.0\um\shobjidl_core.h
;             Created on (UTC) 01/01/2027 20:33:07
;             Last modified on (UTC) 01/01/2027 20:33:07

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
ifndef __shobjidl_core_h__
  __shobjidl_core_h__ equ <>
  ifndef DECLSPEC_XFGVIRT
    ;[...]
    DECLSPEC_XFGVIRT macro base, func
      exitm <>
    endm
  endif
  ifndef __IContextMenu_FWD_DEFINED__
    __IContextMenu_FWD_DEFINED__ equ <>
  endif
  ifndef __IContextMenu2_FWD_DEFINED__
    __IContextMenu2_FWD_DEFINED__ equ <>
  endif
  ifndef __IContextMenu3_FWD_DEFINED__
    __IContextMenu3_FWD_DEFINED__ equ <>
  endif
  ifndef __IExecuteCommand_FWD_DEFINED__
    __IExecuteCommand_FWD_DEFINED__ equ <>
  endif
  ifndef __IPersistFolder_FWD_DEFINED__
    __IPersistFolder_FWD_DEFINED__ equ <>
  endif
  ifndef __IRunnableTask_FWD_DEFINED__
    __IRunnableTask_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellTaskScheduler_FWD_DEFINED__
    __IShellTaskScheduler_FWD_DEFINED__ equ <>
  endif
  ifndef __IPersistFolder2_FWD_DEFINED__
    __IPersistFolder2_FWD_DEFINED__ equ <>
  endif
  ifndef __IPersistFolder3_FWD_DEFINED__
    __IPersistFolder3_FWD_DEFINED__ equ <>
  endif
  ifndef __IPersistIDList_FWD_DEFINED__
    __IPersistIDList_FWD_DEFINED__ equ <>
  endif
  ifndef __IEnumIDList_FWD_DEFINED__
    __IEnumIDList_FWD_DEFINED__ equ <>
  endif
  ifndef __IEnumFullIDList_FWD_DEFINED__
    __IEnumFullIDList_FWD_DEFINED__ equ <>
  endif
  ifndef __IFileSyncMergeHandler_FWD_DEFINED__
    __IFileSyncMergeHandler_FWD_DEFINED__ equ <>
  endif
  ifndef __IObjectWithFolderEnumMode_FWD_DEFINED__
    __IObjectWithFolderEnumMode_FWD_DEFINED__ equ <>
  endif
  ifndef __IParseAndCreateItem_FWD_DEFINED__
    __IParseAndCreateItem_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellFolder_FWD_DEFINED__
    __IShellFolder_FWD_DEFINED__ equ <>
  endif
  ifndef __IEnumExtraSearch_FWD_DEFINED__
    __IEnumExtraSearch_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellFolder2_FWD_DEFINED__
    __IShellFolder2_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellView_FWD_DEFINED__
    __IShellView_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellView2_FWD_DEFINED__
    __IShellView2_FWD_DEFINED__ equ <>
  endif
  ifndef __IFolderView_FWD_DEFINED__
    __IFolderView_FWD_DEFINED__ equ <>
  endif
  ifndef __IFolderView2_FWD_DEFINED__
    __IFolderView2_FWD_DEFINED__ equ <>
  endif
  ifndef __IFolderViewSettings_FWD_DEFINED__
    __IFolderViewSettings_FWD_DEFINED__ equ <>
  endif
  ifndef __IInitializeNetworkFolder_FWD_DEFINED__
    __IInitializeNetworkFolder_FWD_DEFINED__ equ <>
  endif
  ifndef __INetworkFolderInternal_FWD_DEFINED__
    __INetworkFolderInternal_FWD_DEFINED__ equ <>
  endif
  ifndef __IPreviewHandlerVisuals_FWD_DEFINED__
    __IPreviewHandlerVisuals_FWD_DEFINED__ equ <>
  endif
  ifndef __ICommDlgBrowser_FWD_DEFINED__
    __ICommDlgBrowser_FWD_DEFINED__ equ <>
  endif
  ifndef __ICommDlgBrowser2_FWD_DEFINED__
    __ICommDlgBrowser2_FWD_DEFINED__ equ <>
  endif
  ifndef __IColumnManager_FWD_DEFINED__
    __IColumnManager_FWD_DEFINED__ equ <>
  endif
  ifndef __IFolderFilterSite_FWD_DEFINED__
    __IFolderFilterSite_FWD_DEFINED__ equ <>
  endif
  ifndef __IFolderFilter_FWD_DEFINED__
    __IFolderFilter_FWD_DEFINED__ equ <>
  endif
  ifndef __IInputObjectSite_FWD_DEFINED__
    __IInputObjectSite_FWD_DEFINED__ equ <>
  endif
  ifndef __IInputObject_FWD_DEFINED__
    __IInputObject_FWD_DEFINED__ equ <>
  endif
  ifndef __IInputObject2_FWD_DEFINED__
    __IInputObject2_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellIcon_FWD_DEFINED__
    __IShellIcon_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellBrowser_FWD_DEFINED__
    __IShellBrowser_FWD_DEFINED__ equ <>
  endif
  ifndef __IProfferService_FWD_DEFINED__
    __IProfferService_FWD_DEFINED__ equ <>
  endif
  ifndef __IGetServiceIds_FWD_DEFINED__
    __IGetServiceIds_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellItem_FWD_DEFINED__
    __IShellItem_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellItem2_FWD_DEFINED__
    __IShellItem2_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellItemImageFactory_FWD_DEFINED__
    __IShellItemImageFactory_FWD_DEFINED__ equ <>
  endif
  ifndef __IEnumShellItems_FWD_DEFINED__
    __IEnumShellItems_FWD_DEFINED__ equ <>
  endif
  ifndef __ITransferAdviseSink_FWD_DEFINED__
    __ITransferAdviseSink_FWD_DEFINED__ equ <>
  endif
  ifndef __ITransferSource_FWD_DEFINED__
    __ITransferSource_FWD_DEFINED__ equ <>
  endif
  ifndef __IEnumResources_FWD_DEFINED__
    __IEnumResources_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellItemResources_FWD_DEFINED__
    __IShellItemResources_FWD_DEFINED__ equ <>
  endif
  ifndef __ITransferDestination_FWD_DEFINED__
    __ITransferDestination_FWD_DEFINED__ equ <>
  endif
  ifndef __IFileOperationProgressSink_FWD_DEFINED__
    __IFileOperationProgressSink_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellItemArray_FWD_DEFINED__
    __IShellItemArray_FWD_DEFINED__ equ <>
  endif
  ifndef __IInitializeWithItem_FWD_DEFINED__
    __IInitializeWithItem_FWD_DEFINED__ equ <>
  endif
  ifndef __IObjectWithSelection_FWD_DEFINED__
    __IObjectWithSelection_FWD_DEFINED__ equ <>
  endif
  ifndef __IObjectWithBackReferences_FWD_DEFINED__
    __IObjectWithBackReferences_FWD_DEFINED__ equ <>
  endif
  ifndef __IPropertyUI_FWD_DEFINED__
    __IPropertyUI_FWD_DEFINED__ equ <>
  endif
  ifndef __ICategoryProvider_FWD_DEFINED__
    __ICategoryProvider_FWD_DEFINED__ equ <>
  endif
  ifndef __ICategorizer_FWD_DEFINED__
    __ICategorizer_FWD_DEFINED__ equ <>
  endif
  ifndef __IDropTargetHelper_FWD_DEFINED__
    __IDropTargetHelper_FWD_DEFINED__ equ <>
  endif
  ifndef __IDragSourceHelper_FWD_DEFINED__
    __IDragSourceHelper_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellLinkA_FWD_DEFINED__
    __IShellLinkA_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellLinkW_FWD_DEFINED__
    __IShellLinkW_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellLinkDataList_FWD_DEFINED__
    __IShellLinkDataList_FWD_DEFINED__ equ <>
  endif
  ifndef __IResolveShellLink_FWD_DEFINED__
    __IResolveShellLink_FWD_DEFINED__ equ <>
  endif
  ifndef __IActionProgressDialog_FWD_DEFINED__
    __IActionProgressDialog_FWD_DEFINED__ equ <>
  endif
  ifndef __IActionProgress_FWD_DEFINED__
    __IActionProgress_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellExtInit_FWD_DEFINED__
    __IShellExtInit_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellPropSheetExt_FWD_DEFINED__
    __IShellPropSheetExt_FWD_DEFINED__ equ <>
  endif
  ifndef __IRemoteComputer_FWD_DEFINED__
    __IRemoteComputer_FWD_DEFINED__ equ <>
  endif
  ifndef __IQueryContinue_FWD_DEFINED__
    __IQueryContinue_FWD_DEFINED__ equ <>
  endif
  ifndef __IObjectWithCancelEvent_FWD_DEFINED__
    __IObjectWithCancelEvent_FWD_DEFINED__ equ <>
  endif
  ifndef __IUserNotification_FWD_DEFINED__
    __IUserNotification_FWD_DEFINED__ equ <>
  endif
  ifndef __IItemNameLimits_FWD_DEFINED__
    __IItemNameLimits_FWD_DEFINED__ equ <>
  endif
  ifndef __ISearchFolderItemFactory_FWD_DEFINED__
    __ISearchFolderItemFactory_FWD_DEFINED__ equ <>
  endif
  ifndef __IExtractImage_FWD_DEFINED__
    __IExtractImage_FWD_DEFINED__ equ <>
  endif
  ifndef __IExtractImage2_FWD_DEFINED__
    __IExtractImage2_FWD_DEFINED__ equ <>
  endif
  ifndef __IThumbnailHandlerFactory_FWD_DEFINED__
    __IThumbnailHandlerFactory_FWD_DEFINED__ equ <>
  endif
  ifndef __IParentAndItem_FWD_DEFINED__
    __IParentAndItem_FWD_DEFINED__ equ <>
  endif
  ifndef __IDockingWindow_FWD_DEFINED__
    __IDockingWindow_FWD_DEFINED__ equ <>
  endif
  ifndef __IDeskBand_FWD_DEFINED__
    __IDeskBand_FWD_DEFINED__ equ <>
  endif
  ifndef __IDeskBandInfo_FWD_DEFINED__
    __IDeskBandInfo_FWD_DEFINED__ equ <>
  endif
  ifndef __ITaskbarList_FWD_DEFINED__
    __ITaskbarList_FWD_DEFINED__ equ <>
  endif
  ifndef __ITaskbarList2_FWD_DEFINED__
    __ITaskbarList2_FWD_DEFINED__ equ <>
  endif
  ifndef __ITaskbarList3_FWD_DEFINED__
    __ITaskbarList3_FWD_DEFINED__ equ <>
  endif
  ifndef __ITaskbarList4_FWD_DEFINED__
    __ITaskbarList4_FWD_DEFINED__ equ <>
  endif
  ifndef __IExplorerBrowserEvents_FWD_DEFINED__
    __IExplorerBrowserEvents_FWD_DEFINED__ equ <>
  endif
  ifndef __IExplorerBrowser_FWD_DEFINED__
    __IExplorerBrowser_FWD_DEFINED__ equ <>
  endif
  ifndef __IEnumObjects_FWD_DEFINED__
    __IEnumObjects_FWD_DEFINED__ equ <>
  endif
  ifndef __IOperationsProgressDialog_FWD_DEFINED__
    __IOperationsProgressDialog_FWD_DEFINED__ equ <>
  endif
  ifndef __IIOCancelInformation_FWD_DEFINED__
    __IIOCancelInformation_FWD_DEFINED__ equ <>
  endif
  ifndef __IFileOperation_FWD_DEFINED__
    __IFileOperation_FWD_DEFINED__ equ <>
  endif
  ifndef __IFileOperation2_FWD_DEFINED__
    __IFileOperation2_FWD_DEFINED__ equ <>
  endif
  ifndef __IObjectProvider_FWD_DEFINED__
    __IObjectProvider_FWD_DEFINED__ equ <>
  endif
  ifndef __INamespaceWalkCB_FWD_DEFINED__
    __INamespaceWalkCB_FWD_DEFINED__ equ <>
  endif
  ifndef __INamespaceWalkCB2_FWD_DEFINED__
    __INamespaceWalkCB2_FWD_DEFINED__ equ <>
  endif
  ifndef __INamespaceWalk_FWD_DEFINED__
    __INamespaceWalk_FWD_DEFINED__ equ <>
  endif
  ifndef __IBandSite_FWD_DEFINED__
    __IBandSite_FWD_DEFINED__ equ <>
  endif
  ifndef __IModalWindow_FWD_DEFINED__
    __IModalWindow_FWD_DEFINED__ equ <>
  endif
  ifndef __IContextMenuSite_FWD_DEFINED__
    __IContextMenuSite_FWD_DEFINED__ equ <>
  endif
  ifndef __IMenuBand_FWD_DEFINED__
    __IMenuBand_FWD_DEFINED__ equ <>
  endif
  ifndef __IRegTreeItem_FWD_DEFINED__
    __IRegTreeItem_FWD_DEFINED__ equ <>
  endif
  ifndef __IDeskBar_FWD_DEFINED__
    __IDeskBar_FWD_DEFINED__ equ <>
  endif
  ifndef __IMenuPopup_FWD_DEFINED__
    __IMenuPopup_FWD_DEFINED__ equ <>
  endif
  ifndef __IFileIsInUse_FWD_DEFINED__
    __IFileIsInUse_FWD_DEFINED__ equ <>
  endif
  ifndef __IFileDialogEvents_FWD_DEFINED__
    __IFileDialogEvents_FWD_DEFINED__ equ <>
  endif
  ifndef __IFileDialog_FWD_DEFINED__
    __IFileDialog_FWD_DEFINED__ equ <>
  endif
  ifndef __IFileSaveDialog_FWD_DEFINED__
    __IFileSaveDialog_FWD_DEFINED__ equ <>
  endif
  ifndef __IFileOpenDialog_FWD_DEFINED__
    __IFileOpenDialog_FWD_DEFINED__ equ <>
  endif
  ifndef __IFileDialogCustomize_FWD_DEFINED__
    __IFileDialogCustomize_FWD_DEFINED__ equ <>
  endif
  ifndef __IApplicationAssociationRegistration_FWD_DEFINED__
    __IApplicationAssociationRegistration_FWD_DEFINED__ equ <>
  endif
  ifndef __IDelegateFolder_FWD_DEFINED__
    __IDelegateFolder_FWD_DEFINED__ equ <>
  endif
  ifndef __IBrowserFrameOptions_FWD_DEFINED__
    __IBrowserFrameOptions_FWD_DEFINED__ equ <>
  endif
  ifndef __INewWindowManager_FWD_DEFINED__
    __INewWindowManager_FWD_DEFINED__ equ <>
  endif
  ifndef __IAttachmentExecute_FWD_DEFINED__
    __IAttachmentExecute_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellMenuCallback_FWD_DEFINED__
    __IShellMenuCallback_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellMenu_FWD_DEFINED__
    __IShellMenu_FWD_DEFINED__ equ <>
  endif
  ifndef __IKnownFolder_FWD_DEFINED__
    __IKnownFolder_FWD_DEFINED__ equ <>
  endif
  ifndef __IKnownFolderManager_FWD_DEFINED__
    __IKnownFolderManager_FWD_DEFINED__ equ <>
  endif
  ifndef __ISharingConfigurationManager_FWD_DEFINED__
    __ISharingConfigurationManager_FWD_DEFINED__ equ <>
  endif
  ifndef __IRelatedItem_FWD_DEFINED__
    __IRelatedItem_FWD_DEFINED__ equ <>
  endif
  ifndef __IIdentityName_FWD_DEFINED__
    __IIdentityName_FWD_DEFINED__ equ <>
  endif
  ifndef __IDelegateItem_FWD_DEFINED__
    __IDelegateItem_FWD_DEFINED__ equ <>
  endif
  ifndef __ICurrentItem_FWD_DEFINED__
    __ICurrentItem_FWD_DEFINED__ equ <>
  endif
  ifndef __ITransferMediumItem_FWD_DEFINED__
    __ITransferMediumItem_FWD_DEFINED__ equ <>
  endif
  ifndef __IDisplayItem_FWD_DEFINED__
    __IDisplayItem_FWD_DEFINED__ equ <>
  endif
  ifndef __IViewStateIdentityItem_FWD_DEFINED__
    __IViewStateIdentityItem_FWD_DEFINED__ equ <>
  endif
  ifndef __IPreviewItem_FWD_DEFINED__
    __IPreviewItem_FWD_DEFINED__ equ <>
  endif
  ifndef __IDestinationStreamFactory_FWD_DEFINED__
    __IDestinationStreamFactory_FWD_DEFINED__ equ <>
  endif
  ifndef __ICreateProcessInputs_FWD_DEFINED__
    __ICreateProcessInputs_FWD_DEFINED__ equ <>
  endif
  ifndef __ICreatingProcess_FWD_DEFINED__
    __ICreatingProcess_FWD_DEFINED__ equ <>
  endif
  ifndef __ILaunchUIContext_FWD_DEFINED__
    __ILaunchUIContext_FWD_DEFINED__ equ <>
  endif
  ifndef __ILaunchUIContextProvider_FWD_DEFINED__
    __ILaunchUIContextProvider_FWD_DEFINED__ equ <>
  endif
  ifndef __INewMenuClient_FWD_DEFINED__
    __INewMenuClient_FWD_DEFINED__ equ <>
  endif
  ifndef __IInitializeWithBindCtx_FWD_DEFINED__
    __IInitializeWithBindCtx_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellItemFilter_FWD_DEFINED__
    __IShellItemFilter_FWD_DEFINED__ equ <>
  endif
  ifndef __INameSpaceTreeControl_FWD_DEFINED__
    __INameSpaceTreeControl_FWD_DEFINED__ equ <>
  endif
  ifndef __INameSpaceTreeControlFolderCapabilities_FWD_DEFINED__
    __INameSpaceTreeControlFolderCapabilities_FWD_DEFINED__ equ <>
  endif
  ifndef __IPreviewHandler_FWD_DEFINED__
    __IPreviewHandler_FWD_DEFINED__ equ <>
  endif
  ifndef __IPreviewHandlerFrame_FWD_DEFINED__
    __IPreviewHandlerFrame_FWD_DEFINED__ equ <>
  endif
  ifndef __IExplorerPaneVisibility_FWD_DEFINED__
    __IExplorerPaneVisibility_FWD_DEFINED__ equ <>
  endif
  ifndef __IContextMenuCB_FWD_DEFINED__
    __IContextMenuCB_FWD_DEFINED__ equ <>
  endif
  ifndef __IDefaultExtractIconInit_FWD_DEFINED__
    __IDefaultExtractIconInit_FWD_DEFINED__ equ <>
  endif
  ifndef __IExplorerCommand_FWD_DEFINED__
    __IExplorerCommand_FWD_DEFINED__ equ <>
  endif
  ifndef __IExplorerCommandState_FWD_DEFINED__
    __IExplorerCommandState_FWD_DEFINED__ equ <>
  endif
  ifndef __IInitializeCommand_FWD_DEFINED__
    __IInitializeCommand_FWD_DEFINED__ equ <>
  endif
  ifndef __IEnumExplorerCommand_FWD_DEFINED__
    __IEnumExplorerCommand_FWD_DEFINED__ equ <>
  endif
  ifndef __IExplorerCommandProvider_FWD_DEFINED__
    __IExplorerCommandProvider_FWD_DEFINED__ equ <>
  endif
  ifndef __IOpenControlPanel_FWD_DEFINED__
    __IOpenControlPanel_FWD_DEFINED__ equ <>
  endif
  ifndef __IFileSystemBindData_FWD_DEFINED__
    __IFileSystemBindData_FWD_DEFINED__ equ <>
  endif
  ifndef __IFileSystemBindData2_FWD_DEFINED__
    __IFileSystemBindData2_FWD_DEFINED__ equ <>
  endif
  ifndef __ICustomDestinationList_FWD_DEFINED__
    __ICustomDestinationList_FWD_DEFINED__ equ <>
  endif
  ifndef __IApplicationDestinations_FWD_DEFINED__
    __IApplicationDestinations_FWD_DEFINED__ equ <>
  endif
  ifndef __IApplicationDocumentLists_FWD_DEFINED__
    __IApplicationDocumentLists_FWD_DEFINED__ equ <>
  endif
  ifndef __IObjectWithAppUserModelID_FWD_DEFINED__
    __IObjectWithAppUserModelID_FWD_DEFINED__ equ <>
  endif
  ifndef __IObjectWithProgID_FWD_DEFINED__
    __IObjectWithProgID_FWD_DEFINED__ equ <>
  endif
  ifndef __IUpdateIDList_FWD_DEFINED__
    __IUpdateIDList_FWD_DEFINED__ equ <>
  endif
  ifndef __IDesktopWallpaper_FWD_DEFINED__
    __IDesktopWallpaper_FWD_DEFINED__ equ <>
  endif
  ifndef __IHomeGroup_FWD_DEFINED__
    __IHomeGroup_FWD_DEFINED__ equ <>
  endif
  ifndef __IInitializeWithPropertyStore_FWD_DEFINED__
    __IInitializeWithPropertyStore_FWD_DEFINED__ equ <>
  endif
  ifndef __IOpenSearchSource_FWD_DEFINED__
    __IOpenSearchSource_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellLibrary_FWD_DEFINED__
    __IShellLibrary_FWD_DEFINED__ equ <>
  endif
  ifndef __IDefaultFolderMenuInitialize_FWD_DEFINED__
    __IDefaultFolderMenuInitialize_FWD_DEFINED__ equ <>
  endif
  ifndef __IApplicationActivationManager_FWD_DEFINED__
    __IApplicationActivationManager_FWD_DEFINED__ equ <>
  endif
  ifndef __IVirtualDesktopManager_FWD_DEFINED__
    __IVirtualDesktopManager_FWD_DEFINED__ equ <>
  endif
  ifndef __DesktopWallpaper_FWD_DEFINED__
    __DesktopWallpaper_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __ShellDesktop_FWD_DEFINED__
    __ShellDesktop_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __ShellFSFolder_FWD_DEFINED__
    __ShellFSFolder_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __NetworkPlaces_FWD_DEFINED__
    __NetworkPlaces_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __ShellLink_FWD_DEFINED__
    __ShellLink_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __DriveSizeCategorizer_FWD_DEFINED__
    __DriveSizeCategorizer_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __DriveTypeCategorizer_FWD_DEFINED__
    __DriveTypeCategorizer_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __FreeSpaceCategorizer_FWD_DEFINED__
    __FreeSpaceCategorizer_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __SizeCategorizer_FWD_DEFINED__
    __SizeCategorizer_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __PropertiesUI_FWD_DEFINED__
    __PropertiesUI_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __UserNotification_FWD_DEFINED__
    __UserNotification_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __TaskbarList_FWD_DEFINED__
    __TaskbarList_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __ShellItem_FWD_DEFINED__
    __ShellItem_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __NamespaceWalker_FWD_DEFINED__
    __NamespaceWalker_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __FileOperation_FWD_DEFINED__
    __FileOperation_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __FileOpenDialog_FWD_DEFINED__
    __FileOpenDialog_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __FileSaveDialog_FWD_DEFINED__
    __FileSaveDialog_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __KnownFolderManager_FWD_DEFINED__
    __KnownFolderManager_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __SharingConfigurationManager_FWD_DEFINED__
    __SharingConfigurationManager_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __NetworkConnections_FWD_DEFINED__
    __NetworkConnections_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __ScheduledTasks_FWD_DEFINED__
    __ScheduledTasks_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __ApplicationAssociationRegistration_FWD_DEFINED__
    __ApplicationAssociationRegistration_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __SearchFolderItemFactory_FWD_DEFINED__
    __SearchFolderItemFactory_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __OpenControlPanel_FWD_DEFINED__
    __OpenControlPanel_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __MailRecipient_FWD_DEFINED__
    __MailRecipient_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __NetworkExplorerFolder_FWD_DEFINED__
    __NetworkExplorerFolder_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __DestinationList_FWD_DEFINED__
    __DestinationList_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __ApplicationDestinations_FWD_DEFINED__
    __ApplicationDestinations_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __ApplicationDocumentLists_FWD_DEFINED__
    __ApplicationDocumentLists_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __HomeGroup_FWD_DEFINED__
    __HomeGroup_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __ShellLibrary_FWD_DEFINED__
    __ShellLibrary_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __AppStartupLink_FWD_DEFINED__
    __AppStartupLink_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __EnumerableObjectCollection_FWD_DEFINED__
    __EnumerableObjectCollection_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __FrameworkInputPane_FWD_DEFINED__
    __FrameworkInputPane_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __DefFolderMenu_FWD_DEFINED__
    __DefFolderMenu_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __AppVisibility_FWD_DEFINED__
    __AppVisibility_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __AppShellVerbHandler_FWD_DEFINED__
    __AppShellVerbHandler_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __ExecuteUnknown_FWD_DEFINED__
    __ExecuteUnknown_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __PackageDebugSettings_FWD_DEFINED__
    __PackageDebugSettings_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __SuspensionDependencyManager_FWD_DEFINED__
    __SuspensionDependencyManager_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __ApplicationActivationManager_FWD_DEFINED__
    __ApplicationActivationManager_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __ApplicationDesignModeSettings_FWD_DEFINED__
    __ApplicationDesignModeSettings_FWD_DEFINED__ equ <>
    ;[...]
  endif
  ifndef __IAssocHandlerInvoker_FWD_DEFINED__
    __IAssocHandlerInvoker_FWD_DEFINED__ equ <>
  endif
  ifndef __IAssocHandler_FWD_DEFINED__
    __IAssocHandler_FWD_DEFINED__ equ <>
  endif
  ifndef __IEnumAssocHandlers_FWD_DEFINED__
    __IEnumAssocHandlers_FWD_DEFINED__ equ <>
  endif
  ifndef __IDataObjectProvider_FWD_DEFINED__
    __IDataObjectProvider_FWD_DEFINED__ equ <>
  endif
  ifndef __IDataTransferManagerInterop_FWD_DEFINED__
    __IDataTransferManagerInterop_FWD_DEFINED__ equ <>
  endif
  ifndef __IFrameworkInputPaneHandler_FWD_DEFINED__
    __IFrameworkInputPaneHandler_FWD_DEFINED__ equ <>
  endif
  ifndef __IFrameworkInputPane_FWD_DEFINED__
    __IFrameworkInputPane_FWD_DEFINED__ equ <>
  endif
  ifndef __IAppVisibilityEvents_FWD_DEFINED__
    __IAppVisibilityEvents_FWD_DEFINED__ equ <>
  endif
  ifndef __IAppVisibility_FWD_DEFINED__
    __IAppVisibility_FWD_DEFINED__ equ <>
  endif
  ifndef __IPackageExecutionStateChangeNotification_FWD_DEFINED__
    __IPackageExecutionStateChangeNotification_FWD_DEFINED__ equ <>
  endif
  ifndef __IPackageDebugSettings_FWD_DEFINED__
    __IPackageDebugSettings_FWD_DEFINED__ equ <>
  endif
  ifndef __IPackageDebugSettings2_FWD_DEFINED__
    __IPackageDebugSettings2_FWD_DEFINED__ equ <>
  endif
  ifndef __ISuspensionDependencyManager_FWD_DEFINED__
    __ISuspensionDependencyManager_FWD_DEFINED__ equ <>
  endif
  ifndef __IExecuteCommandApplicationHostEnvironment_FWD_DEFINED__
    __IExecuteCommandApplicationHostEnvironment_FWD_DEFINED__ equ <>
  endif
  ifndef __IExecuteCommandHost_FWD_DEFINED__
    __IExecuteCommandHost_FWD_DEFINED__ equ <>
  endif
  ifndef __IApplicationDesignModeSettings_FWD_DEFINED__
    __IApplicationDesignModeSettings_FWD_DEFINED__ equ <>
  endif
  ifndef __IApplicationDesignModeSettings2_FWD_DEFINED__
    __IApplicationDesignModeSettings2_FWD_DEFINED__ equ <>
  endif
  ifndef __ILaunchTargetMonitor_FWD_DEFINED__
    __ILaunchTargetMonitor_FWD_DEFINED__ equ <>
  endif
  ifndef __ILaunchSourceViewSizePreference_FWD_DEFINED__
    __ILaunchSourceViewSizePreference_FWD_DEFINED__ equ <>
  endif
  ifndef __ILaunchTargetViewSizePreference_FWD_DEFINED__
    __ILaunchTargetViewSizePreference_FWD_DEFINED__ equ <>
  endif
  ifndef __ILaunchSourceAppUserModelId_FWD_DEFINED__
    __ILaunchSourceAppUserModelId_FWD_DEFINED__ equ <>
  endif
  ifndef __IInitializeWithWindow_FWD_DEFINED__
    __IInitializeWithWindow_FWD_DEFINED__ equ <>
  endif
  ifndef __IHandlerInfo_FWD_DEFINED__
    __IHandlerInfo_FWD_DEFINED__ equ <>
  endif
  ifndef __IHandlerInfo2_FWD_DEFINED__
    __IHandlerInfo2_FWD_DEFINED__ equ <>
  endif
  ifndef __IHandlerActivationHost_FWD_DEFINED__
    __IHandlerActivationHost_FWD_DEFINED__ equ <>
  endif
  ifndef __IAppActivationUIInfo_FWD_DEFINED__
    __IAppActivationUIInfo_FWD_DEFINED__ equ <>
  endif
  ifndef __IContactManagerInterop_FWD_DEFINED__
    __IContactManagerInterop_FWD_DEFINED__ equ <>
  endif
  ifndef __IShellIconOverlayIdentifier_FWD_DEFINED__
    __IShellIconOverlayIdentifier_FWD_DEFINED__ equ <>
  endif
  ifndef __IBannerNotificationHandler_FWD_DEFINED__
    __IBannerNotificationHandler_FWD_DEFINED__ equ <>
  endif
  ifndef __ISortColumnArray_FWD_DEFINED__
    __ISortColumnArray_FWD_DEFINED__ equ <>
  endif
  ifndef __IPropertyKeyStore_FWD_DEFINED__
    __IPropertyKeyStore_FWD_DEFINED__ equ <>
  endif
  include objidl.inc
  include shtypes.inc
  include servprov.inc
  include comcat.inc
  include propsys.inc
  include ObjectArray.inc
  ;[...]
  include winapifamily.inc
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    include sherrors.inc
    ifndef SHSTDAPI
      if Defined(_SHELL32_)
        ifndef SHSTDAPI
        SHSTDAPI equ <STDAPI>
        endif
        SHSTDAPI_ macro type_
          exitm <STDAPI_(type_)>
        endm
      else
        ifndef SHSTDAPI
        SHSTDAPI equ <EXTERN_C DECLSPEC_IMPORT HRESULT STDAPICALLTYPE>
        endif
        SHSTDAPI_ macro type_
          exitm <EXTERN_C DECLSPEC_IMPORT type_ STDAPICALLTYPE>
        endm
      endif
    endif
    CMF_NORMAL equ 00000000h
    CMF_DEFAULTONLY equ 00000001h
    CMF_VERBSONLY equ 00000002h
    CMF_EXPLORE equ 00000004h
    CMF_NOVERBS equ 00000008h
    CMF_CANRENAME equ 00000010h
    CMF_NODEFAULT equ 00000020h
    if (NTDDI_VERSION lt NTDDI_VISTA)
      CMF_INCLUDESTATIC equ 00000040h
    endif
    if (NTDDI_VERSION ge NTDDI_VISTA)
      CMF_ITEMMENU equ 00000080h
    endif
    CMF_EXTENDEDVERBS equ 00000100h
    if (NTDDI_VERSION ge NTDDI_VISTA)
      CMF_DISABLEDVERBS equ 00000200h
    endif
    CMF_ASYNCVERBSTATE equ 00000400h
    CMF_OPTIMIZEFORINVOKE equ 00000800h
    CMF_SYNCCASCADEMENU equ 00001000h
    CMF_DONOTPICKDEFAULT equ 00002000h
    CMF_RESERVED equ 0ffff0000h
    GCS_VERBA equ 00000000h
    GCS_HELPTEXTA equ 00000001h
    GCS_VALIDATEA equ 00000002h
    GCS_VERBW equ 00000004h
    GCS_HELPTEXTW equ 00000005h
    GCS_VALIDATEW equ 00000006h
    GCS_VERBICONW equ 00000014h
    GCS_UNICODE equ 00000004h
    ifdef UNICODE
      GCS_VERB equ <GCS_VERBW>
      GCS_HELPTEXT equ <GCS_HELPTEXTW>
      GCS_VALIDATE equ <GCS_VALIDATEW>
    else
      ifndef GCS_VERB
      GCS_VERB equ <GCS_VERBA>
      endif
      ifndef GCS_HELPTEXT
      GCS_HELPTEXT equ <GCS_HELPTEXTA>
      endif
      ifndef GCS_VALIDATE
      GCS_VALIDATE equ <GCS_VALIDATEA>
      endif
    endif
    CMDSTR_NEWFOLDERA equ <"NewFolder">
    CMDSTR_VIEWLISTA equ <"ViewList">
    CMDSTR_VIEWDETAILSA equ <"ViewDetails">
    CMDSTR_NEWFOLDERW equ <L("NewFolder")>
    CMDSTR_VIEWLISTW equ <L("ViewList")>
    CMDSTR_VIEWDETAILSW equ <L("ViewDetails")>
    ifdef UNICODE
      CMDSTR_NEWFOLDER equ <CMDSTR_NEWFOLDERW>
      CMDSTR_VIEWLIST equ <CMDSTR_VIEWLISTW>
      CMDSTR_VIEWDETAILS equ <CMDSTR_VIEWDETAILSW>
    else
      ifndef CMDSTR_NEWFOLDER
      CMDSTR_NEWFOLDER equ <CMDSTR_NEWFOLDERA>
      endif
      ifndef CMDSTR_VIEWLIST
      CMDSTR_VIEWLIST equ <CMDSTR_VIEWLISTA>
      endif
      ifndef CMDSTR_VIEWDETAILS
      CMDSTR_VIEWDETAILS equ <CMDSTR_VIEWDETAILSA>
      endif
    endif
    CMIC_MASK_HOTKEY equ <SEE_MASK_HOTKEY>
    CMIC_MASK_ICON equ <SEE_MASK_ICON>
    CMIC_MASK_FLAG_NO_UI equ <SEE_MASK_FLAG_NO_UI>
    CMIC_MASK_UNICODE equ <SEE_MASK_UNICODE>
    CMIC_MASK_NO_CONSOLE equ <SEE_MASK_NO_CONSOLE>
    if (NTDDI_VERSION lt NTDDI_VISTA)
      CMIC_MASK_HASLINKNAME equ <SEE_MASK_HASLINKNAME>
      CMIC_MASK_HASTITLE equ <SEE_MASK_HASTITLE>
    endif
    CMIC_MASK_FLAG_SEP_VDM equ <SEE_MASK_FLAG_SEPVDM>
    CMIC_MASK_ASYNCOK equ <SEE_MASK_ASYNCOK>
    if (NTDDI_VERSION ge NTDDI_VISTA)
      CMIC_MASK_NOASYNC equ <SEE_MASK_NOASYNC>
    endif
    CMIC_MASK_SHIFT_DOWN equ 10000000h
    CMIC_MASK_CONTROL_DOWN equ 40000000h
    CMIC_MASK_FLAG_LOG_USAGE equ <SEE_MASK_FLAG_LOG_USAGE>
    CMIC_MASK_NOZONECHECKS equ <SEE_MASK_NOZONECHECKS>
    CMIC_MASK_PTINVOKE equ 20000000h
    @PackPush 8
    if  not Defined(HMONITOR_DECLARED) and  not Defined(HMONITOR) and (WINVER lt 0500h)
      HMONITOR_DECLARED equ <>
      DECLARE_HANDLE HMONITOR
    endif
    CMINVOKECOMMANDINFO struct @Align
      cbSize DWORD ?
      fMask DWORD ?
      hwnd HWND ?
      lpVerb LPCSTR ?
      lpParameters LPCSTR ?
      lpDirectory LPCSTR ?
      nShow SDWORD ?
      dwHotKey DWORD ?
      hIcon HANDLE ?
    CMINVOKECOMMANDINFO ends
    _CMINVOKECOMMANDINFO typedef CMINVOKECOMMANDINFO
    LPCMINVOKECOMMANDINFO typedef ptr CMINVOKECOMMANDINFO
    PCCMINVOKECOMMANDINFO typedef ptr CMINVOKECOMMANDINFO
    CMINVOKECOMMANDINFOEX struct @Align
      cbSize DWORD ?
      fMask DWORD ?
      hwnd HWND ?
      lpVerb LPCSTR ?
      lpParameters LPCSTR ?
      lpDirectory LPCSTR ?
      nShow SDWORD ?
      dwHotKey DWORD ?
      hIcon HANDLE ?
      lpTitle LPCSTR ?
      lpVerbW LPCWSTR ?
      lpParametersW LPCWSTR ?
      lpDirectoryW LPCWSTR ?
      lpTitleW LPCWSTR ?
      ptInvoke POINT <>
    CMINVOKECOMMANDINFOEX ends
    _CMINVOKECOMMANDINFOEX typedef CMINVOKECOMMANDINFOEX
    LPCMINVOKECOMMANDINFOEX typedef ptr CMINVOKECOMMANDINFOEX
    PCCMINVOKECOMMANDINFOEX typedef ptr CMINVOKECOMMANDINFOEX
    CMINVOKECOMMANDINFOEX_REMOTE struct @Align
      cbSize DWORD ?
      fMask DWORD ?
      hwnd HWND ?
      lpVerbString LPCSTR ?
      lpParameters LPCSTR ?
      lpDirectory LPCSTR ?
      nShow SDWORD ?
      dwHotKey DWORD ?
      lpTitle LPCSTR ?
      lpVerbWString LPCWSTR ?
      lpParametersW LPCWSTR ?
      lpDirectoryW LPCWSTR ?
      lpTitleW LPCWSTR ?
      ptInvoke POINT <>
      lpVerbInt UINT ?
      lpVerbWInt UINT ?
    CMINVOKECOMMANDINFOEX_REMOTE ends
    @PackPop
    externdef __MIDL_itf_shobjidl_core_0000_0000_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0000_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IContextMenu_INTERFACE_DEFINED__
      __IContextMenu_INTERFACE_DEFINED__ equ <>
      externdef IID_IContextMenu:IID
      ;[...]
      COM_INTERFACE_BEG IContextMenu, IUnknown, <000214e4-0000-0000-c000-000000000046>
        COM_MTD_STD QueryContextMenu, HMENU, UINT, UINT, UINT, UINT
        COM_MTD_STD InvokeCommand, ptr CMINVOKECOMMANDINFO
        COM_MTD_STD GetCommandString, UINT_PTR, UINT, ptr UINT, ptr CHAR, UINT
      COM_INTERFACE_END
      @ProtoOnce IContextMenu_RemoteQueryContextMenu_Proxy, <WIN_STD_CALL_CONV :ptr IContextMenu, :HMENU, :UINT, :UINT, :UINT, :UINT, :ptr UINT, :ptr ptr HANDLE, :ptr ptr ULONG>
      @ProtoOnce IContextMenu_RemoteQueryContextMenu_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce IContextMenu_RemoteInvokeCommand_Proxy, <WIN_STD_CALL_CONV :ptr IContextMenu, :ptr CMINVOKECOMMANDINFOEX_REMOTE>
      @ProtoOnce IContextMenu_RemoteInvokeCommand_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      @ProtoOnce IContextMenu_RemoteGetCommandString_Proxy, <WIN_STD_CALL_CONV :ptr IContextMenu, :UINT_PTR, :UINT, :ptr UINT, :ptr CHAR, :UINT>
      @ProtoOnce IContextMenu_RemoteGetCommandString_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
    LPCONTEXTMENU typedef ptr IContextMenu
    externdef __MIDL_itf_shobjidl_core_0000_0001_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0001_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IContextMenu2_INTERFACE_DEFINED__
      __IContextMenu2_INTERFACE_DEFINED__ equ <>
      externdef IID_IContextMenu2:IID
      ;[...]
      COM_INTERFACE_BEG IContextMenu2, IContextMenu, <000214f4-0000-0000-c000-000000000046>
        COM_MTD_STD HandleMenuMsg, UINT, WPARAM, LPARAM
      COM_INTERFACE_END
      @ProtoOnce IContextMenu2_RemoteHandleMenuMsg_Proxy, <WIN_STD_CALL_CONV :ptr IContextMenu2, :UINT, :WPARAM, :LPARAM>
      @ProtoOnce IContextMenu2_RemoteHandleMenuMsg_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
    LPCONTEXTMENU2 typedef ptr IContextMenu2
    externdef __MIDL_itf_shobjidl_core_0000_0002_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0002_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IContextMenu3_INTERFACE_DEFINED__
      __IContextMenu3_INTERFACE_DEFINED__ equ <>
      externdef IID_IContextMenu3:IID
      ;[...]
      COM_INTERFACE_BEG IContextMenu3, IContextMenu2, <BCFCE0A0-EC17-11d0-8D10-00A0C90F2719>
        COM_MTD_STD HandleMenuMsg2, UINT, WPARAM, LPARAM, ptr LRESULT
      COM_INTERFACE_END
      @ProtoOnce IContextMenu3_RemoteHandleMenuMsg2_Proxy, <WIN_STD_CALL_CONV :ptr IContextMenu3, :UINT, :WPARAM, :LPARAM, :ptr LRESULT>
      @ProtoOnce IContextMenu3_RemoteHandleMenuMsg2_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
    LPCONTEXTMENU3 typedef ptr IContextMenu3
    externdef __MIDL_itf_shobjidl_core_0000_0003_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0003_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IExecuteCommand_INTERFACE_DEFINED__
      __IExecuteCommand_INTERFACE_DEFINED__ equ <>
      externdef IID_IExecuteCommand:IID
      ;[...]
      COM_INTERFACE_BEG IExecuteCommand, IUnknown, <7F9185B0-CB92-43c5-80A9-92277A4F7B54>
        COM_MTD_STD SetKeyState, DWORD
        COM_MTD_STD SetParameters, LPCWSTR
        COM_MTD_STD SetPosition, POINT
        COM_MTD_STD SetShowWindow, SDWORD
        COM_MTD_STD SetNoShowUI, BOOL
        COM_MTD_STD SetDirectory, LPCWSTR
        COM_MTD_STD Execute
      COM_INTERFACE_END
    endif
    ifndef __IPersistFolder_INTERFACE_DEFINED__
      __IPersistFolder_INTERFACE_DEFINED__ equ <>
      externdef IID_IPersistFolder:IID
      ;[...]
      COM_INTERFACE_BEG IPersistFolder, IPersist, <000214EA-0000-0000-C000-000000000046>
        COM_MTD_STD Initialize, PCIDLIST_ABSOLUTE
      COM_INTERFACE_END
    endif
    LPPERSISTFOLDER typedef ptr IPersistFolder
    IRTIR_TASK_NOT_RUNNING equ 0
    IRTIR_TASK_RUNNING equ 1
    IRTIR_TASK_SUSPENDED equ 2
    IRTIR_TASK_PENDING equ 3
    IRTIR_TASK_FINISHED equ 4
    externdef __MIDL_itf_shobjidl_core_0000_0005_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0005_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IRunnableTask_INTERFACE_DEFINED__
      __IRunnableTask_INTERFACE_DEFINED__ equ <>
      externdef IID_IRunnableTask:IID
      ;[...]
      COM_INTERFACE_BEG IRunnableTask, IUnknown, <85788d00-6807-11d0-b810-00c04fd706ec>
        COM_MTD_STD Run
        COM_MTD_STD Kill_, BOOL
        COM_MTD_STD Suspend
        COM_MTD_STD Resume
        COM_MTD_STD IsRunning
      COM_INTERFACE_END
    endif
    TOID_NULL equ <GUID_NULL>
    ITSAT_DEFAULT_LPARAM equ (- 1)
    ITSAT_DEFAULT_PRIORITY equ 10000000h
    ITSAT_MAX_PRIORITY equ 7fffffffh
    ITSAT_MIN_PRIORITY equ 00000000h
    ITSSFLAG_COMPLETE_ON_DESTROY equ 0000h
    ITSSFLAG_KILL_ON_DESTROY equ 0001h
    ITSSFLAG_FLAGS_MASK equ 0003h
    ITSS_THREAD_DESTROY_DEFAULT_TIMEOUT equ (10 * 1000)
    ITSS_THREAD_TERMINATE_TIMEOUT equ <(INFINITE)>
    ITSS_THREAD_TIMEOUT_NO_CHANGE equ (INFINITE - 1)
    externdef __MIDL_itf_shobjidl_core_0000_0006_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0006_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IShellTaskScheduler_INTERFACE_DEFINED__
      __IShellTaskScheduler_INTERFACE_DEFINED__ equ <>
      externdef IID_IShellTaskScheduler:IID
      ;[...]
      COM_INTERFACE_BEG IShellTaskScheduler, IUnknown, <6CCB7BE0-6807-11d0-B810-00C04FD706EC>
        COM_MTD_STD AddTask, ptr IRunnableTask, REFTASKOWNERID, DWORD_PTR, DWORD
        COM_MTD_STD RemoveTasks, REFTASKOWNERID, DWORD_PTR, BOOL
        COM_MTD_STD CountTasks, REFTASKOWNERID
        COM_MTD_STD Status, DWORD, DWORD
      COM_INTERFACE_END
    endif
    SID_ShellTaskScheduler equ <IID_IShellTaskScheduler>
    externdef __MIDL_itf_shobjidl_core_0000_0007_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0007_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IPersistFolder2_INTERFACE_DEFINED__
      __IPersistFolder2_INTERFACE_DEFINED__ equ <>
      externdef IID_IPersistFolder2:IID
      ;[...]
      COM_INTERFACE_BEG IPersistFolder2, IPersistFolder, <1AC3D9F0-175C-11d1-95BE-00609797EA4F>
        COM_MTD_STD GetCurFolder, ptr PIDLIST_ABSOLUTE
      COM_INTERFACE_END
    endif
    CSIDL_FLAG_PFTI_TRACKTARGET equ <CSIDL_FLAG_DONT_VERIFY>
    @PackPush 8
    PERSIST_FOLDER_TARGET_INFO struct @Align
      pidlTargetFolder PIDLIST_ABSOLUTE ?
      szTargetParsingName WCHAR 260 dup (?)
      szNetworkProvider WCHAR 260 dup (?)
      dwAttributes DWORD ?
      csidl SDWORD ?
    PERSIST_FOLDER_TARGET_INFO ends
    _PERSIST_FOLDER_TARGET_INFO typedef PERSIST_FOLDER_TARGET_INFO
    @PackPop
    externdef __MIDL_itf_shobjidl_core_0000_0008_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0008_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IPersistFolder3_INTERFACE_DEFINED__
      __IPersistFolder3_INTERFACE_DEFINED__ equ <>
      externdef IID_IPersistFolder3:IID
      ;[...]
      COM_INTERFACE_BEG IPersistFolder3, IPersistFolder2, <CEF04FDF-FE72-11d2-87A5-00C04F6837CF>
        COM_MTD_STD InitializeEx, ptr IBindCtx, PCIDLIST_ABSOLUTE, ptr PERSIST_FOLDER_TARGET_INFO
        COM_MTD_STD GetFolderTargetInfo, ptr PERSIST_FOLDER_TARGET_INFO
      COM_INTERFACE_END
    endif
    if (NTDDI_VERSION ge NTDDI_WINXP) or (_WIN32_IE ge _WIN32_IE_IE70)
      externdef __MIDL_itf_shobjidl_core_0000_0009_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0009_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IPersistIDList_INTERFACE_DEFINED__
        __IPersistIDList_INTERFACE_DEFINED__ equ <>
        externdef IID_IPersistIDList:IID
        ;[...]
        COM_INTERFACE_BEG IPersistIDList, IPersist, <1079acfc-29bd-11d3-8e0d-00c04f6837d5>
          COM_MTD_STD SetIDList, PCIDLIST_ABSOLUTE
          COM_MTD_STD GetIDList, ptr PIDLIST_ABSOLUTE
        COM_INTERFACE_END
      endif
    endif
    externdef __MIDL_itf_shobjidl_core_0000_0010_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0010_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IEnumIDList_INTERFACE_DEFINED__
      __IEnumIDList_INTERFACE_DEFINED__ equ <>
      externdef IID_IEnumIDList:IID
      ;[...]
      COM_INTERFACE_BEG IEnumIDList, IUnknown, <000214F2-0000-0000-C000-000000000046>
        COM_MTD_STD Next, ULONG, ptr PITEMID_CHILD, ptr ULONG
        COM_MTD_STD Skip, ULONG
        COM_MTD_STD Reset
        COM_MTD_STD Clone, ptr ptr IEnumIDList
      COM_INTERFACE_END
      @ProtoOnce IEnumIDList_RemoteNext_Proxy, <WIN_STD_CALL_CONV :ptr IEnumIDList, :ULONG, :ptr PITEMID_CHILD, :ptr ULONG>
      @ProtoOnce IEnumIDList_RemoteNext_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
    LPENUMIDLIST typedef ptr IEnumIDList
    externdef __MIDL_itf_shobjidl_core_0000_0011_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0011_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IEnumFullIDList_INTERFACE_DEFINED__
      __IEnumFullIDList_INTERFACE_DEFINED__ equ <>
      externdef IID_IEnumFullIDList:IID
      ;[...]
      COM_INTERFACE_BEG IEnumFullIDList, IUnknown, <d0191542-7954-4908-bc06-b2360bbe45ba>
        COM_MTD_STD Next, ULONG, ptr PIDLIST_ABSOLUTE, ptr ULONG
        COM_MTD_STD Skip, ULONG
        COM_MTD_STD Reset
        COM_MTD_STD Clone, ptr ptr IEnumFullIDList
      COM_INTERFACE_END
      @ProtoOnce IEnumFullIDList_RemoteNext_Proxy, <WIN_STD_CALL_CONV :ptr IEnumFullIDList, :ULONG, :ptr PIDLIST_ABSOLUTE, :ptr ULONG>
      @ProtoOnce IEnumFullIDList_RemoteNext_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
    _SHGDNF typedef SDWORD
    SHGDN_NORMAL equ 0
    SHGDN_INFOLDER equ 1h
    SHGDN_FOREDITING equ 1000h
    SHGDN_FORADDRESSBAR equ 4000h
    SHGDN_FORPARSING equ 8000h

    SHGDNF typedef DWORD
    _SHCONTF typedef SDWORD
    SHCONTF_CHECKING_FOR_CHILDREN equ 10h
    SHCONTF_FOLDERS equ 20h
    SHCONTF_NONFOLDERS equ 40h
    SHCONTF_INCLUDEHIDDEN equ 80h
    SHCONTF_INIT_ON_FIRST_NEXT equ 100h
    SHCONTF_NETPRINTERSRCH equ 200h
    SHCONTF_SHAREABLE equ 400h
    SHCONTF_STORAGE equ 800h
    SHCONTF_NAVIGATION_ENUM equ 1000h
    SHCONTF_FASTITEMS equ 2000h
    SHCONTF_FLATLIST equ 4000h
    SHCONTF_ENABLE_ASYNC equ 8000h
    SHCONTF_INCLUDESUPERHIDDEN equ 10000h

    SHCONTF typedef DWORD
    SHCIDS_ALLFIELDS equ 80000000h
    SHCIDS_CANONICALONLY equ 10000000h
    SHCIDS_BITMASK equ 0FFFF0000h
    SHCIDS_COLUMNMASK equ 0000FFFFh
    SFGAO_CANCOPY equ <DROPEFFECT_COPY>
    SFGAO_CANMOVE equ <DROPEFFECT_MOVE>
    SFGAO_CANLINK equ <DROPEFFECT_LINK>
    SFGAO_STORAGE equ 00000008h
    SFGAO_CANRENAME equ 00000010h
    SFGAO_CANDELETE equ 00000020h
    SFGAO_HASPROPSHEET equ 00000040h
    SFGAO_DROPTARGET equ 00000100h
    SFGAO_CAPABILITYMASK equ 00000177h
    SFGAO_PLACEHOLDER equ 00000800h
    SFGAO_SYSTEM equ 00001000h
    SFGAO_ENCRYPTED equ 00002000h
    SFGAO_ISSLOW equ 00004000h
    SFGAO_GHOSTED equ 00008000h
    SFGAO_LINK equ 00010000h
    SFGAO_SHARE equ 00020000h
    SFGAO_READONLY equ 00040000h
    SFGAO_HIDDEN equ 00080000h
    SFGAO_DISPLAYATTRMASK equ 000FC000h
    SFGAO_FILESYSANCESTOR equ 10000000h
    SFGAO_FOLDER equ 20000000h
    SFGAO_FILESYSTEM equ 40000000h
    SFGAO_HASSUBFOLDER equ 80000000h
    SFGAO_CONTENTSMASK equ 80000000h
    SFGAO_VALIDATE equ 01000000h
    SFGAO_REMOVABLE equ 02000000h
    SFGAO_COMPRESSED equ 04000000h
    SFGAO_BROWSABLE equ 08000000h
    SFGAO_NONENUMERATED equ 00100000h
    SFGAO_NEWCONTENT equ 00200000h
    SFGAO_CANMONIKER equ 00400000h
    SFGAO_HASSTORAGE equ 00400000h
    SFGAO_STREAM equ 00400000h
    SFGAO_STORAGEANCESTOR equ 00800000h
    SFGAO_STORAGECAPMASK equ 70C50008h
    SFGAO_PKEYSFGAOMASK equ 81044000h
    SFGAOF typedef ULONG
    SYNC_TRANSFER_STATUS typedef SDWORD
    STS_NONE equ 0
    STS_NEEDSUPLOAD equ 1h
    STS_NEEDSDOWNLOAD equ 2h
    STS_TRANSFERRING equ 4h
    STS_PAUSED equ 8h
    STS_HASERROR equ 10h
    STS_FETCHING_METADATA equ 20h
    STS_USER_REQUESTED_REFRESH equ 40h
    STS_HASWARNING equ 80h
    STS_EXCLUDED equ 100h
    STS_INCOMPLETE equ 200h
    STS_PLACEHOLDER_IFEMPTY equ 400h

    DEFINE_ENUM_FLAG_OPERATORS(SYNC_TRANSFER_STATUS)
    STORAGE_PROVIDER_FILE_FLAGS typedef SDWORD
    SPFF_NONE equ 0
    SPFF_DOWNLOAD_BY_DEFAULT equ 1h
    SPFF_CREATED_ON_THIS_DEVICE equ 2h

    DEFINE_ENUM_FLAG_OPERATORS(STORAGE_PROVIDER_FILE_FLAGS)
    PLACEHOLDER_STATES typedef SDWORD
    PS_NONE equ 0
    PS_MARKED_FOR_OFFLINE_AVAILABILITY equ 1h
    PS_FULL_PRIMARY_STREAM_AVAILABLE equ 2h
    PS_CREATE_FILE_ACCESSIBLE equ 4h
    PS_CLOUDFILE_PLACEHOLDER equ 8h
    PS_DEFAULT equ ((PS_MARKED_FOR_OFFLINE_AVAILABILITY or PS_FULL_PRIMARY_STREAM_AVAILABLE) or PS_CREATE_FILE_ACCESSIBLE)
    PS_ALL equ (((PS_MARKED_FOR_OFFLINE_AVAILABILITY or PS_FULL_PRIMARY_STREAM_AVAILABLE) or PS_CREATE_FILE_ACCESSIBLE) or PS_CLOUDFILE_PLACEHOLDER)

    DEFINE_ENUM_FLAG_OPERATORS(PLACEHOLDER_STATES)
    CONFLICT_RESOLUTION_CLSID_KEY equ <L("ConflictResolutionCLSID")>
    MERGE_UPDATE_STATUS typedef SDWORD
    MUS_COMPLETE equ 0
    MUS_USERINPUTNEEDED equ (MUS_COMPLETE + 1)
    MUS_FAILED equ (MUS_USERINPUTNEEDED + 1)

    externdef __MIDL_itf_shobjidl_core_0000_0012_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0012_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IFileSyncMergeHandler_INTERFACE_DEFINED__
      __IFileSyncMergeHandler_INTERFACE_DEFINED__ equ <>
      externdef IID_IFileSyncMergeHandler:IID
      ;[...]
      COM_INTERFACE_BEG IFileSyncMergeHandler, IUnknown, <d97b5aac-c792-433c-975d-35c4eadc7a9d>
        COM_MTD_STD Merge, LPCWSTR, LPCWSTR, ptr MERGE_UPDATE_STATUS
        COM_MTD_STD ShowResolveConflictUIAsync, LPCWSTR, HMONITOR
      COM_INTERFACE_END
    endif
    STR_BIND_FORCE_FOLDER_SHORTCUT_RESOLVE equ <L("Force Folder Shortcut Resolve")>
    STR_AVOID_DRIVE_RESTRICTION_POLICY equ <L("Avoid Drive Restriction Policy")>
    ifndef STR_AVOID_DRIVE_RESTRICTION_POLICY
    STR_AVOID_DRIVE_RESTRICTION_POLICY equ <L("Avoid Drive Restriction Policy")>
    endif
    STR_SKIP_BINDING_CLSID equ <L("Skip Binding CLSID")>
    STR_PARSE_PREFER_FOLDER_BROWSING equ <L("Parse Prefer Folder Browsing")>
    STR_DONT_PARSE_RELATIVE equ <L("Don't Parse Relative")>
    STR_PARSE_TRANSLATE_ALIASES equ <L("Parse Translate Aliases")>
    STR_PARSE_SKIP_NET_CACHE equ <L("Skip Net Resource Cache")>
    STR_PARSE_SHELL_PROTOCOL_TO_FILE_OBJECTS equ <L("Parse Shell Protocol To File Objects")>
    if (_WIN32_IE ge 0700h)
      STR_TRACK_CLSID equ <L("Track the CLSID")>
      STR_INTERNAL_NAVIGATE equ <L("Internal Navigation")>
      STR_PARSE_PROPERTYSTORE equ <L("DelegateNamedProperties")>
      STR_NO_VALIDATE_FILENAME_CHARS equ <L("NoValidateFilenameChars")>
      STR_BIND_DELEGATE_CREATE_OBJECT equ <L("Delegate Object Creation")>
      STR_PARSE_ALLOW_INTERNET_SHELL_FOLDERS equ <L("Allow binding to Internet shell folder handlers and negate STR_PARSE_PREFER_WEB_BROWSING")>
      STR_PARSE_PREFER_WEB_BROWSING equ <L("Do not bind to Internet shell folder handlers")>
      STR_PARSE_SHOW_NET_DIAGNOSTICS_UI equ <L("Show network diagnostics UI")>
      STR_PARSE_DONT_REQUIRE_VALIDATED_URLS equ <L("Do not require validated URLs")>
      STR_INTERNETFOLDER_PARSE_ONLY_URLMON_BINDABLE equ <L("Validate URL")>
    endif
    if (NTDDI_VERSION ge NTDDI_WIN8)
      BIND_INTERRUPTABLE equ 0FFFFFFFFh
    endif
    if (NTDDI_VERSION ge NTDDI_WIN7)
      STR_BIND_FOLDERS_READ_ONLY equ <L("Folders As Read Only")>
      STR_BIND_FOLDER_ENUM_MODE equ <L("Folder Enum Mode")>
      FOLDER_ENUM_MODE typedef SDWORD
      FEM_VIEWRESULT equ 0
      FEM_NAVIGATION equ 1

      externdef __MIDL_itf_shobjidl_core_0000_0013_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0013_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IObjectWithFolderEnumMode_INTERFACE_DEFINED__
        __IObjectWithFolderEnumMode_INTERFACE_DEFINED__ equ <>
        externdef IID_IObjectWithFolderEnumMode:IID
        ;[...]
        COM_INTERFACE_BEG IObjectWithFolderEnumMode, IUnknown, <6a9d9026-0e6e-464c-b000-42ecc07de673>
          COM_MTD_STD SetMode, FOLDER_ENUM_MODE
          COM_MTD_STD GetMode, ptr FOLDER_ENUM_MODE
        COM_INTERFACE_END
      endif
      STR_PARSE_WITH_EXPLICIT_PROGID equ <L("ExplicitProgid")>
      STR_PARSE_WITH_EXPLICIT_ASSOCAPP equ <L("ExplicitAssociationApp")>
      STR_PARSE_EXPLICIT_ASSOCIATION_SUCCESSFUL equ <L("ExplicitAssociationSuccessful")>
      STR_PARSE_AND_CREATE_ITEM equ <L("ParseAndCreateItem")>
      STR_PROPERTYBAG_PARAM equ <L("SHBindCtxPropertyBag")>
      STR_ENUM_ITEMS_FLAGS equ <L("SHCONTF")>
      STR_STORAGEITEM_CREATION_FLAGS equ <L("SHGETSTORAGEITEM")>
      externdef __MIDL_itf_shobjidl_core_0000_0014_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0014_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IParseAndCreateItem_INTERFACE_DEFINED__
        __IParseAndCreateItem_INTERFACE_DEFINED__ equ <>
        externdef IID_IParseAndCreateItem:IID
        ;[...]
        COM_INTERFACE_BEG IParseAndCreateItem, IUnknown, <67efed0e-e827-4408-b493-78f3982b685c>
          COM_MTD_STD SetItem, ptr IShellItem
          COM_MTD_STD GetItem, REFIID, ptr ptr
        COM_INTERFACE_END
      endif
      STR_ITEM_CACHE_CONTEXT equ <L("ItemCacheContext")>
    endif
    externdef __MIDL_itf_shobjidl_core_0000_0015_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0015_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IShellFolder_INTERFACE_DEFINED__
      __IShellFolder_INTERFACE_DEFINED__ equ <>
      externdef IID_IShellFolder:IID
      ;[...]
      COM_INTERFACE_BEG IShellFolder, IUnknown, <000214E6-0000-0000-C000-000000000046>
        COM_MTD_STD ParseDisplayName, HWND, ptr IBindCtx, LPWSTR, ptr ULONG, ptr PIDLIST_RELATIVE, ptr ULONG
        COM_MTD_STD EnumObjects, HWND, SHCONTF, ptr ptr IEnumIDList
        COM_MTD_STD BindToObject, PCUIDLIST_RELATIVE, ptr IBindCtx, REFIID, ptr ptr
        COM_MTD_STD BindToStorage, PCUIDLIST_RELATIVE, ptr IBindCtx, REFIID, ptr ptr
        COM_MTD_STD CompareIDs, LPARAM, PCUIDLIST_RELATIVE, PCUIDLIST_RELATIVE
        COM_MTD_STD CreateViewObject, HWND, REFIID, ptr ptr
        COM_MTD_STD GetAttributesOf, UINT, PCUITEMID_CHILD_ARRAY, ptr SFGAOF
        COM_MTD_STD GetUIObjectOf, HWND, UINT, PCUITEMID_CHILD_ARRAY, REFIID, ptr UINT, ptr ptr
        COM_MTD_STD GetDisplayNameOf, PCUITEMID_CHILD, SHGDNF, ptr STRRET
        COM_MTD_STD SetNameOf, HWND, PCUITEMID_CHILD, LPCWSTR, SHGDNF, ptr PITEMID_CHILD
      COM_INTERFACE_END
      @ProtoOnce IShellFolder_RemoteSetNameOf_Proxy, <WIN_STD_CALL_CONV :ptr IShellFolder, :HWND, :PCUITEMID_CHILD, :LPCWSTR, :SHGDNF, :ptr PITEMID_CHILD>
      @ProtoOnce IShellFolder_RemoteSetNameOf_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
    LPSHELLFOLDER typedef ptr IShellFolder
    EXTRASEARCH struct @Align
      guidSearch GUID <>
      wszFriendlyName WCHAR 80 dup (?)
      wszUrl WCHAR 2084 dup (?)
    EXTRASEARCH ends
    LPEXTRASEARCH typedef ptr EXTRASEARCH
    externdef __MIDL_itf_shobjidl_core_0000_0016_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0016_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IEnumExtraSearch_INTERFACE_DEFINED__
      __IEnumExtraSearch_INTERFACE_DEFINED__ equ <>
      externdef IID_IEnumExtraSearch:IID
      ;[...]
      COM_INTERFACE_BEG IEnumExtraSearch, IUnknown, <0E700BE1-9DB6-11d1-A1CE-00C04FD75D13>
        COM_MTD_STD Next, ULONG, ptr EXTRASEARCH, ptr ULONG
        COM_MTD_STD Skip, ULONG
        COM_MTD_STD Reset
        COM_MTD_STD Clone, ptr ptr IEnumExtraSearch
      COM_INTERFACE_END
    endif
    LPENUMEXTRASEARCH typedef ptr IEnumExtraSearch
    externdef __MIDL_itf_shobjidl_core_0000_0017_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0017_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IShellFolder2_INTERFACE_DEFINED__
      __IShellFolder2_INTERFACE_DEFINED__ equ <>
      externdef IID_IShellFolder2:IID
      ;[...]
      COM_INTERFACE_BEG IShellFolder2, IShellFolder, <93F2F68C-1D1B-11d3-A30E-00C04F79ABD1>
        COM_MTD_STD GetDefaultSearchGUID, ptr GUID
        COM_MTD_STD EnumSearches, ptr ptr IEnumExtraSearch
        COM_MTD_STD GetDefaultColumn, DWORD, ptr ULONG, ptr ULONG
        COM_MTD_STD GetDefaultColumnState, UINT, ptr SHCOLSTATEF
        COM_MTD_STD GetDetailsEx, PCUITEMID_CHILD, ptr SHCOLUMNID, ptr VARIANT
        COM_MTD_STD GetDetailsOf, PCUITEMID_CHILD, UINT, ptr SHELLDETAILS
        COM_MTD_STD MapColumnToSCID, UINT, ptr SHCOLUMNID
      COM_INTERFACE_END
    endif
    FOLDERFLAGS typedef SDWORD
    FWF_NONE equ 0
    FWF_AUTOARRANGE equ 1h
    FWF_ABBREVIATEDNAMES equ 2h
    FWF_SNAPTOGRID equ 4h
    FWF_OWNERDATA equ 8h
    FWF_BESTFITWINDOW equ 10h
    FWF_DESKTOP equ 20h
    FWF_SINGLESEL equ 40h
    FWF_NOSUBFOLDERS equ 80h
    FWF_TRANSPARENT equ 100h
    FWF_NOCLIENTEDGE equ 200h
    FWF_NOSCROLL equ 400h
    FWF_ALIGNLEFT equ 800h
    FWF_NOICONS equ 1000h
    FWF_SHOWSELALWAYS equ 2000h
    FWF_NOVISIBLE equ 4000h
    FWF_SINGLECLICKACTIVATE equ 8000h
    FWF_NOWEBVIEW equ 10000h
    FWF_HIDEFILENAMES equ 20000h
    FWF_CHECKSELECT equ 40000h
    FWF_NOENUMREFRESH equ 80000h
    FWF_NOGROUPING equ 100000h
    FWF_FULLROWSELECT equ 200000h
    FWF_NOFILTERS equ 400000h
    FWF_NOCOLUMNHEADER equ 800000h
    FWF_NOHEADERINALLVIEWS equ 1000000h
    FWF_EXTENDEDTILES equ 2000000h
    FWF_TRICHECKSELECT equ 4000000h
    FWF_AUTOCHECKSELECT equ 8000000h
    FWF_NOBROWSERVIEWSTATE equ 10000000h
    FWF_SUBSETGROUPS equ 20000000h
    FWF_USESEARCHFOLDER equ 40000000h
    FWF_ALLOWRTLREADING equ 80000000h

    DEFINE_ENUM_FLAG_OPERATORS(FOLDERFLAGS)
    FOLDERVIEWMODE typedef SDWORD
    FVM_AUTO equ -1
    FVM_FIRST equ 1
    FVM_ICON equ 1
    FVM_SMALLICON equ 2
    FVM_LIST equ 3
    FVM_DETAILS equ 4
    FVM_THUMBNAIL equ 5
    FVM_TILE equ 6
    FVM_THUMBSTRIP equ 7
    FVM_CONTENT equ 8
    FVM_LAST equ 8

    if (NTDDI_VERSION ge NTDDI_VISTA)
      FOLDERLOGICALVIEWMODE typedef SDWORD
      FLVM_UNSPECIFIED equ -1
      FLVM_FIRST equ 1
      FLVM_DETAILS equ 1
      FLVM_TILES equ 2
      FLVM_ICONS equ 3
      FLVM_LIST equ 4
      FLVM_CONTENT equ 5
      FLVM_LAST equ 5

    endif
    FOLDERSETTINGS struct @Align
      ViewMode UINT ?
      fFlags UINT ?
    FOLDERSETTINGS ends
    LPFOLDERSETTINGS typedef ptr FOLDERSETTINGS
    LPCFOLDERSETTINGS typedef ptr FOLDERSETTINGS
    PFOLDERSETTINGS typedef ptr FOLDERSETTINGS
    _SVSIF typedef SDWORD
    SVSI_DESELECT equ 0
    SVSI_SELECT equ 1h
    SVSI_EDIT equ 3h
    SVSI_DESELECTOTHERS equ 4h
    SVSI_ENSUREVISIBLE equ 8h
    SVSI_FOCUSED equ 10h
    SVSI_TRANSLATEPT equ 20h
    SVSI_SELECTIONMARK equ 40h
    SVSI_POSITIONITEM equ 80h
    SVSI_CHECK equ 100h
    SVSI_CHECK2 equ 200h
    SVSI_KEYBOARDSELECT equ 401h
    SVSI_NOTAKEFOCUS equ 40000000h

    SVSI_NOSTATECHANGE equ (80000000h)
    SVSIF typedef UINT
    _SVGIO typedef SDWORD
    SVGIO_BACKGROUND equ 0
    SVGIO_SELECTION equ 1h
    SVGIO_ALLVIEW equ 2h
    SVGIO_CHECKED equ 3h
    SVGIO_TYPE_MASK equ 0fh
    SVGIO_FLAG_VIEWORDER equ 80000000h

    DEFINE_ENUM_FLAG_OPERATORS(_SVGIO)
    SVGIO typedef SDWORD
    SVUIA_STATUS typedef SDWORD
    SVUIA_DEACTIVATE equ 0
    SVUIA_ACTIVATE_NOFOCUS equ 1
    SVUIA_ACTIVATE_FOCUS equ 2
    SVUIA_INPLACEACTIVATE equ 3

    ifdef _FIX_ENABLEMODELESS_CONFLICT
      EnableModeless equ <EnableModelessSV>
    endif
    ifdef _NEVER_
      LPFNSVADDPROPSHEETPAGE typedef LPARAM
    else
      include prsht.inc
      LPFNSVADDPROPSHEETPAGE typedef LPFNADDPROPSHEETPAGE
    endif
    externdef __MIDL_itf_shobjidl_core_0000_0018_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0018_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IShellView_INTERFACE_DEFINED__
      __IShellView_INTERFACE_DEFINED__ equ <>
      LPSHELLVIEW typedef ptr IShellView
      externdef IID_IShellView:IID
      ;[...]
      COM_INTERFACE_BEG IShellView, IOleWindow, <000214E3-0000-0000-C000-000000000046>
        COM_MTD_STD TranslateAccelerator, ptr MSG
        COM_MTD_STD EnableModeless, BOOL
        COM_MTD_STD UIActivate, UINT
        COM_MTD_STD Refresh
        COM_MTD_STD CreateViewWindow, ptr IShellView, LPCFOLDERSETTINGS, ptr IShellBrowser, ptr RECT, ptr HWND
        COM_MTD_STD DestroyViewWindow
        COM_MTD_STD GetCurrentInfo, LPFOLDERSETTINGS
        COM_MTD_STD AddPropertySheetPages, DWORD, LPFNSVADDPROPSHEETPAGE, LPARAM
        COM_MTD_STD SaveViewState
        COM_MTD_STD SelectItem, PCUITEMID_CHILD, SVSIF
        COM_MTD_STD GetItemObject, UINT, REFIID, ptr ptr
      COM_INTERFACE_END
    endif
    ifndef __IShellView2_INTERFACE_DEFINED__
      __IShellView2_INTERFACE_DEFINED__ equ <>
      SHELLVIEWID typedef GUID
      SV2GV_CURRENTVIEW equ (- 1)
      SV2GV_DEFAULTVIEW equ (- 2)
      @PackPush 8
      SV2CVW2_PARAMS struct @Align
        cbSize DWORD ?
        psvPrev POINTER ?
        pfs LPCFOLDERSETTINGS ?
        psbOwner POINTER ?
        prcView POINTER ?
        pvid POINTER ?
        hwndView HWND ?
      SV2CVW2_PARAMS ends
      _SV2CVW2_PARAMS typedef SV2CVW2_PARAMS
      LPSV2CVW2_PARAMS typedef ptr SV2CVW2_PARAMS
      @PackPop
      externdef IID_IShellView2:IID
      ;[...]
      COM_INTERFACE_BEG IShellView2, IShellView, <88E39E80-3578-11CF-AE69-08002B2E1262>
        COM_MTD_STD GetView, ptr SHELLVIEWID, ULONG
        COM_MTD_STD CreateViewWindow2, LPSV2CVW2_PARAMS
        COM_MTD_STD HandleRename, PCUITEMID_CHILD
        COM_MTD_STD SelectAndPositionItem, PCUITEMID_CHILD, UINT, ptr POINT
      COM_INTERFACE_END
    endif
    ifdef _FIX_ENABLEMODELESS_CONFLICT
    endif
    externdef __MIDL_itf_shobjidl_core_0000_0020_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0020_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IFolderView_INTERFACE_DEFINED__
      __IFolderView_INTERFACE_DEFINED__ equ <>
      externdef IID_IFolderView:IID
      ;[...]
      COM_INTERFACE_BEG IFolderView, IUnknown, <cde725b0-ccc9-4519-917e-325d72fab4ce>
        COM_MTD_STD GetCurrentViewMode, ptr UINT
        COM_MTD_STD SetCurrentViewMode, UINT
        COM_MTD_STD GetFolder, REFIID, ptr ptr
        COM_MTD_STD Item, SDWORD, ptr PITEMID_CHILD
        COM_MTD_STD ItemCount, UINT, ptr SDWORD
        COM_MTD_STD Items, UINT, REFIID, ptr ptr
        COM_MTD_STD GetSelectionMarkedItem, ptr SDWORD
        COM_MTD_STD GetFocusedItem, ptr SDWORD
        COM_MTD_STD GetItemPosition, PCUITEMID_CHILD, ptr POINT
        COM_MTD_STD GetSpacing, ptr POINT
        COM_MTD_STD GetDefaultSpacing, ptr POINT
        COM_MTD_STD GetAutoArrange
        COM_MTD_STD SelectItem, SDWORD, DWORD
        COM_MTD_STD SelectAndPositionItems, UINT, PCUITEMID_CHILD_ARRAY, ptr POINT, DWORD
      COM_INTERFACE_END
    endif
    SID_SFolderView equ <IID_IFolderView>
    if (NTDDI_VERSION ge NTDDI_VISTA) or (_WIN32_IE ge _WIN32_IE_IE70)
      ifndef NO_SHOBJIDL_SORTDIRECTION
        tagSORTDIRECTION typedef SDWORD
        SORT_DESCENDING equ -1
        SORT_ASCENDING equ 1

      endif
      SORTDIRECTION typedef SDWORD
      SORTCOLUMN struct @Align
        propkey PROPERTYKEY <>
        direction SORTDIRECTION ?
      SORTCOLUMN ends
      FVTEXTTYPE typedef SDWORD
      FVST_EMPTYTEXT equ 0

      DEPRECATED_HRESULT typedef HRESULT
      ;[...]
      externdef __MIDL_itf_shobjidl_core_0000_0021_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0021_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IFolderView2_INTERFACE_DEFINED__
        __IFolderView2_INTERFACE_DEFINED__ equ <>
        externdef IID_IFolderView2:IID
        ;[...]
        COM_INTERFACE_BEG IFolderView2, IFolderView, <1af3a467-214f-4298-908e-06b03e0b39f9>
          COM_MTD_STD SetGroupBy, REFPROPERTYKEY, BOOL
          COM_MTD_STD GetGroupBy, ptr PROPERTYKEY, ptr BOOL
          COM_MTD_STD SetViewProperty, PCUITEMID_CHILD, REFPROPERTYKEY, REFPROPVARIANT
          COM_MTD_STD GetViewProperty, PCUITEMID_CHILD, REFPROPERTYKEY, ptr PROPVARIANT
          COM_MTD_STD SetTileViewProperties, PCUITEMID_CHILD, LPCWSTR
          COM_MTD_STD SetExtendedTileViewProperties, PCUITEMID_CHILD, LPCWSTR
          COM_MTD_STD SetText, FVTEXTTYPE, LPCWSTR
          COM_MTD_STD SetCurrentFolderFlags, DWORD, DWORD
          COM_MTD_STD GetCurrentFolderFlags, ptr DWORD
          COM_MTD_STD GetSortColumnCount, ptr SDWORD
          COM_MTD_STD SetSortColumns, ptr SORTCOLUMN, SDWORD
          COM_MTD_STD GetSortColumns, ptr SORTCOLUMN, SDWORD
          COM_MTD_STD GetItem, SDWORD, REFIID, ptr ptr
          COM_MTD_STD GetVisibleItem, SDWORD, BOOL, ptr SDWORD
          COM_MTD_STD GetSelectedItem, SDWORD, ptr SDWORD
          COM_MTD_STD GetSelection, BOOL, ptr ptr IShellItemArray
          COM_MTD_STD GetSelectionState, PCUITEMID_CHILD, ptr DWORD
          COM_MTD_STD InvokeVerbOnSelection, LPCSTR
          COM_MTD_STD SetViewModeAndIconSize, FOLDERVIEWMODE, SDWORD
          COM_MTD_STD GetViewModeAndIconSize, ptr FOLDERVIEWMODE, ptr SDWORD
          COM_MTD_STD SetGroupSubsetCount, UINT
          COM_MTD_STD GetGroupSubsetCount, ptr UINT
          COM_MTD_STD SetRedraw, BOOL
          COM_MTD_STD IsMoveInSameFolder
          COM_MTD_STD DoRename
        COM_INTERFACE_END
        @ProtoOnce IFolderView2_RemoteGetGroupBy_Proxy, <WIN_STD_CALL_CONV :ptr IFolderView2, :ptr PROPERTYKEY, :ptr BOOL>
        @ProtoOnce IFolderView2_RemoteGetGroupBy_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      endif
      if (NTDDI_VERSION ge NTDDI_VISTA)
        externdef __MIDL_itf_shobjidl_core_0000_0022_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_shobjidl_core_0000_0022_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IFolderViewSettings_INTERFACE_DEFINED__
          __IFolderViewSettings_INTERFACE_DEFINED__ equ <>
          externdef IID_IFolderViewSettings:IID
          ;[...]
          COM_INTERFACE_BEG IFolderViewSettings, IUnknown, <ae8c987d-8797-4ed3-be72-2a47dd938db0>
            COM_MTD_STD GetColumnPropertyList, REFIID, ptr ptr
            COM_MTD_STD GetGroupByProperty, ptr PROPERTYKEY, ptr BOOL
            COM_MTD_STD GetViewMode, ptr FOLDERLOGICALVIEWMODE
            COM_MTD_STD GetIconSize, ptr UINT
            COM_MTD_STD GetFolderFlags, ptr FOLDERFLAGS, ptr FOLDERFLAGS
            COM_MTD_STD GetSortColumns, ptr SORTCOLUMN, UINT, ptr UINT
            COM_MTD_STD GetGroupSubsetCount, ptr UINT
          COM_INTERFACE_END
        endif
        ifndef __IInitializeNetworkFolder_INTERFACE_DEFINED__
          __IInitializeNetworkFolder_INTERFACE_DEFINED__ equ <>
          externdef IID_IInitializeNetworkFolder:IID
          ;[...]
          COM_INTERFACE_BEG IInitializeNetworkFolder, IUnknown, <6e0f9881-42a8-4f2a-97f8-8af4e026d92d>
            COM_MTD_STD Initialize, PCIDLIST_ABSOLUTE, PCIDLIST_ABSOLUTE, UINT, LPCWSTR, LPCWSTR
          COM_INTERFACE_END
        endif
        ifndef __INetworkFolderInternal_INTERFACE_DEFINED__
          __INetworkFolderInternal_INTERFACE_DEFINED__ equ <>
          externdef IID_INetworkFolderInternal:IID
          ;[...]
          COM_INTERFACE_BEG INetworkFolderInternal, IUnknown, <CEB38218-C971-47BB-A703-F0BC99CCDB81>
            COM_MTD_STD GetResourceDisplayType, ptr UINT
            COM_MTD_STD GetIDList, ptr PIDLIST_ABSOLUTE
            COM_MTD_STD GetProvider, UINT, PCUITEMID_CHILD_ARRAY, UINT, LPWSTR
          COM_INTERFACE_END
        endif
      endif
    endif
    if (_WIN32_IE ge _WIN32_IE_IE70)
      externdef __MIDL_itf_shobjidl_core_0000_0025_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0025_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IPreviewHandlerVisuals_INTERFACE_DEFINED__
        __IPreviewHandlerVisuals_INTERFACE_DEFINED__ equ <>
        externdef IID_IPreviewHandlerVisuals:IID
        ;[...]
        COM_INTERFACE_BEG IPreviewHandlerVisuals, IUnknown, <196bf9a5-b346-4ef0-aa1e-5dcdb76768b1>
          COM_MTD_STD SetBackgroundColor, COLORREF
          COM_MTD_STD SetFont, ptr LOGFONTW
          COM_MTD_STD SetTextColor, COLORREF
        COM_INTERFACE_END
      endif
    endif
    CDBOSC_SETFOCUS equ 00000000h
    CDBOSC_KILLFOCUS equ 00000001h
    CDBOSC_SELCHANGE equ 00000002h
    CDBOSC_RENAME equ 00000003h
    CDBOSC_STATECHANGE equ 00000004h
    externdef __MIDL_itf_shobjidl_core_0000_0026_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0026_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ICommDlgBrowser_INTERFACE_DEFINED__
      __ICommDlgBrowser_INTERFACE_DEFINED__ equ <>
      externdef IID_ICommDlgBrowser:IID
      ;[...]
      COM_INTERFACE_BEG ICommDlgBrowser, IUnknown, <000214F1-0000-0000-C000-000000000046>
        COM_MTD_STD OnDefaultCommand, ptr IShellView
        COM_MTD_STD OnStateChange, ptr IShellView, ULONG
        COM_MTD_STD IncludeObject, ptr IShellView, PCUITEMID_CHILD
      COM_INTERFACE_END
    endif
    LPCOMMDLGBROWSER typedef ptr ICommDlgBrowser
    SID_SExplorerBrowserFrame equ <IID_ICommDlgBrowser>
    if (NTDDI_VERSION ge NTDDI_WIN2K)
      CDB2N_CONTEXTMENU_DONE equ 00000001h
      CDB2N_CONTEXTMENU_START equ 00000002h
      CDB2GVF_SHOWALLFILES equ 00000001h
      if (NTDDI_VERSION ge NTDDI_VISTA)
        CDB2GVF_ISFILESAVE equ 00000002h
        CDB2GVF_ALLOWPREVIEWPANE equ 00000004h
        CDB2GVF_NOSELECTVERB equ 00000008h
        CDB2GVF_NOINCLUDEITEM equ 00000010h
        CDB2GVF_ISFOLDERPICKER equ 00000020h
        CDB2GVF_ADDSHIELD equ 00000040h
      endif
      externdef __MIDL_itf_shobjidl_core_0000_0027_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0027_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __ICommDlgBrowser2_INTERFACE_DEFINED__
        __ICommDlgBrowser2_INTERFACE_DEFINED__ equ <>
        externdef IID_ICommDlgBrowser2:IID
        ;[...]
        COM_INTERFACE_BEG ICommDlgBrowser2, ICommDlgBrowser, <10339516-2894-11d2-9039-00C04F8EEB3E>
          COM_MTD_STD Notify, ptr IShellView, DWORD
          COM_MTD_STD GetDefaultMenuText, ptr IShellView, LPWSTR, SDWORD
          COM_MTD_STD GetViewFlags, ptr DWORD
        COM_INTERFACE_END
      endif
      LPCOMMDLGBROWSER2 typedef ptr ICommDlgBrowser2
    endif
    if (_WIN32_IE ge _WIN32_IE_IE70)
      CM_MASK typedef SDWORD
      CM_MASK_WIDTH equ 1h
      CM_MASK_DEFAULTWIDTH equ 2h
      CM_MASK_IDEALWIDTH equ 4h
      CM_MASK_NAME equ 8h
      CM_MASK_STATE equ 10h

      DEFINE_ENUM_FLAG_OPERATORS(CM_MASK)
      CM_STATE typedef SDWORD
      CM_STATE_NONE equ 0
      CM_STATE_VISIBLE equ 1h
      CM_STATE_FIXEDWIDTH equ 2h
      CM_STATE_NOSORTBYFOLDERNESS equ 4h
      CM_STATE_ALWAYSVISIBLE equ 8h

      DEFINE_ENUM_FLAG_OPERATORS(CM_STATE)
      CM_ENUM_FLAGS typedef SDWORD
      CM_ENUM_ALL equ 1h
      CM_ENUM_VISIBLE equ 2h

      DEFINE_ENUM_FLAG_OPERATORS(CM_ENUM_FLAGS)
      CM_SET_WIDTH_VALUE typedef SDWORD
      CM_WIDTH_USEDEFAULT equ -1
      CM_WIDTH_AUTOSIZE equ -2

      CM_COLUMNINFO struct @Align
        cbSize DWORD ?
        dwMask DWORD ?
        dwState DWORD ?
        uWidth UINT ?
        uDefaultWidth UINT ?
        uIdealWidth UINT ?
        wszName WCHAR 80 dup (?)
      CM_COLUMNINFO ends
      externdef __MIDL_itf_shobjidl_core_0000_0028_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0028_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IColumnManager_INTERFACE_DEFINED__
        __IColumnManager_INTERFACE_DEFINED__ equ <>
        externdef IID_IColumnManager:IID
        ;[...]
        COM_INTERFACE_BEG IColumnManager, IUnknown, <d8ec27bb-3f3b-4042-b10a-4acfd924d453>
          COM_MTD_STD SetColumnInfo, REFPROPERTYKEY, ptr CM_COLUMNINFO
          COM_MTD_STD GetColumnInfo, REFPROPERTYKEY, ptr CM_COLUMNINFO
          COM_MTD_STD GetColumnCount, CM_ENUM_FLAGS, ptr UINT
          COM_MTD_STD GetColumns, CM_ENUM_FLAGS, ptr PROPERTYKEY, UINT
          COM_MTD_STD SetColumns, ptr PROPERTYKEY, UINT
        COM_INTERFACE_END
      endif
    endif
    externdef __MIDL_itf_shobjidl_core_0000_0029_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0029_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IFolderFilterSite_INTERFACE_DEFINED__
      __IFolderFilterSite_INTERFACE_DEFINED__ equ <>
      externdef IID_IFolderFilterSite:IID
      ;[...]
      COM_INTERFACE_BEG IFolderFilterSite, IUnknown, <C0A651F5-B48B-11d2-B5ED-006097C686F6>
        COM_MTD_STD SetFilter, ptr IUnknown
      COM_INTERFACE_END
    endif
    ifndef __IFolderFilter_INTERFACE_DEFINED__
      __IFolderFilter_INTERFACE_DEFINED__ equ <>
      externdef IID_IFolderFilter:IID
      ;[...]
      COM_INTERFACE_BEG IFolderFilter, IUnknown, <9CC22886-DC8E-11d2-B1D0-00C04F8EEB3E>
        COM_MTD_STD ShouldShow, ptr IShellFolder, PCIDLIST_ABSOLUTE, PCUITEMID_CHILD
        COM_MTD_STD GetEnumFlags, ptr IShellFolder, PCIDLIST_ABSOLUTE, ptr HWND, ptr DWORD
      COM_INTERFACE_END
    endif
    ifndef __IInputObjectSite_INTERFACE_DEFINED__
      __IInputObjectSite_INTERFACE_DEFINED__ equ <>
      externdef IID_IInputObjectSite:IID
      ;[...]
      COM_INTERFACE_BEG IInputObjectSite, IUnknown, <F1DB8392-7331-11D0-8C99-00A0C92DBFE8>
        COM_MTD_STD OnFocusChangeIS, ptr IUnknown, BOOL
      COM_INTERFACE_END
    endif
    ifndef __IInputObject_INTERFACE_DEFINED__
      __IInputObject_INTERFACE_DEFINED__ equ <>
      externdef IID_IInputObject:IID
      ;[...]
      COM_INTERFACE_BEG IInputObject, IUnknown, <68284fAA-6A48-11D0-8c78-00C04fd918b4>
        COM_MTD_STD UIActivateIO, BOOL, ptr MSG
        COM_MTD_STD HasFocusIO
        COM_MTD_STD TranslateAcceleratorIO, ptr MSG
      COM_INTERFACE_END
    endif
    ifndef __IInputObject2_INTERFACE_DEFINED__
      __IInputObject2_INTERFACE_DEFINED__ equ <>
      externdef IID_IInputObject2:IID
      ;[...]
      COM_INTERFACE_BEG IInputObject2, IInputObject, <6915C085-510B-44cd-94AF-28DFA56CF92B>
        COM_MTD_STD TranslateAcceleratorGlobal, ptr MSG
      COM_INTERFACE_END
    endif
    ifndef __IShellIcon_INTERFACE_DEFINED__
      __IShellIcon_INTERFACE_DEFINED__ equ <>
      externdef IID_IShellIcon:IID
      ;[...]
      COM_INTERFACE_BEG IShellIcon, IUnknown, <000214E5-0000-0000-C000-000000000046>
        COM_MTD_STD GetIconOf, PCUITEMID_CHILD, UINT, ptr SDWORD
      COM_INTERFACE_END
    endif
    SBSP_DEFBROWSER equ 0000h
    SBSP_SAMEBROWSER equ 0001h
    SBSP_NEWBROWSER equ 0002h
    SBSP_DEFMODE equ 0000h
    SBSP_OPENMODE equ 0010h
    SBSP_EXPLOREMODE equ 0020h
    SBSP_HELPMODE equ 0040h
    SBSP_NOTRANSFERHIST equ 0080h
    SBSP_ABSOLUTE equ 0000h
    SBSP_RELATIVE equ 1000h
    SBSP_PARENT equ 2000h
    SBSP_NAVIGATEBACK equ 4000h
    SBSP_NAVIGATEFORWARD equ 8000h
    SBSP_ALLOW_AUTONAVIGATE equ 00010000h
    if (NTDDI_VERSION ge NTDDI_VISTA)
      SBSP_KEEPSAMETEMPLATE equ 00020000h
      SBSP_KEEPWORDWHEELTEXT equ 00040000h
      SBSP_ACTIVATE_NOFOCUS equ 00080000h
      SBSP_CREATENOHISTORY equ 00100000h
      SBSP_PLAYNOSOUND equ 00200000h
    endif
    if (_WIN32_IE ge _WIN32_IE_IE60SP2)
      SBSP_CALLERUNTRUSTED equ 00800000h
      SBSP_TRUSTFIRSTDOWNLOAD equ 01000000h
      SBSP_UNTRUSTEDFORDOWNLOAD equ 02000000h
    endif
    SBSP_NOAUTOSELECT equ 04000000h
    SBSP_WRITENOHISTORY equ 08000000h
    if (_WIN32_IE ge _WIN32_IE_IE60SP2)
      SBSP_TRUSTEDFORACTIVEX equ 10000000h
    endif
    if (_WIN32_IE ge _WIN32_IE_IE70)
      SBSP_FEEDNAVIGATION equ 20000000h
    endif
    SBSP_REDIRECT equ 40000000h
    SBSP_INITIATEDBYHLINKFRAME equ 80000000h
    FCW_STATUS equ 0001h
    FCW_TOOLBAR equ 0002h
    FCW_TREE equ 0003h
    FCW_INTERNETBAR equ 0006h
    FCW_PROGRESS equ 0008h
    if (_WIN32_IE ge 0700h)
    endif
    FCT_MERGE equ 0001h
    FCT_CONFIGABLE equ 0002h
    FCT_ADDTOEND equ 0004h
    ifdef _NEVER_
      LPTBBUTTONSB typedef LPARAM
    else
      include commctrl.inc
      LPTBBUTTONSB typedef LPTBBUTTON
    endif
    externdef __MIDL_itf_shobjidl_core_0000_0035_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0035_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IShellBrowser_INTERFACE_DEFINED__
      __IShellBrowser_INTERFACE_DEFINED__ equ <>
      externdef IID_IShellBrowser:IID
      ;[...]
      COM_INTERFACE_BEG IShellBrowser, IOleWindow, <000214E2-0000-0000-C000-000000000046>
        COM_MTD_STD InsertMenusSB, HMENU, LPOLEMENUGROUPWIDTHS
        COM_MTD_STD SetMenuSB, HMENU, HOLEMENU, HWND
        COM_MTD_STD RemoveMenusSB, HMENU
        COM_MTD_STD SetStatusTextSB, LPCWSTR
        COM_MTD_STD EnableModelessSB, BOOL
        COM_MTD_STD TranslateAcceleratorSB, ptr MSG, WORD
        COM_MTD_STD BrowseObject, PCUIDLIST_RELATIVE, UINT
        COM_MTD_STD GetViewStateStream, DWORD, ptr ptr IStream
        COM_MTD_STD GetControlWindow, UINT, ptr HWND
        COM_MTD_STD SendControlMsg, UINT, UINT, WPARAM, LPARAM, ptr LRESULT
        COM_MTD_STD QueryActiveShellView, ptr ptr IShellView
        COM_MTD_STD OnViewWindowActive, ptr IShellView
        COM_MTD_STD SetToolbarItems, LPTBBUTTONSB, UINT, UINT
      COM_INTERFACE_END
    endif
    LPSHELLBROWSER typedef ptr IShellBrowser
    externdef __MIDL_itf_shobjidl_core_0000_0036_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0036_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IProfferService_INTERFACE_DEFINED__
      __IProfferService_INTERFACE_DEFINED__ equ <>
      externdef IID_IProfferService:IID
      ;[...]
      COM_INTERFACE_BEG IProfferService, IUnknown, <cb728b20-f786-11ce-92ad-00aa00a74cd0>
        COM_MTD_STD ProfferService, REFGUID, ptr IServiceProvider, ptr DWORD
        COM_MTD_STD RevokeService, DWORD
      COM_INTERFACE_END
    endif
    SID_SProfferService equ <IID_IProfferService>
    externdef __MIDL_itf_shobjidl_core_0000_0037_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0037_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IGetServiceIds_INTERFACE_DEFINED__
      __IGetServiceIds_INTERFACE_DEFINED__ equ <>
      externdef IID_IGetServiceIds:IID
      ;[...]
      COM_INTERFACE_BEG IGetServiceIds, IUnknown, <4A073526-6103-4E21-B7BC-F519D1524E5D>
        COM_MTD_STD GetServiceIds, ptr ULONG, ptr ptr GUID
      COM_INTERFACE_END
    endif
    STR_DONT_RESOLVE_LINK equ <L("Don't Resolve Link")>
    STR_GET_ASYNC_HANDLER equ <L("GetAsyncHandler")>
    externdef __MIDL_itf_shobjidl_core_0000_0038_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0038_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IShellItem_INTERFACE_DEFINED__
      __IShellItem_INTERFACE_DEFINED__ equ <>
      SIGDN typedef SDWORD
      SIGDN_NORMALDISPLAY equ 0
      SIGDN_PARENTRELATIVEPARSING equ 80018001h
      SIGDN_DESKTOPABSOLUTEPARSING equ 80028000h
      SIGDN_PARENTRELATIVEEDITING equ 80031001h
      SIGDN_DESKTOPABSOLUTEEDITING equ 8004c000h
      SIGDN_FILESYSPATH equ 80058000h
      SIGDN_URL equ 80068000h
      SIGDN_PARENTRELATIVEFORADDRESSBAR equ 8007c001h
      SIGDN_PARENTRELATIVE equ 80080001h
      SIGDN_PARENTRELATIVEFORUI equ 80094001h
      _SIGDN typedef SIGDN

      _SICHINTF typedef SDWORD
      SICHINT_DISPLAY equ 0
      SICHINT_ALLFIELDS equ 80000000h
      SICHINT_CANONICAL equ 10000000h
      SICHINT_TEST_FILESYSPATH_IF_NOT_EQUAL equ 20000000h

      SICHINTF typedef DWORD
      externdef IID_IShellItem:IID
      ;[...]
      COM_INTERFACE_BEG IShellItem, IUnknown, <43826d1e-e718-42ee-bc55-a1e261c37bfe>
        COM_MTD_STD BindToHandler, ptr IBindCtx, REFGUID, REFIID, ptr ptr
        COM_MTD_STD GetParent, ptr ptr IShellItem
        COM_MTD_STD GetDisplayName, SIGDN, ptr LPWSTR
        COM_MTD_STD GetAttributes, SFGAOF, ptr SFGAOF
        COM_MTD_STD Compare, ptr IShellItem, SICHINTF, ptr SDWORD
      COM_INTERFACE_END
    endif
    @DefProto DllImport, SHSimpleIDListFromPath, WIN_STD_CALL_CONV,, <:PCWSTR>, 4
    if (_WIN32_IE ge _WIN32_IE_IE70)
      @DefProto DllImport, SHCreateItemFromIDList, WIN_STD_CALL_CONV,, <:PCIDLIST_ABSOLUTE, :REFIID, :ptr ptr>, 12
      @DefProto DllImport, SHCreateItemFromParsingName, WIN_STD_CALL_CONV,, <:PCWSTR, :ptr IBindCtx, :REFIID, :ptr ptr>, 16
      @DefProto DllImport, SHCreateItemWithParent, WIN_STD_CALL_CONV,, <:PCIDLIST_ABSOLUTE, :ptr IShellFolder, :PCUITEMID_CHILD, :REFIID, :ptr ptr>, 20
      @DefProto DllImport, SHCreateItemFromRelativeName, WIN_STD_CALL_CONV,, <:ptr IShellItem, :PCWSTR, :ptr IBindCtx, :REFIID, :ptr ptr>, 20
    endif
    if (NTDDI_VERSION ge NTDDI_VISTA)
      @DefProto DllImport, SHCreateItemInKnownFolder, WIN_STD_CALL_CONV,, <:REFKNOWNFOLDERID, :DWORD, :PCWSTR, :REFIID, :ptr ptr>, 20
      @DefProto DllImport, SHGetIDListFromObject, WIN_STD_CALL_CONV,, <:ptr IUnknown, :ptr PIDLIST_ABSOLUTE>, 8
      @DefProto DllImport, SHGetItemFromObject, WIN_STD_CALL_CONV,, <:ptr IUnknown, :REFIID, :ptr ptr>, 12
      @DefProto DllImport, SHGetPropertyStoreFromIDList, WIN_STD_CALL_CONV,, <:PCIDLIST_ABSOLUTE, :GETPROPERTYSTOREFLAGS, :REFIID, :ptr ptr>, 16
      @DefProto DllImport, SHGetPropertyStoreFromParsingName, WIN_STD_CALL_CONV,, <:PCWSTR, :ptr IBindCtx, :GETPROPERTYSTOREFLAGS, :REFIID, :ptr ptr>, 20
      @DefProto DllImport, SHGetNameFromIDList, WIN_STD_CALL_CONV,, <:PCIDLIST_ABSOLUTE, :SIGDN, :ptr PWSTR>, 12
    endif
    if (NTDDI_VERSION ge NTDDI_WIN7)
      DATAOBJ_GET_ITEM_FLAGS typedef SDWORD
      DOGIF_DEFAULT equ 0
      DOGIF_TRAVERSE_LINK equ 1h
      DOGIF_NO_HDROP equ 2h
      DOGIF_NO_URL equ 4h
      DOGIF_ONLY_IF_ONE equ 8h

      DEFINE_ENUM_FLAG_OPERATORS(DATAOBJ_GET_ITEM_FLAGS)
      @DefProto DllImport, SHGetItemFromDataObject, WIN_STD_CALL_CONV,, <:ptr IDataObject, :DATAOBJ_GET_ITEM_FLAGS, :REFIID, :ptr ptr>, 16
    endif
    STR_GPS_HANDLERPROPERTIESONLY equ <L("GPS_HANDLERPROPERTIESONLY")>
    STR_GPS_FASTPROPERTIESONLY equ <L("GPS_FASTPROPERTIESONLY")>
    STR_GPS_OPENSLOWITEM equ <L("GPS_OPENSLOWITEM")>
    STR_GPS_DELAYCREATION equ <L("GPS_DELAYCREATION")>
    STR_GPS_BESTEFFORT equ <L("GPS_BESTEFFORT")>
    STR_GPS_NO_OPLOCK equ <L("GPS_NO_OPLOCK")>
    externdef __MIDL_itf_shobjidl_core_0000_0039_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0039_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IShellItem2_INTERFACE_DEFINED__
      __IShellItem2_INTERFACE_DEFINED__ equ <>
      externdef IID_IShellItem2:IID
      ;[...]
      COM_INTERFACE_BEG IShellItem2, IShellItem, <7e9fb0d3-919f-4307-ab2e-9b1860310c93>
        COM_MTD_STD GetPropertyStore, GETPROPERTYSTOREFLAGS, REFIID, ptr ptr
        COM_MTD_STD GetPropertyStoreWithCreateObject, GETPROPERTYSTOREFLAGS, ptr IUnknown, REFIID, ptr ptr
        COM_MTD_STD GetPropertyStoreForKeys, ptr PROPERTYKEY, UINT, GETPROPERTYSTOREFLAGS, REFIID, ptr ptr
        COM_MTD_STD GetPropertyDescriptionList, REFPROPERTYKEY, REFIID, ptr ptr
        COM_MTD_STD Update, ptr IBindCtx
        COM_MTD_STD GetProperty, REFPROPERTYKEY, ptr PROPVARIANT
        COM_MTD_STD GetCLSID, REFPROPERTYKEY, ptr CLSID
        COM_MTD_STD GetFileTime, REFPROPERTYKEY, ptr FILETIME
        COM_MTD_STD GetInt32, REFPROPERTYKEY, ptr SDWORD
        COM_MTD_STD GetString, REFPROPERTYKEY, ptr LPWSTR
        COM_MTD_STD GetUInt32, REFPROPERTYKEY, ptr ULONG
        COM_MTD_STD GetUInt64, REFPROPERTYKEY, ptr ULONGLONG
        COM_MTD_STD GetBool, REFPROPERTYKEY, ptr BOOL
      COM_INTERFACE_END
    endif
    _SIIGBF typedef SDWORD
    SIIGBF_RESIZETOFIT equ 0
    SIIGBF_BIGGERSIZEOK equ 1h
    SIIGBF_MEMORYONLY equ 2h
    SIIGBF_ICONONLY equ 4h
    SIIGBF_THUMBNAILONLY equ 8h
    SIIGBF_INCACHEONLY equ 10h
    SIIGBF_CROPTOSQUARE equ 20h
    SIIGBF_WIDETHUMBNAILS equ 40h
    SIIGBF_ICONBACKGROUND equ 80h
    SIIGBF_SCALEUP equ 100h

    SIIGBF typedef SDWORD
    externdef __MIDL_itf_shobjidl_core_0000_0040_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0040_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IShellItemImageFactory_INTERFACE_DEFINED__
      __IShellItemImageFactory_INTERFACE_DEFINED__ equ <>
      externdef IID_IShellItemImageFactory:IID
      ;[...]
      COM_INTERFACE_BEG IShellItemImageFactory, IUnknown, <bcc18b79-ba16-442f-80c4-8a59c30c463b>
        COM_MTD_STD GetImage, SIZE_, SIIGBF, ptr HBITMAP
      COM_INTERFACE_END
    endif
    if (NTDDI_VERSION ge NTDDI_WINXP)
      externdef __MIDL_itf_shobjidl_core_0000_0041_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0041_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IEnumShellItems_INTERFACE_DEFINED__
        __IEnumShellItems_INTERFACE_DEFINED__ equ <>
        externdef IID_IEnumShellItems:IID
        ;[...]
        COM_INTERFACE_BEG IEnumShellItems, IUnknown, <70629033-e363-4a28-a567-0db78006e6d7>
          COM_MTD_STD Next, ULONG, ptr ptr IShellItem, ptr ULONG
          COM_MTD_STD Skip, ULONG
          COM_MTD_STD Reset
          COM_MTD_STD Clone, ptr ptr IEnumShellItems
        COM_INTERFACE_END
        @ProtoOnce IEnumShellItems_RemoteNext_Proxy, <WIN_STD_CALL_CONV :ptr IEnumShellItems, :ULONG, :ptr ptr IShellItem, :ptr ULONG>
        @ProtoOnce IEnumShellItems_RemoteNext_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      endif
      STGTRANSCONFIRMATION typedef GUID
      LPSTGTRANSCONFIRMATION typedef ptr GUID
      STGOP typedef SDWORD
      STGOP_MOVE equ 1
      STGOP_COPY equ 2
      STGOP_SYNC equ 3
      STGOP_REMOVE equ 5
      STGOP_RENAME equ 6
      STGOP_APPLYPROPERTIES equ 8
      STGOP_NEW equ 10

    endif
    _TRANSFER_SOURCE_FLAGS typedef SDWORD
    TSF_NORMAL equ 0
    TSF_FAIL_EXIST equ 0
    TSF_RENAME_EXIST equ 1h
    TSF_OVERWRITE_EXIST equ 2h
    TSF_ALLOW_DECRYPTION equ 4h
    TSF_NO_SECURITY equ 8h
    TSF_COPY_CREATION_TIME equ 10h
    TSF_COPY_WRITE_TIME equ 20h
    TSF_USE_FULL_ACCESS equ 40h
    TSF_DELETE_RECYCLE_IF_POSSIBLE equ 80h
    TSF_COPY_HARD_LINK equ 100h
    TSF_COPY_LOCALIZED_NAME equ 200h
    TSF_MOVE_AS_COPY_DELETE equ 400h
    TSF_SUSPEND_SHELLEVENTS equ 800h

    TRANSFER_SOURCE_FLAGS typedef DWORD
    if (_WIN32_IE ge _WIN32_IE_IE70)
      externdef __MIDL_itf_shobjidl_core_0000_0042_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0042_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __ITransferAdviseSink_INTERFACE_DEFINED__
        __ITransferAdviseSink_INTERFACE_DEFINED__ equ <>
        _TRANSFER_ADVISE_STATE typedef SDWORD
        TS_NONE equ 0
        TS_PERFORMING equ 1h
        TS_PREPARING equ 2h
        TS_INDETERMINATE equ 4h

        TRANSFER_ADVISE_STATE typedef DWORD
        externdef IID_ITransferAdviseSink:IID
        ;[...]
        COM_INTERFACE_BEG ITransferAdviseSink, IUnknown, <d594d0d8-8da7-457b-b3b4-ce5dbaac0b88>
          COM_MTD_STD UpdateProgress, ULONGLONG, ULONGLONG, SDWORD, SDWORD, SDWORD, SDWORD
          COM_MTD_STD UpdateTransferState, TRANSFER_ADVISE_STATE
          COM_MTD_STD ConfirmOverwrite, ptr IShellItem, ptr IShellItem, LPCWSTR
          COM_MTD_STD ConfirmEncryptionLoss, ptr IShellItem
          COM_MTD_STD FileFailure, ptr IShellItem, LPCWSTR, HRESULT, LPWSTR, ULONG
          COM_MTD_STD SubStreamFailure, ptr IShellItem, LPCWSTR, HRESULT
          COM_MTD_STD PropertyFailure, ptr IShellItem, ptr PROPERTYKEY, HRESULT
        COM_INTERFACE_END
      endif
    endif
    if (NTDDI_VERSION ge NTDDI_VISTA)
      externdef __MIDL_itf_shobjidl_core_0000_0043_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0043_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __ITransferSource_INTERFACE_DEFINED__
        __ITransferSource_INTERFACE_DEFINED__ equ <>
        externdef IID_ITransferSource:IID
        ;[...]
        COM_INTERFACE_BEG ITransferSource, IUnknown, <00adb003-bde9-45c6-8e29-d09f9353e108>
          COM_MTD_STD Advise, ptr ITransferAdviseSink, ptr DWORD
          COM_MTD_STD Unadvise, DWORD
          COM_MTD_STD SetProperties, ptr IPropertyChangeArray
          COM_MTD_STD OpenItem, ptr IShellItem, TRANSFER_SOURCE_FLAGS, REFIID, ptr ptr
          COM_MTD_STD MoveItem, ptr IShellItem, ptr IShellItem, LPCWSTR, TRANSFER_SOURCE_FLAGS, ptr ptr IShellItem
          COM_MTD_STD RecycleItem, ptr IShellItem, ptr IShellItem, TRANSFER_SOURCE_FLAGS, ptr ptr IShellItem
          COM_MTD_STD RemoveItem, ptr IShellItem, TRANSFER_SOURCE_FLAGS
          COM_MTD_STD RenameItem, ptr IShellItem, LPCWSTR, TRANSFER_SOURCE_FLAGS, ptr ptr IShellItem
          COM_MTD_STD LinkItem, ptr IShellItem, ptr IShellItem, LPCWSTR, TRANSFER_SOURCE_FLAGS, ptr ptr IShellItem
          COM_MTD_STD ApplyPropertiesToItem, ptr IShellItem, ptr ptr IShellItem
          COM_MTD_STD GetDefaultDestinationName, ptr IShellItem, ptr IShellItem, ptr LPWSTR
          COM_MTD_STD EnterFolder, ptr IShellItem
          COM_MTD_STD LeaveFolder, ptr IShellItem
        COM_INTERFACE_END
      endif
    endif
    SHELL_ITEM_RESOURCE struct @Align
      guidType GUID <>
      szName WCHAR 260 dup (?)
    SHELL_ITEM_RESOURCE ends
    externdef __MIDL_itf_shobjidl_core_0000_0044_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0044_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IEnumResources_INTERFACE_DEFINED__
      __IEnumResources_INTERFACE_DEFINED__ equ <>
      externdef IID_IEnumResources:IID
      ;[...]
      COM_INTERFACE_BEG IEnumResources, IUnknown, <2dd81fe3-a83c-4da9-a330-47249d345ba1>
        COM_MTD_STD Next, ULONG, ptr SHELL_ITEM_RESOURCE, ptr ULONG
        COM_MTD_STD Skip, ULONG
        COM_MTD_STD Reset
        COM_MTD_STD Clone, ptr ptr IEnumResources
      COM_INTERFACE_END
    endif
    ifndef __IShellItemResources_INTERFACE_DEFINED__
      __IShellItemResources_INTERFACE_DEFINED__ equ <>
      externdef IID_IShellItemResources:IID
      ;[...]
      COM_INTERFACE_BEG IShellItemResources, IUnknown, <ff5693be-2ce0-4d48-b5c5-40817d1acdb9>
        COM_MTD_STD GetAttributes, ptr DWORD
        COM_MTD_STD GetSize, ptr ULONGLONG
        COM_MTD_STD GetTimes, ptr FILETIME, ptr FILETIME, ptr FILETIME
        COM_MTD_STD SetTimes, ptr FILETIME, ptr FILETIME, ptr FILETIME
        COM_MTD_STD GetResourceDescription, ptr SHELL_ITEM_RESOURCE, ptr LPWSTR
        COM_MTD_STD EnumResources, ptr ptr IEnumResources
        COM_MTD_STD SupportsResource, ptr SHELL_ITEM_RESOURCE
        COM_MTD_STD OpenResource, ptr SHELL_ITEM_RESOURCE, REFIID, ptr ptr
        COM_MTD_STD CreateResource, ptr SHELL_ITEM_RESOURCE, REFIID, ptr ptr
        COM_MTD_STD MarkForDelete
      COM_INTERFACE_END
    endif
    ifndef __ITransferDestination_INTERFACE_DEFINED__
      __ITransferDestination_INTERFACE_DEFINED__ equ <>
      externdef IID_ITransferDestination:IID
      ;[...]
      COM_INTERFACE_BEG ITransferDestination, IUnknown, <48addd32-3ca5-4124-abe3-b5a72531b207>
        COM_MTD_STD Advise, ptr ITransferAdviseSink, ptr DWORD
        COM_MTD_STD Unadvise, DWORD
        COM_MTD_STD CreateItem, LPCWSTR, DWORD, ULONGLONG, TRANSFER_SOURCE_FLAGS, REFIID, ptr ptr, REFIID, ptr ptr
      COM_INTERFACE_END
    endif
    if (_WIN32_IE ge _WIN32_IE_IE70)
      externdef __MIDL_itf_shobjidl_core_0000_0047_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0047_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IFileOperationProgressSink_INTERFACE_DEFINED__
        __IFileOperationProgressSink_INTERFACE_DEFINED__ equ <>
        externdef IID_IFileOperationProgressSink:IID
        ;[...]
        COM_INTERFACE_BEG IFileOperationProgressSink, IUnknown, <04b0f1a7-9490-44bc-96e1-4296a31252e2>
          COM_MTD_STD StartOperations
          COM_MTD_STD FinishOperations, HRESULT
          COM_MTD_STD PreRenameItem, DWORD, ptr IShellItem, LPCWSTR
          COM_MTD_STD PostRenameItem, DWORD, ptr IShellItem, LPCWSTR, HRESULT, ptr IShellItem
          COM_MTD_STD PreMoveItem, DWORD, ptr IShellItem, ptr IShellItem, LPCWSTR
          COM_MTD_STD PostMoveItem, DWORD, ptr IShellItem, ptr IShellItem, LPCWSTR, HRESULT, ptr IShellItem
          COM_MTD_STD PreCopyItem, DWORD, ptr IShellItem, ptr IShellItem, LPCWSTR
          COM_MTD_STD PostCopyItem, DWORD, ptr IShellItem, ptr IShellItem, LPCWSTR, HRESULT, ptr IShellItem
          COM_MTD_STD PreDeleteItem, DWORD, ptr IShellItem
          COM_MTD_STD PostDeleteItem, DWORD, ptr IShellItem, HRESULT, ptr IShellItem
          COM_MTD_STD PreNewItem, DWORD, ptr IShellItem, LPCWSTR
          COM_MTD_STD PostNewItem, DWORD, ptr IShellItem, LPCWSTR, LPCWSTR, DWORD, HRESULT, ptr IShellItem
          COM_MTD_STD UpdateProgress, UINT, UINT
          COM_MTD_STD ResetTimer
          COM_MTD_STD PauseTimer
          COM_MTD_STD ResumeTimer
        COM_INTERFACE_END
      endif
    endif
    externdef __MIDL_itf_shobjidl_core_0000_0048_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0048_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IShellItemArray_INTERFACE_DEFINED__
      __IShellItemArray_INTERFACE_DEFINED__ equ <>
      SIATTRIBFLAGS typedef SDWORD
      SIATTRIBFLAGS_AND equ 1h
      SIATTRIBFLAGS_OR equ 2h
      SIATTRIBFLAGS_APPCOMPAT equ 3h
      SIATTRIBFLAGS_MASK equ 3h
      SIATTRIBFLAGS_ALLITEMS equ 4000h

      DEFINE_ENUM_FLAG_OPERATORS(SIATTRIBFLAGS)
      externdef IID_IShellItemArray:IID
      ;[...]
      COM_INTERFACE_BEG IShellItemArray, IUnknown, <b63ea76d-1f85-456f-a19c-48159efa858b>
        COM_MTD_STD BindToHandler, ptr IBindCtx, REFGUID, REFIID, ptr ptr
        COM_MTD_STD GetPropertyStore, GETPROPERTYSTOREFLAGS, REFIID, ptr ptr
        COM_MTD_STD GetPropertyDescriptionList, REFPROPERTYKEY, REFIID, ptr ptr
        COM_MTD_STD GetAttributes, SIATTRIBFLAGS, SFGAOF, ptr SFGAOF
        COM_MTD_STD GetCount, ptr DWORD
        COM_MTD_STD GetItemAt, DWORD, ptr ptr IShellItem
        COM_MTD_STD EnumItems, ptr ptr IEnumShellItems
      COM_INTERFACE_END
    endif
    if (_WIN32_IE ge _WIN32_IE_IE70)
      @DefProto DllImport, SHCreateShellItemArray, WIN_STD_CALL_CONV,, <:PCIDLIST_ABSOLUTE, :ptr IShellFolder, :UINT, :PCUITEMID_CHILD_ARRAY, :ptr ptr IShellItemArray>, 20
      @DefProto DllImport, SHCreateShellItemArrayFromDataObject, WIN_STD_CALL_CONV,, <:ptr IDataObject, :REFIID, :ptr ptr>, 12
      @DefProto DllImport, SHCreateShellItemArrayFromIDLists, WIN_STD_CALL_CONV,, <:UINT, :PCIDLIST_ABSOLUTE_ARRAY, :ptr ptr IShellItemArray>, 12
      @DefProto DllImport, SHCreateShellItemArrayFromShellItem, WIN_STD_CALL_CONV,, <:ptr IShellItem, :REFIID, :ptr ptr>, 12
    endif
    externdef __MIDL_itf_shobjidl_core_0000_0049_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0049_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IInitializeWithItem_INTERFACE_DEFINED__
      __IInitializeWithItem_INTERFACE_DEFINED__ equ <>
      externdef IID_IInitializeWithItem:IID
      ;[...]
      COM_INTERFACE_BEG IInitializeWithItem, IUnknown, <7f73be3f-fb79-493c-a6c7-7ee14e245841>
        COM_MTD_STD Initialize, ptr IShellItem, DWORD
      COM_INTERFACE_END
    endif
    ifndef __IObjectWithSelection_INTERFACE_DEFINED__
      __IObjectWithSelection_INTERFACE_DEFINED__ equ <>
      externdef IID_IObjectWithSelection:IID
      ;[...]
      COM_INTERFACE_BEG IObjectWithSelection, IUnknown, <1c9cd5bb-98e9-4491-a60f-31aacc72b83c>
        COM_MTD_STD SetSelection, ptr IShellItemArray
        COM_MTD_STD GetSelection, REFIID, ptr ptr
      COM_INTERFACE_END
    endif
    ifndef __IObjectWithBackReferences_INTERFACE_DEFINED__
      __IObjectWithBackReferences_INTERFACE_DEFINED__ equ <>
      externdef IID_IObjectWithBackReferences:IID
      ;[...]
      COM_INTERFACE_BEG IObjectWithBackReferences, IUnknown, <321a6a6a-d61f-4bf3-97ae-14be2986bb36>
        COM_MTD_STD RemoveBackReferences
      COM_INTERFACE_END
    endif
    _PROPERTYUI_NAME_FLAGS typedef SDWORD
    PUIFNF_DEFAULT equ 0
    PUIFNF_MNEMONIC equ 1h

    PROPERTYUI_NAME_FLAGS typedef DWORD
    _PROPERTYUI_FLAGS typedef SDWORD
    PUIF_DEFAULT equ 0
    PUIF_RIGHTALIGN equ 1h
    PUIF_NOLABELININFOTIP equ 2h

    PROPERTYUI_FLAGS typedef DWORD
    _PROPERTYUI_FORMAT_FLAGS typedef SDWORD
    PUIFFDF_DEFAULT equ 0
    PUIFFDF_RIGHTTOLEFT equ 1h
    PUIFFDF_SHORTFORMAT equ 2h
    PUIFFDF_NOTIME equ 4h
    PUIFFDF_FRIENDLYDATE equ 8h

    PROPERTYUI_FORMAT_FLAGS typedef DWORD
    externdef __MIDL_itf_shobjidl_core_0000_0052_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0052_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IPropertyUI_INTERFACE_DEFINED__
      __IPropertyUI_INTERFACE_DEFINED__ equ <>
      externdef IID_IPropertyUI:IID
      ;[...]
      COM_INTERFACE_BEG IPropertyUI, IUnknown, <757a7d9f-919a-4118-99d7-dbb208c8cc66>
        COM_MTD_STD ParsePropertyName, LPCWSTR, ptr FMTID, ptr PROPID, ptr ULONG
        COM_MTD_STD GetCannonicalName, REFFMTID, PROPID, LPWSTR, DWORD
        COM_MTD_STD GetDisplayName, REFFMTID, PROPID, PROPERTYUI_NAME_FLAGS, LPWSTR, DWORD
        COM_MTD_STD GetPropertyDescription, REFFMTID, PROPID, LPWSTR, DWORD
        COM_MTD_STD GetDefaultWidth, REFFMTID, PROPID, ptr ULONG
        COM_MTD_STD GetFlags, REFFMTID, PROPID, ptr PROPERTYUI_FLAGS
        COM_MTD_STD FormatForDisplay, REFFMTID, PROPID, ptr PROPVARIANT, PROPERTYUI_FORMAT_FLAGS, LPWSTR, DWORD
        COM_MTD_STD GetHelpInfo, REFFMTID, PROPID, LPWSTR, DWORD, ptr UINT
      COM_INTERFACE_END
    endif
    ifndef __ICategoryProvider_INTERFACE_DEFINED__
      __ICategoryProvider_INTERFACE_DEFINED__ equ <>
      externdef IID_ICategoryProvider:IID
      ;[...]
      COM_INTERFACE_BEG ICategoryProvider, IUnknown, <9af64809-5864-4c26-a720-c1f78c086ee3>
        COM_MTD_STD CanCategorizeOnSCID, ptr SHCOLUMNID
        COM_MTD_STD GetDefaultCategory, ptr GUID, ptr SHCOLUMNID
        COM_MTD_STD GetCategoryForSCID, ptr SHCOLUMNID, ptr GUID
        COM_MTD_STD EnumCategories, ptr ptr IEnumGUID
        COM_MTD_STD GetCategoryName, ptr GUID, LPWSTR, UINT
        COM_MTD_STD CreateCategory, ptr GUID, REFIID, ptr ptr
      COM_INTERFACE_END
    endif
    CATEGORYINFO_FLAGS typedef SDWORD
    CATINFO_NORMAL equ 0
    CATINFO_COLLAPSED equ 1h
    CATINFO_HIDDEN equ 2h
    CATINFO_EXPANDED equ 4h
    CATINFO_NOHEADER equ 8h
    CATINFO_NOTCOLLAPSIBLE equ 10h
    CATINFO_NOHEADERCOUNT equ 20h
    CATINFO_SUBSETTED equ 40h
    CATINFO_SEPARATE_IMAGES equ 80h
    CATINFO_SHOWEMPTY equ 100h

    DEFINE_ENUM_FLAG_OPERATORS(CATEGORYINFO_FLAGS)
    CATSORT_FLAGS typedef SDWORD
    CATSORT_DEFAULT equ 0
    CATSORT_NAME equ 1h

    DEFINE_ENUM_FLAG_OPERATORS(CATSORT_FLAGS)
    CATEGORY_INFO struct @Align
      cif CATEGORYINFO_FLAGS ?
      wszName WCHAR 260 dup (?)
    CATEGORY_INFO ends
    externdef __MIDL_itf_shobjidl_core_0000_0054_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0054_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ICategorizer_INTERFACE_DEFINED__
      __ICategorizer_INTERFACE_DEFINED__ equ <>
      externdef IID_ICategorizer:IID
      ;[...]
      COM_INTERFACE_BEG ICategorizer, IUnknown, <a3b14589-9174-49a8-89a3-06a1ae2b9ba7>
        COM_MTD_STD GetDescription, LPWSTR, UINT
        COM_MTD_STD GetCategory, UINT, PCUITEMID_CHILD_ARRAY, ptr DWORD
        COM_MTD_STD GetCategoryInfo, DWORD, ptr CATEGORY_INFO
        COM_MTD_STD CompareCategory, CATSORT_FLAGS, DWORD, DWORD
      COM_INTERFACE_END
    endif
    if (NTDDI_VERSION ge NTDDI_WIN2K)
      @PackPush 8
      SHDRAGIMAGE struct @Align
        sizeDragImage SIZE_ <>
        ptOffset POINT <>
        hbmpDragImage HBITMAP ?
        crColorKey COLORREF ?
      SHDRAGIMAGE ends
      LPSHDRAGIMAGE typedef ptr SHDRAGIMAGE
      @PackPop
      DI_GETDRAGIMAGE equ <TEXT("ShellGetDragImage")>
      externdef __MIDL_itf_shobjidl_core_0000_0055_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0055_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IDropTargetHelper_INTERFACE_DEFINED__
        __IDropTargetHelper_INTERFACE_DEFINED__ equ <>
        externdef IID_IDropTargetHelper:IID
        ;[...]
        COM_INTERFACE_BEG IDropTargetHelper, IUnknown, <4657278B-411B-11D2-839A-00C04FD918D0>
          COM_MTD_STD DragEnter, HWND, ptr IDataObject, ptr POINT, DWORD
          COM_MTD_STD DragLeave
          COM_MTD_STD DragOver, ptr POINT, DWORD
          COM_MTD_STD Drop, ptr IDataObject, ptr POINT, DWORD
          COM_MTD_STD Show, BOOL
        COM_INTERFACE_END
      endif
      ifndef __IDragSourceHelper_INTERFACE_DEFINED__
        __IDragSourceHelper_INTERFACE_DEFINED__ equ <>
        externdef IID_IDragSourceHelper:IID
        ;[...]
        COM_INTERFACE_BEG IDragSourceHelper, IUnknown, <DE5BF786-477A-11D2-839D-00C04FD918D0>
          COM_MTD_STD InitializeFromBitmap, LPSHDRAGIMAGE, ptr IDataObject
          COM_MTD_STD InitializeFromWindow, HWND, ptr POINT, ptr IDataObject
        COM_INTERFACE_END
      endif
    endif
    ifdef UNICODE
      IShellLink equ <IShellLinkW>
    else
      ifndef IShellLink
      IShellLink equ <IShellLinkA>
      endif
    endif
    SLR_FLAGS typedef SDWORD
    SLR_NONE equ 0
    SLR_NO_UI equ 1h
    SLR_ANY_MATCH equ 2h
    SLR_UPDATE equ 4h
    SLR_NOUPDATE equ 8h
    SLR_NOSEARCH equ 10h
    SLR_NOTRACK equ 20h
    SLR_NOLINKINFO equ 40h
    SLR_INVOKE_MSI equ 80h
    SLR_NO_UI_WITH_MSG_PUMP equ 101h
    SLR_OFFER_DELETE_WITHOUT_FILE equ 200h
    SLR_KNOWNFOLDER equ 400h
    SLR_MACHINE_IN_LOCAL_TARGET equ 800h
    SLR_UPDATE_MACHINE_AND_SID equ 1000h
    SLR_NO_OBJECT_ID equ 2000h

    DEFINE_ENUM_FLAG_OPERATORS(SLR_FLAGS)
    SLGP_FLAGS typedef SDWORD
    SLGP_SHORTPATH equ 1h
    SLGP_UNCPRIORITY equ 2h
    SLGP_RAWPATH equ 4h
    SLGP_RELATIVEPRIORITY equ 8h

    DEFINE_ENUM_FLAG_OPERATORS(SLGP_FLAGS)
    externdef __MIDL_itf_shobjidl_core_0000_0057_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0057_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IShellLinkA_INTERFACE_DEFINED__
      __IShellLinkA_INTERFACE_DEFINED__ equ <>
      externdef IID_IShellLinkA:IID
      ;[...]
      COM_INTERFACE_BEG IShellLinkA, IUnknown, <000214EE-0000-0000-C000-000000000046>
        COM_MTD_STD GetPath, LPSTR, SDWORD, ptr WIN32_FIND_DATAA, DWORD
        COM_MTD_STD GetIDList, ptr PIDLIST_ABSOLUTE
        COM_MTD_STD SetIDList, PCIDLIST_ABSOLUTE
        COM_MTD_STD GetDescription, LPSTR, SDWORD
        COM_MTD_STD SetDescription, LPCSTR
        COM_MTD_STD GetWorkingDirectory, LPSTR, SDWORD
        COM_MTD_STD SetWorkingDirectory, LPCSTR
        COM_MTD_STD GetArguments, LPSTR, SDWORD
        COM_MTD_STD SetArguments, LPCSTR
        COM_MTD_STD GetHotkey, ptr WORD
        COM_MTD_STD SetHotkey, WORD
        COM_MTD_STD GetShowCmd, ptr SDWORD
        COM_MTD_STD SetShowCmd, SDWORD
        COM_MTD_STD GetIconLocation, LPSTR, SDWORD, ptr SDWORD
        COM_MTD_STD SetIconLocation, LPCSTR, SDWORD
        COM_MTD_STD SetRelativePath, LPCSTR, DWORD
        COM_MTD_STD Resolve, HWND, DWORD
        COM_MTD_STD SetPath, LPCSTR
      COM_INTERFACE_END
    endif
    ifndef __IShellLinkW_INTERFACE_DEFINED__
      __IShellLinkW_INTERFACE_DEFINED__ equ <>
      externdef IID_IShellLinkW:IID
      ;[...]
      COM_INTERFACE_BEG IShellLinkW, IUnknown, <000214F9-0000-0000-C000-000000000046>
        COM_MTD_STD GetPath, LPWSTR, SDWORD, ptr WIN32_FIND_DATAW, DWORD
        COM_MTD_STD GetIDList, ptr PIDLIST_ABSOLUTE
        COM_MTD_STD SetIDList, PCIDLIST_ABSOLUTE
        COM_MTD_STD GetDescription, LPWSTR, SDWORD
        COM_MTD_STD SetDescription, LPCWSTR
        COM_MTD_STD GetWorkingDirectory, LPWSTR, SDWORD
        COM_MTD_STD SetWorkingDirectory, LPCWSTR
        COM_MTD_STD GetArguments, LPWSTR, SDWORD
        COM_MTD_STD SetArguments, LPCWSTR
        COM_MTD_STD GetHotkey, ptr WORD
        COM_MTD_STD SetHotkey, WORD
        COM_MTD_STD GetShowCmd, ptr SDWORD
        COM_MTD_STD SetShowCmd, SDWORD
        COM_MTD_STD GetIconLocation, LPWSTR, SDWORD, ptr SDWORD
        COM_MTD_STD SetIconLocation, LPCWSTR, SDWORD
        COM_MTD_STD SetRelativePath, LPCWSTR, DWORD
        COM_MTD_STD Resolve, HWND, DWORD
        COM_MTD_STD SetPath, LPCWSTR
      COM_INTERFACE_END
    endif
    ifndef __IShellLinkDataList_INTERFACE_DEFINED__
      __IShellLinkDataList_INTERFACE_DEFINED__ equ <>
      externdef IID_IShellLinkDataList:IID
      ;[...]
      COM_INTERFACE_BEG IShellLinkDataList, IUnknown, <45e2b4ae-b1c3-11d0-b92f-00a0c90312e1>
        COM_MTD_STD AddDataBlock, ptr
        COM_MTD_STD CopyDataBlock, DWORD, ptr ptr
        COM_MTD_STD RemoveDataBlock, DWORD
        COM_MTD_STD GetFlags, ptr DWORD
        COM_MTD_STD SetFlags, DWORD
      COM_INTERFACE_END
    endif
    if (NTDDI_VERSION ge NTDDI_WIN2K)
      externdef __MIDL_itf_shobjidl_core_0000_0060_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0060_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IResolveShellLink_INTERFACE_DEFINED__
        __IResolveShellLink_INTERFACE_DEFINED__ equ <>
        externdef IID_IResolveShellLink:IID
        ;[...]
        COM_INTERFACE_BEG IResolveShellLink, IUnknown, <5cd52983-9449-11d2-963a-00c04f79adf0>
          COM_MTD_STD ResolveShellLink, ptr IUnknown, HWND, DWORD
        COM_INTERFACE_END
      endif
    endif
    externdef __MIDL_itf_shobjidl_core_0000_0061_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0061_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IActionProgressDialog_INTERFACE_DEFINED__
      __IActionProgressDialog_INTERFACE_DEFINED__ equ <>
      _SPINITF typedef SDWORD
      SPINITF_NORMAL equ 0
      SPINITF_MODAL equ 1h
      SPINITF_NOMINIMIZE equ 8h

      SPINITF typedef DWORD
      externdef IID_IActionProgressDialog:IID
      ;[...]
      COM_INTERFACE_BEG IActionProgressDialog, IUnknown, <49ff1172-eadc-446d-9285-156453a6431c>
        COM_MTD_STD Initialize, SPINITF, LPCWSTR, LPCWSTR
        COM_MTD_STD Stop
      COM_INTERFACE_END
    endif
    ARCONTENT_AUTORUNINF equ 00000002h
    ARCONTENT_AUDIOCD equ 00000004h
    ARCONTENT_DVDMOVIE equ 00000008h
    ARCONTENT_BLANKCD equ 00000010h
    ARCONTENT_BLANKDVD equ 00000020h
    ARCONTENT_UNKNOWNCONTENT equ 00000040h
    ARCONTENT_AUTOPLAYPIX equ 00000080h
    ARCONTENT_AUTOPLAYMUSIC equ 00000100h
    ARCONTENT_AUTOPLAYVIDEO equ 00000200h
    if (NTDDI_VERSION ge NTDDI_VISTA)
      ARCONTENT_VCD equ 00000400h
      ARCONTENT_SVCD equ 00000800h
      ARCONTENT_DVDAUDIO equ 00001000h
      ARCONTENT_BLANKBD equ 00002000h
      ARCONTENT_BLURAY equ 00004000h
      ARCONTENT_CAMERASTORAGE equ 00008000h
      ARCONTENT_CUSTOMEVENT equ 00010000h
      ARCONTENT_NONE equ 00000000h
      ARCONTENT_MASK equ 0001FFFEh
      ARCONTENT_PHASE_UNKNOWN equ 00000000h
      ARCONTENT_PHASE_PRESNIFF equ 10000000h
      ARCONTENT_PHASE_SNIFFING equ 20000000h
      ARCONTENT_PHASE_FINAL equ 40000000h
      ARCONTENT_PHASE_MASK equ 70000000h
    endif
    externdef __MIDL_itf_shobjidl_core_0000_0062_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0062_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IActionProgress_INTERFACE_DEFINED__
      __IActionProgress_INTERFACE_DEFINED__ equ <>
      _SPBEGINF typedef SDWORD
      SPBEGINF_NORMAL equ 0
      SPBEGINF_AUTOTIME equ 2h
      SPBEGINF_NOPROGRESSBAR equ 10h
      SPBEGINF_MARQUEEPROGRESS equ 20h
      SPBEGINF_NOCANCELBUTTON equ 40h

      SPBEGINF typedef DWORD
      SPACTION typedef SDWORD
      SPACTION_NONE equ 0
      SPACTION_MOVING equ (SPACTION_NONE + 1)
      SPACTION_COPYING equ (SPACTION_MOVING + 1)
      SPACTION_RECYCLING equ (SPACTION_COPYING + 1)
      SPACTION_APPLYINGATTRIBS equ (SPACTION_RECYCLING + 1)
      SPACTION_DOWNLOADING equ (SPACTION_APPLYINGATTRIBS + 1)
      SPACTION_SEARCHING_INTERNET equ (SPACTION_DOWNLOADING + 1)
      SPACTION_CALCULATING equ (SPACTION_SEARCHING_INTERNET + 1)
      SPACTION_UPLOADING equ (SPACTION_CALCULATING + 1)
      SPACTION_SEARCHING_FILES equ (SPACTION_UPLOADING + 1)
      SPACTION_DELETING equ (SPACTION_SEARCHING_FILES + 1)
      SPACTION_RENAMING equ (SPACTION_DELETING + 1)
      SPACTION_FORMATTING equ (SPACTION_RENAMING + 1)
      SPACTION_COPY_MOVING equ (SPACTION_FORMATTING + 1)
      _SPACTION typedef SPACTION

      SPTEXT typedef SDWORD
      SPTEXT_ACTIONDESCRIPTION equ 1
      SPTEXT_ACTIONDETAIL equ (SPTEXT_ACTIONDESCRIPTION + 1)
      _SPTEXT typedef SPTEXT

      externdef IID_IActionProgress:IID
      ;[...]
      COM_INTERFACE_BEG IActionProgress, IUnknown, <49ff1173-eadc-446d-9285-156453a6431c>
        COM_MTD_STD Begin, SPACTION, SPBEGINF
        COM_MTD_STD UpdateProgress, ULONGLONG, ULONGLONG
        COM_MTD_STD UpdateText, SPTEXT, LPCWSTR, BOOL
        COM_MTD_STD QueryCancel, ptr BOOL
        COM_MTD_STD ResetCancel
        COM_MTD_STD End_
      COM_INTERFACE_END
    endif
    ifndef __IShellExtInit_INTERFACE_DEFINED__
      __IShellExtInit_INTERFACE_DEFINED__ equ <>
      externdef IID_IShellExtInit:IID
      ;[...]
      COM_INTERFACE_BEG IShellExtInit, IUnknown, <000214E8-0000-0000-C000-000000000046>
        COM_MTD_STD Initialize, PCIDLIST_ABSOLUTE, ptr IDataObject, HKEY
      COM_INTERFACE_END
      @ProtoOnce IShellExtInit_RemoteInitialize_Proxy, <WIN_STD_CALL_CONV :ptr IShellExtInit, :PCIDLIST_ABSOLUTE, :ptr IDataObject, :HANDLE>
      @ProtoOnce IShellExtInit_RemoteInitialize_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
    LPSHELLEXTINIT typedef ptr IShellExtInit
    externdef __MIDL_itf_shobjidl_core_0000_0064_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0064_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IShellPropSheetExt_INTERFACE_DEFINED__
      __IShellPropSheetExt_INTERFACE_DEFINED__ equ <>
      _EXPPS typedef SDWORD
      EXPPS_FILETYPES equ 1h

      EXPPS typedef UINT
      externdef IID_IShellPropSheetExt:IID
      ;[...]
      COM_INTERFACE_BEG IShellPropSheetExt, IUnknown, <000214E9-0000-0000-C000-000000000046>
        COM_MTD_STD AddPages, LPFNSVADDPROPSHEETPAGE, LPARAM
        COM_MTD_STD ReplacePage, EXPPS, LPFNSVADDPROPSHEETPAGE, LPARAM
      COM_INTERFACE_END
    endif
    LPSHELLPROPSHEETEXT typedef ptr IShellPropSheetExt
    externdef __MIDL_itf_shobjidl_core_0000_0065_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0065_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IRemoteComputer_INTERFACE_DEFINED__
      __IRemoteComputer_INTERFACE_DEFINED__ equ <>
      externdef IID_IRemoteComputer:IID
      ;[...]
      COM_INTERFACE_BEG IRemoteComputer, IUnknown, <000214FE-0000-0000-C000-000000000046>
        COM_MTD_STD Initialize, LPCWSTR, BOOL
      COM_INTERFACE_END
    endif
    ifndef __IQueryContinue_INTERFACE_DEFINED__
      __IQueryContinue_INTERFACE_DEFINED__ equ <>
      externdef IID_IQueryContinue:IID
      ;[...]
      COM_INTERFACE_BEG IQueryContinue, IUnknown, <7307055c-b24a-486b-9f25-163e597a28a9>
        COM_MTD_STD QueryContinue
      COM_INTERFACE_END
    endif
    ifndef __IObjectWithCancelEvent_INTERFACE_DEFINED__
      __IObjectWithCancelEvent_INTERFACE_DEFINED__ equ <>
      externdef IID_IObjectWithCancelEvent:IID
      ;[...]
      COM_INTERFACE_BEG IObjectWithCancelEvent, IUnknown, <F279B885-0AE9-4b85-AC06-DDECF9408941>
        COM_MTD_STD GetCancelEvent, ptr HANDLE
      COM_INTERFACE_END
    endif
    ifndef __IUserNotification_INTERFACE_DEFINED__
      __IUserNotification_INTERFACE_DEFINED__ equ <>
      externdef IID_IUserNotification:IID
      ;[...]
      COM_INTERFACE_BEG IUserNotification, IUnknown, <ba9711ba-5893-4787-a7e1-41277151550b>
        COM_MTD_STD SetBalloonInfo, LPCWSTR, LPCWSTR, DWORD
        COM_MTD_STD SetBalloonRetry, DWORD, DWORD, UINT
        COM_MTD_STD SetIconInfo, HICON, LPCWSTR
        COM_MTD_STD Show, ptr IQueryContinue, DWORD
        COM_MTD_STD PlaySound, LPCWSTR
      COM_INTERFACE_END
    endif
    ifndef __IItemNameLimits_INTERFACE_DEFINED__
      __IItemNameLimits_INTERFACE_DEFINED__ equ <>
      externdef IID_IItemNameLimits:IID
      ;[...]
      COM_INTERFACE_BEG IItemNameLimits, IUnknown, <1df0d7f1-b267-4d28-8b10-12e23202a5c4>
        COM_MTD_STD GetValidCharacters, ptr LPWSTR, ptr LPWSTR
        COM_MTD_STD GetMaxLength, LPCWSTR, ptr SDWORD
      COM_INTERFACE_END
    endif
    if (NTDDI_VERSION ge NTDDI_VISTA)
      externdef __MIDL_itf_shobjidl_core_0000_0070_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0070_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __ISearchFolderItemFactory_INTERFACE_DEFINED__
        __ISearchFolderItemFactory_INTERFACE_DEFINED__ equ <>
        externdef IID_ISearchFolderItemFactory:IID
        ;[...]
        COM_INTERFACE_BEG ISearchFolderItemFactory, IUnknown, <a0ffbc28-5482-4366-be27-3e81e78e06c2>
          COM_MTD_STD SetDisplayName, LPCWSTR
          COM_MTD_STD SetFolderTypeID, FOLDERTYPEID
          COM_MTD_STD SetFolderLogicalViewMode, FOLDERLOGICALVIEWMODE
          COM_MTD_STD SetIconSize, SDWORD
          COM_MTD_STD SetVisibleColumns, UINT, ptr PROPERTYKEY
          COM_MTD_STD SetSortColumns, UINT, ptr SORTCOLUMN
          COM_MTD_STD SetGroupColumn, REFPROPERTYKEY
          COM_MTD_STD SetStacks, UINT, ptr PROPERTYKEY
          COM_MTD_STD SetScope, ptr IShellItemArray
          COM_MTD_STD SetCondition, ptr ICondition
          COM_MTD_STD GetShellItem, REFIID, ptr ptr
          COM_MTD_STD GetIDList, ptr PIDLIST_ABSOLUTE
        COM_INTERFACE_END
      endif
    endif
    IEI_PRIORITY_MAX equ <ITSAT_MAX_PRIORITY>
    IEI_PRIORITY_MIN equ <ITSAT_MIN_PRIORITY>
    IEIT_PRIORITY_NORMAL equ <ITSAT_DEFAULT_PRIORITY>
    IEIFLAG_ASYNC equ 0001h
    IEIFLAG_CACHE equ 0002h
    IEIFLAG_ASPECT equ 0004h
    IEIFLAG_OFFLINE equ 0008h
    IEIFLAG_GLEAM equ 0010h
    IEIFLAG_SCREEN equ 0020h
    IEIFLAG_ORIGSIZE equ 0040h
    IEIFLAG_NOSTAMP equ 0080h
    IEIFLAG_NOBORDER equ 0100h
    IEIFLAG_QUALITY equ 0200h
    IEIFLAG_REFRESH equ 0400h
    externdef __MIDL_itf_shobjidl_core_0000_0071_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0071_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IExtractImage_INTERFACE_DEFINED__
      __IExtractImage_INTERFACE_DEFINED__ equ <>
      externdef IID_IExtractImage:IID
      ;[...]
      COM_INTERFACE_BEG IExtractImage, IUnknown, <BB2E617C-0920-11d1-9A0B-00C04FC2D6C1>
        COM_MTD_STD GetLocation, LPWSTR, DWORD, ptr DWORD, ptr SIZE_, DWORD, ptr DWORD
        COM_MTD_STD Extract, ptr HBITMAP
      COM_INTERFACE_END
    endif
    LPEXTRACTIMAGE typedef ptr IExtractImage
    externdef __MIDL_itf_shobjidl_core_0000_0072_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0072_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IExtractImage2_INTERFACE_DEFINED__
      __IExtractImage2_INTERFACE_DEFINED__ equ <>
      externdef IID_IExtractImage2:IID
      ;[...]
      COM_INTERFACE_BEG IExtractImage2, IExtractImage, <953BB1EE-93B4-11d1-98A3-00C04FB687DA>
        COM_MTD_STD GetDateStamp, ptr FILETIME
      COM_INTERFACE_END
    endif
    LPEXTRACTIMAGE2 typedef ptr IExtractImage2
    externdef __MIDL_itf_shobjidl_core_0000_0073_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0073_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IThumbnailHandlerFactory_INTERFACE_DEFINED__
      __IThumbnailHandlerFactory_INTERFACE_DEFINED__ equ <>
      externdef IID_IThumbnailHandlerFactory:IID
      ;[...]
      COM_INTERFACE_BEG IThumbnailHandlerFactory, IUnknown, <e35b4b2e-00da-4bc1-9f13-38bc11f5d417>
        COM_MTD_STD GetThumbnailHandler, PCUITEMID_CHILD, ptr IBindCtx, REFIID, ptr ptr
      COM_INTERFACE_END
    endif
    ifndef __IParentAndItem_INTERFACE_DEFINED__
      __IParentAndItem_INTERFACE_DEFINED__ equ <>
      externdef IID_IParentAndItem:IID
      ;[...]
      COM_INTERFACE_BEG IParentAndItem, IUnknown, <b3a4b685-b685-4805-99d9-5dead2873236>
        COM_MTD_STD SetParentAndItem, PCIDLIST_ABSOLUTE, ptr IShellFolder, PCUITEMID_CHILD
        COM_MTD_STD GetParentAndItem, ptr PIDLIST_ABSOLUTE, ptr ptr IShellFolder, ptr PITEMID_CHILD
      COM_INTERFACE_END
      @ProtoOnce IParentAndItem_RemoteGetParentAndItem_Proxy, <WIN_STD_CALL_CONV :ptr IParentAndItem, :ptr PIDLIST_ABSOLUTE, :ptr ptr IShellFolder, :ptr PITEMID_CHILD>
      @ProtoOnce IParentAndItem_RemoteGetParentAndItem_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
    ifndef __IDockingWindow_INTERFACE_DEFINED__
      __IDockingWindow_INTERFACE_DEFINED__ equ <>
      externdef IID_IDockingWindow:IID
      ;[...]
      COM_INTERFACE_BEG IDockingWindow, IOleWindow, <012dd920-7b26-11d0-8ca9-00a0c92dbfe8>
        COM_MTD_STD ShowDW, BOOL
        COM_MTD_STD CloseDW, DWORD
        COM_MTD_STD ResizeBorderDW, LPCRECT, ptr IUnknown, BOOL
      COM_INTERFACE_END
    endif
    DBIM_MINSIZE equ 0001h
    DBIM_MAXSIZE equ 0002h
    DBIM_INTEGRAL equ 0004h
    DBIM_ACTUAL equ 0008h
    DBIM_TITLE equ 0010h
    DBIM_MODEFLAGS equ 0020h
    DBIM_BKCOLOR equ 0040h
    @PackPush 8
    DESKBANDINFO struct @Align
      dwMask DWORD ?
      ptMinSize POINTL <>
      ptMaxSize POINTL <>
      ptIntegral POINTL <>
      ptActual POINTL <>
      wszTitle WCHAR 256 dup (?)
      dwModeFlags DWORD ?
      crBkgnd COLORREF ?
    DESKBANDINFO ends
    @PackPop
    DBIMF_NORMAL equ 0000h
    DBIMF_FIXED equ 0001h
    DBIMF_FIXEDBMP equ 0004h
    DBIMF_VARIABLEHEIGHT equ 0008h
    DBIMF_UNDELETEABLE equ 0010h
    DBIMF_DEBOSSED equ 0020h
    DBIMF_BKCOLOR equ 0040h
    DBIMF_USECHEVRON equ 0080h
    DBIMF_BREAK equ 0100h
    DBIMF_ADDTOFRONT equ 0200h
    DBIMF_TOPALIGN equ 0400h
    if (NTDDI_VERSION ge NTDDI_VISTA)
      DBIMF_NOGRIPPER equ 0800h
      DBIMF_ALWAYSGRIPPER equ 1000h
      DBIMF_NOMARGINS equ 2000h
    endif
    DBIF_VIEWMODE_NORMAL equ 0000h
    DBIF_VIEWMODE_VERTICAL equ 0001h
    DBIF_VIEWMODE_FLOATING equ 0002h
    DBIF_VIEWMODE_TRANSPARENT equ 0004h
    tagDESKBANDCID typedef SDWORD
    DBID_BANDINFOCHANGED equ 0
    DBID_SHOWONLY equ 1
    DBID_MAXIMIZEBAND equ 2
    DBID_PUSHCHEVRON equ 3
    DBID_DELAYINIT equ 4
    DBID_FINISHINIT equ 5
    DBID_SETWINDOWTHEME equ 6
    DBID_PERMITAUTOHIDE equ 7

    DBPC_SELECTFIRST equ -1
    DBPC_SELECTLAST equ -2
    CGID_DeskBand equ <IID_IDeskBand>
    externdef __MIDL_itf_shobjidl_core_0000_0076_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0076_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IDeskBand_INTERFACE_DEFINED__
      __IDeskBand_INTERFACE_DEFINED__ equ <>
      externdef IID_IDeskBand:IID
      ;[...]
      COM_INTERFACE_BEG IDeskBand, IDockingWindow, <EB0FE172-1A3A-11D0-89B3-00A0C90A90AC>
        COM_MTD_STD GetBandInfo, DWORD, DWORD, ptr DESKBANDINFO
      COM_INTERFACE_END
    endif
    if (NTDDI_VERSION ge NTDDI_VISTA)
      externdef __MIDL_itf_shobjidl_core_0000_0077_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0077_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IDeskBandInfo_INTERFACE_DEFINED__
        __IDeskBandInfo_INTERFACE_DEFINED__ equ <>
        externdef IID_IDeskBandInfo:IID
        ;[...]
        COM_INTERFACE_BEG IDeskBandInfo, IUnknown, <77E425FC-CBF9-4307-BA6A-BB5727745661>
          COM_MTD_STD GetDefaultBandWidth, DWORD, DWORD, ptr SDWORD
        COM_INTERFACE_END
      endif
    endif
    externdef __MIDL_itf_shobjidl_core_0000_0078_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0078_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ITaskbarList_INTERFACE_DEFINED__
      __ITaskbarList_INTERFACE_DEFINED__ equ <>
      externdef IID_ITaskbarList:IID
      ;[...]
      COM_INTERFACE_BEG ITaskbarList, IUnknown, <56FDF342-FD6D-11d0-958A-006097C9A090>
        COM_MTD_STD HrInit
        COM_MTD_STD AddTab, HWND
        COM_MTD_STD DeleteTab, HWND
        COM_MTD_STD ActivateTab, HWND
        COM_MTD_STD SetActiveAlt, HWND
      COM_INTERFACE_END
    endif
    ifndef __ITaskbarList2_INTERFACE_DEFINED__
      __ITaskbarList2_INTERFACE_DEFINED__ equ <>
      externdef IID_ITaskbarList2:IID
      ;[...]
      COM_INTERFACE_BEG ITaskbarList2, ITaskbarList, <602D4995-B13A-429b-A66E-1935E44F4317>
        COM_MTD_STD MarkFullscreenWindow, HWND, BOOL
      COM_INTERFACE_END
    endif
    ;[...]
    THUMBBUTTONFLAGS typedef SDWORD
    THBF_ENABLED equ 0
    THBF_DISABLED equ 1h
    THBF_DISMISSONCLICK equ 2h
    THBF_NOBACKGROUND equ 4h
    THBF_HIDDEN equ 8h
    THBF_NONINTERACTIVE equ 10h

    DEFINE_ENUM_FLAG_OPERATORS(THUMBBUTTONFLAGS)
    THUMBBUTTONMASK typedef SDWORD
    THB_BITMAP equ 1h
    THB_ICON equ 2h
    THB_TOOLTIP equ 4h
    THB_FLAGS equ 8h

    DEFINE_ENUM_FLAG_OPERATORS(THUMBBUTTONMASK)
    @PackPush 8
    THUMBBUTTON struct @Align
      dwMask THUMBBUTTONMASK ?
      iId UINT ?
      iBitmap UINT ?
      hIcon HICON ?
      szTip WCHAR 260 dup (?)
      dwFlags THUMBBUTTONFLAGS ?
    THUMBBUTTON ends
    LPTHUMBBUTTON typedef ptr THUMBBUTTON
    @PackPop
    THBN_CLICKED equ 1800h
    externdef __MIDL_itf_shobjidl_core_0000_0080_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0080_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ITaskbarList3_INTERFACE_DEFINED__
      __ITaskbarList3_INTERFACE_DEFINED__ equ <>
      TBPFLAG typedef SDWORD
      TBPF_NOPROGRESS equ 0
      TBPF_INDETERMINATE equ 1h
      TBPF_NORMAL equ 2h
      TBPF_ERROR equ 4h
      TBPF_PAUSED equ 8h

      DEFINE_ENUM_FLAG_OPERATORS(TBPFLAG)
      externdef IID_ITaskbarList3:IID
      ;[...]
      COM_INTERFACE_BEG ITaskbarList3, ITaskbarList2, <ea1afb91-9e28-4b86-90e9-9e9f8a5eefaf>
        COM_MTD_STD SetProgressValue, HWND, ULONGLONG, ULONGLONG
        COM_MTD_STD SetProgressState, HWND, TBPFLAG
        COM_MTD_STD RegisterTab, HWND, HWND
        COM_MTD_STD UnregisterTab, HWND
        COM_MTD_STD SetTabOrder, HWND, HWND
        COM_MTD_STD SetTabActive, HWND, HWND, DWORD
        COM_MTD_STD ThumbBarAddButtons, HWND, UINT, LPTHUMBBUTTON
        COM_MTD_STD ThumbBarUpdateButtons, HWND, UINT, LPTHUMBBUTTON
        COM_MTD_STD ThumbBarSetImageList, HWND, HIMAGELIST
        COM_MTD_STD SetOverlayIcon, HWND, HICON, LPCWSTR
        COM_MTD_STD SetThumbnailTooltip, HWND, LPCWSTR
        COM_MTD_STD SetThumbnailClip, HWND, ptr RECT
      COM_INTERFACE_END
    endif
    ifndef __ITaskbarList4_INTERFACE_DEFINED__
      __ITaskbarList4_INTERFACE_DEFINED__ equ <>
      STPFLAG typedef SDWORD
      STPF_NONE equ 0
      STPF_USEAPPTHUMBNAILALWAYS equ 1h
      STPF_USEAPPTHUMBNAILWHENACTIVE equ 2h
      STPF_USEAPPPEEKALWAYS equ 4h
      STPF_USEAPPPEEKWHENACTIVE equ 8h

      DEFINE_ENUM_FLAG_OPERATORS(STPFLAG)
      externdef IID_ITaskbarList4:IID
      ;[...]
      COM_INTERFACE_BEG ITaskbarList4, ITaskbarList3, <c43dc798-95d1-4bea-9030-bb99e2983a1a>
        COM_MTD_STD SetTabProperties, HWND, STPFLAG
      COM_INTERFACE_END
    endif
    if (NTDDI_VERSION ge NTDDI_WINXP) or (_WIN32_IE ge _WIN32_IE_IE70)
      if (_WIN32_IE ge _WIN32_IE_IE70)
        externdef __MIDL_itf_shobjidl_core_0000_0082_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_shobjidl_core_0000_0082_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IExplorerBrowserEvents_INTERFACE_DEFINED__
          __IExplorerBrowserEvents_INTERFACE_DEFINED__ equ <>
          externdef IID_IExplorerBrowserEvents:IID
          ;[...]
          COM_INTERFACE_BEG IExplorerBrowserEvents, IUnknown, <361bbdc7-e6ee-4e13-be58-58e2240c810f>
            COM_MTD_STD OnNavigationPending, PCIDLIST_ABSOLUTE
            COM_MTD_STD OnViewCreated, ptr IShellView
            COM_MTD_STD OnNavigationComplete, PCIDLIST_ABSOLUTE
            COM_MTD_STD OnNavigationFailed, PCIDLIST_ABSOLUTE
          COM_INTERFACE_END
        endif
        EXPLORER_BROWSER_OPTIONS typedef SDWORD
        EBO_NONE equ 0
        EBO_NAVIGATEONCE equ 1h
        EBO_SHOWFRAMES equ 2h
        EBO_ALWAYSNAVIGATE equ 4h
        EBO_NOTRAVELLOG equ 8h
        EBO_NOWRAPPERWINDOW equ 10h
        EBO_HTMLSHAREPOINTVIEW equ 20h
        EBO_NOBORDER equ 40h
        EBO_NOPERSISTVIEWSTATE equ 80h

        DEFINE_ENUM_FLAG_OPERATORS(EXPLORER_BROWSER_OPTIONS)
        EXPLORER_BROWSER_FILL_FLAGS typedef SDWORD
        EBF_NONE equ 0
        EBF_SELECTFROMDATAOBJECT equ 100h
        EBF_NODROPTARGET equ 200h

        DEFINE_ENUM_FLAG_OPERATORS(EXPLORER_BROWSER_FILL_FLAGS)
        externdef __MIDL_itf_shobjidl_core_0000_0083_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_shobjidl_core_0000_0083_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IExplorerBrowser_INTERFACE_DEFINED__
          __IExplorerBrowser_INTERFACE_DEFINED__ equ <>
          externdef IID_IExplorerBrowser:IID
          ;[...]
          COM_INTERFACE_BEG IExplorerBrowser, IUnknown, <dfd3b6b5-c10c-4be9-85f6-a66969f402f6>
            COM_MTD_STD Initialize, HWND, ptr RECT, ptr FOLDERSETTINGS
            COM_MTD_STD Destroy_
            COM_MTD_STD SetRect, ptr HDWP, RECT
            COM_MTD_STD SetPropertyBag, LPCWSTR
            COM_MTD_STD SetEmptyText, LPCWSTR
            COM_MTD_STD SetFolderSettings, ptr FOLDERSETTINGS
            COM_MTD_STD Advise, ptr IExplorerBrowserEvents, ptr DWORD
            COM_MTD_STD Unadvise, DWORD
            COM_MTD_STD SetOptions, EXPLORER_BROWSER_OPTIONS
            COM_MTD_STD GetOptions, ptr EXPLORER_BROWSER_OPTIONS
            COM_MTD_STD BrowseToIDList, PCUIDLIST_RELATIVE, UINT
            COM_MTD_STD BrowseToObject, ptr IUnknown, UINT
            COM_MTD_STD FillFromObject, ptr IUnknown, EXPLORER_BROWSER_FILL_FLAGS
            COM_MTD_STD RemoveAll
            COM_MTD_STD GetCurrentView, REFIID, ptr ptr
          COM_INTERFACE_END
        endif
      endif
      if (_WIN32_IE ge _WIN32_IE_IE70)
        externdef __MIDL_itf_shobjidl_core_0000_0084_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_shobjidl_core_0000_0084_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IEnumObjects_INTERFACE_DEFINED__
          __IEnumObjects_INTERFACE_DEFINED__ equ <>
          externdef IID_IEnumObjects:IID
          ;[...]
          COM_INTERFACE_BEG IEnumObjects, IUnknown, <2c1c7e2e-2d0e-4059-831e-1e6f82335c2e>
            COM_MTD_STD Next, ULONG, REFIID, ptr ptr, ptr ULONG
            COM_MTD_STD Skip, ULONG
            COM_MTD_STD Reset
            COM_MTD_STD Clone, ptr ptr IEnumObjects
          COM_INTERFACE_END
          @ProtoOnce IEnumObjects_RemoteNext_Proxy, <WIN_STD_CALL_CONV :ptr IEnumObjects, :ULONG, :REFIID, :ptr ptr, :ptr ULONG>
          @ProtoOnce IEnumObjects_RemoteNext_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
        endif
        _OPPROGDLGF typedef SDWORD
        OPPROGDLG_DEFAULT equ 0
        OPPROGDLG_ENABLEPAUSE equ 80h
        OPPROGDLG_ALLOWUNDO equ 100h
        OPPROGDLG_DONTDISPLAYSOURCEPATH equ 200h
        OPPROGDLG_DONTDISPLAYDESTPATH equ 400h
        OPPROGDLG_NOMULTIDAYESTIMATES equ 800h
        OPPROGDLG_DONTDISPLAYLOCATIONS equ 1000h

        OPPROGDLGF typedef DWORD
        externdef __MIDL_itf_shobjidl_core_0000_0085_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_shobjidl_core_0000_0085_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IOperationsProgressDialog_INTERFACE_DEFINED__
          __IOperationsProgressDialog_INTERFACE_DEFINED__ equ <>
          _PDMODE typedef SDWORD
          PDM_DEFAULT equ 0
          PDM_RUN equ 1h
          PDM_PREFLIGHT equ 2h
          PDM_UNDOING equ 4h
          PDM_ERRORSBLOCKING equ 8h
          PDM_INDETERMINATE equ 10h

          PDMODE typedef DWORD
          PDOPSTATUS typedef SDWORD
          PDOPS_RUNNING equ 1
          PDOPS_PAUSED equ 2
          PDOPS_CANCELLED equ 3
          PDOPS_STOPPED equ 4
          PDOPS_ERRORS equ 5

          externdef IID_IOperationsProgressDialog:IID
          ;[...]
          COM_INTERFACE_BEG IOperationsProgressDialog, IUnknown, <0C9FB851-E5C9-43EB-A370-F0677B13874C>
            COM_MTD_STD StartProgressDialog, HWND, OPPROGDLGF
            COM_MTD_STD StopProgressDialog
            COM_MTD_STD SetOperation, SPACTION
            COM_MTD_STD SetMode, PDMODE
            COM_MTD_STD UpdateProgress, ULONGLONG, ULONGLONG, ULONGLONG, ULONGLONG, ULONGLONG, ULONGLONG
            COM_MTD_STD UpdateLocations, ptr IShellItem, ptr IShellItem, ptr IShellItem
            COM_MTD_STD ResetTimer
            COM_MTD_STD PauseTimer
            COM_MTD_STD ResumeTimer
            COM_MTD_STD GetMilliseconds, ptr ULONGLONG, ptr ULONGLONG
            COM_MTD_STD GetOperationStatus, ptr PDOPSTATUS
          COM_INTERFACE_END
        endif
        ifndef __IIOCancelInformation_INTERFACE_DEFINED__
          __IIOCancelInformation_INTERFACE_DEFINED__ equ <>
          externdef IID_IIOCancelInformation:IID
          ;[...]
          COM_INTERFACE_BEG IIOCancelInformation, IUnknown, <f5b0bf81-8cb5-4b1b-9449-1a159e0c733c>
            COM_MTD_STD SetCancelInformation, DWORD, UINT
            COM_MTD_STD GetCancelInformation, ptr DWORD, ptr UINT
          COM_INTERFACE_END
        endif
        FOFX_NOSKIPJUNCTIONS equ 00010000h
        FOFX_PREFERHARDLINK equ 00020000h
        FOFX_SHOWELEVATIONPROMPT equ 00040000h
        FOFX_RECYCLEONDELETE equ 00080000h
        FOFX_EARLYFAILURE equ 00100000h
        FOFX_PRESERVEFILEEXTENSIONS equ 00200000h
        FOFX_KEEPNEWERFILE equ 00400000h
        FOFX_NOCOPYHOOKS equ 00800000h
        FOFX_NOMINIMIZEBOX equ 01000000h
        FOFX_MOVEACLSACROSSVOLUMES equ 02000000h
        FOFX_DONTDISPLAYSOURCEPATH equ 04000000h
        FOFX_DONTDISPLAYDESTPATH equ 08000000h
        FOFX_REQUIREELEVATION equ 10000000h
        FOFX_ADDUNDORECORD equ 20000000h
        FOFX_COPYASDOWNLOAD equ 40000000h
        FOFX_DONTDISPLAYLOCATIONS equ 80000000h
        externdef __MIDL_itf_shobjidl_core_0000_0087_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_shobjidl_core_0000_0087_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IFileOperation_INTERFACE_DEFINED__
          __IFileOperation_INTERFACE_DEFINED__ equ <>
          externdef IID_IFileOperation:IID
          ;[...]
          COM_INTERFACE_BEG IFileOperation, IUnknown, <947aab5f-0a5c-4c13-b4d6-4bf7836fc9f8>
            COM_MTD_STD Advise, ptr IFileOperationProgressSink, ptr DWORD
            COM_MTD_STD Unadvise, DWORD
            COM_MTD_STD SetOperationFlags, DWORD
            COM_MTD_STD SetProgressMessage, LPCWSTR
            COM_MTD_STD SetProgressDialog, ptr IOperationsProgressDialog
            COM_MTD_STD SetProperties, ptr IPropertyChangeArray
            COM_MTD_STD SetOwnerWindow, HWND
            COM_MTD_STD ApplyPropertiesToItem, ptr IShellItem
            COM_MTD_STD ApplyPropertiesToItems, ptr IUnknown
            COM_MTD_STD RenameItem, ptr IShellItem, LPCWSTR, ptr IFileOperationProgressSink
            COM_MTD_STD RenameItems, ptr IUnknown, LPCWSTR
            COM_MTD_STD MoveItem, ptr IShellItem, ptr IShellItem, LPCWSTR, ptr IFileOperationProgressSink
            COM_MTD_STD MoveItems, ptr IUnknown, ptr IShellItem
            COM_MTD_STD CopyItem, ptr IShellItem, ptr IShellItem, LPCWSTR, ptr IFileOperationProgressSink
            COM_MTD_STD CopyItems, ptr IUnknown, ptr IShellItem
            COM_MTD_STD DeleteItem, ptr IShellItem, ptr IFileOperationProgressSink
            COM_MTD_STD DeleteItems, ptr IUnknown
            COM_MTD_STD NewItem, ptr IShellItem, DWORD, LPCWSTR, LPCWSTR, ptr IFileOperationProgressSink
            COM_MTD_STD PerformOperations
            COM_MTD_STD GetAnyOperationsAborted, ptr BOOL
          COM_INTERFACE_END
        endif
        if (NTDDI_VERSION ge NTDDI_WIN10_RS4)
          FILE_OPERATION_FLAGS2 typedef SDWORD
          FOF2_NONE equ 0
          FOF2_MERGEFOLDERSONCOLLISION equ 1h

          DEFINE_ENUM_FLAG_OPERATORS(FILE_OPERATION_FLAGS2)
          externdef __MIDL_itf_shobjidl_core_0000_0088_v0_0_c_ifspec:RPC_IF_HANDLE
          externdef __MIDL_itf_shobjidl_core_0000_0088_v0_0_s_ifspec:RPC_IF_HANDLE
          ifndef __IFileOperation2_INTERFACE_DEFINED__
            __IFileOperation2_INTERFACE_DEFINED__ equ <>
            externdef IID_IFileOperation2:IID
            ;[...]
            COM_INTERFACE_BEG IFileOperation2, IFileOperation, <cd8f23c1-8f61-4916-909d-55bdd0918753>
              COM_MTD_STD SetOperationFlags2, FILE_OPERATION_FLAGS2
            COM_INTERFACE_END
          endif
        endif
        externdef __MIDL_itf_shobjidl_core_0000_0089_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_shobjidl_core_0000_0089_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IObjectProvider_INTERFACE_DEFINED__
          __IObjectProvider_INTERFACE_DEFINED__ equ <>
          externdef IID_IObjectProvider:IID
          ;[...]
          COM_INTERFACE_BEG IObjectProvider, IUnknown, <a6087428-3be3-4d73-b308-7c04a540bf1a>
            COM_MTD_STD QueryObject, REFGUID, REFIID, ptr ptr
          COM_INTERFACE_END
        endif
      endif
      externdef __MIDL_itf_shobjidl_core_0000_0090_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0090_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __INamespaceWalkCB_INTERFACE_DEFINED__
        __INamespaceWalkCB_INTERFACE_DEFINED__ equ <>
        externdef IID_INamespaceWalkCB:IID
        ;[...]
        COM_INTERFACE_BEG INamespaceWalkCB, IUnknown, <d92995f8-cf5e-4a76-bf59-ead39ea2b97e>
          COM_MTD_STD FoundItem, ptr IShellFolder, PCUITEMID_CHILD
          COM_MTD_STD EnterFolder, ptr IShellFolder, PCUITEMID_CHILD
          COM_MTD_STD LeaveFolder, ptr IShellFolder, PCUITEMID_CHILD
          COM_MTD_STD InitializeProgressDialog, ptr LPWSTR, ptr LPWSTR
        COM_INTERFACE_END
      endif
      if (_WIN32_IE ge _WIN32_IE_IE70)
        externdef __MIDL_itf_shobjidl_core_0000_0091_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_shobjidl_core_0000_0091_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __INamespaceWalkCB2_INTERFACE_DEFINED__
          __INamespaceWalkCB2_INTERFACE_DEFINED__ equ <>
          externdef IID_INamespaceWalkCB2:IID
          ;[...]
          COM_INTERFACE_BEG INamespaceWalkCB2, INamespaceWalkCB, <7ac7492b-c38e-438a-87db-68737844ff70>
            COM_MTD_STD WalkComplete, HRESULT
          COM_INTERFACE_END
        endif
      endif
      externdef __MIDL_itf_shobjidl_core_0000_0092_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0092_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __INamespaceWalk_INTERFACE_DEFINED__
        __INamespaceWalk_INTERFACE_DEFINED__ equ <>
        NAMESPACEWALKFLAG typedef SDWORD
        NSWF_DEFAULT equ 0
        NSWF_NONE_IMPLIES_ALL equ 1h
        NSWF_ONE_IMPLIES_ALL equ 2h
        NSWF_DONT_TRAVERSE_LINKS equ 4h
        NSWF_DONT_ACCUMULATE_RESULT equ 8h
        NSWF_TRAVERSE_STREAM_JUNCTIONS equ 10h
        NSWF_FILESYSTEM_ONLY equ 20h
        NSWF_SHOW_PROGRESS equ 40h
        NSWF_FLAG_VIEWORDER equ 80h
        NSWF_IGNORE_AUTOPLAY_HIDA equ 100h
        NSWF_ASYNC equ 200h
        NSWF_DONT_RESOLVE_LINKS equ 400h
        NSWF_ACCUMULATE_FOLDERS equ 800h
        NSWF_DONT_SORT equ 1000h
        NSWF_USE_TRANSFER_MEDIUM equ 2000h
        NSWF_DONT_TRAVERSE_STREAM_JUNCTIONS equ 4000h
        NSWF_ANY_IMPLIES_ALL equ 8000h

        DEFINE_ENUM_FLAG_OPERATORS(NAMESPACEWALKFLAG)
        externdef IID_INamespaceWalk:IID
        ;[...]
        COM_INTERFACE_BEG INamespaceWalk, IUnknown, <57ced8a7-3f4a-432c-9350-30f24483f74f>
          COM_MTD_STD Walk, ptr IUnknown, DWORD, SDWORD, ptr INamespaceWalkCB
          COM_MTD_STD GetIDArrayResult, ptr UINT, ptr ptr PIDLIST_ABSOLUTE
        COM_INTERFACE_END
      endif
    endif
    FreeIDListArray proto WIN_STD_CALL_CONV :ptr PIDLIST_RELATIVE, :UINT
    ;[...]
    FreeIDListArrayFull equ <FreeIDListArray>
    FreeIDListArrayChild equ <FreeIDListArray>
    @PackPush 8
    BANDSITEINFO struct @Align
      dwMask DWORD ?
      dwState DWORD ?
      dwStyle DWORD ?
    BANDSITEINFO ends
    tagBANDSITEINFO typedef BANDSITEINFO
    @PackPop
    tagBANDSITECID typedef SDWORD
    BSID_BANDADDED equ 0
    BSID_BANDREMOVED equ (BSID_BANDADDED + 1)

    BSIM_STATE equ 00000001h
    BSIM_STYLE equ 00000002h
    BSSF_VISIBLE equ 00000001h
    BSSF_NOTITLE equ 00000002h
    BSSF_UNDELETEABLE equ 00001000h
    BSIS_AUTOGRIPPER equ 00000000h
    BSIS_NOGRIPPER equ 00000001h
    BSIS_ALWAYSGRIPPER equ 00000002h
    BSIS_LEFTALIGN equ 00000004h
    BSIS_SINGLECLICK equ 00000008h
    BSIS_NOCONTEXTMENU equ 00000010h
    BSIS_NODROPTARGET equ 00000020h
    BSIS_NOCAPTION equ 00000040h
    BSIS_PREFERNOLINEBREAK equ 00000080h
    BSIS_LOCKED equ 00000100h
    if (_WIN32_IE ge _WIN32_IE_IE70)
      BSIS_PRESERVEORDERDURINGLAYOUT equ 00000200h
      BSIS_FIXEDORDER equ 00000400h
    endif
    SID_SBandSite equ <IID_IBandSite>
    CGID_BandSite equ <IID_IBandSite>
    externdef __MIDL_itf_shobjidl_core_0000_0093_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0093_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IBandSite_INTERFACE_DEFINED__
      __IBandSite_INTERFACE_DEFINED__ equ <>
      externdef IID_IBandSite:IID
      ;[...]
      COM_INTERFACE_BEG IBandSite, IUnknown, <4CF504B0-DE96-11D0-8B3F-00A0C911E8E5>
        COM_MTD_STD AddBand, ptr IUnknown
        COM_MTD_STD EnumBands, UINT, ptr DWORD
        COM_MTD_STD QueryBand, DWORD, ptr ptr IDeskBand, ptr DWORD, LPWSTR, SDWORD
        COM_MTD_STD SetBandState, DWORD, DWORD, DWORD
        COM_MTD_STD RemoveBand, DWORD
        COM_MTD_STD GetBandObject, DWORD, REFIID, ptr ptr
        COM_MTD_STD SetBandSiteInfo, ptr BANDSITEINFO
        COM_MTD_STD GetBandSiteInfo, ptr BANDSITEINFO
      COM_INTERFACE_END
      @ProtoOnce IBandSite_RemoteQueryBand_Proxy, <WIN_STD_CALL_CONV :ptr IBandSite, :DWORD, :ptr ptr IDeskBand, :ptr DWORD, :LPWSTR, :SDWORD>
      @ProtoOnce IBandSite_RemoteQueryBand_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
    if (NTDDI_VERSION ge NTDDI_WINXP)
      externdef __MIDL_itf_shobjidl_core_0000_0094_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0094_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IModalWindow_INTERFACE_DEFINED__
        __IModalWindow_INTERFACE_DEFINED__ equ <>
        externdef IID_IModalWindow:IID
        ;[...]
        COM_INTERFACE_BEG IModalWindow, IUnknown, <b4db1657-70d7-485e-8e3e-6fcb5a5c1802>
          COM_MTD_STD Show, HWND
        COM_INTERFACE_END
        @ProtoOnce IModalWindow_RemoteShow_Proxy, <WIN_STD_CALL_CONV :ptr IModalWindow, :HWND>
        @ProtoOnce IModalWindow_RemoteShow_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      endif
    endif
    externdef __MIDL_itf_shobjidl_core_0000_0095_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0095_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IContextMenuSite_INTERFACE_DEFINED__
      __IContextMenuSite_INTERFACE_DEFINED__ equ <>
      externdef IID_IContextMenuSite:IID
      ;[...]
      COM_INTERFACE_BEG IContextMenuSite, IUnknown, <0811AEBE-0B87-4C54-9E72-548CF649016B>
        COM_MTD_STD DoContextMenuPopup, ptr IUnknown, UINT, POINT
      COM_INTERFACE_END
    endif
    if (NTDDI_VERSION ge NTDDI_WINXP) or (_WIN32_IE ge _WIN32_IE_IE70)
      if (NTDDI_VERSION ge NTDDI_WINXP)
        externdef __MIDL_itf_shobjidl_core_0000_0096_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_shobjidl_core_0000_0096_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IMenuBand_INTERFACE_DEFINED__
          __IMenuBand_INTERFACE_DEFINED__ equ <>
          tagMENUBANDHANDLERCID typedef SDWORD
          MBHANDCID_PIDLSELECT equ 0

          externdef IID_IMenuBand:IID
          ;[...]
          COM_INTERFACE_BEG IMenuBand, IUnknown, <568804CD-CBD7-11d0-9816-00C04FD91972>
            COM_MTD_STD IsMenuMessage, ptr MSG
            COM_MTD_STD TranslateMenuMessage, ptr MSG, ptr LRESULT
          COM_INTERFACE_END
        endif
        ifndef __IRegTreeItem_INTERFACE_DEFINED__
          __IRegTreeItem_INTERFACE_DEFINED__ equ <>
          externdef IID_IRegTreeItem:IID
          ;[...]
          COM_INTERFACE_BEG IRegTreeItem, IUnknown, <A9521922-0812-4d44-9EC3-7FD38C726F3D>
            COM_MTD_STD GetCheckState, ptr BOOL
            COM_MTD_STD SetCheckState, BOOL
          COM_INTERFACE_END
        endif
      endif
    endif
    if (_WIN32_IE ge _WIN32_IE_IE60)
      externdef __MIDL_itf_shobjidl_core_0000_0098_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0098_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IDeskBar_INTERFACE_DEFINED__
        __IDeskBar_INTERFACE_DEFINED__ equ <>
        externdef IID_IDeskBar:IID
        ;[...]
        COM_INTERFACE_BEG IDeskBar, IOleWindow, <EB0FE173-1A3A-11D0-89B3-00A0C90A90AC>
          COM_MTD_STD SetClient, ptr IUnknown
          COM_MTD_STD GetClient, ptr ptr IUnknown
          COM_MTD_STD OnPosRectChangeDB, ptr RECT
        COM_INTERFACE_END
      endif
      ifndef __IMenuPopup_INTERFACE_DEFINED__
        __IMenuPopup_INTERFACE_DEFINED__ equ <>
        tagMENUPOPUPSELECT typedef SDWORD
        MPOS_EXECUTE equ 0
        MPOS_FULLCANCEL equ (MPOS_EXECUTE + 1)
        MPOS_CANCELLEVEL equ (MPOS_FULLCANCEL + 1)
        MPOS_SELECTLEFT equ (MPOS_CANCELLEVEL + 1)
        MPOS_SELECTRIGHT equ (MPOS_SELECTLEFT + 1)
        MPOS_CHILDTRACKING equ (MPOS_SELECTRIGHT + 1)

        tagMENUPOPUPPOPUPFLAGS typedef SDWORD
        MPPF_SETFOCUS equ 1h
        MPPF_INITIALSELECT equ 2h
        MPPF_NOANIMATE equ 4h
        MPPF_KEYBOARD equ 10h
        MPPF_REPOSITION equ 20h
        MPPF_FORCEZORDER equ 40h
        MPPF_FINALSELECT equ 80h
        MPPF_TOP equ 20000000h
        MPPF_LEFT equ 40000000h
        MPPF_RIGHT equ 60000000h
        MPPF_BOTTOM equ 80000000h
        MPPF_POS_MASK equ 0e0000000h
        MPPF_ALIGN_LEFT equ 2000000h
        MPPF_ALIGN_RIGHT equ 4000000h

        MP_POPUPFLAGS typedef SDWORD
        externdef IID_IMenuPopup:IID
        ;[...]
        COM_INTERFACE_BEG IMenuPopup, IDeskBar, <D1E7AFEB-6A2E-11d0-8C78-00C04FD918B4>
          COM_MTD_STD Popup, ptr POINTL, ptr RECTL, MP_POPUPFLAGS
          COM_MTD_STD OnSelect, DWORD
          COM_MTD_STD SetSubMenu, ptr IMenuPopup, BOOL
        COM_INTERFACE_END
      endif
    endif
    if (NTDDI_VERSION ge NTDDI_VISTA)
      FILE_USAGE_TYPE typedef SDWORD
      FUT_PLAYING equ 0
      FUT_EDITING equ (FUT_PLAYING + 1)
      FUT_GENERIC equ (FUT_EDITING + 1)

      OF_CAP_CANSWITCHTO equ 0001h
      OF_CAP_CANCLOSE equ 0002h
      externdef __MIDL_itf_shobjidl_core_0000_0100_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0100_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IFileIsInUse_INTERFACE_DEFINED__
        __IFileIsInUse_INTERFACE_DEFINED__ equ <>
        externdef IID_IFileIsInUse:IID
        ;[...]
        COM_INTERFACE_BEG IFileIsInUse, IUnknown, <64a1cbf0-3a1a-4461-9158-376969693950>
          COM_MTD_STD GetAppName, ptr LPWSTR
          COM_MTD_STD GetUsage, ptr FILE_USAGE_TYPE
          COM_MTD_STD GetCapabilities, ptr DWORD
          COM_MTD_STD GetSwitchToHWND, ptr HWND
          COM_MTD_STD CloseFile
        COM_INTERFACE_END
      endif
      FDE_OVERWRITE_RESPONSE typedef SDWORD
      FDEOR_DEFAULT equ 0
      FDEOR_ACCEPT equ 1
      FDEOR_REFUSE equ 2

      FDE_SHAREVIOLATION_RESPONSE typedef SDWORD
      FDESVR_DEFAULT equ 0
      FDESVR_ACCEPT equ 1
      FDESVR_REFUSE equ 2

      FDAP typedef SDWORD
      FDAP_BOTTOM equ 0
      FDAP_TOP equ 1

      externdef __MIDL_itf_shobjidl_core_0000_0101_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0101_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IFileDialogEvents_INTERFACE_DEFINED__
        __IFileDialogEvents_INTERFACE_DEFINED__ equ <>
        externdef IID_IFileDialogEvents:IID
        ;[...]
        COM_INTERFACE_BEG IFileDialogEvents, IUnknown, <973510db-7d7f-452b-8975-74a85828d354>
          COM_MTD_STD OnFileOk, ptr IFileDialog
          COM_MTD_STD OnFolderChanging, ptr IFileDialog, ptr IShellItem
          COM_MTD_STD OnFolderChange, ptr IFileDialog
          COM_MTD_STD OnSelectionChange, ptr IFileDialog
          COM_MTD_STD OnShareViolation, ptr IFileDialog, ptr IShellItem, ptr FDE_SHAREVIOLATION_RESPONSE
          COM_MTD_STD OnTypeChange, ptr IFileDialog
          COM_MTD_STD OnOverwrite, ptr IFileDialog, ptr IShellItem, ptr FDE_OVERWRITE_RESPONSE
        COM_INTERFACE_END
      endif
      externdef __MIDL_itf_shobjidl_core_0000_0102_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0102_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IFileDialog_INTERFACE_DEFINED__
        __IFileDialog_INTERFACE_DEFINED__ equ <>
        _FILEOPENDIALOGOPTIONS typedef SDWORD
        FOS_OVERWRITEPROMPT equ 2h
        FOS_STRICTFILETYPES equ 4h
        FOS_NOCHANGEDIR equ 8h
        FOS_PICKFOLDERS equ 20h
        FOS_FORCEFILESYSTEM equ 40h
        FOS_ALLNONSTORAGEITEMS equ 80h
        FOS_NOVALIDATE equ 100h
        FOS_ALLOWMULTISELECT equ 200h
        FOS_PATHMUSTEXIST equ 800h
        FOS_FILEMUSTEXIST equ 1000h
        FOS_CREATEPROMPT equ 2000h
        FOS_SHAREAWARE equ 4000h
        FOS_NOREADONLYRETURN equ 8000h
        FOS_NOTESTFILECREATE equ 10000h
        FOS_HIDEMRUPLACES equ 20000h
        FOS_HIDEPINNEDPLACES equ 40000h
        FOS_NODEREFERENCELINKS equ 100000h
        FOS_OKBUTTONNEEDSINTERACTION equ 200000h
        FOS_DONTADDTORECENT equ 2000000h
        FOS_FORCESHOWHIDDEN equ 10000000h
        FOS_DEFAULTNOMINIMODE equ 20000000h
        FOS_FORCEPREVIEWPANEON equ 40000000h
        FOS_SUPPORTSTREAMABLEITEMS equ 80000000h

        FILEOPENDIALOGOPTIONS typedef DWORD
        externdef IID_IFileDialog:IID
        ;[...]
        COM_INTERFACE_BEG IFileDialog, IModalWindow, <42f85136-db7e-439c-85f1-e4075d135fc8>
          COM_MTD_STD SetFileTypes, UINT, ptr COMDLG_FILTERSPEC
          COM_MTD_STD SetFileTypeIndex, UINT
          COM_MTD_STD GetFileTypeIndex, ptr UINT
          COM_MTD_STD Advise, ptr IFileDialogEvents, ptr DWORD
          COM_MTD_STD Unadvise, DWORD
          COM_MTD_STD SetOptions, FILEOPENDIALOGOPTIONS
          COM_MTD_STD GetOptions, ptr FILEOPENDIALOGOPTIONS
          COM_MTD_STD SetDefaultFolder, ptr IShellItem
          COM_MTD_STD SetFolder, ptr IShellItem
          COM_MTD_STD GetFolder, ptr ptr IShellItem
          COM_MTD_STD GetCurrentSelection, ptr ptr IShellItem
          COM_MTD_STD SetFileName, LPCWSTR
          COM_MTD_STD GetFileName, ptr LPWSTR
          COM_MTD_STD SetTitle, LPCWSTR
          COM_MTD_STD SetOkButtonLabel, LPCWSTR
          COM_MTD_STD SetFileNameLabel, LPCWSTR
          COM_MTD_STD GetResult, ptr ptr IShellItem
          COM_MTD_STD AddPlace, ptr IShellItem, FDAP
          COM_MTD_STD SetDefaultExtension, LPCWSTR
          COM_MTD_STD Close, HRESULT
          COM_MTD_STD SetClientGuid, REFGUID
          COM_MTD_STD ClearClientData
          COM_MTD_STD SetFilter, ptr IShellItemFilter
        COM_INTERFACE_END
      endif
      ifndef __IFileSaveDialog_INTERFACE_DEFINED__
        __IFileSaveDialog_INTERFACE_DEFINED__ equ <>
        externdef IID_IFileSaveDialog:IID
        ;[...]
        COM_INTERFACE_BEG IFileSaveDialog, IFileDialog, <84bccd23-5fde-4cdb-aea4-af64b83d78ab>
          COM_MTD_STD SetSaveAsItem, ptr IShellItem
          COM_MTD_STD SetProperties, ptr IPropertyStore
          COM_MTD_STD SetCollectedProperties, ptr IPropertyDescriptionList, BOOL
          COM_MTD_STD GetProperties, ptr ptr IPropertyStore
          COM_MTD_STD ApplyProperties, ptr IShellItem, ptr IPropertyStore, HWND, ptr IFileOperationProgressSink
        COM_INTERFACE_END
      endif
      ifndef __IFileOpenDialog_INTERFACE_DEFINED__
        __IFileOpenDialog_INTERFACE_DEFINED__ equ <>
        externdef IID_IFileOpenDialog:IID
        ;[...]
        COM_INTERFACE_BEG IFileOpenDialog, IFileDialog, <d57c7288-d4ad-4768-be02-9d969532d960>
          COM_MTD_STD GetResults, ptr ptr IShellItemArray
          COM_MTD_STD GetSelectedItems, ptr ptr IShellItemArray
        COM_INTERFACE_END
      endif
      CDCONTROLSTATEF typedef SDWORD
      CDCS_INACTIVE equ 0
      CDCS_ENABLED equ 1h
      CDCS_VISIBLE equ 2h
      CDCS_ENABLEDVISIBLE equ 3h

      DEFINE_ENUM_FLAG_OPERATORS(CDCONTROLSTATEF)
      externdef __MIDL_itf_shobjidl_core_0000_0105_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0105_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IFileDialogCustomize_INTERFACE_DEFINED__
        __IFileDialogCustomize_INTERFACE_DEFINED__ equ <>
        externdef IID_IFileDialogCustomize:IID
        ;[...]
        COM_INTERFACE_BEG IFileDialogCustomize, IUnknown, <e6fdd21a-163f-4975-9c8c-a69f1ba37034>
          COM_MTD_STD EnableOpenDropDown, DWORD
          COM_MTD_STD AddMenu, DWORD, LPCWSTR
          COM_MTD_STD AddPushButton, DWORD, LPCWSTR
          COM_MTD_STD AddComboBox, DWORD
          COM_MTD_STD AddRadioButtonList, DWORD
          COM_MTD_STD AddCheckButton, DWORD, LPCWSTR, BOOL
          COM_MTD_STD AddEditBox, DWORD, LPCWSTR
          COM_MTD_STD AddSeparator, DWORD
          COM_MTD_STD AddText, DWORD, LPCWSTR
          COM_MTD_STD SetControlLabel, DWORD, LPCWSTR
          COM_MTD_STD GetControlState, DWORD, ptr CDCONTROLSTATEF
          COM_MTD_STD SetControlState, DWORD, CDCONTROLSTATEF
          COM_MTD_STD GetEditBoxText, DWORD, ptr ptr WCHAR
          COM_MTD_STD SetEditBoxText, DWORD, LPCWSTR
          COM_MTD_STD GetCheckButtonState, DWORD, ptr BOOL
          COM_MTD_STD SetCheckButtonState, DWORD, BOOL
          COM_MTD_STD AddControlItem, DWORD, DWORD, LPCWSTR
          COM_MTD_STD RemoveControlItem, DWORD, DWORD
          COM_MTD_STD RemoveAllControlItems, DWORD
          COM_MTD_STD GetControlItemState, DWORD, DWORD, ptr CDCONTROLSTATEF
          COM_MTD_STD SetControlItemState, DWORD, DWORD, CDCONTROLSTATEF
          COM_MTD_STD GetSelectedControlItem, DWORD, ptr DWORD
          COM_MTD_STD SetSelectedControlItem, DWORD, DWORD
          COM_MTD_STD StartVisualGroup, DWORD, LPCWSTR
          COM_MTD_STD EndVisualGroup
          COM_MTD_STD MakeProminent, DWORD
          COM_MTD_STD SetControlItemText, DWORD, DWORD, LPCWSTR
        COM_INTERFACE_END
      endif
      ASSOCIATIONLEVEL typedef SDWORD
      AL_MACHINE equ 0
      AL_EFFECTIVE equ (AL_MACHINE + 1)
      AL_USER equ (AL_EFFECTIVE + 1)

      ASSOCIATIONTYPE typedef SDWORD
      AT_FILEEXTENSION equ 0
      AT_URLPROTOCOL equ (AT_FILEEXTENSION + 1)
      AT_STARTMENUCLIENT equ (AT_URLPROTOCOL + 1)
      AT_MIMETYPE equ (AT_STARTMENUCLIENT + 1)

      externdef __MIDL_itf_shobjidl_core_0000_0106_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0106_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IApplicationAssociationRegistration_INTERFACE_DEFINED__
        __IApplicationAssociationRegistration_INTERFACE_DEFINED__ equ <>
        externdef IID_IApplicationAssociationRegistration:IID
        ;[...]
        COM_INTERFACE_BEG IApplicationAssociationRegistration, IUnknown, <4e530b0a-e611-4c77-a3ac-9031d022281b>
          COM_MTD_STD QueryCurrentDefault, LPCWSTR, ASSOCIATIONTYPE, ASSOCIATIONLEVEL, ptr LPWSTR
          COM_MTD_STD QueryAppIsDefault, LPCWSTR, ASSOCIATIONTYPE, ASSOCIATIONLEVEL, LPCWSTR, ptr BOOL
          COM_MTD_STD QueryAppIsDefaultAll, ASSOCIATIONLEVEL, LPCWSTR, ptr BOOL
          COM_MTD_STD SetAppAsDefault, LPCWSTR, LPCWSTR, ASSOCIATIONTYPE
          COM_MTD_STD SetAppAsDefaultAll, LPCWSTR
          COM_MTD_STD ClearUserAssociations
        COM_INTERFACE_END
      endif
      @DefProto DllImport, SHCreateAssociationRegistration, WIN_STD_CALL_CONV,, <:REFIID, :ptr ptr>, 8
    endif
    @PackPush 1
    DELEGATEITEMID struct @Align
      cbSize WORD ?
      wOuter WORD ?
      cbInner WORD ?
      rgb BYTE 1 dup (?)
    DELEGATEITEMID ends
    @PackPop
    PCDELEGATEITEMID typedef ptr DELEGATEITEMID
    PDELEGATEITEMID typedef ptr DELEGATEITEMID
    externdef __MIDL_itf_shobjidl_core_0000_0107_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0107_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IDelegateFolder_INTERFACE_DEFINED__
      __IDelegateFolder_INTERFACE_DEFINED__ equ <>
      externdef IID_IDelegateFolder:IID
      ;[...]
      COM_INTERFACE_BEG IDelegateFolder, IUnknown, <ADD8BA80-002B-11D0-8F0F-00C04FD7D062>
        COM_MTD_STD SetItemAlloc, ptr IMalloc
      COM_INTERFACE_END
    endif
    if (_WIN32_IE ge _WIN32_IE_IE60)
      externdef __MIDL_itf_shobjidl_core_0000_0108_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0108_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IBrowserFrameOptions_INTERFACE_DEFINED__
        __IBrowserFrameOptions_INTERFACE_DEFINED__ equ <>
        LPBROWSERFRAMEOPTIONS typedef ptr IBrowserFrameOptions
        _BROWSERFRAMEOPTIONS typedef SDWORD
        BFO_NONE equ 0
        BFO_BROWSER_PERSIST_SETTINGS equ 1h
        BFO_RENAME_FOLDER_OPTIONS_TOINTERNET equ 2h
        BFO_BOTH_OPTIONS equ 4h
        BIF_PREFER_INTERNET_SHORTCUT equ 8h
        BFO_BROWSE_NO_IN_NEW_PROCESS equ 10h
        BFO_ENABLE_HYPERLINK_TRACKING equ 20h
        BFO_USE_IE_OFFLINE_SUPPORT equ 40h
        BFO_SUBSTITUE_INTERNET_START_PAGE equ 80h
        BFO_USE_IE_LOGOBANDING equ 100h
        BFO_ADD_IE_TOCAPTIONBAR equ 200h
        BFO_USE_DIALUP_REF equ 400h
        BFO_USE_IE_TOOLBAR equ 800h
        BFO_NO_PARENT_FOLDER_SUPPORT equ 1000h
        BFO_NO_REOPEN_NEXT_RESTART equ 2000h
        BFO_GO_HOME_PAGE equ 4000h
        BFO_PREFER_IEPROCESS equ 8000h
        BFO_SHOW_NAVIGATION_CANCELLED equ 10000h
        BFO_USE_IE_STATUSBAR equ 20000h
        BFO_QUERY_ALL equ 0ffffffffh

        BROWSERFRAMEOPTIONS typedef DWORD
        externdef IID_IBrowserFrameOptions:IID
        ;[...]
        COM_INTERFACE_BEG IBrowserFrameOptions, IUnknown, <10DF43C8-1DBE-11d3-8B34-006097DF5BD4>
          COM_MTD_STD GetFrameOptions, BROWSERFRAMEOPTIONS, ptr BROWSERFRAMEOPTIONS
        COM_INTERFACE_END
      endif
    endif
    if (_WIN32_IE ge _WIN32_IE_IE60SP2)
      NWMF typedef SDWORD
      NWMF_UNLOADING equ 1h
      NWMF_USERINITED equ 2h
      NWMF_FIRST equ 4h
      NWMF_OVERRIDEKEY equ 8h
      NWMF_SHOWHELP equ 10h
      NWMF_HTMLDIALOG equ 20h
      NWMF_FROMDIALOGCHILD equ 40h
      NWMF_USERREQUESTED equ 80h
      NWMF_USERALLOWED equ 100h
      NWMF_FORCEWINDOW equ 10000h
      NWMF_FORCETAB equ 20000h
      NWMF_SUGGESTWINDOW equ 40000h
      NWMF_SUGGESTTAB equ 80000h
      NWMF_INACTIVETAB equ 100000h

      DEFINE_ENUM_FLAG_OPERATORS(NWMF)
      SID_SNewWindowManager equ <IID_INewWindowManager>
      externdef __MIDL_itf_shobjidl_core_0000_0109_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0109_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __INewWindowManager_INTERFACE_DEFINED__
        __INewWindowManager_INTERFACE_DEFINED__ equ <>
        externdef IID_INewWindowManager:IID
        ;[...]
        COM_INTERFACE_BEG INewWindowManager, IUnknown, <D2BC4C84-3F72-4a52-A604-7BCBF3982CBB>
          COM_MTD_STD EvaluateNewWindow, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, BOOL, DWORD, DWORD
        COM_INTERFACE_END
      endif
      ifndef __IAttachmentExecute_INTERFACE_DEFINED__
        __IAttachmentExecute_INTERFACE_DEFINED__ equ <>
        ATTACHMENT_PROMPT typedef SDWORD
        ATTACHMENT_PROMPT_NONE equ 0
        ATTACHMENT_PROMPT_SAVE equ 1h
        ATTACHMENT_PROMPT_EXEC equ 2h
        ATTACHMENT_PROMPT_EXEC_OR_SAVE equ 3h

        ATTACHMENT_ACTION typedef SDWORD
        ATTACHMENT_ACTION_CANCEL equ 0
        ATTACHMENT_ACTION_SAVE equ 1h
        ATTACHMENT_ACTION_EXEC equ 2h

        externdef IID_IAttachmentExecute:IID
        ;[...]
        COM_INTERFACE_BEG IAttachmentExecute, IUnknown, <73db1241-1e85-4581-8e4f-a81e1d0f8c57>
          COM_MTD_STD SetClientTitle, LPCWSTR
          COM_MTD_STD SetClientGuid, REFGUID
          COM_MTD_STD SetLocalPath, LPCWSTR
          COM_MTD_STD SetFileName, LPCWSTR
          COM_MTD_STD SetSource, LPCWSTR
          COM_MTD_STD SetReferrer, LPCWSTR
          COM_MTD_STD CheckPolicy
          COM_MTD_STD Prompt, HWND, ATTACHMENT_PROMPT, ptr ATTACHMENT_ACTION
          COM_MTD_STD Save
          COM_MTD_STD Execute, HWND, LPCWSTR, ptr HANDLE
          COM_MTD_STD SaveWithUI, HWND
          COM_MTD_STD ClearClientState
        COM_INTERFACE_END
      endif
    endif
    if (_WIN32_IE ge _WIN32_IE_IE60)
      @PackPush 8
      SMDATA struct @Align
        dwMask DWORD ?
        dwFlags DWORD ?
        hmenu HMENU ?
        hwnd HWND ?
        uId UINT ?
        uIdParent UINT ?
        uIdAncestor UINT ?
        punk POINTER ?
        pidlFolder PIDLIST_ABSOLUTE ?
        pidlItem PUITEMID_CHILD ?
        psf POINTER ?
        pvUserData POINTER ?
      SMDATA ends
      tagSMDATA typedef SMDATA
      LPSMDATA typedef ptr SMDATA
      SMDM_SHELLFOLDER equ 00000001h
      SMDM_HMENU equ 00000002h
      SMDM_TOOLBAR equ 00000004h
      SMINFO struct @Align
        dwMask DWORD ?
        dwType DWORD ?
        dwFlags DWORD ?
        iIcon SDWORD ?
      SMINFO ends
      tagSMINFO typedef SMINFO
      PSMINFO typedef ptr SMINFO
      SMCSHCHANGENOTIFYSTRUCT struct @Align
        lEvent SDWORD ?
        pidl1 PCIDLIST_ABSOLUTE ?
        pidl2 PCIDLIST_ABSOLUTE ?
      SMCSHCHANGENOTIFYSTRUCT ends
      SHCSCHANGENOTIFYSTRUCT typedef SMCSHCHANGENOTIFYSTRUCT
      PSMCSHCHANGENOTIFYSTRUCT typedef ptr SHCSCHANGENOTIFYSTRUCT
      @PackPop
      tagSMINFOMASK typedef SDWORD
      SMIM_TYPE equ 1h
      SMIM_FLAGS equ 2h
      SMIM_ICON equ 4h

      tagSMINFOTYPE typedef SDWORD
      SMIT_SEPARATOR equ 1h
      SMIT_STRING equ 2h

      tagSMINFOFLAGS typedef SDWORD
      SMIF_ICON equ 1h
      SMIF_ACCELERATOR equ 2h
      SMIF_DROPTARGET equ 4h
      SMIF_SUBMENU equ 8h
      SMIF_CHECKED equ 20h
      SMIF_DROPCASCADE equ 40h
      SMIF_HIDDEN equ 80h
      SMIF_DISABLED equ 100h
      SMIF_TRACKPOPUP equ 200h
      SMIF_DEMOTED equ 400h
      SMIF_ALTSTATE equ 800h
      SMIF_DRAGNDROP equ 1000h
      SMIF_NEW equ 2000h

      SMC_INITMENU equ 00000001h
      SMC_CREATE equ 00000002h
      SMC_EXITMENU equ 00000003h
      SMC_GETINFO equ 00000005h
      SMC_GETSFINFO equ 00000006h
      SMC_GETOBJECT equ 00000007h
      SMC_GETSFOBJECT equ 00000008h
      SMC_SFEXEC equ 00000009h
      SMC_SFSELECTITEM equ 0000000Ah
      SMC_REFRESH equ 00000010h
      SMC_DEMOTE equ 00000011h
      SMC_PROMOTE equ 00000012h
      SMC_DEFAULTICON equ 00000016h
      SMC_NEWITEM equ 00000017h
      SMC_CHEVRONEXPAND equ 00000019h
      SMC_DISPLAYCHEVRONTIP equ 0000002Ah
      SMC_SETSFOBJECT equ 0000002Dh
      SMC_SHCHANGENOTIFY equ 0000002Eh
      SMC_CHEVRONGETTIP equ 0000002Fh
      SMC_SFDDRESTRICTED equ 00000030h
      if (_WIN32_IE ge _WIN32_IE_IE70)
        SMC_SFEXEC_MIDDLE equ 00000031h
        SMC_GETAUTOEXPANDSTATE equ 00000041h
        SMC_AUTOEXPANDCHANGE equ 00000042h
        SMC_GETCONTEXTMENUMODIFIER equ 00000043h
        SMC_GETBKCONTEXTMENU equ 00000044h
        SMC_OPEN equ 00000045h
        SMAE_EXPANDED equ 00000001h
        SMAE_CONTRACTED equ 00000002h
        SMAE_USER equ 00000004h
        SMAE_VALID equ 00000007h
      endif
      externdef __MIDL_itf_shobjidl_core_0000_0111_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0111_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IShellMenuCallback_INTERFACE_DEFINED__
        __IShellMenuCallback_INTERFACE_DEFINED__ equ <>
        externdef IID_IShellMenuCallback:IID
        ;[...]
        COM_INTERFACE_BEG IShellMenuCallback, IUnknown, <4CA300A1-9B8D-11d1-8B22-00C04FD918D0>
          COM_MTD_STD CallbackSM, LPSMDATA, UINT, WPARAM, LPARAM
        COM_INTERFACE_END
      endif
      SMINIT_DEFAULT equ 00000000h
      SMINIT_RESTRICT_DRAGDROP equ 00000002h
      SMINIT_TOPLEVEL equ 00000004h
      SMINIT_CACHED equ 00000010h
      if (_WIN32_IE ge _WIN32_IE_IE70)
        SMINIT_AUTOEXPAND equ 00000100h
        SMINIT_AUTOTOOLTIP equ 00000200h
        SMINIT_DROPONCONTAINER equ 00000400h
      endif
      SMINIT_VERTICAL equ 10000000h
      SMINIT_HORIZONTAL equ 20000000h
      ANCESTORDEFAULT equ -1
      SMSET_TOP equ 10000000h
      SMSET_BOTTOM equ 20000000h
      SMSET_DONTOWN equ 00000001h
      SMINV_REFRESH equ 00000001h
      SMINV_ID equ 00000008h
      externdef __MIDL_itf_shobjidl_core_0000_0112_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0112_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IShellMenu_INTERFACE_DEFINED__
        __IShellMenu_INTERFACE_DEFINED__ equ <>
        externdef IID_IShellMenu:IID
        ;[...]
        COM_INTERFACE_BEG IShellMenu, IUnknown, <EE1F7637-E138-11d1-8379-00C04FD918D0>
          COM_MTD_STD Initialize, ptr IShellMenuCallback, UINT, UINT, DWORD
          COM_MTD_STD GetMenuInfo, ptr ptr IShellMenuCallback, ptr UINT, ptr UINT, ptr DWORD
          COM_MTD_STD SetShellFolder, ptr IShellFolder, PCIDLIST_ABSOLUTE, HKEY, DWORD
          COM_MTD_STD GetShellFolder, ptr DWORD, ptr PIDLIST_ABSOLUTE, REFIID, ptr ptr
          COM_MTD_STD SetMenu, HMENU, HWND, DWORD
          COM_MTD_STD GetMenu, ptr HMENU, ptr HWND, ptr DWORD
          COM_MTD_STD InvalidateItem, LPSMDATA, DWORD
          COM_MTD_STD GetState, LPSMDATA
          COM_MTD_STD SetMenuToolbar, ptr IUnknown, DWORD
        COM_INTERFACE_END
      endif
    endif
    if (NTDDI_VERSION ge NTDDI_VISTA)
      KF_CATEGORY typedef SDWORD
      KF_CATEGORY_VIRTUAL equ 1
      KF_CATEGORY_FIXED equ 2
      KF_CATEGORY_COMMON equ 3
      KF_CATEGORY_PERUSER equ 4

      _KF_DEFINITION_FLAGS typedef SDWORD
      KFDF_LOCAL_REDIRECT_ONLY equ 2h
      KFDF_ROAMABLE equ 4h
      KFDF_PRECREATE equ 8h
      KFDF_STREAM equ 10h
      KFDF_PUBLISHEXPANDEDPATH equ 20h
      KFDF_NO_REDIRECT_UI equ 40h

      KF_DEFINITION_FLAGS typedef DWORD
      _KF_REDIRECT_FLAGS typedef SDWORD
      KF_REDIRECT_USER_EXCLUSIVE equ 1h
      KF_REDIRECT_COPY_SOURCE_DACL equ 2h
      KF_REDIRECT_OWNER_USER equ 4h
      KF_REDIRECT_SET_OWNER_EXPLICIT equ 8h
      KF_REDIRECT_CHECK_ONLY equ 10h
      KF_REDIRECT_WITH_UI equ 20h
      KF_REDIRECT_UNPIN equ 40h
      KF_REDIRECT_PIN equ 80h
      KF_REDIRECT_COPY_CONTENTS equ 200h
      KF_REDIRECT_DEL_SOURCE_CONTENTS equ 400h
      KF_REDIRECT_EXCLUDE_ALL_KNOWN_SUBFOLDERS equ 800h

      KF_REDIRECT_FLAGS typedef DWORD
      _KF_REDIRECTION_CAPABILITIES typedef SDWORD
      KF_REDIRECTION_CAPABILITIES_ALLOW_ALL equ 0ffh
      KF_REDIRECTION_CAPABILITIES_REDIRECTABLE equ 1h
      KF_REDIRECTION_CAPABILITIES_DENY_ALL equ 0fff00h
      KF_REDIRECTION_CAPABILITIES_DENY_POLICY_REDIRECTED equ 100h
      KF_REDIRECTION_CAPABILITIES_DENY_POLICY equ 200h
      KF_REDIRECTION_CAPABILITIES_DENY_PERMISSIONS equ 400h

      KF_REDIRECTION_CAPABILITIES typedef DWORD
      KNOWNFOLDER_DEFINITION struct @Align
        category KF_CATEGORY ?
        pszName LPWSTR ?
        pszDescription LPWSTR ?
        fidParent KNOWNFOLDERID <>
        pszRelativePath LPWSTR ?
        pszParsingName LPWSTR ?
        pszTooltip LPWSTR ?
        pszLocalizedName LPWSTR ?
        pszIcon LPWSTR ?
        pszSecurity LPWSTR ?
        dwAttributes DWORD ?
        kfdFlags KF_DEFINITION_FLAGS ?
        ftidType FOLDERTYPEID <>
      KNOWNFOLDER_DEFINITION ends
      externdef __MIDL_itf_shobjidl_core_0000_0113_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0113_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IKnownFolder_INTERFACE_DEFINED__
        __IKnownFolder_INTERFACE_DEFINED__ equ <>
        externdef IID_IKnownFolder:IID
        ;[...]
        COM_INTERFACE_BEG IKnownFolder, IUnknown, <3AA7AF7E-9B36-420c-A8E3-F77D4674A488>
          COM_MTD_STD GetId, ptr KNOWNFOLDERID
          COM_MTD_STD GetCategory, ptr KF_CATEGORY
          COM_MTD_STD GetShellItem, DWORD, REFIID, ptr ptr
          COM_MTD_STD GetPath, DWORD, ptr LPWSTR
          COM_MTD_STD SetPath, DWORD, LPCWSTR
          COM_MTD_STD GetIDList, DWORD, ptr PIDLIST_ABSOLUTE
          COM_MTD_STD GetFolderType, ptr FOLDERTYPEID
          COM_MTD_STD GetRedirectionCapabilities, ptr KF_REDIRECTION_CAPABILITIES
          COM_MTD_STD GetFolderDefinition, ptr KNOWNFOLDER_DEFINITION
        COM_INTERFACE_END
      endif
      ifndef __IKnownFolderManager_INTERFACE_DEFINED__
        __IKnownFolderManager_INTERFACE_DEFINED__ equ <>
        FFFP_MODE typedef SDWORD
        FFFP_EXACTMATCH equ 0
        FFFP_NEARESTPARENTMATCH equ (FFFP_EXACTMATCH + 1)

        externdef IID_IKnownFolderManager:IID
        ;[...]
        COM_INTERFACE_BEG IKnownFolderManager, IUnknown, <8BE2D872-86AA-4d47-B776-32CCA40C7018>
          COM_MTD_STD FolderIdFromCsidl, SDWORD, ptr KNOWNFOLDERID
          COM_MTD_STD FolderIdToCsidl, REFKNOWNFOLDERID, ptr SDWORD
          COM_MTD_STD GetFolderIds, ptr ptr KNOWNFOLDERID, ptr UINT
          COM_MTD_STD GetFolder, REFKNOWNFOLDERID, ptr ptr IKnownFolder
          COM_MTD_STD GetFolderByName, LPCWSTR, ptr ptr IKnownFolder
          COM_MTD_STD RegisterFolder, REFKNOWNFOLDERID, ptr KNOWNFOLDER_DEFINITION
          COM_MTD_STD UnregisterFolder, REFKNOWNFOLDERID
          COM_MTD_STD FindFolderFromPath, LPCWSTR, FFFP_MODE, ptr ptr IKnownFolder
          COM_MTD_STD FindFolderFromIDList, PCIDLIST_ABSOLUTE, ptr ptr IKnownFolder
          COM_MTD_STD Redirect, REFKNOWNFOLDERID, HWND, KF_REDIRECT_FLAGS, LPCWSTR, UINT, ptr KNOWNFOLDERID, ptr LPWSTR
        COM_INTERFACE_END
        @ProtoOnce IKnownFolderManager_RemoteRedirect_Proxy, <WIN_STD_CALL_CONV :ptr IKnownFolderManager, :REFKNOWNFOLDERID, :HWND, :KF_REDIRECT_FLAGS, :LPCWSTR, :UINT, :ptr GUID, :ptr LPWSTR>
        @ProtoOnce IKnownFolderManager_RemoteRedirect_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
      endif
      FreeKnownFolderDefinitionFields proto WIN_STD_CALL_CONV :ptr KNOWNFOLDER_DEFINITION
      SHARE_ROLE typedef SDWORD
      SHARE_ROLE_INVALID equ -1
      SHARE_ROLE_READER equ 0
      SHARE_ROLE_CONTRIBUTOR equ 1
      SHARE_ROLE_CO_OWNER equ 2
      SHARE_ROLE_OWNER equ 3
      SHARE_ROLE_CUSTOM equ 4
      SHARE_ROLE_MIXED equ 5

      DEF_SHARE_ID typedef SDWORD
      DEFSHAREID_USERS equ 1
      DEFSHAREID_PUBLIC equ 2

      externdef __MIDL_itf_shobjidl_core_0000_0115_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0115_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __ISharingConfigurationManager_INTERFACE_DEFINED__
        __ISharingConfigurationManager_INTERFACE_DEFINED__ equ <>
        externdef IID_ISharingConfigurationManager:IID
        ;[...]
        COM_INTERFACE_BEG ISharingConfigurationManager, IUnknown, <B4CD448A-9C86-4466-9201-2E62105B87AE>
          COM_MTD_STD CreateShare, DEF_SHARE_ID, SHARE_ROLE
          COM_MTD_STD DeleteShare, DEF_SHARE_ID
          COM_MTD_STD ShareExists, DEF_SHARE_ID
          COM_MTD_STD GetSharePermissions, DEF_SHARE_ID, ptr SHARE_ROLE
          COM_MTD_STD SharePrinters
          COM_MTD_STD StopSharingPrinters
          COM_MTD_STD ArePrintersShared
        COM_INTERFACE_END
      endif
    endif
    if (NTDDI_VERSION ge NTDDI_VISTA)
      externdef __MIDL_itf_shobjidl_core_0000_0116_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0116_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IRelatedItem_INTERFACE_DEFINED__
        __IRelatedItem_INTERFACE_DEFINED__ equ <>
        externdef IID_IRelatedItem:IID
        ;[...]
        COM_INTERFACE_BEG IRelatedItem, IUnknown, <a73ce67a-8ab1-44f1-8d43-d2fcbf6b1cd0>
          COM_MTD_STD GetItemIDList, ptr PIDLIST_ABSOLUTE
          COM_MTD_STD GetItem, ptr ptr IShellItem
        COM_INTERFACE_END
      endif
      ifndef __IIdentityName_INTERFACE_DEFINED__
        __IIdentityName_INTERFACE_DEFINED__ equ <>
        externdef IID_IIdentityName:IID
        ;[...]
        COM_INTERFACE_BEG IIdentityName, IRelatedItem, <7d903fca-d6f9-4810-8332-946c0177e247>
        COM_INTERFACE_END
      endif
      ifndef __IDelegateItem_INTERFACE_DEFINED__
        __IDelegateItem_INTERFACE_DEFINED__ equ <>
        externdef IID_IDelegateItem:IID
        ;[...]
        COM_INTERFACE_BEG IDelegateItem, IRelatedItem, <3c5a1c94-c951-4cb7-bb6d-3b93f30cce93>
        COM_INTERFACE_END
      endif
      ifndef __ICurrentItem_INTERFACE_DEFINED__
        __ICurrentItem_INTERFACE_DEFINED__ equ <>
        externdef IID_ICurrentItem:IID
        ;[...]
        COM_INTERFACE_BEG ICurrentItem, IRelatedItem, <240a7174-d653-4a1d-a6d3-d4943cfbfe3d>
        COM_INTERFACE_END
      endif
      ifndef __ITransferMediumItem_INTERFACE_DEFINED__
        __ITransferMediumItem_INTERFACE_DEFINED__ equ <>
        externdef IID_ITransferMediumItem:IID
        ;[...]
        COM_INTERFACE_BEG ITransferMediumItem, IRelatedItem, <77f295d5-2d6f-4e19-b8ae-322f3e721ab5>
        COM_INTERFACE_END
      endif
      ifndef __IDisplayItem_INTERFACE_DEFINED__
        __IDisplayItem_INTERFACE_DEFINED__ equ <>
        externdef IID_IDisplayItem:IID
        ;[...]
        COM_INTERFACE_BEG IDisplayItem, IRelatedItem, <c6fd5997-9f6b-4888-8703-94e80e8cde3f>
        COM_INTERFACE_END
      endif
      ifndef __IViewStateIdentityItem_INTERFACE_DEFINED__
        __IViewStateIdentityItem_INTERFACE_DEFINED__ equ <>
        externdef IID_IViewStateIdentityItem:IID
        ;[...]
        COM_INTERFACE_BEG IViewStateIdentityItem, IRelatedItem, <9D264146-A94F-4195-9F9F-3BB12CE0C955>
        COM_INTERFACE_END
      endif
      ifndef __IPreviewItem_INTERFACE_DEFINED__
        __IPreviewItem_INTERFACE_DEFINED__ equ <>
        externdef IID_IPreviewItem:IID
        ;[...]
        COM_INTERFACE_BEG IPreviewItem, IRelatedItem, <36149969-0A8F-49c8-8B00-4AECB20222FB>
        COM_INTERFACE_END
      endif
    endif
    externdef __MIDL_itf_shobjidl_core_0000_0124_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0124_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IDestinationStreamFactory_INTERFACE_DEFINED__
      __IDestinationStreamFactory_INTERFACE_DEFINED__ equ <>
      externdef IID_IDestinationStreamFactory:IID
      ;[...]
      COM_INTERFACE_BEG IDestinationStreamFactory, IUnknown, <8a87781b-39a7-4a1f-aab3-a39b9c34a7d9>
        COM_MTD_STD GetDestinationStream, ptr ptr IStream
      COM_INTERFACE_END
    endif
    if (NTDDI_VERSION ge NTDDI_VISTA)
      externdef __MIDL_itf_shobjidl_core_0000_0125_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0125_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __ICreateProcessInputs_INTERFACE_DEFINED__
        __ICreateProcessInputs_INTERFACE_DEFINED__ equ <>
        externdef IID_ICreateProcessInputs:IID
        ;[...]
        COM_INTERFACE_BEG ICreateProcessInputs, IUnknown, <F6EF6140-E26F-4D82-bAC4-E9BA5FD239A8>
          COM_MTD_STD GetCreateFlags, ptr DWORD
          COM_MTD_STD SetCreateFlags, DWORD
          COM_MTD_STD AddCreateFlags, DWORD
          COM_MTD_STD SetHotKey, WORD
          COM_MTD_STD AddStartupFlags, DWORD
          COM_MTD_STD SetTitle, LPCWSTR
          COM_MTD_STD SetEnvironmentVariable, LPCWSTR, LPCWSTR
        COM_INTERFACE_END
      endif
      ifndef __ICreatingProcess_INTERFACE_DEFINED__
        __ICreatingProcess_INTERFACE_DEFINED__ equ <>
        externdef IID_ICreatingProcess:IID
        ;[...]
        COM_INTERFACE_BEG ICreatingProcess, IUnknown, <c2b937a9-3110-4398-8a56-f34c6342d244>
          COM_MTD_STD OnCreating, ptr ICreateProcessInputs
        COM_INTERFACE_END
      endif
      SID_ExecuteCreatingProcess equ <__uuidof(ICreatingProcess)>
    endif
    if (NTDDI_VERSION ge NTDDI_WIN10_RS4)
      externdef __MIDL_itf_shobjidl_core_0000_0127_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0127_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __ILaunchUIContext_INTERFACE_DEFINED__
        __ILaunchUIContext_INTERFACE_DEFINED__ equ <>
        externdef IID_ILaunchUIContext:IID
        ;[...]
        COM_INTERFACE_BEG ILaunchUIContext, IUnknown, <1791e8f6-21c7-4340-882a-a6a93e3fd73b>
          COM_MTD_STD SetAssociatedWindow, HWND
          COM_MTD_STD SetTabGroupingPreference, DWORD
        COM_INTERFACE_END
      endif
      ifndef __ILaunchUIContextProvider_INTERFACE_DEFINED__
        __ILaunchUIContextProvider_INTERFACE_DEFINED__ equ <>
        externdef IID_ILaunchUIContextProvider:IID
        ;[...]
        COM_INTERFACE_BEG ILaunchUIContextProvider, IUnknown, <0d12c4c8-a3d9-4e24-94c1-0e20c5a956c4>
          COM_MTD_STD UpdateContext, ptr ILaunchUIContext
        COM_INTERFACE_END
      endif
      SID_LaunchUIContextProvider equ <__uuidof(ILaunchUIContextProvider)>
    endif
    _NMCII_FLAGS typedef SDWORD
    NMCII_NONE equ 0
    NMCII_ITEMS equ 1h
    NMCII_FOLDERS equ 2h

    NMCII_FLAGS typedef SDWORD
    _NMCSAEI_FLAGS typedef SDWORD
    NMCSAEI_SELECT equ 0
    NMCSAEI_EDIT equ 1h

    NMCSAEI_FLAGS typedef SDWORD
    externdef __MIDL_itf_shobjidl_core_0000_0129_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0129_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __INewMenuClient_INTERFACE_DEFINED__
      __INewMenuClient_INTERFACE_DEFINED__ equ <>
      externdef IID_INewMenuClient:IID
      ;[...]
      COM_INTERFACE_BEG INewMenuClient, IUnknown, <dcb07fdc-3bb5-451c-90be-966644fed7b0>
        COM_MTD_STD IncludeItems, ptr NMCII_FLAGS
        COM_MTD_STD SelectAndEditItem, PCIDLIST_ABSOLUTE, NMCSAEI_FLAGS
      COM_INTERFACE_END
    endif
    SID_SNewMenuClient equ <IID_INewMenuClient>
    if (_WIN32_IE ge _WIN32_IE_IE70)
      externdef __MIDL_itf_shobjidl_core_0000_0130_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0130_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IInitializeWithBindCtx_INTERFACE_DEFINED__
        __IInitializeWithBindCtx_INTERFACE_DEFINED__ equ <>
        externdef IID_IInitializeWithBindCtx:IID
        ;[...]
        COM_INTERFACE_BEG IInitializeWithBindCtx, IUnknown, <71c0d2bc-726d-45cc-a6c0-2e31c1db2159>
          COM_MTD_STD Initialize, ptr IBindCtx
        COM_INTERFACE_END
      endif
      ifndef __IShellItemFilter_INTERFACE_DEFINED__
        __IShellItemFilter_INTERFACE_DEFINED__ equ <>
        externdef IID_IShellItemFilter:IID
        ;[...]
        COM_INTERFACE_BEG IShellItemFilter, IUnknown, <2659B475-EEB8-48b7-8F07-B378810F48CF>
          COM_MTD_STD IncludeItem, ptr IShellItem
          COM_MTD_STD GetEnumFlagsForItem, ptr IShellItem, ptr SHCONTF
        COM_INTERFACE_END
      endif
    endif
    externdef __MIDL_itf_shobjidl_core_0000_0132_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0132_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __INameSpaceTreeControl_INTERFACE_DEFINED__
      __INameSpaceTreeControl_INTERFACE_DEFINED__ equ <>
      _NSTCSTYLE typedef SDWORD
      NSTCS_HASEXPANDOS equ 1h
      NSTCS_HASLINES equ 2h
      NSTCS_SINGLECLICKEXPAND equ 4h
      NSTCS_FULLROWSELECT equ 8h
      NSTCS_SPRINGEXPAND equ 10h
      NSTCS_HORIZONTALSCROLL equ 20h
      NSTCS_ROOTHASEXPANDO equ 40h
      NSTCS_SHOWSELECTIONALWAYS equ 80h
      NSTCS_NOINFOTIP equ 200h
      NSTCS_EVENHEIGHT equ 400h
      NSTCS_NOREPLACEOPEN equ 800h
      NSTCS_DISABLEDRAGDROP equ 1000h
      NSTCS_NOORDERSTREAM equ 2000h
      NSTCS_RICHTOOLTIP equ 4000h
      NSTCS_BORDER equ 8000h
      NSTCS_NOEDITLABELS equ 10000h
      NSTCS_TABSTOP equ 20000h
      NSTCS_FAVORITESMODE equ 80000h
      NSTCS_AUTOHSCROLL equ 100000h
      NSTCS_FADEINOUTEXPANDOS equ 200000h
      NSTCS_EMPTYTEXT equ 400000h
      NSTCS_CHECKBOXES equ 800000h
      NSTCS_PARTIALCHECKBOXES equ 1000000h
      NSTCS_EXCLUSIONCHECKBOXES equ 2000000h
      NSTCS_DIMMEDCHECKBOXES equ 4000000h
      NSTCS_NOINDENTCHECKS equ 8000000h
      NSTCS_ALLOWJUNCTIONS equ 10000000h
      NSTCS_SHOWTABSBUTTON equ 20000000h
      NSTCS_SHOWDELETEBUTTON equ 40000000h
      NSTCS_SHOWREFRESHBUTTON equ 80000000h

      NSTCSTYLE typedef DWORD
      _NSTCROOTSTYLE typedef SDWORD
      NSTCRS_VISIBLE equ 0
      NSTCRS_HIDDEN equ 1h
      NSTCRS_EXPANDED equ 2h

      NSTCROOTSTYLE typedef DWORD
      _NSTCITEMSTATE typedef SDWORD
      NSTCIS_NONE equ 0
      NSTCIS_SELECTED equ 1h
      NSTCIS_EXPANDED equ 2h
      NSTCIS_BOLD equ 4h
      NSTCIS_DISABLED equ 8h
      NSTCIS_SELECTEDNOEXPAND equ 10h

      NSTCITEMSTATE typedef DWORD
      NSTCGNI typedef SDWORD
      NSTCGNI_NEXT equ 0
      NSTCGNI_NEXTVISIBLE equ 1
      NSTCGNI_PREV equ 2
      NSTCGNI_PREVVISIBLE equ 3
      NSTCGNI_PARENT equ 4
      NSTCGNI_CHILD equ 5
      NSTCGNI_FIRSTVISIBLE equ 6
      NSTCGNI_LASTVISIBLE equ 7

      externdef IID_INameSpaceTreeControl:IID
      ;[...]
      COM_INTERFACE_BEG INameSpaceTreeControl, IUnknown, <028212A3-B627-47e9-8856-C14265554E4F>
        COM_MTD_STD Initialize, HWND, ptr RECT, NSTCSTYLE
        COM_MTD_STD TreeAdvise, ptr IUnknown, ptr DWORD
        COM_MTD_STD TreeUnadvise, DWORD
        COM_MTD_STD AppendRoot, ptr IShellItem, SHCONTF, NSTCROOTSTYLE, ptr IShellItemFilter
        COM_MTD_STD InsertRoot, SDWORD, ptr IShellItem, SHCONTF, NSTCROOTSTYLE, ptr IShellItemFilter
        COM_MTD_STD RemoveRoot, ptr IShellItem
        COM_MTD_STD RemoveAllRoots
        COM_MTD_STD GetRootItems, ptr ptr IShellItemArray
        COM_MTD_STD SetItemState, ptr IShellItem, NSTCITEMSTATE, NSTCITEMSTATE
        COM_MTD_STD GetItemState, ptr IShellItem, NSTCITEMSTATE, ptr NSTCITEMSTATE
        COM_MTD_STD GetSelectedItems, ptr ptr IShellItemArray
        COM_MTD_STD GetItemCustomState, ptr IShellItem, ptr SDWORD
        COM_MTD_STD SetItemCustomState, ptr IShellItem, SDWORD
        COM_MTD_STD EnsureItemVisible, ptr IShellItem
        COM_MTD_STD SetTheme, LPCWSTR
        COM_MTD_STD GetNextItem, ptr IShellItem, NSTCGNI, ptr ptr IShellItem
        COM_MTD_STD HitTest, ptr POINT, ptr ptr IShellItem
        COM_MTD_STD GetItemRect, ptr IShellItem, ptr RECT
        COM_MTD_STD CollapseAll
      COM_INTERFACE_END
    endif
    SID_SNavigationPane equ <IID_INameSpaceTreeControl>
    if (NTDDI_VERSION ge NTDDI_VISTA)
      externdef __MIDL_itf_shobjidl_core_0000_0133_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0133_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __INameSpaceTreeControlFolderCapabilities_INTERFACE_DEFINED__
        __INameSpaceTreeControlFolderCapabilities_INTERFACE_DEFINED__ equ <>
        NSTCFOLDERCAPABILITIES typedef SDWORD
        NSTCFC_NONE equ 0
        NSTCFC_PINNEDITEMFILTERING equ 1h
        NSTCFC_DELAY_REGISTER_NOTIFY equ 2h

        DEFINE_ENUM_FLAG_OPERATORS(NSTCFOLDERCAPABILITIES)
        externdef IID_INameSpaceTreeControlFolderCapabilities:IID
        ;[...]
        COM_INTERFACE_BEG INameSpaceTreeControlFolderCapabilities, IUnknown, <e9701183-e6b3-4ff2-8568-813615fec7be>
          COM_MTD_STD GetFolderCapabilities, NSTCFOLDERCAPABILITIES, ptr NSTCFOLDERCAPABILITIES
        COM_INTERFACE_END
      endif
    endif
    E_PREVIEWHANDLER_DRM_FAIL equ _HRESULT_TYPEDEF_(86420001h)
    E_PREVIEWHANDLER_NOAUTH equ _HRESULT_TYPEDEF_(86420002h)
    E_PREVIEWHANDLER_NOTFOUND equ _HRESULT_TYPEDEF_(86420003h)
    E_PREVIEWHANDLER_CORRUPT equ _HRESULT_TYPEDEF_(86420004h)
    externdef __MIDL_itf_shobjidl_core_0000_0134_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0134_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IPreviewHandler_INTERFACE_DEFINED__
      __IPreviewHandler_INTERFACE_DEFINED__ equ <>
      externdef IID_IPreviewHandler:IID
      ;[...]
      COM_INTERFACE_BEG IPreviewHandler, IUnknown, <8895b1c6-b41f-4c1c-a562-0d564250836f>
        COM_MTD_STD SetWindow, HWND, ptr RECT
        COM_MTD_STD SetRect, ptr RECT
        COM_MTD_STD DoPreview
        COM_MTD_STD Unload
        COM_MTD_STD SetFocus
        COM_MTD_STD QueryFocus, ptr HWND
        COM_MTD_STD TranslateAccelerator, ptr MSG
      COM_INTERFACE_END
    endif
    ifndef __IPreviewHandlerFrame_INTERFACE_DEFINED__
      __IPreviewHandlerFrame_INTERFACE_DEFINED__ equ <>
      PREVIEWHANDLERFRAMEINFO struct @Align
        haccel HACCEL ?
        cAccelEntries UINT ?
      PREVIEWHANDLERFRAMEINFO ends
      externdef IID_IPreviewHandlerFrame:IID
      ;[...]
      COM_INTERFACE_BEG IPreviewHandlerFrame, IUnknown, <fec87aaf-35f9-447a-adb7-20234491401a>
        COM_MTD_STD GetWindowContext, ptr PREVIEWHANDLERFRAMEINFO
        COM_MTD_STD TranslateAccelerator, ptr MSG
      COM_INTERFACE_END
    endif
    if (NTDDI_VERSION ge NTDDI_VISTA)
      EXPLORERPANE typedef GUID
      ;[...]
      REFEXPLORERPANE typedef ptr EXPLORERPANE
      externdef __MIDL_itf_shobjidl_core_0000_0136_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0136_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IExplorerPaneVisibility_INTERFACE_DEFINED__
        __IExplorerPaneVisibility_INTERFACE_DEFINED__ equ <>
        _EXPLORERPANESTATE typedef SDWORD
        EPS_DONTCARE equ 0
        EPS_DEFAULT_ON equ 1h
        EPS_DEFAULT_OFF equ 2h
        EPS_STATEMASK equ 0ffffh
        EPS_INITIALSTATE equ 10000h
        EPS_FORCE equ 20000h

        EXPLORERPANESTATE typedef DWORD
        externdef IID_IExplorerPaneVisibility:IID
        ;[...]
        COM_INTERFACE_BEG IExplorerPaneVisibility, IUnknown, <e07010ec-bc17-44c0-97b0-46c7c95b9edc>
          COM_MTD_STD GetPaneState, REFEXPLORERPANE, ptr EXPLORERPANESTATE
        COM_INTERFACE_END
      endif
      SID_ExplorerPaneVisibility equ <IID_IExplorerPaneVisibility>
      externdef __MIDL_itf_shobjidl_core_0000_0137_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0137_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IContextMenuCB_INTERFACE_DEFINED__
        __IContextMenuCB_INTERFACE_DEFINED__ equ <>
        externdef IID_IContextMenuCB:IID
        ;[...]
        COM_INTERFACE_BEG IContextMenuCB, IUnknown, <3409E930-5A39-11d1-83FA-00A0C90DC849>
          COM_MTD_STD CallBack, ptr IShellFolder, HWND, ptr IDataObject, UINT, WPARAM, LPARAM
        COM_INTERFACE_END
      endif
    endif
    externdef __MIDL_itf_shobjidl_core_0000_0138_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0138_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IDefaultExtractIconInit_INTERFACE_DEFINED__
      __IDefaultExtractIconInit_INTERFACE_DEFINED__ equ <>
      externdef IID_IDefaultExtractIconInit:IID
      ;[...]
      COM_INTERFACE_BEG IDefaultExtractIconInit, IUnknown, <41ded17d-d6b3-4261-997d-88c60e4b1d58>
        COM_MTD_STD SetFlags, UINT
        COM_MTD_STD SetKey, HKEY
        COM_MTD_STD SetNormalIcon, LPCWSTR, SDWORD
        COM_MTD_STD SetOpenIcon, LPCWSTR, SDWORD
        COM_MTD_STD SetShortcutIcon, LPCWSTR, SDWORD
        COM_MTD_STD SetDefaultIcon, LPCWSTR, SDWORD
      COM_INTERFACE_END
    endif
    @DefProto DllImport, SHCreateDefaultExtractIcon, WIN_STD_CALL_CONV,, <:REFIID, :ptr ptr>, 8
    externdef __MIDL_itf_shobjidl_core_0000_0139_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0139_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IExplorerCommand_INTERFACE_DEFINED__
      __IExplorerCommand_INTERFACE_DEFINED__ equ <>
      _EXPCMDSTATE typedef SDWORD
      ECS_ENABLED equ 0
      ECS_DISABLED equ 1h
      ECS_HIDDEN equ 2h
      ECS_CHECKBOX equ 4h
      ECS_CHECKED equ 8h
      ECS_RADIOCHECK equ 10h

      EXPCMDSTATE typedef DWORD
      _EXPCMDFLAGS typedef SDWORD
      ECF_DEFAULT equ 0
      ECF_HASSUBCOMMANDS equ 1h
      ECF_HASSPLITBUTTON equ 2h
      ECF_HIDELABEL equ 4h
      ECF_ISSEPARATOR equ 8h
      ECF_HASLUASHIELD equ 10h
      ECF_SEPARATORBEFORE equ 20h
      ECF_SEPARATORAFTER equ 40h
      ECF_ISDROPDOWN equ 80h
      ECF_TOGGLEABLE equ 100h
      ECF_AUTOMENUICONS equ 200h

      EXPCMDFLAGS typedef DWORD
      externdef IID_IExplorerCommand:IID
      ;[...]
      COM_INTERFACE_BEG IExplorerCommand, IUnknown, <a08ce4d0-fa25-44ab-b57c-c7b1c323e0b9>
        COM_MTD_STD GetTitle, ptr IShellItemArray, ptr LPWSTR
        COM_MTD_STD GetIcon, ptr IShellItemArray, ptr LPWSTR
        COM_MTD_STD GetToolTip, ptr IShellItemArray, ptr LPWSTR
        COM_MTD_STD GetCanonicalName, ptr GUID
        COM_MTD_STD GetState, ptr IShellItemArray, BOOL, ptr EXPCMDSTATE
        COM_MTD_STD Invoke, ptr IShellItemArray, ptr IBindCtx
        COM_MTD_STD GetFlags, ptr EXPCMDFLAGS
        COM_MTD_STD EnumSubCommands, ptr ptr IEnumExplorerCommand
      COM_INTERFACE_END
    endif
    ifndef __IExplorerCommandState_INTERFACE_DEFINED__
      __IExplorerCommandState_INTERFACE_DEFINED__ equ <>
      externdef IID_IExplorerCommandState:IID
      ;[...]
      COM_INTERFACE_BEG IExplorerCommandState, IUnknown, <bddacb60-7657-47ae-8445-d23e1acf82ae>
        COM_MTD_STD GetState, ptr IShellItemArray, BOOL, ptr EXPCMDSTATE
      COM_INTERFACE_END
    endif
    ifndef __IInitializeCommand_INTERFACE_DEFINED__
      __IInitializeCommand_INTERFACE_DEFINED__ equ <>
      externdef IID_IInitializeCommand:IID
      ;[...]
      COM_INTERFACE_BEG IInitializeCommand, IUnknown, <85075acf-231f-40ea-9610-d26b7b58f638>
        COM_MTD_STD Initialize, LPCWSTR, ptr IPropertyBag
      COM_INTERFACE_END
    endif
    ifndef __IEnumExplorerCommand_INTERFACE_DEFINED__
      __IEnumExplorerCommand_INTERFACE_DEFINED__ equ <>
      externdef IID_IEnumExplorerCommand:IID
      ;[...]
      COM_INTERFACE_BEG IEnumExplorerCommand, IUnknown, <a88826f8-186f-4987-aade-ea0cef8fbfe8>
        COM_MTD_STD Next, ULONG, ptr ptr IExplorerCommand, ptr ULONG
        COM_MTD_STD Skip, ULONG
        COM_MTD_STD Reset
        COM_MTD_STD Clone, ptr ptr IEnumExplorerCommand
      COM_INTERFACE_END
      @ProtoOnce IEnumExplorerCommand_RemoteNext_Proxy, <WIN_STD_CALL_CONV :ptr IEnumExplorerCommand, :ULONG, :ptr ptr IExplorerCommand, :ptr ULONG>
      @ProtoOnce IEnumExplorerCommand_RemoteNext_Stub, <WIN_STD_CALL_CONV :ptr IRpcStubBuffer, :ptr IRpcChannelBuffer, :PRPC_MESSAGE, :ptr DWORD>
    endif
    ifndef __IExplorerCommandProvider_INTERFACE_DEFINED__
      __IExplorerCommandProvider_INTERFACE_DEFINED__ equ <>
      externdef IID_IExplorerCommandProvider:IID
      ;[...]
      COM_INTERFACE_BEG IExplorerCommandProvider, IUnknown, <64961751-0835-43c0-8ffe-d57686530e64>
        COM_MTD_STD GetCommands, ptr IUnknown, REFIID, ptr ptr
        COM_MTD_STD GetCommand, REFGUID, REFIID, ptr ptr
      COM_INTERFACE_END
    endif
    HTHEME typedef HANDLE
    CPVIEW typedef SDWORD
    CPVIEW_CLASSIC equ 0
    CPVIEW_ALLITEMS equ CPVIEW_CLASSIC
    CPVIEW_CATEGORY equ 1
    CPVIEW_HOME equ CPVIEW_CATEGORY

    externdef __MIDL_itf_shobjidl_core_0000_0144_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0144_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IOpenControlPanel_INTERFACE_DEFINED__
      __IOpenControlPanel_INTERFACE_DEFINED__ equ <>
      externdef IID_IOpenControlPanel:IID
      ;[...]
      COM_INTERFACE_BEG IOpenControlPanel, IUnknown, <D11AD862-66DE-4DF4-BF6C-1F5621996AF1>
        COM_MTD_STD Open, LPCWSTR, LPCWSTR, ptr IUnknown
        COM_MTD_STD GetPath, LPCWSTR, LPWSTR, UINT
        COM_MTD_STD GetCurrentView, ptr CPVIEW
      COM_INTERFACE_END
    endif
    STR_FILE_SYS_BIND_DATA equ <L("File System Bind Data")>
    STR_FILE_SYS_BIND_DATA_WIN7_FORMAT equ <L("Win7FileSystemIdList")>
    externdef __MIDL_itf_shobjidl_core_0000_0145_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0145_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IFileSystemBindData_INTERFACE_DEFINED__
      __IFileSystemBindData_INTERFACE_DEFINED__ equ <>
      externdef IID_IFileSystemBindData:IID
      ;[...]
      COM_INTERFACE_BEG IFileSystemBindData, IUnknown, <01E18D10-4D8B-11d2-855D-006008059367>
        COM_MTD_STD SetFindData, ptr WIN32_FIND_DATAW
        COM_MTD_STD GetFindData, ptr WIN32_FIND_DATAW
      COM_INTERFACE_END
    endif
    ifndef __IFileSystemBindData2_INTERFACE_DEFINED__
      __IFileSystemBindData2_INTERFACE_DEFINED__ equ <>
      externdef IID_IFileSystemBindData2:IID
      ;[...]
      COM_INTERFACE_BEG IFileSystemBindData2, IFileSystemBindData, <3acf075f-71db-4afa-81f0-3fc4fdf2a5b8>
        COM_MTD_STD SetFileID, LARGE_INTEGER
        COM_MTD_STD GetFileID, ptr LARGE_INTEGER
        COM_MTD_STD SetJunctionCLSID, REFCLSID
        COM_MTD_STD GetJunctionCLSID, ptr CLSID
      COM_INTERFACE_END
    endif
    if (NTDDI_VERSION ge NTDDI_WIN7)
      externdef __MIDL_itf_shobjidl_core_0000_0147_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0147_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __ICustomDestinationList_INTERFACE_DEFINED__
        __ICustomDestinationList_INTERFACE_DEFINED__ equ <>
        KNOWNDESTCATEGORY typedef SDWORD
        KDC_FREQUENT equ 1
        KDC_RECENT equ (KDC_FREQUENT + 1)

        externdef IID_ICustomDestinationList:IID
        ;[...]
        COM_INTERFACE_BEG ICustomDestinationList, IUnknown, <6332debf-87b5-4670-90c0-5e57b408a49e>
          COM_MTD_STD SetAppID, LPCWSTR
          COM_MTD_STD BeginList, ptr UINT, REFIID, ptr ptr
          COM_MTD_STD AppendCategory, LPCWSTR, ptr IObjectArray
          COM_MTD_STD AppendKnownCategory, KNOWNDESTCATEGORY
          COM_MTD_STD AddUserTasks, ptr IObjectArray
          COM_MTD_STD CommitList
          COM_MTD_STD GetRemovedDestinations, REFIID, ptr ptr
          COM_MTD_STD DeleteList, LPCWSTR
          COM_MTD_STD AbortList
        COM_INTERFACE_END
      endif
      ifndef __IApplicationDestinations_INTERFACE_DEFINED__
        __IApplicationDestinations_INTERFACE_DEFINED__ equ <>
        externdef IID_IApplicationDestinations:IID
        ;[...]
        COM_INTERFACE_BEG IApplicationDestinations, IUnknown, <12337d35-94c6-48a0-bce7-6a9c69d4d600>
          COM_MTD_STD SetAppID, LPCWSTR
          COM_MTD_STD RemoveDestination, ptr IUnknown
          COM_MTD_STD RemoveAllDestinations
        COM_INTERFACE_END
      endif
      ifndef __IApplicationDocumentLists_INTERFACE_DEFINED__
        __IApplicationDocumentLists_INTERFACE_DEFINED__ equ <>
        APPDOCLISTTYPE typedef SDWORD
        ADLT_RECENT equ 0
        ADLT_FREQUENT equ (ADLT_RECENT + 1)

        externdef IID_IApplicationDocumentLists:IID
        ;[...]
        COM_INTERFACE_BEG IApplicationDocumentLists, IUnknown, <3c594f9f-9f30-47a1-979a-c9e83d3d0a06>
          COM_MTD_STD SetAppID, LPCWSTR
          COM_MTD_STD GetList, APPDOCLISTTYPE, UINT, REFIID, ptr ptr
        COM_INTERFACE_END
      endif
      ifndef __IObjectWithAppUserModelID_INTERFACE_DEFINED__
        __IObjectWithAppUserModelID_INTERFACE_DEFINED__ equ <>
        externdef IID_IObjectWithAppUserModelID:IID
        ;[...]
        COM_INTERFACE_BEG IObjectWithAppUserModelID, IUnknown, <36db0196-9665-46d1-9ba7-d3709eecf9ed>
          COM_MTD_STD SetAppID, LPCWSTR
          COM_MTD_STD GetAppID, ptr LPWSTR
        COM_INTERFACE_END
      endif
      ifndef __IObjectWithProgID_INTERFACE_DEFINED__
        __IObjectWithProgID_INTERFACE_DEFINED__ equ <>
        externdef IID_IObjectWithProgID:IID
        ;[...]
        COM_INTERFACE_BEG IObjectWithProgID, IUnknown, <71e806fb-8dee-46fc-bf8c-7748a8a1ae13>
          COM_MTD_STD SetProgID, LPCWSTR
          COM_MTD_STD GetProgID, ptr LPWSTR
        COM_INTERFACE_END
      endif
      ifndef __IUpdateIDList_INTERFACE_DEFINED__
        __IUpdateIDList_INTERFACE_DEFINED__ equ <>
        externdef IID_IUpdateIDList:IID
        ;[...]
        COM_INTERFACE_BEG IUpdateIDList, IUnknown, <6589b6d2-5f8d-4b9e-b7e0-23cdd9717d8c>
          COM_MTD_STD Update, ptr IBindCtx, PCUITEMID_CHILD, ptr PITEMID_CHILD
        COM_INTERFACE_END
      endif
      @DefProto DllImport, SetCurrentProcessExplicitAppUserModelID, WIN_STD_CALL_CONV,, <:PCWSTR>, 4
      @DefProto DllImport, GetCurrentProcessExplicitAppUserModelID, WIN_STD_CALL_CONV,, <:ptr PWSTR>, 4
    endif
    if (NTDDI_VERSION ge NTDDI_WIN8)
      externdef __MIDL_itf_shobjidl_core_0000_0153_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0153_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IDesktopWallpaper_INTERFACE_DEFINED__
        __IDesktopWallpaper_INTERFACE_DEFINED__ equ <>
        DESKTOP_SLIDESHOW_OPTIONS typedef SDWORD
        DSO_SHUFFLEIMAGES equ 1h

        DEFINE_ENUM_FLAG_OPERATORS(DESKTOP_SLIDESHOW_OPTIONS)
        DESKTOP_SLIDESHOW_STATE typedef SDWORD
        DSS_ENABLED equ 1h
        DSS_SLIDESHOW equ 2h
        DSS_DISABLED_BY_REMOTE_SESSION equ 4h

        DEFINE_ENUM_FLAG_OPERATORS(DESKTOP_SLIDESHOW_STATE)
        DESKTOP_SLIDESHOW_DIRECTION typedef SDWORD
        DSD_FORWARD equ 0
        DSD_BACKWARD equ 1

        DESKTOP_WALLPAPER_POSITION typedef SDWORD
        DWPOS_CENTER equ 0
        DWPOS_TILE equ 1
        DWPOS_STRETCH equ 2
        DWPOS_FIT equ 3
        DWPOS_FILL equ 4
        DWPOS_SPAN equ 5

        externdef IID_IDesktopWallpaper:IID
        ;[...]
        COM_INTERFACE_BEG IDesktopWallpaper, IUnknown, <B92B56A9-8B55-4E14-9A89-0199BBB6F93B>
          COM_MTD_STD SetWallpaper, LPCWSTR, LPCWSTR
          COM_MTD_STD GetWallpaper, LPCWSTR, ptr LPWSTR
          COM_MTD_STD GetMonitorDevicePathAt, UINT, ptr LPWSTR
          COM_MTD_STD GetMonitorDevicePathCount, ptr UINT
          COM_MTD_STD GetMonitorRECT, LPCWSTR, ptr RECT
          COM_MTD_STD SetBackgroundColor, COLORREF
          COM_MTD_STD GetBackgroundColor, ptr COLORREF
          COM_MTD_STD SetPosition, DESKTOP_WALLPAPER_POSITION
          COM_MTD_STD GetPosition, ptr DESKTOP_WALLPAPER_POSITION
          COM_MTD_STD SetSlideshow, ptr IShellItemArray
          COM_MTD_STD GetSlideshow, ptr ptr IShellItemArray
          COM_MTD_STD SetSlideshowOptions, DESKTOP_SLIDESHOW_OPTIONS, UINT
          COM_MTD_STD GetSlideshowOptions, ptr DESKTOP_SLIDESHOW_OPTIONS, ptr UINT
          COM_MTD_STD AdvanceSlideshow, LPCWSTR, DESKTOP_SLIDESHOW_DIRECTION
          COM_MTD_STD GetStatus, ptr DESKTOP_SLIDESHOW_STATE
          COM_MTD_STD Enable, BOOL
        COM_INTERFACE_END
      endif
    endif
    HOMEGROUP_SECURITY_GROUP_MULTI equ <L("HUG")>
    HOMEGROUP_SECURITY_GROUP equ <L("HomeUsers")>
    externdef __MIDL_itf_shobjidl_core_0000_0154_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0154_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IHomeGroup_INTERFACE_DEFINED__
      __IHomeGroup_INTERFACE_DEFINED__ equ <>
      HOMEGROUPSHARINGCHOICES typedef SDWORD
      HGSC_NONE equ 0
      HGSC_MUSICLIBRARY equ 1h
      HGSC_PICTURESLIBRARY equ 2h
      HGSC_VIDEOSLIBRARY equ 4h
      HGSC_DOCUMENTSLIBRARY equ 8h
      HGSC_PRINTERS equ 10h

      DEFINE_ENUM_FLAG_OPERATORS(HOMEGROUPSHARINGCHOICES)
      externdef IID_IHomeGroup:IID
      ;[...]
      COM_INTERFACE_BEG IHomeGroup, IUnknown, <7a3bd1d9-35a9-4fb3-a467-f48cac35e2d0>
        COM_MTD_STD IsMember, ptr BOOL
        COM_MTD_STD ShowSharingWizard, HWND, ptr HOMEGROUPSHARINGCHOICES
      COM_INTERFACE_END
    endif
    ifndef __IInitializeWithPropertyStore_INTERFACE_DEFINED__
      __IInitializeWithPropertyStore_INTERFACE_DEFINED__ equ <>
      externdef IID_IInitializeWithPropertyStore:IID
      ;[...]
      COM_INTERFACE_BEG IInitializeWithPropertyStore, IUnknown, <C3E12EB5-7D8D-44f8-B6DD-0E77B34D6DE4>
        COM_MTD_STD Initialize, ptr IPropertyStore
      COM_INTERFACE_END
    endif
    ifndef __IOpenSearchSource_INTERFACE_DEFINED__
      __IOpenSearchSource_INTERFACE_DEFINED__ equ <>
      externdef IID_IOpenSearchSource:IID
      ;[...]
      COM_INTERFACE_BEG IOpenSearchSource, IUnknown, <F0EE7333-E6FC-479b-9F25-A860C234A38E>
        COM_MTD_STD GetResults, HWND, LPCWSTR, DWORD, DWORD, REFIID, ptr ptr
      COM_INTERFACE_END
    endif
    ifndef __IShellLibrary_INTERFACE_DEFINED__
      __IShellLibrary_INTERFACE_DEFINED__ equ <>
      LIBRARYFOLDERFILTER typedef SDWORD
      LFF_FORCEFILESYSTEM equ 1
      LFF_STORAGEITEMS equ 2
      LFF_ALLITEMS equ 3

      LIBRARYOPTIONFLAGS typedef SDWORD
      LOF_DEFAULT equ 0
      LOF_PINNEDTONAVPANE equ 1h
      LOF_MASK_ALL equ 1h

      DEFINE_ENUM_FLAG_OPERATORS(LIBRARYOPTIONFLAGS)
      DEFAULTSAVEFOLDERTYPE typedef SDWORD
      DSFT_DETECT equ 1
      DSFT_PRIVATE equ (DSFT_DETECT + 1)
      DSFT_PUBLIC equ (DSFT_PRIVATE + 1)

      LIBRARYSAVEFLAGS typedef SDWORD
      LSF_FAILIFTHERE equ 0
      LSF_OVERRIDEEXISTING equ 1h
      LSF_MAKEUNIQUENAME equ 2h

      DEFINE_ENUM_FLAG_OPERATORS(LIBRARYSAVEFLAGS)
      externdef IID_IShellLibrary:IID
      ;[...]
      COM_INTERFACE_BEG IShellLibrary, IUnknown, <11a66efa-382e-451a-9234-1e0e12ef3085>
        COM_MTD_STD LoadLibraryFromItem, ptr IShellItem, DWORD
        COM_MTD_STD LoadLibraryFromKnownFolder, REFKNOWNFOLDERID, DWORD
        COM_MTD_STD AddFolder, ptr IShellItem
        COM_MTD_STD RemoveFolder, ptr IShellItem
        COM_MTD_STD GetFolders, LIBRARYFOLDERFILTER, REFIID, ptr ptr
        COM_MTD_STD ResolveFolder, ptr IShellItem, DWORD, REFIID, ptr ptr
        COM_MTD_STD GetDefaultSaveFolder, DEFAULTSAVEFOLDERTYPE, REFIID, ptr ptr
        COM_MTD_STD SetDefaultSaveFolder, DEFAULTSAVEFOLDERTYPE, ptr IShellItem
        COM_MTD_STD GetOptions, ptr LIBRARYOPTIONFLAGS
        COM_MTD_STD SetOptions, LIBRARYOPTIONFLAGS, LIBRARYOPTIONFLAGS
        COM_MTD_STD GetFolderType, ptr FOLDERTYPEID
        COM_MTD_STD SetFolderType, REFFOLDERTYPEID
        COM_MTD_STD GetIcon, ptr LPWSTR
        COM_MTD_STD SetIcon, LPCWSTR
        COM_MTD_STD Commit
        COM_MTD_STD Save, ptr IShellItem, LPCWSTR, LIBRARYSAVEFLAGS, ptr ptr IShellItem
        COM_MTD_STD SaveInKnownFolder, REFKNOWNFOLDERID, LPCWSTR, LIBRARYSAVEFLAGS, ptr ptr IShellItem
      COM_INTERFACE_END
    endif
    DEFAULT_FOLDER_MENU_RESTRICTIONS typedef SDWORD
    DFMR_DEFAULT equ 0
    DFMR_NO_STATIC_VERBS equ 8h
    DFMR_STATIC_VERBS_ONLY equ 10h
    DFMR_NO_RESOURCE_VERBS equ 20h
    DFMR_OPTIN_HANDLERS_ONLY equ 40h
    DFMR_RESOURCE_AND_FOLDER_VERBS_ONLY equ 80h
    DFMR_USE_SPECIFIED_HANDLERS equ 100h
    DFMR_USE_SPECIFIED_VERBS equ 200h
    DFMR_NO_ASYNC_VERBS equ 400h
    DFMR_NO_NATIVECPU_VERBS equ 800h
    DFMR_NO_NONWOW_VERBS equ 1000h

    DEFINE_ENUM_FLAG_OPERATORS(DEFAULT_FOLDER_MENU_RESTRICTIONS)
    externdef __MIDL_itf_shobjidl_core_0000_0158_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0158_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IDefaultFolderMenuInitialize_INTERFACE_DEFINED__
      __IDefaultFolderMenuInitialize_INTERFACE_DEFINED__ equ <>
      externdef IID_IDefaultFolderMenuInitialize:IID
      ;[...]
      COM_INTERFACE_BEG IDefaultFolderMenuInitialize, IUnknown, <7690aa79-f8fc-4615-a327-36f7d18f5d91>
        COM_MTD_STD Initialize, HWND, ptr IContextMenuCB, PCIDLIST_ABSOLUTE, ptr IShellFolder, UINT, PCUITEMID_CHILD_ARRAY, ptr IUnknown, UINT, ptr HKEY
        COM_MTD_STD SetMenuRestrictions, DEFAULT_FOLDER_MENU_RESTRICTIONS
        COM_MTD_STD GetMenuRestrictions, DEFAULT_FOLDER_MENU_RESTRICTIONS, ptr DEFAULT_FOLDER_MENU_RESTRICTIONS
        COM_MTD_STD SetHandlerClsid, REFCLSID
      COM_INTERFACE_END
    endif
    if (NTDDI_VERSION ge NTDDI_WIN8)
      ACTIVATEOPTIONS typedef SDWORD
      AO_NONE equ 0
      AO_DESIGNMODE equ 1h
      AO_NOERRORUI equ 2h
      AO_NOSPLASHSCREEN equ 4h
      AO_PRELAUNCH equ 2000000h

      DEFINE_ENUM_FLAG_OPERATORS(ACTIVATEOPTIONS)
      externdef __MIDL_itf_shobjidl_core_0000_0159_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0159_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IApplicationActivationManager_INTERFACE_DEFINED__
        __IApplicationActivationManager_INTERFACE_DEFINED__ equ <>
        externdef IID_IApplicationActivationManager:IID
        ;[...]
        COM_INTERFACE_BEG IApplicationActivationManager, IUnknown, <2e941141-7f97-4756-ba1d-9decde894a3d>
          COM_MTD_STD ActivateApplication, LPCWSTR, LPCWSTR, ACTIVATEOPTIONS, ptr DWORD
          COM_MTD_STD ActivateForFile, LPCWSTR, ptr IShellItemArray, LPCWSTR, ptr DWORD
          COM_MTD_STD ActivateForProtocol, LPCWSTR, ptr IShellItemArray, ptr DWORD
        COM_INTERFACE_END
      endif
    endif
    if (NTDDI_VERSION ge NTDDI_WINTHRESHOLD)
      externdef __MIDL_itf_shobjidl_core_0000_0160_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0160_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IVirtualDesktopManager_INTERFACE_DEFINED__
        __IVirtualDesktopManager_INTERFACE_DEFINED__ equ <>
        externdef IID_IVirtualDesktopManager:IID
        ;[...]
        COM_INTERFACE_BEG IVirtualDesktopManager, IUnknown, <a5cd92ff-29be-454c-8d04-d82879fb3f1b>
          COM_MTD_STD IsWindowOnCurrentVirtualDesktop, HWND, ptr BOOL
          COM_MTD_STD GetWindowDesktopId, HWND, ptr GUID
          COM_MTD_STD MoveWindowToDesktop, HWND, REFGUID
        COM_INTERFACE_END
      endif
    endif
    externdef __MIDL_itf_shobjidl_core_0000_0161_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0161_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __ShellCoreObjects_LIBRARY_DEFINED__
      __ShellCoreObjects_LIBRARY_DEFINED__ equ <>
      externdef LIBID_ShellCoreObjects:IID
      externdef CLSID_DesktopWallpaper:CLSID
      ;[...]
      externdef CLSID_ShellDesktop:CLSID
      externdef CLSID_ShellFSFolder:CLSID
      externdef CLSID_NetworkPlaces:CLSID
      externdef CLSID_ShellLink:CLSID
      externdef CLSID_DriveSizeCategorizer:CLSID
      externdef CLSID_DriveTypeCategorizer:CLSID
      externdef CLSID_FreeSpaceCategorizer:CLSID
      externdef CLSID_SizeCategorizer:CLSID
      externdef CLSID_PropertiesUI:CLSID
      externdef CLSID_UserNotification:CLSID
      externdef CLSID_TaskbarList:CLSID
      externdef CLSID_ShellItem:CLSID
      externdef CLSID_NamespaceWalker:CLSID
      externdef CLSID_FileOperation:CLSID
      externdef CLSID_FileOpenDialog:CLSID
      externdef CLSID_FileSaveDialog:CLSID
      externdef CLSID_KnownFolderManager:CLSID
      externdef CLSID_SharingConfigurationManager:CLSID
      externdef CLSID_NetworkConnections:CLSID
      externdef CLSID_ScheduledTasks:CLSID
      externdef CLSID_ApplicationAssociationRegistration:CLSID
      externdef CLSID_SearchFolderItemFactory:CLSID
      externdef CLSID_OpenControlPanel:CLSID
      externdef CLSID_MailRecipient:CLSID
      externdef CLSID_NetworkExplorerFolder:CLSID
      externdef CLSID_DestinationList:CLSID
      externdef CLSID_ApplicationDestinations:CLSID
      externdef CLSID_ApplicationDocumentLists:CLSID
      externdef CLSID_HomeGroup:CLSID
      externdef CLSID_ShellLibrary:CLSID
      externdef CLSID_AppStartupLink:CLSID
      externdef CLSID_EnumerableObjectCollection:CLSID
      externdef CLSID_FrameworkInputPane:CLSID
      externdef CLSID_DefFolderMenu:CLSID
      externdef CLSID_AppVisibility:CLSID
      externdef CLSID_AppShellVerbHandler:CLSID
      externdef CLSID_ExecuteUnknown:CLSID
      externdef CLSID_PackageDebugSettings:CLSID
      externdef CLSID_SuspensionDependencyManager:CLSID
      externdef CLSID_ApplicationActivationManager:CLSID
      externdef CLSID_ApplicationDesignModeSettings:CLSID
    endif
    if (NTDDI_VERSION ge NTDDI_VISTA)
      @DefProto DllImport, SHGetTemporaryPropertyForItem, WIN_STD_CALL_CONV,, <:ptr IShellItem, :REFPROPERTYKEY, :ptr PROPVARIANT>, 12
      @DefProto DllImport, SHSetTemporaryPropertyForItem, WIN_STD_CALL_CONV,, <:ptr IShellItem, :REFPROPERTYKEY, :REFPROPVARIANT>, 12
    endif
    if (NTDDI_VERSION ge NTDDI_WIN7)
      if (_WIN32_IE ge _WIN32_IE_IE70)
        LIBRARYMANAGEDIALOGOPTIONS typedef SDWORD
        LMD_DEFAULT equ 0
        LMD_ALLOWUNINDEXABLENETWORKLOCATIONS equ 1h

        DEFINE_ENUM_FLAG_OPERATORS(LIBRARYMANAGEDIALOGOPTIONS)
        @DefProto DllImport, SHShowManageLibraryUI, WIN_STD_CALL_CONV,, <:ptr IShellItem, :HWND, :LPCWSTR, :LPCWSTR, :LIBRARYMANAGEDIALOGOPTIONS>, 20
        @DefProto DllImport, SHResolveLibrary, WIN_STD_CALL_CONV,, <:ptr IShellItem>, 4
        ;[...]
      endif
    endif
    if (NTDDI_VERSION ge NTDDI_VISTA)
      externdef __MIDL_itf_shobjidl_core_0000_0162_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0162_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IAssocHandlerInvoker_INTERFACE_DEFINED__
        __IAssocHandlerInvoker_INTERFACE_DEFINED__ equ <>
        externdef IID_IAssocHandlerInvoker:IID
        ;[...]
        COM_INTERFACE_BEG IAssocHandlerInvoker, IUnknown, <92218CAB-ECAA-4335-8133-807FD234C2EE>
          COM_MTD_STD SupportsSelection
          COM_MTD_STD Invoke
        COM_INTERFACE_END
      endif
      AHTYPE typedef SDWORD
      AHTYPE_UNDEFINED equ 0
      AHTYPE_USER_APPLICATION equ 8h
      AHTYPE_ANY_APPLICATION equ 10h
      AHTYPE_MACHINEDEFAULT equ 20h
      AHTYPE_PROGID equ 40h
      AHTYPE_APPLICATION equ 80h
      AHTYPE_CLASS_APPLICATION equ 100h
      AHTYPE_ANY_PROGID equ 200h

      DEFINE_ENUM_FLAG_OPERATORS(AHTYPE)
      externdef __MIDL_itf_shobjidl_core_0000_0163_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0163_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IAssocHandler_INTERFACE_DEFINED__
        __IAssocHandler_INTERFACE_DEFINED__ equ <>
        externdef IID_IAssocHandler:IID
        ;[...]
        COM_INTERFACE_BEG IAssocHandler, IUnknown, <F04061AC-1659-4a3f-A954-775AA57FC083>
          COM_MTD_STD GetName, ptr LPWSTR
          COM_MTD_STD GetUIName, ptr LPWSTR
          COM_MTD_STD GetIconLocation, ptr LPWSTR, ptr SDWORD
          COM_MTD_STD IsRecommended
          COM_MTD_STD MakeDefault, LPCWSTR
          COM_MTD_STD Invoke, ptr IDataObject
          COM_MTD_STD CreateInvoker, ptr IDataObject, ptr ptr IAssocHandlerInvoker
        COM_INTERFACE_END
      endif
      ifndef __IEnumAssocHandlers_INTERFACE_DEFINED__
        __IEnumAssocHandlers_INTERFACE_DEFINED__ equ <>
        externdef IID_IEnumAssocHandlers:IID
        ;[...]
        COM_INTERFACE_BEG IEnumAssocHandlers, IUnknown, <973810ae-9599-4b88-9e4d-6ee98c9552da>
          COM_MTD_STD Next, ULONG, ptr ptr IAssocHandler, ptr ULONG
        COM_INTERFACE_END
      endif
      ASSOC_FILTER typedef SDWORD
      ASSOC_FILTER_NONE equ 0
      ASSOC_FILTER_RECOMMENDED equ 1h

      DEFINE_ENUM_FLAG_OPERATORS(ASSOC_FILTER)
      @DefProto DllImport, SHAssocEnumHandlers, WIN_STD_CALL_CONV,, <:PCWSTR, :ASSOC_FILTER, :ptr ptr IEnumAssocHandlers>, 12
    endif
    if (NTDDI_VERSION ge NTDDI_WIN7)
      @DefProto DllImport, SHAssocEnumHandlersForProtocolByApplication, WIN_STD_CALL_CONV,, <:PCWSTR, :REFIID, :ptr ptr>, 12
    endif
    if (NTDDI_VERSION ge NTDDI_WIN8)
      externdef __MIDL_itf_shobjidl_core_0000_0165_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0165_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IDataObjectProvider_INTERFACE_DEFINED__
        __IDataObjectProvider_INTERFACE_DEFINED__ equ <>
        externdef IID_IDataObjectProvider:IID
        ;[...]
        COM_INTERFACE_BEG IDataObjectProvider, IUnknown, <3D25F6D6-4B2A-433c-9184-7C33AD35D001>
          COM_MTD_STD GetDataObject, ptr ptr IDataObject
          COM_MTD_STD SetDataObject, ptr IDataObject
        COM_INTERFACE_END
      endif
      ifndef __IDataTransferManagerInterop_INTERFACE_DEFINED__
        __IDataTransferManagerInterop_INTERFACE_DEFINED__ equ <>
        externdef IID_IDataTransferManagerInterop:IID
        ;[...]
        COM_INTERFACE_BEG IDataTransferManagerInterop, IUnknown, <3A3DCD6C-3EAB-43DC-BCDE-45671CE800C8>
          COM_MTD_STD GetForWindow, HWND, REFIID, ptr ptr
          COM_MTD_STD ShowShareUIForWindow, HWND
        COM_INTERFACE_END
      endif
    endif
    if (NTDDI_VERSION ge NTDDI_WIN8)
      externdef __MIDL_itf_shobjidl_core_0000_0167_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0167_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IFrameworkInputPaneHandler_INTERFACE_DEFINED__
        __IFrameworkInputPaneHandler_INTERFACE_DEFINED__ equ <>
        externdef IID_IFrameworkInputPaneHandler:IID
        ;[...]
        COM_INTERFACE_BEG IFrameworkInputPaneHandler, IUnknown, <226C537B-1E76-4D9E-A760-33DB29922F18>
          COM_MTD_STD Showing, ptr RECT, BOOL
          COM_MTD_STD Hiding, BOOL
        COM_INTERFACE_END
      endif
      ifndef __IFrameworkInputPane_INTERFACE_DEFINED__
        __IFrameworkInputPane_INTERFACE_DEFINED__ equ <>
        externdef IID_IFrameworkInputPane:IID
        ;[...]
        COM_INTERFACE_BEG IFrameworkInputPane, IUnknown, <5752238B-24F0-495A-82F1-2FD593056796>
          COM_MTD_STD Advise, ptr IUnknown, ptr IFrameworkInputPaneHandler, ptr DWORD
          COM_MTD_STD AdviseWithHWND, HWND, ptr IFrameworkInputPaneHandler, ptr DWORD
          COM_MTD_STD Unadvise, DWORD
          COM_MTD_STD Location, ptr RECT
        COM_INTERFACE_END
      endif
      ifndef PROP_CONTRACT_DELEGATE
        PROP_CONTRACT_DELEGATE equ <L("ContractDelegate")>
      endif
      SetContractDelegateWindow proto WIN_STD_CALL_CONV :HWND, :HWND
    endif
    if (NTDDI_VERSION ge NTDDI_WIN8)
      MONITOR_APP_VISIBILITY typedef SDWORD
      MAV_UNKNOWN equ 0
      MAV_NO_APP_VISIBLE equ 1
      MAV_APP_VISIBLE equ 2

      externdef __MIDL_itf_shobjidl_core_0000_0169_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0169_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IAppVisibilityEvents_INTERFACE_DEFINED__
        __IAppVisibilityEvents_INTERFACE_DEFINED__ equ <>
        externdef IID_IAppVisibilityEvents:IID
        ;[...]
        COM_INTERFACE_BEG IAppVisibilityEvents, IUnknown, <6584CE6B-7D82-49C2-89C9-C6BC02BA8C38>
          COM_MTD_STD AppVisibilityOnMonitorChanged, HMONITOR, MONITOR_APP_VISIBILITY, MONITOR_APP_VISIBILITY
          COM_MTD_STD LauncherVisibilityChange, BOOL
        COM_INTERFACE_END
      endif
      ifndef __IAppVisibility_INTERFACE_DEFINED__
        __IAppVisibility_INTERFACE_DEFINED__ equ <>
        externdef IID_IAppVisibility:IID
        ;[...]
        COM_INTERFACE_BEG IAppVisibility, IUnknown, <2246EA2D-CAEA-4444-A3C4-6DE827E44313>
          COM_MTD_STD GetAppVisibilityOnMonitor, HMONITOR, ptr MONITOR_APP_VISIBILITY
          COM_MTD_STD IsLauncherVisible, ptr BOOL
          COM_MTD_STD Advise, ptr IAppVisibilityEvents, ptr DWORD
          COM_MTD_STD Unadvise, DWORD
        COM_INTERFACE_END
      endif
      ;[...]
      PACKAGE_EXECUTION_STATE typedef SDWORD
      PES_UNKNOWN equ 0
      PES_RUNNING equ 1
      PES_SUSPENDING equ 2
      PES_SUSPENDED equ 3
      PES_TERMINATED equ 4

      externdef __MIDL_itf_shobjidl_core_0000_0171_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0171_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IPackageExecutionStateChangeNotification_INTERFACE_DEFINED__
        __IPackageExecutionStateChangeNotification_INTERFACE_DEFINED__ equ <>
        externdef IID_IPackageExecutionStateChangeNotification:IID
        ;[...]
        COM_INTERFACE_BEG IPackageExecutionStateChangeNotification, IUnknown, <1BB12A62-2AD8-432B-8CCF-0C2C52AFCD5B>
          COM_MTD_STD OnStateChanged, LPCWSTR, PACKAGE_EXECUTION_STATE
        COM_INTERFACE_END
      endif
      ifndef __IPackageDebugSettings_INTERFACE_DEFINED__
        __IPackageDebugSettings_INTERFACE_DEFINED__ equ <>
        externdef IID_IPackageDebugSettings:IID
        ;[...]
        COM_INTERFACE_BEG IPackageDebugSettings, IUnknown, <F27C3930-8029-4AD1-94E3-3DBA417810C1>
          COM_MTD_STD EnableDebugging, LPCWSTR, LPCWSTR, PZZWSTR
          COM_MTD_STD DisableDebugging, LPCWSTR
          COM_MTD_STD Suspend, LPCWSTR
          COM_MTD_STD Resume, LPCWSTR
          COM_MTD_STD TerminateAllProcesses, LPCWSTR
          COM_MTD_STD SetTargetSessionId, ULONG
          COM_MTD_STD EnumerateBackgroundTasks, LPCWSTR, ptr ULONG, ptr LPCGUID, ptr ptr LPCWSTR
          COM_MTD_STD ActivateBackgroundTask, LPCGUID
          COM_MTD_STD StartServicing, LPCWSTR
          COM_MTD_STD StopServicing, LPCWSTR
          COM_MTD_STD StartSessionRedirection, LPCWSTR, ULONG
          COM_MTD_STD StopSessionRedirection, LPCWSTR
          COM_MTD_STD GetPackageExecutionState, LPCWSTR, ptr PACKAGE_EXECUTION_STATE
          COM_MTD_STD RegisterForPackageStateChanges, LPCWSTR, ptr IPackageExecutionStateChangeNotification, ptr DWORD
          COM_MTD_STD UnregisterForPackageStateChanges, DWORD
        COM_INTERFACE_END
      endif
      ifndef __IPackageDebugSettings2_INTERFACE_DEFINED__
        __IPackageDebugSettings2_INTERFACE_DEFINED__ equ <>
        externdef IID_IPackageDebugSettings2:IID
        ;[...]
        COM_INTERFACE_BEG IPackageDebugSettings2, IPackageDebugSettings, <6E3194BB-AB82-4D22-93F5-FABDA40E7B16>
          COM_MTD_STD EnumerateApps, LPCWSTR, ptr ULONG, ptr ptr LPWSTR, ptr ptr LPWSTR
        COM_INTERFACE_END
      endif
      ifndef __ISuspensionDependencyManager_INTERFACE_DEFINED__
        __ISuspensionDependencyManager_INTERFACE_DEFINED__ equ <>
        externdef IID_ISuspensionDependencyManager:IID
        ;[...]
        COM_INTERFACE_BEG ISuspensionDependencyManager, IUnknown, <52B83A42-2543-416A-81D9-C0DE7969C8B3>
          COM_MTD_STD RegisterAsChild, HANDLE
          COM_MTD_STD GroupChildWithParent, HANDLE
          COM_MTD_STD UngroupChildFromParent, HANDLE
        COM_INTERFACE_END
      endif
      AHE_TYPE typedef SDWORD
      AHE_DESKTOP equ 0
      AHE_IMMERSIVE equ 1

      externdef __MIDL_itf_shobjidl_core_0000_0175_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0175_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IExecuteCommandApplicationHostEnvironment_INTERFACE_DEFINED__
        __IExecuteCommandApplicationHostEnvironment_INTERFACE_DEFINED__ equ <>
        externdef IID_IExecuteCommandApplicationHostEnvironment:IID
        ;[...]
        COM_INTERFACE_BEG IExecuteCommandApplicationHostEnvironment, IUnknown, <18B21AA9-E184-4FF0-9F5E-F882D03771B3>
          COM_MTD_STD GetValue, ptr AHE_TYPE
        COM_INTERFACE_END
      endif
      EC_HOST_UI_MODE typedef SDWORD
      ECHUIM_DESKTOP equ 0
      ECHUIM_IMMERSIVE equ (ECHUIM_DESKTOP + 1)
      ECHUIM_SYSTEM_LAUNCHER equ (ECHUIM_IMMERSIVE + 1)

      externdef __MIDL_itf_shobjidl_core_0000_0176_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0176_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IExecuteCommandHost_INTERFACE_DEFINED__
        __IExecuteCommandHost_INTERFACE_DEFINED__ equ <>
        externdef IID_IExecuteCommandHost:IID
        ;[...]
        COM_INTERFACE_BEG IExecuteCommandHost, IUnknown, <4b6832a2-5f04-4c9d-b89d-727a15d103e7>
          COM_MTD_STD GetUIMode, ptr EC_HOST_UI_MODE
        COM_INTERFACE_END
      endif
      SID_ExecuteCommandHost equ <IID_IExecuteCommandHost>
      APPLICATION_VIEW_STATE typedef SDWORD
      AVS_FULLSCREEN_LANDSCAPE equ 0
      AVS_FILLED equ (AVS_FULLSCREEN_LANDSCAPE + 1)
      AVS_SNAPPED equ (AVS_FILLED + 1)
      AVS_FULLSCREEN_PORTRAIT equ (AVS_SNAPPED + 1)

      EDGE_GESTURE_KIND typedef SDWORD
      EGK_TOUCH equ 0
      EGK_KEYBOARD equ (EGK_TOUCH + 1)
      EGK_MOUSE equ (EGK_KEYBOARD + 1)

      externdef __MIDL_itf_shobjidl_core_0000_0177_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0177_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IApplicationDesignModeSettings_INTERFACE_DEFINED__
        __IApplicationDesignModeSettings_INTERFACE_DEFINED__ equ <>
        externdef IID_IApplicationDesignModeSettings:IID
        ;[...]
        COM_INTERFACE_BEG IApplicationDesignModeSettings, IUnknown, <2A3DEE9A-E31D-46D6-8508-BCC597DB3557>
          COM_MTD_STD SetNativeDisplaySize, SIZE_
          COM_MTD_STD SetScaleFactor, DEVICE_SCALE_FACTOR
          COM_MTD_STD SetApplicationViewState, APPLICATION_VIEW_STATE
          COM_MTD_STD ComputeApplicationSize, ptr SIZE_
          COM_MTD_STD IsApplicationViewStateSupported, APPLICATION_VIEW_STATE, SIZE_, DEVICE_SCALE_FACTOR, ptr BOOL
          COM_MTD_STD TriggerEdgeGesture, EDGE_GESTURE_KIND
        COM_INTERFACE_END
      endif
      NATIVE_DISPLAY_ORIENTATION typedef SDWORD
      NDO_LANDSCAPE equ 0
      NDO_PORTRAIT equ (NDO_LANDSCAPE + 1)

      APPLICATION_VIEW_ORIENTATION typedef SDWORD
      AVO_LANDSCAPE equ 0
      AVO_PORTRAIT equ (AVO_LANDSCAPE + 1)

      ADJACENT_DISPLAY_EDGES typedef SDWORD
      ADE_NONE equ 0
      ADE_LEFT equ 1h
      ADE_RIGHT equ 2h

      DEFINE_ENUM_FLAG_OPERATORS(ADJACENT_DISPLAY_EDGES)
      if (NTDDI_VERSION ge NTDDI_WINBLUE)
        APPLICATION_VIEW_MIN_WIDTH typedef SDWORD
        AVMW_DEFAULT equ 0
        AVMW_320 equ 1
        AVMW_500 equ 2

        externdef __MIDL_itf_shobjidl_core_0000_0178_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_shobjidl_core_0000_0178_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IApplicationDesignModeSettings2_INTERFACE_DEFINED__
          __IApplicationDesignModeSettings2_INTERFACE_DEFINED__ equ <>
          externdef IID_IApplicationDesignModeSettings2:IID
          ;[...]
          COM_INTERFACE_BEG IApplicationDesignModeSettings2, IApplicationDesignModeSettings, <490514E1-675A-4D6E-A58D-E54901B4CA2F>
            COM_MTD_STD SetNativeDisplayOrientation, NATIVE_DISPLAY_ORIENTATION
            COM_MTD_STD SetApplicationViewOrientation, APPLICATION_VIEW_ORIENTATION
            COM_MTD_STD SetAdjacentDisplayEdges, ADJACENT_DISPLAY_EDGES
            COM_MTD_STD SetIsOnLockScreen, BOOL
            COM_MTD_STD SetApplicationViewMinWidth, APPLICATION_VIEW_MIN_WIDTH
            COM_MTD_STD GetApplicationSizeBounds, ptr SIZE_, ptr SIZE_
            COM_MTD_STD GetApplicationViewOrientation, SIZE_, ptr APPLICATION_VIEW_ORIENTATION
          COM_INTERFACE_END
        endif
        DEFINE_GUID SID_URLExecutionContext, 0FB5F8EBCh, 0BBB6h, 4D10h, 0A4h, 61h, 77h, 72h, 91h, 0A0h, 90h, 30h
        STR_TAB_REUSE_IDENTIFIER equ <L("Tab Reuse Identifier")>
        STR_REFERRER_IDENTIFIER equ <L("Referrer Identifier")>
        externdef __MIDL_itf_shobjidl_core_0000_0179_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_shobjidl_core_0000_0179_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __ILaunchTargetMonitor_INTERFACE_DEFINED__
          __ILaunchTargetMonitor_INTERFACE_DEFINED__ equ <>
          externdef IID_ILaunchTargetMonitor:IID
          ;[...]
          COM_INTERFACE_BEG ILaunchTargetMonitor, IUnknown, <266FBC7E-490D-46ED-A96B-2274DB252003>
            COM_MTD_STD GetMonitor, ptr HMONITOR
          COM_INTERFACE_END
        endif
        SID_LaunchTargetMonitor equ <__uuidof((struct __declspec(uuid("8D547FA1-CC45-40C8-B7C1-D48C183F13F3")) LaunchTargetMonitor *) 0)>
        APPLICATION_VIEW_SIZE_PREFERENCE typedef SDWORD
        AVSP_DEFAULT equ 0
        AVSP_USE_LESS equ 1
        AVSP_USE_HALF equ 2
        AVSP_USE_MORE equ 3
        AVSP_USE_MINIMUM equ 4
        AVSP_USE_NONE equ 5
        AVSP_CUSTOM equ 6

        externdef __MIDL_itf_shobjidl_core_0000_0180_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_shobjidl_core_0000_0180_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __ILaunchSourceViewSizePreference_INTERFACE_DEFINED__
          __ILaunchSourceViewSizePreference_INTERFACE_DEFINED__ equ <>
          externdef IID_ILaunchSourceViewSizePreference:IID
          ;[...]
          COM_INTERFACE_BEG ILaunchSourceViewSizePreference, IUnknown, <E5AA01F7-1FB8-4830-8720-4E6734CBD5F3>
            COM_MTD_STD GetSourceViewToPosition, ptr HWND
            COM_MTD_STD GetSourceViewSizePreference, ptr APPLICATION_VIEW_SIZE_PREFERENCE
          COM_INTERFACE_END
        endif
        DEFINE_GUID SID_LaunchSourceViewSizePreference, 80605492h, 67d9h, 414fh, 0afh, 89h, 0a1h, 0cdh, 0f1h, 24h, 2bh, 0c1h
        externdef __MIDL_itf_shobjidl_core_0000_0181_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_shobjidl_core_0000_0181_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __ILaunchTargetViewSizePreference_INTERFACE_DEFINED__
          __ILaunchTargetViewSizePreference_INTERFACE_DEFINED__ equ <>
          externdef IID_ILaunchTargetViewSizePreference:IID
          ;[...]
          COM_INTERFACE_BEG ILaunchTargetViewSizePreference, IUnknown, <2F0666C6-12F7-4360-B511-A394A0553725>
            COM_MTD_STD GetTargetViewSizePreference, ptr APPLICATION_VIEW_SIZE_PREFERENCE
          COM_INTERFACE_END
        endif
        DEFINE_GUID SID_LaunchTargetViewSizePreference, 26db2472h, 0b7b7h, 406bh, 97h, 2h, 73h, 0ah, 4eh, 20h, 0d3h, 0bfh
        externdef __MIDL_itf_shobjidl_core_0000_0182_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_shobjidl_core_0000_0182_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __ILaunchSourceAppUserModelId_INTERFACE_DEFINED__
          __ILaunchSourceAppUserModelId_INTERFACE_DEFINED__ equ <>
          externdef IID_ILaunchSourceAppUserModelId:IID
          ;[...]
          COM_INTERFACE_BEG ILaunchSourceAppUserModelId, IUnknown, <989191AC-28FF-4CF0-9584-E0D078BC2396>
            COM_MTD_STD GetAppUserModelId, ptr LPWSTR
          COM_INTERFACE_END
        endif
        DEFINE_GUID SID_LaunchSourceAppUserModelId, 2ce78010h, 74dbh, 48bch, 9ch, 6ah, 10h, 0f3h, 72h, 49h, 57h, 23h
      endif
      externdef __MIDL_itf_shobjidl_core_0000_0183_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0183_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IInitializeWithWindow_INTERFACE_DEFINED__
        __IInitializeWithWindow_INTERFACE_DEFINED__ equ <>
        externdef IID_IInitializeWithWindow:IID
        ;[...]
        COM_INTERFACE_BEG IInitializeWithWindow, IUnknown, <3E68D4BD-7135-4D10-8018-9FB6D9F33FA1>
          COM_MTD_STD Initialize, HWND
        COM_INTERFACE_END
      endif
      ifndef __IHandlerInfo_INTERFACE_DEFINED__
        __IHandlerInfo_INTERFACE_DEFINED__ equ <>
        externdef IID_IHandlerInfo:IID
        ;[...]
        COM_INTERFACE_BEG IHandlerInfo, IUnknown, <997706ef-f880-453b-8118-39e1a2d2655a>
          COM_MTD_STD GetApplicationDisplayName, ptr LPWSTR
          COM_MTD_STD GetApplicationPublisher, ptr LPWSTR
          COM_MTD_STD GetApplicationIconReference, ptr LPWSTR
        COM_INTERFACE_END
      endif
      SID_HandlerInfo equ <IID_IHandlerInfo>
      externdef __MIDL_itf_shobjidl_core_0000_0185_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0185_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IHandlerInfo2_INTERFACE_DEFINED__
        __IHandlerInfo2_INTERFACE_DEFINED__ equ <>
        externdef IID_IHandlerInfo2:IID
        ;[...]
        COM_INTERFACE_BEG IHandlerInfo2, IHandlerInfo, <31cca04c-04d3-4ea9-90de-97b15e87a532>
          COM_MTD_STD GetApplicationId, ptr LPWSTR
        COM_INTERFACE_END
      endif
      ifndef __IHandlerActivationHost_INTERFACE_DEFINED__
        __IHandlerActivationHost_INTERFACE_DEFINED__ equ <>
        externdef IID_IHandlerActivationHost:IID
        ;[...]
        COM_INTERFACE_BEG IHandlerActivationHost, IUnknown, <35094a87-8bb1-4237-96c6-c417eebdb078>
          COM_MTD_STD BeforeCoCreateInstance, REFCLSID, ptr IShellItemArray, ptr IHandlerInfo
          COM_MTD_STD BeforeCreateProcess, LPCWSTR, LPCWSTR, ptr IHandlerInfo
        COM_INTERFACE_END
      endif
      SID_SHandlerActivationHost equ <IID_IHandlerActivationHost>
      if (NTDDI_VERSION ge NTDDI_WIN10)
        externdef __MIDL_itf_shobjidl_core_0000_0187_v0_0_c_ifspec:RPC_IF_HANDLE
        externdef __MIDL_itf_shobjidl_core_0000_0187_v0_0_s_ifspec:RPC_IF_HANDLE
        ifndef __IAppActivationUIInfo_INTERFACE_DEFINED__
          __IAppActivationUIInfo_INTERFACE_DEFINED__ equ <>
          externdef IID_IAppActivationUIInfo:IID
          ;[...]
          COM_INTERFACE_BEG IAppActivationUIInfo, IUnknown, <abad189d-9fa3-4278-b3ca-8ca448a88dcb>
            COM_MTD_STD GetMonitor, ptr HMONITOR
            COM_MTD_STD GetInvokePoint, ptr POINT
            COM_MTD_STD GetShowCommand, ptr SDWORD
            COM_MTD_STD GetShowUI, ptr BOOL
            COM_MTD_STD GetKeyState, ptr DWORD
          COM_INTERFACE_END
        endif
        SID_AppActivationUIInfo equ <IID_IAppActivationUIInfo>
      endif
      DEFINE_GUID SID_ShellExecuteNamedPropertyStore, 0eb84ada2h, 00ffh, 4992h, 83h, 24h, 0edh, 5ch, 0e0h, 61h, 0cbh, 29h
    endif
    if (NTDDI_VERSION ge NTDDI_WINBLUE)
      FLYOUT_PLACEMENT typedef SDWORD
      FP_DEFAULT equ 0
      FP_ABOVE equ (FP_DEFAULT + 1)
      FP_BELOW equ (FP_ABOVE + 1)
      FP_LEFT equ (FP_BELOW + 1)
      FP_RIGHT equ (FP_LEFT + 1)

      externdef __MIDL_itf_shobjidl_core_0000_0188_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0188_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IContactManagerInterop_INTERFACE_DEFINED__
        __IContactManagerInterop_INTERFACE_DEFINED__ equ <>
        externdef IID_IContactManagerInterop:IID
        ;[...]
        COM_INTERFACE_BEG IContactManagerInterop, IUnknown, <99eacba7-e073-43b6-a896-55afe48a0833>
          COM_MTD_STD ShowContactCardForWindow, HWND, ptr IUnknown, ptr RECT, FLYOUT_PLACEMENT
        COM_INTERFACE_END
      endif
    endif
    externdef __MIDL_itf_shobjidl_core_0000_0189_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0189_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IShellIconOverlayIdentifier_INTERFACE_DEFINED__
      __IShellIconOverlayIdentifier_INTERFACE_DEFINED__ equ <>
      externdef IID_IShellIconOverlayIdentifier:IID
      ;[...]
      COM_INTERFACE_BEG IShellIconOverlayIdentifier, IUnknown, <0c6c4200-c589-11d0-999a-00c04fd655e1>
        COM_MTD_STD IsMemberOf, LPCWSTR, DWORD
        COM_MTD_STD GetOverlayInfo, LPWSTR, SDWORD, ptr SDWORD, ptr DWORD
        COM_MTD_STD GetPriority, ptr SDWORD
      COM_INTERFACE_END
    endif
    ISIOI_ICONFILE equ 00000001h
    ISIOI_ICONINDEX equ 00000002h
    if (NTDDI_VERSION ge NTDDI_WIN10_RS4)
      externdef __MIDL_itf_shobjidl_core_0000_0190_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0190_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __IBannerNotificationHandler_INTERFACE_DEFINED__
        __IBannerNotificationHandler_INTERFACE_DEFINED__ equ <>
        BANNER_NOTIFICATION_EVENT typedef SDWORD
        BNE_Rendered equ 0
        BNE_Hovered equ (BNE_Rendered + 1)
        BNE_Closed equ (BNE_Hovered + 1)
        BNE_Dismissed equ (BNE_Closed + 1)
        BNE_Button1Clicked equ (BNE_Dismissed + 1)
        BNE_Button2Clicked equ (BNE_Button1Clicked + 1)

        BANNER_NOTIFICATION struct @Align
          event_ BANNER_NOTIFICATION_EVENT ?
          providerIdentity LPCWSTR ?
          contentId LPCWSTR ?
        BANNER_NOTIFICATION ends
        externdef IID_IBannerNotificationHandler:IID
        ;[...]
        COM_INTERFACE_BEG IBannerNotificationHandler, IUnknown, <8d7b2ba7-db05-46a8-823c-d2b6de08ee91>
          COM_MTD_STD OnBannerEvent, ptr BANNER_NOTIFICATION
        COM_INTERFACE_END
      endif
    endif
    if (NTDDI_VERSION ge NTDDI_VISTA)
      SORT_ORDER_TYPE typedef SDWORD
      SOT_DEFAULT equ 0
      SOT_IGNORE_FOLDERNESS equ 1

      externdef __MIDL_itf_shobjidl_core_0000_0191_v0_0_c_ifspec:RPC_IF_HANDLE
      externdef __MIDL_itf_shobjidl_core_0000_0191_v0_0_s_ifspec:RPC_IF_HANDLE
      ifndef __ISortColumnArray_INTERFACE_DEFINED__
        __ISortColumnArray_INTERFACE_DEFINED__ equ <>
        externdef IID_ISortColumnArray:IID
        ;[...]
        COM_INTERFACE_BEG ISortColumnArray, IUnknown, <6dfc60fb-f2e9-459b-beb5-288f1a7c7d54>
          COM_MTD_STD GetCount, ptr UINT
          COM_MTD_STD GetAt, UINT, ptr SORTCOLUMN
          COM_MTD_STD GetSortType, ptr SORT_ORDER_TYPE
        COM_INTERFACE_END
      endif
    endif
    externdef __MIDL_itf_shobjidl_core_0000_0192_v0_0_c_ifspec:RPC_IF_HANDLE
    externdef __MIDL_itf_shobjidl_core_0000_0192_v0_0_s_ifspec:RPC_IF_HANDLE
    ifndef __IPropertyKeyStore_INTERFACE_DEFINED__
      __IPropertyKeyStore_INTERFACE_DEFINED__ equ <>
      externdef IID_IPropertyKeyStore:IID
      ;[...]
      COM_INTERFACE_BEG IPropertyKeyStore, IUnknown, <75BD59AA-F23B-4963-ABA4-0B355752A91B>
        COM_MTD_STD GetKeyCount, ptr SDWORD
        COM_MTD_STD GetKeyAt, SDWORD, ptr PROPERTYKEY
        COM_MTD_STD AppendKey, REFPROPERTYKEY
        COM_MTD_STD DeleteKey, SDWORD
        COM_MTD_STD IsKeyInStore, REFPROPERTYKEY
        COM_MTD_STD RemoveKey, REFPROPERTYKEY
      COM_INTERFACE_END
    endif
  endif
  externdef __MIDL_itf_shobjidl_core_0000_0193_v0_0_c_ifspec:RPC_IF_HANDLE
  externdef __MIDL_itf_shobjidl_core_0000_0193_v0_0_s_ifspec:RPC_IF_HANDLE
  @ProtoOnce BSTR_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr BSTR>
  @ProtoOnce BSTR_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr BSTR>
  @ProtoOnce BSTR_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr BSTR>
  @ProtoOnce BSTR_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BSTR>
  @ProtoOnce HACCEL_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HACCEL>
  @ProtoOnce HACCEL_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HACCEL>
  @ProtoOnce HACCEL_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HACCEL>
  @ProtoOnce HACCEL_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HACCEL>
  @ProtoOnce HBITMAP_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HBITMAP>
  @ProtoOnce HBITMAP_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HBITMAP>
  @ProtoOnce HBITMAP_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HBITMAP>
  @ProtoOnce HBITMAP_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HBITMAP>
  @ProtoOnce HGLOBAL_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HGLOBAL>
  @ProtoOnce HGLOBAL_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HGLOBAL>
  @ProtoOnce HGLOBAL_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HGLOBAL>
  @ProtoOnce HGLOBAL_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HGLOBAL>
  @ProtoOnce HICON_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HICON>
  @ProtoOnce HICON_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HICON>
  @ProtoOnce HICON_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HICON>
  @ProtoOnce HICON_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HICON>
  @ProtoOnce HMENU_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HMENU>
  @ProtoOnce HMENU_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HMENU>
  @ProtoOnce HMENU_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HMENU>
  @ProtoOnce HMENU_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HMENU>
  @ProtoOnce HMONITOR_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HMONITOR>
  @ProtoOnce HMONITOR_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HMONITOR>
  @ProtoOnce HMONITOR_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HMONITOR>
  @ProtoOnce HMONITOR_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HMONITOR>
  @ProtoOnce HWND_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HWND>
  @ProtoOnce HWND_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HWND>
  @ProtoOnce HWND_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HWND>
  @ProtoOnce HWND_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HWND>
  @ProtoOnce LPSAFEARRAY_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr LPSAFEARRAY>
  @ProtoOnce LPSAFEARRAY_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr LPSAFEARRAY>
  @ProtoOnce LPSAFEARRAY_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr LPSAFEARRAY>
  @ProtoOnce LPSAFEARRAY_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr LPSAFEARRAY>
  @ProtoOnce PCIDLIST_ABSOLUTE_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr PCIDLIST_ABSOLUTE>
  @ProtoOnce PCIDLIST_ABSOLUTE_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr PCIDLIST_ABSOLUTE>
  @ProtoOnce PCIDLIST_ABSOLUTE_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr PCIDLIST_ABSOLUTE>
  @ProtoOnce PCIDLIST_ABSOLUTE_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr PCIDLIST_ABSOLUTE>
  @ProtoOnce PCUIDLIST_RELATIVE_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr PCUIDLIST_RELATIVE>
  @ProtoOnce PCUIDLIST_RELATIVE_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr PCUIDLIST_RELATIVE>
  @ProtoOnce PCUIDLIST_RELATIVE_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr PCUIDLIST_RELATIVE>
  @ProtoOnce PCUIDLIST_RELATIVE_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr PCUIDLIST_RELATIVE>
  @ProtoOnce PCUITEMID_CHILD_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr PCUITEMID_CHILD>
  @ProtoOnce PCUITEMID_CHILD_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr PCUITEMID_CHILD>
  @ProtoOnce PCUITEMID_CHILD_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr PCUITEMID_CHILD>
  @ProtoOnce PCUITEMID_CHILD_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr PCUITEMID_CHILD>
  @ProtoOnce PIDLIST_ABSOLUTE_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr PIDLIST_ABSOLUTE>
  @ProtoOnce PIDLIST_ABSOLUTE_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr PIDLIST_ABSOLUTE>
  @ProtoOnce PIDLIST_ABSOLUTE_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr PIDLIST_ABSOLUTE>
  @ProtoOnce PIDLIST_ABSOLUTE_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr PIDLIST_ABSOLUTE>
  @ProtoOnce PIDLIST_RELATIVE_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr PIDLIST_RELATIVE>
  @ProtoOnce PIDLIST_RELATIVE_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr PIDLIST_RELATIVE>
  @ProtoOnce PIDLIST_RELATIVE_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr PIDLIST_RELATIVE>
  @ProtoOnce PIDLIST_RELATIVE_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr PIDLIST_RELATIVE>
  @ProtoOnce PITEMID_CHILD_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr PITEMID_CHILD>
  @ProtoOnce PITEMID_CHILD_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr PITEMID_CHILD>
  @ProtoOnce PITEMID_CHILD_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr PITEMID_CHILD>
  @ProtoOnce PITEMID_CHILD_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr PITEMID_CHILD>
  @ProtoOnce VARIANT_UserSize, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr VARIANT>
  @ProtoOnce VARIANT_UserMarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr VARIANT>
  @ProtoOnce VARIANT_UserUnmarshal, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr VARIANT>
  @ProtoOnce VARIANT_UserFree, <WIN_STD_CALL_CONV :ptr DWORD, :ptr VARIANT>
  @ProtoOnce BSTR_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr BSTR>
  @ProtoOnce BSTR_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr BSTR>
  @ProtoOnce BSTR_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr BSTR>
  @ProtoOnce BSTR_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BSTR>
  @ProtoOnce HACCEL_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HACCEL>
  @ProtoOnce HACCEL_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HACCEL>
  @ProtoOnce HACCEL_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HACCEL>
  @ProtoOnce HACCEL_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HACCEL>
  @ProtoOnce HBITMAP_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HBITMAP>
  @ProtoOnce HBITMAP_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HBITMAP>
  @ProtoOnce HBITMAP_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HBITMAP>
  @ProtoOnce HBITMAP_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HBITMAP>
  @ProtoOnce HGLOBAL_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HGLOBAL>
  @ProtoOnce HGLOBAL_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HGLOBAL>
  @ProtoOnce HGLOBAL_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HGLOBAL>
  @ProtoOnce HGLOBAL_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HGLOBAL>
  @ProtoOnce HICON_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HICON>
  @ProtoOnce HICON_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HICON>
  @ProtoOnce HICON_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HICON>
  @ProtoOnce HICON_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HICON>
  @ProtoOnce HMENU_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HMENU>
  @ProtoOnce HMENU_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HMENU>
  @ProtoOnce HMENU_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HMENU>
  @ProtoOnce HMENU_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HMENU>
  @ProtoOnce HMONITOR_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HMONITOR>
  @ProtoOnce HMONITOR_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HMONITOR>
  @ProtoOnce HMONITOR_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HMONITOR>
  @ProtoOnce HMONITOR_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HMONITOR>
  @ProtoOnce HWND_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr HWND>
  @ProtoOnce HWND_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HWND>
  @ProtoOnce HWND_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr HWND>
  @ProtoOnce HWND_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr HWND>
  @ProtoOnce LPSAFEARRAY_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr LPSAFEARRAY>
  @ProtoOnce LPSAFEARRAY_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr LPSAFEARRAY>
  @ProtoOnce LPSAFEARRAY_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr LPSAFEARRAY>
  @ProtoOnce LPSAFEARRAY_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr LPSAFEARRAY>
  @ProtoOnce PCIDLIST_ABSOLUTE_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr PCIDLIST_ABSOLUTE>
  @ProtoOnce PCIDLIST_ABSOLUTE_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr PCIDLIST_ABSOLUTE>
  @ProtoOnce PCIDLIST_ABSOLUTE_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr PCIDLIST_ABSOLUTE>
  @ProtoOnce PCIDLIST_ABSOLUTE_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr PCIDLIST_ABSOLUTE>
  @ProtoOnce PCUIDLIST_RELATIVE_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr PCUIDLIST_RELATIVE>
  @ProtoOnce PCUIDLIST_RELATIVE_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr PCUIDLIST_RELATIVE>
  @ProtoOnce PCUIDLIST_RELATIVE_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr PCUIDLIST_RELATIVE>
  @ProtoOnce PCUIDLIST_RELATIVE_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr PCUIDLIST_RELATIVE>
  @ProtoOnce PCUITEMID_CHILD_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr PCUITEMID_CHILD>
  @ProtoOnce PCUITEMID_CHILD_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr PCUITEMID_CHILD>
  @ProtoOnce PCUITEMID_CHILD_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr PCUITEMID_CHILD>
  @ProtoOnce PCUITEMID_CHILD_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr PCUITEMID_CHILD>
  @ProtoOnce PIDLIST_ABSOLUTE_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr PIDLIST_ABSOLUTE>
  @ProtoOnce PIDLIST_ABSOLUTE_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr PIDLIST_ABSOLUTE>
  @ProtoOnce PIDLIST_ABSOLUTE_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr PIDLIST_ABSOLUTE>
  @ProtoOnce PIDLIST_ABSOLUTE_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr PIDLIST_ABSOLUTE>
  @ProtoOnce PIDLIST_RELATIVE_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr PIDLIST_RELATIVE>
  @ProtoOnce PIDLIST_RELATIVE_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr PIDLIST_RELATIVE>
  @ProtoOnce PIDLIST_RELATIVE_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr PIDLIST_RELATIVE>
  @ProtoOnce PIDLIST_RELATIVE_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr PIDLIST_RELATIVE>
  @ProtoOnce PITEMID_CHILD_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr PITEMID_CHILD>
  @ProtoOnce PITEMID_CHILD_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr PITEMID_CHILD>
  @ProtoOnce PITEMID_CHILD_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr PITEMID_CHILD>
  @ProtoOnce PITEMID_CHILD_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr PITEMID_CHILD>
  @ProtoOnce VARIANT_UserSize64, <WIN_STD_CALL_CONV :ptr DWORD, :DWORD, :ptr VARIANT>
  @ProtoOnce VARIANT_UserMarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr VARIANT>
  @ProtoOnce VARIANT_UserUnmarshal64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr BYTE, :ptr VARIANT>
  @ProtoOnce VARIANT_UserFree64, <WIN_STD_CALL_CONV :ptr DWORD, :ptr VARIANT>
  @ProtoOnce IContextMenu_QueryContextMenu_Proxy, <WIN_STD_CALL_CONV :ptr IContextMenu, :HMENU, :UINT, :UINT, :UINT, :UINT>
  @ProtoOnce IContextMenu_QueryContextMenu_Stub, <WIN_STD_CALL_CONV :ptr IContextMenu, :HMENU, :UINT, :UINT, :UINT, :UINT, :ptr UINT, :ptr ptr HANDLE, :ptr ptr ULONG>
  @ProtoOnce IContextMenu_InvokeCommand_Proxy, <WIN_STD_CALL_CONV :ptr IContextMenu, :ptr CMINVOKECOMMANDINFO>
  @ProtoOnce IContextMenu_InvokeCommand_Stub, <WIN_STD_CALL_CONV :ptr IContextMenu, :ptr CMINVOKECOMMANDINFOEX_REMOTE>
  @ProtoOnce IContextMenu_GetCommandString_Proxy, <WIN_STD_CALL_CONV :ptr IContextMenu, :UINT_PTR, :UINT, :ptr UINT, :ptr CHAR, :UINT>
  @ProtoOnce IContextMenu_GetCommandString_Stub, <WIN_STD_CALL_CONV :ptr IContextMenu, :UINT_PTR, :UINT, :ptr UINT, :ptr CHAR, :UINT>
  @ProtoOnce IContextMenu2_HandleMenuMsg_Proxy, <WIN_STD_CALL_CONV :ptr IContextMenu2, :UINT, :WPARAM, :LPARAM>
  @ProtoOnce IContextMenu2_HandleMenuMsg_Stub, <WIN_STD_CALL_CONV :ptr IContextMenu2, :UINT, :WPARAM, :LPARAM>
  @ProtoOnce IContextMenu3_HandleMenuMsg2_Proxy, <WIN_STD_CALL_CONV :ptr IContextMenu3, :UINT, :WPARAM, :LPARAM, :ptr LRESULT>
  @ProtoOnce IContextMenu3_HandleMenuMsg2_Stub, <WIN_STD_CALL_CONV :ptr IContextMenu3, :UINT, :WPARAM, :LPARAM, :ptr LRESULT>
  @ProtoOnce IEnumIDList_Next_Proxy, <WIN_STD_CALL_CONV :ptr IEnumIDList, :ULONG, :ptr PITEMID_CHILD, :ptr ULONG>
  @ProtoOnce IEnumIDList_Next_Stub, <WIN_STD_CALL_CONV :ptr IEnumIDList, :ULONG, :ptr PITEMID_CHILD, :ptr ULONG>
  @ProtoOnce IEnumFullIDList_Next_Proxy, <WIN_STD_CALL_CONV :ptr IEnumFullIDList, :ULONG, :ptr PIDLIST_ABSOLUTE, :ptr ULONG>
  @ProtoOnce IEnumFullIDList_Next_Stub, <WIN_STD_CALL_CONV :ptr IEnumFullIDList, :ULONG, :ptr PIDLIST_ABSOLUTE, :ptr ULONG>
  @ProtoOnce IShellFolder_SetNameOf_Proxy, <WIN_STD_CALL_CONV :ptr IShellFolder, :HWND, :PCUITEMID_CHILD, :LPCWSTR, :SHGDNF, :ptr PITEMID_CHILD>
  @ProtoOnce IShellFolder_SetNameOf_Stub, <WIN_STD_CALL_CONV :ptr IShellFolder, :HWND, :PCUITEMID_CHILD, :LPCWSTR, :SHGDNF, :ptr PITEMID_CHILD>
  @ProtoOnce IFolderView2_GetGroupBy_Proxy, <WIN_STD_CALL_CONV :ptr IFolderView2, :ptr PROPERTYKEY, :ptr BOOL>
  @ProtoOnce IFolderView2_GetGroupBy_Stub, <WIN_STD_CALL_CONV :ptr IFolderView2, :ptr PROPERTYKEY, :ptr BOOL>
  @ProtoOnce IEnumShellItems_Next_Proxy, <WIN_STD_CALL_CONV :ptr IEnumShellItems, :ULONG, :ptr ptr IShellItem, :ptr ULONG>
  @ProtoOnce IEnumShellItems_Next_Stub, <WIN_STD_CALL_CONV :ptr IEnumShellItems, :ULONG, :ptr ptr IShellItem, :ptr ULONG>
  @ProtoOnce IShellExtInit_Initialize_Proxy, <WIN_STD_CALL_CONV :ptr IShellExtInit, :PCIDLIST_ABSOLUTE, :ptr IDataObject, :HKEY>
  @ProtoOnce IShellExtInit_Initialize_Stub, <WIN_STD_CALL_CONV :ptr IShellExtInit, :PCIDLIST_ABSOLUTE, :ptr IDataObject, :HANDLE>
  @ProtoOnce IParentAndItem_GetParentAndItem_Proxy, <WIN_STD_CALL_CONV :ptr IParentAndItem, :ptr PIDLIST_ABSOLUTE, :ptr ptr IShellFolder, :ptr PITEMID_CHILD>
  @ProtoOnce IParentAndItem_GetParentAndItem_Stub, <WIN_STD_CALL_CONV :ptr IParentAndItem, :ptr PIDLIST_ABSOLUTE, :ptr ptr IShellFolder, :ptr PITEMID_CHILD>
  @ProtoOnce IEnumObjects_Next_Proxy, <WIN_STD_CALL_CONV :ptr IEnumObjects, :ULONG, :REFIID, :ptr ptr, :ptr ULONG>
  @ProtoOnce IEnumObjects_Next_Stub, <WIN_STD_CALL_CONV :ptr IEnumObjects, :ULONG, :REFIID, :ptr ptr, :ptr ULONG>
  @ProtoOnce IBandSite_QueryBand_Proxy, <WIN_STD_CALL_CONV :ptr IBandSite, :DWORD, :ptr ptr IDeskBand, :ptr DWORD, :LPWSTR, :SDWORD>
  @ProtoOnce IBandSite_QueryBand_Stub, <WIN_STD_CALL_CONV :ptr IBandSite, :DWORD, :ptr ptr IDeskBand, :ptr DWORD, :LPWSTR, :SDWORD>
  @ProtoOnce IModalWindow_Show_Proxy, <WIN_STD_CALL_CONV :ptr IModalWindow, :HWND>
  @ProtoOnce IModalWindow_Show_Stub, <WIN_STD_CALL_CONV :ptr IModalWindow, :HWND>
  @ProtoOnce IKnownFolderManager_Redirect_Proxy, <WIN_STD_CALL_CONV :ptr IKnownFolderManager, :REFKNOWNFOLDERID, :HWND, :KF_REDIRECT_FLAGS, :LPCWSTR, :UINT, :ptr KNOWNFOLDERID, :ptr LPWSTR>
  @ProtoOnce IKnownFolderManager_Redirect_Stub, <WIN_STD_CALL_CONV :ptr IKnownFolderManager, :REFKNOWNFOLDERID, :HWND, :KF_REDIRECT_FLAGS, :LPCWSTR, :UINT, :ptr GUID, :ptr LPWSTR>
  @ProtoOnce IEnumExplorerCommand_Next_Proxy, <WIN_STD_CALL_CONV :ptr IEnumExplorerCommand, :ULONG, :ptr ptr IExplorerCommand, :ptr ULONG>
  @ProtoOnce IEnumExplorerCommand_Next_Stub, <WIN_STD_CALL_CONV :ptr IEnumExplorerCommand, :ULONG, :ptr ptr IExplorerCommand, :ptr ULONG>
  ;[...]
endif
