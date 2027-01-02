;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 15:37:33
;(C) G. Friedrich April 2024
;Source file: z:\tmp\run\old\ce\header\10.0.22000.0\um\htmlhelp.h
;             Created on (UTC) 21/06/2021 18:00:24
;             Last modified on (UTC) 21/06/2021 18:00:24

ifndef __HTMLHELP_H__
  __HTMLHELP_H__ equ <>
  include winapifamily.inc
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    ;[...]
    HH_DISPLAY_TOPIC equ 0000h
    HH_HELP_FINDER equ 0000h
    HH_DISPLAY_TOC equ 0001h
    HH_DISPLAY_INDEX equ 0002h
    HH_DISPLAY_SEARCH equ 0003h
    HH_SET_WIN_TYPE equ 0004h
    HH_GET_WIN_TYPE equ 0005h
    HH_GET_WIN_HANDLE equ 0006h
    HH_ENUM_INFO_TYPE equ 0007h
    HH_SET_INFO_TYPE equ 0008h
    HH_SYNC equ 0009h
    HH_RESERVED1 equ 000Ah
    HH_RESERVED2 equ 000Bh
    HH_RESERVED3 equ 000Ch
    HH_KEYWORD_LOOKUP equ 000Dh
    HH_DISPLAY_TEXT_POPUP equ 000Eh
    HH_HELP_CONTEXT equ 000Fh
    HH_TP_HELP_CONTEXTMENU equ 0010h
    HH_TP_HELP_WM_HELP equ 0011h
    HH_CLOSE_ALL equ 0012h
    HH_ALINK_LOOKUP equ 0013h
    HH_GET_LAST_ERROR equ 0014h
    HH_ENUM_CATEGORY equ 0015h
    HH_ENUM_CATEGORY_IT equ 0016h
    HH_RESET_IT_FILTER equ 0017h
    HH_SET_INCLUSIVE_FILTER equ 0018h
    HH_SET_EXCLUSIVE_FILTER equ 0019h
    HH_INITIALIZE equ 001Ch
    HH_UNINITIALIZE equ 001Dh
    HH_SET_QUERYSERVICE equ 001Eh
    HH_PRETRANSLATEMESSAGE equ 00fdh
    HH_SET_GLOBAL_PROPERTY equ 00fch
    HH_SAFE_DISPLAY_TOPIC equ 0020h
    HHWIN_PROP_TAB_AUTOHIDESHOW equ (1 shl 0)
    HHWIN_PROP_ONTOP equ (1 shl 1)
    HHWIN_PROP_NOTITLEBAR equ (1 shl 2)
    HHWIN_PROP_NODEF_STYLES equ (1 shl 3)
    HHWIN_PROP_NODEF_EXSTYLES equ (1 shl 4)
    HHWIN_PROP_TRI_PANE equ (1 shl 5)
    HHWIN_PROP_NOTB_TEXT equ (1 shl 6)
    HHWIN_PROP_POST_QUIT equ (1 shl 7)
    HHWIN_PROP_AUTO_SYNC equ (1 shl 8)
    HHWIN_PROP_TRACKING equ (1 shl 9)
    HHWIN_PROP_TAB_SEARCH equ (1 shl 10)
    HHWIN_PROP_TAB_HISTORY equ (1 shl 11)
    HHWIN_PROP_TAB_FAVORITES equ (1 shl 12)
    HHWIN_PROP_CHANGE_TITLE equ (1 shl 13)
    HHWIN_PROP_NAV_ONLY_WIN equ (1 shl 14)
    HHWIN_PROP_NO_TOOLBAR equ (1 shl 15)
    HHWIN_PROP_MENU equ (1 shl 16)
    HHWIN_PROP_TAB_ADVSEARCH equ (1 shl 17)
    HHWIN_PROP_USER_POS equ (1 shl 18)
    HHWIN_PROP_TAB_CUSTOM1 equ (1 shl 19)
    HHWIN_PROP_TAB_CUSTOM2 equ (1 shl 20)
    HHWIN_PROP_TAB_CUSTOM3 equ (1 shl 21)
    HHWIN_PROP_TAB_CUSTOM4 equ (1 shl 22)
    HHWIN_PROP_TAB_CUSTOM5 equ (1 shl 23)
    HHWIN_PROP_TAB_CUSTOM6 equ (1 shl 24)
    HHWIN_PROP_TAB_CUSTOM7 equ (1 shl 25)
    HHWIN_PROP_TAB_CUSTOM8 equ (1 shl 26)
    HHWIN_PROP_TAB_CUSTOM9 equ (1 shl 27)
    HHWIN_TB_MARGIN equ (1 shl 28)
    HHWIN_PARAM_PROPERTIES equ (1 shl 1)
    HHWIN_PARAM_STYLES equ (1 shl 2)
    HHWIN_PARAM_EXSTYLES equ (1 shl 3)
    HHWIN_PARAM_RECT equ (1 shl 4)
    HHWIN_PARAM_NAV_WIDTH equ (1 shl 5)
    HHWIN_PARAM_SHOWSTATE equ (1 shl 6)
    HHWIN_PARAM_INFOTYPES equ (1 shl 7)
    HHWIN_PARAM_TB_FLAGS equ (1 shl 8)
    HHWIN_PARAM_EXPANSION equ (1 shl 9)
    HHWIN_PARAM_TABPOS equ (1 shl 10)
    HHWIN_PARAM_TABORDER equ (1 shl 11)
    HHWIN_PARAM_HISTORY_COUNT equ (1 shl 12)
    HHWIN_PARAM_CUR_TAB equ (1 shl 13)
    HHWIN_BUTTON_EXPAND equ (1 shl 1)
    HHWIN_BUTTON_BACK equ (1 shl 2)
    HHWIN_BUTTON_FORWARD equ (1 shl 3)
    HHWIN_BUTTON_STOP equ (1 shl 4)
    HHWIN_BUTTON_REFRESH equ (1 shl 5)
    HHWIN_BUTTON_HOME equ (1 shl 6)
    HHWIN_BUTTON_BROWSE_FWD equ (1 shl 7)
    HHWIN_BUTTON_BROWSE_BCK equ (1 shl 8)
    HHWIN_BUTTON_NOTES equ (1 shl 9)
    HHWIN_BUTTON_CONTENTS equ (1 shl 10)
    HHWIN_BUTTON_SYNC equ (1 shl 11)
    HHWIN_BUTTON_OPTIONS equ (1 shl 12)
    HHWIN_BUTTON_PRINT equ (1 shl 13)
    HHWIN_BUTTON_INDEX equ (1 shl 14)
    HHWIN_BUTTON_SEARCH equ (1 shl 15)
    HHWIN_BUTTON_HISTORY equ (1 shl 16)
    HHWIN_BUTTON_FAVORITES equ (1 shl 17)
    HHWIN_BUTTON_JUMP1 equ (1 shl 18)
    HHWIN_BUTTON_JUMP2 equ (1 shl 19)
    HHWIN_BUTTON_ZOOM equ (1 shl 20)
    HHWIN_BUTTON_TOC_NEXT equ (1 shl 21)
    HHWIN_BUTTON_TOC_PREV equ (1 shl 22)
    HHWIN_DEF_BUTTONS equ (HHWIN_BUTTON_EXPAND or HHWIN_BUTTON_BACK or HHWIN_BUTTON_OPTIONS or HHWIN_BUTTON_PRINT)
    IDTB_EXPAND equ 200
    IDTB_CONTRACT equ 201
    IDTB_STOP equ 202
    IDTB_REFRESH equ 203
    IDTB_BACK equ 204
    IDTB_HOME equ 205
    IDTB_SYNC equ 206
    IDTB_PRINT equ 207
    IDTB_OPTIONS equ 208
    IDTB_FORWARD equ 209
    IDTB_NOTES equ 210
    IDTB_BROWSE_FWD equ 211
    IDTB_BROWSE_BACK equ 212
    IDTB_CONTENTS equ 213
    IDTB_INDEX equ 214
    IDTB_SEARCH equ 215
    IDTB_HISTORY equ 216
    IDTB_FAVORITES equ 217
    IDTB_JUMP1 equ 218
    IDTB_JUMP2 equ 219
    IDTB_CUSTOMIZE equ 221
    IDTB_ZOOM equ 222
    IDTB_TOC_NEXT equ 223
    IDTB_TOC_PREV equ 224
    HHN_FIRST equ (0 - 860)
    HHN_LAST equ (0 - 879)
    HHN_NAVCOMPLETE equ (HHN_FIRST - 0)
    HHN_TRACK equ (HHN_FIRST - 1)
    HHN_WINDOW_CREATE equ (HHN_FIRST - 2)
    HHN_NOTIFY struct
      hdr NMHDR <>
      pszUrl PCSTR ?
    HHN_NOTIFY ends
    tagHHN_NOTIFY typedef HHN_NOTIFY
    HH_POPUP struct
      cbStruct SDWORD ?
      hinst HINSTANCE ?
      idString UINT ?
      pszText LPCTSTR ?
      pt POINT <>
      clrForeground COLORREF ?
      clrBackground COLORREF ?
      rcMargins RECT <>
      pszFont LPCTSTR ?
    HH_POPUP ends
    tagHH_POPUP typedef HH_POPUP
    HH_AKLINK struct
      cbStruct SDWORD ?
      fReserved BOOL ?
      pszKeywords LPCTSTR ?
      pszUrl LPCTSTR ?
      pszMsgText LPCTSTR ?
      pszMsgTitle LPCTSTR ?
      pszWindow LPCTSTR ?
      fIndexOnFail BOOL ?
    HH_AKLINK ends
    tagHH_AKLINK typedef HH_AKLINK
    HHWIN_NAVTYPE_TOC equ 0
    HHWIN_NAVTYPE_INDEX equ 1
    HHWIN_NAVTYPE_SEARCH equ 2
    HHWIN_NAVTYPE_FAVORITES equ 3
    HHWIN_NAVTYPE_HISTORY equ 4
    HHWIN_NAVTYPE_AUTHOR equ 5
    HHWIN_NAVTYPE_CUSTOM_FIRST equ 11

    IT_INCLUSIVE equ 0
    IT_EXCLUSIVE equ 1
    IT_HIDDEN equ 2

    HH_ENUM_IT struct
      cbStruct SDWORD ?
      iType SDWORD ?
      pszCatName LPCSTR ?
      pszITName LPCSTR ?
      pszITDescription LPCSTR ?
    HH_ENUM_IT ends
    tagHH_ENUM_IT typedef HH_ENUM_IT
    PHH_ENUM_IT typedef ptr HH_ENUM_IT
    HH_ENUM_CAT struct
      cbStruct SDWORD ?
      pszCatName LPCSTR ?
      pszCatDescription LPCSTR ?
    HH_ENUM_CAT ends
    tagHH_ENUM_CAT typedef HH_ENUM_CAT
    PHH_ENUM_CAT typedef ptr HH_ENUM_CAT
    HH_SET_INFOTYPE struct
      cbStruct SDWORD ?
      pszCatName LPCSTR ?
      pszInfoTypeName LPCSTR ?
    HH_SET_INFOTYPE ends
    tagHH_SET_INFOTYPE typedef HH_SET_INFOTYPE
    PHH_SET_INFOTYPE typedef ptr HH_SET_INFOTYPE
    HH_INFOTYPE typedef DWORD
    PHH_INFOTYPE typedef ptr HH_INFOTYPE
    HHWIN_NAVTAB_TOP equ 0
    HHWIN_NAVTAB_LEFT equ 1
    HHWIN_NAVTAB_BOTTOM equ 2

    HH_MAX_TABS equ 19
    HH_TAB_CONTENTS equ 0
    HH_TAB_INDEX equ 1
    HH_TAB_SEARCH equ 2
    HH_TAB_FAVORITES equ 3
    HH_TAB_HISTORY equ 4
    HH_TAB_AUTHOR equ 5
    HH_TAB_CUSTOM_FIRST equ 11
    HH_TAB_CUSTOM_LAST equ HH_MAX_TABS

    HH_MAX_TABS_CUSTOM equ (HH_TAB_CUSTOM_LAST - HH_TAB_CUSTOM_FIRST + 1)
    HH_FTS_DEFAULT_PROXIMITY equ (- 1)
    HH_FTS_QUERY struct
      cbStruct SDWORD ?
      fUniCodeStrings BOOL ?
      pszSearchQuery LPCTSTR ?
      iProximity LONG ?
      fStemmedSearch BOOL ?
      fTitleOnly BOOL ?
      fExecute BOOL ?
      pszWindow LPCTSTR ?
    HH_FTS_QUERY ends
    tagHH_FTS_QUERY typedef HH_FTS_QUERY
    HH_WINTYPE struct
      cbStruct SDWORD ?
      fUniCodeStrings BOOL ?
      pszType LPCTSTR ?
      fsValidMembers DWORD ?
      fsWinProperties DWORD ?
      pszCaption LPCTSTR ?
      dwStyles DWORD ?
      dwExStyles DWORD ?
      rcWindowPos RECT <>
      nShowState SDWORD ?
      hwndHelp HWND ?
      hwndCaller HWND ?
      paInfoTypes POINTER ?
      hwndToolBar HWND ?
      hwndNavigation HWND ?
      hwndHTML HWND ?
      iNavWidth SDWORD ?
      rcHTML RECT <>
      pszToc LPCTSTR ?
      pszIndex LPCTSTR ?
      pszFile LPCTSTR ?
      pszHome LPCTSTR ?
      fsToolBarFlags DWORD ?
      fNotExpanded BOOL ?
      curNavType SDWORD ?
      tabpos SDWORD ?
      idNotify SDWORD ?
      tabOrder BYTE HH_MAX_TABS + 1 dup (?)
      cHistory SDWORD ?
      pszJump1 LPCTSTR ?
      pszJump2 LPCTSTR ?
      pszUrlJump1 LPCTSTR ?
      pszUrlJump2 LPCTSTR ?
      rcMinSize RECT <>
      cbInfoTypes SDWORD ?
      pszCustomTabs LPCTSTR ?
    HH_WINTYPE ends
    tagHH_WINTYPE typedef HH_WINTYPE
    PHH_WINTYPE typedef ptr HH_WINTYPE
    HHACT_TAB_CONTENTS equ 0
    HHACT_TAB_INDEX equ 1
    HHACT_TAB_SEARCH equ 2
    HHACT_TAB_HISTORY equ 3
    HHACT_TAB_FAVORITES equ 4
    HHACT_EXPAND equ 5
    HHACT_CONTRACT equ 6
    HHACT_BACK equ 7
    HHACT_FORWARD equ 8
    HHACT_STOP equ 9
    HHACT_REFRESH equ 10
    HHACT_HOME equ 11
    HHACT_SYNC equ 12
    HHACT_OPTIONS equ 13
    HHACT_PRINT equ 14
    HHACT_HIGHLIGHT equ 15
    HHACT_CUSTOMIZE equ 16
    HHACT_JUMP1 equ 17
    HHACT_JUMP2 equ 18
    HHACT_ZOOM equ 19
    HHACT_TOC_NEXT equ 20
    HHACT_TOC_PREV equ 21
    HHACT_NOTES equ 22
    HHACT_LAST_ENUM equ 23

    HHNTRACK struct
      hdr NMHDR <>
      pszCurUrl PCSTR ?
      idAction SDWORD ?
      phhWinType POINTER ?
    HHNTRACK ends
    tagHHNTRACK typedef HHNTRACK
    HtmlHelpA proto WIN_STD_CALL_CONV :HWND, :LPCSTR, :UINT, :DWORD_PTR
    HtmlHelpW proto WIN_STD_CALL_CONV :HWND, :LPCWSTR, :UINT, :DWORD_PTR
    ifdef UNICODE
      HtmlHelp equ <HtmlHelpW>
    else
      ifndef HtmlHelp
      HtmlHelp equ <HtmlHelpA>
      endif
    endif
    ATOM_HTMLHELP_API_ANSI equ (((14)))
    ATOM_HTMLHELP_API_UNICODE equ (((15)))
    HH_GPROPID typedef SDWORD
    HH_GPROPID_SINGLETHREAD equ 1
    HH_GPROPID_TOOLBAR_MARGIN equ 2
    HH_GPROPID_UI_LANGUAGE equ 3
    HH_GPROPID_CURRENT_SUBSET equ 4
    HH_GPROPID_CONTENT_LANGUAGE equ 5
    tagHH_GPROPID typedef HH_GPROPID

    ifdef __oaidl_h__
      @PackPush 8
      HH_GLOBAL_PROPERTY struct @Align
        id HH_GPROPID ?
        var VARIANT <>
      HH_GLOBAL_PROPERTY ends
      tagHH_GLOBAL_PROPERTY typedef HH_GLOBAL_PROPERTY
      @PackPop
    endif
    ;[...]
  endif
endif
