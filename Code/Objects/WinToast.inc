; ==================================================================================================
; Title:      WinToast.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of Windows toast notifications (WinRT).
; Links:      https://learn.microsoft.com/en-us/windows/apps/design/shell/tiles-and-notifications/send-local-toast-other-apps
;             https://learn.microsoft.com/en-us/uwp/schemas/tiles/toastschema/schema-root
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             Interface layouts and IIDs: windows.ui.notifications.h, windows.data.xml.dom.h and
;             inspectable.h of the Windows SDK 10.0.19041.0.
; ==================================================================================================


;Events. wParam of the notification message and WINTOAST_EVENT.dEvent
WTE_ACTIVATED         equ   1                           ;Click on the toast or on one of its buttons
WTE_DISMISSED         equ   2                           ;The toast left the screen, dCode = WTD_xxx
WTE_FAILED            equ   3                           ;Windows can't show it, dCode = HRESULT

;Reasons of WTE_DISMISSED
WTD_USER_CANCELED     equ   0                           ;Closed by the user
WTD_APP_HIDDEN        equ   1                           ;Removed by the application
WTD_TIMED_OUT         equ   2                           ;Time is over, it is in the notification center

;Flags of WinToast.dFlags
WTF_SILENT            equ   BIT00                       ;No sound
WTF_LONG              equ   BIT01                       ;Stays about 25 s instead of about 5 s
WTF_REMINDER          equ   BIT02                       ;Stays until the user closes it. Needs a button

;Image positions
WTI_LOGO              equ   0                           ;Small, at the left side of the text
WTI_INLINE            equ   1                           ;Below the text
WTI_HERO              equ   2                           ;At the top, full width

;Button types
WTB_APP               equ   0                           ;Sends WTE_ACTIVATED
WTB_LINK              equ   1                           ;Windows opens the argument, e.g. a web address

;Results of WinToast.GetSetting
WTS_ENABLED           equ   0
WTS_DISABLED_APP      equ   1                           ;Turned off for this application
WTS_DISABLED_USER     equ   2                           ;Turned off for all applications
WTS_DISABLED_POLICY   equ   3                           ;Turned off by a group policy
WTS_DISABLED_MANIFEST equ   4

WT_APPID_MAX          equ   128                         ;Max. characters of an AppUserModelID

WINTOAST_EVENT struc
  dToastID    DWORD     ?                               ;WinToast.dToastID after WinToast.Show
  dEvent      DWORD     ?                               ;WTE_xxx
  dCode       DWORD     ?                               ;WTD_xxx or HRESULT
  dChars      DWORD     ?                               ;Characters of cArgs without ending zero
  cArgs       CHRW      2 dup(?)                        ;Zero terminated, variable length
WINTOAST_EVENT ends
PWINTOAST_EVENT typedef ptr WINTOAST_EVENT


; --------------------------------------------------------------------------------------------------
; Object:     WinToastXml
; Purpose:    Growing text buffer that collects the XML description of a toast.
; Note:       Markup is written with square brackets instead of angle brackets, since the latter
;             can't be used in macro arguments.

WTX_MARKUP            equ   0                           ;Replace [ ] with angle brackets
WTX_ESCAPED           equ   1                           ;Replace the reserved XML characters
WTX_PLAIN             equ   2                           ;Copy unchanged

Object WinToastXml, WinToastXmlID, Primer
  StaticMethod      Add,            PSTRINGW, DWORD     ;-> Text or NULL, WTX_xxx
  StaticMethod      Clear
  RedefineMethod    Done
  StaticMethod      Reserve,        DWORD               ;Characters

  DefineVariable    pText,          PSTRINGW,   NULL
  DefineVariable    dChars,         DWORD,      0       ;Without ending zero
  DefineVariable    dCapacity,      DWORD,      0
  DefineVariable    dError,         DWORD,      S_OK    ;E_OUTOFMEMORY if a text got lost
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     WinToastHandler
; Purpose:    COM object that receives one kind of event of one toast and posts it to a window.
; Notes:      - Windows calls it on one of its own threads. For this reason it has all it needs and
;               never accesses the WinToast object, which may already be destroyed.
;             - It is destroyed with the last reference.

Object WinToastHandler, WinToastHandlerID, IUnknown
  RedefineMethod    QueryInterface, REFIID, POINTER
  RedefineMethod    AddRef
  RedefineMethod    Release
  InterfaceMethod   Invoke,         POINTER, POINTER            ;-> Toast, -> Event arguments

  RedefineMethod    Init,           POINTER, REFIID, DWORD, HWND, DWORD, DWORD

  DefineVariable    dEvent,         DWORD,      0       ;WTE_xxx
  DefineVariable    hWnd,           HWND,       0
  DefineVariable    dMessage,       DWORD,      0
  DefineVariable    dToastID,       DWORD,      0
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     WinToast
; Purpose:    Show Windows toast notifications. The program needs neither a taskbar button nor an
;             icon in the notification area.
; Notes:      - Windows 10 or later. COM must be initialized (CoInitializeEx) on the calling thread
;               before Init and until Done.
;             - The program needs COM.inc, runtimeobject.lib and the symbols IID_NULL and IID_IUnknown
;               (DefGUID). See Projects\X\WinToast.
;             - Usage: Init, then for each toast: AddButton, SetImage and dFlags (all optional), Show.
;               Buttons and image are valid for the next toast only, dFlags stays.
;             - The AppUserModelID is a name like "Company.Product", without spaces, that is
;               different for each application. Init registers it for the current user in
;               HKCU\Software\Classes\AppUserModelId with the name and the icon that Windows shows
;               on the toast. No shortcut in the Start menu is needed. Call Unregister when the
;               application is uninstalled. With pDisplayName = NULL nothing is registered.
;             - Events: hWnd gets dMessage, wParam = WTE_xxx, lParam -> WINTOAST_EVENT. The receiver
;               must free this structure with MemFree. hWnd = 0: no events. If the window is closed,
;               the events are discarded.
;             - Events are received only while the application is running. To be started by a click
;               on an old toast, an application needs a registered COM server, which is not part of
;               this object. Call RemoveAll at the end to leave no toasts without function.
;             - A toast that timed out stays in the notification center and can still be activated.
;             - Show returns S_OK too if the user has turned off the notifications. Use GetSetting.

Object WinToast, WinToastID, Primer
  StaticMethod      AddButton,      PSTRINGW, PSTRINGW, DWORD   ;-> Label, -> Argument, WTB_xxx
  RedefineMethod    Done
  StaticMethod      GetSetting                                  ;WTS_xxx
  RedefineMethod    Init,           POINTER, HWND, DWORD, PSTRINGW, PSTRINGW, PSTRINGW
  StaticMethod      Register,       PSTRINGW, PSTRINGW          ;-> Display name, -> Icon file
  StaticMethod      Remove,         DWORD                       ;Toast ID
  StaticMethod      RemoveAll
  StaticMethod      SetImage,       PSTRINGW, DWORD             ;-> File, WTI_xxx
  StaticMethod      Show,           PSTRINGW, PSTRINGW, PSTRINGW ;-> Title, -> Text, -> Argument
  StaticMethod      ShowXml,        PSTRINGW                    ;-> Toast XML
  StaticMethod      Unregister

  Private
    StaticMethod    AddHandler,     POINTER, DWORD              ;-> IToastNotification, WTE_xxx
    StaticMethod    GetRegPath,     POINTER                     ;-> Buffer[WT_REGPATH_MAX]
    StaticMethod    GetTag,         DWORD                       ;Toast ID
    StaticMethod    HideLast
  PrivateEnd

  DefineVariable    dFlags,         DWORD,      0       ;WTF_xxx for Show
  DefineVariable    dToastID,       DWORD,      0       ;ID of the last toast
  DefineVariable    hWnd,           HWND,       0
  DefineVariable    dMessage,       DWORD,      0
  DefineVariable    pAppID,         PSTRINGW,   NULL
  DefineVariable    hAppID,         POINTER,    NULL    ;HSTRING
  DefineVariable    hGroup,         POINTER,    NULL    ;HSTRING
  DefineVariable    dInitResult,    DWORD,      E_FAIL  ;HRESULT of Init
  DefineVariable    pNotifier,      POINTER,    NULL    ;-> IToastNotifier
  DefineVariable    pFactory,       POINTER,    NULL    ;-> IToastNotificationFactory
  DefineVariable    pLastToast,     POINTER,    NULL    ;-> IToastNotification of dToastID
  DefineVariable    pHistory,       POINTER,    NULL    ;-> IToastNotificationHistory
  Embed             Actions,        WinToastXml         ;Buttons of the next toast
  Embed             Image,          WinToastXml         ;Image of the next toast
ObjectEnd


if IMPLEMENT

;WinRT functions (runtimeobject.lib)
RoGetActivationFactory    proto WIN_STD_CALL_CONV :POINTER, :POINTER, :POINTER
RoActivateInstance        proto WIN_STD_CALL_CONV :POINTER, :POINTER
WindowsCreateString       proto WIN_STD_CALL_CONV :POINTER, :DWORD, :POINTER
WindowsDeleteString       proto WIN_STD_CALL_CONV :POINTER
WindowsGetStringRawBuffer proto WIN_STD_CALL_CONV :POINTER, :POINTER

;WinRT interfaces. HSTRINGs are declared as POINTER
COM_INTERFACE_BEG IWtInspectable, IUnknown, <AF86E2E0-B12D-4C6A-9C5A-D7AA65101E90>
  COM_MTD_STD GetIids,              :POINTER, :POINTER
  COM_MTD_STD GetRuntimeClassName,  :POINTER
  COM_MTD_STD GetTrustLevel,        :POINTER
COM_INTERFACE_END

COM_INTERFACE_BEG IWtXmlDocumentIO, IWtInspectable, <6CD0E74E-EE65-4489-9EBF-CA43E87BA637>
  COM_MTD_STD LoadXml,              :POINTER
  COM_MTD_STD LoadXmlWithSettings,  :POINTER, :POINTER
  COM_MTD_STD SaveToFileAsync,      :POINTER, :POINTER
COM_INTERFACE_END

COM_INTERFACE_BEG IWtToastManagerStatics, IWtInspectable, <50AC103F-D235-4598-BBEF-98FE4D1A3AD4>
  COM_MTD_STD CreateToastNotifier,        :POINTER
  COM_MTD_STD CreateToastNotifierWithId,  :POINTER, :POINTER
  COM_MTD_STD GetTemplateContent,         :DWORD, :POINTER
COM_INTERFACE_END

COM_INTERFACE_BEG IWtToastManagerStatics2, IWtInspectable, <7AB93C52-0E48-4750-BA9D-1A4113981847>
  COM_MTD_STD get_History,          :POINTER
COM_INTERFACE_END

COM_INTERFACE_BEG IWtToastFactory, IWtInspectable, <04124B20-82C6-4229-B109-FD9ED4662B53>
  COM_MTD_STD CreateToastNotification, :POINTER, :POINTER
COM_INTERFACE_END

COM_INTERFACE_BEG IWtToastNotifier, IWtInspectable, <75927B93-03F3-41EC-91D3-6E5BAC1B38E7>
  COM_MTD_STD Show,                 :POINTER
  COM_MTD_STD Hide,                 :POINTER
  COM_MTD_STD get_Setting,          :POINTER
  COM_MTD_STD AddToSchedule,        :POINTER
  COM_MTD_STD RemoveFromSchedule,   :POINTER
  COM_MTD_STD GetScheduledToastNotifications, :POINTER
COM_INTERFACE_END

;The remove_xxx methods get an EventRegistrationToken by value (8 bytes) and are not used here
COM_INTERFACE_BEG IWtToast, IWtInspectable, <997E2675-059E-4E60-8B06-1760917C8B80>
  COM_MTD_STD get_Content,          :POINTER
  COM_MTD_STD put_ExpirationTime,   :POINTER
  COM_MTD_STD get_ExpirationTime,   :POINTER
  COM_MTD_STD add_Dismissed,        :POINTER, :POINTER
  COM_MTD_STD remove_Dismissed,     :QWORD
  COM_MTD_STD add_Activated,        :POINTER, :POINTER
  COM_MTD_STD remove_Activated,     :QWORD
  COM_MTD_STD add_Failed,           :POINTER, :POINTER
  COM_MTD_STD remove_Failed,        :QWORD
COM_INTERFACE_END

COM_INTERFACE_BEG IWtToast2, IWtInspectable, <9DFB9FD1-143A-490E-90BF-B9FBA7132DE7>
  COM_MTD_STD put_Tag,              :POINTER
  COM_MTD_STD get_Tag,              :POINTER
  COM_MTD_STD put_Group,            :POINTER
  COM_MTD_STD get_Group,            :POINTER
  COM_MTD_STD put_SuppressPopup,    :DWORD
  COM_MTD_STD get_SuppressPopup,    :POINTER
COM_INTERFACE_END

COM_INTERFACE_BEG IWtToastHistory, IWtInspectable, <5CADDC63-01D3-4C97-986F-0533483FEE14>
  COM_MTD_STD RemoveGroup,            :POINTER
  COM_MTD_STD RemoveGroupWithId,      :POINTER, :POINTER
  COM_MTD_STD RemoveGroupedTagWithId, :POINTER, :POINTER, :POINTER
  COM_MTD_STD RemoveGroupedTag,       :POINTER, :POINTER
  COM_MTD_STD Remove,                 :POINTER
  COM_MTD_STD Clear
  COM_MTD_STD ClearWithId,            :POINTER
COM_INTERFACE_END

COM_INTERFACE_BEG IWtActivatedArgs, IWtInspectable, <E3BF92F3-C197-436F-8265-0625824F8DAC>
  COM_MTD_STD get_Arguments,        :POINTER
COM_INTERFACE_END

COM_INTERFACE_BEG IWtDismissedArgs, IWtInspectable, <3F89D935-D9CB-4538-A0F0-FFE7659938F8>
  COM_MTD_STD get_Reason,           :POINTER
COM_INTERFACE_END

COM_INTERFACE_BEG IWtFailedArgs, IWtInspectable, <35176862-CFD4-44F8-AD64-F500FD896C3B>
  COM_MTD_STD get_ErrorCode,        :POINTER
COM_INTERFACE_END

.const
align ALIGN_DATA
DefGUID IID_IWtXmlDocument,          <F7F3A506-1E87-42D6-BCFB-B8C809FA5494>
DefGUID IID_IWtXmlDocumentIO,        %sIID_IWtXmlDocumentIO
DefGUID IID_IWtToastManagerStatics,  %sIID_IWtToastManagerStatics
DefGUID IID_IWtToastManagerStatics2, %sIID_IWtToastManagerStatics2
DefGUID IID_IWtToastFactory,         %sIID_IWtToastFactory
DefGUID IID_IWtToast2,               %sIID_IWtToast2
DefGUID IID_IWtActivatedArgs,        %sIID_IWtActivatedArgs
DefGUID IID_IWtDismissedArgs,        %sIID_IWtDismissedArgs
DefGUID IID_IWtFailedArgs,           %sIID_IWtFailedArgs
DefGUID IID_IWtAgileObject,          <94EA2B94-E9CC-49E0-C0FF-EE64CA8F5B90>
;TypedEventHandler of ToastNotification with Object, ToastDismissedEventArgs, ToastFailedEventArgs
DefGUID IID_IWtActivatedHandler,     <AB54DE2D-97D9-5528-B6AD-105AFE156530>
DefGUID IID_IWtDismissedHandler,     <61C2402F-0ED0-5A18-AB69-59F4AA99A368>
DefGUID IID_IWtFailedHandler,        <95E3E803-C969-5E3A-9753-EA2AD22A9A33>

WT_REGPATH_MAX        equ   WT_APPID_MAX + 48           ;Characters of the registry path

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  WT_NewHString
; Purpose:    Create an HSTRING.
; Arguments:  Arg1: -> Text or NULL.
; Return:     xax = HSTRING or NULL (empty text or failure). Free it with WindowsDeleteString.

WT_NewHString proc uses xbx, pText:PSTRINGW
  local hString:POINTER

  m2z hString
  .if pText != NULL
    invoke StrLengthW, pText
    mov ebx, eax
    invoke WindowsCreateString, pText, ebx, addr hString
  .endif
  mov xax, hString
  ret
WT_NewHString endp


; ==================================================================================================
;    WinToastXml implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     WinToastXml.Add
; Purpose:    Append a text.
; Arguments:  Arg1: -> Text. NULL is ignored.
;             Arg2: WTX_xxx.
; Return:     Nothing. If the memory is exhausted, dError is set.

Method WinToastXml.Add, uses xbx xdi xsi, pSource:PSTRINGW, dMode:DWORD
  SetObject xsi
  .if pSource != NULL
    invoke StrLengthW, pSource
    lea ebx, [xax + 2*xax]
    shl ebx, 1                                          ;An escape sequence has up to 6 characters
    OCall xsi.Reserve, ebx
    .if eax != FALSE
      mov ecx, [xsi].dChars
      mov xdi, [xsi].pText
      lea xdi, [xdi + sizeof(CHRW)*xcx]
      mov xbx, pSource
      .repeat
        movzx eax, CHRW ptr [xbx]
        add xbx, sizeof(CHRW)
        .if dMode == WTX_MARKUP
          .if eax == "["
            mov eax, 3Ch                                ;Less than
          .elseif eax == "]"
            mov eax, 3Eh                                ;Greater than
          .endif
        .elseif dMode == WTX_ESCAPED && eax != 0
          m2z xcx
          .if eax == 26h
            mov xcx, $OfsCStrW("&amp;")
          .elseif eax == 3Ch
            mov xcx, $OfsCStrW("&lt;")
          .elseif eax == 3Eh
            mov xcx, $OfsCStrW("&gt;")
          .elseif eax == 22h
            mov xcx, $OfsCStrW("&quot;")
          .elseif eax == 27h
            mov xcx, $OfsCStrW("&#39;")
          .elseif eax == 9
            mov xcx, $OfsCStrW("&#9;")
          .elseif eax == 10
            mov xcx, $OfsCStrW("&#10;")
          .elseif eax == 13
            mov xcx, $OfsCStrW("&#13;")
          .elseif eax < 20h || eax >= 0FFFEh            ;Not allowed in XML
            mov eax, 20h
          .endif
          .if xcx != NULL
            movzx eax, CHRW ptr [xcx]
            .while eax != 0
              mov [xdi], ax
              add xdi, sizeof(CHRW)
              add xcx, sizeof(CHRW)
              movzx eax, CHRW ptr [xcx]
            .endw
            .continue
          .endif
        .endif
        mov [xdi], ax
        .break .if eax == 0
        add xdi, sizeof(CHRW)
      .until FALSE
      sub xdi, [xsi].pText
      shr xdi, 1
      mov [xsi].dChars, edi
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     WinToastXml.Clear
; Purpose:    Remove the text. The memory is kept.
; Arguments:  None.
; Return:     Nothing.

Method WinToastXml.Clear, uses xsi
  SetObject xsi
  m2z [xsi].dChars
  mov [xsi].dError, S_OK
  mov xax, [xsi].pText
  .if xax != NULL
    mov CHRW ptr [xax], 0
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     WinToastXml.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method WinToastXml.Done, uses xsi
  SetObject xsi
  .if [xsi].pText != NULL
    MemFree [xsi].pText
    m2z [xsi].pText
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     WinToastXml.Reserve
; Purpose:    Provide space for more characters.
; Arguments:  Arg1: Number of characters without ending zero.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

Method WinToastXml.Reserve, uses xbx xdi xsi, dCount:DWORD
  local dBytes:DWORD

  SetObject xsi
  mov ebx, [xsi].dChars
  add ebx, dCount
  inc ebx
  .if ebx > [xsi].dCapacity
    add ebx, 512
    lea edi, [ebx + ebx]
    MemAlloc xdi
    .if xax == NULL
      mov [xsi].dError, E_OUTOFMEMORY
      xor eax, eax
      ExitMethod
    .endif
    mov xdi, xax
    mov CHRW ptr [xdi], 0
    .if [xsi].pText != NULL
      mov ecx, [xsi].dChars
      lea ecx, [2*ecx + 2]
      mov dBytes, ecx
      invoke MemClone, xdi, [xsi].pText, dBytes
      MemFree [xsi].pText
    .endif
    mov [xsi].pText, xdi
    mov [xsi].dCapacity, ebx
  .endif
  mov eax, TRUE
MethodEnd


; ==================================================================================================
;    WinToastHandler implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     WinToastHandler.QueryInterface
; Purpose:    Return the event handler interface. IAgileObject tells COM that the handler can be
;             called on any thread, so that no proxy is needed.
; Arguments:  Arg1: -> Requested interface ID.
;             Arg2: -> Variable that will hold the interface pointer.
; Return:     eax = HRESULT.

Method WinToastHandler.QueryInterface, uses xbx xsi, pReqIID:REFIID, ppInterface:POINTER
  SetObject xsi
  mov xbx, ppInterface
  .if xbx == NULL
    mov eax, E_POINTER
    ExitMethod
  .endif
  m2z POINTER ptr [xbx]
  .if $GuidComp(pReqIID, [xsi].pIID) != 0
    .if $GuidComp(pReqIID, offset IID_IUnknown) != 0
      .if $GuidComp(pReqIID, offset IID_IWtAgileObject) != 0
        mov eax, E_NOINTERFACE
        ExitMethod
      .endif
    .endif
  .endif
  mov [xbx], xsi
  lock inc [xsi].dRefCount
  xor eax, eax                                          ;Return S_OK
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     WinToastHandler.AddRef
; Purpose:    Increment the reference count.
; Arguments:  None.
; Return:     eax = Current reference count.

Method WinToastHandler.AddRef
  SetObject xcx
  mov eax, 1
  lock xadd [xcx].dRefCount, eax
  inc eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     WinToastHandler.Release
; Purpose:    Decrement the reference count. The object is destroyed with its last reference.
; Arguments:  None.
; Return:     eax = Current reference count.

Method WinToastHandler.Release, uses xsi
  SetObject xsi
  or eax, -1
  lock xadd [xsi].dRefCount, eax
  dec eax
  .if ZERO?
    Destroy xsi
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     WinToastHandler.Init
; Purpose:    Initialize the object with one reference.
; Arguments:  Arg1: -> Owner. Must be NULL, the owner may be destroyed first.
;             Arg2: -> IID of the event handler interface.
;             Arg3: WTE_xxx.
;             Arg4: Window HANDLE.
;             Arg5: Message to post.
;             Arg6: Toast ID.
; Return:     Nothing.

Method WinToastHandler.Init, uses xsi, pOwner:POINTER, pIfcID:REFIID, dEventType:DWORD, \
                             hTarget:HWND, dMsg:DWORD, dID:DWORD
  SetObject xsi
  ACall xsi.Init, pOwner
  m2m [xsi].pIID, pIfcID, xax
  m2m [xsi].dEvent, dEventType, eax
  m2m [xsi].hWnd, hTarget, xax
  m2m [xsi].dMessage, dMsg, eax
  m2m [xsi].dToastID, dID, eax
  mov [xsi].dRefCount, 1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     WinToastHandler.Invoke
; Purpose:    Called by Windows when the event occurs. Post a copy of the data to the window.
; Arguments:  Arg1: -> IToastNotification.
;             Arg2: -> Event arguments.
; Return:     eax = S_OK.

Method WinToastHandler.Invoke, uses xbx xdi xsi, pSender:POINTER, pArgs:POINTER
  local pIfc:POINTER, hText:POINTER, pChars:POINTER, dLength:DWORD, dValue:DWORD

  SetObject xsi
  m2z pIfc
  m2z hText
  m2z pChars
  m2z dLength
  m2z dValue

  .if pArgs != NULL
    .if [xsi].dEvent == WTE_ACTIVATED
      ICall pArgs::IUnknown.QueryInterface, offset IID_IWtActivatedArgs, addr pIfc
      .if SUCCEEDED(eax)
        ICall pIfc::IWtActivatedArgs.get_Arguments, addr hText
        .if SUCCEEDED(eax)
          invoke WindowsGetStringRawBuffer, hText, addr dLength
          mov pChars, xax
        .endif
      .endif
    .elseif [xsi].dEvent == WTE_DISMISSED
      ICall pArgs::IUnknown.QueryInterface, offset IID_IWtDismissedArgs, addr pIfc
      .if SUCCEEDED(eax)
        ICall pIfc::IWtDismissedArgs.get_Reason, addr dValue
      .endif
    .else
      ICall pArgs::IUnknown.QueryInterface, offset IID_IWtFailedArgs, addr pIfc
      .if SUCCEEDED(eax)
        ICall pIfc::IWtFailedArgs.get_ErrorCode, addr dValue
      .endif
    .endif
  .endif

  mov ebx, dLength
  lea ebx, [2*ebx + sizeof(WINTOAST_EVENT)]
  MemAlloc xbx, MEM_INIT_ZERO
  .if xax != NULL
    mov xdi, xax
    m2m [xdi].WINTOAST_EVENT.dToastID, [xsi].dToastID, eax
    m2m [xdi].WINTOAST_EVENT.dEvent, [xsi].dEvent, eax
    m2m [xdi].WINTOAST_EVENT.dCode, dValue, eax
    m2m [xdi].WINTOAST_EVENT.dChars, dLength, eax
    .if dLength != 0
      mov ebx, dLength
      shl ebx, 1                                        ;The ending zero is already there
      invoke MemClone, addr [xdi].WINTOAST_EVENT.cArgs, pChars, ebx
    .endif
    mov ebx, [xsi].dEvent
    invoke PostMessageW, [xsi].hWnd, [xsi].dMessage, xbx, xdi
    .if eax == FALSE                                    ;The window is closed
      MemFree xdi
    .endif
  .endif

  .if hText != NULL
    invoke WindowsDeleteString, hText
  .endif
  SAFE_RELEASE pIfc
  xor eax, eax                                          ;Return S_OK
MethodEnd


; ==================================================================================================
;    WinToast implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     WinToast.AddButton
; Purpose:    Add a button to the next toast. Windows shows up to 5 buttons.
; Arguments:  Arg1: -> Label.
;             Arg2: -> Argument: WINTOAST_EVENT.cArgs (WTB_APP) or address to open (WTB_LINK).
;             Arg3: WTB_xxx.
; Return:     Nothing.

Method WinToast.AddButton, uses xsi, pLabel:PSTRINGW, pArgument:PSTRINGW, dType:DWORD
  SetObject xsi
  OCall [xsi].Actions::WinToastXml.Add, $OfsCStrW("[action content='"), WTX_MARKUP
  OCall [xsi].Actions::WinToastXml.Add, pLabel, WTX_ESCAPED
  OCall [xsi].Actions::WinToastXml.Add, $OfsCStrW("' arguments='"), WTX_PLAIN
  OCall [xsi].Actions::WinToastXml.Add, pArgument, WTX_ESCAPED
  .if dType == WTB_LINK
    OCall [xsi].Actions::WinToastXml.Add, $OfsCStrW("' activationType='protocol"), WTX_PLAIN
  .endif
  OCall [xsi].Actions::WinToastXml.Add, $OfsCStrW("'/]"), WTX_MARKUP
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     WinToast.AddHandler
; Purpose:    Connect a handler to an event of a toast.
; Arguments:  Arg1: -> IToastNotification.
;             Arg2: WTE_xxx.
; Return:     eax = HRESULT.

Method WinToast.AddHandler, uses xbx xdi xsi, pToast:POINTER, dEventType:DWORD
  local qToken:QWORD

  SetObject xsi
  mov eax, dEventType
  .if eax == WTE_ACTIVATED
    lea xbx, IID_IWtActivatedHandler
  .elseif eax == WTE_DISMISSED
    lea xbx, IID_IWtDismissedHandler
  .else
    lea xbx, IID_IWtFailedHandler
  .endif
  mov xdi, $New(WinToastHandler)
  .if xdi == NULL
    mov eax, E_OUTOFMEMORY
    ExitMethod
  .endif
  OCall xdi::WinToastHandler.Init, NULL, xbx, dEventType, [xsi].hWnd, [xsi].dMessage, [xsi].dToastID
  .if dEventType == WTE_ACTIVATED
    ICall pToast::IWtToast.add_Activated, xdi, addr qToken
  .elseif dEventType == WTE_DISMISSED
    ICall pToast::IWtToast.add_Dismissed, xdi, addr qToken
  .else
    ICall pToast::IWtToast.add_Failed, xdi, addr qToken
  .endif
  mov ebx, eax
  ICall xdi::IUnknown.Release                           ;The toast has its own reference
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     WinToast.Done
; Purpose:    Finalize the object. Toasts on the screen and in the notification center remain.
; Arguments:  None.
; Return:     Nothing.

Method WinToast.Done, uses xsi
  SetObject xsi
  SAFE_RELEASE_AND_NULLIFY [xsi].pLastToast
  SAFE_RELEASE_AND_NULLIFY [xsi].pHistory
  SAFE_RELEASE_AND_NULLIFY [xsi].pNotifier
  SAFE_RELEASE_AND_NULLIFY [xsi].pFactory
  .if [xsi].hAppID != NULL
    invoke WindowsDeleteString, [xsi].hAppID
    m2z [xsi].hAppID
  .endif
  .if [xsi].hGroup != NULL
    invoke WindowsDeleteString, [xsi].hGroup
    m2z [xsi].hGroup
  .endif
  .if [xsi].pAppID != NULL
    invoke StrDisposeW, [xsi].pAppID
    m2z [xsi].pAppID
  .endif
  mov [xsi].dInitResult, E_FAIL
  OCall [xsi].Actions::WinToastXml.Done
  OCall [xsi].Image::WinToastXml.Done
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     WinToast.GetRegPath
; Purpose:    Build the registry path of the application below HKEY_CURRENT_USER.
; Arguments:  Arg1: -> Buffer with WT_REGPATH_MAX characters.
; Return:     Nothing.

Method WinToast.GetRegPath, uses xsi, pBuffer:POINTER
  SetObject xsi
  invoke StrCopyW, pBuffer, $OfsCStrW("Software\Classes\AppUserModelId\")
  invoke StrCatW, pBuffer, [xsi].pAppID
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     WinToast.GetSetting
; Purpose:    Check if the user allows the toasts of this application.
; Arguments:  None.
; Return:     eax = WTS_xxx or -1 if it can't be determined.

Method WinToast.GetSetting, uses xsi
  local dValue:DWORD

  SetObject xsi
  mov dValue, -1
  .if [xsi].pNotifier != NULL
    ICall [xsi].pNotifier::IWtToastNotifier.get_Setting, addr dValue
    .if FAILED(eax)
      mov dValue, -1
    .endif
  .endif
  mov eax, dValue
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     WinToast.GetTag
; Purpose:    Create the tag that identifies a toast in Windows: process ID and toast ID.
; Arguments:  Arg1: Toast ID.
; Return:     xax = HSTRING. Free it with WindowsDeleteString.

Method WinToast.GetTag, uses xbx, dID:DWORD
  local cTag[20]:CHRW

  invoke GetCurrentProcessId
  mov ebx, eax
  invoke wsprintfW, addr cTag, $OfsCStrW("%08X%08X"), ebx, dID    ;16 characters are always allowed
  invoke WT_NewHString, addr cTag
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     WinToast.HideLast
; Purpose:    Take the last toast from the screen. This sends WTE_DISMISSED with WTD_APP_HIDDEN, what
;             the removal from the notification center doesn't do.
; Arguments:  None.
; Return:     Nothing.

Method WinToast.HideLast, uses xsi
  SetObject xsi
  .if [xsi].pNotifier != NULL && [xsi].pLastToast != NULL
    ICall [xsi].pNotifier::IWtToastNotifier.Hide, [xsi].pLastToast
    SAFE_RELEASE_AND_NULLIFY [xsi].pLastToast
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     WinToast.Init
; Purpose:    Initialize the object and connect it with the notification platform.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Window HANDLE that receives the events or 0.
;             Arg3: Message for the events, e.g. WM_APP + 1.
;             Arg4: -> AppUserModelID, 1 to 128 characters without spaces and backslashes.
;             Arg5: -> Name shown on the toast. NULL = the AppUserModelID is already registered.
;             Arg6: -> Full path of the icon file (png or ico) shown on the toast or NULL.
; Return:     eax = HRESULT. Done must be called in any case.

Method WinToast.Init, uses xbx xdi xsi, pOwner:POINTER, hTarget:HWND, dMsg:DWORD, \
                      pID:PSTRINGW, pDisplayName:PSTRINGW, pIconFile:PSTRINGW
  local hClass:POINTER, pStatics:POINTER, pStatics2:POINTER

  SetObject xsi
  ACall xsi.Init, pOwner
  OCall [xsi].Actions::WinToastXml.Init, xsi
  OCall [xsi].Image::WinToastXml.Init, xsi
  m2m [xsi].hWnd, hTarget, xax
  m2m [xsi].dMessage, dMsg, eax

  mov [xsi].dInitResult, E_INVALIDARG
  .if pID != NULL
    mov xdi, pID
    xor ebx, ebx
    .while CHRW ptr [xdi + sizeof(CHRW)*xbx] > 20h && CHRW ptr [xdi + sizeof(CHRW)*xbx] != "\"
      inc ebx
      .break .if ebx > WT_APPID_MAX
    .endw
    .if ebx != 0 && ebx <= WT_APPID_MAX && CHRW ptr [xdi + sizeof(CHRW)*xbx] == 0
      mov [xsi].pAppID, $invoke(StrNewW, pID)
      mov [xsi].hAppID, $invoke(WT_NewHString, pID)
      mov [xsi].hGroup, $invoke(WT_NewHString, $OfsCStrW("WinToast"))
      mov [xsi].dInitResult, E_OUTOFMEMORY
      .if [xsi].pAppID != NULL && [xsi].hAppID != NULL && [xsi].hGroup != NULL
        mov [xsi].dInitResult, S_OK
      .endif
    .endif
  .endif

  .if [xsi].dInitResult == S_OK && pDisplayName != NULL
    OCall xsi.Register, pDisplayName, pIconFile
    mov [xsi].dInitResult, eax
  .endif

  .if [xsi].dInitResult == S_OK
    m2z pStatics
    m2z pStatics2
    mov hClass, $invoke(WT_NewHString, $OfsCStrW("Windows.UI.Notifications.ToastNotificationManager"))
    invoke RoGetActivationFactory, hClass, offset IID_IWtToastManagerStatics, addr pStatics
    mov ebx, eax
    .if SUCCEEDED(ebx)
      ICall pStatics::IWtToastManagerStatics.CreateToastNotifierWithId, [xsi].hAppID, \
                                                                       addr [xsi].pNotifier
      mov ebx, eax
      ICall pStatics::IUnknown.QueryInterface, offset IID_IWtToastManagerStatics2, addr pStatics2
      .if SUCCEEDED(eax)
        ICall pStatics2::IWtToastManagerStatics2.get_History, addr [xsi].pHistory
        ICall pStatics2::IUnknown.Release
      .endif
      ICall pStatics::IUnknown.Release
    .endif
    invoke WindowsDeleteString, hClass

    .if SUCCEEDED(ebx)
      mov hClass, $invoke(WT_NewHString, $OfsCStrW("Windows.UI.Notifications.ToastNotification"))
      invoke RoGetActivationFactory, hClass, offset IID_IWtToastFactory, addr [xsi].pFactory
      mov ebx, eax
      invoke WindowsDeleteString, hClass
    .endif
    mov [xsi].dInitResult, ebx
  .endif
  mov eax, [xsi].dInitResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     WinToast.Register
; Purpose:    Register the AppUserModelID for the current user. Called by Init.
; Arguments:  Arg1: -> Name shown on the toast.
;             Arg2: -> Full path of the icon file or NULL.
; Return:     eax = HRESULT.

Method WinToast.Register, uses xbx xsi, pDisplayName:PSTRINGW, pIconFile:PSTRINGW
  local cPath[WT_REGPATH_MAX]:CHRW

  SetObject xsi
  .if [xsi].pAppID == NULL
    mov eax, E_INVALIDARG
    ExitMethod
  .endif
  OCall xsi.GetRegPath, addr cPath
  invoke StrLengthW, pDisplayName
  lea ebx, [2*eax + 2]
  invoke RegSetKeyValueW, HKEY_CURRENT_USER, addr cPath, $OfsCStrW("DisplayName"), REG_SZ, \
                          pDisplayName, ebx
  .if eax == ERROR_SUCCESS && pIconFile != NULL
    invoke StrLengthW, pIconFile
    lea ebx, [2*eax + 2]
    invoke RegSetKeyValueW, HKEY_CURRENT_USER, addr cPath, $OfsCStrW("IconUri"), REG_SZ, \
                            pIconFile, ebx
  .endif
  .if eax != ERROR_SUCCESS
    and eax, 0FFFFh
    or eax, 80070000h                                   ;HRESULT_FROM_WIN32
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     WinToast.Remove
; Purpose:    Remove a toast from the screen and from the notification center.
; Arguments:  Arg1: Toast ID.
; Return:     eax = HRESULT.
; Note:       Only the last toast sends WTE_DISMISSED if it is removed from the screen.

Method WinToast.Remove, uses xbx xsi, dID:DWORD
  local hTag:POINTER

  SetObject xsi
  .if [xsi].pHistory == NULL
    mov eax, E_FAIL
    ExitMethod
  .endif
  mov eax, dID
  .if eax == [xsi].dToastID
    OCall xsi.HideLast
  .endif
  OCall xsi.GetTag, dID
  mov hTag, xax
  ICall [xsi].pHistory::IWtToastHistory.RemoveGroupedTagWithId, hTag, [xsi].hGroup, [xsi].hAppID
  mov ebx, eax
  invoke WindowsDeleteString, hTag
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     WinToast.RemoveAll
; Purpose:    Remove all toasts of this application, also those of earlier sessions.
; Arguments:  None.
; Return:     eax = HRESULT.

Method WinToast.RemoveAll, uses xsi
  SetObject xsi
  .if [xsi].pHistory == NULL
    mov eax, E_FAIL
    ExitMethod
  .endif
  OCall xsi.HideLast
  ICall [xsi].pHistory::IWtToastHistory.ClearWithId, [xsi].hAppID
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     WinToast.SetImage
; Purpose:    Set the image of the next toast.
; Arguments:  Arg1: -> Full path of the image file. NULL = no image.
;             Arg2: WTI_xxx.
; Return:     Nothing.

Method WinToast.SetImage, uses xsi, pFile:PSTRINGW, dPosition:DWORD
  SetObject xsi
  OCall [xsi].Image::WinToastXml.Clear
  .if pFile != NULL
    OCall [xsi].Image::WinToastXml.Add, $OfsCStrW("[image src='"), WTX_MARKUP
    OCall [xsi].Image::WinToastXml.Add, pFile, WTX_ESCAPED
    .if dPosition == WTI_LOGO
      OCall [xsi].Image::WinToastXml.Add, $OfsCStrW("' placement='appLogoOverride"), WTX_PLAIN
    .elseif dPosition == WTI_HERO
      OCall [xsi].Image::WinToastXml.Add, $OfsCStrW("' placement='hero"), WTX_PLAIN
    .endif
    OCall [xsi].Image::WinToastXml.Add, $OfsCStrW("'/]"), WTX_MARKUP
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     WinToast.Show
; Purpose:    Show a toast with the current buttons, image and flags.
; Arguments:  Arg1: -> Title.
;             Arg2: -> Text or NULL.
;             Arg3: -> Argument for a click on the toast (WINTOAST_EVENT.cArgs) or NULL.
; Return:     eax = HRESULT. dToastID identifies the toast.

Method WinToast.Show, uses xbx xsi, pTitle:PSTRINGW, pText:PSTRINGW, pArgument:PSTRINGW
  local Xml:$Obj(WinToastXml)

  SetObject xsi
  New Xml::WinToastXml
  OCall Xml::WinToastXml.Init, NULL
  OCall Xml::WinToastXml.Add, $OfsCStrW("[toast launch='"), WTX_MARKUP
  OCall Xml::WinToastXml.Add, pArgument, WTX_ESCAPED
  .ifBitSet [xsi].dFlags, WTF_LONG
    OCall Xml::WinToastXml.Add, $OfsCStrW("' duration='long"), WTX_PLAIN
  .endif
  .ifBitSet [xsi].dFlags, WTF_REMINDER
    OCall Xml::WinToastXml.Add, $OfsCStrW("' scenario='reminder"), WTX_PLAIN
  .endif
  OCall Xml::WinToastXml.Add, $OfsCStrW("'][visual][binding template='ToastGeneric'][text]"), WTX_MARKUP
  OCall Xml::WinToastXml.Add, pTitle, WTX_ESCAPED
  OCall Xml::WinToastXml.Add, $OfsCStrW("[/text]"), WTX_MARKUP
  .if pText != NULL
    OCall Xml::WinToastXml.Add, $OfsCStrW("[text]"), WTX_MARKUP
    OCall Xml::WinToastXml.Add, pText, WTX_ESCAPED
    OCall Xml::WinToastXml.Add, $OfsCStrW("[/text]"), WTX_MARKUP
  .endif
  OCall Xml::WinToastXml.Add, [xsi].Image.pText, WTX_PLAIN
  OCall Xml::WinToastXml.Add, $OfsCStrW("[/binding][/visual]"), WTX_MARKUP
  .if [xsi].Actions.dChars != 0
    OCall Xml::WinToastXml.Add, $OfsCStrW("[actions]"), WTX_MARKUP
    OCall Xml::WinToastXml.Add, [xsi].Actions.pText, WTX_PLAIN
    OCall Xml::WinToastXml.Add, $OfsCStrW("[/actions]"), WTX_MARKUP
  .endif
  .ifBitSet [xsi].dFlags, WTF_SILENT
    OCall Xml::WinToastXml.Add, $OfsCStrW("[audio silent='true'/]"), WTX_MARKUP
  .endif
  OCall Xml::WinToastXml.Add, $OfsCStrW("[/toast]"), WTX_MARKUP

  mov ebx, Xml.dError
  or ebx, [xsi].Image.dError
  or ebx, [xsi].Actions.dError
  .if ebx == S_OK
    OCall xsi.ShowXml, Xml.pText
    mov ebx, eax
  .endif
  OCall [xsi].Image::WinToastXml.Clear
  OCall [xsi].Actions::WinToastXml.Clear
  OCall Xml::WinToastXml.Done
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     WinToast.ShowXml
; Purpose:    Show a toast that is described by an own XML text (toast schema of Microsoft).
; Arguments:  Arg1: -> XML text.
; Return:     eax = HRESULT. dToastID identifies the toast.

Method WinToast.ShowXml, uses xbx xsi, pXml:PSTRINGW
  local hText:POINTER, pDoc:POINTER, pDocIO:POINTER, pXmlDoc:POINTER, pToast:POINTER, pToast2:POINTER

  SetObject xsi
  .if [xsi].dInitResult != S_OK
    mov eax, [xsi].dInitResult
    ExitMethod
  .endif
  m2z pDoc
  m2z pDocIO
  m2z pXmlDoc
  m2z pToast
  m2z pToast2
  inc [xsi].dToastID

  ;Create the XML document
  mov hText, $invoke(WT_NewHString, $OfsCStrW("Windows.Data.Xml.Dom.XmlDocument"))
  invoke RoActivateInstance, hText, addr pDoc
  mov ebx, eax
  invoke WindowsDeleteString, hText
  .if SUCCEEDED(ebx)
    ICall pDoc::IUnknown.QueryInterface, offset IID_IWtXmlDocumentIO, addr pDocIO
    mov ebx, eax
  .endif
  .if SUCCEEDED(ebx)
    mov hText, $invoke(WT_NewHString, pXml)
    ICall pDocIO::IWtXmlDocumentIO.LoadXml, hText
    mov ebx, eax
    invoke WindowsDeleteString, hText
  .endif
  .if SUCCEEDED(ebx)
    ICall pDoc::IUnknown.QueryInterface, offset IID_IWtXmlDocument, addr pXmlDoc
    mov ebx, eax
  .endif

  ;Create the toast
  .if SUCCEEDED(ebx)
    ICall [xsi].pFactory::IWtToastFactory.CreateToastNotification, pXmlDoc, addr pToast
    mov ebx, eax
  .endif
  .if SUCCEEDED(ebx)
    ICall pToast::IUnknown.QueryInterface, offset IID_IWtToast2, addr pToast2
    mov ebx, eax
  .endif
  .if SUCCEEDED(ebx)
    OCall xsi.GetTag, [xsi].dToastID
    mov hText, xax
    ICall pToast2::IWtToast2.put_Tag, hText
    mov ebx, eax
    invoke WindowsDeleteString, hText
  .endif
  .if SUCCEEDED(ebx)
    ICall pToast2::IWtToast2.put_Group, [xsi].hGroup
    mov ebx, eax
  .endif

  ;Connect the events
  .if SUCCEEDED(ebx) && [xsi].hWnd != 0
    OCall xsi.AddHandler, pToast, WTE_ACTIVATED
    mov ebx, eax
    .if SUCCEEDED(ebx)
      OCall xsi.AddHandler, pToast, WTE_DISMISSED
      mov ebx, eax
    .endif
    .if SUCCEEDED(ebx)
      OCall xsi.AddHandler, pToast, WTE_FAILED
      mov ebx, eax
    .endif
  .endif

  .if SUCCEEDED(ebx)
    ICall [xsi].pNotifier::IWtToastNotifier.Show, pToast
    mov ebx, eax
  .endif
  .if SUCCEEDED(ebx)
    SAFE_RELEASE [xsi].pLastToast
    m2m [xsi].pLastToast, pToast, xax                   ;Keep this reference
    m2z pToast
  .endif

  SAFE_RELEASE pToast2
  SAFE_RELEASE pToast
  SAFE_RELEASE pXmlDoc
  SAFE_RELEASE pDocIO
  SAFE_RELEASE pDoc
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     WinToast.Unregister
; Purpose:    Remove the toasts and the registration of the AppUserModelID.
; Arguments:  None.
; Return:     eax = HRESULT.
; Note:       The key is deleted only if it has no subkeys.

Method WinToast.Unregister, uses xsi
  local cPath[WT_REGPATH_MAX]:CHRW

  SetObject xsi
  .if [xsi].pAppID == NULL
    mov eax, E_INVALIDARG
    ExitMethod
  .endif
  OCall xsi.RemoveAll
  OCall xsi.GetRegPath, addr cPath
  invoke RegDeleteKeyW, HKEY_CURRENT_USER, addr cPath
  .if eax != ERROR_SUCCESS
    and eax, 0FFFFh
    or eax, 80070000h                                   ;HRESULT_FROM_WIN32
  .endif
MethodEnd

endif
