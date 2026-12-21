; ==================================================================================================
; Title:      ACE_EditorSharedResources.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Assembler Development Environment.
; ==================================================================================================


; ==================================================================================================
; EditorSharedResources implementation
; ==================================================================================================

.code
; --------------------------------------------------------------------------------------------------
; Method:     EditorSharedResources.Done
; Purpose:    Finalize the EditorSharedResources object.
; Arguments:  None.
; Return:     Nothing.

Method EditorSharedResources.Done, uses xsi
  SetObject xsi

  ;Cursors loaded with LoadCursor are shared and must not be destroyed, the resource cursors
  ;  are loaded for dAdeDpi (AdeLoadCursor) and are not shared
  invoke DestroyCursor, [xsi].hCursorSelect
  invoke DestroyCursor, [xsi].hCursorHand

  ;Delete bitmaps
  invoke DeleteObject, [xsi].hBmpStatusIndRed
  invoke DeleteObject, [xsi].hBmpStatusIndYellow
  invoke DeleteObject, [xsi].hBmpStatusIndGreen

  ;Delete all brushes
  invoke DeleteObject, [xsi].hBrushLineIndRed
  invoke DeleteObject, [xsi].hBrushLineIndYellow
  invoke DeleteObject, [xsi].hBrushLineIndGreen

  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorSharedResources.DpiApply
; Purpose:    Load the resource cursors again in the cursor size of the new dAdeDpi.
; Arguments:  None.
; Return:     Nothing.
; Note:       The EditorResources copy the HANDLEs (EditorResources.DpiApply).

Method EditorSharedResources.DpiApply, uses xbx xsi
  SetObject xsi
  invoke LoadCursor, 0, IDC_ARROW                       ;Don't destroy the cursor on the screen
  invoke SetCursor, xax
  mov xbx, [xsi].hCursorSelect
  mov [xsi].hCursorSelect,  $invoke(AdeLoadCursor, $OfsCStr("CURSOR_SELECT"))
  invoke DestroyCursor, xbx
  mov xbx, [xsi].hCursorHand
  mov [xsi].hCursorHand,    $invoke(AdeLoadCursor, $OfsCStr("CURSOR_HAND"))
  invoke DestroyCursor, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorSharedResources.Init
; Purpose:    Initialize the EditorSharedResources object.
; Arguments:  Arg1: -> Owner object.
; Return:     Nothing.

Method EditorSharedResources.Init, uses xsi, pOwner:POINTER
  SetObject xsi
  ACall xsi.Init, pOwner

  ;Load cursors
  mov [xsi].hCursorArrow,   $invoke(LoadCursor, 0, IDC_ARROW)
  mov [xsi].hCursorIBeam,   $invoke(LoadCursor, 0, IDC_IBEAM)
  mov [xsi].hCursorSelect,  $invoke(AdeLoadCursor, $OfsCStr("CURSOR_SELECT"))  ;Size of dAdeDpi
  mov [xsi].hCursorHand,    $invoke(AdeLoadCursor, $OfsCStr("CURSOR_HAND"))

  ;Load bitmaps
  mov [xsi].hBmpStatusIndRed,     $invoke(LoadBitmap, hInstance, $OfsCStr("BMP_IND_RED"))
  mov [xsi].hBmpStatusIndYellow,  $invoke(LoadBitmap, hInstance, $OfsCStr("BMP_IND_YELLOW"))
  mov [xsi].hBmpStatusIndGreen,   $invoke(LoadBitmap, hInstance, $OfsCStr("BMP_IND_GREEN"))

  ;Create brushes
  mov [xsi].hBrushLineIndRed,   $invoke(CreateSolidBrush, $RGB(255,000,000))
  mov [xsi].hBrushLineIndYellow,$invoke(CreateSolidBrush, $RGB(255,255,000))
  mov [xsi].hBrushLineIndGreen, $invoke(CreateSolidBrush, $RGB(000,255,000))
MethodEnd
