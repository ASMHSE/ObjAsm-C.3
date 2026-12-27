; ==================================================================================================
; Title:      Parse_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Character and bitness neutral code.
; ==================================================================================================


if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $Chr textequ <ax>
  $LodsChr textequ <lodsw>
  $StosChr textequ <stosw>
else
  $Chr textequ <al>
  $LodsChr textequ <lodsb>
  $StosChr textequ <stosb>
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  ParseA / ParseW
; Purpose:    Extract a blank (space or tab) separated substring from a source string.
; Arguments:  Arg1: -> Destination buffer. Must be large enough to hold the ANSI substring.
;             Arg2: -> Source string.
;             Arg3: Zero based index of the requested ANSI substring.
; Return:     eax = 1: success.
;                   2: insufficient number of components.
;                   3: non matching quotation marks.
;                   4: empty quote.

.code
align ALIGN_CODE
ProcName proc uses xdi xsi pBuffer:POINTER, pInStr:POINTER, ArgNum:DWORD
  local cmdBuffer[2048]:CHR
  local tmpBuffer[MAX_PATH]:CHR

; count quotation marks to see if pairs are matched
  xor ecx, ecx              ;zero ecx & use as counter
  mov xsi, pInStr

@@:
  $LodsChr
  cmp $Chr, 0
  je @F
  cmp $Chr, 34                ;[ " ] character
  jne @B
  inc ecx                   ;increment counter
  jmp @B
@@:
  mov eax, ecx              ;put count in eax
  shr ecx, 1                ;integer divide ecx by 2
  shl ecx, 1                ;multiply ecx by 2 to get dividend

  cmp eax, ecx              ;check if they are the same
  je @F
  mov eax, 3                ;return 3 in eax = non matching quotation marks
  jmp @@Exit
@@:
; replace tabs with spaces
  mov xsi, pInStr
  lea xdi, cmdBuffer

@@:
  $LodsChr
  cmp $Chr, 0
  je rtOut
  cmp $Chr, 9                 ;tab
  jne rtIn
  mov $Chr, 32                ;" "
rtIn:
  $StosChr
  jmp @B
rtOut:
  $StosChr                     ;write last byte

; substitute spaces in quoted text with replacement character
  lea xax, cmdBuffer
  mov xsi, xax
  mov xdi, xax

subSt:
  $LodsChr
  cmp $Chr, 0
  jne @F
  jmp subOut
@@:
  cmp $Chr, 34
  jne subNxt
  $StosChr
  jmp subSl                 ;goto subloop
subNxt:
  $StosChr
  jmp subSt

subSl:
  $LodsChr
  cmp $Chr, 32                ;space
  jne @F
  mov $Chr, 254               ;substitute character
@@:
  cmp $Chr, 34
  jne @F
  $StosChr
  jmp subSt
@@:
  $StosChr
  jmp subSl

subOut:
  $StosChr                     ;write last byte

; The following code determines the correct arg number
; and writes the arg into the destination buffer
  lea xax, cmdBuffer
  mov xsi, xax
  lea xdi, tmpBuffer

  xor ecx, ecx              ;use ecx as counter...  ecx = 0

; Strip leading spaces if any
@@:
  $LodsChr
  cmp $Chr, 32
  je @B

l2St:
  cmp ecx, ArgNum           ;the number of the required cmdline arg
  je clSubLp2
  $LodsChr
  cmp $Chr, 0
  je cl2Out
  cmp $Chr, 32
  jne cl2Ovr                ;if not space

@@:
  $LodsChr
  cmp $Chr, 32                ;catch consecutive spaces
  je @B

  inc ecx                   ;increment arg count
  cmp $Chr, 0
  je cl2Out

cl2Ovr:
  jmp l2St

clSubLp2:
  $StosChr
@@:
  $LodsChr
  cmp $Chr, 32
  je cl2Out
  cmp $Chr, 0
  je cl2Out
  $StosChr
  jmp @B

cl2Out:
  m2z $Chr
  $StosChr

; Exit if arg number not reached
  .if ecx < ArgNum
    mov xdi, pBuffer
    xor eax, eax            ;$Chr = 0
    $StosChr
    mov eax, 2              ;return value of 2 means arg did not exist
    jmp @@Exit
  .endif

; Remove quotation marks and replace the substitution character
  lea xax, tmpBuffer
  mov xsi, xax
  mov xdi, pBuffer

rqStart:
  $LodsChr
  cmp $Chr, 0
  je rqOut
  cmp $Chr, 34                ;don't write [ " ] mark
  je rqStart
  cmp $Chr, 254
  jne @F
  mov $Chr, 32                ;substitute space
@@:
  $StosChr
  jmp rqStart

rqOut:
  $StosChr                     ;write zero terminator

; Process empty quote
  mov xsi, pBuffer
  $LodsChr
  cmp $Chr, 0
  jne @F
  mov eax, 4                ;return value for empty quote
  jmp @@Exit
@@:
  mov eax, 1                ;return value success
@@Exit:
  ret
ProcName endp
