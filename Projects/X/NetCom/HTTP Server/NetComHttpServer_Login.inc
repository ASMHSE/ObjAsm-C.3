; ==================================================================================================
; Title:      NetComHttpServer_Login.inc
; Author:     G. Friedrich
; Version:    See NetComHttpServer.asm
; Purpose:    User and password of the server (HTTP Basic authentication, RFC 7617).
; Notes:      - The password is never stored. The INI file contains a random salt and the PBKDF2
;               hash of "user:password". PBKDF2 is slow on purpose: a stolen hash can't be used
;               to try many passwords quickly.
;             - Browsers send user and password with each request. To keep that fast, the last
;               correct login is remembered as a fast hash with another random salt. It exists only
;               in memory.
;             - Guessing: after LOGIN_MAX_FAILURES wrong logins the address of the client is
;               refused for LOGIN_BLOCK_TIME. Clients that are already logged in don't notice it,
;               even if they have the same address.
; ==================================================================================================


LOGIN_ITERATIONS      equ   600000                      ;PBKDF2 rounds, changes make old hashes useless
LOGIN_SALT_SIZE       equ   16
LOGIN_HASH_SIZE       equ   32                          ;SHA-256
LOGIN_TEXT_LEN        equ   2*(LOGIN_SALT_SIZE + LOGIN_HASH_SIZE) + 1 ;CHRs incl. ZTC, hexadecimal
LOGIN_USER_LEN        equ   64                          ;CHRs incl. ZTC
LOGIN_PASS_LEN        equ   64                          ;CHRs incl. ZTC
LOGIN_MIN_PASS        equ   12                          ;Min. characters of a password
LOGIN_DATA_SIZE       equ   512                         ;"user:password" in UTF-8

LOGIN_MAX_FAILURES    equ   5
LOGIN_BLOCK_TIME      equ   60*1000                     ;[ms]
LOGIN_CLIENTS         equ   64                          ;Remembered addresses

LOGIN_CLIENT struct                                     ;Client with wrong logins
  dAddress            DWORD       ?                     ;IPv4 address
  dFailures           DWORD       ?                     ;0 = entry is free
  dTick               DWORD       ?                     ;Time of the last wrong login
LOGIN_CLIENT ends

HTTP_LOGIN struct
  bRequired           DWORD       ?                     ;FALSE = everybody can use the server
  Salt                BYTE        LOGIN_SALT_SIZE dup(?) ;Salt and Hash belong together, see LoginSet
  Hash                BYTE        LOGIN_HASH_SIZE dup(?)
  bKnown              DWORD       ?                     ;FastSalt and FastHash are valid
  FastSalt            BYTE        LOGIN_SALT_SIZE dup(?)
  FastHash            BYTE        LOGIN_HASH_SIZE dup(?)
  LoginCS             CRITICAL_SECTION <>               ;Only one slow check at a time
  Clients             LOGIN_CLIENT LOGIN_CLIENTS dup(<>)
HTTP_LOGIN ends


; ==================================================================================================

if IMPLEMENT

.const
  align 2
  wLoginHash      dw "S", "H", "A", "2", "5", "6", 0    ;BCRYPT_SHA256_ALGORITHM

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  LoginHash
; Purpose:    Computes PBKDF2-HMAC-SHA256.
; Arguments:  Arg1: -> Data ("user:password" in UTF-8).
;             Arg2: Size of the data in BYTEs.
;             Arg3: -> Salt (LOGIN_SALT_SIZE BYTEs).
;             Arg4: Number of rounds.
;             Arg5: -> Result (LOGIN_HASH_SIZE BYTEs).
; Return:     eax = TRUE if succeeded, otherwise FALSE.

LoginHash proc uses xbx, pData:POINTER, dSize:DWORD, pSalt:POINTER, dRounds:DWORD, pResult:POINTER
  local hAlgorithm:HANDLE, qRounds:QWORD

  xor ebx, ebx
  m2m DWORD ptr qRounds[0], dRounds, eax
  mov DWORD ptr qRounds[4], 0
  invoke BCryptOpenAlgorithmProvider, addr hAlgorithm, offset wLoginHash, NULL, \
                                      BCRYPT_ALG_HANDLE_HMAC_FLAG
  .if eax == 0
    invoke BCryptDeriveKeyPBKDF2, hAlgorithm, pData, dSize, pSalt, LOGIN_SALT_SIZE, qRounds, \
                                  pResult, LOGIN_HASH_SIZE, 0
    .if eax == 0
      inc ebx
    .endif
    invoke BCryptCloseAlgorithmProvider, hAlgorithm, 0
  .endif
  mov eax, ebx
  ret
LoginHash endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LoginCreate
; Purpose:    Creates the text for the INI file: salt and hash, hexadecimal.
; Arguments:  Arg1: -> Buffer (LOGIN_TEXT_LEN characters).
;             Arg2: -> User, without colon.
;             Arg3: -> Password.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

LoginCreate proc uses xbx, pText:PSTRING, pUser:PSTRING, pPassword:PSTRING
  local cLogin[LOGIN_USER_LEN + LOGIN_PASS_LEN]:CHR, cData[LOGIN_DATA_SIZE]:CHRA, dSize:DWORD
  local Value[LOGIN_SALT_SIZE + LOGIN_HASH_SIZE]:BYTE, dChars:DWORD
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  local wLogin[LOGIN_USER_LEN + LOGIN_PASS_LEN]:CHRW
endif

  xor ebx, ebx
  invoke wsprintf, addr cLogin, $OfsCStr("%s:%s"), pUser, pPassword

  ;Browsers send UTF-8
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  invoke WideCharToMultiByte, CP_UTF8, 0, addr cLogin, -1, addr cData, LOGIN_DATA_SIZE, NULL, NULL
else
  invoke MultiByteToWideChar, CP_ACP, 0, addr cLogin, -1, addr wLogin, LOGIN_USER_LEN + LOGIN_PASS_LEN
  invoke WideCharToMultiByte, CP_UTF8, 0, addr wLogin, -1, addr cData, LOGIN_DATA_SIZE, NULL, NULL
  mov dSize, eax
  invoke MemZero, addr wLogin, sizeof wLogin
  mov eax, dSize
endif
  .if eax != 0
    invoke StrLengthA, addr cData
    mov dSize, eax
    invoke BCryptGenRandom, NULL, addr Value, LOGIN_SALT_SIZE, BCRYPT_USE_SYSTEM_PREFERRED_RNG
    .if eax == 0
      invoke LoginHash, addr cData, dSize, addr Value, LOGIN_ITERATIONS, addr Value[LOGIN_SALT_SIZE]
      .if eax != FALSE
        mov dChars, LOGIN_TEXT_LEN
        invoke CryptBinaryToString, addr Value, sizeof Value, \
                                    CRYPT_STRING_HEXRAW or CRYPT_STRING_NOCRLF, pText, addr dChars
        mov ebx, eax
      .endif
    .endif
  .endif
  invoke MemZero, addr cLogin, sizeof cLogin
  invoke MemZero, addr cData, sizeof cData
  mov eax, ebx
  ret
LoginCreate endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LoginSet
; Purpose:    Prepares the login check. Call it before the server starts.
; Arguments:  Arg1: -> HTTP_LOGIN. LoginCS must be initialized.
;             Arg2: TRUE = a login is required.
;             Arg3: -> Text created by LoginCreate.
; Return:     eax = TRUE if succeeded. FALSE: a login is required, but there is no valid password.
;                   The server must not start then.

LoginSet proc uses xbx, pLogin:POINTER, bRequired:DWORD, pText:PSTRING
  local dSize:DWORD, Value[LOGIN_SALT_SIZE + LOGIN_HASH_SIZE]:BYTE

  mov xbx, pLogin
  mov [xbx].HTTP_LOGIN.bRequired, TRUE
  mov [xbx].HTTP_LOGIN.bKnown, FALSE
  invoke MemZero, addr [xbx].HTTP_LOGIN.Clients, sizeof HTTP_LOGIN.Clients
  .if bRequired == FALSE
    mov [xbx].HTTP_LOGIN.bRequired, FALSE
    mov eax, TRUE
    ret
  .endif

  mov dSize, sizeof Value
  invoke CryptStringToBinary, pText, 0, CRYPT_STRING_HEX, addr Value, addr dSize, NULL, NULL
  .if eax == FALSE || dSize != sizeof Value
    xor eax, eax
    ret
  .endif
  invoke MemClone, addr [xbx].HTTP_LOGIN.Salt, addr Value, sizeof Value
  invoke BCryptGenRandom, NULL, addr [xbx].HTTP_LOGIN.FastSalt, LOGIN_SALT_SIZE, \
                          BCRYPT_USE_SYSTEM_PREFERRED_RNG
  .if eax == 0
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
  ret
LoginSet endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LoginIsKnown
; Purpose:    Compares a login with the last correct one.
; Arguments:  Arg1: -> HTTP_LOGIN.
;             Arg2: -> "user:password".
;             Arg3: Size in BYTEs.
; Return:     eax = TRUE if it is the same.

LoginIsKnown proc uses xbx, pLogin:POINTER, pData:POINTER, dSize:DWORD
  local Value[LOGIN_HASH_SIZE]:BYTE

  mov xbx, pLogin
  xor eax, eax
  .if [xbx].HTTP_LOGIN.bKnown != FALSE
    invoke LoginHash, pData, dSize, addr [xbx].HTTP_LOGIN.FastSalt, 1, addr Value
    .if eax != FALSE
      invoke MemComp, addr Value, addr [xbx].HTTP_LOGIN.FastHash, LOGIN_HASH_SIZE
      .if eax == 0
        mov eax, TRUE
      .else
        xor eax, eax
      .endif
    .endif
  .endif
  ret
LoginIsKnown endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LoginFindClient
; Purpose:    Returns the entry of a client. If it has none, the oldest entry is used for it.
; Arguments:  Arg1: -> HTTP_LOGIN.
;             Arg2: IPv4 address.
; Return:     xax -> LOGIN_CLIENT.

LoginFindClient proc uses xbx xdi xsi, pLogin:POINTER, dAddress:DWORD
  local dNow:DWORD, dOldest:DWORD

  invoke GetTickCount
  mov dNow, eax
  mov dOldest, 0
  mov xbx, pLogin
  lea xbx, [xbx].HTTP_LOGIN.Clients
  mov xsi, xbx                                          ;xsi -> entry to replace
  mov edi, LOGIN_CLIENTS
  .repeat
    mov ecx, -1                                         ;Age, free entries are the oldest ones
    .if [xbx].LOGIN_CLIENT.dFailures != 0
      mov ecx, dNow
      sub ecx, [xbx].LOGIN_CLIENT.dTick
      mov eax, dAddress
      .if eax == [xbx].LOGIN_CLIENT.dAddress
        .if ecx >= LOGIN_BLOCK_TIME                     ;Forgiven
          mov [xbx].LOGIN_CLIENT.dFailures, 0
        .endif
        mov xax, xbx
        ret
      .endif
    .endif
    .if ecx > dOldest
      mov dOldest, ecx
      mov xsi, xbx
    .endif
    add xbx, sizeof LOGIN_CLIENT
    dec edi
  .until ZERO?
  m2m [xsi].LOGIN_CLIENT.dAddress, dAddress, eax
  mov [xsi].LOGIN_CLIENT.dFailures, 0
  mov xax, xsi
  ret
LoginFindClient endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LoginCheck
; Purpose:    Checks the login of a request. A worker thread calls it.
; Arguments:  Arg1: -> HTTP_LOGIN.
;             Arg2: -> Value of the header field Authorization or NULL.
;             Arg3: IPv4 address of the client.
; Return:     eax = 0 if the login is correct or not required, otherwise the HTTP status code:
;                   401 = no or wrong login, 429 = too many wrong logins.

LoginCheck proc uses xbx xdi xsi, pLogin:POINTER, pValue:PSTRINGA, dAddress:DWORD
  local LoginData[LOGIN_DATA_SIZE]:BYTE, dSize:DWORD, Value[LOGIN_HASH_SIZE]:BYTE

  mov xbx, pLogin
  .if [xbx].HTTP_LOGIN.bRequired == FALSE
    xor eax, eax
    ret
  .endif

  ;"Basic " and "user:password" in Base64
  mov edi, 401                                          ;edi = result
  mov xsi, pValue
  .if xsi != NULL
    invoke StrCICompA, xsi, $OfsCStrA("Basic "), 6
    .if eax == 0
      add xsi, 6
      mov dSize, LOGIN_DATA_SIZE
      invoke CryptStringToBinaryA, xsi, 0, CRYPT_STRING_BASE64, addr LoginData, addr dSize, NULL, NULL
      .if eax != FALSE
        invoke LoginIsKnown, xbx, addr LoginData, dSize
        .if eax != FALSE
          xor edi, edi
        .else
          invoke EnterCriticalSection, addr [xbx].HTTP_LOGIN.LoginCS
          invoke LoginIsKnown, xbx, addr LoginData, dSize    ;Another thread was faster
          .if eax != FALSE
            xor edi, edi
          .else
            invoke LoginFindClient, xbx, dAddress
            mov xsi, xax                                ;xsi -> LOGIN_CLIENT
            .if [xsi].LOGIN_CLIENT.dFailures >= LOGIN_MAX_FAILURES
              mov edi, 429
            .else
              invoke LoginHash, addr LoginData, dSize, addr [xbx].HTTP_LOGIN.Salt, LOGIN_ITERATIONS, addr Value
              .if eax != FALSE
                invoke MemComp, addr Value, addr [xbx].HTTP_LOGIN.Hash, LOGIN_HASH_SIZE
                .if eax == 0
                  xor edi, edi
                .endif
              .endif
              .if edi == 0
                mov [xsi].LOGIN_CLIENT.dFailures, 0
                mov [xbx].HTTP_LOGIN.bKnown, FALSE      ;Remember it
                invoke LoginHash, addr LoginData, dSize, addr [xbx].HTTP_LOGIN.FastSalt, 1, \
                                  addr [xbx].HTTP_LOGIN.FastHash
                mov [xbx].HTTP_LOGIN.bKnown, eax
              .else
                inc [xsi].LOGIN_CLIENT.dFailures
                invoke GetTickCount
                mov [xsi].LOGIN_CLIENT.dTick, eax
              .endif
            .endif
          .endif
          invoke LeaveCriticalSection, addr [xbx].HTTP_LOGIN.LoginCS
        .endif
        invoke MemZero, addr LoginData, sizeof LoginData
      .endif
    .endif
  .endif
  mov eax, edi
  ret
LoginCheck endp

endif
