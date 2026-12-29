; ==================================================================================================
; Title:      Radio_Shared.inc
; Author:     G. Friedrich
; Version:    See Radio.asm
; Purpose:    Shared definitions of the application and its resource script.
; ==================================================================================================


;General information
APP_TITLE                     textequ   <Radio>
ABOUT_TEXT                    textequ   <Internet radio player>
COPYRIGHT                     textequ   <G. Friedrich   December 2026>
VER_FILEVERSION               equ       1,0,0,0
VER_FILEVERSION_STR           textequ   <1.0>
VER_PRODUCTVERSION            equ       1,0,0,0
VER_PRODUCTVERSION_STR        equ       <1.0>

;Build information - updated automatically -
BUILD_NUMBER                  equ       14
BUILD_DATE_STR                textequ   <2026-12-27>
BUILD_BITNESS                 equ       64
BUILD_MODE                    equ       RLS

;Main dialog
IDD_DLG_MAIN                  equ       1000
IDC_DISPLAY                   equ       1001
IDC_STATIONS                  equ       1002
IDC_BTN_ADDRESS               equ       1004
IDC_BTN_PLAY                  equ       1005
IDC_VOLUME                    equ       1006
IDC_TXT_VOLUME                equ       1007
IDC_CHK_AUTOSTART             equ       1008
IDC_CHK_AUTOPLAY              equ       1009
IDC_BTN_FIND                  equ       1010
IDC_BTN_RESTORE               equ       1011
IDC_TXT_FOUND                 equ       1012
IDC_FOUND                     equ       1013
IDC_BTN_USE                   equ       1014
IDC_BTN_NONE                  equ       1015
IDC_COUNTRY                   equ       1016
IDC_STYLE                     equ       1017
IDC_NAME                      equ       1018
IDC_TXT_COUNT                 equ       1019
IDC_BTN_MORE                  equ       1020
IDC_BTN_REMOVE                equ       1021
IDC_TXT_RESULTS               equ       1023
IDC_RESULTS                   equ       1024
IDC_BTN_ADD                   equ       1025
IDC_BTN_BACK                  equ       1026
IDC_BTN_ABOUT                 equ       1027
IDC_BTN_EQ                    equ       1028
IDC_BTN_OUT                   equ       1029
IDC_BTN_SONGS                 equ       1030
IDC_LBL_COUNTRY               equ       1031        ;Not -1, this is the size grip of Window
IDC_LBL_STYLE                 equ       1032
IDC_LBL_NAME                  equ       1033
IDC_LBL_VOLUME                equ       1034
IDC_BTN_MUTE                  equ       1035
IDC_BTN_VOL_DOWN              equ       1036
IDC_BTN_VOL_UP                equ       1037

;Menus. The items have the IDs of the commands above
IDM_MAIN                      equ       1040
IDM_CONTEXT                   equ       1041
IDM_EXIT                      equ       1042
IDM_PLAY_THIS                 equ       1043        ;Selected station, like Enter
IDM_SONG_COPY                 equ       1044
IDM_SONG_SEARCH               equ       1045
IDM_COMPACT                   equ       1046
IDM_ONTOP                     equ       1047
IDM_VOL_UP                    equ       1048
IDM_VOL_DOWN                  equ       1049

;XMenu needs an ID for each item, also for the menu bar and the separators
IDM_BAR_STATION               equ       1060
IDM_BAR_SOUND                 equ       1061
IDM_BAR_SONGS                 equ       1062
IDM_BAR_OPTIONS               equ       1063
IDM_BAR_HELP                  equ       1064
IDM_SEP1                      equ       1065
IDM_SEP2                      equ       1066
IDM_SEP3                      equ       1067
IDM_SEP4                      equ       1068
IDM_SEP5                      equ       1069
IDM_SEP6                      equ       1070
IDM_SEP7                      equ       1071
IDM_SEP8                      equ       1072
IDM_SEP9                      equ       1073
IDM_SEP10                     equ       1074
IDM_SEP11                     equ       1075

;Menu "Sort by": own order, then the columns
IDM_BAR_SORT                  equ       1080
IDM_SORT_OWN                  equ       1081
IDM_SORT_1                    equ       1082
IDM_SORT_2                    equ       1083
IDM_SORT_3                    equ       1084
IDM_SORT_4                    equ       1085
IDM_SORT_DOWN                 equ       1086

;Menu "Sound": stop timer
IDM_TIMER                     equ       1090
IDM_TIMER_MORE                equ       1091

;Menu "Options"
IDM_LOGO                      equ       1092
IDM_TOUCH                     equ       1094
IDM_BAR_LANG                  equ       1093        ;Menu "Language", in the order of Radio_Lang.rc
IDM_LANG_EN                   equ       1110
IDM_LANG_DE                   equ       1111
IDM_LANG_ES                   equ       1112
IDM_LANG_PT                   equ       1113
IDM_LANG_IT                   equ       1114
IDM_LANG_RU                   equ       1115
IDM_LANG_ZH                   equ       1116

;Menu icons: first ID of each set. Only the ones of the mute button are icon resources
IDI_MENU                      equ       2000
IDI_MENU_LIGHT                equ       2100        ;For dark menus
IDI_MENU_STRIP                equ       2200        ;Plus the size: PNG picture with all icons

;Address dialog
IDD_DLG_ADDRESS               equ       1050
IDC_ADR_TEXT                  equ       1051
IDC_ADR_LABEL                 equ       1052

;About dialog
IDD_DLG_ABOUT                 equ       1100
IDC_ABOUT_VIEW                equ       1101

;Equalizer dialog
IDD_DLG_EQ                    equ       1200
IDC_EQ_ON                     equ       1201
IDC_EQ_PRESET                 equ       1202
IDC_EQ_RESET                  equ       1203
IDC_EQ_STATUS                 equ       1204
IDC_EQ_LABEL                  equ       1205
IDC_EQ_SLIDER                 equ       1210
IDC_EQ_FREQ                   equ       1220        ;Labels
IDC_EQ_VALUE                  equ       1230

;Output dialog
IDD_DLG_OUT                   equ       1300
IDC_OUT_LIST                  equ       1301
IDC_OUT_VOLUME                equ       1302
IDC_OUT_PERCENT               equ       1303
IDC_OUT_HINT                  equ       1304
IDC_OUT_SEARCH                equ       1305
IDC_OUT_AGAIN                 equ       1306
IDC_OUT_ADDRESS               equ       1307
IDC_OUT_ADD                   equ       1308
IDC_OUT_LBL_LIST              equ       1309
IDC_OUT_LBL_VOLUME            equ       1310
IDC_OUT_LBL_ADDRESS           equ       1311

;Stop timer dialog
IDD_DLG_TIMER                 equ       1500
IDC_TMR_AFTER                 equ       1501
IDC_TMR_AT                    equ       1502        ;Next to IDC_TMR_AFTER, see CheckRadioButton
IDC_TMR_HOURS                 equ       1503
IDC_TMR_SPIN_H                equ       1504
IDC_TMR_MINUTES               equ       1505
IDC_TMR_SPIN_M                equ       1506
IDC_TMR_15                    equ       1507        ;Four quick choices
IDC_TMR_30                    equ       1508
IDC_TMR_60                    equ       1509
IDC_TMR_90                    equ       1510
IDC_TMR_TIME                  equ       1511
IDC_TMR_CLOSE                 equ       1512
IDC_TMR_RESULT                equ       1513
IDC_TMR_STATE                 equ       1514
IDC_TMR_CANCEL                equ       1515
IDC_TMR_NOTE                  equ       1516
IDC_TMR_LBL_H                 equ       1517
IDC_TMR_LBL_M                 equ       1518
IDC_TMR_STEP                  equ       1520        ;Touch mode: 8 buttons minus and plus, 1520 is even
IDC_TMR_TEXT_H                equ       1528
IDC_TMR_TEXT_M                equ       1529

;Recently played dialog
IDD_DLG_SONGS                 equ       1400
IDC_SONG_LIST                 equ       1401
IDC_SONG_TEXT                 equ       1402
IDC_SONG_COPY                 equ       1403
IDC_SONG_SEARCH               equ       1404
IDC_SONG_CLEAR                equ       1405

BUILD_BIN_FORMAT              equ       EXE
BUILD_BIN_SUFFIX_STR          textequ   <>
