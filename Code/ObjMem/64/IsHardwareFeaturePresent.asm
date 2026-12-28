; ==================================================================================================
; Title:      IsHardwareFeaturePresent.asm
; Author:     G. Friedrich
; Version:    C.2.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.2.0, May 2026
;               - EFLAGS.ID (bit 21) is restored after the test.
;               - ESI saved; max basic leaf from CPUID(0) cached.
;               - Max basic leaf check added before CPUID(1).
;               - Extended leaf check added before CPUID(80000001h).
;               - Intel reserved bits consolidated to shared @@ReturnFalse.
;             Version C.2.1, December 2026
;               - Code moved to Common\IsHardwareFeaturePresent_X.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

; --------------------------------------------------------------------------------------------------
; Procedure:  IsHardwareFeaturePresent
; Purpose:    Check if a CPU hardware feature is present on the system.
; Arguments:  Arg1: CPUID feature ID (CL, x64 Microsoft calling convention).
; Notes:      Check IHFP_xxx equates in ObjMem.inc file.
; Return:     eax = TRUE or FALSE.

% include &ObjMemPath&Common\IsHardwareFeaturePresent_X.inc

end
