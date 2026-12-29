; ==================================================================================================
; Title:      RadioTitle.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    Titles of Radio: get artist and song out of the text of a station, copy them and search
;             them on the web.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             - Formats sent by the stations of the list (December 2026):
;                 Artist - Song                                    most of them
;                 Artist - Song - Artist - Song
;                 Artist~Song~Album~Year~...
;                 Song*Song*Artist*Year*...
;                 Artist - text="Song" song_spot="M" ...
;                 title="Song",artist="Artist"
;                 <?xml ...                                        ignored
;                 no desc                                          ignored, see EmptyTitles
;             - All texts come from outside. They are only shown, stored as one line without control
;               characters and sent percent-encoded.
; ==================================================================================================


MAX_QUERY_CHARS   equ   2*MAX_TITLE_CHARS
MAX_BASE_CHARS    equ   256                             ;Search address of Radio.ini

SongCopy          proto :HWND, :PSTRING, :PSTRING
SongSearch        proto :HWND, :PSTRING, :PSTRING, :PSTRING
TitleClean        proto :PSTRING
TitleDecode       proto :PSTRING
TitleField        proto :PSTRING, :DWORD, :DWORD, :PSTRING
TitleIsSong       proto :PSTRING, :PSTRING, :PSTRING
TitleJoin         proto :PSTRING, :PSTRING, :PSTRING, :PSTRING
TitleQuoted       proto :PSTRING, :PSTRING, :PSTRING
TitleSplit        proto :PSTRING, :PSTRING, :PSTRING

.const
;"SearchAddress" in the section Settings of Radio.ini replaces it. The text is added at the end
CStr szSearchURL, "https://duckduckgo.com/?q="
CStr szEntLt,     "&lt;"
CStr szEntGt,     "&gt;"
CStr szEntQuot,   "&quot;"
CStr szEntApos1,  "&#39;"
CStr szEntApos2,  "&apos;"
CStr szEntAmp,    "&amp;"                                 ;Must be the last one
align ALIGN_DATA
EntityTexts       POINTER offset szEntLt, offset szEntGt, offset szEntQuot, offset szEntApos1
                  POINTER offset szEntApos2, offset szEntAmp, NULL
CStr szNoTitle1,  "no desc"                               ;Sent if there is no title
CStr szNoTitle2,  "no description"
CStr szNoTitle3,  "no title"
CStr szNoTitle4,  "unknown"
CStr szNoTitle5,  "n/a"
align ALIGN_DATA
EmptyTitles       POINTER offset szNoTitle1, offset szNoTitle2, offset szNoTitle3, offset szNoTitle4
                  POINTER offset szNoTitle5, NULL
EntityChars       CHR   "<", ">", 34, 39, 39, "&"

.data?
cSearchURL        CHR   MAX_BASE_CHARS + 3*3*MAX_QUERY_CHARS + 1 dup(?)
bSearchUTF8       BYTE  3*MAX_QUERY_CHARS + 1 dup(?)

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  TitleClean
; Purpose:    Replace control characters with spaces, remove spaces and lost separators at both ends.
; Arguments:  Arg1: -> Text, less than MAX_TITLE_CHARS characters.
; Return:     Nothing.

TitleClean proc uses xbx xdi xsi pText:PSTRING
  mov xsi, pText
  mov xdi, xsi
  xor ebx, ebx                                          ;ebx = last character written
  .while CHR ptr [xsi] != 0
    movzx eax, CHR ptr [xsi]
    .if eax < 32 || (eax >= 7Fh && eax <= 0A0h) || eax == 2028h || eax == 2029h || \
        (eax >= 202Ah && eax <= 202Eh) || (eax >= 2066h && eax <= 2069h) || eax == 0FEFFh
      mov eax, 32                                       ;Also marks that change the direction
    .endif
    .if eax != 32 || (ebx != 32 && ebx != 0)
      mov CHR ptr [xdi], ax
      add xdi, sizeof(CHR)
      mov ebx, eax
    .endif
    add xsi, sizeof(CHR)
  .endw
  m2z CHR ptr [xdi]

  ;End
  mov xsi, pText
  .while xdi > xsi
    movzx eax, CHR ptr [xdi - sizeof(CHR)]
    .if eax == "-" || eax == "/" || eax == "~" || eax == "|"
      lea xcx, [xdi - sizeof(CHR)]
      .break .if xcx != xsi && CHR ptr [xcx - sizeof(CHR)] != 32  ;Part of the last word
    .elseif eax != 32
      .break
    .endif
    sub xdi, sizeof(CHR)
    m2z CHR ptr [xdi]
  .endw
  ;Start
  mov xdi, xsi
  .while TRUE
    movzx eax, CHR ptr [xdi]
    .if eax == "-" || eax == "/" || eax == "~" || eax == "|"
      .break .if CHR ptr [xdi + sizeof(CHR)] != 32
    .elseif eax != 32
      .break
    .endif
    add xdi, sizeof(CHR)
  .endw
  .if xdi != xsi
    .repeat
      movzx eax, CHR ptr [xdi]
      mov CHR ptr [xsi], ax
      add xdi, sizeof(CHR)
      add xsi, sizeof(CHR)
    .until eax == 0
  .endif
  ret
TitleClean endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TitleDecode
; Purpose:    Replace the usual HTML entities.
; Arguments:  Arg1: -> Text.
; Return:     Nothing.

TitleDecode proc uses xbx xdi xsi pText:PSTRING
  local dLen:DWORD

  xor ebx, ebx
  .while TRUE
    lea xcx, EntityTexts
    mov xdi, [xcx + sizeof(POINTER)*xbx]
    .break .if xdi == NULL
    mov dLen, $32($invoke(StrLength, xdi))
    mov xsi, pText
    .while TRUE
      invoke StrPos, xsi, xdi
      .break .if xax == NULL
      mov xsi, xax
      lea xcx, EntityChars
      mov ax, CHR ptr [xcx + sizeof(CHR)*xbx]
      mov CHR ptr [xsi], ax
      mov ecx, dLen
      lea xcx, [xsi + sizeof(CHR)*xcx]                  ;Behind the entity
      add xsi, sizeof(CHR)
      mov xdx, xsi
      .repeat
        movzx eax, CHR ptr [xcx]
        mov CHR ptr [xdx], ax
        add xcx, sizeof(CHR)
        add xdx, sizeof(CHR)
      .until eax == 0
    .endw
    inc ebx
  .endw
  ret
TitleDecode endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TitleField
; Purpose:    Copy a field of a text with separators.
; Arguments:  Arg1: -> Text.
;             Arg2: Separator.
;             Arg3: Field index.
;             Arg4: -> Buffer for MAX_TITLE_CHARS characters, or NULL.
; Return:     eax = TRUE if the field exists.

TitleField proc uses xbx xdi pText:PSTRING, dSeparator:DWORD, dIndex:DWORD, pBuffer:PSTRING
  mov xbx, pText
  mov ecx, dIndex
  .while ecx != 0
    movzx eax, CHR ptr [xbx]
    .if eax == 0
      ret
    .endif
    .if eax == dSeparator
      dec ecx
    .endif
    add xbx, sizeof(CHR)
  .endw
  mov xdi, pBuffer
  .if xdi != NULL
    mov ecx, MAX_TITLE_CHARS - 1
    .while ecx != 0
      movzx eax, CHR ptr [xbx]
      .break .if eax == 0 || eax == dSeparator
      mov CHR ptr [xdi], ax
      add xbx, sizeof(CHR)
      add xdi, sizeof(CHR)
      dec ecx
    .endw
    m2z CHR ptr [xdi]
  .endif
  mov eax, TRUE
  ret
TitleField endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TitleQuoted
; Purpose:    Copy the value of key="value".
; Arguments:  Arg1: -> Text.
;             Arg2: -> Key with the equal sign and the quote.
;             Arg3: -> Buffer for MAX_TITLE_CHARS characters.
; Return:     xax -> Key in the text, or NULL.

TitleQuoted proc uses xbx pText:PSTRING, pKey:PSTRING, pBuffer:PSTRING
  mov xbx, $invoke(StrPos, pText, pKey)
  .if xax != NULL
    invoke StrLength, pKey
    lea xcx, [xbx + sizeof(CHR)*xax]
    invoke TitleField, xcx, 34, 0, pBuffer
  .endif
  mov xax, xbx
  ret
TitleQuoted endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TitleSplit
; Purpose:    Get artist and song out of the text of a station.
; Arguments:  Arg1: -> Text, less than MAX_TITLE_CHARS characters.
;             Arg2: -> Buffer for the artist, MAX_TITLE_CHARS characters. Empty if unknown.
;             Arg3: -> Buffer for the song, MAX_TITLE_CHARS characters. Empty if there is no title.
; Return:     Nothing.
; Note:       Some stations send "Song - Artist". This cannot be recognized.

TitleSplit proc uses xbx xdi xsi pText:PSTRING, pArtist:PSTRING, pSong:PSTRING
  local cText[MAX_TITLE_CHARS]:CHR

  mov xdi, pArtist
  mov xsi, pSong
  m2z CHR ptr [xdi]
  m2z CHR ptr [xsi]
  invoke StrCCopy, addr cText, pText, MAX_TITLE_CHARS - 1
  invoke TitleClean, addr cText
  .if cText[0] == "<"                                   ;XML data of a studio system
    ret
  .endif
  invoke TitleDecode, addr cText
  lea xbx, EmptyTitles                                  ;Only if it is the whole text
  .while POINTER ptr [xbx] != NULL
    invoke StrIComp, addr cText, POINTER ptr [xbx]
    .if eax == 0
      ret
    .endif
    add xbx, sizeof(POINTER)
  .endw

  invoke TitleField, addr cText, "*", 3, NULL
  .if eax != FALSE
    invoke TitleField, addr cText, "*", 1, xsi
    invoke TitleField, addr cText, "*", 2, xdi
    jmp @@Clean
  .endif
  invoke TitleField, addr cText, "~", 2, NULL
  .if eax != FALSE
    invoke TitleField, addr cText, "~", 0, xdi
    invoke TitleField, addr cText, "~", 1, xsi
    jmp @@Clean
  .endif
  invoke TitleQuoted, addr cText, $OfsCStr("text=", 34), xsi
  .if xax != NULL
    m2z CHR ptr [xax]                                   ;The artist is before it
    invoke StrCopy, xdi, addr cText
    jmp @@Clean
  .endif
  invoke TitleQuoted, addr cText, $OfsCStr("title=", 34), xsi
  .if xax != NULL
    invoke TitleQuoted, addr cText, $OfsCStr("artist=", 34), xdi
    jmp @@Clean
  .endif
  invoke StrPos, addr cText, $OfsCStr(" song_spot=")
  .if xax != NULL
    m2z CHR ptr [xax]
  .endif
  invoke StrPos, addr cText, $OfsCStr(" url=")
  .if xax != NULL
    m2z CHR ptr [xax]
  .endif
  invoke TitleClean, addr cText

  ;Twice the same: "x - x", if x contains a separator
  invoke StrLength, addr cText
  .if eax > 8
    mov ebx, eax
    sub ebx, 3
    .if !(ebx & 1)
      shr ebx, 1                                        ;ebx = length of a half
      lea xcx, cText
      lea xcx, [xcx + sizeof(CHR)*xbx]
      .if CHR ptr [xcx] == 32 && CHR ptr [xcx + sizeof(CHR)] == "-" && CHR ptr [xcx + 2*sizeof(CHR)] == 32
        m2z CHR ptr [xcx]
        lea xdx, [xcx + 3*sizeof(CHR)]
        mov xbx, xcx
        invoke StrComp, addr cText, xdx
        .if eax == 0
          invoke StrPos, addr cText, $OfsCStr(" - ")
          mov xcx, xax
          xor eax, eax
          .if xcx == NULL
            inc eax
          .endif
        .endif
        .if eax != 0
          mov CHR ptr [xbx], 32                         ;Not the same
        .endif
      .endif
    .endif
  .endif

  invoke StrPos, addr cText, $OfsCStr(" - ")
  .if xax != NULL
    m2z CHR ptr [xax]
    add xax, 3*sizeof(CHR)
    mov xbx, xax
    invoke StrCopy, xdi, addr cText
    invoke StrCopy, xsi, xbx
  .else
    invoke StrCopy, xsi, addr cText
  .endif

@@Clean:
  invoke TitleClean, xdi
  invoke TitleClean, xsi
  .if CHR ptr [xsi] == 0 && CHR ptr [xdi] != 0
    invoke StrCopy, xsi, xdi
    m2z CHR ptr [xdi]
  .endif
  ret
TitleSplit endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TitleJoin
; Purpose:    Join artist and song.
; Arguments:  Arg1: -> Artist, may be empty.
;             Arg2: -> Separator.
;             Arg3: -> Song.
;             Arg4: -> Buffer for MAX_QUERY_CHARS characters.
; Return:     Nothing.

TitleJoin proc uses xbx pArtist:PSTRING, pSeparator:PSTRING, pSong:PSTRING, pBuffer:PSTRING
  mov xbx, pBuffer
  m2z CHR ptr [xbx]
  mov xcx, pArtist
  .if CHR ptr [xcx] != 0
    invoke StrCCopy, xbx, pArtist, MAX_QUERY_CHARS - 1
    invoke StrCCat, xbx, pSeparator, MAX_QUERY_CHARS
  .endif
  invoke StrCCat, xbx, pSong, MAX_QUERY_CHARS
  ret
TitleJoin endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TitleIsSong
; Purpose:    Check if a title is more than the name of the station.
; Arguments:  Arg1: -> Artist, may be empty.
;             Arg2: -> Song.
;             Arg3: -> Name of the station.
; Return:     eax = TRUE or FALSE.

TitleIsSong proc uses xbx pArtist:PSTRING, pSong:PSTRING, pStation:PSTRING
  local cText[MAX_NAME_CHARS]:CHR, cArtist[MAX_NAME_CHARS]:CHR
  local cSong[MAX_NAME_CHARS]:CHR, cStation[MAX_NAME_CHARS]:CHR

  invoke StrCCopy, addr cText, pArtist, MAX_NAME_CHARS - 1
  invoke FdNormalize, addr cText, addr cArtist
  invoke StrCCopy, addr cText, pSong, MAX_NAME_CHARS - 1
  invoke FdNormalize, addr cText, addr cSong
  invoke StrCCopy, addr cText, pStation, MAX_NAME_CHARS - 1
  invoke FdNormalize, addr cText, addr cStation

  xor ebx, ebx
  .if cSong[0] != 0
    inc ebx
    invoke StrComp, addr cSong, addr cArtist            ;"Station - Station"
    .if eax == 0
      xor ebx, ebx
    .endif
    .if cStation[0] != 0
      invoke StrComp, addr cSong, addr cStation
      .if eax == 0
        xor ebx, ebx
      .endif
      invoke StrComp, addr cArtist, addr cStation       ;"Station - Slogan"
      .if eax == 0
        xor ebx, ebx
      .endif
    .endif
  .endif
  mov eax, ebx
  ret
TitleIsSong endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Id3Size
; Purpose:    Read a number of an ID3v2 tag.
; Arguments:  Arg1: -> 4 BYTEs, the highest one first.
;             Arg2: Bits per BYTE, 7 or 8.
; Return:     eax = number.

Id3Size proc uses xbx pData:POINTER, dBits:DWORD
  mov xbx, pData
  xor eax, eax
  xor edx, edx
  .while edx < 4
    mov ecx, dBits
    shl eax, cl
    movzx ecx, BYTE ptr [xbx + xdx]
    .if dBits == 7
      and ecx, 7Fh
    .endif
    or eax, ecx
    inc edx
  .endw
  ret
Id3Size endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Id3Text
; Purpose:    Read a text frame of an ID3v2.3 or ID3v2.4 tag.
; Arguments:  Arg1: -> Tag.
;             Arg2: Frame ID as DWORD.
;             Arg3: -> Buffer.
;             Arg4: Buffer size in characters.
; Return:     Nothing. The buffer is empty if there is no such frame.

Id3Text proc uses xbx xdi xsi pTag:POINTER, dID:DWORD, pBuffer:PSTRING, dChars:DWORD
  local dBits:DWORD, dLen:DWORD

  mov xdi, pBuffer
  m2z CHR ptr [xdi]
  mov xsi, pTag
  mov dBits, 8
  .if BYTE ptr [xsi + 3] == 4
    mov dBits, 7
  .elseif BYTE ptr [xsi + 3] != 3
    ret
  .endif
  mov ebx, $32($invoke(Id3Size, addr [xsi + 6], 7))     ;ebx = BYTEs left
  .if ebx > 1024*1024
    ret
  .endif
  add xsi, 10
  .while ebx > 10 && DWORD ptr [xsi] != 0
    mov dLen, $32($invoke(Id3Size, addr [xsi + 4], dBits))
    sub ebx, 10
    .break .if eax > ebx
    mov ecx, [xsi]
    .if ecx == dID && eax > 1
      movzx ecx, BYTE ptr [xsi + 10]                    ;Encoding
      dec eax
      add xsi, 11
      .if ecx == 0 || ecx == 3                          ;ANSI or UTF-8
        mov ebx, eax
        .if ebx >= dChars
          mov ebx, dChars
          dec ebx
        .endif
        invoke TagToText, xsi, ebx, pBuffer, dChars
      .elseif ecx <= 2                                  ;UTF-16, big endian unless a BOM says no
        shr eax, 1
        xor edx, edx                                    ;TRUE = little endian
        .while eax != 0 && dChars > 1
          movzx ecx, CHRW ptr [xsi]
          .if ecx == 0FEFFh
            mov edx, TRUE
          .elseif ecx != 0FFFEh
            .break .if ecx == 0
            .if edx == 0
              xchg cl, ch
            .endif
            mov CHR ptr [xdi], cx
            add xdi, sizeof(CHR)
            dec dChars
          .endif
          add xsi, 2
          dec eax
        .endw
        m2z CHR ptr [xdi]
      .endif
      .break
    .endif
    sub ebx, eax
    mov eax, eax
    lea xsi, [xsi + xax + 10]
  .endw
  ret
Id3Text endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TagId3
; Purpose:    Read "Artist - Song" of an ID3v2 tag. Some HLS stations send them with the sound.
; Arguments:  Arg1: -> Tag of BASS or NULL.
;             Arg2: -> Buffer.
;             Arg3: Buffer size in characters.
; Return:     Nothing. The buffer is empty if there is no title.

TagId3 proc uses xbx xdi pTag:POINTER, pBuffer:PSTRING, dChars:DWORD
  local cSong[MAX_TITLE_CHARS]:CHR

  mov xdi, pBuffer
  m2z CHR ptr [xdi]
  mov xbx, pTag
  .if xbx != NULL && BYTE ptr [xbx] == "I" && BYTE ptr [xbx + 1] == "D" && BYTE ptr [xbx + 2] == "3"
    invoke Id3Text, xbx, "2TIT", addr cSong, lengthof(cSong)
    .if cSong[0] != 0
      invoke Id3Text, xbx, "1EPT", xdi, dChars
      .if CHR ptr [xdi] != 0
        invoke StrCCat, xdi, $OfsCStr(" - "), dChars
      .endif
      invoke StrCCat, xdi, addr cSong, dChars
    .endif
  .endif
  ret
TagId3 endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SongCopy
; Purpose:    Copy "Artist - Song" to the clipboard.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: -> Artist.
;             Arg3: -> Song.
; Return:     Nothing.

SongCopy proc uses xbx xdi hWindow:HWND, pArtist:PSTRING, pSong:PSTRING
  local cText[MAX_QUERY_CHARS]:CHR, dTries:DWORD

  invoke TitleJoin, pArtist, $OfsCStr(" - "), pSong, addr cText
  invoke StrSize, addr cText
  mov ebx, eax
  mov xdi, $invoke(GlobalAlloc, GMEM_MOVEABLE, ebx)
  .if xdi != 0
    invoke GlobalLock, xdi
    mov xcx, xax
    invoke MemClone, xcx, addr cText, ebx
    invoke GlobalUnlock, xdi
    mov dTries, 5
    .repeat                                             ;Another program may have it open
      invoke OpenClipboard, hWindow
      .break .if eax != FALSE
      invoke Sleep, 20
      dec dTries
    .until dTries == 0
    .if dTries != 0
      invoke EmptyClipboard
      invoke SetClipboardData, CF_UNICODETEXT, xdi
      .if xax != 0
        xor edi, edi                                    ;It belongs to Windows now
      .endif
      invoke CloseClipboard
    .endif
    .if xdi != 0
      invoke GlobalFree, xdi
    .endif
  .endif
  ret
SongCopy endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SongSearch
; Purpose:    Open the browser with a search for artist and song.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: -> Artist.
;             Arg3: -> Song.
;             Arg4: -> Path of Radio.ini.
; Return:     Nothing.
; Note:       The address always starts with https://. All characters of the title except ANSI letters
;             and digits are encoded, so a title cannot change the address.

SongSearch proc uses xbx xdi xsi hWindow:HWND, pArtist:PSTRING, pSong:PSTRING, pIniFile:PSTRING
  local cText[MAX_QUERY_CHARS]:CHR

  lea xdi, cSearchURL
  invoke GetPrivateProfileString, $OfsCStr("Settings"), $OfsCStr("SearchAddress"), offset szSearchURL, \
                                  xdi, MAX_BASE_CHARS, pIniFile
  invoke StrCICompW, xdi, $OfsCStrW("https://"), 8
  mov ebx, eax                                          ;ebx = 0: usable
  mov xsi, xdi
  .while CHR ptr [xsi] != 0
    .if CHR ptr [xsi] <= 32 || CHR ptr [xsi] == 34 || CHR ptr [xsi] >= 7Fh
      inc ebx
    .endif
    add xsi, sizeof(CHR)
  .endw
  .if ebx != 0
    invoke StrCopy, xdi, offset szSearchURL
  .endif
  invoke StrEnd, xdi
  mov xdi, xax

  invoke TitleJoin, pArtist, $OfsCStr(" "), pSong, addr cText
  invoke WideCharToMultiByte, CP_UTF8, 0, addr cText, -1, addr bSearchUTF8, sizeof(bSearchUTF8), NULL, NULL
  .if eax > 1
    lea xsi, bSearchUTF8
    .while BYTE ptr [xsi] != 0
      movzx eax, BYTE ptr [xsi]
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
      inc xsi
    .endw
    m2z CHR ptr [xdi]
    invoke ShellExecute, hWindow, NULL, offset cSearchURL, NULL, NULL, SW_SHOWNORMAL
    .if SDWORD ptr eax <= 32
      invoke AppTrBox, hWindow, $OfsCStr("The browser could not be opened."), $OfsCStr("Radio"), \
                         MB_OK or MB_ICONERROR
    .endif
  .endif
  ret
SongSearch endp
