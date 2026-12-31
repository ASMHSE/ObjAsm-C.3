; ==================================================================================================
; Title:      RibbonApp_Ribbon.inc
; Author:     G. Friedrich
; Version:    See RibbonApp.asm
; Purpose:    ObjAsm Ribbon Application: connection between the ribbon framework and the application.
; Notes:      - The Ribbon library objects forward only simple commands. The objects defined here
;               pass all execute and update requests of the framework to the Application object:
;                 AppRibbon -> IAppRibbon -> AppCommandHandler -> IAppCommandHandler
;                   -> Application.RibbonExecute, Application.RibbonUpdate
;             - RibbonItem is an entry of a gallery, a combo box or the list of recent documents.
; ==================================================================================================


externdef IID_IUISimplePropertySet:GUID

;Index of the property keys, PROPERTYKEY.fmtid.Data1. All UI_PKEY_xxx differ in this member.
UIKEY_ENABLED                 equ   1
UIKEY_LABELDESCRIPTION        equ   2
UIKEY_LABEL                   equ   4
UIKEY_TOOLTIPTITLE            equ   6
UIKEY_COMMANDID               equ   100
UIKEY_ITEMSSOURCE             equ   101
UIKEY_CATEGORIES              equ   102
UIKEY_CATEGORYID              equ   103
UIKEY_SELECTEDITEM            equ   104
UIKEY_COMMANDTYPE             equ   105
UIKEY_ITEMIMAGE               equ   106
UIKEY_BOOLEANVALUE            equ   200
UIKEY_DECIMALVALUE            equ   201
UIKEY_STRINGVALUE             equ   202
UIKEY_MAXVALUE                equ   203
UIKEY_MINVALUE                equ   204
UIKEY_INCREMENT               equ   205
UIKEY_DECIMALPLACES           equ   206
UIKEY_FORMATSTRING            equ   207
UIKEY_REPRESENTATIVESTRING    equ   208
UIKEY_FONTPROPERTIES          equ   300
UIKEY_RECENTITEMS             equ   350
UIKEY_PINNED                  equ   351
UIKEY_COLOR                   equ   400
UIKEY_COLORTYPE               equ   401
UIKEY_STANDARDCOLORS          equ   410

UI_ALL_COMMANDS               equ   0
UI_MODE_COMMON                equ   1 shl 0             ;ApplicationModes, see Ribbon.xml
UI_MODE_TEXT                  equ   1 shl 1
UI_MODE_DRAWING               equ   1 shl 2


Object AppRibbon,, UIApplication
  RedefineMethod    Init,                 POINTER, HWND, PSTRINGW
  StaticMethod      Invalidate,           DWORD, DWORD, POINTER ;Command ID, UI_INVALIDATIONS, -> Key
  StaticMethod      LoadSettings
  StaticMethod      SaveSettings
  StaticMethod      SetButtonColor,       DWORD                 ;HSB color of the application button
  StaticMethod      SetDarkMode,          DWORD                 ;TRUE = dark
  StaticMethod      SetModes,             DWORD                 ;UI_MODE_xxx
  StaticMethod      SetProperty,          POINTER, POINTER      ;-> Key, -> PROPVARIANT
  StaticMethod      TransferSettings,     DWORD                 ;TRUE = save, FALSE = load
  StaticMethod      ShowContextMenu,      DWORD, DWORD, DWORD   ;Command ID, Screen position X, Y
ObjectEnd

Object IAppRibbon,, IUIApplication
  RedefineMethod    OnViewChanged,        DWORD, DWORD, POINTER, DWORD, DWORD
  RedefineMethod    OnCreateUICommand,    DWORD, DWORD, POINTER
ObjectEnd

Object AppCommandHandler,, Component
  RedefineMethod    Init,                 POINTER               ;-> Application
ObjectEnd

Object IAppCommandHandler,, IUICommandHandler
  RedefineMethod    Execute,              DWORD, DWORD, REFPROPERTYKEY, LPVARIANT, POINTER
  RedefineMethod    UpdateProperty,       DWORD, REFPROPERTYKEY, LPVARIANT, LPVARIANT
ObjectEnd

Object RibbonItem,, Component
  RedefineMethod    Done
  RedefineMethod    Init,                 PSTRINGW, PSTRINGW, POINTER, DWORD, DWORD, DWORD

  DefineVariable    pLabel,               PSTRINGW, NULL
  DefineVariable    pDescription,         PSTRINGW, NULL
  DefineVariable    pImage,               POINTER,  NULL        ;-> IUIImage
  DefineVariable    dCommandID,           DWORD,    0           ;Only for galleries of commands
  DefineVariable    dCategory,            DWORD,    UI_COLLECTION_INVALIDINDEX
  DefineVariable    fPinned,              DWORD,    FALSE       ;Only for recent documents
ObjectEnd

Object IUISimplePropertySet,, IUnknown
  InterfaceMethod   GetValue,             REFPROPERTYKEY, LPVARIANT

  RedefineVariable  pIID,  offset IID_IUISimplePropertySet
ObjectEnd


.code
; ==================================================================================================
;    Property values
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  SetPropUI4
; Purpose:    Set a property value to an unsigned integer.
; Arguments:  Arg1: -> PROPVARIANT.
;             Arg2: Value.
; Return:     eax = S_OK.

SetPropUI4 proc pValue:POINTER, dValue:DWORD
  mov xax, pValue
  mov edx, dValue
  mov [xax].VARIANT.vt, VT_UI4
  mov DWORD ptr [xax].VARIANT.lVal, edx
  xor eax, eax
  ret
SetPropUI4 endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SetPropDecimal
; Purpose:    Set a property value to a decimal without decimal places.
; Arguments:  Arg1: -> PROPVARIANT.
;             Arg2: Value.
; Return:     eax = S_OK.

SetPropDecimal proc pValue:POINTER, dValue:DWORD
  mov xax, pValue
  mov edx, dValue
  mov DWORD ptr [xax + 0], VT_DECIMAL                   ;vt, scale, sign
  m2z DWORD ptr [xax + 4]                               ;Bits 64 to 95
  mov DWORD ptr [xax + 8], edx
  m2z DWORD ptr [xax + 12]
  xor eax, eax
  ret
SetPropDecimal endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SetPropBool
; Purpose:    Set a property value to a boolean.
; Arguments:  Arg1: -> PROPVARIANT.
;             Arg2: Zero = FALSE, otherwise TRUE.
; Return:     eax = S_OK.

SetPropBool proc pValue:POINTER, dValue:DWORD
  mov xax, pValue
  xor edx, edx
  cmp edx, dValue
  sbb edx, edx                                          ;0 or -1 = VARIANT_TRUE
  mov [xax].VARIANT.vt, VT_BOOL
  mov WORD ptr [xax].VARIANT.lVal, dx
  xor eax, eax
  ret
SetPropBool endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SetPropString
; Purpose:    Set a property value to a copy of a string.
; Arguments:  Arg1: -> PROPVARIANT.
;             Arg2: -> WIDE string.
; Return:     eax = HRESULT.

SetPropString proc uses xbx xdi pValue:POINTER, pString:PSTRINGW
  invoke lstrlenW, pString
  lea ebx, [2*eax + 2]                                  ;Size including the ZTC
  invoke CoTaskMemAlloc, xbx
  .if xax == NULL
    mov eax, E_OUTOFMEMORY
  .else
    mov xdi, xax
    invoke MemClone, xdi, pString, ebx
    mov xax, pValue
    mov [xax].VARIANT.vt, VT_LPWSTR
    mov POINTER ptr [xax].VARIANT.lVal, xdi
    xor eax, eax
  .endif
  ret
SetPropString endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SetPropUnknown
; Purpose:    Set a property value to an interface.
; Arguments:  Arg1: -> PROPVARIANT.
;             Arg2: -> Interface. The property gets its own reference.
; Return:     eax = S_OK.

SetPropUnknown proc uses xbx pValue:POINTER, pInterface:POINTER
  mov xbx, pValue
  ICall pInterface::IUnknown.AddRef
  mov [xbx].VARIANT.vt, VT_UNKNOWN
  m2m POINTER ptr [xbx].VARIANT.lVal, pInterface, xax
  xor eax, eax
  ret
SetPropUnknown endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CreateRibbonItem
; Purpose:    Create an entry for a gallery, a combo box or the list of recent documents.
; Arguments:  Arg1: -> Label or NULL.
;             Arg2: -> Description or NULL.
;             Arg3: -> IUIImage or NULL.
;             Arg4: Command ID or 0.
;             Arg5: Category index or UI_COLLECTION_INVALIDINDEX.
;             Arg6: TRUE = pinned recent document.
; Return:     xax -> IUISimplePropertySet. The caller must release it.

CreateRibbonItem proc pLabel:PSTRINGW, pDescription:PSTRINGW, pImage:POINTER, dCommandID:DWORD, \
                      dCategory:DWORD, fPinned:DWORD
  mov xax, $New(RibbonItem)
  OCall xax::RibbonItem.Init, pLabel, pDescription, pImage, dCommandID, dCategory, \
                              fPinned
  ret
CreateRibbonItem endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LoadRibbonImage
; Purpose:    Create a ribbon image from a set of 4 bitmaps for 96, 120, 144 and 192 DPI.
; Arguments:  Arg1: Resource ID of the 96 DPI bitmap. The other ones follow.
; Return:     xax -> IUIImage or NULL. The caller must release it.

LoadRibbonImage proc uses xbx dBitmapID:DWORD
  local pFactory:POINTER, pImage:POINTER, hScreenDC:HDC

  m2z pImage
  mov hScreenDC, $invoke(GetDC, 0)
  invoke GetDeviceCaps, hScreenDC, LOGPIXELSX
  mov ebx, dBitmapID
  .if eax > 144
    add ebx, 3
  .elseif eax > 120
    add ebx, 2
  .elseif eax > 96
    inc ebx
  .endif
  invoke ReleaseDC, 0, hScreenDC

  invoke CoCreateInstance, offset CLSID_UIRibbonImageFromBitmapFactory, NULL, \
                           CLSCTX_INPROC_SERVER, offset IID_IUIImageFromBitmap, addr pFactory
  .if SUCCEEDED(eax)
    invoke LoadImage, hInstance, xbx, IMAGE_BITMAP, 0, 0, LR_CREATEDIBSECTION
    .if xax != 0
      mov xbx, xax
      ICall pFactory::IUIImageFromBitmap.CreateImage, xbx, UI_OWNERSHIP_TRANSFER, addr pImage
      .if FAILED(eax)
        m2z pImage
        invoke DeleteObject, xbx
      .endif
    .endif
    ICall pFactory::IUIImageFromBitmap.Release
  .endif
  mov xax, pImage
  ret
LoadRibbonImage endp


; ==================================================================================================
;    AppRibbon implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     AppRibbon.Init
; Purpose:    Initialize the object. Same as UIApplication.Init, but with the IAppRibbon interface.
; Arguments:  Arg1: -> Application.
;             Arg2: Application window HANDLE.
;             Arg3: Ribbon resource WIDE name.
; Return:     eax: HRESULT.
; Note:       Always call Release to finalize the object, also when this method fails.

Method AppRibbon.Init, uses xbx xsi, pOwner:POINTER, hWnd:HWND, pRibbonResName:PSTRINGW
  local dResult:DWORD

  SetObject xsi
  TCall xsi::Component.Init, pOwner, NULL               ;Skip UIApplication.Init
  mov xbx, $New(IAppRibbon)
  OCall [xsi].Interfaces::Collection.Insert, xbx
  OCall xbx::IAppRibbon.Init, xsi
  mov [xsi].pIUIApplication, xbx
  ICall xbx::IUIApplication.AddRef                      ;Own reference, dropped in Release

  invoke CoCreateInstance, offset CLSID_UIRibbonFramework, NULL, CLSCTX_INPROC_SERVER, \
                           offset IID_IUIFramework, addr [xsi].pUIRibbonFramework
  .if SUCCEEDED(eax)
    ICall [xsi].pUIRibbonFramework::IUIFramework.Initialize, hWnd, xbx
    .if SUCCEEDED(eax)
      ICall [xsi].pUIRibbonFramework::IUIFramework.LoadUI, hInstance, pRibbonResName
      .if FAILED(eax)
        mov dResult, eax
        ICall [xsi].pUIRibbonFramework::IUIFramework.Destroy
        mov eax, dResult
      .endif
    .endif
    .if FAILED(eax)
      mov dResult, eax
      ICall [xsi].pUIRibbonFramework::IUIFramework.Release
      m2z [xsi].pUIRibbonFramework
      mov eax, dResult
    .endif
  .else
    m2z [xsi].pUIRibbonFramework
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AppRibbon.Invalidate
; Purpose:    Let the framework ask for properties of a command again.
; Arguments:  Arg1: Command ID or UI_ALL_COMMANDS.
;             Arg2: UI_INVALIDATIONS_xxx.
;             Arg3: -> Property key, only for UI_INVALIDATIONS_PROPERTY.
; Return:     Nothing.

Method AppRibbon.Invalidate, uses xsi, dCommandID:DWORD, dFlags:DWORD, pKey:POINTER
  SetObject xsi
  .if [xsi].pUIRibbonFramework != NULL
    ICall [xsi].pUIRibbonFramework::IUIFramework.InvalidateUICommand, dCommandID, dFlags, pKey
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AppRibbon.LoadSettings
; Purpose:    Restore the quick access toolbar and the minimized state of the ribbon.
; Arguments:  None.
; Return:     eax = HRESULT.

Method AppRibbon.LoadSettings, uses xsi
  SetObject xsi
  OCall xsi.TransferSettings, FALSE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AppRibbon.SaveSettings
; Purpose:    Save the quick access toolbar and the minimized state of the ribbon.
; Arguments:  None.
; Return:     eax = HRESULT.
; Note:       The ribbon must still exist.

Method AppRibbon.SaveSettings, uses xsi
  SetObject xsi
  OCall xsi.TransferSettings, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AppRibbon.TransferSettings
; Purpose:    Load or save the settings of the ribbon. The stream is a registry value.
; Arguments:  Arg1: TRUE = save, FALSE = load.
; Return:     eax = HRESULT.

Method AppRibbon.TransferSettings, uses xsi, fStore:DWORD
  local pRibbon:POINTER, pStream:POINTER, dMode:DWORD, dResult:DWORD

  SetObject xsi
  mov dResult, E_FAIL
  .if [xsi].pUIRibbonFramework != NULL
    ICall [xsi].pUIRibbonFramework::IUIFramework.GetView, 0, offset IID_IUIRibbon, addr pRibbon
    .if SUCCEEDED(eax)
      mov dMode, STGM_READ
      .if fStore != FALSE
        mov dMode, STGM_WRITE                           ;Starts empty, written by Release
      .endif
      invoke SHOpenRegStream2, HKEY_CURRENT_USER, offset szRegKey, offset szRegRibbon, dMode
      mov pStream, xax
      .if xax != NULL                                   ;NULL = there are no settings yet
        .if fStore != FALSE
          ICall pRibbon::IUIRibbon.SaveSettingsToStream, pStream
        .else
          ICall pRibbon::IUIRibbon.LoadSettingsFromStream, pStream
        .endif
        mov dResult, eax
        ICall pStream::IUnknown.Release
      .endif
      ICall pRibbon::IUIRibbon.Release
    .endif
  .endif
  mov eax, dResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AppRibbon.SetProperty
; Purpose:    Set a property of the whole ribbon.
; Arguments:  Arg1: -> Property key.
;             Arg2: -> PROPVARIANT.
; Return:     eax = HRESULT.

Method AppRibbon.SetProperty, uses xsi, pKey:POINTER, pValue:POINTER
  local pStore:POINTER, dResult:DWORD

  SetObject xsi
  mov eax, E_FAIL
  .if [xsi].pUIRibbonFramework != NULL
    ICall [xsi].pUIRibbonFramework::IUIFramework.QueryInterface, offset IID_IPropertyStore, \
                                                                 addr pStore
    .if SUCCEEDED(eax)
      ICall pStore::IPropertyStore.SetValue, pKey, pValue
      mov dResult, eax
      .if SUCCEEDED(eax)
        ICall pStore::IPropertyStore.Commit
      .endif
      ICall pStore::IPropertyStore.Release
      mov eax, dResult
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AppRibbon.SetButtonColor
; Purpose:    Set the color of the application button.
; Arguments:  Arg1: Color, see ColorToRibbonHSB.
; Return:     eax = HRESULT.

Method AppRibbon.SetButtonColor, uses xsi, dColor:DWORD
  local Value:VARIANT

  SetObject xsi
  invoke MemZero, addr Value, sizeof(Value)
  invoke SetPropUI4, addr Value, dColor
  OCall xsi.SetProperty, offset UI_PKEY_ApplicationButtonColor, addr Value
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AppRibbon.SetDarkMode
; Purpose:    Switch between the light and the dark ribbon.
; Arguments:  Arg1: TRUE = dark, FALSE = light.
; Return:     eax = HRESULT.

Method AppRibbon.SetDarkMode, uses xsi, fDark:DWORD
  local Value:VARIANT

  SetObject xsi
  invoke MemZero, addr Value, sizeof(Value)
  invoke SetPropBool, addr Value, fDark
  OCall xsi.SetProperty, offset UI_PKEY_DarkModeRibbon, addr Value
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AppRibbon.SetModes
; Purpose:    Set the application modes. They decide which tabs and groups are visible.
; Arguments:  Arg1: Combination of UI_MODE_xxx.
; Return:     Nothing.

Method AppRibbon.SetModes, uses xsi, dModes:DWORD
  SetObject xsi
  .if [xsi].pUIRibbonFramework != NULL
    ICall [xsi].pUIRibbonFramework::IUIFramework.SetModes, dModes
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AppRibbon.ShowContextMenu
; Purpose:    Show a context menu with its mini toolbar.
; Arguments:  Arg1: Command ID of the context map.
;             Arg2: Horizontal screen position.
;             Arg3: Vertical screen position.
; Return:     eax = HRESULT.

Method AppRibbon.ShowContextMenu, uses xsi, dCommandID:DWORD, dPosX:DWORD, dPosY:DWORD
  local pContextUI:POINTER, dResult:DWORD

  SetObject xsi
  mov eax, E_FAIL
  .if [xsi].pUIRibbonFramework != NULL
    ICall [xsi].pUIRibbonFramework::IUIFramework.GetView, dCommandID, offset IID_IUIContextualUI, \
                                                          addr pContextUI
    .if SUCCEEDED(eax)
      ICall pContextUI::IUIContextualUI.ShowAtLocation, dPosX, dPosY
      mov dResult, eax
      ICall pContextUI::IUIContextualUI.Release
      mov eax, dResult
    .endif
  .endif
MethodEnd


; ==================================================================================================
;    IAppRibbon implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     IAppRibbon.OnViewChanged
; Purpose:    Called when the state of the ribbon changes. Adapts the client area to its height.
; Arguments:  See IUIApplication.OnViewChanged.
; Return:     eax = HRESULT.

Method IAppRibbon.OnViewChanged, uses xsi, dViewID:DWORD, dTypeID:DWORD, pView:POINTER, \
                                           dVerb:DWORD, dReasonCode:DWORD
  local dResult:DWORD

  SetObject xsi
  ACall xsi.OnViewChanged, dViewID, dTypeID, pView, dVerb, dReasonCode
  mov dResult, eax
  .if dTypeID == UI_VIEWTYPE_RIBBON && dVerb == UI_VIEWVERB_SIZE
    mov xax, [xsi].pOwner                               ;xax -> AppRibbon
    OCall [xax].$Obj(AppRibbon).pOwner::Application.Layout
  .endif
  mov eax, dResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     IAppRibbon.OnCreateUICommand
; Purpose:    Bind a command of the ribbon markup to a command handler.
; Arguments:  See IUIApplication.OnCreateUICommand.
; Return:     eax = HRESULT.

Method IAppRibbon.OnCreateUICommand, uses xbx xsi, dCommandID:DWORD, dTypeID:DWORD, \
                                                   pCommandHandler:POINTER
  SetObject xsi
  mov xbx, $New(AppCommandHandler)
  mov xdx, [xsi].pOwner
  OCall xbx::AppCommandHandler.Init, [xdx].$Obj(AppRibbon).pOwner
  mov xcx, pCommandHandler
  mov [xcx], xax
  xor eax, eax                                          ;S_OK
MethodEnd


; ==================================================================================================
;    AppCommandHandler implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     AppCommandHandler.Init
; Purpose:    Initialize the object.
; Arguments:  Arg1: -> Application.
; Return:     xax -> IUICommandHandler.

Method AppCommandHandler.Init, uses xbx xsi, pOwner:POINTER
  SetObject xsi
  ACall xsi.Init, pOwner, NULL
  mov xbx, $New(IAppCommandHandler)
  OCall xbx::IAppCommandHandler.Init, xsi
  OCall [xsi].Interfaces::Collection.Insert, xbx
  ICall xbx::IUICommandHandler.AddRef
  mov xax, xbx
MethodEnd


; ==================================================================================================
;    IAppCommandHandler implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     IAppCommandHandler.Execute
; Purpose:    Execute a command. Commands that carry no value are posted as WM_COMMAND.
; Arguments:  See IUICommandHandler.Execute.
; Return:     eax = HRESULT.

Method IAppCommandHandler.Execute, uses xbx xsi, dCommandID:DWORD, dVerb:DWORD, \
                                   pKey:REFPROPERTYKEY, pCurValue:LPVARIANT, pCmdExecProp:POINTER
  SetObject xsi
  mov xax, [xsi].pOwner                                 ;xax -> AppCommandHandler
  mov xbx, [xax].$Obj(AppCommandHandler).pOwner         ;xbx -> Application
  OCall xbx::Application.RibbonExecute, dCommandID, dVerb, pKey, pCurValue, pCmdExecProp
  .if eax == FALSE && dVerb == UI_EXECUTIONVERB_EXECUTE
    ;Post, don't send: the command (e.g. Exit) must not run inside the framework callback
    mov eax, dCommandID
    invoke PostMessage, [xbx].$Obj(Application).hWnd, WM_COMMAND, xax, 0
  .endif
  xor eax, eax                                          ;S_OK
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     IAppCommandHandler.UpdateProperty
; Purpose:    Return a property of a command.
; Arguments:  See IUICommandHandler.UpdateProperty.
; Return:     eax = HRESULT.

Method IAppCommandHandler.UpdateProperty, uses xsi, dCommandID:DWORD, pKey:REFPROPERTYKEY, \
                                          pCurValue:LPVARIANT, pNewValue:LPVARIANT
  SetObject xsi
  mov xax, [xsi].pOwner                                 ;xax -> AppCommandHandler
  OCall [xax].$Obj(AppCommandHandler).pOwner::Application.RibbonUpdate, dCommandID, pKey, \
                                                          pCurValue, pNewValue
MethodEnd


; ==================================================================================================
;    RibbonItem implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     RibbonItem.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method RibbonItem.Done, uses xsi
  SetObject xsi
  invoke StrDisposeW, [xsi].pLabel
  invoke StrDisposeW, [xsi].pDescription
  SAFE_RELEASE [xsi].pImage
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RibbonItem.Init
; Purpose:    Initialize the object.
; Arguments:  See CreateRibbonItem.
; Return:     xax -> IUISimplePropertySet.

Method RibbonItem.Init, uses xbx xsi, pLabel:PSTRINGW, pDescription:PSTRINGW, pImage:POINTER, \
                                      dCommandID:DWORD, dCategory:DWORD, fPinned:DWORD
  SetObject xsi
  ACall xsi.Init, NULL, NULL
  mov [xsi].pLabel, $invoke(StrNewW, pLabel)
  mov [xsi].pDescription, $invoke(StrNewW, pDescription)
  m2m [xsi].pImage, pImage, xax
  SAFE_ADD_REF [xsi].pImage
  m2m [xsi].dCommandID, dCommandID, eax
  m2m [xsi].dCategory, dCategory, eax
  m2m [xsi].fPinned, fPinned, eax

  mov xbx, $New(IUISimplePropertySet)
  OCall xbx::IUISimplePropertySet.Init, xsi
  OCall [xsi].Interfaces::Collection.Insert, xbx
  ICall xbx::IUISimplePropertySet.AddRef
  mov xax, xbx
MethodEnd


; ==================================================================================================
;    IUISimplePropertySet implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     IUISimplePropertySet.GetValue
; Purpose:    Return a property of the item.
; Arguments:  Arg1: -> Property key.
;             Arg2: -> PROPVARIANT.
; Return:     eax = HRESULT.

Method IUISimplePropertySet.GetValue, uses xbx xsi, pKey:REFPROPERTYKEY, pValue:LPVARIANT
  SetObject xsi
  mov xbx, [xsi].pOwner                                 ;xbx -> RibbonItem
  mov xcx, pKey
  mov eax, DWORD ptr [xcx]
  .if eax == UIKEY_LABEL && [xbx].$Obj(RibbonItem).pLabel != NULL
    invoke SetPropString, pValue, [xbx].$Obj(RibbonItem).pLabel
  .elseif eax == UIKEY_LABELDESCRIPTION && [xbx].$Obj(RibbonItem).pDescription != NULL
    invoke SetPropString, pValue, [xbx].$Obj(RibbonItem).pDescription
  .elseif eax == UIKEY_ITEMIMAGE && [xbx].$Obj(RibbonItem).pImage != NULL
    invoke SetPropUnknown, pValue, [xbx].$Obj(RibbonItem).pImage
  .elseif eax == UIKEY_PINNED
    invoke SetPropBool, pValue, [xbx].$Obj(RibbonItem).fPinned
  .elseif eax == UIKEY_CATEGORYID
    invoke SetPropUI4, pValue, [xbx].$Obj(RibbonItem).dCategory
  .elseif eax == UIKEY_COMMANDID && [xbx].$Obj(RibbonItem).dCommandID != 0
    invoke SetPropUI4, pValue, [xbx].$Obj(RibbonItem).dCommandID
  .elseif eax == UIKEY_COMMANDTYPE && [xbx].$Obj(RibbonItem).dCommandID != 0
    invoke SetPropUI4, pValue, UI_COMMANDTYPE_ACTION
  .else
    mov eax, S_FALSE                                    ;The item doesn't have this property
  .endif
MethodEnd
