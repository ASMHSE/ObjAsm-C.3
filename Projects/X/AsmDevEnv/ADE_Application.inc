; ==================================================================================================
; Title:      ADE_Application.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment.
; ==================================================================================================


; ==================================================================================================
; Application implementation
; ==================================================================================================

.code
FindFitGroups       proto :HWND                         ;ADE_FindDialog.inc

; --------------------------------------------------------------------------------------------------
; Method:     Application.ChangeLanguage
; Purpose:    Switch the application language.
; Arguments:  Arg1: Language ID.
; Return:     Nothing.

Method Application.ChangeLanguage, uses xbx xdi xsi, dLangID:DWORD
  SetButtonText macro ButtonCommand:req, TextIndex:req
    mov eax, dLangID
    add eax, TextIndex
    invoke LoadString, hInstance, eax, xdi, lengthof cButtonText - 1
    invoke StrLScan, xdi, MENU_CHAR_LITERAL
    .if xax == NULL
      mov [xdi], xax
    .else
      add xax, sizeof CHR                               ;Skip MENULITERALCHAR character
      mov pPos, xax
      invoke StrSize, xax
      invoke MemShift, xdi, pPos, eax
    .endif
    ;Also kept by the Toolbar for its customization dialog (a removed button gets it back)
    OCall xbx::AdeToolbar.SetBtnText, ButtonCommand, xdi
  endm

  local MenuInfo:MENUITEMINFO, tbbi:TBBUTTONINFO, cButtonText[256]:CHR, pPos:POINTER

  ANNOTATION use:pPos

  SetObject xsi
  m2m [xsi].dLangID, dLangID, eax                       ;Save setting
  invoke AppTrReset                                     ;Fixed GUI texts (ADE_Translate.inc)
  invoke AppTrSpecs                                     ;Type names of the file dialogs
  invoke ExpTexts                                       ;Tabs of the left panel
  .if [xsi].FindDlg.hWnd != 0                           ;Modeless => translate it again
    invoke AppTrDialog, [xsi].FindDlg.hWnd
    invoke FindFitGroups, [xsi].FindDlg.hWnd
  .endif

  ;Keep updated both menus!
  mov eax, dLangID
  cdiv LANGUAGE_STEP
  lea edi, [edx + IDM_LANGUAGE_ENGLISH]

  ;The IDM_LANGUAGE popup menu is found by its ID using GetMenuItemInfo, since it is a submenu of
  ;  the Workspace popup and the positions change if a MDI child is maximized.
  mov MenuInfo.cbSize, sizeof MenuInfo
  mov MenuInfo.fMask, MIIM_SUBMENU
  invoke GetMenuItemInfo, [xsi].hMenuChild, IDM_LANGUAGE, FALSE, addr MenuInfo
  invoke CheckMenuRadioItem, MenuInfo.hSubMenu, IDM_LANGUAGE_ENGLISH, IDM_LANGUAGE_CHINESE, \
                             edi, MF_BYCOMMAND

  ;In the InitMenu, the IDM_LANGUAGE popup is part of the Workspace popup => found by its ID too
  mov MenuInfo.cbSize, sizeof MenuInfo
  mov MenuInfo.fMask, MIIM_SUBMENU
  invoke GetMenuItemInfo, [xsi].hMenuInit, IDM_LANGUAGE, FALSE, addr MenuInfo
  invoke CheckMenuRadioItem, MenuInfo.hSubMenu, IDM_LANGUAGE_ENGLISH, IDM_LANGUAGE_CHINESE, \
                             edi, MF_BYCOMMAND

  ;Language switch
  mov xbx, $invoke(AppMenuGet)                 ;Get the current menu
  OCall [xsi].Menu::NeoMenu.ChangeLanguage, xbx, dLangID  ;Active menu is converted

  ;Convert remaining main menu
  .if xbx == [xsi].hMenuInit
    OCall [xsi].Menu::NeoMenu.Convert, [xsi].hMenuChild, TRUE
  .else
    OCall [xsi].Menu::NeoMenu.Convert, [xsi].hMenuInit, TRUE
  .endif

  invoke EcImages                                       ;Texts in the captions of the editors

  ;Set Toolbar button texts
  mov tbbi.TBBUTTONINFO.cbSize, sizeof TBBUTTONINFO
  mov tbbi.TBBUTTONINFO.dwMask, TBIF_TEXT
  lea xdi, cButtonText
  mov tbbi.TBBUTTONINFO.pszText, xdi
  mov tbbi.TBBUTTONINFO.cchText, lengthof cButtonText - 1

  lea xbx, [xsi].TbFile
  SetButtonText IDM_FILE_NEW,         01
  SetButtonText IDM_FILE_OPEN,        02
  SetButtonText IDM_FILE_SAVE,        03
  SetButtonText IDM_FILE_SAVEAS,      04
  SetButtonText IDM_FILE_SAVEALL,     05
  SetButtonText IDM_FILE_CLOSE,       06
  SetButtonText IDM_FILE_CLOSEALL,    07
  SetButtonText IDM_FILE_PRINT,       11
  SetButtonText IDM_FILE_PIN,         13            ;"Pin|Set as topmost desktop window"

  lea xbx, [xsi].TbEdit
  SetButtonText IDM_EDIT_UNDO,        21
  SetButtonText IDM_EDIT_REDO,        22
  SetButtonText IDM_EDIT_CUT,         24
  SetButtonText IDM_EDIT_COPY,        25
  SetButtonText IDM_EDIT_PASTE,       26
  SetButtonText IDM_EDIT_DELETE,      27
  SetButtonText IDM_EDIT_FIND,        29
  SetButtonText IDM_EDIT_BOOKMARKS,   159
  SetButtonText IDM_EDIT_INDENT,      30
  SetButtonText IDM_EDIT_OUTDENT,     31
  SetButtonText IDM_EDIT_COMMENT,     32
  SetButtonText IDM_EDIT_UNCOMMENT,   33

  lea xbx, [xsi].TbWindow
  SetButtonText IDM_WINDOW_CASCADE,   51
  SetButtonText IDM_WINDOW_TILE_HOR,  52
  SetButtonText IDM_WINDOW_TILE_VER,  53
  SetButtonText IDM_WINDOW_ARRANGE,   54
  SetButtonText IDM_WINDOW_ZOOMIN,    57
  SetButtonText IDM_WINDOW_ZOOMOUT,   58

  lea xbx, [xsi].TbOutput
  SetButtonText IDM_WINDOW_OUTPUT,    59
  SetButtonText IDM_OUTPUT_CLEAR,     73
  SetButtonText IDM_OUTPUT_SAVE,      74

  lea xbx, [xsi].TbDebug
  SetButtonText IDM_DBG_START,        81
  SetButtonText IDM_DBG_BREAK,        82
  SetButtonText IDM_DBG_STOP,         83
  SetButtonText IDM_DBG_STEPOVER,     84
  SetButtonText IDM_DBG_STEPINTO,     85
  SetButtonText IDM_DBG_STEPOUT,      86
  SetButtonText IDM_DBG_TOLINE,       87
  SetButtonText IDM_DBG_BPTOGGLE,     88
  SetButtonText IDM_DBG_BPCLEAR,      89
  SetButtonText IDM_DBG_COMMAND,      90
  SetButtonText IDM_DBG_WINDOW,       91

  lea xbx, [xsi].TbGitHub
  OCall xbx::AdeToolbar.SetBtnText, IDM_GIT_CHANGES, $OfsCStr("Changes: choose files and commit them")
  OCall xbx::AdeToolbar.SetBtnText, IDM_GIT_HISTORY, $OfsCStr("History of the repository")
  OCall xbx::AdeToolbar.SetBtnText, IDM_GIT_PULL, $OfsCStr("Pull: get the new commits from GitHub")
  OCall xbx::AdeToolbar.SetBtnText, IDM_GIT_PUSH, $OfsCStr("Push: send your commits to GitHub")

  mov xdx, [xsi].pClientWnd
  mov xcx, [xdx].$Obj(ClientWnd).hWnd
  invoke SendMessage, xcx, WM_MDIGETACTIVE, 0, 0
  .if xax
    invoke SendMessage, xax, WM_GETOBJECTINSTANCE, 0, 0
    OCall xax::ChildWnd.UpdateStatusbar
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  AppPrintFontLoad
; Purpose:    Read the print font size from ADE.ini ([Application] PrintFontSize, 4..72 pt).
; Arguments:  Arg1: -> Application.
;             Arg2: -> Full name of ADE.ini.
; Return:     Nothing.

AppPrintFontLoad proc pApp:POINTER, pIniFile:PSTRING
  invoke GetPrivateProfileInt, addr szAppSection, addr szPrintFontSize, 10, pIniFile
  .if SDWORD ptr eax < 4
    mov eax, 4
  .elseif eax > 72
    mov eax, 72
  .endif
  mov xcx, pApp
  mov [xcx].$Obj(Application).dPrintFontSize, eax
  ret
AppPrintFontLoad endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GetFileTypeArgs
; Purpose:    Parse a file type entry of the INI file: "extension,content,encodings".
;             Encodings is a list separated by "|", e.g. "UTF16BOM|UTF16|ANSI". The first one is the
;             default, used for new files and for data without BOM if it is allowed.
; Arguments:  Arg1: -> Input string. It is modified (separators are replaced by ZTCs).
; Return:     eax = TRUE if succeeded, otherwise FALSE.
;             ebx = Packed encodings: default (bits 0..7) + allowed set (bit 8 + EFF_xxx).
;             edi = Content type (ECT_xxx).

GetFileTypeArgs proc uses xsi pInput:PSTRING
  local pEnc:PSTRING, pNext:PSTRING, dPacked:DWORD, dType:DWORD, dFormat:DWORD

  ANNOTATION prv: xbx xdi                             ;Return values

  xor ebx, ebx                                        ;On exit ebx => File Format
  xor edi, edi                                        ;On exit edi => File Type
  xor esi, esi
  mov dPacked, 0
  invoke StrLScan, pInput, ','
  .if xax != NULL
    lea xdi, [xax + sizeof(CHR)]
    m2z CHR ptr [xax]
  .endif
  .if xdi != NULL
    invoke StrLScan, xdi, ','
    .if xax != NULL
      lea xbx, [xax + sizeof(CHR)]
      m2z CHR ptr [xax]
    .endif
    .if xbx != NULL
      DoesStringMatch? [xdi], <ASM>
      .if ZERO?
        mov dType, ECT_ASM
      .else
        DoesStringMatch? [xdi], <RES>
        .if ZERO?
          mov dType, ECT_RES
        .else
          DoesStringMatch? [xdi], <OUT>
          .if ZERO?
            mov dType, ECT_OUT
          .else
            mov dType, ECT_TXT
          .endif
        .endif
      .endif

      ;Encoding list
      mov pEnc, xbx
      .while pEnc != NULL
        mov pNext, NULL
        invoke StrLScan, pEnc, '|'
        .if xax != NULL
          m2z CHR ptr [xax]
          add xax, sizeof(CHR)
          mov pNext, xax
        .endif
        mov xbx, pEnc
        .while CHR ptr [xbx] == ' '                     ;Skip leading blanks
          add xbx, sizeof(CHR)
        .endw

        ;Check the longer names first, so that "UTF8" can not match "UTF8BOM"
        DoesStringMatch? [xbx], <ANSI>
        .if ZERO?
          mov dFormat, EFF_ANSI
        .else
          DoesStringMatch? [xbx], <UTF8BOM>
          .if ZERO?
            mov dFormat, EFF_UTF8BOM
          .else
            DoesStringMatch? [xbx], <UTF16BOM>
            .if ZERO?
              mov dFormat, EFF_UTF16BOM
            .else
              DoesStringMatch? [xbx], <UTF8>
              .if ZERO?
                mov dFormat, EFF_UTF8
              .else
                DoesStringMatch? [xbx], <UTF16>
                .if ZERO?
                  mov dFormat, EFF_UTF16
                .else
                  mov dFormat, EFF_UNKNOWN
                .endif
              .endif
            .endif
          .endif
        .endif

        mov ecx, dFormat
        .if ecx != EFF_UNKNOWN
          .if dPacked == 0
            mov dPacked, ecx                            ;The first one is the default
          .endif
          add ecx, EFF_ALLOWED_SHIFT
          mov eax, 1
          shl eax, cl
          or dPacked, eax                               ;Allowed
        .endif
        m2m pEnc, pNext, xax
      .endw
      mov esi, TRUE
    .endif
  .endif
  mov ebx, dPacked
  mov edi, dType
  mov eax, esi
  ret
GetFileTypeArgs endp

Method Application.ConfigLoad, uses xbx xdi xsi
  local dIniFilePresent:DWORD, dIndex:DWORD, hDC:HDC
  local pFullFileName:PSTRING, cItemName[20]:CHR, pItem:PSTRING
  local cIniPath[1024]:CHR

  SetObject xsi
  m2z pItem                                             ;MStr returned by IniReadMStr
  ;ADE.ini is next to ADE.exe. The current directory is not used: started from a file
  ;  association it is the folder of the opened file.
  xor eax, eax
  invoke GetModuleFileName, NULL, addr cIniPath, lengthof cIniPath - 16
  .if eax != 0 && eax < lengthof cIniPath - 16
    invoke PathRemoveFileSpec, addr cIniPath
    invoke PathAppend, addr cIniPath, addr szConfigurationFile
    invoke MStrNewFromStr, 0, addr cIniPath
  .endif
  .if xax == NULL
    lea xax, szConfigurationFile                        ;Fallback: name as given
  .endif
  mov pFullFileName, xax
  invoke FileExist, pFullFileName
  mov dIniFilePresent, eax
  .if eax == FALSE
    invoke AppMsgBoxF, 0, MB_OK or MB_ICONWARNING, MSG_CONF_NOT_FOUND, pFullFileName, NULL, NULL
    ;Restore ADE.ini from the embedded default (UTF-16, all sections), see IniCreate
    invoke IniCreate, pFullFileName, [xsi].dReqMainVersion, [xsi].dMinSubVersion
  .endif

  invoke IniReadMStr, addr pItem, addr szIdentification, addr szVersion, NULL, pFullFileName
  .if dIniFilePresent != FALSE
    ;Check Version
    invoke GetVersionFromString, pItem
    .if eax != [xsi].dReqMainVersion || ecx < [xsi].dMinSubVersion
      ;Ask to replace it with the embedded default; the old file is kept as ADE.ini.bak
      invoke AppMsgBoxF, 0, MB_YESNO or MB_ICONQUESTION, MSG_CONF_OUTDATED, pFullFileName, NULL, NULL
      .if eax == IDYES
        invoke IniReplace, pFullFileName, [xsi].dReqMainVersion, [xsi].dMinSubVersion
        .if eax == FALSE
          invoke AppMsgBoxF, 0, MB_OK or MB_ICONERROR, MSG_CONF_REPLACE_FAIL, pFullFileName, NULL, NULL
        .endif
      .endif
    .endif
  .endif

  ;Load GUI language
  invoke IniReadMStr, addr pItem, addr szAppSection, addr szLanguage, $OfsCStr("EN"), pFullFileName
  mov xdi, pItem
  DoesStringMatch? [xdi], <EN>
  .if ZERO?
    mov [xsi].dLangID, IDLANG_ENGLISH
  .else
    DoesStringMatch? [xdi], <DE>
    .if ZERO?
      mov [xsi].dLangID, IDLANG_GERMAN
    .else
      DoesStringMatch? [xdi], <IT>
      .if ZERO?
        mov [xsi].dLangID, IDLANG_ITALIAN
      .else
        DoesStringMatch? [xdi], <RU>
        .if ZERO?
          mov [xsi].dLangID, IDLANG_RUSSIAN
        .else
          DoesStringMatch? [xdi], <ES>
          .if ZERO?
            mov [xsi].dLangID, IDLANG_SPANISH
          .else
            DoesStringMatch? [xdi], <ZH>
            .if ZERO?
              mov [xsi].dLangID, IDLANG_CHINESE
            .endif
          .endif
        .endif
      .endif
    .endif
  .endif

  ;Load default editor type for the new button
  invoke IniReadMStr, addr pItem, addr szAppSection, addr szNewFileTypeDefault, $OfsCStr("ASM"), pFullFileName
  mov xdi, pItem
  DoesStringMatch? [xdi], <RES>
  .if ZERO?
    mov [xsi].dNewFileTypeDefault, ECT_RES
  .else
    DoesStringMatch? [xdi], <TXT>
    .if ZERO?
      mov [xsi].dNewFileTypeDefault, ECT_TXT
    .else
      mov [xsi].dNewFileTypeDefault, ECT_ASM
    .endif
  .endif


  ;Location of the output pane file: Temp, Solution or Project (default)
  invoke IniReadMStr, addr pItem, addr szAppSection, addr szOutputLocation, $OfsCStr("Project"), pFullFileName
  mov xdi, pItem
  mov [xsi].dOutputLocation, OUTLOC_PROJECT
  .if xdi != NULL
    DoesStringMatch? [xdi], <Temp>
    .if ZERO?
      mov [xsi].dOutputLocation, OUTLOC_TEMP
    .else
      DoesStringMatch? [xdi], <Solution>
      .if ZERO?
        mov [xsi].dOutputLocation, OUTLOC_SOLUTION
      .endif
    .endif
  .endif

  ;Size of the MRU lists (ADE_MRU.inc)
  invoke GetPrivateProfileInt, addr szAppSection, addr szMruSize, MRU_DEFAULT_SIZE, pFullFileName
  .if eax == 0
    inc eax
  .elseif eax > MRU_MAX
    mov eax, MRU_MAX
  .endif
  mov [xsi].dMruSize, eax

  ;Automatic backups (ADE_Backup.inc)
  invoke GetPrivateProfileInt, addr szAppSection, addr szBackupIntv, 10, pFullFileName
  mov [xsi].dBackupInterval, eax                        ;Minutes, 0 = off

  ;Touch mode (ADE_Touch.inc)
  invoke TouchInit, pFullFileName
  invoke IniReadMStr, addr pItem, addr szAppSection, addr szBackupDir, $OfsCStr("Backup"), pFullFileName
  invoke StrDispose, [xsi].pBackupDir
  mov [xsi].pBackupDir, $invoke(StrNew, pItem)

  ;Printing (ADE_Print.inc)
  invoke AppPrintFontLoad, xsi, pFullFileName

  ;Load file types
  mov dIndex, 0
  .while TRUE
    inc dIndex
    lea xdi, cItemName
    WriteF xdi, "FT¦UD", dIndex
    invoke IniReadMStr, addr pItem, addr szFileTypes, addr cItemName, NULL, pFullFileName
    .break .if eax == 0
    invoke GetFileTypeArgs, pItem
    .if eax != FALSE
      OCall [xsi].FileTypes::FileTypeCollection.Insert, pItem, edi, ebx
    .endif
  .endw
  ;The output pane (ADE_Output.adeout) always has the content type OUT, even if ADE.ini has no
  ;  entry for it (an entry of ADE.ini is found first, the duplicate is not inserted)
  OCall [xsi].FileTypes::FileTypeCollection.Search, $OfsCStr("adeout")
  .if eax == FALSE
    OCall [xsi].FileTypes::FileTypeCollection.Insert, $OfsCStr("adeout"), ECT_OUT, \
                                         EFF_UTF8 or (1 shl (EFF_ALLOWED_SHIFT + EFF_UTF8))
  .endif
  ;Load perceived text type
  invoke IniReadMStr, addr pItem, addr szFileTypes, addr szPerceived, NULL, pFullFileName
  invoke GetFileTypeArgs, pItem
  mov [xsi].FileTypes.PerceivedTextType.dFileFormat, ebx
  mov [xsi].FileTypes.PerceivedTextType.dContentType, edi


  ;Load Editor resources
  mov hDC, $invoke(GetWindowDC, [xsi].hWnd)
  OCall [xsi].AsmEditorResources::EditorResources.ConfigLoad, pFullFileName, $OfsCStr("ASM"), hDC
  OCall [xsi].ResEditorResources::EditorResources.ConfigLoad, pFullFileName, $OfsCStr("RES"), hDC
  OCall [xsi].TxtEditorResources::EditorResources.ConfigLoad, pFullFileName, $OfsCStr("TXT"), hDC
  OCall [xsi].OutEditorResources::EditorResources.ConfigLoad, pFullFileName, $OfsCStr("OUT"), hDC
  invoke ReleaseDC, [xsi].hWnd, hDC

  invoke IniFreeMStr, addr pItem
  ;The full INI file name is kept for the MRU lists, which are written at runtime
  lea xax, szConfigurationFile
  mov xcx, [xsi].pIniFile
  .if xcx != NULL && xcx != xax
    invoke MemBlockFree, xcx
  .endif
  m2m [xsi].pIniFile, pFullFileName, xax
  invoke MruInit, xsi                                   ;UTF-16 ADE.ini, old MRU files
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ColorsReload
; Purpose:    Apply the colors of ADE.ini at runtime (after Setup > OK): editor types, Solution
;             Manager, all open editors. Other settings still need a restart.
; Arguments:  None.
; Return:     Nothing.

Method Application.ColorsReload, uses xsi
  local hDC:HDC

  SetObject xsi
  .if [xsi].pIniFile != NULL
    mov hDC, $invoke(GetWindowDC, [xsi].hWnd)
    OCall [xsi].AsmEditorResources::EditorResources.ColorsReload, [xsi].pIniFile, $OfsCStr("ASM"), hDC
    OCall [xsi].ResEditorResources::EditorResources.ColorsReload, [xsi].pIniFile, $OfsCStr("RES"), hDC
    OCall [xsi].TxtEditorResources::EditorResources.ColorsReload, [xsi].pIniFile, $OfsCStr("TXT"), hDC
    OCall [xsi].OutEditorResources::EditorResources.ColorsReload, [xsi].pIniFile, $OfsCStr("OUT"), hDC
    invoke ReleaseDC, [xsi].hWnd, hDC
    OCall [xsi].SlnMgr::SolutionManager.ColorsLoad, [xsi].pIniFile
    mov xax, [xsi].pClientWnd
    .if xax != NULL
      OCall xax::ClientWnd.UpdateEditors
    .endif
    invoke RedrawWindow, [xsi].hWnd, NULL, 0, RDW_INVALIDATE or RDW_ERASE or RDW_ALLCHILDREN
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Deserialize
; Purpose:    Restore serialized members to its original values.
; Arguments:  Arg1: -> DESER_INFO.
; Return:     Nothing.

Method Application.Deserialize, uses xsi, pDeserInfo:PDESER_INFO
  SetObject xsi
  ACall xsi.Deserialize, pDeserInfo
  OCall [xsi].pClientWnd::ClientWnd.Deserialize, pDeserInfo
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Done
; Purpose:    Finalize the application object. Objects associated with window controls are
;             destroyed by Windows automatically when WM_DESTROY is send.
; Arguments:  None.
; Return:     Nothing.

Method Application.Done, uses xsi
  SetObject xsi
  invoke ExpDone                                        ;Needs pIniFile
  invoke DbgShutdown                                    ;Ends a program being debugged
  invoke AppTrDone

  lea xax, szConfigurationFile
  mov xcx, [xsi].pIniFile
  .if xcx != NULL && xcx != xax
    invoke MemBlockFree, xcx
  .endif
  mov [xsi].pIniFile, NULL
  invoke StrDispose, [xsi].pWspFile
  mov [xsi].pWspFile, NULL
  invoke StrDispose, [xsi].pBackupDir
  mov [xsi].pBackupDir, NULL

  .if [xsi].hDevMode != 0
    invoke GlobalFree, [xsi].hDevMode
  .endif
  .if [xsi].hDevNames != 0
    invoke GlobalFree, [xsi].hDevNames
  .endif

  ;Destroy resources
  OCall [xsi].Compl::CodeComplete.Done                  ;Member completion list
  OCall [xsi].Tips::CodeTips.Done                       ;Code tips
  OCall [xsi].SharedResources::EditorSharedResources.Done
  OCall [xsi].AsmEditorResources::EditorResources.Done
  OCall [xsi].ResEditorResources::EditorResources.Done
  OCall [xsi].TxtEditorResources::EditorResources.Done
  OCall [xsi].OutEditorResources::EditorResources.Done

  OCall [xsi].FileTypes::FileTypeCollection.Done

  OCall [xsi].IconImageList::MaskedImageList.Done
  OCall [xsi].RBar::AdeRebar.Done
  OCall [xsi].SBar::AdeStatusbar.Done
  OCall [xsi].TbFile::AdeToolbar.Done
  OCall [xsi].TbEdit::AdeToolbar.Done
  OCall [xsi].TbWindow::AdeToolbar.Done
  OCall [xsi].TbOutput::AdeToolbar.Done
  OCall [xsi].TbDebug::AdeToolbar.Done
  OCall [xsi].TbGitHub::AdeToolbar.Done
;  OCall [xsi].PropWnd::PropertiesWnd.Done
  OCall [xsi].SlnMgr::SolutionManager.Done
  OCall [xsi].SplitterVert::NeoSplitter.Done
  OCall [xsi].MdiButtons::AdeMdiButtons.Done
  OCall [xsi].Menu::NeoMenu.Done

  OCall [xsi].FindDlg::DialogModeless.Done

  OCall [xsi].ScriptHost::ScriptEngine.Done

  Destroy [xsi].pClientWnd

  .if hAdeStatusFont != 0                               ;AppStatusbarFont (ADE_Dpi.inc)
    invoke DeleteObject, hAdeStatusFont
    mov hAdeStatusFont, 0
  .endif
  .if hAdeToolbarFont != 0                              ;AppToolbarsDpi (ADE_Dpi.inc)
    invoke DeleteObject, hAdeToolbarFont
    mov hAdeToolbarFont, 0
  .endif

  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Execute
; Purpose:    Execute a command.
; Arguments:  Arg1 -> Command string.
; Return:     eax = TRUE if succeeded, otherwise FALSE.
;             ecx = Error code.

Method Application.Execute, uses xbx xdi xsi, pCommand:PSTRING
  local dRetValue:DWORD, dErrCode:DWORD, SEI:SHELLEXECUTEINFO
  local cBuffer[4096]:CHR

  SetObject xsi
  invoke GetEnvironmentVariable, $OfsCStr("PATH"), addr cBuffer, lengthof cBuffer
  DbgStr cBuffer
  mov dRetValue, FALSE
  mov dErrCode, 0
  invoke ExpandEnvironmentStrings, pCommand, NULL, 0
  mov edi, eax
  invoke StrAlloc, eax
  .if xax != NULL
    mov xbx, xax
    invoke ExpandEnvironmentStrings, pCommand, xbx, edi
    mov SEI.cbSize, sizeof(SEI)
    mov SEI.fMask, SEE_MASK_NOASYNC                     ;SlnRunCommand restores the current directory
    m2m SEI.hwnd, [xsi].hWnd, xax
    c2m SEI.lpVerb, $OfsCStr("open"), xax
    mov SEI.lpFile, xbx
    mov SEI.lpParameters, NULL
    mov SEI.lpDirectory, NULL
    mov SEI.nShow, SW_SHOW
    mov SEI.hInstApp, 0
    mov SEI.lpIDList, NULL
    mov SEI.lpClass, NULL
    mov SEI.hkeyClass, 0
    mov SEI.dwHotKey, 0
    mov SEI.hIcon, 0
    mov SEI.hMonitor, 0
    mov SEI.hProcess, 0
    invoke ShellExecuteEx, addr SEI
    .if eax == FALSE
      invoke GetLastError
      mov dErrCode, eax
    .else
      mov dRetValue, TRUE
    .endif
    invoke StrDispose, xbx
  .else
    mov dErrCode, ERROR_NOT_ENOUGH_MEMORY
  .endif
  mov eax, dRetValue
  mov ecx, dErrCode
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.FindEditorByFileName
; Purpose:    Search in all editor windows for a matching file name.
; Arguments:  Arg1 -> FileName.
; Return:     xax -> Editor.
;             xcx = Editor Window HANDLE.

FindEditorInfo struct
  pFileName   PSTRING   ?
  pEditor     $ObjPtr(Editor) ?
  hEditor     HWND      ?
FindEditorInfo ends
PFindEditorInfo typedef ptr FindEditorInfo

align ALIGN_CODE
FindEditor proc uses xbx xdi hWnd:HWND, lParam:PFindEditorInfo
  ANNOTATION use:lParam

  invoke SendMessage, hWnd, WM_GETOBJECTINSTANCE, 0, 0
  .if xax != NULL
    mov xbx, xax
    invoke GetObjectID, xax
    .if eax == ADE_EditorID
      mov xdi, lParam
      invoke StrIComp, [xbx].$Obj(Editor).pFullFileName, [xdi].FindEditorInfo.pFileName
      .if eax == 0
        mov [xdi].FindEditorInfo.pEditor, xbx
        m2m [xdi].FindEditorInfo.hEditor, hWnd, xax
        ret                                             ;eax = 0 => Stop enumeration
      .endif
    .endif
  .endif
  mov eax, TRUE                                         ;Continue enumeration
  ret
FindEditor endp

Method Application.FindEditorByFileName, uses xsi, pFullFileName:PSTRING
  local FEI:FindEditorInfo, cExpanded[ADE_PATH_CHARS]:CHR

  SetObject xsi
  m2m FEI.pFileName, pFullFileName, xax
  ;Names of tree items can hold environment variables (e.g. %OBJASM_PATH%\Code\Macros\x.inc),
  ;  the Editors hold the expanded full name
  invoke StrLScan, pFullFileName, "%"
  .if xax != NULL
    invoke ExpandEnvironmentStrings, pFullFileName, addr cExpanded, lengthof cExpanded
    .if eax != 0 && eax <= lengthof cExpanded
      lea xax, cExpanded
      mov FEI.pFileName, xax
    .endif
  .endif
  mov FEI.pEditor, NULL
  mov FEI.hEditor, 0
  mov xcx, [xsi].pClientWnd
  invoke EnumChildWindows, [xcx].$Obj(ClientWnd).hWnd, offset FindEditor, addr FEI
  mov xax, FEI.pEditor
  mov xcx, FEI.hEditor
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.GetActiveChild
; Purpose:    Return the currently active Child window.
; Arguments:  None.
; Return:     xax -> ChildWnd object or NULL.

Method Application.GetActiveChild
  SetObject xcx
  mov xax, [xcx].pClientWnd
  mov xcx, [xax].$Obj(ClientWnd).hWnd
  invoke SendMessage, xcx, WM_MDIGETACTIVE, 0, 0
  .if xax
    invoke SendMessage, xax, WM_GETOBJECTINSTANCE, 0, 0
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.GetActiveEditor
; Purpose:    Return the currently active Editor.
; Arguments:  None.
; Return:     xax -> Editor or NULL.

Method Application.GetActiveEditor, uses xbx
  SetObject xcx
  OCall xcx.GetActiveChild
  .if xax != NULL
    mov xbx, xax
    invoke GetObjectID, xax
    .if eax == ADE_EditorID
      mov xax, xbx
    .else
      xor eax, eax                                      ;The active child is not an Editor
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  StripNumSuffix
; Purpose:    Remove a ":<number>" suffix from a string (e.g. "File.inc:123").
;             A drive colon ("C:\...") is never taken as suffix.
; Arguments:  Arg1: -> String. It is truncated at the ":" if a suffix was found.
; Return:     eax = Number or -1 if there is no suffix.

StripNumSuffix proc uses xbx xdi pString:PSTRING
  local dValue:DWORD

  invoke StrLength, pString
  mov ebx, eax                                          ;ebx = index after the last char
  mov xdi, pString
  ;Go back over the digits
  mov ecx, ebx
  .while ecx != 0
    movzx eax, CHR ptr [xdi + sizeof(CHR)*xcx - sizeof(CHR)]
    .break .if eax < '0' || eax > '9'
    dec ecx
  .endw
  ;ecx = index of the first digit, at least one digit and at most 9 digits
  mov eax, ebx
  sub eax, ecx
  .if eax == 0 || eax > 9 || ecx < 3
    mov eax, -1                                         ;"C:1" is not a suffix
    ret
  .endif
  movzx eax, CHR ptr [xdi + sizeof(CHR)*xcx - sizeof(CHR)]
  .if eax != ':'
    mov eax, -1
    ret
  .endif
  ;Convert the digits
  mov dValue, 0
  mov edx, ecx
  .while edx < ebx
    movzx eax, CHR ptr [xdi + sizeof(CHR)*xdx]
    sub eax, '0'
    imul ecx, dValue, 10
    add ecx, eax
    mov dValue, ecx
    inc edx
  .endw
  ;Truncate at the ":"
  mov ecx, ebx
  .while ecx != 0
    dec ecx
    movzx eax, CHR ptr [xdi + sizeof(CHR)*xcx]
    .if eax == ':'
      m2z CHR ptr [xdi + sizeof(CHR)*xcx]
      .break
    .endif
  .endw
  mov eax, dValue
  ret
StripNumSuffix endp

; --------------------------------------------------------------------------------------------------
; Procedure:  EditorGotoLine
; Purpose:    Show a line of an Editor and place the caret on it.
; Arguments:  Arg1: -> Editor.
;             Arg2: Line index.
;             Arg3: Char index (limited to the line length).
; Return:     Nothing.

EditorGotoLine proc uses xbx xdi pEditor:POINTER, dLineIndex:DWORD, dCharIndex:DWORD
  mov xbx, pEditor
  mov eax, [xbx].$Obj(Editor).Lines.dCount
  .if eax == 0
    ret
  .endif
  dec eax
  .if dLineIndex > eax
    mov dLineIndex, eax
  .endif
  OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, dLineIndex
  .if xax != NULL
    mov ecx, [xax].$Obj(EditorLine).dLength
    .if dCharIndex > ecx
      mov dCharIndex, ecx
    .endif
  .endif

  OCall xbx::Editor.FoldReveal, dLineIndex              ;A folded line must be visible
  OCall xbx::Editor.SelectionResetAll
  mov xdi, [xbx].$Obj(Editor).pFocusedView
  .if xdi == NULL
    ;A new Editor may not have a focused View yet => first View
    OCall [xbx].$Obj(Editor).Displays::Collection.ItemAt, 0
    .if xax != NULL
      lea xdi, [xax].$Obj(EditorDisplay).View
    .endif
  .endif
  .if xdi != NULL
    m2m [xdi].$Obj(EditorView).CaretLocation.dLineIndex, dLineIndex, eax
    m2m [xdi].$Obj(EditorView).CaretLocation.dCharIndex, dCharIndex, eax
    mov [xdi].$Obj(EditorView).dLockedCharIndex, -1
    OCall xdi::EditorView.ScrollPageLeft, -1
    OCall xdi::EditorView.ScrollCaretInViewRight
    OCall xdi::EditorView.ScrollCaretInViewTop
    OCall xdi::EditorView.ScrollCaretInViewBottom
    OCall xdi::EditorView.SelectBeginAtCaretLocation
    OCall xdi::EditorView.CaretSet
    invoke SetFocus, [xdi].$Obj(EditorView).hWnd
  .endif
  invoke RedrawWindow, [xbx].$Obj(Editor).hWnd, NULL, 0, RDW_INVALIDATE or RDW_ALLCHILDREN
  ret
EditorGotoLine endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GotoParseNum
; Purpose:    Read a decimal number of an ANSI string, leading blanks are skipped.
; Arguments:  Arg1: -> ANSI string.
; Return:     eax = Value (0 if there is no digit), xdx -> Char after the number.

GotoParseNum proc pStr:PSTRINGA
  xor eax, eax
  mov xdx, pStr
  .while BYTE ptr [xdx] == " " || BYTE ptr [xdx] == 9
    inc xdx
  .endw
  .while TRUE
    movzx ecx, BYTE ptr [xdx]
    .break .if ecx < "0" || ecx > "9"
    imul eax, eax, 10
    sub ecx, "0"
    add eax, ecx
    inc xdx
  .endw
  ret
GotoParseNum endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppGotoLine
; Purpose:    Edit > Go to line (Ctrl+G): ask for "line" or "line:column" (1-based) and jump there
;             in the active Editor. A line beyond the end goes to the last line.
; Arguments:  Arg1: -> Application.
; Return:     Nothing.

AppGotoLine proc uses xbx xdi xsi pApp:POINTER
  local InpDlg:$Obj(SimpleInputDialog), dLine:DWORD, dCol:DWORD

  mov xsi, pApp
  OCall xsi::Application.GetActiveEditor
  .if xax == NULL
    invoke MessageBeep, MB_ICONWARNING
    ret
  .endif
  mov xbx, xax                                          ;xbx -> Editor
  New InpDlg::SimpleInputDialog
  OCall InpDlg::SimpleInputDialog.Init, xsi, [xsi].$Obj(Application).hWnd, \
        $OfsCStrA("Line number, optionally followed by :column"), $OfsCStrA("Go to line")
  OCall InpDlg::SimpleInputDialog.Show
  .if eax != IDCANCEL && InpDlg.pResult != NULL
    invoke GotoParseNum, InpDlg.pResult
    mov dLine, eax
    mov dCol, 0
    mov xdi, xdx
    .while BYTE ptr [xdi] == " " || BYTE ptr [xdi] == 9
      inc xdi
    .endw
    .if BYTE ptr [xdi] == ":" || BYTE ptr [xdi] == ","
      inc xdi
      invoke GotoParseNum, xdi
      mov dCol, eax
    .endif
    .if dLine != 0
      dec dLine                                         ;1-based => index
      .if dCol != 0
        dec dCol
      .endif
      invoke EditorGotoLine, xbx, dLine, dCol           ;Clamps line and column
    .else
      invoke MessageBeep, MB_ICONWARNING                ;No number
    .endif
  .endif
  OCall InpDlg::SimpleInputDialog.Done
  ret
AppGotoLine endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.OpenArgument
; Purpose:    Open a command line argument:
;             - Workspace (.adewsp) file: the current workspace is closed, then it is loaded.
;             - Solution (.adesln) or project (.adeprj) file.
;             - Any other file, optionally followed by ":line" or ":line:column" (1-based).
;               If the file is not found and has no path, it is searched by name in the solution.
; Arguments:  Arg1: -> Argument.
; Return:     Nothing.

Method Application.OpenArgument, uses xbx xdi xsi, pArg:PSTRING
  local cName[ADE_PATH_CHARS]:CHR, dLine:DWORD, dCol:DWORD, pFound:PSTRING
  local hProject:HTREEITEM, hItem:HTREEITEM, pNamePart:PSTRING

  SetObject xsi

  ;Workspace file? Its full name is kept as the name of the current workspace, so it is resolved
  ;  against the current directory first.
  invoke PathFindExtension, pArg
  invoke StrIComp, xax, $OfsCStr(".adewsp")             ;Extensions are case insensitive
  .if eax == 0
    invoke GetFullPathName, pArg, lengthof cName, addr cName, NULL
    .if eax == 0 || eax >= lengthof cName
      invoke StrCCopy, addr cName, pArg, lengthof cName - 1
    .endif
    OCall xsi.WorkspaceSwitch, addr cName               ;Saves a changed named workspace
    ExitMethod
  .endif

  OCall xsi.ProjectOpen, pArg                           ;Solution or project file?
  .if eax != FALSE
    ExitMethod
  .endif

  ;Optional ":line" or ":line:column"
  invoke StrCCopy, addr cName, pArg, lengthof cName - 1
  mov dLine, 0
  mov dCol, 0
  invoke StripNumSuffix, addr cName
  .if eax != -1
    mov dLine, eax
    invoke StripNumSuffix, addr cName
    .if eax != -1
      m2m dCol, dLine, ecx                              ;"file:line:column"
      mov dLine, eax
    .endif
  .endif

  ;Not found => search the file name in the solution
  mov pFound, NULL
  invoke PathFileExists, addr cName
  .if eax == FALSE
    invoke PathFindFileName, addr cName
    lea xcx, cName
    .if xax == xcx                                      ;Name without path
    .ifBitClr [xsi].SlnMgr.dFlags, SMF_EMPTY
      lea xbx, [xsi].SlnMgr
      invoke SendMessage, [xbx].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
      invoke SendMessage, [xbx].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_CHILD, xax
      .while xax != 0 && pFound == NULL
        mov hProject, xax
        OCall xbx::SolutionManager.GetNextFileItem, hProject, hProject
        .while xax != 0
          mov hItem, xax
          OCall xbx::SolutionManager.GetItemFullFileName, hItem
          .if xax != NULL
            mov xdi, xax
            mov pNamePart, $invoke(PathFindFileName, xdi)
            invoke StrIComp, pNamePart, addr cName
            .if eax == 0
              mov pFound, xdi                           ;Keep it
              .break
            .endif
            invoke StrDispose, xdi
          .endif
          OCall xbx::SolutionManager.GetNextFileItem, hItem, hProject
        .endw
        invoke SendMessage, [xbx].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_NEXT, hProject
      .endw
    .endif
    .endif
  .endif

  .if pFound != NULL
    OCall xsi.LaunchEditor, pFound, SW_SHOW
    mov xbx, xax
    invoke StrDispose, pFound
  .else
    OCall xsi.LaunchEditor, addr cName, SW_SHOW
    mov xbx, xax
  .endif

  ;Jump to the line
  .if xbx != NULL && dLine != 0
    dec dLine
    .if dCol != 0
      dec dCol
    .endif
    invoke EditorGotoLine, xbx, dLine, dCol
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Init
; Purpose:    Initialize the application object.
; Arguments:  None.
; Return:     Nothing.

Method Application.Init, uses xbx xdi xsi
  local pAppArgsW:POINTER, dArgCount:DWORD, MenuItemInfo:MENUITEMINFO

  SetObject xsi
  ACall xsi.Init

  ;Per monitor DPI: dAdeDpi = system DPI until the main window exists (ADE_Dpi.inc)
  invoke AdeDpiInit
  invoke AppStatusbarScale
  invoke AdeHighContrastQuery                           ;Before ConfigLoad (ADE_Contrast.inc)

  ;Startup
  mov [xsi].pCommandLine, $invoke(GetCommandLine)
  invoke ParseCmdLineArgs, [xsi].pCommandLine
  mov pAppArgsW, xax
  mov dArgCount, ecx

  ;Lua setup
  OCall [xsi].ScriptHost::ScriptEngine.Init, xsi

  ;Rebar + Statusbar + ListView + TabControl + ComboBoxEx
  invoke LoadCommonControls, ICC_COOL_CLASSES or ICC_BAR_CLASSES or \
                             ICC_LISTVIEW_CLASSES or ICC_TAB_CLASSES or ICC_USEREX_CLASSES or \
                             ICC_HOTKEY_CLASS

  OCall [xsi].FileTypes::FileTypeCollection.Init, xsi, 10, 10, COL_MAX_CAPACITY

  ;Create Editor (shared)Resources
  OCall [xsi].SharedResources::EditorSharedResources.Init, xsi
  OCall [xsi].Tips::CodeTips.Init, xsi                  ;Code tips: Windows lists
  OCall [xsi].Compl::CodeComplete.Init, xsi             ;Member completion list
  OCall [xsi].AsmEditorResources::EditorResources.Init, xsi, addr [xsi].SharedResources
  OCall [xsi].ResEditorResources::EditorResources.Init, xsi, addr [xsi].SharedResources
  OCall [xsi].TxtEditorResources::EditorResources.Init, xsi, addr [xsi].SharedResources
  OCall [xsi].OutEditorResources::EditorResources.Init, xsi, addr [xsi].SharedResources

  OCall xsi.ConfigLoad

  ;Load application & menu icons
  lea xbx, [xsi].IconImageList
  OCall xbx::MaskedImageList.Init, xsi, APP_ICON_SIZE, APP_ICON_SIZE, APP_ICON_COUNT
  invoke AppIconsLoad, xsi                              ;Icons in the size of dAdeDpi (AppIconNames)

  mov [xsi].hAccelerators, $invoke(LoadAccelerators, hInstance, $OfsCStr("HOTKEYS"))
  invoke KeyInit, [xsi].hAccelerators                   ;Defaults + [Keys] of ADE.ini

  ;Obtain handles for possible menus and submenus
  mov [xsi].hMenuInit, $invoke(LoadMenu, hInstance, $OfsCStr("MDIMENUINIT"))
  mov [xsi].hMenuChild, $invoke(LoadMenu, hInstance, $OfsCStr("MDIMENUCHILD"))
  ;Window popup, found by its ID (the position changes when popups are added, e.g. View)
  mov MenuItemInfo.cbSize, sizeof(MENUITEMINFO)
  mov MenuItemInfo.fMask, MIIM_SUBMENU
  m2z MenuItemInfo.hSubMenu
  invoke GetMenuItemInfo, [xsi].hMenuChild, IDM_WINDOW, FALSE, addr MenuItemInfo
  m2m [xsi].hMenuChildWnd, MenuItemInfo.hSubMenu, xax
  mov [xsi].hMenuContextEditor, $invoke(LoadMenu, hInstance, $OfsCStr("CONTEXTMENU_EDITOR"))
  mov [xsi].hMenuContextProject, $invoke(LoadMenu, hInstance, $OfsCStr("CONTEXTMENU_PROJECT"))

  invoke CreateWindowEx, WS_EX_APPWINDOW or WS_EX_WINDOWEDGE,
                         offset szApplicationClassName, offset szAppTitle, \
                         WS_OVERLAPPEDWINDOW or WS_CLIPCHILDREN, \
                         CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,\
                         NULL, [xsi].hMenuInit, hInstance, pSelf

  ;Create and Initialize Client window
  mov [xsi].pClientWnd, $New(ClientWnd)
  OCall xax::ClientWnd.Init, xsi
  mov xax, [xsi].pClientWnd
  mov xdi, [xax].$Obj(ClientWnd).hWnd

  ;Create and initialize NeoMenu
  invoke AppMenuInit, xsi, xdi                          ;In the caption (ADE_FrameMenu.inc)
  .if dTouchActive != FALSE
    invoke AdeScale, TOUCH_MENU_EXTRA                   ;Higher menu items in touch mode
    mov [xsi].Menu.dItemExtra, eax
  .endif

  OCall xsi.ChangeLanguage, [xsi].dLangID

  OCall [xsi].FindDlg::FindDialog.Init, xsi
  OCall [xsi].FindDlg::FindDialog.Show
  invoke ShowWindow, [xsi].FindDlg.hWnd, SW_HIDE

  lea xbx, [xsi].TbEdit
  invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_CUT, FALSE
  invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_COPY, FALSE
  invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_PASTE, FALSE
  invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_DELETE, FALSE
  invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_UNDO, FALSE
  invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_REDO, FALSE
  invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_INDENT, FALSE
  invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_OUTDENT, FALSE
  invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_COMMENT, FALSE
  invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_UNCOMMENT, FALSE
  invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_FIND, FALSE

  ;Everything was created for the system DPI. The window may be on a monitor with another one.
  DpiLogState "Startup"
  invoke AdeDpiOfWnd, [xsi].hWnd
  OCall xsi.DpiApply, eax, FALSE

  invoke ShowWindow, [xsi].hWnd, SW_SHOWNORMAL
  HcLayout "startup"                                    ;Debug log (ADE_Contrast.inc)

  ;Load files from the command line
  xor ebx, ebx
  mov xdi, pAppArgsW
  .while ebx < dArgCount
    .if ebx != 0                                        ;Skip first argument (Application name)
      OCall xsi.OpenArgument, PSTRINGW ptr [xdi]        ;Solution, project or file[:line[:column]]
    .endif
    add xdi, sizeof(PSTRINGW)
    inc ebx
  .endw
  MemFree pAppArgsW
  invoke ExpStart                                       ;Explorer in the left panel, if it was the last view

  invoke UpdateWindow, [xsi].hWnd
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.LaunchEditor
; Purpose:    Check if the editor already exist. It not, try opening a new editor instance.
; Arguments:  Arg1: -> File name.
;             Arg2: Show command (SW_SHOW, SW_HIDE, etc.)
; Return:     xax -> New Editor or NULL if failed.
;             ecx = TRUE if the editor was previously open, otherwise FALSE.

Method Application.LaunchEditor, uses xbx xdi xsi, pFileName:PSTRING, dShowCmd:DWORD
  local pExpFullFileName:PSTRING

  SetObject xsi
  xor edi, edi                                          ;No Editor yet

  mov pExpFullFileName, $invoke(CreateExpFullFileName, pFileName)
  OCall xsi.FindEditorByFileName, pExpFullFileName
  .if xcx != 0
    mov xdi, xax
    mov xbx, xcx
    mov xax, [xsi].pClientWnd
    invoke SendMessage, [xax].$Obj(ClientWnd).hWnd, WM_MDIACTIVATE, xbx, 0
    mov ebx, TRUE

  .else
    OCall [xsi].FileTypes::FileTypeCollection.GetFileTypeInfo, pFileName
    .if xax != NULL
      mov xbx, xax
      New Editor
      .if xax != NULL
        mov xdi, xax
        mov ecx, [xbx].FILETYPEINFO.dContentType
        .if ecx == ECT_ASM
          lea xax, [xsi].AsmEditorResources
        .elseif ecx == ECT_RES
          lea xax, [xsi].ResEditorResources
        .elseif ecx == ECT_OUT
          lea xax, [xsi].OutEditorResources
        .else
          lea xax, [xsi].TxtEditorResources
        .endif
        OCall xdi::Editor.Init, [xsi].pClientWnd, xax, pExpFullFileName
        .if eax == TRUE
          invoke ShowWindow, [xdi].$Obj(Editor).hWnd, dShowCmd
        .else
          mov ebx, eax                                  ;FALSE = failed, -1 = delegated to the OS
          Kill xdi
          .if ebx == FALSE                              ;No error message if the OS opened the file
            invoke AppMsgBoxF, [xsi].hWnd, MB_OK or MB_ICONERROR, MSG_FILE_OPEN_FAIL, pFileName, NULL, NULL
          .endif
          xor edi, edi
        .endif
      .endif
      xor ebx, ebx
      jmp @@Exit
    .endif
    invoke AppMsgBoxF, [xsi].hWnd, MB_OK or MB_ICONERROR, MSG_FILE_TYPE_UNKNOWN, pFileName, NULL, NULL
    xor ebx, ebx
    xor edi, edi
  .endif

@@Exit:
  ;Recent files (ADE_MRU.inc). Not for hidden editors: the Find loop (project/solution scope) and
  ;  Lua's Application.NewEditor open every file hidden; each MruAdd rewrites ADE.ini (~200 ms).
  .if xdi != NULL && dShowCmd != SW_HIDE
    invoke MruAdd, xsi, MRU_FILE, pExpFullFileName
  .endif
  invoke StrDispose, pExpFullFileName
  mov xax, xdi
  mov ecx, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  SetMenuCmdState
; Purpose:    Enable or disable (gray) a menu command.
; Arguments:  Arg1: Menu HANDLE.
;             Arg2: Command ID.
;             Arg3: TRUE to enable, FALSE to disable.
; Return:     Nothing.

SetMenuCmdState proc hMenu:HMENU, dCmdID:DWORD, dEnable:DWORD
  mov eax, MF_BYCOMMAND or MF_ENABLED
  .if dEnable == FALSE
    mov eax, MF_BYCOMMAND or MF_DISABLED or MF_GRAYED
  .endif
  invoke EnableMenuItem, hMenu, dCmdID, eax
  ret
SetMenuCmdState endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.ManageGuiCmds
; Purpose:    Enable/Disable menu items and toolbar buttons.
; Arguments:  Arg1: Active focused window handle. If zero, commands are disabled.
; Return:     Nothing.

CheckEditorDirty proc uses xdi hWnd:HWND, lParam:XWORD
  invoke SendMessage, hWnd, WM_GETOBJECTINSTANCE, 0, 0
  .if xax != NULL
    mov xdi, xax
    invoke GetObjectID, xax
    .if eax == ADE_EditorID
      .ifBitSet [xdi].$Obj(Editor).dFlags, EDF_DIRTY
        mov xcx, lParam
        mov DWORD ptr [xcx], TRUE
        xor eax, eax
        ret
      .endif
    .endif
  .endif
  mov eax, TRUE
  ret
CheckEditorDirty endp

Method Application.ManageGuiCmds, uses xbx xdi xsi, hActiveWnd:HWND
  local dApplicationDirty:DWORD, dActiveEditorDirty:DWORD, dHasMDIChildren:DWORD
  local dHasSln:DWORD, dSlnDirty:DWORD, dHasProj:DWORD, dProjDirty:DWORD
  local hMenu1:HMENU, hMenu2:HMENU

;  DbgText "Application.ManageGuiCmds"
  SetObject xsi

  ;Let the FindDialog check the file scope radio buttons when the message queue is processed
  ;(posted, because a closing Editor window may still exist at this point)
  .if [xsi].FindDlg.hWnd != 0
    invoke PostMessage, [xsi].FindDlg.hWnd, WM_FDLG_UPDATESCOPE, 0, 0
  .endif
  OCall xsi.RequestOpenMarks                            ;Bold open files in the Solution Manager
  mov dHasMDIChildren, 0

  ;Editor menu and toolbar management
  mov xax, hActiveWnd
  .if xax != 0
    invoke SendMessage, xax, WM_GETOBJECTINSTANCE, 0, 0
  .endif
  .if xax != NULL
    mov xdi, xax

    mov xcx, [xsi].pClientWnd
    xor eax, eax
    cmp [xcx].$Obj(ClientWnd).dChildCount, 0
    setnz al
    mov dHasMDIChildren, eax

    invoke GetObjectID, xdi
    .if eax == ADE_EditorID ;----------------------------------------------
      ;Check application & active Editor for dirtyness
      xor eax, eax
      test [xdi].$Obj(Editor).dFlags, EDF_DIRTY
      setnz al
      mov dActiveEditorDirty, eax
      mov dApplicationDirty, eax
      .if ZERO?
        mov xcx, [xsi].pClientWnd
        invoke EnumChildWindows, [xcx].$Obj(ClientWnd).hWnd, addr CheckEditorDirty, addr dApplicationDirty
      .endif

      lea xbx, [xsi].TbFile
      invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_FILE_SAVE, dActiveEditorDirty
      invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_FILE_SAVEAS, dHasMDIChildren
      invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_FILE_SAVEALL, dApplicationDirty
      invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_FILE_CLOSE, dHasMDIChildren
      invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_FILE_CLOSEALL, dHasMDIChildren
      invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_FILE_PRINT, dHasMDIChildren

      lea xbx, [xsi].TbWindow
      invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_WINDOW_CASCADE, dHasMDIChildren
      invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_WINDOW_TILE_HOR, dHasMDIChildren
      invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_WINDOW_TILE_VER, dHasMDIChildren
      invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_WINDOW_ARRANGE, dHasMDIChildren
      invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_WINDOW_ZOOMIN, dHasMDIChildren
      invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_WINDOW_ZOOMOUT, dHasMDIChildren

      mov xbx, $invoke(AppMenuGet)             ;Get the current menu
      .if dActiveEditorDirty == FALSE
        mov edi, MF_BYCOMMAND or MF_DISABLED or MF_GRAYED
      .else
        mov edi, MF_BYCOMMAND or MF_ENABLED
      .endif
      invoke EnableMenuItem, xbx, IDM_FILE_SAVE,   edi
      invoke EnableMenuItem, xbx, IDM_FILE_SAVEAS, MF_BYCOMMAND or MF_ENABLED

      .if dApplicationDirty == FALSE
        mov edi, MF_BYCOMMAND or MF_DISABLED or MF_GRAYED
      .else
        mov edi, MF_BYCOMMAND or MF_ENABLED
      .endif
      invoke EnableMenuItem, xbx, IDM_FILE_SAVEALL,       edi

      invoke EnableMenuItem, xbx, IDM_FILE_CLOSE,         MF_BYCOMMAND or MF_ENABLED
      invoke EnableMenuItem, xbx, IDM_FILE_CLOSEALL,      MF_BYCOMMAND or MF_ENABLED
      invoke EnableMenuItem, xbx, IDM_FILE_PAGESETUP,     MF_BYCOMMAND or MF_ENABLED
      invoke EnableMenuItem, xbx, IDM_FILE_PRINTERSETUP,  MF_BYCOMMAND or MF_ENABLED
      invoke EnableMenuItem, xbx, IDM_FILE_PRINT,         MF_BYCOMMAND or MF_ENABLED
      invoke EnableMenuItem, xbx, IDM_FILE_PRINTPREVIEW,  MF_BYCOMMAND or MF_ENABLED
      invoke EnableMenuItem, xbx, IDM_EDIT_SELECTALL,     MF_BYCOMMAND or MF_ENABLED
      invoke EnableMenuItem, xbx, IDM_EDIT_FIND,          MF_BYCOMMAND or MF_ENABLED
      invoke EnableMenuItem, xbx, IDM_WINDOW_ZOOMIN,      MF_BYCOMMAND or MF_ENABLED
      invoke EnableMenuItem, xbx, IDM_WINDOW_ZOOMOUT,     MF_BYCOMMAND or MF_ENABLED
      invoke EnableMenuItem, xbx, IDM_WINDOW_ZOOMRESET,   MF_BYCOMMAND or MF_ENABLED
    .endif
    jmp @F
  .endif

  lea xbx, [xsi].TbFile
  invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_FILE_SAVE,       FALSE
  invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_FILE_SAVEAS,     FALSE
  invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_FILE_SAVEALL,    FALSE
  invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_FILE_CLOSE,      FALSE
  invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_FILE_CLOSEALL,   FALSE
  invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_FILE_PRINT,      FALSE

  lea xbx, [xsi].TbEdit
  invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_CUT,        FALSE
  invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_COPY,       FALSE
  invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_PASTE,      FALSE
  invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_DELETE,     FALSE
  invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_UNDO,       FALSE
  invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_REDO,       FALSE
  invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_INDENT,     FALSE
  invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_OUTDENT,    FALSE
  invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_COMMENT,    FALSE
  invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_UNCOMMENT,  FALSE
  invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_EDIT_FIND,       FALSE

  lea xbx, [xsi].TbWindow
  invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_WINDOW_CASCADE,  FALSE
  invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_WINDOW_TILE_HOR, FALSE
  invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_WINDOW_TILE_VER, FALSE
  invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_WINDOW_ARRANGE,  FALSE
  invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_WINDOW_ZOOMIN,   FALSE
  invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_WINDOW_ZOOMOUT,  FALSE

  mov xbx, $invoke(AppMenuGet)               ;Get the current menu
  invoke EnableMenuItem, xbx, IDM_FILE_SAVE,          MF_BYCOMMAND or MF_DISABLED or MF_GRAYED
  invoke EnableMenuItem, xbx, IDM_FILE_SAVEAS,        MF_BYCOMMAND or MF_DISABLED or MF_GRAYED
  invoke EnableMenuItem, xbx, IDM_FILE_SAVEALL,       MF_BYCOMMAND or MF_DISABLED or MF_GRAYED
  invoke EnableMenuItem, xbx, IDM_FILE_CLOSE,         MF_BYCOMMAND or MF_DISABLED or MF_GRAYED
  invoke EnableMenuItem, xbx, IDM_FILE_CLOSEALL,      MF_BYCOMMAND or MF_DISABLED or MF_GRAYED
  invoke EnableMenuItem, xbx, IDM_FILE_PAGESETUP,     MF_BYCOMMAND or MF_ENABLED
  invoke EnableMenuItem, xbx, IDM_FILE_PRINTERSETUP,  MF_BYCOMMAND or MF_ENABLED
  invoke EnableMenuItem, xbx, IDM_FILE_PRINT,         MF_BYCOMMAND or MF_DISABLED or MF_GRAYED
  invoke EnableMenuItem, xbx, IDM_FILE_PRINTPREVIEW,  MF_BYCOMMAND or MF_DISABLED or MF_GRAYED

  invoke EnableMenuItem, xbx, IDM_EDIT_CUT,           MF_BYCOMMAND or MF_DISABLED or MF_GRAYED
  invoke EnableMenuItem, xbx, IDM_EDIT_COPY,          MF_BYCOMMAND or MF_DISABLED or MF_GRAYED
  invoke EnableMenuItem, xbx, IDM_EDIT_PASTE,         MF_BYCOMMAND or MF_DISABLED or MF_GRAYED
  invoke EnableMenuItem, xbx, IDM_EDIT_DELETE,        MF_BYCOMMAND or MF_DISABLED or MF_GRAYED
  invoke EnableMenuItem, xbx, IDM_EDIT_SELECTALL,     MF_BYCOMMAND or MF_DISABLED or MF_GRAYED
  invoke EnableMenuItem, xbx, IDM_EDIT_UNDO,          MF_BYCOMMAND or MF_DISABLED or MF_GRAYED
  invoke EnableMenuItem, xbx, IDM_EDIT_REDO,          MF_BYCOMMAND or MF_DISABLED or MF_GRAYED
  invoke EnableMenuItem, xbx, IDM_EDIT_INDENT,        MF_BYCOMMAND or MF_DISABLED or MF_GRAYED
  invoke EnableMenuItem, xbx, IDM_EDIT_OUTDENT,       MF_BYCOMMAND or MF_DISABLED or MF_GRAYED
  invoke EnableMenuItem, xbx, IDM_EDIT_COMMENT,       MF_BYCOMMAND or MF_DISABLED or MF_GRAYED
  invoke EnableMenuItem, xbx, IDM_EDIT_UNCOMMENT,     MF_BYCOMMAND or MF_DISABLED or MF_GRAYED
  invoke EnableMenuItem, xbx, IDM_EDIT_FIND,          MF_BYCOMMAND or MF_DISABLED or MF_GRAYED

  mov xbx, [xsi].hMenuContextEditor
  invoke EnableMenuItem, xbx, IDM_EDIT_CUT,           MF_BYCOMMAND or MF_DISABLED or MF_GRAYED
  invoke EnableMenuItem, xbx, IDM_EDIT_COPY,          MF_BYCOMMAND or MF_DISABLED or MF_GRAYED
  invoke EnableMenuItem, xbx, IDM_EDIT_PASTE,         MF_BYCOMMAND or MF_DISABLED or MF_GRAYED
  invoke EnableMenuItem, xbx, IDM_EDIT_DELETE,        MF_BYCOMMAND or MF_DISABLED or MF_GRAYED
  invoke EnableMenuItem, xbx, IDM_EDIT_SELECTALL,     MF_BYCOMMAND or MF_DISABLED or MF_GRAYED
  invoke EnableMenuItem, xbx, IDM_EDIT_UNDO,          MF_BYCOMMAND or MF_DISABLED or MF_GRAYED
  invoke EnableMenuItem, xbx, IDM_EDIT_REDO,          MF_BYCOMMAND or MF_DISABLED or MF_GRAYED
  invoke EnableMenuItem, xbx, IDM_EDIT_INDENT,        MF_BYCOMMAND or MF_DISABLED or MF_GRAYED
  invoke EnableMenuItem, xbx, IDM_EDIT_OUTDENT,       MF_BYCOMMAND or MF_DISABLED or MF_GRAYED
  invoke EnableMenuItem, xbx, IDM_EDIT_COMMENT,       MF_BYCOMMAND or MF_DISABLED or MF_GRAYED
  invoke EnableMenuItem, xbx, IDM_EDIT_UNCOMMENT,     MF_BYCOMMAND or MF_DISABLED or MF_GRAYED
  invoke EnableMenuItem, xbx, IDM_EDIT_FIND,          MF_BYCOMMAND or MF_DISABLED or MF_GRAYED
  invoke EnableMenuItem, xbx, IDM_EDIT_INETSEARCH,    MF_BYCOMMAND or MF_DISABLED or MF_GRAYED
  invoke EnableMenuItem, xbx, IDM_EDIT_DEEPLWRITE,    MF_BYCOMMAND or MF_DISABLED or MF_GRAYED

@@:
  ;Solution and project menu management (main menu and project context menu)
  OCall [xsi].SlnMgr::SolutionManager.IsDirty
  mov dSlnDirty, eax
  xor eax, eax
  .ifBitClr [xsi].SlnMgr.dFlags, SMF_EMPTY
    inc eax
  .endif
  mov dHasSln, eax
  mov dHasProj, FALSE
  mov dProjDirty, FALSE
  OCall [xsi].SlnMgr::SolutionManager.GetCaretProject
  .if xax != 0
    mov xbx, xax
    mov dHasProj, TRUE
    OCall [xsi].SlnMgr::SolutionManager.IsProjectDirty, xbx
    mov dProjDirty, eax
  .endif

  invoke AppMenuGet
  mov hMenu1, xax
  m2m hMenu2, [xsi].hMenuContextProject, xax
  xor ebx, ebx
  .while ebx < 2
    .if ebx == 0
      mov xdi, hMenu1
    .else
      mov xdi, hMenu2
    .endif
    invoke SetMenuCmdState, xdi, IDM_SLN_SAVE,          dSlnDirty
    invoke SetMenuCmdState, xdi, IDM_SLN_SAVEAS,        dHasSln
    invoke SetMenuCmdState, xdi, IDM_SLN_CLOSE,         dHasSln
    invoke SetMenuCmdState, xdi, IDM_SLN_PROPERTIES,    dHasSln
    invoke SetMenuCmdState, xdi, IDM_SLN_BUILD,         dHasSln
    invoke SetMenuCmdState, xdi, IDM_PROJ_SAVE,         dProjDirty
    invoke SetMenuCmdState, xdi, IDM_PROJ_SAVEAS,       dHasProj
    invoke SetMenuCmdState, xdi, IDM_PROJ_EDIT,         dHasProj
    invoke SetMenuCmdState, xdi, IDM_PROJ_EXPORTSLN,    dHasProj
    invoke SetMenuCmdState, xdi, IDM_PROJ_REMOVE,       dHasProj
    invoke SetMenuCmdState, xdi, IDM_PROJ_NEWGROUP,     dHasSln     ;Also groups of the solution
    invoke SetMenuCmdState, xdi, IDM_PROJ_GROUP_EDIT,   dHasSln
    invoke SetMenuCmdState, xdi, IDM_PROJ_GROUP_NEW,    dHasSln
    invoke SetMenuCmdState, xdi, IDM_PROJ_GROUP_DELETE, dHasSln
    inc ebx
  .endw

  ;Output pane: only with a solution or project (its file is stored next to it)
  lea xbx, [xsi].TbOutput
  invoke SendMessage, [xbx].$Obj(AdeToolbar).hWnd, TB_ENABLEBUTTON, IDM_WINDOW_OUTPUT, dHasSln
  invoke AppOutputTbRequest                             ;Clear and Save (ScriptOutputTbUpdate)
  invoke ScriptOutputIsOpen
  or eax, dHasSln                                       ;An open pane can always be closed
  invoke SetMenuCmdState, hMenu1, IDM_VIEW_OUTPUT, eax

MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnActivateApp
; Purpose:    Event procedure for WM_ACTIVATEAPP message.
;             When the application is activated, the open files are checked for external changes
;             and the Solution Manager items for missing files (red cross).
;             The check is posted, since message boxes should not be shown during the activation.
; Arguments:  Arg1: First message parameter (TRUE = activated).
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method Application.OnActivateApp, uses xsi, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use:wParam lParam

  SetObject xsi
  .if wParam != FALSE && [xsi].dCheckingFiles == FALSE
    invoke PostMessage, [xsi].hWnd, WM_ADE_CHECKFILES, 0, 0
  .endif
  .if wParam != FALSE
    OCall xsi.RequestOpenMarks                          ;Solution Manager: files deleted or moved
    invoke GitActivated                                 ;ADE_GitHub.inc
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.RequestOpenMarks
; Purpose:    Request an update of the bold (open) file items in the Solution Manager. The update
;             is posted (WM_ADE_OPENMARKS), so a closing Editor is gone and several requests are
;             handled once.
; Arguments:  None.
; Return:     Nothing.

Method Application.RequestOpenMarks
  SetObject xcx
  .if [xcx].dOpenMarksPosted == FALSE && [xcx].hWnd != 0
    mov [xcx].dOpenMarksPosted, TRUE
    mov xax, [xcx].hWnd
    invoke PostMessage, xax, WM_ADE_OPENMARKS, 0, 0
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnOpenMarks
; Purpose:    Event procedure for WM_ADE_OPENMARKS message.
; Arguments:  Arg1: Not used.
;             Arg2: Not used.
; Return:     eax = Zero.

Method Application.OnOpenMarks, uses xsi, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use:wParam lParam

  SetObject xsi
  mov [xsi].dOpenMarksPosted, FALSE
  OCall [xsi].SlnMgr::SolutionManager.MarkOpenFiles
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnCopyData
; Purpose:    Event procedure for WM_COPYDATA message.
;             Another application (e.g. OA_Tools started from this ADE instance) requests to open a
;             file: dwData = ADE_COPYDATA_OPEN, lpData = WIDE string "file[:line[:column]]".
;             The data is only valid during this call, so it is copied and handled posted
;             (WM_ADE_OPENARG), which also releases the sender immediately.
; Arguments:  Arg1: Sender window handle.
;             Arg2: -> COPYDATASTRUCT.
; Return:     eax = TRUE if the request was accepted, otherwise FALSE.

Method Application.OnCopyData, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use:wParam

  SetObject xsi
  mov xbx, lParam
  xor edi, edi
  .if [xbx].COPYDATASTRUCT.dwData == ADE_COPYDATA_OPEN
    mov eax, [xbx].COPYDATASTRUCT.cbData
    .if eax >= 2*sizeof(CHRW) && eax <= ADE_PATH_CHARS*sizeof(CHRW)
      add eax, sizeof(CHRW)                             ;Room for a ZTC
      mov xdi, $MemAlloc(xax)                           ;Upper half of rax is zero
      .if xdi != NULL
        invoke MemClone, xdi, [xbx].COPYDATASTRUCT.lpData, [xbx].COPYDATASTRUCT.cbData
        mov ecx, [xbx].COPYDATASTRUCT.cbData
        and ecx, not (sizeof(CHRW) - 1)
        mov CHRW ptr [xdi + xcx], 0                     ;Make sure it is terminated
        invoke PostMessage, [xsi].hWnd, WM_ADE_OPENARG, 0, xdi
        .if eax == FALSE
          MemFree xdi
          xor edi, edi
        .endif
      .endif
    .endif
  .endif
  xor eax, eax
  .if xdi != NULL
    inc eax                                             ;TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnOpenArg
; Purpose:    Event procedure for WM_ADE_OPENARG message (posted by OnCopyData).
;             Bring ADE to the foreground and open the argument.
; Arguments:  Arg1: Not used.
;             Arg2: -> Argument (allocated with MemAlloc, freed here).
; Return:     eax = Zero.

Method Application.OnOpenArg, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use:wParam

  SetObject xsi
  mov xbx, lParam
  .if xbx != NULL
    invoke IsIconic, [xsi].hWnd
    .if eax != FALSE
      invoke ShowWindow, [xsi].hWnd, SW_RESTORE
    .endif
    invoke SetForegroundWindow, [xsi].hWnd
    OCall xsi.OpenArgument, xbx
    MemFree xbx
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnCheckFiles
; Purpose:    Event procedure for WM_ADE_CHECKFILES message.
;             Check all Editors for files that were changed outside ADE. For each changed file the
;             user is asked if it should be reloaded.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.
; Note:       If the user doesn't reload, the new file version is remembered, so the question is
;             only asked again when the file changes once more.

Method Application.OnCheckFiles, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local hNextWnd:HWND, pEditor:$ObjPtr(Editor), pFileName:PSTRING, pText2:PSTRING, dType:DWORD

  ANNOTATION use:wParam lParam

  SetObject xsi
  OCall [xsi].Tips::CodeTips.RequestRefresh             ;Includes changed outside of ADE
  .if [xsi].dCheckingFiles == FALSE                     ;Not while the questions are shown
    mov [xsi].dCheckingFiles, TRUE
    mov xbx, [xsi].pClientWnd

    ;Reloading doesn't destroy windows => the MDI children can be walked directly
    invoke GetWindow, [xbx].$Obj(ClientWnd).hWnd, GW_CHILD
    .while xax != 0
      mov xdi, xax
      invoke GetWindow, xdi, GW_HWNDNEXT
      mov hNextWnd, xax
      invoke SendMessage, xdi, WM_GETOBJECTINSTANCE, 0, 0
      .if xax != NULL
        mov pEditor, xax
        invoke GetObjectID, xax
        .if eax == ADE_EditorID
          OCall pEditor::Editor.FileCheckChanged
          .if eax != FALSE
            ;Show the Editor the question is about
            invoke IsWindowVisible, xdi
            .if eax != FALSE
              invoke SendMessage, [xbx].$Obj(ClientWnd).hWnd, WM_MDIACTIVATE, xdi, 0
            .endif

            mov xax, pEditor
            m2m pFileName, [xax].$Obj(Editor).pFullFileName, xcx
            .ifBitSet [xax].$Obj(Editor).dFlags, EDF_DIRTY
              c2m pText2, MSG_FILE_CHANGED_DIRTY, xax
              mov dType, MB_YESNO or MB_ICONWARNING
            .else
              c2m pText2, MSG_FILE_CHANGED, xax
              mov dType, MB_YESNO or MB_ICONQUESTION
            .endif
            invoke AppMsgBoxF, [xsi].hWnd, dType, pText2, pFileName, NULL, NULL

            .if eax == IDYES
              OCall pEditor::Editor.Reload
              mov [xsi].FindDlg.dContinue, FALSE        ;A running search refers to the old text
              .if eax == FALSE
                invoke AppMsgBoxF, [xsi].hWnd, MB_OK or MB_ICONERROR, MSG_FILE_RELOAD_FAIL, pFileName, NULL, NULL
              .endif
            .else
              OCall pEditor::Editor.FileStampUpdate     ;Don't ask again for this version
            .endif
          .endif
        .endif
      .endif
      mov xax, hNextWnd
    .endw

    mov [xsi].dCheckingFiles, FALSE
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnClose
; Purpose:    Event procedure for WM_CLOSE and WM_QUERYENDSESSION message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnClose, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local dMsg:DWORD

  ANNOTATION use:wParam lParam

  SetObject xsi
  mov dMsg, eax                                         ;Save windows message passed in eax

  invoke GitCloseAsk                                    ;A commit or push is running (ADE_GitHub.inc)
  .if eax == FALSE
    xor eax, eax                                        ;Closing cancelled
    ExitMethod
  .endif

  ;Save the solution, ask the Editors to save their content, save the workspace (next to the
  ;solution) and close the Editors. The user can cancel closing.
  mov dQOp, QOP_EXIT                                    ;The questions name the exit
  OCall xsi.WorkspaceClose, TRUE
  mov dQOp, QOP_NONE
  .if eax == FALSE
    xor eax, eax                                        ;Closing cancelled (FALSE for WM_QUERYENDSESSION)
    ExitMethod
  .endif

  mov xbx, [xsi].pClientWnd
  invoke DefFrameProc, [xsi].hWnd, [xbx].$Obj(ClientWnd).hWnd, dMsg, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

; --------------------------------------------------------------------------------------------------
; Procedure:  SaveEditor
; Purpose:    EnumChildWindows callback of "Save all": save a changed Editor that has a file name,
;             without a question. New (untitled) files are skipped: they need a name (Save As).
; Arguments:  Arg1: Window HANDLE.
;             Arg2: Not used.
; Return:     eax = TRUE (continue the enumeration).

align ALIGN_CODE
SaveEditor proc uses xbx hWnd:HWND, lParam:XWORD
  ANNOTATION use:lParam

  invoke SendMessage, hWnd, WM_GETOBJECTINSTANCE, 0, 0
  .if xax != NULL
    mov xbx, xax
    invoke GetObjectID, xax
    .if eax == ADE_EditorID
      .ifBitSet [xbx].$Obj(Editor).dFlags, EDF_DIRTY
        .ifBitClr [xbx].$Obj(Editor).dFlags, EDF_NEW_FILE
          .if [xbx].$Obj(Editor).pFullFileName != NULL
            OCall xbx::Editor.SaveTo, [xbx].$Obj(Editor).pFullFileName
          .endif
        .endif
      .endif
    .endif
  .endif
  mov eax, TRUE                                         ;Continue enumeration
  ret
SaveEditor endp

Method Application.OnCommand, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local hChildWnd:HWND, AboutDlg:$Obj(DialogAbout), SetupDlg:$Obj(SetupDialog)
  local pIFODlg:POINTER
  local pISIArr:POINTER, dCount:DWORD, pIShellItem:POINTER, pDisplayName:POINTER
  local ItemPropsDlg:$Obj(ItemPropsDialog), FilePropsDlg:$Obj(FilePropsDialog)
  local FileAssocDlg:$Obj(FileAssocDialog)
  local PageSetup:PAGESETUPDLG, Item:TVITEM
  local pScript:PSTRINGW, cBuffer[32]:CHR
  local dIndex:DWORD, hNewItem:HTREEITEM, hGroup:HTREEITEM, hProject:HTREEITEM, pScriptObj:POINTER
  local SW:$Obj(StopWatch)

  ANNOTATION use:lParam

  SetObject xsi
  mov xax, wParam
  movzx eax, ax                                         ;Command ID only (HIWORD = notification code)
  mov xbx, [xsi].pClientWnd
;  DbgDec eax
  .if ax == IDM_FILE_NEW                                ;Create a new default editor instance
    mov xdi, $New(Editor)
    .if xdi != NULL
      .if [xsi].dNewFileTypeDefault == ECT_RES
        lea xbx, [xsi].ResEditorResources
      .elseif [xsi].dNewFileTypeDefault == ECT_TXT
        lea xbx, [xsi].TxtEditorResources
      .else
        lea xbx, [xsi].AsmEditorResources
      .endif
      OCall xdi::Editor.Init, [xsi].pClientWnd, xbx, NULL
      .if eax != FALSE
        invoke ShowWindow, [xdi].$Obj(Editor).hWnd, SW_SHOW
      .else
        Kill xdi
      .endif
    .endif
    xor eax, eax
  .elseif ax == IDM_FILE_NEW_MASM                       ;Create a new MASM editor instance
    mov xdi, $New(Editor)
    .if xdi != NULL
      OCall xdi::Editor.Init, [xsi].pClientWnd, addr [xsi].AsmEditorResources, NULL
      .if eax != FALSE
        invoke ShowWindow, [xdi].$Obj(Editor).hWnd, SW_SHOW
      .else
        Kill xdi
      .endif
    .endif
    xor eax, eax
  .elseif ax == IDM_FILE_NEW_RESOURCE                   ;Create a new Resource editor instance
    mov xdi, $New(Editor)
    .if xdi != NULL
      OCall xdi::Editor.Init, [xsi].pClientWnd, addr [xsi].ResEditorResources, NULL
      .if eax != FALSE
        invoke ShowWindow, [xdi].$Obj(Editor).hWnd, SW_SHOW
      .else
        Kill xdi
      .endif
    .endif
    xor eax, eax
  .elseif ax == IDM_FILE_NEW_TEXT                       ;Create a new Text editor instance
    mov xdi, $New(Editor)
    .if xdi != NULL
      OCall xdi::Editor.Init, [xsi].pClientWnd, addr [xsi].TxtEditorResources, NULL
      .if eax != FALSE
        invoke ShowWindow, [xdi].$Obj(Editor).hWnd, SW_SHOW
      .else
        Kill xdi
      .endif
    .endif
    xor eax, eax
  .elseif ax == IDM_FILE_OPEN                           ;Open a file
    invoke CoCreateInstance, offset CLSID_FileOpenDialog, NULL, CLSCTX_ALL, \
                             offset IID_IFileOpenDialog, addr pIFODlg
    .if SUCCEEDED(eax)
      ICall pIFODlg::IFileOpenDialog.SetFileTypes, MultiFileSpecCount, addr MultiFileSpec
      ICall pIFODlg::IFileOpenDialog.SetFileTypeIndex, 2
      ICall pIFODlg::IFileOpenDialog.SetOptions, FOS_ALLOWMULTISELECT
      invoke AppFileDlgTexts, pIFODlg, MSG_FD_OPEN_FILE, MSG_FD_OPEN, MSG_FD_SEL_FILES

      ICall pIFODlg::IFileOpenDialog.Show, [xsi].hWnd
      .if SUCCEEDED(eax)
        ICall pIFODlg::IFileOpenDialog.GetResults, addr pISIArr
        ICall pISIArr::IShellItemArray.GetCount, addr dCount
        xor ebx, ebx
        .while ebx < dCount
          ICall pISIArr::IShellItemArray.GetItemAt, ebx, addr pIShellItem
          ICall pIShellItem::IShellItem.GetDisplayName, SIGDN_FILESYSPATH, addr pDisplayName
          OCall xsi.LaunchEditor, pDisplayName, SW_SHOW
          invoke CoTaskMemFree, pDisplayName
          ICall pIShellItem::IShellItem.Release
          inc ebx
        .endw
        ICall pISIArr::IShellItemArray.Release
      .endif
      ICall pIFODlg::IFileOpenDialog.Release
    .endif
    xor eax, eax

  .elseif ax == IDM_FILE_SAVE
    OCall xsi.GetActiveEditor
    .if xax != NULL
      .ifBitSet [xax].$Obj(Editor).dFlags, EDF_NEW_FILE
        OCall xax::Editor.SaveAs
      .else
        OCall xax::Editor.SaveTo, [xax].$Obj(Editor).pFullFileName
      .endif
    .endif
    xor eax, eax
  .elseif ax == IDM_FILE_SAVEAS
    OCall xsi.GetActiveEditor
    .if xax != NULL
      OCall xax::Editor.SaveAs
    .endif
    xor eax, eax
  .elseif ax == IDM_FILE_SAVEALL
    invoke EnumChildWindows, [xbx].$Obj(ClientWnd).hWnd, offset SaveEditor, NULL
    xor eax, eax
  .elseif (ax == IDM_FILE_CLOSE) || (ax == SC_CLOSE)    ;Close the active window
    invoke SendMessage, [xbx].$Obj(ClientWnd).hWnd, WM_MDIGETACTIVE, 0, 0
    .if xax != NULL
      invoke SendMessage, xax, WM_CLOSE, 0, 0
    .endif
    xor eax, eax
  .elseif ax == IDM_FILE_CLOSEALL                     ;Questions first, then all at once
    OCall xsi.EditorsCloseAll
    xor eax, eax
  .elseif ax == IDM_FILE_PAGESETUP
    mov PageSetup.lStructSize, sizeof(PageSetup)
    m2m PageSetup.hwndOwner, [xsi].hWnd, xax
    m2m PageSetup.hDevMode, [xsi].hDevMode, xcx
    m2m PageSetup.hDevNames, [xsi].hDevNames, xax
    mov PageSetup.Flags, PSD_INHUNDREDTHSOFMILLIMETERS or PSD_MARGINS or PSD_MINMARGINS
    m2z PageSetup.ptPaperSize.x
    m2z PageSetup.ptPaperSize.y
    m2z PageSetup.rtMinMargin.left
    m2z PageSetup.rtMinMargin.top
    m2z PageSetup.rtMinMargin.right
    m2z PageSetup.rtMinMargin.bottom
    s2s PageSetup.rtMargin, [xsi].PrintMargin, xax, xcx
    m2m PageSetup.hInstance, hInstance, xax
    m2z PageSetup.lCustData
    m2z PageSetup.lpfnPageSetupHook
    m2z PageSetup.lpfnPagePaintHook
    m2z PageSetup.lpPageSetupTemplateName
    m2z PageSetup.hPageSetupTemplate
    .if $invoke(PageSetupDlg, addr PageSetup)
      m2m [xsi].hDevMode, PageSetup.hDevMode, xax
      m2m [xsi].hDevNames, PageSetup.hDevNames, xcx
      s2s [xsi].PrintMargin, PageSetup.rtMargin, xax, xcx
    .endif
    xor eax, eax
  .elseif ax == IDM_FILE_PRINTERSETUP
    invoke PrnPrinterSetup, xsi                         ;Select the printer
    xor eax, eax
  .elseif ax == IDM_FILE_PRINTPREVIEW
    OCall xsi.GetActiveEditor
    .if xax != NULL
      mov pScriptObj, xax                               ;-> Editor
      invoke PrnPreview, pScriptObj
    .endif
    xor eax, eax
  .elseif ax == IDM_FILE_PRINT
    OCall xsi.GetActiveChild
    .if xax != NULL
      OCall xax::ChildWnd.Print                         ;Polymorphic call
    .endif
    xor eax, eax
  .elseif ax == IDM_BM_PREV || ax == IDM_BM_NEXT
    mov dIndex, 1                                       ;Next
    .if ax == IDM_BM_PREV
      mov dIndex, -1
    .endif
    OCall xsi.GetActiveEditor
    mov pScriptObj, xax                                 ;-> Active Editor or NULL
    invoke BmStep, addr [xsi].SlnMgr, pScriptObj, dIndex   ;Over all files of the solution
    xor eax, eax
  .elseif ax == IDM_ALIGN_ADD || ax == IDM_ALIGN_DEL     ;Editor context menu: alignment lines
    mov xdi, [xsi].pAlignRes                            ;Set by EditorView.OnContextMenu
    .if xdi != NULL
      .if ax == IDM_ALIGN_ADD
        OCall xdi::EditorResources.AlignColAdd, [xsi].dAlignCol
      .else
        OCall xdi::EditorResources.AlignColDelete, [xsi].dAlignCol
      .endif
      .if eax != FALSE
        OCall xbx::ClientWnd.UpdateEditors              ;All editors of this file type
      .endif
    .endif
    xor eax, eax
  .elseif ax >= IDM_BM_FIRST && ax <= IDM_BM_LAST
    movzx eax, ax
    sub eax, IDM_BM_FIRST
    mov dIndex, eax                                     ;Bookmark key index
    invoke BmGoto, addr [xsi].SlnMgr, dIndex            ;Editor context menu > Bookmarks
    xor eax, eax
  .elseif ax >= IDM_ATP_FIRST && ax <= IDM_ATP_LAST
    movzx eax, ax
    mov dIndex, eax
    invoke AtpCommand, xsi, dIndex                      ;Editor context menu > Add to project
    xor eax, eax
  .elseif (ax >= IDM_GS_FIRST && ax <= IDM_GS_LAST) || ax == IDM_GS_EDIT
    movzx eax, ax
    mov dIndex, eax
    invoke GsCommand, xsi, dIndex                       ;Global script
    xor eax, eax
  .elseif ax >= IDM_MRU_FIRST && ax <= IDM_MRU_LAST
    mov dIndex, eax                                     ;Recent solution, project or file
    invoke MruCommand, xsi, dIndex
    xor eax, eax
  .elseif ax == IDM_FILE_PIN
    ;The window state is the reference, not the button: a TBSTYLE_CHECK button has already
    ;toggled itself when its click arrives here, the menu command has not.
    lea xdi, [xsi].TbFile
    invoke SendMessage, [xdi].$Obj(AdeToolbar).hWnd, TB_GETSTATE, IDM_FILE_PIN, 0
    mov ebx, eax                                        ;ebx = button state
    invoke GetWindowLongPtr, [xsi].hWnd, GWL_EXSTYLE
    .ifBitSet eax, WS_EX_TOPMOST
      BitClr ebx, TBSTATE_CHECKED                       ;Pinned => unpin
      invoke SendMessage, [xdi].$Obj(AdeToolbar).hWnd, TB_SETSTATE, IDM_FILE_PIN, ebx
      invoke SetWindowPos, [xsi].hWnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOSIZE or SWP_NOMOVE
    .else
      BitSet ebx, TBSTATE_CHECKED                       ;Not pinned => pin
      invoke SendMessage, [xdi].$Obj(AdeToolbar).hWnd, TB_SETSTATE, IDM_FILE_PIN, ebx
      invoke SetWindowPos, [xsi].hWnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOSIZE or SWP_NOMOVE
    .endif
    xor eax, eax
  .elseif ax == IDM_FILE_SETUP
    New SetupDlg::SetupDialog
    OCall SetupDlg::SetupDialog.Init, xsi, [xsi].hWnd
    OCall SetupDlg::SetupDialog.Show
    mov dIndex, eax                                     ;Dialog result
    OCall SetupDlg::SetupDialog.Done
    .if [xsi].pIniFile != NULL
      invoke AppPrintFontLoad, xsi, [xsi].pIniFile        ;Takes effect immediately
      .if dIndex == IDOK || dIndex == IDC_SETUP_JUMP      ;Changes saved
        OCall xsi.ColorsReload                          ;Colors take effect immediately too
        invoke GitColors                                ;ADE_GitHub.inc
      .endif
    .endif
    .if dIndex == IDC_SETUP_JUMP
      invoke SetupJump, xsi                             ;Open ADE.ini (at a section)
    .endif
    xor eax, eax
  .elseif ax == IDM_FILE_ASSOC                          ;File associations (ADE_FileAssoc.inc)
    New FileAssocDlg::FileAssocDialog
    OCall FileAssocDlg::FileAssocDialog.Init, xsi, [xsi].hWnd
    OCall FileAssocDlg::FileAssocDialog.Show
    OCall FileAssocDlg::FileAssocDialog.Done
    xor eax, eax
  .elseif ax == IDM_FILE_EXIT
    invoke SendMessage, [xsi].hWnd, WM_CLOSE, 0, 0
    xor eax, eax

  .elseif ax == SC_RESTORE                              ;Restore the active window
    invoke SendMessage, [xbx].$Obj(ClientWnd).hWnd, WM_MDIGETACTIVE, 0, 0
    invoke SendMessage, [xbx].$Obj(ClientWnd).hWnd, WM_MDIRESTORE, xax, 0
    xor eax, eax
  .elseif ax == SC_MINIMIZE                             ;Minimize the active window
    mov hChildWnd, $invoke(SendMessage, [xbx].$Obj(ClientWnd).hWnd, WM_MDIGETACTIVE, 0, 0)
    invoke ShowWindow, xax, SW_MINIMIZE
    xor eax, eax
  .elseif ax == SC_MAXIMIZE                             ;Maximize the active window
    invoke SendMessage, [xbx].$Obj(ClientWnd).hWnd, WM_MDIGETACTIVE, 0, 0
    invoke SendMessage, [xbx].$Obj(ClientWnd).hWnd, WM_MDIMAXIMIZE, xax, 0
    xor eax, eax

  .elseif ax == IDM_EDIT_COPY
    OCall xsi.GetActiveChild
    .if xax != NULL
      OCall xax::ChildWnd.ClpBrdCopy                    ;Polymorphic call
    .endif
    xor eax, eax
  .elseif ax == IDM_EDIT_CUT
    OCall xsi.GetActiveChild
    .if xax != NULL
      OCall xax::ChildWnd.ClpBrdCut                     ;Polymorphic call
    .endif
    xor eax, eax
  .elseif ax == IDM_EDIT_PASTE
    OCall xsi.GetActiveChild
    .if xax != NULL
      OCall xax::ChildWnd.ClpBrdPaste                   ;Polymorphic call
    .endif
    xor eax, eax
  .elseif ax == IDM_EDIT_DELETE
    OCall xsi.GetActiveChild
    .if xax != NULL
      OCall xax::ChildWnd.ClpBrdDelete                  ;Polymorphic call
    .endif
    xor eax, eax
  .elseif ax == IDM_EDIT_FIND
    invoke ShowWindow, [xsi].FindDlg.hWnd, SW_SHOW
    invoke SetActiveWindow, [xsi].FindDlg.hWnd          ;Already visible => activate (focus to Find)
    xor eax, eax
  .elseif ax == IDM_EDIT_BOOKMARKS
    invoke BmGotoMenu, addr [xsi].SlnMgr, lParam        ;List of bookmarks => jump
    xor eax, eax
  .elseif ax == IDM_EDIT_GOTOLINE
    invoke AppGotoLine, xsi                             ;Ctrl+G
    xor eax, eax
  .elseif ax == IDM_EDIT_INDENT
    OCall xsi.GetActiveEditor
    .if xax != NULL
      OCall xax::Editor.SelectionIndent
    .endif
    xor eax, eax
  .elseif ax == IDM_EDIT_SELECTALL
    OCall xsi.GetActiveEditor
    .if xax != NULL
      OCall xax::Editor.SelectAll
    .endif
    xor eax, eax
  .elseif ax == IDM_EDIT_OUTDENT
    OCall xsi.GetActiveEditor
    .if xax != NULL
      OCall xax::Editor.SelectionOutdent
    .endif
    xor eax, eax
  .elseif ax == IDM_EDIT_COMMENT
    OCall xsi.GetActiveEditor
    .if xax != NULL
      OCall xax::Editor.SelectionComment
    .endif
    xor eax, eax
  .elseif ax == IDM_EDIT_UNCOMMENT
    OCall xsi.GetActiveEditor
    .if xax != NULL
      OCall xax::Editor.SelectionUncomment
    .endif
    xor eax, eax
  .elseif ax == IDM_EDIT_UNDO
    OCall xsi.GetActiveEditor
    .if xax != NULL
      OCall xax::Editor.Undo
    .endif
    xor eax, eax
  .elseif ax == IDM_EDIT_REDO
    OCall xsi.GetActiveEditor
    .if xax != NULL
      OCall xax::Editor.Redo
    .endif
    xor eax, eax
  .elseif ax == IDM_EDIT_DELHIST
    OCall xsi.GetActiveEditor
    .if xax != NULL
      mov xbx, xax
      OCall [xbx].$Obj(Editor).Actions::ActionCollection.DisposeHistory
      OCall xbx::Editor.ManageEditCmds
    .endif
    xor eax, eax
  .elseif ax == IDM_EDIT_INETSEARCH
    OCall xsi.GetActiveEditor
    .if xax != NULL
      OCall xax::Editor.InternetSearch
    .endif
    xor eax, eax
  .elseif ax == IDM_EDIT_DEEPLWRITE
    OCall xsi.GetActiveEditor
    .if xax != NULL
      OCall xax::Editor.DeepLWrite
    .endif
    xor eax, eax

  ;Solution commands
  .elseif ax == IDM_SLN_NEW
    mov dQOp, QOP_NEWSLN
    OCall xsi.SolutionQuerySave
    mov dQOp, QOP_NONE
    .if eax != FALSE
      invoke WspDetach, xsi                               ;The workspace keeps its solution
      OCall [xsi].SlnMgr::SolutionManager.SolutionCreateNew, NULL
      invoke SlnAddDefaultGroups, addr [xsi].SlnMgr     ;[SolutionGroups] of ADE.ini
    .endif
    xor eax, eax
  .elseif ax == IDM_SLN_OPEN
    OCall xsi.FileDialogOpen, MSG_FD_OPEN_SLN, offset MultiSlnSpec, MultiSlnSpecCount, 3
    .if xax != NULL
      mov xdi, xax
      mov dQOp, QOP_OPENSLN
      OCall xsi.SolutionQuerySave
      mov dQOp, QOP_NONE
      .if eax != FALSE
        invoke WspDetach, xsi                               ;The workspace keeps its solution
        invoke PathFindExtension, xdi
        invoke StrIComp, xax, $OfsCStr(".adeprj")
        .if eax == 0
          ;A project file is opened in a new untitled solution
          OCall [xsi].SlnMgr::SolutionManager.SolutionClose
          OCall [xsi].SlnMgr::SolutionManager.ProjectLoadFrom, xdi, 0
          .if xax != 0
            invoke MruAdd, xsi, MRU_PRJ, xdi
          .endif
        .else
          OCall [xsi].SlnMgr::SolutionManager.SolutionLoadFrom, xdi
          .if eax != FALSE
            invoke MruAdd, xsi, MRU_SLN, xdi
          .endif
        .endif
      .endif
      invoke StrDispose, xdi
    .endif
    xor eax, eax
  .elseif ax == IDM_SLN_SAVE
    OCall [xsi].SlnMgr::SolutionManager.SolutionSave
    .if ecx != FALSE
      OCall xsi.SolutionSaveAs                          ;Untitled solution
    .endif
    xor eax, eax
  .elseif ax == IDM_SLN_SAVEAS
    OCall xsi.SolutionSaveAs
    xor eax, eax
  .elseif ax == IDM_SLN_CLOSE
    mov dQOp, QOP_CLOSESLN
    OCall xsi.SolutionQuerySave
    mov dQOp, QOP_NONE
    .if eax != FALSE
      invoke WspDetach, xsi                               ;The workspace keeps its solution
      OCall [xsi].SlnMgr::SolutionManager.SolutionClose
    .endif
    xor eax, eax
  .elseif ax == IDM_SLN_PROPERTIES
    OCall [xsi].SlnMgr::SolutionManager.SolutionPropsGet  ;Solution => transfer buffers
    .if xax != 0
      mov hProject, xax                                 ;Solution item
      New ItemPropsDlg::ItemPropsDialog
      OCall ItemPropsDlg::ItemPropsDialog.Init, xsi, [xsi].hWnd
      lea xcx, ItemPropsDlg
      mov [xcx].$Obj(ItemPropsDialog).dMode, IPD_SOLUTION
      OCall ItemPropsDlg::ItemPropsDialog.Show
      .if ax == IDOK
        OCall [xsi].SlnMgr::SolutionManager.SolutionPropsSet, hProject
        .if eax != FALSE
          OCall [xsi].SlnMgr::SolutionManager.GetItemData, hProject
          .if xax != NULL && [xax].PROJECTITEM.pFileName != NULL
            invoke MruAdd, xsi, MRU_SLN, [xax].PROJECTITEM.pFileName
          .endif
        .endif
      .endif
      OCall ItemPropsDlg::ItemPropsDialog.Done
    .endif
    xor eax, eax

  ;Project commands
  .elseif ax == IDM_PROJ_NEW
    ;Create a new project in the solution (an untitled solution is created if needed)
    New ItemPropsDlg::ItemPropsDialog
    OCall ItemPropsDlg::ItemPropsDialog.Init, xsi, [xsi].hWnd
    lea xcx, ItemPropsDlg
    mov [xcx].$Obj(ItemPropsDialog).dMode, IPD_PROJECT_NEW  ;Start with empty fields
    OCall ItemPropsDlg::ItemPropsDialog.Show
    .if ax == IDOK
      OCall [xsi].SlnMgr::SolutionManager.ProjectCreateNew
    .endif
    OCall ItemPropsDlg::ItemPropsDialog.Done
    xor eax, eax
  .elseif ax == IDM_PROJ_OPEN
    ;Add an existing project to the solution
    OCall xsi.FileDialogOpen, MSG_FD_ADD_PRJ, \
                              offset MultiProjSpec, MultiProjSpecCount, 2
    .if xax != NULL
      mov xdi, xax
      OCall [xsi].SlnMgr::SolutionManager.ProjectLoadFrom, xdi, 0
      mov hProject, xax
      mov hNewItem, xcx
      .if hProject == 0 && hNewItem != 0
        invoke AppMsgBox, [xsi].hWnd, MSG_PROJ_IN_SLN, NULL, MB_OK or MB_ICONINFORMATION
      .endif
      .if hProject != 0 || hNewItem != 0
        invoke MruAdd, xsi, MRU_PRJ, xdi
      .endif
      invoke StrDispose, xdi
    .endif
    xor eax, eax
  .elseif ax == IDM_PROJ_SAVE
    OCall [xsi].SlnMgr::SolutionManager.ProjectSave, 0  ;Current project only
    OCall [xsi].SlnMgr::SolutionManager.UpdateGui
    xor eax, eax
  .elseif ax == IDM_PROJ_SAVEAS
    OCall [xsi].SlnMgr::SolutionManager.GetCaretProject
    .if xax != 0
      mov hProject, xax
      OCall xsi.FileDialogSave, MSG_FD_SAVE_PRJ_AS, $OfsCStrW("adeprj"), \
                                offset MultiProjSpec, MultiProjSpecCount, 2, NULL, NULL
      .if xax != NULL
        mov xdi, xax
        OCall [xsi].SlnMgr::SolutionManager.ProjectSaveTo, hProject, xdi
        invoke StrDispose, xdi
        OCall [xsi].SlnMgr::SolutionManager.UpdateGui
      .endif
    .endif
    xor eax, eax
  .elseif ax == IDM_PROJ_EXPORTSLN
    ;Save the current project as a stand-alone solution
    OCall [xsi].SlnMgr::SolutionManager.GetCaretProject
    .if xax != 0
      mov hProject, xax
      OCall xsi.FileDialogSave, MSG_FD_EXPORT_PRJ, $OfsCStrW("adesln"), \
                                offset MultiSlnSpec, MultiSlnSpecCount, 2, NULL, NULL
      .if xax != NULL
        mov xdi, xax
        OCall [xsi].SlnMgr::SolutionManager.ProjectExportAsSolution, hProject, xdi
        .if eax == FALSE
          invoke AppMsgBox, [xsi].hWnd, MSG_SLN_WRITE_FAIL, NULL, MB_OK or MB_ICONERROR
        .endif
        invoke StrDispose, xdi
      .endif
    .endif
    xor eax, eax
  .elseif ax == IDM_PROJ_REMOVE
    OCall [xsi].SlnMgr::SolutionManager.ProjectRemove, 0
    xor eax, eax
  .elseif ax == IDM_PROJ_EDIT
    OCall [xsi].SlnMgr::SolutionManager.ProjectPropsGet, 0    ;Current project => transfer buffers
    .if xax != 0
      mov hProject, xax
      New ItemPropsDlg::ItemPropsDialog
      OCall ItemPropsDlg::ItemPropsDialog.Init, xsi, [xsi].hWnd
      lea xcx, ItemPropsDlg
      mov [xcx].$Obj(ItemPropsDialog).dMode, IPD_PROJECT
      OCall ItemPropsDlg::ItemPropsDialog.Show
      .if ax == IDOK
        OCall [xsi].SlnMgr::SolutionManager.ProjectPropsSet, hProject
      .endif
      OCall ItemPropsDlg::ItemPropsDialog.Done
    .endif
    xor eax, eax
  .elseif ax == IDM_PROJ_NEWGROUP || ax == IDM_PROJ_GROUP_NEW
    ;New group after the group of the selected item (first group if the root is selected)
    OCall [xsi].SlnMgr::SolutionManager.GroupNew
    xor eax, eax
  .elseif ax == IDM_PROJ_GROUP_DELETE
    OCall [xsi].SlnMgr::SolutionManager.ItemDelete, 0    ;Confirms, never deletes the root
    xor eax, eax
  .elseif ax == IDM_PROJ_GROUP_EDIT
    lea xbx, [xsi].SlnMgr
    invoke SendMessage, [xbx].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_CARET, 0
    invoke SendMessage, [xbx].$Obj(SolutionManager).TView.hWnd, TVM_EDITLABEL, 0, xax
    xor eax, eax
  .elseif ax == IDM_PROJ_GROUP_ADDEXISTING
    ;Add files selected in a file dialog to the selected group
    m2z hNewItem
    OCall [xsi].SlnMgr::SolutionManager.GetCaretGroup
    .if xax != 0
      mov hGroup, xax
      invoke CoCreateInstance, offset CLSID_FileOpenDialog, NULL, CLSCTX_ALL, \
                               offset IID_IFileOpenDialog, addr pIFODlg
      .if SUCCEEDED(eax)
        ICall pIFODlg::IFileOpenDialog.SetFileTypes, MultiFileSpecCount, addr MultiFileSpec
        ICall pIFODlg::IFileOpenDialog.SetFileTypeIndex, 1
        ICall pIFODlg::IFileOpenDialog.SetOptions, FOS_ALLOWMULTISELECT or FOS_FILEMUSTEXIST or FOS_FORCEFILESYSTEM
        invoke AppFileDlgTexts, pIFODlg, MSG_FD_ADD_FILES, MSG_FD_ADD, 0
        ICall pIFODlg::IFileOpenDialog.Show, [xsi].hWnd
        .if SUCCEEDED(eax)
          m2z pISIArr
          ICall pIFODlg::IFileOpenDialog.GetResults, addr pISIArr
          .if SUCCEEDED(eax) && pISIArr != NULL
            mov dCount, 0
            ICall pISIArr::IShellItemArray.GetCount, addr dCount
            mov dIndex, 0
            .while TRUE
              mov eax, dIndex
              .break .if eax >= dCount
              m2z pIShellItem
              ICall pISIArr::IShellItemArray.GetItemAt, dIndex, addr pIShellItem
              .if SUCCEEDED(eax) && pIShellItem != NULL
                ICall pIShellItem::IShellItem.GetDisplayName, SIGDN_FILESYSPATH, addr pDisplayName
                .if SUCCEEDED(eax)
                  OCall [xsi].SlnMgr::SolutionManager.FileAdd, hGroup, pDisplayName  ;Present => skipped
                  .if xax != 0
                    mov hNewItem, xax
                  .endif
                  invoke CoTaskMemFree, pDisplayName
                .endif
                ICall pIShellItem::IShellItem.Release
              .endif
              inc dIndex
            .endw
            ICall pISIArr::IShellItemArray.Release
          .endif
        .endif
        ICall pIFODlg::IFileOpenDialog.Release
      .endif
      .if hNewItem != 0
        invoke SendMessage, [xsi].SlnMgr.TView.hWnd, TVM_EXPAND, TVE_EXPAND, hGroup
        invoke SendMessage, [xsi].SlnMgr.TView.hWnd, TVM_SELECTITEM, TVGN_CARET, hNewItem
        OCall [xsi].SlnMgr::SolutionManager.Changed
      .endif
    .endif
    xor eax, eax

  .elseif ax == IDM_PROJ_GROUP_ADDACTIVE
    ;Add the file of the active editor to the selected group
    OCall xsi.GetActiveEditor
    .if xax != NULL
      mov xdi, xax                                      ;xdi -> Editor
      .ifBitSet [xdi].$Obj(Editor).dFlags, EDF_NEW_FILE
        invoke AppMsgBox, [xsi].hWnd, MSG_SAVE_BEFORE_ADD, NULL, MB_OK or MB_ICONWARNING
      .else
        OCall [xsi].SlnMgr::SolutionManager.GetCaretGroup
        .if xax != 0
          mov hGroup, xax
          OCall [xsi].SlnMgr::SolutionManager.FileAdd, hGroup, [xdi].$Obj(Editor).pFullFileName
          .if xax != 0
            mov hNewItem, xax
            ;Link the new item to the open editor
            mov Item.hItem, xax
            mov Item.mask_, TVIF_HANDLE or TVIF_PARAM
            mov Item.lParam, 0
            invoke SendMessage, [xsi].SlnMgr.TView.hWnd, TVM_GETITEM, 0, addr Item
            mov xcx, Item.lParam
            .if xcx != NULL
              m2m [xcx].PROJECTITEM.hEditor, [xdi].$Obj(Editor).hWnd, xax
            .endif
            invoke SendMessage, [xsi].SlnMgr.TView.hWnd, TVM_EXPAND, TVE_EXPAND, hGroup
            invoke SendMessage, [xsi].SlnMgr.TView.hWnd, TVM_SELECTITEM, TVGN_CARET, hNewItem
            OCall [xsi].SlnMgr::SolutionManager.Changed
          .else
            invoke AppMsgBox, [xsi].hWnd, MSG_FILE_IN_PROJECT, NULL, MB_OK or MB_ICONINFORMATION
          .endif
        .endif
      .endif
    .endif
    xor eax, eax

  .elseif ax == IDM_PROJ_FILE_PROPERTIES || ax == IDM_PROJ_CMD_PROPERTIES || ax == IDM_PROJ_SCP_PROPERTIES
    New FilePropsDlg::FilePropsDialog
    lea xbx, [xsi].SlnMgr
    invoke SendMessage, [xbx].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_CARET, 0
    OCall FilePropsDlg::FilePropsDialog.Init, xsi, [xsi].hWnd, xax
    OCall FilePropsDlg::FilePropsDialog.Show
    OCall FilePropsDlg::FilePropsDialog.Done
    xor eax, eax
  .elseif ax == IDM_PROJ_FILE_OPEN || ax == IDM_PROJ_SCP_OPEN
    lea xbx, [xsi].SlnMgr
    invoke SendMessage, [xbx].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_CARET, 0
    .if xax != 0                                        ;Is an item selected?
      mov Item.hItem, xax
      mov Item.mask_, TVIF_HANDLE or TVIF_PARAM
      mov Item.lParam, 0
      invoke SendMessage, [xbx].$Obj(SolutionManager).TView.hWnd, TVM_GETITEM, 0, addr Item
      .if Item.lParam != NULL
        OCall [xsi].SlnMgr::SolutionManager.GetItemFullFileName, Item.hItem
        .if xax != NULL
          mov xdi, xax
          OCall xsi.LaunchEditor, xdi, SW_SHOW
          invoke StrDispose, xdi
        .endif
      .endif
    .endif
    xor eax, eax
  .elseif ax == IDM_PROJ_FILE_REMOVE
    OCall [xsi].SlnMgr::SolutionManager.ItemDelete, 0    ;Sets the project dirty
    xor eax, eax


  .elseif ax == IDM_PROJ_CMD_EXECUTE
    lea xbx, [xsi].SlnMgr
    invoke SendMessage, [xbx].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_CARET, 0
    .if xax != 0                                        ;Is an item selected?
      mov Item.hItem, xax
      mov Item.mask_, TVIF_HANDLE or TVIF_PARAM
      mov Item.lParam, 0
      invoke SendMessage, [xbx].$Obj(SolutionManager).TView.hWnd, TVM_GETITEM, 0, addr Item
      .if Item.lParam != NULL
        invoke SlnRunCommand, xsi, Item.hItem           ;In the directory of the command
      .endif
    .endif
    xor eax, eax
  .elseif ax == IDM_SLN_BUILD
    invoke SlnBuild, xsi                                ;F7: first command of the group "Build"
    xor eax, eax
  .elseif ax == IDM_PROJ_CMD_REMOVE || ax == IDM_PROJ_SCP_REMOVE
    OCall [xsi].SlnMgr::SolutionManager.ItemDelete, 0    ;Sets the project dirty
    xor eax, eax
  .elseif ax == IDM_PROJ_SCP_EXECUTE || (ax >= IDM_ITEMKEY_FIRST && ax <= IDM_ITEMKEY_LAST)
    ;Start script execution
    lea xbx, [xsi].SlnMgr
    .if ax == IDM_PROJ_SCP_EXECUTE
      invoke SendMessage, [xbx].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_CARET, 0
      .if xax != 0                                      ;Is an item selected?
        mov Item.hItem, xax
        mov Item.mask_, TVIF_HANDLE or TVIF_PARAM
        mov Item.lParam, 0
        invoke SendMessage, [xbx].$Obj(SolutionManager).TView.hWnd, TVM_GETITEM, 0, addr Item
      .endif
    .else
      ;Key of a Solution Manager item: launched like a double click (ADE_Keys.inc)
      movzx eax, ax
      mov dIndex, eax
      mov Item.lParam, 0
      invoke KeyItemByCmd, dIndex
      .if xax != 0
        mov Item.hItem, xax
        .if ecx == PIT_COMMAND
          invoke SlnRunCommand, xsi, Item.hItem
        .elseif ecx == PIT_FILE
          OCall [xsi].SlnMgr::SolutionManager.GetItemFullFileName, Item.hItem
          .if xax != NULL
            mov xdi, xax
            OCall xsi.LaunchEditor, xdi, SW_SHOW
            invoke StrDispose, xdi
          .endif
        .else
          mov Item.lParam, 1                            ;Run the script below
        .endif
      .endif
      xor eax, eax                                      ;(xax != 0 is tested below)
      .if Item.lParam != 0
        inc eax
      .endif
    .endif
    .if xax != 0
      .if Item.lParam != NULL
        invoke SlnSetRunFrom, xsi, Item.hItem             ;Its project becomes the active one
        New SW::StopWatch
        OCall SW::StopWatch.Init, xsi
        OCall [xsi].SlnMgr::SolutionManager.GetItemFullFileName, Item.hItem
        mov pScript, xax
        .if xax != NULL                                 ;%OBJASM_PATH%\... => expanded full name
          invoke CreateExpFullFileName, xax
          xchg xax, pScript
          invoke StrDispose, xax
        .endif
        xor eax, eax
        .if pScript != NULL
          OCall [xsi].ScriptHost::ScriptEngine.FileLoad, pScript
        .endif
        mov pScriptObj, xax
        invoke StrDispose, pScript
        .if pScriptObj != NULL
          OCall SW::StopWatch.Start
          OCall [xsi].ScriptHost::ScriptEngine.Execute
          mov ebx, eax
          OCall SW::StopWatch.Stop
          .if ebx != EXIT_SUCCESS
            DbgWarning "Failed to run the script"
          .endif
        .else
          invoke AppMsgBox, [xsi].hWnd, MSG_SCRIPT_LOAD_FAIL, NULL, MB_OK or MB_ICONERROR
        .endif
        lea xbx, cBuffer
        %OCall SW::StopWatch.GetTimeStr, xbx
;        DbgWriteF,, "Script execution time: ¦ST µs", xbx
        OCall SW::StopWatch.Done
        invoke SendMessage, [xsi].hWnd, WM_SETREDRAW, TRUE, 0 ;Reactivate the UI if it was forgotten
        ;Redraw all child windows
        invoke RedrawWindow, [xsi].hWnd, NULL, NULL, \
                             RDW_ERASE or RDW_INVALIDATE or RDW_UPDATENOW or RDW_ALLCHILDREN
      .endif
    .endif
    xor eax, eax


  ;Messages for language selection
  .elseif (ax >= IDM_LANGUAGE_ENGLISH) && (ax <= IDM_LANGUAGE_CHINESE)
    ;Calculate IDLANG_XXX
    sub eax, IDM_LANGUAGE_ENGLISH
    mov ecx, LANGUAGE_STEP
    mul ecx
    OCall xsi.ChangeLanguage, eax
    xor eax, eax


  ;Messages for arranging child windows
  .elseif ax == IDM_WINDOW_TILE_HOR
    invoke SendMessage, [xbx].$Obj(ClientWnd).hWnd, WM_MDITILE, MDITILE_HORIZONTAL, 0
    xor eax, eax
  .elseif ax == IDM_WINDOW_TILE_VER
    invoke SendMessage, [xbx].$Obj(ClientWnd).hWnd, WM_MDITILE, MDITILE_VERTICAL, 0
    xor eax, eax
  .elseif ax == IDM_WINDOW_CASCADE
    invoke SendMessage, [xbx].$Obj(ClientWnd).hWnd, WM_MDICASCADE, 0, 0
    xor eax, eax
  .elseif ax == IDM_WINDOW_ARRANGE
    invoke SendMessage, [xbx].$Obj(ClientWnd).hWnd, WM_MDIICONARRANGE, 0, 0
    xor eax, eax

  .elseif ax == IDM_WINDOW_ZOOMIN
    OCall [xsi].SlnMgr::SolutionManager.HasFocus
    .if eax != FALSE                                    ;Solution Manager tree
      invoke MulDiv, [xsi].SlnMgr.dZoomFactor, 11, 10
      OCall [xsi].SlnMgr::SolutionManager.Zoom, eax, TRUE
      xor eax, eax
      ExitMethod
    .endif
    OCall xsi.GetActiveEditor
    .if xax != NULL
      mov xdi, [xax].$Obj(Editor).pResources
      invoke MulDiv, [xdi].$Obj(EditorResources).dZoomFactor, 11, 10
      OCall xdi::EditorResources.Zoom, eax
      .if eax != FALSE
        OCall xbx::ClientWnd.UpdateEditors
      .endif
    .endif
    xor eax, eax
  .elseif ax == IDM_WINDOW_OUTPUT                        ;Show (or reopen) the output pane
    .ifBitClr [xsi].SlnMgr.dFlags, SMF_EMPTY             ;Only with a solution (toolbar, key)
      invoke ScriptOutputShow
    .endif
    xor eax, eax
  .elseif ax == IDM_OUTPUT_CLEAR
    .ifBitClr [xsi].SlnMgr.dFlags, SMF_EMPTY
      invoke ScriptOutputClear
      invoke ScriptOutputFlush                          ;The file is cleared too
    .endif
    xor eax, eax
  .elseif ax == IDM_OUTPUT_SAVE
    .ifBitClr [xsi].SlnMgr.dFlags, SMF_EMPTY
      invoke ScriptOutputSave
    .endif
    xor eax, eax

  ;Messages for view menu
  .elseif ax == IDM_VIEW_OUTPUT                          ;Show or close the output pane
    invoke ScriptOutputIsOpen
    .if eax != FALSE
      invoke ScriptOutputToggle                         ;Closing is always possible
    .else
      .ifBitClr [xsi].SlnMgr.dFlags, SMF_EMPTY
        invoke ScriptOutputToggle
      .endif
    .endif
    xor eax, eax
  .elseif ax == IDM_VIEW_THEME                           ;Caption button
    invoke AppThemeToggle

  .elseif ax == IDM_VIEW_EXPLORER                        ;Explorer in the left panel, again = solution
    mov ebx, EXPV_EXPLORER
    .ifBitSet [xsi].dViewHide, VWH_SLNMGR
      BitClr [xsi].dViewHide, VWH_SLNMGR
      invoke ViewApply, xsi
    .elseif dExpView == EXPV_EXPLORER
      mov ebx, EXPV_SOLUTION
    .endif
    invoke ExpSetView, ebx
    xor eax, eax
  .elseif ax == IDM_VIEW_DOCTABS                         ;Document tabs (prototype)
    xor [xsi].dViewHide, VWH_DOCTABS
    invoke ViewApply, xsi
    invoke DocTabsSync
    xor eax, eax
  .elseif ax == IDM_VIEW_WORDWRAP                        ;Word wrap of all editors (ADE_WordWrap.inc)
    invoke WordWrapToggle, xsi
    xor eax, eax
  .elseif ax == IDM_GIT_PANEL                            ;GitHub in the left panel, again = solution
    mov ebx, EXPV_GITHUB
    .ifBitClr [xsi].dViewHide, VWH_SLNMGR
      .if dExpView == EXPV_GITHUB
        mov ebx, EXPV_SOLUTION
      .endif
    .endif
    BitClr [xsi].dViewHide, VWH_SLNMGR
    invoke ViewApply, xsi
    invoke ExpSetView, ebx
    xor eax, eax
  .elseif ax >= IDM_GIT_CHANGES && ax <= IDM_GIT_BLOCKED ;ADE_GitHub.inc
    movzx ebx, ax
    .if ebx == IDM_GIT_CHANGES || ebx == IDM_GIT_SWITCH
      .ifBitSet [xsi].dViewHide, VWH_SLNMGR
        BitClr [xsi].dViewHide, VWH_SLNMGR
        invoke ViewApply, xsi
      .endif
    .endif
    invoke GitCommand, ebx
    xor eax, eax
  .elseif ax == IDM_VIEW_TB_GITHUB
    xor [xsi].dViewHide, VWH_TB_GITHUB
    invoke ViewApply, xsi
    xor eax, eax
  .elseif ax == IDM_VIEW_TB_DEBUG
    xor [xsi].dViewHide, VWH_TB_DEBUG
    invoke ViewApply, xsi
    xor eax, eax
  .elseif ax >= IDM_VIEW_TB_FILE && ax <= IDM_VIEW_STATUSBAR
    .if ax == IDM_VIEW_TB_FILE
      xor [xsi].dViewHide, VWH_TB_FILE
    .elseif ax == IDM_VIEW_TB_EDIT
      xor [xsi].dViewHide, VWH_TB_EDIT
    .elseif ax == IDM_VIEW_TB_WINDOW
      xor [xsi].dViewHide, VWH_TB_WINDOW
    .elseif ax == IDM_VIEW_TB_OUTPUT
      xor [xsi].dViewHide, VWH_TB_OUTPUT
    .elseif ax == IDM_VIEW_SLNMGR
      xor [xsi].dViewHide, VWH_SLNMGR
    .elseif ax == IDM_VIEW_STATUSBAR
      xor [xsi].dViewHide, VWH_STATUSBAR
    .endif
    invoke ViewApply, xsi
    xor eax, eax
  .elseif ax == IDM_WINDOW_ZOOMRESET                     ;Zoom 100%: tree, editor or output pane
    OCall [xsi].SlnMgr::SolutionManager.HasFocus
    .if eax != FALSE                                    ;Solution Manager tree
      OCall [xsi].SlnMgr::SolutionManager.Zoom, ZOOM_FACTOR_INIT, TRUE
      xor eax, eax
      ExitMethod
    .endif
    OCall xsi.GetActiveEditor                           ;Active editor (also the output pane)
    .if xax != NULL
      mov xdi, [xax].$Obj(Editor).pResources
      OCall xdi::EditorResources.Zoom, ZOOM_FACTOR_INIT
      .if eax != FALSE
        OCall xbx::ClientWnd.UpdateEditors
      .endif
    .endif
    xor eax, eax
  .elseif ax == IDM_WINDOW_ZOOMOUT
    OCall [xsi].SlnMgr::SolutionManager.HasFocus
    .if eax != FALSE                                    ;Solution Manager tree
      invoke MulDiv, [xsi].SlnMgr.dZoomFactor, 10, 11
      OCall [xsi].SlnMgr::SolutionManager.Zoom, eax, TRUE
      xor eax, eax
      ExitMethod
    .endif
    OCall xsi.GetActiveEditor
    .if xax != NULL
      mov xdi, [xax].$Obj(Editor).pResources
      invoke MulDiv, [xdi].$Obj(EditorResources).dZoomFactor, 10, 11
      OCall xdi::EditorResources.Zoom, eax
      .if eax != FALSE
        OCall xbx::ClientWnd.UpdateEditors
      .endif
    .endif
    xor eax, eax

  .elseif ax == IDM_WINDOW_NEXT
    invoke SendMessage, [xbx].$Obj(ClientWnd).hWnd, WM_MDINEXT, 0, 0
    xor eax, eax

  .elseif ax == IDM_WINDOW_PREV
    invoke SendMessage, [xbx].$Obj(ClientWnd).hWnd, WM_MDINEXT, 0, -1
    xor eax, eax

  ;Messages for help menu
  .elseif ax == IDM_HELP_HELP
    invoke AdeManualOpen, [xsi].hWnd                    ;ADE_Helper.inc
    xor eax, eax

  .elseif ax == IDM_DBG_BPPREV || ax == IDM_DBG_BPNEXT
    mov ebx, 1
    .if ax == IDM_DBG_BPPREV
      neg ebx
    .endif
    OCall xsi.GetActiveEditor
    invoke BrkStep, addr [xsi].SlnMgr, xax, ebx         ;ADE_Breakpoints.inc
    xor eax, eax

  .elseif ax >= IDM_DBG_START && ax <= IDM_DBG_WINDOW
    movzx eax, ax
    invoke DbgMenuCommand, xsi, eax                     ;ADE_Debugger.inc
    xor eax, eax

  .elseif ax == IDM_HELP_SYSINFO
    invoke ShellExecute, [xsi].hWnd, $OfsCStr("open"), $OfsCStr("MSInfo32.exe"), \
                         NULL, NULL, SW_SHOWNORMAL
    xor eax, eax

  .elseif ax == IDM_HELP_ABOUT
    New AboutDlg::DialogAbout
    OCall AboutDlg::DialogAbout.Init, xsi, [xsi].hWnd
    OCall AboutDlg::DialogAbout.Show
    OCall AboutDlg::DialogAbout.Done
    xor eax, eax

  ;Serialization messages
  .elseif ax == IDM_WSP_SAVE                       ;Workspace menu: Save workspace
    ;The solution and its projects belong to the workspace: save their changes too
    OCall [xsi].SlnMgr::SolutionManager.IsDirty
    .if eax != FALSE
      OCall [xsi].SlnMgr::SolutionManager.SolutionSave
      .if ecx != FALSE
        OCall xsi.SolutionSaveAs                        ;Untitled solution
      .endif
    .endif
    .if [xsi].pWspFile != NULL
      OCall xsi.WorkspaceSave, [xsi].pWspFile
      .if eax == FALSE
        invoke AppMsgBoxF, [xsi].hWnd, MB_OK or MB_ICONERROR, MSG_WSP_WRITE_FAIL, [xsi].pWspFile, NULL, NULL
      .endif
    .else
      OCall xsi.WorkspaceSaveAs                         ;Never saved => ask for a name
    .endif
    xor eax, eax

  .elseif ax == IDM_WSP_SAVEAS                          ;Workspace menu: Save workspace as...
    OCall xsi.WorkspaceSaveAs
    xor eax, eax

  .elseif ax == IDM_WSP_LOAD                       ;Workspace menu: Load workspace...
    OCall xsi.WorkspaceLoadDialog
    xor eax, eax

  .elseif ax == IDM_WSP_CLOSE                           ;Workspace menu: Close workspace
    mov dQOp, QOP_CLOSEWSP                              ;The questions name the closing
    OCall xsi.WorkspaceClose, TRUE                      ;Saves a changed named workspace
    mov dQOp, QOP_NONE
    .if eax != FALSE
      OCall [xsi].SlnMgr::SolutionManager.SolutionClose
      invoke StrDispose, [xsi].pWspFile
      mov [xsi].pWspFile, NULL
      mov [xsi].dWspHash, 0
    .endif
    xor eax, eax

  ;Pass to active child and to the frame (e.g. MDI child selection from the window menu)
  .else
    invoke SendMessage, [xbx].$Obj(ClientWnd).hWnd, WM_MDIGETACTIVE, 0, 0
    .if xax != 0
      invoke SendMessage, xax, WM_COMMAND, wParam, lParam
    .endif
    mov xbx, [xsi].pClientWnd
    invoke DefFrameProc, [xsi].hWnd, [xbx].$Obj(ClientWnd).hWnd, WM_COMMAND, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnCreate, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local DefSplitter:DEF_NEOSPLITTER, DefButtons:DEF_NEOCONTROL

  ANNOTATION use:wParam lParam

  SetObject xsi

  ;Automatic backups: check every minute (ADE_Backup.inc)
  .if [xsi].dBackupInterval != 0
    invoke SetTimer, [xsi].hWnd, IDT_BACKUP, 60*1000, NULL
  .endif

  ;Frame and caption: NeoWindow
  ACall xsi.OnCreate, wParam, lParam
  invoke AppThemeInit                                   ;Light or dark (ADE_FrameMenu.inc)
  invoke WordWrapInit                                   ;Word wrap on or off (ADE_WordWrap.inc)
  OCall xsi.AddCaptionButton, IDM_VIEW_THEME, NWG_THEME, $OfsCStr("Light / Dark")
  lea xax, NcFrameTheme
  mov [xsi].pFrameTheme, xax                            ;See OnFrameTheme
  m2m dAdeHcFrames, dAdeHighContrast, eax

  ;Set the MsgBox themes and the flashing
  invoke AppMsgBoxThemesSet
  
  ;Initialize project window
  OCall [xsi].SlnMgr::SolutionManager.Init, xsi, [xsi].hWnd
  OCall [xsi].SlnMgr::SolutionManager.ConfigLoad
  invoke AppThemeApply                                  ;Its background

  ;Initialize properties window
;  OCall [xsi].PropWnd::PropertiesWnd.Init, xsi, [xsi].hWnd

  ;Initialize splitter. It has no panes of its own: Layout places it and its neighbours
  invoke MemZero, addr DefSplitter, sizeof(DEF_NEOSPLITTER)
  OCall [xsi].SplitterVert::NeoSplitter.Init, xsi, [xsi].hWnd, addr DefSplitter
  m2m [xsi].SplitterVert.sdPos, [xsi].SlnMgr.dInitialWidth, eax
  mov [xsi].dSlnWidth, eax                              ;Right aligned: Layout places the splitter

  invoke DocTabsCreate, [xsi].hWnd                      ;Document tabs (prototype)

  ;Initialize the buttons of a maximized MDI child
  invoke MemZero, addr DefButtons, sizeof(DEF_NEOCONTROL)
  mov DefButtons.dStyle, WS_CLIPSIBLINGS
  OCall [xsi].MdiButtons::AdeMdiButtons.Init, xsi, [xsi].hWnd, addr DefButtons

  ;Initialize statusbar
  OCall [xsi].SBar::AdeStatusbar.Init, xsi, [xsi].hWnd, offset AppStatusbarScaled  ;dAdeDpi widths

  ;Create rebar and toolbars
  OCall [xsi].RBar::AdeRebar.Init, xsi, [xsi].hWnd

  OCall [xsi].TbGitHub::AdeToolbar.Init, xsi, [xsi].hWnd, offset ToolbarGitHub, addr [xsi].IconImageList
  OCall [xsi].RBar::AdeRebar.InsertBand, [xsi].TbGitHub.hWnd

  OCall [xsi].TbDebug::AdeToolbar.Init, xsi, [xsi].hWnd, offset ToolbarDebug, addr [xsi].IconImageList
  OCall [xsi].RBar::AdeRebar.InsertBand, [xsi].TbDebug.hWnd

  OCall [xsi].TbOutput::AdeToolbar.Init, xsi, [xsi].hWnd, offset ToolbarOutput, addr [xsi].IconImageList
  OCall [xsi].RBar::AdeRebar.InsertBand, [xsi].TbOutput.hWnd

  OCall [xsi].TbWindow::AdeToolbar.Init, xsi, [xsi].hWnd, offset ToolbarWindow, addr [xsi].IconImageList
  OCall [xsi].RBar::AdeRebar.InsertBand, [xsi].TbWindow.hWnd

  OCall [xsi].TbEdit::AdeToolbar.Init, xsi, [xsi].hWnd, offset ToolbarEdit, addr [xsi].IconImageList
  OCall [xsi].RBar::AdeRebar.InsertBand, [xsi].TbEdit.hWnd

  OCall [xsi].TbFile::AdeToolbar.Init, xsi, [xsi].hWnd, offset ToolbarFile, addr [xsi].IconImageList
  OCall [xsi].RBar::AdeRebar.InsertBand, [xsi].TbFile.hWnd

  ;Button and bitmap size of the toolbars for the icon size (dAdeDpi), band sizes accordingly.
  ;  Without TB_SETBITMAPSIZE the toolbars keep the 16 x 15 default and the larger icons overlap.
  invoke AppToolbarsDpi, xsi
  invoke DbgTbUpdate

  OCall xsi.ManageGuiCmds, 0                            ;Disable toolbar buttons

  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnDestroy
; Purpose:    Event procedure for WM_DESTROY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnDestroy, uses xsi, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use:wParam lParam

  SetObject xsi
  invoke KillTimer, [xsi].hWnd, IDT_BACKUP
  .if [xsi].hMenuInit
    invoke DestroyMenu, [xsi].hMenuInit
  .endif
  .if [xsi].hMenuChild
    invoke DestroyMenu, [xsi].hMenuChild
  .endif
  .if [xsi].hMenuContextEditor
    invoke DestroyMenu, [xsi].hMenuContextEditor
  .endif
  .if [xsi].hMenuContextProject
    invoke DestroyMenu, [xsi].hMenuContextProject
  .endif
  invoke TouchDone
  .if [xsi].hAccelerators
    invoke DestroyAcceleratorTable, [xsi].hAccelerators
  .endif
  ACall xsi.OnDestroy, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DpiApply
; Purpose:    Rebuild everything that depends on the DPI for a new DPI of the main window
;             (ADE_Dpi.inc): icons, toolbars, statusbar, splitter, Solution Manager, editor fonts
;             and metrics, MDI child frames and the main frame.
; Arguments:  Arg1: New DPI.
;             Arg2: TRUE if called by WM_DPICHANGED (OnDpiChanged), FALSE at startup.
; Return:     Nothing.
; Note:       With Arg2 = TRUE, NeoMenu.OnDpiChanged updates the menu after this method (NeoMenu
;             subclasses the main window and calls its window procedure first) and the caller
;             sets the new window rectangle. With FALSE, both are done here.

Method Application.DpiApply, uses xbx xdi xsi, dNewDpi:DWORD, dByMessage:DWORD
  SetObject xsi
  mov eax, dNewDpi
  .if eax == 0 || eax == dAdeDpi
    ExitMethod
  .endif
  m2m dAdeDpiPrev, dAdeDpi, ecx
  mov dAdeDpi, eax
  DpiLogState "DpiApply start"

  ;Statusbar: part widths and font (also used by the toolbars). WM_SIZE lets the control take
  ;  its new height.
  invoke AppStatusbarScale
  invoke AppStatusbarFont, xsi
  invoke SendMessage, [xsi].SBar.hWnd, WM_SIZE, 0, 0
  DpiLogState "  statusbar"

  ;Menu and toolbar icons, toolbars and rebar bands
  invoke AppIconsLoad, xsi
  invoke AppToolbarsDpi, xsi
  DpiLogState "  icons, toolbars"

  ;Splitter position, Solution Manager width. Layout places them
  mov [xsi].SplitterVert.sdPos, $32($invoke(MulDiv, [xsi].SplitterVert.sdPos, dAdeDpi, dAdeDpiPrev))
  mov [xsi].dSlnWidth, $32($invoke(MulDiv, [xsi].dSlnWidth, dAdeDpi, dAdeDpiPrev))
  DpiLogState "  splitter"

  ;Solution Manager tree: font and icons (same zoom, new DPI)
  OCall [xsi].SlnMgr::SolutionManager.Zoom, [xsi].SlnMgr.dZoomFactor, FALSE
  DpiLogState "  solution manager"

  ;Editor cursors, fonts and metrics, then the editor layouts
  OCall [xsi].SharedResources::EditorSharedResources.DpiApply
  OCall [xsi].AsmEditorResources::EditorResources.DpiApply
  OCall [xsi].ResEditorResources::EditorResources.DpiApply
  OCall [xsi].TxtEditorResources::EditorResources.DpiApply
  OCall [xsi].OutEditorResources::EditorResources.DpiApply
  DpiLogState "  editor resources"
  invoke AppMdiChildrenDpi, xsi                         ;Frames, position and size
  DpiLogState "  mdi children"
  mov xax, [xsi].pClientWnd
  .if xax != NULL
    OCall xax::ClientWnd.UpdateEditors
  .endif

  ;Main frame: caption with the menu bar
  m2m [xsi].dDpi, dAdeDpi, eax
  invoke PostMessage, [xsi].hWnd, WM_NEO_LAYOUT, 0, 0
  DpiLogState "  RecalcFrame"

  .if dByMessage == FALSE
    ;Menu (NeoMenu.OnDpiChanged does the same after WM_DPICHANGED)
    lea xbx, [xsi].Menu
    OCall [xsi].IconImageList::MaskedImageList.GetSize, addr [xbx].$Obj(NeoMenu).ImageSize
    OCall xbx::NeoMenu.UpdateFonts
    OCall [xbx].$Obj(NeoMenu).MenuItemColl::Collection.DisposeAll
    OCall xbx::NeoMenu.Convert, [xbx].$Obj(NeoMenu).hMenu, TRUE
    OCall [xsi].Menu::NeoMenu.ApplyTheme
    ;Layout of the client area
    OCall xsi.OnSize, SIZE_RESTORED, 0
    DpiLogState "  menu, OnSize"
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnDpiChanged
; Purpose:    Event procedure for WM_DPICHANGED message. The main window moved to a monitor with
;             another scaling (or the scaling was changed).
; Arguments:  Arg1: First message parameter: LOWORD = new X DPI, HIWORD = new Y DPI.
;             Arg2: Second message parameter: -> suggested window RECT for the new DPI.
; Return:     eax = Zero if handled.

Method Application.OnDpiChanged, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Rct:RECT

  SetObject xsi
  if ADE_DPI_LOG
    invoke AdeDpiLogMsg, DWORD ptr wParam, lParam
  endif
  DpiLogState "OnDpiChanged enter"
  ;No nesting: SetWindowPos below can move the window back over the monitor border
  .if dAdeDpiBusy != FALSE
    DpiLogState "  nested: ignored"
    xor eax, eax
    ExitMethod
  .endif
  mov dAdeDpiBusy, TRUE
  mov xax, wParam
  movzx eax, ax
  OCall xsi.DpiApply, eax, TRUE
  ;Suggested rectangle: keeps the window at the same relative position
  mov xcx, lParam
  m2m Rct.left, [xcx].RECT.left, eax
  m2m Rct.top, [xcx].RECT.top, eax
  mov eax, [xcx].RECT.right
  sub eax, [xcx].RECT.left
  mov Rct.right, eax                                    ;Width
  mov eax, [xcx].RECT.bottom
  sub eax, [xcx].RECT.top
  mov Rct.bottom, eax                                   ;Height
  invoke SetWindowPos, [xsi].hWnd, NULL, Rct.left, Rct.top, Rct.right, Rct.bottom, \
                       SWP_NOZORDER or SWP_NOACTIVATE
  DpiLogState "  SetWindowPos"
  ;If the size didn't change, WM_SIZE is not sent, but the layout changed
  invoke IsIconic, [xsi].hWnd
  .if eax == FALSE
    OCall xsi.OnSize, SIZE_RESTORED, 0
  .endif
  mov dAdeDpiBusy, FALSE
  DpiLogState "OnDpiChanged exit"
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnThemeChanged
; Purpose:    Event procedure for WM_THEMECHANGED message (visual style, high contrast on/off).
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.
; Note:       The toolbars and the statusbar take the metrics of the new style (padding, font,
;             height) while they process the message. ADE's sizes (AppToolbarsDpi, statusbar
;             font and height, layout) are set again afterwards with WM_ADE_METRICS, when all
;             controls have finished.

Method Application.OnThemeChanged, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  HcEnter
  HcLog "OnThemeChanged >", dAdeHcBusy
  .if dAdeHcBusy != FALSE
    ;Sent by our own SetNCTheme (SetWindowTheme) during AppHighContrastFrames: no forwarding to
    ;  the descendants and no RecalcFrame in the middle of the frame switch (ADE_Contrast.inc)
    invoke DefWindowProc, [xsi].hWnd, WM_THEMECHANGED, wParam, lParam
    HcLog "OnThemeChanged < (own)"
    HcLeave
    xor eax, eax
    ExitMethod
  .endif
  ACall xsi.OnThemeChanged, wParam, lParam              ;Children, DefWindowProc, RecalcFrame
  HcLog "  forwarded"
  .if [xsi].dMetricsPosted == FALSE
    mov [xsi].dMetricsPosted, TRUE
    invoke PostMessage, [xsi].hWnd, WM_ADE_METRICS, 0, 0
  .endif
  ;High contrast: colors again, frames when the visual style is settled (ADE_Contrast.inc)
  invoke AppHighContrastRequest, xsi
  mov eax, dAdeHighContrast
  .if eax != dAdeHcFrames
    mov dAdeHcArmed, TRUE
    invoke SetTimer, [xsi].hWnd, IDT_HCFRAMES, HC_FRAMES_SETTLE, NULL
    HcLog "  frames timer (settle)"
  .endif
  HcLog "OnThemeChanged <"
  HcLeave
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnMetricsRefresh
; Purpose:    Event procedure for WM_ADE_METRICS message. Statusbar font and parts, toolbar
;             button and band sizes for dAdeDpi, then layout and repaint.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method Application.OnMetricsRefresh, uses xsi, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use:wParam lParam
  SetObject xsi
  HcLog "OnMetricsRefresh >"
  HcLayout "metrics >"
  mov [xsi].dMetricsPosted, FALSE
  invoke AppStatusbarScale
  invoke AppStatusbarFont, xsi
  invoke SendMessage, [xsi].SBar.hWnd, WM_SIZE, 0, 0
  invoke AppToolbarsDpi, xsi
  HcLog "  toolbars"
  invoke SendMessage, [xsi].RBar.hWnd, WM_SIZE, 0, 0   ;Rebar takes the height of its bands
  invoke IsIconic, [xsi].hWnd
  .if eax == FALSE
    OCall xsi.OnSize, SIZE_RESTORED, 0
  .endif
  invoke RedrawWindow, [xsi].hWnd, NULL, 0, \
                       RDW_INVALIDATE or RDW_ERASE or RDW_FRAME or RDW_ALLCHILDREN
  HcLayout "metrics"
  HcLog "OnMetricsRefresh <"
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnEraseBkgnd
; Purpose:    Event procedure for WM_ERASEBKGND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Non zero => we do the job.
; Note:       The main window itself is covered by its children and is not erased. But controls
;             with 32 bit alpha icons (toolbars) draw their background with the help of the parent
;             (DrawThemeParentBackground: WM_ERASEBKGND with a memory DC or with the DC of the
;             child). That DC must be filled, otherwise the toolbar background stays black.

Method Application.OnEraseBkgnd, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  if ADE_DPI_LOG
    invoke AdeHcLogErase, $OfsCStrA("erase"), wParam, [xsi].hWnd
  endif
  invoke WindowFromDC, wParam
  .if xax != [xsi].hWnd                                 ;DC of a child control or a memory DC
    ;DrawThemeParentBackground: the DC uses client coordinates of the main window
    invoke AppRebarBkgnd, xsi, wParam, [xsi].hWnd
  .else
    ACall xsi.OnEraseBkgnd, wParam, lParam              ;NeoWindow paints its background in WM_PAINT
  .endif
  mov eax, -1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnLuaFinished
; Purpose:    Event procedure for SEM_SCRIPT_FINISHED message.
; Arguments:  Arg1: First message parameter (EXIT_FAILURE/EXIT_SUCCESS).
;             Arg2: Second message parameter (pScript).
; Return:     Nothing.

Method Application.OnLuaFinished, uses xsi, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use:wParam lParam

;  DbgText "Application.OnLuaFinished"
  ;Housekeeping
  ;lParam -> script buffer of the finished run. ScriptEngine.Execute passed its ownership.
  .if lParam != NULL
    MemFree lParam                                      ;Dispose Script
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnInitMenuPopup
; Purpose:    Event procedure for WM_INITMENUPOPUP message. The Recent submenus are rebuilt.
;             NeoMenu (subclass) has already processed the message when it arrives here.
; Arguments:  Arg1: First message parameter (popup menu HANDLE).
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnInitMenuPopup, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if WORD ptr lParam[2] == FALSE                       ;Not the system menu
    invoke MruInitMenuPopup, xsi, wParam
    invoke BmInitMenuPopup, xsi, wParam                 ;Editor context menu > Bookmarks
    invoke AtpInitMenuPopup, xsi, wParam                ;Editor context menu > Add to project
    invoke GsInitMenuPopup, xsi, wParam                 ;Workspace and context menu > Global scripts
    invoke KeyUpdatePopup, wParam                       ;Shortcut texts of changed keys
    invoke GetMenuState, wParam, IDM_WSP_SAVE, MF_BYCOMMAND
    .if eax != -1                                       ;Workspace menu
      OCall xsi.WorkspaceUpdateMenu, wParam
    .endif
    invoke ViewUpdateMenu, xsi, wParam                  ;View menu check marks
  .endif
  OCall xsi.DefProc, WM_INITMENUPOPUP, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnNotify
; Purpose:    Event procedure for WM_NOTIFY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     The return value is ignored except for notification messages that specify otherwise.

Method Application.OnNotify, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local BtnRect:RECT, hDropDownMenu:HMENU, TPM:TPMPARAMS, MenuInfo:MENUITEMINFO

  ANNOTATION use:wParam lParam

;  DbgText "Application.OnNotify"
  SetObject xsi
  mov xbx, lParam
  mov xax, [xbx].NMHDR.hwndFrom
  .if xax == hDocTabs && xax != 0
    invoke DocTabsNotify, xbx                           ;ADE_DocTabs.inc
    ExitMethod
  .endif
  .if xax == [xsi].RBar.hWnd && xax != 0
    OCall [xsi].RBar::AdeRebar.HandleNotify, xbx
    .if eax != FALSE
      xor eax, eax
      ExitMethod
    .endif
  .endif
  .if xax == [xsi].SplitterVert.hWnd && xax != 0
    .if [xbx].NMHDR.code == NSPN_MOVED                  ;Moved, hidden or shown again
      .if [xsi].SlnMgr.dAlignRight != FALSE && [xsi].SplitterVert.dCollapsed == 0
        OCall [xsi].SplitterVert::NeoSplitter.GetLength
        sub eax, [xsi].SplitterVert.sdPos
        mov [xsi].dSlnWidth, eax
      .endif
      mov [xsi].dSplitterMove, TRUE
      OCall xsi.Layout
      mov [xsi].dSplitterMove, FALSE
    .endif
    xor eax, eax
    ExitMethod
  .endif
  .if [xbx].NMHDR.code == TBN_DROPDOWN && [xbx].NMTOOLBAR.iItem == IDM_FILE_NEW
    ;Get the coordinates of the button.
    invoke SendMessage, [xbx].NMHDR.hwndFrom, TB_GETRECT, [xbx].NMTOOLBAR.iItem, addr BtnRect

    ;Convert to screen coordinates.
    invoke MapWindowPoints, [xbx].NMHDR.hwndFrom, HWND_DESKTOP, addr BtnRect, 2

    ;Get the File > New submenu by its ID (independent of the menu order)
    mov MenuInfo.cbSize, sizeof MenuInfo
    mov MenuInfo.fMask, MIIM_SUBMENU
    m2z MenuInfo.hSubMenu
    invoke GetMenuItemInfo, [xsi].hMenuInit, IDM_FILE_NEW, FALSE, addr MenuInfo
    m2m hDropDownMenu, MenuInfo.hSubMenu, xax

    ;Set up the pop-up menu.
    ;In case the toolbar is too close to the bottom of the screen,
    ;set rcExclude equal to the button rectangle and the menu will appear above
    ;the button, and not below it.
    mov TPM.cbSize, sizeof(TPM)
    s2s TPM.rcExclude, BtnRect, xmm0, xmm1, xax, xcx

    ;Show the menu and wait for input.
    ;If the user selects an item, its WM_COMMAND is sent.
    invoke TrackPopupMenuEx, hDropDownMenu, TPM_LEFTALIGN or TPM_LEFTBUTTON or TPM_VERTICAL, \
                             BtnRect.left, BtnRect.bottom, [xsi].hWnd, addr TPM
    mov eax, TBDDRET_DEFAULT                            ;The drop-down was handled.

  .elseif [xbx].NMHDR.code == NM_CLICK || [xbx].NMHDR.code == NM_RCLICK
    ;Statusbar taps, toolbar tips and toolbars menu (ADE_Touch.inc)
    invoke TouchBarClick, xsi, xbx
    .if eax == FALSE
      invoke DefWindowProc, [xsi].hWnd, WM_NOTIFY, wParam, lParam
    .endif

  .elseif [xbx].NMHDR.code == TBN_INITCUSTOMIZE          ;NeoToolDialog. It is behind TBN_LAST
    invoke AppTrDialog, [xbx].NMTBCUSTOMIZEDLG.hDlg     ;ADE language
    mov eax, TBNRF_HIDEHELP

  .elseif [xbx].NMHDR.code <= TBN_FIRST && [xbx].NMHDR.code >= TBN_LAST
    ;Toolbar notifications, among them those of the customization dialog that a double-click on
    ;  a toolbar (CCS_ADJUSTABLE) opens. Without TRUE for TBN_QUERYINSERT/TBN_QUERYDELETE and the
    ;  buttons from TBN_GETBUTTONINFO, the dialog is not shown at all.
    .if [xbx].NMHDR.code == TBN_TOOLBARCHANGE           ;A toolbar was customized
      OCall [xsi].RBar::AdeRebar.UpdateBand, [xbx].NMHDR.hwndFrom
    .endif
    mov xax, [xbx].NMHDR.hwndFrom
    .if xax == [xsi].TbFile.hWnd
      OCall [xsi].TbFile::AdeToolbar.HandleNotify, xbx
    .elseif xax == [xsi].TbEdit.hWnd
      OCall [xsi].TbEdit::AdeToolbar.HandleNotify, xbx
    .elseif xax == [xsi].TbWindow.hWnd
      OCall [xsi].TbWindow::AdeToolbar.HandleNotify, xbx
    .elseif xax == [xsi].TbOutput.hWnd
      OCall [xsi].TbOutput::AdeToolbar.HandleNotify, xbx
    .elseif xax == [xsi].TbDebug.hWnd
      OCall [xsi].TbDebug::AdeToolbar.HandleNotify, xbx
    .elseif xax == [xsi].TbGitHub.hWnd
      OCall [xsi].TbGitHub::AdeToolbar.HandleNotify, xbx
    .else
      invoke DefWindowProc, [xsi].hWnd, WM_NOTIFY, wParam, lParam
    .endif

  .else
    invoke DefWindowProc, [xsi].hWnd, WM_NOTIFY, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Layout
; Purpose:    Arrange the child windows below the caption. Called by NeoWindow, e.g. for WM_SIZE.
; Arguments:  None.
; Return:     Nothing.

Method Application.Layout, uses xsi
  local dHeight:DWORD, dWidth:DWORD, dTop:DWORD, dLeft:DWORD, dRight:DWORD, dThick:DWORD
  local CtRect:RECT, SbRect:RECT, RbRect:RECT, dLength:DWORD, dSpPos:DWORD, dSlnX:DWORD, dSlnW:DWORD
  local hFrozen:HWND, dButtons:DWORD, dBarWidth:DWORD, dPlaced:DWORD

  SetObject xsi
  .if [xsi].RBar.hWnd != 0                              ;Can come before the controls exist
    OCall xsi.GetWorkRect, addr CtRect
    m2m dHeight, CtRect.bottom, eax
    m2m dWidth, CtRect.right, ecx

    m2z dPlaced
    ;Place rebar (hidden if all toolbars are hidden, see ViewApply)
    m2m dTop, CtRect.top, eax
    mov eax, [xsi].dViewHide
    and eax, VWH_TB_FILE or VWH_TB_EDIT or VWH_TB_WINDOW or VWH_TB_OUTPUT or VWH_TB_DEBUG or VWH_TB_GITHUB
    .if eax != VWH_TB_FILE or VWH_TB_EDIT or VWH_TB_WINDOW or VWH_TB_OUTPUT or VWH_TB_DEBUG or VWH_TB_GITHUB
      invoke GetWindowRect, [xsi].RBar.hWnd, addr RbRect
      mov eax, RbRect.bottom
      sub eax, RbRect.top
      mov RbRect.right, eax                             ;Height
      m2m dBarWidth, dWidth, eax
      .ifBitSet [xsi].dViewHide, VWH_DOCTABS            ;Buttons of a maximized MDI child
        mov dButtons, $32($invoke(MdiButtonsWidth, dWidth))
        sub dBarWidth, eax
        .if eax != 0
          invoke MdiButtonsPlace, dBarWidth, dTop, dButtons, RbRect.right, NTC_FACE
          mov dPlaced, TRUE
        .endif
      .endif
      invoke MoveWindow, [xsi].RBar.hWnd, 0, dTop, dBarWidth, RbRect.right, FALSE
      invoke GetWindowRect, [xsi].RBar.hWnd, addr RbRect  ;The new width can change its rows
      mov eax, RbRect.bottom
      sub eax, RbRect.top
      add dTop, eax
    .endif

    ;Place statusbar
    .ifBitClr [xsi].dViewHide, VWH_STATUSBAR
      invoke GetWindowRect, [xsi].SBar.hWnd, addr SbRect
      mov eax, SbRect.bottom
      sub eax, SbRect.top
      sub dHeight, eax
      invoke MoveWindow, [xsi].SBar.hWnd, 0, dHeight, dWidth, eax, FALSE
    .endif
    mov ecx, dTop
    sub dHeight, ecx

    ;The splitter is dragged: no drawing in both neighbours until all is in place. Otherwise their
    ;  old picture is moved first, and the scrollbars are shown at a wrong position for a moment
    m2z hFrozen
    .if [xsi].dSplitterMove != FALSE
      invoke SendMessage, [xsi].SlnMgr.hWnd, WM_SETREDRAW, FALSE, 0
      mov xcx, [xsi].pClientWnd
      .if xcx != NULL && [xcx].$Obj(ClientWnd).dFreezeCount == 0
        m2m hFrozen, [xcx].$Obj(ClientWnd).hWnd, xax
        invoke SendMessage, hFrozen, WM_SETREDRAW, FALSE, 0
      .endif
    .endif

    ;Place vertical splitter and Solution Manager
    mov dLeft, 0
    m2m dRight, CtRect.right, eax                       ;Client window: dLeft..dRight
    .ifBitClr [xsi].dViewHide, VWH_SLNMGR
      mov [xsi].SplitterVert.sdMargin, $32($invoke(AdeScale, NEO_FOCUS_SPACE))
      mov dThick, $32($OCall([xsi].SplitterVert::AdeSplitter.GetThickness)) ;Wider in touch mode
      mov eax, dWidth
      sub eax, dThick
      .if SDWORD ptr eax < 0
        xor eax, eax
      .endif
      mov dLength, eax                                  ;Space for both neighbours

      ;Right: the width of the Solution Manager is kept when the window is resized
      .if [xsi].SlnMgr.dAlignRight != FALSE
        sub eax, [xsi].dSlnWidth
        .if SDWORD ptr eax < 0
          xor eax, eax
        .endif
        mov [xsi].SplitterVert.sdPos, eax
      .endif

      ;Position of the bar. A double click on it hides the smaller neighbour
      mov eax, [xsi].SplitterVert.sdPos
      .if [xsi].SplitterVert.dCollapsed == 1
        xor eax, eax
      .elseif [xsi].SplitterVert.dCollapsed == 2 || SDWORD ptr eax > dLength
        mov eax, dLength
      .endif
      mov dSpPos, eax
      add eax, dThick
      mov dSlnX, eax

      ;The tree keeps a margin for its focus mark, which looks like a part of the bar. Paint the bar
      ;  in the middle of the visible gap
      m2z [xsi].SplitterVert.sdMarginLeft
      m2z [xsi].SplitterVert.sdMarginRight
      mov eax, [xsi].SplitterVert.sdMargin
      mov ecx, dSpPos
      .if [xsi].SlnMgr.dAlignRight == FALSE
        .if ecx != 0                                    ;Otherwise the Solution Manager is hidden
          mov [xsi].SplitterVert.sdMarginLeft, eax
        .endif
      .elseif ecx != dLength
        mov [xsi].SplitterVert.sdMarginRight, eax
      .endif

      ;The bar moves inside of this area
      m2z [xsi].SplitterVert.Area.left
      m2m [xsi].SplitterVert.Area.top, dTop, eax
      m2m [xsi].SplitterVert.Area.right, dWidth, eax
      mov eax, dTop
      add eax, dHeight
      mov [xsi].SplitterVert.Area.bottom, eax
      mov [xsi].SplitterVert.dAreaSet, TRUE
      invoke MoveWindow, [xsi].SplitterVert.hWnd, dSpPos, dTop, dThick, dHeight, [xsi].dSplitterMove

      .if [xsi].SlnMgr.dAlignRight == FALSE
        invoke MoveWindow, [xsi].SlnMgr.hWnd, 0, dTop, dSpPos, dHeight, [xsi].dSplitterMove
        m2m dLeft, dSlnX, eax
      .else
        mov eax, dLength
        sub eax, dSpPos
        mov dSlnW, eax
        invoke MoveWindow, [xsi].SlnMgr.hWnd, dSlnX, dTop, dSlnW, dHeight, [xsi].dSplitterMove
        m2m dRight, dSpPos, eax
      .endif
    .endif

    ;Place client window
    mov xcx, [xsi].pClientWnd
    .if xcx != NULL
      mov eax, dRight
      sub eax, dLeft
      mov dWidth, eax
      ;Document tabs above it, the buttons of a maximized MDI child at their right end
      m2z dButtons
      .if dPlaced == FALSE
        mov dButtons, $32($invoke(MdiButtonsWidth, dWidth))
      .endif
      mov eax, dWidth
      sub eax, dButtons
      mov dBarWidth, eax
      invoke DocTabsPlace, dLeft, dTop, dBarWidth
      .if dPlaced == FALSE
        .if eax == 0 && dButtons != 0                   ;No tabs, no toolbars: a row of their own
          m2m dButtons, dWidth, ecx
          mov dBarWidth, 0
          invoke AdeScale, DTB_HEIGHT
        .endif
        mov dPlaced, eax                                ;Height
        mov ecx, dLeft
        add ecx, dBarWidth
        mov dBarWidth, ecx
        invoke MdiButtonsPlace, dBarWidth, dTop, dButtons, dPlaced, NTC_WINDOW
        mov eax, dPlaced
      .endif
      add dTop, eax
      sub dHeight, eax
      mov xcx, [xsi].pClientWnd
      invoke MoveWindow, [xcx].$Obj(ClientWnd).hWnd, dLeft, dTop, dWidth, dHeight, \
                         [xsi].dSplitterMove
    .endif

    .if [xsi].dSplitterMove == FALSE
      ;Redraw all child windows. NeoWindow.OnSize updates them at once
      invoke RedrawWindow, [xsi].hWnd, NULL, NULL, RDW_ERASE or RDW_INVALIDATE or RDW_ALLCHILDREN
    .else
      ;The splitter is dragged: paint only what has changed, and at once. Otherwise the neighbours
      ;  follow when the message queue is empty (flicker). The children cover the whole area
      invoke SendMessage, [xsi].SlnMgr.hWnd, WM_SETREDRAW, TRUE, 0
      invoke RedrawWindow, [xsi].SlnMgr.hWnd, NULL, NULL, RDW_INVALIDATE or RDW_ALLCHILDREN
      .if hFrozen != 0
        invoke SendMessage, hFrozen, WM_SETREDRAW, TRUE, 0
        invoke RedrawWindow, hFrozen, NULL, NULL, RDW_INVALIDATE or RDW_ALLCHILDREN
      .endif
      invoke ValidateRect, [xsi].hWnd, addr [xsi].SplitterVert.Area
      invoke RedrawWindow, [xsi].hWnd, NULL, NULL, RDW_UPDATENOW or RDW_ALLCHILDREN
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  AppUpdateCaption
; Purpose:    Show the display name of the loaded solution in the caption of the main window:
;             "Assembler Development Environment - <Solution>". Without a solution only the
;             application title is shown. The caption is only set if it changes (no flicker).
;             A maximized MDI child adds " - [File]" itself (DefFrameProc).
; Arguments:  Arg1: -> Application.
; Return:     Nothing.

AppUpdateCaption proc uses xbx xsi pApp:POINTER
  local cCaption[512]:CHR, cCurrent[512]:CHR, pEnd:PSTRING, dRoom:DWORD

  mov xsi, pApp
  .if [xsi].$Obj(Application).hWnd == 0
    ret
  .endif
  invoke StrCopy, addr cCaption, offset szAppTitle
  lea xbx, [xsi].$Obj(Application).SlnMgr
  .ifBitClr [xbx].$Obj(SolutionManager).dFlags, SMF_EMPTY
    invoke SendMessage, [xbx].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
    .if xax != 0
      OCall xbx::SolutionManager.GetItemData, xax
      .if xax != NULL
        mov xbx, [xax].PROJECTITEM.pDispName
        .if xbx != NULL && CHR ptr [xbx] != 0
          invoke StrCat, addr cCaption, $OfsCStr(" - ")
          invoke StrLength, addr cCaption
          mov ecx, lengthof cCaption - 1
          sub ecx, eax
          mov dRoom, ecx                                ;Chars left for the name
          lea xcx, cCaption
          lea xcx, [xcx + sizeof(CHR)*xax]
          mov pEnd, xcx
          invoke StrCCopy, pEnd, xbx, dRoom
        .endif
      .endif
    .endif
  .endif
  ;Only if it changed. A maximized MDI child adds " - [File]" to the caption: it is cut off
  ;  before the comparison.
  invoke GetWindowText, [xsi].$Obj(Application).hWnd, addr cCurrent, lengthof cCurrent
  invoke StrLength, addr cCaption
  .if eax < lengthof cCurrent
    lea xcx, cCurrent
    .if CHR ptr [xcx + sizeof(CHR)*xax] == " "
      mov CHR ptr [xcx + sizeof(CHR)*xax], 0
    .endif
  .endif
  invoke StrComp, addr cCurrent, addr cCaption
  .if eax != 0
    invoke SetWindowText, [xsi].$Obj(Application).hWnd, addr cCaption
  .endif
  ret
AppUpdateCaption endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppFrameThemeRequest
; Purpose:    Request an update of the frame theme (WM_ADE_FRAMETHEME). It is posted, so the MDI
;             activation or the maximize/restore is complete when it is handled. Several requests
;             are handled once.
; Arguments:  None.
; Return:     Nothing.

AppFrameThemeRequest proc
  .if $ObjTmpl(Application).dFrameThemePosted == FALSE && $ObjTmpl(Application).hWnd != 0
    mov $ObjTmpl(Application).dFrameThemePosted, TRUE
    invoke PostMessage, $ObjTmpl(Application).hWnd, WM_ADE_FRAMETHEME, 0, 0
  .endif
  ret
AppFrameThemeRequest endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AppOutputTbRequest
; Purpose:    Request an update of the Clear and Save buttons of the Output toolbar
;             (WM_ADE_OUTPUTTB). It is posted, so a closing output pane is already destroyed when
;             it is handled. Several requests (e.g. the output of a script) are handled once.
; Arguments:  None.
; Return:     Nothing.

AppOutputTbRequest proc
  .if $ObjTmpl(Application).dOutputTbPosted == FALSE && $ObjTmpl(Application).hWnd != 0
    mov $ObjTmpl(Application).dOutputTbPosted, TRUE
    invoke PostMessage, $ObjTmpl(Application).hWnd, WM_ADE_OUTPUTTB, 0, 0
  .endif
  ret
AppOutputTbRequest endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnOutputTb
; Purpose:    Event procedure for WM_ADE_OUTPUTTB (AppOutputTbRequest).
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method Application.OnOutputTb, uses xsi, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use:wParam lParam

  SetObject xsi
  mov [xsi].dOutputTbPosted, FALSE
  invoke ScriptOutputTbUpdate
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnSettingChange
; Purpose:    Event procedure for WM_SETTINGCHANGE message. High contrast switched on or off
;             (SPI_SETHIGHCONTRAST): frames and colors follow it (ADE_Contrast.inc), later
;             (WM_ADE_HIGHCONTRAST), so that the broadcast of Windows is not held up.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.
; Note:       Only SPI changes (wParam != 0) are forwarded to the child windows. Switching high
;             contrast broadcasts about 40 WM_SETTINGCHANGE with wParam = 0 (policy, immersive
;             colors, ...); forwarding each of them to all descendants took 60..200 ms
;             (ADE_Dpi.log 19.12.2026), seconds in all.

Method Application.OnSettingChange, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  HcEnter
  HcLog "OnSettingChange >", wParam
  .if wParam != 0
    ACall xsi.OnSettingChange, wParam, lParam           ;Forward to the child windows
  .endif
  HcLog "  forwarded", wParam
  .if wParam == SPI_SETHIGHCONTRAST
    invoke AppHighContrastRequest, xsi
    ;Toolbar and statusbar sizes again, after all controls have the new style (also if no
    ;  WM_THEMECHANGED follows)
    .if [xsi].dMetricsPosted == FALSE
      mov [xsi].dMetricsPosted, TRUE
      invoke PostMessage, [xsi].hWnd, WM_ADE_METRICS, 0, 0
    .endif
  .endif
  HcLog "OnSettingChange <", wParam
  HcLeave
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnSysColorChange
; Purpose:    Event procedure for WM_SYSCOLORCHANGE message. In high contrast (or when it was
;             switched) the system colors used by ADE changed (ADE_Contrast.inc).
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method Application.OnSysColorChange, uses xsi, wParam:WPARAM, lParam:LPARAM
  local dPrevHc:DWORD

  SetObject xsi
  HcEnter
  HcLog "OnSysColorChange >"
  ACall xsi.OnSysColorChange, wParam, lParam            ;Forward to the child windows
  HcLog "  forwarded"
  invoke AppHighContrastRequest, xsi                    ;Colors later (WM_ADE_HIGHCONTRAST)
  HcLog "OnSysColorChange <"
  HcLeave
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnHighContrast
; Purpose:    Event procedure for WM_ADE_HIGHCONTRAST (AppHighContrastRequest): adapt ADE to the
;             high contrast state when it changed or while it is on (other system colors).
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method Application.OnHighContrast, uses xsi, wParam:WPARAM, lParam:LPARAM
  local dPrevHc:DWORD

  ANNOTATION use:wParam lParam
  SetObject xsi
  mov [xsi].dHcPosted, FALSE
  HcEnter
  HcLog "OnHighContrast >"
  m2m dPrevHc, dAdeHighContrast, eax
  invoke AdeHighContrastQuery
  .if eax != FALSE || dPrevHc != FALSE                  ;On, or just switched off
    invoke AppHighContrastApply, xsi
  .endif
  HcLog "OnHighContrast <"
  HcLeave
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnFrameTheme
; Purpose:    Event procedure for WM_ADE_FRAMETHEME. A maximized MDI child has no caption of its
;             own: if it has a special frame (error or warning of the output pane), the frame
;             window takes the matching theme. Otherwise the frame gets its normal theme back.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method Application.OnFrameTheme, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local dMaximized:DWORD

  ANNOTATION use:wParam lParam

  SetObject xsi
  mov [xsi].dFrameThemePosted, FALSE
  lea xbx, NcFrameTheme
  mov dMaximized, FALSE
  mov xax, [xsi].pClientWnd
  .if xax != NULL
    mov xcx, xax
    invoke SendMessage, [xcx].$Obj(ClientWnd).hWnd, WM_MDIGETACTIVE, 0, addr dMaximized
    .if xax != 0 && dMaximized != FALSE
      invoke SendMessage, xax, WM_GETOBJECTINSTANCE, 0, 0
      .if xax != NULL
        mov xax, [xax].$Obj(ChildWnd).pNcTheme
        lea xcx, NCErrorTheme
        lea xdx, NCWarningTheme
        .if xax == xcx
          lea xbx, NcFrameErrorTheme
        .elseif xax == xdx
          lea xbx, NcFrameWarningTheme
        .endif
      .endif
    .endif
  .endif
  mov xax, [xsi].pClientWnd
  .if xax != NULL
    invoke SendMessage, [xax].$Obj(ClientWnd).hWnd, WM_MDIGETACTIVE, 0, 0
  .endif
  .if xax == 0
    mov dMaximized, FALSE
  .elseif dMaximized != FALSE
    mov dMaximized, TRUE
  .endif
  mov eax, dMaximized
  .if eax != [xsi].dMdiButtons                          ;Show or hide the buttons of the MDI child
    mov [xsi].dMdiButtons, eax
    OCall xsi.Layout
  .endif
  .if xbx != [xsi].pFrameTheme
    mov [xsi].pFrameTheme, xbx
    lea xcx, NcFrameErrorTheme
    lea xdx, NcFrameWarningTheme
    mov eax, NMK_NONE
    .if xbx == xcx
      mov eax, NMK_ERROR
    .elseif xbx == xdx
      mov eax, NMK_WARNING
    .endif
    OCall xsi.SetCaptionAlert, eax, NCA_STRIPES
  .endif
  ;Windows changes the caption without WM_SETTEXT if an MDI child is maximized, restored or minimized
  OCall xsi.InvalidateCaption
  .if [xsi].pClientWnd != NULL
    invoke CwPlaceIcons, [xsi].pClientWnd
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  ViewApply
; Purpose:    View menu: show or hide the toolbars (rebar bands), the Solution Manager with its
;             splitter and the status bar according to Application.dViewHide, then lay out the
;             main window again.
; Arguments:  Arg1: -> Application.
; Return:     Nothing.

ViewApply proc uses xbx xdi xsi pApp:POINTER
  local dAny:DWORD

  ViewBand macro Tb:req, Flag:req
    OCall [xsi].RBar::AdeRebar.GetBandIndex, [xsi].&Tb&.hWnd
    .if eax != -1
      mov ebx, eax
      xor edi, edi
      .ifBitClr [xsi].dViewHide, Flag
        inc edi                                         ;TRUE = show
        mov dAny, TRUE
      .endif
      invoke SendMessage, [xsi].RBar.hWnd, RB_SHOWBAND, ebx, edi
    .endif
  endm

  SetObject xsi, Application, pApp
  and [xsi].dViewHide, VWH_MASK
  mov dAny, FALSE
  ViewBand TbFile,   VWH_TB_FILE
  ViewBand TbEdit,   VWH_TB_EDIT
  ViewBand TbWindow, VWH_TB_WINDOW
  ViewBand TbOutput, VWH_TB_OUTPUT
  ViewBand TbDebug,  VWH_TB_DEBUG
  ViewBand TbGitHub, VWH_TB_GITHUB
  .if dAny != FALSE
    mov edi, SW_SHOWNA
  .else
    mov edi, SW_HIDE
  .endif
  invoke ShowWindow, [xsi].RBar.hWnd, edi

  .ifBitClr [xsi].dViewHide, VWH_STATUSBAR
    mov edi, SW_SHOWNA
  .else
    mov edi, SW_HIDE
  .endif
  invoke ShowWindow, [xsi].SBar.hWnd, edi

  .ifBitClr [xsi].dViewHide, VWH_SLNMGR
    mov edi, SW_SHOWNA
  .else
    ;The focus must not stay in a hidden window
    invoke GetFocus
    .if xax != 0
      mov xbx, xax
      invoke IsChild, [xsi].SlnMgr.hWnd, xbx
      .if eax != FALSE || xbx == [xsi].SlnMgr.hWnd
        mov xax, [xsi].pClientWnd
        invoke SendMessage, [xax].$Obj(ClientWnd).hWnd, WM_MDIGETACTIVE, 0, 0
        .if xax != 0
          invoke SetFocus, xax
        .else
          invoke SetFocus, [xsi].hWnd
        .endif
      .endif
    .endif
    mov edi, SW_HIDE
  .endif
  invoke ShowWindow, [xsi].SlnMgr.hWnd, edi
  invoke ShowWindow, [xsi].SplitterVert.hWnd, edi

  invoke SendMessage, [xsi].hWnd, WM_SIZE, SIZE_RESTORED, 0  ;OnSize uses the client rectangle
  ReleaseObject
  ret
ViewApply endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ViewUpdateMenu
; Purpose:    Set the check marks of the View menu (WM_INITMENUPOPUP). Other popups do not contain
;             these items: CheckMenuItem fails without effect.
; Arguments:  Arg1: -> Application.
;             Arg2: Popup menu HANDLE.
; Return:     Nothing.

ViewUpdateMenu proc uses xbx xdi xsi pApp:POINTER, hPopup:HMENU

  ViewCheck macro ItemID:req, Flag:req
    mov edi, MF_BYCOMMAND or MF_CHECKED
    .ifBitSet [xsi].dViewHide, Flag
      mov edi, MF_BYCOMMAND or MF_UNCHECKED
    .endif
    invoke CheckMenuItem, xbx, ItemID, edi
  endm

  SetObject xsi, Application, pApp
  mov xbx, hPopup
  ViewCheck IDM_VIEW_TB_FILE,   VWH_TB_FILE
  ViewCheck IDM_VIEW_TB_EDIT,   VWH_TB_EDIT
  ViewCheck IDM_VIEW_TB_WINDOW, VWH_TB_WINDOW
  ViewCheck IDM_VIEW_TB_OUTPUT, VWH_TB_OUTPUT
  ViewCheck IDM_VIEW_TB_DEBUG,  VWH_TB_DEBUG
  ViewCheck IDM_VIEW_TB_GITHUB, VWH_TB_GITHUB
  ViewCheck IDM_VIEW_SLNMGR,    VWH_SLNMGR
  ViewCheck IDM_VIEW_STATUSBAR, VWH_STATUSBAR
  ViewCheck IDM_VIEW_DOCTABS,   VWH_DOCTABS
  mov edi, MF_BYCOMMAND or MF_UNCHECKED
  .if dAdeWordWrap != FALSE
    mov edi, MF_BYCOMMAND or MF_CHECKED
  .endif
  invoke CheckMenuItem, xbx, IDM_VIEW_WORDWRAP, edi
  mov edi, MF_BYCOMMAND or MF_UNCHECKED
  .ifBitClr [xsi].dViewHide, VWH_SLNMGR
    .if dExpView == EXPV_EXPLORER
      mov edi, MF_BYCOMMAND or MF_CHECKED
    .endif
  .endif
  invoke CheckMenuItem, xbx, IDM_VIEW_EXPLORER, edi
  mov edi, MF_BYCOMMAND or MF_UNCHECKED
  .ifBitClr [xsi].dViewHide, VWH_SLNMGR
    .if dExpView == EXPV_GITHUB
      mov edi, MF_BYCOMMAND or MF_CHECKED
    .endif
  .endif
  invoke CheckMenuItem, xbx, IDM_GIT_PANEL, edi
  invoke ScriptOutputIsOpen
  .if eax != FALSE
    mov edi, MF_BYCOMMAND or MF_CHECKED
  .else
    mov edi, MF_BYCOMMAND or MF_UNCHECKED
  .endif
  invoke CheckMenuItem, xbx, IDM_VIEW_OUTPUT, edi
  ReleaseObject
  ret
ViewUpdateMenu endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.ProjectSave
; Purpose:    Save all changed projects (and the solution, if it has a file name).
; Arguments:  None.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method Application.ProjectSave, uses xsi
  SetObject xsi
  OCall [xsi].SlnMgr::SolutionManager.SolutionSave      ;All changed projects (+ named solution)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ProjectOpen
; Purpose:    Open a solution file (.adesln) or add a project file (.adeprj) to the solution.
; Arguments:  Arg1: -> File name.
; Return:     eax = TRUE if it was a solution or project file, otherwise FALSE.

Method Application.ProjectOpen, uses xbx xsi, pFileName:PSTRING
  local hProject:HTREEITEM, hFound:HTREEITEM

  SetObject xsi
  invoke PathFindExtension, pFileName
  mov xbx, xax
  invoke StrIComp, xbx, $OfsCStr(".adesln")               ;Extensions are case insensitive
  .if eax == 0
    mov dQOp, QOP_OPENSLN
    OCall xsi.SolutionQuerySave
    mov dQOp, QOP_NONE
    .if eax != FALSE
      invoke WspDetach, xsi                               ;The workspace keeps its solution
      OCall [xsi].SlnMgr::SolutionManager.SolutionLoadFrom, pFileName
      .if eax != FALSE
        invoke MruAdd, xsi, MRU_SLN, pFileName
      .endif
    .endif
    mov eax, TRUE
  .else
    invoke StrIComp, xbx, $OfsCStr(".adeprj")
    .if eax == 0
      OCall [xsi].SlnMgr::SolutionManager.ProjectLoadFrom, pFileName, 0
      mov hProject, xax
      mov hFound, xcx
      .if hProject == 0 && hFound != 0
        invoke AppMsgBox, [xsi].hWnd, MSG_PROJ_IN_SLN, NULL, MB_OK or MB_ICONINFORMATION
      .endif
      .if hProject != 0 || hFound != 0
        invoke MruAdd, xsi, MRU_PRJ, pFileName
      .endif
      mov eax, TRUE
    .else
      xor eax, eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.SolutionQuerySave
; Purpose:    Save all changed projects and the solution before it is closed or replaced. An
;             untitled solution with more than one project is only saved if the user wants it.
; Arguments:  None.
; Return:     eax = FALSE if the user cancelled the operation, otherwise TRUE.

Method Application.SolutionQuerySave, uses xsi
  local dSaveErr:DWORD, dCount:DWORD, cCount[16]:CHR, cOpA[64]:CHR, cOpB[64]:CHR

  SetObject xsi
  OCall [xsi].SlnMgr::SolutionManager.SolutionSave      ;Projects are saved silently
  .if eax == FALSE
    mov dSaveErr, ecx
    invoke AppMsgBox, [xsi].hWnd, MSG_PROJ_WRITE_SOME, NULL, MB_OK or MB_ICONERROR
    mov ecx, dSaveErr
  .endif
  .if ecx != FALSE
    OCall [xsi].SlnMgr::SolutionManager.GetProjectCount
    .if eax > 1                                         ;One project: nothing is lost
      mov dCount, eax
      invoke dword2dec, addr cCount, dCount
      invoke QopTexts, addr cOpA, addr cOpB, lengthof cOpA
      .while TRUE
        invoke AppMsgBoxF, [xsi].hWnd, MB_YESNOCANCEL or MB_ICONQUESTION, MSG_Q_SLN, \
                           addr cCount, addr cOpA, addr cOpB
        .if eax == IDCANCEL
          xor eax, eax                                  ;The operation is stopped
          ExitMethod
        .elseif eax == IDYES
          OCall xsi.SolutionSaveAs                      ;Its name becomes the solution name
          .break .if eax != FALSE
          ;Save As cancelled or failed: back to the question
        .else
          .break                                        ;No: continue without saving it
        .endif
      .endw
    .endif
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.SolutionSaveAs
; Purpose:    Ask for a file name and save the solution (and all changed projects).
; Arguments:  None.
; Return:     eax = TRUE if saved, otherwise FALSE.

Method Application.SolutionSaveAs, uses xbx xsi
  local dResult:DWORD, cDir[ADE_PATH_CHARS]:CHR, cName[MAX_PATH]:CHR

  SetObject xsi
  mov dResult, FALSE
  .ifBitClr [xsi].SlnMgr.dFlags, SMF_EMPTY
    ;Start in the folder of the solution or of its first project
    invoke AppSaveDlgPlace, xsi, addr cDir, addr cName, $OfsCStr(".adesln")
    OCall xsi.FileDialogSave, MSG_FD_SAVE_SLN_AS, $OfsCStrW("adesln"), \
                              offset MultiSlnSpec, MultiSlnSpecCount, 2, addr cDir, addr cName
    .if xax != NULL
      mov xbx, xax
      invoke SlnNameFromFile, addr [xsi].SlnMgr, xbx      ;Untitled: the file name is its name
      OCall [xsi].SlnMgr::SolutionManager.SolutionSave  ;Projects first
      OCall [xsi].SlnMgr::SolutionManager.SolutionSaveTo, xbx
      mov dResult, eax
      .if eax != FALSE
        invoke MruAdd, xsi, MRU_SLN, xbx
      .endif
      invoke StrDispose, xbx
      .if dResult == FALSE
        invoke AppMsgBox, [xsi].hWnd, MSG_SLN_WRITE_FAIL, NULL, MB_OK or MB_ICONERROR
      .endif
      OCall [xsi].SlnMgr::SolutionManager.UpdateGui
    .endif
  .endif
  mov eax, dResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.FileDialogOpen
; Purpose:    Show a file open dialog for a single file.
; Arguments:  Arg1: -> Dialog title (wide string).
;             Arg2: -> COMDLG_FILTERSPEC array.
;             Arg3: Number of COMDLG_FILTERSPEC entries.
;             Arg4: 1-based index of the initial file type.
; Return:     xax -> New string with the selected file name or NULL. Dispose it with StrDispose.

Method Application.FileDialogOpen, uses xbx xsi, pTitle:POINTER, pSpec:POINTER, dSpecCount:DWORD, dTypeIndex:DWORD
  local pIFODlg:POINTER, pISIArr:POINTER, pIShellItem:POINTER
  local pDisplayName:POINTER, dCount:DWORD

  SetObject xsi
  xor ebx, ebx
  invoke CoCreateInstance, offset CLSID_FileOpenDialog, NULL, CLSCTX_ALL, \
                           offset IID_IFileOpenDialog, addr pIFODlg
  .if SUCCEEDED(eax)
    ICall pIFODlg::IFileOpenDialog.SetFileTypes, dSpecCount, pSpec
    ICall pIFODlg::IFileOpenDialog.SetFileTypeIndex, dTypeIndex
    ICall pIFODlg::IFileOpenDialog.SetOptions, FOS_FILEMUSTEXIST or FOS_FORCEFILESYSTEM
    invoke AppFileDlgTexts, pIFODlg, pTitle, MSG_FD_OPEN, MSG_FD_SEL_FILE

    ICall pIFODlg::IFileOpenDialog.Show, [xsi].hWnd
    .if SUCCEEDED(eax)
      m2z pISIArr
      ICall pIFODlg::IFileOpenDialog.GetResults, addr pISIArr
      .if SUCCEEDED(eax) && pISIArr != NULL
        mov dCount, 0
        ICall pISIArr::IShellItemArray.GetCount, addr dCount
        .if dCount != 0
          m2z pIShellItem
          ICall pISIArr::IShellItemArray.GetItemAt, 0, addr pIShellItem
          .if SUCCEEDED(eax) && pIShellItem != NULL
            ICall pIShellItem::IShellItem.GetDisplayName, SIGDN_FILESYSPATH, addr pDisplayName
            .if SUCCEEDED(eax)
              mov xbx, $invoke(StrNew, pDisplayName)
              invoke CoTaskMemFree, pDisplayName
            .endif
            ICall pIShellItem::IShellItem.Release
          .endif
        .endif
        ICall pISIArr::IShellItemArray.Release
      .endif
    .endif
    ICall pIFODlg::IFileOpenDialog.Release
  .endif
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  AppSaveDlgPlace
; Purpose:    Folder and file name that the save dialog of the solution or of the workspace starts
;             with: the folder of the solution file, otherwise of the first project file (a project
;             loaded alone), and its name with the new extension, e.g. "AsmDevEnv.adewsp".
; Arguments:  Arg1: -> Application.
;             Arg2: -> Folder buffer (ADE_PATH_CHARS characters), empty if there is none.
;             Arg3: -> Name buffer (MAX_PATH characters), empty if there is none.
;             Arg4: -> New extension with the dot.
; Return:     Nothing.

AppSaveDlgPlace proc uses xbx xdi xsi pApp:POINTER, pDir:PSTRING, pName:PSTRING, pNewExt:PSTRING
  local hItem:HTREEITEM

  mov xsi, pApp
  lea xdi, [xsi].$Obj(Application).SlnMgr               ;xdi -> SolutionManager
  xor ebx, ebx                                          ;xbx -> Reference file name
  mov xax, pDir
  mov CHR ptr [xax], 0
  mov xax, pName
  mov CHR ptr [xax], 0
  .ifBitClr [xdi].$Obj(SolutionManager).dFlags, SMF_EMPTY
    ;Named solution: its file
    invoke SendMessage, [xdi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
    .if xax != 0
      mov hItem, xax
      OCall xdi::SolutionManager.GetItemData, hItem
      .if xax != NULL
        mov xbx, [xax].PROJECTITEM.pFileName
      .endif
    .endif
    ;Untitled solution: its first project
    .if xbx == NULL
      invoke SlnFirstProject, xdi
      .if xax != 0
        mov hItem, xax
        OCall xdi::SolutionManager.GetItemData, hItem
        .if xax != NULL
          mov xbx, [xax].PROJECTITEM.pFileName
        .endif
      .endif
    .endif
  .endif
  .if xbx != NULL
    invoke GetFullPathName, xbx, ADE_PATH_CHARS, pDir, NULL
    .if eax == 0 || eax >= ADE_PATH_CHARS
      mov xax, pDir
      mov CHR ptr [xax], 0
    .else
      invoke PathFindFileName, pDir                     ;Name without extension + new extension
      invoke StrCCopy, pName, xax, MAX_PATH - 16
      invoke PathFindExtension, pName
      mov CHR ptr [xax], 0
      invoke StrCat, pName, pNewExt
      invoke AdePathRemoveFileSpec, pDir
    .endif
  .endif
  ret
AppSaveDlgPlace endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.FileDialogSave
; Purpose:    Show a file save dialog.
; Arguments:  Arg1: -> Dialog title (wide string).
;             Arg2: -> Default extension without dot (wide string).
;             Arg3: -> COMDLG_FILTERSPEC array.
;             Arg4: Number of COMDLG_FILTERSPEC entries.
;             Arg5: 1-based index of the initial file type.
;             Arg6: -> Folder to start in or NULL (or empty) for the default of the dialog.
;             Arg7: -> Proposed file name or NULL (or empty).
; Return:     xax -> New string with the selected file name or NULL. Dispose it with StrDispose.

Method Application.FileDialogSave, uses xbx xsi, pTitle:POINTER, pDefExt:POINTER, pSpec:POINTER, \
                                                 dSpecCount:DWORD, dTypeIndex:DWORD, \
                                                 pInitDir:PSTRING, pInitName:PSTRING
  local pIFODlg:POINTER, pIShellItem:POINTER, pDisplayName:POINTER

  SetObject xsi
  xor ebx, ebx
  invoke CoCreateInstance, offset CLSID_FileSaveDialog, NULL, CLSCTX_ALL, \
                           offset IID_IFileSaveDialog, addr pIFODlg
  .if SUCCEEDED(eax)
    ICall pIFODlg::IFileSaveDialog.SetFileTypes, dSpecCount, pSpec
    ICall pIFODlg::IFileSaveDialog.SetFileTypeIndex, dTypeIndex
    ICall pIFODlg::IFileSaveDialog.SetDefaultExtension, pDefExt
    invoke AppFileDlgTexts, pIFODlg, pTitle, MSG_FD_SAVE, 0
    mov xax, pInitDir
    .if xax != NULL && CHR ptr [xax] != 0               ;Start folder (not the last used one)
      m2z pIShellItem
      invoke SHCreateItemFromParsingName, pInitDir, NULL, offset IID_IShellItem, addr pIShellItem
      .if SUCCEEDED(eax) && pIShellItem != NULL
        ICall pIFODlg::IFileSaveDialog.SetFolder, pIShellItem
        ICall pIShellItem::IShellItem.Release
      .endif
    .endif
    mov xax, pInitName
    .if xax != NULL && CHR ptr [xax] != 0
      ICall pIFODlg::IFileSaveDialog.SetFileName, pInitName
    .endif
    ICall pIFODlg::IFileSaveDialog.Show, [xsi].hWnd
    .if SUCCEEDED(eax)
      m2z pIShellItem
      ICall pIFODlg::IFileSaveDialog.GetResult, addr pIShellItem
      .if SUCCEEDED(eax) && pIShellItem != NULL
        ICall pIShellItem::IShellItem.GetDisplayName, SIGDN_FILESYSPATH, addr pDisplayName
        .if SUCCEEDED(eax)
          mov xbx, $invoke(StrNew, pDisplayName)
          invoke CoTaskMemFree, pDisplayName
        .endif
        ICall pIShellItem::IShellItem.Release
      .endif
    .endif
    ICall pIFODlg::IFileSaveDialog.Release
  .endif
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Startup
; Purpose:    Register the object with the OS.
; Arguments:  None.
; Return:     Nothing.

Method Application.Startup, uses xbx
  local WC:WNDCLASSEX

  mov WC.cbSize, sizeof(WNDCLASSEX)
  mov WC.style, CLSSTYLE
  m2m WC.lpfnWndProc, $MethodAddr(Application.WndProc), xax
  m2z WC.cbClsExtra
  m2z WC.cbWndExtra
  m2m WC.hInstance, hInstance, xax
  invoke LoadBitmap, hInstance, $OfsCStr("BMP_BACKGROUND")
  mov WC.hbrBackground, $invoke(CreatePatternBrush, xax)
  c2m WC.lpszMenuName, $OfsCStr("MENU_APP"), rax
  c2m WC.lpszClassName, offset szApplicationClassName, rax

  ; big icon: taskbar, Alt+Tab
  invoke GetSystemMetrics, SM_CYICON
  mov ebx, eax
  invoke GetSystemMetrics, SM_CXICON
  invoke LoadImage, hInstance, offset szIcoName, IMAGE_ICON, eax, ebx, LR_DEFAULTCOLOR
  mov WC.hIcon, xax

  ; small icon: caption
  invoke GetSystemMetrics, SM_CYSMICON
  mov ebx, eax
  invoke GetSystemMetrics, SM_CXSMICON
  invoke LoadImage, hInstance, offset szIcoName, IMAGE_ICON, eax, ebx, LR_DEFAULTCOLOR
  mov WC.hIconSm, xax

  mov WC.hCursor, $invoke(LoadCursor, 0, IDC_ARROW)

  invoke RegisterClassEx, addr WC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.StatusbarHelp
; Purpose:    Display a help string on panel 0 of the statusbar.
; Arguments:  Arg1: -> Help string.
; Return:     Nothing.

Method Application.StatusbarHelp,, pHelpStr:PSTRING
  SetObject xcx
  OCall [xcx].SBar::AdeStatusbar.SetPartText, 0, pHelpStr, SBT_NOBORDERS
MethodEnd
