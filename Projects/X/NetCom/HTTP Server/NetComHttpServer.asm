; ==================================================================================================
; Title:      NetComHttpServer.asm
; Author:     G. Friedrich
; Version:    1.0.0
; Purpose:    HTTP and HTTPS server demo application using NetCom.
; Notes:      Version 1.0.0, December 2026
;               - Initial release.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Summary:
;   Small web server on two ports: HTTP and HTTPS (TLS 1.2 and TLS 1.3).
;     - Serves the files of a folder (HTML, CSS, images...), never anything outside of it.
;     - /time     shows the current time.
;     - /status   returns the counters of the server as JSON.
;     - /form     shows the fields of a submitted form (POST).
;     - Keeps connections open between requests, accepts requests in any number of parts.
;   The window shows the state of the server and an activity log.
;
;   NetComHttpServer_Protocol.inc     The server itself. It can be used without this GUI.
;   NetComHttpServer_Main.inc         Window, start and stop.
;   NetComHttpServer_Settings.inc     Settings (INI file) and settings dialog.
;   NetComHttpServer_AboutDlg.inc     About dialog.
;   See README.md for more information.
; --------------------------------------------------------------------------------------------------


WIN32_LEAN_AND_MEAN         equ 1                       ;Necessary to exclude WinSock.inc
INCL_WINSOCK_API_PROTOTYPES equ 1
PROTOCOL_WND_NAME           textequ <HTTP Server Protocol>
INTERNET_PROTOCOL_VERSION   equ 4
HTTP_CERT_SUBJECT           textequ <ObjAsm HTTP Server> ;Part of the subject of the certificate

% include @Environ(OBJASM_PATH)\Code\Macros\Model.inc   ;Include & initialize standard modules
SysSetup OOP, WIN64, WIDE_STRING;, DEBUG(WND)           ;Load OOP files and OS related objects

% include &MacPath&fMath.inc
% include &MacPath&SDLL.inc
% include &MacPath&ConstDiv.inc
% include &MacPath&StringF.inc
% include &MacPath&QuadWord.inc                         ;64-bit operations in 32-bit mode
% include &MacPath&BStrings.inc

% include &COMPath&COM.inc
% include &IncPath&Windows\sGUID.inc
% include &IncPath&Windows\ShObjIDL.inc
% include &IncPath&Windows\ShTypes.inc
% include &IncPath&Windows\shlwapi.inc
% include &IncPath&Windows\WinSock2.inc
% include &IncPath&Windows\ws2ipdef.inc
% include &IncPath&Windows\ws2tcpip.inc
% include &IncPath&Windows\wincrypt.inc
% include &IncPath&Windows\bcrypt.inc
% include &IncPath&Windows\ShellApi.inc
% include &IncPath&Windows\richedit.inc
% include &IncPath&Windows\iimgctx.inc
% include &IncPath&Windows\CommCtrl.inc
% include &IncPath&Windows\UxTheme.inc

% includelib &LibPath&Windows\Ws2_32.lib
% includelib &LibPath&Windows\Mswsock.lib
% includelib &LibPath&Windows\Kernel32.lib
% includelib &LibPath&Windows\Shell32.lib
% includelib &LibPath&Windows\Shlwapi.lib
% includelib &LibPath&Windows\Comctl32.lib
% includelib &LibPath&Windows\Msimg32.lib
% includelib &LibPath&Windows\Ole32.lib
% includelib &LibPath&Windows\OneCore.lib
% includelib &LibPath&Windows\OleAut32.lib
% includelib &LibPath&Windows\UxTheme.lib
% includelib &LibPath&Windows\secur32.lib               ;SSPI/SChannel TLS functions
% includelib &LibPath&Windows\schannel.lib
% includelib &LibPath&Windows\crypt32.lib               ;Certificate store functions
% includelib &LibPath&Windows\ncrypt.lib
% includelib &LibPath&Windows\bcrypt.lib                ;Password hash


if INTERNET_PROTOCOL_VERSION eq 4
  AF_INETX  equ   AF_INET
elseif INTERNET_PROTOCOL_VERSION eq 6
  AF_INETX  equ   AF_INET6
else
  %.err <NetComEngine.Init - wrong IP version: $ToStr(%INTERNET_PROTOCOL_VERSION)>
endif


.const
sCLSID_FileOpenDialog   textequ   <DC1C5A9C-E88A-4DDE-A5A1-60F82A20AEF7>
DefGUID CLSID_FileOpenDialog, %sCLSID_FileOpenDialog
DefGUID IID_IFileOpenDialog, %sIID_IFileOpenDialog


;Load or build the following objects
MakeObjects Primer, Stream, DiskStream, Collection, DataPool, StopWatch
MakeObjects DataCollection, XWCollection, SortedCollection, SortedDataCollection
MakeObjects WinPrimer, Window, Image, TextView
MakeObjects Dialog, DialogModal
MakeObjects WinApp, SdiApp
MakeObjects TLS_Context, TLS_Connection_Config, TLS_CertValidator   ;TLS base objects, before NetCom
MakeObjects NetCom
MakeObjects TLS_CertProvider
MakeObjects TLS_ClientCertProvider, TLS_ServerCertProvider, TLS_DefaultCertValidator
MakeObjects TLS_DefaultServerCertProvider
MakeObjects TLS_SChannelContext

.code
include NetComHttpServer_Globals.inc                    ;Includes application globals
include NetComHttpServer_Login.inc                      ;Includes the check of user and password
include NetComHttpServer_Protocol.inc                   ;Includes the HTTP and HTTPS protocols
include NetComHttpServer_Settings.inc                   ;Includes the settings and their dialog
include NetComHttpServer_AboutDlg.inc                   ;Includes About dialog object
include NetComHttpServer_Main.inc                       ;Includes Application object

start proc                                              ;Program entry point
  SysInit                                               ;Runtime initialization of OOP model
  DbgClearTxt "NetComHttpServer"                        ;Clear this DbgCenter text window
  DbgClearTxt "&PROTOCOL_WND_NAME"                      ;Clear this DbgCenter text window
  invoke CoInitialize, NULL                             ;For the folder dialog
  OCall $ObjTmpl(Application)::Application.Init         ;Initializes the object data
  OCall $ObjTmpl(Application)::Application.Run          ;Executes the application
  OCall $ObjTmpl(Application)::Application.Done         ;Finalizes it
  invoke CoUninitialize
  SysDone                                               ;Runtime finalization of the OOP model
  invoke ExitProcess, 0                                 ;Exits program returning 0 to the OS
start endp

end
