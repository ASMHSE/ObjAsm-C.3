;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\um\shlobj.h
;             Created on (UTC) 27/11/2026 12:29:29
;             Last modified on (UTC) 11/09/2021 15:40:36

ifndef _SHLOBJ_H_
  _SHLOBJ_H_ equ <>
  include winapifamily.inc
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    ifndef _MSC_EXTENSIONS
    endif
    ifndef SNDMSG
      ;[...]
      ifndef SNDMSG
      SNDMSG equ <SendMessage>
      endif
    endif
    ifndef WINSHELLAPI
      if Defined(_SHELL32_)
        ifndef WINSHELLAPI
        WINSHELLAPI equ <>
        endif
      else
        ifndef WINSHELLAPI
        WINSHELLAPI equ <DECLSPEC_IMPORT>
        endif
      endif
    endif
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
    ifndef SHDOCAPI
      if Defined(_SHDOCVW_)
        ifndef SHDOCAPI
        SHDOCAPI equ <STDAPI>
        endif
        SHDOCAPI_ macro type_
          exitm <STDAPI_(type_)>
        endm
      else
        ifndef SHDOCAPI
        SHDOCAPI equ <EXTERN_C DECLSPEC_IMPORT HRESULT STDAPICALLTYPE>
        endif
        SHDOCAPI_ macro type_
          exitm <EXTERN_C DECLSPEC_IMPORT type_ STDAPICALLTYPE>
        endm
      endif
    endif
    ifndef SHSTDDOCAPI
      if Defined(_SHDOCVW_) or Defined(_SHELL32_)
        SHSTDDOCAPI equ <STDAPI>
        SHSTDDOCAPI_ macro type_
          exitm <STDAPI_(type_)>
        endm
      else
        ifndef SHSTDDOCAPI
        SHSTDDOCAPI equ <EXTERN_C DECLSPEC_IMPORT HRESULT STDAPICALLTYPE>
        endif
        SHSTDDOCAPI_ macro type_
          exitm <EXTERN_C DECLSPEC_IMPORT type_ STDAPICALLTYPE>
        endm
      endif
    endif
    ifndef BROWSEUIAPI
      if Defined(_BROWSEUI_)
        BROWSEUIAPI equ <STDAPI>
        BROWSEUIAPI_ macro type_
          exitm <STDAPI_(type_)>
        endm
      else
        ifndef BROWSEUIAPI
        BROWSEUIAPI equ <EXTERN_C DECLSPEC_IMPORT HRESULT STDAPICALLTYPE>
        endif
        BROWSEUIAPI_ macro type_
          exitm <EXTERN_C DECLSPEC_IMPORT type_ STDAPICALLTYPE>
        endm
      endif
    endif
    ifndef SHFOLDERAPI
      if Defined(_SHFOLDER_) or Defined(_SHELL32_)
        SHFOLDERAPI equ <STDAPI>
      else
        ifndef SHFOLDERAPI
        SHFOLDERAPI equ <EXTERN_C DECLSPEC_IMPORT HRESULT STDAPICALLTYPE>
        endif
      endif
    endif
    include ole2.inc
    ifndef _PRSHT_H_
      include prsht.inc
    endif
    ifndef _INC_COMMCTRL
      include commctrl.inc
    endif
    include shtypes.inc
    include shobjidl.inc
    include shlobj_core.inc
    ;[...]
    @PackPush 1
    ifndef INTERFACE
    INTERFACE equ <INewShortcutHookA>
    endif
    COM_INTERFACE_BEG INewShortcutHookA, IUnknown, <000214e1-0000-0000-c000-000000000046>
      COM_MTD_STD SetReferent, PCSTR, HWND
      COM_MTD_STD GetReferent, PSTR, SDWORD
      COM_MTD_STD SetFolder, PCSTR
      COM_MTD_STD GetFolder, PSTR, SDWORD
      COM_MTD_STD GetName, PSTR, SDWORD
      COM_MTD_STD GetExtension, PSTR, SDWORD
    COM_INTERFACE_END

    ifndef INTERFACE
    INTERFACE equ <INewShortcutHookW>
    endif
    COM_INTERFACE_BEG INewShortcutHookW, IUnknown, <000214f7-0000-0000-c000-000000000046>
      COM_MTD_STD SetReferent, PCWSTR, HWND
      COM_MTD_STD GetReferent, PWSTR, SDWORD
      COM_MTD_STD SetFolder, PCWSTR
      COM_MTD_STD GetFolder, PWSTR, SDWORD
      COM_MTD_STD GetName, PWSTR, SDWORD
      COM_MTD_STD GetExtension, PWSTR, SDWORD
    COM_INTERFACE_END

    ifdef UNICODE
      INewShortcutHook equ <INewShortcutHookW>
      INewShortcutHookVtbl equ <INewShortcutHookWVtbl>
    else
      ifndef INewShortcutHook
      INewShortcutHook equ <INewShortcutHookA>
      endif
      ifndef INewShortcutHookVtbl
      INewShortcutHookVtbl equ <INewShortcutHookAVtbl>
      endif
    endif
    ifndef INTERFACE
    INTERFACE equ <ICopyHookA>
    endif
    COM_INTERFACE_BEG ICopyHookA, IUnknown, <000214EF-0000-0000-c000-000000000046>
    COM_INTERFACE_END

    LPCOPYHOOKA typedef ptr ICopyHookA
    ifndef INTERFACE
    INTERFACE equ <ICopyHookW>
    endif
    COM_INTERFACE_BEG ICopyHookW, IUnknown, <000214FC-0000-0000-c000-000000000046>
    COM_INTERFACE_END

    LPCOPYHOOKW typedef ptr ICopyHookW
    ifdef UNICODE
      ICopyHook equ <ICopyHookW>
      ICopyHookVtbl equ <ICopyHookWVtbl>
      LPCOPYHOOK equ <LPCOPYHOOKW>
    else
      ifndef ICopyHook
      ICopyHook equ <ICopyHookA>
      endif
      ifndef ICopyHookVtbl
      ICopyHookVtbl equ <ICopyHookAVtbl>
      endif
      ifndef LPCOPYHOOK
      LPCOPYHOOK equ <LPCOPYHOOKA>
      endif
    endif
    if (NTDDI_VERSION lt NTDDI_WIN2K)
      ifndef INTERFACE
      INTERFACE equ <IFileViewerSite>
      endif
      COM_INTERFACE_BEG IFileViewerSite, IUnknown, <000214f3-0000-0000-c000-000000000046>
      COM_INTERFACE_END

      LPFILEVIEWERSITE typedef ptr IFileViewerSite
      @PackPush 8
      FVSHOWINFO struct @Align
        cbSize DWORD ?
        hwndOwner HWND ?
        iShow SDWORD ?
        dwFlags DWORD ?
        rect RECT <>
        punkRel POINTER ?
        strNewFile OLECHAR MAX_PATH dup (?)
      FVSHOWINFO ends
      LPFVSHOWINFO typedef ptr FVSHOWINFO
      @PackPop
      FVSIF_RECT equ 00000001h
      FVSIF_PINNED equ 00000002h
      FVSIF_NEWFAILED equ 08000000h
      FVSIF_NEWFILE equ 80000000h
      FVSIF_CANVIEWIT equ 40000000h
      ifndef INTERFACE
      INTERFACE equ <IFileViewerA>
      endif
      COM_INTERFACE_BEG IFileViewerA,, <000214f0-0000-0000-c000-000000000046>
        COM_MTD_STD ShowInitialize, LPFILEVIEWERSITE
        COM_MTD_STD Show, LPFVSHOWINFO
        COM_MTD_STD PrintTo, PSTR, BOOL
      COM_INTERFACE_END

      LPFILEVIEWERA typedef ptr IFileViewerA
      ifndef INTERFACE
      INTERFACE equ <IFileViewerW>
      endif
      COM_INTERFACE_BEG IFileViewerW,, <000214f8-0000-0000-c000-000000000046>
        COM_MTD_STD ShowInitialize, LPFILEVIEWERSITE
        COM_MTD_STD Show, LPFVSHOWINFO
        COM_MTD_STD PrintTo, PWSTR, BOOL
      COM_INTERFACE_END

      LPFILEVIEWERW typedef ptr IFileViewerW
      ifdef UNICODE
        IFileViewer equ <IFileViewerW>
        LPFILEVIEWER equ <LPFILEVIEWERW>
      else
        ifndef IFileViewer
        IFileViewer equ <IFileViewerA>
        endif
        ifndef LPFILEVIEWER
        LPFILEVIEWER equ <LPFILEVIEWERA>
        endif
      endif
    endif
    FCIDM_TOOLBAR equ (FCIDM_BROWSERFIRST + 0)
    FCIDM_STATUS equ (FCIDM_BROWSERFIRST + 1)
    IDC_OFFLINE_HAND equ 103
    if (_WIN32_IE ge _WIN32_IE_IE70)
      IDC_PANTOOL_HAND_OPEN equ 104
      IDC_PANTOOL_HAND_CLOSED equ 105
    endif
    PANE_NONE equ (- 1)
    PANE_ZONE equ 1
    PANE_OFFLINE equ 2
    PANE_PRINTER equ 3
    PANE_SSL equ 4
    PANE_NAVIGATION equ 5
    PANE_PROGRESS equ 6
    if (_WIN32_IE ge _WIN32_IE_IE60)
      PANE_PRIVACY equ 7
    endif
    ifndef INTERFACE
    INTERFACE equ <ICurrentWorkingDirectory>
    endif
    COM_INTERFACE_BEG ICurrentWorkingDirectory, IUnknown, <91956D21-9276-11d1-921A-006097DF5BD4>
    COM_INTERFACE_END

    DWFRF_NORMAL equ 0000h
    DWFRF_DELETECONFIGDATA equ 0001h
    DWFAF_HIDDEN equ 0001h
    DWFAF_GROUP1 equ 0002h
    DWFAF_GROUP2 equ 0004h
    DWFAF_AUTOHIDE equ 0010h
    ifndef INTERFACE
    INTERFACE equ <IDockingWindowFrame>
    endif
    COM_INTERFACE_BEG IDockingWindowFrame, IOleWindow, <47d2657a-7b27-11d0-8ca9-00a0c92dbfe8>
    COM_INTERFACE_END

    ifndef INTERFACE
    INTERFACE equ <IThumbnailCapture>
    endif
    COM_INTERFACE_BEG IThumbnailCapture, IUnknown, <4ea39266-7211-409f-b622-f63dbd16c533>
    COM_INTERFACE_END

    LPTHUMBNAILCAPTURE typedef ptr IThumbnailCapture
    if (NTDDI_VERSION ge NTDDI_WIN2K and NTDDI_VERSION lt NTDDI_VISTA)
      @PackPush 8
      ENUMSHELLIMAGESTOREDATA struct @Align
        szPath WCHAR MAX_PATH dup (?)
        ftTimeStamp FILETIME <>
      ENUMSHELLIMAGESTOREDATA ends
      _EnumImageStoreDATAtag typedef ENUMSHELLIMAGESTOREDATA
      PENUMSHELLIMAGESTOREDATA typedef ptr ENUMSHELLIMAGESTOREDATA
      @PackPop
      ifndef INTERFACE
      INTERFACE equ <IEnumShellImageStore>
      endif
      COM_INTERFACE_BEG IEnumShellImageStore, IUnknown, <6DFD582B-92E3-11D1-98A3-00C04FB687DA>
        COM_MTD_STD Reset
        COM_MTD_STD Next, ULONG, ptr PENUMSHELLIMAGESTOREDATA, ptr ULONG
        COM_MTD_STD Skip, ULONG
        COM_MTD_STD Clone, ptr ptr IEnumShellImageStore
      COM_INTERFACE_END

      LPENUMSHELLIMAGESTORE typedef ptr IEnumShellImageStore
      SHIMSTCAPFLAG_LOCKABLE equ 0001h
      SHIMSTCAPFLAG_PURGEABLE equ 0002h
      ifndef INTERFACE
      INTERFACE equ <IShellImageStore>
      endif
      COM_INTERFACE_BEG IShellImageStore, IUnknown, <48C8118C-B924-11D1-98D5-00C04FB687DA>
        COM_MTD_STD Open, DWORD, ptr DWORD
        COM_MTD_STD Create, DWORD, ptr DWORD
        COM_MTD_STD ReleaseLock, ptr DWORD
        COM_MTD_STD Close, ptr DWORD
        COM_MTD_STD Commit, ptr DWORD
        COM_MTD_STD IsLocked
        COM_MTD_STD GetMode, ptr DWORD
        COM_MTD_STD GetCapabilities, ptr DWORD
        COM_MTD_STD AddEntry, PCWSTR, ptr FILETIME, DWORD, HBITMAP
        COM_MTD_STD GetEntry, PCWSTR, DWORD, ptr HBITMAP
        COM_MTD_STD DeleteEntry, PCWSTR
        COM_MTD_STD IsEntryInStore, PCWSTR, ptr FILETIME
        COM_MTD_STD Enum, ptr LPENUMSHELLIMAGESTORE
      COM_INTERFACE_END

      LPSHELLIMAGESTORE typedef ptr IShellImageStore
    endif
    ISFB_MASK_STATE equ 00000001h
    ISFB_MASK_BKCOLOR equ 00000002h
    ISFB_MASK_VIEWMODE equ 00000004h
    ISFB_MASK_SHELLFOLDER equ 00000008h
    ISFB_MASK_IDLIST equ 00000010h
    ISFB_MASK_COLORS equ 00000020h
    ISFB_STATE_DEFAULT equ 00000000h
    ISFB_STATE_DEBOSSED equ 00000001h
    ISFB_STATE_ALLOWRENAME equ 00000002h
    ISFB_STATE_NOSHOWTEXT equ 00000004h
    ISFB_STATE_CHANNELBAR equ 00000010h
    ISFB_STATE_QLINKSMODE equ 00000020h
    ISFB_STATE_FULLOPEN equ 00000040h
    ISFB_STATE_NONAMESORT equ 00000080h
    ISFB_STATE_BTNMINSIZE equ 00000100h
    ISFBVIEWMODE_SMALLICONS equ 0001h
    ISFBVIEWMODE_LARGEICONS equ 0002h
    if (_WIN32_IE lt _WIN32_IE_IE70)
      ISFBVIEWMODE_LOGOS equ 0003h
    endif
    @PackPush 8
    BANDINFOSFB struct @Align
      dwMask DWORD ?
      dwStateMask DWORD ?
      dwState DWORD ?
      crBkgnd COLORREF ?
      crBtnLt COLORREF ?
      crBtnDk COLORREF ?
      wViewMode WORD ?
      wAlign WORD ?
      psf POINTER ?
      pidl PIDLIST_ABSOLUTE ?
    BANDINFOSFB ends
    PBANDINFOSFB typedef ptr BANDINFOSFB
    @PackPop
    ifndef INTERFACE
    INTERFACE equ <IShellFolderBand>
    endif
    COM_INTERFACE_BEG IShellFolderBand, IUnknown, <7FE80CC8-C247-11d0-B93A-00A0C90312E1>
    COM_INTERFACE_END

    SFBID_PIDLCHANGED equ 0

    ifndef INTERFACE
    INTERFACE equ <IDeskBarClient>
    endif
    COM_INTERFACE_BEG IDeskBarClient, IOleWindow, <EB0FE175-1A3A-11D0-89B3-00A0C90A90AC>
    COM_INTERFACE_END

    DBC_GS_IDEAL equ 0
    DBC_GS_SIZEDOWN equ 1
    DBC_HIDE equ 0
    DBC_SHOW equ 1
    DBC_SHOWOBSCURE equ 2
    DBCID_EMPTY equ 0
    DBCID_ONDRAG equ 1
    DBCID_CLSIDOFBAR equ 2
    DBCID_RESIZE equ 3
    DBCID_GETBAR equ 4
    DBCID_UPDATESIZE equ 5

    SSM_CLEAR equ 0000h
    SSM_SET equ 0001h
    SSM_REFRESH equ 0002h
    SSM_UPDATE equ 0004h
    SCHEME_DISPLAY equ 0001h
    SCHEME_EDIT equ 0002h
    SCHEME_LOCAL equ 0004h
    SCHEME_GLOBAL equ 0008h
    SCHEME_REFRESH equ 0010h
    SCHEME_UPDATE equ 0020h
    SCHEME_DONOTUSE equ 0040h
    SCHEME_CREATE equ 0080h
    ifndef INTERFACE
    INTERFACE equ <IActiveDesktopP>
    endif
    COM_INTERFACE_BEG IActiveDesktopP, IUnknown, <52502EE0-EC80-11D0-89AB-00C04FC2972D>
      COM_MTD_STD SetSafeMode, DWORD
      COM_MTD_STD EnsureUpdateHTML
      COM_MTD_STD SetScheme, PCWSTR, DWORD
      COM_MTD_STD GetScheme, PWSTR, ptr DWORD, DWORD
    COM_INTERFACE_END

    LPACTIVEDESKTOPP typedef ptr IActiveDesktopP
    GADOF_DIRTY equ 00000001h
    ifndef INTERFACE
    INTERFACE equ <IADesktopP2>
    endif
    COM_INTERFACE_BEG IADesktopP2, IUnknown, <B22754E2-4574-11d1-9888-006097DEACF9>
      COM_MTD_STD ReReadWallpaper
      COM_MTD_STD GetADObjectFlags, ptr DWORD, DWORD
      COM_MTD_STD UpdateAllDesktopSubscriptions
      COM_MTD_STD MakeDynamicChanges, ptr IOleObject
    COM_INTERFACE_END

    LPADESKTOPP2 typedef ptr IADesktopP2
    @PackPush 1
    SHCOLUMNINFO struct @Align
      scid SHCOLUMNID <>
      vt VARTYPE ?
      fmt DWORD ?
      cChars UINT ?
      csFlags DWORD ?
      wszTitle WCHAR MAX_COLUMN_NAME_LEN dup (?)
      wszDescription WCHAR MAX_COLUMN_DESC_LEN dup (?)
    SHCOLUMNINFO ends
    LPSHCOLUMNINFO typedef ptr SHCOLUMNINFO
    LPCSHCOLUMNINFO typedef ptr SHCOLUMNINFO
    @PackPop
    @PackPush 8
    SHCOLUMNINIT struct @Align
      dwFlags ULONG ?
      dwReserved ULONG ?
      wszFolder WCHAR MAX_PATH dup (?)
    SHCOLUMNINIT ends
    LPSHCOLUMNINIT typedef ptr SHCOLUMNINIT
    LPCSHCOLUMNINIT typedef ptr SHCOLUMNINIT
    SHCDF_UPDATEITEM equ 00000001h
    SHCOLUMNDATA struct @Align
      dwFlags ULONG ?
      dwFileAttributes DWORD ?
      dwReserved ULONG ?
      pwszExt POINTER ?
      wszFile WCHAR MAX_PATH dup (?)
    SHCOLUMNDATA ends
    LPSHCOLUMNDATA typedef ptr SHCOLUMNDATA
    LPCSHCOLUMNDATA typedef ptr SHCOLUMNDATA
    @PackPop
    ifndef INTERFACE
    INTERFACE equ <IColumnProvider>
    endif
    COM_INTERFACE_BEG IColumnProvider, IUnknown, <E8025004-1C42-11d2-BE2C-00A0C9A83DA1>
      COM_MTD_STD Initialize, LPCSHCOLUMNINIT
      COM_MTD_STD GetColumnInfo, DWORD, ptr SHCOLUMNINFO
      COM_MTD_STD GetItemData, LPCSHCOLUMNID, LPCSHCOLUMNDATA, ptr VARIANT
    COM_INTERFACE_END

    if (NTDDI_VERSION ge NTDDI_WIN2K)
      SHChangeProductKeyAsIDList struct @Align
        cb USHORT ?
        wszProductKey WCHAR 39 dup (?)
        cbZero USHORT ?
      SHChangeProductKeyAsIDList ends
      _SHChangeProductKeyAsIDList typedef SHChangeProductKeyAsIDList
      LPSHChangeProductKeyAsIDList typedef ptr SHChangeProductKeyAsIDList
    endif
    if (NTDDI_VERSION ge NTDDI_VISTA)
      @DefProto DllImport, SHChangeNotifyRegisterThread, WIN_STD_CALL_CONV,, <:SCNRT_STATUS>, 4
    endif
    if (NTDDI_VERSION ge NTDDI_WINXP)
    endif
    @DefProto DllImport, PathQualify, WIN_STD_CALL_CONV,, <:PWSTR>, 4
    @DefProto DllImport, PathIsSlowA, WIN_STD_CALL_CONV,, <:LPCSTR, :DWORD>, 8
    @DefProto DllImport, PathIsSlowW, WIN_STD_CALL_CONV,, <:LPCWSTR, :DWORD>, 8
    ifdef UNICODE
      PathIsSlow equ <PathIsSlowW>
    else
      ifndef PathIsSlow
      PathIsSlow equ <PathIsSlowA>
      endif
    endif
    @DefProto DllImport, GetFileNameFromBrowse, WIN_STD_CALL_CONV,, <:HWND, :PWSTR, :UINT, :PCWSTR, :PCWSTR, :PCWSTR, :PCWSTR>, 28
    @DefProto DllImport, DriveType, WIN_STD_CALL_CONV,, <:SDWORD>, 4
    @DefProto DllImport, SHCreatePropSheetExtArray, WIN_STD_CALL_CONV,, <:HKEY, :PCWSTR, :UINT>, 12
    if (NTDDI_VERSION ge NTDDI_WIN2K and NTDDI_VERSION lt NTDDI_VISTA)
      ifndef INTERFACE
      INTERFACE equ <IDefViewFrame>
      endif
      COM_INTERFACE_BEG IDefViewFrame, IUnknown, <710EB7A0-45ED-11D0-924A-0020AFC7AC4D>
      COM_INTERFACE_END

    endif
    if (NTDDI_VERSION lt NTDDI_VISTA)
      PPCF_ADDQUOTES equ 00000001h
      PPCF_ADDARGUMENTS equ 00000003h
      PPCF_NODIRECTORIES equ 00000010h
      PPCF_FORCEQUALIFY equ 00000040h
      PPCF_LONGESTPOSSIBLE equ 00000080h
      @DefProto DllImport, PathProcessCommand, WIN_STD_CALL_CONV,, <:PCWSTR, :PWSTR, :SDWORD, :DWORD>, 16
    endif
    if (NTDDI_VERSION lt NTDDI_VISTA)
      @DefProto DllImport, SHLoadOLE, WIN_STD_CALL_CONV,, <:LPARAM>, 4
    endif
    ifndef INTERFACE
    INTERFACE equ <IDocViewSite>
    endif
    COM_INTERFACE_BEG IDocViewSite, IUnknown, <87D605E0-C511-11CF-89A9-00A0C9054129>
    COM_INTERFACE_END

    OPENPROPS_NONE equ 0000h
    OPENPROPS_INHIBITPIF equ 8000h
    GETPROPS_NONE equ 0000h
    SETPROPS_NONE equ 0000h
    CLOSEPROPS_NONE equ 0000h
    CLOSEPROPS_DISCARD equ 0001h
    ifndef INTERFACE
    INTERFACE equ <IInitializeObject>
    endif
    COM_INTERFACE_BEG IInitializeObject, IUnknown, <4622AD16-FF23-11d0-8D34-00A0C90F2719>
    COM_INTERFACE_END

    BMICON_LARGE equ 0
    BMICON_SMALL equ 1

    ifndef INTERFACE
    INTERFACE equ <IBanneredBar>
    endif
    COM_INTERFACE_BEG IBanneredBar, IUnknown, <596A9A94-013E-11d1-8D34-00A0C90F2719>
      COM_MTD_STD GetBitmap, ptr HBITMAP
    COM_INTERFACE_END

    @PackPush 8
    TBIF_APPEND equ 0
    TBIF_PREPEND equ 1
    TBIF_REPLACE equ 2
    TBIF_DEFAULT equ 00000000h
    TBIF_INTERNETBAR equ 00010000h
    TBIF_STANDARDTOOLBAR equ 00020000h
    TBIF_NOTOOLBAR equ 00030000h
    TBINFO struct @Align
      cbuttons UINT ?
      uFlags UINT ?
    TBINFO ends
    _TBINFO typedef TBINFO
    LPTBINFO typedef ptr TBINFO
    @DefProto DllImport, SHOpenPropSheetA, WIN_STD_CALL_CONV,, <:LPCSTR, :ptr HKEY, :UINT, :ptr CLSID, :ptr IDataObject, :ptr IShellBrowser, :LPCSTR>, 28
    @DefProto DllImport, SHOpenPropSheetW, WIN_STD_CALL_CONV,, <:LPCWSTR, :ptr HKEY, :UINT, :ptr CLSID, :ptr IDataObject, :ptr IShellBrowser, :LPCWSTR>, 28
    ifdef UNICODE
      SHOpenPropSheet equ <SHOpenPropSheetW>
    else
      ifndef SHOpenPropSheet
      SHOpenPropSheet equ <SHOpenPropSheetA>
      endif
    endif
    SFVM_REARRANGE equ 00000001h
    ShellFolderView_ReArrange macro _hwnd, _lparam
      exitm <SHShellFolderView_Message (_hwnd, SFVM_REARRANGE, _lparam)>
    endm
    SFVM_ADDOBJECT equ 00000003h
    ShellFolderView_AddObject macro _hwnd, _pidl
      exitm <SHShellFolderView_Message (_hwnd, SFVM_ADDOBJECT, (_pidl))>
    endm
    SFVM_REMOVEOBJECT equ 00000006h
    ShellFolderView_RemoveObject macro _hwnd, _pidl
      exitm <SHShellFolderView_Message (_hwnd, SFVM_REMOVEOBJECT, (_pidl))>
    endm
    SFVM_UPDATEOBJECT equ 00000007h
    ShellFolderView_UpdateObject macro _hwnd, _ppidl
      exitm <SHShellFolderView_Message (_hwnd, SFVM_UPDATEOBJECT, (_ppidl))>
    endm
    SFVM_GETSELECTEDOBJECTS equ 00000009h
    ShellFolderView_GetSelectedObjects macro _hwnd, ppidl
      exitm <SHShellFolderView_Message (_hwnd, SFVM_GETSELECTEDOBJECTS, (ppidl))>
    endm
    SFV_SETITEMPOS struct @Align
      pidl PCUITEMID_CHILD ?
      pt POINT <>
    SFV_SETITEMPOS ends
    _SFV_SETITEMPOS typedef SFV_SETITEMPOS
    LPSFV_SETITEMPOS typedef ptr SFV_SETITEMPOS
    PCSFV_SETITEMPOS typedef ptr SFV_SETITEMPOS
    SFVM_SETITEMPOS equ 0000000eh
    ShellFolderView_SetItemPos macro _hwnd, _pidl, _x, _y
      .err <ShellFolderView_SetItemPos: C code, not translated>
      exitm <0>
    endm
    SFVM_SETCLIPBOARD equ 00000010h
    ShellFolderView_SetClipboard macro _hwnd, _dwEffect
      exitm <SHShellFolderView_Message (_hwnd, SFVM_SETCLIPBOARD, (_dwEffect))>
    endm
    SFVM_SETPOINTS equ 00000017h
    ShellFolderView_SetPoints macro _hwnd, _pdtobj
      exitm <SHShellFolderView_Message (_hwnd, SFVM_SETPOINTS, (_pdtobj))>
    endm
    @PackPop
    ifdef __urlmon_h__
      @DefProto DllImport, SoftwareUpdateMessageBox, WIN_STD_CALL_CONV,, <:HWND, :PCWSTR, :DWORD, :LPSOFTDISTINFO>, 16
    endif
    if (NTDDI_VERSION ge NTDDI_WINXP)
      @PackPush 8
      @PackPop
    endif
    if (NTDDI_VERSION ge NTDDI_WIN2K)
      @DefProto DllImport, SHMultiFileProperties, WIN_STD_CALL_CONV,, <:ptr IDataObject, :DWORD>, 8
    endif
    @DefProto DllImport, SHCreateQueryCancelAutoPlayMoniker, WIN_STD_CALL_CONV,, <:ptr ptr IMoniker>, 4
    @DefProto DllImport, PerUserInit, WIN_STD_CALL_CONV,, <>, 0
    @DefProto DllImport, SHRunControlPanel, WIN_STD_CALL_CONV,, <:PCWSTR, :HWND>, 8
    @PackPush 8
    AASHELLMENUFILENAME struct @Align
      cbTotal SHORT_ ?
      rgbReserved BYTE 12 dup (?)
      szFileName WCHAR 1 dup (?)
    AASHELLMENUFILENAME ends
    tagAAMENUFILENAME typedef AASHELLMENUFILENAME
    LPAASHELLMENUFILENAME typedef ptr AASHELLMENUFILENAME
    AASHELLMENUITEM struct @Align
      lpReserved1 POINTER ?
      iReserved SDWORD ?
      uiReserved UINT ?
      lpName LPAASHELLMENUFILENAME ?
      psz LPWSTR ?
    AASHELLMENUITEM ends
    tagAASHELLMENUITEM typedef AASHELLMENUITEM
    LPAASHELLMENUITEM typedef ptr AASHELLMENUITEM
    @PackPop
    if (_WIN32_IE ge _WIN32_IE_XP)
      @DefProto DllImport, ImportPrivacySettings, WIN_STD_CALL_CONV,, <:PCWSTR, :ptr BOOL, :ptr BOOL>, 12
      ifndef IEnumPrivacyRecords
      endif
      @DefProto DllImport, DoPrivacyDlg, WIN_STD_CALL_CONV,, <:HWND, :PCWSTR, :ptr IEnumPrivacyRecords, :BOOL>, 16
    endif
    @PackPop
    ;[...]
  endif
endif
