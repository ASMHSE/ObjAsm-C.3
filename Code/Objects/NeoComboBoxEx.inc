; ==================================================================================================
; Title:      NeoComboBoxEx.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoComboBoxEx objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoComboBoxExClass, "OAC_NeoComboBoxEx"
else
  externdef szNeoComboBoxExClass:CHR                        ;Defined in the object library
endif

DEF_NEOCOMBOBOXEX     textequ <DEF_NEOCONTROL>


; --------------------------------------------------------------------------------------------------
; Object:     NeoComboBoxEx
; Purpose:    Implement a NeoComboBox with an image before each item.
; Notes:      - It works like the ComboBoxEx control of Windows. Additional messages: CBEM_INSERTITEM,
;               CBEM_GETITEM, CBEM_SETITEM, CBEM_SETIMAGELIST and CBEM_GETIMAGELIST. The structure is
;               COMBOBOXEXITEM. Used are text, image, indent (10 pixels at 96 DPI for each step) and
;               lParam. A selected or overlay image is ignored. CBEM_DELETEITEM, CBEM_GETCOMBOCONTROL,
;               CBEM_GETEDITCONTROL (both give this window, there are no others), CBEM_GETEXTENDEDSTYLE,
;               CBEM_SETEXTENDEDSTYLE (only CBES_EX_NOEDITIMAGE has an effect) and CBEM_HASEDITCHANGED.
;             - The image list belongs to the application. The images are painted in their own size, so
;               it should have a list for the DPI of the window.
;             - The program needs CommCtrl.inc and the library ComCtl32.
;             - Dialog resource: CONTROL "", ID, "OAC_NeoComboBoxEx", CBS_DROPDOWNLIST | WS_TABSTOP,
;                                        x, y, w, h

Object NeoComboBoxEx, NeoComboBoxExID, NeoComboBox
  RedefineMethod    PaintImage,     HDC, DWORD, PRECT
  VirtualMethod     SetExItem,      POINTER, POINTER
  RedefineMethod    Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualEvent      OnExChanged,    CBEM_HASEDITCHANGED
  VirtualEvent      OnExGetCombo,   CBEM_GETCOMBOCONTROL
  VirtualEvent      OnExGetEdit,    CBEM_GETEDITCONTROL
  VirtualEvent      OnExGetImages,  CBEM_GETIMAGELIST
  VirtualEvent      OnExGetItem,    CBEM_GETITEM
  VirtualEvent      OnExGetStyle,   CBEM_GETEXTENDEDSTYLE
  VirtualEvent      OnExInsert,     CBEM_INSERTITEM
  VirtualEvent      OnExSetImages,  CBEM_SETIMAGELIST
  VirtualEvent      OnExSetItem,    CBEM_SETITEM
  VirtualEvent      OnExSetStyle,   CBEM_SETEXTENDEDSTYLE, CBEM_SETEXSTYLE

  DefineVariable    hImages,        HANDLE,     0       ;Image list
  DefineVariable    dExStyle,       DWORD,      0       ;CBES_EX_xxx
  RedefineVariable  pClassName,     offset szNeoComboBoxExClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

;NEO_ITEM.sdPos = image + 1, 0 = no image. NEO_ITEM.sdSize = indent in pixels at 96 DPI
NEO_COMBO_INDENT      equ   10                          ;At 96 DPI

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBoxEx.OnExChanged
; Purpose:    Event procedure for CBEM_HASEDITCHANGED message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the user has typed text.


Method NeoComboBoxEx.OnExChanged,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  xor eax, eax
  .if [xcx].dEditState & NES_MODIFIED
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBoxEx.OnExGetCombo
; Purpose:    Event procedure for CBEM_GETCOMBOCONTROL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = HANDLE of this window.


Method NeoComboBoxEx.OnExGetCombo,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xax, [xcx].hWnd
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBoxEx.OnExGetEdit
; Purpose:    Event procedure for CBEM_GETEDITCONTROL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = HANDLE of this window, 0 if no text can be typed.


Method NeoComboBoxEx.OnExGetEdit, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.IsDropList
  .if eax != FALSE
    xor eax, eax
  .else
    mov xax, [xsi].hWnd
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBoxEx.OnExGetImages
; Purpose:    Event procedure for CBEM_GETIMAGELIST message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Image list HANDLE.

Method NeoComboBoxEx.OnExGetImages,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xax, [xcx].hImages
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBoxEx.OnExGetItem
; Purpose:    Event procedure for CBEM_GETITEM message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter, -> COMBOBOXEXITEM.
; Return:     eax = TRUE if succeeded.

Method NeoComboBoxEx.OnExGetItem, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  assume xbx:ptr COMBOBOXEXITEM
  mov eax, DWORD ptr [xbx].iItem
  .if eax == NEO_NOITEM
    mov eax, [xsi].List.dCurSel
  .endif
  OCall [xsi].List::NeoDropList.GetItem, eax
  .if xax == NULL
    xor eax, eax
    ExitMethod
  .endif
  mov xdi, xax
  .if [xbx].mask_ & CBEIF_IMAGE
    mov eax, [xdi].NEO_ITEM.sdPos
    dec eax
    mov [xbx].iImage, eax
  .endif
  .if [xbx].mask_ & CBEIF_INDENT
    mov eax, [xdi].NEO_ITEM.sdSize
    mov ecx, NEO_COMBO_INDENT
    xor edx, edx
    div ecx
    mov [xbx].iIndent, eax
  .endif
  .if [xbx].mask_ & CBEIF_LPARAM
    m2m [xbx].lParam, [xdi].NEO_ITEM.xData, xax
  .endif
  .if ([xbx].mask_ & CBEIF_TEXT) && [xbx].cchTextMax != 0
    mov eax, [xbx].cchTextMax
    dec eax
    invoke StrCCopy, [xbx].pszText, addr [xdi + sizeof(NEO_ITEM)], eax
  .endif
  assume xbx:NOTHING
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBoxEx.OnExGetStyle
; Purpose:    Event procedure for CBEM_GETEXTENDEDSTYLE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = CBES_EX_xxx.


Method NeoComboBoxEx.OnExGetStyle,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dExStyle
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBoxEx.OnExInsert
; Purpose:    Event procedure for CBEM_INSERTITEM message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter, -> COMBOBOXEXITEM.
; Return:     eax = Index or -1.

Method NeoComboBoxEx.OnExInsert, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  xor edi, edi
  .if [xbx].COMBOBOXEXITEM.mask_ & CBEIF_TEXT
    mov xdi, [xbx].COMBOBOXEXITEM.pszText
  .endif
  mov eax, DWORD ptr [xbx].COMBOBOXEXITEM.iItem
  OCall [xsi].List::NeoDropList.InsertItem, eax, xdi, 0
  .if eax != NEO_NOITEM
    mov edi, eax
    mov xax, [xsi].List.Items.pItems
    mov xax, [xax + sizeof(POINTER)*xdi]
    OCall xsi.SetExItem, xax, xbx
    mov eax, edi
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBoxEx.OnExSetImages
; Purpose:    Event procedure for CBEM_SETIMAGELIST message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter, image list HANDLE.
; Return:     xax = Previous image list HANDLE.

Method NeoComboBoxEx.OnExSetImages, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, [xsi].hImages
  m2m [xsi].hImages, lParam, xax
  OCall [xsi].List::NeoDropList.Invalidate
  OCall xsi.UpdateCaret                                 ;The text moves
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBoxEx.OnExSetItem
; Purpose:    Event procedure for CBEM_SETITEM message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter, -> COMBOBOXEXITEM.
; Return:     eax = TRUE if succeeded.

Method NeoComboBoxEx.OnExSetItem, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local pItem:POINTER

  SetObject xsi
  mov xbx, lParam
  mov edi, DWORD ptr [xbx].COMBOBOXEXITEM.iItem
  mov pItem, $OCall([xsi].List::NeoDropList.GetItem, edi)
  .if xax == NULL
    xor eax, eax
    ExitMethod
  .endif
  .if [xbx].COMBOBOXEXITEM.mask_ & CBEIF_TEXT
    ;The text is a part of the memory block: replace the item
    invoke StrSize, [xbx].COMBOBOXEXITEM.pszText
    add eax, sizeof(NEO_ITEM)
    MemAlloc eax, MEM_INIT_ZERO
    .if xax == NULL
      ExitMethod
    .endif
    mov xdx, [xsi].List.Items.pItems
    mov [xdx + sizeof(POINTER)*xdi], xax
    mov xdi, xax
    invoke MemClone, xdi, pItem, sizeof(NEO_ITEM)
    invoke StrCopy, addr [xdi + sizeof(NEO_ITEM)], [xbx].COMBOBOXEXITEM.pszText
    MemFree pItem
    mov pItem, xdi
  .endif
  OCall xsi.SetExItem, pItem, xbx
  OCall [xsi].List::NeoDropList.Invalidate
  OCall [xsi].List::NeoDropList.GetItem, [xsi].List.dCurSel
  .if xax == pItem
    OCall xsi.UpdateText
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBoxEx.OnExSetStyle
; Purpose:    Event procedure for CBEM_SETEXTENDEDSTYLE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous CBES_EX_xxx.


Method NeoComboBoxEx.OnExSetStyle, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].dExStyle
  mov ecx, DWORD ptr wParam                             ;Mask, 0 = all
  .if ecx == 0
    dec ecx
  .endif
  mov eax, DWORD ptr lParam
  and eax, ecx
  not ecx
  and ecx, ebx
  or eax, ecx
  mov [xsi].dExStyle, eax
  OCall xsi.UpdateCaret
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBoxEx.PaintImage
; Purpose:    Paint the image of an item.
; Arguments:  Arg1: Device context HANDLE, 0 = only return the width.
;             Arg2: Index or NEO_NOITEM.
;             Arg3: -> RECT, area of image and text.
; Return:     eax = Width that is used by the image.

Method NeoComboBoxEx.PaintImage, uses xbx xdi xsi, hDC:HDC, dIndex:DWORD, pRect:PRECT
  local sdWidth:SDWORD, sdHeight:SDWORD

  SetObject xsi
  .if [xsi].dExStyle & (CBES_EX_NOEDITIMAGE or CBES_EX_NOEDITIMAGEINDENT)
    .if [xsi].dInList == FALSE                          ;The field
      xor eax, eax
      ExitMethod
    .endif
  .endif
  OCall [xsi].List::NeoDropList.GetItem, dIndex
  .if xax != NULL
    mov xdi, xax
    .if [xsi].hImages != 0
      invoke ImageList_GetIconSize, [xsi].hImages, addr sdWidth, addr sdHeight
      .if hDC != 0 && [xdi].NEO_ITEM.sdPos != 0
        mov xdx, pRect
        mov eax, [xdx].RECT.top
        add eax, [xdx].RECT.bottom
        sub eax, sdHeight
        sar eax, 1
        mov sdHeight, eax
        mov ebx, [xdx].RECT.left
        mov edi, [xdi].NEO_ITEM.sdPos
        dec edi
        invoke GdiFlush
        invoke ImageList_Draw, [xsi].hImages, edi, hDC, ebx, sdHeight, ILD_TRANSPARENT
      .endif
      OCall xsi.Scale, 8                                ;Space before the text
      add eax, sdWidth
      ExitMethod
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBoxEx.SetExItem
; Purpose:    Copy the values of an item, without the text.
; Arguments:  Arg1: -> NEO_ITEM.
;             Arg2: -> COMBOBOXEXITEM.
; Return:     Nothing.

Method NeoComboBoxEx.SetExItem, uses xbx xdi, pItem:POINTER, pExItem:POINTER
  mov xdi, pItem
  mov xbx, pExItem
  assume xbx:ptr COMBOBOXEXITEM
  .if [xbx].mask_ & CBEIF_IMAGE
    mov eax, [xbx].iImage
    inc eax
    mov [xdi].NEO_ITEM.sdPos, eax
  .endif
  .if [xbx].mask_ & CBEIF_INDENT
    mov eax, [xbx].iIndent
    mov ecx, NEO_COMBO_INDENT
    mul ecx
    mov [xdi].NEO_ITEM.sdSize, eax
  .endif
  .if [xbx].mask_ & CBEIF_LPARAM
    m2m [xdi].NEO_ITEM.xData, [xbx].lParam, xax
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBoxEx.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoComboBoxEx.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoComboBoxExClass, $MethodAddr(NeoComboBoxEx.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBoxEx.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoComboBoxEx.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoComboBoxExID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
