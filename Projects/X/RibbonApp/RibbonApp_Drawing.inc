; ==================================================================================================
; Title:      RibbonApp_Drawing.inc
; Author:     G. Friedrich
; Version:    See RibbonApp.asm
; Purpose:    ObjAsm Ribbon Application: drawing view, galleries, combo boxes and color pickers.
; Notes:      - The drawing is a grid of shapes. Each shape has its own fill color.
;             - All values that can be changed in the ribbon are members of DRAW_STATE. A preview
;               works on a copy, so it can always be taken back completely.
; ==================================================================================================


SHAPE_RECTANGLE               equ   0
SHAPE_ELLIPSE                 equ   1
SHAPE_ROUNDED                 equ   2
SHAPE_DIAMOND                 equ   3

BORDER_NONE                   equ   0
BORDER_SOLID                  equ   1
BORDER_DASH                   equ   2

BORDER_SIZE_MIN               equ   1
BORDER_SIZE_MAX               equ   15
SHAPE_MARGIN                  equ   12                  ;Space around the biggest shape
SMALLEST_SHAPE                equ   4

.const
;Entries of the galleries and combo boxes
CStrW wLblRectangle,  "Rectangle"
CStrW wLblEllipse,    "Ellipse"
CStrW wLblRounded,    "Rounded"
CStrW wLblDiamond,    "Diamond"
CStrW wLblNoBorder,   "No border"
CStrW wLblSolid,      "Solid line"
CStrW wLblDash,       "Dashed line"
CStrW wLblGrid1,      "1 x 1"
CStrW wLblGrid2,      "2 x 2"
CStrW wLblGrid3,      "3 x 3"
CStrW wLblGrid4,      "4 x 4"
CStrW wLblSize,       "Size"
CStrW wLblColor,      "Color"

ITEM_DEF struct
  pLabel      POINTER   NULL
  dBitmapID   DWORD     0                               ;First ID of 4 bitmaps, 0 = no image
  dCommandID  DWORD     0                               ;Only for galleries of commands
  dCategory   DWORD     UI_COLLECTION_INVALIDINDEX
ITEM_DEF ends

.const
align @WordSize
ShapeItems   ITEM_DEF {offset wLblRectangle, BMP_RECTANGLE}
             ITEM_DEF {offset wLblEllipse,   BMP_ELLIPSE}
             ITEM_DEF {offset wLblRounded,   BMP_ROUNDED}
             ITEM_DEF {offset wLblDiamond,   BMP_DIAMOND}
SHAPE_COUNT equ ($ - offset ShapeItems)/sizeof(ITEM_DEF)

BorderItems  ITEM_DEF {offset wLblNoBorder,  BMP_BORDERNONE}
             ITEM_DEF {offset wLblSolid,     BMP_BORDERSOLID}
             ITEM_DEF {offset wLblDash,      BMP_BORDERDASH}
BORDER_COUNT equ ($ - offset BorderItems)/sizeof(ITEM_DEF)

GridItems    ITEM_DEF {offset wLblGrid1}
             ITEM_DEF {offset wLblGrid2}
             ITEM_DEF {offset wLblGrid3}
             ITEM_DEF {offset wLblGrid4}
GRID_COUNT equ ($ - offset GridItems)/sizeof(ITEM_DEF)

CmdItems     ITEM_DEF {NULL, 0, IDM_SMALL,  0}          ;Label and image come from Ribbon.xml
             ITEM_DEF {NULL, 0, IDM_MEDIUM, 0}
             ITEM_DEF {NULL, 0, IDM_LARGE,  0}
             ITEM_DEF {NULL, 0, IDM_RED,    1}
             ITEM_DEF {NULL, 0, IDM_GREEN,  1}
             ITEM_DEF {NULL, 0, IDM_BLUE,   1}
CMD_COUNT equ ($ - offset CmdItems)/sizeof(ITEM_DEF)

CmdCategories ITEM_DEF {offset wLblSize,  0, 0, 0}
              ITEM_DEF {offset wLblColor, 0, 0, 1}
CMDCAT_COUNT equ ($ - offset CmdCategories)/sizeof(ITEM_DEF)

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  FillCollection
; Purpose:    Fill the collection of a gallery or combo box.
; Arguments:  Arg1: -> PROPVARIANT with the collection.
;             Arg2: -> Array of ITEM_DEF.
;             Arg3: Number of entries.
; Return:     eax = HRESULT.

FillCollection proc uses xbx xdi xsi pValue:POINTER, pItems:POINTER, dCount:DWORD
  local pCollection:POINTER, pImage:POINTER

  mov eax, E_POINTER
  mov xcx, pValue
  .if xcx != NULL && POINTER ptr [xcx].VARIANT.lVal != NULL
    mov xcx, POINTER ptr [xcx].VARIANT.lVal
    ICall xcx::IUnknown.QueryInterface, offset IID_IUICollection, addr pCollection
    .if SUCCEEDED(eax)
      mov xbx, pItems
      mov edi, dCount
      .while edi != 0
        m2z pImage
        .if [xbx].ITEM_DEF.dBitmapID != 0
          mov pImage, $invoke(LoadRibbonImage, [xbx].ITEM_DEF.dBitmapID)
        .endif
        invoke CreateRibbonItem, [xbx].ITEM_DEF.pLabel, NULL, pImage, [xbx].ITEM_DEF.dCommandID, \
                                 [xbx].ITEM_DEF.dCategory, FALSE
        mov xsi, xax
        ICall pCollection::IUICollection.Add_, xsi
        ICall xsi::IUnknown.Release
        SAFE_RELEASE pImage
        add xbx, sizeof(ITEM_DEF)
        dec edi
      .endw
      ICall pCollection::IUICollection.Release
      xor eax, eax
    .endif
  .endif
  ret
FillCollection endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ResolveColor
; Purpose:    Return the color to paint with.
; Arguments:  Arg1: COLORREF, COLOR_AUTO or COLOR_EMPTY.
; Return:     eax = COLORREF.

ResolveColor proc dColor:DWORD
  mov eax, dColor
  .if eax == COLOR_AUTO
    invoke ThemeSysColor, COLOR_WINDOWTEXT
  .elseif eax == COLOR_EMPTY
    invoke ThemeSysColor, COLOR_WINDOW
  .endif
  ret
ResolveColor endp


; ==================================================================================================
;    Application implementation: drawing
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawInvalidate
; Purpose:    Repaint the drawing.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawInvalidate, uses xsi
  local Rct:RECT

  SetObject xsi
  .if [xsi].fDrawing != FALSE
    OCall xsi.GetViewRect, addr Rct
    invoke InvalidateRect, [xsi].hWnd, addr Rct, FALSE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawGetCell
; Purpose:    Return the area of a shape.
; Arguments:  Arg1: Column.
;             Arg2: Row.
;             Arg3: -> RECT.
; Return:     Nothing.

Method Application.DrawGetCell, uses xbx xdi xsi, dColumn:DWORD, dRow:DWORD, pRect:PRECT
  local Rct:RECT

  SetObject xsi
  OCall xsi.GetViewRect, addr Rct
  mov xbx, pRect
  mov ecx, [xsi].Draw.dGrid

  mov edi, Rct.right
  sub edi, Rct.left
  mov eax, edi
  mul dColumn
  div ecx
  add eax, Rct.left
  mov [xbx].RECT.left, eax
  mov eax, dColumn
  inc eax
  mul edi
  div ecx
  add eax, Rct.left
  mov [xbx].RECT.right, eax

  mov edi, Rct.bottom
  sub edi, Rct.top
  mov eax, edi
  mul dRow
  div ecx
  add eax, Rct.top
  mov [xbx].RECT.top, eax
  mov eax, dRow
  inc eax
  mul edi
  div ecx
  add eax, Rct.top
  mov [xbx].RECT.bottom, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawShape
; Purpose:    Draw a shape with the selected pen and brush.
; Arguments:  Arg1: DC.
;             Arg2: -> Cell RECT.
; Return:     Nothing.

Method Application.DrawShape, uses xbx xdi xsi, hDC:HDC, pCell:PRECT
  local Rct:RECT, Points[4]:POINT, dCenterX:DWORD, dCenterY:DWORD

  SetObject xsi
  mov xbx, pCell
  mov eax, [xbx].RECT.left
  add eax, [xbx].RECT.right
  shr eax, 1
  mov dCenterX, eax
  mov eax, [xbx].RECT.top
  add eax, [xbx].RECT.bottom
  shr eax, 1
  mov dCenterY, eax

  ;Side of the biggest square, reduced to 1/3, 2/3 or 3/3
  mov eax, [xbx].RECT.right
  sub eax, [xbx].RECT.left
  mov ecx, [xbx].RECT.bottom
  sub ecx, [xbx].RECT.top
  .if SDWORD ptr eax > ecx
    mov eax, ecx
  .endif
  sub eax, 2*SHAPE_MARGIN
  .if SDWORD ptr eax > SMALLEST_SHAPE
    mov ecx, [xsi].Draw.dShapeSize
    inc ecx
    mul ecx
    mov ecx, 6
    div ecx
    mov edi, eax                                        ;edi = half side

    mov eax, dCenterX
    sub eax, edi
    mov Rct.left, eax
    mov eax, dCenterX
    add eax, edi
    mov Rct.right, eax
    mov eax, dCenterY
    sub eax, edi
    mov Rct.top, eax
    mov eax, dCenterY
    add eax, edi
    mov Rct.bottom, eax

    mov eax, [xsi].Draw.dShape
    .if eax == SHAPE_RECTANGLE
      invoke Rectangle, hDC, Rct.left, Rct.top, Rct.right, Rct.bottom
    .elseif eax == SHAPE_ELLIPSE
      invoke Ellipse, hDC, Rct.left, Rct.top, Rct.right, Rct.bottom
    .elseif eax == SHAPE_ROUNDED
      shr edi, 1                                        ;Diameter of the corners
      invoke RoundRect, hDC, Rct.left, Rct.top, Rct.right, Rct.bottom, edi, edi
    .else
      m2m Points[0*sizeof(POINT)].x, dCenterX, eax
      m2m Points[0*sizeof(POINT)].y, Rct.top, eax
      m2m Points[1*sizeof(POINT)].x, Rct.left, eax
      m2m Points[1*sizeof(POINT)].y, dCenterY, eax
      m2m Points[2*sizeof(POINT)].x, dCenterX, eax
      m2m Points[2*sizeof(POINT)].y, Rct.bottom, eax
      m2m Points[3*sizeof(POINT)].x, Rct.right, eax
      m2m Points[3*sizeof(POINT)].y, dCenterY, eax
      invoke Polygon, hDC, addr Points, 4
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawPaint
; Purpose:    Paint the drawing.
; Arguments:  Arg1: DC.
; Return:     Nothing.

Method Application.DrawPaint, uses xbx xdi xsi, hDC:HDC
  local View:RECT, Cell:RECT, hMemDC:HDC, hBmp:HBITMAP, hOldBmp:HANDLE, hPen:HPEN, hOldPen:HANDLE
  local hBrush:HBRUSH, hOldBrush:HANDLE, dWidth:DWORD, dHeight:DWORD, dColor:DWORD

  SetObject xsi
  OCall xsi.GetViewRect, addr View
  mov eax, View.right
  sub eax, View.left
  mov dWidth, eax
  mov eax, View.bottom
  sub eax, View.top
  mov dHeight, eax
  .if SDWORD ptr dWidth > 0 && SDWORD ptr dHeight > 0
    mov hMemDC, $invoke(CreateCompatibleDC, hDC)
    mov hBmp, $invoke(CreateCompatibleBitmap, hDC, View.right, View.bottom)
    mov hOldBmp, $invoke(SelectObject, hMemDC, hBmp)

    invoke ResolveColor, [xsi].Draw.dBackColor
    mov hBrush, $invoke(CreateSolidBrush, eax)
    invoke FillRect, hMemDC, addr View, hBrush
    invoke DeleteObject, hBrush

    mov dColor, $32($invoke(ResolveColor, [xsi].Draw.dLineColor))
    .if [xsi].Draw.dBorderStyle == BORDER_SOLID
      invoke CreatePen, PS_SOLID, [xsi].Draw.dBorderSize, dColor
    .elseif [xsi].Draw.dBorderStyle == BORDER_DASH
      invoke CreatePen, PS_DASH, 1, dColor              ;Only 1 pixel pens can be dashed
    .else
      invoke CreatePen, PS_NULL, 0, 0
    .endif
    mov hPen, xax
    mov hOldPen, $invoke(SelectObject, hMemDC, hPen)
    invoke SetBkMode, hMemDC, TRANSPARENT

    xor edi, edi                                        ;edi = Row
    .while edi < [xsi].Draw.dGrid
      xor ebx, ebx                                      ;ebx = Column
      .while ebx < [xsi].Draw.dGrid
        OCall xsi.DrawGetCell, ebx, edi, addr Cell
        lea ecx, [4*edi]                                ;GRID_MAX colors per row
        add ecx, ebx
        mov edx, [xsi].Draw.dFillColors[sizeof(DWORD)*xcx]
        .if edx == COLOR_EMPTY
          invoke GetStockObject, NULL_BRUSH
        .else
          invoke ResolveColor, edx
          invoke CreateSolidBrush, eax
        .endif
        mov hBrush, xax
        mov hOldBrush, $invoke(SelectObject, hMemDC, hBrush)
        OCall xsi.DrawShape, hMemDC, addr Cell
        invoke SelectObject, hMemDC, hOldBrush
        invoke DeleteObject, hBrush                     ;Has no effect on the stock object

        lea ecx, [4*edi]
        add ecx, ebx
        .if ecx == [xsi].dSelected
          invoke InflateRect, addr Cell, -3, -3
          invoke SetTextColor, hMemDC, 0
          invoke SetBkColor, hMemDC, 0FFFFFFh
          invoke DrawFocusRect, hMemDC, addr Cell
        .endif
        inc ebx
      .endw
      inc edi
    .endw

    invoke BitBlt, hDC, View.left, View.top, dWidth, dHeight, hMemDC, View.left, View.top, SRCCOPY
    invoke SelectObject, hMemDC, hOldPen
    invoke DeleteObject, hPen
    invoke SelectObject, hMemDC, hOldBmp
    invoke DeleteObject, hBmp
    invoke DeleteDC, hMemDC
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawSelect
; Purpose:    Select the shape at a position of the client area.
; Arguments:  Arg1: Horizontal position.
;             Arg2: Vertical position.
; Return:     Nothing.

Method Application.DrawSelect, uses xbx xdi xsi, dPosX:DWORD, dPosY:DWORD
  local Cell:RECT, Pnt:POINT

  SetObject xsi
  m2m Pnt.x, dPosX, eax
  m2m Pnt.y, dPosY, eax
  xor edi, edi
  .while edi < [xsi].Draw.dGrid
    xor ebx, ebx
    .while ebx < [xsi].Draw.dGrid
      OCall xsi.DrawGetCell, ebx, edi, addr Cell
      invoke PtInRect, addr Cell, Pnt
      .if eax != FALSE
        lea ecx, [4*edi]
        add ecx, ebx
        mov [xsi].dSelected, ecx
        OCall xsi.DrawInvalidate
        OCall xsi.DrawUpdateColor, IDM_FILLCOLOR        ;The ribbon shows the color of the shape
        ExitMethod
      .endif
      inc ebx
    .endw
    inc edi
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawUpdateColor
; Purpose:    Let the ribbon ask for the color of a color picker.
; Arguments:  Arg1: Command ID.
; Return:     Nothing.

Method Application.DrawUpdateColor, uses xsi, dCommandID:DWORD
  SetObject xsi
  OCall xsi.Invalidate, dCommandID, UI_INVALIDATIONS_PROPERTY, offset UI_PKEY_ColorType
  OCall xsi.Invalidate, dCommandID, UI_INVALIDATIONS_PROPERTY, offset UI_PKEY_Color
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawGetColor
; Purpose:    Return the color that belongs to a color picker.
; Arguments:  Arg1: Command ID.
; Return:     xax -> Color.

Method Application.DrawGetColor, uses xsi, dCommandID:DWORD
  SetObject xsi
  .if dCommandID == IDM_LINECOLOR
    lea xax, [xsi].Draw.dLineColor
  .elseif dCommandID == IDM_BACKCOLOR
    lea xax, [xsi].Draw.dBackColor
  .else
    mov ecx, [xsi].dSelected
    lea xax, [xsi].Draw.dFillColors[sizeof(DWORD)*xcx]
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawFillAll
; Purpose:    Set the fill color of all shapes.
; Arguments:  Arg1: Color.
; Return:     Nothing.

Method Application.DrawFillAll, uses xsi, dColor:DWORD
  SetObject xsi
  xor ecx, ecx
  mov eax, dColor
  .repeat
    mov [xsi].Draw.dFillColors[sizeof(DWORD)*xcx], eax
    inc ecx
  .until ecx == GRID_MAX*GRID_MAX
  OCall xsi.DrawInvalidate
  OCall xsi.DrawUpdateColor, IDM_FILLCOLOR
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawSetValue
; Purpose:    Set the value chosen in a gallery, a combo box or a color picker.
; Arguments:  Arg1: Command ID.
;             Arg2: Selected index, border size or UI_SWATCHCOLORTYPE_xxx.
;             Arg3: -> IUISimplePropertySet or NULL.
; Return:     eax = TRUE if succeeded, FALSE if the value is invalid.

Method Application.DrawSetValue, uses xbx xsi, dCommandID:DWORD, dValue:DWORD, pProperties:POINTER
  local Value:VARIANT, fDone:DWORD

  SetObject xsi
  m2z fDone
  mov eax, dCommandID
  mov ecx, dValue
  .if eax == IDM_SHAPES
    .if ecx < SHAPE_COUNT
      mov [xsi].Draw.dShape, ecx
      mov fDone, TRUE
    .endif

  .elseif eax == IDM_BORDERSTYLE
    .if ecx < BORDER_COUNT
      mov [xsi].Draw.dBorderStyle, ecx
      mov fDone, TRUE
    .endif

  .elseif eax == IDM_GRID
    .if ecx < GRID_COUNT
      inc ecx
      mov [xsi].Draw.dGrid, ecx
      mov fDone, TRUE
    .endif

  .elseif eax == IDM_BORDERSIZE
    .if ecx >= BORDER_SIZE_MIN && ecx <= BORDER_SIZE_MAX
      mov [xsi].Draw.dBorderSize, ecx
      mov fDone, TRUE
    .endif

  .else                                                 ;Color pickers
    mov xbx, $OCall(xsi.DrawGetColor, eax)
    .if dValue == UI_SWATCHCOLORTYPE_NOCOLOR
      mov DWORD ptr [xbx], COLOR_EMPTY
      mov fDone, TRUE
    .elseif dValue == UI_SWATCHCOLORTYPE_AUTOMATIC
      mov DWORD ptr [xbx], COLOR_AUTO
      mov fDone, TRUE
    .elseif pProperties != NULL
      invoke MemZero, addr Value, sizeof(Value)
      ICall pProperties::IUISimplePropertySet.GetValue, offset UI_PKEY_Color, addr Value
      .if SUCCEEDED(eax)
        .if Value.vt == VT_UI4
          m2m DWORD ptr [xbx], DWORD ptr Value.lVal, eax
          mov fDone, TRUE
        .endif
        invoke PropVariantClear, addr Value
      .endif
    .endif
  .endif
  mov eax, fDone
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawExecute
; Purpose:    Handle a gallery, a combo box or a color picker.
; Arguments:  Arg1: Command ID.
;             Arg2: UI_EXECUTIONVERB_xxx.
;             Arg3: -> Property key or NULL.
;             Arg4: -> PROPVARIANT or NULL.
;             Arg5: -> IUISimplePropertySet or NULL.
; Return:     Nothing.

Method Application.DrawExecute, uses xbx xsi, dCommandID:DWORD, dVerb:DWORD, pKey:POINTER, \
                                              pValue:POINTER, pProperties:POINTER
  local dNumber:DWORD

  SetObject xsi
  .if [xsi].fDrawPreview != FALSE                       ;Take the last preview back
    invoke MemClone, addr [xsi].Draw, addr [xsi].DrawBackup, sizeof(DRAW_STATE)
    m2z [xsi].fDrawPreview
  .endif

  .if dVerb == UI_EXECUTIONVERB_PREVIEW
    invoke MemClone, addr [xsi].DrawBackup, addr [xsi].Draw, sizeof(DRAW_STATE)
    mov [xsi].fDrawPreview, TRUE
  .endif

  .if dVerb != UI_EXECUTIONVERB_CANCELPREVIEW
    mov ebx, UI_COLLECTION_INVALIDINDEX
    mov xcx, pValue
    .if xcx != NULL && [xcx].VARIANT.vt == VT_UI4
      mov ebx, DWORD ptr [xcx].VARIANT.lVal
      OCall xsi.DrawSetValue, dCommandID, ebx, pProperties
    .elseif xcx != NULL && [xcx].VARIANT.vt == VT_DECIMAL  ;Spinner
      m2z dNumber
      invoke VarUI4FromDec, xcx, addr dNumber
      OCall xsi.DrawSetValue, dCommandID, dNumber, pProperties
    .elseif dCommandID == IDM_BORDERSTYLE               ;Button part: switch the border on or off
      .if [xsi].Draw.dBorderStyle == BORDER_NONE
        mov [xsi].Draw.dBorderStyle, BORDER_SOLID
      .else
        mov [xsi].Draw.dBorderStyle, BORDER_NONE
      .endif
      mov eax, TRUE
    .else
      xor eax, eax
    .endif

    .if dVerb == UI_EXECUTIONVERB_EXECUTE
      .if dCommandID == IDM_BORDERSTYLE
        OCall xsi.Invalidate, IDM_BORDERSTYLE, UI_INVALIDATIONS_PROPERTY, offset UI_PKEY_SelectedItem
        OCall xsi.Invalidate, IDM_BORDERSTYLE, UI_INVALIDATIONS_PROPERTY, offset UI_PKEY_BooleanValue
        OCall xsi.Invalidate, IDM_BORDERSIZE, UI_INVALIDATIONS_STATE, NULL
      .elseif dCommandID == IDM_GRID
        mov [xsi].dSelected, 0                          ;The old one may be outside of the grid
        OCall xsi.DrawUpdateColor, IDM_FILLCOLOR
      .endif
    .endif
  .endif
  OCall xsi.DrawInvalidate
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawCommand
; Purpose:    Execute a command that carries no value.
; Arguments:  Arg1: Command ID.
; Return:     Nothing.

Method Application.DrawCommand, uses xsi, dCommandID:DWORD
  SetObject xsi
  mov eax, dCommandID
  .if eax >= IDM_SMALL && eax <= IDM_LARGE
    sub eax, IDM_SMALL
    mov [xsi].Draw.dShapeSize, eax
    OCall xsi.DrawInvalidate

  .elseif eax == IDM_RED
    OCall xsi.DrawFillAll, $RGB(255,0,0)
  .elseif eax == IDM_GREEN
    OCall xsi.DrawFillAll, $RGB(0,255,0)
  .elseif eax == IDM_BLUE
    OCall xsi.DrawFillAll, $RGB(0,0,255)
  .elseif eax == IDM_CLEARCOLORS
    OCall xsi.DrawFillAll, COLOR_EMPTY

  .elseif eax == IDM_UPDATECOLORS
    ;A shape without a color keeps the former entry, otherwise the palette would get blank fields
    xor ebx, ebx
    .repeat
      mov eax, [xsi].Draw.dFillColors[sizeof(DWORD)*xbx]
      .if eax != COLOR_EMPTY && eax != COLOR_AUTO
        mov [xsi].dPalette[sizeof(DWORD)*xbx], eax
      .endif
      inc ebx
    .until ebx == GRID_MAX*GRID_MAX
    OCall xsi.Invalidate, IDM_LINECOLOR, UI_INVALIDATIONS_PROPERTY, offset UI_PKEY_StandardColors
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawGetPalette
; Purpose:    Return the palette of the line color picker as value of UI_PKEY_StandardColors.
; Arguments:  Arg1: -> PROPVARIANT.
; Return:     eax = HRESULT.

Method Application.DrawGetPalette, uses xbx xdi xsi, pValue:POINTER
  SetObject xsi
  invoke CoTaskMemAlloc, GRID_MAX*GRID_MAX*sizeof(DWORD)
  .if xax == NULL
    mov eax, E_OUTOFMEMORY
  .else
    mov xdi, xax
    xor ebx, ebx
    .repeat
      invoke ResolveColor, [xsi].dPalette[sizeof(DWORD)*xbx]
      mov [xdi + sizeof(DWORD)*xbx], eax
      inc ebx
    .until ebx == GRID_MAX*GRID_MAX
    mov xax, pValue                                     ;CAUL: number of elements and pointer
    mov [xax].VARIANT.vt, VT_VECTOR or VT_UI4
    mov DWORD ptr [xax].VARIANT.lVal, ebx
    mov POINTER ptr [xax].VARIANT.lVal[sizeof(POINTER)], xdi
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawUpdate
; Purpose:    Return a property of a gallery, a combo box or a color picker.
; Arguments:  Arg1: Command ID.
;             Arg2: UIKEY_xxx.
;             Arg3: -> Current PROPVARIANT.
;             Arg4: -> New PROPVARIANT.
; Return:     eax = HRESULT.

Method Application.DrawUpdate, uses xbx xsi, dCommandID:DWORD, dKey:DWORD, pCurValue:POINTER, \
                                             pNewValue:POINTER
  SetObject xsi
  mov ebx, dCommandID
  mov ecx, dKey
  mov eax, E_NOTIMPL

  .if ecx == UIKEY_ITEMSSOURCE
    .if ebx == IDM_SHAPES
      invoke FillCollection, pCurValue, offset ShapeItems, SHAPE_COUNT
    .elseif ebx == IDM_SIZECOLOR
      invoke FillCollection, pCurValue, offset CmdItems, CMD_COUNT
    .elseif ebx == IDM_BORDERSTYLE
      invoke FillCollection, pCurValue, offset BorderItems, BORDER_COUNT
    .elseif ebx == IDM_GRID
      invoke FillCollection, pCurValue, offset GridItems, GRID_COUNT
    .endif

  .elseif ecx == UIKEY_CATEGORIES
    .if ebx == IDM_SIZECOLOR
      invoke FillCollection, pCurValue, offset CmdCategories, CMDCAT_COUNT
    .else
      mov eax, S_FALSE                                  ;No categories
    .endif

  .elseif ecx == UIKEY_SELECTEDITEM
    .if ebx == IDM_SHAPES
      invoke SetPropUI4, pNewValue, [xsi].Draw.dShape
    .elseif ebx == IDM_BORDERSTYLE
      invoke SetPropUI4, pNewValue, [xsi].Draw.dBorderStyle
    .elseif ebx == IDM_GRID
      mov edx, [xsi].Draw.dGrid
      dec edx
      invoke SetPropUI4, pNewValue, edx
    .endif

  .elseif ebx == IDM_BORDERSIZE                         ;Spinner
    .if ecx == UIKEY_DECIMALVALUE
      invoke SetPropDecimal, pNewValue, [xsi].Draw.dBorderSize
    .elseif ecx == UIKEY_MINVALUE
      invoke SetPropDecimal, pNewValue, BORDER_SIZE_MIN
    .elseif ecx == UIKEY_MAXVALUE
      invoke SetPropDecimal, pNewValue, BORDER_SIZE_MAX
    .elseif ecx == UIKEY_INCREMENT
      invoke SetPropDecimal, pNewValue, 1
    .elseif ecx == UIKEY_DECIMALPLACES
      invoke SetPropUI4, pNewValue, 0
    .elseif ecx == UIKEY_FORMATSTRING                   ;Unit, shown after the number
      invoke SetPropString, pNewValue, $OfsCStrW(" px")
    .elseif ecx == UIKEY_REPRESENTATIVESTRING           ;Width of the control
      invoke SetPropString, pNewValue, $OfsCStrW("15 pxx")
    .endif

  .elseif ecx == UIKEY_REPRESENTATIVESTRING && ebx == IDM_GRID  ;Width of the combo box
    invoke SetPropString, pNewValue, $OfsCStrW("4 x 4 xx")

  .elseif ecx == UIKEY_BOOLEANVALUE && ebx == IDM_BORDERSTYLE
    invoke SetPropBool, pNewValue, [xsi].Draw.dBorderStyle

  .elseif ebx == IDM_FILLCOLOR || ebx == IDM_LINECOLOR || ebx == IDM_BACKCOLOR
    .if ecx == UIKEY_STANDARDCOLORS && ebx == IDM_LINECOLOR
      OCall xsi.DrawGetPalette, pNewValue
    .elseif ecx == UIKEY_COLORTYPE || ecx == UIKEY_COLOR
      OCall xsi.DrawGetColor, ebx
      mov edx, [xax]
      .if dKey == UIKEY_COLOR
        invoke ResolveColor, edx
        invoke SetPropUI4, pNewValue, eax
      .else
        mov eax, UI_SWATCHCOLORTYPE_RGB
        .if edx == COLOR_AUTO
          mov eax, UI_SWATCHCOLORTYPE_AUTOMATIC
        .elseif edx == COLOR_EMPTY
          mov eax, UI_SWATCHCOLORTYPE_NOCOLOR
        .endif
        invoke SetPropUI4, pNewValue, eax
      .endif
    .endif
  .endif
MethodEnd
