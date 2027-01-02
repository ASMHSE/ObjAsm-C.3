;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 16:42:51
;(C) G. Friedrich April 2024
;Source file: z:\tmp\run\old\ce\header\10.0.22000.0\um\dde.h
;             Created on (UTC) 21/06/2021 18:01:22
;             Last modified on (UTC) 21/06/2021 18:01:22

ifndef _DDEHEADER_INCLUDED_
  _DDEHEADER_INCLUDED_ equ <>
  ifndef _WINDEF_
    include windef.inc
  endif
  include winapifamily.inc
  ;[...]
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    WM_DDE_FIRST equ 03E0h
    WM_DDE_INITIATE equ <(WM_DDE_FIRST)>
    WM_DDE_TERMINATE equ (WM_DDE_FIRST + 1)
    WM_DDE_ADVISE equ (WM_DDE_FIRST + 2)
    WM_DDE_UNADVISE equ (WM_DDE_FIRST + 3)
    WM_DDE_ACK equ (WM_DDE_FIRST + 4)
    WM_DDE_DATA equ (WM_DDE_FIRST + 5)
    WM_DDE_REQUEST equ (WM_DDE_FIRST + 6)
    WM_DDE_POKE equ (WM_DDE_FIRST + 7)
    WM_DDE_EXECUTE equ (WM_DDE_FIRST + 8)
    WM_DDE_LAST equ (WM_DDE_FIRST + 8)
    DDEACK struct
      DDEACK_REC record DDEACK_REC_fAck:1, DDEACK_REC_fBusy:1, DDEACK_REC_reserved:6, DDEACK_REC_bAppReturnCode:8
      ifdef __UASM__
      DDEACK_BITS DDEACK_REC <>
      else
      DDEACK_BITS WORD ?
      endif
      ;[...]
    DDEACK ends
    DDEADVISE struct
      DDEADVISE_REC record DDEADVISE_REC_fAckReq:1, DDEADVISE_REC_fDeferUpd:1, DDEADVISE_REC_reserved:14
      ifdef __UASM__
      DDEADVISE_BITS DDEADVISE_REC <>
      else
      DDEADVISE_BITS WORD ?
      endif
      cfFormat SWORD ?
    DDEADVISE ends
    DDEDATA struct
      DDEDATA_REC record DDEDATA_REC_fAckReq:1, DDEDATA_REC_reserved:1, DDEDATA_REC_fRelease:1, DDEDATA_REC_fResponse:1, DDEDATA_REC_unused:12
      ifdef __UASM__
      DDEDATA_BITS DDEDATA_REC <>
      else
      DDEDATA_BITS WORD ?
      endif
      cfFormat SWORD ?
      Value BYTE 1 dup (?)
    DDEDATA ends
    DDEPOKE struct
      DDEPOKE_REC record DDEPOKE_REC_fReserved:2, DDEPOKE_REC_fRelease:1, DDEPOKE_REC_unused:13
      ifdef __UASM__
      DDEPOKE_BITS DDEPOKE_REC <>
      else
      DDEPOKE_BITS WORD ?
      endif
      cfFormat SWORD ?
      Value BYTE 1 dup (?)
    DDEPOKE ends
    DDELN struct
      DDELN_REC record DDELN_REC_fAckReq:1, DDELN_REC_fDeferUpd:1, DDELN_REC_fRelease:1, DDELN_REC_unused:13
      ifdef __UASM__
      DDELN_BITS DDELN_REC <>
      else
      DDELN_BITS WORD ?
      endif
      cfFormat SWORD ?
    DDELN ends
    DDEUP struct
      DDEUP_REC record DDEUP_REC_fAckReq:1, DDEUP_REC_fReserved:1, DDEUP_REC_fRelease:1, DDEUP_REC_fAck:1, DDEUP_REC_unused:12
      ifdef __UASM__
      DDEUP_BITS DDEUP_REC <>
      else
      DDEUP_BITS WORD ?
      endif
      cfFormat SWORD ?
      rgb BYTE 1 dup (?)
    DDEUP ends
    DdeSetQualityOfService proto WIN_STD_CALL_CONV :HWND, :ptr SECURITY_QUALITY_OF_SERVICE, :PSECURITY_QUALITY_OF_SERVICE
    ImpersonateDdeClientWindow proto WIN_STD_CALL_CONV :HWND, :HWND
    PackDDElParam proto WIN_STD_CALL_CONV :UINT, :UINT_PTR, :UINT_PTR
    UnpackDDElParam proto WIN_STD_CALL_CONV :UINT, :LPARAM, :PUINT_PTR, :PUINT_PTR
    FreeDDElParam proto WIN_STD_CALL_CONV :UINT, :LPARAM
    ReuseDDElParam proto WIN_STD_CALL_CONV :LPARAM, :UINT, :UINT, :UINT_PTR, :UINT_PTR
  endif
  ;[...]
endif
