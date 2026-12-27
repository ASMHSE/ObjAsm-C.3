; ==================================================================================================
; Title:      AreVisualStylesEnabled_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Bitness neutral code.
; ==================================================================================================


if TARGET_BITNESS eq 32
  % include &IncPath&Windows\uxtheme.inc
else
  IsThemeActive proto                                   ;Win64 calling convention (no stdcall
  IsAppThemed proto                                     ;  decoration, undecorated exports)
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  AreVisualStylesEnabled
; Purpose:    Determine if there is an activated theme for the running application
; Arguments:  None.
; Return:     eax = TRUE if the application is themed, otherwise FALSE.

.code
align ALIGN_CODE
AreVisualStylesEnabled proc
  .if $invoke(IsThemeActive) != 0
    invoke IsAppThemed
  .endif
  ret
AreVisualStylesEnabled endp
