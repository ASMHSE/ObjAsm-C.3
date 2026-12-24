; ==================================================================================================
; Title:      RadioSearch.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm RadioSearch object: looks for new stations of a country and / or a style.
; Notes:      Version C.1.0, December 2026
;               - Initial release. Based on RadioFinder. Needs WIDE_STRING.
;             - Only the country code, the tags of the style and the text of the name filter are sent to
;               the directory Radio Browser. The most popular stations come first.
;             - The directory knows no wildcards. It gets the longest part between them, SrPick compares
;               the names with the whole pattern.
;             - A worker thread loads the stations and up to FINDER_SLOTS threads test them silently.
;               Each station that plays and is new is posted with WM_MORE_FOUND.
;             - The job can be continued: it knows what was already tested. It is allocated with New,
;               lent to the worker by Begin, comes back with WM_MORE_DONE and is released with
;               SearchFree. WM_MORE_DONE is always posted, also after Cancel.
; ==================================================================================================


SEARCH_MAX_FOUND  equ   360                             ;Stations of a round, all tags together
SEARCH_LIMIT      equ   60                              ;Stations per request
SEARCH_MAX_ROUNDS equ   50
SEARCH_MAX_PASSED equ   20                              ;New stations per search
SEARCH_MAX_TESTS  equ   100                             ;Tests per search
SEARCH_MAX_SEEN   equ   16384

;SEARCH_JOB.Job.dResult
SRR_ENOUGH        equ   0                               ;There may be more
SRR_END           equ   1                               ;The directory has no others
SRR_NOSERVER      equ   2                               ;Directory not reachable
SRR_CANCEL        equ   3

SEARCH_SLOT struct
  pJob            POINTER   ?
  dSlot           DWORD     ?
SEARCH_SLOT ends

SEARCH_JOB struct
  CritSec         CRITICAL_SECTION <>
  Slots           SEARCH_SLOT FINDER_SLOTS dup({})
  hThreads        HANDLE    FINDER_SLOTS dup(?)
  pTags           POINTER   ?                           ;-> ANSI strings, ends with an empty one, or NULL
  dDone           DWORD     ?                           ;Bit n: tag n has no more stations
  dRound          DWORD     ?
  dSeen           DWORD     ?
  dSeenHash       DWORD     SEARCH_MAX_SEEN dup(?)      ;Known addresses and names
  cCountryName    CHR       MAX_COUNTRY_CHARS dup(?)    ;Filter, may be empty
  cStyleName      CHR       MAX_STYLE_CHARS dup(?)      ;Filter, may be empty
  cPattern        CHR       MAX_NAME_CHARS dup(?)       ;Name filter with wildcards or empty
  bOwnTag         BYTE      MAX_STYLE_CHARS*3 + 2 dup(?)  ;Tag of a style the user has invented
  Job             FINDER_JOB <>                         ;cName = name filter. Must be the last member
SEARCH_JOB ends
PSEARCH_JOB typedef ptr SEARCH_JOB


; --------------------------------------------------------------------------------------------------
; Object:     RadioSearch
; Purpose:    Look for new stations.

Object RadioSearch,, RadioFinder
  VirtualMethod     Begin,          PSEARCH_JOB
  RedefineMethod    Init,           POINTER, HWND               ;-> Owner, notification window
  VirtualMethod     New,            PSTRING, PSTRING, PSTRING, DWORD ;-> Country, style, name, HLS
ObjectEnd


.const
;Style, tags of the directory, empty string. The tags are also used to find the style of a station
StyleTable label BYTE
  db "News & Talk", 0
  db "news", 0, "talk", 0, "information", 0, "news talk", 0, 0
  db "Culture", 0
  db "culture", 0, "cultural", 0, "education", 0, 0
  db "Pop", 0
  db "pop", 0, "hits", 0, "top 40", 0, "pop music", 0, 0
  db "Rock", 0
  db "rock", 0, "classic rock", 0, "metal", 0, "hard rock", 0, 0
  db "Alternative", 0
  db "alternative", 0, "indie", 0, "alternative rock", 0, "eclectic", 0, 0
  db "Classical", 0
  db "classical", 0, "classical music", 0, "opera", 0, 0
  db "Jazz", 0
  db "jazz", 0, "smooth jazz", 0, "blues", 0, 0
  db "Lounge", 0
  db "lounge", 0, "chillout", 0, "ambient", 0, "easy listening", 0, 0
  db "Dance", 0
  db "dance", 0, "electronic", 0, "house", 0, "techno", 0, 0
  db "Urban", 0
  db "hip hop", 0, "hip-hop", 0, "hiphop", 0, "rnb", 0, "r&b", 0, "urban", 0, "rap", 0, 0
  db "Oldies", 0
  db "oldies", 0, "classic hits", 0, "80s", 0, "70s", 0, 0
  db "Folk & World", 0
  db "folk", 0, "world music", 0, "traditional", 0, "country", 0, "reggae", 0, 0
  db 0

CStr szSrPath,    "/json/stations/search?order=clickcount&reverse=true&hidebroken=true&limit=60&offset=%u"
CStr szSrTag,     "&tagExact=true&tag="
CStr szSrName,    "&name="
CStr szSrFormats, "aac mp3 ogg opus flac kbps kbit hls 320k 256k 192k 128k 64k hq"

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  SrSame
; Purpose:    Compare an ANSI text with a part of a WIDE text. Upper and lower case are equal.
; Arguments:  Arg1: -> ANSI text.
;             Arg2: -> WIDE text.
;             Arg3: Length of the WIDE text.
; Return:     eax = TRUE if equal.

SrSame proc uses xbx xdi pAnsi:POINTER, pWide:PSTRING, dChars:DWORD
  mov xbx, pAnsi
  mov xdi, pWide
  .while dChars != 0
    movzx eax, BYTE ptr [xbx]
    movzx ecx, CHRW ptr [xdi]
    .if eax >= "A" && eax <= "Z"
      or eax, 20h
    .endif
    .if ecx >= "A" && ecx <= "Z"
      or ecx, 20h
    .endif
    .if eax != ecx || eax == 0
      xor eax, eax
      ret
    .endif
    inc xbx
    add xdi, sizeof(CHRW)
    dec dChars
  .endw
  xor eax, eax
  .if BYTE ptr [xbx] == 0
    inc eax
  .endif
  ret
SrSame endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SrSkip
; Purpose:    Return the string after an ANSI string.

SrSkip proc pAnsi:POINTER
  mov xax, pAnsi
  .while BYTE ptr [xax] != 0
    inc xax
  .endw
  inc xax
  ret
SrSkip endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SrSkipStyle
; Purpose:    Return the next style of StyleTable.
; Arguments:  Arg1: -> Style.
; Return:     xax -> Next style, an empty string at the end.

SrSkipStyle proc pStyle:POINTER
  mov xax, pStyle
  .while BYTE ptr [xax] != 0
    invoke SrSkip, xax
  .endw
  inc xax
  ret
SrSkipStyle endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SrFindTags
; Purpose:    Return the tags of a style.
; Arguments:  Arg1: -> Style.
; Return:     xax -> Tags or NULL if the style is not in the table.

SrFindTags proc uses xbx pStyle:PSTRING
  local dChars:DWORD

  mov dChars, $32($invoke(StrLength, pStyle))
  lea xbx, StyleTable
  .while BYTE ptr [xbx] != 0
    invoke SrSame, xbx, pStyle, dChars
    .if eax != FALSE
      invoke SrSkip, xbx
      ret
    .endif
    invoke SrSkipStyle, xbx
    mov xbx, xax
  .endw
  xor eax, eax
  ret
SrFindTags endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SrStyleOf
; Purpose:    Find the style of a station: the first of its tags that is in the table decides.
; Arguments:  Arg1: -> Tags of the station, separated by commas.
;             Arg2: -> Buffer for MAX_STYLE_CHARS characters. It is empty if no tag is known.
; Return:     Nothing.

SrStyleOf proc uses xbx xdi xsi pTags:PSTRING, pStyle:PSTRING
  local pName:POINTER

  mov xax, pStyle
  m2z CHR ptr [xax]
  mov xsi, pTags
  .while CHR ptr [xsi] != 0
    .while CHR ptr [xsi] == " " || CHR ptr [xsi] == ","
      add xsi, sizeof(CHR)
    .endw
    xor edi, edi                                        ;edi = length of the tag
    .while CHR ptr [xsi + sizeof(CHR)*xdi] != 0 && CHR ptr [xsi + sizeof(CHR)*xdi] != ","
      inc edi
    .endw
    .break .if edi == 0
    lea xbx, StyleTable
    .while BYTE ptr [xbx] != 0
      mov pName, xbx
      invoke SrSkip, xbx
      mov xbx, xax
      .while BYTE ptr [xbx] != 0
        invoke SrSame, xbx, xsi, edi
        .if eax != FALSE
          invoke MultiByteToWideChar, 1252, 0, pName, -1, pStyle, MAX_STYLE_CHARS
          ret
        .endif
        invoke SrSkip, xbx
        mov xbx, xax
      .endw
      inc xbx
    .endw
    lea xsi, [xsi + sizeof(CHR)*xdi]
  .endw
  ret
SrStyleOf endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SrHash
; Purpose:    FNV-1a hash of a text. Collisions only hide a station.
; Arguments:  Arg1: -> Text.
;             Arg2: Start value.
; Return:     eax = Hash.

SrHash proc pText:PSTRING, dStart:DWORD
  mov xcx, pText
  mov eax, dStart
  .while CHR ptr [xcx] != 0
    movzx edx, CHR ptr [xcx]
    xor eax, edx
    imul eax, eax, 1000193h
    add xcx, sizeof(CHR)
  .endw
  ret
SrHash endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SrHashURL
; Purpose:    Hash of an address. http and https, case and a final "/" or ";" do not matter.
; Arguments:  Arg1: -> URL.
; Return:     eax = Hash.

SrHashURL proc uses xbx pURL:PSTRING
  local cText[MAX_URL_CHARS]:CHR

  mov xbx, pURL
  invoke StrPos, xbx, $OfsCStr("://")
  .if xax != NULL
    lea xbx, [xax + 3*sizeof(CHR)]
  .endif
  invoke StrCCopy, addr cText, xbx, MAX_URL_CHARS - 1
  invoke CharLower, addr cText
  invoke StrLength, addr cText
  mov ebx, eax
  .while ebx != 0
    movzx eax, cText[sizeof(CHR)*xbx - sizeof(CHR)]
    .break .if eax != "/" && eax != ";"
    dec ebx
    m2z cText[sizeof(CHR)*xbx]
  .endw
  invoke SrHash, addr cText, 811C9DC5h
  ret
SrHashURL endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SrHashName
; Purpose:    Hash of a name and its country. A final format such as "(AAC 192)" or "| MP3 128k" is
;             ignored.
; Arguments:  Arg1: -> Name.
;             Arg2: -> Country code or empty string.
; Return:     eax = Hash.

SrHashName proc uses xbx xdi xsi pName:PSTRING, pCode:PSTRING
  local cName[MAX_NAME_CHARS]:CHR, cKey[MAX_NAME_CHARS]:CHR, cWord[8]:CHR

  invoke StrCCopy, addr cName, pName, MAX_NAME_CHARS - 1
  xor ebx, ebx
  .while cName[sizeof(CHR)*xbx] != 0
    movzx eax, cName[sizeof(CHR)*xbx]
    .if (eax == "(" || eax == "[" || eax == "|") && ebx > 2
      lea xsi, szSrFormats
      .while CHR ptr [xsi] != 0
        xor edi, edi
        .while CHR ptr [xsi] != 0 && CHR ptr [xsi] != " "
          movzx eax, CHR ptr [xsi]
          mov cWord[sizeof(CHR)*xdi], ax
          inc edi
          add xsi, sizeof(CHR)
        .endw
        m2z cWord[sizeof(CHR)*xdi]
        .if CHR ptr [xsi] != 0
          add xsi, sizeof(CHR)
        .endif
        invoke StrStrI, addr cName[sizeof(CHR)*xbx], addr cWord
        .if xax != NULL
          m2z cName[sizeof(CHR)*xbx]
          .break
        .endif
      .endw
      .break .if cName[sizeof(CHR)*xbx] == 0
    .endif
    inc ebx
  .endw
  invoke FdNormalize, addr cName, addr cKey
  invoke SrHash, addr cKey, 1234567h
  invoke SrHash, pCode, eax
  ret
SrHashName endp

; --------------------------------------------------------------------------------------------------
; Procedures: SrIsSeen, SrAddSeen
; Purpose:    Look for a hash or add it. The caller owns the lock or no thread is running.
; Arguments:  Arg1: -> SEARCH_JOB.
;             Arg2: Hash.
; Return:     SrIsSeen: eax = TRUE or FALSE.

SrIsSeen proc pJob:PSEARCH_JOB, dHash:DWORD
  mov xdx, pJob
  mov eax, dHash
  xor ecx, ecx
  .while ecx < [xdx].SEARCH_JOB.dSeen
    .if eax == [xdx + sizeof(DWORD)*xcx].SEARCH_JOB.dSeenHash
      mov eax, TRUE
      ret
    .endif
    inc ecx
  .endw
  xor eax, eax
  ret
SrIsSeen endp

SrAddSeen proc pJob:PSEARCH_JOB, dHash:DWORD
  mov xdx, pJob
  mov ecx, [xdx].SEARCH_JOB.dSeen
  .if ecx < SEARCH_MAX_SEEN
    mov eax, dHash
    mov [xdx + sizeof(DWORD)*xcx].SEARCH_JOB.dSeenHash, eax
    inc [xdx].SEARCH_JOB.dSeen
  .endif
  ret
SrAddSeen endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SrKnow
; Purpose:    Tell the job that a station is already in the list of the user.
; Arguments:  Arg1: -> SEARCH_JOB. It is not running.
;             Arg2: -> Name.
;             Arg3: -> Country name.
;             Arg4: -> URL.
; Return:     Nothing.

SrKnow proc uses xbx pJob:PSEARCH_JOB, pName:PSTRING, pCountry:PSTRING, pURL:PSTRING
  local cCode[4]:CHR

  invoke CountryCode, pCountry, addr cCode
  invoke SrHashName, pName, addr cCode
  mov ebx, eax
  invoke SrAddSeen, pJob, ebx
  invoke SrHashURL, pURL
  mov ebx, eax
  invoke SrAddSeen, pJob, ebx
  ret
SrKnow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SearchFree
; Purpose:    Release a job that is not running.
; Arguments:  Arg1: -> SEARCH_JOB.
; Return:     Nothing.

SearchFree proc uses xbx pJob:PSEARCH_JOB
  mov xbx, pJob
  invoke DeleteCriticalSection, addr [xbx].SEARCH_JOB.CritSec
  MemFree xbx
  ret
SearchFree endp


; ==================================================================================================
;    Worker procedures
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  SrLoad
; Purpose:    Load the next stations: SEARCH_LIMIT for each tag.
; Arguments:  Arg1: -> SEARCH_JOB.
; Return:     eax = Number of requests, 0 = there are no more stations, -1 = no server answered.

SrLoad proc uses xbx xdi xsi pJob:PSEARCH_JOB
  local pTag:POINTER, dOffset:DWORD, dRequests:DWORD, cTag[MAX_STYLE_CHARS*3]:CHR

  mov xsi, pJob
  m2z dRequests
  m2z [xsi].SEARCH_JOB.Job.dCount
  mov eax, [xsi].SEARCH_JOB.dRound
  .if eax >= SEARCH_MAX_ROUNDS
    xor eax, eax
    ret
  .endif
  imul eax, eax, SEARCH_LIMIT
  mov dOffset, eax
  m2m pTag, [xsi].SEARCH_JOB.pTags, xax
  xor ebx, ebx                                          ;ebx = tag number
  .while TRUE
    .if pTag != NULL
      mov xcx, pTag
      .break .if BYTE ptr [xcx] == 0
      invoke MultiByteToWideChar, CP_UTF8, 0, pTag, -1, addr cTag, lengthof(cTag)
      invoke SrSkip, pTag
      mov pTag, xax
    .else
      .break .if ebx != 0                               ;Without a tag there is only one request
    .endif
    mov eax, [xsi].SEARCH_JOB.dDone
    bt eax, ebx
    .if !CARRY?
      lea xdi, [xsi].SEARCH_JOB.Job.cPath
      invoke wsprintf, xdi, offset szSrPath, dOffset
      .if [xsi].SEARCH_JOB.Job.cCountry != 0
        invoke StrCat, xdi, offset szFdCode
        invoke StrCat, xdi, addr [xsi].SEARCH_JOB.Job.cCountry
      .endif
      .if [xsi].SEARCH_JOB.pTags != NULL
        invoke StrCat, xdi, offset szSrTag
        invoke StrLength, xdi
        lea xcx, [xdi + sizeof(CHR)*xax]
        invoke FdEncode, xcx, addr cTag
      .endif
      .if [xsi].SEARCH_JOB.Job.cName != 0
        invoke StrCat, xdi, offset szSrName
        invoke StrLength, xdi
        lea xcx, [xdi + sizeof(CHR)*xax]
        invoke FdEncode, xcx, addr [xsi].SEARCH_JOB.Job.cName
      .endif
      m2z [xsi].SEARCH_JOB.Job.dRaw
      invoke FdFetch, addr [xsi].SEARCH_JOB.Job
      .if eax == FALSE
        mov eax, -1
        ret
      .endif
      inc dRequests
      .if [xsi].SEARCH_JOB.Job.dRaw < SEARCH_LIMIT
        mov eax, [xsi].SEARCH_JOB.dDone
        bts eax, ebx
        mov [xsi].SEARCH_JOB.dDone, eax
      .endif
    .endif
    inc ebx
  .endw
  inc [xsi].SEARCH_JOB.dRound
  mov eax, dRequests
  ret
SrLoad endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SrPick
; Purpose:    Return the most popular station that is not tested yet and worth a test.
; Arguments:  Arg1: -> SEARCH_JOB.
; Return:     xax -> FOUND_STATION or NULL if there are no others.

SrPick proc uses xbx xdi xsi pJob:PSEARCH_JOB
  local cKey[MAX_NAME_CHARS]:CHR

  mov xsi, pJob
  invoke EnterCriticalSection, addr [xsi].SEARCH_JOB.CritSec
  .while TRUE
    xor edi, edi                                        ;xdi -> Best station
    lea xbx, [xsi].SEARCH_JOB.Job.Stations
    xor ecx, ecx
    .while ecx < [xsi].SEARCH_JOB.Job.dCount
      .if !([xbx].FOUND_STATION.dFlags & FSF_TESTED)
        mov eax, [xbx].FOUND_STATION.dClicks
        .if xdi == NULL || eax > [xdi].FOUND_STATION.dClicks
          mov xdi, xbx
        .endif
      .endif
      add xbx, sizeof(FOUND_STATION)
      inc ecx
    .endw
    .break .if xdi == NULL
    mov xbx, xdi
    mov ecx, [xbx].FOUND_STATION.dFlags
    or [xbx].FOUND_STATION.dFlags, FSF_TESTED
    .continue .if !(ecx & FSF_ONLINE)
    .continue .if (ecx & FSF_HLS) && [xsi].SEARCH_JOB.Job.dHls == FALSE
    .if [xsi].SEARCH_JOB.Job.cCountry != 0
      invoke StrIComp, addr [xsi].SEARCH_JOB.Job.cCountry, addr [xbx].FOUND_STATION.cCountry
      .continue .if eax != 0
    .endif
    .if [xsi].SEARCH_JOB.cPattern != 0
      invoke FdNormalize, addr [xbx].FOUND_STATION.cName, addr cKey
      invoke FdMatch, addr cKey, addr [xsi].SEARCH_JOB.cPattern
      .continue .if eax == FALSE
    .endif
    invoke StrLScan, addr [xbx].FOUND_STATION.cURL, "|"  ;Separator of Radio.ini
    .continue .if xax != NULL
    invoke StrLScan, addr [xbx].FOUND_STATION.cResolved, "|"
    .continue .if xax != NULL
    invoke SrHashURL, addr [xbx].FOUND_STATION.cURL
    invoke SrIsSeen, xsi, eax
    .continue .if eax != FALSE
    .if [xbx].FOUND_STATION.cResolved != 0
      invoke SrHashURL, addr [xbx].FOUND_STATION.cResolved
      invoke SrIsSeen, xsi, eax
      .continue .if eax != FALSE
    .endif
    invoke SrHashName, addr [xbx].FOUND_STATION.cName, addr [xbx].FOUND_STATION.cCountry
    invoke SrIsSeen, xsi, eax
    .break .if eax == FALSE
  .endw
  invoke LeaveCriticalSection, addr [xsi].SEARCH_JOB.CritSec
  mov xax, xdi
  ret
SrPick endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SrLeft
; Purpose:    Check if there are stations that are not tested yet.
; Arguments:  Arg1: -> SEARCH_JOB. No tester is running.
; Return:     eax = TRUE or FALSE.

SrLeft proc pJob:PSEARCH_JOB
  mov xdx, pJob
  mov ecx, [xdx].SEARCH_JOB.Job.dCount
  lea xdx, [xdx].SEARCH_JOB.Job.Stations
  .while ecx != 0
    .if !([xdx].FOUND_STATION.dFlags & FSF_TESTED)
      mov eax, TRUE
      ret
    .endif
    add xdx, sizeof(FOUND_STATION)
    dec ecx
  .endw
  xor eax, eax
  ret
SrLeft endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SrPost
; Purpose:    Post a station that has passed the test, if no other thread has found the same one.
; Arguments:  Arg1: -> SEARCH_JOB.
;             Arg2: -> FOUND_STATION.
; Return:     Nothing.

SrPost proc uses xbx xdi xsi pJob:PSEARCH_JOB, pStation:PFOUND_STATION
  local dName:DWORD, dURL:DWORD, dKnown:DWORD

  mov xsi, pJob
  mov xbx, pStation
  mov dName, $32($invoke(SrHashName, addr [xbx].FOUND_STATION.cName, addr [xbx].FOUND_STATION.cCountry))
  mov dURL, $32($invoke(SrHashURL, addr [xbx].FOUND_STATION.cURL))
  invoke EnterCriticalSection, addr [xsi].SEARCH_JOB.CritSec
  invoke SrIsSeen, xsi, dName
  mov dKnown, eax
  invoke SrIsSeen, xsi, dURL
  or dKnown, eax
  .if dKnown == FALSE
    invoke SrAddSeen, xsi, dName
    invoke SrAddSeen, xsi, dURL
  .endif
  invoke LeaveCriticalSection, addr [xsi].SEARCH_JOB.CritSec
  .if dKnown == FALSE
    MemAlloc sizeof(FOUND_STATION)
    .if xax != NULL
      mov xdi, xax
      invoke MemClone, xdi, xbx, sizeof(FOUND_STATION)
      .if [xsi].SEARCH_JOB.cStyleName != 0
        invoke StrCopy, addr [xdi].FOUND_STATION.cStyle, addr [xsi].SEARCH_JOB.cStyleName
      .else
        invoke SrStyleOf, addr [xdi].FOUND_STATION.cTags, addr [xdi].FOUND_STATION.cStyle
      .endif
      invoke PostMessage, [xsi].SEARCH_JOB.Job.hNotify, WM_MORE_FOUND, xsi, xdi
      .if eax == 0
        MemFree xdi
      .endif
    .endif
  .else
    lock dec [xsi].SEARCH_JOB.Job.dPassed
  .endif
  ret
SrPost endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SrTester
; Purpose:    Thread that tests one station after the other.
; Arguments:  Arg1: -> SEARCH_SLOT.
; Return:     eax = 0.

SrTester proc uses xbx xdi xsi pSlot:POINTER
  mov xdi, pSlot
  mov xsi, [xdi].SEARCH_SLOT.pJob
  .while [xsi].SEARCH_JOB.Job.dPassed < SEARCH_MAX_PASSED && [xsi].SEARCH_JOB.Job.dTests < SEARCH_MAX_TESTS
    invoke FdIsLive, addr [xsi].SEARCH_JOB.Job
    .break .if eax == FALSE
    invoke SrPick, xsi
    .break .if xax == NULL
    mov xbx, xax
    invoke FdTestStation, addr [xsi].SEARCH_JOB.Job, xbx, [xdi].SEARCH_SLOT.dSlot
    .if eax != FALSE
      invoke SrPost, xsi, xbx
    .else
      invoke FdIsLive, addr [xsi].SEARCH_JOB.Job
      .if eax == FALSE
        and [xbx].FOUND_STATION.dFlags, not FSF_TESTED  ;Interrupted: test it again the next time
      .endif
    .endif
  .endw
  xor eax, eax
  ret
SrTester endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SrWorker
; Purpose:    Worker thread.
; Arguments:  Arg1: -> SEARCH_JOB. It is posted to the notification window or released.
; Return:     eax = 0.

SrWorker proc uses xbx xdi xsi pJob:PSEARCH_JOB
  local pFinder:POINTER, pSlot:POINTER

  mov xsi, pJob
  m2m pFinder, [xsi].SEARCH_JOB.Job.pFinder, xax
  .if [xsi].SEARCH_JOB.Job.dServers == 0
    invoke FdServers, addr [xsi].SEARCH_JOB.Job
  .endif
  mov [xsi].SEARCH_JOB.Job.dResult, SRR_ENOUGH
  .while [xsi].SEARCH_JOB.Job.dPassed < SEARCH_MAX_PASSED && [xsi].SEARCH_JOB.Job.dTests < SEARCH_MAX_TESTS
    invoke FdIsLive, addr [xsi].SEARCH_JOB.Job
    .break .if eax == FALSE
    invoke SrLeft, xsi
    .if eax == FALSE
      invoke SrLoad, xsi
      .if eax == -1
        mov [xsi].SEARCH_JOB.Job.dResult, SRR_NOSERVER
        .break
      .elseif eax == 0
        mov [xsi].SEARCH_JOB.Job.dResult, SRR_END
        .break
      .endif
      .continue
    .endif

    xor ebx, ebx                                        ;ebx = number of threads
    xor edi, edi
    .while edi < FINDER_SLOTS
      imul eax, edi, sizeof(SEARCH_SLOT)
      lea xcx, [xsi + xax].SEARCH_JOB.Slots
      mov [xcx].SEARCH_SLOT.pJob, xsi
      mov [xcx].SEARCH_SLOT.dSlot, edi
      mov pSlot, xcx
      invoke CreateThread, NULL, 0, offset SrTester, pSlot, 0, NULL
      .if xax != 0
        mov [xsi + sizeof(HANDLE)*xbx].SEARCH_JOB.hThreads, xax
        inc ebx
      .endif
      inc edi
    .endw
    .break .if ebx == 0
    invoke WaitForMultipleObjects, ebx, addr [xsi].SEARCH_JOB.hThreads, TRUE, INFINITE
    .while ebx != 0
      dec ebx
      invoke CloseHandle, [xsi + sizeof(HANDLE)*xbx].SEARCH_JOB.hThreads
    .endw
  .endw
  invoke FdIsLive, addr [xsi].SEARCH_JOB.Job
  .if eax == FALSE
    mov [xsi].SEARCH_JOB.Job.dResult, SRR_CANCEL
  .endif
  invoke PostMessage, [xsi].SEARCH_JOB.Job.hNotify, WM_MORE_DONE, 0, xsi
  .if eax == 0                                          ;The window is gone
    invoke SearchFree, xsi
  .endif
  mov xbx, pFinder
  lock dec [xbx].$Obj(RadioFinder).dPending             ;Last access to the object
  xor eax, eax
  ret
SrWorker endp


; ==================================================================================================
;    RadioSearch implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     RadioSearch.Begin
; Purpose:    Start or continue a job. WM_MORE_DONE gives it back.
; Arguments:  Arg1: -> SEARCH_JOB.
; Return:     eax = TRUE if it was started.

Method RadioSearch.Begin, uses xbx xsi, pJob:PSEARCH_JOB
  SetObject xsi
  OCall xsi.Cancel
  mov xbx, pJob
  m2z [xbx].SEARCH_JOB.Job.dTests
  m2z [xbx].SEARCH_JOB.Job.dPassed
  m2m [xbx].SEARCH_JOB.Job.dRequest, [xsi].dRequest, eax
  lock inc [xsi].dPending
  invoke CreateThread, NULL, 0, offset SrWorker, xbx, 0, NULL
  .if xax == 0
    lock dec [xsi].dPending
    xor eax, eax
  .else
    invoke CloseHandle, xax
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioSearch.Init
; Purpose:    Initialize the object.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Window that receives the WM_MORE_xxx messages.
; Return:     Nothing.

Method RadioSearch.Init, uses xsi, pOwner:POINTER, hNotifyWnd:HWND
  SetObject xsi
  ACall xsi.Init, pOwner, hNotifyWnd
  mov [xsi].dUser, 20000000h                            ;RadioFinder can run at the same time
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioSearch.New
; Purpose:    Prepare a job. Then call SrKnow for each station of the user and Begin.
; Arguments:  Arg1: -> Country name or empty string.
;             Arg2: -> Style or empty string.
;             Arg3: -> Part of the station name or empty string.
;             Arg4: TRUE if HLS can be played.
; Return:     xax -> SEARCH_JOB or NULL if failed.

Method RadioSearch.New, uses xbx xsi, pCountry:PSTRING, pStyle:PSTRING, pName:PSTRING, dHls:DWORD
  SetObject xsi
  MemAlloc sizeof(SEARCH_JOB) + SEARCH_MAX_FOUND*sizeof(FOUND_STATION), MEM_INIT_ZERO
  .if xax != NULL
    mov xbx, xax
    invoke InitializeCriticalSection, addr [xbx].SEARCH_JOB.CritSec
    mov [xbx].SEARCH_JOB.Job.pFinder, xsi
    m2m [xbx].SEARCH_JOB.Job.hNotify, [xsi].hNotify, xax
    m2m [xbx].SEARCH_JOB.Job.dHls, dHls, eax
    mov [xbx].SEARCH_JOB.Job.dMax, SEARCH_MAX_FOUND
    mov [xbx].SEARCH_JOB.Job.dTestMsg, WM_MORE_TEST
    invoke StrCCopy, addr [xbx].SEARCH_JOB.cCountryName, pCountry, MAX_COUNTRY_CHARS - 1
    invoke StrCCopy, addr [xbx].SEARCH_JOB.cStyleName, pStyle, MAX_STYLE_CHARS - 1
    invoke FdPattern, pName, addr [xbx].SEARCH_JOB.cPattern
    .if eax != FALSE
      invoke FdLongest, pName, addr [xbx].SEARCH_JOB.Job.cName
      .if [xbx].SEARCH_JOB.Job.cName == 0               ;Only wildcards: like an empty box
        m2z [xbx].SEARCH_JOB.cPattern[0]
      .endif
    .else
      m2z [xbx].SEARCH_JOB.cPattern[0]
      invoke StrCCopy, addr [xbx].SEARCH_JOB.Job.cName, pName, MAX_NAME_CHARS - 1
    .endif
    invoke CountryCode, pCountry, addr [xbx].SEARCH_JOB.Job.cCountry
    .if [xbx].SEARCH_JOB.cStyleName != 0
      invoke SrFindTags, addr [xbx].SEARCH_JOB.cStyleName
      .if xax == NULL                                   ;Use the style itself as tag
        invoke WideCharToMultiByte, CP_UTF8, 0, addr [xbx].SEARCH_JOB.cStyleName, -1, \
                                    addr [xbx].SEARCH_JOB.bOwnTag, MAX_STYLE_CHARS*3, NULL, NULL
        lea xax, [xbx].SEARCH_JOB.bOwnTag
      .endif
      mov [xbx].SEARCH_JOB.pTags, xax
    .endif
    mov xax, xbx
  .endif
MethodEnd
