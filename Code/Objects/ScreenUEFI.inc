; ==================================================================================================
; Title:      ScreenUEFI.inc
; Author:     ObjAsm Team
; Version:    C.1.0
; Purpose:    ObjAsm support for the UEFI Graphics Output Protocol: mode selection and screen output.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             - Pixel buffers always contain 32 bit pixels 00RRGGBBh. Present converts them to the
;               format of the screen.
;             - After ExitUefiBoot only Present can be used, and only if IsDirect returns TRUE.
; ==================================================================================================


SCREEN_FORMAT_BGR     equ   0                           ;Same as the pixel buffer
SCREEN_FORMAT_RGB     equ   1                           ;Red and blue are swapped
SCREEN_FORMAT_MASK    equ   2                           ;Bit masks, 32 bits per pixel
SCREEN_FORMAT_BLT     equ   3                           ;No usable frame buffer => use Blt

; --------------------------------------------------------------------------------------------------
; Object:     ScreenUEFI
; Purpose:    Select a graphic mode and copy pixel buffers to the screen.

Object ScreenUEFI, , Primer
  RedefineMethod    Init,           POINTER             ;-> Owner object
  VirtualMethod     FindMode,       DWORD, DWORD        ;Width, height
  VirtualMethod     GetModeCount
  VirtualMethod     GetModeInfo,    DWORD, POINTER      ;Mode, -> EFI_GRAPHICS_OUTPUT_MODE_INFORMATION
  VirtualMethod     IsDirect
  VirtualMethod     Present,        POINTER, XWORD, DWORD, DWORD, DWORD, DWORD
  VirtualMethod     PrintModes
  VirtualMethod     SetMode,        DWORD               ;Mode
  VirtualMethod     SetResolution,  DWORD, DWORD        ;Width, height

  Private
  VirtualMethod     Update

  DefineVariable    pGop,           POINTER,    NULL    ;-> EFI_GRAPHICS_OUTPUT_PROTOCOL
  DefineVariable    pFrame,         POINTER,    NULL    ;-> Frame buffer or NULL
  DefineVariable    xDelta,         XWORD,      0       ;Length of a screen line in BYTEs
  DefineVariable    dMode,          DWORD,      0       ;Current mode
  DefineVariable    dWidth,         DWORD,      0       ;Visible size in pixels
  DefineVariable    dHeight,        DWORD,      0
  DefineVariable    dFormat,        DWORD,      SCREEN_FORMAT_BLT
  DefineVariable    dMaskR,         DWORD,      0       ;Only for SCREEN_FORMAT_MASK
  DefineVariable    dMaskG,         DWORD,      0
  DefineVariable    dMaskB,         DWORD,      0
ObjectEnd


; ==================================================================================================

if IMPLEMENT

; --------------------------------------------------------------------------------------------------
; Method:     ScreenUEFI.FindMode
; Purpose:    Search the mode with the given resolution.
; Arguments:  Arg1: Width in pixels.
;             Arg2: Height in pixels.
; Return:     eax = Mode number or -1 if not found.

Method ScreenUEFI.FindMode, uses xbx xdi xsi, dSizeX:DWORD, dSizeY:DWORD
  local ModeInfo:EFI_GRAPHICS_OUTPUT_MODE_INFORMATION

  SetObject xsi
  OCall xsi.GetModeCount
  mov edi, eax
  xor ebx, ebx
  .while ebx < edi
    OCall xsi.GetModeInfo, ebx, addr ModeInfo
    .if xax == EFI_SUCCESS
      mov eax, ModeInfo.HorizontalResolution
      mov ecx, ModeInfo.VerticalResolution
      .break .if eax == dSizeX && ecx == dSizeY
    .endif
    inc ebx
  .endw
  .if ebx >= edi
    mov ebx, -1
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ScreenUEFI.GetModeCount
; Purpose:    Return the number of graphic modes.
; Arguments:  None.
; Return:     eax = Number of modes, 0 if there is no graphic screen.

Method ScreenUEFI.GetModeCount
  SetObject xdx
  xor eax, eax
  mov xcx, [xdx].pGop
  .if xcx != NULL
    mov xcx, [xcx].EFI_GRAPHICS_OUTPUT_PROTOCOL.Mode
    mov eax, [xcx].EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE.MaxMode
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ScreenUEFI.GetModeInfo
; Purpose:    Return the properties of a graphic mode.
; Arguments:  Arg1: Mode number (0 .. GetModeCount - 1).
;             Arg2: -> EFI_GRAPHICS_OUTPUT_MODE_INFORMATION.
; Return:     xax = EFI status.

Method ScreenUEFI.GetModeInfo, uses xbx xdi xsi, dModeNum:DWORD, pModeInfo:POINTER
  local xInfoSize:XWORD, pInfo:POINTER

  SetObject xsi
  mov xax, EFI_UNSUPPORTED
  mov xcx, [xsi].pGop
  .if xcx != NULL
    mov pInfo, NULL
    invoke [xcx].EFI_GRAPHICS_OUTPUT_PROTOCOL.QueryMode, xcx, dModeNum, addr xInfoSize, addr pInfo
    .if xax == EFI_SUCCESS
      mov xsi, pInfo
      mov xdi, pModeInfo
      mov ecx, sizeof(EFI_GRAPHICS_OUTPUT_MODE_INFORMATION)
      cld
      rep movsb
      mov xbx, pBootServices
      invoke [xbx].EFI_BOOT_SERVICES.FreePool, pInfo    ;Allocated by the firmware
      xor eax, eax                                      ;EFI_SUCCESS
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ScreenUEFI.Init
; Purpose:    Locate the graphic screen. The current mode is not changed.
; Arguments:  Arg1: -> Owner object.
; Return:     xax = EFI status.

Method ScreenUEFI.Init, uses xbx xsi, pOwner:POINTER
  SetObject xsi
  ACall xsi.Init, pOwner
  mov [xsi].pGop, NULL
  mov xbx, pBootServices
  ;Prefer the screen of the firmware console
  mov xcx, pSystemTable
  mov xdx, [xcx].EFI_SYSTEM_TABLE.ConsoleOutHandle
  mov xax, EFI_NOT_FOUND
  .if xdx != NULL
    invoke [xbx].EFI_BOOT_SERVICES.HandleProtocol, xdx, addr EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID, addr [xsi].pGop
  .endif
  .if xax != EFI_SUCCESS
    invoke [xbx].EFI_BOOT_SERVICES.LocateProtocol, addr EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID, NULL, addr [xsi].pGop
  .endif
  .if xax == EFI_SUCCESS
    OCall xsi.Update
    xor eax, eax                                        ;EFI_SUCCESS
  .else
    mov [xsi].pGop, NULL
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ScreenUEFI.IsDirect
; Purpose:    Check if the screen can be written without the firmware.
; Arguments:  None.
; Return:     eax = TRUE if Present also works after ExitUefiBoot, otherwise FALSE.

Method ScreenUEFI.IsDirect
  SetObject xcx
  xor eax, eax
  .if [xcx].pFrame != NULL && [xcx].dFormat != SCREEN_FORMAT_BLT
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ScreenUEFI.Present
; Purpose:    Copy a rectangle of a pixel buffer to the same position of the screen.
; Arguments:  Arg1: -> Pixel buffer.
;             Arg2: Length of a buffer line in BYTEs.
;             Arg3: Left position of the rectangle in pixels.
;             Arg4: Top position.
;             Arg5: Width.
;             Arg6: Height.
; Return:     xax = EFI status.
; Note:       The rectangle is limited to the size of the screen.

Method ScreenUEFI.Present, uses xbx xdi xsi, pBuffer:POINTER, xBufDelta:XWORD, \
                           dPosX:DWORD, dPosY:DWORD, dSizeX:DWORD, dSizeY:DWORD
  local pSrc:POINTER, pDst:POINTER, dFmt:DWORD, dMskR:DWORD, dMskG:DWORD, dMskB:DWORD, dPixels:DWORD
  local xPosX:XWORD, xPosY:XWORD, xSizeX:XWORD, xSizeY:XWORD, xScrDelta:XWORD

  SetObject xsi

  ;Limit the rectangle
  mov eax, [xsi].dWidth
  sub eax, dPosX
  .if CARRY?
    xor eax, eax
  .endif
  .if dSizeX > eax
    mov dSizeX, eax
  .endif
  mov eax, [xsi].dHeight
  sub eax, dPosY
  .if CARRY?
    xor eax, eax
  .endif
  .if dSizeY > eax
    mov dSizeY, eax
  .endif

  .if dSizeX == 0 || dSizeY == 0
    xor eax, eax                                        ;Nothing to do
  .elseif [xsi].dFormat == SCREEN_FORMAT_BLT || [xsi].pFrame == NULL
    mov xax, EFI_UNSUPPORTED
    .if pBootServices != NULL && [xsi].pGop != NULL     ;Blt is a boot service
      mov ecx, dPosX
      mov xPosX, xcx
      mov ecx, dPosY
      mov xPosY, xcx
      mov ecx, dSizeX
      mov xSizeX, xcx
      mov ecx, dSizeY
      mov xSizeY, xcx
      mov xcx, [xsi].pGop
      invoke [xcx].EFI_GRAPHICS_OUTPUT_PROTOCOL.Blt, xcx, pBuffer, BLT_OP_EfiBltBufferToVideo, \
                                                     xPosX, xPosY, xPosX, xPosY, xSizeX, xSizeY, xBufDelta
    .endif
  .else
    ;pSrc = pBuffer + dPosY*xBufDelta + dPosX*4
    mov eax, dPosY
    mul xBufDelta
    add xax, pBuffer
    mov ecx, dPosX
    lea xax, [xax + sizeof(DWORD)*xcx]
    mov pSrc, xax
    ;pDst = pFrame + dPosY*xDelta + dPosX*4
    mov eax, dPosY
    mul [xsi].xDelta
    add xax, [xsi].pFrame
    mov ecx, dPosX
    lea xax, [xax + sizeof(DWORD)*xcx]
    mov pDst, xax
    m2m dFmt, [xsi].dFormat, eax
    m2m dMskR, [xsi].dMaskR, eax
    m2m dMskG, [xsi].dMaskG, eax
    m2m dMskB, [xsi].dMaskB, eax
    m2m xScrDelta, [xsi].xDelta, xax

    cld
    .repeat
      mov xsi, pSrc
      mov xdi, pDst
      mov ecx, dSizeX
      .if dFmt == SCREEN_FORMAT_BGR
        rep movsd
      .elseif dFmt == SCREEN_FORMAT_RGB
        .repeat
          lodsd
          bswap eax                                     ;00RRGGBB => BBGGRR00
          shr eax, 8                                    ;=> 00BBGGRR
          stosd
          dec ecx
        .until ZERO?
      .else
        m2m dPixels, dSizeX, eax
        .repeat
          xor ebx, ebx
          mov eax, [xsi]
          for Reg:req, <dMskB, dMskG, dMskR>            ;;Lowest BYTE is blue
            mov edx, eax
            shl edx, 24                                 ;;Highest bit of the color => bit 31
            bsr ecx, Reg
            .if !ZERO?
              xor ecx, 31                               ;;ecx = 31 - highest bit of the mask
              shr edx, cl
              and edx, Reg
              or ebx, edx
            .endif
            shr eax, 8
          endm
          mov [xdi], ebx
          add xsi, sizeof(DWORD)
          add xdi, sizeof(DWORD)
          dec dPixels
        .until ZERO?
      .endif
      mov xax, xBufDelta
      add pSrc, xax
      mov xax, xScrDelta
      add pDst, xax
      dec dSizeY
    .until ZERO?
    xor eax, eax                                        ;EFI_SUCCESS
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ScreenUEFI.PrintModes
; Purpose:    Print a list of all graphic modes on the firmware console. "*" is the current mode.
; Arguments:  None.
; Return:     Nothing.

Method ScreenUEFI.PrintModes, uses xbx xdi xsi
  local ModeInfo:EFI_GRAPHICS_OUTPUT_MODE_INFORMATION, xSizeX:XWORD, xSizeY:XWORD, xLine:XWORD

  SetObject xsi
  OCall xsi.GetModeCount
  mov edi, eax
  xor ebx, ebx
  .while ebx < edi
    OCall xsi.GetModeInfo, ebx, addr ModeInfo
    .if xax == EFI_SUCCESS
      mov eax, ModeInfo.HorizontalResolution
      mov xSizeX, xax
      mov eax, ModeInfo.VerticalResolution
      mov xSizeY, xax
      mov eax, ModeInfo.PixelsPerScanLine
      mov xLine, xax
      .if ebx == [xsi].dMode
        Print "* "
      .else
        Print "  "
      .endif
      Print "Mode %d: %d x %d, line = %d pixels, format = ", xbx, xSizeX, xSizeY, xLine
      .if ModeInfo.PixelFormat == EFI_PIX_FMT_PixelBlueGreenRedReserved8BitPerColor
        PrintLn "BGR"
      .elseif ModeInfo.PixelFormat == EFI_PIX_FMT_PixelRedGreenBlueReserved8BitPerColor
        PrintLn "RGB"
      .elseif ModeInfo.PixelFormat == EFI_PIX_FMT_PixelBitMask
        PrintLn "bit masks"
      .else
        PrintLn "Blt only"
      .endif
    .endif
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ScreenUEFI.SetMode
; Purpose:    Switch to another graphic mode. The firmware clears the screen.
; Arguments:  Arg1: Mode number (0 .. GetModeCount - 1).
; Return:     xax = EFI status.

Method ScreenUEFI.SetMode, uses xbx xsi, dModeNum:DWORD
  SetObject xsi
  mov xax, EFI_UNSUPPORTED
  mov xcx, [xsi].pGop
  .if xcx != NULL
    invoke [xcx].EFI_GRAPHICS_OUTPUT_PROTOCOL.SetMode, xcx, dModeNum
    mov xbx, xax
    OCall xsi.Update
    mov xax, xbx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ScreenUEFI.SetResolution
; Purpose:    Switch to the graphic mode with the given resolution.
; Arguments:  Arg1: Width in pixels.
;             Arg2: Height in pixels.
; Return:     xax = EFI status, EFI_NOT_FOUND if there is no such mode.

Method ScreenUEFI.SetResolution, uses xsi, dSizeX:DWORD, dSizeY:DWORD
  SetObject xsi
  OCall xsi.FindMode, dSizeX, dSizeY
  .if eax == -1
    mov xax, EFI_NOT_FOUND
  .elseif eax == [xsi].dMode
    xor eax, eax                                        ;EFI_SUCCESS
  .else
    OCall xsi.SetMode, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ScreenUEFI.Update
; Purpose:    Read the properties of the current mode.
; Arguments:  None.
; Return:     Nothing.

Method ScreenUEFI.Update, uses xbx xsi
  SetObject xsi
  mov xcx, [xsi].pGop
  mov xbx, [xcx].EFI_GRAPHICS_OUTPUT_PROTOCOL.Mode
  m2m [xsi].dMode, [xbx].EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE.Mode, eax
  m2m [xsi].pFrame, [xbx].EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE.FrameBufferBase, xax
  mov xbx, [xbx].EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE.Info
  m2m [xsi].dWidth, [xbx].EFI_GRAPHICS_OUTPUT_MODE_INFORMATION.HorizontalResolution, eax
  m2m [xsi].dHeight, [xbx].EFI_GRAPHICS_OUTPUT_MODE_INFORMATION.VerticalResolution, eax
  mov eax, [xbx].EFI_GRAPHICS_OUTPUT_MODE_INFORMATION.PixelsPerScanLine
  shl xax, 2
  mov [xsi].xDelta, xax
  m2m [xsi].dMaskR, [xbx].EFI_GRAPHICS_OUTPUT_MODE_INFORMATION.PixelInformation.RedMask, eax
  m2m [xsi].dMaskG, [xbx].EFI_GRAPHICS_OUTPUT_MODE_INFORMATION.PixelInformation.GreenMask, eax
  m2m [xsi].dMaskB, [xbx].EFI_GRAPHICS_OUTPUT_MODE_INFORMATION.PixelInformation.BlueMask, eax

  mov ecx, SCREEN_FORMAT_BLT
  mov eax, [xbx].EFI_GRAPHICS_OUTPUT_MODE_INFORMATION.PixelFormat
  .if eax == EFI_PIX_FMT_PixelBlueGreenRedReserved8BitPerColor
    mov ecx, SCREEN_FORMAT_BGR
  .elseif eax == EFI_PIX_FMT_PixelRedGreenBlueReserved8BitPerColor
    mov ecx, SCREEN_FORMAT_RGB
  .elseif eax == EFI_PIX_FMT_PixelBitMask
    ;The highest bit of all masks defines the pixel size. Other sizes than 32 bits => Blt
    mov eax, [xsi].dMaskR
    or eax, [xsi].dMaskG
    or eax, [xsi].dMaskB
    or eax, [xbx].EFI_GRAPHICS_OUTPUT_MODE_INFORMATION.PixelInformation.ReservedMask
    .if eax > 0FFFFFFh
      mov ecx, SCREEN_FORMAT_MASK
    .endif
  .endif
  mov [xsi].dFormat, ecx
MethodEnd

endif
