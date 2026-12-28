; ==================================================================================================
; Title:      IsHardwareFeaturePresent_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Bitness neutral code.
; ==================================================================================================


if TARGET_BITNESS eq 32
  $PushF textequ <pushfd>
  $PopF  textequ <popfd>
else
  $PushF textequ <pushfq>
  $PopF  textequ <popfq>
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  IsHardwareFeaturePresent
; Purpose:    Check if a CPU hardware feature is present on the system.
; Arguments:  Arg1: CPUID feature ID.
; Notes:      Check IHFP_xxx equates in ObjMem.inc file.
; Return:     eax = TRUE or FALSE.

.code
align ALIGN_CODE
IsHardwareFeaturePresent proc uses xbx xdi xsi bFeature:BYTE
  ; --------------------------------------------------------------------
  ; Step 1: Test CPUID availability (FLAGS.ID = bit 21)
  ; --------------------------------------------------------------------
  $PushF
  pop xax
  mov xdx, xax                                          ;Save the original flags
  xor eax, 000200000h                                   ;Toggle bit 21 (ID)
  push xax
  $PopF                                                 ;Write the modified flags
  $PushF
  pop xax                                               ;Read back the current flags
  push xdx
  $PopF                                                 ;Restore the original flags
  cmp eax, edx                                          ;Was bit 21 successfully toggled?
  jne @F
  xor eax, eax                                          ;No => CPUID not available => FALSE
  ret

@@:
  ; --------------------------------------------------------------------
  ; Step 2: Execute CPUID(0)
  ; --------------------------------------------------------------------

if TARGET_BITNESS eq 32
  movzx edi, bFeature                                   ;Cache bFeature in edi (survives all CPUID calls)
else
  movzx edi, cl                                         ;Cache bFeature in edi (survives all CPUID calls)
endif

  xor eax, eax                                          ;CPUID function 0
  cpuid                                                 ;EAX = max basic leaf, EBX/EDX/ECX = vendor ID
  mov esi, eax                                          ;Cache max basic leaf in ESI

  ; --------------------------------------------------------------------
  ; Step 3: Check vendor string => "GenuineIntel"=>
  ;   EBX = "Genu"  => little-endian DWORD = "uneG"
  ;   EDX = "ineI"  => little-endian DWORD = "Ieni"
  ;   ECX = "ntel"  => little-endian DWORD = "letn"
  ; --------------------------------------------------------------------
  cmp ebx, "uneG"
  jne @@NoIntelCPU
  cmp edx, "Ieni"
  jne @@NoIntelCPU
  cmp ecx, "letn"
  jne @@NoIntelCPU

  ; --------------------------------------------------------------------
  ; Intel path: filter out reserved EDX bits 10, 20, 30
  ; All three comparisons jump to shared @@ReturnFalse
  ; --------------------------------------------------------------------
  cmp edi, 30
  je @@ReturnFalse
  cmp edi, 20
  je @@ReturnFalse
  cmp edi, 10
  je @@ReturnFalse
  jmp @@Next                                            ;No reserved bit => proceed to feature query

; ---------------------------------------------------------------------
; Shared exit label for all FALSE returns
; (Intel reserved, no basic leaf, no extended leaf)
; ---------------------------------------------------------------------
align ALIGN_CODE
@@ReturnFalse:
  xor eax, eax
  ret

; ---------------------------------------------------------------------
; Non-Intel path: bFeature 30-31 => CPUID(80000001h)
; ---------------------------------------------------------------------
align ALIGN_CODE
@@NoIntelCPU:
  cmp edi, 30
  jb @@Next                                             ;< 30 => basic leaf path
  cmp edi, 31
  ja @@Next                                             ;> 31 => basic leaf path (ECX bits)

  ; Check extended leaf availability before calling CPUID(80000001h)
  mov eax, 80000000h
  cpuid                                                 ;EAX = highest supported extended leaf
  cmp eax, 80000001h
  jb @@ReturnFalse                                      ;Extended leaf 80000001h not available => FALSE

  mov eax, 80000001h
  cpuid                                                 ;EDX = extended feature flags
  jmp @@Exam

; ---------------------------------------------------------------------
; Basic leaf path: CPUID(1) => EDX (bFeature  0-31)
;                           => ECX (bFeature 32-63)
; ---------------------------------------------------------------------
align ALIGN_CODE
@@Next:
  test esi, esi                                         ;ESI = max basic leaf from CPUID(0)
  jz @@ReturnFalse                                      ;Max leaf = 0 => CPUID(1) not available

  xor eax, eax
  inc eax                                               ;EAX = 1
  cmp edi, 31                                           ;bFeature > 31 => query ECX bits
  ja @@ECX?
  cpuid                                                 ;EDX = feature flags (bits  0-31)
  jmp @@Exam

align ALIGN_CODE
@@ECX?:
  sub edi, 32                                           ;Normalise feature index to ECX bit range (0-31)
  cpuid                                                 ;ECX = feature flags (bits 32-63 of query)
  mov edx, ecx                                          ;ECX => EDX for unified @@Exam path

; ---------------------------------------------------------------------
; Shared evaluation: test bit bFeature in EDX
; ---------------------------------------------------------------------
@@Exam:
  mov ecx, edi                                          ;Reload (possibly normalised) feature index
  mov eax, edx                                          ;Feature flags into EAX
  shr eax, cl                                           ;Shift requested bit into position 0
  and eax, 1                                            ;Mask all other bits => TRUE (1) or FALSE (0)
  ret
IsHardwareFeaturePresent endp
