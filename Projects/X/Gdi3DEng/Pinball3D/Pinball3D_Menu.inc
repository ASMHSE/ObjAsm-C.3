; ==================================================================================================
; Title:      Pinball3D_Menu.inc
; Author:     G. Friedrich
; Version:    See Pinball3D.asm
; Purpose:    Title menu, pause menu, best scores and input of the name.
; Notes:      - The object is defined in Pinball3D_Main.inc.
;             - The menus work with the keys, the game controller and the mouse.
; ==================================================================================================

.const
CStr szView0,      "whole table"
CStr szView1,      "follows the ball"
CStr szView2,      "from above"
CStr szOn,         "on"
CStr szOff,        "off"
align @WordSize
ViewNames         POINTER   offset szView0, offset szView1, offset szView2
MenuTitle         DWORD     ITEM_PLAY, ITEM_VIEW, ITEM_SOUND, ITEM_RUMBLE, ITEM_SCORES, ITEM_QUIT
MenuPause         DWORD     ITEM_GOON, ITEM_NEW, ITEM_VIEW, ITEM_SOUND, ITEM_RUMBLE, ITEM_END

.code

; --------------------------------------------------------------------------------------------------
; Method:     Application.CurrentMenu
; Purpose:    Find out which menu or page is shown.
; Arguments:  None.
; Return:     eax = MENU_xxx.

Method Application.CurrentMenu, uses xsi
  SetObject xsi
  mov eax, [xsi].dPage
  .if eax == MENU_NONE
    .if [xsi].bPause != FALSE
      mov eax, MENU_PAUSE
    .elseif [xsi].Game.dState == STATE_DEMO
      mov eax, MENU_TITLE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.IsFrozen
; Purpose:    Find out if the game waits. Then the picture is dark behind the texts.
; Arguments:  None.
; Return:     eax = TRUE if it waits.

Method Application.IsFrozen, uses xsi
  SetObject xsi
  mov ecx, $32($OCall(xsi.CurrentMenu))
  xor eax, eax
  .if ecx != MENU_NONE && ecx != MENU_TITLE
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawCentered
; Purpose:    Write a line in the middle of the window.
; Arguments:  Arg1: -> Text.
;             Arg2: Font.
;             Arg3: Distance to the middle of the window, at a picture height of 720 pixels.
;             Arg4: Color.
; Return:     Nothing.

Method Application.DrawCentered, uses xsi, pText:POINTER, hFont:HFONT, sdTop:SDWORD, dColor:DWORD
  local Rct:RECT

  SetObject xsi
  invoke SetRect, addr Rct, 0, 0, [xsi].View.dWinX, [xsi].View.dWinY
  mov eax, [xsi].dUnit
  imul eax, sdTop
  sar eax, 4
  mov ecx, [xsi].View.dWinY
  shr ecx, 1
  add eax, ecx
  mov Rct.top, eax
  invoke SelectObject, [xsi].View.hShow, hFont
  invoke WriteShadowText, [xsi].View.hShow, pText, addr Rct, DT_CENTER or DT_TOP or DT_SINGLELINE, dColor
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawMenu
; Purpose:    Write the lines of a menu.
; Arguments:  Arg1: MENU_TITLE or MENU_PAUSE.
; Return:     Nothing.

Method Application.DrawMenu, uses xbx xdi xsi, dMenu:DWORD
  local cText[64]:CHR, Rct:RECT, pValue:POINTER, pName:POINTER, dColor:DWORD, sdLeft:SDWORD

  SetObject xsi
  .if dMenu == MENU_TITLE
    LeftSide 112
    lea xdi, MenuTitle
  .else
    invoke SetRect, addr Rct, 0, 0, [xsi].View.dWinX, [xsi].View.dWinY
    mov eax, Rct.right
    shr eax, 1
    mov Rct.left, eax
    Scaled 110
    sub Rct.left, eax
    mov eax, Rct.bottom
    shr eax, 1
    mov Rct.top, eax
    Scaled 90
    sub Rct.top, eax
    lea xdi, MenuPause
  .endif
  m2m sdLeft, Rct.left, eax
  invoke SelectObject, [xsi].View.hShow, [xsi].hMenuFont
  xor ebx, ebx
  .while ebx < MENU_ITEMS
    c2m pValue, NULL, xax
    mov eax, [xdi + 4*xbx]
    .if eax == ITEM_PLAY
      c2m pName, $OfsCStr("Play"), xcx
    .elseif eax == ITEM_GOON
      c2m pName, $OfsCStr("Go on"), xcx
    .elseif eax == ITEM_NEW
      c2m pName, $OfsCStr("New game"), xcx
    .elseif eax == ITEM_SCORES
      c2m pName, $OfsCStr("High scores"), xcx
    .elseif eax == ITEM_QUIT
      c2m pName, $OfsCStr("Quit"), xcx
    .elseif eax == ITEM_END
      c2m pName, $OfsCStr("End this game"), xcx
    .elseif eax == ITEM_VIEW
      c2m pName, $OfsCStr("View"), xcx
      mov eax, [xsi].View.dView
      lea xcx, ViewNames
      m2m pValue, [xcx + sizeof(POINTER)*xax], xdx
    .else
      c2m pName, $OfsCStr("Sound"), xcx
      mov ecx, [xsi].bSoundOn
      .if eax == ITEM_RUMBLE
        c2m pName, $OfsCStr("Vibration"), xcx
        mov ecx, [xsi].bRumble
      .endif
      .if ecx != FALSE
        c2m pValue, offset szOn, xax
      .else
        c2m pValue, offset szOff, xax
      .endif
    .endif
    .if pValue != NULL
      invoke wsprintf, addr cText, $OfsCStr("%s: %s"), pName, pValue
    .else
      invoke lstrcpyn, addr cText, pName, 64            ;64 = size of cText
    .endif
    mov dColor, COLOR_TEXT
    m2m Rct.left, sdLeft, eax
    .if ebx == [xsi].dChoice
      mov dColor, COLOR_LIME
      Scaled 10
      add Rct.left, eax
    .endif
    Scaled 32
    add eax, Rct.top
    mov Rct.bottom, eax
    ;Place for the mouse
    imul eax, ebx, sizeof RECT
    lea xcx, [xsi + xax].$Obj(Application).ItemPlace
    m2m [xcx].RECT.left, sdLeft, eax
    m2m [xcx].RECT.top, Rct.top, eax
    m2m [xcx].RECT.bottom, Rct.bottom, eax
    Scaled 220
    add eax, sdLeft
    mov [xcx].RECT.right, eax
    invoke WriteShadowText, [xsi].View.hShow, addr cText, addr Rct, DT_LEFT or DT_TOP or DT_SINGLELINE or DT_NOCLIP, dColor
    m2m Rct.top, Rct.bottom, eax
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawScores
; Purpose:    Write the list of the best scores.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawScores, uses xbx xdi xsi
  local cText[32]:CHR, Rct:RECT, dColor:DWORD, sdLeft:SDWORD, sdRight:SDWORD, pHint:POINTER

  SetObject xsi
  OCall xsi.DrawCentered, $OfsCStr("High scores"), [xsi].hHugeFont, -270, COLOR_SAND
  invoke SelectObject, [xsi].View.hShow, [xsi].hBigFont
  mov ebx, [xsi].View.dWinX
  shr ebx, 1
  Scaled 250
  mov ecx, ebx
  sub ecx, eax
  mov sdLeft, ecx
  add ebx, eax
  mov sdRight, ebx
  mov ebx, [xsi].View.dWinY
  shr ebx, 1
  Scaled 180
  sub ebx, eax
  mov Rct.top, ebx
  m2m Rct.bottom, [xsi].View.dWinY, eax
  lea xdi, [xsi].Scores.Entries
  xor ebx, ebx
  .while ebx < SCORE_COUNT
    mov dColor, COLOR_TEXT
    .if ebx == [xsi].dPlace
      mov dColor, COLOR_LIME
    .endif
    m2m Rct.left, sdLeft, eax
    m2m Rct.right, sdRight, eax
    lea eax, [xbx + 1]
    invoke wsprintf, addr cText, $OfsCStr("%u"), eax
    invoke WriteShadowText, [xsi].View.hShow, addr cText, addr Rct, DT_LEFT or DT_TOP or DT_SINGLELINE, dColor
    Scaled 50
    add Rct.left, eax
    .if [xdi].PINSCORE.dScore != 0
      invoke WriteShadowText, [xsi].View.hShow, addr [xdi].PINSCORE.cName, addr Rct, DT_LEFT or DT_TOP or DT_SINGLELINE, dColor
      invoke ScoreText, addr cText, [xdi].PINSCORE.dScore
      invoke WriteShadowText, [xsi].View.hShow, addr cText, addr Rct, DT_RIGHT or DT_TOP or DT_SINGLELINE, dColor
    .endif
    Scaled 44
    add Rct.top, eax
    add xdi, sizeof PINSCORE
    inc ebx
  .endw
  SelectHint pHint, "Enter or click: back", "Button A: back"
  OCall xsi.DrawCentered, pHint, [xsi].hMenuFont, 215, COLOR_SAND
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawName
; Purpose:    Write the page for the name of the player.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawName, uses xsi
  local cText[64]:CHR, pHint:POINTER, dNumber:DWORD

  SetObject xsi
  mov eax, [xsi].dPlace
  inc eax
  mov dNumber, eax
  OCall xsi.DrawCentered, $OfsCStr("New high score"), [xsi].hHugeFont, -190, COLOR_SAND
  invoke ScoreText, addr cText, [xsi].Game.dScore
  OCall xsi.DrawCentered, addr cText, [xsi].hHugeFont, -110, COLOR_TEXT
  invoke wsprintf, addr cText, $OfsCStr("Place %u. Your name:"), dNumber
  OCall xsi.DrawCentered, addr cText, [xsi].hMenuFont, -20, COLOR_SOFT
  invoke wsprintf, addr cText, $OfsCStr("%s_"), addr [xsi].cName
  OCall xsi.DrawCentered, addr cText, [xsi].hHugeFont, 10, COLOR_LIME
  SelectHint pHint, "Type the name", "Up, Down: letter    Right: next    Left: delete"
  OCall xsi.DrawCentered, pHint, [xsi].hMenuFont, 100, COLOR_SOFT
  SelectHint pHint, "Enter or click: ready", "Button A: ready"
  OCall xsi.DrawCentered, pHint, [xsi].hMenuFont, 135, COLOR_SAND
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.CheckScore
; Purpose:    A moment after the end of a game: ask for the name if the score is good enough.
; Arguments:  Arg1: Time step [s].
; Return:     Nothing.

Method Application.CheckScore, uses xsi, r4Step:REAL4
  SetObject xsi
  .if [xsi].Game.dState == STATE_OVER && [xsi].bScoreDone == FALSE && [xsi].dPage == MENU_NONE
    ;r4OverTime = r4OverTime + r4Step
    movss xmm0, [xsi].r4OverTime
    addss xmm0, r4Step
    movss [xsi].r4OverTime, xmm0
    ;If r4OverTime > 1.5
    movss xmm0, $CReal4(1.5)
    comiss xmm0, [xsi].r4OverTime
    .if CARRY?
      mov [xsi].bScoreDone, TRUE
      mov [xsi].dPlace, $32($OCall([xsi].Scores::PinScores.FindPlace, [xsi].Game.dScore))
      .if eax < SCORE_COUNT
        mov [xsi].dPage, MENU_NAME
        mov [xsi].bNewName, TRUE
        m2z [xsi].r4OverTime                            ;Now the time of the page
        invoke lstrcpyn, addr [xsi].cName, addr [xsi].Scores.cLast, NAME_LENGTH + 1
        OCall [xsi].Game::PinGame.PlaySound, SND_SAVED, $CReal4(0.6), $CReal4(1.0)
      .endif
    .endif
  .elseif [xsi].dPage == MENU_NAME
    ;r4OverTime = min(r4OverTime + r4Step, 9)
    movss xmm0, [xsi].r4OverTime
    addss xmm0, r4Step
    minss xmm0, $CReal4(9.0)
    movss [xsi].r4OverTime, xmm0
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.StoreName
; Purpose:    Put the score with the name in the list and show the list.
; Arguments:  None.
; Return:     Nothing.

Method Application.StoreName, uses xsi
  SetObject xsi
  .if CHR ptr [xsi].cName == 0
    invoke lstrcpyn, addr [xsi].cName, $OfsCStr("Player"), NAME_LENGTH + 1
  .endif
  mov [xsi].dPlace, $32($OCall([xsi].Scores::PinScores.Insert, [xsi].Game.dScore, addr [xsi].cName))
  mov [xsi].dPage, MENU_SCORES
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ChangeName
; Purpose:    Edit the name.
; Arguments:  Arg1: Character that is added, 8 = delete the last one.
; Return:     Nothing.

Method Application.ChangeName, uses xbx xsi, dChar:DWORD
  SetObject xsi
  inc [xsi].dNameChange
  mov ebx, $32($invoke(lstrlen, addr [xsi].cName))
  mov eax, dChar
  .if eax == 8
    .if ebx != 0
      dec ebx
    .endif
    xor eax, eax
  .elseif [xsi].bNewName != FALSE                       ;The first character replaces the last name
    xor ebx, ebx
  .elseif ebx >= NAME_LENGTH
    ExitMethod
  .endif
  mov [xsi].bNewName, FALSE
  lea xcx, [xsi + sizeof(CHR)*xbx].$Obj(Application).cName
  if sizeof(CHR) eq 2
    mov [xcx], ax
  else
    mov [xcx], al
  endif
  .if eax != 0
    mov CHR ptr [xcx + sizeof CHR], 0
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.TurnLetter
; Purpose:    Game controller: replace the last letter by the next or by the previous one.
; Arguments:  Arg1: 1 or -1.
; Return:     Nothing.

Method Application.TurnLetter, uses xbx xsi, sdStep:SDWORD
  SetObject xsi
  inc [xsi].dNameChange
  mov [xsi].bNewName, FALSE
  mov ebx, $32($invoke(lstrlen, addr [xsi].cName))
  .if ebx == 0
    mov CHR ptr [xsi].cName[sizeof CHR], 0
    mov eax, "A"
  .else
    dec ebx
    movzx eax, CHR ptr [xsi + sizeof(CHR)*xbx].$Obj(Application).cName
    .if eax >= "a" && eax <= "z"
      sub eax, "a" - "A"
    .endif
    ;Order: A..Z, 0..9, space
    add eax, sdStep
    .if eax == "Z" + 1
      mov eax, "0"
    .elseif eax == "0" - 1
      mov eax, "Z"
    .elseif eax == "9" + 1
      mov eax, " "
    .elseif eax == " " - 1
      mov eax, "9"
    .elseif eax == " " + 1 || eax < "0" || eax > "Z" || (eax > "9" && eax < "A" - 1)
      mov eax, "A"
    .elseif eax == "A" - 1
      mov eax, " "
    .endif
  .endif
  lea xcx, [xsi + sizeof(CHR)*xbx].$Obj(Application).cName
  if sizeof(CHR) eq 2
    mov [xcx], ax
  else
    mov [xcx], al
  endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.UseItem
; Purpose:    Do what the selected line of the menu says.
; Arguments:  Arg1: Direction, -1 or 1. 0 = Enter.
; Return:     Nothing.

Method Application.UseItem, uses xbx xsi, sdWay:SDWORD
  SetObject xsi
  OCall xsi.CurrentMenu
  lea xcx, MenuTitle
  .if eax == MENU_PAUSE
    lea xcx, MenuPause
  .elseif eax != MENU_TITLE
    ExitMethod
  .endif
  mov eax, [xsi].dChoice
  mov ebx, [xcx + 4*xax]
  xor ecx, ecx
  .if ebx == ITEM_VIEW
    mov ecx, IDM_NEXT_VIEW
    .if sdWay == -1
      mov ecx, IDM_LAST_VIEW
    .endif
  .elseif ebx == ITEM_SOUND
    mov ecx, IDM_SOUND
  .elseif ebx == ITEM_RUMBLE
    mov ecx, IDM_RUMBLE
  .elseif sdWay != 0                                    ;These have no values
  .elseif ebx == ITEM_PLAY || ebx == ITEM_NEW
    mov ecx, IDM_RESTART
  .elseif ebx == ITEM_GOON
    mov ecx, IDM_PAUSE
  .elseif ebx == ITEM_SCORES
    mov ecx, IDM_SCORES
  .elseif ebx == ITEM_QUIT
    mov ecx, IDM_EXIT
  .elseif ebx == ITEM_END
    mov ecx, IDM_END
  .endif
  .if ecx != 0
    mov eax, ecx
    invoke PostMessage, [xsi].hWnd, WM_COMMAND, eax, 0
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.MenuKey
; Purpose:    Use a menu or a page.
; Arguments:  Arg1: Virtual key code.
; Return:     Nothing.

Method Application.MenuKey, uses xbx xsi, dKey:DWORD
  SetObject xsi
  mov ebx, dKey
  OCall xsi.CurrentMenu
  .if eax == MENU_NAME
    .if ebx == VK_RETURN || ebx == VK_ESCAPE
      ;It was pressed for the game
      ;If r4OverTime > 0.7
      movss xmm0, $CReal4(0.7)
      comiss xmm0, [xsi].r4OverTime
      .if CARRY?
        OCall xsi.StoreName
      .endif
    .endif
  .elseif eax == MENU_SCORES
    .if ebx == VK_RETURN || ebx == VK_ESCAPE || ebx == VK_SPACE
      mov [xsi].dPage, MENU_NONE
      .if [xsi].Game.dState == STATE_OVER
        mov [xsi].Game.dState, STATE_DEMO               ;To the title
      .endif
    .endif
  .elseif ebx == VK_UP
    dec [xsi].dChoice
    .if SIGN?
      mov [xsi].dChoice, MENU_ITEMS - 1
    .endif
  .elseif ebx == VK_DOWN
    inc [xsi].dChoice
    .if [xsi].dChoice >= MENU_ITEMS
      mov [xsi].dChoice, 0
    .endif
  .elseif ebx == VK_LEFT
    OCall xsi.UseItem, -1
  .elseif ebx == VK_RIGHT
    OCall xsi.UseItem, 1
  .elseif ebx == VK_RETURN || ebx == VK_SPACE
    OCall xsi.UseItem, 0
  .elseif ebx == VK_ESCAPE && eax == MENU_PAUSE
    invoke PostMessage, [xsi].hWnd, WM_COMMAND, IDM_PAUSE, 0
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.FindItem
; Purpose:    Find the line of the menu below the mouse.
; Arguments:  Arg1: lParam of a mouse message.
; Return:     eax = Index, MENU_ITEMS if there is none.

Method Application.FindItem, uses xbx xsi, lParam:LPARAM
  local sdX:SDWORD, sdY:SDWORD

  SetObject xsi
  movsx eax, SWORD ptr lParam[0]
  mov sdX, eax
  movsx eax, SWORD ptr lParam[2]
  sub eax, [xsi].dCaptionHeight
  sub eax, [xsi].dBarHeight
  mov sdY, eax                                          ;Place in the picture
  mov ebx, MENU_ITEMS
  OCall xsi.CurrentMenu
  .if eax == MENU_TITLE || eax == MENU_PAUSE
    xor ebx, ebx
    lea xcx, [xsi].ItemPlace
    .while ebx < MENU_ITEMS
      mov eax, sdX
      mov edx, sdY
      .break .if SDWORD ptr eax >= [xcx].RECT.left && SDWORD ptr eax < [xcx].RECT.right && SDWORD ptr edx >= [xcx].RECT.top && SDWORD ptr edx < [xcx].RECT.bottom
      add xcx, sizeof RECT
      inc ebx
    .endw
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnChar
; Purpose:    Event procedure for WM_CHAR message: input of the name.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnChar, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].dPage == MENU_NAME
    movzx ebx, WORD ptr wParam
    ;The player may still use the flippers
    ;If r4OverTime > 0.7
    movss xmm0, $CReal4(0.7)
    comiss xmm0, [xsi].r4OverTime
    .if CARRY?
      .if ebx == 8 || ebx == " " || ebx == "-" || ebx == "."
        OCall xsi.ChangeName, ebx
      .elseif ebx > " "
        .if $32($invoke(IsCharAlphaNumeric, bx)) != FALSE
          OCall xsi.ChangeName, ebx
        .endif
      .endif
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnMouseMove
; Purpose:    Event procedure for WM_MOUSEMOVE message: select a line of the menu.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnMouseMove, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, DWORD ptr lParam
  .if eax != [xsi].dMouse                               ;Windows sends it without a movement too
    mov [xsi].dMouse, eax
    OCall xsi.FindItem, lParam
    .if eax < MENU_ITEMS
      mov [xsi].dChoice, eax
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ChooseView
; Purpose:    Change the view of the table.
; Arguments:  Arg1: VIEW_xxx.
; Return:     Nothing.

Method Application.ChooseView, uses xbx xdi xsi, dNumber:DWORD
  local dWide:DWORD, dHigh:DWORD

  SetObject xsi
  mov ebx, [xsi].View.dView
  .if ebx != dNumber
    m2m dWide, [xsi].View.dWinX, eax
    m2m dHigh, [xsi].View.dWinY, eax
    OCall xsi.StopRolling                               ;The first time takes a moment
    OCall [xsi].View::PinView.SetView, dNumber
    .if eax != FALSE && dWide != 0
      OCall [xsi].View::PinView.SetSize, dWide, dHigh
      .if eax == FALSE                                  ;Not enough memory: back
        OCall [xsi].View::PinView.SetView, ebx
        OCall [xsi].View::PinView.SetSize, dWide, dHigh
      .endif
      OCall xsi.MakeFonts
    .endif
    OCall xsi.ShowChecks
    OCall xsi.WriteOptions
  .endif
MethodEnd
