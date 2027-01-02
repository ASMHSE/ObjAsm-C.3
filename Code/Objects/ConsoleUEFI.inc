; ==================================================================================================
; Title:   ConsoleUEFI.inc
; Author:  Héctor S. Enrique
; Version: 1.1.1
; Purpose: GraphicsUEFI support:
;          ObjAsm support for graphic console Application.
; Version: Version 1.1.1, January 2027
;            - DrawStrCon marked too many lines as changed: OCall overwrites ecx.
;          Version 1.1.0, December 2026
;            - One shared copy for all projects.
;            - Uses ScreenUEFI: mode selection, all pixel formats.
;            - Only changed lines are copied to the screen, see Update.
;            - New methods Done, SetResolution and Update.
;          Version 1.0.0, June 2022
;            - Initial release.
; Note:    Needs MakeObjects PixelUEFI, CharsUEFI, ScreenUEFI.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Object:     ConsoleUEFI
; Purpose:    Text output in graphic mode. It doesn't need the firmware console. If the screen has
;             a frame buffer (Screen.IsDirect), it also works after ExitUefiBoot.
; Note:       All drawings are made in a pixel buffer. DrawStrCon calls Update to show them. After
;             drawing with the methods of PixelUEFI or CharsUEFI call Blt.

Object ConsoleUEFI, , CharsUEFI
    RedefineMethod  Done
    VirtualMethod   InitBoot, POINTER               ;-> Boot services
    VirtualMethod   Blt                             ;Copy the whole buffer to the screen
    VirtualMethod   Update                          ;Copy only the changed lines to the screen
    VirtualMethod   ClearScreen
    VirtualMethod   SetResolution, DWORD, DWORD     ;Width, height

    VirtualMethod   DrawStrCon, POINTER
    VirtualMethod   Tab
    VirtualMethod   Cr
    VirtualMethod   Lf
    VirtualMethod   Scroll

    VirtualMethod   SetPos, DWORD, DWORD
    VirtualMethod   SetForeground, DWORD
    VirtualMethod   SetBackground, DWORD

    Private
    VirtualMethod   AllocBuffer
    VirtualMethod   MarkLines, DWORD, DWORD         ;First pixel line, number of lines
    PrivateEnd

    Embed           Screen, ScreenUEFI

    DefineVariable  dBackground, DWORD, 0880000h
    DefineVariable  dForeground, DWORD, 0FFFFFFh

    DefineVariable  curX, DWORD, 0                  ;Character position
    DefineVariable  curY, DWORD, 0
    DefineVariable  maxCurX, DWORD, 0               ;Last column
    DefineVariable  maxCurY, DWORD, 0               ;Last row

    DefineVariable  dChgTop, DWORD, -1              ;First changed pixel line
    DefineVariable  dChgEnd, DWORD, 0               ;Last changed pixel line + 1
ObjectEnd

if IMPLEMENT

; --------------------------------------------------------------------------------------------------
; Method:     ConsoleUEFI.AllocBuffer
; Purpose:    Allocate the pixel buffer for the current screen size.
; Arguments:  None.
; Return:     xax = EFI status.

Method ConsoleUEFI.AllocBuffer, uses xbx xsi
    local dSizeX:DWORD, dSizeY:DWORD, xLine:XWORD

    SetObject xsi
    .if [xsi].pPixels != NULL
        invoke MemFree_UEFI, [xsi].pPixels
        mov [xsi].pPixels, NULL
    .endif

    m2m dSizeY, [xsi].Screen.dHeight, eax
    mov eax, [xsi].Screen.dWidth
    mov dSizeX, eax
    shl eax, 2
    mov xLine, xax
    mul dSizeY
    invoke MemAlloc_UEFI, 0, eax, EFI_MEMORY_TYPE_EfiLoaderData
    .if xax == NULL
        mov xax, EFI_OUT_OF_RESOURCES
    .else
        mov xbx, xax
        ACall xsi.Init, xbx, dSizeX, dSizeY, xLine

        lea xbx, psf2i
        xor edx, edx
        mov ecx, [xbx].PSF_font._width
        inc ecx
        mov eax, dSizeX
        div ecx
        dec eax
        mov [xsi].maxCurX, eax

        xor edx, edx
        mov ecx, [xbx].PSF_font.height
        inc ecx
        mov eax, dSizeY
        div ecx
        dec eax
        mov [xsi].maxCurY, eax

        xor eax, eax
        mov [xsi].curX, eax
        mov [xsi].curY, eax                         ;xax = EFI_SUCCESS
    .endif
MethodEnd

Method ConsoleUEFI.Blt, uses xsi
    SetObject xsi
    OCall xsi.MarkLines, 0, [xsi].dHeight
    OCall xsi.Update
MethodEnd

Method ConsoleUEFI.ClearScreen, uses xsi
    SetObject xsi
    OCall xsi.FillBkGnd, [xsi].dBackground
    OCall xsi.Blt
MethodEnd

Method ConsoleUEFI.Cr
    SetObject xcx
    mov [xcx].curX, 0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ConsoleUEFI.Done
; Purpose:    Release the pixel buffer.
; Arguments:  None.
; Return:     Nothing.
; Note:       Don't destroy this object after ExitUefiBoot. There is no memory management any more.

Method ConsoleUEFI.Done, uses xsi
    SetObject xsi
    .if [xsi].pPixels != NULL
        invoke MemFree_UEFI, [xsi].pPixels
        mov [xsi].pPixels, NULL
    .endif
    OCall [xsi].Screen::ScreenUEFI.Done
    ACall xsi.Done
MethodEnd

Method ConsoleUEFI.DrawStrCon, uses xdi xsi xbx, pString:POINTER
    local x1:DWORD, y1:DWORD

    SetObject xsi
    mov xdi, pString
    lea xbx, psf2i

    .while CHR ptr [xdi] != 0
        mov eax, [xsi].curX
        .if eax > [xsi].maxCurX                     ;Continue on the next line
            OCall xsi.Cr
            OCall xsi.Lf
        .endif
        mov eax, [xbx].PSF_font.height
        inc eax
        mul [xsi].curY
        mov y1, eax
        OCall xsi.MarkLines, eax, [xbx].PSF_font.height   ;Not ecx, OCall needs it for the instance
        mov eax, [xbx].PSF_font._width
        inc eax
        mul [xsi].curX
        mov x1, eax
        mov r10w, WORD ptr [xdi]
        OCall xsi.putchar, r10w, x1, y1, [xsi].dForeground, 0
        inc [xsi].curX
        add xdi, sizeof(CHR)
    .endw
    OCall xsi.Update
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ConsoleUEFI.InitBoot
; Purpose:    Locate the screen and allocate the pixel buffer.
; Arguments:  Arg1: -> Boot services (not used any more).
; Return:     xax = EFI status.
; Note:       If [xsi].Screen.IsDirect returns FALSE, the console only works until ExitUefiBoot.

Method ConsoleUEFI.InitBoot, uses xsi, pBoot:POINTER
    SetObject xsi
    OCall [xsi].Screen::ScreenUEFI.Init, xsi
    .if xax != EFI_SUCCESS
        PrintLn "Loading Graphics_Output_Protocol error!"
        mov xax, EFI_NOT_FOUND
    .else
        OCall xsi.AllocBuffer
        .if xax != EFI_SUCCESS
            PrintLn "Not enough memory for the screen buffer!"
            mov xax, EFI_OUT_OF_RESOURCES
        .endif
    .endif
MethodEnd

Method ConsoleUEFI.Lf, uses xsi
    SetObject xsi
    mov eax, [xsi].maxCurY
    .if eax > [xsi].curY
        inc [xsi].curY
    .else
        OCall xsi.Scroll
    .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ConsoleUEFI.MarkLines
; Purpose:    Mark pixel lines as changed.
; Arguments:  Arg1: First line.
;             Arg2: Number of lines.
; Return:     Nothing.

Method ConsoleUEFI.MarkLines, , dFirst:DWORD, dCount:DWORD
    SetObject xcx
    mov eax, dFirst
    .if eax < [xcx].dChgTop
        mov [xcx].dChgTop, eax
    .endif
    add eax, dCount
    .if eax > [xcx].dChgEnd
        mov [xcx].dChgEnd, eax
    .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ConsoleUEFI.Scroll
; Purpose:    Move the text one row up and clear the last row. Shown by the next Update.
; Arguments:  None.
; Return:     Nothing.

Method ConsoleUEFI.Scroll, uses xdi xsi xbx
    local dRowSize:DWORD

    SetObject xbx
    .if [xbx].pPixels != NULL
        lea xcx, psf2i
        mov eax, [xcx].PSF_font.height
        inc eax
        mul [xbx].dDelta
        mov dRowSize, eax                           ;BYTEs per text row

        cld
        mov xdi, [xbx].pPixels
        lea xsi, [xdi + xax]
        mov ecx, [xbx].dSizeImage
        sub ecx, eax
        shr ecx, 2
        rep movsd                                   ;Lower to higher addresses

        mov ecx, dRowSize
        shr ecx, 2
        mov eax, [xbx].dBackground
        RGB2BGR eax
        rep stosd                                   ;xdi -> last row

        OCall xbx.MarkLines, 0, [xbx].dHeight
    .endif
MethodEnd

Method ConsoleUEFI.SetBackground, , c1:DWORD
    SetObject xcx
    m2m [xcx].dBackground, c1, eax
MethodEnd

Method ConsoleUEFI.SetForeground, , c1:DWORD
    SetObject xcx
    m2m [xcx].dForeground, c1, eax
MethodEnd

Method ConsoleUEFI.SetPos, , x1:DWORD, y1:DWORD
    SetObject xcx
    m2m [xcx].curX, x1, eax
    m2m [xcx].curY, y1, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ConsoleUEFI.SetResolution
; Purpose:    Change the screen resolution and clear the screen.
; Arguments:  Arg1: Width in pixels.
;             Arg2: Height in pixels.
; Return:     xax = EFI status, EFI_NOT_FOUND if the screen doesn't have this resolution.

Method ConsoleUEFI.SetResolution, uses xsi, dSizeX:DWORD, dSizeY:DWORD
    SetObject xsi
    OCall [xsi].Screen::ScreenUEFI.SetResolution, dSizeX, dSizeY
    .if xax == EFI_SUCCESS
        OCall xsi.AllocBuffer
        .if xax == EFI_SUCCESS
            OCall xsi.ClearScreen
            xor eax, eax
        .endif
    .endif
MethodEnd

Method ConsoleUEFI.Tab
    SetObject xcx
    add [xcx].curX, 4
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ConsoleUEFI.Update
; Purpose:    Copy the changed lines of the pixel buffer to the screen.
; Arguments:  None.
; Return:     xax = EFI status.

Method ConsoleUEFI.Update, uses xsi
    local dTop:DWORD, dCount:DWORD

    SetObject xsi
    xor eax, eax
    mov ecx, [xsi].dChgTop
    mov edx, [xsi].dChgEnd
    .if [xsi].pPixels != NULL && edx > ecx
        sub edx, ecx
        mov dTop, ecx
        mov dCount, edx
        mov [xsi].dChgTop, -1
        mov [xsi].dChgEnd, 0
        OCall [xsi].Screen::ScreenUEFI.Present, [xsi].pPixels, [xsi].xDelta, 0, dTop, [xsi].dWidth, dCount
    .endif
MethodEnd

endif
