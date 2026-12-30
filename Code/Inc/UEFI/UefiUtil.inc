; ==================================================================================================
; Title:      UefiUtil.inc
; Authors:    Héctor S. Enrique
; Version:    C.1.0
; Purpose:    ObjAsm support of basic UEFI handling macros and procedures.
; Notes:      Version C.1.0, Héctor S. Enrique
;               - Initial release.
; ==================================================================================================


PrintC macro FormatText, Args:VARARG
  Mensaje textequ <>
  porc = 0
  CambioActivado = 0
  CambiaColor = 0

  forc Char, <&FormatText>
    tk_1 instr 1, <%>, <&Char>
    if tk_1 eq 1
      porc = 1
    else
      if porc eq 0
        Mensaje catstr Mensaje, <&Char>
      elseif porc eq 2
        if CambiaColor eq 0
          Mensaje catstr Mensaje, <%>, LastChar, <&Char>
        endif
        porc = 0
      elseif porc eq 1
        CambiaColor = 0
        LastChar textequ <&Char>
        ifidn LastChar, <N>
          CambiaColor = 1
          NewUefiColor = EFI_LIGHTGRAY
        endif
        ifidn LastChar, <H>
          CambiaColor = 1
          NewUefiColor = EFI_WHITE
        endif
        ifidn LastChar, <E>
          CambiaColor = 1
          NewUefiColor = EFI_RED
        endif
        ifidn LastChar, <A>
          CambiaColor = 1
          NewUefiColor = EFI_YELLOW
        endif
        ifidn LastChar, <B>
          CambiaColor = 1
          NewUefiColor = EFI_BLUE
        endif
        ifidn LastChar, <V>
          CambiaColor = 1
          NewUefiColor = EFI_GREEN
        endif
        porc = 2
        if (CambioActivado eq 0) AND (CambiaColor eq 1)
          CambioActivado = 1
        endif
      endif
    endif
  endm
  if porc eq 2
    if CambiaColor eq 0
      Mensaje catstr Mensaje, <%>, LastChar, <&Char>
    endif
  endif
  if CambioActivado eq 1
    mov rax, pConsoleOut                                     ;Colors change
    % invoke [rax].ConOut.SetAttribute, pConsoleOut, NewUefiColor
  endif
% PrintLn @CatStr(Mensaje, <,>, <Args>)
  if CambioActivado eq 1
    mov rax, pConsoleOut                                     ;Colors change
    % invoke [rax].ConOut.SetAttribute, pConsoleOut, 07h
  endif
endm


Print macro FormatText, Args:VARARG
  ifndef UEFI_Print_Message
    UEFI_Print_Message = 0
  else
    UEFI_Print_Message = UEFI_Print_Message + 1
  endif
  ifndef UEFI_Print_OutBBuffer
    .data?
    UEFI_Print_OutBBuffer CHR 1024 dup (?)
    UEFI_Print_AuxBBuffer CHR   32 dup (?)

    .const
    CStr UEFI_Error_0, "EFI_SUCCESS"
    CStr UEFI_Error_1, "EFI_LOAD_ERROR"
    CStr UEFI_Error_2, "EFI_INVALID_PARAMETER"
    CStr UEFI_Error_3, "EFI_UNSUPPORTED"
    CStr UEFI_Error_4, "EFI_BAD_BUFFER_SIZE"
    CStr UEFI_Error_5, "EFI_BUFFER_TOO_SMALL"
    CStr UEFI_Error_6, "EFI_NOT_READY"
    CStr UEFI_Error_7, "EFI_DEVICE_ERROR"
    CStr UEFI_Error_8, "EFI_WRITE_PROTECTED"
    CStr UEFI_Error_9, "EFI_OUT_OF_RESOURCES"
    CStr UEFI_Error_10, "EFI_VOLUME_CORRUPTED"
    CStr UEFI_Error_11, "EFI_VOLUME_FULL"
    CStr UEFI_Error_12, "EFI_NO_MEDIA"
    CStr UEFI_Error_13, "EFI_MEDIA_CHANGED"
    CStr UEFI_Error_14, "EFI_NOT_FOUND"
    CStr UEFI_Error_15, "EFI_ACCESS_DENIED"
    CStr UEFI_Error_16, "EFI_NO_RESPONSE"
    CStr UEFI_Error_17, "EFI_NO_MAPPING"
    CStr UEFI_Error_18, "EFI_TIMEOUT"
    CStr UEFI_Error_19, "EFI_NOT_STARTED"
    CStr UEFI_Error_20, "EFI_ALREADY_STARTED"
    CStr UEFI_Error_21, "EFI_ABORTED"
    CStr UEFI_Error_22, "EFI_ICMP_ERROR"
    CStr UEFI_Error_23, "EFI_TFTP_ERROR"
    CStr UEFI_Error_24, "EFI_PROTOCOL_ERROR"
    CStr UEFI_Error_25, "EFI_INCOMPATIBLE_VERSION"
    CStr UEFI_Error_26, "EFI_SECURITY_VIOLATION"
    CStr UEFI_Error_27, "EFI_CRC_ERROR"
    CStr UEFI_Error_28, "EFI_END_OF_MEDIA"
    CStr UEFI_Error_29, "Unknown error"
    CStr UEFI_Error_30, "Unknown error"
    CStr UEFI_Error_31, "EFI_END_OF_FILE"
    CStr UEFI_Error_32, "EFI_INVALID_LANGUAGE"
    CStr UEFI_Error_33, "EFI_COMPROMISED_DATA"
    CStr UEFI_Error_34, "EFI_IP_ADDRESS_CONFLICT"
    CStr UEFI_Error_35, "EFI_HTTP_ERROR"

    cuenta = 1
    EFI_ERROR$ dq offset UEFI_Error_0
    repeat 35
      % dq offset @CatStr(<UEFI_Error_>, %cuenta)
      cuenta = cuenta + 1
    endm
  endif

  % .code ??MtdSeg
  mov CHR ptr UEFI_Print_OutBBuffer, 0
  mov CHR ptr UEFI_Print_AuxBBuffer, 0
  cuenta = 0
  for Arg, <Args>
    @CatStr(<argumento_>, %cuenta) textequ <Arg>
    cuenta = cuenta + 1
  endm
  mov CHR ptr UEFI_Print_OutBBuffer, 0

  ArgCounter = 0
  PartialContent textequ <>
  GetType = 0
  ContentOpen = 0

  forc Char, <&FormatText>
    ifidn <&Char>, <%>
      GetType = 1
      if @SizeStr(%PartialContent) gt 0
        invoke StrCat, offset UEFI_Print_OutBBuffer, $OfsCStr(@CatStr(<!">, %PartialContent, <!">))
        PartialContent textequ <>
      endif

    elseif GetType eq 1
      GetType = 0
      ifidn <&Char>, <d>
        invoke uqword2decW, offset UEFI_Print_AuxBBuffer, @CatStr(<argumento_>, %ArgCounter)
        invoke StrCat, offset UEFI_Print_OutBBuffer, offset UEFI_Print_AuxBBuffer
        ArgCounter = ArgCounter + 1
      elseifidn <&Char>, <h>
        invoke qword2hexW, offset UEFI_Print_AuxBBuffer, @CatStr(<argumento_>, %ArgCounter)
        invoke StrCat, offset UEFI_Print_OutBBuffer, offset UEFI_Print_AuxBBuffer
        ArgCounter = ArgCounter + 1
      elseifidn <&Char>, <f>
        fld @CatStr(<argumento_>, %ArgCounter)  
        invoke St0ToStr, offset UEFI_Print_AuxBBuffer, 0, 4, 0
        fstp st
        invoke StrCat, offset UEFI_Print_OutBBuffer, offset UEFI_Print_AuxBBuffer
        ArgCounter = ArgCounter + 1
      elseifidn <&Char>, <r>
        cuento = 1
        %mov rax, @CatStr(<argumento_>, %ArgCounter)
        and rax, 0FFh
        .if rax == 0
          mov rdx, offset @CatStr(<UEFI_Error_>, 0)
        repeat 35
      % .elseif rax == cuento
          mov rdx, offset @CatStr(<UEFI_Error_>, %cuento)
          cuento = cuento + 1
        endm
        .else
          mov rdx, offset UEFI_Error_29                 ;Unknown error
        .endif
        invoke StrCat, offset UEFI_Print_OutBBuffer, rdx
        ArgCounter = ArgCounter + 1
      elseifidn <&Char>, <%>
        invoke StrCatChar, offset UEFI_Print_OutBBuffer, '%'
      else
        %echo Error: unknown argment type <&Char>
        %echo FormatText
        ArgCounter = ArgCounter + 1
      endif 

    elseifidn <&Char>, <">
      if ContentOpen eq 0
        ContentOpen = 1
      else
        ContentOpen = 0
        if @SizeStr(%PartialContent) gt 0
          invoke StrCat, offset UEFI_Print_OutBBuffer, $OfsCStr(@CatStr(<!">, %PartialContent, <!">))
          PartialContent textequ <>
        endif
      endif

    else
      if ContentOpen eq 1
        PartialContent catstr PartialContent, <&Char>
      endif
      
    endif
  endm
  
  mov rcx, pConsoleOut
  invoke [rcx].ConOut.OutputString, rcx, offset UEFI_Print_OutBBuffer
endm


PrintLn macro Args:VARARG
  Print Args
  mov rcx, pConsoleOut
  invoke [rcx].ConOut.OutputString, rcx, offset cCRLF
endm


TimingUEFIInit macro
.data
  TimeUEFI1 EFI_TIME {}
  TimeUEFI2 EFI_TIME {}
  capabilities EFI_TIME_CAPABILITIES {}

  miliseconds REAL8   0.0
  seconds     UINT32  0
  nanoseconds SDWORD  0
  ifndef mil
    mil   REAL8   1000.0
  endif
  millon  REAL8   1000000.0
  timingbuffer CHR 32 dup(0)
  nada    dword   0
  CStr nohay, "no hay nanosegundos", 13, 10

% .code ??MtdSeg
  mov r8, pRuntimeServices
  invoke [r8].EFI_RUNTIME_SERVICES.GetTime, addr TimeUEFI1, addr capabilities
endm


TimingUEFIEnding macro
  mov rax, pRuntimeServices
  invoke [rax].EFI_RUNTIME_SERVICES.GetTime, addr TimeUEFI2, NULL
  movzx ecx, TimeUEFI2.Hour                             ;ecx = ((dHour*60) + dMinute)*60 + dSecond
  movzx edx, TimeUEFI1.Hour
  sub ecx, edx
  imul ecx, ecx, 60
  movzx edx, TimeUEFI2.Minute
  add ecx, edx
  movzx edx, TimeUEFI1.Minute
  sub ecx, edx
  imul ecx, ecx, 60
  movzx edx, TimeUEFI2.Second
  add ecx, edx
  movzx edx, TimeUEFI1.Second
  sub ecx, edx
  .if SIGN?                                                  ;Midnight has passed
    add ecx, 24*60*60
  .endif
  mov seconds, ecx

  ifdef mut_eve                                         ;Only if mutex64.inc is included
    lea rax, mut_eve + 4
    call qwaitlock64
  endif

  fild seconds
  invoke St0ToStr, addr timingbuffer, 8, 4, 0
  fstp miliseconds
  mov rcx, pConsoleOut
  invoke [rcx].ConOut.OutputString, rcx, addr timingbuffer

  CStr str_resol, 13, 10, "Resolution: "
  mov rcx,pConsoleOut
  invoke [rcx].ConOut.OutputString, rcx, addr str_resol
  m2z timingbuffer
  ;invoke uq2baseW, addr timingbuffer, capabilities.Resolution, 10
  invoke sqword2decW, addr timingbuffer, capabilities.Resolution
  mov rcx, pConsoleOut
  invoke [rcx].ConOut.OutputString, rcx, addr timingbuffer

  CStr str_accu, 13, 10, "Accuracy:  "
  mov rcx,pConsoleOut
  invoke [rcx].ConOut.OutputString, pConsoleOut, addr str_accu

  m2z timingbuffer
  ;invoke uq2baseW, addr timingbuffer, capabilities.Accuracy, 10
  invoke sqword2decW, addr timingbuffer, capabilities.Accuracy
  mov rcx, pConsoleOut
  invoke [rcx].ConOut.OutputString, rcx, addr timingbuffer

  ifdef mut_eve
    qunlock64 mut_eve, 4
  endif

  @@lo4:
  ;pause
  ;jmp @@lo4
endm


.code
Wait4Key proc uses xbx xsi
  local xKeyEvent:XWORD

  mov xbx, pConsoleIn
  mov xsi, pBootServices
  .while TRUE
    mov xKeyEvent, EVT_NOTIFY_SIGNAL
    invoke [xsi].EFI_BOOT_SERVICES.WaitForEvent, 1, addr [xbx].ConIn.WaitForKey, addr xKeyEvent
    .if xax != EFI_SUCCESS                              ;Can't wait (e.g. wrong TPL) => poll the keyboard
      invoke [xsi].EFI_BOOT_SERVICES.Stall, 10000
    .endif
    invoke [xbx].ConIn.ReadKeyStroke, xbx, addr xKeyEvent
    mov xcx, EFI_NOT_READY
    .break .if xax != xcx
  .endw
  ret
Wait4Key endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ExitUefiBoot
; Purpose:    Terminate the boot services. The application takes control of the computer.
; Arguments:  Arg1: Image handle.
;             Arg2: -> EFI_MEMORY_MAP that receives the final memory map (can be NULL).
; Return:     xax = EFI status. If it fails, the application must release its resources and return
;             to the firmware, nothing has changed.
; Notes:      - After success there is no firmware console, no keyboard, no files, no memory
;               allocation and no way back to the firmware. Only the runtime services remain.
;               pBootServices, pConsoleIn and pConsoleOut are set to NULL.
;             - Close all files before. Don't destroy any objects afterwards.

EXITBOOT_RESERVE  equ 16                                ;Additional descriptors
EXITBOOT_TRIES    equ 8

ExitUefiBoot proc uses xbx xdi xsi hImg:EFI_HANDLE, pMemMap:POINTER
  local Map:EFI_MEMORY_MAP, xBufSize:XWORD, xStatus:XWORD

  mov xbx, pBootServices
  mov Map.pDescriptors, NULL
  mov Map.xMapSize, 0

  ;Ask for the size. The allocation itself can add new descriptors.
  invoke [xbx].EFI_BOOT_SERVICES.GetMemoryMap, addr Map.xMapSize, NULL, addr Map.xMapKey, addr Map.xDescSize, addr Map.dDescVersion
  mov xcx, EFI_BUFFER_TOO_SMALL
  .if xax == xcx
    mov xax, Map.xDescSize
    imul xax, xax, EXITBOOT_RESERVE
    add xax, Map.xMapSize
    mov xBufSize, xax
    invoke [xbx].EFI_BOOT_SERVICES.AllocatePool, EFI_MEMORY_TYPE_EfiLoaderData, xBufSize, addr Map.pDescriptors
    .if xax == EFI_SUCCESS
      ;The key must belong to the current map. If the map has changed in the meantime, e.g. by a timer
      ;event, ExitBootServices fails and the map must be read again. Memory can't be allocated then.
      mov edi, EXITBOOT_TRIES
      .repeat
        m2m Map.xMapSize, xBufSize, xax
        invoke [xbx].EFI_BOOT_SERVICES.GetMemoryMap, addr Map.xMapSize, Map.pDescriptors, addr Map.xMapKey, addr Map.xDescSize, addr Map.dDescVersion
        .if xax == EFI_SUCCESS
          invoke [xbx].EFI_BOOT_SERVICES.ExitBootServices, hImg, Map.xMapKey
        .endif
        mov xStatus, xax
        .break .if xax == EFI_SUCCESS
        dec edi
      .until ZERO?

      .if xStatus == EFI_SUCCESS
        xor eax, eax
        mov pBootServices, xax
        mov pConsoleIn, xax
        mov pConsoleOut, xax
      .else
        invoke [xbx].EFI_BOOT_SERVICES.FreePool, Map.pDescriptors
        mov Map.pDescriptors, NULL
      .endif
      mov xax, xStatus
    .endif
  .endif

  mov xdi, pMemMap
  .if xdi != NULL
    lea xsi, Map
    mov ecx, sizeof(EFI_MEMORY_MAP)
    cld
    rep movsb
  .endif
  ret
ExitUefiBoot endp


RAWINTERFACE iEFIUtil
  STDFUNC PrintMemoryDescriptor, <voidarg>, pConsoleOut:PCONOUT, pDescriptor:ptr EFI_MEMORY_DESCRIPTOR
  STDFUNC PrintGraphicsModeInfo, <voidarg>, pConsoleOut:PCONOUT, ModeNumber:DWORD, pGfxMode:ptr EFIGraphicsMode, showHeader:BOOLEAN
  STDFUNC CompareGUID, <voidarg>, guidA:ptr, guidB:ptr
ENDRAWINTERFACE
PEFIUtil TYPEDEF ptr iEFIUtil

PrintHexNumber    PROTO :QWORD, :DWORD, :DWORD

PrintHexBYTE      PROTO :BYTE
PrintHexWORD      PROTO :WORD
PrintHexDWORD     PROTO :DWORD
PrintHexQWORD     PROTO :QWORD
PrintLnHexBYTE    PROTO :BYTE
PrintLnHexWORD    PROTO :WORD
PrintLnHexDWORD   PROTO :DWORD
PrintLnHexQWORD   PROTO :QWORD

PrintLnDecDWORD   PROTO :DWORD

.const
hexLUT  dw '0','1','2','3','4','5','6','7','8','9','a','b','c','d','e','f'
hexPFX  dw '0','x'

.data
hexSTR dw 20 DUP (0)

_EFIUtil iEFIUtil <OFFSET EFIPrintMemDescriptor, OFFSET EFIPrintGfxInfo, OFFSET EFICompareGuid>
;pEFIUtil PEFIUtil OFFSET _EFIUtil            ; Pointer to our Util Raw Interface.

MaxEFIVideoMode     dd    0                ;Maximum Video Mode Number (0-n).
CurrentEFIMode      dd    0                ;Current EFI GOP Video Mode Number.
FrameBufferPtr      dq    0                ;Linear Frame Buffer Pointer.
GOPInfoSize         UINTN 0                ;Returned size of the video mode info buffer.
pGOPMode            dq    0                ;Pointer to GOP allocated EFI_GRAPHICS_OUTPUT_MODE_INFORMATION structure.
EFIMemBuffer        dq    0
EFIMemBufferAcc     dq    0


.code

PrintHexNumber proc uses xsi xdi xbx number:QWORD, bits:DWORD, digits:DWORD
  lea xdi, hexSTR
  lea xsi, hexLUT
  lea xdx, hexPFX

  ;Copy 0x prefix to string buffer.
  mov eax, [xdx]
  mov [xdi], eax
  add xdi, 4

  ;Transfer 16 digits.
  mov xbx, xcx
  mov ecx, bits
  sub ecx, 4            ;One nibble less.
  mov edx, digits       ;Number of digits
cpy:
  mov xax, xbx
  shr xax, cl
  and xax, 0x0f
  mov ax, [xsi + xax*2] ;ax = hexLUT[digit]
  mov [xdi], ax         ;copy to hexSTR
  add xdi, 2            ;move forward one char
  sub cl, 4
  dec edx
  jnz short cpy

  ;Null-terminate.
  mov word ptr [xdi], 0

  mov xcx, pConsoleOut
  invoke [xcx].ConOut.OutputString, pConsoleOut, addr hexSTR

  ret
PrintHexNumber endp


PrintHexBYTE proc number:BYTE
  and rcx, 0xff
  invoke PrintHexNumber, rcx, 8, 2
  ret
PrintHexBYTE endp

PrintHexWORD proc number:WORD
  and rcx, 0xffff
  invoke PrintHexNumber, rcx, 16, 4
  ret
PrintHexWORD endp

PrintHexDWORD proc number:DWORD
  mov eax, 0xffffffff
  and rcx, rax
  invoke PrintHexNumber, rcx, 32, 8
  ret
PrintHexDWORD endp

PrintHexQWORD proc number:QWORD
  invoke PrintHexNumber, number, 64, 16
  ret
PrintHexQWORD endp


PrintLnHexBYTE proc number:BYTE
  and rcx, 0xff
  invoke PrintHexNumber, rcx, 8, 2
  mov xcx, pConsoleOut
  invoke [xcx].ConOut.OutputString, pConsoleOut, offset cCRLF
  ret
PrintLnHexBYTE endp

PrintLnHexWORD proc number:WORD
  and rcx, 0xffff
  invoke PrintHexNumber, rcx, 16, 4
  mov xcx, pConsoleOut
  invoke [xcx].ConOut.OutputString, pConsoleOut, offset cCRLF
  ret
PrintLnHexWORD endp

PrintLnHexDWORD proc number:DWORD
  mov eax, 0xffffffff
  and rcx, rax
  invoke PrintHexNumber, rcx, 32, 8
  mov xcx, pConsoleOut
  invoke [xcx].ConOut.OutputString, pConsoleOut, offset cCRLF
  ret
PrintLnHexDWORD endp

PrintLnHexQWORD proc number:QWORD
  invoke PrintHexNumber, number, 64, 16
  mov xcx, pConsoleOut
  invoke [xcx].ConOut.OutputString, pConsoleOut, offset cCRLF
  ret
PrintLnHexQWORD endp


PrintLnDecDWORD proc dNumber:DWORD
  local cBuffer[DWORD2DEC_MAX_CHARS]:CHR

  invoke udword2dec, addr cBuffer, dNumber
  mov xcx, pConsoleOut
  invoke [xcx].ConOut.OutputString, pConsoleOut, addr cBuffer
  mov xcx, pConsoleOut
  invoke [xcx].ConOut.OutputString, pConsoleOut, offset cCRLF
  ret
PrintLnDecDWORD endp

EFICompareGuid proc uses xsi xdi xbx guidA:ptr, guidB:ptr
  mov xsi, guidA
  mov xdi, guidB

  mov rbx, [rsi]
  mov rcx, [rsi + 8]
  mov rdx, [rdi]
  mov r8, [rdi+8]

  mov eax, FALSE
  .if (rbx == rdx && rcx == r8)
    mov eax, TRUE
  .endif
  ret
EFICompareGuid endp

EFIPrintGfxInfo proc uses rsi r10 r11 pConsoleOut:PCONOUT, ModeNumber:DWORD, pGfxMode:ptr EFIGraphicsMode, showHeader:BOOLEAN
  mov rsi, r8
  if 0
    .if (showHeader == 1)
      mov rcx, pConsoleOut
      pConsoleOut->OutputString(pConsoleOut, L"Mode       | Resolution              | Stride     | Pixel Format \r\n")
      pConsoleOut->OutputString(pConsoleOut, L"-----------+-------------------------+------------+--------------------\r\n")
    .endif

    PrintHexDWORD(ModeNumber)
    pConsoleOut->OutputString(pConsoleOut, L" | ")

    PrintHexDWORD((EFI_GRAPHICS_OUTPUT_MODE_INFORMATION ptr [rsi]).HorizontalResolution)
    pConsoleOut->OutputString(pConsoleOut, L" x ")
    PrintHexDWORD((EFI_GRAPHICS_OUTPUT_MODE_INFORMATION ptr [rsi]).VerticalResolution)
    pConsoleOut->OutputString(pConsoleOut, L" | ")

    PrintHexDWORD((EFI_GRAPHICS_OUTPUT_MODE_INFORMATION ptr [rsi]).PixelsPerScanLine)
    pConsoleOut->OutputString(pConsoleOut, L" | ")

    mov r10d, (EFI_GRAPHICS_OUTPUT_MODE_INFORMATION ptr [rsi]).PixelFormat
    .switch r10
      .case EFI_PIX_FMT_PixelRedGreenBlueReserved8BitPerColor
        pConsoleOut->OutputString(pConsoleOut, L"32bit RGBx\r\n")
        .break
      .case EFI_PIX_FMT_PixelBlueGreenRedReserved8BitPerColor
        pConsoleOut->OutputString(pConsoleOut, L"32bit BGRx\r\n")
        .break
      .case EFI_PIX_FMT_PixelBitMask
        pConsoleOut->OutputString(pConsoleOut, L"32bit Pixel Mask\r\n")
        .break
      .case EFI_PIX_FMT_PixelBltOnly
        pConsoleOut->OutputString(pConsoleOut, L"BLT Only\r\n")
        .break
    .endsw
  endif
  ret
EFIPrintGfxInfo endp

EFIPrintMemDescriptor proc uses rsi r10 r11 pConsoleOut:PCONOUT, pDescriptor:ptr EFI_MEMORY_DESCRIPTOR
  mov rsi, rdx
  if 0
    PrintHexDWORD((EFI_MEMORY_DESCRIPTOR ptr [rsi])._Type)
    pConsoleOut->OutputString(pConsoleOut, L" | ")

    PrintHexQWORD((EFI_MEMORY_DESCRIPTOR ptr [rsi]).PhysicalStart)
    pConsoleOut->OutputString(pConsoleOut, L" | ")

    PrintHexQWORD((EFI_MEMORY_DESCRIPTOR ptr [rsi]).VirtualStart)
    pConsoleOut->OutputString(pConsoleOut, L" | ")

    PrintHexQWORD((EFI_MEMORY_DESCRIPTOR ptr [rsi]).NumberOfPages)
    pConsoleOut->OutputString(pConsoleOut, L" | ")

    PrintHexQWORD((EFI_MEMORY_DESCRIPTOR ptr [rsi]).Attribute)
    pConsoleOut->OutputString(pConsoleOut, &cCRLF)
  endif
  ret
EFIPrintMemDescriptor endp


;include mutex64.inc