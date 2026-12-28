; ==================================================================================================
; Title:      Pinball3D_Scores.inc
; Author:     G. Friedrich
; Version:    See Pinball3D.asm
; Purpose:    List of the best scores.
; Notes:      - Stored in Pinball3D_Scores.ini in the folder of the EXE.
; ==================================================================================================

SCORE_COUNT         equ   8                             ;Entries in the list
NAME_LENGTH         equ   12                            ;Characters of a name

PINSCORE struc
  dScore        DWORD     ?                             ;0 = free
  cName         CHR       NAME_LENGTH + 4 dup(?)
PINSCORE ends

Object PinScores,, Primer
  StaticMethod    FindPlace,        DWORD
  RedefineMethod  Init,             POINTER
  StaticMethod    Insert,           DWORD, POINTER
  StaticMethod    Load
  StaticMethod    Save

  DefineVariable  Entries,          PINSCORE,     SCORE_COUNT dup({})     ;The best one first
  DefineVariable  cLast,            CHR,          NAME_LENGTH + 4 dup(0)  ;Name of the last player
ObjectEnd

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  PinFilePath
; Purpose:    Get the path of a file in the folder of the EXE.
; Arguments:  Arg1: -> Buffer, MAX_PATH + 32 characters.
;             Arg2: -> File name.
; Return:     Nothing.

PinFilePath proc pBuffer:POINTER, pName:POINTER
  invoke GetModuleFileName, 0, pBuffer, MAX_PATH
  invoke PathRemoveFileSpec, pBuffer
  invoke StrCat, pBuffer, $OfsCStr("\")
  invoke StrCat, pBuffer, pName
  ret
PinFilePath endp

; --------------------------------------------------------------------------------------------------
; Method:     PinScores.Init
; Purpose:    Initialize the object and read the list.
; Arguments:  Arg1: -> Owner object.
; Return:     Nothing.

Method PinScores.Init, uses xsi, pOwner:POINTER
  SetObject xsi
  ACall xsi.Init, pOwner
  OCall xsi.Load
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinScores.FindPlace
; Purpose:    Find the place of a score in the list.
; Arguments:  Arg1: Score.
; Return:     eax = Index, SCORE_COUNT if it is too low.

Method PinScores.FindPlace, uses xsi, dValue:DWORD
  SetObject xsi
  lea xcx, [xsi].Entries
  mov edx, dValue
  mov eax, SCORE_COUNT
  .if edx != 0
    xor eax, eax
    .while eax < SCORE_COUNT
      .break .if edx > [xcx].PINSCORE.dScore
      add xcx, sizeof PINSCORE
      inc eax
    .endw
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinScores.Insert
; Purpose:    Put a score in the list and store it.
; Arguments:  Arg1: Score.
;             Arg2: -> Name.
; Return:     eax = Index, SCORE_COUNT if it is too low.

Method PinScores.Insert, uses xbx xdi xsi, dValue:DWORD, pName:POINTER
  local dPlace:DWORD

  SetObject xsi
  mov dPlace, $32($OCall(xsi.FindPlace, dValue))
  .if eax < SCORE_COUNT
    ;The lower ones move down
    mov ebx, SCORE_COUNT - 1
    lea xdi, [xsi].Entries[(SCORE_COUNT - 1)*sizeof PINSCORE]
    .while ebx > dPlace
      lea xax, [xdi - sizeof PINSCORE]
      invoke MemClone, xdi, xax, sizeof PINSCORE
      sub xdi, sizeof PINSCORE
      dec ebx
    .endw
    m2m [xdi].PINSCORE.dScore, dValue, eax
    invoke lstrcpyn, addr [xdi].PINSCORE.cName, pName, NAME_LENGTH + 1
    invoke lstrcpyn, addr [xsi].cLast, pName, NAME_LENGTH + 1
    OCall xsi.Save
  .endif
  mov eax, dPlace
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinScores.Load
; Purpose:    Read the list.
; Arguments:  None.
; Return:     Nothing.
; Note:       The file may have been edited: a score that is not lower than the one before ends the list.

Method PinScores.Load, uses xbx xdi xsi
  local cPath[MAX_PATH + 32]:CHR, cKey[16]:CHR, dLimit:DWORD

  SetObject xsi
  invoke PinFilePath, addr cPath, $OfsCStr("Pinball3D_Scores.ini")
  invoke GetPrivateProfileString, $OfsCStr("Scores"), $OfsCStr("Last"), $OfsCStr("Player"), addr [xsi].cLast, NAME_LENGTH + 1, addr cPath
  .if CHR ptr [xsi].cLast == 0
    invoke lstrcpyn, addr [xsi].cLast, $OfsCStr("Player"), NAME_LENGTH + 1
  .endif
  lea xdi, [xsi].Entries
  mov dLimit, -1
  xor ebx, ebx
  .while ebx < SCORE_COUNT
    lea eax, [xbx + 1]
    invoke wsprintf, addr cKey, $OfsCStr("Score%u"), eax
    invoke GetPrivateProfileInt, $OfsCStr("Scores"), addr cKey, 0, addr cPath
    .if eax > dLimit
      xor eax, eax
    .endif
    mov [xdi].PINSCORE.dScore, eax
    mov dLimit, eax
    lea eax, [xbx + 1]
    invoke wsprintf, addr cKey, $OfsCStr("Name%u"), eax
    invoke GetPrivateProfileString, $OfsCStr("Scores"), addr cKey, $OfsCStr("Player"), addr [xdi].PINSCORE.cName, NAME_LENGTH + 1, addr cPath
    add xdi, sizeof PINSCORE
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     PinScores.Save
; Purpose:    Store the list.
; Arguments:  None.
; Return:     Nothing.

Method PinScores.Save, uses xbx xdi xsi
  local cPath[MAX_PATH + 32]:CHR, cKey[16]:CHR, cValue[16]:CHR

  SetObject xsi
  invoke PinFilePath, addr cPath, $OfsCStr("Pinball3D_Scores.ini")
  invoke WritePrivateProfileString, $OfsCStr("Scores"), $OfsCStr("Last"), addr [xsi].cLast, addr cPath
  lea xdi, [xsi].Entries
  xor ebx, ebx
  .while ebx < SCORE_COUNT
    .break .if [xdi].PINSCORE.dScore == 0
    lea eax, [xbx + 1]
    invoke wsprintf, addr cKey, $OfsCStr("Score%u"), eax
    invoke wsprintf, addr cValue, $OfsCStr("%u"), [xdi].PINSCORE.dScore
    invoke WritePrivateProfileString, $OfsCStr("Scores"), addr cKey, addr cValue, addr cPath
    lea eax, [xbx + 1]
    invoke wsprintf, addr cKey, $OfsCStr("Name%u"), eax
    invoke WritePrivateProfileString, $OfsCStr("Scores"), addr cKey, addr [xdi].PINSCORE.cName, addr cPath
    add xdi, sizeof PINSCORE
    inc ebx
  .endw
MethodEnd
