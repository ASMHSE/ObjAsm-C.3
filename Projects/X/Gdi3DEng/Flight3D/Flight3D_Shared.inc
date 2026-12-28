; ==================================================================================================
; Title:      Flight3D_Shared.inc
; Author:     G. Friedrich
; Version:    See Flight3D.asm
; Purpose:    ObjAsm Flight3D Application.
; ==================================================================================================


;General information
APP_TITLE                     textequ   <Flight3D>
ABOUT_TEXT                    textequ   <Flight3D, a flight simulator without DirectX>
COPYRIGHT                     textequ   <G. Friedrich   December 2026>
VER_FILEVERSION               equ       1,6,0,0
VER_FILEVERSION_STR           textequ   <1.6.0>
VER_PRODUCTVERSION            equ       1,6,0,0
VER_PRODUCTVERSION_STR        textequ   <1.6.0>

;Build information - updated automatically -
BUILD_NUMBER                  equ       62
BUILD_DATE_STR                textequ   <2026-12-28>
BUILD_BITNESS                 equ       64
BUILD_MODE                    equ       RLS

;Menu IDs
IDM_EXIT                      equ       1000
IDM_RESTART                   equ       1001
IDM_PAUSE                     equ       1002
IDM_SOUND                     equ       1004
IDM_MENU                      equ       1005
IDM_INVERT                    equ       1006
IDM_LEVEL                     equ       1020            ;easy, realistic
IDM_LEVEL_LAST                equ       1021
IDM_PLACE                     equ       1030            ;runway, approach
IDM_PLACE_LAST                equ       1031
IDM_FIELD                     equ       1040            ;airfields
IDM_FIELD_LAST                equ       1043
IDM_WIND                      equ       1050            ;calm to strong
IDM_WIND_LAST                 equ       1053
IDM_CLOUDS                    equ       1060            ;none to overcast
IDM_CLOUDS_LAST               equ       1063
IDM_INFO                      equ       1101
IDM_FULL_SCREEN               equ       1102
IDM_VIEW                      equ       1103
IDM_FINDER                    equ       1104
IDM_HELP_PAGE                 equ       1998
IDM_ABOUT                     equ       1999
IDM_FLIGHT_MENU               equ       2000
IDM_AIRFIELD_MENU             equ       2001
IDM_WEATHER_MENU              equ       2002
IDM_VIEW_MENU                 equ       2003
IDM_HELP_MENU                 equ       2004

BUILD_BIN_FORMAT              equ       EXE

BUILD_BIN_SUFFIX_STR          textequ   <>
