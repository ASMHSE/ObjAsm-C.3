; ==================================================================================================
; Title:      InputUEFI.inc
; Author:     ObjAsm Team
; Version:    C.1.0
; Purpose:    ObjAsm support for the keyboard and the mouse in UEFI applications.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             - The input devices can only be used before ExitUefiBoot is called.
; ==================================================================================================


MOUSE_BUTTON_LEFT     equ   BIT00
MOUSE_BUTTON_RIGHT    equ   BIT01

; --------------------------------------------------------------------------------------------------
; Object:     InputUEFI
; Purpose:    Read keys with the state of Shift, Ctrl, Alt, etc. and track the mouse position.

Object InputUEFI, , Primer
  RedefineMethod    Init,           POINTER             ;-> Owner object
  VirtualMethod     HasMouse
  VirtualMethod     ReadKey,        POINTER             ;-> EFI_KEY_DATA
  VirtualMethod     ReadMouse
  VirtualMethod     SetMouseArea,   DWORD, DWORD        ;Width, height
  VirtualMethod     SetMousePos,    SDWORD, SDWORD      ;X, Y
  VirtualMethod     WaitKey,        POINTER, DWORD      ;-> EFI_KEY_DATA, timeout in ms

  Private
  VirtualMethod     MoveAxis,       SDWORD, QWORD, POINTER, POINTER, DWORD

  DefineVariable    pInputEx,       POINTER,    NULL    ;-> Extended keyboard protocol or NULL
  DefineVariable    pPointer,       POINTER,    NULL    ;-> Mouse protocol or NULL
  DefineVariable    sdMouseX,       SDWORD,     0       ;Mouse position in pixels
  DefineVariable    sdMouseY,       SDWORD,     0
  DefineVariable    sdWheel,        SDWORD,     0       ;Wheel movement of the last ReadMouse
  DefineVariable    dButtons,       DWORD,      0       ;MOUSE_BUTTON_xxx
  DefineVariable    dSpeed,         DWORD,      8       ;Pixels per mm
  DefineVariable    dAreaX,         DWORD,      800     ;The position is limited to this area
  DefineVariable    dAreaY,         DWORD,      600
  DefineVariable    sqRestX,        SQWORD,     0       ;Movement not yet shown, less than a pixel
  DefineVariable    sqRestY,        SQWORD,     0
ObjectEnd


; ==================================================================================================

if IMPLEMENT

; --------------------------------------------------------------------------------------------------
; Method:     InputUEFI.HasMouse
; Purpose:    Check if the firmware has a mouse protocol.
; Arguments:  None.
; Return:     eax = TRUE or FALSE.
; Note:       Most firmwares always report a mouse at the console, even if none is connected.

Method InputUEFI.HasMouse
  SetObject xcx
  xor eax, eax
  .if [xcx].pPointer != NULL
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     InputUEFI.Init
; Purpose:    Locate the input devices.
; Arguments:  Arg1: -> Owner object.
; Return:     xax = EFI_SUCCESS. Without extended keyboard support the simple protocol is used.

Method InputUEFI.Init, uses xbx xdi xsi, pOwner:POINTER
  SetObject xsi
  ACall xsi.Init, pOwner
  mov [xsi].pInputEx, NULL
  mov [xsi].pPointer, NULL
  mov xbx, pBootServices
  mov xcx, pSystemTable
  mov xdi, [xcx].EFI_SYSTEM_TABLE.ConsoleInHandle

  mov xax, EFI_NOT_FOUND
  .if xdi != NULL                                       ;All devices of the console together
    invoke [xbx].EFI_BOOT_SERVICES.HandleProtocol, xdi, addr EFI_SIMPLE_TEXT_INPUT_EX_PROTOCOL_GUID, addr [xsi].pInputEx
  .endif
  .if xax != EFI_SUCCESS
    mov [xsi].pInputEx, NULL
  .endif

  mov xax, EFI_NOT_FOUND
  .if xdi != NULL
    invoke [xbx].EFI_BOOT_SERVICES.HandleProtocol, xdi, addr EFI_SIMPLE_POINTER_PROTOCOL_GUID, addr [xsi].pPointer
  .endif
  .if xax != EFI_SUCCESS
    invoke [xbx].EFI_BOOT_SERVICES.LocateProtocol, addr EFI_SIMPLE_POINTER_PROTOCOL_GUID, NULL, addr [xsi].pPointer
  .endif
  .if xax == EFI_SUCCESS
    mov xcx, [xsi].pPointer
    invoke [xcx].EFI_SIMPLE_POINTER_PROTOCOL.Reset, xcx, FALSE
  .else
    mov [xsi].pPointer, NULL
  .endif
  xor eax, eax                                          ;EFI_SUCCESS
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     InputUEFI.MoveAxis
; Purpose:    Convert a mouse movement to pixels and move the position of one axis.
; Arguments:  Arg1: Movement in counts.
;             Arg2: Resolution of the mouse in counts/mm.
;             Arg3: -> Position (SDWORD).
;             Arg4: -> Rest of the last conversion (SQWORD).
;             Arg5: Size of the area in pixels.
; Return:     Nothing.

Method InputUEFI.MoveAxis, uses xbx xsi, sdMove:SDWORD, qResolution:QWORD, pPosition:POINTER, \
                           pRest:POINTER, dSize:DWORD
  SetObject xsi
  movsxd rax, sdMove
  mov ecx, [xsi].dSpeed
  imul rax, rcx
  mov xbx, pRest
  add rax, [xbx]
  mov rcx, qResolution
  .if rcx == 0
    inc ecx
  .endif
  cqo
  idiv rcx
  mov [xbx], rdx                                        ;Slow movements don't get lost
  mov xbx, pPosition
  add eax, [xbx]
  .if SIGN?
    xor eax, eax
  .endif
  mov ecx, dSize
  .if ecx != 0 && eax >= ecx
    lea eax, [ecx - 1]
  .endif
  mov [xbx], eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     InputUEFI.ReadKey
; Purpose:    Read a key without waiting.
; Arguments:  Arg1: -> EFI_KEY_DATA. Key.ScanCode = SCAN_xxx, Key.UnicodeChar = character,
;                   KeyState = Shift, Ctrl, Alt, etc., see EFI_xxx_PRESSED.
; Return:     xax = EFI status, EFI_NOT_READY if no key was pressed.

Method InputUEFI.ReadKey, uses xsi, pKeyData:POINTER
  SetObject xsi
  mov xdx, pKeyData
  mov DWORD ptr [xdx].EFI_KEY_DATA.Key, 0
  mov [xdx].EFI_KEY_DATA.KeyState.KeyShiftState, 0
  mov [xdx].EFI_KEY_DATA.KeyState.KeyToggleState, 0
  mov xcx, [xsi].pInputEx
  .if xcx != NULL
    invoke [xcx].ConInEx.ReadKeyStrokeEx, xcx, pKeyData
  .else
    mov xcx, pConsoleIn
    invoke [xcx].ConIn.ReadKeyStroke, xcx, pKeyData     ;EFI_INPUT_KEY is the first member
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     InputUEFI.ReadMouse
; Purpose:    Read the mouse without waiting and update sdMouseX, sdMouseY, sdWheel and dButtons.
; Arguments:  None.
; Return:     xax = EFI status, EFI_NOT_READY if nothing has changed.

Method InputUEFI.ReadMouse, uses xbx xsi
  local State:EFI_SIMPLE_POINTER_STATE

  SetObject xsi
  mov [xsi].sdWheel, 0
  mov xax, EFI_UNSUPPORTED
  mov xcx, [xsi].pPointer
  .if xcx != NULL
    invoke [xcx].EFI_SIMPLE_POINTER_PROTOCOL.GetState, xcx, addr State
    .if xax == EFI_SUCCESS
      mov xcx, [xsi].pPointer
      mov xbx, [xcx].EFI_SIMPLE_POINTER_PROTOCOL.Mode
      OCall xsi.MoveAxis, State.RelativeMovementX, [xbx].EFI_SIMPLE_POINTER_MODE.ResolutionX, \
                          addr [xsi].sdMouseX, addr [xsi].sqRestX, [xsi].dAreaX
      OCall xsi.MoveAxis, State.RelativeMovementY, [xbx].EFI_SIMPLE_POINTER_MODE.ResolutionY, \
                          addr [xsi].sdMouseY, addr [xsi].sqRestY, [xsi].dAreaY
      m2m [xsi].sdWheel, State.RelativeMovementZ, eax
      xor eax, eax
      .if State.LeftButton != FALSE
        or eax, MOUSE_BUTTON_LEFT
      .endif
      .if State.RightButton != FALSE
        or eax, MOUSE_BUTTON_RIGHT
      .endif
      mov [xsi].dButtons, eax
      xor eax, eax                                      ;EFI_SUCCESS
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     InputUEFI.SetMouseArea
; Purpose:    Set the area the mouse can move in, usually the size of the screen.
; Arguments:  Arg1: Width in pixels.
;             Arg2: Height in pixels.
; Return:     Nothing.

Method InputUEFI.SetMouseArea, , dSizeX:DWORD, dSizeY:DWORD
  SetObject xcx
  m2m [xcx].dAreaX, dSizeX, eax
  m2m [xcx].dAreaY, dSizeY, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     InputUEFI.SetMousePos
; Purpose:    Set the mouse position.
; Arguments:  Arg1: X position.
;             Arg2: Y position.
; Return:     Nothing.

Method InputUEFI.SetMousePos, , sdPosX:SDWORD, sdPosY:SDWORD
  SetObject xcx
  m2m [xcx].sdMouseX, sdPosX, eax
  m2m [xcx].sdMouseY, sdPosY, eax
  mov [xcx].sqRestX, 0
  mov [xcx].sqRestY, 0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     InputUEFI.WaitKey
; Purpose:    Wait until a key is pressed.
; Arguments:  Arg1: -> EFI_KEY_DATA, see ReadKey.
;             Arg2: Timeout in ms, -1 = no timeout.
; Return:     xax = EFI status, EFI_TIMEOUT if no key was pressed in time.

Method InputUEFI.WaitKey, uses xbx xdi xsi, pKeyData:POINTER, dTimeout:DWORD
  SetObject xsi
  mov xdi, pBootServices
  mov ebx, dTimeout
  .while TRUE
    OCall xsi.ReadKey, pKeyData
    mov xcx, EFI_NOT_READY
    .break .if xax != xcx
    .if ebx != -1
      mov xax, EFI_TIMEOUT
      .break .if ebx == 0
      dec ebx
    .endif
    invoke [xdi].EFI_BOOT_SERVICES.Stall, 1000          ;1 ms
  .endw
MethodEnd

endif
