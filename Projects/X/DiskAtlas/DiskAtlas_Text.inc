; ==================================================================================================
; Title:      DiskAtlas_Text.inc
; Author:     G. Friedrich
; Version:    See DiskAtlas.asm
; Purpose:    Texts, colors and the layout object with the colors of the theme.
; ==================================================================================================


AtlasCityID         equ   900034                        ;Used only in this application

ROOT_CHARS          equ   1024                          ;Longest path of the folder that is read
AGE_COUNT           equ   5
HUE_FOLDER          equ   TYPE_COUNT                    ;Index of a color: TYPE_xxx, folder, locked, age
HUE_LOCKED          equ   TYPE_COUNT + 1
HUE_AGE             equ   TYPE_COUNT + 2
HUE_COUNT           equ   HUE_AGE + AGE_COUNT

AtlasAge            proto     :POINTER, :POINTER

ATLASSUM struc                                          ;Line of the pane "File types"
  qSize         QWORD     ?
  dFiles        DWORD     ?
  dUnused       DWORD     ?
ATLASSUM ends

Object AtlasCity, AtlasCityID, DiskCity
  StaticMethod    GetHue,           DWORD
  StaticMethod    Recolor
  StaticMethod    SetColor,         POINTER, COLORREF

  DefineVariable  pTheme,           $ObjPtr(NeoTheme),  NULL
  DefineVariable  dSelected,        DWORD,      -1      ;Node with the accent color
  DefineVariable  dOnly,            DWORD,      -1      ;Hue that is shown, the others are pale. -1 = all
ObjectEnd

.const
CStr szType0,  "Other files"
CStr szType1,  "Pictures"
CStr szType2,  "Videos"
CStr szType3,  "Music"
CStr szType4,  "Documents"
CStr szType5,  "Programs"
CStr szType6,  "Source code"
CStr szType7,  "Archives"
CStr szFolder, "Folder"
CStr szLocked, "Locked or a link"
CStr szAge0,   "This week"
CStr szAge1,   "This month"
CStr szAge2,   "This year"
CStr szAge3,   "In the last 5 years"
CStr szAge4,   "Older"

HueNames        POINTER   offset szType0, offset szType1, offset szType2, offset szType3
                POINTER   offset szType4, offset szType5, offset szType6, offset szType7
                POINTER   offset szFolder, offset szLocked
                POINTER   offset szAge0, offset szAge1, offset szAge2, offset szAge3, offset szAge4

;Neighbors in the list can also be told apart by people who do not see all colors
HuesLight       COLORREF  $RGB(0A0h, 0A6h, 0B0h), $RGB(025h, 07Dh, 0E0h), $RGB(0F4h, 072h, 030h)
                COLORREF  $RGB(000h, 0B8h, 094h), $RGB(0F2h, 0A6h, 000h), $RGB(0EEh, 07Fh, 0ACh)
                COLORREF  $RGB(000h, 08Ah, 017h), $RGB(06Ah, 04Ch, 0E2h)
                COLORREF  $RGB(0B4h, 0BFh, 0CEh), $RGB(0B0h, 060h, 060h)
                COLORREF  $RGB(00Dh, 04Ah, 094h), $RGB(025h, 07Dh, 0E0h), $RGB(06Ah, 0A7h, 0EAh)
                COLORREF  $RGB(0A9h, 0CBh, 0F1h), $RGB(0CEh, 0D8h, 0E4h)
HuesDark        COLORREF  $RGB(078h, 07Eh, 088h), $RGB(033h, 08Ch, 0EDh), $RGB(0E7h, 066h, 024h)
                COLORREF  $RGB(000h, 0A8h, 088h), $RGB(0D2h, 08Eh, 005h), $RGB(0E2h, 04Dh, 08Bh)
                COLORREF  $RGB(00Ah, 0ACh, 023h), $RGB(098h, 087h, 0EFh)
                COLORREF  $RGB(058h, 064h, 074h), $RGB(08Ah, 048h, 048h)
                COLORREF  $RGB(0A8h, 0D2h, 0FFh), $RGB(04Fh, 09Eh, 0F2h), $RGB(02Bh, 06Fh, 0BDh)
                COLORREF  $RGB(025h, 052h, 082h), $RGB(03Ah, 048h, 058h)
GroundLight     COLORREF  $RGB(0E4h, 0E8h, 0EEh), $RGB(0D4h, 0DAh, 0E3h), $RGB(0C7h, 0CFh, 0DAh), $RGB(0DAh, 0DFh, 0E7h)
GroundDark      COLORREF  $RGB(02Ch, 031h, 039h), $RGB(037h, 03Eh, 048h), $RGB(043h, 04Bh, 057h), $RGB(032h, 038h, 041h)
AtlasAges       QWORD     6048000000000                 ;A week, a month, a year, 5 years [100 ns]
                QWORD     26784000000000
                QWORD     315360000000000
                QWORD     1577664000000000

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  AtlasDark
; Purpose:    Check if the background of the theme is dark. High contrast themes can be both.
; Arguments:  Arg1: -> NeoTheme.
; Return:     eax = TRUE if it is dark.

AtlasDark proc pTheme:POINTER
  OCall pTheme::NeoTheme.GetColor, NTC_WINDOW
  mov ecx, eax
  xor eax, eax
  shr ecx, 8                                            ;Green
  and ecx, 0FFh
  .if ecx < 128                                         ;Half of the brightness
    inc eax
  .endif
  ret
AtlasDark endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AtlasHue
; Purpose:    Get the color of a type or age.
; Arguments:  Arg1: Index, see HUE_xxx.
;             Arg2: TRUE = for a dark background.
; Return:     eax = COLORREF.

AtlasHue proc dHue:DWORD, bDark:DWORD
  lea xcx, HuesLight
  .if bDark != FALSE
    lea xcx, HuesDark
  .endif
  mov eax, dHue
  mov eax, [xcx + sizeof(COLORREF)*xax]
  ret
AtlasHue endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AtlasBlend
; Purpose:    Mix two colors.
; Arguments:  Arg1: First COLORREF.
;             Arg2: Second COLORREF.
;             Arg3: Part of the second one, 0 to 256.
; Return:     eax = COLORREF.

AtlasBlend proc uses xbx xdi, dColorA:DWORD, dColorB:DWORD, dPart:DWORD
  xor edi, edi
  for Shift, <16, 8, 0>
    mov eax, dColorA
    shr eax, Shift
    and eax, 0FFh
    mov ecx, dColorB
    shr ecx, Shift
    and ecx, 0FFh
    sub ecx, eax
    imul ecx, dPart
    sar ecx, 8                                          ;/256
    add eax, ecx
    shl edi, 8
    or edi, eax
  endm
  mov eax, edi
  ret
AtlasBlend endp

; --------------------------------------------------------------------------------------------------
; Procedure:  AtlasShrink
; Purpose:    Make a smooth picture of half the size: the average of 4 pixels.
; Arguments:  Arg1: -> Pixels of the large picture.
;             Arg2: Its bytes per row.
;             Arg3: -> Pixels of the small picture.
;             Arg4: Its bytes per row, multiple of 8.
;             Arg5: Width of the small picture.
;             Arg6: Height of the small picture.
; Return:     Nothing.

AtlasShrink proc uses xbx xdi xsi, pSource:POINTER, dSourceRow:DWORD, pTarget:POINTER, dTargetRow:DWORD, dWidth:DWORD, dHeight:DWORD
  mov xsi, pSource
  mov xdi, pTarget
  mov ebx, dSourceRow
  mov edx, dWidth
  inc edx
  shr edx, 1                                            ;2 pixels per step
  .while dHeight != 0
    xor ecx, ecx
    .while ecx < edx
      mov eax, ecx
      shl eax, 4                                        ;4 pixels of the source
      add xax, xsi
      movups xmm0, OWORD ptr [xax]
      movups xmm1, OWORD ptr [xax + xbx]
      pavgb xmm0, xmm1
      movaps xmm1, xmm0
      shufps xmm0, xmm0, 10001000b                      ;Pixels 0 and 2
      shufps xmm1, xmm1, 11011101b                      ;Pixels 1 and 3
      pavgb xmm0, xmm1
      movlps QWORD ptr [xdi + 8*xcx], xmm0
      inc ecx
    .endw
    lea xsi, [xsi + 2*xbx]
    mov eax, dTargetRow
    add xdi, xax
    dec dHeight
  .endw
  ret
AtlasShrink endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FormatCount
; Purpose:    Write a number with groups of 3 digits.
; Arguments:  Arg1: Number.
;             Arg2: -> Buffer, 16 characters.
; Return:     Nothing.

FormatCount proc uses xbx xdi, dValue:DWORD, pBuffer:POINTER
  local cText[16]:CHR, dDigits:DWORD

  invoke wsprintf, addr cText, $OfsCStr("%u"), dValue
  mov dDigits, eax
  mov xdi, pBuffer
  xor ebx, ebx
  .while ebx < dDigits
    .if ebx != 0
      mov eax, dDigits
      sub eax, ebx
      xor edx, edx
      mov ecx, 3
      div ecx
      .if edx == 0
        mov CHR ptr [xdi], " "
        add xdi, sizeof CHR
      .endif
    .endif
    mov ax, cText[sizeof(CHR)*xbx]
    mov CHR ptr [xdi], ax
    add xdi, sizeof CHR
    inc ebx
  .endw
  mov CHR ptr [xdi], 0
  ret
FormatCount endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FormatSize
; Purpose:    Write a size like the Explorer does.
; Arguments:  Arg1: -> QWORD.
;             Arg2: -> Buffer, 32 characters.
; Return:     Nothing.

FormatSize proc uses xbx, pSize:POINTER, pBuffer:POINTER
  mov xbx, pSize
if TARGET_BITNESS eq 64
  invoke StrFormatByteSizeW, QWORD ptr [xbx], pBuffer, 32
else
  push 32
  push pBuffer
  push DWORD ptr [ebx + 4]
  push DWORD ptr [ebx]
  call StrFormatByteSizeW
endif
  ret
FormatSize endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FormatDate
; Purpose:    Write the date of a file.
; Arguments:  Arg1: -> FILETIME.
;             Arg2: -> Buffer, 32 characters.
; Return:     Nothing.

FormatDate proc uses xbx, pTime:POINTER, pBuffer:POINTER
  local ftLocal:FILETIME, stLocal:SYSTEMTIME

  mov xbx, pBuffer
  mov CHR ptr [xbx], 0
  mov xcx, pTime
  .if DWORD ptr [xcx + 4] != 0
    invoke FileTimeToLocalFileTime, pTime, addr ftLocal
    invoke FileTimeToSystemTime, addr ftLocal, addr stLocal
    .if eax != 0
      invoke GetDateFormat, LOCALE_USER_DEFAULT, DATE_SHORTDATE, addr stLocal, NULL, xbx, 32
    .endif
  .endif
  ret
FormatDate endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FormatShare
; Purpose:    Write the part of a size in percent.
; Arguments:  Arg1: -> QWORD, part.
;             Arg2: -> QWORD, whole size.
;             Arg3: -> Buffer, 16 characters.
; Return:     eax = part, 0 to 1000.

FormatShare proc uses xbx, pPart:POINTER, pWhole:POINTER, pBuffer:POINTER
  local sdShare:SDWORD, dTenth:DWORD

  mov xbx, pWhole
  mov sdShare, 0
  mov eax, DWORD ptr [xbx]
  or eax, DWORD ptr [xbx + 4]
  .if eax != 0
    mov xcx, pPart
    fild QWORD ptr [xcx]
    fmul $CReal4(1000.0)
    fild QWORD ptr [xbx]
    fdivp st(1), st(0)
    fistp sdShare
  .endif
  sMin sdShare, 1000, eax
  mov ebx, eax
  xor edx, edx
  mov ecx, 10
  div ecx
  mov dTenth, edx
  mov sdShare, eax
  invoke wsprintf, pBuffer, $OfsCStr("%u.%u %%"), sdShare, dTenth
  mov eax, ebx
  ret
FormatShare endp

; --------------------------------------------------------------------------------------------------
; Procedure:  WriteLine
; Purpose:    Write a line of text.
; Arguments:  Arg1: Device context.
;             Arg2: -> Text.
;             Arg3: -> RECT.
;             Arg4: DT_xxx.
;             Arg5: Color.
; Return:     Nothing.

WriteLine proc hDC:HDC, pText:POINTER, pRect:POINTER, dFormat:DWORD, dColor:DWORD
  or dFormat, DT_SINGLELINE or DT_NOPREFIX or DT_VCENTER
  invoke SetTextColor, hDC, dColor
  invoke DrawText, hDC, pText, -1, pRect, dFormat
  invoke GdiFlush                                       ;FillBox writes directly into the bitmap
  ret
WriteLine endp

; --------------------------------------------------------------------------------------------------
; Method:     AtlasCity.GetHue
; Purpose:    Get the index of the color of a file or folder.
; Arguments:  Arg1: Number of the node.
; Return:     eax = HUE_xxx.

Method AtlasCity.GetHue, uses xbx xsi, dNode:DWORD
  local ftNow:FILETIME

  SetObject xsi
  mov xax, [xsi].pTree
  OCall xax::DiskTree.GetNode, dNode
  mov xbx, xax
  mov eax, [xbx].DISKNODE.dFlags
  .if eax & (NODE_LOCKED or NODE_LINK)
    mov eax, HUE_LOCKED
  .elseif [xsi].dColorMode == COLOR_AGE
    .if DWORD ptr [xbx].DISKNODE.qTime[4] == 0
      mov eax, HUE_FOLDER                               ;Empty folder
    .else
      invoke GetSystemTimeAsFileTime, addr ftNow
      invoke AtlasAge, addr ftNow, addr [xbx].DISKNODE.qTime
      add eax, HUE_AGE
    .endif
  .elseif eax & NODE_FOLDER
    mov eax, HUE_FOLDER
  .else
    shr eax, 8                                          ;TYPE_xxx
    and eax, 0FFh
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  AtlasAge
; Purpose:    Get the group of an age.
; Arguments:  Arg1: -> FILETIME, now.
;             Arg2: -> FILETIME of the file.
; Return:     eax = 0 to AGE_COUNT - 1.

AtlasAge proc uses xbx, pNow:POINTER, pTime:POINTER
  local qAge:QWORD

  mov xcx, pNow
  mov eax, DWORD ptr [xcx]
  mov edx, DWORD ptr [xcx + 4]
  mov xcx, pTime
  sub eax, DWORD ptr [xcx]
  sbb edx, DWORD ptr [xcx + 4]
  .if CARRY?                                            ;In the future
    xor eax, eax
    ret
  .endif
  mov DWORD ptr qAge[0], eax
  mov DWORD ptr qAge[4], edx
  lea xbx, AtlasAges
  xor ecx, ecx
  .while ecx < AGE_COUNT - 1
    QCompare qAge, [xbx + 8*xcx]
    .break .if CARRY?
    inc ecx
  .endw
  mov eax, ecx
  ret
AtlasAge endp

; --------------------------------------------------------------------------------------------------
; Method:     AtlasCity.Recolor
; Purpose:    Set the colors of the theme. Must be called after each Build.
; Arguments:  None.
; Return:     Nothing.

Method AtlasCity.Recolor, uses xbx xdi xsi
  local dIndex:DWORD, dSelBlock:DWORD, bDark:DWORD, dBack:DWORD, dHue:DWORD, dColor:DWORD

  SetObject xsi
  .if [xsi].dBlocks == 0
    ExitMethod
  .endif
  OCall xsi.ColorAll                                    ;It sets bLit for the search
  mov bDark, $32($invoke(AtlasDark, [xsi].pTheme))
  mov dSelBlock, 0
  .if [xsi].dSelected != -1
    mov dSelBlock, $32($OCall(xsi.FindPlace, [xsi].dSelected))
  .endif
  lea xdi, GroundLight
  .if bDark != FALSE
    lea xdi, GroundDark
  .endif
  m2m dBack, [xdi + sizeof(COLORREF)], eax
  mov dIndex, 0
  mov xbx, [xsi].pBlocks
  .while TRUE
    mov eax, dIndex
    .break .if eax >= [xsi].dBlocks
    .if [xbx].CITYBLOCK.dKind == KIND_DISTRICT
      mov eax, [xbx].CITYBLOCK.dLevel
      and eax, 3                                        ;4 colors
      m2m dColor, [xdi + sizeof(COLORREF)*xax], ecx
    .else
      mov dHue, HUE_FOLDER
      .if [xbx].CITYBLOCK.dKind != KIND_REST
        mov dHue, $32($OCall(xsi.GetHue, [xbx].CITYBLOCK.dNode))
      .endif
      mov dColor, $32($invoke(AtlasHue, dHue, bDark))
      mov ecx, dHue
      .if ([xsi].bSearch != FALSE && [xbx].CITYBLOCK.bLit == FALSE) || \
          ([xsi].dOnly != -1 && ecx != [xsi].dOnly)
        mov dColor, $32($invoke(AtlasBlend, dColor, dBack, 215)) ;Pale: 84 % ground
      .endif
    .endif
    mov eax, dIndex
    .if eax != 0 && eax == dSelBlock
      OCall [xsi].pTheme::NeoTheme.GetColor, NTC_ACCENT
      mov dColor, eax
      .if [xbx].CITYBLOCK.dKind == KIND_DISTRICT        ;What stands on it has to stay visible
        mov dColor, $32($invoke(AtlasBlend, dBack, dColor, 110)) ;43 % accent color
      .endif
    .endif
    OCall xsi.SetColor, xbx, dColor
    add xbx, sizeof CITYBLOCK
    inc dIndex
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AtlasCity.SetColor
; Purpose:    Set the color of a block.
; Arguments:  Arg1: -> CITYBLOCK.
;             Arg2: COLORREF.
; Return:     Nothing.

Method AtlasCity.SetColor,, pBlock:POINTER, dColor:COLORREF
  mov xdx, pBlock
  mov ecx, dColor
  for Item, <r4Red, r4Green, r4Blue>
    movzx eax, cl
    cvtsi2ss xmm0, eax
    mulss xmm0, $CReal4(0.00325)                        ;0.83/255: the roof has the exact color
    movss [xdx].CITYBLOCK.Item, xmm0
    shr ecx, 8
  endm
MethodEnd
