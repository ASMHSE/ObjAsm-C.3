; ==================================================================================================
; Title:      ADE_GlobalScripts.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment.
;             Global scripts: Lua scripts that are always available, also without a project.
; Notes:      - The list is the section [Global Scripts] of ADE.ini:
;                 GS1=Name,File[,Key]        e.g. GS1=Trim,$(AdeDir)\Scripts\ADE_TrimEnd.lua,Ctrl+Alt+T
;               The numbering must be continuous (1..GS_MAX). File: path variables are allowed
;               ($(AdeDir), $(ObjAsmDir), %Name%). Key: same names as in [Keys].
;             - If the section is missing, it is created with the scripts of GsDefaults. An empty
;               entry "GS1=" means: no global scripts.
;             - The submenus (IDM_GS_POPUP: Workspace menu and Editor context menu) are rebuilt each
;               time they are opened. The keys are read at startup and when a submenu is opened.
;             - Keys of commands and of Solution Manager items have priority (KeyApply).
; ==================================================================================================


GS_NAME_CHARS       equ   64
GS_KEY_CHARS        equ   64

.const
CStr szGsSection,   "Global Scripts"
CStr szGsJump,      "[Global Scripts]"                  ;See SetupJump
CStr szGsDef01,     "Align Comments,$(AdeDir)\Scripts\ADE_AlignComments.lua"
CStr szGsDef02,     "ASCII Table,$(AdeDir)\Scripts\ADE_AsciiTable_Canvas.lua"
CStr szGsDef03,     "Color Picker,$(AdeDir)\Scripts\ADE_ColorPicker_Canvas.lua"
CStr szGsDef04,     "Convert Spaces to Tabs,$(AdeDir)\Scripts\ADE_Spc2Tab.lua"
CStr szGsDef05,     "Convert Tabs to Spaces,$(AdeDir)\Scripts\ADE_Tab2Spc.lua"
CStr szGsDef06,     "Goto Definition,$(AdeDir)\Scripts\ADE_GotoDefinition.lua,F2"
CStr szGsDef07,     "Run Command,$(AdeDir)\Scripts\ADE_RunCmd.lua"
CStr szGsDef08,     "Selection to LowerCase,$(AdeDir)\Scripts\ADE_LowerCase.lua"
CStr szGsDef09,     "Selection to Uppercase,$(AdeDir)\Scripts\ADE_UpperCase.lua"
CStr szGsDef10,     "Trim Ending Blanks,$(AdeDir)\Scripts\ADE_TrimEnd.lua"

align ALIGN_DATA
GsDefaults          POINTER   offset szGsDef01, offset szGsDef02, offset szGsDef03, offset szGsDef04, \
                              offset szGsDef05, offset szGsDef06, offset szGsDef07, offset szGsDef08, \
                              offset szGsDef09, offset szGsDef10
GS_DEFAULTS         equ   ($ - GsDefaults)/sizeof(POINTER)
.code

; --------------------------------------------------------------------------------------------------
; Procedure:  GsDefaultsWrite
; Purpose:    Create the section [Global Scripts] if ADE.ini doesn't have it (older ADE.ini).
; Arguments:  None.
; Return:     Nothing.

GsDefaultsWrite proc uses xbx
  local cBuffer[64]:CHR, cKeyName[16]:CHR, dIndex:DWORD, pValue:PSTRING

  .if $ObjTmpl(Application).pIniFile == NULL
    ret
  .endif
  invoke GetPrivateProfileSection, addr szGsSection, addr cBuffer, lengthof cBuffer, \
                                   $ObjTmpl(Application).pIniFile
  .if eax != 0
    ret
  .endif
  mov dIndex, 0
  .while dIndex < GS_DEFAULTS
    mov eax, dIndex
    lea xcx, GsDefaults
    mov xcx, [xcx + sizeof(POINTER)*xax]
    mov pValue, xcx
    inc dIndex
    lea xbx, cKeyName
    WriteF xbx, "GS¦UD", dIndex
    invoke WritePrivateProfileString, addr szGsSection, addr cKeyName, pValue, \
                                      $ObjTmpl(Application).pIniFile
  .endw
  ret
GsDefaultsWrite endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GsEntryGet
; Purpose:    Read an entry of the list.
; Arguments:  Arg1: Entry number (1-based).
;             Arg2: -> Buffer for the name (GS_NAME_CHARS).
;             Arg3: -> Buffer for the file as stored (ADE_PATH_CHARS).
;             Arg4: -> Buffer for the key name (GS_KEY_CHARS).
; Return:     eax = TRUE if the entry exists.

GsEntryGet proc uses xbx dNumber:DWORD, pName:PSTRING, pFile:PSTRING, pKey:PSTRING
  local pItem:PSTRING, cKeyName[16]:CHR, dResult:DWORD

  mov dResult, FALSE
  m2z pItem                                             ;MStr returned by IniReadMStr
  mov xax, pName
  mov CHR ptr [xax], 0
  mov xax, pFile
  mov CHR ptr [xax], 0
  mov xax, pKey
  mov CHR ptr [xax], 0
  .if $ObjTmpl(Application).pIniFile != NULL
    lea xbx, cKeyName
    WriteF xbx, "GS¦UD", dNumber
    invoke IniReadMStr, addr pItem, addr szGsSection, addr cKeyName, NULL, \
                        $ObjTmpl(Application).pIniFile
    .if eax != 0
      mov dResult, TRUE
      invoke GetStringFromString, pItem                 ;xax -> string, xcx -> separator or NULL
      mov xbx, xcx
      invoke StrCCopy, pName, xax, GS_NAME_CHARS - 1
      .if xbx != NULL
        invoke GetStringFromString, addr [xbx + sizeof(CHR)]
        mov xbx, xcx
        invoke StrCCopy, pFile, xax, ADE_PATH_CHARS - 1
        .if xbx != NULL
          invoke GetStringFromString, addr [xbx + sizeof(CHR)]
          invoke StrCCopy, pKey, xax, GS_KEY_CHARS - 1
        .endif
      .endif
    .endif
    invoke IniFreeMStr, addr pItem
  .endif
  mov eax, dResult
  ret
GsEntryGet endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GsKeysLoad
; Purpose:    Read the keys of the global scripts into GsKeys. The caller creates the accelerator
;             table again (KeyApply) if they changed.
; Arguments:  None.
; Return:     eax = TRUE if a key changed.

GsKeysLoad proc uses xbx
  local cName[GS_NAME_CHARS]:CHR, cFile[ADE_PATH_CHARS]:CHR, cKey[GS_KEY_CHARS]:CHR
  local dIndex:DWORD, dEnd:DWORD, dChanged:DWORD, dNewKey:DWORD

  invoke GsDefaultsWrite
  mov dEnd, FALSE
  mov dChanged, FALSE
  mov dIndex, 0
  lea xbx, GsKeys
  .while dIndex < GS_MAX
    inc dIndex                                          ;1-based entry number
    mov dNewKey, 0
    .if dEnd == FALSE
      invoke GsEntryGet, dIndex, addr cName, addr cFile, addr cKey
      .if eax == FALSE
        mov dEnd, TRUE
      .elseif cKey != 0
        invoke KeyFromText, addr cKey                   ;eax = ACCEL.fVirt or 0, ecx = virtual key
        .if eax != 0
          and eax, FCONTROL or FSHIFT or FALT
          shl eax, 16
          or eax, ecx
          mov dNewKey, eax
        .endif
      .endif
    .endif
    mov eax, dNewKey
    .if eax != DWORD ptr [xbx]
      mov DWORD ptr [xbx], eax
      mov dChanged, TRUE
    .endif
    add xbx, sizeof(DWORD)
  .endw
  mov eax, dChanged
  ret
GsKeysLoad endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GsMenuFill
; Purpose:    Rebuild a "Global scripts" submenu.
; Arguments:  Arg1: -> Application.
;             Arg2: Submenu HANDLE.
; Return:     Nothing.

GsMenuFill proc uses xbx xdi xsi pApp:POINTER, hMenu:HMENU
  local cName[GS_NAME_CHARS]:CHR, cFile[ADE_PATH_CHARS]:CHR, cKey[GS_KEY_CHARS]:CHR
  local cText[2*GS_NAME_CHARS + GS_KEY_CHARS + 32]:CHR, dIndex:DWORD, dAdded:DWORD

  mov xsi, pApp
  lea xdi, [xsi].$Obj(Application).Menu                 ;xdi -> NeoMenu
  invoke AtpMenuClear, xdi, hMenu

  mov dAdded, 0
  mov dIndex, 0
  .while dIndex < GS_MAX
    inc dIndex
    invoke GsEntryGet, dIndex, addr cName, addr cFile, addr cKey
    .break .if eax == FALSE
    invoke MruMenuText, addr cText, 2*GS_NAME_CHARS + 16, dIndex, addr cName   ;"|&1 name"
    .if cKey != 0
      invoke StrCat, addr cText, $OfsCStr("~")          ;Shortcut text
      invoke StrCat, addr cText, addr cKey
    .endif
    mov eax, dIndex
    add eax, IDM_GS_FIRST - 1
    mov ebx, eax
    invoke AppendMenu, hMenu, MF_STRING, xbx, addr cText
    inc dAdded
  .endw
  .if dAdded == 0
    invoke AppendMenu, hMenu, MF_STRING or MF_GRAYED, 0, $OfsCStr("$166")      ;"(empty)"
  .endif
  invoke AppendMenu, hMenu, MF_STRING or MF_DISABLED, 0, $OfsCStr("-|")
  invoke AppendMenu, hMenu, MF_STRING, IDM_GS_EDIT, $OfsCStr("$135")           ;"Edit list..."
  OCall xdi::NeoMenu.Convert, hMenu, FALSE                ;Owner drawn like all other items

  ;ADE.ini may have been edited since the start
  invoke GsKeysLoad
  .if eax != FALSE
    invoke KeyApply
  .endif
  ret
GsMenuFill endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GsInitMenuPopup
; Purpose:    If a popup menu that is opened is a "Global scripts" submenu, rebuild it.
; Arguments:  Arg1: -> Application.
;             Arg2: Popup menu HANDLE (WM_INITMENUPOPUP wParam).
; Return:     Nothing.

GsInitMenuPopup proc uses xbx xsi pApp:POINTER, hPopup:HMENU
  local MII:MENUITEMINFO

  mov xsi, pApp
  xor ebx, ebx
  .while ebx < 3                                        ;Both main menus and the context menu
    .if ebx == 0
      mov xax, [xsi].$Obj(Application).hMenuInit
    .elseif ebx == 1
      mov xax, [xsi].$Obj(Application).hMenuChild
    .else
      mov xax, [xsi].$Obj(Application).hMenuContextEditor
    .endif
    .if xax != 0
      mov MII.cbSize, sizeof(MENUITEMINFO)
      mov MII.fMask, MIIM_SUBMENU
      mov MII.hSubMenu, 0
      mov xcx, xax
      invoke GetMenuItemInfo, xcx, IDM_GS_POPUP, FALSE, addr MII   ;Searches the submenus
      .if eax != FALSE
        mov xax, MII.hSubMenu
        .if xax != 0 && xax == hPopup
          invoke GsMenuFill, xsi, hPopup
          ret
        .endif
      .endif
    .endif
    inc ebx
  .endw
  ret
GsInitMenuPopup endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GsCommand
; Purpose:    Run a global script or open the list in ADE.ini.
; Arguments:  Arg1: -> Application.
;             Arg2: Command ID (IDM_GS_FIRST..IDM_GS_LAST or IDM_GS_EDIT).
; Return:     Nothing.

GsCommand proc uses xsi pApp:POINTER, dID:DWORD
  local cName[GS_NAME_CHARS]:CHR, cFile[ADE_PATH_CHARS]:CHR, cKey[GS_KEY_CHARS]:CHR
  local dNumber:DWORD

  mov xsi, pApp
  .if dID == IDM_GS_EDIT
    invoke StrCopy, addr cSetupJumpSection, addr szGsJump
    invoke SetupJump, xsi
    ret
  .endif

  mov eax, dID
  sub eax, IDM_GS_FIRST - 1
  mov dNumber, eax
  invoke GsEntryGet, dNumber, addr cName, addr cFile, addr cKey
  .if eax == FALSE
    ret                                                 ;Removed from ADE.ini in the meantime
  .endif
  invoke AdePathExpand, addr cFile, addr cFile, lengthof cFile   ;$(AdeDir), %Name%
  OCall [xsi].$Obj(Application).ScriptHost::ScriptEngine.FileLoad, addr cFile
  .if xax != NULL
    OCall [xsi].$Obj(Application).ScriptHost::ScriptEngine.Execute
  .else
    invoke AppMsgBox, [xsi].$Obj(Application).hWnd, MSG_SCRIPT_LOAD_FAIL, NULL, MB_OK or MB_ICONERROR
  .endif
  ;Reactivate the UI if the script forgot it and redraw all child windows (like Application.OnCommand)
  invoke SendMessage, [xsi].$Obj(Application).hWnd, WM_SETREDRAW, TRUE, 0
  invoke RedrawWindow, [xsi].$Obj(Application).hWnd, NULL, NULL, \
                       RDW_ERASE or RDW_INVALIDATE or RDW_UPDATENOW or RDW_ALLCHILDREN
  ret
GsCommand endp
