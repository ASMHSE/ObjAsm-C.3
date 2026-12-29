; ==================================================================================================
; Title:      RadioFinder.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm RadioFinder object: looks for the current address of a station.
; Notes:      Version C.1.0, December 2026
;               - Initial release. Needs WIDE_STRING.
;             - The station name is looked up in the free directory Radio Browser. Only the name
;               and the country, if known, are sent. The addresses found are tested with BASS
;               decoding channels, that are silent.
;             - A worker thread does everything and posts WM_FINDER_DONE. lParam -> FINDER_JOB, that
;               belongs then to the receiver. An older request number means a stale result.
;             - Directory data is not trusted: text lengths, response size, number of stations and
;               number of tests are limited, and only plain http and https addresses are accepted.
;             - Clear match: a station with the same name (case, accents, spaces and punctuation do
;               not count, "+" does) that passed the test, if all stations with that name have the
;               same country and the same homepage, and the country does not contradict the old
;               address, if the country is not known. Everything else is a choice for the user.
; Links:      https://api.radio-browser.info
; ==================================================================================================


FINDER_AGENT      textequ <"Radio/1.0">
FINDER_PORT       equ   443
FINDER_FLAGS      equ   WINHTTP_FLAG_SECURE
FINDER_MAX_TEXT   equ   512*1024                        ;Response limit in BYTEs
FINDER_MAX_FOUND  equ   120                             ;Stations kept
FINDER_LIMIT      equ   60                              ;Stations per query, see FinderQuery
FINDER_MAX_TESTS  equ   8
FINDER_MAX_PASSED equ   5
FINDER_MAX_SERVER equ   4
FINDER_TEST_TIME  equ   8000                            ;ms to deliver FINDER_TEST_DATA
FINDER_TEST_DATA  equ   300000                          ;BYTEs of PCM data, about 2 seconds
FINDER_SLOTS      equ   4                               ;Tests at the same time, only RadioSearch uses all
FINDER_THREADS    equ   3                               ;Tests at the same time of FdSearch
FINDER_TOTAL      equ   25000                           ;ms from the start of a station until the result
FINDER_LEAST      equ   10000                           ;ms for the search itself
FINDER_BUFFER     equ   16384                           ;BYTEs of PCM data per slot

BASS_STREAM_DECODE equ  200000h

;FINDER_JOB.dResult
FDR_NONE          equ   0                               ;Nothing found or nothing works
FDR_CLEAR         equ   1                               ;dChoice = index of the station
FDR_ASK           equ   2                               ;The stations with FSF_PASSED
FDR_HLS           equ   3                               ;Only as HLS and there is no add-on
FDR_NOSERVER      equ   4                               ;Directory not reachable

;FOUND_STATION.dFlags
FSF_HLS           equ   1
FSF_ONLINE        equ   2
FSF_EXACT         equ   4                               ;Same name
FSF_TESTED        equ   8
FSF_PASSED        equ   10h                             ;cURL works

MAX_FOUND_URL     equ   512
MAX_FOUND_HOST    equ   80

FOUND_STATION struct
  dFlags          DWORD     ?
  cName           CHR       MAX_NAME_CHARS dup(?)
  cURL            CHR       MAX_FOUND_URL dup(?)
  cResolved       CHR       MAX_FOUND_URL dup(?)
  cHome           CHR       MAX_FOUND_HOST dup(?)       ;Host of the homepage
  cIcon           CHR       MAX_FOUND_URL dup(?)        ;Logo, used by RadioLogo only
  cCountry        CHR       4 dup(?)
  cCodec          CHR       12 dup(?)
  cTags           CHR       256 dup(?)                  ;The rest is used by RadioSearch only
  cStyle          CHR       MAX_STYLE_CHARS dup(?)
  dBitrate        DWORD     ?                           ;kbit/s or 0
  dClicks         DWORD     ?                           ;Popularity
  dAdded          DWORD     ?                           ;Station index + 1 if it is in the list
  dOrder          DWORD     ?                           ;Place in the order of the search
FOUND_STATION ends
PFOUND_STATION typedef ptr FOUND_STATION

FINDER_JOB struct
  pFinder         POINTER   ?
  hNotify         HWND      ?
  dRequest        DWORD     ?
  dItem           DWORD     ?                           ;Station index, only for the receiver
  dHls            DWORD     ?                           ;TRUE = HLS can be played
  dAsk            DWORD     ?                           ;TRUE = never a clear match
  dResult         DWORD     ?
  dChoice         DWORD     ?
  dServers        DWORD     ?
  dServer         DWORD     ?                           ;Current server
  dTests          DWORD     ?
  dPassed         DWORD     ?
  dCount          DWORD     ?
  dMax            DWORD     ?                           ;Size of Stations - 1
  dRaw            DWORD     ?                           ;Stations of the last response
  dTestMsg        DWORD     ?                           ;Message posted for each test
  dStart          DWORD     ?                           ;Tick of the begin
  dBudget         DWORD     ?                           ;ms for the whole job, 0 = no limit
  dStop           DWORD     ?                           ;TRUE = end all tests, see FdSearch
  cName           CHR       MAX_NAME_CHARS dup(?)
  cKey            CHR       MAX_NAME_CHARS dup(?)       ;Normalized name
  cOther          CHR       MAX_NAME_CHARS + 2 dup(?)   ;Simplified name
  cOldURL         CHR       MAX_URL_CHARS dup(?)
  cText           CHR       MAX_URL_CHARS dup(?)        ;Work buffers
  cPath           CHR       2048 dup(?)
  cCountry        CHR       4 dup(?)                    ;Code of the wanted country or empty
  cServer         CHR       FINDER_MAX_SERVER*64 dup(?)
  bData           BYTE      FINDER_SLOTS*FINDER_BUFFER dup(?)
  Stations        FOUND_STATION FINDER_MAX_FOUND + 1 dup({})
FINDER_JOB ends
PFINDER_JOB typedef ptr FINDER_JOB

FINDER_SLOT struct
  pTeam           POINTER   ?
  dSlot           DWORD     ?
FINDER_SLOT ends

FINDER_TEAM struct                                      ;Threads of FdSearch
  pJob            PFINDER_JOB ?
  CritSec         CRITICAL_SECTION <>
  dPass           DWORD     ?                           ;0 = same name, 1 = the others
  dNext           DWORD     ?                           ;Index of the next station
  dClear          DWORD     ?                           ;TRUE = the match is clear
  dChoice         DWORD     ?                           ;Index of the result or -1
  dHlsExact       DWORD     ?
  dHlsAny         DWORD     ?
  dPlayable       DWORD     ?
  hThreads        HANDLE    FINDER_THREADS dup(?)
  Slots           FINDER_SLOT FINDER_THREADS dup(<>)
FINDER_TEAM ends
PFINDER_TEAM typedef ptr FINDER_TEAM

;windns.h is not translated yet
DNS_TYPE_SRV      equ   33
DNS_FREE_LIST     equ   1                               ;DnsFreeRecordList
DNS_SRV_RECORD struct
  pNext           POINTER   ?
  pName           POINTER   ?
  wType           WORD      ?
  wDataLength     WORD      ?
  dFlags          DWORD     ?
  dTtl            DWORD     ?
  dReserved       DWORD     ?
  pNameTarget     POINTER   ?
DNS_SRV_RECORD ends

@DefProto DllImport, DnsQuery_W, WIN_STD_CALL_CONV,, <:POINTER, :DWORD, :DWORD, :POINTER, :POINTER, :POINTER>, 24
@DefProto DllImport, DnsFree, WIN_STD_CALL_CONV,, <:POINTER, :DWORD>, 8


; --------------------------------------------------------------------------------------------------
; Object:     RadioFinder
; Purpose:    Look for the current address of a station.

Object RadioFinder,, Primer
  VirtualMethod     Accept,         DWORD                       ;Request number
  VirtualMethod     Cancel
  StaticMethod      CancelTests,    DWORD                       ;Request number
  RedefineMethod    Done
  RedefineMethod    Init,           POINTER, HWND               ;-> Owner, notification window
  VirtualMethod     Start,          DWORD, PSTRING, PSTRING, PSTRING, DWORD, DWORD, DWORD

  DefineVariable    hNotify,        HWND,       0
  DefineVariable    dRequest,       DWORD,      0
  DefineVariable    dUser,          DWORD,      40000000h       ;Distinguishes the BASS requests
  DefineVariable    dActive,        DWORD,      FALSE           ;A result is expected
  DefineVariable    dPending,       DWORD,      0               ;Running workers (interlocked)
  DefineVariable    dUsingBass,     DWORD,      0               ;Workers inside BASS (interlocked)
ObjectEnd


FdIsKnown         proto :PFINDER_JOB, :PSTRING
FdAddServer       proto :PFINDER_JOB, :PSTRING
FdEncode          proto :PSTRING, :PSTRING
FdFetch           proto :PFINDER_JOB
FdTimeLeft        proto :PFINDER_JOB

CStr szFdSrv,       "_api._tcp.radio-browser.info"
CStr szFdDomain,    ".api.radio-browser.info"
CStr szFdServer1,   "de1.api.radio-browser.info"
CStr szFdServer2,   "fi1.api.radio-browser.info"
CStr szFdPath,      "/json/stations/search?order=votes&reverse=true&limit=60&name="
CStr szFdExact,     "&nameExact=true"
CStr szFdCode,      "&countrycode="
CStr szFdName,      "name"
CStr szFdURL,       "url"
CStr szFdResolved,  "url_resolved"
CStr szFdHome,      "homepage"
CStr szFdIcon,      "favicon"
CStr szFdCountry,   "countrycode"
CStr szFdCodec,     "codec"
CStr szFdTags,      "tags"
CStr szFdBitrate,   "bitrate"
CStr szFdClicks,    "clickcount"
CStr szFdHls,       "hls"
CStr szFdOnline,    "lastcheckok"
CStr szFdHttp,      "http://"
CStr szFdHttps,     "https://"
CStr szFdM3u8,      ".m3u8"
CStr szFdWords,     " radio diretta live streaming web fm "

FdReduce          proto :PSTRING, :PSTRING, :DWORD

.code
; ==================================================================================================
;    Text procedures
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  FdNormalize
; Purpose:    Reduce a name to lower case letters, digits and "+", without accents.
; Arguments:  Arg1: -> Name, less than MAX_NAME_CHARS characters.
;             Arg2: -> Buffer for MAX_NAME_CHARS characters.
; Return:     Nothing.

FdNormalize proc pName:PSTRING, pKey:PSTRING
  invoke FdReduce, pName, pKey, FALSE
  ret
FdNormalize endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FdPattern
; Purpose:    Same as FdNormalize, but keeps the wildcards "*" and "?".
; Arguments:  Arg1: -> Text, less than MAX_NAME_CHARS characters.
;             Arg2: -> Buffer for MAX_NAME_CHARS characters.
; Return:     eax = TRUE if there are wildcards: use FdMatch.

FdPattern proc pText:PSTRING, pPattern:PSTRING
  invoke FdReduce, pText, pPattern, TRUE
  ret
FdPattern endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FdMatch
; Purpose:    Compare a whole normalized name with a pattern: "*" = any characters, "?" = exactly one.
; Arguments:  Arg1: -> Name from FdNormalize.
;             Arg2: -> Pattern from FdPattern.
; Return:     eax = TRUE if it matches.
; Note:       Only the last "*" is tried again, that is enough and never takes long.

FdMatch proc uses xbx xdi xsi pKey:PSTRING, pPattern:PSTRING
  mov xsi, pKey
  mov xdi, pPattern
  xor ebx, ebx                                          ;xbx -> pattern behind the last "*"
  xor edx, edx                                          ;xdx -> name where this "*" ends
  .while CHR ptr [xsi] != 0
    movzx eax, CHR ptr [xdi]
    .if eax == "*"
      add xdi, sizeof(CHR)
      mov xbx, xdi
      mov xdx, xsi
    .elseif eax == "?" || ax == CHR ptr [xsi]
      add xdi, sizeof(CHR)
      add xsi, sizeof(CHR)
    .elseif xbx != NULL
      add xdx, sizeof(CHR)
      mov xsi, xdx
      mov xdi, xbx
    .else
      xor eax, eax
      ret
    .endif
  .endw
  .while CHR ptr [xdi] == "*"
    add xdi, sizeof(CHR)
  .endw
  xor eax, eax
  .if CHR ptr [xdi] == 0
    inc eax
  .endif
  ret
FdMatch endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FdLongest
; Purpose:    Return the longest part of a text between its wildcards.
; Arguments:  Arg1: -> Text, less than MAX_NAME_CHARS characters.
;             Arg2: -> Buffer for MAX_NAME_CHARS characters. Empty if no part has letters or digits.
; Return:     Nothing.

FdLongest proc uses xbx xdi xsi pText:PSTRING, pBuffer:PSTRING
  local cPart[MAX_NAME_CHARS]:CHR, cKey[MAX_NAME_CHARS]:CHR, dBest:DWORD

  m2z dBest
  mov xax, pBuffer
  m2z CHR ptr [xax]
  mov xsi, pText
  .while TRUE
    xor ebx, ebx
    .while CHR ptr [xsi] != 0 && CHR ptr [xsi] != "*" && CHR ptr [xsi] != "?" && ebx < MAX_NAME_CHARS - 1
      mov ax, [xsi]
      mov cPart[xbx*sizeof(CHR)], ax
      add xsi, sizeof(CHR)
      inc ebx
    .endw
    m2z cPart[xbx*sizeof(CHR)]
    invoke FdNormalize, addr cPart, addr cKey
    invoke StrLength, addr cKey
    .if eax > dBest
      mov dBest, eax
      invoke StrLRTrim, pBuffer, addr cPart
    .endif
    .break .if CHR ptr [xsi] == 0
    add xsi, sizeof(CHR)
  .endw
  ret
FdLongest endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FdReduce
; Purpose:    Used by FdNormalize and FdPattern.
; Arguments:  Arg1: -> Text, less than MAX_NAME_CHARS characters.
;             Arg2: -> Buffer for MAX_NAME_CHARS characters.
;             Arg3: TRUE = keep "*" and "?".
; Return:     eax = TRUE if the result has wildcards.

FdReduce proc uses xbx xdi xsi pName:PSTRING, pKey:PSTRING, dWild:DWORD
  local cWork[2*MAX_NAME_CHARS]:CHR, dLen:DWORD, dFound:DWORD

  m2z dFound
  mov xdi, pKey
  invoke FoldStringW, MAP_COMPOSITE, pName, -1, addr cWork, lengthof(cWork) - 1
  .if eax == 0
    invoke StrCCopy, addr cWork, pName, MAX_NAME_CHARS - 1
  .endif
  mov cWork[sizeof(cWork) - sizeof(CHR)], 0
  invoke CharLower, addr cWork
  lea xsi, cWork
  xor ebx, ebx
  .while CHR ptr [xsi] != 0 && ebx < MAX_NAME_CHARS - 1
    movzx eax, CHR ptr [xsi]
    mov dLen, eax
    .if eax == "+"
      mov ecx, TRUE
    .elseif (eax == "*" || eax == "?") && dWild != FALSE
      mov ecx, TRUE
      mov dFound, ecx
    .elseif eax >= 300h && eax <= 36Fh                  ;Combining accents
      xor ecx, ecx
    .else
      invoke IsCharAlphaNumeric, ax
      mov ecx, eax
    .endif
    .if ecx != FALSE
      mov eax, dLen
      mov CHR ptr [xdi + sizeof(CHR)*xbx], ax
      inc ebx
    .endif
    add xsi, sizeof(CHR)
  .endw
  m2z CHR ptr [xdi + sizeof(CHR)*xbx]
  mov eax, dFound
  ret
FdReduce endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FdSimplify
; Purpose:    Remove general words such as "Radio" from a name.
; Arguments:  Arg1: -> Name, less than MAX_NAME_CHARS characters.
;             Arg2: -> Buffer for MAX_NAME_CHARS + 2 characters.
; Return:     eax = TRUE if the result is different and can be used for a search.

FdSimplify proc uses xbx xdi xsi pName:PSTRING, pBuffer:PSTRING
  local cWord[MAX_NAME_CHARS + 4]:CHR, dSkipped:DWORD

  m2z dSkipped
  mov xsi, pName
  mov xdi, pBuffer
  m2z CHR ptr [xdi]
  .while TRUE
    .while CHR ptr [xsi] == " "
      add xsi, sizeof(CHR)
    .endw
    .break .if CHR ptr [xsi] == 0
    mov cWord[0], " "                                   ;cWord = " word "
    mov ebx, 1
    .while CHR ptr [xsi] != 0 && CHR ptr [xsi] != " " && ebx < MAX_NAME_CHARS
      mov ax, [xsi]
      mov cWord[xbx*sizeof(CHR)], ax
      add xsi, sizeof(CHR)
      inc ebx
    .endw
    mov cWord[xbx*sizeof(CHR)], " "
    m2z cWord[xbx*sizeof(CHR) + sizeof(CHR)]
    invoke CharLower, addr cWord
    invoke StrPos, offset szFdWords, addr cWord
    .if xax != NULL
      mov dSkipped, TRUE
    .else
      .if CHR ptr [xdi] != 0
        invoke StrCCat, xdi, $OfsCStr(" "), MAX_NAME_CHARS
      .endif
      m2z cWord[xbx*sizeof(CHR)]
      invoke StrCCat, xdi, addr cWord[sizeof(CHR)], MAX_NAME_CHARS
    .endif
  .endw
  invoke StrLength, xdi
  .if eax >= 2 && dSkipped != FALSE
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
  ret
FdSimplify endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FdIsURL
; Purpose:    Check an address of the directory. Only printable ASCII characters without quotes,
;             "|" etc. are allowed, so it cannot damage the INI file.
; Arguments:  Arg1: -> URL.
; Return:     eax = TRUE if it can be used.

FdIsURL proc uses xbx xsi pURL:PSTRING
  mov xsi, pURL
  invoke StrCIComp, xsi, offset szFdHttp, 7
  .if eax != 0
    invoke StrCIComp, xsi, offset szFdHttps, 8
    .if eax != 0
      xor eax, eax
      ret
    .endif
  .endif
  invoke StrLength, xsi
  .if eax < 11 || eax >= MAX_FOUND_URL - 1              ;May have been cut
    xor eax, eax
    ret
  .endif
  mov xbx, xsi
  .while CHR ptr [xbx] != 0
    movzx eax, CHR ptr [xbx]
    .if eax <= 20h || eax >= 7Fh || eax == 22h || eax == 27h || eax == "<" || eax == ">" || \
        eax == "|" || eax == "\" || eax == 60h
      xor eax, eax
      ret
    .endif
    add xbx, sizeof(CHR)
  .endw
  mov eax, TRUE
  ret
FdIsURL endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FdIsTemporary
; Purpose:    Detect addresses with a session key: they work today and fail tomorrow.
; Arguments:  Arg1: -> URL.
; Return:     eax = TRUE if a session key was found.

FdIsTemporary proc uses xbx pURL:PSTRING
  invoke StrLScan, pURL, "?"
  .if xax != NULL
    mov xbx, xax
    invoke StrStrI, xbx, $OfsCStr("tok")
    .if xax == NULL
      invoke StrStrI, xbx, $OfsCStr("zt=")
      .if xax == NULL
        invoke StrStrI, xbx, $OfsCStr("expir")
        .if xax == NULL
          invoke StrStrI, xbx, $OfsCStr("session")
        .endif
      .endif
    .endif
  .endif
  .if xax != NULL
    mov eax, TRUE
  .endif
  ret
FdIsTemporary endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FdHost
; Purpose:    Return the host of a URL in lower case, without "www.".
; Arguments:  Arg1: -> URL.
;             Arg2: -> Buffer for MAX_FOUND_HOST characters.
; Return:     Nothing.

FdHost proc uses xbx xdi xsi pURL:PSTRING, pHost:PSTRING
  mov xdi, pHost
  m2z CHR ptr [xdi]
  invoke StrPos, pURL, $OfsCStr("://")
  .if xax != NULL
    lea xsi, [xax + 3*sizeof(CHR)]
    invoke StrCIComp, xsi, $OfsCStr("www."), 4
    .if eax == 0
      add xsi, 4*sizeof(CHR)
    .endif
    xor ebx, ebx
    .while ebx < MAX_FOUND_HOST - 1
      movzx eax, CHR ptr [xsi + xbx*sizeof(CHR)]
      .break .if eax == 0 || eax == "/" || eax == ":" || eax == "?" || eax == "#"
      mov CHR ptr [xdi + xbx*sizeof(CHR)], ax
      inc ebx
    .endw
    m2z CHR ptr [xdi + xbx*sizeof(CHR)]
    invoke CharLower, xdi
  .endif
  ret
FdHost endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FdSameCountry
; Purpose:    Compare the country of the old address, e.g. ".it", with the country of a station.
; Arguments:  Arg1: -> Old URL.
;             Arg2: -> Country code, e.g. "IT".
; Return:     eax = FALSE if they contradict.

FdSameCountry proc uses xbx pURL:PSTRING, pCountry:PSTRING
  local cHost[MAX_FOUND_HOST]:CHR

  invoke FdHost, pURL, addr cHost
  invoke StrRScan, addr cHost, "."
  .if xax != NULL
    lea xbx, [xax + sizeof(CHR)]
    invoke StrLength, xbx
    .if eax == 2 && CHR ptr [xbx] > "9"
      invoke StrIComp, xbx, $OfsCStr("uk")
      .if eax == 0
        lea xbx, $OfsCStr("GB")
      .endif
      invoke StrIComp, xbx, pCountry
      .if eax != 0
        xor eax, eax
        ret
      .endif
    .endif
  .endif
  mov eax, TRUE
  ret
FdSameCountry endp


; ==================================================================================================
;    JSON procedures. The text is zero terminated and a malformed text returns NULL.
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  FdJsonSpace
; Purpose:    Skip white space.
; Arguments:  Arg1: -> Text.
; Return:     xax -> Next character.

FdJsonSpace proc pText:PSTRING
  mov xax, pText
  .while CHR ptr [xax] == " " || CHR ptr [xax] == 9 || CHR ptr [xax] == 10 || CHR ptr [xax] == 13
    add xax, sizeof(CHR)
  .endw
  ret
FdJsonSpace endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FdJsonString
; Purpose:    Read a string. Control characters are replaced by spaces.
; Arguments:  Arg1: -> Text, starting with a quote.
;             Arg2: -> Buffer or NULL.
;             Arg3: Buffer size in characters. A longer string is cut.
; Return:     xax -> Character after the closing quote, or NULL.

FdJsonString proc uses xbx xdi xsi pText:PSTRING, pBuffer:PSTRING, dChars:DWORD
  mov xsi, pText
  mov xdi, pBuffer
  mov ebx, dChars
  .if CHR ptr [xsi] != 22h
    xor eax, eax
    ret
  .endif
  add xsi, sizeof(CHR)
  .while TRUE
    movzx eax, CHR ptr [xsi]
    add xsi, sizeof(CHR)
    .if eax == 0
      ret                                               ;xax = NULL
    .endif
    .break .if eax == 22h
    .if eax == "\"
      movzx eax, CHR ptr [xsi]
      add xsi, sizeof(CHR)
      .if eax == 0
        ret
      .elseif eax == "u"
        xor edx, edx                                    ;edx = character
        mov ecx, 4
        .while ecx != 0
          movzx eax, CHR ptr [xsi]
          .if eax >= "0" && eax <= "9"
            sub eax, "0"
          .else
            or eax, 20h
            .if eax < "a" || eax > "f"
              xor eax, eax
              ret
            .endif
            sub eax, "a" - 10
          .endif
          shl edx, 4
          or edx, eax
          add xsi, sizeof(CHR)
          dec ecx
        .endw
        mov eax, edx
      .elseif eax == "n" || eax == "r" || eax == "t" || eax == "b" || eax == "f"
        mov eax, " "
      .endif
    .endif
    .if eax < 20h || (eax >= 7Fh && eax < 0A0h)
      mov eax, " "
    .endif
    .if xdi != NULL && ebx > 1
      mov CHR ptr [xdi], ax
      add xdi, sizeof(CHR)
      dec ebx
    .endif
  .endw
  .if xdi != NULL
    m2z CHR ptr [xdi]
  .endif
  mov xax, xsi
  ret
FdJsonString endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FdJsonSkip
; Purpose:    Skip a value of any type.
; Arguments:  Arg1: -> Text, starting with the value.
; Return:     xax -> Character after the value, or NULL.

FdJsonSkip proc uses xbx xsi pText:PSTRING
  mov xsi, pText
  xor ebx, ebx                                          ;Nesting level
  .while TRUE
    movzx eax, CHR ptr [xsi]
    .if eax == 0
      ret                                               ;xax = NULL
    .elseif eax == 22h
      invoke FdJsonString, xsi, NULL, 0
      .if xax == NULL
        ret
      .endif
      mov xsi, xax
      .break .if ebx == 0
      .continue
    .elseif eax == "{" || eax == "["
      inc ebx
    .elseif eax == "}" || eax == "]"
      .break .if ebx == 0                               ;End of the parent, after a number
      dec ebx
      .if ebx == 0
        add xsi, sizeof(CHR)
        .break
      .endif
    .elseif eax == ","
      .break .if ebx == 0
    .endif
    add xsi, sizeof(CHR)
  .endw
  mov xax, xsi
  ret
FdJsonSkip endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FdJsonNumber
; Purpose:    Read a positive number.
; Arguments:  Arg1: -> Text.
; Return:     eax = Number, 0 if there is none.

FdJsonNumber proc pText:PSTRING
  mov xdx, pText
  xor eax, eax
  .while CHR ptr [xdx] >= "0" && CHR ptr [xdx] <= "9" && eax < 10000000
    movzx ecx, CHR ptr [xdx]
    imul eax, eax, 10
    lea eax, [eax + ecx - "0"]
    add xdx, sizeof(CHR)
  .endw
  ret
FdJsonNumber endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FdJsonStations
; Purpose:    Add the stations of a response to the job.
; Arguments:  Arg1: -> FINDER_JOB.
;             Arg2: -> Text: array of station objects.
; Return:     eax = TRUE if the text is well formed.

FdJsonStations proc uses xbx xdi xsi pJob:PFINDER_JOB, pText:PSTRING
  local cKey[24]:CHR, cHome[MAX_FOUND_HOST*2]:CHR, pTarget:POINTER, dChars:DWORD, dFlag:DWORD

  mov xbx, pJob
  invoke FdJsonSpace, pText
  mov xsi, xax
  .if CHR ptr [xsi] != "["
    jmp @@Bad
  .endif
  add xsi, sizeof(CHR)
  .while TRUE
    invoke FdJsonSpace, xsi
    mov xsi, xax
    .if CHR ptr [xsi] == ","
      invoke FdJsonSpace, addr [xsi + sizeof(CHR)]
      mov xsi, xax
    .endif
    .break .if CHR ptr [xsi] == "]"
    .if CHR ptr [xsi] != "{"
      jmp @@Bad
    .endif
    add xsi, sizeof(CHR)
    mov eax, [xbx].FINDER_JOB.dCount                    ;There is always one more element
    imul eax, eax, sizeof(FOUND_STATION)
    lea xdi, [xbx + xax].FINDER_JOB.Stations
    assume xdi:PFOUND_STATION
    m2z [xdi].dFlags
    m2z [xdi].cName
    m2z [xdi].cURL
    m2z [xdi].cResolved
    m2z [xdi].cHome
    m2z [xdi].cIcon
    m2z [xdi].cCountry
    m2z [xdi].cCodec
    m2z [xdi].cTags
    m2z [xdi].cStyle
    m2z [xdi].dBitrate
    m2z [xdi].dClicks
    m2z [xdi].dAdded
    inc [xbx].FINDER_JOB.dRaw
    m2z cHome

    .while TRUE                                         ;Members of the object
      invoke FdJsonSpace, xsi
      mov xsi, xax
      .if CHR ptr [xsi] == ","
        invoke FdJsonSpace, addr [xsi + sizeof(CHR)]
        mov xsi, xax
      .endif
      .break .if CHR ptr [xsi] == "}"
      invoke FdJsonString, xsi, addr cKey, lengthof(cKey)
      .if xax == NULL
        jmp @@Bad
      .endif
      invoke FdJsonSpace, xax
      .if CHR ptr [xax] != ":"
        jmp @@Bad
      .endif
      add xax, sizeof(CHR)
      invoke FdJsonSpace, xax
      mov xsi, xax

      m2z pTarget
      m2z dFlag
      invoke StrComp, addr cKey, offset szFdName
      .if eax == 0
        lea xax, [xdi].cName
        mov pTarget, xax
        mov dChars, MAX_NAME_CHARS
      .endif
      invoke StrComp, addr cKey, offset szFdURL
      .if eax == 0
        lea xax, [xdi].cURL
        mov pTarget, xax
        mov dChars, MAX_FOUND_URL
      .endif
      invoke StrComp, addr cKey, offset szFdResolved
      .if eax == 0
        lea xax, [xdi].cResolved
        mov pTarget, xax
        mov dChars, MAX_FOUND_URL
      .endif
      invoke StrComp, addr cKey, offset szFdHome
      .if eax == 0
        lea xax, cHome
        mov pTarget, xax
        mov dChars, lengthof(cHome)
      .endif
      invoke StrComp, addr cKey, offset szFdIcon
      .if eax == 0
        lea xax, [xdi].cIcon
        mov pTarget, xax
        mov dChars, MAX_FOUND_URL
      .endif
      invoke StrComp, addr cKey, offset szFdCountry
      .if eax == 0
        lea xax, [xdi].cCountry
        mov pTarget, xax
        mov dChars, 4
      .endif
      invoke StrComp, addr cKey, offset szFdCodec
      .if eax == 0
        lea xax, [xdi].cCodec
        mov pTarget, xax
        mov dChars, 12
      .endif
      invoke StrComp, addr cKey, offset szFdTags
      .if eax == 0
        lea xax, [xdi].cTags
        mov pTarget, xax
        mov dChars, 256
      .endif
      invoke StrComp, addr cKey, offset szFdBitrate
      .if eax == 0
        invoke FdJsonNumber, xsi
        mov [xdi].dBitrate, eax
      .endif
      invoke StrComp, addr cKey, offset szFdClicks
      .if eax == 0
        invoke FdJsonNumber, xsi
        mov [xdi].dClicks, eax
      .endif
      invoke StrComp, addr cKey, offset szFdHls
      .if eax == 0
        mov dFlag, FSF_HLS
      .endif
      invoke StrComp, addr cKey, offset szFdOnline
      .if eax == 0
        mov dFlag, FSF_ONLINE
      .endif

      .if dFlag != 0 && CHR ptr [xsi] == "1"
        mov eax, dFlag
        or [xdi].dFlags, eax
      .endif
      .if pTarget != NULL && CHR ptr [xsi] == 22h
        invoke FdJsonString, xsi, pTarget, dChars
      .else
        invoke FdJsonSkip, xsi
      .endif
      .if xax == NULL
        jmp @@Bad
      .endif
      mov xsi, xax
    .endw
    add xsi, sizeof(CHR)

    ;Check the station
    invoke FdIsURL, addr [xdi].cResolved
    .if eax == FALSE
      m2z [xdi].cResolved
    .endif
    invoke FdIsURL, addr [xdi].cURL
    .if eax == FALSE                                    ;Use the other one
      invoke StrCopy, addr [xdi].cURL, addr [xdi].cResolved
      m2z [xdi].cResolved
    .endif
    .if [xdi].cURL != 0 && [xdi].cName != 0
      invoke FdHost, addr cHome, addr [xdi].cHome
      invoke StrStrI, addr [xdi].cURL, offset szFdM3u8
      .if xax != NULL
        or [xdi].dFlags, FSF_HLS
      .endif
      invoke FdNormalize, addr [xdi].cName, addr [xbx].FINDER_JOB.cText
      invoke StrComp, addr [xbx].FINDER_JOB.cText, addr [xbx].FINDER_JOB.cKey
      .if eax == 0
        or [xdi].dFlags, FSF_EXACT
      .endif
      invoke FdIsKnown, xbx, addr [xdi].cURL
      mov ecx, [xbx].FINDER_JOB.dCount
      .if eax == FALSE && ecx < [xbx].FINDER_JOB.dMax
        inc [xbx].FINDER_JOB.dCount
      .endif
    .endif
    assume xdi:NOTHING
  .endw
  mov eax, TRUE
  ret
@@Bad:
  xor eax, eax
  ret
FdJsonStations endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FdIsKnown
; Purpose:    Check if a URL is already in the job.
; Arguments:  Arg1: -> FINDER_JOB.
;             Arg2: -> URL.
; Return:     eax = TRUE or FALSE.

FdIsKnown proc uses xbx xdi xsi pJob:PFINDER_JOB, pURL:PSTRING
  mov xsi, pJob
  xor ebx, ebx
  lea xdi, [xsi].FINDER_JOB.Stations
  .while ebx < [xsi].FINDER_JOB.dCount
    invoke StrComp, addr [xdi].FOUND_STATION.cURL, pURL
    .if eax == 0
      mov eax, TRUE
      ret
    .endif
    add xdi, sizeof(FOUND_STATION)
    inc ebx
  .endw
  xor eax, eax
  ret
FdIsKnown endp


; ==================================================================================================
;    Worker procedures
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  FdIsLive
; Purpose:    Check if somebody is still waiting for the result.
; Arguments:  Arg1: -> FINDER_JOB.
; Return:     eax = TRUE or FALSE.

FdIsLive proc pJob:PFINDER_JOB
  mov xcx, pJob
  mov xdx, [xcx].FINDER_JOB.pFinder
  mov ecx, [xcx].FINDER_JOB.dRequest
  xor eax, eax
  .if ecx == [xdx].$Obj(RadioFinder).dRequest
    mov xcx, pJob
    .if [xcx].FINDER_JOB.dStop == FALSE
      inc eax
    .endif
  .endif
  ret
FdIsLive endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FdServers
; Purpose:    Get the servers of the directory from its DNS service record.
; Arguments:  Arg1: -> FINDER_JOB.
; Return:     Nothing. There are always two known servers as a reserve.

FdServers proc uses xbx xdi xsi pJob:PFINDER_JOB
  local pRecords:POINTER

  mov xsi, pJob
  m2z [xsi].FINDER_JOB.dServers
  m2z pRecords
  invoke DnsQuery_W, offset szFdSrv, DNS_TYPE_SRV, 0, NULL, addr pRecords, NULL
  .if eax == ERROR_SUCCESS
    mov xbx, pRecords
    .while xbx != NULL && [xsi].FINDER_JOB.dServers < FINDER_MAX_SERVER
      .if [xbx].DNS_SRV_RECORD.wType == DNS_TYPE_SRV
        mov xdi, [xbx].DNS_SRV_RECORD.pNameTarget
        invoke StrLength, xdi
        .if eax > 23 && eax < 64                        ;Only hosts of this domain
          lea xcx, [xdi + sizeof(CHR)*xax - 23*sizeof(CHR)]
          invoke StrIComp, xcx, offset szFdDomain
          .if eax == 0
            invoke FdAddServer, xsi, xdi
          .endif
        .endif
      .endif
      mov xbx, [xbx].DNS_SRV_RECORD.pNext
    .endw
    invoke DnsFree, pRecords, DNS_FREE_LIST
  .endif
  mov ebx, [xsi].FINDER_JOB.dServers
  .if ebx < 2
    invoke FdAddServer, xsi, offset szFdServer1
    invoke FdAddServer, xsi, offset szFdServer2
    m2z [xsi].FINDER_JOB.dServer
  .else
    invoke GetTickCount                                 ;Distribute the load
    shr eax, 4
    xor edx, edx
    div ebx
    mov [xsi].FINDER_JOB.dServer, edx
  .endif
  ret
FdServers endp

FdAddServer proc uses xsi pJob:PFINDER_JOB, pName:PSTRING
  mov xsi, pJob
  mov eax, [xsi].FINDER_JOB.dServers
  .if eax < FINDER_MAX_SERVER
    shl eax, 6
    lea xcx, [xsi + sizeof(CHR)*xax].FINDER_JOB.cServer
    invoke StrCCopy, xcx, pName, 63
    inc [xsi].FINDER_JOB.dServers
  .endif
  ret
FdAddServer endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FdDownload
; Purpose:    Download a text.
; Arguments:  Arg1: -> FINDER_JOB, cPath = path of the URL.
;             Arg2: -> Host.
; Return:     xax -> Text, release it with MemFree. NULL if failed.

FdDownload proc uses xbx xdi xsi pJob:PFINDER_JOB, pHost:PSTRING
  local hSession:HINTERNET, hConnect:HINTERNET, hRequest:HINTERNET
  local dStatus:DWORD, dSize:DWORD, dRead:DWORD, dStart:DWORD, pBytes:POINTER, dLeft:DWORD

  mov xsi, pJob
  xor eax, eax
  mov hConnect, xax
  mov hRequest, xax
  mov pBytes, xax
  mov xdi, xax                                          ;xdi -> Result
  invoke WinHttpOpen, $OfsCStr(FINDER_AGENT), WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, NULL, NULL, 0
  .if xax == NULL                                       ;Before Windows 8.1
    invoke WinHttpOpen, $OfsCStr(FINDER_AGENT), WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, NULL, NULL, 0
  .endif
  mov hSession, xax
  .if xax == NULL
    jmp @@Exit
  .endif
  mov ecx, 8000
  .if [xsi].FINDER_JOB.dBudget != 0                     ;Not longer than the rest of the time
    invoke FdTimeLeft, xsi
    mov ecx, 1000
    .if eax > ecx
      mov ecx, eax
    .endif
    .if ecx > 5000
      mov ecx, 5000
    .endif
  .endif
  mov dLeft, ecx
  .if ecx > 5000
    mov ecx, 5000
  .endif
  mov dSize, ecx
  invoke WinHttpSetTimeouts, hSession, dSize, dSize, dSize, dLeft
  invoke WinHttpConnect, hSession, pHost, FINDER_PORT, 0
  mov hConnect, xax
  .if xax == NULL
    jmp @@Exit
  .endif
  invoke WinHttpOpenRequest, hConnect, $OfsCStr("GET"), addr [xsi].FINDER_JOB.cPath, NULL, NULL, \
                             NULL, FINDER_FLAGS
  mov hRequest, xax
  .if xax == NULL
    jmp @@Exit
  .endif
  invoke WinHttpSendRequest, hRequest, NULL, 0, NULL, 0, 0, 0
  .if eax == FALSE
    jmp @@Exit
  .endif
  invoke WinHttpReceiveResponse, hRequest, NULL
  .if eax == FALSE
    jmp @@Exit
  .endif
  m2z dStatus
  mov dSize, sizeof(DWORD)
  invoke WinHttpQueryHeaders, hRequest, WINHTTP_QUERY_STATUS_CODE or WINHTTP_QUERY_FLAG_NUMBER, \
                              NULL, addr dStatus, addr dSize, NULL
  .if dStatus != 200
    jmp @@Exit
  .endif

  MemAlloc FINDER_MAX_TEXT
  mov pBytes, xax
  .if xax == NULL
    jmp @@Exit
  .endif
  mov dStart, $32($invoke(GetTickCount))
  xor ebx, ebx                                          ;ebx = BYTEs received
  .while TRUE
    mov xdi, pBytes
    add xdi, xbx
    mov dSize, FINDER_MAX_TEXT
    sub dSize, ebx
    .if dSize == 0
      jmp @@Failed                                      ;Too long
    .endif
    invoke WinHttpReadData, hRequest, xdi, dSize, addr dRead
    .if eax == FALSE
      jmp @@Failed
    .endif
    .break .if dRead == 0
    add ebx, dRead
    invoke FdIsLive, xsi
    .if eax == FALSE
      jmp @@Failed
    .endif
    invoke GetTickCount
    sub eax, dStart
    .if eax > 15000
      jmp @@Failed
    .endif
    invoke FdTimeLeft, xsi
    .if eax == 0
      jmp @@Failed
    .endif
  .endw
  xor edi, edi

  .if ebx != 0
    lea edi, [sizeof(CHR)*ebx + sizeof(CHR)]            ;1 BYTE gives 1 character or less
    MemAlloc xdi
    mov xdi, xax
    .if xdi != NULL
      invoke MultiByteToWideChar, CP_UTF8, 0, pBytes, ebx, xdi, ebx
      mov ecx, eax
      m2z CHR ptr [xdi + sizeof(CHR)*xcx]
    .endif
  .endif
  jmp @@Exit

@@Failed:
  xor edi, edi
@@Exit:
  .if pBytes != NULL
    MemFree pBytes
  .endif
  .if hRequest != NULL
    invoke WinHttpCloseHandle, hRequest
  .endif
  .if hConnect != NULL
    invoke WinHttpCloseHandle, hConnect
  .endif
  .if hSession != NULL
    invoke WinHttpCloseHandle, hSession
  .endif
  mov xax, xdi
  ret
FdDownload endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FdQuery
; Purpose:    Search a name. If a server fails, the next one is used.
; Arguments:  Arg1: -> FINDER_JOB.
;             Arg2: -> Name.
;             Arg3: TRUE = the directory compares the whole name.
; Return:     eax = TRUE if a server answered.

FdQuery proc uses xbx xdi xsi pJob:PFINDER_JOB, pName:PSTRING, dExact:DWORD
  mov xsi, pJob
  invoke StrCopy, addr [xsi].FINDER_JOB.cPath, offset szFdPath
  invoke StrLength, addr [xsi].FINDER_JOB.cPath
  lea xdi, [xsi + sizeof(CHR)*xax].FINDER_JOB.cPath
  invoke FdEncode, xdi, pName
  mov xdi, xax
  .if dExact != FALSE
    invoke StrCopy, xdi, offset szFdExact
  .endif
  .if [xsi].FINDER_JOB.cCountry != 0
    invoke StrCat, xdi, offset szFdCode
    invoke StrCat, xdi, addr [xsi].FINDER_JOB.cCountry
  .endif
  invoke FdFetch, xsi
  ret
FdQuery endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FdEncode
; Purpose:    Append a text to a URL as UTF-8 with percent encoding.
; Arguments:  Arg1: -> End of the URL, with room for 9 characters per character of the text.
;             Arg2: -> Text, less than MAX_NAME_CHARS characters.
; Return:     xax -> ZTC of the URL.

FdEncode proc uses xbx xdi pEnd:PSTRING, pText:PSTRING
  local bUtf8[3*MAX_NAME_CHARS]:BYTE

  mov xdi, pEnd
  m2z bUtf8[0]
  invoke WideCharToMultiByte, CP_UTF8, 0, pText, -1, addr bUtf8, sizeof(bUtf8), NULL, NULL
  xor ebx, ebx
  .while bUtf8[xbx] != 0                                ;383 BYTEs at most, 3 characters each
    movzx eax, bUtf8[xbx]
    .if (eax >= "0" && eax <= "9") || (eax >= "A" && eax <= "Z") || (eax >= "a" && eax <= "z")
      mov CHR ptr [xdi], ax
      add xdi, sizeof(CHR)
    .else
      mov CHR ptr [xdi], "%"
      mov ecx, eax
      shr ecx, 4
      and eax, 15
      .if ecx > 9
        add ecx, 7
      .endif
      .if eax > 9
        add eax, 7
      .endif
      add ecx, "0"
      add eax, "0"
      mov CHR ptr [xdi + sizeof(CHR)], cx
      mov CHR ptr [xdi + 2*sizeof(CHR)], ax
      add xdi, 3*sizeof(CHR)
    .endif
    inc ebx
  .endw
  m2z CHR ptr [xdi]
  mov xax, xdi
  ret
FdEncode endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FdFetch
; Purpose:    Download FINDER_JOB.cPath and add its stations. If a server fails, the next one is used.
; Arguments:  Arg1: -> FINDER_JOB.
; Return:     eax = TRUE if a server answered.

FdFetch proc uses xbx xdi xsi pJob:PFINDER_JOB
  local dTry:DWORD

  mov xsi, pJob
  m2z dTry
  .while TRUE
    mov eax, dTry
    .break .if eax >= [xsi].FINDER_JOB.dServers
    invoke FdIsLive, xsi
    .break .if eax == FALSE
    invoke FdTimeLeft, xsi
    .break .if eax == 0
    mov eax, [xsi].FINDER_JOB.dServer
    shl eax, 6
    lea xbx, [xsi + sizeof(CHR)*xax].FINDER_JOB.cServer
    invoke FdDownload, xsi, xbx
    .if xax != NULL
      mov xbx, xax
      invoke FdJsonStations, xsi, xbx
      mov edi, eax
      MemFree xbx
      .if edi != FALSE
        mov eax, TRUE
        ret
      .endif
    .endif
    mov eax, [xsi].FINDER_JOB.dServer
    inc eax
    .if eax >= [xsi].FINDER_JOB.dServers
      xor eax, eax
    .endif
    mov [xsi].FINDER_JOB.dServer, eax
    inc dTry
  .endw
  xor eax, eax
  ret
FdFetch endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FdTestURL
; Purpose:    Check if an address delivers sound. Nothing is heard.
; Arguments:  Arg1: -> FINDER_JOB.
;             Arg2: -> URL.
;             Arg3: Slot: 0..FINDER_SLOTS - 1.
; Return:     eax = TRUE if it works.

FdTestURL proc uses xbx xdi xsi pJob:PFINDER_JOB, pURL:PSTRING, dSlot:DWORD
  local dStream:DWORD, dStart:DWORD, dSound:DWORD, dGood:DWORD, pBuffer:POINTER, Open_:RADIO_OPEN

  mov xsi, pJob
  m2z dGood
  mov xbx, [xsi].FINDER_JOB.pFinder
  lock inc [xbx].$Obj(RadioFinder).dUsingBass           ;First this, then FdIsLive. See Done
  invoke FdIsLive, xsi
  .if eax != FALSE
    mov eax, dSlot
    imul ecx, eax, FINDER_BUFFER
    lea xcx, [xsi + xcx].FINDER_JOB.bData
    mov pBuffer, xcx
    shl eax, 24
    mov edi, [xsi].FINDER_JOB.dRequest
    or edi, eax
    or edi, [xbx].$Obj(RadioFinder).dUser
    mov Open_.dUser, edi
    m2m Open_.pURL, pURL, xax
    mov Open_.dFlags, BASS_STREAM_DECODE or BASS_STREAM_BLOCK or BASS_UNICODE
    lea xax, [xbx].$Obj(RadioFinder).dRequest
    mov Open_.pNumber, xax
    m2m Open_.dNumber, [xsi].FINDER_JOB.dRequest, eax
    lea xax, [xsi].FINDER_JOB.dStop
    mov Open_.pStop, xax
    m2z Open_.hNotify
    invoke RadioOpenURL, addr Open_
    mov dStream, eax
    .if eax != 0
      mov dStart, $32($invoke(GetTickCount))
      m2z dSound
      xor edi, edi                                      ;edi = BYTEs decoded
      .while edi < FINDER_TEST_DATA
        invoke FdIsLive, xsi
        .break .if eax == FALSE
        invoke GetTickCount
        sub eax, dStart
        .break .if eax > FINDER_TEST_TIME
        invoke BASS_ChannelGetData, dStream, pBuffer, FINDER_BUFFER
        .break .if eax == -1                            ;End or error
        .if eax == 0
          invoke Sleep, 50
        .else
          add edi, eax
          shr eax, 2
          xor ecx, ecx
          .while ecx < eax
            mov xdx, pBuffer
            mov edx, [xdx + sizeof(DWORD)*xcx]
            or dSound, edx
            inc ecx
          .endw
        .endif
      .endw
      invoke BASS_StreamFree, dStream
      .if edi >= FINDER_TEST_DATA && dSound != 0
        mov dGood, TRUE
      .endif
    .endif
  .endif
  lock dec [xbx].$Obj(RadioFinder).dUsingBass
  mov eax, dGood
  ret
FdTestURL endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FdTestStation
; Purpose:    Test a station. The listed address is preferred, the resolved one may be temporary.
; Arguments:  Arg1: -> FINDER_JOB.
;             Arg2: -> FOUND_STATION.
;             Arg3: Slot, see FdTestURL.
; Return:     eax = TRUE if it works, cURL is the working address.

FdTestStation proc uses xbx xsi pJob:PFINDER_JOB, pStation:PFOUND_STATION, dSlot:DWORD
  mov xsi, pJob
  mov xbx, pStation
  or [xbx].FOUND_STATION.dFlags, FSF_TESTED
  invoke StrComp, addr [xbx].FOUND_STATION.cURL, addr [xsi].FINDER_JOB.cOldURL
  .if eax != 0                                          ;The old one has just failed
    invoke FdIsTemporary, addr [xbx].FOUND_STATION.cURL
    .if eax == FALSE
      lock inc [xsi].FINDER_JOB.dTests
      invoke PostMessage, [xsi].FINDER_JOB.hNotify, [xsi].FINDER_JOB.dTestMsg, [xsi].FINDER_JOB.dRequest, \
                          [xsi].FINDER_JOB.dTests
      invoke FdTestURL, xsi, addr [xbx].FOUND_STATION.cURL, dSlot
      .if eax != FALSE
        jmp @@Passed
      .endif
    .endif
  .endif
  .if [xbx].FOUND_STATION.cResolved != 0
    invoke StrComp, addr [xbx].FOUND_STATION.cResolved, addr [xbx].FOUND_STATION.cURL
    .if eax != 0
      invoke StrComp, addr [xbx].FOUND_STATION.cResolved, addr [xsi].FINDER_JOB.cOldURL
      .if eax != 0
        invoke FdIsTemporary, addr [xbx].FOUND_STATION.cResolved
        .if eax == FALSE
          invoke FdTestURL, xsi, addr [xbx].FOUND_STATION.cResolved, dSlot
          .if eax != FALSE
            invoke StrCopy, addr [xbx].FOUND_STATION.cURL, addr [xbx].FOUND_STATION.cResolved
            jmp @@Passed
          .endif
        .endif
      .endif
    .endif
  .endif
  xor eax, eax
  ret
@@Passed:
  or [xbx].FOUND_STATION.dFlags, FSF_PASSED
  lock inc [xsi].FINDER_JOB.dPassed
  mov eax, TRUE
  ret
FdTestStation endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FdIsClear
; Purpose:    Check that all stations with the wanted name are the same one, see Notes.
; Arguments:  Arg1: -> FINDER_JOB.
; Return:     eax = TRUE or FALSE.

FdIsClear proc uses xbx xdi xsi pJob:PFINDER_JOB
  local pFirst:PFOUND_STATION, dExact:DWORD

  mov xsi, pJob
  m2z pFirst
  m2z dExact
  xor ebx, ebx
  lea xdi, [xsi].FINDER_JOB.Stations
  .while ebx < [xsi].FINDER_JOB.dCount
    .ifBitSet [xdi].FOUND_STATION.dFlags, FSF_EXACT
      inc dExact
      .if [xdi].FOUND_STATION.cHome == 0 || [xdi].FOUND_STATION.cCountry == 0
        jmp @@No
      .endif
      .if pFirst == NULL
        mov pFirst, xdi
        .if [xsi].FINDER_JOB.cCountry != 0
          invoke StrIComp, addr [xsi].FINDER_JOB.cCountry, addr [xdi].FOUND_STATION.cCountry
          xor ecx, ecx
          .if eax == 0
            inc ecx
          .endif
          mov eax, ecx
        .else
          invoke FdSameCountry, addr [xsi].FINDER_JOB.cOldURL, addr [xdi].FOUND_STATION.cCountry
        .endif
        .if eax == FALSE
          jmp @@No
        .endif
      .else
        mov xcx, pFirst
        invoke StrComp, addr [xcx].FOUND_STATION.cHome, addr [xdi].FOUND_STATION.cHome
        .if eax != 0
          jmp @@No
        .endif
        mov xcx, pFirst
        invoke StrComp, addr [xcx].FOUND_STATION.cCountry, addr [xdi].FOUND_STATION.cCountry
        .if eax != 0
          jmp @@No
        .endif
      .endif
    .endif
    add xdi, sizeof(FOUND_STATION)
    inc ebx
  .endw
  .if dExact != 0 && dExact < FINDER_LIMIT              ;The limit could hide others
    mov eax, TRUE
    ret
  .endif
@@No:
  xor eax, eax
  ret
FdIsClear endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FdTimeLeft
; Purpose:    Return the rest of the time for the search.
; Arguments:  Arg1: -> FINDER_JOB.
; Return:     eax = Time in ms. 0 = the time is up.

FdTimeLeft proc uses xsi pJob:PFINDER_JOB
  mov xsi, pJob
  .if [xsi].FINDER_JOB.dBudget == 0                     ;No limit
    mov eax, 3600000
    ret
  .endif
  invoke GetTickCount
  sub eax, [xsi].FINDER_JOB.dStart
  mov ecx, [xsi].FINDER_JOB.dBudget
  sub ecx, eax
  .if CARRY?
    xor ecx, ecx
  .endif
  mov eax, ecx
  ret
FdTimeLeft endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FdPick
; Purpose:    Return the next station to be tested in this pass.
; Arguments:  Arg1: -> FINDER_TEAM.
; Return:     xax -> FOUND_STATION or NULL if there are no others.

FdPick proc uses xbx xdi xsi pTeam:PFINDER_TEAM
  mov xsi, pTeam
  assume xsi:PFINDER_TEAM
  invoke EnterCriticalSection, addr [xsi].CritSec
  xor edi, edi                                          ;xdi -> Result
  .while TRUE
    mov xbx, [xsi].pJob
    .break .if [xbx].FINDER_JOB.dTests >= FINDER_MAX_TESTS || [xbx].FINDER_JOB.dPassed >= FINDER_MAX_PASSED
    mov eax, [xsi].dNext
    .break .if eax >= [xbx].FINDER_JOB.dCount
    inc [xsi].dNext
    imul eax, eax, sizeof(FOUND_STATION)
    lea xbx, [xbx + xax].FINDER_JOB.Stations
    mov ecx, [xbx].FOUND_STATION.dFlags
    .continue .if ecx & FSF_TESTED
    xor eax, eax
    .if !(ecx & FSF_EXACT)
      inc eax
    .endif
    .continue .if eax != [xsi].dPass
    mov xdx, [xsi].pJob
    .if (ecx & FSF_HLS) && [xdx].FINDER_JOB.dHls == FALSE
      inc [xsi].dHlsAny
      .if [xsi].dPass == 0
        inc [xsi].dHlsExact
      .endif
    .elseif ecx & FSF_ONLINE                            ;Do not test what the directory knows as dead
      inc [xsi].dPlayable
      or [xbx].FOUND_STATION.dFlags, FSF_TESTED
      mov xdi, xbx
      .break
    .endif
  .endw
  invoke LeaveCriticalSection, addr [xsi].CritSec
  assume xsi:NOTHING
  mov xax, xdi
  ret
FdPick endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FdTester
; Purpose:    Thread that tests one station after the other. The first one that works is the result, if
;             the match is clear.
; Arguments:  Arg1: -> FINDER_SLOT.
; Return:     eax = 0.

FdTester proc uses xbx xdi xsi pSlot:POINTER
  mov xdi, pSlot
  mov xsi, [xdi].FINDER_SLOT.pTeam
  .while TRUE
    invoke FdIsLive, [xsi].FINDER_TEAM.pJob
    .break .if eax == FALSE
    invoke FdPick, xsi
    .break .if xax == NULL
    mov xbx, xax
    invoke FdTestStation, [xsi].FINDER_TEAM.pJob, xbx, [xdi].FINDER_SLOT.dSlot
    .if eax != FALSE && [xsi].FINDER_TEAM.dClear != FALSE && [xsi].FINDER_TEAM.dPass == 0
      invoke EnterCriticalSection, addr [xsi].FINDER_TEAM.CritSec
      .if [xsi].FINDER_TEAM.dChoice == -1
        mov xcx, [xsi].FINDER_TEAM.pJob
        lea xdx, [xcx].FINDER_JOB.Stations
        mov xax, xbx
        sub xax, xdx
        xor edx, edx
        mov ecx, sizeof(FOUND_STATION)
        div ecx
        mov [xsi].FINDER_TEAM.dChoice, eax
        mov xcx, [xsi].FINDER_TEAM.pJob
        mov [xcx].FINDER_JOB.dStop, TRUE                ;The others are not necessary any more
      .endif
      invoke LeaveCriticalSection, addr [xsi].FINDER_TEAM.CritSec
    .endif
  .endw
  xor eax, eax
  ret
FdTester endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FdSearch
; Purpose:    Do the whole job.
; Arguments:  Arg1: -> FINDER_JOB.
; Return:     Nothing, see FINDER_JOB.dResult.

FdSearch proc uses xbx xdi xsi pJob:PFINDER_JOB
  local Team:FINDER_TEAM, dClear:DWORD, dUser:DWORD, dSlot:DWORD, dThreads:DWORD

  mov xsi, pJob
  assume xsi:PFINDER_JOB
  mov [xsi].dResult, FDR_NONE
  invoke FdNormalize, addr [xsi].cName, addr [xsi].cKey
  .if [xsi].cKey == 0
    ret
  .endif
  invoke FdServers, xsi
  invoke FdQuery, xsi, addr [xsi].cName, TRUE
  .if eax == FALSE
    mov [xsi].dResult, FDR_NOSERVER
    ret
  .endif
  invoke FdQuery, xsi, addr [xsi].cName, FALSE
  .if eax == FALSE                                      ;An incomplete list can hide a conflict
    mov [xsi].dResult, FDR_NOSERVER
    ret
  .endif
  .if [xsi].dCount == 0
    invoke FdSimplify, addr [xsi].cName, addr [xsi].cOther
    .if eax != FALSE
      invoke FdQuery, xsi, addr [xsi].cOther, TRUE
      invoke FdQuery, xsi, addr [xsi].cOther, FALSE
    .endif
  .endif

  mov dClear, FALSE
  .if [xsi].dAsk == FALSE
    invoke FdIsClear, xsi
    mov dClear, eax
  .endif

  ;Pass 0: stations with the same name, pass 1: the others
  invoke MemZero, addr Team, sizeof(Team)
  mov Team.pJob, xsi
  m2m Team.dClear, dClear, eax
  mov Team.dChoice, -1
  invoke InitializeCriticalSection, addr Team.CritSec
  mov xcx, [xsi].pFinder
  mov eax, [xcx].$Obj(RadioFinder).dUser
  or eax, [xsi].dRequest
  mov dUser, eax
  .while Team.dPass < 2
    m2z Team.dNext
    m2z dThreads
    xor ebx, ebx
    .while ebx < FINDER_THREADS
      imul eax, ebx, sizeof(FINDER_SLOT)
      lea xdi, Team.Slots[xax]
      lea xcx, Team
      mov [xdi].FINDER_SLOT.pTeam, xcx
      mov [xdi].FINDER_SLOT.dSlot, ebx
      invoke CreateThread, NULL, 0, offset FdTester, xdi, 0, NULL
      .if xax != 0
        mov ecx, dThreads
        mov Team.hThreads[sizeof(HANDLE)*xcx], xax
        inc dThreads
      .endif
      inc ebx
    .endw
    .while dThreads != 0
      invoke WaitForMultipleObjects, dThreads, addr Team.hThreads, TRUE, 50
      .break .if eax != WAIT_TIMEOUT
      invoke FdTimeLeft, xsi
      .if eax == 0
        mov [xsi].dStop, TRUE
      .endif
      invoke FdIsLive, xsi
      .if eax == FALSE                                  ;Time is up, found or cancelled: end all tests
        m2z dSlot
        .while dSlot < FINDER_THREADS
          mov eax, dSlot
          shl eax, 24
          or eax, dUser
          mov ebx, eax
          invoke BASS_StreamCancel, xbx
          inc dSlot
        .endw
      .endif
    .endw
    .while dThreads != 0
      dec dThreads
      mov ecx, dThreads
      invoke CloseHandle, Team.hThreads[sizeof(HANDLE)*xcx]
    .endw
    .break .if [xsi].dStop != FALSE || Team.dChoice != -1
    .break .if Team.dPass == 0 && Team.dHlsExact != 0 && Team.dPlayable == 0  ;It exists, but only as HLS
    inc Team.dPass
  .endw
  invoke DeleteCriticalSection, addr Team.CritSec
  .if Team.dChoice != -1
    m2m [xsi].dChoice, Team.dChoice, eax
    mov [xsi].dResult, FDR_CLEAR
  .elseif [xsi].dPassed != 0
    mov [xsi].dResult, FDR_ASK
  .elseif Team.dHlsAny != 0 && Team.dPlayable == 0
    mov [xsi].dResult, FDR_HLS
  .endif
  assume xsi:NOTHING
  ret
FdSearch endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FdWorker
; Purpose:    Worker thread.
; Arguments:  Arg1: -> FINDER_JOB. It is posted to the notification window or released.
; Return:     eax = 0.

FdWorker proc uses xbx xsi pJob:PFINDER_JOB
  mov xsi, pJob
  mov xbx, [xsi].FINDER_JOB.pFinder
  invoke FdSearch, xsi
  invoke PostMessage, [xsi].FINDER_JOB.hNotify, WM_FINDER_DONE, [xsi].FINDER_JOB.dRequest, xsi
  .if eax == 0                                          ;The window is gone
    MemFree xsi
  .endif
  lock dec [xbx].$Obj(RadioFinder).dPending             ;Last access to the finder
  xor eax, eax
  ret
FdWorker endp


; ==================================================================================================
;    RadioFinder implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     RadioFinder.Accept
; Purpose:    Process WM_FINDER_DONE.
; Arguments:  Arg1: Request number.
; Return:     eax = TRUE if the result is the expected one, FALSE if it is stale.

Method RadioFinder.Accept, uses xsi, dNumber:DWORD
  SetObject xsi
  mov ecx, dNumber
  xor eax, eax
  .if ecx == [xsi].dRequest && [xsi].dActive != FALSE
    mov [xsi].dActive, FALSE
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioFinder.Cancel
; Purpose:    Cancel the search. The worker ends by itself and its result is stale.
; Arguments:  None.
; Return:     Nothing.

Method RadioFinder.Cancel, uses xbx xdi xsi
  SetObject xsi
  mov ebx, [xsi].dRequest
  lock inc [xsi].dRequest
  mov [xsi].dActive, FALSE
  OCall xsi.CancelTests, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioFinder.CancelTests
; Purpose:    Interrupt the connections of a request.
; Arguments:  Arg1: Request number.
; Return:     Nothing.

Method RadioFinder.CancelTests, uses xbx xdi xsi, dNumber:DWORD
  SetObject xsi
  mov ebx, dNumber
  or ebx, [xsi].dUser
  .if [xsi].dUsingBass != 0
    xor edi, edi
    .while edi < FINDER_SLOTS
      invoke BASS_StreamCancel, xbx
      add ebx, 1000000h                                 ;Next slot
      inc edi
    .endw
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioFinder.Done
; Purpose:    Cancel the search and wait until no worker is inside BASS. A worker that waits for the
;             directory is not awaited: it will not enter BASS any more and ends with the process.
; Arguments:  None.
; Return:     eax = TRUE if BASS can be released.

Method RadioFinder.Done, uses xbx xsi
  SetObject xsi
  OCall xsi.Cancel
  xor ebx, ebx
  .while [xsi].dUsingBass != 0 && ebx < RADIO_EXITWAIT/10
    mov eax, [xsi].dRequest
    dec eax
    OCall xsi.CancelTests, eax                          ;A worker could be between two attempts
    invoke Sleep, 10
    inc ebx
  .endw
  xor ebx, ebx
  .if [xsi].dUsingBass == 0
    inc ebx
  .endif
  ACall xsi.Done
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioFinder.Init
; Purpose:    Initialize the finder.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Window that receives the WM_FINDER_xxx messages.
; Return:     Nothing.

Method RadioFinder.Init, uses xsi, pOwner:POINTER, hNotifyWnd:HWND
  SetObject xsi
  ACall xsi.Init, pOwner
  m2m [xsi].hNotify, hNotifyWnd, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioFinder.Start
; Purpose:    Look for a station in a worker thread. A running search is cancelled.
; Arguments:  Arg1: Index of the station.
;             Arg2: -> Name.
;             Arg3: -> Old URL.
;             Arg4: -> Country code, empty if not known. Only stations of this country are found.
;             Arg5: TRUE if HLS can be played.
;             Arg6: TRUE = let the user choose, also if the match is clear.
;             Arg7: ms that the user is already waiting.
; Return:     eax = TRUE if the search was started.

Method RadioFinder.Start, uses xbx xsi, dItem:DWORD, pName:PSTRING, pURL:PSTRING, pCountry:PSTRING, \
                          dHls:DWORD, dAsk:DWORD, dWaited:DWORD
  SetObject xsi
  OCall xsi.Cancel
  MemAlloc sizeof(FINDER_JOB), MEM_INIT_ZERO
  .if xax != NULL
    mov xbx, xax
    assume xbx:PFINDER_JOB
    mov [xbx].pFinder, xsi
    m2m [xbx].hNotify, [xsi].hNotify, xax
    m2m [xbx].dRequest, [xsi].dRequest, eax
    m2m [xbx].dItem, dItem, eax
    m2m [xbx].dHls, dHls, eax
    m2m [xbx].dAsk, dAsk, eax
    mov [xbx].dMax, FINDER_MAX_FOUND
    mov [xbx].dTestMsg, WM_FINDER_TEST
    mov [xbx].dStart, $32($invoke(GetTickCount))
    mov eax, FINDER_TOTAL
    sub eax, dWaited
    .if SDWORD ptr eax < FINDER_LEAST
      mov eax, FINDER_LEAST
    .endif
    mov [xbx].dBudget, eax
    invoke StrCCopy, addr [xbx].cName, pName, MAX_NAME_CHARS - 1
    invoke StrCCopy, addr [xbx].cOldURL, pURL, MAX_URL_CHARS - 1
    invoke StrCCopy, addr [xbx].cCountry, pCountry, 3
    assume xbx:NOTHING
    lock inc [xsi].dPending
    invoke CreateThread, NULL, 0, offset FdWorker, xbx, 0, NULL
    .if xax == 0
      lock dec [xsi].dPending
      MemFree xbx
      xor eax, eax
    .else
      invoke CloseHandle, xax
      mov [xsi].dActive, TRUE
      mov eax, TRUE
    .endif
  .endif
MethodEnd
