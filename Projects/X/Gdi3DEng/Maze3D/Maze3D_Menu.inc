; ==================================================================================================
; Title:      Maze3D_Menu.inc
; Author:     G. Friedrich
; Version:    See Maze3D.asm
; Purpose:    ObjAsm Maze3D: title menu, saved games and high scores. Methods of the application.
; Notes:      - The menus are drawn into the picture. The game waits as long as a menu is open.
;             - Saved games are Maze3D_Save0.dat (F5, F9) to Maze3D_Save3.dat in the folder of the EXE,
;               the high scores are Maze3D_Scores.dat. The 32 and the 64 bit version use the same files.
;             - A check sum detects damaged files. A saved game can only be loaded as long as the text
;               of its level is the same.
; ==================================================================================================


SAVE_MAGIC          equ   3353474Dh                     ;"MGS3"
SCORE_MAGIC         equ   3348474Dh                     ;"MGH3"
SAVE_SLOTS          equ   4
SAVE_OK             equ   0
SAVE_MISSING        equ   1
SAVE_DAMAGED        equ   2

SAVE_POSE_SIZE      equ   10*4                          ;r4PosX..r4Falling
SAVE_SUM_SIZE       equ   9*4                           ;dSumRobots..r4SumTime
SAVE_GAME_SIZE      equ   18*4                          ;sdHealth..r4Message
SAVE_WORLD_SIZE     equ   14*4 + MAZE_MAX_ROBOTS*sizeof(MAZEROBOT) + GAME_MAX_EFFECTS*sizeof(MAZEEFFECT) + \
                          GAME_MAX_BALLS*sizeof(MAZEBALL)  ;dSeed..Balls

MAZESAVE struc
  dMagic        DWORD     ?
  dFileSize     DWORD     ?
  dCheck        DWORD     ?                             ;Check sum of everything behind it
  dLevel        DWORD     ?
  dLevelCheck   DWORD     ?                             ;Check sum of the level text
  dSeconds      DWORD     ?                             ;Playing time of the whole game
  sdHealth      SDWORD    ?
  dScore        DWORD     ?
  Date          SYSTEMTIME {}
  dItemCount    DWORD     ?
  dTaken        DWORD     ?
  dFound        DWORD     ?
  bPose         BYTE      SAVE_POSE_SIZE dup(?)
  bSums         BYTE      SAVE_SUM_SIZE dup(?)
  bGame         BYTE      SAVE_GAME_SIZE dup(?)
  bWorld        BYTE      SAVE_WORLD_SIZE dup(?)
  bItems        BYTE      MAZE_MAX_ITEMS*sizeof(MAZEITEM) dup(?)
  bDoors        BYTE      MAZE_MAX_DOORS*sizeof(MAZEDOOR) dup(?)
  bSeen         BYTE      MAZE_MAX_SIZE*MAZE_MAX_SIZE dup(?)
MAZESAVE ends

.const
CStr szMenuNew,      "New game"
CStr szMenuLoad,     "Load game"
CStr szMenuSave,     "Save game"
CStr szMenuScores,   "High scores"
CStr szMenuSoundOn,  "Sound: on"
CStr szMenuSoundOff, "Sound: off"
CStr szMenuExit,     "Exit"
CStr szMenuContinue, "Continue"
CStr szMenuEnd,      "End game"
CStr szMenuBack,     "Back"

align @WordSize
MenuTitle           POINTER   offset szMenuNew, offset szMenuLoad, offset szMenuScores, offset szMenuSoundOn, offset szMenuExit
MenuPause           POINTER   offset szMenuContinue, offset szMenuSave, offset szMenuLoad, offset szMenuScores, offset szMenuEnd

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  MazeCheckSum
; Purpose:    Calculate the check sum of a memory block.
; Arguments:  Arg1: -> Memory.
;             Arg2: Size in BYTEs.
; Return:     eax = Check sum.

MazeCheckSum proc uses xbx, pMem:POINTER, dSize:DWORD
  mov xbx, pMem
  mov ecx, dSize
  mov eax, 811C9DC5h                                    ;FNV-1a hash: start value
  .while ecx != 0
    movzx edx, BYTE ptr [xbx]
    xor eax, edx
    imul eax, eax, 16777619                             ;FNV-1a hash: prime number
    inc xbx
    dec ecx
  .endw
  ret
MazeCheckSum endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MazeFilePath
; Purpose:    Get the path of a file in the folder of the EXE.
; Arguments:  Arg1: -> Buffer, MAX_PATH + 32 characters.
;             Arg2: -> File name with a leading backslash.
; Return:     Nothing.

MazeFilePath proc pBuffer:POINTER, pName:POINTER
  invoke GetModuleFileName, 0, pBuffer, MAX_PATH
  invoke PathRemoveFileSpec, pBuffer
  invoke StrCat, pBuffer, pName
  ret
MazeFilePath endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MazeWriteFile
; Purpose:    Write a file in the folder of the EXE. The old file is only replaced after success.
; Arguments:  Arg1: -> File name with a leading backslash.
;             Arg2: -> Data. They begin with magic number, size and check sum. The last two are set here.
;             Arg3: Size in BYTEs.
; Return:     eax = TRUE if succeeded.

MazeWriteFile proc uses xbx, pName:POINTER, pData:POINTER, dSize:DWORD
  local cPath[MAX_PATH + 32]:CHR, cTemp[MAX_PATH + 32]:CHR, hFile:HANDLE, dWritten:DWORD, dResult:DWORD, dRest:DWORD

  mov xbx, pData
  m2m [xbx].MAZESAVE.dFileSize, dSize, eax
  sub eax, 12                                           ;Without the first 3 DWORDs
  mov dRest, eax
  lea xax, [xbx + 12]
  invoke MazeCheckSum, xax, dRest
  mov [xbx].MAZESAVE.dCheck, eax
  invoke MazeFilePath, addr cPath, pName
  invoke MazeFilePath, addr cTemp, $OfsCStr("\Maze3D_Save.tmp")
  mov dResult, FALSE
  invoke CreateFile, addr cTemp, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0
  .if xax != INVALID_HANDLE_VALUE
    mov hFile, xax
    mov dWritten, 0
    invoke WriteFile, hFile, xbx, dSize, addr dWritten, NULL
    invoke CloseHandle, hFile
    mov eax, dWritten
    .if eax == dSize
      invoke MoveFileEx, addr cTemp, addr cPath, MOVEFILE_REPLACE_EXISTING
      .if eax != 0
        mov dResult, TRUE
      .endif
    .endif
    .if dResult == FALSE
      invoke DeleteFile, addr cTemp
    .endif
  .endif
  mov eax, dResult
  ret
MazeWriteFile endp

; --------------------------------------------------------------------------------------------------
; Procedure:  MazeReadFile
; Purpose:    Read and check a file in the folder of the EXE.
; Arguments:  Arg1: -> File name with a leading backslash.
;             Arg2: -> Buffer.
;             Arg3: Size in BYTEs.
;             Arg4: Magic number.
; Return:     eax = SAVE_xxx.

MazeReadFile proc uses xbx, pName:POINTER, pData:POINTER, dSize:DWORD, dMagic:DWORD
  local cPath[MAX_PATH + 32]:CHR, hFile:HANDLE, dRead:DWORD, dFileSize:DWORD, dRest:DWORD

  mov xbx, pData
  invoke MazeFilePath, addr cPath, pName
  invoke CreateFile, addr cPath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, 0
  .if xax == INVALID_HANDLE_VALUE
    mov eax, SAVE_MISSING
    ret
  .endif
  mov hFile, xax
  mov dRead, 0
  mov dFileSize, $32($invoke(GetFileSize, hFile, NULL))
  .if eax == dSize
    invoke ReadFile, hFile, xbx, dSize, addr dRead, NULL
  .endif
  invoke CloseHandle, hFile
  mov eax, dRead
  mov ecx, dMagic
  .if eax == dSize && ecx == [xbx].MAZESAVE.dMagic && eax == [xbx].MAZESAVE.dFileSize
    sub eax, 12                                         ;Without the first 3 DWORDs
    mov dRest, eax
    lea xax, [xbx + 12]
    invoke MazeCheckSum, xax, dRest
    .if eax == [xbx].MAZESAVE.dCheck
      mov eax, SAVE_OK
      ret
    .endif
  .endif
  mov eax, SAVE_DAMAGED
  ret
MazeReadFile endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.CloseMenu
; Purpose:    Go on with the game.
; Arguments:  None.
; Return:     Nothing.

Method Application.CloseMenu, uses xsi
  SetObject xsi
  mov [xsi].dMenu, MENU_NONE
  OCall xsi.ReleaseKeys
  invoke GetForegroundWindow
  .if xax == [xsi].hWnd
    OCall xsi.CaptureMouse, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawMenu
; Purpose:    Write the open menu. DrawInfo has prepared the device context.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawMenu, uses xbx xdi xsi
  local cText[128]:CHR, Rct:RECT, dRows:DWORD, dHeight:DWORD, dColor:DWORD, pText:POINTER, dRow:DWORD
  local dRank:DWORD, dMinutes:DWORD, dSeconds:DWORD, dListTop:DWORD

  SetObject xsi
  mov xbx, [xsi].Camera.hDC
  OCall xsi.MenuRows
  mov dRows, eax
  imul eax, eax, MENU_ROW                               ;Height at a picture height of 720 pixels
  add eax, MENU_HEAD
  .if [xsi].dMenu == MENU_SCORES || [xsi].dMenu == MENU_NAME
    add eax, SCORE_COUNT*SCORE_ROW
  .endif
  imul eax, [xsi].dUnit
  shr eax, 4                                            ;/16, like Scaled
  mov dHeight, eax
  mov ecx, [xsi].Camera.dSizeY
  sub ecx, eax
  .if SIGN?
    xor ecx, ecx
  .endif
  shr ecx, 1
  mov Rct.left, 0
  m2m Rct.right, [xsi].Camera.dSizeX, eax
  mov Rct.top, ecx
  m2m Rct.bottom, [xsi].Camera.dSizeY, eax

  ;Heading
  c2m pText, $OfsCStr("M A Z E  3 D"), xax
  .if [xsi].dMenu == MENU_PAUSE
    c2m pText, $OfsCStr("The game waits"), xax
  .elseif [xsi].dMenu == MENU_LOAD
    c2m pText, offset szMenuLoad, xax
  .elseif [xsi].dMenu == MENU_SAVE
    c2m pText, offset szMenuSave, xax
  .elseif [xsi].dMenu == MENU_SCORES
    c2m pText, offset szMenuScores, xax
  .elseif [xsi].dMenu == MENU_NAME
    invoke wsprintf, addr cText, $OfsCStr("%u points. Your name:"), [xsi].dNewScore
    lea xax, cText
    mov pText, xax
  .endif
  invoke SelectObject, xbx, [xsi].hBigFont
  invoke WriteShadowText, xbx, pText, addr Rct, DT_CENTER or DT_TOP, $RGB(255, 206, 60)
  AddScaled Rct.top, MENU_HEAD

  .if [xsi].dMenu == MENU_NAME
    ;Name with a blinking cursor
    fld [xsi].r4MenuTime
    fadd st(0), st(0)
    fistp dRow
    c2m pText, $OfsCStr("%s_"), xax
    test dRow, 1
    .if !ZERO?
      c2m pText, $OfsCStr("%s "), xax
    .endif
    invoke wsprintf, addr cText, pText, addr [xsi].cPlayerName
    invoke WriteShadowText, xbx, addr cText, addr Rct, DT_CENTER or DT_TOP, $RGB(255, 255, 255)
    AddScaled Rct.top, MENU_ROW
    invoke SelectObject, xbx, [xsi].hTextFont
    SelectHint pText, "Type your name and press Enter or click", "Up, down: letter    Right: next    Left: remove    A: store"
    invoke WriteShadowText, xbx, pText, addr Rct, DT_CENTER or DT_TOP, $RGB(235, 220, 180)
    ExitMethod
  .endif

  .if [xsi].dMenu == MENU_SCORES
    invoke SelectObject, xbx, [xsi].hTextFont
    mov eax, [xsi].Camera.dSizeX                        ;Columns
    shr eax, 1
    mov Rct.left, eax
    mov Rct.right, eax
    AddScaled Rct.right, 200                            ;The table is 400 pixels wide
    sub Rct.left, eax
    mov dRank, 0
    .while dRank < SCORE_COUNT
      mov eax, dRank
      imul eax, eax, sizeof MAZESCORE
      lea xdi, [xsi + xax].$Obj(Application).Scores.Entries
      mov dColor, $RGB(235, 220, 180)
      mov eax, dRank
      .if eax == [xsi].dNewRank
        mov dColor, $RGB(120, 255, 160)
      .endif
      inc eax
      mov dRow, eax
      .if [xdi].MAZESCORE.dScore != 0
        invoke wsprintf, addr cText, $OfsCStr("%u.  %s"), dRow, addr [xdi].MAZESCORE.cName
        invoke WriteShadowText, xbx, addr cText, addr Rct, DT_LEFT or DT_TOP, dColor
        mov eax, [xdi].MAZESCORE.dSeconds
        xor edx, edx
        mov ecx, 60                                     ;Seconds per minute
        div ecx
        mov dMinutes, eax
        mov dSeconds, edx
        invoke wsprintf, addr cText, $OfsCStr("Level %u    %u:%02u"), [xdi].MAZESCORE.dLevel, dMinutes, dSeconds
        AddScaled Rct.left, 180
        invoke WriteShadowText, xbx, addr cText, addr Rct, DT_LEFT or DT_TOP, dColor
        SubScaled Rct.left, 180
        invoke wsprintf, addr cText, $OfsCStr("%u"), [xdi].MAZESCORE.dScore
        invoke WriteShadowText, xbx, addr cText, addr Rct, DT_RIGHT or DT_TOP, dColor
      .else
        invoke wsprintf, addr cText, $OfsCStr("%u.  -"), dRow
        invoke WriteShadowText, xbx, addr cText, addr Rct, DT_LEFT or DT_TOP, dColor
      .endif
      AddScaled Rct.top, SCORE_ROW
      inc dRank
    .endw
    mov Rct.left, 0
    m2m Rct.right, [xsi].Camera.dSizeX, eax
    invoke SelectObject, xbx, [xsi].hBigFont
  .endif

  ;Rows to choose from
  m2m [xsi].dMenuTop, Rct.top, eax
  .if [xsi].dMenu == MENU_LOAD || [xsi].dMenu == MENU_SAVE
    invoke SelectObject, xbx, [xsi].hTextFont
  .endif
  mov dRow, 0
  .while TRUE
    mov eax, dRow
    .break .if eax >= dRows
    c2m pText, offset szMenuBack, xcx
    .if [xsi].dMenu == MENU_TITLE
      lea xcx, MenuTitle
      mov xcx, [xcx + sizeof(POINTER)*xax]
      mov pText, xcx
      .if eax == 3 && [xsi].bSoundOn == FALSE
        c2m pText, offset szMenuSoundOff, xcx
      .endif
    .elseif [xsi].dMenu == MENU_PAUSE
      lea xcx, MenuPause
      mov xcx, [xcx + sizeof(POINTER)*xax]
      mov pText, xcx
    .elseif [xsi].dMenu != MENU_SCORES && eax < SAVE_SLOTS
      imul eax, eax, SLOT_CHARS*sizeof(CHR)
      lea xcx, [xsi + xax].$Obj(Application).cSlots
      mov pText, xcx
    .endif
    mov dColor, $RGB(190, 180, 150)
    mov eax, dRow
    .if eax == [xsi].dMenuItem
      mov dColor, $RGB(255, 255, 255)
      invoke wsprintf, addr cText, $OfsCStr("[  %s  ]"), pText
      lea xax, cText
      mov pText, xax
    .endif
    invoke WriteShadowText, xbx, pText, addr Rct, DT_CENTER or DT_TOP, dColor
    AddScaled Rct.top, MENU_ROW
    inc dRow
  .endw

  .if [xsi].pMenuNote != NULL
    invoke SelectObject, xbx, [xsi].hTextFont
    m2m Rct.top, [xsi].Camera.dSizeY, eax
    SubScaled Rct.top, 44                               ;Distance to the lower edge
    invoke WriteShadowText, xbx, [xsi].pMenuNote, addr Rct, DT_CENTER or DT_TOP, $RGB(255, 235, 170)
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.EndGame
; Purpose:    Finish the whole game: ask for a name if the score belongs to the best ones.
; Arguments:  None.
; Return:     Nothing.

Method Application.EndGame, uses xsi
  SetObject xsi
  m2m [xsi].dNewScore, [xsi].Game.dScore, eax
  m2m [xsi].dNewLevel, [xsi].dLevel, eax
  fld [xsi].r4SumTime
  fadd [xsi].Game.r4Clock
  fistp [xsi].dNewSeconds
  OCall xsi.ShowTitle
  mov eax, [xsi].dNewScore
  .if eax != 0 && eax > [xsi].Scores.Entries[(SCORE_COUNT - 1)*sizeof(MAZESCORE)].dScore
    OCall xsi.OpenMenu, MENU_NAME
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.LoadGame
; Purpose:    Load a saved game.
; Arguments:  Arg1: Slot, 0..SAVE_SLOTS - 1.
; Return:     eax = TRUE if succeeded.

Method Application.LoadGame, uses xbx xdi xsi, dSlot:DWORD
  local cName[32]:CHR, dResult:DWORD, dLeft:DWORD

  SetObject xsi
  MemAlloc sizeof(MAZESAVE)
  .if xax == NULL
    ExitMethod
  .endif
  mov xbx, xax
  invoke wsprintf, addr cName, $OfsCStr("\Maze3D_Save%u.dat"), dSlot
  invoke MazeReadFile, addr cName, xbx, sizeof(MAZESAVE), SAVE_MAGIC
  mov dResult, eax
  .if eax == SAVE_OK
    ;Values that are used as an index
    mov eax, [xbx].MAZESAVE.dLevel
    dec eax
    .if eax >= LEVEL_COUNT || [xbx].MAZESAVE.dItemCount > MAZE_MAX_ITEMS
      mov dResult, SAVE_DAMAGED
    .endif
  .endif
  .if dResult != SAVE_OK
    MemFree xbx
    c2m [xsi].pMenuNote, $OfsCStr("There is no saved game"), xax
    .if dResult == SAVE_DAMAGED
      c2m [xsi].pMenuNote, $OfsCStr("The file is damaged or from another version"), xax
    .endif
    xor eax, eax
    ExitMethod
  .endif

  OCall xsi.OpenLevel, [xbx].MAZESAVE.dLevel
  mov eax, [xbx].MAZESAVE.dLevelCheck
  .if eax != [xsi].Level.dCheck
    MemFree xbx
    OCall xsi.ShowTitle
    c2m [xsi].pMenuNote, $OfsCStr("The level was changed after the game was saved"), xax
    xor eax, eax
    ExitMethod
  .endif

  invoke MemClone, addr [xsi].r4PosX, addr [xbx].MAZESAVE.bPose, SAVE_POSE_SIZE
  invoke MemClone, addr [xsi].dSumRobots, addr [xbx].MAZESAVE.bSums, SAVE_SUM_SIZE
  invoke MemClone, addr [xsi].Game.sdHealth, addr [xbx].MAZESAVE.bGame, SAVE_GAME_SIZE
  invoke MemClone, addr [xsi].Game.dSeed, addr [xbx].MAZESAVE.bWorld, SAVE_WORLD_SIZE
  invoke MemClone, addr [xsi].Level.Items, addr [xbx].MAZESAVE.bItems, MAZE_MAX_ITEMS*sizeof(MAZEITEM)
  invoke MemClone, addr [xsi].Level.Doors, addr [xbx].MAZESAVE.bDoors, MAZE_MAX_DOORS*sizeof(MAZEDOOR)
  m2m [xsi].Level.dItemCount, [xbx].MAZESAVE.dItemCount, eax
  m2m [xsi].Level.dCrystalsTaken, [xbx].MAZESAVE.dTaken, eax
  m2m [xsi].Level.dSecretsFound, [xbx].MAZESAVE.dFound, eax
  mov [xsi].Game.dFlowCell, -1
  m2z [xsi].Game.r4Message                              ;The pointer to the text is not saved

  ;Cells that were seen. Picture 1 was the last one
  mov [xsi].Level.dPicture, 1
  mov xdi, [xsi].Level.pCells
  xor ecx, ecx
  .while ecx < MAZE_MAX_SIZE*MAZE_MAX_SIZE
    movzx eax, [xbx + xcx].MAZESAVE.bSeen
    mov [xdi].MAZECELL.dSeen, eax
    add xdi, sizeof MAZECELL
    inc ecx
  .endw
  MemFree xbx
  lea xbx, [xsi].Level.Doors
  m2m dLeft, [xsi].Level.dDoorCount, eax
  .while dLeft != 0
    mov edi, [xbx].MAZEDOOR.dState
    OCall [xsi].Level::MazeLevel.SetDoorState, xbx, edi
    add xbx, sizeof MAZEDOOR
    dec dLeft
  .endw
  OCall [xsi].Game::MazeGame.SetMessage, $OfsCStr("Game loaded")
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.MenuChoose
; Purpose:    Execute the selected row of the menu.
; Arguments:  None.
; Return:     Nothing.

Method Application.MenuChoose, uses xbx xsi
  SetObject xsi
  mov [xsi].pMenuNote, NULL
  mov ebx, [xsi].dMenuItem
  mov eax, [xsi].dMenu
  .if eax == MENU_TITLE
    .if ebx == 0
      m2z [xsi].r8Clock                                 ;Show the keys again
      OCall [xsi].Game::MazeGame.SetStart, 1
      OCall xsi.OpenLevel, 1
      OCall xsi.CloseMenu
    .elseif ebx == 1
      OCall xsi.OpenMenu, MENU_LOAD
    .elseif ebx == 2
      OCall xsi.OpenMenu, MENU_SCORES
    .elseif ebx == 3
      invoke PostMessage, [xsi].hWnd, WM_COMMAND, IDM_SOUND, 0
    .else
      invoke PostMessage, [xsi].hWnd, WM_COMMAND, IDM_EXIT, 0
    .endif

  .elseif eax == MENU_PAUSE
    .if ebx == 0
      OCall xsi.CloseMenu
    .elseif ebx == 1
      .if [xsi].Game.dState == GAME_PLAY
        OCall xsi.OpenMenu, MENU_SAVE
      .else
        c2m [xsi].pMenuNote, $OfsCStr("Only a running game can be saved"), xax
      .endif
    .elseif ebx == 2
      OCall xsi.OpenMenu, MENU_LOAD
    .elseif ebx == 3
      OCall xsi.OpenMenu, MENU_SCORES
    .else
      OCall xsi.EndGame
    .endif

  .elseif eax == MENU_LOAD && ebx < SAVE_SLOTS
    OCall xsi.LoadGame, ebx
    .if eax != FALSE
      OCall xsi.CloseMenu
    .endif

  .elseif eax == MENU_SAVE && ebx < SAVE_SLOTS
    OCall xsi.SaveGame, ebx
    c2m [xsi].pMenuNote, $OfsCStr("The file can not be written"), xcx
    .if eax != FALSE
      OCall xsi.CloseMenu
      OCall [xsi].Game::MazeGame.SetMessage, $OfsCStr("Game saved")
    .endif

  .elseif eax == MENU_NAME
    OCall xsi.StoreScore
    OCall xsi.OpenMenu, MENU_SCORES

  .else
    OCall xsi.MenuBack
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.MenuBack
; Purpose:    Leave the open menu.
; Arguments:  None.
; Return:     Nothing.

Method Application.MenuBack, uses xsi
  SetObject xsi
  mov eax, [xsi].dMenu
  .if eax == MENU_PAUSE
    OCall xsi.CloseMenu
  .elseif eax == MENU_NAME                              ;The score is not lost
    OCall xsi.StoreScore
    OCall xsi.OpenMenu, MENU_SCORES
  .elseif eax != MENU_TITLE
    OCall xsi.OpenMenu, [xsi].dMenuRoot
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.NameKey
; Purpose:    Write the name with the arrow keys or the game controller.
; Arguments:  Arg1: Virtual key code.
; Return:     Nothing.

Method Application.NameKey, uses xdi xsi, dKey:DWORD
  SetObject xsi
  lea xdi, [xsi].cPlayerName
  xor ecx, ecx
  .while CHR ptr [xdi + sizeof(CHR)*xcx] != 0
    inc ecx
  .endw
  .if dKey == VK_LEFT
    .if ecx != 0
      mov CHR ptr [xdi + sizeof(CHR)*xcx - sizeof(CHR)], 0
    .endif
  .elseif dKey == VK_RIGHT || ecx == 0                  ;New letter
    .if ecx < NAME_CHARS
      mov CHR ptr [xdi + sizeof(CHR)*xcx], "A"
      mov CHR ptr [xdi + sizeof(CHR)*xcx + sizeof(CHR)], 0
    .endif
  .else
    movzx eax, CHR ptr [xdi + sizeof(CHR)*xcx - sizeof(CHR)]
    .if eax >= "a" && eax <= "z"
      sub eax, 32                                       ;Capital letter
    .endif
    .if dKey == VK_UP
      .if eax == "Z"
        mov eax, " "
      .elseif eax >= "A" && eax < "Z"
        inc eax
      .else
        mov eax, "A"
      .endif
    .else
      .if eax == "A"
        mov eax, " "
      .elseif eax > "A" && eax <= "Z"
        dec eax
      .else
        mov eax, "Z"
      .endif
    .endif
    mov CHR ptr [xdi + sizeof(CHR)*xcx - sizeof(CHR)], ax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.MenuKey
; Purpose:    Use a key for the open menu.
; Arguments:  Arg1: Virtual key.
; Return:     Nothing.

Method Application.MenuKey, uses xbx xsi, dKey:DWORD
  SetObject xsi
  OCall xsi.MenuRows
  mov ebx, eax
  mov eax, dKey
  .if eax == VK_RETURN
    OCall xsi.MenuChoose
  .elseif eax == VK_ESCAPE
    OCall xsi.MenuBack
  .elseif [xsi].dMenu == MENU_NAME
    .if eax >= VK_LEFT && eax <= VK_DOWN
      OCall xsi.NameKey, dKey
    .endif
  .elseif ebx != 0
    mov ecx, [xsi].dMenuItem
    .if eax == VK_DOWN || eax == "S"
      inc ecx
      .if ecx >= ebx
        xor ecx, ecx
      .endif
    .elseif eax == VK_UP || eax == "W"
      .if ecx == 0
        mov ecx, ebx
      .endif
      dec ecx
    .elseif eax == VK_SPACE
      OCall xsi.MenuChoose
      ExitMethod
    .endif
    mov [xsi].dMenuItem, ecx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.MenuRowAt
; Purpose:    Find the row of the menu at a position of the mouse.
; Arguments:  Arg1: lParam of a mouse message.
; Return:     eax = Row or -1.

Method Application.MenuRowAt, uses xsi, lParam:LPARAM
  local dRows:DWORD, dTop:DWORD

  SetObject xsi
  OCall xsi.MenuRows
  mov dRows, eax
  movsx eax, WORD ptr lParam[2]
  sub eax, [xsi].dCaptionHeight
  sub eax, [xsi].dBarHeight                             ;Place in the picture
  sub eax, [xsi].dMenuTop
  .if SIGN?
    mov eax, -1
    ExitMethod
  .endif
  mov dTop, eax
  Scaled MENU_ROW
  mov ecx, eax
  mov eax, dTop
  xor edx, edx
  div ecx
  .if eax >= dRows
    mov eax, -1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.MenuRows
; Purpose:    Get the number of rows of the open menu.
; Arguments:  None.
; Return:     eax = Number of rows that can be selected.

Method Application.MenuRows, uses xsi
  SetObject xsi
  mov ecx, [xsi].dMenu
  mov eax, 5                                            ;Title and pause: 5, load and save: slots and "Back"
  .if ecx == MENU_NONE || ecx == MENU_NAME
    xor eax, eax
  .elseif ecx == MENU_SCORES
    mov eax, 1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnChar
; Purpose:    Event procedure for WM_CHAR message: name for the high scores.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnChar, uses xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].dMenu == MENU_NAME
    lea xdi, [xsi].cPlayerName
    xor ecx, ecx
    .while CHR ptr [xdi + sizeof(CHR)*xcx] != 0
      inc ecx
    .endw
    mov eax, DWORD ptr wParam
    .if eax == VK_BACK
      .if ecx != 0
        mov CHR ptr [xdi + sizeof(CHR)*xcx - sizeof(CHR)], 0
      .endif
    .elseif eax >= 32 && eax != 127 && ecx < NAME_CHARS ;No control characters
      mov CHR ptr [xdi + sizeof(CHR)*xcx], ax
      mov CHR ptr [xdi + sizeof(CHR)*xcx + sizeof(CHR)], 0
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnMouseMove
; Purpose:    Event procedure for WM_MOUSEMOVE message: select a row of the menu.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnMouseMove, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, DWORD ptr lParam
  .if [xsi].dMenu != MENU_NONE && eax != [xsi].dLastMouse  ;Windows sends some without a movement
    mov [xsi].dLastMouse, eax
    OCall xsi.MenuRowAt, lParam
    .if eax != -1
      mov [xsi].dMenuItem, eax
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OpenMenu
; Purpose:    Show a menu. The game waits.
; Arguments:  Arg1: MENU_xxx.
; Return:     Nothing.

Method Application.OpenMenu, uses xsi, dNumber:DWORD
  SetObject xsi
  mov eax, dNumber
  mov [xsi].dMenu, eax
  mov [xsi].dMenuItem, 0
  .if eax == MENU_TITLE || eax == MENU_PAUSE
    mov [xsi].dMenuRoot, eax
    mov [xsi].dNewRank, -1
  .elseif eax == MENU_LOAD || eax == MENU_SAVE
    OCall xsi.ReadSlots
  .endif
  OCall xsi.CaptureMouse, FALSE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ReadScores
; Purpose:    Read the high scores.
; Arguments:  None.
; Return:     Nothing.

Method Application.ReadScores, uses xsi
  SetObject xsi
  invoke MazeReadFile, $OfsCStr("\Maze3D_Scores.dat"), addr [xsi].Scores, sizeof(MAZESCORES), SCORE_MAGIC
  .if eax != SAVE_OK
    invoke MemZero, addr [xsi].Scores, sizeof(MAZESCORES)
    mov [xsi].Scores.dMagic, SCORE_MAGIC
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ReadSlots
; Purpose:    Describe the saved games for the menu.
; Arguments:  None.
; Return:     Nothing.

Method Application.ReadSlots, uses xbx xdi xsi
  local cName[32]:CHR, cHead[32]:CHR, dSlot:DWORD, dMinutes:DWORD, dSeconds:DWORD, dResult:DWORD
  local dYear:DWORD, dMonth:DWORD, dDay:DWORD, dHour:DWORD, dMinute:DWORD

  SetObject xsi
  MemAlloc sizeof(MAZESAVE)
  .if xax == NULL
    ExitMethod
  .endif
  mov xbx, xax
  lea xdi, [xsi].cSlots
  mov dSlot, 0
  .while dSlot < SAVE_SLOTS
    invoke wsprintf, addr cHead, $OfsCStr("Slot %u"), dSlot
    .if dSlot == 0
      invoke wsprintf, addr cHead, $OfsCStr("Quick save (F5)")
    .endif
    invoke wsprintf, addr cName, $OfsCStr("\Maze3D_Save%u.dat"), dSlot
    invoke MazeReadFile, addr cName, xbx, sizeof(MAZESAVE), SAVE_MAGIC
    mov dResult, eax
    .if eax == SAVE_OK
      mov eax, [xbx].MAZESAVE.dSeconds
      xor edx, edx
      mov ecx, 60                                       ;Seconds per minute
      div ecx
      mov dMinutes, eax
      mov dSeconds, edx
      for Item, <Year, Month, Day, Hour, Minute>
        movzx eax, [xbx].MAZESAVE.Date.w&Item
        mov d&Item, eax
      endm
      invoke wsprintf, xdi, $OfsCStr("%s:  level %u,  %u:%02u,  health %d,  %u-%02u-%02u  %02u:%02u"), addr cHead, \
                       [xbx].MAZESAVE.dLevel, dMinutes, dSeconds, [xbx].MAZESAVE.sdHealth, \
                       dYear, dMonth, dDay, dHour, dMinute
    .elseif eax == SAVE_MISSING
      invoke wsprintf, xdi, $OfsCStr("%s:  empty"), addr cHead
    .else
      invoke wsprintf, xdi, $OfsCStr("%s:  damaged"), addr cHead
    .endif
    add xdi, SLOT_CHARS*sizeof(CHR)
    inc dSlot
  .endw
  MemFree xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ReleaseKeys
; Purpose:    Forget all pressed keys and the trigger. Their release may go to another window. Stop
;             the vibration, because no picture may come for a while.
; Arguments:  None.
; Return:     Nothing.

Method Application.ReleaseKeys, uses xsi
  SetObject xsi
  invoke MemZero, addr [xsi].bKeys, 256                 ;256 = size of bKeys
  mov [xsi].bTrigger, FALSE
  OCall [xsi].Pad::XInputPad.StopRumble
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.SaveGame
; Purpose:    Save the running game.
; Arguments:  Arg1: Slot, 0..SAVE_SLOTS - 1.
; Return:     eax = TRUE if succeeded.

Method Application.SaveGame, uses xbx xdi xsi, dSlot:DWORD
  local cName[32]:CHR, dResult:DWORD

  SetObject xsi
  .if [xsi].Game.dState != GAME_PLAY
    xor eax, eax
    ExitMethod
  .endif
  MemAlloc sizeof(MAZESAVE)
  .if xax == NULL
    ExitMethod
  .endif
  mov xbx, xax
  invoke MemZero, xbx, sizeof(MAZESAVE)
  mov [xbx].MAZESAVE.dMagic, SAVE_MAGIC
  m2m [xbx].MAZESAVE.dLevel, [xsi].dLevel, eax
  m2m [xbx].MAZESAVE.dLevelCheck, [xsi].Level.dCheck, eax
  fld [xsi].r4SumTime
  fadd [xsi].Game.r4Clock
  fistp [xbx].MAZESAVE.dSeconds
  m2m [xbx].MAZESAVE.sdHealth, [xsi].Game.sdHealth, eax
  m2m [xbx].MAZESAVE.dScore, [xsi].Game.dScore, eax
  invoke GetLocalTime, addr [xbx].MAZESAVE.Date
  m2m [xbx].MAZESAVE.dItemCount, [xsi].Level.dItemCount, eax
  m2m [xbx].MAZESAVE.dTaken, [xsi].Level.dCrystalsTaken, eax
  m2m [xbx].MAZESAVE.dFound, [xsi].Level.dSecretsFound, eax
  invoke MemClone, addr [xbx].MAZESAVE.bPose, addr [xsi].r4PosX, SAVE_POSE_SIZE
  invoke MemClone, addr [xbx].MAZESAVE.bSums, addr [xsi].dSumRobots, SAVE_SUM_SIZE
  invoke MemClone, addr [xbx].MAZESAVE.bGame, addr [xsi].Game.sdHealth, SAVE_GAME_SIZE
  invoke MemClone, addr [xbx].MAZESAVE.bWorld, addr [xsi].Game.dSeed, SAVE_WORLD_SIZE
  invoke MemClone, addr [xbx].MAZESAVE.bItems, addr [xsi].Level.Items, MAZE_MAX_ITEMS*sizeof(MAZEITEM)
  invoke MemClone, addr [xbx].MAZESAVE.bDoors, addr [xsi].Level.Doors, MAZE_MAX_DOORS*sizeof(MAZEDOOR)
  mov xdi, [xsi].Level.pCells
  xor ecx, ecx
  .while ecx < MAZE_MAX_SIZE*MAZE_MAX_SIZE
    .if [xdi].MAZECELL.dSeen != 0
      mov [xbx + xcx].MAZESAVE.bSeen, 1
    .endif
    add xdi, sizeof MAZECELL
    inc ecx
  .endw
  invoke wsprintf, addr cName, $OfsCStr("\Maze3D_Save%u.dat"), dSlot
  invoke MazeWriteFile, addr cName, xbx, sizeof(MAZESAVE)
  mov dResult, eax
  MemFree xbx
  mov eax, dResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ShowTitle
; Purpose:    Show the title menu over a view of the first level.
; Arguments:  None.
; Return:     Nothing.

Method Application.ShowTitle, uses xsi
  SetObject xsi
  mov [xsi].pMenuNote, NULL
  OCall [xsi].Game::MazeGame.SetStart, 1
  OCall xsi.OpenLevel, 1
  OCall xsi.OpenMenu, MENU_TITLE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.StoreScore
; Purpose:    Insert the new score with the name of the player and write the file.
; Arguments:  None.
; Return:     Nothing.

Method Application.StoreScore, uses xbx xdi xsi
  SetObject xsi
  ;Place of the score
  lea xbx, [xsi].Scores.Entries
  xor edi, edi
  mov eax, [xsi].dNewScore
  .while edi < SCORE_COUNT
    .break .if eax > [xbx].MAZESCORE.dScore
    add xbx, sizeof MAZESCORE
    inc edi
  .endw
  .if edi < SCORE_COUNT
    mov [xsi].dNewRank, edi
    ;Move the others down
    mov edi, (SCORE_COUNT - 1)*sizeof(MAZESCORE)/4
    lea xcx, [xsi].Scores.Entries
    .while TRUE
      lea xax, [xcx + 4*xdi]
      .break .if xax <= xbx
      dec edi
      mov edx, DWORD ptr [xcx + 4*xdi]
      mov DWORD ptr [xax + sizeof(MAZESCORE) - 4], edx
    .endw
    invoke MemZero, xbx, sizeof(MAZESCORE)
    .if CHR ptr [xsi].cPlayerName == 0
      invoke StrCpy, addr [xsi].cPlayerName, $OfsCStr("Player")
    .endif
    invoke StrCpy, addr [xbx].MAZESCORE.cName, addr [xsi].cPlayerName
    m2m [xbx].MAZESCORE.dScore, [xsi].dNewScore, eax
    m2m [xbx].MAZESCORE.dLevel, [xsi].dNewLevel, eax
    m2m [xbx].MAZESCORE.dSeconds, [xsi].dNewSeconds, eax
    invoke MazeWriteFile, $OfsCStr("\Maze3D_Scores.dat"), addr [xsi].Scores, sizeof(MAZESCORES)
    .if eax == FALSE
      c2m [xsi].pMenuNote, $OfsCStr("The file can not be written"), xax
    .endif
  .endif
MethodEnd
