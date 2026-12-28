; ==================================================================================================
; Title:      DiskAtlas_View.inc
; Author:     G. Friedrich
; Version:    See DiskAtlas.asm
; Purpose:    Control that shows the blocks in 3D, with signs, buttons and the text at the pointer.
; Notes:      - The picture is drawn with twice the size and reduced, so that all edges are smooth.
;               Large windows and slow computers get the normal size.
;             - Left button: move, right button: turn, wheel: zoom.
;             - The parent gets WM_COMMAND with AVN_xxx, dActNode is the file or folder.
; ==================================================================================================


AtlasViewID         equ   900035                        ;Used only in this application

AVN_SELECT          equ   1                             ;Another file or folder was chosen
AVN_ENTER           equ   2                             ;Double click or Enter
AVN_MENU            equ   3                             ;Menu at MenuPoint
AVN_UP              equ   4                             ;Folder above

VIEW_PART           equ   1                             ;Parts of the control
VIEW_ZOOMIN         equ   2
VIEW_ZOOMOUT        equ   3
VIEW_ALL            equ   4
VIEW_BUTTONS        equ   3

SIGN_COUNT          equ   40
SIGN_CHARS          equ   28
VIEW_BUTTON         equ   30                            ;Size of a button at 96 DPI
VIEW_MARGIN         equ   12
VIEW_LARGE          equ   3000000                       ;Up to so many pixels the double size is used

DISKSIGN struc                                          ;Candidate for a sign
  r4Weight      REAL4     ?
  dBlock        DWORD     ?
  sdX           SDWORD    ?
  sdY           SDWORD    ?
  r4Way         REAL4     ?                             ;Distance from the camera
DISKSIGN ends

CStr szAtlasViewClass, "OAC_AtlasView"

Object AtlasView, AtlasViewID, NeoControl
  RedefineMethod    Done
  RedefineMethod    GetAccess,      PNEO_ACCESS_INFO
  RedefineMethod    Init,           POINTER, HWND, PDEF_NEOCONTROL
  RedefineMethod    Paint,          PRECT
  RedefineMethod    PartAt,         SDWORD, SDWORD
  RedefineMethod    PartCancel
  RedefineMethod    PartDrag,       SDWORD, SDWORD
  RedefineMethod    PartPress,      DWORD, SDWORD, SDWORD
  RedefineMethod    PartRelease,    DWORD, DWORD
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  StaticMethod      DrawBlocks
  StaticMethod      FlyTo,          DWORD
  StaticMethod      GetZoomRect,    DWORD, PRECT
  StaticMethod      GetText,        DWORD, POINTER, POINTER, POINTER
  StaticMethod      Notify,         DWORD, DWORD
  StaticMethod      Overview,       DWORD
  StaticMethod      PaintButtons
  StaticMethod      PaintCard
  StaticMethod      PaintNote
  StaticMethod      PaintSigns
  StaticMethod      PlaceCamera
  StaticMethod      ReadKeys
  StaticMethod      Say,            POINTER
  StaticMethod      Select,         DWORD
  StaticMethod      ShowFolder,     DWORD
  StaticMethod      Tick
  StaticMethod      Turn,           SDWORD, SDWORD
  StaticMethod      UpdateHover
  StaticMethod      Zoom,           REAL4, DWORD

  VirtualEvent      OnGetDlgCode,   WM_GETDLGCODE
  VirtualEvent      OnKeyDown,      WM_KEYDOWN
  VirtualEvent      OnKeyUp,        WM_KEYUP
  VirtualEvent      OnMouseWheel,   WM_MOUSEWHEEL
  VirtualEvent      OnRButtonDown,  WM_RBUTTONDOWN
  VirtualEvent      OnRButtonUp,    WM_RBUTTONUP
  RedefineMethod    OnContextMenu,  WPARAM, LPARAM
  RedefineMethod    OnKillFocus,    WPARAM, LPARAM
  RedefineMethod    OnMouseLeave,   WPARAM, LPARAM
  RedefineMethod    OnMouseMove,    WPARAM, LPARAM

  Embed             Scene,          D3Scene
  Embed             Camera,         D3RasterCamera
  Embed             City,           AtlasCity

  RedefineVariable  pClassName,     offset szAtlasViewClass
  DefineVariable    pTree,          $ObjPtr(DiskTree),  NULL
  DefineVariable    bReady,         DWORD,    FALSE     ;There was enough memory
  DefineVariable    dActNode,       DWORD,    0         ;File or folder of the notification
  DefineVariable    MenuPoint,      POINT,    {}        ;On the screen

  DefineVariable    dWidth,         DWORD,    0         ;Size of the picture in the window
  DefineVariable    dHeight,        DWORD,    0
  DefineVariable    dFactor,        DWORD,    1         ;Size of the picture of the camera: 1 or 2
  DefineVariable    hShotDC,        HDC,      0         ;Reduced picture
  DefineVariable    hShotBmp,       HBITMAP,  0
  DefineVariable    hShotOld,       HBITMAP,  0
  DefineVariable    pShot,          POINTER,  NULL

  DefineVariable    r4Time,         REAL4,    0.0       ;Time step of this picture [s]
  DefineVariable    qCounter,       QWORD,    0
  DefineVariable    qFrequency,     QWORD,    1
  DefineVariable    r4RenderMs,     REAL4,    0.0       ;Average time to draw a picture
  DefineVariable    bDirty,         DWORD,    TRUE      ;A new picture is needed
  DefineVariable    bScene,         DWORD,    TRUE      ;The blocks have to be drawn again

  DefineVariable    Focus,          D3Vector, {}        ;The camera looks at this point
  DefineVariable    r4Dist,         REAL4,    1000.0    ;  from this distance [m]
  DefineVariable    r4Yaw,          REAL4,    0.0       ;  and direction [rad]
  DefineVariable    r4Pitch,        REAL4,    0.8       ;Down is positive
  DefineVariable    GoalFocus,      D3Vector, {}
  DefineVariable    r4GoalDist,     REAL4,    1000.0
  DefineVariable    r4GoalYaw,      REAL4,    0.0
  DefineVariable    r4GoalPitch,    REAL4,    0.8
  DefineVariable    r4Follow,       REAL4,    9.0       ;Speed of the camera [1/s]
  DefineVariable    r4Ground,       REAL4,    0.0       ;Height of the district below Focus
  DefineVariable    bHome,          DWORD,    TRUE      ;The view shows everything, also after a new size
  DefineVariable    bNear,          DWORD,    FALSE     ;The view shows the selected thing, also if it moves
  DefineVariable    bMoving,        DWORD,    FALSE

  DefineVariable    sdMouseX,       SDWORD,   0
  DefineVariable    sdMouseY,       SDWORD,   0
  DefineVariable    sdDownX,        SDWORD,   0
  DefineVariable    sdDownY,        SDWORD,   0
  DefineVariable    bInside,        DWORD,    FALSE     ;The pointer is above the picture
  DefineVariable    bDragged,       DWORD,    FALSE     ;The mouse was moved with the button down
  DefineVariable    bTurning,       DWORD,    FALSE     ;Right button is down
  DefineVariable    bEntered,       DWORD,    FALSE     ;Double click: ignore the release
  DefineVariable    dClicked,       DWORD,    -1        ;Node of the last click
  DefineVariable    dSigns,         DWORD,    0         ;Signs of the last picture, for the mouse
  DefineVariable    SignRects,      RECT,     SIGN_COUNT dup({})
  DefineVariable    SignBlocks,     DWORD,    SIGN_COUNT dup(0)

  DefineVariable    pMessage,       POINTER,  NULL
  DefineVariable    r4Message,      REAL4,    0.0       ;Time to show it [s]
  DefineVariable    bKeys,          BYTE,     256 dup(FALSE)
ObjectEnd

.const
r8Thousand        REAL8     1000.0
r4Average         REAL4     0.1
r4MaxStep         REAL4     0.05                        ;Longest time step of a picture [s]
r4ViewTangent     REAL4     0.55                        ;Half of the view angle, vertical: 29 degrees

.code
; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method AtlasView.Done, uses xsi
  SetObject xsi
  .if [xsi].hShotDC != 0
    .if [xsi].hShotBmp != 0
      invoke SelectObject, [xsi].hShotDC, [xsi].hShotOld
      invoke DeleteObject, [xsi].hShotBmp
      m2z [xsi].hShotBmp
    .endif
    invoke DeleteDC, [xsi].hShotDC
    m2z [xsi].hShotDC
  .endif
  .if [xsi].bReady != FALSE
    mov [xsi].bReady, FALSE
    OCall [xsi].City::AtlasCity.Done
    OCall [xsi].Camera::D3RasterCamera.Done
    OCall [xsi].Scene::D3Scene.Done
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.DrawBlocks
; Purpose:    Draw the blocks in the bitmap of the camera and reduce it.
; Arguments:  None.
; Return:     Nothing.

Method AtlasView.DrawBlocks, uses xbx xdi xsi
  local qBegin:QWORD, qEnd:QWORD, dNewFactor:DWORD, Bmi:BITMAPINFOHEADER, dCamX:DWORD, dCamY:DWORD
  local dSave[3]:DWORD, dHovered:DWORD, dColor:DWORD, dRow:DWORD, dTargetRow:DWORD, bPart:DWORD

  SetObject xsi
  mov eax, [xsi].dWidth
  mul [xsi].dHeight
  mov dNewFactor, 2
  .if eax > VIEW_LARGE
    mov dNewFactor, 1
  .endif
  mov eax, [xsi].r4RenderMs                             ;Positive: compare like integers
  .if eax > $CReal4(45.0)                               ;Too slow [ms]
    mov dNewFactor, 1
  .endif
  .if [xsi].dFactor == 1 && [xsi].Camera.dSizeX != 0 && dNewFactor == 2
    .if eax > $CReal4(8.0)                              ;Back to the double size only with some reserve [ms]
      mov dNewFactor, 1
    .endif
  .endif
  mov eax, [xsi].dWidth
  mul dNewFactor
  mov dCamX, eax
  mov eax, [xsi].dHeight
  mul dNewFactor
  mov dCamY, eax
  mov ecx, dCamX
  .if eax != [xsi].Camera.dSizeY || ecx != [xsi].Camera.dSizeX
    m2m [xsi].dFactor, dNewFactor, eax
    m2z [xsi].r4RenderMs
    OCall [xsi].Camera::D3RasterCamera.SetSize, dCamX, dCamY
    .if [xsi].hShotDC == 0
      mov [xsi].hShotDC, $invoke(CreateCompatibleDC, 0)
    .endif
    .if [xsi].hShotBmp != 0
      invoke SelectObject, [xsi].hShotDC, [xsi].hShotOld
      invoke DeleteObject, [xsi].hShotBmp
      m2z [xsi].hShotBmp
    .endif
    invoke MemZero, addr Bmi, sizeof Bmi
    mov Bmi.biSize, sizeof Bmi
    mov eax, [xsi].dWidth
    add eax, 3
    and eax, not 3                                      ;See AtlasShrink
    mov Bmi.biWidth, eax
    mov eax, [xsi].dHeight
    neg eax                                             ;Upper row first
    mov Bmi.biHeight, eax
    mov Bmi.biPlanes, 1
    mov Bmi.biBitCount, 32
    invoke CreateDIBSection, 0, addr Bmi, DIB_RGB_COLORS, addr [xsi].pShot, 0, 0
    .if xax != 0
      mov [xsi].hShotBmp, xax
      mov [xsi].hShotOld, $invoke(SelectObject, [xsi].hShotDC, [xsi].hShotBmp)
    .endif
  .endif
  .if [xsi].Camera.pPixels == NULL
    ExitMethod
  .endif

  invoke QueryPerformanceCounter, addr qBegin
  OCall xsi.PlaceCamera
  OCall xsi.GetColor, NTC_WINDOW
  mov ecx, eax                                          ;COLORREF to 00RRGGBBh
  and ecx, 0FF00h
  movzx edx, al
  shl edx, 16
  or ecx, edx
  shr eax, 16
  and eax, 0FFh
  or eax, ecx
  mov [xsi].Camera.dBackColor, eax
  mov [xsi].Camera.dHazeColor, eax
  OCall [xsi].Camera::D3RasterCamera.BeginScene

  ;The block below the pointer gets another color
  m2m dHovered, [xsi].City.dHover, eax
  mov xbx, [xsi].City.pBlocks
  .if dHovered != -1
    imul eax, dHovered, sizeof CITYBLOCK
    add xbx, xax
    m2m dSave[0], [xbx].CITYBLOCK.r4Blue, eax
    m2m dSave[4], [xbx].CITYBLOCK.r4Green, eax
    m2m dSave[8], [xbx].CITYBLOCK.r4Red, eax
    mov bPart, $32($invoke(AtlasDark, [xsi].pTheme))
    for Item, <r4Blue, r4Green, r4Red>
      movss xmm0, [xbx].CITYBLOCK.Item
      .if bPart != FALSE
        mulss xmm0, $CReal4(1.2)                        ;Dark background: brighter
        addss xmm0, $CReal4(0.08)
      .else
        mulss xmm0, $CReal4(0.84)                       ;Bright background: darker
      .endif
      movss [xbx].CITYBLOCK.Item, xmm0
    endm
  .endif
  mov [xsi].City.dHover, -1
  mov [xsi].City.dMarked, -1
  mov [xsi].City.bContrast, TRUE                        ;No sky and no land around it
  OCall [xsi].City::AtlasCity.Draw, addr [xsi].Camera
  mov [xsi].City.bContrast, FALSE
  .if dHovered != -1
    m2m [xsi].City.dHover, dHovered, eax
    m2m [xbx].CITYBLOCK.r4Blue, dSave[0], eax
    m2m [xbx].CITYBLOCK.r4Green, dSave[4], eax
    m2m [xbx].CITYBLOCK.r4Red, dSave[8], eax
  .endif
  OCall [xsi].Camera::D3RasterCamera.EndScene

  .if [xsi].dFactor == 2 && [xsi].hShotBmp != 0
    mov eax, [xsi].Camera.dRowPixels
    shl eax, 2
    mov dRow, eax
    mov eax, [xsi].dWidth
    add eax, 3
    and eax, not 3
    shl eax, 2
    mov dTargetRow, eax
    invoke AtlasShrink, [xsi].Camera.pPixels, dRow, [xsi].pShot, dTargetRow, [xsi].dWidth, [xsi].dHeight
  .endif
  invoke QueryPerformanceCounter, addr qEnd
  fild qEnd
  fild qBegin
  fsubp st(1), st(0)
  fild [xsi].qFrequency
  fdivp st(1), st(0)
  fmul r8Thousand
  fsub [xsi].r4RenderMs
  fmul r4Average
  fadd [xsi].r4RenderMs
  fstp [xsi].r4RenderMs
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.FlyTo
; Purpose:    Move the camera to a file or folder.
; Arguments:  Arg1: Number of the node.
; Return:     Nothing.

Method AtlasView.FlyTo, uses xbx xsi, dNode:DWORD
  SetObject xsi
  OCall [xsi].City::AtlasCity.FindPlace, dNode
  .if eax == 0
    OCall xsi.Overview, FALSE
    mov [xsi].bNear, TRUE                               ;It may get a block later
    ExitMethod
  .endif
  imul eax, eax, sizeof CITYBLOCK
  mov xbx, [xsi].City.pBlocks
  add xbx, xax
  movss xmm0, [xbx].CITYBLOCK.Goal.r4X0
  addss xmm0, [xbx].CITYBLOCK.Goal.r4X1
  mulss xmm0, r4MtHalf
  movss [xsi].GoalFocus.r4X, xmm0
  movss xmm0, [xbx].CITYBLOCK.Goal.r4Z0
  addss xmm0, [xbx].CITYBLOCK.Goal.r4Z1
  mulss xmm0, r4MtHalf
  movss [xsi].GoalFocus.r4Z, xmm0
  movss xmm0, [xbx].CITYBLOCK.Goal.r4Y1
  mulss xmm0, $CReal4(0.7)                              ;Look at the upper part
  movss [xsi].GoalFocus.r4Y, xmm0
  movss xmm0, [xbx].CITYBLOCK.Goal.r4X1
  subss xmm0, [xbx].CITYBLOCK.Goal.r4X0
  movss xmm1, [xbx].CITYBLOCK.Goal.r4Z1
  subss xmm1, [xbx].CITYBLOCK.Goal.r4Z0
  maxss xmm0, xmm1
  movss xmm1, [xbx].CITYBLOCK.Goal.r4Y1
  subss xmm1, [xbx].CITYBLOCK.Goal.r4Y0
  maxss xmm0, xmm1
  movss xmm1, $CReal4(3.2)                              ;Distance: a file fills a third of the picture
  .if [xbx].CITYBLOCK.dKind == KIND_DISTRICT
    movss xmm1, $CReal4(1.7)                            ;A folder is wide and flat
  .endif
  mulss xmm0, xmm1
  addss xmm0, $CReal4(60.0)                             ;[m]
  movss [xsi].r4GoalDist, xmm0
  m2m [xsi].r4GoalPitch, $CReal4(0.95), eax             ;Steep: other blocks do not hide it
  m2m [xsi].r4Follow, $CReal4(4.0), eax                 ;Slow start for a long way
  mov [xsi].bHome, FALSE
  mov [xsi].bNear, TRUE
  mov [xsi].bMoving, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.GetAccess
; Purpose:    Describe the control for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.

Method AtlasView.GetAccess, uses xbx, pInfo:PNEO_ACCESS_INFO
  ACall pSelf.GetAccess, pInfo
  mov xbx, pInfo
  .if [xbx].NEO_ACCESS_INFO.dPart == 0 && [xbx].NEO_ACCESS_INFO.pName != NULL
    invoke StrCopyW, [xbx].NEO_ACCESS_INFO.pName, $OfsCStrW("3D map of the folder")
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.GetZoomRect
; Purpose:    Get the place of a button in the lower right corner.
; Arguments:  Arg1: VIEW_ZOOMIN, VIEW_ZOOMOUT or VIEW_ALL.
;             Arg2: -> RECT.
; Return:     Nothing.

Method AtlasView.GetZoomRect, uses xbx xdi xsi, dButton:DWORD, pRect:PRECT
  SetObject xsi
  mov xbx, pRect
  mov edi, $32($OCall(xsi.Scale, VIEW_BUTTON))
  mov edx, $32($OCall(xsi.Scale, VIEW_MARGIN))
  mov eax, [xsi].dWidth
  sub eax, edx
  mov [xbx].RECT.right, eax
  sub eax, edi
  mov [xbx].RECT.left, eax
  mov ecx, VIEW_ALL
  sub ecx, dButton
  imul ecx, edi
  mov eax, [xsi].dHeight
  sub eax, edx
  sub eax, ecx
  mov [xbx].RECT.bottom, eax
  sub eax, edi
  mov [xbx].RECT.top, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.GetText
; Purpose:    Describe a block.
; Arguments:  Arg1: Number of the block.
;             Arg2: -> Buffer for the name, 300 characters.
;             Arg3: -> Buffer for the size, 300 characters.
;             Arg4: -> Buffer for more details, 300 characters.
; Return:     Nothing.

Method AtlasView.GetText, uses xbx xdi xsi, dBlock:DWORD, pTitle:POINTER, pDetail:POINTER, pMore:POINTER
  local cSize[32]:CHR, cDate[32]:CHR, cCount[32]:CHR, dCount:DWORD, dNode:DWORD, pName:POINTER, cShare[16]:CHR

  SetObject xsi
  mov xcx, pMore
  mov CHR ptr [xcx], 0
  imul eax, dBlock, sizeof CITYBLOCK
  mov xbx, [xsi].City.pBlocks
  add xbx, xax
  m2m dNode, [xbx].CITYBLOCK.dNode, eax
  OCall [xsi].pTree::DiskTree.GetNode, dNode
  mov xdi, xax
  OCall [xsi].pTree::DiskTree.GetNodeName, dNode
  mov pName, xax
  .if [xbx].CITYBLOCK.dKind == KIND_REST
    mov eax, [xbx].CITYBLOCK.dRest
    and eax, 7FFFFFFFh                                  ;Bit 31: found by the search
    mov dCount, eax
    invoke FormatCount, dCount, addr cCount
    invoke FormatSize, addr [xbx].CITYBLOCK.qRest, addr cSize
    invoke wsprintf, pTitle, $OfsCStr("%s small items"), addr cCount
    invoke StrCopy, pDetail, addr cSize
    invoke wsprintf, pMore, $OfsCStr("In %.200s"), pName
    ExitMethod
  .endif
  invoke wsprintf, pTitle, $OfsCStr("%.280s"), pName
  mov eax, [xdi].DISKNODE.dFlags
  .if eax & NODE_LOCKED
    invoke StrCopy, pDetail, $OfsCStr("Windows does not allow reading this folder")
    ExitMethod
  .elseif eax & NODE_LINK
    invoke StrCopy, pDetail, $OfsCStr("Link to another place, not counted")
    ExitMethod
  .endif
  invoke FormatSize, addr [xdi].DISKNODE.qSize, addr cSize
  invoke FormatDate, addr [xdi].DISKNODE.qTime, addr cDate
  .if [xdi].DISKNODE.dFlags & NODE_FOLDER
    invoke FormatCount, [xdi].DISKNODE.dFiles, addr cCount
    invoke wsprintf, pMore, $OfsCStr("%s files, last change %s"), addr cCount, addr cDate
  .else
    mov eax, [xdi].DISKNODE.dFlags
    shr eax, 8                                          ;TYPE_xxx
    and eax, 0FFh
    lea xcx, HueNames
    mov xcx, [xcx + sizeof(POINTER)*xax]
    mov pName, xcx
    invoke wsprintf, pMore, $OfsCStr("%s, %s"), pName, addr cDate
  .endif
  ;Part of the folder that is shown
  OCall [xsi].pTree::DiskTree.GetNode, [xsi].City.dRoot
  mov xbx, xax
  invoke FormatShare, addr [xdi].DISKNODE.qSize, addr [xbx].DISKNODE.qSize, addr cShare
  invoke wsprintf, pDetail, $OfsCStr("%s, %s of this view"), addr cSize, addr cShare
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.Init
; Purpose:    Initialize the object. pTree must be set.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Parent window HANDLE.
;             Arg3: -> DEF_NEOCONTROL.
; Return:     Nothing. bReady = FALSE if there is not enough memory.

Method AtlasView.Init, uses xsi, pOwner:POINTER, hParent:HWND, pDef:PDEF_NEOCONTROL
  local hBmp:HBITMAP

  SetObject xsi
  OCall [xsi].Scene::D3Scene.Init, xsi
  OCall [xsi].Camera::D3RasterCamera.Init, xsi
  m2z [xsi].Camera.r4HeadB                              ;No light at the camera
  m2z [xsi].Camera.r4HeadG
  m2z [xsi].Camera.r4HeadR
  m2z [xsi].Camera.r4Layer2
  m2m [xsi].Camera.r4ViewTan, r4ViewTangent, eax
  OCall [xsi].City::AtlasCity.Init, xsi, [xsi].pTree
  invoke LoadPngFromResource, $OfsCStr("TEX_PLAIN")
  .if xax != 0
    mov hBmp, xax
    invoke D3CreateTexture, hBmp
    mov [xsi].City.pTextures, xax
    invoke DeleteObject, hBmp
  .endif
  invoke QueryPerformanceFrequency, addr [xsi].qFrequency
  invoke QueryPerformanceCounter, addr [xsi].qCounter
  .if [xsi].City.pBlocks != NULL && [xsi].City.pTextures != NULL
    mov [xsi].bReady, TRUE
  .endif
  ACall xsi.Init, pOwner, hParent, pDef
  m2m [xsi].City.pTheme, [xsi].pTheme, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.Notify
; Purpose:    Tell the parent about a file or folder.
; Arguments:  Arg1: AVN_xxx.
;             Arg2: Number of the node.
; Return:     Nothing.

Method AtlasView.Notify,, dCode:DWORD, dNode:DWORD
  SetObject xcx
  m2m [xcx].dActNode, dNode, eax
  OCall xcx.SendCommand, dCode
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.OnContextMenu
; Purpose:    Event procedure for WM_CONTEXTMENU message: menu key.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: Position on the screen, -1 = keyboard.
; Return:     xax = 0.

Method AtlasView.OnContextMenu, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if DWORD ptr lParam == -1 && [xsi].City.dSelected != -1
    mov eax, [xsi].dWidth
    shr eax, 1
    mov [xsi].MenuPoint.x, eax
    mov eax, [xsi].dHeight
    shr eax, 1
    mov [xsi].MenuPoint.y, eax
    invoke ClientToScreen, [xsi].hWnd, addr [xsi].MenuPoint
    OCall xsi.Notify, AVN_MENU, [xsi].City.dSelected
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message: all keys but Tab are used.
; Arguments:  Arg1: Virtual key.
;             Arg2: -> MSG or NULL.
; Return:     eax = DLGC_xxx.

Method AtlasView.OnGetDlgCode,, wParam:WPARAM, lParam:LPARAM
  mov eax, DLGC_WANTARROWS or DLGC_WANTCHARS
  .if lParam != NULL && DWORD ptr wParam != VK_TAB
    or eax, DLGC_WANTALLKEYS
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: Virtual key.
;             Arg2: Not used.
; Return:     eax = Zero.

Method AtlasView.OnKeyDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  movzx eax, BYTE ptr wParam
  mov [xsi + xax].$Obj(AtlasView).bKeys, TRUE
  .if eax == VK_HOME
    OCall xsi.Overview, FALSE
  .elseif eax == VK_RETURN
    .if [xsi].City.dSelected != -1
      OCall xsi.Notify, AVN_ENTER, [xsi].City.dSelected
    .endif
  .elseif eax == VK_BACK
    OCall xsi.Notify, AVN_UP, 0
  .elseif eax == VK_ESCAPE
    OCall xsi.Select, -1
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.OnKeyUp
; Purpose:    Event procedure for WM_KEYUP message.
; Arguments:  Arg1: Virtual key.
;             Arg2: Not used.
; Return:     eax = Zero.

Method AtlasView.OnKeyUp, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  movzx eax, BYTE ptr wParam
  mov [xsi + xax].$Obj(AtlasView).bKeys, FALSE
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.OnKillFocus
; Purpose:    Event procedure for WM_KILLFOCUS message: the WM_KEYUP messages go elsewhere.
; Arguments:  Arg1: Window HANDLE that gets the focus.
;             Arg2: Not used.
; Return:     eax = Zero.

Method AtlasView.OnKillFocus, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke MemZero, addr [xsi].bKeys, 256
  ACall xsi.OnKillFocus, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.OnMouseLeave
; Purpose:    Event procedure for WM_MOUSELEAVE message.
; Arguments:  Not used.
; Return:     eax = Zero.

Method AtlasView.OnMouseLeave, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov [xsi].bInside, FALSE
  .if [xsi].City.dHover != -1
    mov [xsi].City.dHover, -1
    mov [xsi].bDirty, TRUE
  .endif
  ACall xsi.OnMouseLeave, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.OnMouseMove
; Purpose:    Event procedure for WM_MOUSEMOVE message.
; Arguments:  Arg1: MK_xxx.
;             Arg2: Position.
; Return:     eax = Zero.

Method AtlasView.OnMouseMove, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT, sdStepX:SDWORD, sdStepY:SDWORD

  SetObject xsi
  PntS2Pnt Pnt, lParam
  mov eax, Pnt.x
  sub eax, [xsi].sdMouseX
  mov sdStepX, eax
  mov ecx, Pnt.y
  sub ecx, [xsi].sdMouseY
  mov sdStepY, ecx
  or eax, ecx
  .if [xsi].bTurning != FALSE
    .if eax != 0
      m2m [xsi].sdMouseX, Pnt.x, eax
      m2m [xsi].sdMouseY, Pnt.y, eax
      OCall xsi.Turn, sdStepX, sdStepY
    .endif
    xor eax, eax
    ExitMethod
  .endif
  .if [xsi].dPressedPart == NEO_PART_NONE               ;Otherwise see PartDrag
    .if eax != 0 || [xsi].bInside == FALSE
      mov [xsi].bInside, TRUE
      m2m [xsi].sdMouseX, Pnt.x, eax
      m2m [xsi].sdMouseY, Pnt.y, eax
      mov ebx, [xsi].City.dHover
      OCall xsi.UpdateHover
      .if ebx != [xsi].City.dHover
        mov [xsi].bDirty, TRUE
      .elseif ebx != -1
        OCall xsi.Invalidate                            ;The text follows the pointer
      .endif
    .endif
  .endif
  ACall xsi.OnMouseMove, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.OnMouseWheel
; Purpose:    Event procedure for WM_MOUSEWHEEL message.
; Arguments:  Arg1: HIWORD = distance.
;             Arg2: Position on the screen.
; Return:     eax = Zero.

Method AtlasView.OnMouseWheel, uses xsi, wParam:WPARAM, lParam:LPARAM
  local sdSteps:SDWORD, r4Factor:REAL4

  SetObject xsi
  movsx eax, SWORD ptr wParam[2]
  mov sdSteps, eax
  cvtsi2ss xmm0, sdSteps
  mulss xmm0, $CReal4(-0.00175)                         ;exp(-120*0.00175) = 0.81 per step of the wheel
  movss r4Factor, xmm0
  invoke CityPower, $CReal4(2.7182818), r4Factor        ;2.718 = e
  movss r4Factor, xmm0
  m2m [xsi].r4Follow, $CReal4(9.0), eax
  OCall xsi.Zoom, r4Factor, [xsi].bInside
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.OnRButtonDown
; Purpose:    Event procedure for WM_RBUTTONDOWN message: turn the view.
; Arguments:  Arg1: MK_xxx.
;             Arg2: Position.
; Return:     eax = Zero.

Method AtlasView.OnRButtonDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT

  SetObject xsi
  .if [xsi].dPressedPart == NEO_PART_NONE
    PntS2Pnt Pnt, lParam
    m2m [xsi].sdMouseX, Pnt.x, eax
    mov [xsi].sdDownX, eax
    m2m [xsi].sdMouseY, Pnt.y, eax
    mov [xsi].sdDownY, eax
    mov [xsi].bDragged, FALSE
    mov [xsi].bTurning, TRUE
    invoke SetFocus, [xsi].hWnd
    invoke SetCapture, [xsi].hWnd
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.OnRButtonUp
; Purpose:    Event procedure for WM_RBUTTONUP message: menu, if the mouse was not moved.
; Arguments:  Arg1: MK_xxx.
;             Arg2: Position.
; Return:     eax = Zero.

Method AtlasView.OnRButtonUp, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].bTurning != FALSE
    mov [xsi].bTurning, FALSE
    invoke ReleaseCapture
    .if [xsi].bDragged == FALSE
      mov [xsi].bInside, TRUE
      OCall xsi.UpdateHover
      mov ebx, [xsi].City.dHover
      .if ebx != -1
        imul eax, ebx, sizeof CITYBLOCK
        add xax, [xsi].City.pBlocks
        mov ebx, [xax].CITYBLOCK.dNode
        OCall xsi.Select, ebx
        m2m [xsi].MenuPoint.x, [xsi].sdMouseX, eax
        m2m [xsi].MenuPoint.y, [xsi].sdMouseY, eax
        invoke ClientToScreen, [xsi].hWnd, addr [xsi].MenuPoint
        OCall xsi.Notify, AVN_MENU, ebx
      .endif
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.Overview
; Purpose:    Show all blocks.
; Arguments:  Arg1: TRUE: immediately, FALSE: fly there.
; Return:     Nothing.

Method AtlasView.Overview, uses xsi, bNow:DWORD
  SetObject xsi
  movss xmm0, [xsi].City.r4Width
  mulss xmm0, r4MtHalf
  movss [xsi].GoalFocus.r4X, xmm0
  m2z [xsi].GoalFocus.r4Y
  movss xmm0, [xsi].City.r4Depth
  mulss xmm0, $CReal4(0.47)                             ;The middle, a little nearer to the front
  movss [xsi].GoalFocus.r4Z, xmm0
  ;The front edge has to fit into the width, everything into the height
  mov eax, [xsi].dWidth
  .if eax == 0
    mov eax, 1
  .endif
  cvtsi2ss xmm1, eax
  cvtsi2ss xmm0, [xsi].dHeight
  divss xmm0, xmm1
  mulss xmm0, [xsi].City.r4Width
  mulss xmm0, $CReal4(0.98)                             ;1/(2*0.55) = 0.91 and a small margin
  movss xmm1, [xsi].City.r4Depth
  mulss xmm1, $CReal4(0.33)                             ;The front edge is nearer than the middle
  addss xmm0, xmm1
  movss xmm1, [xsi].City.r4Depth
  mulss xmm1, $CReal4(1.12)                             ;Everything has to fit into the height too
  maxss xmm0, xmm1
  movss [xsi].r4GoalDist, xmm0
  ;High windows: more from above, so that the map uses the height
  cvtsi2ss xmm0, [xsi].dHeight
  mov eax, [xsi].dWidth
  .if eax == 0
    inc eax
  .endif
  cvtsi2ss xmm1, eax
  divss xmm0, xmm1
  mulss xmm0, $CReal4(0.6)
  addss xmm0, $CReal4(0.5)
  Clamp $CReal4(0.85), $CReal4(1.2)                     ;49 to 69 degrees [radian]
  movss [xsi].r4GoalPitch, xmm0
  ;Nearest full turn
  fld [xsi].r4Yaw
  fdiv $CReal4(6.28318531)                              ;2*pi
  frndint
  fmul $CReal4(6.28318531)
  fstp [xsi].r4GoalYaw
  m2m [xsi].r4Follow, $CReal4(4.5), eax                 ;Speed of the flight
  .if bNow != FALSE
    VCopy [xsi].Focus, [xsi].GoalFocus
    m2m [xsi].r4Dist, [xsi].r4GoalDist, eax
    m2m [xsi].r4Yaw, [xsi].r4GoalYaw, eax
    m2m [xsi].r4Pitch, [xsi].r4GoalPitch, eax
  .endif
  mov [xsi].bHome, TRUE
  mov [xsi].bNear, FALSE
  mov [xsi].bMoving, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.Paint
; Purpose:    Paint the control in the back buffer.
; Arguments:  Arg1: -> RECT.
; Return:     Nothing.

Method AtlasView.Paint, uses xbx xsi, pRect:PRECT
  local hPrevFont:HFONT

  SetObject xsi
  .if [xsi].bReady == FALSE
    ExitMethod
  .endif
  mov xbx, pRect
  mov eax, [xbx].RECT.right
  mov ecx, [xbx].RECT.bottom
  .if eax != [xsi].dWidth || ecx != [xsi].dHeight
    mov [xsi].dWidth, eax
    mov [xsi].dHeight, ecx
    mov [xsi].bScene, TRUE
    .if [xsi].bHome != FALSE && [xsi].City.dBlocks != 0
      OCall xsi.Overview, TRUE
    .endif
  .endif
  .if [xsi].bScene != FALSE
    mov [xsi].bScene, FALSE
    OCall xsi.DrawBlocks
  .endif
  mov xax, [xsi].hShotDC
  .if [xsi].dFactor == 1
    mov xax, [xsi].Camera.hDC
  .endif
  mov xbx, xax
  invoke BitBlt, [xsi].Canvas.hDC, 0, 0, [xsi].dWidth, [xsi].dHeight, xbx, 0, 0, SRCCOPY
  invoke GdiFlush
  OCall [xsi].pTheme::NeoTheme.GetFont, [xsi].dDpi
  mov hPrevFont, $invoke(SelectObject, [xsi].Canvas.hDC, xax)
  invoke SetBkMode, [xsi].Canvas.hDC, TRANSPARENT
  OCall xsi.PaintSigns
  OCall xsi.PaintButtons
  .if [xsi].r4Message != 0
    OCall xsi.PaintNote
  .endif
  .if [xsi].City.dHover != -1 && [xsi].dHotPart <= VIEW_PART && \
      [xsi].dPressedPart == NEO_PART_NONE && [xsi].bTurning == FALSE
    OCall xsi.PaintCard
  .endif
  invoke SelectObject, [xsi].Canvas.hDC, hPrevFont
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.PaintButtons
; Purpose:    Paint the buttons for the zoom.
; Arguments:  None.
; Return:     Nothing.

Method AtlasView.PaintButtons, uses xbx xdi xsi
  local Rct:RECT, dRadius:DWORD, dPixel:DWORD, dColor:DWORD, dFace:DWORD, dArm:DWORD, sdX:SDWORD, sdY:SDWORD

  SetObject xsi
  mov dRadius, $32($OCall(xsi.Scale, NEO_RADIUS))
  mov dPixel, $32($OCall(xsi.Scale, 1))
  mov dArm, $32($OCall(xsi.Scale, 5))
  ;Common border
  OCall xsi.GetZoomRect, VIEW_ZOOMIN, addr Rct
  mov ebx, Rct.top
  OCall xsi.GetZoomRect, VIEW_ALL, addr Rct
  mov Rct.top, ebx
  mov ebx, dPixel
  GrowRect Rct, ebx
  OCall xsi.GetColor, NTC_BORDER
  OCall xsi.FillBox, addr Rct, dRadius, eax
  neg ebx
  GrowRect Rct, ebx
  OCall xsi.GetColor, NTC_BUTTON
  OCall xsi.FillBox, addr Rct, dRadius, eax

  mov edi, VIEW_ZOOMIN
  .while edi <= VIEW_ALL
    OCall xsi.GetZoomRect, edi, addr Rct
    ;Colors of a NeoButton: normal, hot, pressed
    xor ebx, ebx
    .if edi == [xsi].dHotPart
      mov ebx, NTC_BUTTON_HOT - NTC_BUTTON
      .if edi == [xsi].dPressedPart
        mov ebx, NTC_BUTTON_PRESSED - NTC_BUTTON
      .endif
    .endif
    lea eax, [ebx + NTC_BUTTON]
    mov dFace, $32($OCall(xsi.GetColor, eax))
    lea eax, [ebx + NTC_TEXT]
    mov dColor, $32($OCall(xsi.GetColor, eax))
    .if ebx != 0
      OCall xsi.FillBox, addr Rct, dRadius, dFace
    .endif
    mov eax, Rct.left
    add eax, Rct.right
    shr eax, 1
    mov sdX, eax
    mov eax, Rct.top
    add eax, Rct.bottom
    shr eax, 1
    mov sdY, eax
    .if edi == VIEW_ALL
      ;Frame of a picture
      mov ebx, dArm
      invoke SetRect, addr Rct, sdX, sdY, sdX, sdY
      GrowRect Rct, ebx
      mov eax, dPixel
      add Rct.right, eax
      add Rct.bottom, eax
      OCall xsi.FillBox, addr Rct, 0, dColor
      mov ebx, dPixel
      neg ebx
      GrowRect Rct, ebx
      OCall xsi.FillBox, addr Rct, 0, dFace
      mov ebx, dPixel
      neg ebx
      GrowRect Rct, ebx
      GrowRect Rct, ebx
      OCall xsi.FillBox, addr Rct, 0, dColor
    .else
      mov eax, sdX
      sub eax, dArm
      mov Rct.left, eax
      mov eax, sdX
      add eax, dArm
      add eax, dPixel
      mov Rct.right, eax
      m2m Rct.top, sdY, eax
      add eax, dPixel
      mov Rct.bottom, eax
      OCall xsi.FillBox, addr Rct, 0, dColor
      .if edi == VIEW_ZOOMIN
        m2m Rct.left, sdX, eax
        add eax, dPixel
        mov Rct.right, eax
        mov eax, sdY
        sub eax, dArm
        mov Rct.top, eax
        mov eax, sdY
        add eax, dArm
        add eax, dPixel
        mov Rct.bottom, eax
        OCall xsi.FillBox, addr Rct, 0, dColor
      .endif
    .endif
    inc edi
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.PaintCard
; Purpose:    Paint the text about the block below the pointer.
; Arguments:  None.
; Return:     Nothing.

Method AtlasView.PaintCard, uses xbx xdi xsi
  local cTitle[320]:CHR, cDetail[320]:CHR, cMore[320]:CHR, Rct:RECT, Line_:RECT, dWide:DWORD, dHigh:DWORD
  local dPad:DWORD, dLine:DWORD, dPixel:DWORD, dGap:DWORD, dRadius:DWORD, hNormal:HFONT, dLimit:DWORD, dRows:DWORD

  SetObject xsi
  OCall xsi.GetText, [xsi].City.dHover, addr cTitle, addr cDetail, addr cMore
  mov dPad, $32($OCall(xsi.Scale, 10))
  mov dGap, $32($OCall(xsi.Scale, 16))
  mov dPixel, $32($OCall(xsi.Scale, 1))
  mov dRadius, $32($OCall(xsi.Scale, NEO_RADIUS))
  mov dLimit, $32($OCall(xsi.Scale, 380))
  OCall [xsi].pTheme::NeoTheme.GetBoldFont, [xsi].dDpi
  mov hNormal, $invoke(SelectObject, [xsi].Canvas.hDC, xax)
  invoke SetRect, addr Line_, 0, 0, 0, 0
  invoke DrawText, [xsi].Canvas.hDC, addr cTitle, -1, addr Line_, DT_CALCRECT or DT_SINGLELINE or DT_NOPREFIX
  m2m dWide, Line_.right, eax
  mov eax, Line_.bottom
  add eax, dPixel
  add eax, dPixel
  mov dLine, eax
  invoke SelectObject, [xsi].Canvas.hDC, hNormal
  mov dRows, 2
  invoke DrawText, [xsi].Canvas.hDC, addr cDetail, -1, addr Line_, DT_CALCRECT or DT_SINGLELINE or DT_NOPREFIX
  sMax dWide, Line_.right, eax
  mov dWide, eax
  .if cMore[0] != 0
    inc dRows
    invoke DrawText, [xsi].Canvas.hDC, addr cMore, -1, addr Line_, DT_CALCRECT or DT_SINGLELINE or DT_NOPREFIX
    sMax dWide, Line_.right, eax
    mov dWide, eax
  .endif
  sMin dWide, dLimit, eax
  add eax, dPad
  add eax, dPad
  mov dWide, eax
  mov eax, dRows
  mul dLine
  add eax, dPad
  add eax, dPad
  mov dHigh, eax

  ;Beside the pointer, inside of the control
  mov eax, [xsi].sdMouseX
  add eax, dGap
  mov ecx, eax
  add ecx, dWide
  .if SDWORD ptr ecx > [xsi].dWidth
    mov eax, [xsi].sdMouseX
    sub eax, dGap
    sub eax, dWide
    .if SDWORD ptr eax < 0
      xor eax, eax
    .endif
  .endif
  mov Rct.left, eax
  add eax, dWide
  mov Rct.right, eax
  mov eax, [xsi].sdMouseY
  add eax, dGap
  mov ecx, eax
  add ecx, dHigh
  .if SDWORD ptr ecx > [xsi].dHeight
    mov eax, [xsi].sdMouseY
    sub eax, dGap
    sub eax, dHigh
    .if SDWORD ptr eax < 0
      xor eax, eax
    .endif
  .endif
  mov Rct.top, eax
  add eax, dHigh
  mov Rct.bottom, eax

  OCall xsi.GetColor, NTC_BORDER
  OCall xsi.FillBox, addr Rct, dRadius, eax
  mov ebx, dPixel
  neg ebx
  GrowRect Rct, ebx
  OCall xsi.GetColor, NTC_FACE
  OCall xsi.FillBox, addr Rct, dRadius, eax
  mov ebx, dPixel
  sub ebx, dPad
  GrowRect Rct, ebx
  mov eax, Rct.top
  add eax, dLine
  mov Rct.bottom, eax
  mov edi, $32($OCall(xsi.GetColor, NTC_TEXT))
  OCall [xsi].pTheme::NeoTheme.GetBoldFont, [xsi].dDpi
  invoke SelectObject, [xsi].Canvas.hDC, xax
  invoke WriteLine, [xsi].Canvas.hDC, addr cTitle, addr Rct, DT_LEFT or DT_END_ELLIPSIS, edi
  invoke SelectObject, [xsi].Canvas.hDC, hNormal
  mov ebx, dLine
  add Rct.top, ebx
  add Rct.bottom, ebx
  invoke WriteLine, [xsi].Canvas.hDC, addr cDetail, addr Rct, DT_LEFT or DT_END_ELLIPSIS, edi
  add Rct.top, ebx
  add Rct.bottom, ebx
  .if cMore[0] != 0
    invoke WriteLine, [xsi].Canvas.hDC, addr cMore, addr Rct, DT_LEFT or DT_END_ELLIPSIS, edi
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.PaintNote
; Purpose:    Paint the short message at the lower edge.
; Arguments:  None.
; Return:     Nothing.

Method AtlasView.PaintNote, uses xbx xdi xsi
  local Rct:RECT, dPad:DWORD, dRadius:DWORD, dBack:DWORD, dColor:DWORD

  SetObject xsi
  mov dPad, $32($OCall(xsi.Scale, 12))
  mov dRadius, $32($OCall(xsi.Scale, NEO_RADIUS))
  invoke SetRect, addr Rct, 0, 0, 0, 0
  invoke DrawText, [xsi].Canvas.hDC, [xsi].pMessage, -1, addr Rct, DT_CALCRECT or DT_SINGLELINE or DT_NOPREFIX
  mov eax, [xsi].dWidth
  sub eax, Rct.right
  sar eax, 1
  mov ebx, eax
  mov edi, [xsi].dHeight
  sub edi, Rct.bottom
  sub edi, dPad
  sub edi, dPad
  invoke OffsetRect, addr Rct, ebx, edi
  mov ebx, dPad
  GrowRect Rct, ebx
  mov dBack, $32($OCall(xsi.GetColor, NTC_TEXT))        ;The colors are exchanged
  mov dColor, $32($OCall(xsi.GetColor, NTC_FACE))
  OCall xsi.FillBox, addr Rct, dRadius, dBack
  invoke WriteLine, [xsi].Canvas.hDC, [xsi].pMessage, addr Rct, DT_CENTER, dColor
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.PaintSigns
; Purpose:    Paint the names of the largest folders and files that can be seen.
; Arguments:  None.
; Return:     Nothing.

Method AtlasView.PaintSigns, uses xbx xdi xsi
  local Signs[SIGN_COUNT]:DISKSIGN, dCandidates:DWORD, dUsed:DWORD, dIndex:DWORD, r4Focal:REAL4, r4Weight:REAL4
  local Point:D3Vector, Diff:D3Vector, r4Side:REAL4, dEdge:DWORD, dCount:DWORD, dSelBlock:DWORD
  local cText[SIGN_CHARS + 4]:CHR, Rct:RECT, RctCut:RECT, RctZoom:RECT, szExtent:POINT, sdBest:SDWORD, dColor:DWORD
  local r4MiddleX:REAL4, r4MiddleZ:REAL4, dChars:DWORD, sdX:SDWORD, sdBestX:SDWORD, dKind:DWORD, dBack:DWORD
  local r4BestWay:REAL4, dEdgeColor:DWORD, dPadX:DWORD, dPadY:DWORD, dPixel:DWORD, dRadius:DWORD, dPost:DWORD
  local dWideFolder:DWORD, dWideFile:DWORD, sdCamX:SDWORD, sdCamY:SDWORD, dHovered:DWORD

  SetObject xsi
  mov dCandidates, 0
  mov dUsed, 0
  mov [xsi].dSigns, 0
  OCall xsi.GetZoomRect, VIEW_ZOOMIN, addr RctZoom
  OCall xsi.GetZoomRect, VIEW_ALL, addr Rct
  m2m RctZoom.bottom, Rct.bottom, eax
  mov dPadX, $32($OCall(xsi.Scale, 7))
  mov dPadY, $32($OCall(xsi.Scale, 2))
  mov dPixel, $32($OCall(xsi.Scale, 1))
  mov dRadius, $32($OCall(xsi.Scale, NEO_RADIUS))
  mov dPost, $32($OCall(xsi.Scale, 8))
  mov dWideFolder, $32($OCall(xsi.Scale, 70))           ;A district needs this width in the picture
  mov dWideFile, $32($OCall(xsi.Scale, 90))             ;A file must be nearer
  mov dSelBlock, 0
  .if [xsi].City.dSelected != -1
    mov dSelBlock, $32($OCall([xsi].City::AtlasCity.FindPlace, [xsi].City.dSelected))
  .endif
  mov eax, [xsi].dHeight
  shr eax, 1
  cvtsi2ss xmm0, eax
  divss xmm0, [xsi].Camera.r4ViewTan
  movss r4Focal, xmm0

  mov dIndex, 1
  mov xbx, [xsi].City.pBlocks
  add xbx, sizeof CITYBLOCK
  .while TRUE
    mov eax, dIndex
    .break .if eax >= [xsi].City.dBlocks
    .if ([xbx].CITYBLOCK.dKind == KIND_REST || [xbx].CITYBLOCK.bLit == FALSE) && eax != dSelBlock
      jmp @@Next
    .endif
    .if [xsi].City.dOnly != -1 && [xbx].CITYBLOCK.dKind != KIND_DISTRICT
      OCall [xsi].City::AtlasCity.GetHue, [xbx].CITYBLOCK.dNode
      cmp eax, [xsi].City.dOnly
      jne @@Next
    .endif
    movss xmm0, [xbx].CITYBLOCK.Now_.r4X0
    addss xmm0, [xbx].CITYBLOCK.Now_.r4X1
    mulss xmm0, r4MtHalf
    movss r4MiddleX, xmm0
    movss Point.r4X, xmm0
    m2m Point.r4Y, [xbx].CITYBLOCK.Now_.r4Y1, eax
    movss xmm0, [xbx].CITYBLOCK.Now_.r4Z0
    addss xmm0, [xbx].CITYBLOCK.Now_.r4Z1
    mulss xmm0, r4MtHalf
    movss r4MiddleZ, xmm0
    movss Point.r4Z, xmm0
    ;Size in the picture
    movss xmm0, [xbx].CITYBLOCK.Now_.r4X1
    subss xmm0, [xbx].CITYBLOCK.Now_.r4X0
    movss xmm1, [xbx].CITYBLOCK.Now_.r4Z1
    subss xmm1, [xbx].CITYBLOCK.Now_.r4Z0
    mulss xmm0, xmm1
    sqrtss xmm0, xmm0
    movss r4Side, xmm0
    VSub Diff, Point, [xsi].Camera.Displacement
    VDot Diff, [xsi].Camera.VectronZ.Vt
    comiss xmm0, r4MtTwo
    jbe @@Next
    movss xmm1, r4Side
    mulss xmm1, r4Focal
    divss xmm1, xmm0
    movss r4Weight, xmm1
    mov eax, dIndex
    .if eax == dSelBlock
      m2m r4Weight, r4CtBig, eax                        ;Always
    .else
      mov eax, dWideFolder
      .if [xbx].CITYBLOCK.dKind == KIND_FILE
        mov eax, dWideFile
      .endif
      cvtsi2ss xmm0, eax
      comiss xmm1, xmm0
      jbe @@Next
      .if [xbx].CITYBLOCK.dKind == KIND_FILE            ;Folders first
        mulss xmm1, $CReal4(0.3)
        movss r4Weight, xmm1
      .endif
    .endif

    ;District: middle of the edge that is the lowest one in the picture. File: middle of the roof
    mov sdBest, 80000000h                               ;Smallest SDWORD
    mov dEdge, 0
    .while dEdge < 4
      .if [xbx].CITYBLOCK.dKind == KIND_DISTRICT
        m2m Point.r4X, r4MiddleX, eax
        m2m Point.r4Z, r4MiddleZ, eax
        .if dEdge == 0
          m2m Point.r4X, [xbx].CITYBLOCK.Now_.r4X0, eax
        .elseif dEdge == 1
          m2m Point.r4X, [xbx].CITYBLOCK.Now_.r4X1, eax
        .elseif dEdge == 2
          m2m Point.r4Z, [xbx].CITYBLOCK.Now_.r4Z0, eax
        .else
          m2m Point.r4Z, [xbx].CITYBLOCK.Now_.r4Z1, eax
        .endif
      .endif
      VSub Diff, Point, [xsi].Camera.Displacement
      VDot Diff, [xsi].Camera.VectronZ.Vt
      comiss xmm0, r4MtTwo
      .if !CARRY?
        movss xmm3, r4Focal
        divss xmm3, xmm0
        VDot Diff, [xsi].Camera.VectronX.Vt
        mulss xmm0, xmm3
        cvtss2si eax, xmm0
        mov ecx, [xsi].dWidth
        shr ecx, 1
        add eax, ecx
        mov sdX, eax
        VDot Diff, [xsi].Camera.VectronY.Vt
        mulss xmm0, xmm3
        cvtss2si ecx, xmm0
        mov eax, [xsi].dHeight
        shr eax, 1
        sub eax, ecx
        .if SDWORD ptr eax > sdBest
          mov sdBest, eax
          m2m sdBestX, sdX, ecx
          VDot Diff, Diff
          sqrtss xmm0, xmm0
          movss r4BestWay, xmm0
        .endif
      .endif
      .break .if [xbx].CITYBLOCK.dKind != KIND_DISTRICT
      inc dEdge
    .endw
    mov eax, sdBest
    .if SDWORD ptr eax < 0 || SDWORD ptr eax > [xsi].dHeight
      jmp @@Next
    .endif
    mov eax, sdBestX
    .if SDWORD ptr eax < 0 || SDWORD ptr eax > [xsi].dWidth
      jmp @@Next
    .endif

    ;Insert it, the largest first
    mov ecx, dCandidates
    mov eax, r4Weight                                   ;Positive: compare like integers
    .if ecx == SIGN_COUNT
      dec ecx
      imul edx, ecx, sizeof DISKSIGN
      .if eax <= Signs[xdx].r4Weight
        jmp @@Next
      .endif
    .else
      inc dCandidates
    .endif
    imul edx, ecx, sizeof DISKSIGN
    lea xdi, Signs
    add xdi, xdx
    .while ecx != 0
      .break .if eax <= [xdi - sizeof DISKSIGN].DISKSIGN.r4Weight
      s2s DISKSIGN ptr [xdi], DISKSIGN ptr [xdi - sizeof DISKSIGN], xmm0, xmm1, xdx, xdx
      sub xdi, sizeof DISKSIGN
      dec ecx
    .endw
    mov [xdi].DISKSIGN.r4Weight, eax
    m2m [xdi].DISKSIGN.dBlock, dIndex, eax
    m2m [xdi].DISKSIGN.sdX, sdBestX, eax
    m2m [xdi].DISKSIGN.sdY, sdBest, eax
    m2m [xdi].DISKSIGN.r4Way, r4BestWay, eax
  @@Next:
    add xbx, sizeof CITYBLOCK
    inc dIndex
  .endw

  ;Write them
  m2m dHovered, [xsi].City.dHover, eax
  mov dIndex, 0
  .while TRUE
    mov eax, dIndex
    .break .if eax >= dCandidates
    imul eax, eax, sizeof DISKSIGN
    lea xdi, Signs
    add xdi, xax
    imul eax, [xdi].DISKSIGN.dBlock, sizeof CITYBLOCK
    mov xbx, [xsi].City.pBlocks
    add xbx, xax
    m2m dKind, [xbx].CITYBLOCK.dKind, eax
    mov ecx, [xbx].CITYBLOCK.dNode
    mov eax, [xdi].DISKSIGN.dBlock
    .if eax == dSelBlock                                ;It may be inside: small files, folder that is not divided
      mov ecx, [xsi].City.dSelected
    .endif
    mov eax, ecx
    OCall [xsi].pTree::DiskTree.GetNodeName, eax
    xor ecx, ecx
    .while ecx < SIGN_CHARS
      mov dx, CHR ptr [xax + sizeof(CHR)*xcx]
      mov cText[sizeof(CHR)*xcx], dx
      .break .if dx == 0
      inc ecx
    .endw
    .if ecx == SIGN_CHARS
      mov cText[sizeof(CHR)*(SIGN_CHARS - 1)], 2026h    ;Three points in one character
      mov cText[sizeof(CHR)*SIGN_CHARS], 0
    .endif
    mov dChars, ecx
    invoke GetTextExtentPoint32, [xsi].Canvas.hDC, addr cText, dChars, addr szExtent
    mov eax, szExtent.x
    add eax, dPadX
    add eax, dPadX
    mov ecx, eax
    shr eax, 1
    mov edx, [xdi].DISKSIGN.sdX
    sub edx, eax
    mov Rct.left, edx
    add edx, ecx
    mov Rct.right, edx
    mov eax, [xdi].DISKSIGN.sdY
    .if dKind != KIND_DISTRICT
      sub eax, dPost                                    ;The sign of a block stands on a post
    .endif
    mov Rct.bottom, eax
    sub eax, szExtent.y
    sub eax, dPadY
    sub eax, dPadY
    mov Rct.top, eax

    ;Free place?
    mov dCount, 0
    lea xbx, [xsi].SignRects
    .while TRUE
      mov eax, dCount
      .break .if eax >= dUsed
      invoke IntersectRect, addr RctCut, addr Rct, xbx
      .break .if eax != 0
      add xbx, sizeof RECT
      inc dCount
    .endw
    invoke IntersectRect, addr RctCut, addr Rct, addr RctZoom
    .if eax != 0                                        ;Behind the buttons
      mov dCount, -1
    .endif
    ;Behind another block?
    mov eax, dCount
    .if eax == dUsed
      mov eax, [xdi].DISKSIGN.sdX
      imul eax, [xsi].dFactor
      mov sdCamX, eax
      mov eax, [xdi].DISKSIGN.sdY
      imul eax, [xsi].dFactor
      mov sdCamY, eax
      OCall [xsi].City::AtlasCity.Pick, addr [xsi].Camera, sdCamX, sdCamY
      movss xmm0, [xsi].City.r4HitWay
      mulss xmm0, $CReal4(1.02)
      addss xmm0, r4MtOne
      comiss xmm0, [xdi].DISKSIGN.r4Way
      .if CARRY? && eax != -1
        mov ecx, [xdi].DISKSIGN.dBlock
        .if ecx != dSelBlock
          mov dCount, -1
        .endif
      .endif
    .endif
    mov eax, dCount
    .if eax == dUsed
      s2s RECT ptr [xbx], Rct, xmm0, xmm1, xax, xcx
      mov eax, dUsed
      m2m [xsi + sizeof(DWORD)*xax].$Obj(AtlasView).SignBlocks, [xdi].DISKSIGN.dBlock, ecx
      inc dUsed
      m2m [xsi].dSigns, dUsed, eax
      mov eax, [xdi].DISKSIGN.dBlock
      .if eax == dSelBlock
        mov dBack, $32($OCall(xsi.GetColor, NTC_ACCENT))
        mov dEdgeColor, eax
        mov dColor, $32($OCall(xsi.GetColor, NTC_ACCENT_TEXT))
      .else
        mov ecx, NTC_FACE
        .if eax == dHovered
          mov ecx, NTC_FACE_HOT
        .endif
        mov eax, ecx
        mov dBack, $32($OCall(xsi.GetColor, eax))
        mov dEdgeColor, $32($OCall(xsi.GetColor, NTC_BORDER))
        mov dColor, $32($OCall(xsi.GetColor, NTC_TEXT))
      .endif
      .if dKind != KIND_DISTRICT
        m2m RctCut.left, [xdi].DISKSIGN.sdX, eax
        add eax, dPixel
        mov RctCut.right, eax
        m2m RctCut.top, Rct.bottom, eax
        add eax, dPost
        mov RctCut.bottom, eax
        OCall xsi.FillBox, addr RctCut, 0, dEdgeColor   ;Post
      .endif
      OCall xsi.FillBox, addr Rct, dRadius, dEdgeColor
      mov ebx, dPixel
      neg ebx
      GrowRect Rct, ebx
      OCall xsi.FillBox, addr Rct, dRadius, dBack
      invoke WriteLine, [xsi].Canvas.hDC, addr cText, addr Rct, DT_CENTER, dColor
    .endif
    inc dIndex
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.PartAt
; Purpose:    Return the part at a position.
; Arguments:  Arg1: x.
;             Arg2: y.
; Return:     eax = VIEW_xxx.

Method AtlasView.PartAt, uses xbx xsi, sdX:SDWORD, sdY:SDWORD
  local Rct:RECT

  SetObject xsi
  .if [xsi].dPressedPart == VIEW_PART
    mov eax, VIEW_PART                                  ;The picture is moved, also outside of the control
    ExitMethod
  .endif
  mov ebx, VIEW_ZOOMIN
  .while ebx <= VIEW_ALL
    OCall xsi.GetZoomRect, ebx, addr Rct
    mov eax, sdX
    mov ecx, sdY
    .if SDWORD ptr eax >= Rct.left && SDWORD ptr eax < Rct.right && \
        SDWORD ptr ecx >= Rct.top && SDWORD ptr ecx < Rct.bottom
      mov eax, ebx
      ExitMethod
    .endif
    inc ebx
  .endw
  mov eax, VIEW_PART
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.PartCancel
; Purpose:    The mouse capture was lost.
; Arguments:  None.
; Return:     Nothing.

Method AtlasView.PartCancel
  SetObject xcx
  mov [xcx].bDragged, FALSE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.PartDrag
; Purpose:    The mouse was moved with the left button down: the blocks follow it.
; Arguments:  Arg1: x.
;             Arg2: y.
; Return:     Nothing.

Method AtlasView.PartDrag, uses xsi, sdX:SDWORD, sdY:SDWORD
  local sdStepX:SDWORD, sdStepY:SDWORD, r4Meter:REAL4, r4Sin:REAL4, r4Cos:REAL4, r4Side:REAL4, r4Ahead:REAL4

  SetObject xsi
  .if [xsi].dPressedPart != VIEW_PART || [xsi].dHeight == 0
    ExitMethod
  .endif
  mov eax, sdX
  sub eax, [xsi].sdMouseX
  mov sdStepX, eax
  mov eax, sdY
  sub eax, [xsi].sdMouseY
  mov sdStepY, eax
  m2m [xsi].sdMouseX, sdX, eax
  m2m [xsi].sdMouseY, sdY, eax
  for Axis, <X, Y>
    mov eax, [xsi].sdMouse&Axis
    sub eax, [xsi].sdDown&Axis
    .if SDWORD ptr eax > 4 || SDWORD ptr eax < -4       ;A click may shake a little [pixel]
      mov [xsi].bDragged, TRUE
    .endif
  endm
  .if [xsi].bDragged == FALSE
    ExitMethod
  .endif
  m2m [xsi].r4Follow, $CReal4(16.0), eax                ;The mouse needs a fast reaction
  movss xmm0, [xsi].r4Dist
  addss xmm0, xmm0
  mulss xmm0, r4ViewTangent
  cvtsi2ss xmm1, [xsi].dHeight
  divss xmm0, xmm1
  movss r4Meter, xmm0                                   ;Meters per pixel
  SinCos [xsi].r4Pitch, r4Sin, r4Cos
  cvtsi2ss xmm0, sdStepX
  mulss xmm0, r4Meter
  movss r4Side, xmm0
  cvtsi2ss xmm0, sdStepY
  mulss xmm0, r4Meter
  movss xmm1, r4Sin
  maxss xmm1, $CReal4(0.3)                              ;Flat views: not too fast
  divss xmm0, xmm1
  movss r4Ahead, xmm0
  SinCos [xsi].r4Yaw, r4Sin, r4Cos
  ;Ahead = (sin, cos), right = (cos, -sin)
  movss xmm0, r4Ahead
  mulss xmm0, r4Sin
  movss xmm1, r4Side
  mulss xmm1, r4Cos
  subss xmm0, xmm1
  addss xmm0, [xsi].GoalFocus.r4X
  movss [xsi].GoalFocus.r4X, xmm0
  movss xmm0, r4Ahead
  mulss xmm0, r4Cos
  movss xmm1, r4Side
  mulss xmm1, r4Sin
  addss xmm0, xmm1
  addss xmm0, [xsi].GoalFocus.r4Z
  movss [xsi].GoalFocus.r4Z, xmm0
  mov [xsi].bHome, FALSE
  mov [xsi].bNear, FALSE
  mov [xsi].bMoving, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.PartPress
; Purpose:    The left button was pressed. A double click goes into a folder or opens a file.
; Arguments:  Arg1: VIEW_xxx.
;             Arg2: x.
;             Arg3: y.
; Return:     Nothing.

Method AtlasView.PartPress, uses xbx xsi, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  m2m [xsi].sdMouseX, sdX, eax
  mov [xsi].sdDownX, eax
  m2m [xsi].sdMouseY, sdY, eax
  mov [xsi].sdDownY, eax
  mov [xsi].bInside, TRUE
  mov [xsi].bDragged, FALSE
  mov [xsi].bEntered, FALSE
  .if dPart == VIEW_PART
    OCall xsi.UpdateHover
    OCall xsi.IsDoubleClick, dPart
    .if eax != FALSE
      mov ebx, [xsi].City.dHover
      .if ebx != -1
        imul eax, ebx, sizeof CITYBLOCK
        add xax, [xsi].City.pBlocks
        mov ebx, [xax].CITYBLOCK.dNode
        ;After the first click another block can be here: it must not be opened
        .if ebx == [xsi].dClicked && [xax].CITYBLOCK.dKind != KIND_REST
          mov [xsi].bEntered, TRUE
          mov [xsi].dClicked, -1
          OCall xsi.Notify, AVN_ENTER, ebx
        .endif
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.PartRelease
; Purpose:    The left button was released.
; Arguments:  Arg1: VIEW_xxx.
;             Arg2: TRUE = the pointer is still there.
; Return:     Nothing.

Method AtlasView.PartRelease, uses xbx xsi, dPart:DWORD, dInside:DWORD
  SetObject xsi
  .if dPart == VIEW_PART
    .if [xsi].bDragged == FALSE && [xsi].bEntered == FALSE
      OCall xsi.UpdateHover
      mov eax, [xsi].City.dHover
      mov ebx, -1
      .if eax != -1 && eax != 0                         ;Empty place and ground: nothing is chosen
        imul eax, eax, sizeof CITYBLOCK
        add xax, [xsi].City.pBlocks
        mov ebx, [xax].CITYBLOCK.dNode
      .endif
      mov [xsi].dClicked, ebx
      OCall xsi.Select, ebx
    .endif
    mov [xsi].bDragged, FALSE
  .elseif dInside != FALSE
    m2m [xsi].r4Follow, $CReal4(9.0), eax
    .if dPart == VIEW_ZOOMIN
      OCall xsi.Zoom, $CReal4(0.7), FALSE
    .elseif dPart == VIEW_ZOOMOUT
      OCall xsi.Zoom, $CReal4(1.42857), FALSE
    .else
      OCall xsi.Overview, FALSE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.PlaceCamera
; Purpose:    Set the camera from Focus, r4Dist, r4Yaw and r4Pitch.
; Arguments:  None.
; Return:     Nothing.

Method AtlasView.PlaceCamera, uses xsi
  local AxisX:D3Vector, AxisY:D3Vector, AxisZ:D3Vector, r4Sin:REAL4, r4Cos:REAL4, r4Down:REAL4, r4Level:REAL4, r4Back:REAL4, Target:D3Vector

  SetObject xsi
  SinCos [xsi].r4Pitch, r4Down, r4Level
  SinCos [xsi].r4Yaw, r4Sin, r4Cos
  movss xmm0, r4Sin
  mulss xmm0, r4Level
  movss AxisZ.r4X, xmm0
  xorps xmm0, xmm0
  subss xmm0, r4Down
  movss AxisZ.r4Y, xmm0
  movss xmm0, r4Cos
  mulss xmm0, r4Level
  movss AxisZ.r4Z, xmm0
  m2m AxisX.r4X, r4Cos, eax
  m2z AxisX.r4Y
  xorps xmm0, xmm0
  subss xmm0, r4Sin
  movss AxisX.r4Z, xmm0
  VCross AxisY, AxisZ, AxisX
  xorps xmm0, xmm0
  subss xmm0, [xsi].r4Dist
  movss r4Back, xmm0
  VCopy Target, [xsi].Focus
  movss xmm0, Target.r4Y
  maxss xmm0, [xsi].r4Ground
  movss Target.r4Y, xmm0
  VMad [xsi].Camera.Displacement, Target, AxisZ, r4Back
  OCall [xsi].City::AtlasCity.GroundAt, [xsi].Camera.Displacement.r4X, [xsi].Camera.Displacement.r4Z
  addss xmm0, $CReal4(1.6)                              ;Not below the ground [m]
  maxss xmm0, [xsi].Camera.Displacement.r4Y
  movss [xsi].Camera.Displacement.r4Y, xmm0
  VCopy [xsi].Camera.VectronX.Vt, AxisX
  VCopy [xsi].Camera.VectronY.Vt, AxisY
  VCopy [xsi].Camera.VectronZ.Vt, AxisZ
  ;Far away everything fades a little into the background
  movss xmm0, [xsi].r4Dist
  maxss xmm0, $CReal4(900.0)                            ;[m]
  movss [xsi].Camera.r4HazeStart, xmm0
  addss xmm0, $CReal4(4600.0)
  movss [xsi].Camera.r4HazeEnd, xmm0
  m2m [xsi].Camera.r4HazeLimit, $CReal4(9000.0), eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.ReadKeys
; Purpose:    Move the view as long as keys are down.
; Arguments:  None.
; Return:     Nothing.

KeyDown macro Key1:req, Key2:req                        ;;ZERO? = both are up
  mov al, [xsi].bKeys[Key1]
  or al, [xsi].bKeys[Key2]
endm

KeyPair macro Target:req, Plus1:req, Plus2:req, Minus1:req, Minus2:req
  KeyDown Plus1, Plus2
  .if !ZERO?
    movss xmm0, Target
    addss xmm0, r4MtOne
    movss Target, xmm0
  .endif
  KeyDown Minus1, Minus2
  .if !ZERO?
    movss xmm0, Target
    subss xmm0, r4MtOne
    movss Target, xmm0
  .endif
endm

Method AtlasView.ReadKeys, uses xbx xsi
  local r4Side:REAL4, r4Ahead:REAL4, r4Turn:REAL4, r4Tilt:REAL4, r4High:REAL4, r4Speed:REAL4, r4Sin:REAL4, r4Cos:REAL4, bAny:DWORD

  SetObject xsi
  m2z r4Side
  m2z r4Ahead
  m2z r4Turn
  m2z r4Tilt
  m2z r4High
  .if [xsi].bKeys[VK_CONTROL] == FALSE
    KeyPair r4Side, VK_RIGHT, "D", VK_LEFT, "A"
    KeyPair r4Ahead, VK_UP, "W", VK_DOWN, "S"
    KeyPair r4Turn, "E", "E", "Q", "Q"
    KeyPair r4High, VK_PRIOR, VK_SUBTRACT, VK_NEXT, VK_ADD
  .endif
  mov eax, r4Side
  or eax, r4Ahead
  or eax, r4Turn
  or eax, r4Tilt
  or eax, r4High
  and eax, 7FFFFFFFh
  .if eax == 0
    ExitMethod
  .endif

  m2m [xsi].r4Follow, $CReal4(9.0), eax                 ;Softer than the mouse
  mov [xsi].bHome, FALSE
  mov [xsi].bNear, FALSE
  mov [xsi].bMoving, TRUE
  movss xmm1, [xsi].r4Time
  movss xmm2, xmm1
  .if [xsi].bKeys[VK_SHIFT] != FALSE
    mulss xmm2, r4MtThree
  .endif
  movss r4Speed, xmm2
  movss xmm0, r4Turn
  mulss xmm0, xmm1
  mulss xmm0, $CReal4(1.7)                              ;Turn: radian per second
  addss xmm0, [xsi].r4GoalYaw
  movss [xsi].r4GoalYaw, xmm0
  movss xmm0, r4Tilt
  mulss xmm0, xmm1
  mulss xmm0, $CReal4(-1.1)                             ;Up and down: radian per second
  addss xmm0, [xsi].r4GoalPitch
  Clamp $CReal4(0.1), $CReal4(1.52)                     ;Between flat and straight down [radian]
  movss [xsi].r4GoalPitch, xmm0
  .if r4High != 0
    movss xmm0, r4High
    mulss xmm0, r4Speed
    mulss xmm0, $CReal4(1.4)                            ;Factor 4 per second
    movss r4High, xmm0
    invoke CityPower, $CReal4(2.7182818), r4High        ;2.718 = e
    movss r4High, xmm0
    OCall xsi.Zoom, r4High, FALSE
  .endif

  ;Slow above a street, fast high above the city
  movss xmm0, [xsi].r4GoalDist
  addss xmm0, $CReal4(20.0)                             ;Speed: 85 % of the distance per second, but not 0
  mulss xmm0, $CReal4(0.85)
  mulss xmm0, r4Speed
  movss r4Speed, xmm0
  for Item, <r4Side, r4Ahead>
    movss xmm0, Item
    mulss xmm0, r4Speed
    movss Item, xmm0
  endm
  SinCos [xsi].r4Yaw, r4Sin, r4Cos
  movss xmm0, r4Ahead
  mulss xmm0, r4Sin
  movss xmm1, r4Side
  mulss xmm1, r4Cos
  addss xmm0, xmm1
  addss xmm0, [xsi].GoalFocus.r4X
  movss xmm1, [xsi].City.r4Width
  addss xmm1, $CReal4(200.0)                            ;The view may leave the city a little [m]
  minss xmm0, xmm1
  maxss xmm0, $CReal4(-200.0)
  movss [xsi].GoalFocus.r4X, xmm0
  movss xmm0, r4Ahead
  mulss xmm0, r4Cos
  movss xmm1, r4Side
  mulss xmm1, r4Sin
  subss xmm0, xmm1
  addss xmm0, [xsi].GoalFocus.r4Z
  movss xmm1, [xsi].City.r4Depth
  addss xmm1, $CReal4(200.0)
  minss xmm0, xmm1
  maxss xmm0, $CReal4(-200.0)
  movss [xsi].GoalFocus.r4Z, xmm0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.Say
; Purpose:    Show a short message for some seconds.
; Arguments:  Arg1: -> Text, it is not copied.
; Return:     Nothing.

Method AtlasView.Say,, pText:POINTER
  SetObject xcx
  m2m [xcx].pMessage, pText, xax
  m2m [xcx].r4Message, $CReal4(4.0), eax                ;[s]
  mov [xcx].bDirty, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.Select
; Purpose:    Choose a file or folder and tell it to the parent.
; Arguments:  Arg1: Number of the node, -1 = nothing.
; Return:     Nothing.

Method AtlasView.Select, uses xsi, dNode:DWORD
  SetObject xsi
  mov eax, dNode
  .if eax != [xsi].City.dSelected
    mov [xsi].City.dSelected, eax
    mov [xsi].bNear, FALSE                              ;Until FlyTo
    OCall [xsi].City::AtlasCity.Recolor
    mov [xsi].bDirty, TRUE
    OCall xsi.Notify, AVN_SELECT, dNode
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.ShowFolder
; Purpose:    Show another folder. The view goes on without a jump.
; Arguments:  Arg1: Number of the node.
; Return:     Nothing.

Method AtlasView.ShowFolder, uses xsi, dNode:DWORD
  SetObject xsi
  mov [xsi].dSigns, 0                                   ;They belong to the old blocks
  mov [xsi].dClicked, -1
  m2z [xsi].r4Message
  OCall [xsi].City::AtlasCity.Build, dNode, TRUE
  OCall [xsi].City::AtlasCity.Recolor
  .if [xsi].City.bMoved != FALSE                        ;There are new coordinates
    for Axis, <X, Y, Z>
      movss xmm0, [xsi].Focus.r4&Axis
      mulss xmm0, [xsi].City.r4MoveScale
      addss xmm0, [xsi].City.r4Move&Axis
      movss [xsi].Focus.r4&Axis, xmm0
    endm
    movss xmm0, [xsi].r4Dist
    mulss xmm0, [xsi].City.r4MoveScale
    movss [xsi].r4Dist, xmm0
  .endif
  OCall xsi.Overview, FALSE
  mov [xsi].bDirty, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method AtlasView.Startup
  DCall NULL::NeoControl.RegisterClass, offset szAtlasViewClass, $MethodAddr(AtlasView.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.Tick
; Purpose:    Move everything and paint a new picture if something has changed.
; Arguments:  None.
; Return:     eax = TRUE if a movement goes on.

Follow macro Value:req, Goal_:req, Small:req            ;;The camera goes on as long as one value moves
  local @@Near
  Toward [xsi].Value, [xsi].Goal_, [xsi].r4Follow, [xsi].r4Time
  subss xmm0, [xsi].Goal_
  andps xmm0, OWORD ptr Mt16Abs
  comiss xmm0, Small
  jbe @@Near
  mov [xsi].bMoving, TRUE
@@Near:
endm

Method AtlasView.Tick, uses xbx xsi
  local qNow:QWORD, r4Near:REAL4, r4High:REAL4

  SetObject xsi
  invoke QueryPerformanceCounter, addr qNow
  fild qNow
  fild [xsi].qCounter
  fsubp st(1), st(0)
  fild [xsi].qFrequency
  fdivp st(1), st(0)
  fstp [xsi].r4Time
  m2m DWORD ptr [xsi].qCounter[0], DWORD ptr qNow[0], eax
  m2m DWORD ptr [xsi].qCounter[4], DWORD ptr qNow[4], eax
  .if [xsi].bReady == FALSE || $invoke(IsWindowVisible, [xsi].hWnd) == FALSE
    xor eax, eax
    ExitMethod
  .endif
  .if [xsi].r4Message != 0                              ;With the real time
    CountDown [xsi].r4Message, [xsi].r4Time
    .if [xsi].r4Message == 0
      OCall xsi.Invalidate
    .endif
  .endif
  mov eax, [xsi].r4Time                                 ;Not negative: compare like integers
  .if eax > r4MaxStep                                   ;Continue without a jump after a pause
    m2m [xsi].r4Time, r4MaxStep, eax
  .endif
  OCall xsi.ReadKeys
  .if [xsi].City.r4Moving != 0
    mov [xsi].bDirty, TRUE
    OCall [xsi].City::AtlasCity.Move, [xsi].r4Time
  .endif
  .if [xsi].bMoving != FALSE
    mov [xsi].bMoving, FALSE
    mov [xsi].bDirty, TRUE
    movss xmm0, [xsi].r4GoalDist
    mulss xmm0, $CReal4(0.0005)                         ;The movement ends when 0.05 % of the distance is left
    movss r4Near, xmm0
    Follow Focus.r4X, GoalFocus.r4X, r4Near
    Follow Focus.r4Y, GoalFocus.r4Y, r4Near
    Follow Focus.r4Z, GoalFocus.r4Z, r4Near
    OCall [xsi].City::AtlasCity.GroundAt, [xsi].Focus.r4X, [xsi].Focus.r4Z
    movss r4High, xmm0
    Toward [xsi].r4Ground, r4High, $CReal4(8.0), [xsi].r4Time ;Follow the ground softly
    Follow r4Dist, r4GoalDist, r4Near
    Follow r4Yaw, r4GoalYaw, $CReal4(0.0005)            ;[radian]
    Follow r4Pitch, r4GoalPitch, $CReal4(0.0005)
  .endif
  .if [xsi].bDirty != FALSE
    mov [xsi].bDirty, FALSE
    mov [xsi].bScene, TRUE
    OCall xsi.PlaceCamera
    .if [xsi].dPressedPart == NEO_PART_NONE && [xsi].bTurning == FALSE
      OCall xsi.UpdateHover
    .endif
    OCall xsi.Invalidate
    invoke UpdateWindow, [xsi].hWnd
  .endif
  xor eax, eax
  .if [xsi].bMoving != FALSE || [xsi].City.r4Moving != 0
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.Turn
; Purpose:    Turn and tilt the view.
; Arguments:  Arg1: Horizontal movement of the mouse [pixel].
;             Arg2: Vertical movement.
; Return:     Nothing.

Method AtlasView.Turn, uses xsi, sdStepX:SDWORD, sdStepY:SDWORD
  SetObject xsi
  for Axis, <X, Y>
    mov eax, [xsi].sdMouse&Axis
    sub eax, [xsi].sdDown&Axis
    .if SDWORD ptr eax > 4 || SDWORD ptr eax < -4       ;A click may shake a little [pixel]
      mov [xsi].bDragged, TRUE
    .endif
  endm
  .if [xsi].bDragged != FALSE
    m2m [xsi].r4Follow, $CReal4(16.0), eax              ;The mouse needs a fast reaction
    cvtsi2ss xmm0, sdStepX
    mulss xmm0, $CReal4(0.006)                          ;Radian per pixel
    addss xmm0, [xsi].r4GoalYaw
    movss [xsi].r4GoalYaw, xmm0
    cvtsi2ss xmm0, sdStepY
    mulss xmm0, $CReal4(0.005)                          ;The same for up and down
    addss xmm0, [xsi].r4GoalPitch
    Clamp $CReal4(0.1), $CReal4(1.52)                   ;Between flat and straight down [radian]
    movss [xsi].r4GoalPitch, xmm0
    mov [xsi].bHome, FALSE
    mov [xsi].bNear, FALSE
    mov [xsi].bMoving, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.UpdateHover
; Purpose:    Find the block below the pointer.
; Arguments:  None.
; Return:     Nothing.

Method AtlasView.UpdateHover, uses xbx xdi xsi
  local dSign:DWORD

  SetObject xsi
  mov [xsi].City.dHover, -1
  .if [xsi].bInside == FALSE || [xsi].Camera.dSizeY == 0 || [xsi].City.dBlocks == 0
    ExitMethod
  .endif
  mov ebx, [xsi].sdMouseX
  mov edi, [xsi].sdMouseY
  OCall xsi.PartAt, ebx, edi
  .if eax != VIEW_PART                                  ;A button
    ExitMethod
  .endif
  ;A sign stands for its folder or file
  mov dSign, 0
  .while TRUE
    mov eax, dSign
    .break .if eax >= [xsi].dSigns
    imul eax, eax, sizeof RECT
    lea xcx, [xsi].SignRects
    add xcx, xax
    .if SDWORD ptr ebx >= [xcx].RECT.left && SDWORD ptr ebx < [xcx].RECT.right && \
        SDWORD ptr edi >= [xcx].RECT.top && SDWORD ptr edi < [xcx].RECT.bottom
      mov eax, dSign
      mov eax, [xsi + sizeof(DWORD)*xax].$Obj(AtlasView).SignBlocks
      .if eax < [xsi].City.dBlocks
        mov [xsi].City.dHover, eax
      .endif
      ExitMethod
    .endif
    inc dSign
  .endw
  imul ebx, [xsi].dFactor
  imul edi, [xsi].dFactor
  OCall [xsi].City::AtlasCity.Pick, addr [xsi].Camera, ebx, edi
  mov [xsi].City.dHover, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method AtlasView.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasView.Zoom
; Purpose:    Go closer or farther away.
; Arguments:  Arg1: Factor for the distance.
;             Arg2: TRUE: toward the point below the mouse.
; Return:     Nothing.

Method AtlasView.Zoom, uses xsi, r4Factor:REAL4, bPoint:DWORD
  local r4Rest:REAL4, sdCamX:SDWORD, sdCamY:SDWORD

  SetObject xsi
  movss xmm0, [xsi].r4GoalDist
  mulss xmm0, r4Factor
  Clamp $CReal4(8.0), $CReal4(3200.0)                   ;Nearest and farthest view [m]
  movss xmm1, xmm0
  divss xmm1, [xsi].r4GoalDist
  movss [xsi].r4GoalDist, xmm0
  movss xmm0, r4MtOne
  subss xmm0, xmm1
  movss r4Rest, xmm0                                    ;Part of the way to the point
  .if bPoint != FALSE
    mov eax, [xsi].sdMouseX
    imul eax, [xsi].dFactor
    mov sdCamX, eax
    mov eax, [xsi].sdMouseY
    imul eax, [xsi].dFactor
    mov sdCamY, eax
    OCall [xsi].City::DiskCity.Pick, addr [xsi].Camera, sdCamX, sdCamY
    .if eax != -1
      for Axis, <X, Z>
        movss xmm0, [xsi].City.Hit.r4&Axis
        subss xmm0, [xsi].GoalFocus.r4&Axis
        mulss xmm0, r4Rest
        addss xmm0, [xsi].GoalFocus.r4&Axis
        movss [xsi].GoalFocus.r4&Axis, xmm0
      endm
      movss xmm0, [xsi].City.Hit.r4Y
      subss xmm0, [xsi].GoalFocus.r4Y
      movss xmm1, r4Rest
      andps xmm1, OWORD ptr Mt16Abs
      minss xmm1, r4MtOne
      mulss xmm0, xmm1
      addss xmm0, [xsi].GoalFocus.r4Y
      xorps xmm1, xmm1
      maxss xmm0, xmm1
      movss [xsi].GoalFocus.r4Y, xmm0
    .endif
  .endif
  mov [xsi].bHome, FALSE
  mov [xsi].bNear, FALSE
  mov [xsi].bMoving, TRUE
MethodEnd
