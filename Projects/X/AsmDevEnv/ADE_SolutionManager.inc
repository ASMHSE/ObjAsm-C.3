; ==================================================================================================
; Title:      ADE_SolutionManager.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm solution window: a TreeView holding the solution, its projects, groups and
;             files.
; Notes:      Version C.1.0, October 2017
;               - Initial release.
; ==================================================================================================



SLNTVSTYLE   equ   TVS_HASBUTTONS or TVS_HASLINES or TVS_LINESATROOT or TVS_EDITLABELS or TVS_SHOWSELALWAYS or TVS_TRACKSELECT or TVS_NOHSCROLL  ;No horizontal scrolling (right-aligned information)

SLNTBSTYLE   equ   WS_CHILD or WS_VISIBLE or WS_CLIPCHILDREN or TBSTYLE_TOOLTIPS or \
                    CCS_NORESIZE or CCS_NODIVIDER or CCS_ADJUSTABLE or TBSTYLE_FLAT

CStr szSolutionManager, "SolutionManager"

SMF_EMPTY     equ   BIT00                               ;No solution
SMF_DIRTY     equ   BIT01                               ;Solution changed (projects use PRF_DIRTY)
SMF_LOCK_DIRTY equ  BIT02                               ;Expanding/collapsing doesn't set dirty flags
SMF_DRAG_COLLAPSED equ BIT03                            ;Groups collapsed by GroupsCollapse (file drag)

SLN_EDF_DIRTY equ   BIT01                               ;= EDF_DIRTY (ADE_Editor.inc is included later)

.data?
SlnInfoChanged      DWORD     ?                         ;MarkOpenInBranch: a dot or "active" changed
hSlnActiveProj      HTREEITEM ?                         ;Project of the focused Editor ("active")
hSlnOpenedFrom      HTREEITEM ?                         ;File item last opened from the tree
hSlnRunFrom         HTREEITEM ?                         ;Command/script of a project last run
pSlnRunEditor       POINTER   ?                         ;Active Editor when it was run (or NULL)
hSlnFirstActive     HTREEITEM ?                         ;MarkOpenInBranch: 1st item of the active file
hSlnHotItem         HTREEITEM ?                         ;Item under the mouse (external symbol)
dSlnBaseIndent      DWORD     ?                         ;TreeView indent at 100% (16 px icons)
dSlnTrackLeave      DWORD     ?                         ;WM_MOUSELEAVE requested
.code

SLN_IDT_DRAG  equ   1                                   ;Timer ID while dragging (CONTROL key)

;   Solution                   PIT_SOLUTION  (root item, pFileName = .adesln file)
;    |
;    +--Group                  PIT_GROUP     (solution groups, always before the projects;
;    |    '--File              PIT_FILE...    relative names refer to the solution directory)
;    +--Project                PIT_PROJECT   (pFileName = .adeprj file, pDirPath, pDescription)
;    |    |
;    |    +--Group             PIT_GROUP
;    |    |    +--File         PIT_FILE, PIT_COMMAND, PIT_SCRIPT
;    |    |    '--File
;    |    '--Group
;    '--Project
;         '--...

;Get the string value of a JSON property or NULL. Uses xbx -> Json.
JsonValue macro pObject:req, pName:req
  OCall xbx::Json.GetProperty, pObject, pName
  .if xax != NULL
    mov xax, [xax].JSON_PROPERTY.pValue
  .endif
endm


; ==================================================================================================
; SolutionManager implementation
; ==================================================================================================

.code
; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.ColorsLoad
; Purpose:    Read the TreeView colors of ADE.ini ([Application] SlnMgrColors) and apply them.
; Arguments:  Arg1: -> ADE.ini full file name.
; Return:     Nothing.

Method SolutionManager.ColorsLoad, uses xdi xsi, pIniFile:PSTRING
  local cItemBuffer[256]:CHR

  SetObject xsi
  invoke GetPrivateProfileString, addr szAppSection, addr szSlnMgrColors, NULL, \
                      addr cItemBuffer, lengthof cItemBuffer, pIniFile
  invoke GetColorFromString, addr cItemBuffer, DefaultSlnFG
  mov xdi, xcx
  mov [xsi].CfgForeColor, eax
  mov [xsi].CfgBackColor, DefaultSlnBG                  ;Missing entries: defaults (also on reload)
  mov [xsi].CfgLineColor, DefaultSlnLN
  .if xdi != NULL
    invoke GetColorFromString, addr [xdi + sizeof CHR], DefaultSlnBG
    mov xdi, xcx
    mov [xsi].CfgBackColor, eax
    .if xdi != NULL
      invoke GetColorFromString, addr [xdi + sizeof CHR], DefaultSlnLN
      mov [xsi].CfgLineColor, eax
    .endif
  .endif
  OCall xsi.SetColors                                   ;The TreeView already exists (OnCreate)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.ConfigLoad
; Purpose:    Load the application configuration.
; Arguments:  None.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method SolutionManager.ConfigLoad, uses xdi xsi,
  local dIndex:DWORD
  local cFullFileName[1024]:CHR, cItemName[20]:CHR, cItemBuffer[4096]:CHR

  SetObject xsi
  ;ADE.ini is next to ADE.exe (as in Application.ConfigLoad). The current directory is not
  ;  used: commands and file associations change it.
  invoke GetModuleFileName, NULL, addr cFullFileName, lengthof cFullFileName - 16
  .if eax != 0 && eax < lengthof cFullFileName - 16
    invoke PathRemoveFileSpec, addr cFullFileName
    invoke PathAppend, addr cFullFileName, addr szConfigurationFile
  .else
    invoke GetFullPathName, addr szConfigurationFile, lengthof cFullFileName, addr cFullFileName, NULL
  .endif

  ;Load solution manager Treeview colors (also called by Application.ColorsReload)
  OCall xsi.ColorsLoad, addr cFullFileName

  ;Load solution manager initial width
  invoke GetPrivateProfileString, addr szAppSection, addr szSlnMgrWidth, NULL, \
                      addr cItemBuffer, lengthof cItemBuffer, addr cFullFileName
  invoke GetIntegerFromString, addr cItemBuffer, -1
  .if SDWORD ptr eax > 0
    mov [xsi].dInitialWidth, eax
  .endif

  ;Side of the frame window: Left (default) or Right
  invoke GetPrivateProfileString, addr szAppSection, addr szSlnMgrAlign, NULL, \
                      addr cItemBuffer, lengthof cItemBuffer, addr cFullFileName
  invoke lstrcmpi, addr cItemBuffer, $OfsCStr("Right")
  .if eax == 0
    mov [xsi].dAlignRight, TRUE
  .else
    mov [xsi].dAlignRight, FALSE
  .endif


  ;Load default groups for a new project
  mov dIndex, 0
  .while TRUE
    lea xdi, cItemName
    WriteF xdi, "¦UD", dIndex
    invoke GetPrivateProfileString, addr szGroups, addr cItemName, NULL, \
                                    addr cItemBuffer, lengthof cItemBuffer, addr cFullFileName
    .break .if xax == NULL
    invoke StrNew, addr cItemBuffer
    OCall [xsi].DefaultGroups::%StrCollection.InsertAt, dIndex, xax
    inc dIndex
  .endw

MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.Changed
; Purpose:    Mark the project as changed and update the GUI commands.
; Arguments:  None.
; Return:     Nothing.

Method SolutionManager.Changed, uses xsi
  SetObject xsi
  invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_CARET, 0
  OCall xsi.MarkDirty, xax
  OCall xsi.UpdateGui
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.MarkDirty
; Purpose:    Mark the project containing an item as changed. Items outside of a project (the
;             solution item) mark the solution as changed.
; Arguments:  Arg1: HTREEITEM.
; Return:     Nothing.

Method SolutionManager.MarkDirty, uses xsi, hItem:HTREEITEM
  SetObject xsi
  .ifBitClr [xsi].dFlags, SMF_EMPTY
    OCall xsi.GetProjectOf, hItem
    .if xax != 0
      OCall xsi.GetItemData, xax
      .if xax != NULL
        BitSet [xax].PROJECTITEM.dItemFlags, PRF_DIRTY
      .endif
    .else
      BitSet [xsi].dFlags, SMF_DIRTY                    ;Solution level change
    .endif
    invoke SlnUpdateDirtyMarks, xsi                     ;"*" of the solution and the projects
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.UpdateGui
; Purpose:    Update the GUI commands (menus and toolbars) of the application.
; Arguments:  None.
; Return:     Nothing.

Method SolutionManager.UpdateGui, uses xbx xsi
  SetObject xsi
  invoke SlnUpdateDirtyMarks, xsi                       ;"*" of the solution and the projects
  invoke AppUpdateCaption, [xsi].pOwner                 ;Solution name in the main window caption
  mov xbx, [xsi].pOwner
  OCall [xbx].$Obj(Application).Tips::CodeTips.RequestRefresh   ;Files may have changed
  mov xcx, [xbx].$Obj(Application).pClientWnd
  invoke SendMessage, [xcx].$Obj(ClientWnd).hWnd, WM_MDIGETACTIVE, 0, 0
  OCall xbx::Application.ManageGuiCmds, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.GetItemData
; Purpose:    Get the PROJECTITEM of a TreeView item.
; Arguments:  Arg1: HTREEITEM.
; Return:     xax -> PROJECTITEM or NULL.

Method SolutionManager.GetItemData, uses xsi, hItem:HTREEITEM
  local Item:TVITEM

  SetObject xsi
  xor eax, eax
  .if hItem != 0
    m2m Item.hItem, hItem, xax
    mov Item.mask_, TVIF_HANDLE or TVIF_PARAM
    mov Item.lParam, 0
    invoke SendMessage, [xsi].TView.hWnd, TVM_GETITEM, 0, addr Item
    .if eax != FALSE
      mov xax, Item.lParam
    .else
      xor eax, eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.GetProjectOf
; Purpose:    Get the project item that contains an item.
; Arguments:  Arg1: HTREEITEM.
; Return:     xax = Project HTREEITEM (the item itself if it is a project) or 0.

Method SolutionManager.GetProjectOf, uses xbx xsi, hItem:HTREEITEM
  SetObject xsi
  mov xbx, hItem
  .while xbx != 0
    OCall xsi.GetItemData, xbx
    .if xax != NULL
      .break .if [xax].PROJECTITEM.dType == PIT_PROJECT
    .endif
    invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_PARENT, xbx
    mov xbx, xax
  .endw
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnIsProject
; Purpose:    Check if a TreeView item is a project (the solution can also hold groups).
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: HTREEITEM.
; Return:     eax = TRUE if it is a project, otherwise FALSE.

SlnIsProject proc uses xsi pSlnMgr:POINTER, hItem:HTREEITEM
  mov xsi, pSlnMgr
  OCall xsi::SolutionManager.GetItemData, hItem
  .if xax != NULL
    .if [xax].PROJECTITEM.dType == PIT_PROJECT
      mov eax, TRUE
      ret
    .endif
  .endif
  xor eax, eax
  ret
SlnIsProject endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnIsBlank
; Purpose:    Check if a string is empty or holds only blanks and control characters.
; Arguments:  Arg1: -> String.
; Return:     eax = TRUE if blank, otherwise FALSE.

SlnIsBlank proc pString:PSTRING
  mov xcx, pString
  .while CHR ptr [xcx] != 0
    .if CHR ptr [xcx] > " "
      xor eax, eax
      ret
    .endif
    add xcx, sizeof(CHR)
  .endw
  mov eax, TRUE
  ret
SlnIsBlank endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnFileTitle
; Purpose:    Name of a file without folder and extension (e.g. "DebugCenter" for
;             "D:\...\DebugCenter.adesln"). Used as name of a solution or project without one.
; Arguments:  Arg1: -> Destination buffer.
;             Arg2: -> File name.
;             Arg3: Buffer size in characters.
; Return:     Nothing.

SlnFileTitle proc uses xbx pDest:PSTRING, pFileName:PSTRING, dChars:DWORD
  invoke PathFindFileName, pFileName
  mov xbx, xax
  mov eax, dChars
  dec eax
  invoke StrCCopy, pDest, xbx, eax
  invoke StrRScan, pDest, '.'
  .if xax != NULL && xax != pDest                       ;".name" keeps its dot
    mov CHR ptr [xax], 0
  .endif
  ret
SlnFileTitle endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnNameFromFile
; Purpose:    An untitled solution that gets a file takes the file name as its name.
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: -> New solution file name.
; Return:     Nothing.

SlnNameFromFile proc uses xbx xdi xsi pSlnMgr:POINTER, pFileName:PSTRING
  local Item:TVITEM, cName[MAX_PATH]:CHR

  mov xsi, pSlnMgr
  invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
  .if xax != 0
    mov xbx, xax
    OCall xsi::SolutionManager.GetItemData, xbx
    .if xax != NULL
      mov xdi, xax
      .if [xdi].PROJECTITEM.pFileName == NULL           ;Only an untitled solution
        invoke SlnFileTitle, addr cName, pFileName, lengthof cName
        .if cName != 0
          invoke StrReplaceWithCopy, addr [xdi].PROJECTITEM.pDispName, addr cName
          mov Item.hItem, xbx
          mov Item.mask_, TVIF_HANDLE or TVIF_TEXT
          m2m Item.pszText, [xdi].PROJECTITEM.pDispName, xax
          invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_SETITEM, 0, addr Item
        .endif
      .endif
    .endif
  .endif
  ret
SlnNameFromFile endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnItemIsDirty
; Purpose:    Check if the solution or a project item has unsaved changes. The solution item is
;             dirty if the solution file or any of its projects has unsaved changes.
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: -> PROJECTITEM.
; Return:     eax = TRUE or FALSE.

SlnItemIsDirty proc pSlnMgr:POINTER, pItem:POINTER
  mov xcx, pItem
  .if [xcx].PROJECTITEM.dType == PIT_PROJECT
    xor eax, eax
    .ifBitSet [xcx].PROJECTITEM.dItemFlags, PRF_DIRTY
      .ifBitClr [xcx].PROJECTITEM.dItemFlags, PRF_MISSING
        inc eax
      .endif
    .endif
  .elseif [xcx].PROJECTITEM.dType == PIT_SOLUTION
    OCall pSlnMgr::SolutionManager.IsDirty
  .else
    xor eax, eax
  .endif
  ret
SlnItemIsDirty endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnBranchFlag
; Purpose:    Check if an item of a tree branch has a flag (PRF_DIRTY_FILE, PRF_ACTIVE_FILE).
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: Parent HTREEITEM.
;             Arg3: PRF_xxx flag.
; Return:     eax = TRUE if found.

SlnBranchFlag proc uses xbx xsi pSlnMgr:POINTER, hParent:HTREEITEM, dFlag:DWORD
  mov xsi, pSlnMgr
  invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_CHILD, hParent
  .while xax != 0
    mov xbx, xax
    OCall xsi::SolutionManager.GetItemData, xbx
    .if xax != NULL
      mov ecx, [xax].PROJECTITEM.dType
      .if ecx == PIT_GROUP || ecx == PIT_PROJECT || ecx == PIT_SOLUTION
        invoke SlnBranchFlag, xsi, xbx, dFlag
        .if eax != FALSE
          ret
        .endif
      .else
        mov ecx, [xax].PROJECTITEM.dItemFlags
        .if ecx & dFlag
          mov eax, TRUE
          ret
        .endif
      .endif
    .endif
    invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_NEXT, xbx
  .endw
  xor eax, eax
  ret
SlnBranchFlag endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnDrawInfo
; Purpose:    NM_CUSTOMDRAW, CDDS_ITEMPOSTPAINT: right-aligned item information:
;               - Solution: number of projects, dot if it or anything in it has unsaved changes.
;               - Project: number of groups, "active" if the focused Editor belongs to it, dot if it or one of
;                 its files has unsaved changes.
;               - Group: number of items, dot if one of its files has unsaved changes.
;               - File: dot if it has unsaved changes in an Editor.
;               - Shell execute: external application symbol (dropped first if space is short).
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: -> NMTVCUSTOMDRAW.
; Return:     Nothing.

SLN_INFO_MARGIN     equ   6                             ;Right border, space between the parts
SLN_BADGE_PAD       equ   4                             ;"active": space left and right of the text
SLN_BADGE_ROUND     equ   9                             ;"active": corner ellipse of the border (4.5 px radius)
SLN_BADGE_LEN       equ   6                             ;"active": length of SlnBadgeText

.const
CStr SlnBadgeText, "active"                             ;Tree font, not bold
.code


SLN_INFO_DOT        equ   9                             ;Change dot: bitmap size (DrawRingDot)

; --------------------------------------------------------------------------------------------------
; Colors of the active file and of the "active" label. SolutionManager.SetColors sets them for the
; high contrast state (ADE_Contrast.inc).

.data
dSlnActive          COLORREF  DefaultSlnActive          ;Text of the active Editor file
dSlnActiveSelText   COLORREF  DefaultSlnActive          ;  same, selected
dSlnActiveSelBk     COLORREF  DefaultSlnActiveBk        ;  its background when selected
dSlnBadgeText       COLORREF  DefaultSlnBadgeText       ;"active" label: text
dSlnBadgeBk         COLORREF  DefaultSlnBadgeBk         ;  fill
dSlnBadgeBorder     COLORREF  DefaultSlnBadgeBorder     ;  border
.code

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnGetDimColor
; Purpose:    Dim color of the Solution Manager: middle of its text and background color. Used for
;             the counts, the external application symbol and the ring of the change dots (also
;             in the editor status panel).
; Arguments:  Arg1: -> SolutionManager.
; Return:     eax = COLORREF.

SlnGetDimColor proc pSlnMgr:POINTER
  .if dAdeHighContrast != FALSE
    invoke GetSysColor, COLOR_GRAYTEXT
    ret
  .endif
  mov xdx, pSlnMgr
  mov eax, [xdx].$Obj(SolutionManager).ForeColor
  mov ecx, [xdx].$Obj(SolutionManager).BackColor
  and eax, 00FEFEFEh
  and ecx, 00FEFEFEh
  add eax, ecx
  shr eax, 1
  ret
SlnGetDimColor endp


; --------------------------------------------------------------------------------------------------
; Procedure:  SlnRRIn
; Purpose:    Check if a point lies inside a rounded rectangle (SlnBadgeDraw). Units: 1/8 pixel.
; Arguments:  Arg1: X.
;             Arg2: Y.
;             Arg3: Width of the rectangle (left = 0).
;             Arg4: Height of the rectangle (top = 0).
;             Arg5: Corner radius.
; Return:     eax = 1 if inside, otherwise 0.

SlnRRIn proc sdU:SDWORD, sdV:SDWORD, sdW:SDWORD, sdH:SDWORD, sdR:SDWORD
  mov ecx, sdU
  mov edx, sdV
  test ecx, ecx
  js SlnRRIn_Out
  test edx, edx
  js SlnRRIn_Out
  cmp ecx, sdW
  jge SlnRRIn_Out
  cmp edx, sdH
  jge SlnRRIn_Out
  mov eax, sdR                                          ;Horizontal distance into a corner
  sub eax, ecx
  jg SlnRRIn_H
  mov eax, ecx
  sub eax, sdW
  add eax, sdR
  jg SlnRRIn_H
  xor eax, eax
SlnRRIn_H:
  imul eax, eax
  mov ecx, eax
  mov eax, sdR                                          ;Vertical distance into a corner
  sub eax, edx
  jg SlnRRIn_V
  mov eax, edx
  sub eax, sdH
  add eax, sdR
  jg SlnRRIn_V
  xor eax, eax
SlnRRIn_V:
  imul eax, eax
  add eax, ecx
  mov ecx, sdR
  imul ecx, ecx
  cmp eax, ecx
  ja SlnRRIn_Out
  mov eax, 1
  ret
SlnRRIn_Out:
  xor eax, eax
  ret
SlnRRIn endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnBadgeDraw
; Purpose:    Draw the frame of the "active" label antialiased: a rounded rectangle filled with
;             dSlnBadgeBk and a 1 pixel border in dSlnBadgeBorder. Each pixel is
;             computed from 4x4 samples (outer and inner rounded rectangle) into a premultiplied
;             32 bit bitmap that is blended onto the DC (AlphaBlend).
; Arguments:  Arg1: Target DC.
;             Arg2: -> RECT of the label.
; Return:     Nothing.

SLN_BADGE_R8        equ   SLN_BADGE_ROUND*4             ;Corner radius [1/8 px]

SlnBadgeDraw proc uses xbx xdi xsi hDC:HDC, pRect:POINTER
  local BmpInfo:BITMAPINFO, pBits:POINTER, hMemDC:HDC, hBmp:HBITMAP, hPrvBmp:HBITMAP
  local Blend:BLENDFUNCTION, dBmpW:DWORD, dBmpH:DWORD, sdW8:SDWORD, sdH8:SDWORD, sdIW:SDWORD, sdIH:SDWORD
  local dPosX:DWORD, dPosY:DWORD, dSubX:DWORD, dSubY:DWORD, dOut:DWORD, dIn:DWORD
  local sdU:SDWORD, sdV:SDWORD, sdU2:SDWORD, sdV2:SDWORD, sdLeft:SDWORD, sdTop:SDWORD

  mov xax, pRect
  m2m sdLeft, [xax].RECT.left, ecx
  m2m sdTop, [xax].RECT.top, ecx
  mov ecx, [xax].RECT.right
  sub ecx, [xax].RECT.left
  mov dBmpW, ecx
  mov ecx, [xax].RECT.bottom
  sub ecx, [xax].RECT.top
  mov dBmpH, ecx
  .if dBmpW < 4 || dBmpH < 4 || dBmpW > 2000 || dBmpH > 500
    ret
  .endif
  mov eax, dBmpW
  shl eax, 3
  mov sdW8, eax
  sub eax, 16
  mov sdIW, eax                                         ;Inner rectangle: 1 pixel inset
  mov eax, dBmpH
  shl eax, 3
  mov sdH8, eax
  sub eax, 16
  mov sdIH, eax

  invoke MemZero, addr BmpInfo, sizeof(BITMAPINFO)
  mov BmpInfo.bmiHeader.biSize, sizeof(BITMAPINFOHEADER)
  m2m BmpInfo.bmiHeader.biWidth, dBmpW, eax
  mov eax, dBmpH
  neg eax
  mov BmpInfo.bmiHeader.biHeight, eax                   ;Top-down
  mov BmpInfo.bmiHeader.biPlanes, 1
  mov BmpInfo.bmiHeader.biBitCount, 32
  mov BmpInfo.bmiHeader.biCompression, BI_RGB
  mov pBits, NULL
  invoke CreateDIBSection, hDC, addr BmpInfo, DIB_RGB_COLORS, addr pBits, NULL, 0
  .if xax == 0
    ret
  .endif
  mov hBmp, xax
  .if pBits == NULL
    invoke DeleteObject, hBmp
    ret
  .endif
  invoke CreateCompatibleDC, hDC
  .if xax == 0
    invoke DeleteObject, hBmp
    ret
  .endif
  mov hMemDC, xax
  invoke SelectObject, hMemDC, hBmp
  mov hPrvBmp, xax

  mov xdi, pBits
  mov dPosY, 0
  .while TRUE
    mov eax, dPosY
    .break .if eax >= dBmpH
    mov dPosX, 0
    .while TRUE
      mov eax, dPosX
      .break .if eax >= dBmpW
      mov dOut, 0
      mov dIn, 0
      mov dSubY, 0
      .while dSubY < 4
        mov eax, dPosY                                  ;v = 8*y + 2*sub + 1
        shl eax, 3
        mov ecx, dSubY
        shl ecx, 1
        add eax, ecx
        inc eax
        mov sdV, eax
        sub eax, 8
        mov sdV2, eax
        mov dSubX, 0
        .while dSubX < 4
          mov eax, dPosX                                ;u = 8*x + 2*sub + 1
          shl eax, 3
          mov ecx, dSubX
          shl ecx, 1
          add eax, ecx
          inc eax
          mov sdU, eax
          sub eax, 8
          mov sdU2, eax
          invoke SlnRRIn, sdU, sdV, sdW8, sdH8, SLN_BADGE_R8
          add dOut, eax
          invoke SlnRRIn, sdU2, sdV2, sdIW, sdIH, SLN_BADGE_R8 - 8
          add dIn, eax
          inc dSubX
        .endw
        inc dSubY
      .endw
      ;Premultiplied BGRA: (border samples * border color + inner samples * fill color) / 16
      mov ebx, dOut
      sub ebx, dIn                                      ;ebx = border samples
      movzx eax, BYTE ptr dSlnBadgeBorder               ;Red
      imul eax, ebx
      movzx ecx, BYTE ptr dSlnBadgeBk
      imul ecx, dIn
      add eax, ecx
      shr eax, 4
      shl eax, 16
      mov esi, eax
      movzx eax, BYTE ptr dSlnBadgeBorder + 1           ;Green
      imul eax, ebx
      movzx ecx, BYTE ptr dSlnBadgeBk + 1
      imul ecx, dIn
      add eax, ecx
      shr eax, 4
      shl eax, 8
      or esi, eax
      movzx eax, BYTE ptr dSlnBadgeBorder + 2           ;Blue
      imul eax, ebx
      movzx ecx, BYTE ptr dSlnBadgeBk + 2
      imul ecx, dIn
      add eax, ecx
      shr eax, 4
      or esi, eax
      mov eax, dOut                                     ;Alpha
      imul eax, 255
      shr eax, 4
      shl eax, 24
      or esi, eax
      mov [xdi], esi
      add xdi, 4
      inc dPosX
    .endw
    inc dPosY
  .endw

  mov Blend.BlendOp, AC_SRC_OVER
  mov Blend.BlendFlags, 0
  mov Blend.SourceConstantAlpha, 255
  mov Blend.AlphaFormat, AC_SRC_ALPHA
  invoke AlphaBlend, hDC, sdLeft, sdTop, dBmpW, dBmpH, hMemDC, 0, 0, dBmpW, dBmpH, Blend
  invoke SelectObject, hMemDC, hPrvBmp
  invoke DeleteDC, hMemDC
  invoke DeleteObject, hBmp
  ret
SlnBadgeDraw endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnDrawEllipsis
; Purpose:    Draw the name of an item again, cut with "..." at the right border of the tree, when
;             it doesn't fit and no right-aligned information is shown (SlnDrawInfo).
;             The background is taken from the label as the tree has drawn it (selection or
;             normal), the text color from the item state.
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: -> NMTVCUSTOMDRAW.
;             Arg3: -> Label RECT (TVM_GETITEMRECT, TRUE).
;             Arg4: Right border.
; Return:     Nothing.

SlnDrawEllipsis proc uses xbx xdi xsi pSlnMgr:POINTER, pNMCD:POINTER, pTxtRct:POINTER, sdRight:SDWORD
  local Item:TVITEM, cText[260]:CHR, hDC:HDC, Box:RECT, Sz:SIZE_, dBack:DWORD, dFore:DWORD
  local hBrush:HBRUSH, dPrvMode:DWORD, dPrvColor:DWORD, dLen:DWORD, sdPixX:SDWORD, sdPixY:SDWORD

  mov xsi, pSlnMgr
  mov xbx, pNMCD
  mov xdi, pTxtRct
  m2m hDC, [xbx].NMTVCUSTOMDRAW.nmcd.hdc, xax
  m2m Item.hItem, [xbx].NMTVCUSTOMDRAW.nmcd.dwItemSpec, xax
  mov Item.mask_, TVIF_HANDLE or TVIF_TEXT
  lea xax, cText
  mov Item.pszText, xax
  mov Item.cchTextMax, lengthof cText
  mov cText, 0
  invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETITEM, 0, addr Item
  invoke StrLength, addr cText
  .if eax == 0
    ret
  .endif
  mov dLen, eax

  ;Background as drawn by the tree (inside the focus rectangle)
  mov eax, [xdi].RECT.left
  inc eax
  mov sdPixX, eax
  mov eax, [xdi].RECT.top
  inc eax
  mov sdPixY, eax
  invoke GetPixel, hDC, sdPixX, sdPixY
  .if eax == CLR_INVALID
    mov eax, [xsi].$Obj(SolutionManager).BackColor
  .endif
  mov dBack, eax

  ;Text color: active Editor file, selection or normal
  mov xax, [xbx].NMTVCUSTOMDRAW.nmcd.lItemlParam
  m2m dFore, [xsi].$Obj(SolutionManager).ForeColor, ecx
  .if xax != NULL && [xax].PROJECTITEM.dType == PIT_FILE
    .ifBitSet [xax].PROJECTITEM.dItemFlags, PRF_ACTIVE_FILE
      m2m dFore, dSlnActive, ecx
    .endif
  .endif
  mov eax, dFore
  .if eax != dSlnActive || dAdeHighContrast != FALSE    ;High contrast: active file too
    invoke GetSysColor, COLOR_HIGHLIGHT
    .if eax == dBack
      invoke GetSysColor, COLOR_HIGHLIGHTTEXT
      mov dFore, eax
    .endif
  .endif

  ;Clear the label up to the right border, keeping the focus rectangle lines
  mov eax, [xdi].RECT.left
  inc eax
  mov Box.left, eax
  m2m Box.right, sdRight, eax
  mov eax, [xdi].RECT.top
  inc eax
  mov Box.top, eax
  mov eax, [xdi].RECT.bottom
  dec eax
  mov Box.bottom, eax
  invoke CreateSolidBrush, dBack
  mov hBrush, xax
  invoke FillRect, hDC, addr Box, hBrush
  invoke DeleteObject, hBrush

  ;Text with the same margin as the tree: (label width - text width) / 2
  invoke GetTextExtentPoint32, hDC, addr cText, dLen, addr Sz
  mov eax, [xdi].RECT.right
  sub eax, [xdi].RECT.left
  sub eax, Sz.cx_
  sar eax, 1
  .if SDWORD ptr eax < 0
    xor eax, eax
  .elseif eax > 8
    mov eax, 8
  .endif
  add eax, [xdi].RECT.left
  mov Box.left, eax
  m2m Box.top, [xdi].RECT.top, eax
  m2m Box.bottom, [xdi].RECT.bottom, eax
  mov eax, sdRight
  sub eax, 2
  mov Box.right, eax
  mov dPrvMode, $32($invoke(SetBkMode, hDC, TRANSPARENT))
  mov dPrvColor, $32($invoke(SetTextColor, hDC, dFore))
  invoke DrawText, hDC, addr cText, dLen, addr Box, \
                   DT_SINGLELINE or DT_VCENTER or DT_NOPREFIX or DT_END_ELLIPSIS
  invoke SetTextColor, hDC, dPrvColor
  invoke SetBkMode, hDC, dPrvMode
  ret
SlnDrawEllipsis endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnExtDraw
; Purpose:    Draw the "external application" symbol of Shell execute items (a faint arrow),
;             antialiased. SlnExtAlpha holds the coverage of each pixel; the premultiplied bitmap
;             is built again when the color changes.
; Arguments:  Arg1: Target DC.
;             Arg2: Left edge.
;             Arg3: Top edge.
;             Arg4: Color (COLORREF).
;             Arg5: Drawn size [px] (SLN_EXT_BMP at 100%, scaled with the zoom).
; Return:     Nothing.

SLN_EXT_BMP         equ   8                             ;Size of the symbol [px]

.const
SlnExtAlpha         BYTE        0,   0,   0,   0,   0,   0,   0,   0   ;Arrow without a box
                    BYTE        0,   0,   0, 255, 255, 255, 255,   0
                    BYTE        0,   0,   0,   0,   0, 255, 255,   0
                    BYTE        0,   0,   0,   0, 255,   0, 255,   0
                    BYTE        0,   0,   0, 255,   0,   0, 255,   0
                    BYTE        0,   0, 255,   0,   0,   0,   0,   0
                    BYTE        0, 255,   0,   0,   0,   0,   0,   0
                    BYTE        0,   0,   0,   0,   0,   0,   0,   0
.data?
hSlnExtDC           HDC       ?                         ;Memory DC holding the symbol bitmap
hSlnExtBmp          HBITMAP   ?
hSlnExtPrvBmp       HBITMAP   ?
dSlnExtColor        DWORD     ?                         ;Color of the bitmap content
pSlnExtBits         POINTER   ?                         ;Pixels of hSlnExtBmp
.code

SlnExtDraw proc uses xbx xdi xsi hDC:HDC, sdLeft:SDWORD, sdTop:SDWORD, dColor:DWORD, dSize:DWORD
  local BmpInfo:BITMAPINFO, pBits:POINTER, Blend:BLENDFUNCTION, dIndex:DWORD
  local dRed:DWORD, dGreen:DWORD, dBlue:DWORD

  .if hSlnExtDC == 0
    invoke MemZero, addr BmpInfo, sizeof(BITMAPINFO)
    mov BmpInfo.bmiHeader.biSize, sizeof(BITMAPINFOHEADER)
    mov BmpInfo.bmiHeader.biWidth, SLN_EXT_BMP
    mov BmpInfo.bmiHeader.biHeight, -SLN_EXT_BMP        ;Top-down
    mov BmpInfo.bmiHeader.biPlanes, 1
    mov BmpInfo.bmiHeader.biBitCount, 32
    mov BmpInfo.bmiHeader.biCompression, BI_RGB
    mov pBits, NULL
    invoke CreateDIBSection, hDC, addr BmpInfo, DIB_RGB_COLORS, addr pBits, NULL, 0
    .if xax == 0
      ret
    .endif
    mov hSlnExtBmp, xax
    m2m pSlnExtBits, pBits, xax
    .if xax == NULL
      invoke DeleteObject, hSlnExtBmp
      mov hSlnExtBmp, 0
      ret
    .endif
    invoke CreateCompatibleDC, hDC
    .if xax == 0
      invoke DeleteObject, hSlnExtBmp
      mov hSlnExtBmp, 0
      ret
    .endif
    mov hSlnExtDC, xax
    invoke SelectObject, hSlnExtDC, hSlnExtBmp
    mov hSlnExtPrvBmp, xax
    mov eax, dColor
    not eax
    mov dSlnExtColor, eax                               ;Force the pixels to be built
  .endif

  mov eax, dColor
  .if eax != dSlnExtColor
    mov dSlnExtColor, eax
    invoke GdiFlush
    mov eax, dColor
    movzx ecx, al
    mov dRed, ecx
    movzx ecx, ah
    mov dGreen, ecx
    shr eax, 16
    movzx ecx, al
    mov dBlue, ecx
    mov xdi, pSlnExtBits
    .if xdi != NULL
        mov dIndex, 0
        .while dIndex < SLN_EXT_BMP*SLN_EXT_BMP
          mov eax, dIndex
          lea xcx, SlnExtAlpha
          movzx ebx, BYTE ptr [xcx + xax]               ;ebx = alpha
          mov esi, ebx
          shl esi, 24
          mov eax, dRed
          imul eax, ebx
          xor edx, edx
          mov ecx, 255
          div ecx
          shl eax, 16
          or esi, eax
          mov eax, dGreen
          imul eax, ebx
          xor edx, edx
          mov ecx, 255
          div ecx
          shl eax, 8
          or esi, eax
          mov eax, dBlue
          imul eax, ebx
          xor edx, edx
          mov ecx, 255
          div ecx
          or esi, eax
          mov [xdi], esi
          add xdi, 4
          inc dIndex
        .endw
    .endif
  .endif

  mov Blend.BlendOp, AC_SRC_OVER
  mov Blend.BlendFlags, 0
  mov Blend.SourceConstantAlpha, 255
  mov Blend.AlphaFormat, AC_SRC_ALPHA
  invoke AlphaBlend, hDC, sdLeft, sdTop, dSize, dSize, \
                     hSlnExtDC, 0, 0, SLN_EXT_BMP, SLN_EXT_BMP, Blend   ;Scaled with the zoom
  ret
SlnExtDraw endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnZoomSize
; Purpose:    Scale a size of 100% (96 dpi) with the zoom of the Solution Manager and dAdeDpi.
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: Size at 100% (also the minimum).
;             Arg3: Maximum.
; Return:     eax = Scaled size.

SlnZoomSize proc pSlnMgr:POINTER, dSize:DWORD, dMax:DWORD
  mov dSize, $32($invoke(AdeScale, dSize))              ;Minimum and maximum follow the DPI
  mov dMax, $32($invoke(AdeScale, dMax))
  mov xax, pSlnMgr
  invoke MulDiv, dSize, [xax].$Obj(SolutionManager).dZoomFactor, ZOOM_FACTOR_INIT
  .if eax < dSize
    mov eax, dSize
  .elseif eax > dMax
    mov eax, dMax
  .endif
  ret
SlnZoomSize endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnInvalidateRow
; Purpose:    Redraw the row of a tree item.
; Arguments:  Arg1: TreeView HWND.
;             Arg2: HTREEITEM (0 => nothing).
; Return:     Nothing.

SlnInvalidateRow proc hTree:HWND, hItem:HTREEITEM
  local Rct:RECT

  .if hItem != 0
    mov xax, hItem
    mov POINTER ptr Rct, xax                            ;TVM_GETITEMRECT: HTREEITEM in the RECT
    invoke SendMessage, hTree, TVM_GETITEMRECT, FALSE, addr Rct
    .if eax != FALSE
      invoke InvalidateRect, hTree, addr Rct, FALSE
    .endif
  .endif
  ret
SlnInvalidateRow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnTreeSubclass
; Purpose:    Subclass procedure of the Solution Manager TreeView (SetWindowSubclass):
;             <CTRL> + mouse wheel zooms the tree, like in the editor.
; Arguments:  Arg1: TreeView HWND.
;             Arg2: Message.
;             Arg3: First message parameter.
;             Arg4: Second message parameter.
;             Arg5: Subclass ID.
;             Arg6: -> SolutionManager.
; Return:     Result of the message.

SLN_SUBCLASS_ID     equ   1

SlnTreeSubclass proc uses xbx hWnd:HWND, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM, \
                             uIdSubclass:UINT_PTR, dwRefData:DWORD_PTR
  local TME:TRACKMOUSEEVENT, HTI:TVHITTESTINFO, hHot:HTREEITEM
  mov xbx, dwRefData                                    ;xbx -> SolutionManager
  .if uMsg == WM_GESTURENOTIFY || uMsg == WM_GESTURE
    invoke TouchSlnMsg, xbx, hWnd, uMsg, wParam, lParam ;ADE_Touch.inc
    .if eax != FALSE
      xor eax, eax
      ret
    .endif
  .elseif uMsg == WM_MOUSEWHEEL
    ;<CTRL> + wheel => zoom of the tree
    mov xax, wParam
    .ifBitSet eax, MK_CONTROL
      shr eax, 16
      movsx ecx, ax
      .if SDWORD ptr ecx > 0
        invoke MulDiv, [xbx].$Obj(SolutionManager).dZoomFactor, 11, 10
        OCall xbx::SolutionManager.Zoom, eax, TRUE
      .elseif SDWORD ptr ecx < 0
        invoke MulDiv, [xbx].$Obj(SolutionManager).dZoomFactor, 10, 11
        OCall xbx::SolutionManager.Zoom, eax, TRUE
      .endif
      xor eax, eax
      ret
    .endif
  .elseif uMsg == WM_MOUSEMOVE
    ;Item under the mouse: its Shell execute symbol is shown (SlnDrawInfo)
    .if dSlnTrackLeave == FALSE
      mov TME.cbSize, sizeof(TRACKMOUSEEVENT)
      mov TME.dwFlags, TME_LEAVE
      m2m TME.hwndTrack, hWnd, xax
      mov TME.dwHoverTime, 0
      invoke TrackMouseEvent, addr TME
      mov dSlnTrackLeave, TRUE
    .endif
    mov xax, lParam
    movsx ecx, ax
    mov HTI.pt.x, ecx
    shr eax, 16
    movsx ecx, ax
    mov HTI.pt.y, ecx
    invoke SendMessage, hWnd, TVM_HITTEST, 0, addr HTI
    .if xax != hSlnHotItem
      mov hHot, xax
      invoke SlnInvalidateRow, hWnd, hSlnHotItem
      m2m hSlnHotItem, hHot, xax
      invoke SlnInvalidateRow, hWnd, hSlnHotItem
    .endif
  .elseif uMsg == WM_MOUSELEAVE
    mov dSlnTrackLeave, FALSE
    .if hSlnHotItem != 0
      mov hHot, 0
      invoke SlnInvalidateRow, hWnd, hSlnHotItem
      mov hSlnHotItem, 0
    .endif
  .elseif uMsg == WM_NCDESTROY
    invoke RemoveWindowSubclass, hWnd, offset SlnTreeSubclass, SLN_SUBCLASS_ID
  .endif
  invoke DefSubclassProc, hWnd, uMsg, wParam, lParam
  ret
SlnTreeSubclass endp

SlnDrawInfo proc uses xbx xdi xsi pSlnMgr:POINTER, pNMCD:POINTER
  local Rct:RECT, Box:RECT, hDC:HDC, hItem:HTREEITEM, dType:DWORD, dDot:DWORD, dActive:DWORD
  local dCount:DWORD, sdX:SDWORD, sdLeft:SDWORD, dMid:DWORD, Sz:SIZE_, SzAct:SIZE_
  local hBrush:HBRUSH, hPrvBrush:HBRUSH, hPen:HPEN, hPrvPen:HPEN, dPrvMode:DWORD, dPrvColor:DWORD
  local dDim:DWORD, cNum[16]:CHR, dNumLen:DWORD, hChild:HTREEITEM, sdTx:SDWORD, dCntType:DWORD
  local TxtRct:RECT, dWDot:DWORD, dWAct:DWORD, dWCnt:DWORD, dExt:DWORD, dWExt:DWORD
  local dDotColor:DWORD, pDotRes:POINTER, dDotSize:DWORD, dExtSize:DWORD

  mov xsi, pSlnMgr
  mov xbx, pNMCD
  mov xdi, [xbx].NMTVCUSTOMDRAW.nmcd.lItemlParam        ;xdi -> PROJECTITEM
  .if xdi == NULL
    ret
  .endif
  m2m hItem, [xbx].NMTVCUSTOMDRAW.nmcd.dwItemSpec, xax
  m2m hDC, [xbx].NMTVCUSTOMDRAW.nmcd.hdc, xax
  m2m dType, [xdi].PROJECTITEM.dType, eax
  mov dDot, FALSE
  mov dActive, FALSE
  mov dCount, -1
  mov dExt, FALSE
  .if dType == PIT_COMMAND
    ;Shell execute: external application symbol, only on the hovered or the selected row
    mov xax, hItem
    .if xax == hSlnHotItem
      mov dExt, TRUE
    .else
      invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_CARET, 0
      .if xax == hItem
        mov dExt, TRUE
      .endif
    .endif
  .endif

  ;What is shown
  mov eax, dType
  .if eax == PIT_SOLUTION || eax == PIT_PROJECT
    invoke SlnItemIsDirty, xsi, xdi
    mov dDot, eax
    .if eax == FALSE
      invoke SlnBranchFlag, xsi, hItem, PRF_DIRTY_FILE
      mov dDot, eax
    .endif
    .if dType == PIT_PROJECT
      ;Only the project the focused Editor belongs to (MarkOpenFiles), and only if there is more
      ;  than one project
      mov xax, hItem
      .if xax == hSlnActiveProj
        OCall xsi::SolutionManager.GetProjectCount
        .if eax > 1
          mov dActive, TRUE
        .endif
      .endif
      mov dCntType, PIT_GROUP                           ;Number of groups
    .else
      mov dCntType, PIT_PROJECT                         ;Number of projects
    .endif
    mov dCount, 0
    invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_CHILD, hItem
    .while xax != 0
      mov hChild, xax
      OCall xsi::SolutionManager.GetItemData, hChild
      .if xax != NULL
        mov ecx, dCntType
        .if [xax].PROJECTITEM.dType == ecx
          inc dCount
        .endif
      .endif
      invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_NEXT, hChild
    .endw
  .elseif eax == PIT_GROUP
    mov dCount, 0
    invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_CHILD, hItem
    .while xax != 0
      inc dCount
      invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_NEXT, xax
    .endw
    invoke SlnBranchFlag, xsi, hItem, PRF_DIRTY_FILE
    mov dDot, eax
  .else
    .ifBitSet [xdi].PROJECTITEM.dItemFlags, PRF_DIRTY_FILE
      mov dDot, TRUE
    .endif
  .endif

  ;Dot color: "not saved" change color of the file's template (groups, projects and the solution:
  ;  ASM template). A template that hides this state shows no dot.
  .if dDot != FALSE
    mov pDotRes, NULL
    .if dType == PIT_FILE
      m2m pDotRes, [xdi].PROJECTITEM.pDotRes, xax
    .endif
    .if pDotRes == NULL
      mov xax, [xsi].$Obj(SolutionManager).pOwner
      lea xax, [xax].$Obj(Application).AsmEditorResources
      mov pDotRes, xax
    .endif
    mov xax, pDotRes
    .if [xax].$Obj(EditorResources).hBrushChangeDirty == 0
      mov dDot, FALSE
    .else
      m2m dDotColor, [xax].$Obj(EditorResources).dClrChangeDirty, ecx
    .endif
  .endif

  ;Row rectangle (client width) and label rectangle (name)
  mov xax, hItem
  mov POINTER ptr Rct, xax                              ;TVM_GETITEMRECT: HTREEITEM in the RECT
  invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETITEMRECT, FALSE, addr Rct
  .if eax == FALSE
    ret
  .endif
  mov xax, hItem
  mov POINTER ptr TxtRct, xax
  invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETITEMRECT, TRUE, addr TxtRct
  .if eax == FALSE
    m2m TxtRct.left, Rct.left, eax
    m2m TxtRct.right, Rct.left, eax
    m2m TxtRct.top, Rct.top, eax
    m2m TxtRct.bottom, Rct.bottom, eax
  .endif
  mov eax, Rct.top
  add eax, Rct.bottom
  shr eax, 1
  mov dMid, eax

  ;Colors: dim = middle of the text and the background color
  invoke SlnGetDimColor, xsi
  mov dDim, eax

  ;Symbol sizes follow the zoom of the tree (the badge and the count follow the font)
  invoke SlnZoomSize, xsi, SLN_INFO_DOT, DRD_SIZE_MAX
  mov dDotSize, eax
  invoke SlnZoomSize, xsi, SLN_EXT_BMP, 4*SLN_EXT_BMP
  mov dExtSize, eax

  ;Widths, right to left: external symbol, dot, badge, count
  mov dWExt, 0
  .if dExt != FALSE
    mov eax, dExtSize
    add eax, SLN_INFO_MARGIN
    mov dWExt, eax
  .endif
  mov dWDot, 0
  mov dWAct, 0
  mov dWCnt, 0
  .if dDot != FALSE
    mov eax, dDotSize
    add eax, SLN_INFO_MARGIN
    mov dWDot, eax
  .endif
  .if dActive != FALSE
    ;Tree font and size (the font of the custom draw DC), not bold
    invoke GetTextExtentPoint32, hDC, offset SlnBadgeText, SLN_BADGE_LEN, addr SzAct
    mov eax, SzAct.cx_
    add eax, 2*SLN_BADGE_PAD + SLN_INFO_MARGIN
    mov dWAct, eax
  .endif
  .if dCount != -1
    invoke dword2dec, addr cNum, dCount
    invoke StrLength, addr cNum
    mov dNumLen, eax
    invoke GetTextExtentPoint32, hDC, addr cNum, dNumLen, addr Sz
    mov eax, Sz.cx_
    add eax, SLN_INFO_MARGIN
    mov dWCnt, eax
  .endif

  ;Not enough space beside the name: leave out the external symbol, the count, "active", the dot
  .while TRUE
    mov eax, Rct.right
    sub eax, SLN_INFO_MARGIN
    sub eax, dWExt
    sub eax, dWDot
    sub eax, dWAct
    sub eax, dWCnt
    sub eax, 2                                          ;Left edge of the information background
    sub eax, TxtRct.right
    .break .if SDWORD ptr eax >= 0                      ;The name fits
    .if dExt != FALSE
      mov dExt, FALSE
      mov dWExt, 0
    .elseif dCount != -1
      mov dCount, -1
      mov dWCnt, 0
    .elseif dActive != FALSE
      mov dActive, FALSE
      mov dWAct, 0
    .elseif dDot != FALSE
      mov dDot, FALSE
      mov dWDot, 0
    .else
      .break
    .endif
  .endw

  .if dExt == FALSE && dDot == FALSE && dActive == FALSE && dCount == -1
    ;Nothing to show: cut a name that is wider than the tree with "..."
    mov eax, TxtRct.right
    sub eax, Rct.right
    .if SDWORD ptr eax > 0
      invoke SlnDrawEllipsis, xsi, xbx, addr TxtRct, Rct.right
    .endif
    ret
  .endif

  mov eax, Rct.right
  sub eax, SLN_INFO_MARGIN
  mov sdX, eax
  sub eax, dWExt
  sub eax, dWDot
  sub eax, dWAct
  sub eax, dWCnt
  mov sdLeft, eax

  ;Background behind the information (covers the end of a long name)
  mov eax, sdLeft
  sub eax, 2
  mov Box.left, eax
  m2m Box.right, Rct.right, eax
  m2m Box.top, Rct.top, eax
  m2m Box.bottom, Rct.bottom, eax
  invoke CreateSolidBrush, [xsi].$Obj(SolutionManager).BackColor
  mov hBrush, xax
  invoke FillRect, hDC, addr Box, hBrush
  invoke DeleteObject, hBrush
  mov dPrvMode, $32($invoke(SetBkMode, hDC, TRANSPARENT))
  mov dPrvColor, $32($invoke(GetTextColor, hDC))

  ;External application symbol (Shell execute items)
  .if dExt != FALSE
    mov eax, sdX
    sub eax, dExtSize
    mov Box.left, eax
    mov ecx, dExtSize
    shr ecx, 1
    mov eax, dMid
    sub eax, ecx
    mov Box.top, eax
    ;Faint: halfway between the dim color and the background
    mov eax, dDim
    mov ecx, [xsi].$Obj(SolutionManager).BackColor
    and eax, 00FEFEFEh
    and ecx, 00FEFEFEh
    add eax, ecx
    shr eax, 1
    invoke SlnExtDraw, hDC, Box.left, Box.top, eax, dExtSize
    mov eax, dWExt
    sub sdX, eax
  .endif

  ;Dot: "not saved" change color of the template, ring in the dim color (antialiased)
  .if dDot != FALSE
    mov eax, sdX
    sub eax, dDotSize
    mov Box.left, eax
    mov ecx, dDotSize
    shr ecx, 1
    mov eax, dMid
    sub eax, ecx
    mov Box.top, eax
    invoke DrawRingDot, hDC, Box.left, Box.top, dDotSize, dDotColor, dDim
    mov eax, dWDot
    sub sdX, eax
  .endif

  ;"active" badge: the colors of the selected item of the active Editor file
  .if dActive != FALSE
    mov eax, sdX
    mov Box.right, eax
    sub eax, SzAct.cx_
    sub eax, 2*SLN_BADGE_PAD
    mov Box.left, eax
    mov eax, dMid
    mov ecx, SzAct.cy
    shr ecx, 1
    sub eax, ecx
    dec eax                                             ;1 pixel for the border above
    mov Box.top, eax
    add eax, SzAct.cy
    add eax, 2                                          ;and below the text
    mov Box.bottom, eax
    ;Rounded frame in the text color, filled with the selection background (antialiased)
    invoke SlnBadgeDraw, hDC, addr Box
    invoke SetTextColor, hDC, dSlnBadgeText
    mov eax, Box.left
    add eax, SLN_BADGE_PAD
    mov sdTx, eax
    mov eax, Box.top
    inc eax                                             ;Below the border
    mov Box.top, eax
    invoke TextOut, hDC, sdTx, Box.top, offset SlnBadgeText, SLN_BADGE_LEN
    mov eax, SzAct.cx_
    add eax, 2*SLN_BADGE_PAD + SLN_INFO_MARGIN
    sub sdX, eax
  .endif

  ;Count
  .if dCount != -1
    invoke SetTextColor, hDC, dDim
    mov eax, sdX
    sub eax, Sz.cx_
    mov ecx, dMid
    mov edx, Sz.cy
    shr edx, 1
    sub ecx, edx
    mov Box.left, eax
    mov Box.top, ecx
    invoke TextOut, hDC, Box.left, Box.top, addr cNum, dNumLen
  .endif

  invoke SetTextColor, hDC, dPrvColor
  invoke SetBkMode, hDC, dPrvMode
  ret
SlnDrawInfo endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnUpdateDirtyMarks
; Purpose:    Redraw the solution and project items whose unsaved state changed since they were
;             drawn (PRF_SHOWN_DIRTY), so that their dot appears or disappears.
; Arguments:  Arg1: -> SolutionManager.
; Return:     Nothing.

SlnUpdateDirtyMarks proc uses xbx xdi xsi pSlnMgr:POINTER
  local hItem:HTREEITEM, Rct:RECT, dDirty:DWORD

  mov xsi, pSlnMgr
  .ifBitSet [xsi].$Obj(SolutionManager).dFlags, SMF_EMPTY
    ret
  .endif
  invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
  mov hItem, xax
  mov ebx, TRUE                                         ;First: the solution item
  .while hItem != 0
    OCall xsi::SolutionManager.GetItemData, hItem
    mov xdi, xax
    .if xdi != NULL
      .if [xdi].PROJECTITEM.dType == PIT_PROJECT || [xdi].PROJECTITEM.dType == PIT_SOLUTION
        invoke SlnItemIsDirty, xsi, xdi
        mov dDirty, eax
        xor ecx, ecx
        .ifBitSet [xdi].PROJECTITEM.dItemFlags, PRF_SHOWN_DIRTY
          inc ecx
        .endif
        .if ecx != dDirty
          .if dDirty != FALSE
            BitSet [xdi].PROJECTITEM.dItemFlags, PRF_SHOWN_DIRTY
          .else
            BitClr [xdi].PROJECTITEM.dItemFlags, PRF_SHOWN_DIRTY
          .endif
          mov xax, hItem
          mov POINTER ptr Rct, xax                      ;TVM_GETITEMRECT: HTREEITEM in the RECT
          invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETITEMRECT, FALSE, addr Rct
          .if eax != FALSE
            invoke InvalidateRect, [xsi].$Obj(SolutionManager).TView.hWnd, addr Rct, TRUE
          .endif
        .endif
      .endif
    .endif
    .if ebx != FALSE
      xor ebx, ebx
      invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_CHILD, hItem
    .else
      invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_NEXT, hItem
    .endif
    mov hItem, xax
  .endw
  ret
SlnUpdateDirtyMarks endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnScopeOf
; Purpose:    Get the owner of an item: its project or, for the groups of the solution and their
;             files, the solution item. Relative file names refer to the directory of this owner.
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: HTREEITEM.
; Return:     xax = Project or solution HTREEITEM or 0.

SlnScopeOf proc uses xbx xsi pSlnMgr:POINTER, hItem:HTREEITEM
  mov xsi, pSlnMgr
  mov xbx, hItem
  .while xbx != 0
    OCall xsi::SolutionManager.GetItemData, xbx
    .if xax != NULL
      .break .if [xax].PROJECTITEM.dType == PIT_PROJECT || [xax].PROJECTITEM.dType == PIT_SOLUTION
    .endif
    invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_PARENT, xbx
    mov xbx, xax
  .endw
  mov xax, xbx
  ret
SlnScopeOf endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnFirstProject
; Purpose:    Get the first project of the solution (the groups of the solution come before).
; Arguments:  Arg1: -> SolutionManager.
; Return:     xax = Project HTREEITEM or 0.

SlnFirstProject proc uses xbx xsi pSlnMgr:POINTER
  mov xsi, pSlnMgr
  invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
  .if xax != 0
    invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_CHILD, xax
    .while xax != 0
      mov xbx, xax
      invoke SlnIsProject, xsi, xbx
      .if eax != FALSE
        mov xax, xbx
        ret
      .endif
      invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_NEXT, xbx
    .endw
  .endif
  xor eax, eax
  ret
SlnFirstProject endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnLastGroup
; Purpose:    Get the insertion point after the groups of the solution: new solution groups and
;             projects moved to the top are inserted after it.
; Arguments:  Arg1: -> SolutionManager.
; Return:     xax = Last solution group HTREEITEM or TVI_FIRST if the solution has no groups.

SlnLastGroup proc uses xbx xdi xsi pSlnMgr:POINTER
  mov xsi, pSlnMgr
  mov xdi, TVI_FIRST
  invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
  .if xax != 0
    invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_CHILD, xax
    .while xax != 0
      mov xbx, xax
      OCall xsi::SolutionManager.GetItemData, xbx
      .if xax != NULL
        .if [xax].PROJECTITEM.dType == PIT_GROUP
          mov xdi, xbx
        .endif
      .endif
      invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_NEXT, xbx
    .endw
  .endif
  mov xax, xdi
  ret
SlnLastGroup endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnAddDefaultGroups
; Purpose:    Add the default groups of a new solution ([SolutionGroups] of ADE.ini: 0=..., 1=...).
; Arguments:  Arg1: -> SolutionManager.
; Return:     Nothing.

SlnAddDefaultGroups proc uses xbx xdi xsi pSlnMgr:POINTER
  local hRoot:HTREEITEM, dIndex:DWORD, cKey[16]:CHR, cName[256]:CHR, pIniFile:PSTRING

  mov xsi, pSlnMgr
  mov xax, [xsi].$Obj(SolutionManager).pOwner
  m2m pIniFile, [xax].$Obj(Application).pIniFile, xcx
  .if pIniFile == NULL
    ret
  .endif
  invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
  .if xax == 0
    ret
  .endif
  mov hRoot, xax
  mov xbx, TVI_FIRST
  mov dIndex, 0
  .while dIndex < 100
    lea xdi, cKey
    WriteF xdi, "¦UD", dIndex
    invoke GetPrivateProfileString, $OfsCStr("SolutionGroups"), addr cKey, NULL, \
                                    addr cName, lengthof cName, pIniFile
    .break .if eax == 0
    OCall xsi::SolutionManager.ProjItemInsert, hRoot, xbx, addr cName, NULL, PIT_GROUP, \
                                               ICON_INDEX_GROUP_CLOSE, 0
    .break .if xax == 0
    mov xbx, xax                                        ;Next one after it
    inc dIndex
  .endw
  BitSet [xsi].$Obj(SolutionManager).dFlags, SMF_LOCK_DIRTY
  invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_EXPAND, TVE_EXPAND, hRoot
  BitClr [xsi].$Obj(SolutionManager).dFlags, SMF_LOCK_DIRTY
  ret
SlnAddDefaultGroups endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnSaveDirtyEditor
; Purpose:    EnumChildWindows callback: save a changed Editor that has a file name (no question).
; Arguments:  Arg1: Window HANDLE.
;             Arg2: Not used.
; Return:     eax = TRUE to continue the enumeration.

SlnSaveDirtyEditor proc uses xbx hWnd:HWND, lParam:LPARAM
  ANNOTATION use:lParam

  invoke SendMessage, hWnd, WM_GETOBJECTINSTANCE, 0, 0
  .if xax != NULL
    mov xbx, xax
    invoke GetObjectID, xbx
    .if eax == ADE_EditorID
      .ifBitSet [xbx].$Obj(Editor).dFlags, EDF_DIRTY
        .ifBitClr [xbx].$Obj(Editor).dFlags, EDF_NEW_FILE
          OCall xbx::Editor.SaveTo, [xbx].$Obj(Editor).pFullFileName
        .endif
      .endif
    .endif
  .endif
  mov eax, TRUE
  ret
SlnSaveDirtyEditor endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnAskReplace
; Purpose:    Ask if an item that is already present should be replaced. The message names the item,
;             its group and its project (or the solution), each in single quotes:
;               'File.inc' is already part of the group 'Sources' of the project 'Test'.
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: HTREEITEM of the existing item.
;             Arg3: Buttons (MB_YESNO or MB_YESNOCANCEL).
; Return:     eax = MessageBox result.

SlnCatStr macro pStr:req
  invoke MStrCatStr, xbx, pStr
  .if xax != NULL
    mov xbx, xax                                        ;On failure xbx is still valid
  .endif
endm

SlnAskReplace proc uses xbx xdi xsi pSlnMgr:POINTER, hExisting:HTREEITEM, dButtons:DWORD
  local pName:PSTRING, pGroup:PSTRING, pScope:PSTRING, dIsSln:DWORD, pMsg:POINTER

  mov xsi, pSlnMgr
  c2m pName, $OfsCStr("?"), xax                       ;Never NULL for MStrCatStr
  m2z pGroup
  c2m pScope, $OfsCStr("?"), xax
  mov dIsSln, FALSE
  OCall xsi::SolutionManager.GetItemData, hExisting
  .if xax != NULL && [xax].PROJECTITEM.pDispName != NULL
    m2m pName, [xax].PROJECTITEM.pDispName, xcx
  .endif
  ;Group (if the item is not directly below its project)
  invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_PARENT, hExisting
  .if xax != 0
    OCall xsi::SolutionManager.GetItemData, xax
    .if xax != NULL && [xax].PROJECTITEM.dType == PIT_GROUP && [xax].PROJECTITEM.pDispName != NULL
      m2m pGroup, [xax].PROJECTITEM.pDispName, xcx
    .endif
  .endif
  ;Project or solution
  invoke SlnScopeOf, xsi, hExisting
  .if xax != 0
    OCall xsi::SolutionManager.GetItemData, xax
    .if xax != NULL
      .if [xax].PROJECTITEM.pDispName != NULL
        m2m pScope, [xax].PROJECTITEM.pDispName, xcx
      .endif
      .if [xax].PROJECTITEM.dType == PIT_SOLUTION
        mov dIsSln, TRUE
      .endif
    .endif
  .endif

  ;'Name' is already part of the group 'Group' of the project/solution 'Scope'
  .if pGroup != NULL
    mov pMsg, MSG_ITEM_IN_GROUP_PROJ
    .if dIsSln != FALSE
      mov pMsg, MSG_ITEM_IN_GROUP_SLN
    .endif
    or dButtons, MB_ICONWARNING
    invoke AppMsgBoxF, [xsi].$Obj(SolutionManager).hWnd, dButtons, pMsg, pName, pGroup, pScope
  .else
    mov pMsg, MSG_ITEM_IN_PROJ
    .if dIsSln != FALSE
      mov pMsg, MSG_ITEM_IN_SLN
    .endif
    or dButtons, MB_ICONWARNING
    invoke AppMsgBoxF, [xsi].$Obj(SolutionManager).hWnd, dButtons, pMsg, pName, pScope, NULL
  .endif
  ret
SlnAskReplace endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnAskDuplicate
; Purpose:    <CTRL>+Drop inside the same project (or the solution): ask if the item is duplicated
;             or if the original is replaced (moved).
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: Dragged HTREEITEM.
;             Arg3: Project or solution HTREEITEM.
; Return:     eax = IDYES (duplicate), IDNO (move) or IDCANCEL.

SlnAskDuplicate proc uses xsi pSlnMgr:POINTER, hItem:HTREEITEM, hScope:HTREEITEM
  local pName:PSTRING, pScope:PSTRING

  mov xsi, pSlnMgr
  c2m pName, $OfsCStr("?"), xax
  c2m pScope, $OfsCStr("?"), xax
  OCall xsi::SolutionManager.GetItemData, hItem
  .if xax != NULL && [xax].PROJECTITEM.pDispName != NULL
    m2m pName, [xax].PROJECTITEM.pDispName, xcx
  .endif
  OCall xsi::SolutionManager.GetItemData, hScope
  .if xax != NULL && [xax].PROJECTITEM.pDispName != NULL
    m2m pScope, [xax].PROJECTITEM.pDispName, xcx
  .endif
  invoke AppMsgBoxF, [xsi].$Obj(SolutionManager).hWnd, MB_YESNOCANCEL or MB_ICONQUESTION, \
                     MSG_DUPLICATE_ITEM, pName, pScope, NULL
  ret
SlnAskDuplicate endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnCmdIcon
; Purpose:    Show the associated icon of the file of a command item (Shell execute), like Explorer
;             does. The icons are added once per file to the image list of the tree. If the file
;             is not found, the command icon stays.
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: Command HTREEITEM.
; Return:     Nothing.

SLN_ICON_CACHE      equ   128

.data?
SlnIconNames        PSTRING   SLN_ICON_CACHE dup(?)     ;Expanded full file names
SlnIconIndex        DWORD     SLN_ICON_CACHE dup(?)     ;Their index in the image list
dSlnIconCount       DWORD     ?

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnCmdProgram
; Purpose:    Reduce a command to its program, without the arguments (in place). The program is
;             either quoted ("C:\Program Files\x.exe" ...), or the whole command if it is an
;             existing file, or the shortest part up to a blank that is an existing file (unquoted
;             path with blanks), otherwise the part up to the first blank (e.g. found via PATH).
; Arguments:  Arg1: -> Command (environment variables already expanded).
; Return:     Nothing.

SlnCmdProgram proc uses xbx xdi xsi pCmd:PSTRING
  mov xsi, pCmd
  mov xdi, xsi
  .while CHR ptr [xdi] == " "
    add xdi, sizeof(CHR)
  .endw

  .if CHR ptr [xdi] == '"'
    ;Quoted program
    add xdi, sizeof(CHR)
    mov xbx, xdi
    .while CHR ptr [xbx] != 0 && CHR ptr [xbx] != '"'
      add xbx, sizeof(CHR)
    .endw
    mov CHR ptr [xbx], 0
    jmp @@Shift
  .endif

  invoke FileExist, xdi                                 ;No arguments at all
  .if eax != FALSE
    jmp @@Shift
  .endif

  ;Unquoted path with blanks: the first part up to a blank that is an existing file
  mov xbx, xdi
  .while CHR ptr [xbx] != 0
    .if CHR ptr [xbx] == " "
      mov CHR ptr [xbx], 0
      invoke FileExist, xdi
      .if eax != FALSE
        jmp @@Shift                                     ;Terminated here
      .endif
      mov CHR ptr [xbx], " "
    .endif
    add xbx, sizeof(CHR)
  .endw

  ;Not found: up to the first blank
  mov xbx, xdi
  .while CHR ptr [xbx] != 0 && CHR ptr [xbx] != " "
    add xbx, sizeof(CHR)
  .endw
  mov CHR ptr [xbx], 0

@@Shift:
  .if xdi != xsi                                        ;Program to the beginning of the buffer
    invoke StrSize, xdi
    invoke MemShift, xsi, xdi, eax
  .endif
  ret
SlnCmdProgram endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnFileIcon
; Purpose:    Get the associated icon of a file in a size. The system image list that is at least
;             as large is used (16, 32 or 48 px), so the icon stays sharp when the image list of the
;             tree scales it.
; Arguments:  Arg1: -> Full file name.
;             Arg2: Icon size [px].
; Return:     xax = HICON (to be destroyed) or 0.

SlnFileIcon proc pFileName:PSTRING, dSize:DWORD
  local SFI:SHFILEINFO, pIL:POINTER, dShil:DWORD, hIcon:HICON

  invoke MemZero, addr SFI, sizeof(SHFILEINFO)
  .if dSize <= 16
    invoke SHGetFileInfo, pFileName, 0, addr SFI, sizeof(SHFILEINFO), SHGFI_ICON or SHGFI_SMALLICON
    .if eax != 0
      mov xax, SFI.hIcon
      ret
    .endif
    xor eax, eax
    ret
  .endif
  ;Index in the system image list, then the icon of the matching size
  invoke SHGetFileInfo, pFileName, 0, addr SFI, sizeof(SHFILEINFO), SHGFI_SYSICONINDEX
  .if eax == 0
    xor eax, eax
    ret
  .endif
  mov dShil, SHIL_LARGE                                 ;32 px
  .if dSize > 32
    mov dShil, SHIL_EXTRALARGE                          ;48 px
  .endif
  mov pIL, NULL
  invoke SHGetImageList, dShil, offset IID_ADE_IImageList, addr pIL
  .if eax != S_OK || pIL == NULL
    xor eax, eax
    ret
  .endif
  ;The IImageList pointer can be used as HIMAGELIST
  invoke ImageList_GetIcon, pIL, SFI.iIcon, ILD_TRANSPARENT
  mov hIcon, xax
  ICall pIL::IUnknown.Release
  mov xax, hIcon
  ret
SlnFileIcon endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnIconListBuild
; Purpose:    Create the image list of the tree in a new icon size (zoom). The icons keep their
;             indices: the resource icons (ICON_INDEX_xxx), then the associated icons of the
;             commands (SlnCmdIcon cache). The old list is replaced and destroyed.
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: Icon size [px].
; Return:     eax = TRUE if the list was replaced.

.const
CStr szSlnIco0, "ICON_OPEN"
CStr szSlnIco1, "ICON_SAVE"
CStr szSlnIco2, "ICON_CLOSE"
CStr szSlnIco3, "ICON_FOLDER_CLOSE"
CStr szSlnIco4, "ICON_FOLDER_OPEN"
CStr szSlnIco5, "ICON_FILE_CODE"
CStr szSlnIco6, "ICON_FILE_CMD"
CStr szSlnIco7, "ICON_FILE_SCP"
CStr szSlnIco8, "ICON_SOLUTION"
CStr szSlnIco9, "ICON_PROJECT"
CStr szSlnIco10, "ICON_FILE_MISSING"
;Order of the image list (ICON_INDEX_xxx, SolutionManager.OnCreate)
SlnResIcons         POINTER   offset szSlnIco0, offset szSlnIco1, offset szSlnIco2, offset szSlnIco3
                    POINTER   offset szSlnIco4, offset szSlnIco5, offset szSlnIco6, offset szSlnIco7
                    POINTER   offset szSlnIco8, offset szSlnIco9, offset szSlnIco10
SLN_RES_ICONS       equ       11
.code

SlnIconListBuild proc uses xbx xdi xsi pSlnMgr:POINTER, dSize:DWORD
  local hNew:HIMAGELIST, hOld:HIMAGELIST, dOldCount:DWORD, dIndex:DWORD, hIcon:HICON

  mov xsi, pSlnMgr
  m2m hOld, [xsi].$Obj(SolutionManager).IconImageList.hImageList, xax
  invoke ImageList_GetImageCount, hOld
  mov dOldCount, eax
  invoke ImageList_Create, dSize, dSize, ILC_MASK or ILC_COLOR32, dOldCount, 8
  .if xax == 0
    xor eax, eax
    ret
  .endif
  mov hNew, xax

  mov dIndex, 0
  .while TRUE
    mov eax, dIndex
    .break .if eax >= dOldCount
    mov hIcon, 0
    mov eax, dIndex
    .if eax < SLN_RES_ICONS
      ;Resource icon: LoadImage takes the best size of the .ico file
      lea xcx, SlnResIcons
      mov xdx, [xcx + sizeof(POINTER)*xax]
      invoke LoadImage, hInstance, xdx, IMAGE_ICON, dSize, dSize, LR_DEFAULTCOLOR
      mov hIcon, xax
    .else
      ;Associated icon of a command (cache of SlnCmdIcon)
      xor ebx, ebx
      .while ebx < dSlnIconCount
        lea xcx, SlnIconIndex
        mov eax, [xcx + sizeof(DWORD)*xbx]
        .if eax == dIndex
          lea xcx, SlnIconNames
          mov xcx, [xcx + sizeof(POINTER)*xbx]
          invoke SlnFileIcon, xcx, dSize
          mov hIcon, xax
          .break
        .endif
        inc ebx
      .endw
    .endif
    .if hIcon == 0                                      ;Keeps the indices: standard command icon
      lea xdx, szSlnIco6                                ;ICON_FILE_CMD
      invoke LoadImage, hInstance, xdx, IMAGE_ICON, dSize, dSize, LR_DEFAULTCOLOR
      mov hIcon, xax
    .endif
    invoke ImageList_ReplaceIcon, hNew, -1, hIcon
    .if hIcon != 0
      invoke DestroyIcon, hIcon
    .endif
    inc dIndex
  .endw

  m2m [xsi].$Obj(SolutionManager).IconImageList.hImageList, hNew, xax
  m2m [xsi].$Obj(SolutionManager).dIconSize, dSize, eax
  ;The TreeView enlarges its indent for larger images, but never shrinks it again. Remember the
  ;  indent of the initial 16 px list and set it scaled to the icon size after each change.
  .if dSlnBaseIndent == 0
    invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETINDENT, 0, 0
    mov dSlnBaseIndent, eax
  .endif
  invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_SETIMAGELIST, TVSIL_NORMAL, hNew
  invoke MulDiv, dSlnBaseIndent, dSize, 16
  invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_SETINDENT, eax, 0
  invoke ImageList_Destroy, hOld
  mov eax, TRUE
  ret
SlnIconListBuild endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnIconSizeOf
; Purpose:    Icon size of the tree for a zoom factor and dAdeDpi: 16 px at 100% and 96 dpi, in
;             steps that the icon files and the system image lists provide (16, 20, 24, 32, 40,
;             48 px).
; Arguments:  Arg1: Zoom factor (ZOOM_FACTOR_INIT = 100%).
; Return:     eax = Icon size [px].

SlnIconSizeOf proc dFactor:DWORD
  invoke MulDiv, 16, dFactor, ZOOM_FACTOR_INIT
  invoke MulDiv, eax, dAdeDpi, ADE_DPI_DEFAULT
  .if eax >= 48
    mov eax, 48
  .elseif eax >= 40
    mov eax, 40
  .elseif eax >= 32
    mov eax, 32
  .elseif eax >= 24
    mov eax, 24
  .elseif eax >= 20
    mov eax, 20
  .else
    mov eax, 16
  .endif
  ret
SlnIconSizeOf endp

SlnCmdIcon proc uses xbx xdi xsi pSlnMgr:POINTER, hItem:HTREEITEM
  local SFI:SHFILEINFO, Item:TVITEM, dIndex:DWORD, pName:PSTRING
  local cExpanded[ADE_PATH_CHARS]:CHR, cFound[ADE_PATH_CHARS]:CHR

  mov xsi, pSlnMgr
  mov dIndex, ICON_INDEX_CMD
  OCall xsi::SolutionManager.GetItemFullFileName, hItem
  .if xax == NULL
    ret
  .endif
  mov pName, xax
  invoke ExpandEnvironmentStrings, pName, addr cExpanded, lengthof cExpanded ;%OBJASM_PATH%\...
  .if eax == 0 || eax > lengthof cExpanded
    invoke StrCopy, addr cExpanded, pName
  .endif
  invoke StrDispose, pName

  ;Only the program counts: its arguments ("notepad.exe $(FilePath)", "x.exe /all") made SHGetFileInfo
  ;  fail and the standard command icon was shown
  invoke SlnCmdProgram, addr cExpanded
  .if cExpanded == 0
    jmp @@Set                                           ;Empty command
  .endif
  ;A program without a path (e.g. "notepad.exe") is searched like ShellExecute does
  invoke StrLScan, addr cExpanded, "\"
  .if xax == NULL
    invoke SearchPath, NULL, addr cExpanded, $OfsCStr(".exe"), lengthof cFound, addr cFound, NULL
    .if eax != 0 && eax < lengthof cFound
      invoke StrCopy, addr cExpanded, addr cFound
    .endif
  .endif
  ;A program with a path that does not exist (moved folder): red cross. GetFileAttributes also
  ;  accepts a folder with a trailing "\" (FindFirstFile does not).
  invoke StrLScan, addr cExpanded, "\"
  .if xax != NULL
    invoke GetFileAttributes, addr cExpanded
    .if eax == INVALID_FILE_ATTRIBUTES
      mov dIndex, ICON_INDEX_MISSING
      jmp @@Set
    .endif
  .endif

  ;Already in the image list?
  lea xbx, SlnIconNames
  xor edi, edi
  .while edi < dSlnIconCount
    invoke StrIComp, POINTER ptr [xbx], addr cExpanded
    .if eax == 0
      lea xax, SlnIconIndex
      m2m dIndex, DWORD ptr [xax + sizeof(DWORD)*xdi], eax
      jmp @@Set
    .endif
    add xbx, sizeof(POINTER)
    inc edi
  .endw

  ;Associated icon of the file in the icon size of the tree (zoom)
  invoke SlnFileIcon, addr cExpanded, [xsi].$Obj(SolutionManager).dIconSize
  .if xax != 0
    mov SFI.hIcon, xax
    invoke ImageList_ReplaceIcon, [xsi].$Obj(SolutionManager).IconImageList.hImageList, -1, SFI.hIcon
    mov edi, eax
    invoke DestroyIcon, SFI.hIcon
    .if SDWORD ptr edi >= 0
      mov dIndex, edi
      mov eax, dSlnIconCount
      .if eax < SLN_ICON_CACHE
        inc dSlnIconCount
        mov edi, eax
        invoke StrNew, addr cExpanded
        lea xcx, SlnIconNames
        mov [xcx + sizeof(POINTER)*xdi], xax
        lea xcx, SlnIconIndex
        m2m DWORD ptr [xcx + sizeof(DWORD)*xdi], dIndex, eax
      .endif
    .endif
  .endif

@@Set:
  m2m Item.hItem, hItem, xax
  mov Item.mask_, TVIF_HANDLE or TVIF_IMAGE or TVIF_SELECTEDIMAGE
  mov eax, dIndex
  mov Item.iImage, eax
  mov Item.iSelectedImage, eax
  invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_SETITEM, 0, addr Item
  ret
SlnCmdIcon endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnItemTypeCheck
; Purpose:    Correct the type of a loaded item: a file item (PIT_FILE) that is neither a text file
;             type nor holds text (icon, bitmap, ...) becomes a command item (PIT_COMMAND), like
;             FileAdd creates it. The new type is stored the next time the project is saved.
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: HTREEITEM or 0.
; Return:     xax = HTREEITEM (Arg2).

SlnItemTypeCheck proc uses xbx xdi xsi pSlnMgr:POINTER, hItem:HTREEITEM
  .if hItem != 0
    mov xsi, pSlnMgr
    OCall xsi::SolutionManager.GetItemData, hItem
    .if xax != NULL
      mov xbx, xax
      .if [xbx].PROJECTITEM.dType == PIT_FILE
        OCall xsi::SolutionManager.GetItemFullFileName, hItem
        .if xax != NULL
          mov xdi, xax
          mov xax, [xsi].$Obj(SolutionManager).pOwner
          OCall [xax].$Obj(Application).FileTypes::FileTypeCollection.GetFileTypeInfo, xdi
          .if xax == NULL                               ;Neither a known nor a perceived text type
            invoke AdeIsBinaryFile, xdi
            .if eax != FALSE
              mov [xbx].PROJECTITEM.dType, PIT_COMMAND
              invoke SlnCmdIcon, xsi, hItem             ;Associated icon of the file
            .endif
          .endif
          invoke StrDispose, xdi
        .endif
      .endif
    .endif
  .endif
  mov xax, hItem
  ret
SlnItemTypeCheck endp

; --------------------------------------------------------------------------------------------------
; Command variables: the file name of any item may contain $(Name). Names are not case-sensitive.
;   Folders (also in files and scripts, e.g. "$(AdeDir)\Scripts\ADE_BuildEXE.lua"):
;     $(AdeDir)     Folder of ADE.exe
;     $(ObjAsmDir)  ObjAsm root folder (environment variable OBJASM_PATH)
;   Commands only (Shell execute):
;     $(FilePath)   Full file name of the active Editor
;     $(FileDir)    Its folder
;     $(FileName)   Its name with extension
;     $(FileBase)   Its name without extension
;     $(FileExt)    Its extension (".asm")
;     $(Line)       Caret line (1-based)
;     $(Column)     Caret column (1-based, TABs expanded as in the status bar)
;     $(SelText)    Selected text; line breaks, TABs and other control characters => blanks
;     $(Word)       Word at the caret
;     $(ItemPath)   Full file name of the item selected in the Solution Manager. If a command is
;                   selected (it was clicked to run it), the item selected before it is used.
;     $(ProjDir)    Folder of the active project (the one of the focused Editor, otherwise the one
;                   of the selected item)
;     $(ProjName)   Name of that project
;     $(SlnDir)     Folder of the solution
;     $(SlnName)    Name of the solution
;   $$ gives a "$". Unknown names and missing values are replaced with nothing. In commands, paths,
;   names and the selected text are put in quotes if they contain a blank and are not quoted.
;   Environment variables (%NAME%) are expanded as well.

SLNV_FILEPATH       equ   0
SLNV_FILEDIR        equ   1
SLNV_FILENAME       equ   2
SLNV_FILEBASE       equ   3
SLNV_FILEEXT        equ   4
SLNV_LINE           equ   5
SLNV_COLUMN         equ   6
SLNV_SELTEXT        equ   7
SLNV_WORD           equ   8
SLNV_ITEMPATH       equ   9
SLNV_PROJDIR        equ   10
SLNV_PROJNAME       equ   11
SLNV_SLNDIR         equ   12
SLNV_SLNNAME        equ   13
SLNV_ADEDIR         equ   14                            ;From here on: folders (SLNV_STATIC)
SLNV_OBJASMDIR      equ   15
SLNV_COUNT          equ   16

SLNV_STATIC         equ   0                             ;Only the folders, no quotes (file names)
SLNV_ALL            equ   1                             ;All variables, quotes (commands)

SLNV_NAME_MAX       equ   32                            ;Characters of a variable name
SLNV_VALUE_MAX      equ   4096                          ;Characters of a value

.const
CStr szSlnvFilePath,  "FilePath"
CStr szSlnvFileDir,   "FileDir"
CStr szSlnvFileName,  "FileName"
CStr szSlnvFileBase,  "FileBase"
CStr szSlnvFileExt,   "FileExt"
CStr szSlnvLine,      "Line"
CStr szSlnvColumn,    "Column"
CStr szSlnvSelText,   "SelText"
CStr szSlnvWord,      "Word"
CStr szSlnvItemPath,  "ItemPath"
CStr szSlnvProjDir,   "ProjDir"
CStr szSlnvProjName,  "ProjName"
CStr szSlnvSlnDir,    "SlnDir"
CStr szSlnvSlnName,   "SlnName"
CStr szSlnvAdeDir,    "AdeDir"
CStr szSlnvObjAsmDir, "ObjAsmDir"

SlnVarNames         POINTER   offset szSlnvFilePath, offset szSlnvFileDir, offset szSlnvFileName
                    POINTER   offset szSlnvFileBase, offset szSlnvFileExt, offset szSlnvLine
                    POINTER   offset szSlnvColumn, offset szSlnvSelText, offset szSlnvWord
                    POINTER   offset szSlnvItemPath, offset szSlnvProjDir, offset szSlnvProjName
                    POINTER   offset szSlnvSlnDir, offset szSlnvSlnName, offset szSlnvAdeDir
                    POINTER   offset szSlnvObjAsmDir
;Quoted in commands if the value contains a blank
SlnVarQuote         BYTE      1, 1, 1, 1, 0, 0, 0, 1, 0, 1, 1, 1, 1, 1, 1, 1

.data?
cSlnExpanded        CHR       4096 dup(?)               ;Command with the variables replaced
cSlnTemplate        CHR       4096 dup(?)               ;Parameters (SlnSplitCommand)
cSlnSelFile         CHR       ADE_PATH_CHARS dup(?)     ;$(ItemPath): last selected file
hSlnSelFile         HTREEITEM ?                         ;Its tree item
.code

ScriptLineRangeText proto :POINTER, :DWORD, :DWORD, :DWORD   ;ADE_ScriptProcs.inc ($(SelText))

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnSelFileSet
; Purpose:    Store the file of a tree item for $(ItemPath) (an item without a file, e.g. a group,
;             clears it).
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: HTREEITEM (can be 0).
; Return:     Nothing.

SlnSelFileSet proc uses xbx xdi pSlnMgr:POINTER, hItem:HTREEITEM
  m2m hSlnSelFile, hItem, xax
  mov cSlnSelFile, 0
  .if hItem != 0
    OCall pSlnMgr::SolutionManager.GetItemData, hItem
    .if xax != NULL
      .if [xax].PROJECTITEM.dType != PIT_GROUP          ;Groups: pFileName holds flags
        OCall pSlnMgr::SolutionManager.GetItemFullFileName, hItem
        .if xax != NULL
          mov xdi, xax
          invoke StrCCopy, offset cSlnSelFile, xdi, lengthof cSlnSelFile - 1
          invoke StrDispose, xdi
        .endif
      .endif
    .endif
  .endif
  ret
SlnSelFileSet endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnHasVars
; Purpose:    Check if a string contains "$(" or "$$".
; Arguments:  Arg1: -> String.
; Return:     eax = TRUE if found.

SlnHasVars proc pStr:PSTRING
  mov xax, pStr
  .if xax != NULL
    .while TRUE
      movzx ecx, CHR ptr [xax]
      .break .if ecx == 0
      .if ecx == "$"
        movzx ecx, CHR ptr [xax + sizeof(CHR)]
        .if ecx == "(" || ecx == "$"
          mov eax, TRUE
          ret
        .endif
      .endif
      add xax, sizeof(CHR)
    .endw
  .endif
  xor eax, eax
  ret
SlnHasVars endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnActiveEditor
; Purpose:    Get the active Editor (MDI child).
; Arguments:  Arg1: -> Application.
; Return:     xax -> Editor or NULL.

SlnActiveEditor proc uses xbx pApp:POINTER
  mov xax, pApp
  mov xcx, [xax].$Obj(Application).pClientWnd
  invoke SendMessage, [xcx].$Obj(ClientWnd).hWnd, WM_MDIGETACTIVE, 0, 0
  .if xax != 0
    invoke SendMessage, xax, WM_GETOBJECTINSTANCE, 0, 0
    .if xax != NULL
      mov xbx, xax
      invoke GetObjectID, xbx
      .if eax == ADE_EditorID
        mov xax, xbx
        ret
      .endif
    .endif
  .endif
  xor eax, eax
  ret
SlnActiveEditor endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnIsWordChar
; Purpose:    Check if a character belongs to a word ($(Word)): letters, digits, "_", "@", "$", "?".
; Arguments:  Arg1: Character.
; Return:     eax = TRUE or FALSE.

SlnIsWordChar proc dChar:DWORD
  mov ecx, dChar
  mov eax, TRUE
  .if (ecx >= "0" && ecx <= "9") || (ecx >= "A" && ecx <= "Z") || (ecx >= "a" && ecx <= "z")
    ret
  .endif
  .if ecx == "_" || ecx == "@" || ecx == "$" || ecx == "?"
    ret
  .endif
  xor eax, eax
  ret
SlnIsWordChar endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnVarValue
; Purpose:    Get the value of a command variable (SLNV_xxx).
; Arguments:  Arg1: -> Application.
;             Arg2: SLNV_xxx.
;             Arg3: -> Buffer.
;             Arg4: Buffer size in characters.
; Return:     Nothing. The buffer is empty if there is no value.

SlnVarValue proc uses xbx xdi xsi pApp:POINTER, dIndex:DWORD, pBuf:PSTRING, dChars:DWORD
  local cTmp[ADE_PATH_CHARS]:CHR, dLine:DWORD, dChar:DWORD, dMax:DWORD, hProj:HTREEITEM
  local pLineBuf:POINTER, dLineLen:DWORD, dBeg:DWORD, dEnd:DWORD, pSrc:POINTER

  mov xdi, pBuf
  mov CHR ptr [xdi], 0
  mov eax, dChars
  .if eax == 0
    ret
  .endif
  dec eax
  mov dMax, eax                                         ;Characters without the ZTC
  mov xsi, pApp
  mov cTmp, 0

  mov eax, dIndex
  .if eax <= SLNV_WORD
    ;Active Editor
    invoke SlnActiveEditor, xsi
    .if xax == NULL
      ret
    .endif
    mov xbx, xax                                        ;xbx -> Editor
    mov eax, dIndex
    .if eax <= SLNV_FILEEXT
      mov xax, [xbx].$Obj(Editor).pFullFileName
      .if xax == NULL
        ret
      .endif
      invoke StrCCopy, xdi, xax, dMax
      mov eax, dIndex
      .if eax == SLNV_FILEDIR
        invoke AdePathRemoveFileSpec, xdi
      .elseif eax == SLNV_FILENAME || eax == SLNV_FILEBASE || eax == SLNV_FILEEXT
        .if eax == SLNV_FILEEXT
          invoke PathFindExtension, xdi
        .else
          invoke PathFindFileName, xdi
        .endif
        mov pSrc, xax
        .if xax != xdi                                  ;Part to the beginning of the buffer
          invoke StrSize, pSrc
          invoke MemShift, xdi, pSrc, eax
        .endif
        .if dIndex == SLNV_FILEBASE
          invoke PathFindExtension, xdi
          mov CHR ptr [xax], 0
        .endif
      .endif

    .elseif eax == SLNV_LINE || eax == SLNV_COLUMN || eax == SLNV_WORD
      mov xcx, [xbx].$Obj(Editor).pFocusedView
      .if xcx == NULL
        ret
      .endif
      m2m dLine, [xcx].$Obj(EditorView).CaretLocation.dLineIndex, eax
      m2m dChar, [xcx].$Obj(EditorView).CaretLocation.dCharIndex, eax
      .if dIndex == SLNV_LINE
        mov eax, dLine
        inc eax
        invoke wsprintf, xdi, $OfsCStr("%u"), eax
      .elseif dIndex == SLNV_COLUMN
        invoke HorzIndex2Pos, xbx, dChar, dLine         ;Column as in the status bar
        inc eax
        invoke wsprintf, xdi, $OfsCStr("%u"), eax
      .else
        ;Word at the caret: word characters left and right of it
        mov eax, dLine
        .if eax >= [xbx].$Obj(Editor).Lines.dCount
          ret
        .endif
        OCall [xbx].$Obj(Editor).Lines::Collection.ItemAt, dLine
        .if xax == NULL
          ret
        .endif
        m2m pLineBuf, [xax].$Obj(EditorLine).pBuffer, xcx
        m2m dLineLen, [xax].$Obj(EditorLine).dLength, ecx
        .if pLineBuf == NULL
          ret
        .endif
        mov eax, dChar
        .if eax > dLineLen
          mov eax, dLineLen
        .endif
        mov dBeg, eax
        mov dEnd, eax
        .while dBeg != 0
          mov eax, dBeg
          dec eax
          mov xcx, pLineBuf
          movzx eax, CHR ptr [xcx + sizeof(CHR)*xax]
          invoke SlnIsWordChar, eax
          .break .if eax == FALSE
          dec dBeg
        .endw
        .while TRUE
          mov eax, dEnd
          .break .if eax >= dLineLen
          mov xcx, pLineBuf
          movzx eax, CHR ptr [xcx + sizeof(CHR)*xax]
          invoke SlnIsWordChar, eax
          .break .if eax == FALSE
          inc dEnd
        .endw
        mov eax, dEnd
        sub eax, dBeg
        .if eax > dMax
          mov eax, dMax
        .endif
        .if eax != 0
          mov ecx, dBeg
          mov xdx, pLineBuf
          lea xdx, [xdx + sizeof(CHR)*xcx]
          mov pSrc, xdx
          mov dEnd, eax
          shl eax, 1                                    ;Bytes (CHR = WORD)
          invoke MemClone, xdi, pSrc, eax
          mov eax, dEnd
          mov CHR ptr [xdi + sizeof(CHR)*xax], 0
        .endif
      .endif

    .else                                               ;SLNV_SELTEXT
      mov xcx, [xbx].$Obj(Editor).SelectionRange.pBegSelInfo
      mov xdx, [xbx].$Obj(Editor).SelectionRange.pEndSelInfo
      .if xcx != NULL && xdx != NULL
        m2m dLine, [xcx].LOCATION.dLineIndex, eax
        m2m dChar, [xdx].LOCATION.dLineIndex, eax
        invoke ScriptLineRangeText, xbx, dLine, dChar, TRUE
        .if xax != NULL
          mov pSrc, xax
          .while CHRW ptr [xax] != 0                    ;Control characters => blanks
            .if CHRW ptr [xax] < " "
              mov CHRW ptr [xax], " "
            .endif
            add xax, sizeof(CHRW)
          .endw
          invoke StrCCopy, xdi, pSrc, dMax
          MemFree pSrc
        .endif
      .endif
    .endif

  .elseif eax == SLNV_ITEMPATH
    invoke StrCCopy, xdi, offset cSlnSelFile, dMax

  .elseif eax == SLNV_PROJDIR || eax == SLNV_PROJNAME
    lea xbx, [xsi].$Obj(Application).SlnMgr             ;xbx -> SolutionManager
    m2m hProj, hSlnActiveProj, xax
    .if xax == 0 && hSlnSelFile != 0
      OCall xbx::SolutionManager.GetProjectOf, hSlnSelFile
      mov hProj, xax
    .endif
    .if hProj == 0
      ret
    .endif
    .if dIndex == SLNV_PROJDIR
      OCall xbx::SolutionManager.GetProjectBaseDir, hProj, addr cTmp
      invoke StrCCopy, xdi, addr cTmp, dMax
    .else
      OCall xbx::SolutionManager.GetItemData, hProj
      .if xax != NULL && [xax].PROJECTITEM.pDispName != NULL
        invoke StrCCopy, xdi, [xax].PROJECTITEM.pDispName, dMax
      .endif
    .endif

  .elseif eax == SLNV_SLNDIR || eax == SLNV_SLNNAME
    lea xbx, [xsi].$Obj(Application).SlnMgr
    invoke SendMessage, [xbx].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
    .if xax == 0
      ret
    .endif
    OCall xbx::SolutionManager.GetItemData, xax
    .if xax == NULL || [xax].PROJECTITEM.dType != PIT_SOLUTION
      ret
    .endif
    mov xbx, xax                                        ;xbx -> PROJECTITEM of the solution
    .if dIndex == SLNV_SLNDIR
      .if [xbx].PROJECTITEM.pFileName != NULL
        invoke GetFullPathName, [xbx].PROJECTITEM.pFileName, lengthof cTmp, addr cTmp, NULL
        .if eax != 0 && eax < lengthof cTmp
          invoke AdePathRemoveFileSpec, addr cTmp
          invoke StrCCopy, xdi, addr cTmp, dMax
        .endif
      .endif
    .else
      .if [xbx].PROJECTITEM.pDispName != NULL
        invoke StrCCopy, xdi, [xbx].PROJECTITEM.pDispName, dMax
      .endif
    .endif

  .elseif eax == SLNV_ADEDIR
    invoke GetModuleFileName, NULL, addr cTmp, lengthof cTmp
    .if eax != 0 && eax < lengthof cTmp
      invoke AdePathRemoveFileSpec, addr cTmp
      invoke StrCCopy, xdi, addr cTmp, dMax
    .endif

  .elseif eax == SLNV_OBJASMDIR
    invoke GetEnvironmentVariable, $OfsCStr("OBJASM_PATH"), addr cTmp, lengthof cTmp
    .if eax != 0 && eax < lengthof cTmp
      invoke StrCCopy, xdi, addr cTmp, dMax
      invoke StrLength, xdi
      .if eax > 3                                       ;No trailing "\" (but keep "D:\")
        dec eax
        .if CHR ptr [xdi + sizeof(CHR)*xax] == "\"
          mov CHR ptr [xdi + sizeof(CHR)*xax], 0
        .endif
      .endif
    .endif
  .endif
  ret
SlnVarValue endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnExpandVars
; Purpose:    Replace the $(Name) variables of a string (see above).
; Arguments:  Arg1: -> Application.
;             Arg2: -> Source string.
;             Arg3: -> Destination.
;             Arg4: Destination size in characters.
;             Arg5: SLNV_STATIC (folders only, others are kept; no quotes) or SLNV_ALL.
; Return:     Nothing.

SlnExpandVars proc uses xbx xdi xsi pApp:POINTER, pSrc:PSTRING, pDest:PSTRING, dChars:DWORD, \
                                  dMode:DWORD
  local cName[SLNV_NAME_MAX]:CHR, cValue[SLNV_VALUE_MAX]:CHR, pEnd:POINTER, pClose:POINTER
  local dIndex:DWORD, dQuote:DWORD, dFound:DWORD, dNameLen:DWORD

  mov xsi, pSrc
  mov xdi, pDest
  mov eax, dChars
  dec eax
  lea xax, [xdi + sizeof(CHR)*xax]
  mov pEnd, xax
  .while TRUE
    movzx eax, CHR ptr [xsi]
    .break .if eax == 0
    .if eax == "$"
      movzx ecx, CHR ptr [xsi + sizeof(CHR)]
      .if ecx == "$" && dMode == SLNV_ALL
        .break .if xdi >= pEnd
        mov CHR ptr [xdi], "$"                          ;$$ => $
        add xdi, sizeof(CHR)
        add xsi, 2*sizeof(CHR)
        .continue
      .endif
      .if ecx == "("
        ;Name up to ")"
        lea xbx, [xsi + 2*sizeof(CHR)]
        xor ecx, ecx
        .while TRUE
          movzx eax, CHR ptr [xbx + sizeof(CHR)*xcx]
          .break .if eax == 0 || eax == ")"
          inc ecx
        .endw
        .if eax == ")" && ecx < SLNV_NAME_MAX
          lea xax, [xbx + sizeof(CHR)*xcx]
          mov pClose, xax
          mov dNameLen, ecx
          invoke StrCCopy, addr cName, xbx, dNameLen
          ;Look it up
          mov dFound, FALSE
          mov dIndex, 0
          .while dIndex < SLNV_COUNT
            mov eax, dIndex
            lea xcx, SlnVarNames
            mov xdx, [xcx + sizeof(POINTER)*xax]
            invoke StrIComp, addr cName, xdx
            .if eax == 0
              mov dFound, TRUE
              .break
            .endif
            inc dIndex
          .endw
          .if dFound == FALSE || dIndex >= SLNV_ADEDIR || dMode == SLNV_ALL
            mov cValue, 0
            .if dFound != FALSE
              .if dMode == SLNV_STATIC && dIndex < SLNV_ADEDIR
                jmp @@Copy                              ;Kept for the command (SLNV_ALL)
              .endif
              invoke SlnVarValue, pApp, dIndex, addr cValue, lengthof cValue
            .elseif dMode == SLNV_STATIC
              jmp @@Copy                                ;Unknown names: kept until the command runs
            .endif
            ;Quotes: value with a blank in a command, not already quoted by the user
            mov dQuote, FALSE
            .if dMode == SLNV_ALL && dFound != FALSE && cValue != 0
              mov eax, dIndex
              lea xcx, SlnVarQuote
              .if BYTE ptr [xcx + xax] != 0
                mov xax, pDest
                .if xdi == xax || CHR ptr [xdi - sizeof(CHR)] != '"'
                  invoke StrLScan, addr cValue, " "
                  .if xax != NULL
                    mov dQuote, TRUE
                  .endif
                .endif
              .endif
            .endif
            .if dQuote != FALSE && xdi < pEnd
              mov CHR ptr [xdi], '"'
              add xdi, sizeof(CHR)
            .endif
            lea xbx, cValue
            .while CHR ptr [xbx] != 0 && xdi < pEnd
              mov ax, [xbx]
              mov [xdi], ax
              add xbx, sizeof(CHR)
              add xdi, sizeof(CHR)
            .endw
            .if dQuote != FALSE && xdi < pEnd
              mov CHR ptr [xdi], '"'
              add xdi, sizeof(CHR)
            .endif
            mov xsi, pClose
            add xsi, sizeof(CHR)                        ;Behind ")"
            .continue
          .endif
        .endif
      .endif
    .endif
@@Copy:
    .break .if xdi >= pEnd
    mov ax, [xsi]
    mov [xdi], ax
    add xdi, sizeof(CHR)
    add xsi, sizeof(CHR)
  .endw
  mov CHR ptr [xdi], 0
  ret
SlnExpandVars endp

; --------------------------------------------------------------------------------------------------
; Path variables of the ADE files (.adeprj, .adesln, .adewsp)
; Absolute paths are stored with a variable for the start of the path: $(AdeDir), $(ObjAsmDir) or
; one of the environment variables below. The longest matching value wins. Relative paths (.\x)
; are not changed. Reading expands them again (AdePathExpand).
; $(AdeDir) is only used for the own subfolders of ADE (ApvAdeSubs: scripts, ResEd, ...). They
; follow the running ADE.exe. Other files in its folder (e.g. the ADE sources) get $(ObjAsmDir).

.const
CStr szApvAdeDir,       "$(AdeDir)"
CStr szApvObjAsmDir,    "$(ObjAsmDir)"
CStr szApvObjAsmEnv,    "OBJASM_PATH"
CStr szApvPF,           "ProgramFiles"
CStr szApvPF86,         "ProgramFiles(x86)"
CStr szApvSysRoot,      "SystemRoot"
CStr szApvWinDir,       "windir"
CStr szApvUser,         "USERPROFILE"
CStr szApvAppData,      "APPDATA"
CStr szApvLocal,        "LOCALAPPDATA"
CStr szApvTemp,         "TEMP"
ApvEnvNames         POINTER   offset szApvPF, offset szApvPF86, offset szApvSysRoot, \
                              offset szApvWinDir, offset szApvUser, offset szApvAppData, \
                              offset szApvLocal, offset szApvTemp
APV_ENV_COUNT       equ   8
CStr szApvSubScripts,   "Scripts"
CStr szApvSubResEd,     "ResEd"
CStr szApvSubApi,       "API"
CStr szApvSubDocs,      "Docs"
ApvAdeSubs          POINTER   offset szApvSubScripts, offset szApvSubResEd, offset szApvSubApi, \
                              offset szApvSubDocs
APV_SUB_COUNT       equ   4
.code

; --------------------------------------------------------------------------------------------------
; Procedure:  ApvIsAdeSub
; Purpose:    Check if a path below the ADE folder is in one of its own subfolders (ApvAdeSubs).
; Arguments:  Arg1: -> Rest of the path after "<AdeDir>\".
; Return:     eax = TRUE if it is an own subfolder of ADE.

ApvIsAdeSub proc uses xbx xdi pRest:PSTRING
  local dLen:DWORD

  xor edi, edi
  .while edi < APV_SUB_COUNT
    lea xcx, ApvAdeSubs
    mov xbx, [xcx + sizeof(POINTER)*xdi]
    invoke StrLength, xbx
    mov dLen, eax                                       ;No register as invoke argument
    invoke StrCmpNI, pRest, xbx, dLen
    .if eax == 0
      mov eax, dLen
      mov xcx, pRest
      movzx eax, CHR ptr [xcx + sizeof(CHR)*xax]
      .if eax == "\" || eax == 0 || eax == '"' || eax == " "
        mov eax, TRUE
        ret
      .endif
    .endif
    inc edi
  .endw
  xor eax, eax
  ret
ApvIsAdeSub endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ApvTrim
; Purpose:    Remove a trailing "\" of a folder (but keep "D:\").
; Arguments:  Arg1: -> Folder.
; Return:     Nothing.

ApvTrim proc pDir:PSTRING
  invoke StrLength, pDir
  .if eax > 3
    dec eax
    mov xcx, pDir
    .if CHR ptr [xcx + sizeof(CHR)*xax] == "\"
      mov CHR ptr [xcx + sizeof(CHR)*xax], 0
    .endif
  .endif
  ret
ApvTrim endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ApvMatch
; Purpose:    Check if a folder is the start of a path (case insensitive, whole folder names).
; Arguments:  Arg1: -> Path.
;             Arg2: -> Folder without trailing "\".
; Return:     eax = Length of the folder if it matches, otherwise 0.

ApvMatch proc uses xbx pPath:PSTRING, pDir:PSTRING
  invoke StrLength, pDir
  mov ebx, eax
  .if ebx < 3                                           ;Empty or "D:" alone: never
    xor eax, eax
    ret
  .endif
  invoke StrCmpNI, pPath, pDir, ebx
  .if eax != 0
    xor eax, eax
    ret
  .endif
  mov xcx, pPath
  movzx eax, CHR ptr [xcx + sizeof(CHR)*xbx]            ;Next character: end of a folder name?
  .if eax == 0 || eax == "\" || eax == '"'              ;Not " ": "D:\ObjAsm - C.2" is another folder
    mov eax, ebx
  .else
    xor eax, eax
  .endif
  ret
ApvMatch endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AdePathToVars
; Purpose:    Replace the start of an absolute path with a variable for the ADE files, e.g.
;             "D:\ObjAsm\Code\Macros\Model.inc" => "$(ObjAsmDir)\Code\Macros\Model.inc" or
;             "C:\Program Files\Tool\x.exe" => "%ProgramFiles%\Tool\x.exe". A leading quote
;             (command line) is kept. Relative paths and paths without a match are copied.
; Arguments:  Arg1: -> Source path or command line.
;             Arg2: -> Destination.
;             Arg3: Destination size in characters.
; Return:     Nothing.

AdePathToVars proc uses xbx xdi xsi pSrc:PSTRING, pDest:PSTRING, dChars:DWORD
  local cVal[ADE_PATH_CHARS]:CHR, cOut[ADE_PATH_CHARS]:CHR, cTok[48]:CHR
  local dStart:DWORD, dBestLen:DWORD, dIndex:DWORD

  mov xsi, pSrc
  mov dStart, 0
  .if CHR ptr [xsi] == '"'
    mov dStart, 1
  .endif
  mov eax, dStart
  lea xdi, [xsi + sizeof(CHR)*xax]                      ;xdi -> path
  ;Only absolute paths: "D:\..." or "\\server\..."
  mov eax, FALSE
  .if CHR ptr [xdi] != 0
    .if CHR ptr [xdi + sizeof(CHR)] == ":" && CHR ptr [xdi + 2*sizeof(CHR)] == "\"
      mov eax, TRUE
    .elseif CHR ptr [xdi] == "\" && CHR ptr [xdi + sizeof(CHR)] == "\"
      mov eax, TRUE
    .endif
  .endif
  .if eax == FALSE
    jmp @@Copy
  .endif
  invoke StrLength, xsi
  .if eax >= ADE_PATH_CHARS - 32                        ;Too long for the work buffer
    jmp @@Copy
  .endif

  mov dBestLen, 0
  ;$(AdeDir): folder of ADE.exe
  invoke GetModuleFileName, NULL, addr cVal, lengthof cVal
  .if eax != 0 && eax < lengthof cVal
    invoke AdePathRemoveFileSpec, addr cVal
    invoke ApvTrim, addr cVal
    invoke ApvMatch, xdi, addr cVal
    .if eax > dBestLen                                  ;Only its own subfolders
      mov dIndex, eax
      .if CHR ptr [xdi + sizeof(CHR)*xax] == "\"
        lea xax, [xdi + sizeof(CHR)*xax + sizeof(CHR)]
        invoke ApvIsAdeSub, xax
        .if eax != FALSE
          m2m dBestLen, dIndex, eax
          invoke StrCopy, addr cTok, offset szApvAdeDir
        .endif
      .endif
    .endif
  .endif
  ;$(ObjAsmDir): OBJASM_PATH
  invoke GetEnvironmentVariable, offset szApvObjAsmEnv, addr cVal, lengthof cVal
  .if eax != 0 && eax < lengthof cVal
    invoke ApvTrim, addr cVal
    invoke ApvMatch, xdi, addr cVal
    .if eax > dBestLen
      mov dBestLen, eax
      invoke StrCopy, addr cTok, offset szApvObjAsmDir
    .endif
  .endif
  ;Environment variables (%Name%)
  mov dIndex, 0
  .while dIndex < APV_ENV_COUNT
    mov eax, dIndex
    lea xcx, ApvEnvNames
    mov xbx, [xcx + sizeof(POINTER)*xax]
    invoke GetEnvironmentVariable, xbx, addr cVal, lengthof cVal
    .if eax != 0 && eax < lengthof cVal
      invoke ApvTrim, addr cVal
      invoke ApvMatch, xdi, addr cVal
      .if eax > dBestLen                                ;Equal length: the first one wins
        mov dBestLen, eax
        mov cTok, "%"
        mov cTok[sizeof(CHR)], 0
        invoke StrCat, addr cTok, xbx
        invoke StrCat, addr cTok, $OfsCStr("%")
      .endif
    .endif
    inc dIndex
  .endw
  .if dBestLen == 0
    jmp @@Copy
  .endif

  ;Quote + variable + rest of the path
  mov cOut, 0
  .if dStart != 0
    mov cOut, '"'
    mov cOut[sizeof(CHR)], 0
  .endif
  invoke StrCat, addr cOut, addr cTok
  mov eax, dBestLen
  lea xax, [xdi + sizeof(CHR)*xax]
  invoke StrCat, addr cOut, xax
  mov eax, dChars
  dec eax
  invoke StrCCopy, pDest, addr cOut, eax
  ret

@@Copy:
  mov eax, dChars
  dec eax
  invoke StrCCopy, pDest, pSrc, eax
  ret
AdePathToVars endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AdePathExpand
; Purpose:    Expand the variables of a path read from an ADE file: $(AdeDir), $(ObjAsmDir) and
;             %Name%. Other $(Name) variables (commands) are kept.
; Arguments:  Arg1: -> Source path.
;             Arg2: -> Destination (can be the source).
;             Arg3: Destination size in characters.
; Return:     Nothing.

AdePathExpand proc uses xbx pSrc:PSTRING, pDest:PSTRING, dChars:DWORD
  local cTmp[ADE_PATH_CHARS]:CHR

  invoke SlnHasVars, pSrc
  .if eax != FALSE
    lea xbx, $ObjTmpl(Application)
    invoke SlnExpandVars, xbx, pSrc, addr cTmp, lengthof cTmp, SLNV_STATIC
  .else
    invoke StrCCopy, addr cTmp, pSrc, lengthof cTmp - 1
  .endif
  invoke ExpandEnvironmentStrings, addr cTmp, pDest, dChars
  .if eax == 0 || eax > dChars
    mov eax, dChars
    dec eax
    invoke StrCCopy, pDest, addr cTmp, eax
  .endif
  ret
AdePathExpand endp

; --------------------------------------------------------------------------------------------------
; Paths relative to the file that is written or read (.adewsp, .adeudo)
; Files below the folder of that file are stored as ".\...", so that a workspace can be moved or
; copied together with its files, also to a folder outside of the ObjAsm folder. Other paths get
; variables (AdePathToVars). Absolute paths and variables of older files are still read.
; The folder is set with AdeSetRelBase before the file is written or read and cleared after it.
; It is empty otherwise (e.g. WorkspaceHash), so that only variables are used.

.data?
cApvRelBase         CHR       ADE_PATH_CHARS dup(?)     ;Folder without trailing "\" or empty
.code

; --------------------------------------------------------------------------------------------------
; Procedure:  AdeSetRelBase
; Purpose:    Set the folder for relative paths (AdePathToRel, AdePathFromRel).
; Arguments:  Arg1: -> File name (its folder is used) or NULL for no relative paths.
; Return:     Nothing.

AdeSetRelBase proc pFileName:PSTRING
  mov cApvRelBase, 0
  .if pFileName != NULL
    invoke GetFullPathName, pFileName, lengthof cApvRelBase, offset cApvRelBase, NULL
    .if eax == 0 || eax >= lengthof cApvRelBase
      mov cApvRelBase, 0
    .else
      invoke AdePathRemoveFileSpec, offset cApvRelBase
      invoke ApvTrim, offset cApvRelBase
    .endif
  .endif
  ret
AdeSetRelBase endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AdePathToRel
; Purpose:    Path for a file written with a relative folder (AdeSetRelBase): files below that
;             folder become ".\...", other paths get variables (AdePathToVars), e.g.
;             "D:\ObjAsm\Projects\X\Test\Test.asm" => ".\Test.asm" in "D:\ObjAsm\Projects\X\Test".
; Arguments:  Arg1: -> Source path.
;             Arg2: -> Destination (can be the source).
;             Arg3: Destination size in characters.
; Return:     Nothing.

AdePathToRel proc uses xbx pSrc:PSTRING, pDest:PSTRING, dChars:DWORD
  local cOut[ADE_PATH_CHARS]:CHR

  .if cApvRelBase != 0 && pSrc != NULL
    invoke ApvMatch, pSrc, offset cApvRelBase
    .if eax != 0
      mov xcx, pSrc
      .if CHR ptr [xcx + sizeof(CHR)*xax] == "\"
        lea xbx, [xcx + sizeof(CHR)*xax + sizeof(CHR)]  ;xbx -> Rest after "<Base>\"
        invoke StrLength, xbx
        .if eax < lengthof cOut - 3
          invoke StrCopy, addr cOut, $OfsCStr(".\")
          invoke StrCat, addr cOut, xbx
          mov eax, dChars
          dec eax
          invoke StrCCopy, pDest, addr cOut, eax
          ret
        .endif
      .endif
    .endif
  .endif
  invoke AdePathToVars, pSrc, pDest, dChars
  ret
AdePathToRel endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AdePathFromRel
; Purpose:    Full path of a path read from a file with a relative folder (AdeSetRelBase):
;             variables are expanded (AdePathExpand), ".\..." and "..\..." are resolved against
;             that folder. Absolute paths are returned unchanged.
; Arguments:  Arg1: -> Source path.
;             Arg2: -> Destination (can be the source).
;             Arg3: Destination size in characters.
; Return:     Nothing.

AdePathFromRel proc pSrc:PSTRING, pDest:PSTRING, dChars:DWORD
  local cTmp[ADE_PATH_CHARS]:CHR, cFull[ADE_PATH_CHARS]:CHR, dLen:DWORD

  invoke AdePathExpand, pSrc, addr cTmp, lengthof cTmp
  .if cApvRelBase != 0
    invoke StrStartsWith, addr cTmp, $OfsCStr(".\")
    .if eax == FALSE
      invoke StrStartsWith, addr cTmp, $OfsCStr("..\")
    .endif
    .if eax != FALSE
      invoke StrLength, offset cApvRelBase
      mov dLen, eax
      invoke StrLength, addr cTmp
      add eax, dLen
      .if eax < lengthof cFull - 2
        invoke StrCopy, addr cFull, offset cApvRelBase
        invoke StrCat, addr cFull, $OfsCStr("\")
        invoke StrCat, addr cFull, addr cTmp
        invoke GetFullPathName, addr cFull, dChars, pDest, NULL   ;Removes ".\" and "..\"
        .if eax != 0 && eax < dChars
          ret
        .endif
        mov eax, dChars
        dec eax
        invoke StrCCopy, pDest, addr cFull, eax
        ret
      .endif
    .endif
  .endif
  mov eax, dChars
  dec eax
  invoke StrCCopy, pDest, addr cTmp, eax
  ret
AdePathFromRel endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnSplitCommand
; Purpose:    Split a command into program and parameters. The program is either quoted
;             ("C:\Program Files\x.exe") or ends at the first blank where the text up to it is an
;             existing file (unquoted paths with blanks), otherwise at the first blank (program found
;             via PATH).
; Arguments:  Arg1: -> Command (modified: the program part is terminated, quotes removed).
; Return:     xax -> Parameters (can be empty).
;             xcx -> Program.

SlnSplitCommand proc uses xbx xdi xsi pCmd:PSTRING
  mov xsi, pCmd
  .while CHR ptr [xsi] == " "
    add xsi, sizeof(CHR)
  .endw

  .if CHR ptr [xsi] == '"'
    ;Quoted program
    add xsi, sizeof(CHR)
    mov xdi, xsi
    .while CHR ptr [xdi] != 0 && CHR ptr [xdi] != '"'
      add xdi, sizeof(CHR)
    .endw
    .if CHR ptr [xdi] == '"'
      mov CHR ptr [xdi], 0
      add xdi, sizeof(CHR)
    .endif
    .while CHR ptr [xdi] == " "
      add xdi, sizeof(CHR)
    .endw
    mov xax, xdi
    mov xcx, xsi
    ret
  .endif

  ;Unquoted: the first blank whose left part is an existing file, otherwise the first blank
  xor ebx, ebx
  mov xdi, xsi
  .while CHR ptr [xdi] != 0
    .if CHR ptr [xdi] == " "
      .if xbx == 0
        mov xbx, xdi
      .endif
      mov CHR ptr [xdi], 0
      invoke FileExist, xsi
      mov CHR ptr [xdi], " "
      .if eax != FALSE
        mov xbx, xdi
        .break
      .endif
    .endif
    add xdi, sizeof(CHR)
  .endw
  .if xbx == 0
    mov xbx, xdi                                        ;No blank: no parameters
  .endif
  mov xdi, xbx
  .while CHR ptr [xdi] == " "
    add xdi, sizeof(CHR)
  .endw
  invoke StrCCopy, offset cSlnTemplate, xdi, lengthof cSlnTemplate - 1
  mov CHR ptr [xbx], 0
  mov xax, offset cSlnTemplate
  mov xcx, xsi
  ret
SlnSplitCommand endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnShellExec
; Purpose:    ShellExecuteEx of a program with parameters (environment variables of the program
;             are expanded).
; Arguments:  Arg1: -> Application.
;             Arg2: -> Program.
;             Arg3: -> Parameters.
; Return:     eax = TRUE if succeeded.

SlnShellExec proc uses xbx xsi pApp:POINTER, pProgram:PSTRING, pParams:PSTRING
  local SEI:SHELLEXECUTEINFO, cFile[ADE_PATH_CHARS]:CHR

  mov xsi, pApp
  invoke ExpandEnvironmentStrings, pProgram, addr cFile, lengthof cFile
  .if eax == 0 || eax > lengthof cFile
    invoke StrCCopy, addr cFile, pProgram, lengthof cFile - 1
  .endif
  invoke MemZero, addr SEI, sizeof(SEI)
  mov SEI.cbSize, sizeof(SEI)
  mov SEI.fMask, SEE_MASK_NOASYNC                       ;SlnRunCommand restores the current directory
  m2m SEI.hwnd, [xsi].$Obj(Application).hWnd, xax
  c2m SEI.lpVerb, $OfsCStr("open"), xax
  lea xax, cFile
  mov SEI.lpFile, xax
  m2m SEI.lpParameters, pParams, xax
  mov SEI.nShow, SW_SHOW
  invoke ShellExecuteEx, addr SEI
  ret
SlnShellExec endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnSetRunFrom
; Purpose:    A command or script of a project is run: this project becomes the "active" one, until
;             an Editor of a project file gets the focus (MarkOpenFiles). The items of the solution
;             groups do not change the active project.
; Arguments:  Arg1: -> Application.
;             Arg2: HTREEITEM of the command or script.
; Return:     Nothing.

SlnSetRunFrom proc uses xbx xsi pApp:POINTER, hItem:HTREEITEM
  mov xsi, pApp
  lea xbx, [xsi].$Obj(Application).SlnMgr
  OCall xbx::SolutionManager.GetProjectOf, hItem
  .if xax != 0
    m2m hSlnRunFrom, hItem, xax
    OCall xsi::Application.GetActiveEditor
    mov pSlnRunEditor, xax
    OCall xbx::SolutionManager.MarkOpenFiles            ;Now, the command or script may use it
  .endif
  ret
SlnSetRunFrom endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnRunCommand
; Purpose:    Run a command item. Its directory is the current directory while it is started, then
;             the previous one is restored. The $(Name) variables are replaced with the values of
;             the Solution Manager and the active Editor (see above).
; Arguments:  Arg1: -> Application.
;             Arg2: Command HTREEITEM.
; Return:     Nothing.

SlnRunCommand proc uses xbx xdi xsi pApp:POINTER, hItem:HTREEITEM
  local cDir[ADE_PATH_CHARS]:CHR, pParams:PSTRING, pProgram:PSTRING
  local cPrevDir[ADE_PATH_CHARS]:CHR

  mov xsi, pApp
  invoke SlnSetRunFrom, xsi, hItem                      ;Its project becomes the active one
  lea xbx, [xsi].$Obj(Application).SlnMgr
  OCall xbx::SolutionManager.GetItemFullFileName, hItem
  .if xax != NULL
    mov xdi, xax
    invoke GetCurrentDirectory, lengthof cPrevDir, addr cPrevDir
    .if eax == 0 || eax >= lengthof cPrevDir
      mov cPrevDir[0], 0                                ;Unknown => not restored
    .endif
    invoke SlnHasVars, xdi
    .if eax != FALSE
      ;$(Name) variables => program + parameters
      invoke SlnExpandVars, xsi, xdi, offset cSlnExpanded, lengthof cSlnExpanded, SLNV_ALL
      invoke SlnSplitCommand, offset cSlnExpanded
      mov pParams, xax
      mov pProgram, xcx
      invoke StrCCopy, addr cDir, pProgram, lengthof cDir - 1
      invoke AdePathRemoveFileSpec, addr cDir
      .if cDir != 0
        invoke SetCurrentDirectory, addr cDir           ;Relative paths of the command
      .endif
      invoke SlnShellExec, xsi, pProgram, pParams
    .else
      invoke StrCCopy, addr cDir, xdi, lengthof cDir - 1
      invoke SlnCmdProgram, addr cDir                   ;Program without its arguments
      invoke AdePathRemoveFileSpec, addr cDir
      .if cDir != 0
        invoke SetCurrentDirectory, addr cDir
      .endif
      OCall xsi::Application.Execute, xdi
    .endif
    .if cPrevDir[0] != 0
      invoke SetCurrentDirectory, addr cPrevDir
    .endif
    invoke StrDispose, xdi
  .endif
  ret
SlnRunCommand endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnBuild
; Purpose:    Build (F7): save the changed files and run the first command of the solution group
;             "Build", or otherwise the first command of any solution group.
; Arguments:  Arg1: -> Application.
; Return:     Nothing.

SlnBuild proc uses xbx xdi xsi pApp:POINTER
  local hGroup:HTREEITEM, hCmd:HTREEITEM, hFound:HTREEITEM, hFallback:HTREEITEM, pGroupName:PSTRING

  mov xsi, pApp
  lea xbx, [xsi].$Obj(Application).SlnMgr               ;xbx -> SolutionManager
  m2z hFound
  m2z hFallback
  .ifBitClr [xbx].$Obj(SolutionManager).dFlags, SMF_EMPTY
    invoke SendMessage, [xbx].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
    invoke SendMessage, [xbx].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_CHILD, xax
    .while xax != 0
      mov hGroup, xax
      OCall xbx::SolutionManager.GetItemData, hGroup
      .if xax != NULL && [xax].PROJECTITEM.dType == PIT_GROUP
        m2m pGroupName, [xax].PROJECTITEM.pDispName, xcx
        ;First command of the group
        m2z hCmd
        invoke SendMessage, [xbx].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_CHILD, hGroup
        .while xax != 0
          mov xdi, xax
          OCall xbx::SolutionManager.GetItemData, xdi
          .if xax != NULL && [xax].PROJECTITEM.dType == PIT_COMMAND
            mov hCmd, xdi
            .break
          .endif
          invoke SendMessage, [xbx].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_NEXT, xdi
        .endw
        .if hCmd != 0
          .if hFallback == 0
            m2m hFallback, hCmd, xax
          .endif
          .if pGroupName != NULL
            invoke StrIComp, pGroupName, $OfsCStr("Build")
            .if eax == 0
              m2m hFound, hCmd, xax
              .break
            .endif
          .endif
        .endif
      .endif
      invoke SendMessage, [xbx].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_NEXT, hGroup
    .endw
  .endif
  .if hFound == 0
    m2m hFound, hFallback, xax
  .endif
  .if hFound == 0
    invoke AppMsgBox, [xsi].$Obj(Application).hWnd, MSG_NO_BUILD_CMD, NULL, MB_OK or MB_ICONINFORMATION
    ret
  .endif

  ;Save the changed files first
  mov xax, [xsi].$Obj(Application).pClientWnd
  invoke EnumChildWindows, [xax].$Obj(ClientWnd).hWnd, offset SlnSaveDirtyEditor, 0
  invoke SlnRunCommand, xsi, hFound
  ret
SlnBuild endp

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.GetCaretProject
; Purpose:    Get the "current" project, which is the project of the selected item. If the solution
;             or nothing is selected, the first project is returned.
; Arguments:  None.
; Return:     xax = Project HTREEITEM or 0 if the solution has no projects.

Method SolutionManager.GetCaretProject, uses xsi
  SetObject xsi
  invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_CARET, 0
  OCall xsi.GetProjectOf, xax
  .if xax == 0
    invoke SlnFirstProject, xsi                         ;Skips the groups of the solution
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.GetProjectCount
; Purpose:    Count the projects of the solution.
; Arguments:  None.
; Return:     eax = Number of projects.

Method SolutionManager.GetProjectCount, uses xbx xsi
  local hItem:HTREEITEM

  SetObject xsi
  xor ebx, ebx
  invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
  .if xax != 0
    invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_CHILD, xax
    .while xax != 0
      mov hItem, xax
      invoke SlnIsProject, xsi, hItem                   ;Not the groups of the solution
      add ebx, eax
      invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_NEXT, hItem
    .endw
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.FindProject
; Purpose:    Find a project of the solution by its file name.
; Arguments:  Arg1: -> Full project file name.
; Return:     xax = Project HTREEITEM or 0 if not found.

Method SolutionManager.FindProject, uses xbx xsi, pFullFileName:PSTRING
  SetObject xsi
  invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
  .if xax != 0
    invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_CHILD, xax
    .while xax != 0
      mov xbx, xax
      OCall xsi.GetItemData, xbx
      .if xax != NULL && [xax].PROJECTITEM.dType == PIT_PROJECT   ;Groups: pFileName is a union
        .if [xax].PROJECTITEM.pFileName != NULL
          invoke StrIComp, [xax].PROJECTITEM.pFileName, pFullFileName   ;Case insensitive
          .if eax == 0
            mov xax, xbx
            .break
          .endif
        .endif
      .endif
      invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_NEXT, xbx
    .endw
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.IsDirty
; Purpose:    Check if the solution or one of its projects has unsaved changes.
; Arguments:  None.
; Return:     eax = TRUE if something has to be saved, otherwise FALSE.

Method SolutionManager.IsDirty, uses xbx xsi
  SetObject xsi
  xor eax, eax
  .ifBitClr [xsi].dFlags, SMF_EMPTY
    .ifBitSet [xsi].dFlags, SMF_DIRTY
      mov eax, TRUE
    .else
      invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
      .if xax != 0
        invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_CHILD, xax
        .while xax != 0
          mov xbx, xax
          invoke SlnIsProject, xsi, xbx
          .if eax != FALSE
            OCall xsi.IsProjectDirty, xbx
            .break .if eax != FALSE
          .endif
          invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_NEXT, xbx
        .endw
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.IsProjectDirty
; Purpose:    Check if a project has unsaved changes.
; Arguments:  Arg1: Project HTREEITEM.
; Return:     eax = TRUE if the project has to be saved, otherwise FALSE.

Method SolutionManager.IsProjectDirty, uses xsi, hProject:HTREEITEM
  SetObject xsi
  OCall xsi.GetItemData, hProject
  .if xax != NULL
    mov ecx, [xax].PROJECTITEM.dItemFlags
    xor eax, eax
    .if (ecx & PRF_DIRTY) && !(ecx & PRF_MISSING)
      inc eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.GetProjectBaseDir
; Purpose:    Get the full directory path of a project. A relative project path is relative to the
;             directory of the project file. For the solution item: the directory of the solution
;             file (empty for an untitled solution).
; Arguments:  Arg1: Project HTREEITEM.
;             Arg2: -> Buffer (ADE_PATH_CHARS CHRs).
; Return:     Nothing. The buffer is empty if failed.

Method SolutionManager.GetProjectBaseDir, uses xbx xsi, hProject:HTREEITEM, pBuffer:PSTRING
  local cFileDir[ADE_PATH_CHARS]:CHR, cDirPath[ADE_PATH_CHARS]:CHR

  SetObject xsi
  mov xcx, pBuffer
  mov CHR ptr [xcx], 0
  OCall xsi.GetItemData, hProject
  .if xax != NULL
    mov xbx, xax
    ;Directory of the project file
    mov cFileDir, 0
    .if [xbx].PROJECTITEM.pFileName != NULL
      invoke GetFullPathName, [xbx].PROJECTITEM.pFileName, lengthof cFileDir, addr cFileDir, NULL
      .if eax != 0 && eax < lengthof cFileDir
        invoke AdePathRemoveFileSpec, addr cFileDir
      .else
        mov cFileDir, 0
      .endif
    .endif

    ;Project directory path
    mov cDirPath, 0
    mov xax, [xbx].PROJECTITEM.pDirPath
    .if xax != NULL
      .if CHR ptr [xax] != 0
        invoke AdePathExpand, [xbx].PROJECTITEM.pDirPath, addr cDirPath, lengthof cDirPath
      .endif
    .endif

    .if cDirPath == 0
      invoke StrCopy, pBuffer, addr cFileDir
    .else
      invoke PathIsRelative, addr cDirPath
      .if eax != FALSE && cFileDir != 0
        invoke AdePathCombine, pBuffer, addr cFileDir, addr cDirPath
        .if xax == NULL
          mov xcx, pBuffer
          mov CHR ptr [xcx], 0
        .endif
      .else
        invoke GetFullPathName, addr cDirPath, ADE_PATH_CHARS, pBuffer, NULL
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.GetItemFullFileName
; Purpose:    Get the file name of a file, command or script item, where names starting with ".\" or
;             "..\" are resolved against the directory of their project (or of the solution for the
;             groups of the solution).
; Arguments:  Arg1: HTREEITEM.
; Return:     xax -> New string or NULL. It must be disposed with StrDispose.

Method SolutionManager.GetItemFullFileName, uses xbx xdi xsi, hItem:HTREEITEM
  local cBase[ADE_PATH_CHARS]:CHR, cPath[ADE_PATH_CHARS]:CHR, hScope:HTREEITEM

  SetObject xsi
  xor edi, edi
  OCall xsi.GetItemData, hItem
  .if xax != NULL
    mov xbx, xax
    .if [xbx].PROJECTITEM.pFileName != NULL
      invoke StrStartsWith, [xbx].PROJECTITEM.pFileName, $OfsCStr(".\")
      .if eax == FALSE
        invoke StrStartsWith, [xbx].PROJECTITEM.pFileName, $OfsCStr("..\")
      .endif
      .if eax != FALSE
        invoke SlnScopeOf, xsi, hItem                   ;Project or solution
        .if xax != 0
          mov hScope, xax
          OCall xsi.GetProjectBaseDir, hScope, addr cBase
          .if cBase != 0
            invoke AdePathCombine, addr cPath, addr cBase, [xbx].PROJECTITEM.pFileName
            .if xax != NULL
              mov xdi, $invoke(StrNew, addr cPath)
            .endif
          .endif
        .endif
      .endif
      .if xdi == NULL
        mov xdi, $invoke(StrNew, [xbx].PROJECTITEM.pFileName)
      .endif
      ;Folder variables ($(AdeDir), $(ObjAsmDir)); the others are replaced when a command runs
      .if xdi != NULL
        invoke SlnHasVars, xdi
        .if eax != FALSE
          invoke SlnExpandVars, [xsi].pOwner, xdi, addr cPath, lengthof cPath, SLNV_STATIC
          invoke StrDispose, xdi
          mov xdi, $invoke(StrNew, addr cPath)
        .endif
      .endif
    .endif
  .endif
  mov xax, xdi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnFindInBranch
; Purpose:    Find a file, command or script in a branch (project, solution groups or group) by its
;             resolved full name. Projects below the branch are not searched.
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: Branch HTREEITEM.
;             Arg3: -> Full file name.
;             Arg4: HTREEITEM to ignore or 0.
;             Arg5: Group HTREEITEM to ignore (with its files) or 0.
; Return:     xax = HTREEITEM of the found item or 0.

SlnFindInBranch proc uses xbx xdi xsi pSlnMgr:POINTER, hParent:HTREEITEM, pFullName:PSTRING, \
                     hSkipItem:HTREEITEM, hSkipGroup:HTREEITEM
  local dCmp:DWORD

  mov xsi, pSlnMgr
  invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_CHILD, hParent
  .while xax != 0
    mov xbx, xax
    .if xbx != hSkipItem && xbx != hSkipGroup
      OCall xsi::SolutionManager.GetItemData, xbx
      .if xax != NULL
        mov ecx, [xax].PROJECTITEM.dType
        .if ecx == PIT_GROUP
          invoke SlnFindInBranch, xsi, xbx, pFullName, hSkipItem, hSkipGroup
          .if xax != 0
            ret
          .endif
        .elseif ecx == PIT_FILE || ecx == PIT_COMMAND || ecx == PIT_SCRIPT
          OCall xsi::SolutionManager.GetItemFullFileName, xbx
          .if xax != NULL
            mov xdi, xax
            invoke StrIComp, xdi, pFullName
            mov dCmp, eax
            invoke StrDispose, xdi
            .if dCmp == 0
              mov xax, xbx
              ret
            .endif
          .endif
        .endif                                          ;Projects: not searched
      .endif
    .endif
    invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_NEXT, xbx
  .endw
  xor eax, eax
  ret
SlnFindInBranch endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnPruneDuplicates
; Purpose:    Remove the files of a group that are already part of its project (or of the solution
;             groups) elsewhere, e.g. after a group was moved or copied to another project.
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: Group HTREEITEM.
;             Arg3: Project or solution HTREEITEM.
; Return:     Nothing.

SlnPruneDuplicates proc uses xbx xdi xsi pSlnMgr:POINTER, hGroup:HTREEITEM, hScope:HTREEITEM
  local hNext:HTREEITEM, pFull:PSTRING, hFound:HTREEITEM

  mov xsi, pSlnMgr
  invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_CHILD, hGroup
  .while xax != 0
    mov xbx, xax
    invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_NEXT, xbx
    mov hNext, xax
    OCall xsi::SolutionManager.GetItemData, xbx
    .if xax != NULL
      .if [xax].PROJECTITEM.dType == PIT_GROUP
        invoke SlnPruneDuplicates, xsi, xbx, hScope     ;Nested group
      .else
        OCall xsi::SolutionManager.GetItemFullFileName, xbx
        .if xax != NULL
          mov pFull, xax
          invoke SlnFindInBranch, xsi, hScope, pFull, 0, hGroup
          mov hFound, xax
          invoke StrDispose, pFull
          .if hFound != 0
            invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_DELETEITEM, 0, xbx
          .endif
        .endif
      .endif
    .endif
    mov xax, hNext
  .endw
  ret
SlnPruneDuplicates endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnDragCopyImage
; Purpose:    Create the drag image of a copy: the drag image with the classic "+" badge.
; Arguments:  Arg1: Drag image list (TVM_CREATEDRAGIMAGE).
; Return:     xax = New image list or 0.

SLN_BADGE_SIZE      equ   11                            ;"+" badge [px]

SlnDragCopyImage proc uses xbx xdi hDragList:HIMAGELIST
  local hScrDC:HDC, hMemDC:HDC, hBmp:HBITMAP, hPrvBmp:HBITMAP, hBadge:HIMAGELIST
  local Rect:RECT, sdCX:SDWORD, sdCY:SDWORD, sdPosY:SDWORD

  xor edi, edi                                          ;Result
  ;Badge: white square, black frame and "+"
  mov hScrDC, $invoke(GetDC, NULL)
  mov hMemDC, $invoke(CreateCompatibleDC, hScrDC)
  mov hBmp, $invoke(CreateCompatibleBitmap, hScrDC, SLN_BADGE_SIZE, SLN_BADGE_SIZE)
  invoke ReleaseDC, NULL, hScrDC
  mov hPrvBmp, $invoke(SelectObject, hMemDC, hBmp)
  mov Rect.left, 0
  mov Rect.top, 0
  mov Rect.right, SLN_BADGE_SIZE
  mov Rect.bottom, SLN_BADGE_SIZE
  invoke GetStockObject, WHITE_BRUSH
  invoke FillRect, hMemDC, addr Rect, xax
  invoke GetStockObject, BLACK_BRUSH
  invoke FrameRect, hMemDC, addr Rect, xax
  invoke PatBlt, hMemDC, 3, SLN_BADGE_SIZE/2, SLN_BADGE_SIZE - 6, 1, BLACKNESS   ;"-"
  invoke PatBlt, hMemDC, SLN_BADGE_SIZE/2, 3, 1, SLN_BADGE_SIZE - 6, BLACKNESS   ;"|"
  invoke SelectObject, hMemDC, hPrvBmp
  invoke DeleteDC, hMemDC

  mov hBadge, $invoke(ImageList_Create, SLN_BADGE_SIZE, SLN_BADGE_SIZE, ILC_COLOR24 or ILC_MASK, 1, 0)
  .if xax != 0
    invoke ImageList_AddMasked, hBadge, hBmp, 00FF00FFh  ;No magenta => opaque
    ;At the lower right corner of the item icon
    invoke ImageList_GetIconSize, hDragList, addr sdCX, addr sdCY
    mov eax, sdCY
    sub eax, SLN_BADGE_SIZE
    .if SDWORD ptr eax < 0
      xor eax, eax
    .endif
    mov sdPosY, eax
    invoke ImageList_Merge, hDragList, 0, hBadge, 0, 8, sdPosY
    mov xdi, xax
    invoke ImageList_Destroy, hBadge
  .endif
  invoke DeleteObject, hBmp
  mov xax, xdi
  ret
SlnDragCopyImage endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnDragCopyUpdate
; Purpose:    Show the copy drag image ("+") while CONTROL is pressed, otherwise the move image.
; Arguments:  Arg1: -> SolutionManager.
; Return:     Nothing.

SlnDragCopyUpdate proc uses xbx xsi pSlnMgr:POINTER
  local Pnt:POINT, dCopy:DWORD

  mov xsi, pSlnMgr
  .if [xsi].$Obj(SolutionManager).dDragging == FALSE
    ret
  .endif
  invoke GetKeyState, VK_CONTROL
  xor ecx, ecx
  .if ax & 8000h
    inc ecx
  .endif
  mov dCopy, ecx
  .if ecx == [xsi].$Obj(SolutionManager).dDragCopy
    ret                                                 ;No change
  .endif
  .if dCopy != FALSE
    mov xbx, [xsi].$Obj(SolutionManager).hDragCopyImgList
  .else
    mov xbx, [xsi].$Obj(SolutionManager).hDragImgList
  .endif
  .if xbx == 0
    ret
  .endif
  m2m [xsi].$Obj(SolutionManager).dDragCopy, dCopy, eax
  invoke GetCursorPos, addr Pnt
  invoke ScreenToClient, [xsi].$Obj(SolutionManager).TView.hWnd, addr Pnt
  invoke ImageList_DragLeave, [xsi].$Obj(SolutionManager).TView.hWnd
  invoke ImageList_EndDrag
  invoke ImageList_BeginDrag, xbx, 0, 0, 0
  invoke ImageList_DragEnter, [xsi].$Obj(SolutionManager).TView.hWnd, Pnt.x, Pnt.y
  ret
SlnDragCopyUpdate endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnDragTimerProc
; Purpose:    Timer callback during a drag operation: the CONTROL key can change without a mouse
;             move, and ESC cancels the drag operation. The keys are read directly, because the
;             keyboard messages go to the focus window, not to the window with the capture.
; Arguments:  Timer procedure arguments.
; Return:     Nothing.

.data?
pSlnDragMgr         POINTER   ?                         ;-> SolutionManager while dragging
.code

SlnDragTimerProc proc hWnd:HWND, uMsg:DWORD, xIDEvent:XWORD, dTime:DWORD
  ANNOTATION use:hWnd uMsg xIDEvent dTime

  .if pSlnDragMgr != NULL
    invoke GetAsyncKeyState, VK_ESCAPE
    .if ax & 8000h                                      ;Pressed now
      OCall pSlnDragMgr::SolutionManager.DragEnd        ;Cancel: nothing is moved or copied
    .else
      invoke SlnDragCopyUpdate, pSlnDragMgr
    .endif
  .endif
  ret
SlnDragTimerProc endp

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.DragEnd
; Purpose:    End (or cancel) the drag operation of a TreeView item.
; Arguments:  None.
; Return:     Nothing.

Method SolutionManager.DragEnd, uses xsi
  SetObject xsi
  .if [xsi].dDragging != FALSE
    mov [xsi].dDragging, FALSE
    invoke KillTimer, [xsi].hWnd, SLN_IDT_DRAG
    mov pSlnDragMgr, NULL
    invoke ImageList_DragLeave, [xsi].TView.hWnd
    invoke ImageList_EndDrag
    .if [xsi].hDragImgList != 0
      invoke ImageList_Destroy, [xsi].hDragImgList      ;Created with TVM_CREATEDRAGIMAGE
      mov [xsi].hDragImgList, 0
    .endif
    .if [xsi].hDragCopyImgList != 0
      invoke ImageList_Destroy, [xsi].hDragCopyImgList  ;SlnDragCopyImage
      mov [xsi].hDragCopyImgList, 0
    .endif
    mov [xsi].dDragCopy, FALSE
    invoke SendMessage, [xsi].TView.hWnd, TVM_SELECTITEM, TVGN_DROPHILITE, 0    ;Remove Hilite
    invoke ReleaseCapture
    invoke ShowCursor, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.Done
; Purpose:    Finalize the SolutionManager object and free allocated resources.
; Arguments:  None.
; Return:     Nothing.

Method SolutionManager.Done, uses xsi
  SetObject xsi
  .if [xsi].TView.hWnd != 0
    invoke RevokeDragDrop, [xsi].TView.hWnd             ;Release the IDropTarget registration
  .endif
  OCall [xsi].IconImageList::MaskedImageList.Done
  OCall [xsi].TView::WinPrimer.Done
  .if [xsi].hZoomFont != 0                              ;Zoomed tree font (Zoom)
    invoke DeleteObject, [xsi].hZoomFont
    mov [xsi].hZoomFont, 0
  .endif
  OCall [xsi].DefaultGroups::%StrCollection.Done

  invoke StrDispose, [xsi].pProjName
  invoke StrDispose, [xsi].pProjFileName
  invoke StrDispose, [xsi].pProjDirPath
  invoke StrDispose, [xsi].pProjDescription
  invoke BmDone, xsi
  .if hSlnExtDC != 0                                    ;External application symbol (SlnExtDraw)
    invoke SelectObject, hSlnExtDC, hSlnExtPrvBmp
    invoke DeleteDC, hSlnExtDC
    mov hSlnExtDC, 0
  .endif
  .if hSlnExtBmp != 0
    invoke DeleteObject, hSlnExtBmp
    mov hSlnExtBmp, 0
  .endif

  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.FileAdd
; Purpose:    Add a file to a group, if it isn't already part of the project.
; Arguments:  Arg1: Group HTREEITEM.
;             Arg2: -> File name.
; Return:     xax = HTREEITEM of the new item or 0 if not added.
;             xcx = HTREEITEM of the existing item if the file was already present, otherwise 0.
; Note:       The stored name is, in this order of priority: a relative path starting with ".\" from
;             the project directory, a name with environment variables or the full path name.
;             The file must not already be part of the same project (other projects may hold it).
;             The item type depends on the file: a Lua script becomes a script item, a text file
;             (file type of ADE.ini or perceived as text) a file item opened in an Editor, any other
;             file a command item that is started with ShellExecute.

Method SolutionManager.FileAdd, uses xbx xdi xsi, hGroup:HTREEITEM, pFileName:PSTRING
  local pEnvVarFileName:PSTRING, pFilePart:PSTRING, hProject:HTREEITEM
  local cFullName[ADE_PATH_CHARS]:CHR, cProjDir[ADE_PATH_CHARS]:CHR, cRelName[MAX_PATH]:CHR
  local dType:DWORD, dImage:DWORD

  SetObject xsi
  ;Full file name
  invoke GetFullPathName, pFileName, lengthof cFullName, addr cFullName, addr pFilePart
  .if eax == 0 || eax >= lengthof cFullName || hGroup == 0
    xor eax, eax
    xor ecx, ecx
    ExitMethod
  .endif

  ;Files belong to a project or to a group of the solution
  invoke SlnScopeOf, xsi, hGroup
  .if xax == 0
    xor eax, eax
    xor ecx, ecx
    ExitMethod
  .endif
  mov hProject, xax

  ;Relative file name from the (full) project directory
  mov cRelName, 0
  OCall xsi.GetProjectBaseDir, hProject, addr cProjDir
  .if cProjDir != 0
    invoke AdePathRelative, addr cRelName, addr cProjDir, FILE_ATTRIBUTE_DIRECTORY, \
                               addr cFullName, FILE_ATTRIBUTE_NORMAL
    .if eax == FALSE
      mov cRelName, 0                                   ;E.g. different drives
    .endif
  .endif
  mov pEnvVarFileName, $invoke(PathSegmentsToEnvVars, addr cFullName)

  ;Check if the file is already present in this project under one of its names
  OCall xsi.IsFileAlreadyPresent, hProject, addr cFullName
  .if xax == 0 && cRelName != 0
    OCall xsi.IsFileAlreadyPresent, hProject, addr cRelName
  .endif
  .if xax == 0
    mov xdx, pEnvVarFileName
    .if xdx != NULL
      .if CHR ptr [xdx] != 0
        OCall xsi.IsFileAlreadyPresent, hProject, pEnvVarFileName   ;(xdx would be overwritten)
      .endif
    .endif
  .endif
  .if xax != 0
    mov xbx, xax                                        ;xbx = Existing item
    invoke StrDispose, pEnvVarFileName
    xor eax, eax
    mov xcx, xbx
    ExitMethod
  .endif

  ;Select the name to store
  lea xdi, cFullName
  .if cRelName != 0
    invoke StrStartsWith, addr cRelName, $OfsCStr(".\")
    .if eax != FALSE
      lea xdi, cRelName
      jmp @@NameSelected
    .endif
  .endif
  mov xcx, pEnvVarFileName
  .if xcx != NULL
    .if CHR ptr [xcx] != 0
      mov xdi, xcx
    .endif
  .endif
@@NameSelected:
  ;Item type: Lua script => script, text file => file (Editor), otherwise => command (ShellExecute)
  mov dType, PIT_FILE
  mov dImage, ICON_INDEX_FILE
  invoke StrRScan, addr cFullName, '.'
  .if xax != NULL
    invoke StrIComp, xax, $OfsCStr(".lua")
    .if eax == 0
      mov dType, PIT_SCRIPT
      mov dImage, ICON_INDEX_SCP
      jmp @@TypeSelected
    .endif
  .endif
  mov xbx, [xsi].pOwner
  OCall [xbx].$Obj(Application).FileTypes::FileTypeCollection.GetFileTypeInfo, addr cFullName
  .if xax == NULL                                       ;Neither a known nor a perceived text type
    mov dType, PIT_COMMAND
    mov dImage, ICON_INDEX_CMD
  .endif
@@TypeSelected:
  OCall xsi.ProjItemInsert, hGroup, TVI_SORT, pFilePart, xdi, dType, dImage, 0
  mov xbx, xax
  invoke StrDispose, pEnvVarFileName
  .if xbx != 0
    OCall xsi.MarkDirty, hGroup
  .endif
  mov xax, xbx
  xor ecx, ecx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.GetCaretGroup
; Purpose:    Get the group of the selected item.
; Arguments:  None.
; Return:     xax = HTREEITEM of the selected group or project, the group of the selected file or
;                   the current project if nothing or the solution is selected. 0 if there is no
;                   project.

Method SolutionManager.GetCaretGroup, uses xbx xsi
  SetObject xsi
  invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_CARET, 0
  mov xbx, xax
  OCall xsi.GetItemData, xbx
  .if xax == NULL
    OCall xsi.GetCaretProject                           ;Nothing selected => current project
  .elseif [xax].PROJECTITEM.dType == PIT_SOLUTION
    OCall xsi.GetCaretProject                           ;Solution => current project
  .elseif [xax].PROJECTITEM.dType == PIT_GROUP || [xax].PROJECTITEM.dType == PIT_PROJECT
    mov xax, xbx
  .else
    invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_PARENT, xbx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.GroupNew
; Purpose:    Insert a new group after the group of the selected item and start editing its name.
;             If the solution or one of its groups is selected, the group is added to the solution
;             (after its last group), otherwise to the project of the selected item.
; Arguments:  None.
; Return:     xax = HTREEITEM of the new group or 0 if failed.

Method SolutionManager.GroupNew, uses xbx xdi xsi
  local hCaret:HTREEITEM, dCaretType:DWORD

  SetObject xsi
  .ifBitSet [xsi].dFlags, SMF_EMPTY
    xor eax, eax
    ExitMethod                                          ;No solution
  .endif
  invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_CARET, 0
  mov hCaret, xax
  mov dCaretType, -1
  OCall xsi.GetItemData, hCaret
  .if xax != NULL
    m2m dCaretType, [xax].PROJECTITEM.dType, ecx
  .endif
  invoke SlnScopeOf, xsi, hCaret

  .if xax == 0 || dCaretType == -1
    ;Nothing selected => current project
    OCall xsi.GetCaretProject
    .if xax == 0
      ExitMethod                                        ;No project
    .endif
    mov xdi, xax
    mov xbx, TVI_FIRST
  .else
    mov xdi, xax                                        ;xdi = Project or solution item
    OCall xsi.GetItemData, xdi
    .if [xax].PROJECTITEM.dType == PIT_SOLUTION
      ;Solution group: after the selected solution group, otherwise after the last one
      .if dCaretType == PIT_GROUP
        mov xbx, hCaret
      .elseif dCaretType == PIT_SOLUTION
        invoke SlnLastGroup, xsi
        mov xbx, xax
      .else
        invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_PARENT, hCaret
        mov xbx, xax                                    ;Group of the file
      .endif
    .else
      ;Project group: after the group of the selected item
      .if dCaretType == PIT_PROJECT
        mov xbx, TVI_FIRST
      .elseif dCaretType == PIT_GROUP
        mov xbx, hCaret
      .else
        invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_PARENT, hCaret
        mov xbx, xax                                    ;Insert after the group of the file
        .if xax == xdi
          mov xbx, TVI_FIRST                            ;File directly in the project
        .endif
      .endif
    .endif
  .endif
  invoke AppTrStr, $OfsCStr("New Group")
  OCall xsi.ProjItemInsert, xdi, xbx, xax, NULL, PIT_GROUP, ICON_INDEX_GROUP_CLOSE, 0
  .if xax != 0
    mov xbx, xax
    invoke SendMessage, [xsi].TView.hWnd, TVM_EXPAND, TVE_EXPAND, xdi
    invoke SendMessage, [xsi].TView.hWnd, TVM_SELECTITEM, TVGN_CARET, xbx
    invoke SetFocus, [xsi].TView.hWnd
    invoke SendMessage, [xsi].TView.hWnd, TVM_EDITLABEL, 0, xbx
    OCall xsi.MarkDirty, xbx                            ;Project or solution
    OCall xsi.UpdateGui
    mov xax, xbx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.IsFileAlreadyPresent
; Purpose:    Check whether the file already exists.
; Arguments:  Arg1: HTREEITEM of the searched branch (normally a project) or 0 for the whole tree.
;             Arg2: -> File name.
; Return:     xax: HTREEITEM if it is present, otherwise 0.

SearchInBranch proc hTreeView:HWND, hParent:HTREEITEM, pFullFileName:PSTRING
  local Item:TVITEM

  invoke SendMessage, hTreeView, TVM_GETNEXTITEM, TVGN_CHILD, hParent
  .while xax != 0
    mov Item.hItem, xax
    mov Item.mask_, TVIF_HANDLE or TVIF_PARAM
    mov Item.lParam, 0
    invoke SendMessage, hTreeView, TVM_GETITEM, 0, addr Item
    mov xax, Item.lParam
    .if xax != NULL
      .if [xax].PROJECTITEM.dType == PIT_GROUP || [xax].PROJECTITEM.dType == PIT_PROJECT || \
          [xax].PROJECTITEM.dType == PIT_SOLUTION
        invoke SearchInBranch, hTreeView, Item.hItem, pFullFileName
        .break .if xax != 0
      .elseif [xax].PROJECTITEM.dType == PIT_FILE && [xax].PROJECTITEM.pFileName != NULL
        invoke StrIComp, [xax].PROJECTITEM.pFileName, pFullFileName   ;File names are case insensitive
        .if eax == 0
          mov xax, Item.hItem
          .break
        .endif
      .endif
    .endif
    invoke SendMessage, hTreeView, TVM_GETNEXTITEM, TVGN_NEXT, Item.hItem
  .endw
  ret
SearchInBranch endp

Method SolutionManager.IsFileAlreadyPresent, uses xbx xsi, hScope:HTREEITEM, pFullFileName:PSTRING
  local hGroup:HTREEITEM

;  DbgText "SolutionManager.IsFileAlreadyPresent"
  SetObject xsi
  mov xax, hScope
  .if xax == 0
    invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
    invoke SearchInBranch, [xsi].TView.hWnd, xax, pFullFileName
    ExitMethod
  .endif
  OCall xsi.GetItemData, hScope
  .if xax != NULL && [xax].PROJECTITEM.dType == PIT_SOLUTION
    ;Solution: only its own groups, not the projects
    invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_CHILD, hScope
    .while xax != 0
      mov hGroup, xax
      OCall xsi.GetItemData, hGroup
      .if xax != NULL && [xax].PROJECTITEM.dType == PIT_GROUP
        invoke SearchInBranch, [xsi].TView.hWnd, hGroup, pFullFileName
        .break .if xax != 0
      .endif
      invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_NEXT, hGroup
    .endw
  .else
    invoke SearchInBranch, [xsi].TView.hWnd, hScope, pFullFileName
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.ItemCopy
; Purpose:    Copy a TreeView item and all its children.
; Arguments:  Arg1: Source HTREEITEM.
;             Arg2: Parent HTREEITEM of the copy.
;             Arg3: HTREEITEM after which the copy is inserted (or TVI_FIRST, TVI_LAST, TVI_SORT).
; Return:     xax = HTREEITEM of the copy or 0 if failed.

Method SolutionManager.ItemCopy, uses xbx xdi xsi, hSrc:HTREEITEM, hParent:HTREEITEM, hInsertAfter:HTREEITEM
  local Item:TVITEM, hNew:HTREEITEM

  SetObject xsi
  m2m Item.hItem, hSrc, xax
  mov Item.mask_, TVIF_HANDLE or TVIF_IMAGE or TVIF_STATE or TVIF_PARAM
  mov Item.stateMask, TVIS_EXPANDED
  mov Item.lParam, 0
  invoke SendMessage, [xsi].TView.hWnd, TVM_GETITEM, 0, addr Item
  mov xbx, Item.lParam
  xor eax, eax
  .if xbx != NULL
    .if [xbx].PROJECTITEM.dType == PIT_GROUP
      ;Groups have no file name (the field holds flags, union)
      OCall xsi.ProjItemInsert, hParent, hInsertAfter, [xbx].PROJECTITEM.pDispName, NULL, \
                                [xbx].PROJECTITEM.dType, Item.iImage, 0
    .elseif [xbx].PROJECTITEM.dType == PIT_PROJECT || [xbx].PROJECTITEM.dType == PIT_SOLUTION
      OCall xsi.ProjItemInsert, hParent, hInsertAfter, [xbx].PROJECTITEM.pDispName, \
                                [xbx].PROJECTITEM.pFileName, [xbx].PROJECTITEM.dType, Item.iImage, 0
      .if xax != 0
        mov hNew, xax
        OCall xsi.GetItemData, hNew
        .if xax != NULL
          mov xdi, xax
          invoke StrNew, [xbx].PROJECTITEM.pDirPath
          mov [xdi].PROJECTITEM.pDirPath, xax
          invoke StrNew, [xbx].PROJECTITEM.pDescription
          mov [xdi].PROJECTITEM.pDescription, xax
          m2m [xdi].PROJECTITEM.dItemFlags, [xbx].PROJECTITEM.dItemFlags, eax
        .endif
        mov xax, hNew
      .endif
    .else
      OCall xsi.ProjItemInsert, hParent, hInsertAfter, [xbx].PROJECTITEM.pDispName, \
                                [xbx].PROJECTITEM.pFileName, [xbx].PROJECTITEM.dType, \
                                Item.iImage, [xbx].PROJECTITEM.hEditor
      .if xax != 0
        mov hNew, xax
        OCall xsi.GetItemData, hNew
        .if xax != NULL
          m2m [xax].PROJECTITEM.dItemKey, [xbx].PROJECTITEM.dItemKey, ecx
        .endif
        mov xax, hNew
      .endif
    .endif
    .if xax != 0
      mov hNew, xax
      ;Copy the children, keeping their order
      invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_CHILD, hSrc
      .while xax != 0
        mov xdi, xax
        OCall xsi.ItemCopy, xdi, hNew, TVI_LAST
        invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_NEXT, xdi
      .endw
      .ifBitSet Item.state, TVIS_EXPANDED
        invoke SendMessage, [xsi].TView.hWnd, TVM_EXPAND, TVE_EXPAND, hNew
      .endif
      mov xax, hNew
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.ItemDelete
; Purpose:    Delete a TreeView item. The solution item is never deleted. A group with files is only
;             deleted after a confirmation. A project is removed from the solution (ProjectRemove).
; Arguments:  Arg1: HTREEITEM or 0 for the selected item.
; Return:     eax = TRUE if the item was deleted, otherwise FALSE.

Method SolutionManager.ItemDelete, uses xbx xdi xsi, hItem:HTREEITEM
  local cBuffer[ADE_PATH_CHARS]:CHR

  SetObject xsi
  mov xdi, hItem
  .if xdi == 0
    invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_CARET, 0
    mov xdi, xax
  .endif
  xor eax, eax
  .if xdi != 0
    invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
    .if xdi != xax                                      ;Never delete the solution item
      OCall xsi.GetItemData, xdi
      .if xax != NULL
        mov xbx, xax
        .if [xbx].PROJECTITEM.dType == PIT_PROJECT
          OCall xsi.ProjectRemove, xdi                  ;Asks to save a changed project
          ExitMethod
        .elseif [xbx].PROJECTITEM.dType == PIT_GROUP
          invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_CHILD, xdi
          .if xax != 0
            invoke AppMsgBoxF, [xsi].hWnd, MB_OKCANCEL or MB_ICONWARNING, MSG_DELETE_GROUP, \
                              [xbx].PROJECTITEM.pDispName, NULL, NULL
            .if eax == IDCANCEL
              xor eax, eax
              ExitMethod
            .endif
          .endif
        .endif
      .endif
      OCall xsi.MarkDirty, xdi                          ;Mark the project before the item is gone
      invoke SendMessage, [xsi].TView.hWnd, TVM_DELETEITEM, 0, xdi
      OCall xsi.UpdateGui
      mov eax, TRUE
    .else
      xor eax, eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.GetGroupByIndex
; Purpose:    Retrieve the group HTREEITEM of a project by its index.
; Arguments:  Arg1: Project HTREEITEM.
;             Arg2: Index (0 = project, 1 = first group, 2 = second group, ...).
; Return:     xax = HTREEITEM.

Method SolutionManager.GetGroupByIndex, uses xbx xsi, hProject:HTREEITEM, dIndex:DWORD
  SetObject xsi
  mov xax, hProject
  .if dIndex != 0 && xax != 0
    invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_CHILD, hProject
    mov ebx, dIndex
    dec ebx
    .while ebx != 0 && xax != 0
      invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_NEXT, xax
      dec ebx
    .endw
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.GetNextFileItem
; Purpose:    Retrieve the next file item from the TreeView (pre-order traversal).
; Arguments:  Arg1: Last HTREEITEM (start with the scope item).
;             Arg2: Scope HTREEITEM (a project or the solution item). Items outside of this branch
;                   are not returned. 0 = whole TreeView.
; Return:     xax = Next HTREEITEM corresponding to a file or 0 if there are no more files.
;             xcx -> PROJECTITEM if xax != 0.

Method SolutionManager.GetNextFileItem, uses xbx xsi, hLastItem:HTREEITEM, hScope:HTREEITEM
  SetObject xsi
  mov xbx, hLastItem
  .while xbx != 0
    ;Next item in pre-order: first child, otherwise next sibling of the item or of a parent
    invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_CHILD, xbx
    .if xax != 0
      mov xbx, xax
    .else
      .while TRUE
        .if xbx == hScope
          xor ebx, ebx                                  ;Leaving the scope branch
          .break
        .endif
        invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_NEXT, xbx
        .if xax != 0
          mov xbx, xax
          .break
        .endif
        invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_PARENT, xbx
        mov xbx, xax
        .break .if xbx == 0
      .endw
      .break .if xbx == 0
    .endif
    OCall xsi.GetItemData, xbx
    .if xax != NULL
      .if [xax].PROJECTITEM.dType == PIT_FILE
        mov xcx, xax
        mov xax, xbx
        ExitMethod
      .endif
    .endif
  .endw
  xor eax, eax
  xor ecx, ecx
MethodEnd


; --------------------------------------------------------------------------------------------------
; Procedure:  SlnGroupIconsSync
; Purpose:    Recursively set the open/closed icon of the groups of a branch according to their
;             expansion state. TVM_EXPAND sends TVN_ITEMEXPANDED only the first time an item is
;             expanded (TVIS_EXPANDEDONCE), so programmatic expanding/collapsing (e.g. GroupsCollapse
;             and GroupsExpandRestore) doesn't update the icons in OnNotify.
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: Parent HTREEITEM.
; Return:     Nothing.

SlnGroupIconsSync proc uses xbx xsi pSlnMgr:POINTER, hParent:HTREEITEM
  local Item:TVITEM, dImage:DWORD

  mov xsi, pSlnMgr
  invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_CHILD, hParent
  .while xax != 0
    mov xbx, xax
    mov Item.hItem, xax
    mov Item.mask_, TVIF_HANDLE or TVIF_STATE or TVIF_PARAM or TVIF_IMAGE
    mov Item.stateMask, TVIS_EXPANDED
    mov Item.state, 0
    mov Item.lParam, 0
    invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETITEM, 0, addr Item
    mov xcx, Item.lParam
    .if xcx != NULL
      mov eax, [xcx].PROJECTITEM.dType
      .if eax == PIT_GROUP || eax == PIT_PROJECT || eax == PIT_SOLUTION
        .if eax == PIT_GROUP                            ;The solution and the projects keep theirs
          mov dImage, ICON_INDEX_GROUP_CLOSE
          .ifBitSet Item.state, TVIS_EXPANDED
            mov dImage, ICON_INDEX_GROUP_OPEN
          .endif
          mov eax, dImage
          .if eax != Item.iImage
            mov Item.iImage, eax
            mov Item.iSelectedImage, eax
            mov Item.mask_, TVIF_HANDLE or TVIF_IMAGE or TVIF_SELECTEDIMAGE
            invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_SETITEM, 0, addr Item
          .endif
        .endif
        invoke SlnGroupIconsSync, xsi, xbx              ;Nested groups
      .endif
    .endif
    invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_NEXT, xbx
  .endw
  ret
SlnGroupIconsSync endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnDragCollapse
; Purpose:    Recursively store the expansion state of the groups and projects of a branch and
;             collapse all groups (GroupsCollapse).
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: Parent HTREEITEM.
; Return:     Nothing.

SlnDragCollapse proc uses xbx xdi xsi pSlnMgr:POINTER, hParent:HTREEITEM
  local Item:TVITEM

  mov xsi, pSlnMgr
  invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_CHILD, hParent
  .while xax != 0
    mov xbx, xax
    mov Item.hItem, xax
    mov Item.mask_, TVIF_HANDLE or TVIF_STATE or TVIF_PARAM
    mov Item.stateMask, TVIS_EXPANDED
    mov Item.state, 0
    mov Item.lParam, 0
    invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETITEM, 0, addr Item
    mov xdi, Item.lParam
    .if xdi != NULL
      .if [xdi].PROJECTITEM.dType == PIT_GROUP          ;dFlags is only valid for groups (union)
        invoke SlnDragCollapse, xsi, xbx                ;Nested groups first
        .ifBitSet Item.state, TVIS_EXPANDED
          BitSet [xdi].PROJECTITEM.dFlags, PIF_EXPANDED
          invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_EXPAND, TVE_COLLAPSE, xbx
        .else
          BitClr [xdi].PROJECTITEM.dFlags, PIF_EXPANDED
        .endif
      .elseif [xdi].PROJECTITEM.dType == PIT_PROJECT
        .ifBitSet Item.state, TVIS_EXPANDED
          BitSet [xdi].PROJECTITEM.dItemFlags, PRF_DRAG_EXPANDED
        .else
          BitClr [xdi].PROJECTITEM.dItemFlags, PRF_DRAG_EXPANDED
        .endif
        invoke SlnDragCollapse, xsi, xbx
      .endif
    .endif
    invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_NEXT, xbx
  .endw
  ret
SlnDragCollapse endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnDragRestore
; Purpose:    Recursively restore the expansion state stored by SlnDragCollapse.
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: Parent HTREEITEM.
; Return:     Nothing.

SlnDragRestore proc uses xbx xdi xsi pSlnMgr:POINTER, hParent:HTREEITEM
  local dExpand:DWORD

  mov xsi, pSlnMgr
  invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_CHILD, hParent
  .while xax != 0
    mov xbx, xax
    OCall xsi::SolutionManager.GetItemData, xbx
    mov xdi, xax
    .if xdi != NULL
      .if [xdi].PROJECTITEM.dType == PIT_GROUP
        invoke SlnDragRestore, xsi, xbx
        .ifBitSet [xdi].PROJECTITEM.dFlags, PIF_EXPANDED
          invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_EXPAND, TVE_EXPAND, xbx
        .endif
      .elseif [xdi].PROJECTITEM.dType == PIT_PROJECT
        invoke SlnDragRestore, xsi, xbx
        mov dExpand, TVE_COLLAPSE
        .ifBitSet [xdi].PROJECTITEM.dItemFlags, PRF_DRAG_EXPANDED
          mov dExpand, TVE_EXPAND
        .endif
        invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_EXPAND, dExpand, xbx
        BitClr [xdi].PROJECTITEM.dItemFlags, PRF_DRAG_EXPANDED
      .endif
    .endif
    invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_NEXT, xbx
  .endw
  ret
SlnDragRestore endp

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.GroupsCollapse
; Purpose:    Collapse the groups of all projects (and of the solution) so that only the groups are
;             visible. Used while files are dragged over the Solution Manager.
;             If the groups are already collapsed (no GroupsExpandRestore since the last call), the
;             stored expansion state is kept, otherwise it would be overwritten by the collapsed one.
; Arguments:  None.
; Return:     Nothing.

Method SolutionManager.GroupsCollapse, uses xsi
  SetObject xsi
  .ifBitSet [xsi].dFlags, SMF_DRAG_COLLAPSED
    ExitMethod                                          ;Keep the stored expansion state
  .endif
  BitSet [xsi].dFlags, SMF_LOCK_DIRTY or SMF_DRAG_COLLAPSED   ;Temporary change, not a project change
  mov [xsi].hDragProject, 0
  invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_FIRSTVISIBLE, 0
  mov [xsi].hSavedFirstVisible, xax
  invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
  .if xax != 0
    invoke SlnDragCollapse, xsi, xax
    invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
    invoke SlnGroupIconsSync, xsi, xax                  ;Closed icons
  .endif
  BitClr [xsi].dFlags, SMF_LOCK_DIRTY
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.DragShowProject
; Purpose:    While files are dragged: expand the project under the cursor (its groups are visible)
;             and collapse all other projects. The project stays on the same row, so that the
;             cursor remains over it.
; Arguments:  Arg1: HTREEITEM under the cursor.
; Return:     Nothing.

Method SolutionManager.DragShowProject, uses xbx xdi xsi, hItem:HTREEITEM
  local dFrozen:DWORD
  local Rct:RECT, dItemHeight:DWORD, sdRow:SDWORD

  SetObject xsi
  invoke SlnScopeOf, xsi, hItem
  .if xax == 0 || xax == [xsi].hDragProject
    ExitMethod
  .endif
  mov xbx, xax
  invoke SlnIsProject, xsi, xbx
  .if eax == FALSE
    ExitMethod                                          ;Solution or its groups: no change
  .endif
  mov [xsi].hDragProject, xbx

  ;Row of the project in the view
  mov sdRow, -1
  mov dItemHeight, $32($invoke(SendMessage, [xsi].TView.hWnd, TVM_GETITEMHEIGHT, 0, 0))
  mov POINTER ptr Rct, xbx                              ;TVM_GETITEMRECT: HTREEITEM in the RECT
  invoke SendMessage, [xsi].TView.hWnd, TVM_GETITEMRECT, FALSE, addr Rct
  .if eax != FALSE && dItemHeight != 0
    mov eax, Rct.top
    .if SDWORD ptr eax >= 0
      xor edx, edx
      div dItemHeight
      mov sdRow, eax
    .endif
  .endif

  BitSet [xsi].dFlags, SMF_LOCK_DIRTY                   ;Temporary change, not a project change
  mov dFrozen, $32($invoke(ViewFreeze, [xsi].TView.hWnd))
  ;Collapse all other projects, expand this one
  invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
  .if xax != 0
    invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_CHILD, xax
    .while xax != 0
      mov xdi, xax
      invoke SlnIsProject, xsi, xdi
      .if eax != FALSE && xdi != xbx
        invoke SendMessage, [xsi].TView.hWnd, TVM_EXPAND, TVE_COLLAPSE, xdi
      .endif
      invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_NEXT, xdi
    .endw
  .endif
  invoke SendMessage, [xsi].TView.hWnd, TVM_EXPAND, TVE_EXPAND, xbx

  ;Keep the project on the same row
  .if sdRow >= 0
    mov xdi, xbx
    .while sdRow > 0
      invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_PREVIOUSVISIBLE, xdi
      .break .if xax == 0
      mov xdi, xax
      dec sdRow
    .endw
    invoke SendMessage, [xsi].TView.hWnd, TVM_SELECTITEM, TVGN_FIRSTVISIBLE, xdi
  .endif
  .if dFrozen != FALSE
    invoke SendMessage, [xsi].TView.hWnd, WM_SETREDRAW, TRUE, 0
  .endif
  invoke InvalidateRect, [xsi].TView.hWnd, NULL, TRUE
  invoke UpdateWindow, [xsi].TView.hWnd
  BitClr [xsi].dFlags, SMF_LOCK_DIRTY
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.GroupsExpandRestore
; Purpose:    Restore the groups and projects to their state before GroupsCollapse. The expansion
;             state is only restored once after each GroupsCollapse; further calls only show the
;             item and update the group icons.
; Arguments:  Arg1: HTREEITEM of the item we want to show. If zero, the original item before the
;             GroupsCollapse invocation is retored.
; Return:     Nothing.

Method SolutionManager.GroupsExpandRestore, uses xsi, hFirstVisible:HTREEITEM
  SetObject xsi
  BitSet [xsi].dFlags, SMF_LOCK_DIRTY                   ;Temporary change, not a project change
  mov [xsi].hDragProject, 0
  .ifBitSet [xsi].dFlags, SMF_DRAG_COLLAPSED
    BitClr [xsi].dFlags, SMF_DRAG_COLLAPSED
    invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
    .if xax != 0
      invoke SlnDragRestore, xsi, xax
    .endif
    ;Restore the original first visible item
    .if hFirstVisible == 0 && [xsi].hSavedFirstVisible != 0
      invoke SendMessage, [xsi].TView.hWnd, TVM_SELECTITEM, TVGN_FIRSTVISIBLE, [xsi].hSavedFirstVisible
    .endif
  .endif

  ;Show the requested item
  .if hFirstVisible != 0
    ;Expand the parents
    invoke SendMessage, [xsi].TView.hWnd, TVM_ENSUREVISIBLE, 0, hFirstVisible
    ;Make it visible
    invoke SendMessage, [xsi].TView.hWnd, TVM_SELECTITEM, TVGN_FIRSTVISIBLE, hFirstVisible
  .endif

  ;TVM_EXPAND and TVM_ENSUREVISIBLE don't always notify (OnNotify): set the group icons here
  invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
  .if xax != 0
    invoke SlnGroupIconsSync, xsi, xax
  .endif
  BitClr [xsi].dFlags, SMF_LOCK_DIRTY
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.Init
; Purpose:    Initialize the SolutionManager object.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Parent window HANDLE.
; Return:     Nothing.

Method SolutionManager.Init, uses xbx xsi, pOwner:POINTER, hParent:HWND
  SetObject xsi
  ACall xsi.Init, pOwner, NULL                          ;hWnd is set in WndProc
  ;WS_CLIPCHILDREN: the background is not erased below the tree (flicker while resizing)
  invoke CreateWindowEx, 0, offset szSolutionManager, $OfsCStr("Solution Manager"), \
                         WS_CHILD or WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, \
                         hParent, 0, hInstance, xsi
  BitSet [xsi].dFlags, SMF_EMPTY
  invoke ExpCreateTab, [xsi].hWnd                       ;Solution | Explorer
  invoke ShowWindow, [xsi].hWnd, SW_SHOWNORMAL

  OCall [xsi].DefaultGroups::%StrCollection.Init, xsi, 10,10, COL_MAX_CAPACITY
  OCall [xsi].DragDrop::Component.Init, xsi, NULL       ;Init component
  mov xbx, $New(IDropTarget)             ;Create IDropTarget interface
  OCall [xsi].DragDrop.Interfaces::Collection.Insert, xax
  OCall xbx::IDropTarget.Init, addr [xsi].DragDrop, [xsi].TView.hWnd

  ;RegisterDragDrop requires OleInitialize, which is called by the application (ADE.asm)
  invoke RegisterDragDrop, [xsi].TView.hWnd, xbx
  .if FAILED(eax)
    DbgWarning "SolutionManager: RegisterDragDrop failed, no file drag and drop"
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.OnCreate
; Purpose:    Event procedure for WM_CONTEXTMENU message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method SolutionManager.OnContextMenu, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local SceenPoint:POINT, tvht:TVHITTESTINFO, Item:TVITEM, hContextMenu:HMENU

  SetObject xsi
  mov xax, wParam
  .if xax != 0 && xax == hExpTree
    invoke ExpContextMenu, lParam                       ;ADE_Explorer.inc
    xor eax, eax
    ExitMethod
  .elseif xax != 0 && xax == hExpTab
    xor eax, eax
    ExitMethod
  .endif
  PntS2Pnt SceenPoint, lParam
  mov xbx, [xsi].pOwner
  .ifBitSet [xsi].dFlags, SMF_EMPTY
    invoke GetMenu, [xbx].$Obj(Application).hWnd
    mov hContextMenu, $invoke(GetSubMenu, xax, 1)
    invoke TrackPopupMenuEx, hContextMenu, TPM_LEFTALIGN or TPM_TOPALIGN or TPM_RIGHTBUTTON, \
                             SceenPoint.x, SceenPoint.y, [xbx].$Obj(Application).hWnd, NULL
    invoke PostMessage, [xbx].$Obj(Application).hWnd, WM_NULL, 0, 0  ;Fix: menu not popping up right

  .else
    ;Find out if the cursor is on an item
    s2s tvht.pt, SceenPoint, xax, xdx
    invoke ScreenToClient, [xsi].TView.hWnd, addr tvht.pt
    invoke SendMessage, [xsi].TView.hWnd, TVM_HITTEST, 0, addr tvht
    mov edx, 5                                          ;No item => solution context menu
    .if xax != 0
      mov Item.hItem, xax
      mov Item.mask_, TVIF_HANDLE or TVIF_PARAM
      invoke SendMessage, [xsi].TView.hWnd, TVM_SELECTITEM, TVGN_CARET, Item.hItem
      invoke SendMessage, [xsi].TView.hWnd, TVM_GETITEM, 0, addr Item
      mov xdx, Item.lParam
      mov ecx, [xdx].PROJECTITEM.dType
      .if ecx == PIT_GROUP
        mov edx, 1
      .elseif ecx == PIT_FILE
        mov edx, 2
      .elseif ecx == PIT_COMMAND
        mov edx, 3
      .elseif ecx == PIT_SCRIPT
        mov edx, 4
      .elseif ecx == PIT_SOLUTION
        mov edx, 5
      .else
        xor edx, edx                                    ;PIT_PROJECT
      .endif
    .endif
    ;CONTEXTMENU_PROJECT: 0 = PROJECT, 1 = GROUP, 2 = FILE, 3 = COMMAND, 4 = SCRIPT, 5 = SOLUTION
    mov hContextMenu, $invoke(GetSubMenu, [xbx].$Obj(Application).hMenuContextProject, edx)
    invoke TrackPopupMenuEx, hContextMenu, TPM_LEFTALIGN or TPM_TOPALIGN or TPM_RIGHTBUTTON, \
                             SceenPoint.x, SceenPoint.y, [xbx].$Obj(Application).hWnd, NULL
    invoke PostMessage, [xbx].$Obj(Application).hWnd, WM_NULL, 0, 0  ;Fix: menu not popping up right
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method SolutionManager.OnCreate, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  lea xbx, [xsi].IconImageList
  OCall xbx::MaskedImageList.Init, xsi, 16, 16, 8
  OCall xbx::MaskedImageList.IconLoadResource, $OfsCStr("ICON_OPEN")
  OCall xbx::MaskedImageList.IconLoadResource, $OfsCStr("ICON_SAVE")
  OCall xbx::MaskedImageList.IconLoadResource, $OfsCStr("ICON_CLOSE")
  OCall xbx::MaskedImageList.IconLoadResource, $OfsCStr("ICON_FOLDER_CLOSE")
  OCall xbx::MaskedImageList.IconLoadResource, $OfsCStr("ICON_FOLDER_OPEN")
  OCall xbx::MaskedImageList.IconLoadResource, $OfsCStr("ICON_FILE_CODE")
  OCall xbx::MaskedImageList.IconLoadResource, $OfsCStr("ICON_FILE_CMD")
  OCall xbx::MaskedImageList.IconLoadResource, $OfsCStr("ICON_FILE_SCP")
  OCall xbx::MaskedImageList.IconLoadResource, $OfsCStr("ICON_SOLUTION")      ;ICON_INDEX_SOLUTION
  OCall xbx::MaskedImageList.IconLoadResource, $OfsCStr("ICON_PROJECT")       ;ICON_INDEX_PROJECT
  OCall xbx::MaskedImageList.IconLoadResource, $OfsCStr("ICON_FILE_MISSING")  ;ICON_INDEX_MISSING

  ;WS_TABSTOP: a click sets the focus
  invoke CreateWindowEx, 0, offset szNeoTreeViewClass, NULL, \
                         WS_CHILD or WS_VISIBLE or WS_TABSTOP or SLNTVSTYLE, \
                         0, 0, 0, 0, [xsi].hWnd, 100, hInstance, NULL
  OCall [xsi].TView::WinPrimer.Init, xsi, xax
  invoke SendMessage, [xsi].TView.hWnd, TVM_SETIMAGELIST, 0, [xbx].$Obj(MaskedImageList).hImageList
  ;Double buffered drawing. This is a TreeView extended style (TVM_SETEXTENDEDSTYLE), not a window
  ;  extended style: given to CreateWindowEx as before, it was WS_EX_NOPARENTNOTIFY instead.
  invoke SendMessage, [xsi].TView.hWnd, TVM_SETEXTENDEDSTYLE, TVS_EX_DOUBLEBUFFER, TVS_EX_DOUBLEBUFFER
  ;<CTRL> + wheel: zoom (SlnTreeSubclass)
  invoke SetWindowSubclass, [xsi].TView.hWnd, offset SlnTreeSubclass, SLN_SUBCLASS_ID, xsi

  OCall xsi.SetColors                                   ;Defaults until ConfigLoad is called

  invoke DefWindowProc, [xsi].hWnd, WM_CREATE, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.OnLButtonUp
; Purpose:    Event procedure for WM_LBUTTONUP message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method SolutionManager.OnLButtonUp, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local hTarget:HTREEITEM, hParent:HTREEITEM, hAfter:HTREEITEM, hNew:HTREEITEM
  local dSrcType:DWORD, dCopy:DWORD, hSrcScope:HTREEITEM, hTgtScope:HTREEITEM
  local pSrcFull:PSTRING, hExisting:HTREEITEM, dDup:DWORD

  ANNOTATION use:wParam

;  DbgText "SolutionManager.OnLButtonUp"
  SetObject xsi
  ACall xsi.OnLButtonUp, wParam, lParam
  .if [xsi].dDragging != FALSE
    invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_DROPHILITE, 0
    mov hTarget, xax
    OCall xsi.DragEnd                                   ;Always end the drag operation
    m2z hNew
    m2z hParent
    ;CONTROL => copy instead of move
    xor eax, eax
    mov ecx, DWORD ptr wParam
    .if ecx & MK_CONTROL
      inc eax
    .endif
    mov dCopy, eax

    mov xax, hTarget
    .if xax != 0 && xax != [xsi].hDragSrcItem
      ;Get the type of the dragged item
      OCall xsi.GetItemData, [xsi].hDragSrcItem
      .if xax == NULL
        jmp @@Done
      .endif
      m2m dSrcType, [xax].PROJECTITEM.dType, ecx

      ;Get the drop target
      OCall xsi.GetItemData, hTarget
      .if xax == NULL
        jmp @@Done
      .endif
      mov xbx, xax                                      ;xbx -> Target PROJECTITEM

      ;<CTRL> inside the same project (or the solution): the user decides if the item is
      ;  duplicated or if the original is replaced (moved)
      mov dDup, FALSE
      .if dCopy != FALSE && dSrcType != PIT_PROJECT
        invoke SlnScopeOf, xsi, [xsi].hDragSrcItem
        mov hSrcScope, xax
        invoke SlnScopeOf, xsi, hTarget
        .if xax == hSrcScope && xax != 0
          invoke SlnAskDuplicate, xsi, [xsi].hDragSrcItem, hSrcScope
          .if eax == IDYES
            mov dDup, TRUE
          .elseif eax == IDNO
            mov dCopy, FALSE
          .else
            jmp @@Done                                  ;Nothing changes
          .endif
        .endif
      .endif

      .if dSrcType == PIT_PROJECT
        ;Projects are children of the solution item.
        ;  On the solution => first project, otherwise after the project of the target.
        OCall xsi.GetProjectOf, hTarget
        .if [xbx].PROJECTITEM.dType == PIT_SOLUTION || xax == 0
          ;Solution or one of its groups => first project (after the solution groups)
          invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
          mov hParent, xax
          invoke SlnLastGroup, xsi
          mov hAfter, xax
        .else
          mov hAfter, xax
          invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_PARENT, hAfter
          mov hParent, xax
        .endif
        mov xax, hAfter
        .if xax != [xsi].hDragSrcItem && hParent != 0
          OCall xsi.ItemCopy, [xsi].hDragSrcItem, hParent, hAfter   ;Copies the whole project
          mov hNew, xax
          .if xax != 0
            BitSet [xsi].dFlags, SMF_DIRTY              ;The project order is part of the solution
          .endif
        .endif

      .elseif dSrcType == PIT_GROUP
        ;Groups are children of a project. They can also be moved to another project.
        ;  On a project => first group, on a group => after it, on a file => after its group.
        .if [xbx].PROJECTITEM.dType == PIT_SOLUTION
          ;On the solution => after the last group of the solution
          m2m hParent, hTarget, xax
          invoke SlnLastGroup, xsi
          mov hAfter, xax
          jmp @@CopyGroup
        .endif
        .if [xbx].PROJECTITEM.dType != PIT_GROUP && [xbx].PROJECTITEM.dType != PIT_PROJECT
          invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_PARENT, hTarget
          mov hTarget, xax                              ;Group (or project) of the file
          OCall xsi.GetItemData, hTarget
          .if xax == NULL
            jmp @@Done
          .endif
          mov xbx, xax
        .endif
        .if [xbx].PROJECTITEM.dType == PIT_PROJECT
          m2m hParent, hTarget, xax
          mov hAfter, TVI_FIRST
        .else
          m2m hAfter, hTarget, xax
          invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_PARENT, hTarget
          mov hParent, xax
        .endif
@@CopyGroup:
        mov xax, hAfter
        .if xax != [xsi].hDragSrcItem && hParent != 0
          OCall xsi.MarkDirty, [xsi].hDragSrcItem       ;Source project
          OCall xsi.ItemCopy, [xsi].hDragSrcItem, hParent, hAfter   ;Copies the files too
          mov hNew, xax
          .if xax != 0
            ;Another project: drop the files that it already holds
            invoke SlnScopeOf, xsi, hNew
            mov hTgtScope, xax
            invoke SlnScopeOf, xsi, [xsi].hDragSrcItem
            .if xax != hTgtScope && hTgtScope != 0
              invoke SlnPruneDuplicates, xsi, hNew, hTgtScope
            .endif
          .endif
        .endif

      .else
        ;Files, commands and scripts are children of a group
        .if [xbx].PROJECTITEM.dType != PIT_PROJECT && [xbx].PROJECTITEM.dType != PIT_SOLUTION
          .if [xbx].PROJECTITEM.dType == PIT_GROUP
            m2m hParent, hTarget, xax
          .else
            invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_PARENT, hTarget
            mov hParent, xax
          .endif

          ;Already part of the target project (e.g. dragged back after a copy)? The user decides
          ;  if the existing item is replaced by the dropped one.
          m2z hExisting
          .if hParent != 0
            OCall xsi.GetItemFullFileName, [xsi].hDragSrcItem
            .if xax != NULL
              mov pSrcFull, xax
              invoke SlnScopeOf, xsi, hParent
              mov hTgtScope, xax
              .if xax != 0
                invoke SlnFindInBranch, xsi, hTgtScope, pSrcFull, [xsi].hDragSrcItem, 0
                mov hExisting, xax
              .endif
              invoke StrDispose, pSrcFull
            .endif
          .endif
          .if hExisting != 0
            invoke SlnAskReplace, xsi, hExisting, MB_YESNO   ;Item, group and project
            .if eax != IDYES
              invoke SendMessage, [xsi].TView.hWnd, TVM_SELECTITEM, TVGN_CARET, hExisting
              invoke SetFocus, [xsi].TView.hWnd
              jmp @@Done                                ;Nothing changes
            .endif
            ;Replace: remove the existing item, then move or copy as usual
            OCall xsi.MarkDirty, hExisting
            invoke SendMessage, [xsi].TView.hWnd, TVM_DELETEITEM, 0, hExisting
          .endif

          ;Only if the group changes (a duplicate can also be in the same group)
          invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_PARENT, [xsi].hDragSrcItem
          .if (xax != hParent || dDup != FALSE) && hParent != 0
            OCall xsi.MarkDirty, [xsi].hDragSrcItem     ;Source project
            OCall xsi.ItemCopy, [xsi].hDragSrcItem, hParent, TVI_SORT
            mov hNew, xax
          .endif
        .endif
      .endif

      .if hNew != 0
        ;A copy is not possible for a project (a project file can only be once in the solution)
        ;  and inside the same project or the solution (a file can only be once in a project).
        .if dCopy != FALSE && dDup == FALSE             ;A confirmed duplicate stays
          .if dSrcType == PIT_PROJECT
            mov dCopy, FALSE
          .else
            invoke SlnScopeOf, xsi, [xsi].hDragSrcItem
            mov hSrcScope, xax
            invoke SlnScopeOf, xsi, hNew
            .if xax == hSrcScope
              mov dCopy, FALSE                          ;Same project => move
            .endif
          .endif
        .endif
        ;Move: remove the original item (TVN_DELETEITEM frees its PROJECTITEMs)
        .if dCopy == FALSE
          invoke SendMessage, [xsi].TView.hWnd, TVM_DELETEITEM, 0, [xsi].hDragSrcItem
        .endif
        invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_PARENT, hNew
        invoke SendMessage, [xsi].TView.hWnd, TVM_EXPAND, TVE_EXPAND, xax
        invoke SendMessage, [xsi].TView.hWnd, TVM_SELECTITEM, TVGN_CARET, hNew
        invoke SetFocus, [xsi].TView.hWnd
        .if dSrcType != PIT_PROJECT
          OCall xsi.MarkDirty, hNew                     ;Target project
        .endif
        OCall xsi.UpdateGui
      .endif
    .endif
@@Done:
    mov [xsi].hDragSrcItem, 0
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.OnMouseMove
; Purpose:    Event procedure for WM_MOUSEMOVE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax: Zero if handled.

Method SolutionManager.OnMouseMove, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT, tvht:TVHITTESTINFO

  ANNOTATION use:wParam

;  DbgText "SolutionManager.OnMouseMove"
  SetObject xsi
  ACall xsi.OnMouseMove, wParam, lParam
  .if [xsi].dDragging != FALSE
    invoke GetAsyncKeyState, VK_ESCAPE
    .if ax & 8000h                                      ;Was BIT07: never set for a SHORT result
      OCall xsi.DragEnd                                 ;Cancel the drag operation
    .else
      PntS2Pnt Pnt, lParam
      invoke ClientToScreen, [xsi].hWnd, addr Pnt
      invoke ScreenToClient, [xsi].TView.hWnd, addr Pnt
      invoke SlnDragCopyUpdate, xsi                     ;CONTROL => "+" image
      invoke ImageList_DragMove, Pnt.x, Pnt.y
      ;Turn the dragged image off so the background can be refreshed.
      invoke ImageList_DragShowNolock, FALSE
      ;Find out if the cursor is on the item. If it is, highlight the item as a drop target.
      s2s POINT ptr tvht.pt, POINT ptr Pnt.x, xax, xdx
      invoke SendMessage, [xsi].TView.hWnd, TVM_HITTEST, 0, addr tvht
      .if xax != 0
        invoke SendMessage, [xsi].TView.hWnd, TVM_SELECTITEM, TVGN_DROPHILITE, tvht.hItem  ;Draw
      .elseif tvht.flags == TVHT_ABOVE
        invoke SendMessage, [xsi].TView.hWnd, WM_VSCROLL, SB_LINEUP, 0
      .elseif tvht.flags == TVHT_BELOW
        invoke SendMessage, [xsi].TView.hWnd, WM_VSCROLL, SB_LINEDOWN, 0
      .elseif tvht.flags == TVHT_TOLEFT
        invoke SendMessage, [xsi].TView.hWnd, WM_HSCROLL, SB_LINELEFT, 0
      .elseif tvht.flags == TVHT_TORIGHT
        invoke SendMessage, [xsi].TView.hWnd, WM_HSCROLL, SB_LINERIGHT, 0
      .endif
      ;Turn the dragged image on again
      invoke ImageList_DragShowNolock, TRUE
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.OnNotify
; Purpose:    Event procedure for WM_NOTIFY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.
; Link:       https://learn.microsoft.com/en-us/windows/win32/controls/drag-a-tree-view-item

Method SolutionManager.OnNotify, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local hImgList:HIMAGELIST, Item:TVITEM, cBuffer[ADE_PATH_CHARS]:CHR
  local pNameMsg:POINTER, pOldName:POINTER

;  DbgText "SolutionManager.OnNotify"
  SetObject xsi
  mov xbx, lParam
  mov xax, [xbx].NMHDR.hwndFrom
  .if xax != 0 && (xax == hExpTree || xax == hExpTab)
    invoke ExpNotify, xbx                               ;ADE_Explorer.inc
    ExitMethod
  .endif
  .if [xbx].NMHDR.code == TVN_BEGINDRAG
    m2m Item.hItem, [xbx].NMTREEVIEW.itemNew.hItem, xax
    mov Item.mask_, TVIF_PARAM
    invoke SendMessage, [xsi].TView.hWnd, TVM_GETITEM, 0, addr Item
    .if eax != FALSE
      mov xcx, Item.lParam
      .if [xcx].PROJECTITEM.dType == PIT_FILE || [xcx].PROJECTITEM.dType == PIT_COMMAND || \
          [xcx].PROJECTITEM.dType == PIT_SCRIPT || [xcx].PROJECTITEM.dType == PIT_GROUP || \
          [xcx].PROJECTITEM.dType == PIT_PROJECT
        ;Tell the tree-view control to create an image to use for dragging.
        mrm [xsi].hDragSrcItem, [xbx].NMTREEVIEW.itemNew.hItem, xax
        invoke AdeTreeDragImage, [xsi].TView.hWnd, xax
        mov hImgList, xax
        mov [xsi].hDragImgList, xax                     ;Destroyed in DragEnd
        ;Start the drag operation.
        invoke ImageList_BeginDrag, hImgList, 0, 0, 0
        invoke ImageList_DragEnter, [xsi].TView.hWnd, [xbx].NMTREEVIEW.ptDrag.x, [xbx].NMTREEVIEW.ptDrag.y

        ;Hide the mouse pointer, and direct mouse input to the parent window.
        invoke ShowCursor, FALSE
        invoke SetCapture, [xsi].hWnd                   ;Send messages to SolutionManager
        mov [xsi].dDragging, TRUE

        ;CONTROL => copy: the same image with a "+" badge (checked on mouse moves and by a timer)
        mov [xsi].hDragCopyImgList, 0
        mov xcx, Item.lParam
        .if [xcx].PROJECTITEM.dType != PIT_PROJECT       ;Projects can only be moved
          mov [xsi].hDragCopyImgList, $invoke(SlnDragCopyImage, hImgList)
        .endif
        mov [xsi].dDragCopy, FALSE
        mov pSlnDragMgr, xsi
        invoke SetTimer, [xsi].hWnd, SLN_IDT_DRAG, 50, offset SlnDragTimerProc
        invoke SlnDragCopyUpdate, xsi
      .endif
    .endif

  .elseif [xbx].NMHDR.code == TVN_SELCHANGED
    ;$(ItemPath) of the command items (see SlnExpandVars): the selected item. When a command gets
    ;  selected (the click before running it), the item selected before it is kept.
    mov xcx, [xbx].NMTREEVIEW.itemNew.lParam
    .if xcx != NULL && [xcx].PROJECTITEM.dType == PIT_COMMAND
      ;Previous item, unless it was a command too (then the stored one stays)
      mov xcx, [xbx].NMTREEVIEW.itemOld.lParam
      .if [xbx].NMTREEVIEW.itemOld.hItem != 0 && xcx != NULL
        .if [xcx].PROJECTITEM.dType != PIT_COMMAND
          invoke SlnSelFileSet, xsi, [xbx].NMTREEVIEW.itemOld.hItem
        .endif
      .endif
    .else
      invoke SlnSelFileSet, xsi, [xbx].NMTREEVIEW.itemNew.hItem
    .endif

  .elseif [xbx].NMHDR.code == TVN_DELETEITEM
    mov xax, [xbx].NMTREEVIEW.itemOld.hItem
    .if xax == hSlnSelFile && xax != 0                  ;$(ItemPath) item removed
      mov hSlnSelFile, 0
      mov cSlnSelFile, 0
    .endif
    .if xax == hSlnOpenedFrom
      mov hSlnOpenedFrom, 0
    .endif
    .if xax == hSlnRunFrom
      mov hSlnRunFrom, 0
    .endif
    .if xax == hSlnActiveProj
      mov hSlnActiveProj, 0
    .endif
    .if xax == hSlnFirstActive
      mov hSlnFirstActive, 0
    .endif
    .if xax == hSlnHotItem
      mov hSlnHotItem, 0
    .endif
    mov xbx, [xbx].NMTREEVIEW.itemOld.lParam
    .if xbx != NULL
      invoke StrDispose, [xbx].PROJECTITEM.pDispName    ;All items have a display name
      mov ecx, [xbx].PROJECTITEM.dType
      .if ecx != PIT_GROUP
        invoke StrDispose, [xbx].PROJECTITEM.pFileName  ;Groups use this field for flags (union)
      .endif
      invoke StrDispose, [xbx].PROJECTITEM.pDirPath     ;NULL for non-project items
      invoke StrDispose, [xbx].PROJECTITEM.pDescription
      MemFree xbx
    .endif

  .elseif [xbx].NMHDR.code == NM_DBLCLK
    mov xax, [xsi].TView.hWnd
    .if [xbx].NMHDR.hwndFrom == xax
      invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_CARET, 0
      .if xax != 0
        mov Item.hItem, xax
        mov Item.mask_, TVIF_HANDLE or TVIF_PARAM
        invoke SendMessage, [xsi].TView.hWnd, TVM_GETITEM, 0, addr Item
        .if eax != FALSE
          mov xbx, Item.lParam
          .if [xbx].PROJECTITEM.dType == PIT_FILE
            mov xdi, [xsi].pOwner                         ;xdi -> Application
            ;The project of this item becomes the "active" one (the file can be in several)
            m2m hSlnOpenedFrom, Item.hItem, xax
            mov hSlnRunFrom, 0                            ;Before: a command or script was run
            OCall xdi::Application.RequestOpenMarks
            .if [xbx].PROJECTITEM.hEditor != 0
              invoke IsWindow, [xbx].PROJECTITEM.hEditor  ;The editor may have been closed
              .if eax == FALSE
                mov [xbx].PROJECTITEM.hEditor, 0
              .endif
            .endif
            .if [xbx].PROJECTITEM.hEditor != 0
              mov xax, [xdi].$Obj(Application).pClientWnd
              invoke SendMessage, [xax].$Obj(ClientWnd).hWnd, WM_MDIACTIVATE, [xbx].PROJECTITEM.hEditor, 0
              mov xax, [xdi].$Obj(Application).pClientWnd
              invoke SendMessage, [xax].$Obj(ClientWnd).hWnd, WM_MDIGETACTIVE, 0, 0
              .if xax == [xbx].PROJECTITEM.hEditor
                ExitMethod
              .endif
            .endif
            OCall xsi.GetItemFullFileName, Item.hItem     ;Relative to the project directory
            .if xax != NULL
              mov xbx, xax
              OCall xdi::Application.LaunchEditor, xbx, SW_SHOW
              invoke StrDispose, xbx
            .endif

          .elseif [xbx].PROJECTITEM.dType == PIT_GROUP || [xbx].PROJECTITEM.dType == PIT_PROJECT || \
                  [xbx].PROJECTITEM.dType == PIT_SOLUTION
            ;Explicit toggle: the return value of this method (eax != 0) suppresses the default one
            invoke SendMessage, [xsi].TView.hWnd, TVM_EXPAND, TVE_TOGGLE, Item.hItem

          .elseif [xbx].PROJECTITEM.dType == PIT_COMMAND
            mov xcx, [xsi].pOwner
            invoke SendMessage, [xcx].$Obj(Application).hWnd, WM_COMMAND, IDM_PROJ_CMD_EXECUTE, 0

          .elseif [xbx].PROJECTITEM.dType == PIT_SCRIPT
            mov xcx, [xsi].pOwner
            invoke SendMessage, [xcx].$Obj(Application).hWnd, WM_COMMAND, IDM_PROJ_SCP_EXECUTE, 0

          .endif
        .endif
      .endif
    .endif

  .elseif [xbx].NMHDR.code == TVN_KEYDOWN
    mov xax, [xsi].TView.hWnd
    .if [xbx].NMHDR.hwndFrom == xax
      .if [xbx].NMTVKEYDOWN.wVKey == VK_DELETE
        OCall xsi.ItemDelete, 0                         ;Delete the selected item
      .elseif [xbx].NMTVKEYDOWN.wVKey == VK_INSERT
        OCall xsi.GroupNew                              ;Insert a new group
      .endif
    .endif

  .elseif [xbx].NMHDR.code == TVN_ITEMEXPANDED
    ;The rows below moved: redraw all rows with their right-aligned information (SlnDrawInfo)
    invoke InvalidateRect, [xsi].TView.hWnd, NULL, FALSE
    ;Manage the Group icon (the solution and the projects keep theirs)
    mov xcx, [xbx].NMTREEVIEW.itemNew.lParam
    .if xcx != NULL && [xcx].PROJECTITEM.dType == PIT_GROUP
      .ifBitSet [xbx].NMTREEVIEW.action, TVE_EXPAND
        mov Item.iImage, ICON_INDEX_GROUP_OPEN
        mov Item.iSelectedImage, ICON_INDEX_GROUP_OPEN
      .else
        mov Item.iImage, ICON_INDEX_GROUP_CLOSE
        mov Item.iSelectedImage, ICON_INDEX_GROUP_CLOSE
      .endif
      m2m Item.hItem, [xbx].NMTREEVIEW.itemNew.hItem, xax
      mov Item.mask_, TVIF_HANDLE or TVIF_IMAGE or TVIF_SELECTEDIMAGE
      invoke SendMessage, [xsi].TView.hWnd, TVM_SETITEM, 0, addr Item
    .endif

    ;The expansion state of groups is saved with the project, the one of projects with the
    ;  solution (not for temporary changes)
    .ifBitClr [xsi].dFlags, SMF_LOCK_DIRTY
      mov xcx, [xbx].NMTREEVIEW.itemNew.lParam
      .if xcx != NULL
        .if [xcx].PROJECTITEM.dType == PIT_GROUP
          OCall xsi.MarkDirty, [xbx].NMTREEVIEW.itemNew.hItem
        .else
          BitSet [xsi].dFlags, SMF_DIRTY
        .endif
        OCall xsi.UpdateGui
      .endif
    .endif

  .elseif [xbx].NMHDR.code == TVN_BEGINLABELEDIT
    ;Groups, projects and the solution can be renamed
    OCall xsi.GetItemData, [xbx + sizeof(NMHDR)].TVITEM.hItem
    mov edi, TRUE                                       ;Default: cancel the operation
    .if xax != NULL
      mov ecx, [xax].PROJECTITEM.dType
      .if ecx == PIT_GROUP || ecx == PIT_SOLUTION
        xor edi, edi
      .elseif ecx == PIT_PROJECT
        .ifBitClr [xax].PROJECTITEM.dItemFlags, PRF_MISSING
          xor edi, edi
        .endif
      .endif
    .endif
    .if edi == FALSE
      mov [xsi].hEdit, $invoke(SendMessage, [xsi].TView.hWnd, TVM_GETEDITCONTROL, 0, 0)
    .endif
    mov eax, edi

  .elseif [xbx].NMHDR.code == TVN_ENDLABELEDIT
    ;NMTVDISPINFO = NMHDR + TVITEM. pszText = NULL => editing was cancelled
    xor edi, edi                                        ;Default: reject the new text
    .if [xbx + sizeof(NMHDR)].TVITEM.pszText != NULL
      m2m Item.hItem, [xbx + sizeof(NMHDR)].TVITEM.hItem, xax
      mov Item.mask_, TVIF_HANDLE or TVIF_PARAM
      invoke SendMessage, [xsi].TView.hWnd, TVM_GETITEM, 0, addr Item
      .if Item.lParam != NULL
        invoke SlnIsBlank, [xbx + sizeof(NMHDR)].TVITEM.pszText
        .if eax != FALSE
          ;Empty name: rejected (the old name stays), then the label is edited again.
          ;  Esc in that edit keeps the old name.
          mov xcx, Item.lParam
          m2m pOldName, [xcx].PROJECTITEM.pDispName, xax
          mov pNameMsg, MSG_NAME_ITEM
          mov eax, [xcx].PROJECTITEM.dType
          .if eax == PIT_SOLUTION
            mov pNameMsg, MSG_NAME_SLN
          .elseif eax == PIT_PROJECT
            mov pNameMsg, MSG_NAME_PRJ
          .elseif eax == PIT_GROUP
            mov pNameMsg, MSG_NAME_GRP
          .endif
          invoke AppMsgBoxF, [xsi].TView.hWnd, MB_OK or MB_ICONWARNING, pNameMsg, pOldName, NULL, NULL
          invoke PostMessage, [xsi].TView.hWnd, TVM_EDITLABEL, 0, Item.hItem
        .else
          mov xcx, Item.lParam
          invoke StrReplaceWithCopy, addr [xcx].PROJECTITEM.pDispName, [xbx + sizeof(NMHDR)].TVITEM.pszText
          mov edi, TRUE                                 ;Accept: the TreeView sets the new label
        .endif
      .endif
    .endif
    mov [xsi].hEdit, 0
    .if edi != FALSE
      ;Solution name => solution, project name => project, group name => its project
      OCall xsi.MarkDirty, [xbx + sizeof(NMHDR)].TVITEM.hItem
      OCall xsi.UpdateGui
    .endif
    mov eax, edi

  .elseif [xbx].NMHDR.code == NM_CUSTOMDRAW
    ;File of the active Editor in blue
    mov xax, [xsi].TView.hWnd
    .if [xbx].NMHDR.hwndFrom != xax
      mov eax, CDRF_DODEFAULT
    .else
      mov eax, [xbx].NMTVCUSTOMDRAW.nmcd.dwDrawStage
      .if eax == CDDS_PREPAINT
        mov eax, CDRF_NOTIFYITEMDRAW
      .elseif eax == CDDS_ITEMPREPAINT
        mov xax, [xbx].NMTVCUSTOMDRAW.nmcd.lItemlParam  ;-> PROJECTITEM
        xor ecx, ecx
        .if xax != NULL && [xax].PROJECTITEM.dType == PIT_FILE
          .ifBitSet [xax].PROJECTITEM.dItemFlags, PRF_ACTIVE_FILE
            inc ecx                                     ;Every item of the file (several projects)
          .endif
        .endif
        .if ecx != 0
          m2m [xbx].NMTVCUSTOMDRAW.clrText, dSlnActive, ecx
          ;A selected item (it usually is, after opening it from the tree) gets a light
          ;  background instead of the highlight color, so the blue text stays readable.
          ;  High contrast: highlight colors of the system (SetColors).
          .ifBitSet [xbx].NMTVCUSTOMDRAW.nmcd.uItemState, CDIS_SELECTED
            m2m [xbx].NMTVCUSTOMDRAW.clrText, dSlnActiveSelText, ecx
            m2m [xbx].NMTVCUSTOMDRAW.clrTextBk, dSlnActiveSelBk, ecx
          .endif
          mov eax, CDRF_NEWFONT
        .else
          mov eax, CDRF_DODEFAULT
        .endif
        ;Right-aligned information: counts, "active", unsaved dots (post paint)
        or eax, CDRF_NOTIFYPOSTPAINT
      .elseif eax == CDDS_ITEMPOSTPAINT
        invoke SlnDrawInfo, xsi, xbx
        mov eax, CDRF_DODEFAULT
      .else
        mov eax, CDRF_DODEFAULT
      .endif
    .endif

  .else
    invoke DefWindowProc, [xsi].hWnd, WM_NOTIFY, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.OnSize
; Purpose:    Event procedure for WM_SIZE message. Places the tree and the toolbar.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.
; Note:       The layout was done in WM_PAINT before: each paint moved the children, which caused
;             further paints and a lot of flicker while resizing.

Method SolutionManager.OnSize, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local CtRect:RECT, dHeight:DWORD, dTop:DWORD, dLeft:DWORD

  ANNOTATION use:wParam lParam

  SetObject xsi
  invoke GetClientRect, [xsi].hWnd, addr CtRect
  mov ebx, CtRect.right
  sub ebx, CtRect.left                                  ;ebx = Width

  ;Tabs on top, tree: everything below them
  mov eax, CtRect.bottom
  sub eax, CtRect.top
  mov dHeight, eax
  invoke AdeScale, EXP_TAB_HEIGHT                       ;Solution | Explorer
  mov dTop, eax
  mov eax, dHeight
  sub eax, dTop
  .if SDWORD ptr eax < 0
    xor eax, eax
  .endif
  mov dHeight, eax
  .if [xsi].TView.hWnd != 0
    invoke SetWindowPos, [xsi].TView.hWnd, 0, CtRect.left, dTop, ebx, dHeight, \
                         SWP_NOZORDER or SWP_NOACTIVATE
    ;The right-aligned information (SlnDrawInfo) moves with the width: redraw all rows
    invoke InvalidateRect, [xsi].TView.hWnd, NULL, FALSE
  .endif
  .if hExpTree != 0
    invoke SetWindowPos, hExpTree, 0, CtRect.left, dTop, ebx, dHeight, SWP_NOZORDER or SWP_NOACTIVATE
  .endif
  .if hGitPanel != 0
    invoke SetWindowPos, hGitPanel, 0, CtRect.left, dTop, ebx, dHeight, SWP_NOZORDER or SWP_NOACTIVATE
  .endif
  .if hExpTab != 0
    mov eax, dTop
    shl eax, 16
    invoke SendMessage, hExpTab, TCM_SETITEMSIZE, 0, xax  ;Height of the tabs
    invoke SetWindowPos, hExpTab, 0, CtRect.left, CtRect.top, ebx, dTop, SWP_NOZORDER or SWP_NOACTIVATE
  .endif

  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  PrjAddExtension
; Purpose:    Append an extension (".adeprj", ".adesln") to a file name without extension.
; Arguments:  Arg1: -> File name (buffer of ADE_PATH_CHARS).
;             Arg2: -> Extension including the dot.
; Return:     Nothing.

PrjAddExtension proc uses xbx pFileName:PSTRING, pNewExt:PSTRING
  invoke PathFindExtension, pFileName
  .if CHR ptr [xax] == 0                                ;No extension
    mov xbx, xax
    invoke StrLength, pFileName
    .if eax < ADE_PATH_CHARS - 8
      invoke StrCopy, xbx, pNewExt
    .endif
  .endif
  ret
PrjAddExtension endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnBaseDir
; Purpose:    Get the directory that relative paths of a new project refer to: the directory of
;             the solution file or, for an untitled solution, of the workspace file.
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: -> Buffer (ADE_PATH_CHARS).
; Return:     eax = TRUE if a directory was found, otherwise FALSE.

SlnBaseDir proc uses xbx xsi pSlnMgr:POINTER, pBuffer:PSTRING
  local pFileName:PSTRING, hRoot:HTREEITEM

  mov xsi, pSlnMgr
  mov pFileName, NULL
  .ifBitClr [xsi].$Obj(SolutionManager).dFlags, SMF_EMPTY
    invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
    .if xax != 0
      mov hRoot, xax
      OCall xsi::SolutionManager.GetItemData, hRoot
      .if xax != NULL
        m2m pFileName, [xax].PROJECTITEM.pFileName, xcx
      .endif
    .endif
  .endif
  .if pFileName == NULL
    mov xax, [xsi].$Obj(SolutionManager).pOwner         ;xax -> Application
    m2m pFileName, [xax].$Obj(Application).pWspFile, xcx
  .endif
  .if pFileName != NULL
    invoke GetFullPathName, pFileName, ADE_PATH_CHARS, pBuffer, NULL
    .if eax != 0 && eax < ADE_PATH_CHARS
      invoke AdePathRemoveFileSpec, pBuffer
      mov xax, pBuffer
      .if CHR ptr [xax] != 0
        mov eax, TRUE
        ret
      .endif
    .endif
  .endif
  mov xcx, pBuffer
  mov CHR ptr [xcx], 0
  xor eax, eax
  ret
SlnBaseDir endp

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.ProjectCreateNew
; Purpose:    Create a new project in the solution, using the transfer buffers (pProjName, etc.)
;             filled by the ItemPropsDialog. Missing values are set to defaults. If there is no
;             solution, an untitled solution is created.
; Arguments:  None.
; Return:     xax = Project HTREEITEM or 0 if failed.

Method SolutionManager.ProjectCreateNew, uses xbx xdi xsi
  local hRoot:HTREEITEM, hProject:HTREEITEM, cBuffer[ADE_PATH_CHARS]:CHR, cPath[ADE_PATH_CHARS]:CHR, cFull[ADE_PATH_CHARS]:CHR
  local cBase[ADE_PATH_CHARS]:CHR, cDir[ADE_PATH_CHARS]:CHR, cRel[MAX_PATH]:CHR, dDirRelative:DWORD

;  DbgText "SolutionManager.ProjectCreateNew"
  SetObject xsi
  m2z hProject

  mov xax, [xsi].pProjDirPath
  .if xax != NULL
    invoke StrLength, xax
  .endif
  .if xax == 0                                          ;No path defined
    invoke StrReplaceWithCopy, addr [xsi].pProjDirPath, addr szLocalPath
  .endif

  ;Project name from Group "0"
  mov xax, [xsi].pProjName
  .if xax != NULL
    invoke StrLength, xax
  .endif
  .if xax == 0                                          ;No name defined
    .if [xsi].DefaultGroups.dCount != 0
      OCall [xsi].DefaultGroups::%StrCollection.ItemAt, 0
    .else
      lea xax, szProject
    .endif
    invoke StrReplaceWithCopy, addr [xsi].pProjName, xax
  .endif

  ;Base directory of relative paths: directory of the solution file, otherwise of the workspace
  ;  file. Without both, the user chooses the project file (the current directory is no base).
  invoke SlnBaseDir, xsi, addr cBase
  .if eax == FALSE
    OCall [xsi].pOwner::Application.FileDialogSave, MSG_FD_SAVE_NEW_PRJ, \
                                    $OfsCStrW("adeprj"), offset MultiProjSpec, MultiProjSpecCount, 2, \
                                    NULL, NULL
    .if xax == NULL
      xor eax, eax                                      ;Cancelled
      ExitMethod
    .endif
    mov xbx, xax
    invoke StrCCopy, addr cBase, xbx, lengthof cBase - 1
    mov xax, [xsi].pProjFileName
    .if xax != NULL
      invoke StrLength, xax
    .endif
    .if xax == 0
      invoke StrReplaceWithCopy, addr [xsi].pProjFileName, addr cBase   ;Chosen file
    .endif
    invoke StrDispose, xbx
    invoke AdePathRemoveFileSpec, addr cBase
  .endif

  ;Full project directory
  invoke ExpandEnvironmentStrings, [xsi].pProjDirPath, addr cBuffer, lengthof cBuffer
  .if eax == 0 || eax > lengthof cBuffer
    xor eax, eax
    ExitMethod
  .endif
  invoke PathIsRelative, addr cBuffer
  mov dDirRelative, eax
  invoke AdePathCombine, addr cDir, addr cBase, addr cBuffer   ;Absolute paths are kept
  .if xax == NULL
    xor eax, eax
    ExitMethod
  .endif

  ;Full project file name: by default "<project dir>\<name>.adeprj"
  mov xax, [xsi].pProjFileName
  .if xax != NULL
    invoke StrLength, xax
  .endif
  .if xax == 0
    lea xdi, cBuffer
    WriteF xdi, "¦ST.adeprj", [xsi].pProjName
    invoke AdePathCombine, addr cFull, addr cDir, addr cBuffer
  .else
    ;A name without a folder ("Test2.adeprj") goes to the project directory
    invoke PathFindFileName, [xsi].pProjFileName
    .if xax == [xsi].pProjFileName
      invoke AdePathCombine, addr cFull, addr cDir, [xsi].pProjFileName
    .else
      invoke AdePathCombine, addr cFull, addr cBase, [xsi].pProjFileName
    .endif
  .endif
  .if xax == NULL
    xor eax, eax
    ExitMethod
  .endif
  invoke PrjAddExtension, addr cFull, $OfsCStr(".adeprj")   ;"Test2" => "Test2.adeprj"
  invoke StrReplaceWithCopy, addr [xsi].pProjFileName, addr cFull

  ;The stored project directory is relative to the project file (see GetProjectBaseDir)
  .if dDirRelative != FALSE
    invoke StrCopy, addr cPath, addr cFull
    invoke AdePathRemoveFileSpec, addr cPath            ;Directory of the project file
    invoke StrIComp, addr cPath, addr cDir
    .if eax == 0
      invoke StrReplaceWithCopy, addr [xsi].pProjDirPath, addr szLocalPath   ;".\"
    .else
      mov cRel, 0
      invoke AdePathRelative, addr cRel, addr cPath, FILE_ATTRIBUTE_DIRECTORY, \
                              addr cDir, FILE_ATTRIBUTE_DIRECTORY
      .if eax != FALSE && cRel != 0
        invoke StrReplaceWithCopy, addr [xsi].pProjDirPath, addr cRel
      .else
        invoke StrReplaceWithCopy, addr [xsi].pProjDirPath, addr cDir      ;E.g. other drive
      .endif
    .endif
  .endif

  ;The same project file can only be once in the solution
  OCall xsi.FindProject, addr cFull
  .if xax != 0
    invoke SendMessage, [xsi].TView.hWnd, TVM_SELECTITEM, TVGN_CARET, xax
    invoke AppMsgBox, [xsi].hWnd, MSG_PROJ_FILE_IN_SLN, NULL, MB_OK or MB_ICONWARNING
    xor eax, eax
    ExitMethod
  .endif

  ;Create the project item in the solution
  OCall xsi.SolutionEnsure
  mov hRoot, xax
  OCall xsi.ProjItemInsert, hRoot, TVI_LAST, [xsi].pProjName, addr cFull, PIT_PROJECT, \
                            ICON_INDEX_PROJECT, 0
  .if xax == 0
    ExitMethod
  .endif
  mov hProject, xax
  OCall xsi.GetItemData, hProject
  mov xdi, xax
  invoke StrNew, [xsi].pProjDirPath
  mov [xdi].PROJECTITEM.pDirPath, xax
  invoke StrNew, [xsi].pProjDescription
  mov [xdi].PROJECTITEM.pDescription, xax
  mov [xdi].PROJECTITEM.dItemFlags, PRF_DIRTY           ;A new project has not been saved yet

  ;Create child items from Group "1".."n"
  xor ebx, ebx
  .while TRUE
    inc ebx
    .break .if ebx >= [xsi].DefaultGroups.dCount
    OCall [xsi].DefaultGroups::%StrCollection.ItemAt, ebx
    OCall xsi.ProjItemInsert, hProject, TVI_LAST, xax, NULL, PIT_GROUP, ICON_INDEX_GROUP_CLOSE, 0
  .endw

  ;Expand all items
  BitSet [xsi].dFlags, SMF_LOCK_DIRTY
  invoke SendMessage, [xsi].TView.hWnd, TVM_EXPAND, TVE_EXPAND, hRoot
  invoke SendMessage, [xsi].TView.hWnd, TVM_EXPAND, TVE_EXPAND, hProject
  invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_CHILD, hProject
  mov xbx, xax
  .While xbx != 0
    invoke SendMessage, [xsi].TView.hWnd, TVM_EXPAND, TVE_EXPAND, xbx
    invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_NEXT, xbx
    mov xbx, xax
  .endw
  BitClr [xsi].dFlags, SMF_LOCK_DIRTY
  invoke SendMessage, [xsi].TView.hWnd, TVM_SELECTITEM, TVGN_CARET, hProject

  BitSet [xsi].dFlags, SMF_DIRTY                        ;The solution has a new project

  ;Write the project file now, so it exists even if the solution is never saved
  OCall xsi.ProjectSaveTo, hProject, addr cFull
  .if eax == FALSE
    invoke AppMsgBoxF, [xsi].hWnd, MB_OK or MB_ICONERROR, MSG_PROJ_WRITE_FAIL, addr cFull, NULL, NULL
  .endif
  OCall xsi.UpdateGui
  mov xax, hProject
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.ProjectLoadFrom
; Purpose:    Load a project file and add it to the solution. If there is no solution, an untitled
;             solution is created.
; Arguments:  Arg1: -> File Name.
;             Arg2: Flags (PLF_XXX). PLF_FROM_SOLUTION: no messages, the solution is not marked as
;                   changed and a missing project is kept as an "unavailable" placeholder item.
; Return:     xax = Project HTREEITEM or 0 if failed.
;             xcx = HTREEITEM of the project if it was already part of the solution, otherwise 0.

Method SolutionManager.ProjectLoadFrom, uses xbx xdi xsi, pConfigFileName:PSTRING, dLoadFlags:DWORD
  local cConfigFileName[ADE_PATH_CHARS]:CHR, dLoaded:DWORD, cName[ADE_PATH_CHARS]:CHR
  local hRoot:HTREEITEM, hProject:HTREEITEM, dIndex:DWORD, dGroupExpand:DWORD
  local DskStream:$Obj(DiskStream), pParent:PJSON_PROPERTY, pChild:PJSON_PROPERTY, pGroups:PJSON_PROPERTY
  local pDispName:PSTRING, pFileName:PSTRING, dType:DWORD, dGroup:DWORD, dImage:DWORD
  local hParent:HTREEITEM, dOutdated:DWORD, cTitle[MAX_PATH]:CHR

  SetObject xsi
  mov dLoaded, FALSE
  mov dOutdated, FALSE                                  ;Only a version mismatch is "outdated"
  m2z hProject
  m2z pGroups
  invoke GetFullPathName, pConfigFileName, lengthof cConfigFileName - 1, addr cConfigFileName, NULL

  ;Already part of the solution?
  OCall xsi.FindProject, addr cConfigFileName
  .if xax != 0
    mov xbx, xax
    .ifBitClr dLoadFlags, PLF_FROM_SOLUTION
      invoke SendMessage, [xsi].TView.hWnd, TVM_SELECTITEM, TVGN_CARET, xbx
    .endif
    xor eax, eax
    mov xcx, xbx                                        ;xcx = Existing project
    ExitMethod
  .endif

  OCall xsi.SolutionEnsure
  mov hRoot, xax

  invoke FileExist, addr cConfigFileName
  .if eax == FALSE
    .ifBitClr dLoadFlags, PLF_FROM_SOLUTION
      invoke AppMsgBoxTV, MSG_NO_PROJ_FILE, MSG_DEFAULTS, MB_ICONWARNING
    .endif
    jmp @@Placeholder
  .endif

  New DskStream::DiskStream
  OCall DskStream::DiskStream.Init, xsi, addr cConfigFileName, GENERIC_READ, \
                                    -1, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0
  mov xbx, $New(Json)
  OCall xbx::Json.Init, xsi
  OCall xbx::Json.Read, addr DskStream

  ;Identification
  OCall xbx::Json.GetProperty, addr [xbx].$Obj(Json).RootProperty, addr szIdentification
  cmp xax, NULL
  je @@Error
  mov pParent, xax
  JsonValue pParent, addr szDescription
  cmp xax, NULL
  je @@Error
  invoke StrComp, xax, addr szDescADEP
  cmp eax, 0
  jne @@Error
  JsonValue pParent, addr szVersion
  cmp xax, NULL
  je @@Error
  invoke GetVersionFromString, xax
  .if eax != [xsi].dReqMainVersion || ecx < [xsi].dMinSubVersion
    mov dOutdated, TRUE
    jmp @@Error
  .endif

  ;Project
  OCall xbx::Json.GetProperty, addr [xbx].$Obj(Json).RootProperty, addr szProject
  cmp xax, NULL
  je @@Error
  mov pParent, xax
  JsonValue pParent, addr szName
  .if xax != NULL
    .if CHR ptr [xax] == 0
      xor eax, eax                                      ;Empty name => as missing
    .endif
  .endif
  .if xax == NULL                                       ;No name: the name of the project file
    invoke SlnFileTitle, addr cTitle, addr cConfigFileName, lengthof cTitle
    lea xax, cTitle
    .if CHR ptr [xax] == 0
      lea xax, szProject
    .endif
  .endif
  mov pDispName, xax                                    ;(xax may be used to pass stack args)
  OCall xsi.ProjItemInsert, hRoot, TVI_LAST, pDispName, addr cConfigFileName, PIT_PROJECT, \
                            ICON_INDEX_PROJECT, 0
  cmp xax, 0
  je @@Error
  mov hProject, xax
  OCall xsi.GetItemData, hProject
  mov xdi, xax                                          ;xdi -> Project PROJECTITEM
  JsonValue pParent, addr szPath
  .if xax == NULL
    lea xax, szLocalPath
  .endif
  invoke StrReplaceWithCopy, addr [xdi].PROJECTITEM.pDirPath, xax
  JsonValue pParent, addr szDescription
  invoke StrReplaceWithCopy, addr [xdi].PROJECTITEM.pDescription, xax

  ;Groups
  OCall xbx::Json.GetProperty, addr [xbx].$Obj(Json).RootProperty, addr szGroups
  mov pGroups, xax
  .if xax != NULL
    mov dIndex, 0
    .while TRUE
      OCall xbx::Json.GetArrayItem, pGroups, dIndex
      .break .if xax == NULL
      mov pChild, xax
      JsonValue pChild, addr szName
      .if xax == NULL
        mov xax, $OfsCStr("Group")
      .endif
      mov pDispName, xax
      OCall xsi.ProjItemInsert, hProject, TVI_LAST, pDispName, NULL, PIT_GROUP, ICON_INDEX_GROUP_CLOSE, 0
      inc dIndex
    .endw
  .endif

  ;Files, commands and scripts
  OCall xbx::Json.GetProperty, addr [xbx].$Obj(Json).RootProperty, addr szFiles
  .if xax != NULL
    mov pParent, xax
    mov dIndex, 0
    .while TRUE
      OCall xbx::Json.GetArrayItem, pParent, dIndex
      .break .if xax == NULL
      mov pChild, xax
      inc dIndex
      JsonValue pChild, addr szFileName
      .continue .if xax == NULL                         ;Invalid entry => skip it
      mov pFileName, xax
      JsonValue pChild, addr szDispName
      .if xax == NULL
        mov xax, pFileName
      .endif
      mov pDispName, xax
      mov dType, PIT_FILE
      JsonValue pChild, addr szType
      .if xax != NULL
        invoke dec2dword, xax
        mov dType, eax
      .endif
      .if dType != PIT_FILE && dType != PIT_COMMAND && dType != PIT_SCRIPT
        mov dType, PIT_FILE                             ;Never accept group/project types here
      .endif
      mov dGroup, 0
      JsonValue pChild, addr szGroup
      .if xax != NULL
        invoke dec2dword, xax
        mov dGroup, eax
      .endif
      OCall xsi.GetGroupByIndex, hProject, dGroup
      .if xax == 0
        mov xax, hProject                               ;Unknown group => project
      .endif
      mov hParent, xax
      mov dImage, ICON_INDEX_FILE
      .if dType == PIT_COMMAND
        mov dImage, ICON_INDEX_CMD
      .elseif dType == PIT_SCRIPT
        mov dImage, ICON_INDEX_SCP
      .endif
      OCall xsi.ProjItemInsert, hParent, TVI_SORT, pDispName, pFileName, dType, dImage, 0
      invoke SlnItemTypeCheck, xsi, xax                 ;Binary file => command
      invoke KeyItemLoad, xsi, xax, xbx, pChild              ;"Key"
    .endw
  .endif

  ;Bookmarks of the files of this project
  invoke BmLoadFromJson, xsi, xbx, hProject
  invoke KeyItemsUpdate                                 ;Keys of the items => accelerators

  ;Always expand the solution and the project item
  BitSet [xsi].dFlags, SMF_LOCK_DIRTY
  invoke SendMessage, [xsi].TView.hWnd, TVM_EXPAND, TVE_EXPAND, hRoot
  invoke SendMessage, [xsi].TView.hWnd, TVM_EXPAND, TVE_EXPAND, hProject

  ;Expand groups according to the configuration
  .if pGroups != NULL
    mov dIndex, 0
    .while TRUE
      OCall xbx::Json.GetArrayItem, pGroups, dIndex
      .break .if xax == NULL
      mov pChild, xax
      inc dIndex
      JsonValue pChild, addr szExpanded
      .continue .if xax == NULL
      invoke StrComp, xax, addr JSON_FALSE
      mov dGroupExpand, eax
      OCall xsi.GetGroupByIndex, hProject, dIndex       ;xax = HTREEITEM
      .if xax != 0 && dGroupExpand != 0
        invoke SendMessage, [xsi].TView.hWnd, TVM_EXPAND, TVE_EXPAND, xax
      .endif
    .endw
  .endif
  BitClr [xsi].dFlags, SMF_LOCK_DIRTY
  mov dLoaded, TRUE

@@Error:
  Destroy xbx
  OCall DskStream::DiskStream.Done
  .if dLoaded == FALSE
    .if hProject != 0
      BitSet [xsi].dFlags, SMF_LOCK_DIRTY
      invoke SendMessage, [xsi].TView.hWnd, TVM_DELETEITEM, 0, hProject   ;Partially loaded
      BitClr [xsi].dFlags, SMF_LOCK_DIRTY
      m2z hProject
    .endif
    .ifBitClr dLoadFlags, PLF_FROM_SOLUTION
      .if dOutdated != FALSE
        invoke AppMsgBoxTV, MSG_OLD_PROJ, MSG_DEFAULTS_REQ, MB_ICONWARNING
      .else
        invoke AppMsgBoxTV, MSG_INVALID_PROJ, MSG_NOT_ADE_PROJ, MB_ICONERROR
      .endif
    .endif
  .endif

@@Placeholder:
  .if dLoaded == FALSE
    .ifBitSet dLoadFlags, PLF_FROM_SOLUTION
      ;Keep the reference in the solution, but mark the project as not available
      mov pDispName, $invoke(PathFindFileName, addr cConfigFileName)
      lea xdi, cName
      WriteF xdi, "¦ST¦ST", pDispName, offset szUnavailable
      OCall xsi.ProjItemInsert, hRoot, TVI_LAST, addr cName, addr cConfigFileName, PIT_PROJECT, \
                                ICON_INDEX_PROJECT, 0
      mov hProject, xax
      OCall xsi.GetItemData, hProject
      .if xax != NULL
        mov [xax].PROJECTITEM.dItemFlags, PRF_MISSING
      .endif
    .else
      ;Nothing loaded: an untitled solution without projects is closed again
      OCall xsi.GetProjectCount
      .if eax == 0
        OCall xsi.GetItemData, hRoot
        .if xax != NULL
          .if [xax].PROJECTITEM.pFileName == NULL
            OCall xsi.SolutionClose
          .endif
        .endif
      .endif
    .endif
  .else
    .ifBitClr dLoadFlags, PLF_FROM_SOLUTION
      BitSet [xsi].dFlags, SMF_DIRTY                    ;The solution has a new project
      invoke SendMessage, [xsi].TView.hWnd, TVM_SELECTITEM, TVGN_CARET, hProject
      invoke SendMessage, [xsi].TView.hWnd, TVM_SELECTITEM, TVGN_FIRSTVISIBLE, hProject
    .endif
  .endif

  .ifBitClr dLoadFlags, PLF_FROM_SOLUTION
    OCall xsi.UpdateGui
  .endif
  mov xax, hProject
  xor ecx, ecx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.ProjectSave
; Purpose:    Save a project to its own file if it has unsaved changes.
; Arguments:  Arg1: Project HTREEITEM or 0 for the current project.
; Return:     eax = TRUE if succeeded or nothing to save, otherwise FALSE.

Method SolutionManager.ProjectSave, uses xbx xsi, hProject:HTREEITEM
  local cFileName[ADE_PATH_CHARS]:CHR

;  DbgText "SolutionManager.ProjectSave"
  SetObject xsi
  mov xax, hProject
  .if xax == 0
    OCall xsi.GetCaretProject
  .endif
  mov xbx, xax
  OCall xsi.GetItemData, xbx
  .if xax == NULL
    xor eax, eax
  .elseif [xax].PROJECTITEM.dType != PIT_PROJECT
    xor eax, eax
  .else
    mov ecx, [xax].PROJECTITEM.dItemFlags
    .if (ecx & PRF_DIRTY) && !(ecx & PRF_MISSING) && [xax].PROJECTITEM.pFileName != NULL
      invoke StrCCopy, addr cFileName, [xax].PROJECTITEM.pFileName, lengthof cFileName - 1
      OCall xsi.ProjectSaveTo, xbx, addr cFileName
    .else
      mov eax, TRUE                                     ;Nothing to save
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.ProjectSaveTo
; Purpose:    Save a project to a file (always written). The file becomes the project file.
; Arguments:  Arg1: Project HTREEITEM.
;             Arg2: -> File Name.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

SaveGroups proc uses xbx hTreeView:HWND, hParent:HTREEITEM, pJson:$ObjPtr(Json), pParent:PJSON_PROPERTY
  local Item:TVITEM, pExpanded:PSTRING, pChild:PJSON_PROPERTY

  mov Item.mask_, TVIF_HANDLE or TVIF_STATE or TVIF_PARAM
  mov Item.stateMask, TVIS_EXPANDED
  invoke SendMessage, hTreeView, TVM_GETNEXTITEM, TVGN_CHILD, hParent
  .while xax != 0
    mov Item.hItem, xax
    invoke SendMessage, hTreeView, TVM_GETITEM, 0, addr Item
    mov xbx, Item.lParam
    .if [xbx].PROJECTITEM.dType == PIT_GROUP
      lea xax, JSON_FALSE
      .ifBitSet Item.state, TVIS_EXPANDED
        lea xax, JSON_TRUE
      .endif
      mov pExpanded, xax
      mov pChild, $OCall(pJson::Json.AddObject, pParent, NULL)
      OCall pJson::Json.AddData, pChild, addr szName, JSON_TYPE_STRING, [xbx].PROJECTITEM.pDispName
      OCall pJson::Json.AddData, pChild, addr szExpanded, JSON_TYPE_BOOLEAN, pExpanded
    .endif
    invoke SendMessage, hTreeView, TVM_GETNEXTITEM, TVGN_NEXT, Item.hItem
  .endw
  ret
SaveGroups endp

SaveFilesInBranch proc uses xbx hTreeView:HWND, hParent:HTREEITEM, pJson:$ObjPtr(Json), pParent:PJSON_PROPERTY, pGroupCounter:POINTER
  local Item:TVITEM, cBuffer[ADE_PATH_CHARS]:CHR, pChild:PJSON_PROPERTY

  mov Item.mask_, TVIF_HANDLE or TVIF_PARAM
  invoke SendMessage, hTreeView, TVM_GETNEXTITEM, TVGN_CHILD, hParent
  .while xax != 0
    mov Item.hItem, xax
    invoke SendMessage, hTreeView, TVM_GETITEM, 0, addr Item
    mov xbx, Item.lParam
    .if [xbx].PROJECTITEM.dType == PIT_GROUP
      mov xax, pGroupCounter
      inc DWORD ptr [xax]
      invoke SaveFilesInBranch, hTreeView, Item.hItem, pJson, pParent, pGroupCounter
    .else
      mov pChild, $OCall(pJson::Json.AddObject, pParent, NULL)
      OCall pJson::Json.AddData, pChild, addr szDispName, JSON_TYPE_STRING, [xbx].PROJECTITEM.pDispName
      invoke AdePathToVars, [xbx].PROJECTITEM.pFileName, addr cBuffer, lengthof cBuffer  ;Variables
      OCall pJson::Json.AddData, pChild, addr szFileName, JSON_TYPE_STRING, addr cBuffer
      invoke dword2dec, addr cBuffer, [xbx].PROJECTITEM.dType
      OCall pJson::Json.AddData, pChild, addr szType, JSON_TYPE_NUMBER, addr cBuffer
      mov xax, pGroupCounter
      invoke dword2dec, addr cBuffer, DWORD ptr [xax]
      OCall pJson::Json.AddData, pChild, addr szGroup, JSON_TYPE_NUMBER, addr cBuffer
      .if [xbx].PROJECTITEM.dItemKey != 0
        invoke KeyItemToText, addr cBuffer, [xbx].PROJECTITEM.dItemKey
        OCall pJson::Json.AddData, pChild, addr szKey, JSON_TYPE_STRING, addr cBuffer
      .endif
    .endif
    invoke SendMessage, hTreeView, TVM_GETNEXTITEM, TVGN_NEXT, Item.hItem
  .endw
  ret
SaveFilesInBranch endp

Method SolutionManager.ProjectSaveTo, uses xbx xdi xsi, hProject:HTREEITEM, pConfigFileName:PSTRING
  local cConfigFileName[ADE_PATH_CHARS]:CHR, dGroupCounter:DWORD
  local DskStream:$Obj(DiskStream), pParent:PJSON_PROPERTY
  local cEmpty:CHR, pName:PSTRING, pPath:PSTRING, pDesc:PSTRING, cDirName[ADE_PATH_CHARS]:CHR
  local cPathVar[ADE_PATH_CHARS]:CHR

;  DbgText "SolutionManager.ProjectSaveTo"
  SetObject xsi
  OCall xsi.GetItemData, hProject
  .if xax == NULL
    xor eax, eax
    ExitMethod
  .endif
  .if [xax].PROJECTITEM.dType != PIT_PROJECT
    xor eax, eax
    ExitMethod
  .endif
  mov xdi, xax                                          ;xdi -> Project PROJECTITEM

  ;Missing strings are written as empty strings
  mov cEmpty, 0
  lea xcx, cEmpty
  mov xax, [xdi].PROJECTITEM.pDispName
  .if xax == NULL
    mov xax, xcx
  .endif
  mov pName, xax
  mov xax, [xdi].PROJECTITEM.pDirPath
  .if xax == NULL
    mov xax, xcx
  .endif
  mov xcx, xax
  invoke AdePathToVars, xcx, addr cPathVar, lengthof cPathVar   ;Variables for the start
  lea xax, cPathVar
  mov pPath, xax
  mov xax, [xdi].PROJECTITEM.pDescription
  .if xax == NULL
    mov xax, xcx
  .endif
  mov pDesc, xax

  invoke GetFullPathName, pConfigFileName, lengthof cConfigFileName - 1, addr cConfigFileName, NULL
  .if eax == 0 || eax >= lengthof cConfigFileName - 1
    xor eax, eax
    ExitMethod
  .endif

  ;The project directory may not exist yet
  invoke StrCopy, addr cDirName, addr cConfigFileName
  invoke AdePathRemoveFileSpec, addr cDirName
  .if cDirName != 0
    invoke SHCreateDirectoryEx, NULL, addr cDirName, NULL   ;Error if it exists => ignored
  .endif

  New DskStream::DiskStream
  OCall DskStream::DiskStream.Init, xsi, addr cConfigFileName, GENERIC_WRITE, \
                                    -1, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0
  mov xbx, $New(Json)
  OCall xbx::Json.Init, xsi
  mov [xbx].$Obj(Json).RootProperty.dType, JSON_TYPE_OBJECT

  ;Save "Identification" data
  mov pParent, $OCall(xbx::Json.AddObject, addr [xbx].$Obj(Json).RootProperty, addr szIdentification)
  OCall xbx::Json.AddData, pParent, addr szDescription, JSON_TYPE_STRING, addr szDescADEP
  OCall xbx::Json.AddData, pParent, addr szVersion, JSON_TYPE_STRING, $OfsCStr("1.0")

  ;Save "Project" data
  mov pParent, $OCall(xbx::Json.AddObject, addr [xbx].$Obj(Json).RootProperty, addr szProject)
  OCall xbx::Json.AddData, pParent, addr szName, JSON_TYPE_STRING, pName
  OCall xbx::Json.AddData, pParent, addr szPath, JSON_TYPE_STRING, pPath
  OCall xbx::Json.AddData, pParent, addr szDescription, JSON_TYPE_STRING, pDesc

  ;Save "Groups" data
  mov pParent, $OCall(xbx::Json.AddArray, addr [xbx].$Obj(Json).RootProperty, addr szGroups)
  invoke SaveGroups, [xsi].TView.hWnd, hProject, xbx, pParent

  ;Save "Files" data
  mov pParent, $OCall(xbx::Json.AddArray, addr [xbx].$Obj(Json).RootProperty, addr szFiles)
  mov dGroupCounter, 0
  invoke SaveFilesInBranch, [xsi].TView.hWnd, hProject, xbx, pParent, addr dGroupCounter

  ;Save "Bookmarks" of the files of this project
  invoke BmSaveToJson, xsi, xbx, hProject

  OCall xbx::Json.Write, addr DskStream
  Destroy xbx
  OCall DskStream::DiskStream.Truncate
  OCall DskStream::DiskStream.Done
  invoke PathFileExists, addr cConfigFileName
  .if eax == FALSE
    xor eax, eax                                        ;Could not be written
    ExitMethod
  .endif

  ;A new file name changes the solution, which references the project file
  xor eax, eax
  .if [xdi].PROJECTITEM.pFileName != NULL
    invoke StrIComp, [xdi].PROJECTITEM.pFileName, addr cConfigFileName
  .endif
  .if eax != 0 || [xdi].PROJECTITEM.pFileName == NULL
    invoke StrReplaceWithCopy, addr [xdi].PROJECTITEM.pFileName, addr cConfigFileName
    BitSet [xsi].dFlags, SMF_DIRTY
  .endif
  BitClr [xdi].PROJECTITEM.dItemFlags, PRF_DIRTY or PRF_MISSING
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.ProjectExportAsSolution
; Purpose:    Save a project (to its own file) and write a new solution file that contains only
;             this project. The current solution is not changed.
; Arguments:  Arg1: Project HTREEITEM or 0 for the current project.
;             Arg2: -> Solution file name.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method SolutionManager.ProjectExportAsSolution, uses xbx xsi, hProject:HTREEITEM, pSlnFileName:PSTRING
  local dResult:DWORD

  SetObject xsi
  mov dResult, FALSE
  mov xax, hProject
  .if xax == 0
    OCall xsi.GetCaretProject
  .endif
  mov xbx, xax
  .if xbx != 0
    OCall xsi.ProjectSave, xbx                          ;The project file must be up to date
    .if eax != FALSE
      OCall xsi.SolutionWrite, pSlnFileName, xbx
      mov dResult, eax
    .endif
  .endif
  OCall xsi.UpdateGui
  mov eax, dResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.ProjectPropsGet
; Purpose:    Copy the properties of a project to the transfer buffers (pProjName, etc.).
; Arguments:  Arg1: Project HTREEITEM or 0 for the current project.
; Return:     xax = Project HTREEITEM or 0 if there is no project.

Method SolutionManager.ProjectPropsGet, uses xbx xdi xsi, hProject:HTREEITEM
  SetObject xsi
  mov xax, hProject
  .if xax == 0
    OCall xsi.GetCaretProject
  .endif
  mov xbx, xax
  OCall xsi.GetItemData, xbx
  .if xax != NULL
    mov xdi, xax
    invoke StrReplaceWithCopy, addr [xsi].pProjName, [xdi].PROJECTITEM.pDispName
    invoke StrReplaceWithCopy, addr [xsi].pProjFileName, [xdi].PROJECTITEM.pFileName
    invoke StrReplaceWithCopy, addr [xsi].pProjDirPath, [xdi].PROJECTITEM.pDirPath
    invoke StrReplaceWithCopy, addr [xsi].pProjDescription, [xdi].PROJECTITEM.pDescription
    mov xax, xbx
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.SolutionPropsGet
; Purpose:    Copy the properties of the solution to the transfer buffers (pProjName, etc.).
; Arguments:  None.
; Return:     xax = Solution HTREEITEM or 0 if there is no solution.

Method SolutionManager.SolutionPropsGet, uses xbx xdi xsi
  SetObject xsi
  xor ebx, ebx
  .ifBitClr [xsi].dFlags, SMF_EMPTY
    invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
    mov xbx, xax
    .if xbx != 0
      OCall xsi.GetItemData, xbx
      .if xax != NULL
        mov xdi, xax
        invoke StrReplaceWithCopy, addr [xsi].pProjName, [xdi].PROJECTITEM.pDispName
        invoke StrReplaceWithCopy, addr [xsi].pProjFileName, [xdi].PROJECTITEM.pFileName
        invoke StrReplaceWithCopy, addr [xsi].pProjDirPath, NULL
        invoke StrReplaceWithCopy, addr [xsi].pProjDescription, [xdi].PROJECTITEM.pDescription
      .else
        xor ebx, ebx
      .endif
    .endif
  .endif
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.SolutionPropsSet
; Purpose:    Apply the transfer buffers (pProjName, etc.) to the solution. A new file name saves
;             the solution to this file (relative names refer to the current solution directory,
;             ".adesln" is added if the name has no extension).
; Arguments:  Arg1: Solution HTREEITEM.
; Return:     eax = TRUE if succeeded, otherwise FALSE (the new solution file can't be written).

Method SolutionManager.SolutionPropsSet, uses xbx xdi xsi, hRoot:HTREEITEM
  local Item:TVITEM, cFull[ADE_PATH_CHARS]:CHR, cBase[ADE_PATH_CHARS]:CHR, dResult:DWORD

  SetObject xsi
  mov dResult, TRUE
  OCall xsi.GetItemData, hRoot
  .if xax != NULL
    mov xdi, xax

    ;Name => TreeView label
    mov xax, [xsi].pProjName
    .if xax != NULL
      .if CHR ptr [xax] != 0
        mov eax, 1
        .if [xdi].PROJECTITEM.pDispName != NULL
          invoke StrComp, [xdi].PROJECTITEM.pDispName, [xsi].pProjName
        .endif
        .if eax != 0
          invoke StrReplaceWithCopy, addr [xdi].PROJECTITEM.pDispName, [xsi].pProjName
          m2m Item.hItem, hRoot, xax
          mov Item.mask_, TVIF_HANDLE or TVIF_TEXT
          invoke StrLength, [xdi].PROJECTITEM.pDispName
          mov Item.cchTextMax, eax
          m2m Item.pszText, [xdi].PROJECTITEM.pDispName, xax
          invoke SendMessage, [xsi].TView.hWnd, TVM_SETITEM, 0, addr Item
          BitSet [xsi].dFlags, SMF_DIRTY
        .endif
      .endif
    .endif

    ;Description
    mov xax, [xsi].pProjDescription
    .if xax != NULL
      .if CHR ptr [xax] == 0
        xor eax, eax                                    ;Empty => no description
      .endif
    .endif
    mov xbx, xax                                        ;xbx -> New description or NULL
    mov xcx, [xdi].PROJECTITEM.pDescription
    .if xbx == NULL && xcx == NULL
      xor eax, eax
    .elseif xbx == NULL || xcx == NULL
      mov eax, 1
    .else
      invoke StrComp, [xdi].PROJECTITEM.pDescription, xbx
    .endif
    .if eax != 0
      invoke StrReplaceWithCopy, addr [xdi].PROJECTITEM.pDescription, xbx
      BitSet [xsi].dFlags, SMF_DIRTY
    .endif

    ;File name: a new one saves the solution there
    mov xax, [xsi].pProjFileName
    .if xax != NULL
      .if CHR ptr [xax] != 0
        mov cBase, 0
        .if [xdi].PROJECTITEM.pFileName != NULL
          invoke GetFullPathName, [xdi].PROJECTITEM.pFileName, lengthof cBase, addr cBase, NULL
          .if eax != 0 && eax < lengthof cBase
            invoke AdePathRemoveFileSpec, addr cBase
          .else
            mov cBase, 0
          .endif
        .endif
        .if cBase == 0
          invoke SlnBaseDir, xsi, addr cBase            ;Untitled: workspace directory
        .endif
        invoke AdePathCombine, addr cFull, addr cBase, [xsi].pProjFileName
        .if xax != NULL
          invoke PrjAddExtension, addr cFull, $OfsCStr(".adesln")
          mov eax, 1
          .if [xdi].PROJECTITEM.pFileName != NULL
            invoke StrIComp, [xdi].PROJECTITEM.pFileName, addr cFull
          .endif
          .if eax != 0
            OCall xsi.SolutionSaveTo, addr cFull        ;Becomes the solution file
            mov dResult, eax
            .if eax == FALSE
              invoke AppMsgBoxF, [xsi].hWnd, MB_OK or MB_ICONERROR, MSG_SLN_FILE_WRITE_FAIL, addr cFull, NULL, NULL
            .endif
          .endif
        .endif
      .endif
    .endif
    OCall xsi.UpdateGui
  .endif
  mov eax, dResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.ProjectPropsSet
; Purpose:    Copy the transfer buffers (pProjName, etc.) to the properties of a project.
; Arguments:  Arg1: Project HTREEITEM.
; Return:     Nothing.

Method SolutionManager.ProjectPropsSet, uses xbx xdi xsi, hProject:HTREEITEM
  local Item:TVITEM, cFull[ADE_PATH_CHARS]:CHR, cBase[ADE_PATH_CHARS]:CHR

  SetObject xsi
  OCall xsi.GetItemData, hProject
  .if xax != NULL
    mov xdi, xax

    ;Name => TreeView label
    mov xax, [xsi].pProjName
    .if xax != NULL
      .if CHR ptr [xax] != 0
        invoke StrReplaceWithCopy, addr [xdi].PROJECTITEM.pDispName, [xsi].pProjName
        m2m Item.hItem, hProject, xax
        mov Item.mask_, TVIF_HANDLE or TVIF_TEXT
        invoke StrLength, [xdi].PROJECTITEM.pDispName
        mov Item.cchTextMax, eax
        m2m Item.pszText, [xdi].PROJECTITEM.pDispName, xax
        invoke SendMessage, [xsi].TView.hWnd, TVM_SETITEM, 0, addr Item
      .endif
    .endif

    ;File name. Another file name changes the solution.
    mov xax, [xsi].pProjFileName
    .if xax != NULL
      .if CHR ptr [xax] != 0
        ;A relative name refers to the directory of the current project file (not to the
        ;  current directory of the process)
        mov cBase, 0
        .if [xdi].PROJECTITEM.pFileName != NULL
          invoke GetFullPathName, [xdi].PROJECTITEM.pFileName, lengthof cBase, addr cBase, NULL
          .if eax != 0 && eax < lengthof cBase
            invoke AdePathRemoveFileSpec, addr cBase
          .else
            mov cBase, 0
          .endif
        .endif
        .if cBase == 0
          invoke SlnBaseDir, xsi, addr cBase
        .endif
        invoke AdePathCombine, addr cFull, addr cBase, [xsi].pProjFileName
        .if xax != NULL
          invoke PrjAddExtension, addr cFull, $OfsCStr(".adeprj")
          mov eax, 1
          .if [xdi].PROJECTITEM.pFileName != NULL
            invoke StrIComp, [xdi].PROJECTITEM.pFileName, addr cFull
          .endif
          .if eax != 0
            invoke StrReplaceWithCopy, addr [xdi].PROJECTITEM.pFileName, addr cFull
            BitSet [xsi].dFlags, SMF_DIRTY
          .endif
        .endif
      .endif
    .endif

    invoke StrReplaceWithCopy, addr [xdi].PROJECTITEM.pDirPath, [xsi].pProjDirPath
    invoke StrReplaceWithCopy, addr [xdi].PROJECTITEM.pDescription, [xsi].pProjDescription
    BitSet [xdi].PROJECTITEM.dItemFlags, PRF_DIRTY
    OCall xsi.UpdateGui
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.ProjectRemove
; Purpose:    Remove a project from the solution. The project file is not deleted. If the project
;             has unsaved changes, the user is asked to save them.
; Arguments:  Arg1: Project HTREEITEM or 0 for the current project.
; Return:     eax = TRUE if removed, otherwise FALSE.

Method SolutionManager.ProjectRemove, uses xbx xdi xsi, hProject:HTREEITEM
  local cBuffer[ADE_PATH_CHARS]:CHR

  SetObject xsi
  mov xax, hProject
  .if xax == 0
    OCall xsi.GetCaretProject
  .endif
  mov xbx, xax
  OCall xsi.GetItemData, xbx
  .if xax == NULL
    xor eax, eax
    ExitMethod
  .endif
  .if [xax].PROJECTITEM.dType != PIT_PROJECT
    xor eax, eax
    ExitMethod
  .endif
  mov xdi, xax

  OCall xsi.IsProjectDirty, xbx
  .if eax != FALSE
    invoke AppMsgBoxF, [xsi].hWnd, MB_YESNOCANCEL or MB_ICONQUESTION, MSG_PROJ_UNSAVED, \
                      [xdi].PROJECTITEM.pDispName, NULL, NULL
    .if eax == IDCANCEL
      xor eax, eax
      ExitMethod
    .elseif eax == IDYES
      OCall xsi.ProjectSave, xbx
    .endif
  .endif

  invoke BmProjectRemoved, xsi, xbx                    ;Its bookmarks leave the solution too
  invoke SendMessage, [xsi].TView.hWnd, TVM_DELETEITEM, 0, xbx
  BitSet [xsi].dFlags, SMF_DIRTY                        ;The solution lost a project
  OCall xsi.UpdateGui
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnRowHeight
; Purpose:    Set the height of the rows of a tree: only as high as the text and the icons need, so more
;             items are visible. For touch the larger rows of NeoTreeView stay.
; Arguments:  Arg1: Tree HANDLE.
; Return:     Nothing.

SlnRowHeight proc uses xbx xdi hTree:HWND
  local hDC:HDC, hOldFont:HFONT, Metric:TEXTMETRIC, dImgX:DWORD, dImgY:DWORD

  mov ebx, -1
  .if dTouchActive == FALSE
    mov hDC, $invoke(GetDC, hTree)
    invoke SendMessage, hTree, WM_GETFONT, 0, 0
    mov hOldFont, $invoke(SelectObject, hDC, xax)
    invoke GetTextMetrics, hDC, addr Metric
    invoke SelectObject, hDC, hOldFont
    invoke ReleaseDC, hTree, hDC
    mov ebx, Metric.tmHeight
    mov dImgY, 0
    invoke SendMessage, hTree, TVM_GETIMAGELIST, TVSIL_NORMAL, 0
    .if xax != 0
      mov xcx, xax
      invoke ImageList_GetIconSize, xcx, addr dImgX, addr dImgY
    .endif
    .if ebx < dImgY
      mov ebx, dImgY
    .endif
    invoke AdeScale, 2
    add ebx, eax
    inc ebx
    and ebx, -2                                         ;Even: the dotted lines fit
  .endif
  invoke SendMessage, hTree, TVM_SETITEMHEIGHT, ebx, 0
  ret
SlnRowHeight endp

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.Zoom
; Purpose:    Zoom the tree: its font is the font at 100% scaled with the factor. The item height
;             follows the font (at least the 16 px of the icons); the right-aligned information
;             scales too (SlnDrawInfo).
; Arguments:  Arg1: Zoom factor (ZOOM_FACTOR_INIT = 100%), limited to ZOOM_FACTOR_MIN..MAX.
;             Arg2: TRUE = changed by the user: the solution is marked as changed, the factor is
;                   saved with it ("Solution": "Zoom"), like the expansion state of the projects.
; Return:     eax = TRUE if the zoom changed.

Method SolutionManager.Zoom, uses xbx xsi, dFactor:DWORD, dByUser:DWORD
  local LogFont:LOGFONT

  SetObject xsi
  xor eax, eax
  .if [xsi].TView.hWnd == 0
    ExitMethod
  .endif
  mov ecx, dFactor
  .if SDWORD ptr ecx < ZOOM_FACTOR_MIN
    mov ecx, ZOOM_FACTOR_MIN
  .elseif SDWORD ptr ecx > ZOOM_FACTOR_MAX
    mov ecx, ZOOM_FACTOR_MAX
  .endif
  mov dFactor, ecx
  .if ecx == [xsi].dZoomFactor && [xsi].hZoomFont != 0
    mov edx, dAdeDpi
    .if edx == [xsi].dZoomDpi                           ;DpiApply calls with the same factor
      ExitMethod                                        ;eax = FALSE
    .endif
  .endif
  mov [xsi].dZoomFactor, ecx
  m2m [xsi].dZoomDpi, dAdeDpi, edx

  ;Font at 100%: the one the TreeView got first
  .if [xsi].dBaseFontValid == FALSE
    invoke SendMessage, [xsi].TView.hWnd, WM_GETFONT, 0, 0
    .if xax == 0
      invoke GetStockObject, DEFAULT_GUI_FONT
    .endif
    mov xcx, xax
    invoke GetObject, xcx, sizeof(LOGFONT), addr [xsi].BaseLogFont
    .if eax == 0
      xor eax, eax
      ExitMethod
    .endif
    mov [xsi].dBaseFontValid, TRUE
  .endif

  ;Scaled font
  invoke MemClone, addr LogFont, addr [xsi].BaseLogFont, sizeof(LOGFONT)
  invoke MulDiv, LogFont.lfHeight, dFactor, ZOOM_FACTOR_INIT
  invoke MulDiv, eax, dAdeDpi, dAdeSysDpi               ;The base font has the system DPI
  .if eax == 0
    mov eax, -1
  .endif
  mov LogFont.lfHeight, eax
  mov LogFont.lfWidth, 0
  invoke CreateFontIndirect, addr LogFont
  .if xax == 0
    xor eax, eax
    ExitMethod
  .endif
  mov xbx, [xsi].hZoomFont
  mov [xsi].hZoomFont, xax
  invoke SendMessage, [xsi].TView.hWnd, WM_SETFONT, xax, FALSE
  ;Icons in the size of the zoom (only when the size step changes)
  invoke SlnIconSizeOf, dFactor
  .if eax != [xsi].dIconSize
    invoke SlnIconListBuild, xsi, eax
  .endif
  invoke SlnRowHeight, [xsi].TView.hWnd
  invoke ExpImages                                      ;Explorer tree: same font and size
  .if xbx != 0
    invoke DeleteObject, xbx
  .endif
  invoke InvalidateRect, [xsi].TView.hWnd, NULL, TRUE

  .if dByUser != FALSE
    .ifBitClr [xsi].dFlags, SMF_EMPTY or SMF_LOCK_DIRTY
      BitSet [xsi].dFlags, SMF_DIRTY                    ;Saved with the solution
      OCall xsi.UpdateGui
    .endif
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.HasFocus
; Purpose:    Check if the TreeView has the keyboard focus (zoom commands).
; Arguments:  None.
; Return:     eax = TRUE or FALSE.

Method SolutionManager.HasFocus, uses xsi
  SetObject xsi
  invoke GetFocus
  .if xax != 0 && (xax == [xsi].TView.hWnd || xax == hExpTree)
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.SetColors
; Purpose:    Apply the text, background and line colors to the TreeView: the colors of ADE.ini
;             (Cfg*) or, in high contrast, the system colors (ADE_Contrast.inc). Also sets the
;             colors of the active file and of the "active" label (dSlnActive...).
; Arguments:  None.
; Return:     Nothing.
; Note:       ConfigLoad is called after the window creation, so the colors read from the INI file
;             must be applied there again. Otherwise only the default colors are visible.

Method SolutionManager.SetColors, uses xsi
  SetObject xsi
  ;Colors for the high contrast state (ADE_Contrast.inc)
  .if dAdeHighContrast != FALSE
    mov [xsi].ForeColor, $32($invoke(GetSysColor, COLOR_WINDOWTEXT))
    mov [xsi].BackColor, $32($invoke(GetSysColor, COLOR_WINDOW))
    mov [xsi].LineColor, $32($invoke(GetSysColor, COLOR_GRAYTEXT))
    mov dSlnActive, $32($invoke(GetSysColor, COLOR_HOTLIGHT))
    mov dSlnActiveSelText, $32($invoke(GetSysColor, COLOR_HIGHLIGHTTEXT))
    mov dSlnActiveSelBk, $32($invoke(GetSysColor, COLOR_HIGHLIGHT))
    m2m dSlnBadgeText, dSlnActiveSelText, eax
    m2m dSlnBadgeBk, dSlnActiveSelBk, eax
    m2m dSlnBadgeBorder, [xsi].ForeColor, eax
  .elseif dAdeDark != FALSE                             ;ADE.ini has the colors for light only
    mov [xsi].ForeColor, $32($OCall($ObjTmpl(NeoTheme)::NeoTheme.GetColor, NTC_WINDOWTEXT))
    mov [xsi].BackColor, $32($OCall($ObjTmpl(NeoTheme)::NeoTheme.GetColor, NTC_WINDOW))
    mov [xsi].LineColor, $32($OCall($ObjTmpl(NeoTheme)::NeoTheme.GetColor, NTC_BORDER))
    mov dSlnActive, $32($OCall($ObjTmpl(NeoTheme)::NeoTheme.GetColor, NTC_ACCENT))
    m2m dSlnActiveSelText, dSlnActive, eax
    mov dSlnActiveSelBk, $32($OCall($ObjTmpl(NeoTheme)::NeoTheme.GetColor, NTC_SELECTION))
    m2m dSlnBadgeText, dSlnActive, eax
    m2m dSlnBadgeBk, [xsi].BackColor, eax
    m2m dSlnBadgeBorder, dSlnActive, eax
  .else
    m2m [xsi].ForeColor, [xsi].CfgForeColor, eax
    m2m [xsi].BackColor, [xsi].CfgBackColor, eax
    m2m [xsi].LineColor, [xsi].CfgLineColor, eax
    mov dSlnActive, DefaultSlnActive
    mov dSlnActiveSelText, DefaultSlnActive
    mov dSlnActiveSelBk, DefaultSlnActiveBk
    mov dSlnBadgeText, DefaultSlnBadgeText
    mov dSlnBadgeBk, DefaultSlnBadgeBk
    mov dSlnBadgeBorder, DefaultSlnBadgeBorder
  .endif
  .if [xsi].TView.hWnd != 0
    invoke SendMessage, [xsi].TView.hWnd, TVM_SETTEXTCOLOR, 0, [xsi].ForeColor
    invoke SendMessage, [xsi].TView.hWnd, TVM_SETBKCOLOR,   0, [xsi].BackColor
    invoke SendMessage, [xsi].TView.hWnd, TVM_SETLINECOLOR, 0, [xsi].LineColor
    invoke InvalidateRect, [xsi].TView.hWnd, NULL, TRUE
    invoke ExpColors
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.SolutionClose
; Purpose:    Remove all items. Unsaved changes are lost (see Application.SolutionQuerySave).
; Arguments:  None.
; Return:     Nothing.

Method SolutionManager.SolutionClose, uses xsi
  SetObject xsi
  invoke BmClearAll, xsi                                ;Bookmarks belong to the solution
  BitSet [xsi].dFlags, SMF_LOCK_DIRTY
  invoke SendMessage, [xsi].TView.hWnd, TVM_DELETEITEM, 0, TVI_ROOT
  BitClr [xsi].dFlags, SMF_LOCK_DIRTY or SMF_DIRTY or SMF_DRAG_COLLAPSED
  BitSet [xsi].dFlags, SMF_EMPTY
  mov [xsi].hSavedFirstVisible, 0
  OCall xsi.UpdateGui
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.SolutionCreateNew
; Purpose:    Close the current solution and create a new, empty and untitled one.
; Arguments:  Arg1: -> Solution name or NULL for the default name.
; Return:     xax = Solution HTREEITEM.

Method SolutionManager.SolutionCreateNew, uses xbx xsi, pName:PSTRING
  SetObject xsi
  OCall xsi.SolutionClose
  mov xax, pName
  .if xax == NULL
    lea xax, szSolution
    mov pName, xax
  .endif
  OCall xsi.ProjItemInsert, 0, TVI_ROOT, pName, NULL, PIT_SOLUTION, ICON_INDEX_SOLUTION, 0
  mov xbx, xax
  ;An untitled solution has no file name (pFileName = NULL)
  OCall xsi.GetItemData, xbx
  .if xax != NULL
    mov xcx, xax
    invoke StrDispose, [xcx].PROJECTITEM.pFileName
    OCall xsi.GetItemData, xbx
    mov [xax].PROJECTITEM.pFileName, NULL
  .endif
  BitClr [xsi].dFlags, SMF_EMPTY
  BitSet [xsi].dFlags, SMF_DIRTY
  invoke SendMessage, [xsi].TView.hWnd, TVM_SELECTITEM, TVGN_CARET, xbx
  OCall xsi.UpdateGui
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.SolutionEnsure
; Purpose:    Create an untitled solution if there is none.
; Arguments:  None.
; Return:     xax = Solution HTREEITEM.

Method SolutionManager.SolutionEnsure, uses xsi
  SetObject xsi
  .ifBitSet [xsi].dFlags, SMF_EMPTY
    OCall xsi.SolutionCreateNew, NULL
    invoke SlnAddDefaultGroups, xsi                     ;[SolutionGroups] of ADE.ini
    BitClr [xsi].dFlags, SMF_DIRTY                      ;Nothing to save yet
  .endif
  invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.SolutionLoadFrom
; Purpose:    Close the current solution and load a solution file with all its projects.
; Arguments:  Arg1: -> File name.
; Return:     eax = TRUE if succeeded, otherwise FALSE.
; Note:       Relative project file names are relative to the solution directory. Projects that
;             can not be loaded are shown as "unavailable" and kept in the solution.

Method SolutionManager.SolutionLoadFrom, uses xbx xdi xsi, pFileName:PSTRING
  local cFullName[ADE_PATH_CHARS]:CHR, cSlnDir[ADE_PATH_CHARS]:CHR, cProjFile[ADE_PATH_CHARS]:CHR
  local DskStream:$Obj(DiskStream), pParent:PJSON_PROPERTY, pChild:PJSON_PROPERTY
  local pProjects:PJSON_PROPERTY, pName:PSTRING, pSlnDesc:PSTRING, pGroups:PJSON_PROPERTY
  local pGrpName:PSTRING, pItemFile:PSTRING, dType:DWORD, dGroup:DWORD, dImage:DWORD, dZoom:DWORD
  local dLoaded:DWORD, dIndex:DWORD, hRoot:HTREEITEM, hProject:HTREEITEM, cTitle[MAX_PATH]:CHR
  local cPrjExp[ADE_PATH_CHARS]:CHR

  SetObject xsi
  mov dLoaded, FALSE
  invoke GetFullPathName, pFileName, lengthof cFullName, addr cFullName, NULL
  invoke FileExist, addr cFullName
  .if eax == FALSE
    invoke AppMsgBoxTV, MSG_NO_SLN_FILE, MSG_NOTHING_LOADED, MB_ICONWARNING
    xor eax, eax
    ExitMethod
  .endif
  invoke StrCopy, addr cSlnDir, addr cFullName
  invoke AdePathRemoveFileSpec, addr cSlnDir

  New DskStream::DiskStream
  OCall DskStream::DiskStream.Init, xsi, addr cFullName, GENERIC_READ, \
                                    -1, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0
  mov xbx, $New(Json)
  OCall xbx::Json.Init, xsi
  OCall xbx::Json.Read, addr DskStream

  ;Identification
  OCall xbx::Json.GetProperty, addr [xbx].$Obj(Json).RootProperty, addr szIdentification
  cmp xax, NULL
  je @@Error
  mov pParent, xax
  JsonValue pParent, addr szDescription
  cmp xax, NULL
  je @@Error
  invoke StrComp, xax, addr szDescADES
  cmp eax, 0
  jne @@Error

  ;Solution
  lea xax, szSolution
  mov pName, xax
  mov pSlnDesc, NULL
  mov dZoom, ZOOM_FACTOR_INIT
  OCall xbx::Json.GetProperty, addr [xbx].$Obj(Json).RootProperty, addr szSolution
  .if xax != NULL
    mov pParent, xax
    JsonValue pParent, addr szName
    .if xax != NULL
      .if CHR ptr [xax] != 0
        mov pName, xax
      .else                                             ;Empty name: the name of the file
        invoke SlnFileTitle, addr cTitle, pFileName, lengthof cTitle
        .if cTitle != 0
          lea xax, cTitle
          mov pName, xax
        .endif
      .endif
    .endif
    JsonValue pParent, addr szDescription
    mov pSlnDesc, xax                                   ;NULL if not present
    JsonValue pParent, addr szZoom                      ;Zoom of the tree (100% if not present)
    .if xax != NULL
      invoke dec2dword, xax
      .if eax != 0
        mov dZoom, eax
      .endif
    .endif
  .endif
  OCall xsi.SolutionCreateNew, pName                    ;Closes the current solution
  mov hRoot, xax
  OCall xsi.Zoom, dZoom, FALSE
  OCall xsi.GetItemData, hRoot
  mov xcx, xax
  invoke StrReplaceWithCopy, addr [xcx].PROJECTITEM.pFileName, addr cFullName
  .if pSlnDesc != NULL
    OCall xsi.GetItemData, hRoot
    invoke StrReplaceWithCopy, addr [xax].PROJECTITEM.pDescription, pSlnDesc
  .endif

  ;Groups of the solution and their files (before the projects)
  OCall xbx::Json.GetProperty, addr [xbx].$Obj(Json).RootProperty, addr szGroups
  mov pGroups, xax
  .if xax != NULL
    mov dIndex, 0
    .while TRUE
      OCall xbx::Json.GetArrayItem, pGroups, dIndex
      .break .if xax == NULL
      mov pChild, xax
      JsonValue pChild, addr szName
      .if xax == NULL
        mov xax, $OfsCStr("Group")
      .endif
      mov pGrpName, xax
      OCall xsi.ProjItemInsert, hRoot, TVI_LAST, pGrpName, NULL, PIT_GROUP, ICON_INDEX_GROUP_CLOSE, 0
      inc dIndex
    .endw
    OCall xbx::Json.GetProperty, addr [xbx].$Obj(Json).RootProperty, addr szFiles
    .if xax != NULL
      mov pParent, xax
      mov dIndex, 0
      .while TRUE
        OCall xbx::Json.GetArrayItem, pParent, dIndex
        .break .if xax == NULL
        mov pChild, xax
        inc dIndex
        JsonValue pChild, addr szFileName
        .continue .if xax == NULL                       ;Invalid entry => skip it
        mov pItemFile, xax
        JsonValue pChild, addr szDispName
        .if xax == NULL
          mov xax, pItemFile
        .endif
        mov pGrpName, xax
        mov dType, PIT_FILE
        JsonValue pChild, addr szType
        .if xax != NULL
          invoke dec2dword, xax
          mov dType, eax
        .endif
        .if dType != PIT_FILE && dType != PIT_COMMAND && dType != PIT_SCRIPT
          mov dType, PIT_FILE
        .endif
        mov dGroup, 1
        JsonValue pChild, addr szGroup
        .if xax != NULL
          invoke dec2dword, xax
          mov dGroup, eax
        .endif
        .continue .if dGroup == 0                       ;The solution holds no files itself
        OCall xsi.GetGroupByIndex, hRoot, dGroup        ;The groups are the first children
        .continue .if xax == 0
        mov hProject, xax                               ;Here: the group
        mov dImage, ICON_INDEX_FILE
        .if dType == PIT_COMMAND
          mov dImage, ICON_INDEX_CMD
        .elseif dType == PIT_SCRIPT
          mov dImage, ICON_INDEX_SCP
        .endif
        OCall xsi.ProjItemInsert, hProject, TVI_SORT, pGrpName, pItemFile, dType, dImage, 0
        invoke SlnItemTypeCheck, xsi, xax               ;Binary file => command
        invoke KeyItemLoad, xsi, xax, xbx, pChild            ;"Key"
      .endw
    .endif
    invoke KeyItemsUpdate                               ;Keys of the items => accelerators
    ;Expand the groups as stored
    BitSet [xsi].dFlags, SMF_LOCK_DIRTY
    mov dIndex, 0
    .while TRUE
      OCall xbx::Json.GetArrayItem, pGroups, dIndex
      .break .if xax == NULL
      mov pChild, xax
      inc dIndex
      JsonValue pChild, addr szExpanded
      .if xax != NULL
        invoke StrComp, xax, addr JSON_TRUE
        .if eax == 0
          OCall xsi.GetGroupByIndex, hRoot, dIndex
          .if xax != 0
            invoke SendMessage, [xsi].TView.hWnd, TVM_EXPAND, TVE_EXPAND, xax
          .endif
        .endif
      .endif
    .endw
    BitClr [xsi].dFlags, SMF_LOCK_DIRTY
  .endif

  ;Projects
  OCall xbx::Json.GetProperty, addr [xbx].$Obj(Json).RootProperty, addr szProjects
  .if xax != NULL
    mov pProjects, xax
    mov dIndex, 0
    .while TRUE
      OCall xbx::Json.GetArrayItem, pProjects, dIndex
      .break .if xax == NULL
      mov pChild, xax
      inc dIndex
      JsonValue pChild, addr szFileName
      .continue .if xax == NULL                         ;Invalid entry => skip it
      mov xcx, xax
      invoke AdePathExpand, xcx, addr cPrjExp, lengthof cPrjExp ;$(ObjAsmDir), %Name%
      lea xdi, cPrjExp
      invoke PathIsRelative, xdi
      .if eax != FALSE
        invoke AdePathCombine, addr cProjFile, addr cSlnDir, xdi
        .continue .if xax == NULL
      .else
        invoke GetFullPathName, xdi, lengthof cProjFile, addr cProjFile, NULL
      .endif
      OCall xsi.ProjectLoadFrom, addr cProjFile, PLF_FROM_SOLUTION
      mov hProject, xax
      .if xax != 0
        JsonValue pChild, addr szExpanded
        .if xax != NULL
          invoke StrComp, xax, addr JSON_FALSE
          .if eax == 0
            BitSet [xsi].dFlags, SMF_LOCK_DIRTY
            invoke SendMessage, [xsi].TView.hWnd, TVM_EXPAND, TVE_COLLAPSE, hProject
            BitClr [xsi].dFlags, SMF_LOCK_DIRTY
          .endif
        .endif
      .endif
    .endw
  .endif

  BitSet [xsi].dFlags, SMF_LOCK_DIRTY
  invoke SendMessage, [xsi].TView.hWnd, TVM_EXPAND, TVE_EXPAND, hRoot
  BitClr [xsi].dFlags, SMF_LOCK_DIRTY
  invoke SendMessage, [xsi].TView.hWnd, TVM_SELECTITEM, TVGN_FIRSTVISIBLE, hRoot
  BitClr [xsi].dFlags, SMF_DIRTY                        ;Just loaded
  mov dLoaded, TRUE

@@Error:
  Destroy xbx
  OCall DskStream::DiskStream.Done
  .if dLoaded == FALSE
    invoke AppMsgBoxTV, MSG_INVALID_SLN, MSG_NOT_ADE_SLN, MB_ICONERROR
  .endif
  OCall xsi.UpdateGui
  mov eax, dLoaded
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.SolutionSave
; Purpose:    Save all changed projects and the solution file if it has a file name.
; Arguments:  None.
; Return:     eax = TRUE if everything was saved, otherwise FALSE.
;             ecx = TRUE if the solution has changes but no file name yet (=> "Save As").

Method SolutionManager.SolutionSave, uses xbx xdi xsi
  local dResult:DWORD, dNeedsName:DWORD, cFileName[ADE_PATH_CHARS]:CHR

  SetObject xsi
  mov dResult, TRUE
  mov dNeedsName, FALSE
  invoke BmSync, xsi                                    ;Moved bookmarks mark their projects dirty
  .ifBitClr [xsi].dFlags, SMF_EMPTY
    invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
    mov xdi, xax
    invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_CHILD, xdi
    .while xax != 0
      mov xbx, xax
      invoke SlnIsProject, xsi, xbx                     ;The groups of the solution are part of it
      .if eax != FALSE
        OCall xsi.ProjectSave, xbx
        .if eax == FALSE
          mov dResult, FALSE
        .endif
      .endif
      invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_NEXT, xbx
    .endw

    .ifBitSet [xsi].dFlags, SMF_DIRTY
      OCall xsi.GetItemData, xdi
      .if xax != NULL
        .if [xax].PROJECTITEM.pFileName != NULL
          invoke StrCCopy, addr cFileName, [xax].PROJECTITEM.pFileName, lengthof cFileName - 1
          OCall xsi.SolutionSaveTo, addr cFileName
          .if eax == FALSE
            mov dResult, FALSE
          .endif
        .else
          mov dNeedsName, TRUE
        .endif
      .endif
    .endif
  .endif
  OCall xsi.UpdateGui
  mov eax, dResult
  mov ecx, dNeedsName
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.SolutionSaveTo
; Purpose:    Save the solution to a file, which becomes the solution file. Projects are not saved.
; Arguments:  Arg1: -> File name.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method SolutionManager.SolutionSaveTo, uses xsi, pFileName:PSTRING
  local cFullName[ADE_PATH_CHARS]:CHR

  SetObject xsi
  invoke GetFullPathName, pFileName, lengthof cFullName, addr cFullName, NULL
  .if eax == 0 || eax >= lengthof cFullName
    xor eax, eax
    ExitMethod
  .endif
  OCall xsi.SolutionWrite, addr cFullName, 0
  .if eax != FALSE
    invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
    OCall xsi.GetItemData, xax
    .if xax != NULL
      mov xcx, xax
      invoke StrReplaceWithCopy, addr [xcx].PROJECTITEM.pFileName, addr cFullName
    .endif
    BitClr [xsi].dFlags, SMF_DIRTY
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.SolutionWrite
; Purpose:    Write a solution file.
; Arguments:  Arg1: -> File name.
;             Arg2: HTREEITEM of the only project to write (export) or 0 for all projects.
; Return:     eax = TRUE if succeeded, otherwise FALSE.
; Note:       Project file names are stored relative to the solution directory if possible.

Method SolutionManager.SolutionWrite, uses xbx xdi xsi, pFileName:PSTRING, hOnlyProject:HTREEITEM
  local cFullName[ADE_PATH_CHARS]:CHR, cSlnDir[ADE_PATH_CHARS]:CHR, cRelName[MAX_PATH]:CHR
  local DskStream:$Obj(DiskStream), pParent:PJSON_PROPERTY, pChild:PJSON_PROPERTY
  local hProject:HTREEITEM, pName:PSTRING, pRef:PSTRING, pExpanded:PSTRING, Item:TVITEM
  local pSlnDesc:PSTRING, hRoot:HTREEITEM, hItem:HTREEITEM, dGroupCounter:DWORD, cZoom[16]:CHR

  SetObject xsi
  .ifBitSet [xsi].dFlags, SMF_EMPTY
    xor eax, eax
    ExitMethod
  .endif
  invoke GetFullPathName, pFileName, lengthof cFullName, addr cFullName, NULL
  .if eax == 0 || eax >= lengthof cFullName
    xor eax, eax
    ExitMethod
  .endif
  invoke StrCopy, addr cSlnDir, addr cFullName
  invoke AdePathRemoveFileSpec, addr cSlnDir

  ;Solution name (an exported project gives its name to the new solution)
  .if hOnlyProject != 0
    OCall xsi.GetItemData, hOnlyProject
  .else
    invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
    OCall xsi.GetItemData, xax
  .endif
  lea xcx, szSolution
  mov pSlnDesc, NULL
  .if xax != NULL
    .if [xax].PROJECTITEM.pDispName != NULL
      mov xcx, [xax].PROJECTITEM.pDispName
    .endif
    .if hOnlyProject == 0                               ;Description of the solution
      mov xdx, [xax].PROJECTITEM.pDescription
      mov pSlnDesc, xdx
    .endif
  .endif
  mov pName, xcx

  New DskStream::DiskStream
  OCall DskStream::DiskStream.Init, xsi, addr cFullName, GENERIC_WRITE, \
                                    -1, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0
  mov xbx, $New(Json)
  OCall xbx::Json.Init, xsi
  mov [xbx].$Obj(Json).RootProperty.dType, JSON_TYPE_OBJECT

  ;Save "Identification" data
  mov pParent, $OCall(xbx::Json.AddObject, addr [xbx].$Obj(Json).RootProperty, addr szIdentification)
  OCall xbx::Json.AddData, pParent, addr szDescription, JSON_TYPE_STRING, addr szDescADES
  OCall xbx::Json.AddData, pParent, addr szVersion, JSON_TYPE_STRING, $OfsCStr("1.0")

  ;Save "Solution" data
  mov pParent, $OCall(xbx::Json.AddObject, addr [xbx].$Obj(Json).RootProperty, addr szSolution)
  OCall xbx::Json.AddData, pParent, addr szName, JSON_TYPE_STRING, pName
  .if pSlnDesc != NULL
    OCall xbx::Json.AddData, pParent, addr szDescription, JSON_TYPE_STRING, pSlnDesc
  .endif
  invoke wsprintf, addr cZoom, $OfsCStr("%u"), [xsi].dZoomFactor   ;Zoom of the tree
  OCall xbx::Json.AddData, pParent, addr szZoom, JSON_TYPE_NUMBER, addr cZoom

  ;Save the groups of the solution and their files (not for an exported project). Relative file
  ;  names refer to the solution directory: they are adapted if the solution moves (Save As).
  .if hOnlyProject == 0
    invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
    mov hRoot, xax
    mov pParent, $OCall(xbx::Json.AddArray, addr [xbx].$Obj(Json).RootProperty, addr szGroups)
    invoke SaveGroups, [xsi].TView.hWnd, hRoot, xbx, pParent   ;Only PIT_GROUP children
    mov pChild, $OCall(xbx::Json.AddArray, addr [xbx].$Obj(Json).RootProperty, addr szFiles)
    mov dGroupCounter, 0
    invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_CHILD, hRoot
    .while xax != 0
      mov hProject, xax                                 ;Here: a group of the solution
      OCall xsi.GetItemData, hProject
      .if xax != NULL && [xax].PROJECTITEM.dType == PIT_GROUP
        inc dGroupCounter
        ;Rebase relative file names to the (new) solution directory
        invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_CHILD, hProject
        .while xax != 0
          mov hItem, xax
          OCall xsi.GetItemData, hItem
          .if xax != NULL && [xax].PROJECTITEM.dType != PIT_GROUP && [xax].PROJECTITEM.pFileName != NULL
            mov xdi, xax
            invoke StrStartsWith, [xdi].PROJECTITEM.pFileName, $OfsCStr(".\")
            .if eax == FALSE
              invoke StrStartsWith, [xdi].PROJECTITEM.pFileName, $OfsCStr("..\")
            .endif
            .if eax != FALSE
              OCall xsi.GetItemFullFileName, hItem      ;Resolved against the current directory
              .if xax != NULL
                mov pRef, xax
                invoke AdePathRelative, addr cRelName, addr cSlnDir, FILE_ATTRIBUTE_DIRECTORY, \
                                        pRef, FILE_ATTRIBUTE_NORMAL
                .if eax != FALSE
                  invoke StrReplaceWithCopy, addr [xdi].PROJECTITEM.pFileName, addr cRelName
                .else
                  invoke StrReplaceWithCopy, addr [xdi].PROJECTITEM.pFileName, pRef   ;Other drive
                .endif
                invoke StrDispose, pRef
              .endif
            .endif
          .endif
          invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_NEXT, hItem
        .endw
        invoke SaveFilesInBranch, [xsi].TView.hWnd, hProject, xbx, pChild, addr dGroupCounter
      .endif
      invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_NEXT, hProject
    .endw
  .endif

  ;Save "Projects" data
  mov pParent, $OCall(xbx::Json.AddArray, addr [xbx].$Obj(Json).RootProperty, addr szProjects)
  mov xax, hOnlyProject
  .if xax == 0
    invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
    invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_CHILD, xax
  .endif
  .while xax != 0
    mov hProject, xax
    mov Item.hItem, xax
    mov Item.mask_, TVIF_HANDLE or TVIF_STATE or TVIF_PARAM
    mov Item.stateMask, TVIS_EXPANDED
    mov Item.lParam, 0
    invoke SendMessage, [xsi].TView.hWnd, TVM_GETITEM, 0, addr Item
    mov xdi, Item.lParam
    .if xdi != NULL && [xdi].PROJECTITEM.dType == PIT_PROJECT   ;Not the groups of the solution
      .if [xdi].PROJECTITEM.pFileName != NULL
        ;Relative to the solution directory if possible
        m2m pRef, [xdi].PROJECTITEM.pFileName, xax
        invoke AdePathRelative, addr cRelName, addr cSlnDir, FILE_ATTRIBUTE_DIRECTORY, \
                                   [xdi].PROJECTITEM.pFileName, FILE_ATTRIBUTE_NORMAL
        .if eax != FALSE
          lea xax, cRelName
          mov pRef, xax
        .else                                           ;Absolute: variables for the start
          invoke AdePathToVars, [xdi].PROJECTITEM.pFileName, addr cRelName, lengthof cRelName
          lea xax, cRelName
          mov pRef, xax
        .endif
        lea xax, JSON_FALSE
        .ifBitSet Item.state, TVIS_EXPANDED
          lea xax, JSON_TRUE
        .endif
        mov pExpanded, xax
        mov pChild, $OCall(xbx::Json.AddObject, pParent, NULL)
        OCall xbx::Json.AddData, pChild, addr szFileName, JSON_TYPE_STRING, pRef
        OCall xbx::Json.AddData, pChild, addr szExpanded, JSON_TYPE_BOOLEAN, pExpanded
      .endif
    .endif
    .break .if hOnlyProject != 0
    invoke SendMessage, [xsi].TView.hWnd, TVM_GETNEXTITEM, TVGN_NEXT, hProject
  .endw

  OCall xbx::Json.Write, addr DskStream
  Destroy xbx
  OCall DskStream::DiskStream.Truncate
  OCall DskStream::DiskStream.Done
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.ProjItemInsert
; Purpose:    Insert a new PROJECTITEM in the TreeView.
; Arguments:  Arg1: Treeview parent node HANDLE.
;             Arg2: TreeView HANDLE of the node, after the new item is inserted.
;             Arg3: -> Display text.
;             Arg4: -> Full file name.
;             Arg5: Item type (PIT_XXX)
;             Arg6: Image icon index.
;             Arg8: Editor HWND.
; Return:     xax = HTREEITEM.

Method SolutionManager.ProjItemInsert, uses xbx xsi, hNodeParent:HANDLE, hNodeAfter:HANDLE, \
                                  pDispText:PSTRING, pFullFileName:PSTRING, dFlags:DWORD, \
                                  dImgIndex:DWORD, hEditor:HWND
  local TVI:TV_INSERTSTRUCT, hNew:HTREEITEM

;  DbgText "SolutionManager.ProjItemInsert"
  SetObject xsi
  MemAlloc sizeof(PROJECTITEM)
  mov TVI.item.lParam, xax
  .if xax != NULL
    mov xbx, xax
    invoke StrNew, pDispText
    mov [xbx].PROJECTITEM.pDispName, xax
    invoke StrNew, pFullFileName
    mov [xbx].PROJECTITEM.pFileName, xax
    m2m [xbx].PROJECTITEM.dType, dFlags, ecx
    m2m [xbx].PROJECTITEM.hEditor, hEditor, xdx
    mov [xbx].PROJECTITEM.pDirPath, NULL
    mov [xbx].PROJECTITEM.pDescription, NULL
    mov [xbx].PROJECTITEM.dItemFlags, 0
    mov [xbx].PROJECTITEM.dItemKey, 0

    m2m TVI.hParent, hNodeParent, xax
    m2m TVI.hInsertAfter, hNodeAfter, xdx
    mov TVI.item.mask_, TVIF_HANDLE or TVIF_TEXT or TVIF_IMAGE or TVIF_SELECTEDIMAGE or TVIF_PARAM
    invoke StrLength, [xbx].PROJECTITEM.pDispName
    mov TVI.item.cchTextMax, eax
    m2m TVI.item.pszText, [xbx].PROJECTITEM.pDispName, xax
    mov edx, dImgIndex
    mov TVI.item.iImage, edx
    mov TVI.item.iSelectedImage, edx
    invoke SendMessage, [xsi].TView.hWnd, TVM_INSERTITEM, 0, addr TVI
    mov hNew, xax
    .if dFlags == PIT_FILE || dFlags == PIT_SCRIPT
      mov xcx, [xsi].pOwner
      OCall xcx::Application.RequestOpenMarks           ;Bold if open in an Editor, red cross if missing
    .elseif dFlags == PIT_COMMAND && hNew != 0
      invoke SlnCmdIcon, xsi, hNew                      ;Associated icon of the file
    .endif
    mov xax, hNew                                       ;Return value
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  SlnMissingIconSet
; Purpose:    Show a red cross (ICON_INDEX_MISSING) instead of the icon of a file or script item
;             whose file does not exist, and its normal icon again once it exists.
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: HTREEITEM.
;             Arg3: Current image index of the item.
;             Arg4: Normal image index (ICON_INDEX_FILE, ICON_INDEX_SCP).
;             Arg5: TRUE if the file is missing.
; Return:     Nothing.

SlnMissingIconSet proc pSlnMgr:POINTER, hItem:HTREEITEM, dCurImage:DWORD, dNormal:DWORD, dMissing:DWORD
  local Item:TVITEM

  .if dMissing != FALSE
    mov eax, ICON_INDEX_MISSING
  .else
    mov eax, dNormal
  .endif
  .if eax != dCurImage
    ;Only the red cross is replaced by the normal icon
    .if dMissing == FALSE && dCurImage != ICON_INDEX_MISSING
      ret
    .endif
    mov Item.iImage, eax
    mov Item.iSelectedImage, eax
    m2m Item.hItem, hItem, xcx
    mov Item.mask_, TVIF_HANDLE or TVIF_IMAGE or TVIF_SELECTEDIMAGE
    mov xcx, pSlnMgr
    invoke SendMessage, [xcx].$Obj(SolutionManager).TView.hWnd, TVM_SETITEM, 0, addr Item
  .endif
  ret
SlnMissingIconSet endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MarkOpenInBranch
; Purpose:    Draw the file items of a tree branch bold if the file is open in an Editor.
;             File and script items whose file does not exist get a red cross (SlnMissingIconSet).
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: Parent HTREEITEM (NULL = the whole tree).
; Return:     Nothing.

MarkOpenInBranch proc uses xbx xdi xsi pSlnMgr:POINTER, hParent:HTREEITEM
  local Item:TVITEM, hItem:HTREEITEM, pFull:PSTRING, dState:DWORD, pApp:POINTER
  local dActive:DWORD, Rect:RECT, dDirty:DWORD, cExp[ADE_PATH_CHARS]:CHR, dMissing:DWORD

  mov xsi, pSlnMgr
  m2m pApp, [xsi].$Obj(SolutionManager).pOwner, xax
  invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_CHILD, hParent
  .while xax != 0
    mov hItem, xax
    mov Item.hItem, xax
    mov Item.mask_, TVIF_HANDLE or TVIF_PARAM or TVIF_STATE or TVIF_IMAGE
    mov Item.iImage, ICON_INDEX_FILE
    mov Item.stateMask, TVIS_BOLD
    mov Item.state, 0
    mov Item.lParam, 0
    invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETITEM, 0, addr Item
    mov xbx, Item.lParam
    .if xbx != NULL
      mov eax, [xbx].PROJECTITEM.dType
      .if eax == PIT_GROUP || eax == PIT_PROJECT || eax == PIT_SOLUTION
        invoke MarkOpenInBranch, xsi, hItem
      .elseif eax == PIT_FILE
        mov dState, 0
        mov dActive, 0
        mov dDirty, 0
        mov dMissing, FALSE
        mov [xbx].PROJECTITEM.pDotRes, NULL             ;Template of the Editor (dot color)
        OCall xsi::SolutionManager.GetItemFullFileName, hItem
        .if xax != NULL
          mov pFull, xax
          ;Environment variables (%OBJASM_PATH%\...): the Editors hold the expanded name
          invoke StrLScan, pFull, "%"
          .if xax != NULL
            invoke ExpandEnvironmentStrings, pFull, addr cExp, lengthof cExp
            .if eax != 0 && eax <= lengthof cExp
              invoke StrDispose, pFull
              mov pFull, $invoke(StrNew, addr cExp)
            .endif
          .endif
          OCall pApp::Application.FindEditorByFileName, pFull
          .if xax != NULL
            mov dState, TVIS_BOLD                       ;Open in an Editor
            .ifBitSet [xax].$Obj(Editor).dFlags, SLN_EDF_DIRTY
              mov dDirty, PRF_DIRTY_FILE                ;Unsaved changes => dot
            .endif
            mov xcx, [xax].$Obj(Editor).pResources
            mov [xbx].PROJECTITEM.pDotRes, xcx
            ;File of the active Editor: all its items (a file can be part of several projects)
            .if [xsi].$Obj(SolutionManager).pActiveFileName != NULL
              invoke StrIComp, pFull, [xsi].$Obj(SolutionManager).pActiveFileName
              .if eax == 0
                mov dActive, PRF_ACTIVE_FILE
              .endif
            .endif
          .else
            ;Not open in an Editor (an open one can still be saved there): does the file exist?
            invoke FileExist, pFull
            .if eax == FALSE
              mov dMissing, TRUE
            .endif
          .endif
          invoke StrDispose, pFull
        .endif
        invoke SlnMissingIconSet, xsi, hItem, Item.iImage, ICON_INDEX_FILE, dMissing
        mov eax, Item.state
        and eax, TVIS_BOLD
        .if eax != dState
          mov Item.mask_, TVIF_HANDLE or TVIF_STATE
          mov Item.stateMask, TVIS_BOLD
          m2m Item.state, dState, eax
          invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_SETITEM, 0, addr Item
        .endif
        ;First item of the active file in tree order (fallback for the "active" project)
        .if dActive != 0 && hSlnFirstActive == 0
          m2m hSlnFirstActive, hItem, xax
        .endif
        ;Blue (NM_CUSTOMDRAW): redraw the item if its state changes
        mov eax, [xbx].PROJECTITEM.dItemFlags
        and eax, PRF_ACTIVE_FILE
        .if eax != dActive
          xor [xbx].PROJECTITEM.dItemFlags, PRF_ACTIVE_FILE
          mov SlnInfoChanged, TRUE                      ;"active" of the project
          m2m POINTER ptr Rect, hItem, xax              ;TVM_GETITEMRECT: HTREEITEM in the RECT
          invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETITEMRECT, FALSE, addr Rect
          .if eax != FALSE
            invoke InvalidateRect, [xsi].$Obj(SolutionManager).TView.hWnd, addr Rect, TRUE
          .endif
        .endif
        ;Unsaved changes: the dots of the file, its group, project and solution
        mov eax, [xbx].PROJECTITEM.dItemFlags
        and eax, PRF_DIRTY_FILE
        .if eax != dDirty
          xor [xbx].PROJECTITEM.dItemFlags, PRF_DIRTY_FILE
          mov SlnInfoChanged, TRUE
        .endif

      .elseif eax == PIT_SCRIPT
        mov dMissing, FALSE
        OCall xsi::SolutionManager.GetItemFullFileName, hItem
        .if xax != NULL
          mov pFull, xax
          invoke CreateExpFullFileName, pFull           ;%OBJASM_PATH%\... as when it runs
          .if xax != NULL
            xchg xax, pFull
            invoke StrDispose, xax
          .endif
          invoke FileExist, pFull
          .if eax == FALSE
            mov dMissing, TRUE
          .endif
          invoke StrDispose, pFull
        .endif
        invoke SlnMissingIconSet, xsi, hItem, Item.iImage, ICON_INDEX_SCP, dMissing
      .endif
    .endif
    invoke SendMessage, [xsi].$Obj(SolutionManager).TView.hWnd, TVM_GETNEXTITEM, TVGN_NEXT, hItem
  .endw
  ret
MarkOpenInBranch endp

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.MarkOpenFiles
; Purpose:    Draw all file items bold whose file is open in an Editor, the others normal.
;             The items of the active Editor file are drawn blue (PRF_ACTIVE_FILE, NM_CUSTOMDRAW).
;             Called by Application.OnOpenMarks (posted by Application.RequestOpenMarks).
; Arguments:  None.
; Return:     Nothing.

Method SolutionManager.MarkOpenFiles, uses xsi
  local hProj:HTREEITEM

  SetObject xsi
  .if [xsi].TView.hWnd != 0
    ;File name of the active Editor
    mov [xsi].pActiveFileName, NULL
    OCall [xsi].pOwner::Application.GetActiveEditor
    .if xax != NULL
      m2m [xsi].pActiveFileName, [xax].$Obj(Editor).pFullFileName, xcx
    .endif

    mov SlnInfoChanged, FALSE
    mov hSlnFirstActive, 0
    invoke MarkOpenInBranch, xsi, NULL                  ;Bold + blue, redraws the changes
    mov [xsi].pActiveFileName, NULL

    ;"active" project: the project the focused Editor belongs to. A file can be part of several
    ;  projects: the project it was opened from in the tree, otherwise the first one in the tree.
    mov xax, hSlnOpenedFrom
    .if xax != 0
      OCall xsi.GetItemData, hSlnOpenedFrom
      .if xax != NULL && [xax].PROJECTITEM.dType == PIT_FILE
        .ifBitSet [xax].PROJECTITEM.dItemFlags, PRF_ACTIVE_FILE
          mov xax, hSlnOpenedFrom
        .else
          mov xax, hSlnFirstActive
        .endif
      .else
        mov xax, hSlnFirstActive
      .endif
    .else
      mov xax, hSlnFirstActive
    .endif
    .if xax != 0
      OCall xsi.GetProjectOf, xax
    .endif
    mov hProj, xax
    ;A command or script of a project was run (SlnSetRunFrom): its project stays active until
    ;  another Editor with a file of a project gets the focus
    .if hSlnRunFrom != 0
      OCall [xsi].pOwner::Application.GetActiveEditor
      .if xax != pSlnRunEditor && hProj != 0
        mov hSlnRunFrom, 0
      .else
        OCall xsi.GetProjectOf, hSlnRunFrom
        mov hProj, xax
      .endif
    .endif
    mov xax, hProj
    .if xax != hSlnActiveProj
      mov hSlnActiveProj, xax
      mov SlnInfoChanged, TRUE
    .endif
    .if SlnInfoChanged != FALSE                         ;Dots and "active" of the parents
      invoke InvalidateRect, [xsi].TView.hWnd, NULL, FALSE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.Startup
; Purpose:    Register the object with the OS.
; Arguments:  None.
; Return:     Nothing.

Method SolutionManager.Startup
  local WC:WNDCLASSEX

  mov WC.cbSize, sizeof WNDCLASSEX
  mov WC.style, 0                                       ;No CS_xREDRAW: the tree fills the window
  m2m WC.lpfnWndProc, $MethodAddr(SolutionManager.WndProc), xax
  m2z WC.cbClsExtra
  m2z WC.cbWndExtra
  m2m WC.hInstance, hInstance, xax
  mov WC.hbrBackground, COLOR_BTNFACE + 1
  m2z WC.lpszMenuName
  c2m WC.lpszClassName, offset szSolutionManager, xax
  m2z WC.hIcon
  m2z WC.hIconSm
  mov WC.hCursor, $invoke(LoadCursor, 0, IDC_ARROW)

  invoke RegisterClassEx, addr WC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SolutionManager.WindowProc
; Purpose:    Dispatching of window messages.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     eax = This value is the result of the message processing and depends on the msg ID.
;             Window HANDLE is passed in pSelf (hidden parameter).

Method SolutionManager.WndProc, uses xsi, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use:wParam

;  DbgMessage uMsg, "SolutionManager.WndProc"
  .if uMsg == WM_NCCREATE
    mov xax, lParam
    mov xsi, [xax].CREATESTRUCT.lpCreateParams
    test xsi, xsi
    jz @@DefProc                                        ;Goto handler defined in DispatchEvent
    mrm [xsi].$Obj(Window).hWnd, pSelf, xcx             ;pSelf = hWnd
    invoke SetWindowLongPtr, xcx, GWLP_USERDATA, xsi
  .else
    invoke GetWindowLongPtr, pSelf, GWLP_USERDATA       ;If GWLP_USERDATA wasn't set,
    test xax, xax                                       ;  it returns NULL
    jz @@DefProc                                        ;Goto handler defined in DispatchEvent
    mov xsi, xax
  .endif
  DispatchEvent <DefWindowProc, pSelf>                  ;xsi -> Object Instance
MethodEnd
