; ==================================================================================================
; Title:      Bass.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm include file for BASS 2.4.18 (32 and 64 bit).
; Notes:      Version C.1.0, December 2026
;               - Initial release. Translated from bass.h (2.4.18.3), only what this project uses.
; Links:      https://www.un4seen.com
; ==================================================================================================


BASSVERSION                 equ   204h                  ;API version, HIWORD of BASS_GetVersion

;Error codes returned by BASS_ErrorGetCode
BASS_OK                     equ   0
BASS_ERROR_FILEOPEN         equ   2
BASS_ERROR_INIT             equ   8
BASS_ERROR_SSL              equ   10
BASS_ERROR_ALREADY          equ   14
BASS_ERROR_NOTAUDIO         equ   17
BASS_ERROR_ILLPARAM         equ   20
BASS_ERROR_NONET            equ   32
BASS_ERROR_TIMEOUT          equ   40
BASS_ERROR_FILEFORM         equ   41
BASS_ERROR_CODEC            equ   44
BASS_ERROR_BUSY             equ   46
BASS_ERROR_UNSTREAMABLE     equ   47
BASS_ERROR_PROTOCOL         equ   48
BASS_ERROR_DENIED           equ   49
BASS_ERROR_CANCEL           equ   51

;BASS_SetConfig options
BASS_CONFIG_FLOATDSP        equ   9
BASS_CONFIG_NET_TIMEOUT     equ   11
BASS_CONFIG_NET_PLAYLIST    equ   21
BASS_CONFIG_DEV_NOTIFY      equ   33                    ;BASS_SetConfigPtr
BASS_CONFIG_NET_READTIMEOUT equ   37
BASS_CONFIG_UNICODE         equ   42

;BASS_DEVICEINFO flags
BASS_DEVICE_ENABLED         equ   1
BASS_DEVICE_DEFAULT         equ   2
BASS_DEVICE_INIT            equ   4

BASS_SAMPLE_8BITS           equ   1
BASS_SAMPLE_FLOAT           equ   100h
STREAMPROC_PUSH             equ   -1

;Stream flags
BASS_STREAM_BLOCK           equ   100000h
BASS_UNICODE                equ   80000000h

;BASS_StreamGetFilePosition modes
BASS_FILEPOS_BUFFERING      equ   9

;Syncs
BASS_SYNC_END               equ   2
BASS_SYNC_META              equ   4
BASS_SYNC_STALL             equ   6
BASS_SYNC_OGG_CHANGE        equ   12
BASS_SYNC_HLS_SEGMENT       equ   10300h                ;BASSHLS add-on

;BASS_ChannelIsActive return values
BASS_ACTIVE_STOPPED         equ   0
BASS_ACTIVE_PLAYING         equ   1
BASS_ACTIVE_STALLED         equ   2

;Channel attributes
BASS_ATTRIB_FREQ            equ   1
BASS_ATTRIB_VOL             equ   2
BASS_ATTRIB_BITRATE         equ   12
BASS_ATTRIB_BUFFER          equ   13
BASS_ATTRIB_VOLDSP          equ   19                    ;Volume in the sample data, before the effects

;Effects
BASS_FX_DX8_PARAMEQ         equ   7

;BASS_ChannelGetData flags
BASS_DATA_FFT1024           equ   80000002h             ;Returns 512 REAL4 values

;BASS_ChannelGetTags types
BASS_TAG_ID3V2              equ   1
BASS_TAG_OGG                equ   2
BASS_TAG_HTTP               equ   3
BASS_TAG_ICY                equ   4
BASS_TAG_META               equ   5
BASS_TAG_HLS_EXTINF         equ   14000h                ;BASSHLS add-on

BASS_PLUGININFO struct                                  ;Returned by BASS_PluginGetInfo
  version         DWORD     ?
  formatc         DWORD     ?
  formats         POINTER   ?
BASS_PLUGININFO ends

BASS_DX8_PARAMEQ struct
  fCenter         REAL4     ?                           ;80..16000 Hz, up to a third of the sample rate
  fBandwidth      REAL4     ?                           ;1..36 semitones
  fGain           REAL4     ?                           ;-15..15 dB
BASS_DX8_PARAMEQ ends

BASS_DEVICEINFO struct
  name_           POINTER   ?                           ;Name
  driver          POINTER   ?                           ;Endpoint ID
  flags           DWORD     ?
if TARGET_BITNESS eq 64
  dAlign          DWORD     ?
endif
BASS_DEVICEINFO ends

BASS_INFO struct
  flags           DWORD     ?
  reserved        DWORD     7 dup(?)
  minbuf          DWORD     ?
  dsver           DWORD     ?
  latency         DWORD     ?                           ;ms
  initflags       DWORD     ?
  speakers        DWORD     ?
  freq            DWORD     ?
BASS_INFO ends

BASS_CHANNELINFO struct
  freq            DWORD     ?                           ;Sample rate
  chans           DWORD     ?
  flags           DWORD     ?
  ctype           DWORD     ?
  origres         DWORD     ?
  plugin          DWORD     ?
  sample          DWORD     ?
if TARGET_BITNESS eq 64
  dAlign          DWORD     ?
endif
  filename        POINTER   ?
BASS_CHANNELINFO ends

@DefProto DllImport, BASS_ChannelGetAttribute, WIN_STD_CALL_CONV,, <:DWORD, :DWORD, :POINTER>, 12
@DefProto DllImport, BASS_ChannelGetData, WIN_STD_CALL_CONV,, <:DWORD, :POINTER, :DWORD>, 12
@DefProto DllImport, BASS_ChannelGetInfo, WIN_STD_CALL_CONV,, <:DWORD, :POINTER>, 8
@DefProto DllImport, BASS_ChannelGetTags, WIN_STD_CALL_CONV,, <:DWORD, :DWORD>, 8
@DefProto DllImport, BASS_ChannelIsActive, WIN_STD_CALL_CONV,, <:DWORD>, 4
@DefProto DllImport, BASS_ChannelPlay, WIN_STD_CALL_CONV,, <:DWORD, :DWORD>, 8
@DefProto DllImport, BASS_ChannelSetAttribute, WIN_STD_CALL_CONV,, <:DWORD, :DWORD, :REAL4>, 12
@DefProto DllImport, BASS_ChannelRemoveFX, WIN_STD_CALL_CONV,, <:DWORD, :DWORD>, 8
@DefProto DllImport, BASS_ChannelSetFX, WIN_STD_CALL_CONV,, <:DWORD, :DWORD, :SDWORD>, 12
@DefProto DllImport, BASS_ChannelSetSync, WIN_STD_CALL_CONV,, <:DWORD, :DWORD, :QWORD, :POINTER, :POINTER>, 24
@DefProto DllImport, BASS_ErrorGetCode, WIN_STD_CALL_CONV,, <>, 0
@DefProto DllImport, BASS_Free, WIN_STD_CALL_CONV,, <>, 0
@DefProto DllImport, BASS_FXSetParameters, WIN_STD_CALL_CONV,, <:DWORD, :POINTER>, 8
@DefProto DllImport, BASS_ChannelGetDevice, WIN_STD_CALL_CONV,, <:DWORD>, 4
@DefProto DllImport, BASS_ChannelGetPosition, WIN_STD_CALL_CONV,, <:DWORD, :DWORD>, 8
@DefProto DllImport, BASS_ChannelLock, WIN_STD_CALL_CONV,, <:DWORD, :DWORD>, 8
@DefProto DllImport, BASS_ChannelSetDevice, WIN_STD_CALL_CONV,, <:DWORD, :DWORD>, 8
@DefProto DllImport, BASS_ChannelSetDSP, WIN_STD_CALL_CONV,, <:DWORD, :POINTER, :POINTER, :SDWORD>, 16
@DefProto DllImport, BASS_GetDeviceInfo, WIN_STD_CALL_CONV,, <:DWORD, :POINTER>, 8
@DefProto DllImport, BASS_GetInfo, WIN_STD_CALL_CONV,, <:POINTER>, 4
@DefProto DllImport, BASS_GetVersion, WIN_STD_CALL_CONV,, <>, 0
@DefProto DllImport, BASS_SetConfigPtr, WIN_STD_CALL_CONV,, <:DWORD, :POINTER>, 8
@DefProto DllImport, BASS_SetDevice, WIN_STD_CALL_CONV,, <:DWORD>, 4
@DefProto DllImport, BASS_StreamCreate, WIN_STD_CALL_CONV,, <:DWORD, :DWORD, :DWORD, :POINTER, :POINTER>, 20
@DefProto DllImport, BASS_StreamPutData, WIN_STD_CALL_CONV,, <:DWORD, :POINTER, :DWORD>, 12
@DefProto DllImport, BASS_Init, WIN_STD_CALL_CONV,, <:SDWORD, :DWORD, :DWORD, :HWND, :POINTER>, 20
@DefProto DllImport, BASS_PluginFree, WIN_STD_CALL_CONV,, <:DWORD>, 4
@DefProto DllImport, BASS_PluginGetInfo, WIN_STD_CALL_CONV,, <:DWORD>, 4
@DefProto DllImport, BASS_PluginLoad, WIN_STD_CALL_CONV,, <:POINTER, :DWORD>, 8
@DefProto DllImport, BASS_SetConfig, WIN_STD_CALL_CONV,, <:DWORD, :DWORD>, 8
@DefProto DllImport, BASS_StreamCancel, WIN_STD_CALL_CONV,, <:POINTER>, 4
@DefProto DllImport, BASS_StreamCreateURL, WIN_STD_CALL_CONV,, <:POINTER, :DWORD, :DWORD, :POINTER, :POINTER>, 20
@DefProto DllImport, BASS_Start, WIN_STD_CALL_CONV,, <>, 0
@DefProto DllImport, BASS_StreamFree, WIN_STD_CALL_CONV,, <:DWORD>, 4
@DefProto DllImport, BASS_StreamGetFilePosition, WIN_STD_CALL_CONV,, <:DWORD, :DWORD>, 8
