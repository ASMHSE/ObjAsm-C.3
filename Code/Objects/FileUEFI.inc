; ==================================================================================================
; Title:      FileUEFI.inc
; Author:     ObjAsm Team
; Version:    C.1.0
; Purpose:    ObjAsm support for files on the drive the UEFI application was started from.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             - All paths are WIDE strings, relative to the root of the volume, with "\" as
;               separator, e.g. "\Logs\Result.txt".
;             - Files can only be used as long as the boot services are available, this means before
;               ExitUefiBoot is called.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Object:     FileUEFI
; Purpose:    Read and write files on the boot volume.
; Example:    New FileUEFI
;             mov pFile, xax
;             OCall pFile::FileUEFI.Init, NULL
;             .if xax == EFI_SUCCESS
;               OCall pFile::FileUEFI.Create, $OfsCStr("\Result.txt")
;               .if xax == EFI_SUCCESS
;                 PrintLnFile pFile, "Result = %d", xResult       ;Screen and file
;               .endif
;             .endif
;             Destroy pFile                                       ;Closes the file

Object FileUEFI, , Primer
  RedefineMethod    Done
  RedefineMethod    Init,           POINTER             ;-> Owner object
  VirtualMethod     Append,         POINTER             ;-> File name
  VirtualMethod     Close
  VirtualMethod     Create,         POINTER             ;-> File name
  VirtualMethod     CreateDir,      POINTER             ;-> Directory name
  VirtualMethod     Delete,         POINTER             ;-> File name
  VirtualMethod     Flush
  VirtualMethod     GetPos
  VirtualMethod     GetSize
  VirtualMethod     Open,           POINTER             ;-> File name
  VirtualMethod     Read,           POINTER, XWORD      ;-> Buffer, size in BYTEs
  VirtualMethod     SetPos,         QWORD               ;Position
  VirtualMethod     Write,          POINTER, XWORD      ;-> Buffer, size in BYTEs
  VirtualMethod     WriteStr,       POINTER             ;-> WIDE string

  Private
  VirtualMethod     OpenMode,       POINTER, QWORD, QWORD

  DefineVariable    pRoot,          POINTER,    NULL    ;-> EFI_FILE_HANDLE of the root directory
  DefineVariable    pFile,          POINTER,    NULL    ;-> EFI_FILE_HANDLE of the open file
  DefineVariable    xBytes,         XWORD,      0       ;BYTEs transferred by the last Read/Write
ObjectEnd


; --------------------------------------------------------------------------------------------------
; Macro:      PrintLnFile
; Purpose:    Print a formatted line on the screen and write the same line to a file.
; Arguments:  Arg1: -> FileUEFI.
;             Arg2: Format text, see Print.
;             Arg3: Arguments.
; Return:     xax = EFI status of the write operation.

PrintLnFile macro pFileObj:req, Args:vararg
  PrintLn Args                                          ;;The text remains in the output buffer
  OCall pFileObj::FileUEFI.WriteStr, offset UEFI_Print_OutBBuffer
  OCall pFileObj::FileUEFI.WriteStr, $OfsCStrW(13, 10)
endm


; ==================================================================================================

if IMPLEMENT

; --------------------------------------------------------------------------------------------------
; Method:     FileUEFI.Append
; Purpose:    Open a file for writing at its end. The file is created if it doesn't exist.
; Arguments:  Arg1: -> File name.
; Return:     xax = EFI status.

Method FileUEFI.Append, uses xsi, pFileName:POINTER
  local qMode:QWORD

  SetObject xsi
  mov rax, EFI_FILE_MODE_READ or EFI_FILE_MODE_WRITE or EFI_FILE_MODE_CREATE
  mov qMode, rax
  OCall xsi.OpenMode, pFileName, qMode, 0
  .if xax == EFI_SUCCESS
    OCall xsi.SetPos, -1                                ;-1 = End of file
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FileUEFI.Close
; Purpose:    Close the file. Nothing happens if no file is open.
; Arguments:  None.
; Return:     xax = EFI status.

Method FileUEFI.Close, uses xsi
  SetObject xsi
  xor eax, eax
  mov xcx, [xsi].pFile
  .if xcx != NULL
    mov [xsi].pFile, NULL
    invoke [xcx].EFI_FILE_HANDLE.Close, xcx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FileUEFI.Create
; Purpose:    Create an empty file for reading and writing. An existing file is replaced.
; Arguments:  Arg1: -> File name.
; Return:     xax = EFI status.

Method FileUEFI.Create, uses xsi, pFileName:POINTER
  local qMode:QWORD

  SetObject xsi
  OCall xsi.Delete, pFileName
  mov xcx, EFI_NOT_FOUND
  .if xax == EFI_SUCCESS || xax == xcx
    mov rax, EFI_FILE_MODE_READ or EFI_FILE_MODE_WRITE or EFI_FILE_MODE_CREATE
    mov qMode, rax
    OCall xsi.OpenMode, pFileName, qMode, 0
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FileUEFI.CreateDir
; Purpose:    Create a directory. It is not an error if the directory already exists.
; Arguments:  Arg1: -> Directory name.
; Return:     xax = EFI status.

Method FileUEFI.CreateDir, uses xbx xsi, pDirName:POINTER
  local qMode:QWORD

  SetObject xsi
  mov rax, EFI_FILE_MODE_READ or EFI_FILE_MODE_WRITE or EFI_FILE_MODE_CREATE
  mov qMode, rax
  OCall xsi.OpenMode, pDirName, qMode, EFI_FILE_DIRECTORY
  mov xbx, xax
  OCall xsi.Close
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FileUEFI.Delete
; Purpose:    Delete a file or an empty directory. A file that is open in this object is closed.
; Arguments:  Arg1: -> File name.
; Return:     xax = EFI status, EFI_NOT_FOUND if the file doesn't exist.

Method FileUEFI.Delete, uses xsi, pFileName:POINTER
  SetObject xsi
  OCall xsi.OpenMode, pFileName, EFI_FILE_MODE_READ or EFI_FILE_MODE_WRITE, 0
  .if xax == EFI_SUCCESS
    mov xcx, [xsi].pFile
    mov [xsi].pFile, NULL
    invoke [xcx].EFI_FILE_HANDLE.Delete, xcx            ;Closes the handle in any case
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FileUEFI.Done
; Purpose:    Close the file and the volume.
; Arguments:  None.
; Return:     Nothing.

Method FileUEFI.Done, uses xsi
  SetObject xsi
  OCall xsi.Close
  mov xcx, [xsi].pRoot
  .if xcx != NULL
    mov [xsi].pRoot, NULL
    invoke [xcx].EFI_FILE_HANDLE.Close, xcx
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FileUEFI.Flush
; Purpose:    Write all buffered data to the drive.
; Arguments:  None.
; Return:     xax = EFI status.

Method FileUEFI.Flush
  SetObject xdx
  mov xcx, [xdx].pFile
  mov xax, EFI_NOT_READY
  .if xcx != NULL
    invoke [xcx].EFI_FILE_HANDLE.Flush, xcx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FileUEFI.GetPos
; Purpose:    Return the current file position.
; Arguments:  None.
; Return:     rax = Position or -1 if failed.

Method FileUEFI.GetPos
  local qPos:QWORD

  SetObject xdx
  mov qPos, -1
  mov xcx, [xdx].pFile
  .if xcx != NULL
    invoke [xcx].EFI_FILE_HANDLE.GetPosition, xcx, addr qPos
    .if xax != EFI_SUCCESS
      mov qPos, -1
    .endif
  .endif
  mov rax, qPos
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FileUEFI.GetSize
; Purpose:    Return the size of the open file.
; Arguments:  None.
; Return:     rax = Size in BYTEs or -1 if failed.

Method FileUEFI.GetSize, uses xbx
  local xInfoSize:XWORD
  local bInfo[sizeof(EFI_FILE_INFO) + 256*sizeof(WORD)]:BYTE

  SetObject xdx
  mov xInfoSize, sizeof(bInfo)
  mov xcx, [xdx].pFile
  mov xbx, -1
  .if xcx != NULL
    invoke [xcx].EFI_FILE_HANDLE.GetInfo, xcx, addr EFI_FILE_INFO_ID, addr xInfoSize, addr bInfo
    .if xax == EFI_SUCCESS
      lea xcx, bInfo
      mov rbx, [xcx].EFI_FILE_INFO.FileSize
    .endif
  .endif
  mov rax, rbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FileUEFI.Init
; Purpose:    Open the volume the running application was loaded from.
; Arguments:  Arg1: -> Owner object.
; Return:     xax = EFI status.

Method FileUEFI.Init, uses xbx xsi, pOwner:POINTER
  local pLoadedImage:POINTER, pFileSystem:POINTER

  SetObject xsi
  ACall xsi.Init, pOwner
  mov [xsi].pRoot, NULL
  mov [xsi].pFile, NULL
  mov xbx, pBootServices
  invoke [xbx].EFI_BOOT_SERVICES.HandleProtocol, hImage, addr EFI_LOADED_IMAGE_PROTOCOL_GUID, addr pLoadedImage
  .if xax == EFI_SUCCESS
    mov xcx, pLoadedImage
    mov xdx, [xcx].EFI_LOADED_IMAGE_PROTOCOL.DeviceHandle
    invoke [xbx].EFI_BOOT_SERVICES.HandleProtocol, xdx, addr EFI_SIMPLE_FILE_SYSTEM_PROTOCOL_GUID, addr pFileSystem
    .if xax == EFI_SUCCESS
      mov xcx, pFileSystem
      invoke [xcx].EFI_SIMPLE_FILE_SYSTEM_PROTOCOL.OpenVolume, xcx, addr [xsi].pRoot
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FileUEFI.Open
; Purpose:    Open an existing file for reading.
; Arguments:  Arg1: -> File name.
; Return:     xax = EFI status.

Method FileUEFI.Open, uses xsi, pFileName:POINTER
  SetObject xsi
  OCall xsi.OpenMode, pFileName, EFI_FILE_MODE_READ, 0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FileUEFI.OpenMode
; Purpose:    Close the current file and open another one.
; Arguments:  Arg1: -> File name.
;             Arg2: Open mode (EFI_FILE_MODE_xxx).
;             Arg3: Attributes for new files (EFI_FILE_xxx).
; Return:     xax = EFI status.

Method FileUEFI.OpenMode, uses xsi, pFileName:POINTER, qMode:QWORD, qAttributes:QWORD
  SetObject xsi
  OCall xsi.Close
  mov xcx, [xsi].pRoot
  mov xax, EFI_NOT_READY
  .if xcx != NULL
    invoke [xcx].EFI_FILE_HANDLE.Open, xcx, addr [xsi].pFile, pFileName, qMode, qAttributes
    .if xax != EFI_SUCCESS
      mov [xsi].pFile, NULL
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FileUEFI.Read
; Purpose:    Read from the current position.
; Arguments:  Arg1: -> Buffer.
;             Arg2: Buffer size in BYTEs.
; Return:     xax = EFI status. xBytes = Number of BYTEs read, 0 = end of file.

Method FileUEFI.Read, uses xsi, pBuffer:POINTER, xSize:XWORD
  SetObject xsi
  mov [xsi].xBytes, 0
  mov xcx, [xsi].pFile
  mov xax, EFI_NOT_READY
  .if xcx != NULL
    m2m [xsi].xBytes, xSize, xax
    invoke [xcx].EFI_FILE_HANDLE.Read, xcx, addr [xsi].xBytes, pBuffer
    .if xax != EFI_SUCCESS
      mov [xsi].xBytes, 0
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FileUEFI.SetPos
; Purpose:    Set the file position.
; Arguments:  Arg1: Position in BYTEs, -1 = end of file.
; Return:     xax = EFI status.

Method FileUEFI.SetPos, , qPos:QWORD
  SetObject xdx
  mov xcx, [xdx].pFile
  mov xax, EFI_NOT_READY
  .if xcx != NULL
    invoke [xcx].EFI_FILE_HANDLE.SetPosition, xcx, qPos
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FileUEFI.Write
; Purpose:    Write at the current position.
; Arguments:  Arg1: -> Data.
;             Arg2: Data size in BYTEs.
; Return:     xax = EFI status. xBytes = Number of BYTEs written.

Method FileUEFI.Write, uses xsi, pData:POINTER, xSize:XWORD
  SetObject xsi
  mov [xsi].xBytes, 0
  mov xcx, [xsi].pFile
  mov xax, EFI_NOT_READY
  .if xcx != NULL
    m2m [xsi].xBytes, xSize, xax
    invoke [xcx].EFI_FILE_HANDLE.Write, xcx, addr [xsi].xBytes, pData
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     FileUEFI.WriteStr
; Purpose:    Write a WIDE string as 8 bit text (Latin-1), without the terminating zero.
; Arguments:  Arg1: -> WIDE string.
; Return:     xax = EFI status.
; Note:       Characters above 0FFh are written as "?".

Method FileUEFI.WriteStr, uses xbx xdi xsi, pString:POINTER
  local bText[256]:BYTE

  SetObject xsi
  mov xbx, pString
  .repeat
    lea xdx, bText
    xor edi, edi
    .while edi < sizeof(bText)
      movzx eax, WORD ptr [xbx]
      .break .if eax == 0
      .if eax > 0FFh
        mov eax, "?"
      .endif
      mov [xdx + xdi], al
      add xbx, sizeof(WORD)
      inc edi
    .endw
    xor eax, eax
    .break .if edi == 0
    OCall xsi.Write, addr bText, xdi
  .until xax != EFI_SUCCESS || edi < sizeof(bText)
MethodEnd

endif
