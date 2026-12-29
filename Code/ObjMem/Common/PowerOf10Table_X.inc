; ==================================================================================================
; Title:      PowerOf10Table_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Powers of 10 as REAL10 values in steps of 16 BYTEs.
;               - The values 10^0 to 10^27 are exact. The others are the results of fExpT, so that
;                 St0ToStr rounds numbers ending with 5 as before.
; ==================================================================================================


public PowerOf10Table
public PowerOf10Table2

.const
align 16
  QWORD 09E74D1B791E07E67h, 03FA5h                      ;10^-27
  QWORD 0C612062576589E04h, 03FA8h                      ;10^-26
  QWORD 0F79687AED3EEC58Ah, 03FABh                      ;10^-25
  QWORD 09ABE14CD44753B79h, 03FAFh                      ;10^-24
  QWORD 0C16D9A0095928A18h, 03FB2h                      ;10^-23
  QWORD 0F1C90080BAF72CA2h, 03FB5h                      ;10^-22
  QWORD 0971DA05074DA7BE8h, 03FB9h                      ;10^-21
  QWORD 0BCE5086492111AE6h, 03FBCh                      ;10^-20
  QWORD 0EC1E4A7DB69561A4h, 03FBFh                      ;10^-19
  QWORD 09392EE8E921D5D09h, 03FC3h                      ;10^-18
  QWORD 0B877AA3236A4B44Fh, 03FC6h                      ;10^-17
  QWORD 0E69594BEC44DE167h, 03FC9h                      ;10^-16
  QWORD 0901D7CF73AB0ACE3h, 03FCDh                      ;10^-15
  QWORD 0B424DC35095CD81Fh, 03FD0h                      ;10^-14
  QWORD 0E12E13424BB40E2Bh, 03FD3h                      ;10^-13
  QWORD 08CBCCC096F5088DDh, 03FD7h                      ;10^-12
  QWORD 0AFEBFF0BCB24AAFAh, 03FDAh                      ;10^-11
  QWORD 0DBE6FECEBDEDD5BCh, 03FDDh                      ;10^-10
  QWORD 089705F4136B4A598h, 03FE1h                      ;10^-9
  QWORD 0ABCC77118461CF01h, 03FE4h                      ;10^-8
  QWORD 0D6BF94D5E57A42C6h, 03FE7h                      ;10^-7
  QWORD 08637BD05AF6C69BEh, 03FEBh                      ;10^-6
  QWORD 0A7C5AC471B478422h, 03FEEh                      ;10^-5
  QWORD 0D1B71758E219652Eh, 03FF1h                      ;10^-4
  QWORD 083126E978D4FDF3Fh, 03FF5h                      ;10^-3
  QWORD 0A3D70A3D70A3D70Bh, 03FF8h                      ;10^-2
  QWORD 0CCCCCCCCCCCCCCCEh, 03FFBh                      ;10^-1
PowerOf10Table label XMMWORD
  QWORD 08000000000000000h, 03FFFh                      ;10^0
  QWORD 0A000000000000000h, 04002h                      ;10^1
  QWORD 0C800000000000000h, 04005h                      ;10^2
  QWORD 0FA00000000000000h, 04008h                      ;10^3
  QWORD 09C40000000000000h, 0400Ch                      ;10^4
  QWORD 0C350000000000000h, 0400Fh                      ;10^5
  QWORD 0F424000000000000h, 04012h                      ;10^6
  QWORD 09896800000000000h, 04016h                      ;10^7
  QWORD 0BEBC200000000000h, 04019h                      ;10^8
  QWORD 0EE6B280000000000h, 0401Ch                      ;10^9
  QWORD 09502F90000000000h, 04020h                      ;10^10
  QWORD 0BA43B74000000000h, 04023h                      ;10^11
  QWORD 0E8D4A51000000000h, 04026h                      ;10^12
  QWORD 09184E72A00000000h, 0402Ah                      ;10^13
  QWORD 0B5E620F480000000h, 0402Dh                      ;10^14
  QWORD 0E35FA931A0000000h, 04030h                      ;10^15
  QWORD 08E1BC9BF04000000h, 04034h                      ;10^16
  QWORD 0B1A2BC2EC5000000h, 04037h                      ;10^17
  QWORD 0DE0B6B3A76400000h, 0403Ah                      ;10^18
  QWORD 08AC7230489E80000h, 0403Eh                      ;10^19
  QWORD 0AD78EBC5AC620000h, 04041h                      ;10^20
  QWORD 0D8D726B7177A8000h, 04044h                      ;10^21
  QWORD 0878678326EAC9000h, 04048h                      ;10^22
  QWORD 0A968163F0A57B400h, 0404Bh                      ;10^23
  QWORD 0D3C21BCECCEDA100h, 0404Eh                      ;10^24
  QWORD 084595161401484A0h, 04052h                      ;10^25
  QWORD 0A56FA5B99019A5C8h, 04055h                      ;10^26
  QWORD 0CECB8F27F4200F3Ah, 04058h                      ;10^27

;Powers with the exponent 2^n, used by the macro ScaleByPowerOf10
PowerOf10Table2 label XMMWORD
  QWORD 08E1BC9BF04000000h, 04034h                      ;10^16
  QWORD 09DC5ADA82B70B59Eh, 04069h                      ;10^32
  QWORD 0C2781F49FFCFA6D5h, 040D3h                      ;10^64
  QWORD 093BA47C980E98CE0h, 041A8h                      ;10^128
  QWORD 0AA7EEBFB9DF9DE8Eh, 04351h                      ;10^256
  QWORD 0E319A0AEA60E91C7h, 046A3h                      ;10^512
  QWORD 0C976758681750C17h, 04D48h                      ;10^1024
  QWORD 09E8B3B5DC53D5DE5h, 05A92h                      ;10^2048
  QWORD 0C46052028A20979Bh, 07525h                      ;10^4096
