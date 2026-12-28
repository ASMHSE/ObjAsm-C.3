; ==================================================================================================
; Title:      NeoAccess.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoAccess objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


;UI Automation. The Windows headers of ObjAsm have only the interface IDs.
UIA_E_NOTENABLED              equ   80040200h           ;UIA_E_ELEMENTNOTENABLED
UIA_E_NOTAVAILABLE            equ   80040201h           ;UIA_E_ELEMENTNOTAVAILABLE
UIA_E_INVALIDOP               equ   80131509h           ;UIA_E_INVALIDOPERATION
UIA_ROOT_OBJECT_ID            equ   -25                 ;lParam of WM_GETOBJECT

UIA_InvokePatternId           equ   10000
UIA_SelectionPatternId        equ   10001
UIA_ValuePatternId            equ   10002
UIA_RangeValuePatternId       equ   10003
UIA_ExpandCollapsePatternId   equ   10005
UIA_SelectionItemPatternId    equ   10010
UIA_TogglePatternId           equ   10015
UIA_ScrollItemPatternId       equ   10017

UIA_FocusChanged_EventId      equ   20005
UIA_ElementSelected_EventId   equ   20012

UIA_ControlTypePropertyId     equ   30003
UIA_NamePropertyId            equ   30005
UIA_AccessKeyPropertyId       equ   30007
UIA_HasFocusPropertyId        equ   30008
UIA_IsFocusablePropertyId     equ   30009
UIA_IsEnabledPropertyId       equ   30010
UIA_IsPasswordPropertyId      equ   30019
UIA_IsOffscreenPropertyId     equ   30022
UIA_OrientationPropertyId     equ   30023
UIA_ValuePropertyId           equ   30045
UIA_RangeValuePropertyId      equ   30047
UIA_IsSelectedPropertyId      equ   30079
UIA_ToggleStatePropertyId     equ   30086
UIA_PositionInSetPropertyId   equ   30152
UIA_SizeOfSetPropertyId       equ   30153
UIA_LevelPropertyId           equ   30154

UIA_ButtonControlTypeId       equ   50000
UIA_CalendarControlTypeId     equ   50001
UIA_CheckBoxControlTypeId     equ   50002
UIA_EditControlTypeId         equ   50004
UIA_HyperlinkControlTypeId    equ   50005
UIA_ImageControlTypeId        equ   50006
UIA_ComboBoxControlTypeId     equ   50003
UIA_ListItemControlTypeId     equ   50007
UIA_ListControlTypeId         equ   50008
UIA_ProgressBarControlTypeId  equ   50012
UIA_RadioButtonControlTypeId  equ   50013
UIA_ScrollBarControlTypeId    equ   50014
UIA_SpinnerControlTypeId      equ   50016
UIA_SliderControlTypeId       equ   50015
UIA_StatusBarControlTypeId    equ   50017
UIA_TabControlTypeId          equ   50018
UIA_TabItemControlTypeId      equ   50019
UIA_TreeControlTypeId         equ   50023
UIA_TreeItemControlTypeId     equ   50024
UIA_TextControlTypeId         equ   50020
UIA_ToolTipControlTypeId      equ   50022
UIA_ToolBarControlTypeId      equ   50021
UIA_CustomControlTypeId       equ   50025
UIA_GroupControlTypeId        equ   50026
UIA_DataItemControlTypeId     equ   50029
UIA_SplitButtonControlTypeId  equ   50031
UIA_PaneControlTypeId         equ   50033
UIA_HeaderControlTypeId       equ   50034
UIA_HeaderItemControlTypeId   equ   50035
UIA_SeparatorControlTypeId    equ   50038

;What a control can do (NEO_ACCESS_INFO.dPatterns)
NAP_INVOKE            equ   BIT00
NAP_TOGGLE            equ   BIT01                       ;sdValue = BST_xxx, with NAP_SELECT sdMin
NAP_SELECT            equ   BIT02                       ;sdValue = BST_CHECKED if selected
NAP_RANGE             equ   BIT03                       ;sdValue, sdMin, sdMax, dSmall, dLarge
NAP_PARTS             equ   BIT04                       ;dParts, sdValue = selected part or 0
NAP_VALUE             equ   BIT05                       ;The window text is the value, pName the name
NAP_EXPAND            equ   BIT06                       ;NAF_EXPANDED

;State of a control (NEO_ACCESS_INFO.dFlags)
NAF_ENABLED           equ   BIT00
NAF_FOCUSABLE         equ   BIT01
NAF_FOCUSED           equ   BIT02
NAF_HORIZONTAL        equ   BIT03
NAF_VERTICAL          equ   BIT04
NAF_OFFSCREEN         equ   BIT05                       ;The part is scrolled out
NAF_READONLY          equ   BIT06
NAF_PASSWORD          equ   BIT07
NAF_EXPANDED          equ   BIT08
NAF_NAME              equ   BIT09                       ;pName is the name, not the window text
NAF_NOSELECT          equ   BIT10                       ;The parts can't be selected, e.g. links
NAF_MULTISELECT       equ   BIT11                       ;Several parts can be selected

WM_NEO_ACCESS         equ   0BFF5h                      ;Private message of NeoControl

;Requests to a control (wParam of WM_NEO_ACCESS)
NAX_INFO              equ   0                           ;lParam -> NEO_ACCESS_INFO
NAX_INVOKE            equ   1                           ;lParam = part, 0 = the control
NAX_TOGGLE            equ   2                           ;lParam = part, 0 = the control
NAX_SELECT            equ   3                           ;lParam = part, 0 = the control
NAX_SETVALUE          equ   4                           ;lParam = value
NAX_SHOW              equ   5                           ;lParam = part, scroll it into the view
NAX_FOCUS             equ   6                           ;Done by NeoControl
NAX_PARTAT            equ   7                           ;Done by NeoControl, lParam -> POINT, x = part
NAX_EXPAND            equ   8                           ;lParam = part, 0 = the control
NAX_COLLAPSE          equ   9
NAX_SETTEXT           equ   10                          ;lParam -> Text, WIDE
NAX_ADDSEL            equ   11                          ;lParam = part, keep the other selected parts
NAX_REMOVESEL         equ   12                          ;lParam = part
NAX_NEXTSEL           equ   13                          ;lParam = part, returns the next selected part

;Results of WM_NEO_ACCESS
NAR_NONE              equ   0                           ;The control doesn't exist anymore
NAR_OK                equ   1
NAR_DISABLED          equ   2
NAR_INVALID           equ   3                           ;The control can't do it

NEO_ACCESS_INFO struct
  dPart       DWORD     ?                               ;In: 0 = the control, 1.. = part, e.g. list item
  pName       PSTRINGW  ?                               ;In: -> CHRW[256] for the name or NULL. Only if
                                                        ;    the window text is not the name
  dType       DWORD     ?                               ;UIA_xxxControlTypeId
  dPatterns   DWORD     ?                               ;NAP_xxx
  dFlags      DWORD     ?                               ;NAF_xxx
  sdValue     SDWORD    ?
  sdMin       SDWORD    ?
  sdMax       SDWORD    ?
  dSmall      DWORD     ?
  dLarge      DWORD     ?
  dParts      DWORD     ?                               ;Number of parts
  dLevel      DWORD     ?                               ;Of a tree item, 1 = root, 0 = not used
  dSetPos     DWORD     ?                               ;1.. = position among the items of the same
                                                        ;    parent, 0 = same as dPart
  dSetSize    DWORD     ?                               ;Number of these items if dSetPos != 0
  Bounds      RECT      {}                              ;Client coordinates of a part
NEO_ACCESS_INFO ends
PNEO_ACCESS_INFO typedef ptr NEO_ACCESS_INFO

externdef IID_IRawElementProviderSimple:GUID
externdef IID_IInvokeProvider:GUID
externdef IID_IToggleProvider:GUID
externdef IID_ISelectionItemProvider:GUID
externdef IID_IRangeValueProvider:GUID
externdef IID_IValueProvider:GUID
externdef IID_IExpandCollapseProvider:GUID
externdef IID_ISelectionProvider:GUID
externdef IID_IScrollItemProvider:GUID
externdef IID_IRawElementProviderFragment:GUID
externdef IID_IRawElementProviderFragmentRoot:GUID


; --------------------------------------------------------------------------------------------------
; Object:     NeoAccessItem
; Purpose:    Implement what the interfaces of NeoAccess have in common.
; Note:       The references are counted for the whole component, in one step (lock xadd), because
;             UI Automation releases them from its own threads.

Object NeoAccessItem, NeoAccessItemID, IUnknown
  RedefineMethod    AddRef
  RedefineMethod    Release
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     NeoAccessSimple
; Purpose:    Implement IRawElementProviderSimple: name, type and state of a control.

Object NeoAccessSimple, NeoAccessSimpleID, NeoAccessItem
  InterfaceMethod   GetProviderOptions, POINTER
  InterfaceMethod   GetPatternProvider, DWORD, POINTER
  InterfaceMethod   GetPropertyValue,   DWORD, POINTER
  InterfaceMethod   GetHostProvider,    POINTER

  RedefineVariable  pIID,               offset IID_IRawElementProviderSimple
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     NeoAccessInvoke
; Purpose:    Implement IInvokeProvider: press a button.

Object NeoAccessInvoke, NeoAccessInvokeID, NeoAccessItem
  InterfaceMethod   Invoke_

  RedefineVariable  pIID,               offset IID_IInvokeProvider
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     NeoAccessToggle
; Purpose:    Implement IToggleProvider: check box.

Object NeoAccessToggle, NeoAccessToggleID, NeoAccessItem
  InterfaceMethod   Toggle
  InterfaceMethod   GetToggleState,     POINTER

  RedefineVariable  pIID,               offset IID_IToggleProvider
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     NeoAccessSelect
; Purpose:    Implement ISelectionItemProvider: radio button, list item, tab.

Object NeoAccessSelect, NeoAccessSelectID, NeoAccessItem
  InterfaceMethod   Select
  InterfaceMethod   AddToSelection
  InterfaceMethod   RemoveFromSelection
  InterfaceMethod   GetIsSelected,      POINTER
  InterfaceMethod   GetContainer,       POINTER

  RedefineVariable  pIID,               offset IID_ISelectionItemProvider
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     NeoAccessRange
; Purpose:    Implement IRangeValueProvider: scrollbar.

Object NeoAccessRange, NeoAccessRangeID, NeoAccessItem
  InterfaceMethod   SetValue,           REAL8
  InterfaceMethod   GetValue,           POINTER
  InterfaceMethod   GetIsReadOnly,      POINTER
  InterfaceMethod   GetMaximum,         POINTER
  InterfaceMethod   GetMinimum,         POINTER
  InterfaceMethod   GetLargeChange,     POINTER
  InterfaceMethod   GetSmallChange,     POINTER

  RedefineVariable  pIID,               offset IID_IRangeValueProvider
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     NeoAccessFragment
; Purpose:    Implement IRawElementProviderFragment: the way between a control and its parts.

Object NeoAccessFragment, NeoAccessFragmentID, NeoAccessItem
  InterfaceMethod   Navigate,           DWORD, POINTER
  InterfaceMethod   GetRuntimeId,       POINTER
  InterfaceMethod   GetBounds,          POINTER
  InterfaceMethod   GetEmbeddedRoots,   POINTER
  InterfaceMethod   SetFocus_
  InterfaceMethod   GetRoot,            POINTER

  RedefineVariable  pIID,               offset IID_IRawElementProviderFragment
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     NeoAccessRoot
; Purpose:    Implement IRawElementProviderFragmentRoot: a control with parts.

Object NeoAccessRoot, NeoAccessRootID, NeoAccessItem
  InterfaceMethod   GetPartFromPoint,   REAL8, REAL8, POINTER
  InterfaceMethod   GetFocus_,          POINTER

  RedefineVariable  pIID,               offset IID_IRawElementProviderFragmentRoot
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     NeoAccessSelection
; Purpose:    Implement ISelectionProvider: list, tabs.

Object NeoAccessSelection, NeoAccessSelectionID, NeoAccessItem
  InterfaceMethod   GetSelection,       POINTER
  InterfaceMethod   GetCanMultiple,     POINTER
  InterfaceMethod   GetIsRequired,      POINTER

  RedefineVariable  pIID,               offset IID_ISelectionProvider
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     NeoAccessScroll
; Purpose:    Implement IScrollItemProvider: list item, tab.

Object NeoAccessScroll, NeoAccessScrollID, NeoAccessItem
  InterfaceMethod   ScrollIntoView

  RedefineVariable  pIID,               offset IID_IScrollItemProvider
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     NeoAccessValue
; Purpose:    Implement IValueProvider: input field.

Object NeoAccessValue, NeoAccessValueID, NeoAccessItem
  InterfaceMethod   SetValue,           PSTRINGW
  InterfaceMethod   GetValue,           POINTER
  InterfaceMethod   GetIsReadOnly,      POINTER

  RedefineVariable  pIID,               offset IID_IValueProvider
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     NeoAccessExpand
; Purpose:    Implement IExpandCollapseProvider: combo box, tree item.

Object NeoAccessExpand, NeoAccessExpandID, NeoAccessItem
  InterfaceMethod   Expand
  InterfaceMethod   Collapse
  InterfaceMethod   GetState,           POINTER

  RedefineVariable  pIID,               offset IID_IExpandCollapseProvider
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     NeoAccess
; Purpose:    Describe a NeoUX control to screen readers and other tools (UI Automation).
; Notes:      - NeoControl does everything: a control only redefines GetAccess and DoAccess.
;             - The component knows only the window HANDLE. Each question goes to the control with
;               WM_NEO_ACCESS. So the answers come from the thread of the window, and a control that
;               was destroyed in the meantime is no problem.
;             - Position, visibility and place in the window come from Windows (GetHostProvider).
;             - UIAutomationCore.dll is loaded when the first screen reader asks. Without it nothing
;               is loaded.
;             - Lists and tabs have parts. Each part has its own component.
;             - Interfaces: NeoAccessSimple always, the others only if the control supports them.

Object NeoAccess, NeoAccessID, Component
  RedefineMethod    GetInterface,   REFIID, POINTER
  RedefineMethod    Init,           POINTER, HWND, DWORD

  VirtualMethod     AddItem,        POINTER             ;-> NeoAccessItem descendant
  VirtualMethod     GetInfo,        PNEO_ACCESS_INFO, PSTRINGW
  VirtualMethod     Request,        DWORD, XWORD
  StaticMethod      Create,         HWND, DWORD, REFIID
  StaticMethod      Disconnect,     HWND
  StaticMethod      GetResult,      DWORD
  StaticMethod      GetText,        HWND
  StaticMethod      IsMultiSelect
  StaticMethod      Notify,         HWND, PNEO_ACCESS_INFO
  StaticMethod      NotifyParts,    HWND, DWORD, DWORD
  StaticMethod      Reply,          HWND, WPARAM, LPARAM

  DefineVariable    hWnd,           HWND,       0
  DefineVariable    dPart,          DWORD,      0       ;0 = the control
ObjectEnd


; ==================================================================================================

if IMPLEMENT

UiaReturnProviderProc   typedef proto :HWND, :WPARAM, :LPARAM, :POINTER
PUiaReturnProviderProc  typedef ptr UiaReturnProviderProc
UiaHostProviderProc     typedef proto :HWND, :POINTER
PUiaHostProviderProc    typedef ptr UiaHostProviderProc
UiaListeningProc        typedef proto
PUiaListeningProc       typedef ptr UiaListeningProc
UiaRaiseEventProc       typedef proto :POINTER, :DWORD
PUiaRaiseEventProc      typedef ptr UiaRaiseEventProc
UiaRaiseStructureProc   typedef proto :POINTER, :DWORD, :POINTER, :DWORD
PUiaRaiseStructureProc  typedef ptr UiaRaiseStructureProc
if TARGET_BITNESS eq 32
  ;Two VARIANTs by value, 16 bytes each
  UiaRaiseChangeProc    typedef proto :POINTER, :DWORD, :DWORD, :DWORD, :DWORD, :DWORD, \
                                      :DWORD, :DWORD, :DWORD, :DWORD
else
  UiaRaiseChangeProc    typedef proto :POINTER, :DWORD, :POINTER, :POINTER
endif
PUiaRaiseChangeProc     typedef ptr UiaRaiseChangeProc

.const
DefGUID IID_IRawElementProviderSimple, <d6dd68d1-86fd-4332-8666-9abedea2d24c>
DefGUID IID_IInvokeProvider,        %sIID_IInvokeProvider
DefGUID IID_IToggleProvider,        %sIID_IToggleProvider
DefGUID IID_ISelectionItemProvider, %sIID_ISelectionItemProvider
DefGUID IID_IRangeValueProvider,    %sIID_IRangeValueProvider
DefGUID IID_IValueProvider,         %sIID_IValueProvider
DefGUID IID_IExpandCollapseProvider, %sIID_IExpandCollapseProvider
DefGUID IID_ISelectionProvider,     %sIID_ISelectionProvider
DefGUID IID_IScrollItemProvider,    %sIID_IScrollItemProvider
DefGUID IID_IRawElementProviderFragment,     %sIID_IRawElementProviderFragment
DefGUID IID_IRawElementProviderFragmentRoot, %sIID_IRawElementProviderFragmentRoot

;LoadLibraryA and GetProcAddress expect ANSI strings in any build.
szNeoUiaCore          db "UIAutomationCore.dll", 0
szNeoUiaReturn        db "UiaReturnRawElementProvider", 0
szNeoUiaHost          db "UiaHostProviderFromHwnd", 0
szNeoUiaListening     db "UiaClientsAreListening", 0
szNeoUiaRaiseEvent    db "UiaRaiseAutomationEvent", 0
szNeoUiaRaiseStruct   db "UiaRaiseStructureChangedEvent", 0
szNeoUiaRaiseChange   db "UiaRaiseAutomationPropertyChangedEvent", 0

.data
pNeoUiaReturn         PUiaReturnProviderProc  NULL      ;NULL = nobody has asked yet
pNeoUiaHost           PUiaHostProviderProc    NULL
pNeoUiaListening      PUiaListeningProc       NULL
pNeoUiaRaiseEvent     PUiaRaiseEventProc      NULL
pNeoUiaRaiseStruct    PUiaRaiseStructureProc  NULL
pNeoUiaRaiseChange    PUiaRaiseChangeProc     NULL

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoAccess.AddItem
; Purpose:    Add an interface to the component.
; Arguments:  Arg1: -> NeoAccessItem descendant.
; Return:     Nothing.

Method NeoAccess.AddItem, uses xbx xsi, pItem:POINTER
  SetObject xsi
  mov xbx, pItem
  OCall [xsi].Interfaces::Collection.Insert, xbx
  OCall xbx::NeoAccessItem.Init, xsi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccess.Create
; Purpose:    Create the component for a control or for a part of it. pSelf is not used.
; Arguments:  Arg1: Window HANDLE of the control.
;             Arg2: Part, 0 = the control.
;             Arg3: -> ID of the requested interface.
; Return:     xax -> Interface or NULL. The caller has to release it.

Method NeoAccess.Create, uses xbx, hWnd:HWND, dPart:DWORD, pReqIID:REFIID
  local pInterface:POINTER

  mov pInterface, NULL
  mov xbx, $New(NeoAccess)
  .if xbx != NULL
    OCall xbx::NeoAccess.Init, NULL, hWnd, dPart
    OCall xbx::NeoAccess.GetInterface, pReqIID, addr pInterface
    .if pInterface == NULL                              ;The part has gone
      Destroy xbx
    .endif
  .endif
  mov xax, pInterface
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccess.Disconnect
; Purpose:    Tell UI Automation that a window is destroyed. pSelf is not used.
; Arguments:  Arg1: Window HANDLE of the control.
; Return:     Nothing.

Method NeoAccess.Disconnect,, hWnd:HWND
  .if pNeoUiaReturn != NULL
    invoke pNeoUiaReturn, hWnd, 0, 0, NULL
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccess.GetInfo
; Purpose:    Ask the control for its description.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
;             Arg2: -> CHRW[256] that receives the name of a part, or NULL.
; Return:     eax = NAR_xxx.

Method NeoAccess.GetInfo, uses xbx xsi, pInfo:PNEO_ACCESS_INFO, pName:PSTRINGW
  SetObject xsi
  mov xbx, pInfo
  invoke MemZero, xbx, sizeof(NEO_ACCESS_INFO)
  m2m [xbx].NEO_ACCESS_INFO.dPart, [xsi].dPart, eax
  m2m [xbx].NEO_ACCESS_INFO.pName, pName, xax
  .if xax != NULL
    mov CHRW ptr [xax], 0
  .endif
  OCall xsi.Request, NAX_INFO, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccess.GetInterface
; Purpose:    Return an interface and count the reference.
; Arguments:  Arg1: -> Requested interface ID.
;             Arg2: -> Variable that receives the interface.
; Return:     eax = HRESULT.

Method NeoAccess.GetInterface, uses xbx xsi, pReqIID:REFIID, ppInterface:POINTER
  SetObject xsi
  mov xbx, pReqIID
  invoke MemComp, xbx, offset IID_IUnknown, sizeof(GUID)
  .if eax == 0
    mov xbx, offset IID_IRawElementProviderSimple       ;It counts for the whole component
  .endif
  ACall xsi.GetInterface, xbx, ppInterface
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccess.GetResult
; Purpose:    Translate the answer of a control. pSelf is not used.
; Arguments:  Arg1: NAR_xxx.
; Return:     eax = HRESULT.

Method NeoAccess.GetResult,, dResult:DWORD
  mov ecx, dResult
  xor eax, eax                                          ;S_OK
  .if ecx == NAR_NONE
    mov eax, UIA_E_NOTAVAILABLE
  .elseif ecx == NAR_DISABLED
    mov eax, UIA_E_NOTENABLED
  .elseif ecx != NAR_OK
    mov eax, UIA_E_INVALIDOP
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccess.GetText
; Purpose:    Return the text of a window. pSelf is not used.
; Arguments:  Arg1: Window HANDLE.
; Return:     xax = BSTR or NULL. The caller has to free it.

Method NeoAccess.GetText, uses xbx xdi, hWnd:HWND
  invoke GetWindowTextLengthW, hWnd
  mov ebx, eax
  mov xdi, $invoke(SysAllocStringLen, NULL, ebx)
  .if xax != NULL
    inc ebx
    invoke GetWindowTextW, hWnd, xdi, ebx
    mov xax, xdi
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccess.Init
; Purpose:    Initialize the component with the interfaces that the control supports.
; Arguments:  Arg1: -> Owner, NULL.
;             Arg2: Window HANDLE of the control.
;             Arg3: Part, 0 = the control.
; Return:     Nothing.

Method NeoAccess.Init, uses xsi, pOwner:POINTER, hWnd:HWND, dPart:DWORD
  local Info:NEO_ACCESS_INFO

  SetObject xsi
  ACall xsi.Init, pOwner, NULL
  m2m [xsi].hWnd, hWnd, xax
  m2m [xsi].dPart, dPart, eax
  OCall xsi.AddItem, $New(NeoAccessSimple)
  OCall xsi.GetInfo, addr Info, NULL
  .if eax == NAR_OK
    .ifBitSet Info.dPatterns, NAP_INVOKE
      OCall xsi.AddItem, $New(NeoAccessInvoke)
    .endif
    .ifBitSet Info.dPatterns, NAP_TOGGLE
      OCall xsi.AddItem, $New(NeoAccessToggle)
    .endif
    .ifBitSet Info.dPatterns, NAP_SELECT
      OCall xsi.AddItem, $New(NeoAccessSelect)
    .endif
    .ifBitSet Info.dPatterns, NAP_RANGE
      OCall xsi.AddItem, $New(NeoAccessRange)
    .endif
    .ifBitSet Info.dPatterns, NAP_EXPAND
      OCall xsi.AddItem, $New(NeoAccessExpand)
    .endif
    .ifBitSet Info.dPatterns, NAP_VALUE
      OCall xsi.AddItem, $New(NeoAccessValue)
    .endif
    .ifBitSet Info.dPatterns, NAP_PARTS
      OCall xsi.AddItem, $New(NeoAccessFragment)
      OCall xsi.AddItem, $New(NeoAccessRoot)
      .ifBitClr Info.dFlags, NAF_NOSELECT
        OCall xsi.AddItem, $New(NeoAccessSelection)
      .endif
    .elseif [xsi].dPart != 0
      OCall xsi.AddItem, $New(NeoAccessFragment)
      .ifBitSet Info.dPatterns, NAP_SELECT
        OCall xsi.AddItem, $New(NeoAccessScroll)
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccess.IsMultiSelect
; Purpose:    Ask a control if several parts can be selected. pSelf is the window HANDLE.
; Arguments:  None.
; Return:     eax = TRUE or FALSE.

Method NeoAccess.IsMultiSelect
  local Info:NEO_ACCESS_INFO

  invoke MemZero, addr Info, sizeof(NEO_ACCESS_INFO)
  invoke SendMessage, pSelf, WM_NEO_ACCESS, NAX_INFO, addr Info
  xor eax, eax
  .if Info.dFlags & NAF_MULTISELECT
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccess.Notify
; Purpose:    Tell the screen readers that the value of a control has changed. pSelf is not used.
; Arguments:  Arg1: Window HANDLE of the control.
;             Arg2: -> NEO_ACCESS_INFO with the new value.
; Return:     Nothing.

Method NeoAccess.Notify, uses xbx xdi xsi, hWnd:HWND, pInfo:PNEO_ACCESS_INFO
  local vOld:VARIANT, vNew:VARIANT

  .if pNeoUiaRaiseChange != NULL && pNeoUiaRaiseEvent != NULL && pNeoUiaListening != NULL
    invoke pNeoUiaListening
    .if eax != FALSE
      invoke MemZero, addr vOld, sizeof(VARIANT)        ;VT_EMPTY
      invoke MemZero, addr vNew, sizeof(VARIANT)
      mov xbx, pInfo
      assume xbx:ptr NEO_ACCESS_INFO
      xor edi, edi
      .ifBitSet [xbx].dPatterns, NAP_TOGGLE
        mov edi, UIA_ToggleStatePropertyId
        mov vNew.vt, VT_I4
        m2m vNew.lVal, [xbx].sdValue, eax
      .elseif [xbx].dPatterns & NAP_SELECT
        mov edi, UIA_IsSelectedPropertyId
        mov vNew.vt, VT_BOOL
        .if [xbx].sdValue != 0
          mov vNew.boolVal, -1                          ;VARIANT_TRUE
        .endif
      .elseif [xbx].dPatterns & NAP_RANGE
        mov edi, UIA_RangeValuePropertyId
        mov vNew.vt, VT_R8
        cvtsi2sd xmm0, [xbx].sdValue
        movsd REAL8 ptr vNew.dblVal, xmm0
      .elseif [xbx].dPatterns & NAP_VALUE
        mov edi, UIA_ValuePropertyId
        mov vNew.vt, VT_BSTR
        .ifBitClr [xbx].dFlags, NAF_PASSWORD
          DCall NULL::NeoAccess.GetText, hWnd
          mov vNew.bstrVal, xax
        .endif
      .endif
      .if edi != 0
        DCall NULL::NeoAccess.Create, hWnd, 0, offset IID_IRawElementProviderSimple
        mov xsi, xax
        .if xsi != NULL
          if TARGET_BITNESS eq 32
            lea ecx, vOld
            lea edx, vNew
            invoke pNeoUiaRaiseChange, esi, edi, \
                   DWORD ptr [ecx], DWORD ptr [ecx + 4], DWORD ptr [ecx + 8], DWORD ptr [ecx + 12], \
                   DWORD ptr [edx], DWORD ptr [edx + 4], DWORD ptr [edx + 8], DWORD ptr [edx + 12]
          else
            invoke pNeoUiaRaiseChange, xsi, edi, addr vOld, addr vNew
          endif
          .if edi == UIA_IsSelectedPropertyId && [xbx].sdValue != 0
            invoke pNeoUiaRaiseEvent, xsi, UIA_ElementSelected_EventId
          .endif
          ICall xsi::IUnknown.Release
        .endif
        .if vNew.vt == VT_BSTR
          invoke SysFreeString, vNew.bstrVal            ;Can be NULL
        .endif
      .endif
      assume xbx:NOTHING
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccess.NotifyParts
; Purpose:    Tell the screen readers that another part is selected or that the parts have changed.
;             pSelf is not used.
; Arguments:  Arg1: Window HANDLE of the control.
;             Arg2: Selected part, 0 = the parts have changed.
;             Arg3: TRUE = the control has the keyboard focus.
; Return:     Nothing.

Method NeoAccess.NotifyParts, uses xsi, hWnd:HWND, dPart:DWORD, dFocused:DWORD
  .if pNeoUiaRaiseStruct != NULL && pNeoUiaRaiseEvent != NULL && pNeoUiaListening != NULL
    invoke pNeoUiaListening
    .if eax != FALSE
      DCall NULL::NeoAccess.Create, hWnd, dPart, offset IID_IRawElementProviderSimple
      .if xax != NULL
        mov xsi, xax
        .if dPart == 0
          invoke pNeoUiaRaiseStruct, xsi, 2, NULL, 0    ;StructureChangeType_ChildrenInvalidated
        .else
          invoke pNeoUiaRaiseEvent, xsi, UIA_ElementSelected_EventId
          .if dFocused != FALSE
            invoke pNeoUiaRaiseEvent, xsi, UIA_FocusChanged_EventId
          .endif
        .endif
        ICall xsi::IUnknown.Release
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccess.Reply
; Purpose:    Answer WM_GETOBJECT with lParam = UIA_ROOT_OBJECT_ID. pSelf is not used.
; Arguments:  Arg1: Window HANDLE of the control.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message, 0 if UI Automation is missing.

Method NeoAccess.Reply, uses xbx xdi, hWnd:HWND, wParam:WPARAM, lParam:LPARAM
  .if pNeoUiaReturn == NULL
    invoke LoadLibraryA, offset szNeoUiaCore            ;Stays loaded
    .if xax != 0
      mov xbx, xax
      mov pNeoUiaHost, $invoke(GetProcAddress, xbx, offset szNeoUiaHost)
      mov pNeoUiaListening, $invoke(GetProcAddress, xbx, offset szNeoUiaListening)
      mov pNeoUiaRaiseEvent, $invoke(GetProcAddress, xbx, offset szNeoUiaRaiseEvent)
      mov pNeoUiaRaiseStruct, $invoke(GetProcAddress, xbx, offset szNeoUiaRaiseStruct)
      mov pNeoUiaRaiseChange, $invoke(GetProcAddress, xbx, offset szNeoUiaRaiseChange)
      .if pNeoUiaHost != NULL
        mov pNeoUiaReturn, $invoke(GetProcAddress, xbx, offset szNeoUiaReturn)
      .endif
    .endif
  .endif
  xor eax, eax
  .if pNeoUiaReturn != NULL
    DCall NULL::NeoAccess.Create, hWnd, 0, offset IID_IRawElementProviderSimple
    .if xax != NULL
      mov xbx, xax
      invoke pNeoUiaReturn, hWnd, wParam, lParam, xbx
      mov xdi, xax
      ICall xbx::IUnknown.Release
      mov xax, xdi
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccess.Request
; Purpose:    Ask the control for its state, or let it do something.
; Arguments:  Arg1: NAX_xxx.
;             Arg2: Parameter of the request.
; Return:     eax = NAR_xxx.
; Note:       Can be called from any thread.

Method NeoAccess.Request,, dRequest:DWORD, xParam:XWORD
  SetObject xcx
  invoke SendMessage, [xcx].hWnd, WM_NEO_ACCESS, dRequest, xParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessFragment.GetBounds
; Purpose:    Return the position on the screen.
; Arguments:  Arg1: -> UiaRect, 4 x REAL8: left, top, width, height.
; Return:     eax = HRESULT.

Method NeoAccessFragment.GetBounds, uses xbx xsi, pResult:POINTER
  local Info:NEO_ACCESS_INFO

  SetOwner xsi, NeoAccess
  mov xbx, pResult
  invoke MemZero, xbx, 4*sizeof(REAL8)
  OCall xsi.GetInfo, addr Info, NULL
  .if eax == NAR_OK
    .if Info.dPart == 0
      invoke GetClientRect, [xsi].hWnd, addr Info.Bounds
    .endif
    mov eax, Info.Bounds.right
    .if SDWORD ptr eax > Info.Bounds.left
      invoke MapWindowPoints, [xsi].hWnd, HWND_DESKTOP, addr Info.Bounds, 2
      cvtsi2sd xmm0, Info.Bounds.left
      movsd REAL8 ptr [xbx], xmm0
      cvtsi2sd xmm0, Info.Bounds.top
      movsd REAL8 ptr [xbx + sizeof(REAL8)], xmm0
      mov eax, Info.Bounds.right
      sub eax, Info.Bounds.left
      cvtsi2sd xmm0, eax
      movsd REAL8 ptr [xbx + 2*sizeof(REAL8)], xmm0
      mov eax, Info.Bounds.bottom
      sub eax, Info.Bounds.top
      cvtsi2sd xmm0, eax
      movsd REAL8 ptr [xbx + 3*sizeof(REAL8)], xmm0
    .endif
    mov eax, NAR_OK
  .endif
  DCall NULL::NeoAccess.GetResult, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessFragment.GetEmbeddedRoots
; Purpose:    Return other windows inside of this fragment: none.
; Arguments:  Arg1: -> SAFEARRAY.
; Return:     eax = HRESULT.

Method NeoAccessFragment.GetEmbeddedRoots,, ppResult:POINTER
  mov xcx, ppResult
  m2z POINTER ptr [xcx]
  xor eax, eax                                          ;S_OK
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessFragment.GetRoot
; Purpose:    Return the control.
; Arguments:  Arg1: -> IRawElementProviderFragmentRoot.
; Return:     eax = HRESULT.

Method NeoAccessFragment.GetRoot, uses xbx, ppResult:POINTER
  mov xbx, ppResult
  m2z POINTER ptr [xbx]
  SetOwner xax, NeoAccess
  DCall NULL::NeoAccess.Create, [xax].hWnd, 0, offset IID_IRawElementProviderFragmentRoot
  mov POINTER ptr [xbx], xax
  mov ecx, UIA_E_NOTAVAILABLE
  .if xax != NULL
    xor ecx, ecx                                        ;S_OK
  .endif
  mov eax, ecx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessFragment.GetRuntimeId
; Purpose:    Return the ID of a part. The ID of the control comes from Windows.
; Arguments:  Arg1: -> SAFEARRAY.
; Return:     eax = HRESULT.

Method NeoAccessFragment.GetRuntimeId, uses xbx, ppResult:POINTER
  local dIndex:DWORD, dValue:DWORD

  mov xbx, ppResult
  m2z POINTER ptr [xbx]
  SetOwner xcx, NeoAccess
  .if [xcx].dPart != 0
    m2m dValue, [xcx].dPart, eax
    invoke SafeArrayCreateVector, VT_I4, 0, 2
    .if xax != NULL
      mov POINTER ptr [xbx], xax
      mov dIndex, 1
      invoke SafeArrayPutElement, POINTER ptr [xbx], addr dIndex, addr dValue
      m2z dIndex
      mov dValue, 3                                     ;UiaAppendRuntimeId
      invoke SafeArrayPutElement, POINTER ptr [xbx], addr dIndex, addr dValue
    .endif
  .endif
  xor eax, eax                                          ;S_OK
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessFragment.Navigate
; Purpose:    Return a neighbour.
; Arguments:  Arg1: 0 = parent, 1 = next, 2 = previous, 3 = first child, 4 = last child.
;             Arg2: -> IRawElementProviderFragment, NULL if there is none.
; Return:     eax = HRESULT.

Method NeoAccessFragment.Navigate, uses xbx xsi, dDirection:DWORD, ppResult:POINTER
  local Info:NEO_ACCESS_INFO

  SetOwner xsi, NeoAccess
  mov xbx, ppResult
  m2z POINTER ptr [xbx]
  OCall xsi.GetInfo, addr Info, NULL
  .if eax == NAR_OK
    mov ecx, -1
    mov eax, dDirection
    .if Info.dPart == 0
      .if Info.dParts != 0
        .if eax == 3
          mov ecx, 1
        .elseif eax == 4
          mov ecx, Info.dParts
        .endif
      .endif
    .elseif eax == 0
      xor ecx, ecx
    .elseif eax == 1
      mov edx, Info.dPart
      .if edx < Info.dParts
        lea ecx, [edx + 1]
      .endif
    .elseif eax == 2
      .if Info.dPart > 1
        mov ecx, Info.dPart
        dec ecx
      .endif
    .endif
    .if ecx != -1
      mov Info.dPart, ecx
      DCall NULL::NeoAccess.Create, [xsi].hWnd, Info.dPart, offset IID_IRawElementProviderFragment
      mov POINTER ptr [xbx], xax
    .endif
    mov eax, NAR_OK
  .endif
  DCall NULL::NeoAccess.GetResult, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessFragment.SetFocus_
; Purpose:    Move the keyboard focus to the control.
; Arguments:  None.
; Return:     eax = HRESULT.

Method NeoAccessFragment.SetFocus_
  SetOwner xcx, NeoAccess
  OCall xcx.Request, NAX_FOCUS, 0
  DCall NULL::NeoAccess.GetResult, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessItem.AddRef
; Purpose:    Count a new reference.
; Arguments:  None.
; Return:     eax = Number of references to the component.

Method NeoAccessItem.AddRef
  SetOwner xcx, NeoAccess
  lea xdx, [xcx].IUnkNoDelegate
  mov eax, 1
  lock xadd [xdx].$Obj(IUnknown).dRefCount, eax
  inc eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessItem.Release
; Purpose:    Release a reference. The last one destroys the component with all interfaces.
; Arguments:  None.
; Return:     eax = Number of references to the component.

Method NeoAccessItem.Release
  SetOwner xcx, NeoAccess
  lea xdx, [xcx].IUnkNoDelegate
  mov eax, -1
  lock xadd [xdx].$Obj(IUnknown).dRefCount, eax
  dec eax
  .if eax == 0
    Destroy xcx
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessInvoke.Invoke_
; Purpose:    Press the button. It returns before the parent has done its work.
; Arguments:  None.
; Return:     eax = HRESULT.

Method NeoAccessInvoke.Invoke_
  SetOwner xcx, NeoAccess
  mov eax, [xcx].dPart
  OCall xcx.Request, NAX_INVOKE, xax
  DCall NULL::NeoAccess.GetResult, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessRange.GetIsReadOnly
; Purpose:    Return if the value can't be changed.
; Arguments:  Arg1: -> BOOL.
; Return:     eax = HRESULT.

Method NeoAccessRange.GetIsReadOnly,, pResult:POINTER
  local Info:NEO_ACCESS_INFO

  SetOwner xcx, NeoAccess
  OCall xcx.GetInfo, addr Info, NULL
  .if eax == NAR_OK
    mov edx, Info.dFlags
    not edx
    and edx, NAF_ENABLED                                ;BIT00 = TRUE
    .if Info.dFlags & NAF_READONLY                      ;Progress bar
      mov edx, TRUE
    .endif
    mov xcx, pResult
    mov DWORD ptr [xcx], edx
  .endif
  DCall NULL::NeoAccess.GetResult, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessRange.GetLargeChange
; Purpose:    Return the size of a page.
; Arguments:  Arg1: -> REAL8.
; Return:     eax = HRESULT.

Method NeoAccessRange.GetLargeChange,, pResult:POINTER
  local Info:NEO_ACCESS_INFO

  SetOwner xcx, NeoAccess
  OCall xcx.GetInfo, addr Info, NULL
  .if eax == NAR_OK
    cvtsi2sd xmm0, Info.dLarge
    mov xcx, pResult
    movsd REAL8 ptr [xcx], xmm0
  .endif
  DCall NULL::NeoAccess.GetResult, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessRange.GetMaximum
; Purpose:    Return the highest value.
; Arguments:  Arg1: -> REAL8.
; Return:     eax = HRESULT.

Method NeoAccessRange.GetMaximum,, pResult:POINTER
  local Info:NEO_ACCESS_INFO

  SetOwner xcx, NeoAccess
  OCall xcx.GetInfo, addr Info, NULL
  .if eax == NAR_OK
    cvtsi2sd xmm0, Info.sdMax
    mov xcx, pResult
    movsd REAL8 ptr [xcx], xmm0
  .endif
  DCall NULL::NeoAccess.GetResult, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessRange.GetMinimum
; Purpose:    Return the lowest value.
; Arguments:  Arg1: -> REAL8.
; Return:     eax = HRESULT.

Method NeoAccessRange.GetMinimum,, pResult:POINTER
  local Info:NEO_ACCESS_INFO

  SetOwner xcx, NeoAccess
  OCall xcx.GetInfo, addr Info, NULL
  .if eax == NAR_OK
    cvtsi2sd xmm0, Info.sdMin
    mov xcx, pResult
    movsd REAL8 ptr [xcx], xmm0
  .endif
  DCall NULL::NeoAccess.GetResult, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessRange.GetSmallChange
; Purpose:    Return the size of a step.
; Arguments:  Arg1: -> REAL8.
; Return:     eax = HRESULT.

Method NeoAccessRange.GetSmallChange,, pResult:POINTER
  local Info:NEO_ACCESS_INFO

  SetOwner xcx, NeoAccess
  OCall xcx.GetInfo, addr Info, NULL
  .if eax == NAR_OK
    cvtsi2sd xmm0, Info.dSmall
    mov xcx, pResult
    movsd REAL8 ptr [xcx], xmm0
  .endif
  DCall NULL::NeoAccess.GetResult, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessRange.GetValue
; Purpose:    Return the value.
; Arguments:  Arg1: -> REAL8.
; Return:     eax = HRESULT.

Method NeoAccessRange.GetValue,, pResult:POINTER
  local Info:NEO_ACCESS_INFO

  SetOwner xcx, NeoAccess
  OCall xcx.GetInfo, addr Info, NULL
  .if eax == NAR_OK
    cvtsi2sd xmm0, Info.sdValue
    mov xcx, pResult
    movsd REAL8 ptr [xcx], xmm0
  .endif
  DCall NULL::NeoAccess.GetResult, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessRange.SetValue
; Purpose:    Set the value.
; Arguments:  Arg1: New value.
; Return:     eax = HRESULT.

Method NeoAccessRange.SetValue, uses xsi, r8Value:REAL8
  local Info:NEO_ACCESS_INFO, sdNewValue:SDWORD

  SetOwner xsi, NeoAccess
  cvtsd2si eax, r8Value                                 ;80000000h if it is too big for a SDWORD
  mov sdNewValue, eax
  OCall xsi.GetInfo, addr Info, NULL
  .if eax == NAR_OK
    mov eax, sdNewValue
    .if SDWORD ptr eax < Info.sdMin || SDWORD ptr eax > Info.sdMax
      mov eax, E_INVALIDARG
      ExitMethod
    .endif
    OCall xsi.Request, NAX_SETVALUE, eax
  .endif
  DCall NULL::NeoAccess.GetResult, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessRoot.GetFocus_
; Purpose:    Return the selected part.
; Arguments:  Arg1: -> IRawElementProviderFragment, NULL if nothing is selected.
; Return:     eax = HRESULT.

Method NeoAccessRoot.GetFocus_, uses xbx xsi, ppResult:POINTER
  local Info:NEO_ACCESS_INFO

  SetOwner xsi, NeoAccess
  mov xbx, ppResult
  m2z POINTER ptr [xbx]
  OCall xsi.GetInfo, addr Info, NULL
  .if eax == NAR_OK
    .if Info.sdValue != 0
      DCall NULL::NeoAccess.Create, [xsi].hWnd, Info.sdValue, offset IID_IRawElementProviderFragment
      mov POINTER ptr [xbx], xax
    .endif
    mov eax, NAR_OK
  .endif
  DCall NULL::NeoAccess.GetResult, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessRoot.GetPartFromPoint
; Purpose:    Return the part at a position on the screen.
; Arguments:  Arg1: X position.
;             Arg2: Y position.
;             Arg3: -> IRawElementProviderFragment, NULL = the control itself.
; Return:     eax = HRESULT.

Method NeoAccessRoot.GetPartFromPoint, uses xbx xsi, r8X:REAL8, r8Y:REAL8, ppResult:POINTER
  local Info:NEO_ACCESS_INFO, Pnt:POINT

  cvtsd2si eax, r8X
  mov Pnt.x, eax
  cvtsd2si eax, r8Y
  mov Pnt.y, eax
  SetOwner xsi, NeoAccess
  mov xbx, ppResult
  m2z POINTER ptr [xbx]
  invoke ScreenToClient, [xsi].hWnd, addr Pnt
  OCall xsi.GetInfo, addr Info, NULL
  .if eax == NAR_OK
    OCall xsi.Request, NAX_PARTAT, addr Pnt
    mov eax, Pnt.x
    .if eax != 0 && eax <= Info.dParts
      DCall NULL::NeoAccess.Create, [xsi].hWnd, Pnt.x, offset IID_IRawElementProviderFragment
      mov POINTER ptr [xbx], xax
    .endif
    mov eax, NAR_OK
  .endif
  DCall NULL::NeoAccess.GetResult, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessScroll.ScrollIntoView
; Purpose:    Scroll the part into the visible area.
; Arguments:  None.
; Return:     eax = HRESULT.

Method NeoAccessScroll.ScrollIntoView
  SetOwner xcx, NeoAccess
  OCall xcx.Request, NAX_SHOW, [xcx].dPart
  DCall NULL::NeoAccess.GetResult, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessSelect.AddToSelection
; Purpose:    Select the control. Only one of a group can be selected.
; Arguments:  None.
; Return:     eax = HRESULT.

Method NeoAccessSelect.AddToSelection, uses xsi
  SetOwner xsi, NeoAccess
  DCall [xsi].hWnd::NeoAccess.IsMultiSelect
  mov edx, NAX_SELECT
  .if eax != FALSE
    mov edx, NAX_ADDSEL
  .endif
  mov eax, [xsi].dPart
  OCall xsi.Request, edx, xax
  DCall NULL::NeoAccess.GetResult, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessSelect.GetContainer
; Purpose:    Return the provider of the list or the tabs. A group of radio buttons has no object.
; Arguments:  Arg1: -> IRawElementProviderSimple.
; Return:     eax = HRESULT.

Method NeoAccessSelect.GetContainer, uses xbx, ppResult:POINTER
  mov xbx, ppResult
  m2z POINTER ptr [xbx]
  SetOwner xax, NeoAccess
  .if [xax].dPart != 0
    DCall NULL::NeoAccess.Create, [xax].hWnd, 0, offset IID_IRawElementProviderSimple
    mov POINTER ptr [xbx], xax
  .endif
  xor eax, eax                                          ;S_OK
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessSelect.GetIsSelected
; Purpose:    Return if the control is selected.
; Arguments:  Arg1: -> BOOL.
; Return:     eax = HRESULT.

Method NeoAccessSelect.GetIsSelected,, pResult:POINTER
  local Info:NEO_ACCESS_INFO

  SetOwner xcx, NeoAccess
  OCall xcx.GetInfo, addr Info, NULL
  .if eax == NAR_OK
    xor edx, edx
    .if Info.sdValue != BST_UNCHECKED
      inc edx
    .endif
    mov xcx, pResult
    mov DWORD ptr [xcx], edx
  .endif
  DCall NULL::NeoAccess.GetResult, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessSelect.RemoveFromSelection
; Purpose:    A radio button can't be cleared, only another one can be selected.
; Arguments:  None.
; Return:     eax = HRESULT.

Method NeoAccessSelect.RemoveFromSelection, uses xsi
  SetOwner xsi, NeoAccess
  DCall [xsi].hWnd::NeoAccess.IsMultiSelect
  .if eax != FALSE
    mov eax, [xsi].dPart
    OCall xsi.Request, NAX_REMOVESEL, xax
    DCall NULL::NeoAccess.GetResult, eax
  .else
    mov eax, UIA_E_INVALIDOP
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessSelect.Select
; Purpose:    Select the control.
; Arguments:  None.
; Return:     eax = HRESULT.

Method NeoAccessSelect.Select
  SetOwner xcx, NeoAccess
  OCall xcx.Request, NAX_SELECT, [xcx].dPart
  DCall NULL::NeoAccess.GetResult, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessSelection.GetCanMultiple
; Purpose:    Return if more than one part can be selected: no.
; Arguments:  Arg1: -> BOOL.
; Return:     eax = HRESULT.

Method NeoAccessSelection.GetCanMultiple,, pResult:POINTER
  SetOwner xcx, NeoAccess
  DCall [xcx].hWnd::NeoAccess.IsMultiSelect
  mov xcx, pResult
  mov DWORD ptr [xcx], eax
  xor eax, eax                                          ;S_OK
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessSelection.GetIsRequired
; Purpose:    Return if always one part is selected: only tabs.
; Arguments:  Arg1: -> BOOL.
; Return:     eax = HRESULT.

Method NeoAccessSelection.GetIsRequired,, pResult:POINTER
  local Info:NEO_ACCESS_INFO

  SetOwner xcx, NeoAccess
  OCall xcx.GetInfo, addr Info, NULL
  .if eax == NAR_OK
    xor edx, edx
    .if Info.dType == UIA_TabControlTypeId
      inc edx
    .endif
    mov xcx, pResult
    mov DWORD ptr [xcx], edx
  .endif
  DCall NULL::NeoAccess.GetResult, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessSelection.GetSelection
; Purpose:    Return the selected part.
; Arguments:  Arg1: -> SAFEARRAY of IRawElementProviderSimple.
; Return:     eax = HRESULT.

Method NeoAccessSelection.GetSelection, uses xbx xdi xsi, ppResult:POINTER
  local Info:NEO_ACCESS_INFO, dIndex:DWORD, dCount:DWORD, dMulti:DWORD

  SetOwner xsi, NeoAccess
  mov xbx, ppResult
  m2z POINTER ptr [xbx]
  OCall xsi.GetInfo, addr Info, NULL
  .if eax == NAR_OK
    mov eax, Info.dFlags
    and eax, NAF_MULTISELECT
    mov dMulti, eax
    m2z dCount
    .if eax == 0
      .if Info.sdValue != 0
        inc dCount
      .endif
    .else
      xor edi, edi
      .while TRUE
        OCall xsi.Request, NAX_NEXTSEL, xdi
        .break .if eax == 0
        mov edi, eax
        inc dCount
      .endw
      m2z Info.sdValue
    .endif
    mov POINTER ptr [xbx], $invoke(SafeArrayCreateVector, VT_UNKNOWN, 0, dCount)
    .if xax != NULL
      m2z dIndex
      mov eax, dCount
      .while dIndex < eax
        .if dMulti != 0
          mov eax, Info.sdValue
          OCall xsi.Request, NAX_NEXTSEL, xax
          mov Info.sdValue, eax
          .break .if eax == 0
        .endif
        DCall NULL::NeoAccess.Create, [xsi].hWnd, Info.sdValue, offset IID_IRawElementProviderSimple
        .if xax != NULL
          mov xdi, xax
          invoke SafeArrayPutElement, POINTER ptr [xbx], addr dIndex, xdi ;Counts its own reference
          ICall xdi::IUnknown.Release
        .endif
        inc dIndex
        mov eax, dCount
      .endw
    .endif
    mov eax, NAR_OK
  .endif
  DCall NULL::NeoAccess.GetResult, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessSimple.GetHostProvider
; Purpose:    Return the provider of Windows for this window. It knows position and place.
; Arguments:  Arg1: -> IRawElementProviderSimple.
; Return:     eax = HRESULT.

Method NeoAccessSimple.GetHostProvider,, ppResult:POINTER
  mov xcx, ppResult
  m2z POINTER ptr [xcx]
  SetOwner xcx, NeoAccess
  xor eax, eax                                          ;S_OK
  .if [xcx].dPart == 0                                  ;A part has no window
    invoke pNeoUiaHost, [xcx].hWnd, ppResult
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessSimple.GetPatternProvider
; Purpose:    Return the interface for a control pattern.
; Arguments:  Arg1: Pattern ID.
;             Arg2: -> Interface, NULL if the control doesn't support it.
; Return:     eax = HRESULT.

Method NeoAccessSimple.GetPatternProvider,, dPatternID:DWORD, ppResult:POINTER
  mov xcx, ppResult
  m2z POINTER ptr [xcx]
  xor edx, edx
  mov eax, dPatternID
  .if eax == UIA_InvokePatternId
    mov xdx, offset IID_IInvokeProvider
  .elseif eax == UIA_TogglePatternId
    mov xdx, offset IID_IToggleProvider
  .elseif eax == UIA_SelectionItemPatternId
    mov xdx, offset IID_ISelectionItemProvider
  .elseif eax == UIA_RangeValuePatternId
    mov xdx, offset IID_IRangeValueProvider
  .elseif eax == UIA_SelectionPatternId
    mov xdx, offset IID_ISelectionProvider
  .elseif eax == UIA_ExpandCollapsePatternId
    mov xdx, offset IID_IExpandCollapseProvider
  .elseif eax == UIA_ValuePatternId
    mov xdx, offset IID_IValueProvider
  .elseif eax == UIA_ScrollItemPatternId
    mov xdx, offset IID_IScrollItemProvider
  .endif
  .if xdx != NULL
    SetOwner xax, NeoAccess
    OCall xax::NeoAccess.GetInterface, xdx, ppResult    ;ppResult = NULL if it is not supported
  .endif
  xor eax, eax                                          ;S_OK
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessSimple.GetPropertyValue
; Purpose:    Return a property of the control.
; Arguments:  Arg1: Property ID.
;             Arg2: -> VARIANT. VT_EMPTY = the provider of Windows knows it.
; Return:     eax = HRESULT.

Method NeoAccessSimple.GetPropertyValue, uses xbx xdi xsi, dPropertyID:DWORD, pResult:POINTER
  local Info:NEO_ACCESS_INFO, wText[256]:CHRW, wName[256]:CHRW, dKey:DWORD

  SetOwner xsi, NeoAccess
  mov xbx, pResult
  invoke MemZero, xbx, sizeof(VARIANT)                  ;VT_EMPTY
  OCall xsi.GetInfo, addr Info, addr wName
  .if eax != NAR_OK
    mov eax, UIA_E_NOTAVAILABLE
    ExitMethod
  .endif

  mov eax, dPropertyID
  .if eax == UIA_ControlTypePropertyId
    mov [xbx].VARIANT.vt, VT_I4
    m2m [xbx].VARIANT.lVal, Info.dType, eax
  .elseif eax == UIA_OrientationPropertyId
    .ifBitSet Info.dFlags, NAF_HORIZONTAL or NAF_VERTICAL
      mov [xbx].VARIANT.vt, VT_I4
      mov ecx, 1                                        ;OrientationType_Horizontal
      .ifBitSet Info.dFlags, NAF_VERTICAL
        inc ecx
      .endif
      mov [xbx].VARIANT.lVal, ecx
    .endif
  .elseif eax == UIA_IsEnabledPropertyId || eax == UIA_IsFocusablePropertyId || \
          eax == UIA_HasFocusPropertyId || eax == UIA_IsPasswordPropertyId || \
          (eax == UIA_IsOffscreenPropertyId && Info.dPart != 0)
    mov ecx, NAF_ENABLED
    .if eax == UIA_IsFocusablePropertyId
      mov ecx, NAF_FOCUSABLE
    .elseif eax == UIA_HasFocusPropertyId
      mov ecx, NAF_FOCUSED
    .elseif eax == UIA_IsPasswordPropertyId
      mov ecx, NAF_PASSWORD
    .elseif eax == UIA_IsOffscreenPropertyId
      mov ecx, NAF_OFFSCREEN
    .endif
    mov [xbx].VARIANT.vt, VT_BOOL
    .if Info.dFlags & ecx
      mov [xbx].VARIANT.boolVal, -1                     ;VARIANT_TRUE
    .endif
  .elseif Info.dPart != 0
    .if eax == UIA_NamePropertyId
      mov [xbx].VARIANT.bstrVal, $invoke(SysAllocString, addr wName)
      mov [xbx].VARIANT.vt, VT_BSTR
    .elseif eax == UIA_PositionInSetPropertyId
      mov [xbx].VARIANT.vt, VT_I4
      mov eax, Info.dSetPos
      .if eax == 0
        mov eax, Info.dPart
      .endif
      mov [xbx].VARIANT.lVal, eax
    .elseif eax == UIA_LevelPropertyId && Info.dLevel != 0
      mov [xbx].VARIANT.vt, VT_I4
      m2m [xbx].VARIANT.lVal, Info.dLevel, eax
    .elseif eax == UIA_SizeOfSetPropertyId
      mov [xbx].VARIANT.vt, VT_I4
      mov eax, Info.dSetSize
      .if Info.dSetPos == 0
        mov eax, Info.dParts
      .endif
      mov [xbx].VARIANT.lVal, eax
    .endif
  .elseif eax == UIA_NamePropertyId || eax == UIA_AccessKeyPropertyId
    ;Separate the text and the access key: && = &, &x = access key x
    .if (Info.dPatterns & NAP_VALUE) || (Info.dFlags & NAF_NAME)
      invoke StrCopyW, addr wText, addr wName
      movzx eax, CHRW ptr wText
    .else
      invoke GetWindowTextW, [xsi].hWnd, addr wText, lengthof wText
    .endif
    .if eax != 0
      lea xdx, wText
      lea xdi, wName
      m2z dKey
      .while TRUE
        movzx eax, CHRW ptr [xdx]
        add xdx, sizeof(CHRW)
        .if eax == '&'
          movzx eax, CHRW ptr [xdx]
          .if eax != 0
            add xdx, sizeof(CHRW)
            .if eax != '&'
              mov dKey, eax
            .endif
          .endif
        .endif
        mov CHRW ptr [xdi], ax
        add xdi, sizeof(CHRW)
        .break .if eax == 0
      .endw
      .if dPropertyID == UIA_AccessKeyPropertyId
        .if dKey != 0
          lea xdi, wName
          mov DWORD ptr [xdi], 'A' or ('l' shl 16)
          mov DWORD ptr [xdi + 4], 't' or ('+' shl 16)
          mov eax, dKey
          mov DWORD ptr [xdi + 8], eax
          invoke CharUpperBuffW, addr [xdi + 8], 1
          mov [xbx].VARIANT.bstrVal, $invoke(SysAllocString, xdi)
          mov [xbx].VARIANT.vt, VT_BSTR
        .endif
      .else
        mov [xbx].VARIANT.bstrVal, $invoke(SysAllocString, addr wName)
        mov [xbx].VARIANT.vt, VT_BSTR
      .endif
    .endif
  .endif
  xor eax, eax                                          ;S_OK
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessSimple.GetProviderOptions
; Purpose:    Return the kind of provider.
; Arguments:  Arg1: -> ProviderOptions.
; Return:     eax = HRESULT.

Method NeoAccessSimple.GetProviderOptions,, pResult:POINTER
  mov xcx, pResult
  mov DWORD ptr [xcx], 2                                ;ProviderOptions_ServerSideProvider
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessToggle.GetToggleState
; Purpose:    Return the state. ToggleState has the same values as BST_xxx.
; Arguments:  Arg1: -> ToggleState.
; Return:     eax = HRESULT.

Method NeoAccessToggle.GetToggleState,, pResult:POINTER
  local Info:NEO_ACCESS_INFO

  SetOwner xcx, NeoAccess
  OCall xcx.GetInfo, addr Info, NULL
  .if eax == NAR_OK
    mov xcx, pResult
    mov edx, Info.sdValue
    .if Info.dPatterns & NAP_SELECT                     ;sdValue is the selection
      mov edx, Info.sdMin
    .endif
    mov DWORD ptr [xcx], edx
  .endif
  DCall NULL::NeoAccess.GetResult, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessToggle.Toggle
; Purpose:    Go to the next state.
; Arguments:  None.
; Return:     eax = HRESULT.

Method NeoAccessToggle.Toggle
  SetOwner xcx, NeoAccess
  mov eax, [xcx].dPart
  OCall xcx.Request, NAX_TOGGLE, xax
  DCall NULL::NeoAccess.GetResult, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessValue.GetIsReadOnly
; Purpose:    Return if the text can't be changed.
; Arguments:  Arg1: -> BOOL.
; Return:     eax = HRESULT.

Method NeoAccessValue.GetIsReadOnly,, pResult:POINTER
  local Info:NEO_ACCESS_INFO

  SetOwner xcx, NeoAccess
  OCall xcx.GetInfo, addr Info, NULL
  .if eax == NAR_OK
    xor edx, edx
    .if (Info.dFlags & NAF_READONLY) || !(Info.dFlags & NAF_ENABLED)
      inc edx
    .endif
    mov xcx, pResult
    mov DWORD ptr [xcx], edx
  .endif
  DCall NULL::NeoAccess.GetResult, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessValue.GetValue
; Purpose:    Return the text. A password is not returned.
; Arguments:  Arg1: -> BSTR.
; Return:     eax = HRESULT.

Method NeoAccessValue.GetValue, uses xbx xsi, pResult:POINTER
  local Info:NEO_ACCESS_INFO

  SetOwner xsi, NeoAccess
  mov xbx, pResult
  m2z POINTER ptr [xbx]
  OCall xsi.GetInfo, addr Info, NULL
  .if eax == NAR_OK
    .ifBitClr Info.dFlags, NAF_PASSWORD
      DCall NULL::NeoAccess.GetText, [xsi].hWnd
      mov POINTER ptr [xbx], xax
    .endif
    mov eax, NAR_OK
  .endif
  DCall NULL::NeoAccess.GetResult, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessValue.SetValue
; Purpose:    Set the text.
; Arguments:  Arg1: -> WIDE string.
; Return:     eax = HRESULT.

Method NeoAccessValue.SetValue, uses xsi, pValue:PSTRINGW
  local Info:NEO_ACCESS_INFO

  SetOwner xsi, NeoAccess
  OCall xsi.GetInfo, addr Info, NULL
  .if eax == NAR_OK
    .ifBitClr Info.dFlags, NAF_ENABLED
      mov eax, NAR_DISABLED
    .elseif Info.dFlags & NAF_READONLY
      mov eax, NAR_INVALID
    .else
      OCall xsi.Request, NAX_SETTEXT, pValue            ;The control checks it
    .endif
  .endif
  DCall NULL::NeoAccess.GetResult, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessExpand.Collapse
; Purpose:    Collapse the element.
; Arguments:  None.
; Return:     eax = HRESULT.

Method NeoAccessExpand.Collapse
  SetOwner xcx, NeoAccess
  OCall xcx.Request, NAX_COLLAPSE, [xcx].dPart
  DCall NULL::NeoAccess.GetResult, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessExpand.Expand
; Purpose:    Expand the element.
; Arguments:  None.
; Return:     eax = HRESULT.

Method NeoAccessExpand.Expand
  SetOwner xcx, NeoAccess
  OCall xcx.Request, NAX_EXPAND, [xcx].dPart
  DCall NULL::NeoAccess.GetResult, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoAccessExpand.GetState
; Purpose:    Return if the element is expanded.
; Arguments:  Arg1: -> ExpandCollapseState, 0 = collapsed, 1 = expanded.
; Return:     eax = HRESULT.

Method NeoAccessExpand.GetState,, pResult:POINTER
  local Info:NEO_ACCESS_INFO

  SetOwner xcx, NeoAccess
  OCall xcx.GetInfo, addr Info, NULL
  .if eax == NAR_OK
    xor edx, edx
    .ifBitSet Info.dFlags, NAF_EXPANDED
      inc edx
    .endif
    mov xcx, pResult
    mov DWORD ptr [xcx], edx
  .endif
  DCall NULL::NeoAccess.GetResult, eax
MethodEnd

endif
