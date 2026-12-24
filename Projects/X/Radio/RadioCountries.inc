; ==================================================================================================
; Title:      RadioCountries.inc
; Author:     G. Friedrich
; Version:    See Radio.asm
; Purpose:    Country names used in Radio.ini and their ISO 3166 codes used by Radio Browser.
; Notes:      Each entry is the code followed by the name, ANSI. The first name of a code is the one
;             that is shown, the last entries are other spellings the user may write.
; ==================================================================================================


.const
CountryTable label BYTE
  db "ADAndorra", 0
  db "AEUnited Arab Emirates", 0
  db "AFAfghanistan", 0
  db "AGAntigua & Barbuda", 0
  db "AIAnguilla", 0
  db "ALAlbania", 0
  db "AMArmenia", 0
  db "AOAngola", 0
  db "ARArgentina", 0
  db "ASAmerican Samoa", 0
  db "ATAustria", 0
  db "AUAustralia", 0
  db "AWAruba", 0
  db "AZAzerbaijan", 0
  db "BABosnia & Herzegovina", 0
  db "BBBarbados", 0
  db "BDBangladesh", 0
  db "BEBelgium", 0
  db "BFBurkina Faso", 0
  db "BGBulgaria", 0
  db "BHBahrain", 0
  db "BIBurundi", 0
  db "BJBenin", 0
  db "BMBermuda", 0
  db "BNBrunei", 0
  db "BOBolivia", 0
  db "BRBrazil", 0
  db "BSBahamas", 0
  db "BTBhutan", 0
  db "BWBotswana", 0
  db "BYBelarus", 0
  db "BZBelize", 0
  db "CACanada", 0
  db "CDCongo (DRC)", 0
  db "CFCentral African Republic", 0
  db "CGCongo", 0
  db "CHSwitzerland", 0
  db "CIIvory Coast", 0
  db "CKCook Islands", 0
  db "CLChile", 0
  db "CMCameroon", 0
  db "CNChina", 0
  db "COColombia", 0
  db "CRCosta Rica", 0
  db "CUCuba", 0
  db "CVCape Verde", 0
  db "CWCuracao", 0
  db "CYCyprus", 0
  db "CZCzechia", 0
  db "DEGermany", 0
  db "DJDjibouti", 0
  db "DKDenmark", 0
  db "DMDominica", 0
  db "DODominican Republic", 0
  db "DZAlgeria", 0
  db "ECEcuador", 0
  db "EEEstonia", 0
  db "EGEgypt", 0
  db "EREritrea", 0
  db "ESSpain", 0
  db "ETEthiopia", 0
  db "FIFinland", 0
  db "FJFiji", 0
  db "FKFalkland Islands", 0
  db "FMMicronesia", 0
  db "FOFaroe Islands", 0
  db "FRFrance", 0
  db "GAGabon", 0
  db "GBUnited Kingdom", 0
  db "GDGrenada", 0
  db "GEGeorgia", 0
  db "GFFrench Guiana", 0
  db "GGGuernsey", 0
  db "GHGhana", 0
  db "GIGibraltar", 0
  db "GLGreenland", 0
  db "GMGambia", 0
  db "GNGuinea", 0
  db "GPGuadeloupe", 0
  db "GQEquatorial Guinea", 0
  db "GRGreece", 0
  db "GTGuatemala", 0
  db "GUGuam", 0
  db "GWGuinea-Bissau", 0
  db "GYGuyana", 0
  db "HKHong Kong", 0
  db "HNHonduras", 0
  db "HRCroatia", 0
  db "HTHaiti", 0
  db "HUHungary", 0
  db "IDIndonesia", 0
  db "IEIreland", 0
  db "ILIsrael", 0
  db "IMIsle of Man", 0
  db "INIndia", 0
  db "IQIraq", 0
  db "IRIran", 0
  db "ISIceland", 0
  db "ITItaly", 0
  db "JEJersey", 0
  db "JMJamaica", 0
  db "JOJordan", 0
  db "JPJapan", 0
  db "KEKenya", 0
  db "KGKyrgyzstan", 0
  db "KHCambodia", 0
  db "KIKiribati", 0
  db "KMComoros", 0
  db "KNSt. Kitts & Nevis", 0
  db "KPNorth Korea", 0
  db "KRSouth Korea", 0
  db "KWKuwait", 0
  db "KYCayman Islands", 0
  db "KZKazakhstan", 0
  db "LALaos", 0
  db "LBLebanon", 0
  db "LCSt. Lucia", 0
  db "LILiechtenstein", 0
  db "LKSri Lanka", 0
  db "LRLiberia", 0
  db "LSLesotho", 0
  db "LTLithuania", 0
  db "LULuxembourg", 0
  db "LVLatvia", 0
  db "LYLibya", 0
  db "MAMorocco", 0
  db "MCMonaco", 0
  db "MDMoldova", 0
  db "MEMontenegro", 0
  db "MGMadagascar", 0
  db "MHMarshall Islands", 0
  db "MKNorth Macedonia", 0
  db "MLMali", 0
  db "MMMyanmar", 0
  db "MNMongolia", 0
  db "MOMacao", 0
  db "MQMartinique", 0
  db "MRMauritania", 0
  db "MSMontserrat", 0
  db "MTMalta", 0
  db "MUMauritius", 0
  db "MVMaldives", 0
  db "MWMalawi", 0
  db "MXMexico", 0
  db "MYMalaysia", 0
  db "MZMozambique", 0
  db "NANamibia", 0
  db "NCNew Caledonia", 0
  db "NENiger", 0
  db "NGNigeria", 0
  db "NINicaragua", 0
  db "NLNetherlands", 0
  db "NONorway", 0
  db "NPNepal", 0
  db "NRNauru", 0
  db "NZNew Zealand", 0
  db "OMOman", 0
  db "PAPanama", 0
  db "PEPeru", 0
  db "PFFrench Polynesia", 0
  db "PGPapua New Guinea", 0
  db "PHPhilippines", 0
  db "PKPakistan", 0
  db "PLPoland", 0
  db "PRPuerto Rico", 0
  db "PSPalestine", 0
  db "PTPortugal", 0
  db "PWPalau", 0
  db "PYParaguay", 0
  db "QAQatar", 0
  db "REReunion", 0
  db "RORomania", 0
  db "RSSerbia", 0
  db "RURussia", 0
  db "RWRwanda", 0
  db "SASaudi Arabia", 0
  db "SBSolomon Islands", 0
  db "SCSeychelles", 0
  db "SDSudan", 0
  db "SESweden", 0
  db "SGSingapore", 0
  db "SISlovenia", 0
  db "SKSlovakia", 0
  db "SLSierra Leone", 0
  db "SMSan Marino", 0
  db "SNSenegal", 0
  db "SOSomalia", 0
  db "SRSuriname", 0
  db "SSSouth Sudan", 0
  db "STSao Tome & Principe", 0
  db "SVEl Salvador", 0
  db "SXSint Maarten", 0
  db "SYSyria", 0
  db "SZEswatini", 0
  db "TCTurks & Caicos Islands", 0
  db "TDChad", 0
  db "TGTogo", 0
  db "THThailand", 0
  db "TJTajikistan", 0
  db "TLTimor-Leste", 0
  db "TMTurkmenistan", 0
  db "TNTunisia", 0
  db "TOTonga", 0
  db "TRTurkey", 0
  db "TTTrinidad & Tobago", 0
  db "TVTuvalu", 0
  db "TWTaiwan", 0
  db "TZTanzania", 0
  db "UAUkraine", 0
  db "UGUganda", 0
  db "USUnited States", 0
  db "UYUruguay", 0
  db "UZUzbekistan", 0
  db "VAVatican City", 0
  db "VCSt. Vincent & Grenadines", 0
  db "VEVenezuela", 0
  db "VGBritish Virgin Islands", 0
  db "VIU.S. Virgin Islands", 0
  db "VNVietnam", 0
  db "VUVanuatu", 0
  db "WSSamoa", 0
  db "XKKosovo", 0
  db "YEYemen", 0
  db "YTMayotte", 0
  db "ZASouth Africa", 0
  db "ZMZambia", 0
  db "ZWZimbabwe", 0
  db "CZCzech Republic", 0
  db "USUSA", 0
  db "GBUK", 0
  db "GBGreat Britain", 0
  db "AEUAE", 0
  db "TRTurkiye", 0
  db "NLHolland", 0
  db "KRKorea", 0
  db 0

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  CountryCode
; Purpose:    Return the code of a country.
; Arguments:  Arg1: -> Country name. Upper and lower case are equal.
;             Arg2: -> Buffer for 4 characters. It is empty if the country is not known.
; Return:     eax = TRUE if found.

CountryCode proc uses xbx xdi xsi pName:PSTRING, pCode:PSTRING
  lea xsi, CountryTable
  mov xax, pCode
  m2z CHR ptr [xax]
  .while BYTE ptr [xsi] != 0
    mov xbx, xsi                                        ;xbx -> Entry
    add xsi, 2
    mov xdi, pName
    .while TRUE
      movzx eax, BYTE ptr [xsi]
      movzx ecx, CHR ptr [xdi]
      .if eax >= "A" && eax <= "Z"
        or eax, 20h
      .endif
      .if ecx >= "A" && ecx <= "Z"
        or ecx, 20h
      .endif
      .break .if eax != ecx || eax == 0
      inc xsi
      add xdi, sizeof(CHR)
    .endw
    .if eax == ecx
      mov xdi, pCode
      movzx eax, BYTE ptr [xbx]
      mov CHR ptr [xdi], ax
      movzx eax, BYTE ptr [xbx + 1]
      mov CHR ptr [xdi + sizeof(CHR)], ax
      m2z CHR ptr [xdi + 2*sizeof(CHR)]
      mov eax, TRUE
      ret
    .endif
    .while BYTE ptr [xsi] != 0
      inc xsi
    .endw
    inc xsi
  .endw
  xor eax, eax
  ret
CountryCode endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CountryName
; Purpose:    Return the name of a country.
; Arguments:  Arg1: -> Code, e.g. "CH".
;             Arg2: -> Buffer for MAX_COUNTRY_CHARS characters. It gets the code if it is not known.
; Return:     Nothing.

CountryName proc uses xbx xdi xsi pCode:PSTRING, pName:PSTRING
  mov xdi, pName
  mov xbx, pCode
  invoke StrCCopy, xdi, xbx, MAX_COUNTRY_CHARS - 1
  lea xsi, CountryTable
  .while BYTE ptr [xsi] != 0
    movzx eax, BYTE ptr [xsi]
    movzx ecx, BYTE ptr [xsi + 1]
    add xsi, 2
    .if ax == CHR ptr [xbx] && cx == CHR ptr [xbx + sizeof(CHR)]
      .repeat
        movzx eax, BYTE ptr [xsi]
        mov CHR ptr [xdi], ax
        inc xsi
        add xdi, sizeof(CHR)
      .until eax == 0
      ret
    .endif
    .while BYTE ptr [xsi] != 0
      inc xsi
    .endw
    inc xsi
  .endw
  ret
CountryName endp
