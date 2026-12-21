; ==================================================================================================
; Title:      DatabaseRelational_Shared.inc
; Author:     G. Friedrich
; Version:    See DatabaseRelational.asm
; Purpose:    Shared definitions for this ObjAsm application (also used by the resource script).
; ==================================================================================================


;General information
APP_TITLE                     textequ   <Relational Database>
ABOUT_TEXT                    textequ   <ObjAsm Relational Database Example>
COPYRIGHT                     textequ   <G. Friedrich   December 2026>
VER_FILEVERSION               equ       1,0,0,0
VER_FILEVERSION_STR           textequ   <1.0>
VER_PRODUCTVERSION            equ       1,0,0,0
VER_PRODUCTVERSION_STR        textequ   <1.0>

;Build information - updated automatically -
BUILD_NUMBER                  equ       7
BUILD_DATE_STR                textequ   <2026-12-21>
BUILD_BITNESS                 equ       64
BUILD_MODE                    equ       RLS

;Dialog
IDD_DLG_MAIN                  equ       1000

IDC_LV_CUST                   equ       1001
IDC_EDT_CNAME                 equ       1002
IDC_EDT_CEMAIL                equ       1003
IDC_BTN_CADD                  equ       1004
IDC_BTN_CDEL                  equ       1005

IDC_LV_ORD                    equ       1011
IDC_BTN_OADD                  equ       1012
IDC_BTN_ODEL                  equ       1013

IDC_LV_ITEM                   equ       1021
IDC_CBO_IPROD                 equ       1022
IDC_EDT_IQTY                  equ       1023
IDC_BTN_IADD                  equ       1024
IDC_BTN_IDEL                  equ       1025

IDC_LV_PROD                   equ       1031
IDC_EDT_PCODE                 equ       1032
IDC_EDT_PNAME                 equ       1033
IDC_EDT_PPRICE                equ       1034
IDC_BTN_PADD                  equ       1035
IDC_BTN_PDEL                  equ       1036
IDC_BTN_PCODE                 equ       1037

IDC_TXT_TX                    equ       1041
IDC_BTN_TBEGIN                equ       1042
IDC_BTN_TCOMMIT               equ       1043
IDC_BTN_TROLLBACK             equ       1044

IDC_BTN_TESTS                 equ       1051
IDC_BTN_VALIDATE              equ       1052
IDC_BTN_RESET                 equ       1053

IDC_LST_LOG                   equ       1061

BUILD_BIN_FORMAT              equ       EXE
BUILD_BIN_SUFFIX_STR          textequ   <>
