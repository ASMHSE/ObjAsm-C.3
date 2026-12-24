; ==================================================================================================
; Title:      NetComHttpServer_Shared.inc
; Author:     G. Friedrich
; Version:    See NetComHttpServer.asm
; ==================================================================================================


;General information
APP_TITLE                     textequ   <NetCom HTTP Server>
ABOUT_TEXT                    textequ   <NetCom HTTP Server>
COPYRIGHT                     textequ   <G. Friedrich   December 2026>
VER_FILEVERSION               equ       1,0,0,0
VER_FILEVERSION_STR           textequ   <1.0>
VER_PRODUCTVERSION            equ       1,0,0,0
VER_PRODUCTVERSION_STR        textequ   <1.0>

;Build information - updated automatically -
BUILD_NUMBER                  equ       1
BUILD_DATE_STR                textequ   <2026-12-23>
BUILD_BITNESS                 equ       64
BUILD_MODE                    equ       RLS
BUILD_BIN_FORMAT              equ       EXE
BUILD_BIN_SUFFIX_STR          textequ   <>

;Menu
IDM_COPYURL                   equ       1000
IDM_OPENHTTP                  equ       1001
IDM_OPENHTTPS                 equ       1002
IDM_OPENFOLDER                equ       1003
IDM_CLEARLOG                  equ       1004
IDM_EXIT                      equ       1005
IDM_STARTSTOP                 equ       1010
IDM_SETTINGS                  equ       1011
IDM_CERTIFICATE               equ       1012
IDM_TOPMOST                   equ       1020
IDM_HELP                      equ       1100
IDM_ABOUT                     equ       1101

;Dialogs
IDD_ABOUT                     equ       3000
IDD_SETTINGS                  equ       3100
IDC_SET_HTTP                  equ       3101
IDC_SET_HTTPPORT              equ       3102
IDC_SET_HTTPS                 equ       3103
IDC_SET_HTTPSPORT             equ       3104
IDC_SET_FOLDER                equ       3105
IDC_SET_BROWSE                equ       3106
IDC_SET_LOCAL                 equ       3107
IDC_SET_TIMEOUT               equ       3108
IDC_SET_AUTOSTART             equ       3109
IDC_SET_CERTNAME              equ       3110
IDC_SET_LOGIN                 equ       3111
IDC_SET_USER                  equ       3112
IDC_SET_PASSWORD              equ       3113
