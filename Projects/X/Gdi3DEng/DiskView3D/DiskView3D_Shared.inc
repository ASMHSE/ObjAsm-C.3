; ==================================================================================================
; Title:      DiskView3D_Shared.inc
; Author:     G. Friedrich
; Version:    See DiskView3D.asm
; Purpose:    ObjAsm DiskView3D Application.
; ==================================================================================================


;General information
APP_TITLE                     textequ   <DiskView3D>
ABOUT_TEXT                    textequ   <DiskView3D, a disk as a city>
COPYRIGHT                     textequ   <G. Friedrich   December 2026>
VER_FILEVERSION               equ       0,5,0,0
VER_FILEVERSION_STR           textequ   <0.5.0>
VER_PRODUCTVERSION            equ       0,5,0,0
VER_PRODUCTVERSION_STR        textequ   <0.5.0>

;Build information - updated automatically -
BUILD_NUMBER                  equ       8
BUILD_DATE_STR                textequ   <2026-12-26>
BUILD_BITNESS                 equ       64
BUILD_MODE                    equ       RLS

;Menu IDs
IDM_EXIT                      equ       1000
IDM_CHOOSE                    equ       1001
IDM_START                     equ       1002
IDM_READ                      equ       1003
IDM_LEVEL                     equ       1004
IDM_WATCH                     equ       1005
IDM_UP                        equ       1010
IDM_OVERVIEW                  equ       1011
IDM_LIST                      equ       1012
IDM_FIND                      equ       1013
IDM_TOP                       equ       1014
IDM_TYPE                      equ       1020
IDM_AGE                       equ       1021
IDM_CONTRAST                  equ       1022
IDM_INFO                      equ       1101
IDM_FULL_SCREEN               equ       1102
IDM_KEYS                      equ       1103
IDM_ABOUT                     equ       1999

;XMenu needs an ID for each item, also for the menus of the menu bar and for the separators
IDM_BAR_DISK                  equ       1201
IDM_BAR_VIEW                  equ       1202
IDM_BAR_HELP                  equ       1203
IDM_BAR_FILE                  equ       1204
IDM_BAR_FOLDER                equ       1205
IDM_SEP1                      equ       1211
IDM_SEP2                      equ       1212
IDM_SEP3                      equ       1213
IDM_SEP4                      equ       1214
IDM_SEP5                      equ       1215
IDM_SEP6                      equ       1216
IDM_SEP7                      equ       1217
IDM_CONTEXT                   equ       1300

;Menu icons
IDI_MENU                      equ       2000
IDI_MENU_LIGHT                equ       2100            ;For dark menus

;Popup menu
IDP_OPEN                      equ       2001
IDP_ENTER                     equ       2002
IDP_EXPLORER                  equ       2003
IDP_COPY                      equ       2004
IDP_READ                      equ       2005

BUILD_BIN_FORMAT              equ       EXE

BUILD_BIN_SUFFIX_STR          textequ   <>
