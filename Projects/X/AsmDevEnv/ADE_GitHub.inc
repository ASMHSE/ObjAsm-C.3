; ==================================================================================================
; Title:      ADE_GitHub.inc
; Author:     G. Friedrich
; Version:    0.1.0
; Purpose:    ObjAsm Assembler Development Environment: GitHub tool.
; Notes:      Version 0.1.0, December 2026
;               - First prototype.
;             - GitHub panel (third tab of the left panel): repository, branch, changed files, commit.
;             - Two MDI windows (GitWnd): the changes of a file and the history.
;             - All commands of git run in the background (ADE_Git.inc), each result comes back in
;               GitHubJob. The panel is always filled from what git reports, never from assumptions.
;             - Push: every file of every new commit is checked first. If one is in a blocked folder
;               (ADE.ini [GitHub] Blocked), nothing is sent. There is no forced push.
;             - Discard: the file goes to the recycle bin first.
;             - Files that Git does not track any more, but that are still on the disk: "commit --only"
;               would take them in again. Such a commit is made with a copy of the index, so that what
;               is staged besides stays as it is.
;             - Never commit: a line in .gitignore and "rm --cached". If git fails, .gitignore gets its
;               old content back.
;             - diff.autoRefreshIndex=false: looking at the changes never writes into the repository.
; ==================================================================================================


;Kinds of jobs
GJ_REFRESH          equ   1
GJ_COMMIT           equ   2
GJ_DIFF             equ   3
GJ_LOG              equ   4
GJ_DETAIL           equ   5
GJ_COUNTS           equ   6                             ;Lines of text files that git calls binary (ADE_GitText.inc)
GJ_FETCH            equ   7                             ;dParam = TRUE: pull follows
GJ_PULL             equ   8
GJ_PUSHCHECK        equ   9
GJ_PUSH             equ   10
GJ_ACTION           equ   11                            ;cPath = what it does, for the error message
GJ_IGNORE           equ   12                            ;Never commit a file, cPath = error message

;Controls of the panel
IDC_GIT_REPO        equ   801
IDC_GIT_BRANCH      equ   802
IDC_GIT_FETCH       equ   803
IDC_GIT_PULL        equ   804
IDC_GIT_PUSH        equ   805
IDC_GIT_HEAD        equ   806
IDC_GIT_LIST        equ   807
IDC_GIT_MSG         equ   808
IDC_GIT_COMMIT      equ   809
;Controls of the windows
IDC_GIT_VIEW        equ   810
IDC_GIT_TITLE       equ   811
IDC_GIT_PREV        equ   812
IDC_GIT_NEXT        equ   813
IDC_GIT_OPEN        equ   814
IDC_GIT_DISCARD     equ   815
IDC_GIT_SEARCH      equ   816
IDC_GIT_ALL         equ   817
IDC_GIT_ONEFILE     equ   818
IDC_GIT_INFO        equ   819
IDC_GIT_NEWBR       equ   820
IDC_GIT_REVERT      equ   821
IDC_GIT_WEB         equ   822
IDC_GIT_FILES       equ   823
IDC_GIT_WAITSPIN    equ   824
IDC_GIT_WAITTEXT    equ   825
IDC_GIT_ALLBOX      equ   826                           ;Filter of the list (ADE_GitFilter.inc)
IDC_GIT_FILTER      equ   827
IDC_GIT_REGEX       equ   828
IDC_GIT_FILTERMENU  equ   829

;Kinds of windows
GWK_CHANGES         equ   0
GWK_HISTORY         equ   1

GIT_REPOS           equ   8                             ;Repositories in the list
GIT_FILES_MAX       equ   5000                          ;Shown changed files
GIT_LINES_MAX       equ   200000                        ;Shown lines of a diff
GIT_COMMITS_MAX     equ   2000                          ;Shown commits
GIT_FILE_MAX        equ   8*1024*1024                   ;Largest shown new file
GIT_LANES           equ   32
GIT_TIP_WIDTH       equ   500                           ;[pixel at 96 DPI] A longer line of a tooltip wraps
GIT_FILTER_TIMER    equ   1                             ;Timer of the panel
GF_DELAY            equ   250                           ;[ms] After the last key in the filter
GIT_WAIT_TIMER      equ   1                             ;Timer of the spinner
GIT_WAIT_DELAY      equ   500                           ;[ms] A shorter job shows no spinner
GIT_WAIT_TICK       equ   100                           ;[ms] Check of the place while it is visible
GDF_AGAIN           equ   BIT16                         ;GJ_DIFF, dParam: the same file again

ifndef EM_SETCUEBANNER
  EM_SETCUEBANNER   equ   1501h
endif

CStr szGitPanelClass, "ADE_GitPanel"
CStr szGitWndClass,   "ADE_GitWnd"
CStr szGitWaitClass,  "ADE_GitWait"

Object GitWnd,, ChildWnd
  RedefineMethod    ClpBrdDelete
  RedefineMethod    ClpBrdCopy
  RedefineMethod    ClpBrdCut
  RedefineMethod    ClpBrdPaste
  RedefineMethod    Done
  RedefineMethod    Init,                 POINTER, DWORD
  RedefineMethod    ManageEditCmds
  RedefineMethod    OnSize,               WPARAM, LPARAM
  RedefineMethod    Print
  RedefineMethod    Save
  StaticMethod      Startup
  RedefineMethod    UpdateStatusbar
  RedefineMethod    WndProc,              DWORD, WPARAM, LPARAM

  VirtualEvent      OnGitCommand,         WM_COMMAND
  VirtualEvent      OnGitErase,           WM_ERASEBKGND
  VirtualEvent      OnGitFocus,           WM_SETFOCUS
  VirtualEvent      OnGitNotify,          WM_NOTIFY

  DefineVariable    dKind,                DWORD,        GWK_CHANGES
  DefineVariable    pView,                POINTER,      NULL    ;-> GitView: diff or commits
  DefineVariable    pFiles,               POINTER,      NULL    ;-> GitView: files of the commit
  DefineVariable    pTip,                 POINTER,      NULL    ;-> NeoTooltip
  DefineVariable    hHead,                HWND,         0       ;Path or search text
  DefineVariable    hInfo,                HWND,         0       ;Text of the commit
  DefineVariable    dMark,                DWORD,        0       ;Changes: M, A, D, U or ?
  DefineVariable    cHash,                CHR,          72 dup(0)   ;Changes of a commit or empty
  DefineVariable    cFile,                CHR,          ADE_PATH_CHARS dup(0) ;Path in the repository
ObjectEnd

GitButtons          proto
GitDiffFill         proto :POINTER, :POINTER, :DWORD, :DWORD
GitHistFilter       proto :POINTER
GitHistLoad         proto
GitRefresh          proto
GitShowChanges      proto :PSTRING, :DWORD, :PSTRING
GitTitle            proto
GitSetText          proto :HWND, :PSTRING
GitCtl              proto :HWND, :PSTRING, :PSTRING, :DWORD, :XWORD, :POINTER, :PSTRING
GitPlace            proto :HWND, :SDWORD, :SDWORD, :SDWORD, :SDWORD
GitHistChoose       proto
GitHistTitle        proto
GitDiffStart        proto :POINTER, :DWORD
GitCountChecked     proto
GitCountDone        proto :PGITJOB                      ;ADE_GitText.inc
GitCountFiles       proto :POINTER, :PGITCMD
GitCountForget      proto
GitCountPath        proto :PGITJOB, :PSTRING
GitCountStart       proto :POINTER, :PSTRING, :DWORD
GitTextJudge        proto :POINTER, :DWORD
GfMenu              proto                               ;ADE_GitFilter.inc
GfRefresh           proto
GfRemember          proto
GfSet               proto :PSTRING, :DWORD
GfTips              proto
GfTipText           proto :HWND
GfTickShown         proto
GfTyped             proto
GitDeleteTicked     proto                               ;ADE_GitTicked.inc
GitIgnoreMissing    proto :PGITJOB
GitNeverTicked      proto
GitTickedGet        proto :DWORD, :DWORD
externdef dGfActive:DWORD
externdef cGfError:CHR

.data
align ALIGN_DATA
hGitPanel           HWND      0
pGitList            POINTER   NULL                      ;-> GitView of the panel
pGitTip             POINTER   NULL                      ;-> NeoTooltip of the panel
pGitSupTip          POINTER   NULL                      ;-> NeoTooltip of the setup page
pGitDiffWnd         POINTER   NULL                      ;-> GitWnd or NULL
pGitHistWnd         POINTER   NULL
hGitRepo            HWND      0
hGitBranch          HWND      0
hGitFetch           HWND      0
hGitPull            HWND      0
hGitPush            HWND      0
hGitHead            HWND      0
hGitMsg             HWND      0
hGitCommit          HWND      0
pGitAll             POINTER   NULL                      ;-> GitCheck
hGitAll             HWND      0                         ;Filter: check box for all shown files
hGitFilter          HWND      0                         ;Field
hGitRegex           HWND      0                         ;Button ".*"
hGitFilterMenu      HWND      0                         ;Button "?"
hGitWait            HWND      0                         ;Spinner and text of a long job
hGitWaitSpin        HWND      0
hGitWaitText        HWND      0
dGitWaitKind        DWORD     0                         ;GJ_xxx of the job, 0 = none
dGitWaitShown       DWORD     FALSE
dGitAhead           DWORD     0
dGitBehind          DWORD     0
dGitFileCount       DWORD     0
dGitChecked         DWORD     0                         ;Ticked files, also hidden ones
dGitHidden          DWORD     0                         ;Ticked files that are hidden by the filter
dGitShown           DWORD     0                         ;Files that the filter shows
dGitRepoCount       DWORD     0
dGitFilling         DWORD     FALSE                     ;The lists are being filled
dGitDiffNumber      DWORD     0                         ;Number of the last GJ_DIFF, older ones are out of date
dGitDiffFresh       DWORD     FALSE                     ;It shows another file than before, from the top
dGitHistAll         DWORD     FALSE                     ;History: all branches
dGitHistFile        DWORD     FALSE                     ;History: only one file
pGitField           POINTER   NULL                      ;Last result of GitField
dGitField           DWORD     0

.data?
cGitRoot            CHR       ADE_PATH_CHARS dup(?)     ;Folder of the repository or empty
cGitBranch          CHR       256 dup(?)
cGitUpstream        CHR       256 dup(?)                ;E.g. origin/master or empty
cGitRemote          CHR       128 dup(?)                ;E.g. origin
cGitRemoteRef       CHR       300 dup(?)                ;E.g. refs/heads/master
cGitUrl             CHR       512 dup(?)
cGitHistFile        CHR       ADE_PATH_CHARS dup(?)
cGitRepos           CHR       GIT_REPOS*ADE_PATH_CHARS dup(?)
cGitText            CHR       8192 dup(?)               ;Texts of the message boxes
cGitLanes           BYTE      GIT_LANES*40 dup(?)       ;Hash that each lane waits for

.const
CStr szGitBlockedDef, "Projects/Experimental|Projects/Private|Projects/Unit Tests|Projects/UserProjects"
CStr szGitPrograms,   "*.exe;*.dll;*.lib;*.obj;*.exp;*.pdb;*.res;*.ocx;*.sys;*.zip"

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  GitBox
; Purpose:    Show a message box of the GitHub tool.
; Arguments:  Arg1: -> First line.
;             Arg2: -> Text.
;             Arg3: -> Button texts or NULL.
;             Arg4: MB_xxx.
; Return:     eax = IDxxx.

GitBox proc pHead:PSTRING, pText:PSTRING, pButtons:PSTRING, dFlags:DWORD
  local Box:NEO_BOX

  invoke MemZero, addr Box, sizeof(NEO_BOX)
  c2m Box.pTitle, $OfsCStr("GitHub"), xax
  m2m Box.pHead, pHead, xax
  m2m Box.pText, pText, xax
  m2m Box.pButtons, pButtons, xax
  m2m Box.dFlags, dFlags, eax
  DCall NULL::NeoMessageBox.Popup, $ObjTmpl(Application).hWnd, addr Box
  ret
GitBox endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitError
; Purpose:    Show what git reported about a failed job.
; Arguments:  Arg1: -> GITJOB.
;             Arg2: -> First line.
; Return:     Nothing.

GitError proc uses xbx xdi pJob:PGITJOB, pHead:PSTRING
  local pText:POINTER

  mov xbx, pJob
  mov eax, [xbx].GITJOB.dFailed
  .if eax == -1
    xor eax, eax
  .endif
  invoke GitCmdPtr, xbx, eax
  mov xdi, xax
  .if [xdi].GITCMD.dErr != 0
    invoke GitText, [xdi].GITCMD.pErr, [xdi].GITCMD.dErr
  .elseif [xdi].GITCMD.dOut != 0
    invoke GitText, [xdi].GITCMD.pOut, [xdi].GITCMD.dOut
  .else
    invoke GitText, NULL, 0
  .endif
  mov pText, xax
  invoke StrCCopy, addr cGitText, pText, 1500
  MemFree pText
  .if cGitText[0] == 0
    invoke StrCopy, addr cGitText, $OfsCStr("Git gave no reason.")
  .endif
  invoke GitBox, pHead, addr cGitText, NULL, MB_OK or MB_ICONERROR
  ret
GitError endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitField
; Purpose:    Get the next field of an output.
; Arguments:  Arg1: -> Position, moved behind the separator.
;             Arg2: -> End of the output.
;             Arg3: Separator (byte).
; Return:     xax -> Field, ecx = its length.

GitField proc uses xbx xdi ppPos:POINTER, pEnd:POINTER, dSep:DWORD
  mov xdi, ppPos
  mov xax, POINTER ptr [xdi]
  mov xbx, xax
  mov edx, dSep
  mov xcx, pEnd
  .while xbx < xcx
    .break .if BYTE ptr [xbx] == dl
    inc xbx
  .endw
  mov xdx, xbx
  .if xbx < xcx
    inc xdx
  .endif
  mov POINTER ptr [xdi], xdx
  mov xcx, xbx
  sub xcx, xax
  mov pGitField, xax                                    ;For GitCopyField
  mov dGitField, ecx
  ret
GitField endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitNumber
; Purpose:    Read a decimal number. It ends at the first other character.
; Arguments:  Arg1: -> Bytes.
; Return:     eax = Number, xcx -> first byte behind it.

GitNumber proc pBytes:POINTER
  mov xcx, pBytes
  xor eax, eax
  .while BYTE ptr [xcx] >= "0" && BYTE ptr [xcx] <= "9"
    movzx edx, BYTE ptr [xcx]
    lea eax, [eax + 4*eax]
    lea eax, [2*eax + edx - "0"]
    inc xcx
  .endw
  ret
GitNumber endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitCopyText
; Purpose:    Copy a field to a string buffer.
; Arguments:  Arg1: -> Buffer.
;             Arg2: Size of the buffer in characters.
;             Arg3: -> Bytes.
;             Arg4: Number of bytes.
; Return:     Nothing.

GitCopyText proc uses xbx pBuffer:PSTRING, dChars:DWORD, pBytes:POINTER, dBytes:DWORD
  mov xbx, $invoke(GitText, pBytes, dBytes)
  dec dChars
  invoke StrCCopy, pBuffer, xbx, dChars
  MemFree xbx
  ret
GitCopyText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitCopyField
; Purpose:    Copy the field that GitField has found to a string buffer.
; Arguments:  Arg1: -> Buffer.
;             Arg2: Size of the buffer in characters.
; Return:     Nothing.

GitCopyField proc pBuffer:PSTRING, dChars:DWORD
  invoke GitCopyText, pBuffer, dChars, pGitField, dGitField
  ret
GitCopyField endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitSlashes
; Purpose:    Replace the slashes of a path.
; Arguments:  Arg1: -> Path.
;             Arg2: Character to replace.
;             Arg3: New character.
; Return:     Nothing.

GitSlashes proc pPath:PSTRING, dOld:DWORD, dNew:DWORD
  mov xcx, pPath
  mov eax, dOld
  mov edx, dNew
  .while CHR ptr [xcx] != 0
    .if CHR ptr [xcx] == ax
      mov CHR ptr [xcx], dx
    .endif
    add xcx, sizeof(CHR)
  .endw
  ret
GitSlashes endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitFullPath
; Purpose:    Get the full name of a file of the repository.
; Arguments:  Arg1: -> Buffer, ADE_PATH_CHARS characters.
;             Arg2: -> Path in the repository.
; Return:     Nothing.

GitFullPath proc uses xbx pBuffer:PSTRING, pPath:PSTRING
  mov xbx, pBuffer
  invoke StrCCopy, xbx, addr cGitRoot, ADE_PATH_CHARS - 2
  invoke StrCCat, xbx, $OfsCStr("\"), ADE_PATH_CHARS - 1
  invoke StrCCat, xbx, pPath, ADE_PATH_CHARS - 1
  invoke GitSlashes, xbx, "/", "\"
  ret
GitFullPath endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitRootOf
; Purpose:    Find the repository that contains a file or a folder.
; Arguments:  Arg1: -> Path.
;             Arg2: -> Buffer for the folder of the repository, ADE_PATH_CHARS characters.
; Return:     eax = TRUE if found.

GitRootOf proc uses xbx pPath:PSTRING, pRoot:PSTRING
  local cTest[ADE_PATH_CHARS + 8]:CHR, dLen:DWORD

  mov xbx, pRoot
  invoke StrCCopy, xbx, pPath, ADE_PATH_CHARS - 1
  .while CHR ptr [xbx] != 0
    invoke StrCopy, addr cTest, xbx
    invoke StrLength, addr cTest
    .if eax != 0 && cTest[sizeof(CHR)*xax - sizeof(CHR)] == "\"
      mov cTest[sizeof(CHR)*xax - sizeof(CHR)], 0
    .endif
    invoke StrCat, addr cTest, $OfsCStr("\.git")
    invoke PathFileExists, addr cTest
    .if eax != FALSE
      mov eax, TRUE
      ret
    .endif
    mov dLen, $32($invoke(StrLength, xbx))
    invoke AdePathRemoveFileSpec, xbx                   ;It keeps "C:\"
    invoke StrLength, xbx
    .break .if eax == dLen
  .endw
  xor eax, eax
  ret
GitRootOf endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitInFolders
; Purpose:    Check if a file is in one of the blocked folders.
; Arguments:  Arg1: -> Path in the repository.
;             Arg2: -> Folders (GitFoldersGet).
; Return:     eax = TRUE or FALSE.

GitInFolders proc uses xbx xdi xsi pPath:PSTRING, pList:PSTRING
  local cPath[ADE_PATH_CHARS + 4]:CHR, cItem[MAX_PATH + 4]:CHR

  mov cPath[0], "/"
  invoke StrCCopy, addr cPath[sizeof(CHR)], pPath, ADE_PATH_CHARS
  invoke GitSlashes, addr cPath, "\", "/"
  mov xsi, pList
  .while CHR ptr [xsi] != 0
    mov cItem[0], "/"
    lea xdi, cItem[sizeof(CHR)]
    xor ebx, ebx
    .while CHR ptr [xsi] == " " || CHR ptr [xsi] == "/"
      add xsi, sizeof(CHR)
    .endw
    .while CHR ptr [xsi] != 0 && CHR ptr [xsi] != "|"
      .if ebx < MAX_PATH - 2
        mov ax, CHR ptr [xsi]
        mov CHR ptr [xdi + sizeof(CHR)*xbx], ax
        inc ebx
      .endif
      add xsi, sizeof(CHR)
    .endw
    .if CHR ptr [xsi] == "|"
      add xsi, sizeof(CHR)
    .endif
    .while ebx != 0 && (CHR ptr [xdi + sizeof(CHR)*xbx - sizeof(CHR)] == " " || CHR ptr [xdi + sizeof(CHR)*xbx - sizeof(CHR)] == "/")
      dec ebx
    .endw
    .if ebx != 0
      mov CHR ptr [xdi + sizeof(CHR)*xbx], "/"
      mov CHR ptr [xdi + sizeof(CHR)*xbx + sizeof(CHR)], 0
      invoke StrStrIW, addr cPath, addr cItem
      .if xax != NULL
        mov eax, TRUE
        ret
      .endif
    .endif
  .endw
  xor eax, eax
  ret
GitInFolders endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitFoldersGet
; Purpose:    Read the list of the blocked folders.
; Arguments:  Arg1: -> Buffer with GIT_FOLDER_CHARS characters.
; Return:     Nothing.

GIT_FOLDER_CHARS    equ   2048

GitFoldersGet proc pList:PSTRING
  invoke GetPrivateProfileString, addr szGitSection, $OfsCStr("Blocked"), addr szGitBlockedDef, \
                                  pList, GIT_FOLDER_CHARS, $ObjTmpl(Application).pIniFile
  invoke GitSlashes, pList, "\", "/"
  ret
GitFoldersGet endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitIsBlocked
; Purpose:    Find out if a file is in a folder that never goes to GitHub. The folders are compared
;             without case, at the beginning of the path and inside of it.
; Arguments:  Arg1: -> Path in the repository.
; Return:     eax = TRUE or FALSE.

GitIsBlocked proc pPath:PSTRING
  local cList[GIT_FOLDER_CHARS]:CHR

  invoke GitFoldersGet, addr cList
  invoke GitInFolders, pPath, addr cList
  ret
GitIsBlocked endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitSaveEditors
; Purpose:    Before git changes files on the disk: save the open files.
; Arguments:  Arg1: -> What comes next, for the question.
; Return:     eax = TRUE if nothing is unsaved any more.

GitSaveEditors proc uses xbx pHead:PSTRING
  local xDirty:XWORD

  mov xDirty, FALSE
  mov xbx, $ObjTmpl(Application).pClientWnd
  invoke EnumChildWindows, [xbx].$Obj(ClientWnd).hWnd, offset CheckEditorDirty, addr xDirty
  .if DWORD ptr xDirty != FALSE
    invoke GitBox, pHead, $OfsCStr("Some open files are not saved yet. Git works with the files on the disk."), \
                   $OfsCStr("Save all|Cancel"), MB_OKCANCEL or MB_ICONWARNING
    .if eax != IDOK
      xor eax, eax
      ret
    .endif
    invoke SendMessage, $ObjTmpl(Application).hWnd, WM_COMMAND, IDM_FILE_SAVEALL, 0
    mov xDirty, FALSE
    invoke EnumChildWindows, [xbx].$Obj(ClientWnd).hWnd, offset CheckEditorDirty, addr xDirty
    .if DWORD ptr xDirty != FALSE
      invoke GitBox, pHead, $OfsCStr("A new file has no name yet. Save or close it, then try again."), NULL, \
                     MB_OK or MB_ICONWARNING
      xor eax, eax
      ret
    .endif
  .endif
  mov eax, TRUE
  ret
GitSaveEditors endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitBusy
; Purpose:    Find out if a job that changes the repository or uses the network waits or runs.
; Arguments:  None.
; Return:     eax = TRUE or FALSE.

GitBusy proc uses xbx
  mov ebx, GJ_COMMIT
  .while ebx <= GJ_IGNORE
    .if ebx == GJ_COMMIT || ebx >= GJ_FETCH
      invoke GitJobPending, ebx, TRUE
      .if eax != FALSE
        ret
      .endif
    .endif
    inc ebx
  .endw
  xor eax, eax
  ret
GitBusy endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitBusyJob
; Purpose:    Find the job that changes the repository or uses the network, waiting or running.
; Arguments:  None.
; Return:     xax -> GITJOB or NULL.

GitBusyJob proc
  mov xax, pGitJob
  .if xax != NULL
    mov ecx, [xax].GITJOB.dKind
    .if ecx == GJ_COMMIT || ecx >= GJ_FETCH
      ret
    .endif
  .endif
  mov xax, pGitQueue
  .while xax != NULL
    mov ecx, [xax].GITJOB.dKind
    .break .if ecx == GJ_COMMIT || ecx >= GJ_FETCH
    mov xax, [xax].GITJOB.pNext
  .endw
  ret
GitBusyJob endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitReady
; Purpose:    Check if a command can start: a repository is open and no other command runs.
; Arguments:  None.
; Return:     eax = TRUE or FALSE.

GitReady proc
  invoke GitFind
  .if eax == FALSE
    invoke GitBox, $OfsCStr("Git was not found"), \
                   $OfsCStr("The GitHub tool needs Git for Windows (git.exe). Install it, then start ADE again."), \
                   NULL, MB_OK or MB_ICONWARNING
  .elseif cGitRoot[0] == 0
    invoke GitBox, $OfsCStr("No repository"), \
                   $OfsCStr("Choose the folder of a repository in the GitHub tab first."), NULL, MB_OK or MB_ICONINFORMATION
  .else
    invoke GitBusy
    .if eax == FALSE
      mov eax, TRUE
      ret
    .endif
    invoke MessageBeep, MB_ICONWARNING
  .endif
  xor eax, eax
  ret
GitReady endp

; ==================================================================================================
;    Repository and changed files
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  GitRefresh
; Purpose:    Read the state of the repository.
; Arguments:  None.
; Return:     Nothing.

GitRefresh proc uses xbx
  .if cGitRoot[0] != 0 && hGitPanel != 0
    invoke GitFind
    .if eax != FALSE
      invoke GitJobPending, GJ_REFRESH, FALSE
      .if eax == FALSE
        mov xbx, $invoke(GitJobNew, GJ_REFRESH, addr cGitRoot)
        invoke GitCmdNew, xbx, 0, $OfsCStr("-c core.quotepath=off status --porcelain=v2 --branch -z --untracked-files=all --no-renames")
        invoke GitCmdNew, xbx, GCF_GOON, $OfsCStr("-c diff.autoRefreshIndex=false diff --numstat -z --no-renames --no-ext-diff --no-textconv HEAD")
        invoke GitCmdNew, xbx, GCF_GOON, $OfsCStr("for-each-ref refs/heads --format=%(HEAD)%09%(refname:short)%09%(upstream:short)%09%(upstream:remotename)%09%(upstream:remoteref)")
        invoke GitCmdNew, xbx, GCF_GOON, $OfsCStr("remote -v")
        invoke GitJobStart, xbx
      .endif
    .endif
  .endif
  ret
GitRefresh endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitReposFill
; Purpose:    Fill the list of the repositories.
; Arguments:  None.
; Return:     Nothing.

GitReposFill proc uses xbx xdi
  local dSelect:DWORD

  mov dGitFilling, TRUE
  mov dSelect, -1
  invoke SendMessage, hGitRepo, CB_RESETCONTENT, 0, 0
  xor ebx, ebx
  lea xdi, cGitRepos
  .while ebx < dGitRepoCount
    invoke PathFindFileName, xdi
    invoke SendMessage, hGitRepo, CB_ADDSTRING, 0, xax
    invoke StrICompW, xdi, addr cGitRoot
    .if eax == 0
      mov dSelect, ebx
    .endif
    add xdi, ADE_PATH_CHARS*sizeof(CHR)
    inc ebx
  .endw
  invoke SendMessage, hGitRepo, CB_ADDSTRING, 0, $OfsCStr("Other folder...")
  invoke SendMessage, hGitRepo, CB_SETCURSEL, dSelect, 0
  .if pGitTip != NULL
    OCall pGitTip::NeoTooltip.DelTip, hGitPanel, hGitRepo
    invoke StrCopy, addr cGitText, $OfsCStr("Repository: the folder with your project and its history")
    .if cGitRoot[0] != 0
      invoke StrCat, addr cGitText, $OfsCStr(13, 10)
      invoke StrCat, addr cGitText, addr cGitRoot
    .endif
    OCall pGitTip::NeoTooltip.AddWndTip, hGitRepo, addr cGitText
  .endif
  mov dGitFilling, FALSE
  ret
GitReposFill endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitRepoKey
; Purpose:    Build the name of an entry of the repository list in ADE.ini.
; Arguments:  Arg1: -> Buffer.
;             Arg2: Index.
; Return:     Nothing.

GitRepoKey proc pBuffer:PSTRING, dIndex:DWORD
  mov eax, dIndex
  inc eax
  invoke wsprintf, pBuffer, $OfsCStr("Repository%u"), eax
  ret
GitRepoKey endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitReposLoad
; Purpose:    Read the list of the repositories from ADE.ini.
; Arguments:  None.
; Return:     Nothing.

GitReposLoad proc uses xbx xdi
  local cKey[32]:CHR

  m2z dGitRepoCount
  xor ebx, ebx
  lea xdi, cGitRepos
  .while ebx < GIT_REPOS
    invoke GitRepoKey, addr cKey, ebx
    invoke GetPrivateProfileString, addr szGitSection, addr cKey, $OfsCStr(""), xdi, ADE_PATH_CHARS, \
                                    $ObjTmpl(Application).pIniFile
    .if CHR ptr [xdi] != 0
      invoke PathFileExists, xdi
      .if eax != FALSE
        inc dGitRepoCount
        add xdi, ADE_PATH_CHARS*sizeof(CHR)
      .endif
    .endif
    inc ebx
  .endw
  ret
GitReposLoad endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitSetRepo
; Purpose:    Show another repository. It becomes the first one of the list.
; Arguments:  Arg1: -> Folder of the repository.
; Return:     Nothing.

GitSetRepo proc uses xbx xdi pRoot:PSTRING
  local cRoot[ADE_PATH_CHARS]:CHR, cKey[32]:CHR

  invoke StrCCopy, addr cRoot, pRoot, ADE_PATH_CHARS - 1
  invoke StrICompW, addr cRoot, addr cGitRoot
  .if eax != 0
    invoke StrCopy, addr cGitRoot, addr cRoot
    invoke GitCountForget
    mov cGitBranch[0], 0
    mov cGitUpstream[0], 0
    mov cGitRemote[0], 0
    mov cGitRemoteRef[0], 0
    mov cGitUrl[0], 0
    mov cGitHistFile[0], 0
    m2z dGitHistFile
    m2z dGitAhead
    m2z dGitBehind
    m2z dGitFileCount
    m2z dGitChecked

    ;Move it to the first place
    xor ebx, ebx
    lea xdi, cGitRepos
    .while ebx < dGitRepoCount
      invoke StrICompW, xdi, addr cGitRoot
      .break .if eax == 0
      add xdi, ADE_PATH_CHARS*sizeof(CHR)
      inc ebx
    .endw
    .if ebx == dGitRepoCount
      .if ebx < GIT_REPOS
        inc dGitRepoCount
      .else
        dec ebx
        sub xdi, ADE_PATH_CHARS*sizeof(CHR)
      .endif
    .endif
    .while ebx != 0
      invoke MemClone, xdi, addr [xdi - ADE_PATH_CHARS*sizeof(CHR)], ADE_PATH_CHARS*sizeof(CHR)
      sub xdi, ADE_PATH_CHARS*sizeof(CHR)
      dec ebx
    .endw
    invoke StrCopy, addr cGitRepos, addr cGitRoot

    xor ebx, ebx
    lea xdi, cGitRepos
    .while ebx < dGitRepoCount
      invoke GitRepoKey, addr cKey, ebx
      invoke WritePrivateProfileString, addr szGitSection, addr cKey, xdi, $ObjTmpl(Application).pIniFile
      add xdi, ADE_PATH_CHARS*sizeof(CHR)
      inc ebx
    .endw

    .if hGitPanel != 0
      invoke GvClear, pGitList
      invoke GvChanged, pGitList
      invoke SendMessage, hGitBranch, CB_RESETCONTENT, 0, 0
      invoke GitReposFill
      invoke GitTitle
      invoke GitButtons
      invoke GitRefresh
    .endif
    ;The other windows belong to the previous repository
    .if pGitDiffWnd != NULL
      mov xax, pGitDiffWnd
      invoke PostMessage, [xax].$Obj(GitWnd).hWnd, WM_CLOSE, 0, 0
    .endif
    .if pGitHistWnd != NULL
      invoke GitHistLoad
    .endif
  .endif
  ret
GitSetRepo endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitFindRepo
; Purpose:    Choose a repository: that of the active file, that of the solution or the last one.
; Arguments:  None.
; Return:     Nothing.

GitFindRepo proc uses xbx
  local cRoot[ADE_PATH_CHARS]:CHR

  OCall $ObjTmpl(Application)::Application.GetActiveEditor
  .if xax != NULL && [xax].$Obj(Editor).pFullFileName != NULL
    mov xcx, [xax].$Obj(Editor).pFullFileName
    invoke GitRootOf, xcx, addr cRoot
    .if eax != FALSE
      invoke GitSetRepo, addr cRoot
      ret
    .endif
  .endif
  .if cGitRepos[0] != 0
    invoke GitRootOf, addr cGitRepos, addr cRoot
    .if eax != FALSE
      invoke GitSetRepo, addr cRoot
      ret
    .endif
  .endif
  invoke SendMessage, $ObjTmpl(Application).SlnMgr.TView.hWnd, TVM_GETNEXTITEM, TVGN_ROOT, 0
  .if xax != 0
    mov xbx, xax
    OCall $ObjTmpl(Application).SlnMgr::SolutionManager.GetItemData, xbx
    .if xax != NULL && [xax].PROJECTITEM.dType == PIT_SOLUTION && [xax].PROJECTITEM.pFileName != NULL
      mov xcx, [xax].PROJECTITEM.pFileName
      invoke GitRootOf, xcx, addr cRoot
      .if eax != FALSE
        invoke GitSetRepo, addr cRoot
      .endif
    .endif
  .endif
  ret
GitFindRepo endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitOtherFolder
; Purpose:    Ask for the folder of a repository.
; Arguments:  None.
; Return:     Nothing.

GitOtherFolder proc
  local pDlg:POINTER, pItem:POINTER, pName:POINTER, cRoot[ADE_PATH_CHARS]:CHR

  invoke CoCreateInstance, offset CLSID_FileOpenDialog, NULL, CLSCTX_ALL, offset IID_IFileOpenDialog, addr pDlg
  .if SUCCEEDED(eax)
    ICall pDlg::IFileOpenDialog.SetOptions, FOS_PICKFOLDERS or FOS_PATHMUSTEXIST
    ICall pDlg::IFileOpenDialog.SetTitle, $OfsCStr("Folder of a repository")
    ICall pDlg::IFileOpenDialog.Show, $ObjTmpl(Application).hWnd
    .if SUCCEEDED(eax)
      ICall pDlg::IFileOpenDialog.GetResult, addr pItem
      .if SUCCEEDED(eax)
        ICall pItem::IShellItem.GetDisplayName, SIGDN_FILESYSPATH, addr pName
        .if SUCCEEDED(eax)
          invoke GitRootOf, pName, addr cRoot
          .if eax != FALSE
            invoke GitSetRepo, addr cRoot
          .else
            invoke GitBox, $OfsCStr("This folder is not in a repository"), pName, NULL, MB_OK or MB_ICONINFORMATION
          .endif
          invoke CoTaskMemFree, pName
        .endif
        ICall pItem::IShellItem.Release
      .endif
    .endif
    ICall pDlg::IFileOpenDialog.Release
  .endif
  invoke GitReposFill                                   ;Cancel: show the present one again
  ret
GitOtherFolder endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitTitle
; Purpose:    Show the number of files above the list.
; Arguments:  None.
; Return:     Nothing.

GitTitle proc
  local cText[320]:CHR, cPart[96]:CHR

  .if hGitHead != 0
    .if cGfError[0] != 0
      invoke SetWindowText, hGitHead, offset cGfError
    .elseif cGitRoot[0] == 0
      invoke SetWindowText, hGitHead, $OfsCStr("No repository")
    .elseif dGitFileCount == 0
      invoke SetWindowText, hGitHead, $OfsCStr("No changes")
    .else
      .if dGfActive == FALSE
        invoke wsprintf, addr cText, $OfsCStr("Changes: %u files, %u ticked"), dGitFileCount, dGitChecked
      .else
        invoke wsprintf, addr cText, $OfsCStr("Shown: %u of %u, %u ticked"), dGitShown, dGitFileCount, dGitChecked
        .if dGitHidden != 0
          invoke wsprintf, addr cPart, $OfsCStr(" (%u hidden)"), dGitHidden
          invoke StrCat, addr cText, addr cPart
        .endif
      .endif
      .if dGvLeftOut != 0
        invoke wsprintf, addr cText, $OfsCStr("%u ticked, %u left out: blocked folder or conflict"), dGitChecked, dGvLeftOut
      .endif
      invoke SetWindowText, hGitHead, addr cText
    .endif
  .endif
  ret
GitTitle endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitSetText
; Purpose:    Set the text of a control if it is another one.
; Arguments:  Arg1: Control HANDLE.
;             Arg2: -> Text.
; Return:     Nothing.

GitSetText proc hCtl:HWND, pText:PSTRING
  local cOld[128]:CHR

  mov cOld[0], 0
  invoke GetWindowText, hCtl, addr cOld, lengthof cOld
  invoke StrCompW, addr cOld, pText
  .if eax != 0
    invoke SetWindowText, hCtl, pText
  .endif
  ret
GitSetText endp

; ==================================================================================================
;    Spinner: a job takes long
;    It is a small window over the button "Commit" or over the line below the buttons. If the GitHub tab
;    is not visible, it moves to the status bar. It never takes the focus. Git runs in its own thread
;    and the spinner too (NeoAnimation), so it keeps turning.
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  GitWaitPlace
; Purpose:    Place the spinner and its text and show them.
; Arguments:  None.
; Return:     Nothing.

GitWaitPlace proc uses xbx
  local Rct:RECT, hHost:HWND, hOver:HWND, dWide:DWORD, dHigh:DWORD, dGap:DWORD, dLeft:DWORD

  m2m hHost, hGitPanel, xax
  m2m hOver, hGitHead, xax
  .if dGitWaitKind == GJ_COMMIT
    m2m hOver, hGitCommit, xax
  .endif
  mov dGap, 0
  invoke IsWindowVisible, hGitPanel
  .if eax != FALSE
    invoke GetWindowRect, hOver, addr Rct
    invoke MapWindowPoints, 0, hHost, addr Rct, 2       ;2 points = RECT
  .else
    lea xbx, $ObjTmpl(Application).SBar
    m2m hHost, [xbx].$Obj(AdeStatusbar).hWnd, xax
    invoke SendMessage, hHost, SB_GETRECT, 0, addr Rct  ;Part of the help texts
    mov dGap, $32($invoke(AdeScale, 5))
  .endif

  invoke GetParent, hGitWait
  .if xax != hHost
    invoke SetParent, hGitWait, hHost
  .endif
  mov eax, Rct.right
  sub eax, Rct.left
  mov dWide, eax
  mov eax, Rct.bottom
  sub eax, Rct.top
  mov dHigh, eax
  invoke SetWindowPos, hGitWait, HWND_TOP, Rct.left, Rct.top, dWide, dHigh, SWP_NOACTIVATE or SWP_SHOWWINDOW

  ;Spinner: a square of 18 pixels (96 DPI) or the height of the line
  mov ebx, $32($invoke(AdeScale, 18))
  .if SDWORD ptr ebx > dHigh
    mov ebx, dHigh
  .endif
  mov eax, dHigh
  sub eax, ebx
  shr eax, 1
  mov Rct.top, eax
  invoke GitPlace, hGitWaitSpin, dGap, Rct.top, ebx, ebx
  invoke AdeScale, 6
  add eax, dGap
  add eax, ebx
  mov dLeft, eax
  sub dWide, eax
  invoke GitPlace, hGitWaitText, dLeft, 0, dWide, dHigh
  ret
GitWaitPlace endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitWaitProc
; Purpose:    Window procedure of the window with the spinner.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: Message identifier.
;             Arg3: First message parameter.
;             Arg4: Second message parameter.
; Return:     xax = Result.

GitWaitProc proc uses xbx hWnd:HWND, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  local Rct:RECT

  mov eax, uMsg
  .if eax == WM_ERASEBKGND
    invoke GetClientRect, hWnd, addr Rct
    invoke FillRect, wParam, addr Rct, hAdeThemeBrush
    mov eax, TRUE
    ret
  .elseif eax == WM_TIMER
    .if dGitWaitKind != 0 && hGitPanel != 0
      .if dGitWaitShown == FALSE
        mov dGitWaitShown, TRUE
        invoke SendMessage, hGitWaitSpin, NAMM_START, 0, 0
        invoke SetTimer, hWnd, GIT_WAIT_TIMER, GIT_WAIT_TICK, NULL
      .endif
      invoke GitWaitPlace                               ;Tab, size or DPI can have changed
    .endif
    xor eax, eax
    ret
  .elseif eax == WM_NCDESTROY
    m2z hGitWait
    mov dGitWaitKind, 0
    mov dGitWaitShown, FALSE
  .endif
  invoke DefWindowProc, hWnd, uMsg, wParam, lParam
  ret
GitWaitProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitWaitCreate
; Purpose:    Create the window with the spinner, hidden.
; Arguments:  None.
; Return:     Nothing.

GitWaitCreate proc
  local WC:WNDCLASSEX

  invoke MemZero, addr WC, sizeof(WNDCLASSEX)
  mov WC.cbSize, sizeof WNDCLASSEX
  c2m WC.lpfnWndProc, offset GitWaitProc, xax
  c2m WC.lpszClassName, offset szGitWaitClass, xax
  m2m WC.hInstance, hInstance, xax
  mov WC.hCursor, $invoke(LoadCursor, 0, IDC_ARROW)
  invoke RegisterClassEx, addr WC
  invoke CreateWindowEx, 0, offset szGitWaitClass, NULL, WS_CHILD or WS_CLIPCHILDREN or WS_CLIPSIBLINGS, \
                         0, 0, 0, 0, hGitPanel, 0, hInstance, NULL
  mov hGitWait, xax
  mov hGitWaitText, $invoke(GitCtl, hGitWait, offset szNeoLabelClass, NULL, SS_NOPREFIX or SS_CENTERIMAGE, IDC_GIT_WAITTEXT, NULL, NULL)
  mov hGitWaitSpin, $invoke(GitCtl, hGitWait, offset szNeoSpinnerClass, NULL, 0, IDC_GIT_WAITSPIN, NULL, NULL)
  ret
GitWaitCreate endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitWaitUpdate
; Purpose:    A job was started or has ended: prepare or hide the spinner. It appears when the job takes
;             longer than GIT_WAIT_DELAY.
; Arguments:  None.
; Return:     Nothing.

GitWaitUpdate proc uses xbx
  .if hGitWait != 0
    invoke GitBusyJob
    mov xbx, xax
    .if xbx == NULL
      .if dGitWaitKind != 0
        mov dGitWaitKind, 0
        mov dGitWaitShown, FALSE
        invoke KillTimer, hGitWait, GIT_WAIT_TIMER
        invoke ShowWindow, hGitWait, SW_HIDE
        invoke SendMessage, hGitWaitSpin, NAMM_STOP, 0, 0
      .endif
    .else
      mov eax, [xbx].GITJOB.dKind
      .if eax != dGitWaitKind
        mov dGitWaitKind, eax
        .if eax == GJ_COMMIT
          mov xbx, $OfsCStr("Committing...")
        .elseif eax == GJ_PUSHCHECK
          mov xbx, $OfsCStr("Checking the commits...")
        .elseif eax == GJ_PUSH
          mov xbx, $OfsCStr("Pushing to GitHub...")
        .elseif eax == GJ_FETCH && [xbx].GITJOB.dParam == FALSE
          mov xbx, $OfsCStr("Fetching from GitHub...")
        .elseif eax == GJ_FETCH
          mov xbx, $OfsCStr("Pulling from GitHub...")
        .elseif eax == GJ_PULL
          mov xbx, $OfsCStr("Updating your files...")
        .else
          mov xbx, $OfsCStr("Git is working...")
        .endif
        invoke GitSetText, hGitWaitText, xbx
        .if dGitWaitShown == FALSE
          invoke SetTimer, hGitWait, GIT_WAIT_TIMER, GIT_WAIT_DELAY, NULL
        .endif
      .endif
    .endif
  .endif
  ret
GitWaitUpdate endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitCloseAsk
; Purpose:    ADE is about to close: ask if a commit, push... is still running.
; Arguments:  None.
; Return:     eax = TRUE if ADE can close.

GitCloseAsk proc
  invoke GitBusyJob
  .if xax != NULL
    invoke GitBox, $OfsCStr("Git is still working. Close ADE anyway?"), \
                   $OfsCStr("A commit, push or another Git command is not finished yet. If ADE closes now, it can stop halfway, and you won't see its result. Your files are not deleted."), \
                   $OfsCStr("Close anyway|Keep ADE open"), MB_OKCANCEL or MB_ICONWARNING or MB_DEFBUTTON2
    .if eax != IDOK
      xor eax, eax
      ret
    .endif
  .endif
  mov eax, TRUE
  ret
GitCloseAsk endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitButtons
; Purpose:    Update texts and states of the buttons.
; Arguments:  None.
; Return:     Nothing.

GitButtons proc uses xbx xdi
  local cText[64]:CHR, dBusy:DWORD, dNet:DWORD, pEnd:PSTRING

  invoke GitWaitUpdate
  .if hGitPanel != 0
    mov dBusy, $32($invoke(GitBusy))
    mov dNet, FALSE
    mov xcx, pGitJob
    .if xcx != NULL
      mov eax, [xcx].GITJOB.dKind
      .if eax == GJ_FETCH || eax == GJ_PUSH
        mov dNet, TRUE
      .endif
    .endif
    xor ebx, ebx
    .if cGitRoot[0] != 0 && dBusy == FALSE
      inc ebx
    .endif

    .if dNet != FALSE
      invoke GitSetText, hGitFetch, $OfsCStr("Cancel")
      invoke EnableWindow, hGitFetch, TRUE
    .else
      invoke GitSetText, hGitFetch, $OfsCStr("Fetch")
      invoke EnableWindow, hGitFetch, ebx
    .endif
    .if dGitBehind != 0
      invoke wsprintf, addr cText, $OfsCStr("Pull %u"), dGitBehind
    .else
      invoke StrCopy, addr cText, $OfsCStr("Pull")
    .endif
    invoke GitSetText, hGitPull, addr cText
    invoke EnableWindow, hGitPull, ebx
    .if dGitAhead != 0
      invoke wsprintf, addr cText, $OfsCStr("Push %u"), dGitAhead
    .else
      invoke StrCopy, addr cText, $OfsCStr("Push")
    .endif
    invoke GitSetText, hGitPush, addr cText
    invoke EnableWindow, hGitPush, ebx

    .if dGitChecked == 0
      invoke GitSetText, hGitCommit, $OfsCStr("Choose files to commit")
      invoke EnableWindow, hGitCommit, FALSE
    .else
      .if dGitChecked == 1
        invoke StrCopy, addr cText, $OfsCStr("Commit 1 file")
      .else
        invoke wsprintf, addr cText, $OfsCStr("Commit %u files"), dGitChecked
      .endif
      .if dGitHidden != 0                               ;By the filter
        invoke StrLength, addr cText
        lea xcx, cText
        lea xcx, [xcx + sizeof(CHR)*xax]
        mov pEnd, xcx
        invoke wsprintf, pEnd, $OfsCStr(" (%u hidden)"), dGitHidden
      .endif
      invoke GitSetText, hGitCommit, addr cText
      invoke EnableWindow, hGitCommit, ebx
    .endif
  .endif

  ;Status bar of our windows
  .if pGitDiffWnd != NULL || pGitHistWnd != NULL
    OCall $ObjTmpl(Application)::Application.GetActiveChild
    .if xax != NULL && (xax == pGitDiffWnd || xax == pGitHistWnd)
      OCall xax::GitWnd.UpdateStatusbar
    .endif
  .endif
  ret
GitButtons endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitCountChecked
; Purpose:    Count the chosen files.
; Arguments:  None.
; Return:     Nothing.

GitCountChecked proc uses xbx xdi xsi
  mov xdi, pGitList
  xor ebx, ebx
  xor esi, esi                                          ;Shown files. Bit 0: one is ticked, bit 1: one is not
  m2z dGitChecked
  m2z dGitHidden
  m2z dGitShown
  .while TRUE
    invoke GvRowAll, xdi, ebx
    .break .if xax == NULL
    .if [xax].GVROW.dType == GVR_FILE
      mov ecx, [xax].GVROW.dState
      .if ecx & GVS_CHECKED
        inc dGitChecked
        .if ecx & GVS_HIDDEN
          inc dGitHidden
        .endif
      .endif
      .if !(ecx & GVS_HIDDEN)
        inc dGitShown
        .if ecx & GVS_CHECKED
          or esi, 1
        .elseif !(ecx & GVS_BLOCKED) && [xax].GVROW.dGroup != GVG_CONFLICT
          or esi, 2
        .endif
      .endif
    .endif
    inc ebx
  .endw
  .if esi == 1
    mov esi, BST_CHECKED
  .elseif esi == 3
    mov esi, BST_INDETERMINATE
  .else
    mov esi, BST_UNCHECKED
  .endif
  invoke SendMessage, hGitAll, BM_SETCHECK, xsi, 0
  xor esi, esi
  .if dGitShown != 0
    inc esi
  .endif
  invoke EnableWindow, hGitAll, esi
  invoke GitTitle
  invoke GitButtons
  ret
GitCountChecked endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitFindRow
; Purpose:    Find a file in a list.
; Arguments:  Arg1: -> GitView.
;             Arg2: -> Path.
;             Arg3: Row where the search starts, it goes on at the first one.
; Return:     eax = Row or -1.

GitFindRow proc uses xbx xdi pView:POINTER, pPath:PSTRING, dStart:DWORD
  local dRows:DWORD

  mov xcx, pView
  m2m dRows, [xcx].$Obj(GitView).dCount, eax
  mov ebx, dStart
  xor edi, edi
  .while edi < dRows
    .if ebx >= dRows
      xor ebx, ebx
    .endif
    invoke GvRowAll, pView, ebx                         ;Also the hidden ones
    .if xax != NULL && [xax].GVROW.dType == GVR_FILE
      invoke StrICompW, [xax].GVROW.pText, pPath
      .if eax == 0
        mov eax, ebx
        ret
      .endif
    .endif
    inc ebx
    inc edi
  .endw
  mov eax, -1
  ret
GitFindRow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitFindTicked
; Purpose:    Find the row of a file of the changed files, also a hidden one. A file that is taken out of
;             the index can have two rows.
; Arguments:  Arg1: -> Path.
;             Arg2: State of the file, only GVS_UNTRACKED counts.
;             Arg3: Row where the search starts, it goes on at the first one.
; Return:     xax -> GVROW or NULL, ecx = index of the next row.

GitFindTicked proc uses xbx xdi xsi pPath:PSTRING, dState:DWORD, dStart:DWORD
  local dRows:DWORD

  mov xcx, pGitList
  m2m dRows, [xcx].$Obj(GitView).dCount, eax
  mov ebx, dStart
  xor edi, edi
  .while edi < dRows
    .if ebx >= dRows
      xor ebx, ebx
    .endif
    mov xsi, $invoke(GvRowAll, pGitList, ebx)
    inc ebx
    .if [xsi].GVROW.dType == GVR_FILE
      mov eax, [xsi].GVROW.dState
      xor eax, dState
      .if !(eax & GVS_UNTRACKED)
        invoke StrICompW, [xsi].GVROW.pText, pPath
        .if eax == 0
          mov xax, xsi
          mov ecx, ebx
          ret
        .endif
      .endif
    .endif
    inc edi
  .endw
  xor eax, eax
  ret
GitFindTicked endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitFileRow
; Purpose:    Append a file to a list.
; Arguments:  Arg1: -> GitView.
;             Arg2: -> Path (bytes).
;             Arg3: Number of bytes.
;             Arg4: GVG_xxx.
;             Arg5: Mark.
; Return:     xax -> GVROW.

GitFileRow proc uses xbx xdi pView:POINTER, pPath:POINTER, dBytes:DWORD, dGroup:DWORD, dMark:DWORD
  mov xdi, $invoke(GvText, pView, pPath, dBytes, 0)
  invoke GitSlashes, xdi, "/", "\"
  mov xbx, $invoke(GvAdd, pView, GVR_FILE)
  mov [xbx].GVROW.pText, xdi
  mov [xbx].GVROW.pText2, $invoke(PathFindFileNameW, xdi)
  m2m [xbx].GVROW.dGroup, dGroup, eax
  m2m [xbx].GVROW.dMark, dMark, eax
  mov xax, xbx
  ret
GitFileRow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitParseCounts
; Purpose:    Set the numbers of lines from an output of "--numstat -z".
; Arguments:  Arg1: -> GitView.
;             Arg2: -> GITCMD.
;             Arg3: GCM_xxx.
; Return:     Nothing.

GitParseCounts proc uses xbx xdi xsi pView:POINTER, pCmd:PGITCMD, dMode:DWORD
  local pPos:POINTER, pEnd:POINTER, pItem:POINTER, pItemEnd:POINTER, dNum1:DWORD, dNum2:DWORD
  local dBinary:DWORD, dCursor:DWORD, pPath:POINTER, dPath:DWORD, pName:POINTER

  mov xdi, pCmd
  mov xax, [xdi].GITCMD.pOut
  .if xax == NULL
    ret
  .endif
  mov pPos, xax
  mov ecx, [xdi].GITCMD.dOut
  add xax, xcx
  mov pEnd, xax
  mov dCursor, 0
  .while TRUE
    mov xax, pPos
    .break .if xax >= pEnd
    invoke GitField, addr pPos, pEnd, 0
    .continue .if ecx == 0
    mov pItem, xax
    add xax, xcx
    mov pItemEnd, xax
    mov xax, pItem
    .if BYTE ptr [xax] == 10                            ;Line feed of an empty format
      inc pItem
    .endif
    ;Added, removed, path
    invoke GitField, addr pItem, pItemEnd, 9
    mov dBinary, FALSE
    .if BYTE ptr [xax] == "-"
      mov dBinary, TRUE
    .endif
    mov dNum1, $32($invoke(GitNumber, xax))
    invoke GitField, addr pItem, pItemEnd, 9
    mov dNum2, $32($invoke(GitNumber, xax))
    mov xax, pItemEnd
    sub xax, pItem
    mov dPath, eax
    .continue .if eax == 0
    xor esi, esi
    .if dMode == GCM_APPEND
      mov xcx, pView
      .break .if [xcx].$Obj(GitView).dCount >= GIT_FILES_MAX
      mov xsi, $invoke(GitFileRow, pView, pItem, dPath, GVG_SOURCE, "M")
    .else
      mov pName, $invoke(GitText, pItem, dPath)
      invoke GitSlashes, pName, "/", "\"
      invoke GitFindRow, pView, pName, dCursor
      .if eax != -1
        mov ebx, eax
        inc eax
        mov dCursor, eax
        mov xsi, $invoke(GvRowAll, pView, ebx)
        .if dMode >= GCM_OLD && !([xsi].GVROW.dState & GVS_UNSURE)
          xor esi, esi                                  ;Git has counted its lines meanwhile
        .endif
      .endif
      MemFree pName
    .endif
    .if xsi != NULL
      and [xsi].GVROW.dState, not (GVS_BINARY or GVS_COUNTED)
      .if dMode == GCM_FINAL
        and [xsi].GVROW.dState, not GVS_UNSURE
      .endif
      .if dBinary != FALSE
        mov eax, GVS_UNSURE
        .if dMode >= GCM_OLD
          mov eax, GVS_BINARY
        .endif
        or [xsi].GVROW.dState, eax
      .else
        or [xsi].GVROW.dState, GVS_COUNTED
        m2m [xsi].GVROW.dNum1, dNum1, eax
        m2m [xsi].GVROW.dNum2, dNum2, eax
      .endif
    .endif
  .endw
  ret
GitParseCounts endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitParseFiles
; Purpose:    Fill the list of the changed files from "status --porcelain=v2 -z". What was chosen stays
;             chosen.
; Arguments:  Arg1: -> GITJOB.
; Return:     Nothing.

GitParseFiles proc uses xbx xdi xsi pJob:PGITJOB
  local pOld:POINTER, dOld:DWORD, pOldTexts:POINTER, pOldSel:POINTER, dOldTop:DWORD, dGroup:DWORD
  local pPos:POINTER, pEnd:POINTER, pItem:POINTER, pItemEnd:POINTER, dMark:DWORD, dFields:DWORD
  local dRowGroup:DWORD, dGroupRow:DWORD, dGroupCount:DWORD, pOut:POINTER, pOutEnd:POINTER
  local dPath:DWORD, dCursor:DWORD, pName:POINTER, dIndex:DWORD, pCmd:POINTER, dTry:DWORD
  local cFolders[GIT_FOLDER_CHARS]:CHR

  mov xsi, pGitList
  ;Remember the chosen files and the selection
  mov eax, [xsi].$Obj(GitView).dCount
  inc eax
  imul eax, eax, 2*sizeof(POINTER)                      ;Path and GVS_UNTRACKED of each file
  MemAlloc eax
  mov pOld, xax
  mov dOld, 0
  m2z pOldSel
  invoke GvSelRow, xsi
  .if xax != NULL && [xax].GVROW.dType == GVR_FILE
    m2m pOldSel, [xax].GVROW.pText, xcx
  .endif
  m2m dOldTop, [xsi].$Obj(GitView).dTopRow, eax
  xor ebx, ebx
  .while TRUE
    invoke GvRowAll, xsi, ebx                           ;Also the hidden ones
    .break .if xax == NULL
    .if [xax].GVROW.dType == GVR_FILE && ([xax].GVROW.dState & GVS_CHECKED)
      mov xcx, pOld
      mov edx, dOld
      add edx, edx
      lea xcx, [xcx + sizeof(POINTER)*xdx]
      mov edx, [xax].GVROW.dState
      and edx, GVS_UNTRACKED
      mov POINTER ptr [xcx + sizeof(POINTER)], xdx
      mov xax, [xax].GVROW.pText
      mov POINTER ptr [xcx], xax
      inc dOld
    .endif
    inc ebx
  .endw
  m2m pOldTexts, [xsi].$Obj(GitView).pTexts, xax
  m2z [xsi].$Obj(GitView).pTexts                        ;Still needed
  invoke GvClear, xsi
  m2z dGitFileCount
  invoke GitFoldersGet, addr cFolders

  mov pCmd, $invoke(GitCmdPtr, pJob, 0)
  mov xdi, xax
  m2m pOut, [xdi].GITCMD.pOut, xax
  mov ecx, [xdi].GITCMD.dOut
  add xax, xcx
  mov pOutEnd, xax

  mov dGroup, 0
  .while dGroup < GVG_COUNT
    m2m pPos, pOut, xax
    m2m pEnd, pOutEnd, xax
    mov dGroupCount, 0
    .while TRUE
      mov xax, pPos
      .break .if xax >= pEnd
      .break .if [xsi].$Obj(GitView).dCount >= GIT_FILES_MAX
      invoke GitField, addr pPos, pEnd, 0
      mov pItem, xax
      add xcx, xax
      mov pItemEnd, xcx
      mov xbx, xax
      movzx eax, BYTE ptr [xbx]
      mov dFields, 0
      .if eax == "1"
        mov dFields, 8
        mov dMark, "M"
        mov dRowGroup, GVG_SOURCE
        .if BYTE ptr [xbx + 2] == "A"
          mov dMark, "A"
          mov dRowGroup, GVG_NEW
        .elseif BYTE ptr [xbx + 3] == "A"               ;"add -N"
          mov dMark, "A"
          mov dRowGroup, GVG_NEW
        .elseif BYTE ptr [xbx + 2] == "D" || BYTE ptr [xbx + 3] == "D"
          mov dMark, "D"
        .endif
      .elseif eax == "u"
        mov dFields, 10
        mov dMark, "U"
        mov dRowGroup, GVG_CONFLICT
      .elseif eax == "?"
        mov dFields, 1
        mov dMark, "?"
        mov dRowGroup, GVG_NEW
      .elseif eax == "2"                                ;Old name in the next entry
        invoke GitField, addr pPos, pEnd, 0
      .endif
      .continue .if dFields == 0
      .while dFields != 0
        invoke GitField, addr pItem, pItemEnd, " "
        dec dFields
      .endw
      mov xax, pItemEnd
      sub xax, pItem
      mov dPath, eax
      .if dRowGroup == GVG_SOURCE
        mov pName, $invoke(GitText, pItem, dPath)
        invoke PathMatchSpec, pName, addr szGitPrograms
        .if eax != FALSE
          mov dRowGroup, GVG_PROGRAM
        .endif
        MemFree pName
      .endif
      mov eax, dRowGroup
      .if eax == dGroup
        .if dGroupCount == 0
          m2m dGroupRow, [xsi].$Obj(GitView).dCount, eax
          invoke GvAdd, xsi, GVR_GROUP
          m2m [xax].GVROW.dGroup, dGroup, ecx
        .endif
        invoke GitFileRow, xsi, pItem, dPath, dGroup, dMark
        .if dMark == "D" && BYTE ptr [xbx + 2] == "D"
          or [xax].GVROW.dState, GVS_UNTRACKED
        .endif
        mov pName, xax
        invoke GitInFolders, [xax].GVROW.pText, addr cFolders
        .if eax != FALSE
          mov xcx, pName
          or [xcx].GVROW.dState, GVS_BLOCKED
        .endif
        inc dGroupCount
        inc dGitFileCount
      .endif
    .endw
    .if dGroupCount != 0
      .if dGroup == GVG_CONFLICT
        c2m pName, $OfsCStr("Conflicts"), xax
      .elseif dGroup == GVG_SOURCE
        c2m pName, $OfsCStr("Source files"), xax
      .elseif dGroup == GVG_PROGRAM
        c2m pName, $OfsCStr("Programs and libraries"), xax
      .else
        c2m pName, $OfsCStr("New files"), xax
      .endif
      invoke GvRow, xsi, dGroupRow
      m2m [xax].GVROW.dNum2, dGroupCount, ecx
      m2m [xax].GVROW.pText, pName, xcx
    .endif
    inc dGroup
  .endw

  ;Numbers of lines
  invoke GitCmdPtr, pJob, 1
  invoke GitParseCounts, xsi, xax, GCM_ROWS
  invoke GitCountFiles, xsi, pCmd

  ;The same files as before are chosen. A file that is taken out of the index can have two rows: the
  ;  removal and the new file. The choice never changes from one to the other.
  mov dIndex, 0
  mov dCursor, 0
  .while TRUE
    mov eax, dIndex
    .break .if eax >= dOld
    add eax, eax
    mov xcx, pOld
    lea xcx, [xcx + sizeof(POINTER)*xax]
    mov xdi, POINTER ptr [xcx]
    mov xbx, POINTER ptr [xcx + sizeof(POINTER)]
    mov dTry, 0
    .while dTry < 2
      invoke GitFindRow, xsi, xdi, dCursor
      .break .if eax == -1
      mov dCursor, eax
      invoke GvRow, xsi, eax
      mov ecx, [xax].GVROW.dState
      and ecx, GVS_UNTRACKED
      .if ecx == ebx
        .if [xax].GVROW.dGroup != GVG_CONFLICT
          or [xax].GVROW.dState, GVS_CHECKED
        .endif
        .break
      .endif
      inc dCursor
      inc dTry
    .endw
    inc dIndex
  .endw
  .if pOldSel != NULL
    invoke GitFindRow, xsi, pOldSel, 0
    mov [xsi].$Obj(GitView).dSel, eax
  .endif
  invoke GvFreeTexts, pOldTexts
  MemFree pOld
  invoke GfRefresh                                      ;The filter stays
  invoke GvChanged, xsi
  OCall xsi::GitView.SetTopRow, dOldTop
  ret
GitParseFiles endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitParseBranches
; Purpose:    Read the branches and the server of the present branch.
; Arguments:  Arg1: -> GITJOB.
; Return:     Nothing.

GitParseBranches proc uses xbx xdi xsi pJob:PGITJOB
  local pPos:POINTER, pEnd:POINTER, pItem:POINTER, pItemEnd:POINTER, dSelect:DWORD, dIndex:DWORD
  local cName[256]:CHR, cUrl[512]:CHR, dHead:DWORD, dFill:DWORD, dLen:DWORD

  mov cGitBranch[0], 0
  mov cGitUpstream[0], 0
  mov cGitRemote[0], 0
  mov cGitRemoteRef[0], 0
  mov cGitUrl[0], 0
  m2z dGitAhead
  m2z dGitBehind

  ;Head lines of the status
  invoke GitCmdPtr, pJob, 0
  mov xdi, xax
  mov xax, [xdi].GITCMD.pOut
  .if xax != NULL
    mov pPos, xax
    mov ecx, [xdi].GITCMD.dOut
    add xax, xcx
    mov pEnd, xax
    .while TRUE
      mov xax, pPos
      .break .if xax >= pEnd
      invoke GitField, addr pPos, pEnd, 0
      .break .if BYTE ptr [xax] != "#"
      mov xbx, xax
      mov dLen, ecx
      .if dLen > 14 && DWORD ptr [xbx + 9] == "daeh"    ;"# branch.head name"
        sub dLen, 14
        invoke GitCopyText, addr cGitBranch, lengthof cGitBranch, addr [xbx + 14], dLen
      .elseif dLen > 12 && WORD ptr [xbx + 9] == "ba"   ;"# branch.ab +1 -2"
        invoke GitNumber, addr [xbx + 13]
        mov dGitAhead, eax
        add xcx, 2
        invoke GitNumber, xcx
        mov dGitBehind, eax
      .endif
    .endw
  .endif

  invoke SendMessage, hGitBranch, CB_GETDROPPEDSTATE, 0, 0
  xor eax, 1
  and eax, 1
  mov dFill, eax                                        ;Not while the list is open
  mov dGitFilling, TRUE
  .if dFill != FALSE
    invoke SendMessage, hGitBranch, CB_RESETCONTENT, 0, 0
  .endif
  mov dSelect, -1
  mov dIndex, 0
  invoke GitCmdPtr, pJob, 2
  mov xdi, xax
  mov xax, [xdi].GITCMD.pOut
  .if xax != NULL
    mov pPos, xax
    mov ecx, [xdi].GITCMD.dOut
    add xax, xcx
    mov pEnd, xax
    .while TRUE
      mov xax, pPos
      .break .if xax >= pEnd
      invoke GitField, addr pPos, pEnd, 10
      .continue .if ecx == 0
      mov pItem, xax
      add xcx, xax
      mov pItemEnd, xcx
      invoke GitField, addr pItem, pItemEnd, 9
      mov dHead, FALSE
      .if BYTE ptr [xax] == "*"
        mov dHead, TRUE
      .endif
      invoke GitField, addr pItem, pItemEnd, 9
      invoke GitCopyField, addr cName, lengthof cName
      .if dHead != FALSE
        m2m dSelect, dIndex, eax
        invoke StrCopy, addr cGitBranch, addr cName
        invoke GitField, addr pItem, pItemEnd, 9
        invoke GitCopyField, addr cGitUpstream, lengthof cGitUpstream
        invoke GitField, addr pItem, pItemEnd, 9
        invoke GitCopyField, addr cGitRemote, lengthof cGitRemote
        invoke GitField, addr pItem, pItemEnd, 9
        invoke GitCopyField, addr cGitRemoteRef, lengthof cGitRemoteRef
      .endif
      .if dFill != FALSE
        invoke SendMessage, hGitBranch, CB_ADDSTRING, 0, addr cName
      .endif
      inc dIndex
    .endw
  .endif
  .if dFill != FALSE
    .if dSelect == -1 && cGitBranch[0] != 0             ;No commit yet or no branch
      invoke SendMessage, hGitBranch, CB_ADDSTRING, 0, addr cGitBranch
      m2m dSelect, dIndex, eax
    .endif
    invoke SendMessage, hGitBranch, CB_ADDSTRING, 0, $OfsCStr("New branch...")
    invoke SendMessage, hGitBranch, CB_SETCURSEL, dSelect, 0
  .endif
  mov dGitFilling, FALSE

  ;Server: "name<tab>url (fetch)"
  invoke GitCmdPtr, pJob, 3
  mov xdi, xax
  mov xax, [xdi].GITCMD.pOut
  .if xax != NULL
    mov pPos, xax
    mov ecx, [xdi].GITCMD.dOut
    add xax, xcx
    mov pEnd, xax
    .while TRUE
      mov xax, pPos
      .break .if xax >= pEnd
      invoke GitField, addr pPos, pEnd, 10
      .continue .if ecx == 0
      mov pItem, xax
      add xcx, xax
      mov pItemEnd, xcx
      invoke GitField, addr pItem, pItemEnd, 9
      invoke GitCopyField, addr cName, lengthof cName
      invoke GitField, addr pItem, pItemEnd, " "
      invoke GitCopyField, addr cUrl, lengthof cUrl
      .if cGitRemote[0] == 0                            ;Without a counterpart: the first server
        invoke StrCCopy, addr cGitRemote, addr cName, lengthof cGitRemote - 1
      .endif
      invoke StrCompW, addr cGitRemote, addr cName
      .if eax == 0
        invoke StrCopy, addr cGitUrl, addr cUrl
        .break
      .endif
    .endw
  .endif
  ret
GitParseBranches endp

; ==================================================================================================
;    Commit
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  GitRowGone
; Purpose:    Find out if Git does not track a file any more that is still on the disk.
; Arguments:  Arg1: -> GVROW.
; Return:     eax = TRUE or FALSE.

GitRowGone proc uses xbx pRow:PGVROW
  local cPath[ADE_PATH_CHARS]:CHR

  mov xbx, pRow
  xor eax, eax
  .if [xbx].GVROW.dState & GVS_UNTRACKED
    invoke GitFullPath, addr cPath, [xbx].GVROW.pText
    invoke PathFileExists, addr cPath
    .if eax != FALSE
      mov eax, TRUE
    .endif
  .endif
  ret
GitRowGone endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitDirGet
; Purpose:    Get the folder where git keeps the data of the repository.
; Arguments:  Arg1: -> Buffer (ADE_PATH_CHARS).
; Return:     eax = TRUE if succeeded, otherwise FALSE.

GitDirGet proc uses xbx xdi xsi pBuffer:PSTRING
  local cLine[ADE_PATH_CHARS]:CHR, bText[3*ADE_PATH_CHARS]:BYTE, dDone:DWORD

  mov xbx, pBuffer
  invoke GitFullPath, xbx, $OfsCStr(".git")
  invoke GetFileAttributes, xbx
  .if eax == INVALID_FILE_ATTRIBUTES
    xor eax, eax
    ret
  .endif
  .if eax & FILE_ATTRIBUTE_DIRECTORY
    mov eax, TRUE
    ret
  .endif

  ;Worktree or submodule: a file with the line "gitdir: folder"
  mov dDone, 0
  invoke CreateFile, xbx, GENERIC_READ, FILE_SHARE_READ or FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, 0
  .if xax == INVALID_HANDLE_VALUE
    xor eax, eax
    ret
  .endif
  mov xdi, xax
  invoke ReadFile, xdi, addr bText, sizeof(bText) - 1, addr dDone, NULL
  invoke CloseHandle, xdi
  .if dDone <= 8                                        ;Length of "gitdir: "
    xor eax, eax
    ret
  .endif
  mov xsi, $invoke(GitText, addr bText, dDone)
  invoke StrCCopy, addr cLine, addr [xsi + 8*sizeof(CHR)], ADE_PATH_CHARS - 1
  MemFree xsi
  lea xcx, cLine
  .while CHR ptr [xcx] != 0
    .if CHR ptr [xcx] == 13 || CHR ptr [xcx] == 10
      mov CHR ptr [xcx], 0
      .break
    .endif
    add xcx, sizeof(CHR)
  .endw
  invoke GitSlashes, addr cLine, "/", "\"
  invoke PathIsRelative, addr cLine
  .if eax != FALSE
    invoke GitFullPath, xbx, addr cLine
  .else
    invoke StrCCopy, xbx, addr cLine, ADE_PATH_CHARS - 1
  .endif
  mov eax, TRUE
  ret
GitDirGet endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitIndexCopy
; Purpose:    Prepare a job that works with a copy of the index (GCF_INDEX).
; Arguments:  Arg1: -> GITJOB.
; Return:     eax = TRUE if succeeded, otherwise FALSE and a message was shown.
; Note:       A merge that is not finished must be committed as a whole. "commit --only" refuses it
;             by itself, the commit with a copy of the index does not.

GitIndexCopy proc uses xbx xdi xsi pJob:PGITJOB
  local cDir[ADE_PATH_CHARS]:CHR, cFile[ADE_PATH_CHARS]:CHR, cName[64]:CHR, dChars:DWORD, dTick:DWORD, dProc:DWORD

  mov xbx, pJob
  invoke GitDirGet, addr cDir
  .if eax != FALSE
    invoke StrCCopy, addr cFile, addr cDir, ADE_PATH_CHARS - 64
    invoke StrCat, addr cFile, $OfsCStr("\MERGE_HEAD")
    invoke PathFileExists, addr cFile
    mov esi, eax
    invoke StrCCopy, addr cFile, addr cDir, ADE_PATH_CHARS - 64
    invoke StrCat, addr cFile, $OfsCStr("\CHERRY_PICK_HEAD")
    invoke PathFileExists, addr cFile
    or esi, eax
    invoke GvRowAll, pGitList, 0                        ;The conflicts are the first group
    .if xax != NULL && [xax].GVROW.dGroup == GVG_CONFLICT
      inc esi
    .endif
    .if esi != 0
      invoke GitBox, $OfsCStr("Nothing was committed"), \
                     $OfsCStr("A merge is not finished yet. A file that Git no longer tracks can be committed after it."), \
                     NULL, MB_OK or MB_ICONWARNING
      xor eax, eax
      ret
    .endif

    mov dTick, $32($invoke(GetTickCount))
    mov dProc, $32($invoke(GetCurrentProcessId))
    invoke wsprintf, addr cName, $OfsCStr("\ADE_index_%u_%u"), dProc, dTick
    invoke StrCCopy, addr cFile, addr cDir, ADE_PATH_CHARS - 64
    invoke StrCat, addr cFile, $OfsCStr("\index")
    lea xdi, [xbx].GITJOB.cFile4
    invoke StrCCopy, xdi, addr cDir, ADE_PATH_CHARS - 64
    invoke StrCat, xdi, addr cName
    invoke CopyFile, addr cFile, xdi, TRUE
    .if eax != FALSE
      ;Environment: GIT_INDEX_FILE first, then the usual one
      invoke GitEnvBuild
      mov xcx, pGitEnv
      xor edx, edx
      .while CHRW ptr [xcx] != 0 || CHRW ptr [xcx + sizeof(CHRW)] != 0
        add xcx, sizeof(CHRW)
        inc edx
      .endw
      add edx, 2                                        ;Both zeros
      mov dChars, edx
      lea eax, [2*edx + 2*(ADE_PATH_CHARS + 32)]
      MemAlloc eax, MEM_INIT_ZERO
      mov [xbx].GITJOB.pEnv, xax
      mov xsi, xax
      invoke StrCopy, xsi, $OfsCStr("GIT_INDEX_FILE=")
      invoke StrCat, xsi, xdi
      invoke StrLength, xsi
      inc eax
      lea xcx, [xsi + sizeof(CHRW)*xax]
      shl dChars, 1                                     ;Bytes
      invoke MemClone, xcx, pGitEnv, dChars
      mov eax, TRUE
      ret
    .endif
    mov [xbx].GITJOB.cFile4[0], 0
  .endif
  invoke GitBox, $OfsCStr("Nothing was committed"), $OfsCStr("The index of the repository can't be read."), \
                 NULL, MB_OK or MB_ICONERROR
  xor eax, eax
  ret
GitIndexCopy endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitListFile
; Purpose:    Write the chosen files into a temporary file for git.
; Arguments:  Arg1: -> Buffer for the file name.
;             Arg2: GLF_xxx.
; Return:     eax = Number of files or -1 = error.

GLF_ALL             equ   0
GLF_NEW             equ   1                             ;Only new files
GLF_GONE            equ   2                             ;Only files that Git does not track any more
GLF_OTHERS          equ   3                             ;All but those

GitListFile proc uses xbx xdi xsi pName:PSTRING, dWhich:DWORD
  local pBuffer:POINTER, dSize:DWORD, dUsed:DWORD, dCount:DWORD, pBytes:POINTER, dBytes:DWORD, dRow:DWORD

  ;Size
  mov dSize, 16
  mov dRow, 0
  .while TRUE
    invoke GvRowAll, pGitList, dRow
    .break .if xax == NULL
    .if [xax].GVROW.dType == GVR_FILE
      invoke StrLengthW, [xax].GVROW.pText
      lea eax, [eax + 2*eax + 1]
      add dSize, eax
    .endif
    inc dRow
  .endw
  MemAlloc dSize
  mov pBuffer, xax
  mov dUsed, 0
  mov dCount, 0
  mov dRow, 0
  .while TRUE
    invoke GvRowAll, pGitList, dRow
    .break .if xax == NULL
    mov xbx, xax
    xor edi, edi
    .if [xbx].GVROW.dType == GVR_FILE && ([xbx].GVROW.dState & GVS_CHECKED)
      inc edi
      .if dWhich == GLF_NEW
        .if [xbx].GVROW.dMark != "?"
          xor edi, edi
        .endif
      .elseif dWhich != GLF_ALL
        invoke GitRowGone, xbx
        .if dWhich == GLF_OTHERS
          xor eax, TRUE
        .endif
        mov edi, eax
      .endif
    .endif
    .if edi != 0
      mov pBytes, $invoke(GitUtf8, [xbx].GVROW.pText, addr dBytes)
      mov xcx, xax
      .while BYTE ptr [xcx] != 0
        .if BYTE ptr [xcx] == "\"
          mov BYTE ptr [xcx], "/"
        .endif
        inc xcx
      .endw
      inc dBytes                                        ;With the zero
      mov eax, dUsed
      mov xsi, pBuffer
      add xsi, xax
      invoke MemClone, xsi, pBytes, dBytes
      mov eax, dBytes
      add dUsed, eax
      inc dCount
      MemFree pBytes
    .endif
    inc dRow
  .endw
  .if dCount != 0
    invoke GitTempFile, pName, pBuffer, dUsed
    .if eax == FALSE
      mov dCount, -1
    .endif
  .endif
  MemFree pBuffer
  mov eax, dCount
  ret
GitListFile endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitCommitFiles
; Purpose:    Commit the chosen files.
; Arguments:  None.
; Return:     Nothing.

GitCommitFiles proc uses xbx xdi xsi
  local cPath[ADE_PATH_CHARS]:CHR, pMsg:POINTER, pBytes:POINTER, dBytes:DWORD, dRow:DWORD, dAsked:DWORD
  local dNew:DWORD, dOk:DWORD, dChars:DWORD, dGone:DWORD, dOthers:DWORD

  invoke GitReady
  .if eax == FALSE || dGitChecked == 0
    ret
  .endif

  ;Message
  invoke GetWindowTextLength, hGitMsg
  add eax, 2
  mov dChars, eax
  add eax, eax
  MemAlloc eax, MEM_INIT_ZERO
  mov pMsg, xax
  invoke GetWindowText, hGitMsg, pMsg, dChars
  mov xcx, pMsg
  .while CHR ptr [xcx] == " " || CHR ptr [xcx] == 13 || CHR ptr [xcx] == 10 || CHR ptr [xcx] == 9
    add xcx, sizeof(CHR)
  .endw
  .if CHR ptr [xcx] == 0
    MemFree pMsg
    invoke GitBox, $OfsCStr("The message is missing"), \
                   $OfsCStr("Write in a few words what you changed. It is shown in the history."), NULL, MB_OK or MB_ICONINFORMATION
    invoke SetFocus, hGitMsg
    ret
  .endif

  ;Unsaved and blocked files
  mov dOk, TRUE
  mov dAsked, FALSE
  mov dRow, 0
  xor esi, esi                                          ;-> First blocked file
  .while dOk != FALSE
    invoke GvRowAll, pGitList, dRow                     ;Also the files that the filter hides
    .break .if xax == NULL
    mov xbx, xax
    .if [xbx].GVROW.dType == GVR_FILE && ([xbx].GVROW.dState & GVS_CHECKED)
      .if xsi == NULL
        invoke GitIsBlocked, [xbx].GVROW.pText
        .if eax != FALSE
          mov xsi, [xbx].GVROW.pText
        .endif
      .endif
      invoke GitFullPath, addr cPath, [xbx].GVROW.pText
      OCall $ObjTmpl(Application)::Application.FindEditorByFileName, addr cPath
      .if xcx != 0
        mov xdi, xax
        .ifBitSet [xdi].$Obj(Editor).dFlags, EDF_DIRTY
          .if dAsked == FALSE
            mov dAsked, TRUE
            invoke GitBox, $OfsCStr("A chosen file is not saved yet"), \
                           $OfsCStr("Git takes the files from the disk. Save the chosen files first?"), \
                           $OfsCStr("Save and commit|Cancel"), MB_OKCANCEL or MB_ICONWARNING
            .if eax != IDOK
              mov dOk, FALSE
            .endif
          .endif
          .if dOk != FALSE
            OCall xdi::Editor.SaveTo, [xdi].$Obj(Editor).pFullFileName
            .ifBitSet [xdi].$Obj(Editor).dFlags, EDF_DIRTY
              mov dOk, FALSE                            ;It has shown its own message
            .endif
          .endif
        .endif
      .endif
    .endif
    inc dRow
  .endw
  .if dOk != FALSE && xsi != NULL
    invoke StrCopy, addr cGitText, $OfsCStr("This file is in a folder that never goes to GitHub:", 13, 10)
    invoke StrCCat, addr cGitText, xsi, 1000
    invoke StrCat, addr cGitText, $OfsCStr(13, 10, 13, 10, "The commit itself stays on this PC, but the branch can't be pushed any more while it contains this file.")
    invoke GitBox, $OfsCStr("Blocked folder"), addr cGitText, $OfsCStr("Commit anyway|Cancel"), \
                   MB_OKCANCEL or MB_ICONWARNING or MB_DEFBUTTON2
    .if eax != IDOK
      mov dOk, FALSE
    .endif
  .endif

  .if dOk != FALSE
    mov xbx, $invoke(GitJobNew, GJ_COMMIT, addr cGitRoot)
    mov pBytes, $invoke(GitUtf8, pMsg, addr dBytes)
    invoke GitTempFile, addr [xbx].GITJOB.cFile1, pBytes, dBytes
    mov dOk, eax
    MemFree pBytes
    mov dNew, 0
    mov dOthers, 0
    mov dGone, $32($invoke(GitListFile, addr [xbx].GITJOB.cFile3, GLF_GONE))
    .if SDWORD ptr eax < 0
      mov dOk, FALSE
    .elseif eax == 0
      invoke GitListFile, addr [xbx].GITJOB.cFile2, GLF_ALL
      .if SDWORD ptr eax <= 0
        mov dOk, FALSE
      .endif
      mov dNew, $32($invoke(GitListFile, addr [xbx].GITJOB.cFile3, GLF_NEW))
      .if SDWORD ptr eax < 0
        mov dOk, FALSE
      .endif
    .else
      mov dOthers, $32($invoke(GitListFile, addr [xbx].GITJOB.cFile2, GLF_OTHERS))
      .if SDWORD ptr eax < 0
        mov dOk, FALSE
      .endif
    .endif
    .if dOk == FALSE
      invoke GitJobFree, xbx
      invoke GitBox, $OfsCStr("Nothing was committed"), $OfsCStr("The temporary files for Git can't be written."), \
                     NULL, MB_OK or MB_ICONERROR
    .elseif dGone != 0
      invoke GitIndexCopy, xbx
      .if eax == FALSE
        invoke GitJobFree, xbx
      .else
        ;The copy of the index becomes the last commit with the chosen files
        invoke GitCmdNew, xbx, GCF_INDEX, $OfsCStr("read-tree --reset HEAD")
        .if dOthers != 0
          invoke GitCmdNew, xbx, GCF_INDEX, $OfsCStr("--literal-pathspecs add -A --pathspec-file-nul --pathspec-from-file")
          invoke GitCmdArg, xbx, addr [xbx].GITJOB.cFile2
        .endif
        invoke GitCmdNew, xbx, GCF_INDEX, $OfsCStr("--literal-pathspecs rm --cached -q --pathspec-file-nul --pathspec-from-file")
        invoke GitCmdArg, xbx, addr [xbx].GITJOB.cFile3
        invoke GitCmdNew, xbx, GCF_INDEX, $OfsCStr("commit -F")
        invoke GitCmdArg, xbx, addr [xbx].GITJOB.cFile1
        .if dOthers != 0                                ;The real index gets the same files
          invoke GitCmdNew, xbx, GCF_GOON, $OfsCStr("--literal-pathspecs reset -q --pathspec-file-nul --pathspec-from-file")
          invoke GitCmdArg, xbx, addr [xbx].GITJOB.cFile2
        .endif
        invoke GitJobStart, xbx
        invoke GitButtons
      .endif
    .else
      .if dNew != 0
        invoke GitCmdNew, xbx, 0, $OfsCStr("--literal-pathspecs add -N --pathspec-file-nul --pathspec-from-file")
        invoke GitCmdArg, xbx, addr [xbx].GITJOB.cFile3
      .endif
      invoke GitCmdNew, xbx, 0, $OfsCStr("--literal-pathspecs commit --only --pathspec-file-nul --pathspec-from-file")
      invoke GitCmdArg, xbx, addr [xbx].GITJOB.cFile2
      invoke GitCmdAdd, xbx, $OfsCStr(" -F")
      invoke GitCmdArg, xbx, addr [xbx].GITJOB.cFile1
      .if dNew != 0
        invoke GitCmdNew, xbx, GCF_UNDO, $OfsCStr("--literal-pathspecs reset -q --pathspec-file-nul --pathspec-from-file")
        invoke GitCmdArg, xbx, addr [xbx].GITJOB.cFile3
      .endif
      invoke GitJobStart, xbx
      invoke GitButtons
    .endif
  .endif
  MemFree pMsg
  ret
GitCommitFiles endp

; ==================================================================================================
;    Fetch, pull, push, branches
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  GitFetch
; Purpose:    Get the new commits of the server.
; Arguments:  Arg1: TRUE = put them into the files afterwards (pull).
; Return:     Nothing.

GitFetch proc uses xbx dPull:DWORD
  invoke GitReady
  .if eax != FALSE
    .if cGitRemote[0] == 0
      invoke GitBox, $OfsCStr("No server"), $OfsCStr("This repository is not connected to GitHub."), NULL, MB_OK or MB_ICONINFORMATION
      ret
    .endif
    .if dPull != FALSE
      .if cGitUpstream[0] == 0
        invoke GitBox, $OfsCStr("Nothing to pull"), \
                       $OfsCStr("This branch exists only on this PC. Push it first."), NULL, MB_OK or MB_ICONINFORMATION
        ret
      .endif
      invoke GitSaveEditors, $OfsCStr("Pull changes files on the disk")
      .if eax == FALSE
        ret
      .endif
    .endif
    mov xbx, $invoke(GitJobNew, GJ_FETCH, addr cGitRoot)
    m2m [xbx].GITJOB.dParam, dPull, eax
    invoke GitCmdNew, xbx, 0, $OfsCStr("fetch --no-recurse-submodules")
    invoke GitCmdArg, xbx, addr cGitRemote
    .if cGitUpstream[0] != 0
      invoke GitCmdNew, xbx, 0, $OfsCStr("rev-list --left-right --count HEAD...@{upstream}")
    .endif
    invoke GitJobStart, xbx
    invoke GitButtons
  .endif
  ret
GitFetch endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitFetched
; Purpose:    Second part of pull: put the new commits into the files.
; Arguments:  Arg1: -> GITJOB (GJ_FETCH).
; Return:     Nothing.

GitFetched proc uses xbx xdi pJob:PGITJOB
  local dAhead:DWORD, dBehind:DWORD

  invoke GitCmdPtr, pJob, 1
  mov xdi, [xax].GITCMD.pOut
  .if xdi != NULL
    invoke GitNumber, xdi
    mov dAhead, eax
    inc xcx                                             ;Tab
    invoke GitNumber, xcx
    mov dBehind, eax
    .if eax == 0
      invoke GitBox, $OfsCStr("Up to date"), $OfsCStr("GitHub has no newer commits for this branch."), NULL, \
                     MB_OK or MB_ICONINFORMATION
    .else
      mov xbx, $invoke(GitJobNew, GJ_PULL, addr cGitRoot)
      .if dAhead == 0
        invoke GitCmdNew, xbx, 0, $OfsCStr("merge --ff-only @{upstream}")
      .else
        invoke wsprintf, addr cGitText, $OfsCStr("You have %u commits that are not on GitHub, and GitHub has %u that you don't have. Both are joined with a merge commit. If the same lines were changed, nothing happens and your files stay as they are."), dAhead, dBehind
        invoke GitBox, $OfsCStr("Join both sides?"), addr cGitText, $OfsCStr("Merge|Cancel"), MB_OKCANCEL or MB_ICONQUESTION
        .if eax != IDOK
          invoke GitJobFree, xbx
          ret
        .endif
        invoke GitCmdNew, xbx, 0, $OfsCStr("merge --no-edit @{upstream}")
        invoke GitCmdNew, xbx, GCF_UNDO, $OfsCStr("merge --abort")
      .endif
      invoke GitJobStart, xbx
    .endif
  .endif
  ret
GitFetched endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitPushCheck
; Purpose:    First part of push: find the new commits and all files in them.
; Arguments:  None.
; Return:     Nothing.

GitPushCheck proc uses xbx
  invoke GitReady
  .if eax != FALSE
    .if cGitRemote[0] == 0
      invoke GitBox, $OfsCStr("No server"), $OfsCStr("This repository is not connected to GitHub."), NULL, MB_OK or MB_ICONINFORMATION
      ret
    .endif
    .if cGitBranch[0] == 0 || cGitBranch[0] == "("
      invoke GitBox, $OfsCStr("No branch"), $OfsCStr("Switch to a branch first."), NULL, MB_OK or MB_ICONINFORMATION
      ret
    .endif
    mov xbx, $invoke(GitJobNew, GJ_PUSHCHECK, addr cGitRoot)
    invoke StrCCopy, addr [xbx].GITJOB.cPath, addr cGitBranch, 255
    invoke GitCmdNew, xbx, 0, $OfsCStr("rev-parse HEAD")
    .if cGitUpstream[0] != 0
      mov [xbx].GITJOB.dParam, TRUE
      invoke GitCmdNew, xbx, 0, $OfsCStr("log --format=%h%x20%x20%s @{upstream}..HEAD")
      invoke GitCmdNew, xbx, 0, $OfsCStr("log -m --name-only -z --no-renames --diff-filter=d --format= @{upstream}..HEAD")
      invoke GitCmdNew, xbx, 0, $OfsCStr("diff --name-only -z --no-renames --diff-filter=d @{upstream} HEAD")
    .else
      invoke GitCmdNew, xbx, 0, $OfsCStr("log --format=%h%x20%x20%s HEAD --not --remotes")
      invoke GitCmdNew, xbx, 0, $OfsCStr("log -m --root --name-only -z --no-renames --diff-filter=d --format= HEAD --not --remotes")
      invoke GitCmdNew, xbx, 0, $OfsCStr("ls-tree -r --name-only -z HEAD")
    .endif
    invoke GitJobStart, xbx
    invoke GitButtons
  .endif
  ret
GitPushCheck endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitPushAsk
; Purpose:    Second part of push: check the files, show the commits and send them.
; Arguments:  Arg1: -> GITJOB (GJ_PUSHCHECK).
; Return:     Nothing.

GitPushAsk proc uses xbx xdi xsi pJob:PGITJOB
  local pPos:POINTER, pEnd:POINTER, dFiles:DWORD, dBlocked:DWORD, dCommits:DWORD, dCmd:DWORD
  local cList[2048]:CHR
  local cPath[ADE_PATH_CHARS]:CHR, cLine[200]:CHR, cHash[72]:CHR, cSpec[512]:CHR, pField:POINTER, dField:DWORD

  mov dFiles, 0
  mov dBlocked, 0
  mov cGitText[0], 0
  mov dCmd, 2
  .while dCmd < 4
    invoke GitCmdPtr, pJob, dCmd
    mov xdi, xax
    mov xax, [xdi].GITCMD.pOut
    .if xax != NULL
      mov pPos, xax
      mov ecx, [xdi].GITCMD.dOut
      add xax, xcx
      mov pEnd, xax
      .while TRUE
        mov xax, pPos
        .break .if xax >= pEnd
        invoke GitField, addr pPos, pEnd, 0
        mov pField, xax
        mov dField, ecx
        .while dField != 0
          mov xax, pField
          .break .if BYTE ptr [xax] != 10
          inc pField
          dec dField
        .endw
        .continue .if dField == 0
        .if dCmd == 3
          inc dFiles
        .endif
        invoke GitCopyText, addr cPath, lengthof cPath, pField, dField
        invoke GitIsBlocked, addr cPath
        .if eax != FALSE
          .if dBlocked < 8
            invoke StrStrIW, addr cGitText, addr cPath
            .if xax == NULL
              invoke StrCCat, addr cGitText, addr cPath, 3000
              invoke StrCat, addr cGitText, $OfsCStr(13, 10)
              inc dBlocked
            .endif
          .endif
        .endif
      .endw
    .endif
    inc dCmd
  .endw
  .if dBlocked != 0
    invoke StrCat, addr cGitText, $OfsCStr(13, 10, "Nothing was sent. These files are in the new commits, and their folder never goes to GitHub (File, Setup, tab GitHub).")
    invoke GitBox, $OfsCStr("Push stopped: blocked folder"), addr cGitText, NULL, MB_OK or MB_ICONERROR
    ret
  .endif

  ;Commits
  mov dCommits, 0
  mov cGitText[0], 0
  invoke GitCmdPtr, pJob, 1
  mov xdi, xax
  mov xax, [xdi].GITCMD.pOut
  .if xax != NULL
    mov pPos, xax
    mov ecx, [xdi].GITCMD.dOut
    add xax, xcx
    mov pEnd, xax
    .while TRUE
      mov xax, pPos
      .break .if xax >= pEnd
      invoke GitField, addr pPos, pEnd, 10
      .continue .if ecx == 0
      inc dCommits
      .if dCommits <= 12
        invoke GitCopyField, addr cLine, 100
        invoke StrCat, addr cGitText, addr cLine
        invoke StrCat, addr cGitText, $OfsCStr(13, 10)
      .endif
    .endw
  .endif
  mov xsi, pJob
  .if dCommits == 0 && [xsi].GITJOB.dParam != FALSE
    invoke GitBox, $OfsCStr("Nothing to push"), $OfsCStr("All commits of this branch are already on GitHub."), NULL, \
                   MB_OK or MB_ICONINFORMATION
    ret
  .endif
  .if dCommits > 12
    mov eax, dCommits
    sub eax, 12
    invoke wsprintf, addr cLine, $OfsCStr("and %u more", 13, 10), eax
    invoke StrCat, addr cGitText, addr cLine
  .endif
  invoke wsprintf, addr cLine, $OfsCStr(13, 10, "Check passed: %u files, none from a blocked folder.", 13, 10, "Blocked folders:", 13, 10, "   "), dFiles
  invoke StrCat, addr cGitText, addr cLine
  invoke StrLength, addr cGitText
  lea xbx, cGitText
  lea xbx, [xbx + sizeof(CHR)*xax]
  invoke GetPrivateProfileString, addr szGitSection, $OfsCStr("Blocked"), addr szGitBlockedDef, \
                                  addr cList, lengthof cList, $ObjTmpl(Application).pIniFile
  .if cList[0] == 0
    invoke StrCopy, addr cList, $OfsCStr("(none)")
  .endif
  invoke GitSlashes, addr cList, "/", "\"
  lea xcx, cList
  .while CHR ptr [xcx] != 0                             ;One folder per line
    mov ax, CHR ptr [xcx]
    .if ax == "|"
      mov CHR ptr [xbx], 13
      mov CHR ptr [xbx + sizeof(CHR)], 10
      mov CHR ptr [xbx + 2*sizeof(CHR)], " "
      mov CHR ptr [xbx + 3*sizeof(CHR)], " "
      add xbx, 4*sizeof(CHR)
      mov ax, " "
    .endif
    mov CHR ptr [xbx], ax
    add xbx, sizeof(CHR)
    add xcx, sizeof(CHR)
  .endw
  mov CHR ptr [xbx], 0

  .if dCommits == 1
    invoke wsprintf, addr cPath, $OfsCStr("Push 1 commit of %s to %s?"), addr [xsi].GITJOB.cPath, addr cGitRemote
  .else
    invoke wsprintf, addr cPath, $OfsCStr("Push %u commits of %s to %s?"), dCommits, addr [xsi].GITJOB.cPath, addr cGitRemote
  .endif
  invoke GitBox, addr cPath, addr cGitText, $OfsCStr("Push|Cancel"), MB_OKCANCEL or MB_ICONQUESTION
  .if eax == IDOK
    ;Exactly the checked commit is sent
    invoke GitCmdPtr, pJob, 0
    invoke GitCopyText, addr cHash, 65, [xax].GITCMD.pOut, [xax].GITCMD.dOut
    lea xcx, cHash
    .while CHR ptr [xcx] > " "
      add xcx, sizeof(CHR)
    .endw
    mov CHR ptr [xcx], 0
    mov xbx, $invoke(GitJobNew, GJ_PUSH, addr cGitRoot)
    invoke GitCmdNew, xbx, 0, $OfsCStr("push")
    invoke GitCmdArg, xbx, addr cGitRemote
    invoke StrCopy, addr cSpec, addr cHash
    .if [xsi].GITJOB.dParam != FALSE && cGitRemoteRef[0] != 0
      invoke StrCat, addr cSpec, $OfsCStr(":")
      invoke StrCat, addr cSpec, addr cGitRemoteRef
      invoke GitCmdArg, xbx, addr cSpec
    .else
      invoke StrCat, addr cSpec, $OfsCStr(":refs/heads/")
      invoke StrCat, addr cSpec, addr [xsi].GITJOB.cPath
      invoke GitCmdArg, xbx, addr cSpec
      invoke StrCopy, addr cSpec, addr cGitRemote
      invoke StrCat, addr cSpec, $OfsCStr("/")
      invoke StrCat, addr cSpec, addr [xsi].GITJOB.cPath
      invoke GitCmdNew, xbx, GCF_GOON, $OfsCStr("branch -u")
      invoke GitCmdArg, xbx, addr cSpec
    .endif
    invoke GitJobStart, xbx
  .endif
  ret
GitPushAsk endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitAction
; Purpose:    Start a job that changes the repository.
; Arguments:  Arg1: -> First line of the error message.
;             Arg2: -> Command line.
;             Arg3: -> Argument or NULL.
;             Arg4: -> Second argument or NULL.
;             Arg5: -> Command line if it fails or NULL.
; Return:     Nothing.

GitAction proc uses xbx pHead:PSTRING, pLine:PSTRING, pArg1:PSTRING, pArg2:PSTRING, pUndo:PSTRING
  mov xbx, $invoke(GitJobNew, GJ_ACTION, addr cGitRoot)
  invoke StrCCopy, addr [xbx].GITJOB.cPath, pHead, 250
  invoke GitCmdNew, xbx, 0, pLine
  .if pArg1 != NULL
    invoke GitCmdArg, xbx, pArg1
  .endif
  .if pArg2 != NULL
    invoke GitCmdArg, xbx, pArg2
  .endif
  .if pUndo != NULL
    invoke GitCmdNew, xbx, GCF_UNDO, pUndo
  .endif
  invoke GitJobStart, xbx
  invoke GitButtons
  ret
GitAction endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitInput
; Purpose:    Ask for a text.
; Arguments:  Arg1: -> Message (ANSI).
;             Arg2: -> Caption (ANSI).
;             Arg3: -> Buffer with the first text, receives the new one.
;             Arg4: Size of the buffer in characters.
; Return:     eax = TRUE or FALSE = canceled.

GitInput proc uses xbx pMessage:PSTRINGA, pCaption:PSTRINGA, pBuffer:PSTRING, dChars:DWORD
  local InpDlg:$Obj(SimpleInputDialog), cPreset[2048]:CHRA

  xor ebx, ebx
  New InpDlg::SimpleInputDialog
  OCall InpDlg::SimpleInputDialog.Init, addr $ObjTmpl(Application), $ObjTmpl(Application).hWnd, pMessage, pCaption
  mov xcx, pBuffer
  .if CHR ptr [xcx] != 0
    mov cPreset[0], 0
    invoke WideCharToMultiByte, CP_ACP, 0, pBuffer, -1, addr cPreset, lengthof cPreset, NULL, NULL
    mov InpDlg.pDefault, $invoke(StrNewA, addr cPreset)
  .endif
  OCall InpDlg::SimpleInputDialog.Show
  .if eax != IDCANCEL && InpDlg.pResult != NULL
    invoke MultiByteToWideChar, CP_ACP, 0, InpDlg.pResult, -1, pBuffer, dChars
    .if eax != 0
      inc ebx
    .endif
  .endif
  OCall InpDlg::SimpleInputDialog.Done
  mov eax, ebx
  ret
GitInput endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitNewBranch
; Purpose:    Create a branch.
; Arguments:  Arg1: -> Hash where it begins or NULL = present commit, switch to it.
; Return:     Nothing.

GitNewBranch proc uses xbx pHash:PSTRING
  local cName[200]:CHR

  invoke GitReady
  .if eax != FALSE
    mov cName[0], 0
    .if pHash == NULL
      invoke GitInput, $OfsCStrA("Name of the new branch (ADE switches to it):"), $OfsCStrA("New branch"), addr cName, lengthof cName
    .else
      invoke GitInput, $OfsCStrA("Name of the new branch (it begins at this commit):"), $OfsCStrA("New branch"), addr cName, lengthof cName
    .endif
    .if eax != FALSE && cName[0] != 0
      invoke GitSlashes, addr cName, " ", "-"
      .if cName[0] == "-"                               ;It would be an option
        invoke MessageBeep, MB_ICONWARNING
      .elseif pHash == NULL
        invoke GitAction, $OfsCStr("The branch was not created"), $OfsCStr("switch -c"), addr cName, NULL, NULL
        ret
      .else
        invoke GitAction, $OfsCStr("The branch was not created"), $OfsCStr("branch"), addr cName, pHash, NULL
        ret
      .endif
    .endif
  .endif
  invoke GitRefresh                                     ;The list shows the present branch again
  ret
GitNewBranch endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitBranchSelected
; Purpose:    A branch was chosen in the list.
; Arguments:  None.
; Return:     Nothing.

GitBranchSelected proc
  local cName[256]:CHR, dIndex:DWORD, dCount:DWORD

  mov dIndex, $32($invoke(SendMessage, hGitBranch, CB_GETCURSEL, 0, 0))
  mov dCount, $32($invoke(SendMessage, hGitBranch, CB_GETCOUNT, 0, 0))
  mov eax, dIndex
  inc eax
  .if eax == dCount
    invoke GitNewBranch, NULL
    ret
  .endif
  mov cName[0], 0
  .if dIndex != -1
    invoke SendMessage, hGitBranch, CB_GETLBTEXTLEN, dIndex, 0
    .if eax < lengthof cName
      invoke SendMessage, hGitBranch, CB_GETLBTEXT, dIndex, addr cName
    .endif
  .endif
  invoke StrCompW, addr cName, addr cGitBranch
  .if eax != 0 && cName[0] != 0
    invoke GitReady
    .if eax != FALSE
      invoke StrCopy, addr cGitText, $OfsCStr("The files in the folder become those of the branch ")
      invoke StrCat, addr cGitText, addr cName
      invoke StrCat, addr cGitText, $OfsCStr(". Changes that are not committed stay. If they don't fit, Git refuses and nothing happens.")
      invoke GitBox, $OfsCStr("Switch the branch?"), addr cGitText, $OfsCStr("Switch|Cancel"), MB_OKCANCEL or MB_ICONQUESTION
      .if eax == IDOK
        invoke GitSaveEditors, $OfsCStr("Switching changes files on the disk")
        .if eax != FALSE
          invoke GitAction, $OfsCStr("The branch was not switched"), $OfsCStr("switch"), addr cName, NULL, NULL
          ret
        .endif
      .endif
    .endif
    invoke GitRefresh
  .endif
  ret
GitBranchSelected endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitBlockedEdit
; Purpose:    Change the list of the blocked folders: setup dialog, tab GitHub.
; Arguments:  None.
; Return:     Nothing.

GitBlockedEdit proc
  mov dSupStartTab, 8
  invoke PostMessage, $ObjTmpl(Application).hWnd, WM_COMMAND, IDM_FILE_SETUP, 0
  ret
GitBlockedEdit endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitColorsLoad
; Purpose:    Load the colors of the Changes window from ADE.ini. A missing or empty value is an
;             automatic color.
; Arguments:  None.
; Return:     Nothing.

.const
align ALIGN_DATA
GitColorKeys  POINTER   offset szGitKeyAddBack, offset szGitKeyAddSign, offset szGitKeyDelBack, \
                        offset szGitKeyDelSign, offset szGitKeyLineBack, offset szGitKeyLineText
.code

GitColorsLoad proc uses xbx xdi xsi
  local cValue[64]:CHR

  lea xsi, GitColorKeys
  lea xdi, GvUserColors
  xor ebx, ebx
  .while ebx < 6
    invoke SupReadValue, offset szGitSection, POINTER ptr [xsi], addr cValue, lengthof cValue
    invoke SupParseColor, addr cValue
    .if ecx != FALSE
      or eax, SCB_SET
    .else
      xor eax, eax
    .endif
    mov DWORD ptr [xdi], eax
    add xsi, sizeof(POINTER)
    add xdi, sizeof(DWORD)
    inc ebx
  .endw
  ret
GitColorsLoad endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitSupFolderState
; Purpose:    Setup, tab GitHub: "Remove" needs a selected folder.
; Arguments:  Arg1: Page HANDLE.
; Return:     Nothing.

GitSupFolderState proc uses xbx hDlg:HWND
  invoke SendDlgItemMessage, hDlg, 1710, LB_GETCURSEL, 0, 0
  xor ebx, ebx
  .if eax != LB_ERR
    inc ebx
  .endif
  invoke GetDlgItem, hDlg, 1712
  invoke EnableWindow, xax, ebx
  ret
GitSupFolderState endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitSupFoldersLoad
; Purpose:    Setup, tab GitHub: fill the list of the blocked folders from ADE.ini.
; Arguments:  Arg1: Page HANDLE.
;             Arg2: ID of the list box.
; Return:     Nothing.

GitSupFoldersLoad proc uses xbx xdi hDlg:HWND, dCtlID:DWORD
  local cList[2048]:CHR

  invoke GetPrivateProfileString, addr szGitSection, addr szGitKeyBlocked, addr szGitBlockedDef, \
                                  addr cList, lengthof cList, $ObjTmpl(Application).pIniFile
  invoke GitSlashes, addr cList, "/", "\"
  lea xbx, cList
  .while CHR ptr [xbx] != 0
    mov xdi, xbx
    .while CHR ptr [xbx] != 0 && CHR ptr [xbx] != "|"
      add xbx, sizeof(CHR)
    .endw
    .if CHR ptr [xbx] == "|"
      mov CHR ptr [xbx], 0
      add xbx, sizeof(CHR)
    .endif
    invoke StrLRTrim, xdi, xdi
    .if CHR ptr [xdi] != 0
      invoke SendDlgItemMessage, hDlg, dCtlID, LB_ADDSTRING, 0, xdi
    .endif
  .endw
  invoke GitSupFolderState, hDlg
  ret
GitSupFoldersLoad endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitSupFoldersGet
; Purpose:    Setup, tab GitHub: put the folders of the list together ("a/b|c/d").
; Arguments:  Arg1: Page HANDLE.
;             Arg2: ID of the list box.
;             Arg3: -> Buffer (2048 CHRs). GitSupFolderAdd takes care that they fit.
; Return:     eax = Number of characters.

GitSupFoldersGet proc uses xbx xdi hDlg:HWND, dCtlID:DWORD, pBuffer:PSTRING
  local dCount:DWORD, dLen:DWORD

  mov xdi, pBuffer
  mov CHR ptr [xdi], 0
  mov dLen, 0
  mov dCount, $32($invoke(SendDlgItemMessage, hDlg, dCtlID, LB_GETCOUNT, 0, 0))
  xor ebx, ebx
  .while SDWORD ptr ebx < dCount
    invoke SendDlgItemMessage, hDlg, dCtlID, LB_GETTEXTLEN, ebx, 0
    add eax, dLen
    .break .if eax >= 2040
    .if ebx != 0
      mov CHR ptr [xdi], "|"
      add xdi, sizeof(CHR)
      inc dLen
    .endif
    invoke SendDlgItemMessage, hDlg, dCtlID, LB_GETTEXT, ebx, xdi
    add dLen, eax
    lea xdi, [xdi + sizeof(CHR)*xax]
    inc ebx
  .endw
  invoke GitSlashes, pBuffer, "\", "/"
  mov eax, dLen
  ret
GitSupFoldersGet endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitSupFoldersSave
; Purpose:    Setup, tab GitHub: write the blocked folders to ADE.ini, if they have changed.
; Arguments:  Arg1: Page HANDLE.
;             Arg2: ID of the list box.
; Return:     Nothing.

GitSupFoldersSave proc hDlg:HWND, dCtlID:DWORD
  local cOld[2048]:CHR, cNew[2048]:CHR

  invoke GetPrivateProfileString, addr szGitSection, addr szGitKeyBlocked, addr szGitBlockedDef, \
                                  addr cOld, lengthof cOld, $ObjTmpl(Application).pIniFile
  invoke GitSupFoldersGet, hDlg, dCtlID, addr cNew
  invoke SupWriteIfChanged, addr szGitSection, addr szGitKeyBlocked, addr cNew, addr cOld
  ret
GitSupFoldersSave endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitSupFolderRemove
; Purpose:    Setup, tab GitHub: take the selected folder off the list.
; Arguments:  Arg1: Page HANDLE.
; Return:     Nothing.

GitSupFolderRemove proc uses xbx hDlg:HWND
  invoke SendDlgItemMessage, hDlg, 1710, LB_GETCURSEL, 0, 0
  .if eax != LB_ERR
    mov ebx, eax
    invoke SendDlgItemMessage, hDlg, 1710, LB_DELETESTRING, ebx, 0
    .if ebx == eax && ebx != 0                          ;It was the last one
      dec ebx
    .endif
    invoke SendDlgItemMessage, hDlg, 1710, LB_SETCURSEL, ebx, 0
    invoke GetDlgItem, hDlg, 1710
    invoke SetFocus, xax                                ;"Remove" can be disabled now
    invoke GitSupFolderState, hDlg
  .endif
  ret
GitSupFolderRemove endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitSupFolderInsert
; Purpose:    Setup, tab GitHub: add a folder to the list, relative to its repository.
; Arguments:  Arg1: Page HANDLE.
;             Arg2: -> Full path of the folder.
; Return:     Nothing.

GitSupFolderInsert proc uses xbx xdi hDlg:HWND, pFolder:PSTRING
  local cRoot[ADE_PATH_CHARS + 8]:CHR, cList[2048]:CHR

  invoke GitRootOf, pFolder, addr cRoot
  .if eax == FALSE
    invoke GitBox, $OfsCStr("This folder is not in a repository"), \
                   $OfsCStr("Choose a folder inside of a repository, for example Projects\Private."), NULL, MB_OK or MB_ICONINFORMATION
    ret
  .endif
  invoke StrLength, addr cRoot
  mov xdi, pFolder
  lea xdi, [xdi + sizeof(CHR)*xax]
  .while CHR ptr [xdi] == "\"
    add xdi, sizeof(CHR)
  .endw
  .if CHR ptr [xdi] == 0
    invoke GitBox, $OfsCStr("This is the whole repository"), \
                   $OfsCStr("Choose a folder inside of it."), NULL, MB_OK or MB_ICONINFORMATION
    ret
  .endif
  invoke SendDlgItemMessage, hDlg, 1710, LB_FINDSTRINGEXACT, -1, xdi
  .if eax == LB_ERR
    invoke GitSupFoldersGet, hDlg, 1710, addr cList
    mov ebx, eax
    invoke StrLength, xdi
    add eax, ebx
    .if eax >= 2000 || $32($invoke(StrLength, xdi)) >= MAX_PATH - 2
      invoke GitBox, $OfsCStr("The list is full"), \
                     $OfsCStr("Remove a folder, or choose one that contains the others."), NULL, MB_OK or MB_ICONINFORMATION
      ret
    .endif
    invoke SendDlgItemMessage, hDlg, 1710, LB_ADDSTRING, 0, xdi
  .endif
  mov ebx, eax
  invoke SendDlgItemMessage, hDlg, 1710, LB_SETCURSEL, ebx, 0
  invoke GitSupFolderState, hDlg
  ret
GitSupFolderInsert endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitSupFolderAdd
; Purpose:    Setup, tab GitHub: choose a folder and add it to the list.
; Arguments:  Arg1: Page HANDLE.
; Return:     Nothing.

GitSupFolderAdd proc hDlg:HWND
  local pIFODlg:POINTER, pIShellItem:POINTER, pDirName:PSTRING

  invoke CoCreateInstance, offset CLSID_FileOpenDialog, NULL, CLSCTX_INPROC_SERVER, \
                           offset IID_IFileOpenDialog, addr pIFODlg
  .if SUCCEEDED(eax)
    ICall pIFODlg::IFileOpenDialog.SetOptions, FOS_PICKFOLDERS or FOS_PATHMUSTEXIST or FOS_FORCEFILESYSTEM
    ICall pIFODlg::IFileOpenDialog.SetTitle, $OfsCStrW("Folder that never goes to GitHub")
    .if cGitRoot[0] != 0                                ;Start in the repository
      m2z pIShellItem
      invoke SHCreateItemFromParsingName, addr cGitRoot, NULL, offset IID_IShellItem, addr pIShellItem
      .if SUCCEEDED(eax) && pIShellItem != NULL
        ICall pIFODlg::IFileOpenDialog.SetFolder, pIShellItem
        ICall pIShellItem::IShellItem.Release
      .endif
    .endif
    ICall pIFODlg::IFileOpenDialog.Show, hDlg
    .if SUCCEEDED(eax)
      m2z pIShellItem
      ICall pIFODlg::IFileOpenDialog.GetResult, addr pIShellItem
      .if SUCCEEDED(eax) && pIShellItem != NULL
        ICall pIShellItem::IShellItem.GetDisplayName, SIGDN_FILESYSPATH, addr pDirName
        .if SUCCEEDED(eax)
          invoke GitSupFolderInsert, hDlg, pDirName
          invoke CoTaskMemFree, pDirName
        .endif
        ICall pIShellItem::IShellItem.Release
      .endif
    .endif
    ICall pIFODlg::IFileOpenDialog.Release
  .endif
  ret
GitSupFolderAdd endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitSupTipsNew, GitSupTipsDone
; Purpose:    Setup, tab GitHub: tooltips of the controls.
; Arguments:  Arg1: Page HANDLE.
; Return:     Nothing.

GitSupTip macro CtlID:req, Text:req
  invoke GetDlgItem, hDlg, CtlID
  mov xdi, xax
  OCall xbx::NeoTooltip.AddWndTip, xdi, $OfsCStr(Text)
endm

GitSupTipsNew proc uses xbx xdi hDlg:HWND
  mov pGitSupTip, $invoke(GitTipNew, hDlg)
  mov xbx, xax
  GitSupTip 1701, "Background of added lines. Right click: automatic."
  GitSupTip 1702, "Color of the plus sign. Right click: automatic."
  GitSupTip 1703, "Background of removed lines. Right click: automatic."
  GitSupTip 1704, "Color of the minus sign. Right click: automatic."
  GitSupTip 1705, "Background of the bars with the line number. Right click: automatic."
  GitSupTip 1706, "Text of the bars with the line number. Right click: automatic."
  GitSupTip 1707, "Makes all six colors automatic again"
  GitSupTip 1711, "Opens a window to choose a folder of the repository"
  GitSupTip 1712, "Takes the selected folder off the list. Its files can then go to GitHub."
  ret
GitSupTipsNew endp

GitSupTipsDone proc
  .if pGitSupTip != NULL
    Destroy pGitSupTip
    m2z pGitSupTip
  .endif
  ret
GitSupTipsDone endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitRecycle
; Purpose:    Move a file of the repository to the recycle bin.
; Arguments:  Arg1: -> Path in the repository.
; Return:     eax = TRUE if succeeded, otherwise FALSE.

GitRecycle proc pPath:PSTRING
  local cPath[ADE_PATH_CHARS + 2]:CHR, FileOp:SHFILEOPSTRUCTW

  invoke MemZero, addr cPath, sizeof(cPath)             ;Ends with two zeros
  invoke GitFullPath, addr cPath, pPath
  invoke MemZero, addr FileOp, sizeof(SHFILEOPSTRUCTW)
  m2m FileOp.hwnd, $ObjTmpl(Application).hWnd, xax
  mov FileOp.wFunc, FO_DELETE
  lea xax, cPath
  mov FileOp.pFrom, xax
  mov FileOp.fFlags, FOF_ALLOWUNDO or FOF_NOCONFIRMATION or FOF_WANTNUKEWARNING
  invoke SHFileOperationW, addr FileOp
  .if eax != 0 || FileOp.fAnyOperationsAborted != FALSE
    xor eax, eax
  .else
    mov eax, TRUE
  .endif
  ret
GitRecycle endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitConflict
; Purpose:    Tell that a file with a conflict can't be used.
; Arguments:  Arg1: Mark: M, A, D, U or ?.
; Return:     eax = TRUE if the file has a conflict, otherwise FALSE.

GitConflict proc dMark:DWORD
  .if dMark == "U"
    invoke GitBox, $OfsCStr("Conflict"), $OfsCStr("Solve the conflict in the editor first."), NULL, MB_OK or MB_ICONINFORMATION
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
  ret
GitConflict endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitDiffClose
; Purpose:    Close the window with the changes of a file.
; Arguments:  None.
; Return:     Nothing.

GitDiffClose proc
  .if pGitDiffWnd != NULL
    mov xax, pGitDiffWnd
    invoke PostMessage, [xax].$Obj(GitWnd).hWnd, WM_CLOSE, 0, 0
  .endif
  ret
GitDiffClose endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitDelete
; Purpose:    Move a file to the recycle bin.
; Arguments:  Arg1: -> Path in the repository.
;             Arg2: Mark: M, A, D, U or ?.
;             Arg3: GVS_xxx of the row.
; Return:     Nothing.

GitDelete proc uses xbx xdi pPath:PSTRING, dMark:DWORD, dState:DWORD
  local cPath[ADE_PATH_CHARS]:CHR, cFile[ADE_PATH_CHARS]:CHR

  invoke GitReady
  .if eax == FALSE
    ret
  .endif
  invoke GitConflict, dMark
  .if eax != FALSE
    ret
  .endif
  invoke StrCCopy, addr cFile, pPath, ADE_PATH_CHARS - 1
  invoke GitFullPath, addr cPath, addr cFile

  ;Unsaved text
  xor edi, edi
  OCall $ObjTmpl(Application)::Application.FindEditorByFileName, addr cPath
  .if xcx != 0
    .ifBitSet [xax].$Obj(Editor).dFlags, EDF_DIRTY
      mov xdi, xax
    .endif
  .endif

  invoke StrCCopy, addr cGitText, addr cFile, 1000
  .if dMark == "?" || dMark == "A"
    invoke StrCat, addr cGitText, $OfsCStr(13, 10, 13, 10, "This new file was never committed. The recycle bin has the only copy then.")
  .elseif dState & GVS_UNTRACKED
    invoke StrCat, addr cGitText, $OfsCStr(13, 10, 13, 10, "Git does not track this file any more. The last committed version stays in the history.")
  .else
    invoke StrCat, addr cGitText, $OfsCStr(13, 10, 13, 10, "Git then lists the file as deleted. It disappears from the files on GitHub when you commit and push that. Older versions stay in the history.")
    invoke StrCat, addr cGitText, $OfsCStr(13, 10, 13, 10, "Until you commit, 'Discard the changes' brings back the last committed version.")
  .endif
  .if xdi != NULL
    invoke StrCat, addr cGitText, $OfsCStr(13, 10, 13, 10, "The file is open and has unsaved text. ADE saves it first, so that the recycle bin gets the newest text.")
  .endif
  invoke GitBox, $OfsCStr("Move the file to the recycle bin?"), addr cGitText, $OfsCStr("Delete|Cancel"), \
                 MB_OKCANCEL or MB_ICONWARNING or MB_DEFBUTTON2
  .if eax == IDOK
    .if xdi != NULL
      OCall xdi::Editor.SaveTo, [xdi].$Obj(Editor).pFullFileName
      .ifBitSet [xdi].$Obj(Editor).dFlags, EDF_DIRTY
        ret                                             ;It has shown its own message
      .endif
    .endif
    invoke GitRecycle, addr cFile
    .if eax != FALSE
      invoke GitDiffClose
      .if dMark == "A"
        invoke GitAction, $OfsCStr("The new file is still marked for the next commit"), $OfsCStr("--literal-pathspecs reset -q --"), addr cFile, NULL, NULL
        ret
      .endif
    .endif
    invoke GitRefresh
  .endif
  ret
GitDelete endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitIgnoreLine
; Purpose:    Make the line of .gitignore that stands for exactly one file or folder.
; Arguments:  Arg1: -> Buffer (2*ADE_PATH_CHARS).
;             Arg2: -> Path in the repository.
; Return:     Nothing.
; Note:       With the "/" in front it counts from the main folder, and "#" and "!" have no meaning.
;             "*" and "?" can't be in a file name.

GitIgnoreLine proc uses xdi xsi pBuffer:PSTRING, pPath:PSTRING
  mov xdi, pBuffer
  mov xsi, pPath
  mov CHR ptr [xdi], "/"
  add xdi, sizeof(CHR)
  .while CHR ptr [xsi] != 0
    mov ax, CHR ptr [xsi]
    .if ax == "\"
      mov ax, "/"
    .elseif ax == "[" || ax == "]"
      mov CHR ptr [xdi], "\"
      add xdi, sizeof(CHR)
    .endif
    mov CHR ptr [xdi], ax
    add xsi, sizeof(CHR)
    add xdi, sizeof(CHR)
  .endw
  mov CHR ptr [xdi], 0
  ret
GitIgnoreLine endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitLineFind
; Purpose:    Find a line in the text of a file (bytes).
; Arguments:  Arg1: -> Text.
;             Arg2: Its size.
;             Arg3: -> Line without line end.
;             Arg4: Its size.
; Return:     eax = TRUE or FALSE.

GitLineFind proc uses xbx xdi xsi pText:POINTER, dSize:DWORD, pLine:POINTER, dLen:DWORD
  mov xsi, pText
  xor edi, edi
  .while edi < dSize
    lea xbx, [xsi + xdi]
    xor ecx, ecx
    .while edi < dSize && BYTE ptr [xsi + xdi] != 10
      inc edi
      inc ecx
    .endw
    .if ecx != 0 && edi < dSize && BYTE ptr [xsi + xdi - 1] == 13
      dec ecx
    .endif
    inc edi
    .if ecx == dLen
      invoke MemComp, xbx, pLine, dLen
      .if eax == 0
        mov eax, TRUE
        ret
      .endif
    .endif
  .endw
  xor eax, eax
  ret
GitLineFind endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitIgnoreAdd
; Purpose:    Add lines to the .gitignore of the main folder, without the ones that are there already.
;             The present bytes stay as they are.
; Arguments:  Arg1: -> GITJOB, gets the old and the new size of the file.
;             Arg2: -> Lines, separated by LF.
; Return:     eax = TRUE if all lines are in the file, otherwise FALSE and nothing was changed.

GitIgnoreAdd proc uses xbx xdi xsi pJob:PGITJOB, pLines:PSTRING
  local cName[ADE_PATH_CHARS]:CHR, hFile:HANDLE, pOld:POINTER, pNew:POINTER, pBytes:POINTER
  local dBytes:DWORD, dSize:DWORD, dDone:DWORD, dOk:DWORD, dCRLF:DWORD, dLen:DWORD, dHigh:DWORD, dExists:DWORD
  local dStart:DWORD, pLine:POINTER, dUsed:DWORD

  mov xbx, pJob
  invoke GitFullPath, addr cName, $OfsCStr(".gitignore")
  invoke PathFileExists, addr cName
  mov dExists, eax
  invoke CreateFile, addr cName, GENERIC_READ or GENERIC_WRITE, FILE_SHARE_READ, NULL, OPEN_ALWAYS, \
                     FILE_ATTRIBUTE_NORMAL, 0
  .if xax == INVALID_HANDLE_VALUE
    xor eax, eax
    ret
  .endif
  mov hFile, xax
  mov dHigh, 0
  mov dSize, $32($invoke(GetFileSize, hFile, addr dHigh))
  mov pBytes, $invoke(GitUtf8, pLines, addr dBytes)
  mov eax, dSize
  add eax, 16
  MemAlloc eax, MEM_INIT_ZERO
  mov pOld, xax
  mov eax, dBytes
  lea eax, [2*eax + 16]                                 ;CR LF for each line
  MemAlloc eax, MEM_INIT_ZERO
  mov pNew, xax
  mov dOk, FALSE
  mov dDone, 0
  invoke ReadFile, hFile, pOld, dSize, addr dDone, NULL
  mov ecx, dDone
  mov xsi, pOld
  movzx edx, WORD ptr [xsi]
  .if eax != FALSE && ecx == dSize && dHigh == 0 && edx != 0FEFFh && edx != 0FFFEh   ;Git can't read UTF-16
    mov dOk, TRUE

    ;Line ends of the file: like the last one
    mov dCRLF, TRUE                                     ;New file
    mov ecx, dSize
    .while ecx != 0
      dec ecx
      .if BYTE ptr [xsi + xcx] == 10
        .if ecx == 0 || BYTE ptr [xsi + xcx - 1] != 13
          mov dCRLF, FALSE
        .endif
        .break
      .endif
    .endw
    mov dStart, 0
    .if dSize >= 3 && WORD ptr [xsi] == 0BBEFh && BYTE ptr [xsi + 2] == 0BFh
      mov dStart, 3                                     ;UTF-8 BOM
    .endif

    ;New bytes: all lines that are not there yet
    mov xdi, pNew
    mov ecx, dSize
    .if ecx != 0 && BYTE ptr [xsi + xcx - 1] != 10      ;The last line has no end
      .if dCRLF != FALSE
        mov BYTE ptr [xdi], 13
        inc xdi
      .endif
      mov BYTE ptr [xdi], 10
      inc xdi
    .endif
    mov dUsed, 0                                        ;New lines
    m2m pLine, pBytes, xax
    .while TRUE
      mov xcx, pLine
      .break .if BYTE ptr [xcx] == 0
      xor edx, edx
      .while BYTE ptr [xcx + xdx] != 0 && BYTE ptr [xcx + xdx] != 10
        inc edx
      .endw
      mov dLen, edx
      mov eax, dStart
      lea xcx, [xsi + xax]
      mov edx, dSize
      sub edx, eax
      invoke GitLineFind, xcx, edx, pLine, dLen
      .if eax == FALSE
        mov xcx, pNew
        mov xdx, xdi
        sub xdx, xcx
        invoke GitLineFind, xcx, edx, pLine, dLen
      .endif
      .if eax == FALSE
        invoke MemClone, xdi, pLine, dLen
        mov eax, dLen
        add xdi, xax
        .if dCRLF != FALSE
          mov BYTE ptr [xdi], 13
          inc xdi
        .endif
        mov BYTE ptr [xdi], 10
        inc xdi
        inc dUsed
      .endif
      mov eax, dLen
      add pLine, xax
      mov xcx, pLine
      .if BYTE ptr [xcx] == 10
        inc pLine
      .endif
    .endw
    .if dUsed == 0
      jmp @@Close                                       ;Nothing to do
    .endif
    sub xdi, pNew
    mov dLen, edi

    invoke SetFilePointer, hFile, dSize, NULL, FILE_BEGIN
    mov dDone, 0
    invoke WriteFile, hFile, pNew, dLen, addr dDone, NULL
    mov ecx, dDone
    .if eax == FALSE || ecx != dLen
      mov dOk, FALSE
      invoke SetFilePointer, hFile, dSize, NULL, FILE_BEGIN
      invoke SetEndOfFile, hFile
    .else
      m2m [xbx].GITJOB.dOldSize, dSize, eax
      .if dExists == FALSE
        mov [xbx].GITJOB.dOldSize, -1
      .endif
      mov eax, dSize
      add eax, dLen
      mov [xbx].GITJOB.dNewSize, eax
    .endif
  .endif

@@Close:
  invoke CloseHandle, hFile
  .if dOk == FALSE && dExists == FALSE
    invoke DeleteFile, addr cName                       ;Made by CreateFile
  .endif
  MemFree pBytes
  MemFree pOld
  MemFree pNew
  mov eax, dOk
  ret
GitIgnoreAdd endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitIgnoreUndo
; Purpose:    Take the added line out of .gitignore again. A file that was changed meanwhile stays.
; Arguments:  Arg1: -> GITJOB.
; Return:     eax = TRUE if .gitignore is as before, otherwise FALSE.

GitIgnoreUndo proc uses xbx xdi pJob:PGITJOB
  local cName[ADE_PATH_CHARS]:CHR, dDone:DWORD, dSize:DWORD

  mov xbx, pJob
  mov dDone, TRUE
  .if [xbx].GITJOB.dNewSize != 0
    mov dDone, FALSE
    invoke StrCCopy, addr cName, addr [xbx].GITJOB.cRoot, ADE_PATH_CHARS - 16
    invoke StrCat, addr cName, $OfsCStr("\.gitignore")
    invoke CreateFile, addr cName, GENERIC_READ or GENERIC_WRITE, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, 0
    .if xax != INVALID_HANDLE_VALUE
      mov xdi, xax
      invoke GetFileSize, xdi, NULL
      .if eax == [xbx].GITJOB.dNewSize
        m2m dSize, [xbx].GITJOB.dOldSize, eax
        .if eax == -1
          m2z dSize
        .endif
        invoke SetFilePointer, xdi, dSize, NULL, FILE_BEGIN
        invoke SetEndOfFile, xdi
        mov dDone, eax
      .endif
      invoke CloseHandle, xdi
      .if dDone != FALSE && [xbx].GITJOB.dOldSize == -1
        invoke DeleteFile, addr cName
      .endif
    .endif
  .endif
  mov eax, dDone
  ret
GitIgnoreUndo endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitIgnoreOpen
; Purpose:    Check if .gitignore is open and has unsaved text. It would overwrite the new lines later.
; Arguments:  None.
; Return:     eax = TRUE (a message was shown) or FALSE.

GitIgnoreOpen proc
  local cPath[ADE_PATH_CHARS]:CHR

  invoke GitFullPath, addr cPath, $OfsCStr(".gitignore")
  OCall $ObjTmpl(Application)::Application.FindEditorByFileName, addr cPath
  .if xcx != 0
    .ifBitSet [xax].$Obj(Editor).dFlags, EDF_DIRTY
      invoke GitBox, $OfsCStr(".gitignore is not saved yet"), \
                     $OfsCStr("It is open in the editor and has unsaved text. Save it, then try again."), NULL, \
                     MB_OK or MB_ICONINFORMATION
      mov eax, TRUE
      ret
    .endif
  .endif
  xor eax, eax
  ret
GitIgnoreOpen endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitIgnoreFailed
; Purpose:    Tell that .gitignore can't be changed.
; Arguments:  None.
; Return:     Nothing.

GitIgnoreFailed proc
  invoke GitBox, $OfsCStr("Nothing was changed"), $OfsCStr("The file .gitignore can't be changed: it is write-protected, used by another program or saved as UTF-16."), NULL, \
                 MB_OK or MB_ICONERROR
  ret
GitIgnoreFailed endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitNever
; Purpose:    Never commit a file: a line in .gitignore, and git stops tracking it. It stays on the disk.
; Arguments:  Arg1: -> Path in the repository.
;             Arg2: Mark: M, A, D, U or ?.
;             Arg3: GVS_xxx of the row.
; Return:     Nothing.

GitNever proc uses xbx xdi pPath:PSTRING, dMark:DWORD, dState:DWORD
  local cFile[ADE_PATH_CHARS]:CHR, cLine[2*ADE_PATH_CHARS]:CHR

  invoke GitReady
  .if eax == FALSE
    ret
  .endif
  invoke GitConflict, dMark
  .if eax != FALSE
    ret
  .endif
  invoke StrCCopy, addr cFile, pPath, ADE_PATH_CHARS - 1
  invoke GitIgnoreLine, addr cLine, addr cFile

  invoke GitIgnoreOpen
  .if eax != FALSE
    ret
  .endif

  invoke StrCopy, addr cGitText, $OfsCStr("The file stays on this PC. ADE adds this line to .gitignore:", 13, 10)
  invoke StrCCat, addr cGitText, addr cLine, 2000
  .if dMark == "?" || dMark == "A"
    invoke StrCat, addr cGitText, $OfsCStr(13, 10, 13, 10, "Git does not list the file any more then. Commit .gitignore too, so that the line also counts on other PCs.")
  .else
    invoke StrCat, addr cGitText, $OfsCStr(13, 10, 13, 10, "The file is already in Git, so Git also stops tracking it. ADE lists it as deleted until you commit: tick the file and .gitignore, then commit and push.")
    invoke StrCat, addr cGitText, $OfsCStr(13, 10, 13, 10, "Older versions stay in the history, on GitHub too. Other copies of the repository lose the file when they pull this commit.")
  .endif
  invoke GitBox, $OfsCStr("Never commit this file?"), addr cGitText, $OfsCStr("Never commit|Cancel"), \
                 MB_OKCANCEL or MB_ICONWARNING or MB_DEFBUTTON2
  .if eax == IDOK
    mov xbx, $invoke(GitJobNew, GJ_IGNORE, addr cGitRoot)
    invoke StrCopy, addr [xbx].GITJOB.cPath, $OfsCStr("Nothing was changed")
    invoke GitIgnoreAdd, xbx, addr cLine
    .if eax == FALSE
      invoke GitJobFree, xbx
      invoke GitIgnoreFailed
    .else
      ;Another line can take the file back in: git tells it
      invoke GitSlashes, addr cFile, "\", "/"
      invoke GitCmdNew, xbx, 0, $OfsCStr("check-ignore -q --no-index --")
      invoke GitCmdArg, xbx, addr cFile
      .if dMark != "?" && !(dState & GVS_UNTRACKED)
        invoke GitCmdNew, xbx, 0, $OfsCStr("--literal-pathspecs rm --cached -q --")
        invoke GitCmdArg, xbx, addr cFile
      .endif
      invoke GitJobStart, xbx
      invoke GitButtons
    .endif
  .endif
  ret
GitNever endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitDiscard
; Purpose:    Give up the changes of a file. The present file goes to the recycle bin first.
; Arguments:  Arg1: -> Path in the repository.
;             Arg2: Mark: M, A, D or ?.
; Return:     Nothing.

GitDiscard proc uses xbx pPath:PSTRING, dMark:DWORD
  local cPath[ADE_PATH_CHARS]:CHR, cFile[ADE_PATH_CHARS]:CHR, dExists:DWORD

  invoke GitReady
  .if eax == FALSE
    ret
  .endif
  invoke GitConflict, dMark
  .if eax != FALSE
    ret
  .endif
  invoke StrCCopy, addr cFile, pPath, ADE_PATH_CHARS - 1
  ;A file that is only taken out of the index is marked as deleted, but it is still on the disk
  invoke GitFullPath, addr cPath, addr cFile
  invoke PathFileExists, addr cPath
  mov dExists, eax
  invoke StrCCopy, addr cGitText, addr cFile, 1000
  .if dMark == "?" || dMark == "A"
    invoke StrCat, addr cGitText, $OfsCStr(13, 10, 13, 10, "This new file goes to the recycle bin.")
  .elseif dExists == FALSE
    invoke StrCat, addr cGitText, $OfsCStr(13, 10, 13, 10, "The deleted file comes back as it was in the last commit.")
  .else
    invoke StrCat, addr cGitText, $OfsCStr(13, 10, 13, 10, "The file becomes as it was in the last commit. The present file goes to the recycle bin first.")
  .endif
  invoke GitBox, $OfsCStr("Discard the changes?"), addr cGitText, $OfsCStr("Discard|Cancel"), \
                 MB_OKCANCEL or MB_ICONWARNING or MB_DEFBUTTON2
  .if eax == IDOK
    .if dExists != FALSE
      invoke GitRecycle, addr cFile
      .if eax == FALSE
        invoke GitRefresh
        ret                                             ;Nothing was changed
      .endif
    .endif
    .if dMark == "A"
      invoke GitAction, $OfsCStr("The new file is still marked for the next commit"), $OfsCStr("--literal-pathspecs reset -q --"), addr cFile, NULL, NULL
    .elseif dMark != "?"
      invoke GitAction, $OfsCStr("The file was not restored. It is in the recycle bin."), $OfsCStr("--literal-pathspecs checkout HEAD --"), addr cFile, NULL, NULL
    .else
      invoke GitRefresh
    .endif
    invoke GitDiffClose
  .endif
  ret
GitDiscard endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitShowWeb
; Purpose:    Show a commit in the browser.
; Arguments:  Arg1: -> Hash.
; Return:     Nothing.

GitShowWeb proc uses xbx xdi pHash:PSTRING
  local cUrl[700]:CHR, cPart[512]:CHR

  lea xbx, cGitUrl
  invoke StrCCompW, xbx, $OfsCStrW("https://"), 8
  .if eax == 0
    add xbx, 8*sizeof(CHR)
  .else
    invoke StrCCompW, xbx, $OfsCStrW("git@"), 4
    .if eax != 0
      invoke GitBox, $OfsCStr("No web page"), $OfsCStr("The server of this repository has no known web address."), NULL, MB_OK or MB_ICONINFORMATION
      ret
    .endif
  .endif
  ;Without a user name or a password: the host begins behind the last @
  invoke StrCCopy, addr cPart, xbx, lengthof cPart - 1
  lea xdi, cPart
  lea xcx, cPart
  .while CHR ptr [xcx] != 0 && CHR ptr [xcx] != "/"
    .if CHR ptr [xcx] == "@"
      lea xdi, [xcx + sizeof(CHR)]
    .endif
    add xcx, sizeof(CHR)
  .endw
  mov xcx, xdi
  .while CHR ptr [xcx] != 0 && CHR ptr [xcx] != "/"     ;git@github.com:owner/name
    .if CHR ptr [xcx] == ":"
      mov CHR ptr [xcx], "/"
      .break
    .endif
    add xcx, sizeof(CHR)
  .endw
  invoke StrLength, xdi
  .if eax > 4
    lea xbx, [xdi + sizeof(CHR)*xax - 4*sizeof(CHR)]
    invoke StrICompW, xbx, $OfsCStrW(".git")
    .if eax == 0
      mov CHR ptr [xbx], 0
    .endif
  .endif
  invoke StrCopy, addr cUrl, $OfsCStr("https://")
  invoke StrCat, addr cUrl, xdi
  invoke StrCat, addr cUrl, $OfsCStr("/commit/")
  invoke StrCat, addr cUrl, pHash
  invoke ShellExecute, $ObjTmpl(Application).hWnd, $OfsCStr("open"), addr cUrl, NULL, NULL, SW_SHOWNORMAL
  ret
GitShowWeb endp

; ==================================================================================================
;    Changes of a file
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  GitWndShow
; Purpose:    Show one of the two windows, create it if it does not exist.
; Arguments:  Arg1: GWK_xxx.
; Return:     xax -> GitWnd or NULL.

GitWndShow proc uses xbx xdi dKind:DWORD
  .if dKind == GWK_CHANGES
    mov xbx, pGitDiffWnd
  .else
    mov xbx, pGitHistWnd
  .endif
  mov xdi, $ObjTmpl(Application).pClientWnd
  .if xbx != NULL
    invoke IsIconic, [xbx].$Obj(GitWnd).hWnd
    .if eax != FALSE
      invoke SendMessage, [xdi].$Obj(ClientWnd).hWnd, WM_MDIRESTORE, [xbx].$Obj(GitWnd).hWnd, 0
    .endif
    invoke SendMessage, [xdi].$Obj(ClientWnd).hWnd, WM_MDIACTIVATE, [xbx].$Obj(GitWnd).hWnd, 0
  .else
    New GitWnd
    mov xbx, xax
    OCall xbx::GitWnd.Init, xdi, dKind
    .if eax != FALSE
      invoke ShowWindow, [xbx].$Obj(GitWnd).hWnd, SW_SHOW
    .else
      Kill xbx
      xor ebx, ebx
    .endif
  .endif
  mov xax, xbx
  ret
GitWndShow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitShowChanges
; Purpose:    Show the changes of a file. The focus stays where it is.
; Arguments:  Arg1: -> Path in the repository.
;             Arg2: Mark: M, A, D, U or ?.
;             Arg3: -> Hash of a commit or NULL = file on the disk.
; Return:     Nothing.

GitShowChanges proc uses xbx xdi pPath:PSTRING, dMark:DWORD, pHash:PSTRING
  local hFocus:HWND, cTitle[ADE_PATH_CHARS + 32]:CHR, dShow:DWORD

  .if cGitRoot[0] == 0
    ret
  .endif
  mov hFocus, $invoke(GetFocus)
  invoke GitWndShow, GWK_CHANGES
  .if xax != NULL
    mov xbx, xax
    m2m [xbx].$Obj(GitWnd).dMark, dMark, eax
    invoke StrCCopy, addr [xbx].$Obj(GitWnd).cFile, pPath, ADE_PATH_CHARS - 1
    mov [xbx].$Obj(GitWnd).cHash[0], 0
    .if pHash != NULL
      invoke StrCCopy, addr [xbx].$Obj(GitWnd).cHash, pHash, 71
    .endif
    invoke StrCopy, addr cTitle, $OfsCStr("Changes: ")
    invoke PathFindFileNameW, addr [xbx].$Obj(GitWnd).cFile
    invoke StrCat, addr cTitle, xax
    .if pHash != NULL
      invoke StrCat, addr cTitle, $OfsCStr(" ")
      invoke StrCCat, addr cTitle, pHash, ADE_PATH_CHARS
      invoke StrLength, addr cTitle
      .if eax > 40
        sub eax, 33                                     ;Seven characters of the hash
        mov cTitle[sizeof(CHR)*xax], 0
      .endif
    .endif
    invoke SetWindowText, [xbx].$Obj(GitWnd).hWnd, addr cTitle
    invoke SetWindowText, [xbx].$Obj(GitWnd).hHead, addr [xbx].$Obj(GitWnd).cFile
    invoke DocTabsSync
    mov dShow, SW_SHOWNA
    .if pHash != NULL
      mov dShow, SW_HIDE
    .endif
    invoke GetDlgItem, [xbx].$Obj(GitWnd).hWnd, IDC_GIT_DISCARD
    mov xdi, xax
    invoke ShowWindow, xdi, dShow
    .if hFocus != 0
      invoke SetFocus, hFocus
    .endif

    invoke GitDiffStart, xbx, FALSE
  .endif
  ret
GitShowChanges endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitDiffArgs
; Purpose:    Append commit and file to the last command of a job. The job can look if the file is text.
; Arguments:  Arg1: -> GITJOB.
;             Arg2: -> GitWnd.
; Return:     Nothing.

GitDiffArgs proc uses xbx xdi pJob:PGITJOB, pWnd:POINTER
  mov xbx, pWnd
  mov xdi, pJob
  .if [xbx].$Obj(GitWnd).cHash[0] != 0
    invoke GitCmdArg, xdi, addr [xbx].$Obj(GitWnd).cHash
  .else
    invoke GitCmdAdd, xdi, $OfsCStr(" HEAD")
  .endif
  invoke GitCmdAdd, xdi, $OfsCStr(" --")
  invoke GitCmdArg, xdi, addr [xbx].$Obj(GitWnd).cFile
  .if [xdi].GITJOB.pList == NULL
    MemAlloc 3*ADE_PATH_CHARS + 4                       ;UTF-8: 3 bytes for a character
    mov [xdi].GITJOB.pList, xax
    invoke GitCountPath, xdi, addr [xbx].$Obj(GitWnd).cFile
  .endif
  ret
GitDiffArgs endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitDiffStart
; Purpose:    Read the changes of the file of the window.
; Arguments:  Arg1: -> GitWnd.
;             Arg2: TRUE = the same file again, the position stays.
; Return:     Nothing.

GitDiffStart proc uses xbx xdi pWnd:POINTER, dAgain:DWORD
  mov xbx, pWnd
  mov xdi, $invoke(GitJobNew, GJ_DIFF, addr cGitRoot)
  m2m [xdi].GITJOB.dParam, [xbx].$Obj(GitWnd).dMark, eax
  .if dAgain == FALSE
    mov dGitDiffFresh, TRUE
  .elseif dGitDiffFresh == FALSE                        ;Otherwise its first job is not done yet
    or [xdi].GITJOB.dParam, GDF_AGAIN
  .endif
  ;Only the last file counts, for example while an arrow key is held down
  invoke GitJobDrop, GJ_DIFF
  inc dGitDiffNumber
  m2m [xdi].GITJOB.dNumber, dGitDiffNumber, eax
  invoke StrCopy, addr [xdi].GITJOB.cPath, addr [xbx].$Obj(GitWnd).cFile
  invoke StrCopy, addr [xdi].GITJOB.cHash, addr [xbx].$Obj(GitWnd).cHash
  .if [xbx].$Obj(GitWnd).cHash[0] != 0
    invoke GitCmdNew, xdi, 0, $OfsCStr("--literal-pathspecs show --format= -m --first-parent --no-ext-diff --no-textconv --no-color --no-renames -U3")
    invoke GitDiffArgs, xdi, xbx
    invoke GitCmdNew, xdi, GCF_TEXT, $OfsCStr("--literal-pathspecs show --format= -m --first-parent --no-ext-diff --no-textconv --no-color --no-renames -U3 --text")
    invoke GitDiffArgs, xdi, xbx
  .elseif [xbx].$Obj(GitWnd).dMark == "?"
    invoke GitCmdNew, xdi, 0, $OfsCStr("rev-parse --git-dir")  ;The file itself is shown
  .else
    invoke GitCmdNew, xdi, 0, $OfsCStr("-c diff.autoRefreshIndex=false --literal-pathspecs diff --no-ext-diff --no-textconv --no-color --no-renames -U3")
    invoke GitDiffArgs, xdi, xbx
    invoke GitCmdNew, xdi, GCF_TEXT, $OfsCStr("-c diff.autoRefreshIndex=false --literal-pathspecs diff --no-ext-diff --no-textconv --no-color --no-renames -U3 --text")
    invoke GitDiffArgs, xdi, xbx
  .endif
  invoke GitJobStart, xdi
  ret
GitDiffStart endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitDiffNote
; Purpose:    Append a remark to the changes.
; Arguments:  Arg1: -> GitView.
;             Arg2: -> Text.
; Return:     Nothing.

GitDiffNote proc uses xbx pView:POINTER, pText:PSTRING
  invoke StrLength, pText
  mov xbx, $invoke(GvTextW, pView, pText, eax)
  invoke GvAdd, pView, GVR_NOTE
  mov [xax].GVROW.pText, xbx
  ret
GitDiffNote endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitFileSize
; Purpose:    Get the size of a file.
; Arguments:  Arg1: -> Full name.
; Return:     eax = Bytes or -1.

GitFileSize proc pName:PSTRING
  local Data:WIN32_FILE_ATTRIBUTE_DATA

  invoke GetFileAttributesEx, pName, GetFileExInfoStandard, addr Data
  .if eax == FALSE || Data.nFileSizeHigh != 0
    mov eax, -1
  .else
    mov eax, Data.nFileSizeLow
  .endif
  ret
GitFileSize endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitDiffNew
; Purpose:    Show a new file: all lines are added.
; Arguments:  Arg1: -> GitView.
;             Arg2: -> Path in the repository.
; Return:     Nothing.

GitDiffNew proc uses xbx xdi xsi pView:POINTER, pPath:PSTRING
  local cPath[ADE_PATH_CHARS]:CHR, hFile:HANDLE, dSize:DWORD, dRead:DWORD, pBuffer:POINTER, cText[128]:CHR

  invoke GitFullPath, addr cPath, pPath
  mov dSize, $32($invoke(GitFileSize, addr cPath))
  .if eax == -1
    invoke GitDiffNote, pView, $OfsCStr("The file can't be read.")
    ret
  .endif
  .if eax > GIT_FILE_MAX
    invoke wsprintf, addr cText, $OfsCStr("New file, %u bytes. It is too large to be shown."), dSize
    invoke GitDiffNote, pView, addr cText
    ret
  .endif
  invoke CreateFile, addr cPath, GENERIC_READ, FILE_SHARE_READ or FILE_SHARE_WRITE or FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, 0
  .if xax == INVALID_HANDLE_VALUE
    invoke GitDiffNote, pView, $OfsCStr("The file can't be read.")
    ret
  .endif
  mov hFile, xax
  mov eax, dSize
  add eax, 4
  MemAlloc eax, MEM_INIT_ZERO
  mov pBuffer, xax
  mov dRead, 0
  invoke ReadFile, hFile, pBuffer, dSize, addr dRead, NULL
  invoke CloseHandle, hFile
  ;Binary: a zero in the first part
  mov xcx, pBuffer
  xor eax, eax
  xor edx, edx
  .while eax < dRead && eax < 8000
    .if BYTE ptr [xcx + xax] == 0
      inc edx
      .break
    .endif
    inc eax
  .endw
  .if edx != 0
    invoke GitTextJudge, pBuffer, dRead                 ;Zeros only at the end of a text
    xor eax, 1
    mov edx, eax
  .endif
  .if edx != 0
    invoke wsprintf, addr cText, $OfsCStr("New file, %u bytes. It is not a text file, so its lines can't be shown."), dSize
    invoke GitDiffNote, pView, addr cText
  .elseif dRead == 0
    invoke GitDiffNote, pView, $OfsCStr("New file, still empty.")
  .else
    invoke GitDiffFill, pView, pBuffer, dRead, TRUE
  .endif
  MemFree pBuffer
  ret
GitDiffNew endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitDiffFill
; Purpose:    Append the lines of a diff or of a new file.
; Arguments:  Arg1: -> GitView.
;             Arg2: -> Bytes.
;             Arg3: Number of bytes.
;             Arg4: TRUE = new file, FALSE = diff.
; Return:     Nothing.

GitDiffFill proc uses xbx xdi xsi pView:POINTER, pBytes:POINTER, dBytes:DWORD, dNew:DWORD
  local pPos:POINTER, pEnd:POINTER, dOldLine:DWORD, dNewLine:DWORD, dBody:DWORD, dType:DWORD
  local pLine:POINTER, dLen:DWORD, cText[400]:CHR, cPlace[256]:CHR, dNum1:DWORD, dNum2:DWORD, dSkip:DWORD
  local dZeros:DWORD

  mov xsi, pView
  mov xax, pBytes
  mov pPos, xax
  mov ecx, dBytes
  add xax, xcx
  mov pEnd, xax
  mov dOldLine, 1
  mov dNewLine, 1
  m2m dBody, dNew, eax
  .while TRUE
    mov xax, pPos
    .break .if xax >= pEnd
    .if [xsi].$Obj(GitView).dCount >= GIT_LINES_MAX
      invoke GitDiffNote, xsi, $OfsCStr("There are more changes, but not all are shown.")
      .break
    .endif
    invoke GitField, addr pPos, pEnd, 10
    mov pLine, xax
    mov dLen, ecx
    .if ecx != 0 && BYTE ptr [xax + xcx - 1] == 13
      dec dLen
    .endif
    mov dNum1, 0
    mov dNum2, 0
    mov dSkip, 1
    mov dType, GVR_CONTEXT
    .if dNew != FALSE
      mov dType, GVR_ADD
      mov dSkip, 0
      m2m dNum2, dNewLine, eax
      inc dNewLine
    .else
      mov xbx, pLine
      .if dLen >= 2 && WORD ptr [xbx] == "@@"
        ;@@ -10,7 +10,8 @@ function
        mov dBody, TRUE
        add xbx, 3
        .while BYTE ptr [xbx] != "-" && BYTE ptr [xbx] != 10 && BYTE ptr [xbx] != 0
          inc xbx
        .endw
        inc xbx
        invoke GitNumber, xbx
        mov dOldLine, eax
        mov xbx, xcx
        .while BYTE ptr [xbx] != "+" && BYTE ptr [xbx] != 10 && BYTE ptr [xbx] != 0
          inc xbx
        .endw
        inc xbx
        invoke GitNumber, xbx
        mov dNewLine, eax
        mov xbx, xcx
        .while WORD ptr [xbx] != "@@" && BYTE ptr [xbx] != 10 && BYTE ptr [xbx] != 0
          inc xbx
        .endw
        mov cPlace[0], 0
        .if WORD ptr [xbx] == "@@"
          add xbx, 2
          mov xax, pLine
          mov ecx, dLen
          add xax, xcx
          .if xbx < xax
            sub xax, xbx
            invoke GitCopyText, addr cPlace, lengthof cPlace, xbx, eax
          .endif
        .endif
        mov eax, dNewLine
        .if eax == 0
          mov eax, dOldLine
        .endif
        invoke wsprintf, addr cText, $OfsCStr("Line %u"), eax
        invoke StrCat, addr cText, $OfsCStr("  ")
        invoke StrCat, addr cText, addr cPlace
        invoke StrLength, addr cText
        mov xdi, $invoke(GvTextW, xsi, addr cText, eax)
        invoke GvAdd, xsi, GVR_HUNK
        mov [xax].GVROW.pText, xdi
        m2m [xax].GVROW.dNum2, dNewLine, ecx
        .continue
      .endif
      .if dBody == FALSE
        .if dLen > 12 && DWORD ptr [xbx] == "aniB"      ;"Binary files ... differ"
          invoke GitDiffNote, xsi, $OfsCStr("This is not a text file, so its lines can't be compared.")
        .elseif dLen > 8 && DWORD ptr [xbx] == " dlo"   ;"old mode"
          invoke GitDiffNote, xsi, $OfsCStr("The file mode was changed.")
        .endif
        .continue
      .endif
      .if dLen == 0
        mov dSkip, 0
        m2m dNum1, dOldLine, eax
        m2m dNum2, dNewLine, eax
        inc dOldLine
        inc dNewLine
      .elseif BYTE ptr [xbx] == "+"
        mov dType, GVR_ADD
        m2m dNum2, dNewLine, eax
        inc dNewLine
      .elseif BYTE ptr [xbx] == "-"
        mov dType, GVR_DEL
        m2m dNum1, dOldLine, eax
        inc dOldLine
      .elseif BYTE ptr [xbx] == "\"                     ;"\ No newline at end of file"
        invoke GitDiffNote, xsi, $OfsCStr("(no line end at the end of the file)")
        .continue
      .elseif BYTE ptr [xbx] == " "
        m2m dNum1, dOldLine, eax
        m2m dNum2, dNewLine, eax
        inc dOldLine
        inc dNewLine
      .else
        mov dBody, FALSE                                ;Next file
        .continue
      .endif
    .endif
    mov eax, dSkip
    mov xbx, pLine
    add xbx, xax
    sub dLen, eax
    mov dZeros, 0                                       ;Zeros at the end can't be shown as text
    .while dLen != 0
      mov ecx, dLen
      .break .if BYTE ptr [xbx + xcx - 1] != 0
      dec dLen
      inc dZeros
    .endw
    invoke GvText, xsi, xbx, dLen, $ObjTmpl(Application).AsmEditorResources.dTabWidth
    mov xdi, xax
    .if ecx > [xsi].$Obj(GitView).dMaxChars
      mov [xsi].$Obj(GitView).dMaxChars, ecx
    .endif
    invoke GvAdd, xsi, dType
    mov [xax].GVROW.pText, xdi
    m2m [xax].GVROW.dNum1, dNum1, ecx
    m2m [xax].GVROW.dNum2, dNum2, ecx
    .if dZeros != 0
      invoke wsprintf, addr cText, $OfsCStr("(zero bytes at the end of this line: %u)"), dZeros
      invoke GitDiffNote, xsi, addr cText
    .endif
  .endw
  ret
GitDiffFill endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitDiffDone
; Purpose:    Show the changes that git reported.
; Arguments:  Arg1: -> GITJOB (GJ_DIFF).
; Return:     Nothing.

GitDiffDone proc uses xbx xdi xsi pJob:PGITJOB
  local cPath[ADE_PATH_CHARS]:CHR, cText[128]:CHR, dMark:DWORD, dOldTop:DWORD, sdOldLeft:SDWORD, dOldSel:DWORD

  mov xbx, pGitDiffWnd
  mov xdi, pJob
  mov eax, [xdi].GITJOB.dNumber
  .if xbx != NULL && eax == dGitDiffNumber
    mov dGitDiffFresh, FALSE
    ;Another file was chosen meanwhile: its job follows
    invoke StrCompW, addr [xbx].$Obj(GitWnd).cFile, addr [xdi].GITJOB.cPath
    .if eax == 0
      invoke StrCompW, addr [xbx].$Obj(GitWnd).cHash, addr [xdi].GITJOB.cHash
    .endif
    .if eax == 0
      mov xsi, [xbx].$Obj(GitWnd).pView
      m2m dOldTop, [xsi].$Obj(GitView).dTopRow, eax
      m2m sdOldLeft, [xsi].$Obj(GitView).sdLeft, eax
      m2m dOldSel, [xsi].$Obj(GitView).dSel, eax
      movzx eax, WORD ptr [xdi].GITJOB.dParam
      mov dMark, eax
      invoke GvClear, xsi
      .if dMark == "?" && [xdi].GITJOB.cHash[0] == 0
        invoke GitDiffNew, xsi, addr [xdi].GITJOB.cPath
      .else
        invoke GitCmdPtr, xdi, 1                        ;With --text, see GitTextStep
        .if [xax].GITCMD.dExit != 0 || [xax].GITCMD.dOut == 0
          invoke GitCmdPtr, xdi, 0
        .endif
        .if [xax].GITCMD.dOut != 0
          invoke GitDiffFill, xsi, [xax].GITCMD.pOut, [xax].GITCMD.dOut, FALSE
        .endif
        .if [xsi].$Obj(GitView).dCount == 0
          invoke GitDiffNote, xsi, $OfsCStr("No changes in the lines of this file.")
        .elseif [xsi].$Obj(GitView).dMaxChars == 0 && [xdi].GITJOB.cHash[0] == 0 && dMark != "D"
          invoke GitFullPath, addr cPath, addr [xdi].GITJOB.cPath
          invoke GitFileSize, addr cPath
          .if eax != -1
            invoke wsprintf, addr cText, $OfsCStr("Size of the file now: %u bytes."), eax
            invoke GitDiffNote, xsi, addr cText
          .endif
        .endif
      .endif
      mov eax, dOldSel
      .if !([xdi].GITJOB.dParam & GDF_AGAIN)
        mov dOldTop, 0
        mov sdOldLeft, 0
        mov eax, -1
      .elseif eax >= [xsi].$Obj(GitView).dCount
        mov eax, -1
      .endif
      mov [xsi].$Obj(GitView).dSel, eax
      invoke GvChanged, xsi
      OCall xsi::GitView.SetTopRow, dOldTop
      OCall xsi::GitView.SetLeft, sdOldLeft
    .endif
  .endif
  ret
GitDiffDone endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitDiffStep
; Purpose:    Go to the next or the previous change.
; Arguments:  Arg1: -> GitView.
;             Arg2: 1 or -1.
; Return:     Nothing.

GitDiffStep proc uses xbx xdi pView:POINTER, sdStep:SDWORD
  local dRows:DWORD, dPrevious:DWORD

  mov xdi, pView
  m2m dRows, [xdi].$Obj(GitView).dCount, eax
  mov ebx, [xdi].$Obj(GitView).dSel
  .if ebx == -1 && sdStep == -1
    ret
  .endif
  .while TRUE
    add ebx, sdStep
    .if ebx >= dRows
      invoke MessageBeep, MB_OK
      ret
    .endif
    invoke GvRow, xdi, ebx
    .if [xax].GVROW.dType == GVR_ADD || [xax].GVROW.dType == GVR_DEL
      ;Only the first line of a change
      .break .if ebx == 0
      lea eax, [ebx - 1]
      invoke GvRow, xdi, eax
      .break .if [xax].GVROW.dType != GVR_ADD && [xax].GVROW.dType != GVR_DEL
    .endif
  .endw
  ;Some lines around it are visible too
  mov eax, ebx
  add eax, 12
  .if eax >= dRows
    mov eax, dRows
    dec eax
  .endif
  OCall xdi::GitView.ShowRow, eax
  mov eax, ebx
  sub eax, 4
  .if SDWORD ptr eax < 0
    xor eax, eax
  .endif
  OCall xdi::GitView.ShowRow, eax
  invoke GvSelect, xdi, ebx
  ret
GitDiffStep endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitOpenFile
; Purpose:    Open a file in the editor.
; Arguments:  Arg1: -> Path in the repository.
;             Arg2: Line number or zero.
; Return:     Nothing.

GitOpenFile proc uses xbx pPath:PSTRING, dLine:DWORD
  local cPath[ADE_PATH_CHARS]:CHR

  invoke GitFullPath, addr cPath, pPath
  invoke PathFileExists, addr cPath
  .if eax == FALSE
    invoke GitBox, $OfsCStr("The file does not exist any more"), addr cPath, NULL, MB_OK or MB_ICONINFORMATION
  .else
    OCall $ObjTmpl(Application)::Application.LaunchEditor, addr cPath, SW_SHOW
    .if xax != NULL && dLine != 0
      mov xbx, xax
      dec dLine
      mov eax, dLine
      .if eax < [xbx].$Obj(Editor).Lines.dCount
        invoke BmShowLine, xbx, dLine
      .endif
    .endif
  .endif
  ret
GitOpenFile endp

; ==================================================================================================
;    History
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  GitHistLoad
; Purpose:    Read the history.
; Arguments:  None.
; Return:     Nothing.

GitHistLoad proc uses xbx
  local cText[64]:CHR

  .if pGitHistWnd != NULL && cGitRoot[0] != 0
    invoke GitJobPending, GJ_LOG, FALSE
    .if eax == FALSE
      mov xbx, $invoke(GitJobNew, GJ_LOG, addr cGitRoot)
      invoke GitCmdNew, xbx, GCF_GOON, $OfsCStr("--literal-pathspecs log -z --date-order --no-color --no-show-signature --date=format:%Y-%m-%d_%H:%M --format=%H%x1f%P%x1f%an%x1f%ad%x1f%D%x1f%s")
      invoke wsprintf, addr cText, $OfsCStr(" -n %u"), GIT_COMMITS_MAX
      invoke GitCmdAdd, xbx, addr cText
      .if dGitHistAll != FALSE
        invoke GitCmdAdd, xbx, $OfsCStr(" --branches --remotes --tags")
      .endif
      invoke GitCmdAdd, xbx, $OfsCStr(" HEAD")
      .if dGitHistFile != FALSE && cGitHistFile[0] != 0
        mov [xbx].GITJOB.dParam, TRUE
        invoke GitCmdAdd, xbx, $OfsCStr(" --")
        invoke GitCmdArg, xbx, addr cGitHistFile
      .endif
      invoke GitCmdNew, xbx, GCF_GOON, $OfsCStr("rev-list --branches HEAD --not --remotes")
      invoke GitJobStart, xbx
    .endif
  .endif
  ret
GitHistLoad endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitLaneFind
; Purpose:    Find the lane that waits for a commit.
; Arguments:  Arg1: -> Hash (40 bytes) or NULL = free lane.
;             Arg2: First lane.
; Return:     eax = Lane or -1.

GitLaneFind proc uses xbx xdi pHash:POINTER, dFirst:DWORD
  mov ebx, dFirst
  .while ebx < GIT_LANES
    imul eax, ebx, 40
    lea xdi, cGitLanes
    add xdi, xax
    .if pHash == NULL
      .if BYTE ptr [xdi] == 0
        mov eax, ebx
        ret
      .endif
    .elseif BYTE ptr [xdi] != 0
      invoke MemComp, xdi, pHash, 40
      .if eax == 0
        mov eax, ebx
        ret
      .endif
    .endif
    inc ebx
  .endw
  mov eax, -1
  ret
GitLaneFind endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitLaneSet
; Purpose:    Set the commit that a lane waits for.
; Arguments:  Arg1: Lane.
;             Arg2: -> Hash (40 bytes) or NULL = nothing.
; Return:     Nothing.

GitLaneSet proc uses xdi dLane:DWORD, pHash:POINTER
  imul eax, dLane, 40
  lea xdi, cGitLanes
  add xdi, xax
  .if pHash == NULL
    mov BYTE ptr [xdi], 0
  .else
    invoke MemClone, xdi, pHash, 40
  .endif
  ret
GitLaneSet endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitLaneMask
; Purpose:    Get the used lanes.
; Arguments:  None.
; Return:     eax = Bits.

GitLaneMask proc
  xor eax, eax
  mov ecx, GIT_LANES
  lea xdx, cGitLanes
  add xdx, (GIT_LANES - 1)*40
  .while ecx != 0
    shl eax, 1
    .if BYTE ptr [xdx] != 0
      or eax, 1
    .endif
    sub xdx, 40
    dec ecx
  .endw
  ret
GitLaneMask endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitGraph
; Purpose:    Compute the graph at a commit.
; Arguments:  Arg1: -> GitView.
;             Arg2: -> GVROW.
;             Arg3: -> Hash (40 bytes).
;             Arg4: -> Parents (40 bytes each, separated by spaces).
;             Arg5: Number of bytes.
; Return:     Nothing.

GitGraph proc uses xbx xdi xsi pView:POINTER, pRow:PGVROW, pHash:POINTER, pParents:POINTER, dBytes:DWORD
  local dLane:DWORD, dFirst:DWORD

  mov xsi, pRow
  mov [xsi].GVROW.dLanesUp, $32($invoke(GitLaneMask))
  mov dLane, $32($invoke(GitLaneFind, pHash, 0))
  .if eax == -1
    invoke GitLaneFind, NULL, 0
    .if eax == -1                                       ;Too many lanes
      mov eax, GIT_LANES - 1
    .endif
    mov dLane, eax
  .else
    ;Other lanes that end here
    invoke GitLaneSet, dLane, NULL
    mov ebx, dLane
    .while TRUE
      inc ebx
      invoke GitLaneFind, pHash, ebx
      .break .if eax == -1
      mov ebx, eax
      mov ecx, eax
      mov eax, 1
      shl eax, cl
      or [xsi].GVROW.dLanesIn, eax
      invoke GitLaneSet, ebx, NULL
    .endw
  .endif
  m2m [xsi].GVROW.dLane, dLane, eax

  ;Parents
  mov xdi, pParents
  mov dFirst, TRUE
  .while dBytes >= 40
    invoke GitLaneFind, xdi, 0
    mov ebx, eax
    .if eax == -1
      .if dFirst != FALSE
        mov ebx, dLane
      .else
        mov ebx, $32($invoke(GitLaneFind, NULL, 0))
      .endif
      .if ebx != -1
        invoke GitLaneSet, ebx, xdi
      .endif
    .endif
    .if ebx != -1 && ebx != dLane
      mov ecx, ebx
      mov eax, 1
      shl eax, cl
      or [xsi].GVROW.dLanesOut, eax
    .endif
    .if dFirst == FALSE
      or [xsi].GVROW.dState, GVS_MERGE
    .endif
    mov dFirst, FALSE
    add xdi, 41
    .break .if dBytes < 41
    sub dBytes, 41
  .endw
  mov [xsi].GVROW.dLanesDown, $32($invoke(GitLaneMask))

  ;Width of the graph
  or eax, [xsi].GVROW.dLanesUp
  .if eax != 0
    bsr eax, eax
  .endif
  .if eax < dLane
    mov eax, dLane
  .endif
  inc eax
  mov xcx, pView
  .if eax > [xcx].$Obj(GitView).dLaneCount
    mov [xcx].$Obj(GitView).dLaneCount, eax
  .endif
  ret
GitGraph endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitHistDone
; Purpose:    Show the history that git reported.
; Arguments:  Arg1: -> GITJOB (GJ_LOG).
; Return:     Nothing.

GitHistDone proc uses xbx xdi xsi pJob:PGITJOB
  local pPos:POINTER, pEnd:POINTER, pItem:POINTER, pItemEnd:POINTER, pHash:POINTER, pParents:POINTER
  local dParents:DWORD, pSub:POINTER, dField:DWORD, pLocal:POINTER, dLocal:DWORD, cOld[72]:CHR, dSelect:DWORD
  local pField:POINTER, dLen:DWORD, dHash:DWORD

  .if pGitHistWnd == NULL
    ret
  .endif
  mov xcx, pGitHistWnd
  mov xsi, [xcx].$Obj(GitWnd).pView
  mov cOld[0], 0
  invoke GvSelRow, xsi
  .if xax != NULL
    invoke StrCCopy, addr cOld, [xax].GVROW.pText4, 71
  .endif
  invoke GvClear, xsi
  invoke MemZero, addr cGitLanes, sizeof(cGitLanes)
  mov dSelect, 0

  invoke GitCmdPtr, pJob, 1
  m2m pLocal, [xax].GITCMD.pOut, xcx
  m2m dLocal, [xax].GITCMD.dOut, ecx
  invoke GitCmdPtr, pJob, 0
  mov xdi, xax
  mov xax, [xdi].GITCMD.pOut
  .if xax != NULL
    mov pPos, xax
    mov ecx, [xdi].GITCMD.dOut
    add xax, xcx
    mov pEnd, xax
    .while TRUE
      mov xax, pPos
      .break .if xax >= pEnd
      invoke GitField, addr pPos, pEnd, 0
      .continue .if ecx < 40
      mov pItem, xax
      add xcx, xax
      mov pItemEnd, xcx
      mov xbx, $invoke(GvAdd, xsi, GVR_COMMIT)
      mov dField, 0
      .while dField < 6
        invoke GitField, addr pItem, pItemEnd, 1Fh
        mov pField, xax
        mov dLen, ecx
        invoke GvText, xsi, pField, dLen, 0
        mov ecx, dField
        .if ecx == 0
          mov [xbx].GVROW.pText4, xax
          m2m pHash, pField, xax
          m2m dHash, dLen, eax
        .elseif ecx == 1
          mov [xbx].GVROW.pText6, xax
          m2m pParents, pField, xax
          m2m dParents, dLen, eax
        .elseif ecx == 2
          mov [xbx].GVROW.pText2, xax
        .elseif ecx == 3
          mov [xbx].GVROW.pText3, xax
          invoke GitSlashes, xax, "_", " "
        .elseif ecx == 4
          mov [xbx].GVROW.pText5, xax
        .else
          mov [xbx].GVROW.pText, xax
        .endif
        inc dField
      .endw
      mov xdi, pJob
      .if [xdi].GITJOB.dParam == FALSE && dHash == 40
        invoke GitGraph, xsi, xbx, pHash, pParents, dParents
      .else
        mov [xsi].$Obj(GitView).dLaneCount, 1           ;Gaps between the commits: only points
      .endif
      ;Only on this PC?
      .if pLocal != NULL && dHash == 40
        mov xdi, pLocal
        mov ecx, dLocal
        add xcx, xdi
        mov pSub, xcx
        .while TRUE
          lea xax, [xdi + 40]
          .break .if xax > pSub
          mov eax, DWORD ptr [xdi]
          mov xcx, pHash
          .if eax == DWORD ptr [xcx]
            invoke MemComp, xdi, pHash, 40
            .if eax == 0
              or [xbx].GVROW.dState, GVS_UNPUSHED
              .break
            .endif
          .endif
          add xdi, 41
        .endw
      .endif
      .if cOld[0] != 0
        invoke StrCompW, addr cOld, [xbx].GVROW.pText4
        .if eax == 0
          m2m dSelect, [xsi].$Obj(GitView).dCount, eax
          dec dSelect
        .endif
      .endif
    .endw
  .endif
  .if [xsi].$Obj(GitView).dCount != 0
    m2m [xsi].$Obj(GitView).dSel, dSelect, eax
  .endif
  invoke GitHistFilter, pGitHistWnd
  ret
GitHistDone endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitHistDetail
; Purpose:    Read the text and the files of the selected commit.
; Arguments:  Arg1: -> GitWnd.
; Return:     Nothing.

GitHistDetail proc uses xbx xdi pWnd:POINTER
  mov xbx, pWnd
  invoke GvSelRow, [xbx].$Obj(GitWnd).pView
  .if xax != NULL
    mov xdi, xax
    invoke StrCompW, addr [xbx].$Obj(GitWnd).cHash, [xdi].GVROW.pText4
    .if eax != 0
      invoke StrCCopy, addr [xbx].$Obj(GitWnd).cHash, [xdi].GVROW.pText4, 71
      invoke SetWindowText, [xbx].$Obj(GitWnd).hInfo, [xdi].GVROW.pText
      invoke GvClear, [xbx].$Obj(GitWnd).pFiles
      invoke GvChanged, [xbx].$Obj(GitWnd).pFiles
      mov xdi, $invoke(GitJobNew, GJ_DETAIL, addr cGitRoot)
      invoke StrCopy, addr [xdi].GITJOB.cHash, addr [xbx].$Obj(GitWnd).cHash
      invoke GitCmdNew, xdi, 0, $OfsCStr("show -s --no-show-signature --format=%an,%x20%ad%x0a%B --date=format:%Y-%m-%d_%H:%M")
      invoke GitCmdArg, xdi, addr [xdi].GITJOB.cHash
      invoke GitCmdNew, xdi, 0, $OfsCStr("show --format= --numstat -z -m --first-parent --no-renames --no-ext-diff --no-textconv")
      invoke GitCmdArg, xdi, addr [xdi].GITJOB.cHash
      invoke GitJobStart, xdi
    .endif
  .else
    mov [xbx].$Obj(GitWnd).cHash[0], 0
    invoke SetWindowText, [xbx].$Obj(GitWnd).hInfo, $OfsCStr("")
    invoke GvClear, [xbx].$Obj(GitWnd).pFiles
    invoke GvChanged, [xbx].$Obj(GitWnd).pFiles
  .endif
  ret
GitHistDetail endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitDetailDone
; Purpose:    Show the text and the files of a commit.
; Arguments:  Arg1: -> GITJOB (GJ_DETAIL).
; Return:     Nothing.

GitDetailDone proc uses xbx xdi xsi pJob:PGITJOB
  local pText:POINTER, pCrLf:POINTER

  mov xbx, pGitHistWnd
  mov xdi, pJob
  .if xbx != NULL
    invoke StrCompW, addr [xbx].$Obj(GitWnd).cHash, addr [xdi].GITJOB.cHash
    .if eax == 0
      invoke GitCmdPtr, xdi, 0
      .if [xax].GITCMD.dOut != 0
        mov pText, $invoke(GitText, [xax].GITCMD.pOut, [xax].GITCMD.dOut)
        ;The control needs CR and LF
        invoke StrLength, pText
        lea eax, [4*eax + 8]
        MemAlloc eax
        mov pCrLf, xax
        mov xcx, xax
        mov xsi, pText
        xor edx, edx                                    ;First line: _ between date and time
        .while CHR ptr [xsi] != 0
          mov ax, CHR ptr [xsi]
          .if ax == 10
            mov CHR ptr [xcx], 13
            add xcx, sizeof(CHR)
            inc edx
          .elseif ax == "_" && edx == 0
            mov ax, " "
          .endif
          .if ax != 13
            mov CHR ptr [xcx], ax
            add xcx, sizeof(CHR)
          .endif
          add xsi, sizeof(CHR)
        .endw
        mov CHR ptr [xcx], 0
        invoke SetWindowText, [xbx].$Obj(GitWnd).hInfo, pCrLf
        MemFree pCrLf
        MemFree pText
      .endif
      mov xsi, [xbx].$Obj(GitWnd).pFiles
      invoke GvClear, xsi
      invoke GitCmdPtr, xdi, 1
      invoke GitParseCounts, xsi, xax, GCM_APPEND
      invoke GitCountStart, xsi, addr [xdi].GITJOB.cHash, 0
      mov [xsi].$Obj(GitView).dTopRow, 0
      invoke GvChanged, xsi
    .endif
  .endif
  ret
GitDetailDone endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitHistFilter
; Purpose:    Show only the commits that contain the search text.
; Arguments:  Arg1: -> GitWnd.
; Return:     Nothing.

GitHistFilter proc uses xbx xdi xsi pWnd:POINTER
  local cSearch[128]:CHR, dRow:DWORD, dNewSel:DWORD, dOldSel:DWORD, pRow:POINTER

  mov xbx, pWnd
  mov xsi, [xbx].$Obj(GitWnd).pView
  mov cSearch[0], 0
  invoke GetWindowText, [xbx].$Obj(GitWnd).hHead, addr cSearch, lengthof cSearch

  ;Row of the selection in the whole list
  mov eax, [xsi].$Obj(GitView).dSel
  .if [xsi].$Obj(GitView).pIndex != NULL
    .if eax < [xsi].$Obj(GitView).dShown
      mov xcx, [xsi].$Obj(GitView).pIndex
      mov eax, DWORD ptr [xcx + 4*xax]
    .else
      mov eax, -1
    .endif
    mov dOldSel, eax
    MemFree [xsi].$Obj(GitView).pIndex
    m2z [xsi].$Obj(GitView).pIndex
    mov eax, dOldSel
  .endif
  mov dOldSel, eax
  mov dNewSel, eax
  .if cSearch[0] != 0 && [xsi].$Obj(GitView).dCount != 0
    mov eax, [xsi].$Obj(GitView).dCount
    shl eax, 2
    MemAlloc eax
    mov xdi, xax
    mov dRow, 0
    mov dNewSel, -1
    xor ebx, ebx
    .while TRUE
      mov eax, dRow
      .break .if eax >= [xsi].$Obj(GitView).dCount
      mov pRow, $invoke(GvRow, xsi, dRow)
      mov xcx, xax
      invoke StrStrIW, [xcx].GVROW.pText, addr cSearch
      .if xax == NULL
        mov xcx, pRow
        invoke StrStrIW, [xcx].GVROW.pText2, addr cSearch
      .endif
      .if xax == NULL
        mov xcx, pRow
        invoke StrStrIW, [xcx].GVROW.pText4, addr cSearch
      .endif
      .if xax == NULL
        mov xcx, pRow
        invoke StrStrIW, [xcx].GVROW.pText5, addr cSearch
      .endif
      .if xax != NULL
        mov eax, dRow
        mov DWORD ptr [xdi + 4*xbx], eax
        .if eax == dOldSel
          mov dNewSel, ebx
        .endif
        inc ebx
      .endif
      inc dRow
    .endw
    mov [xsi].$Obj(GitView).pIndex, xdi
    mov [xsi].$Obj(GitView).dShown, ebx
    .if ebx != 0 && dNewSel == -1
      mov dNewSel, 0
    .endif
  .endif
  m2m [xsi].$Obj(GitView).dSel, dNewSel, eax
  invoke GvChanged, xsi
  .if dNewSel != -1
    OCall xsi::GitView.ShowRow, dNewSel
  .endif
  invoke GitHistDetail, pWnd
  ret
GitHistFilter endp

; ==================================================================================================
;    GitWnd implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  GitCtl
; Purpose:    Create a control.
; Arguments:  Arg1: Parent window HANDLE.
;             Arg2: -> Window class name.
;             Arg3: -> Text or NULL.
;             Arg4: Style.
;             Arg5: Control ID.
;             Arg6: -> NeoTooltip.
;             Arg7: -> Tooltip text or NULL.
; Return:     xax = Control HANDLE.

GitCtl proc uses xbx hParent:HWND, pClass:PSTRING, pText:PSTRING, dStyle:DWORD, xID:XWORD, pTip:POINTER, pTipText:PSTRING
  or dStyle, WS_CHILD or WS_VISIBLE or WS_CLIPSIBLINGS
  invoke CreateWindowEx, 0, pClass, pText, dStyle, 0, 0, 0, 0, hParent, xID, hInstance, NULL
  mov xbx, xax
  .if pTipText != NULL && pTip != NULL
    OCall pTip::NeoTooltip.AddWndTip, xbx, pTipText
  .endif
  mov xax, xbx
  ret
GitCtl endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitTipNew
; Purpose:    Create the tooltip control of a window.
; Arguments:  Arg1: Window HANDLE.
; Return:     xax -> NeoTooltip.

GitTipNew proc uses xbx hWnd:HWND
  New NeoTooltip
  mov xbx, xax
  OCall xbx::NeoTooltip.Init, NULL, hWnd, 0
  OCall xbx::NeoTooltip.Scale, GIT_TIP_WIDTH
  invoke SendMessage, [xbx].$Obj(NeoTooltip).hWnd, TTM_SETMAXTIPWIDTH, 0, eax
  mov xax, xbx
  ret
GitTipNew endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitPlace
; Purpose:    Place a control. Its size is never negative.
; Arguments:  Arg1: Control HANDLE.
;             Arg2-5: X, Y, width, height.
; Return:     Nothing.

GitPlace proc hCtl:HWND, sdPosX:SDWORD, sdPosY:SDWORD, sdWidth:SDWORD, sdHeight:SDWORD
  .if sdWidth < 0
    mov sdWidth, 0
  .endif
  .if sdHeight < 0
    mov sdHeight, 0
  .endif
  invoke SetWindowPos, hCtl, 0, sdPosX, sdPosY, sdWidth, sdHeight, SWP_NOZORDER or SWP_NOACTIVATE
  ret
GitPlace endp

; --------------------------------------------------------------------------------------------------
; Methods:    GitWnd.ClpBrdCopy / ClpBrdCut / ClpBrdDelete / ClpBrdPaste / ManageEditCmds / Print / Save
; Purpose:    Commands of ADE for every MDI child. This window has nothing to edit, print or save.

Method GitWnd.ClpBrdCopy
  invoke GetFocus
  .if xax != 0
    invoke SendMessage, xax, WM_COPY, 0, 0
  .endif
MethodEnd

Method GitWnd.ClpBrdCut
MethodEnd

Method GitWnd.ClpBrdDelete
MethodEnd

Method GitWnd.ClpBrdPaste
MethodEnd

Method GitWnd.ManageEditCmds
MethodEnd

Method GitWnd.Print
  invoke MessageBeep, MB_OK
MethodEnd

Method GitWnd.Save
  mov eax, IDYES
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     GitWnd.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method GitWnd.Done, uses xbx xdi xsi
  SetObject xsi
  .if xsi == pGitDiffWnd
    m2z pGitDiffWnd
  .elseif xsi == pGitHistWnd
    m2z pGitHistWnd
  .endif
  .if [xsi].pTip != NULL
    Destroy [xsi].pTip
    m2z [xsi].pTip
  .endif
  .if [xsi].pView != NULL
    Destroy [xsi].pView
    m2z [xsi].pView
  .endif
  .if [xsi].pFiles != NULL
    Destroy [xsi].pFiles
    m2z [xsi].pFiles
  .endif
  mov xdi, [xsi].pOwner
  mov xbx, [xdi].$Obj(ClientWnd).pOwner
  ACall xsi.Done
  .if [xdi].$Obj(ClientWnd).dChildCount == 0            ;No more child windows
    OCall xbx::Application.ManageGuiCmds, 0
    invoke AppMenuSet, [xbx].$Obj(Application).hMenuInit
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     GitWnd.Init
; Purpose:    Create the window.
; Arguments:  Arg1: -> ClientWnd.
;             Arg2: GWK_xxx.
; Return:     eax = TRUE if succeeded. The window is still hidden.

Method GitWnd.Init, uses xbx xdi xsi, pOwner:POINTER, dKind:DWORD
  local dStyle:DWORD, pTitle:PSTRING, hWin:HWND

  SetObject xsi
  ACall xsi.Init, pOwner                                ;hWnd is set in WndProc
  m2m [xsi].dKind, dKind, eax
  mov xdi, pOwner
  mov dStyle, 0
  invoke SendMessage, [xdi].$Obj(ClientWnd).hWnd, WM_MDIGETACTIVE, 0, 0
  .if xax != 0
    invoke IsZoomed, xax
    .if eax != FALSE
      mov dStyle, WS_MAXIMIZE                           ;Like Editor.Init
      invoke CwFreeze, xdi, 0
      .if eax != FALSE
        inc [xdi].$Obj(ClientWnd).dThawPending
        invoke SetTimer, [xdi].$Obj(ClientWnd).hWnd, CW_THAW_TIMER, 1, NULL
      .endif
    .endif
  .endif
  .if dKind == GWK_CHANGES
    c2m pTitle, $OfsCStr("Changes"), xax
  .else
    c2m pTitle, $OfsCStr("History"), xax
  .endif
  or dStyle, WS_CLIPCHILDREN
  invoke CreateMDIWindowW, offset szGitWndClass, pTitle, dStyle, \
                           CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, \
                           [xdi].$Obj(ClientWnd).hWnd, hInstance, pSelf
  .if xax == NULL
    xor eax, eax
    ExitMethod
  .endif
  mov hWin, xax
  invoke ShowWindow, hWin, SW_HIDE
  .if [xdi].$Obj(ClientWnd).dChildCount == 1            ;First child window
    mov xbx, [xdi].$Obj(ClientWnd).pOwner
    invoke SendMessage, [xbx].$Obj(Application).hWnd, WM_CANCELMODE, 0, 0
    invoke AppMenuSet, [xbx].$Obj(Application).hMenuChild
    OCall xbx::Application.ManageGuiCmds, [xsi].hWnd
  .endif

  mov [xsi].pTip, $invoke(GitTipNew, hWin)
  mov xbx, xax
  .if dKind == GWK_CHANGES
    mov pGitDiffWnd, xsi
    mov [xsi].hHead, $invoke(GitCtl, hWin, offset szNeoLabelClass, NULL, SS_NOPREFIX or SS_CENTERIMAGE or SS_PATHELLIPSIS, IDC_GIT_TITLE, xbx, NULL)
    invoke GitCtl, hWin, offset szNeoButtonClass, $OfsCStr("Previous"), WS_TABSTOP, IDC_GIT_PREV, xbx, $OfsCStr("Go to the previous change in this file")
    invoke GitCtl, hWin, offset szNeoButtonClass, $OfsCStr("Next"), WS_TABSTOP, IDC_GIT_NEXT, xbx, $OfsCStr("Go to the next change in this file")
    invoke GitCtl, hWin, offset szNeoButtonClass, $OfsCStr("Open in editor"), WS_TABSTOP, IDC_GIT_OPEN, xbx, $OfsCStr("Open the file at the selected line")
    invoke GitCtl, hWin, offset szNeoButtonClass, $OfsCStr("Discard..."), WS_TABSTOP, IDC_GIT_DISCARD, xbx, $OfsCStr("Go back to the last commit. The present file goes to the recycle bin first.")
    mov [xsi].pView, $invoke(GvCreate, xsi, hWin, IDC_GIT_VIEW, GVK_DIFF)
  .else
    mov pGitHistWnd, xsi
    mov [xsi].hHead, $invoke(GitCtl, hWin, offset szNeoEditClass, NULL, WS_TABSTOP or ES_AUTOHSCROLL, IDC_GIT_SEARCH, xbx, $OfsCStr("Shows only the commits that contain this text in message, author, branch, tag or number"))
    invoke SendMessage, [xsi].hHead, EM_SETCUEBANNER, TRUE, $OfsCStrW("Search text, author or number")
    invoke GitCtl, hWin, offset szNeoCheckBoxClass, $OfsCStr("All branches"), WS_TABSTOP or BS_AUTOCHECKBOX, IDC_GIT_ALL, xbx, $OfsCStr("Shows also the commits of the other branches and of GitHub")
    invoke GitCtl, hWin, offset szNeoCheckBoxClass, $OfsCStr("Only one file"), WS_TABSTOP or BS_AUTOCHECKBOX, IDC_GIT_ONEFILE, xbx, $OfsCStr("Shows only the commits that changed the file selected in the GitHub tab or open in the editor")
    mov [xsi].pView, $invoke(GvCreate, xsi, hWin, IDC_GIT_VIEW, GVK_LOG)
    c2m [xax].$Obj(GitView).pEmptyText, $OfsCStr("No commits found."), xcx
    mov [xsi].hInfo, $invoke(GitCtl, hWin, offset szNeoMemoClass, NULL, WS_TABSTOP or ES_MULTILINE or ES_READONLY or WS_VSCROLL, IDC_GIT_INFO, xbx, NULL)
    invoke GitCtl, hWin, offset szNeoButtonClass, $OfsCStr("New branch from here..."), WS_TABSTOP, IDC_GIT_NEWBR, xbx, $OfsCStr("Creates a branch that begins at the selected commit. Your files stay as they are.")
    invoke GitCtl, hWin, offset szNeoButtonClass, $OfsCStr("Undo with a new commit..."), WS_TABSTOP, IDC_GIT_REVERT, xbx, $OfsCStr("Takes the changes of the selected commit back. The history stays complete.")
    invoke GitCtl, hWin, offset szNeoButtonClass, $OfsCStr("Show on GitHub"), WS_TABSTOP, IDC_GIT_WEB, xbx, $OfsCStr("Opens the page of the selected commit in the browser")
    mov [xsi].pFiles, $invoke(GvCreate, xsi, hWin, IDC_GIT_FILES, GVK_FILES)
  .endif
  invoke SendMessage, hWin, WM_SIZE, SIZE_RESTORED, 0
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     GitWnd.OnGitCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method GitWnd.OnGitCommand, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local dCode:DWORD, cHash[72]:CHR

  SetObject xsi
  mov xax, wParam
  movzx ebx, ax
  shr eax, 16
  mov dCode, eax
  .if ebx == IDC_GIT_SEARCH
    .if dCode == EN_CHANGE
      invoke GitHistFilter, xsi
    .endif
  .elseif dCode == BN_CLICKED
    .if ebx == IDC_GIT_PREV
      invoke GitDiffStep, [xsi].pView, -1
    .elseif ebx == IDC_GIT_NEXT
      invoke GitDiffStep, [xsi].pView, 1
    .elseif ebx == IDC_GIT_OPEN
      xor edi, edi
      mov xax, [xsi].pView
      mov ebx, [xax].$Obj(GitView).dSel
      .while ebx != -1 && edi == 0                      ;A deleted line has no number: next line
        invoke GvRow, [xsi].pView, ebx
        .break .if xax == NULL
        mov edi, [xax].GVROW.dNum2
        inc ebx
      .endw
      invoke GitOpenFile, addr [xsi].cFile, edi
    .elseif ebx == IDC_GIT_DISCARD
      .if [xsi].cHash[0] == 0
        invoke GitDiscard, addr [xsi].cFile, [xsi].dMark
      .endif
    .elseif ebx == IDC_GIT_ALL
      invoke SendMessage, lParam, BM_GETCHECK, 0, 0
      mov dGitHistAll, eax
      invoke GitHistLoad
    .elseif ebx == IDC_GIT_ONEFILE
      invoke SendMessage, lParam, BM_GETCHECK, 0, 0
      mov dGitHistFile, eax
      .if eax != FALSE
        invoke GitHistChoose
        .if eax == FALSE
          m2z dGitHistFile
          invoke SendMessage, lParam, BM_SETCHECK, BST_UNCHECKED, 0
        .endif
      .endif
      invoke GitHistTitle
      invoke GitHistLoad
    .elseif [xsi].cHash[0] != 0
      invoke StrCopy, addr cHash, addr [xsi].cHash
      .if ebx == IDC_GIT_NEWBR
        invoke GitNewBranch, addr cHash
      .elseif ebx == IDC_GIT_WEB
        invoke GitShowWeb, addr cHash
      .elseif ebx == IDC_GIT_REVERT
        invoke GitReady
        .if eax != FALSE
          invoke GvSelRow, [xsi].pView
          .if xax != NULL && ([xax].GVROW.dState & GVS_MERGE)
            invoke GitBox, $OfsCStr("Merge commit"), $OfsCStr("A commit that joins two sides can't be taken back here."), NULL, MB_OK or MB_ICONINFORMATION
          .elseif xax != NULL
            invoke StrCCopy, addr cGitText, [xax].GVROW.pText, 500
            invoke StrCat, addr cGitText, $OfsCStr(13, 10, 13, 10, "A new commit takes these changes back. If newer changes don't allow it, nothing happens.")
            invoke GitBox, $OfsCStr("Undo this commit?"), addr cGitText, $OfsCStr("Undo|Cancel"), MB_OKCANCEL or MB_ICONQUESTION
            .if eax == IDOK
              invoke GitSaveEditors, $OfsCStr("Undo changes files on the disk")
              .if eax != FALSE
                invoke GitAction, $OfsCStr("The commit was not undone"), $OfsCStr("revert --no-edit"), addr cHash, NULL, $OfsCStr("revert --abort")
              .endif
            .endif
          .endif
        .endif
      .endif
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     GitWnd.OnGitErase
; Purpose:    Event procedure for WM_ERASEBKGND message.
; Arguments:  Arg1: First message parameter (HDC).
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method GitWnd.OnGitErase, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Rct:RECT

  SetObject xsi
  invoke GetClientRect, [xsi].hWnd, addr Rct
  invoke FillRect, wParam, addr Rct, hAdeThemeBrush
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     GitWnd.OnGitFocus
; Purpose:    Event procedure for WM_SETFOCUS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method GitWnd.OnGitFocus, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].pView != NULL
    mov xax, [xsi].pView
    invoke SetFocus, [xax].$Obj(GitView).hWnd
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     GitWnd.OnGitNotify
; Purpose:    Event procedure for WM_NOTIFY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter, -> NMHDR.
; Return:     eax = Zero.

Method GitWnd.OnGitNotify, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  mov edi, [xbx].NMHDR.code
  .if [xbx].NMHDR.idFrom == IDC_GIT_VIEW
    .if [xsi].dKind == GWK_HISTORY
      .if edi == NM_CLICK || edi == GVN_SELECT || edi == NM_DBLCLK
        invoke GitHistDetail, xsi
      .endif
    .elseif edi == NM_DBLCLK || edi == NM_RETURN
      invoke PostMessage, [xsi].hWnd, WM_COMMAND, IDC_GIT_OPEN, 0
    .endif
  .elseif [xbx].NMHDR.idFrom == IDC_GIT_FILES
    .if edi == NM_CLICK || edi == NM_DBLCLK || edi == NM_RETURN
      invoke GvSelRow, [xsi].pFiles
      .if xax != NULL
        mov xbx, xax                                    ;32-bit: addr uses eax
        invoke GitShowChanges, [xbx].GVROW.pText, [xbx].GVROW.dMark, addr [xsi].cHash
      .endif
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     GitWnd.OnSize
; Purpose:    Event procedure for WM_SIZE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method GitWnd.OnSize, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Rct:RECT, dGap:DWORD, dBar:DWORD, dHigh:DWORD, dRight:DWORD, dTop:DWORD, dWide:DWORD, dSplit:DWORD, dSide:DWORD, dBtn:DWORD
  local hCtl:HWND, dRest:DWORD

  GwPlaceRight macro CtlID:req, Width:req
    mov hCtl, $invoke(GetDlgItem, [xsi].hWnd, CtlID)
    mov dWide, $32($invoke(AdeScale, Width))
    mov eax, dRight
    sub eax, dWide
    mov dRight, eax
    invoke GitPlace, hCtl, dRight, dGap, dWide, dBar
    mov eax, dGap
    sub dRight, eax
  endm

  SetObject xsi
  .if [xsi].pView != NULL && wParam != SIZE_MINIMIZED && ([xsi].dKind == GWK_CHANGES || [xsi].pFiles != NULL)
    invoke GetClientRect, [xsi].hWnd, addr Rct
    mov dGap, $32($invoke(AdeScale, 5))
    mov dBar, $32($invoke(AdeScale, 26))
    mov eax, Rct.right
    sub eax, dGap
    mov dRight, eax
    mov eax, dGap
    add eax, eax
    add eax, dBar
    mov dTop, eax
    .if [xsi].dKind == GWK_CHANGES
      .if [xsi].cHash[0] == 0
        GwPlaceRight IDC_GIT_DISCARD, 84
      .endif
      GwPlaceRight IDC_GIT_OPEN, 110
      GwPlaceRight IDC_GIT_NEXT, 60
      GwPlaceRight IDC_GIT_PREV, 80
      mov eax, dRight
      sub eax, dGap
      mov dWide, eax
      invoke GitPlace, [xsi].hHead, dGap, dGap, dWide, dBar
      mov eax, Rct.bottom
      sub eax, dTop
      mov dHigh, eax
      mov xax, [xsi].pView
      invoke GitPlace, [xax].$Obj(GitView).hWnd, 0, dTop, Rct.right, dHigh
    .else
      GwPlaceRight IDC_GIT_ONEFILE, 110
      GwPlaceRight IDC_GIT_ALL, 110
      mov eax, dRight
      sub eax, dGap
      mov dWide, eax
      invoke GitPlace, [xsi].hHead, dGap, dGap, dWide, dBar
      ;Commits: 55 %
      mov eax, Rct.bottom
      sub eax, dTop
      .if SDWORD ptr eax < 0
        xor eax, eax
      .endif
      mov ecx, 55
      mul ecx
      mov ecx, 100
      div ecx
      mov dHigh, eax
      mov xax, [xsi].pView
      invoke GitPlace, [xax].$Obj(GitView).hWnd, 0, dTop, Rct.right, dHigh
      mov eax, dTop
      add eax, dHigh
      add eax, dGap
      mov dSplit, eax
      ;Text of the commit, buttons at the right side
      mov dSide, $32($invoke(AdeScale, 180))
      mov eax, Rct.right
      sub eax, dGap
      sub eax, dSide
      mov dRight, eax
      mov eax, dBar
      add eax, dGap
      imul eax, eax, 3
      mov dHigh, eax                                    ;Three buttons
      mov eax, dSplit
      mov dBtn, eax
      xor ebx, ebx
      .while ebx < 3
        lea eax, [ebx + IDC_GIT_NEWBR]
        mov hCtl, $invoke(GetDlgItem, [xsi].hWnd, eax)
        invoke GitPlace, hCtl, dRight, dBtn, dSide, dBar
        mov eax, dBar
        add eax, dGap
        add dBtn, eax
        inc ebx
      .endw
      mov eax, dRight
      sub eax, dGap
      sub eax, dGap
      mov dWide, eax
      mov eax, dHigh
      sub eax, dGap
      mov dRest, eax
      invoke GitPlace, [xsi].hInfo, dGap, dSplit, dWide, dRest
      mov eax, dSplit
      add eax, dHigh
      mov dSplit, eax
      mov eax, Rct.bottom
      sub eax, dSplit
      mov dHigh, eax
      mov xax, [xsi].pFiles
      invoke GitPlace, [xax].$Obj(GitView).hWnd, 0, dSplit, Rct.right, dHigh
    .endif
    invoke InvalidateRect, [xsi].hWnd, NULL, TRUE
  .endif
  .if lParam != 0
    invoke AppFrameThemeRequest                         ;Maximized or restored
    invoke DefMDIChildProc, [xsi].hWnd, WM_SIZE, wParam, lParam
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     GitWnd.Startup
; Purpose:    Register the window classes.
; Arguments:  None.
; Return:     Nothing.

Method GitWnd.Startup
  local WC:WNDCLASSEX

  invoke MemZero, addr WC, sizeof(WNDCLASSEX)
  mov WC.cbSize, sizeof WNDCLASSEX
  m2m WC.lpfnWndProc, $MethodAddr(GitWnd.WndProc), xax
  c2m WC.lpszClassName, offset szGitWndClass, xax
  m2m WC.hInstance, hInstance, xax
  mov WC.hIcon, $invoke(LoadIcon, hInstance, $OfsCStr("ICON_APP_CHILD"))
  mov WC.hCursor, $invoke(LoadCursor, 0, IDC_ARROW)
  invoke RegisterClassEx, addr WC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     GitWnd.UpdateStatusbar
; Purpose:    Show branch, commits and files in the status bar.
; Arguments:  None.
; Return:     Nothing.

Method GitWnd.UpdateStatusbar, uses xbx
  local cText[64]:CHR

  lea xbx, $ObjTmpl(Application).SBar
  OCall xbx::AdeStatusbar.SetPartText, 1, addr cGitBranch, SBT_SUNKEN
  invoke wsprintf, addr cText, $OfsCStr("%u to push"), dGitAhead
  OCall xbx::AdeStatusbar.SetPartText, 2, addr cText, SBT_SUNKEN
  invoke wsprintf, addr cText, $OfsCStr("%u files"), dGitFileCount
  OCall xbx::AdeStatusbar.SetPartText, 3, addr cText, SBT_SUNKEN
  OCall xbx::AdeStatusbar.SetPartText, 4, NULL, SBT_SUNKEN
  OCall xbx::AdeStatusbar.SetPartText, 5, NULL, SBT_SUNKEN
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     GitWnd.WndProc
; Purpose:    Processing of window messages, like Editor.WndProc.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result.

Method GitWnd.WndProc, uses xsi, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use:wParam lParam

  .if uMsg == WM_NCCREATE
    mov xax, lParam
    mov xcx, [xax].CREATESTRUCT.lpCreateParams
    mov xsi, [xcx].MDICREATESTRUCT.lParam
    mrm [xsi].$Obj(MdiChildWnd).hWnd, pSelf, xcx        ;pSelf = hWnd
    invoke SetWindowLongPtr, xcx, GWLP_USERDATA, xsi
  .else
    invoke GetWindowLongPtr, pSelf, GWLP_USERDATA
    test xax, xax
    jz @@DefProc
    mov xsi, xax
  .endif
  DispatchEvent <DefMDIChildProc, pSelf>
MethodEnd

; ==================================================================================================
;    Panel
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  GitHistChoose
; Purpose:    Find the file whose history is shown: the selected one of the panel if it has the focus or
;             if no file is open, otherwise that of the active editor.
; Arguments:  None.
; Return:     eax = TRUE if there is one.

GitHistChoose proc uses xbx xdi
  local cRoot[ADE_PATH_CHARS]:CHR

  xor ebx, ebx                                          ;-> Editor
  mov xcx, $ObjTmpl(Application).pClientWnd
  invoke GetWindow, [xcx].$Obj(ClientWnd).hWnd, GW_CHILD
  mov xdi, xax
  .while xdi != 0                                       ;First editor in the order of use
    invoke SendMessage, xdi, WM_GETOBJECTINSTANCE, 0, 0
    .if xax != NULL
      mov xbx, xax
      invoke GetObjectID, xbx
      .break .if eax == ADE_EditorID
      xor ebx, ebx
    .endif
    invoke GetWindow, xdi, GW_HWNDNEXT
    mov xdi, xax
  .endw
  invoke GetFocus
  mov xcx, pGitList
  .if xcx != NULL && (xax == [xcx].$Obj(GitView).hWnd || xbx == NULL)
    invoke GvSelRow, xcx
    .if xax != NULL && [xax].GVROW.dType == GVR_FILE
      invoke StrCCopy, addr cGitHistFile, [xax].GVROW.pText, ADE_PATH_CHARS - 1
      mov eax, TRUE
      ret
    .endif
  .endif
  .if xbx != NULL && [xbx].$Obj(Editor).pFullFileName != NULL
    invoke GitRootOf, [xbx].$Obj(Editor).pFullFileName, addr cRoot
    .if eax != FALSE
      invoke GitSetRepo, addr cRoot
      invoke StrLength, addr cRoot
      mov ecx, eax
      mov xax, [xbx].$Obj(Editor).pFullFileName
      lea xax, [xax + sizeof(CHR)*xcx]
      .while CHR ptr [xax] == "\"
        add xax, sizeof(CHR)
      .endw
      invoke StrCCopy, addr cGitHistFile, xax, ADE_PATH_CHARS - 1
      mov eax, TRUE
      ret
    .endif
  .endif
  invoke GitBox, $OfsCStr("Which file?"), $OfsCStr("Select a file in the GitHub tab or open one of this repository in the editor first."), NULL, MB_OK or MB_ICONINFORMATION
  xor eax, eax
  ret
GitHistChoose endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitHistTitle
; Purpose:    Set the title and the check box of the history.
; Arguments:  None.
; Return:     Nothing.

GitHistTitle proc uses xbx
  local cTitle[ADE_PATH_CHARS + 32]:CHR

  .if pGitHistWnd != NULL
    mov xbx, pGitHistWnd
    invoke StrCopy, addr cTitle, $OfsCStr("History")
    .if dGitHistFile != FALSE
      invoke StrCat, addr cTitle, $OfsCStr(": ")
      invoke PathFindFileNameW, addr cGitHistFile
      invoke StrCat, addr cTitle, xax
    .endif
    invoke SetWindowText, [xbx].$Obj(GitWnd).hWnd, addr cTitle
    invoke CheckDlgButton, [xbx].$Obj(GitWnd).hWnd, IDC_GIT_ONEFILE, dGitHistFile
    invoke DocTabsSync
  .endif
  ret
GitHistTitle endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitHistShow
; Purpose:    Show the history.
; Arguments:  Arg1: TRUE = of one file.
; Return:     Nothing.

GitHistShow proc dOneFile:DWORD
  .if dOneFile != FALSE
    invoke GitHistChoose
    .if eax == FALSE
      ret
    .endif
  .endif
  m2m dGitHistFile, dOneFile, eax
  invoke GitWndShow, GWK_HISTORY
  .if xax != NULL
    invoke GitHistTitle
    invoke GitHistLoad
  .endif
  ret
GitHistShow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitPanelLayout
; Purpose:    Place the controls of the panel.
; Arguments:  None.
; Return:     Nothing.

GitPanelLayout proc uses xbx xdi
  local Rct:RECT, dGap:DWORD, dBar:DWORD, dWide:DWORD, dThird:DWORD, dTop:DWORD, dMemo:DWORD, dBottom:DWORD, dHigh:DWORD
  local dLeft:DWORD

  .if pGitList != NULL && hGitCommit != 0
    invoke GetClientRect, hGitPanel, addr Rct
    mov dGap, $32($invoke(AdeScale, 5))
    mov dBar, $32($invoke(AdeScale, 26))
    mov dMemo, $32($invoke(AdeScale, 64))
    mov eax, Rct.right
    sub eax, dGap
    sub eax, dGap
    mov dWide, eax
    m2m dTop, dGap, eax
    invoke GitPlace, hGitRepo, dGap, dTop, dWide, dBar
    mov ebx, dBar
    add ebx, dGap                                       ;Height of a row
    add dTop, ebx
    invoke GitPlace, hGitBranch, dGap, dTop, dWide, dBar
    add dTop, ebx
    mov eax, dWide
    sub eax, dGap
    sub eax, dGap
    cdq
    mov ecx, 3
    idiv ecx
    mov dThird, eax
    invoke GitPlace, hGitFetch, dGap, dTop, dThird, dBar
    mov eax, dGap
    add eax, eax
    add eax, dThird
    mov dLeft, eax
    invoke GitPlace, hGitPull, dLeft, dTop, dThird, dBar
    mov eax, dGap
    add eax, dThird
    add dLeft, eax
    invoke GitPlace, hGitPush, dLeft, dTop, dThird, dBar
    add dTop, ebx
    invoke GitPlace, hGitHead, dGap, dTop, dWide, dBar
    mov eax, dBar
    add dTop, eax

    ;Filter: check box, field and two small buttons
    mov dThird, $32($invoke(AdeScale, 28))              ;Width of a button
    ;The box is exactly above those of the list, the frame of the field above the names
    mov ebx, $32($invoke(AdeScale, NEO_FOCUS_SPACE))    ;Around the box, see GitCheck.Paint
    mov dLeft, $32($invoke(GvBoxLeft, pGitList))
    sub dLeft, ebx
    invoke AdeScale, GV_BOX
    lea ebx, [eax + 2*ebx]
    invoke GitPlace, hGitAll, dLeft, dTop, ebx, dBar
    add dLeft, ebx                                      ;Field
    mov ebx, dBar
    add ebx, dGap                                       ;Height of a row
    mov ecx, dThird
    add ecx, dGap                                       ;From button to button
    mov eax, dWide
    add eax, dGap
    sub eax, dThird
    sub eax, ecx
    .if SDWORD ptr eax < dLeft                          ;Very narrow panel: no field, but the box stays free
      mov eax, dLeft
    .endif
    mov dHigh, eax                                      ;First button
    add eax, ecx
    mov edi, eax                                        ;Last button
    invoke GitPlace, hGitFilterMenu, edi, dTop, dThird, dBar
    invoke GitPlace, hGitRegex, dHigh, dTop, dThird, dBar
    mov eax, dHigh
    sub eax, dGap
    sub eax, dLeft
    mov dHigh, eax
    invoke GitPlace, hGitFilter, dLeft, dTop, dHigh, dBar
    add dTop, ebx

    mov eax, Rct.bottom
    sub eax, ebx
    mov dBottom, eax
    invoke GitPlace, hGitCommit, dGap, dBottom, dWide, dBar
    mov eax, dMemo
    add eax, dGap
    sub dBottom, eax
    invoke GitPlace, hGitMsg, dGap, dBottom, dWide, dMemo
    mov eax, dBottom
    sub eax, dGap
    sub eax, dTop
    mov dHigh, eax
    mov xax, pGitList
    invoke GitPlace, [xax].$Obj(GitView).hWnd, 0, dTop, Rct.right, dHigh
    invoke InvalidateRect, hGitPanel, NULL, TRUE
  .endif
  ret
GitPanelLayout endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitTickedEntry
; Purpose:    Append a menu entry for the ticked files that are shown, gray if there are none.
; Arguments:  Arg1: Menu HANDLE.
;             Arg2: 8 = delete, 9 = never commit.
; Return:     Nothing.

GitTickedEntry proc hMenu:HMENU, dEntry:DWORD
  local cText[96]:CHR, dNever:DWORD, dCount:DWORD, dFlags:DWORD, pFormat:PSTRING

  mov dNever, FALSE
  .if dEntry == 9
    mov dNever, TRUE
  .endif
  invoke GitTickedGet, dNever, TRUE
  mov dCount, ecx
  mov dFlags, MF_STRING
  .if ecx <= 1
    c2m pFormat, $OfsCStr("Delete the &ticked file..."), xax
    .if dNever != FALSE
      c2m pFormat, $OfsCStr("Never &commit the ticked file..."), xax
    .endif
    .if dCount == 0
      mov dFlags, MF_STRING or MF_GRAYED
      c2m pFormat, $OfsCStr("Delete the &ticked files..."), xax
      .if dNever != FALSE
        c2m pFormat, $OfsCStr("Never &commit the ticked files..."), xax
      .endif
    .endif
  .else
    c2m pFormat, $OfsCStr("Delete the %u &ticked files..."), xax
    .if dNever != FALSE
      c2m pFormat, $OfsCStr("Never &commit the %u ticked files..."), xax
    .endif
  .endif
  invoke wsprintf, addr cText, pFormat, dCount
  invoke AppendMenu, hMenu, dFlags, dEntry, addr cText
  ret
GitTickedEntry endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitListMenu
; Purpose:    Context menu of a changed file. Without a file it has only the entries for the ticked files.
; Arguments:  Arg1: LPARAM of WM_CONTEXTMENU.
; Return:     Nothing.

GitListMenu proc uses xbx xdi lParam:LPARAM
  local hMenu:HMENU, sdPosX:SDWORD, sdPosY:SDWORD, Rct:RECT, dCommand:DWORD, Pnt:POINT
  local cPath[ADE_PATH_CHARS]:CHR, dNever:DWORD, dDelete:DWORD, dFile:DWORD

  mov dFile, TRUE
  mov xdi, pGitList
  mov xax, lParam
  movsx ecx, ax
  mov sdPosX, ecx
  shr eax, 16
  movsx ecx, ax
  mov sdPosY, ecx
  mov eax, DWORD ptr lParam
  .if eax == -1                                         ;Keyboard: at the selected row
    OCall xdi::GitView.GetRowRect, [xdi].$Obj(GitView).dSel, addr Rct
    .if eax == FALSE
      mov dFile, FALSE
      mov Rct.left, 0
      mov Rct.bottom, 0
    .endif
    m2m Pnt.x, Rct.left, eax
    m2m Pnt.y, Rct.bottom, eax
    invoke ClientToScreen, [xdi].$Obj(GitView).hWnd, addr Pnt
  .else
    m2m Pnt.x, sdPosX, eax
    m2m Pnt.y, sdPosY, eax
    invoke ScreenToClient, [xdi].$Obj(GitView).hWnd, addr Pnt
    OCall xdi::GitView.PartAt, Pnt.x, Pnt.y
    .if eax == NEO_PART_NONE
      mov dFile, FALSE
    .else
      dec eax
      invoke GvSelect, xdi, eax
    .endif
    m2m Pnt.x, sdPosX, eax
    m2m Pnt.y, sdPosY, eax
  .endif
  mov hMenu, $invoke(CreatePopupMenu)
  invoke GvSelRow, xdi
  .if xax == NULL || [xax].GVROW.dType != GVR_FILE
    mov dFile, FALSE
  .endif
  .if dFile != FALSE
    mov xbx, xax
    invoke AppendMenu, hMenu, MF_STRING, 1, $OfsCStr("&Show the changes")
    invoke AppendMenu, hMenu, MF_STRING, 2, $OfsCStr("&Open in the editor")
    invoke AppendMenu, hMenu, MF_STRING, 3, $OfsCStr("&History of this file")
    invoke AppendMenu, hMenu, MF_STRING, 5, $OfsCStr("Show in &Windows Explorer")
    invoke AppendMenu, hMenu, MF_SEPARATOR, 0, NULL
    invoke AppendMenu, hMenu, MF_STRING, 4, $OfsCStr("&Discard the changes...")
    ;Not for a file that is not on the disk, a folder (other repository) can't be deleted here
    invoke GitFullPath, addr cPath, [xbx].GVROW.pText
    invoke GetFileAttributes, addr cPath
    mov dNever, MF_STRING
    mov dDelete, MF_STRING
    .if eax == INVALID_FILE_ATTRIBUTES
      mov dNever, MF_STRING or MF_GRAYED
      mov dDelete, MF_STRING or MF_GRAYED
    .elseif eax & FILE_ATTRIBUTE_DIRECTORY
      mov dDelete, MF_STRING or MF_GRAYED
    .endif
    invoke AppendMenu, hMenu, dDelete, 6, $OfsCStr("D&elete this file...")
    invoke StrICompW, [xbx].GVROW.pText, $OfsCStr(".gitignore")
    .if eax == 0
      mov dNever, MF_STRING or MF_GRAYED
    .endif
    invoke AppendMenu, hMenu, dNever, 7, $OfsCStr("&Never commit this file...")
    invoke AppendMenu, hMenu, MF_SEPARATOR, 0, NULL
  .endif
  invoke GitTickedEntry, hMenu, 8
  invoke GitTickedEntry, hMenu, 9
  invoke BmMenuTrack, addr $ObjTmpl(Application).SlnMgr, hMenu, Pnt.x, Pnt.y
  mov dCommand, eax
  .if dCommand == 8
    invoke GitDeleteTicked
  .elseif dCommand == 9
    invoke GitNeverTicked
  .elseif dCommand != 0
    invoke GvSelRow, xdi                                ;The list can be another one now
    mov xbx, xax
    .if xbx != NULL && [xbx].GVROW.dType == GVR_FILE
      .if dCommand == 1
        invoke GitShowChanges, [xbx].GVROW.pText, [xbx].GVROW.dMark, NULL
      .elseif dCommand == 2
        invoke GitOpenFile, [xbx].GVROW.pText, 0
      .elseif dCommand == 3
        invoke StrCCopy, addr cGitHistFile, [xbx].GVROW.pText, ADE_PATH_CHARS - 1
        mov dGitHistFile, TRUE
        invoke GitWndShow, GWK_HISTORY
        invoke GitHistTitle
        invoke GitHistLoad
      .elseif dCommand == 5
        invoke GitFullPath, addr cPath, [xbx].GVROW.pText
        invoke ExpShellShow, addr cPath
      .elseif dCommand == 6
        invoke GitDelete, [xbx].GVROW.pText, [xbx].GVROW.dMark, [xbx].GVROW.dState
      .elseif dCommand == 7
        invoke GitNever, [xbx].GVROW.pText, [xbx].GVROW.dMark, [xbx].GVROW.dState
      .else
        invoke GitDiscard, [xbx].GVROW.pText, [xbx].GVROW.dMark
      .endif
    .endif
  .endif
  ret
GitListMenu endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitPanelProc
; Purpose:    Window procedure of the panel.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: Message identifier.
;             Arg3: First message parameter.
;             Arg4: Second message parameter.
; Return:     xax = Result.

GitPanelProc proc uses xbx xdi xsi hWnd:HWND, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  local Rct:RECT, dCode:DWORD

  mov eax, uMsg
  .if eax == WM_SIZE
    invoke GitPanelLayout
    xor eax, eax
    ret
  .elseif eax == WM_ERASEBKGND
    invoke GetClientRect, hWnd, addr Rct
    invoke FillRect, wParam, addr Rct, hAdeThemeBrush
    mov eax, TRUE
    ret
  .elseif eax == WM_SETFOCUS
    .if pGitList != NULL
      mov xax, pGitList
      invoke SetFocus, [xax].$Obj(GitView).hWnd
    .endif
    xor eax, eax
    ret
  .elseif eax == WM_CONTEXTMENU
    mov xax, pGitList
    .if xax != NULL
      mov xcx, [xax].$Obj(GitView).hWnd
      .if xcx == wParam
        invoke GitListMenu, lParam
      .endif
    .endif
    xor eax, eax
    ret
  .elseif eax == WM_COMMAND
    mov xax, wParam
    movzx ebx, ax
    shr eax, 16
    mov dCode, eax
    .if ebx == IDC_GIT_REPO
      .if dCode == CBN_SELCHANGE && dGitFilling == FALSE
        invoke PostMessage, hWnd, WM_APP, 1, 0          ;After the list is closed
      .endif
    .elseif ebx == IDC_GIT_BRANCH
      .if dCode == CBN_SELCHANGE && dGitFilling == FALSE
        invoke PostMessage, hWnd, WM_APP, 2, 0
      .endif
    .elseif ebx == IDC_GIT_FILTER
      .if dCode == EN_CHANGE
        invoke SetTimer, hWnd, GIT_FILTER_TIMER, GF_DELAY, NULL
      .elseif dCode == EN_KILLFOCUS
        invoke GfRemember
      .endif
    .elseif dCode == BN_CLICKED
      .if ebx == IDC_GIT_ALLBOX
        invoke GfTyped
        invoke GfTickShown
      .elseif ebx == IDC_GIT_REGEX
        invoke GfTyped
      .elseif ebx == IDC_GIT_FILTERMENU
        invoke GfTyped
        invoke GfMenu
      .elseif ebx == IDC_GIT_FETCH
        mov xcx, pGitJob
        .if xcx != NULL && ([xcx].GITJOB.dKind == GJ_FETCH || [xcx].GITJOB.dKind == GJ_PUSH)
          invoke GitCancel
        .else
          invoke GitFetch, FALSE
        .endif
      .elseif ebx == IDC_GIT_PULL
        invoke GitFetch, TRUE
      .elseif ebx == IDC_GIT_PUSH
        invoke GitPushCheck
      .elseif ebx == IDC_GIT_COMMIT
        invoke GitCommitFiles
      .endif
    .endif
    xor eax, eax
    ret
  .elseif eax == WM_APP
    .if wParam == 1
      invoke SendMessage, hGitRepo, CB_GETDROPPEDSTATE, 0, 0
      .if eax == FALSE
        invoke SendMessage, hGitRepo, CB_GETCURSEL, 0, 0
        .if eax != -1
          .if eax >= dGitRepoCount
            invoke GitOtherFolder
          .else
            mov ecx, ADE_PATH_CHARS*sizeof(CHR)
            mul ecx
            lea xcx, cGitRepos
            add xcx, xax
            invoke GitSetRepo, xcx
          .endif
        .endif
      .endif
    .else
      invoke SendMessage, hGitBranch, CB_GETDROPPEDSTATE, 0, 0
      .if eax == FALSE
        invoke GitBranchSelected
      .endif
    .endif
    xor eax, eax
    ret
  .elseif eax == WM_NOTIFY
    mov xbx, lParam
    .if [xbx].NMHDR.code == TTN_GETDISPINFO
      invoke GfTipText, [xbx].NMHDR.idFrom
      mov [xbx].NMTTDISPINFO.lpszText, xax
    .elseif [xbx].NMHDR.idFrom == IDC_GIT_LIST
      mov edi, [xbx].NMHDR.code
      .if edi == GVN_CHECK
        invoke GitCountChecked
      .elseif edi == NM_CLICK || edi == GVN_SELECT || edi == NM_RETURN || edi == NM_DBLCLK
        invoke GvSelRow, pGitList
        .if xax != NULL && [xax].GVROW.dType == GVR_FILE
          mov xsi, xax
          .if edi == NM_DBLCLK
            invoke GitOpenFile, [xsi].GVROW.pText, 0
          .elseif edi != GVN_SELECT || pGitDiffWnd != NULL
            invoke GitShowChanges, [xsi].GVROW.pText, [xsi].GVROW.dMark, NULL
          .endif
        .endif
      .endif
    .endif
    xor eax, eax
    ret
  .elseif eax == WM_TIMER
    .if wParam == GIT_FILTER_TIMER
      invoke GfTyped
    .endif
    xor eax, eax
    ret
  .elseif eax == WM_DESTROY
    .if pGitTip != NULL
      Destroy pGitTip
      m2z pGitTip
    .endif
  .elseif eax == WM_NCDESTROY
    .if pGitList != NULL
      Destroy pGitList
      m2z pGitList
    .endif
    .if pGitAll != NULL
      Destroy pGitAll
      m2z pGitAll
      m2z hGitAll
    .endif
    m2z hGitPanel
    m2z hGitCommit
    m2z hGitHead
  .endif
  invoke DefWindowProc, hWnd, uMsg, wParam, lParam
  ret
GitPanelProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitPanelCreate
; Purpose:    Create the panel.
; Arguments:  Arg1: Parent window HANDLE (Solution Manager).
; Return:     Nothing.

GitPanelCreate proc uses xbx xdi hParent:HWND
  local WC:WNDCLASSEX

  .if hGitPanel == 0
    m2m hGitTarget, $ObjTmpl(Application).hWnd, xax
    invoke MemZero, addr WC, sizeof(WNDCLASSEX)
    mov WC.cbSize, sizeof WNDCLASSEX
    c2m WC.lpfnWndProc, offset GitPanelProc, xax
    c2m WC.lpszClassName, offset szGitPanelClass, xax
    m2m WC.hInstance, hInstance, xax
    mov WC.hCursor, $invoke(LoadCursor, 0, IDC_ARROW)
    invoke RegisterClassEx, addr WC
    invoke CreateWindowEx, WS_EX_CONTROLPARENT, offset szGitPanelClass, NULL, WS_CHILD or WS_CLIPCHILDREN, 0, 0, 0, 0, hParent, 0, hInstance, NULL
    mov hGitPanel, xax
    mov xdi, xax
    mov pGitTip, $invoke(GitTipNew, xdi)
    mov xbx, xax
    mov hGitRepo, $invoke(GitCtl, xdi, offset szNeoComboBoxClass, NULL, CBS_DROPDOWNLIST or WS_TABSTOP or WS_VSCROLL, IDC_GIT_REPO, xbx, NULL)
    mov hGitBranch, $invoke(GitCtl, xdi, offset szNeoComboBoxClass, NULL, CBS_DROPDOWNLIST or WS_TABSTOP or WS_VSCROLL, IDC_GIT_BRANCH, xbx, $OfsCStr("Branch: the line of work you are on. Choose another one to switch to it."))
    mov hGitFetch, $invoke(GitCtl, xdi, offset szNeoButtonClass, $OfsCStr("Fetch"), WS_TABSTOP, IDC_GIT_FETCH, xbx, $OfsCStr("Looks for new commits on GitHub. Your files stay as they are."))
    mov hGitPull, $invoke(GitCtl, xdi, offset szNeoButtonClass, $OfsCStr("Pull"), WS_TABSTOP, IDC_GIT_PULL, xbx, $OfsCStr("Gets the new commits from GitHub and puts them into your files"))
    mov hGitPush, $invoke(GitCtl, xdi, offset szNeoButtonClass, $OfsCStr("Push"), WS_TABSTOP, IDC_GIT_PUSH, xbx, $OfsCStr("Sends your commits to GitHub. First ADE checks that no file is in a blocked folder, then it shows the list and asks."))
    mov hGitHead, $invoke(GitCtl, xdi, offset szNeoLabelClass, NULL, SS_NOPREFIX or SS_CENTERIMAGE, IDC_GIT_HEAD, xbx, NULL)
    mov pGitAll, $invoke(GvCheckCreate, xdi, IDC_GIT_ALLBOX, BS_3STATE)
    m2m hGitAll, [xax].$Obj(GitCheck).hWnd, xcx
    mov hGitFilter, $invoke(GitCtl, xdi, offset szNeoEditClass, NULL, WS_TABSTOP or ES_AUTOHSCROLL, IDC_GIT_FILTER, NULL, NULL)
    invoke SendMessage, hGitFilter, EM_SETCUEBANNER, TRUE, $OfsCStrW("Filter, e.g. gdi or *.inc")
    invoke SendMessage, hGitFilter, EM_LIMITTEXT, 500, 0
    mov hGitRegex, $invoke(GitCtl, xdi, offset szNeoButtonClass, $OfsCStr(".*"), WS_TABSTOP or BS_AUTOCHECKBOX or BS_PUSHLIKE, IDC_GIT_REGEX, NULL, NULL)
    mov hGitFilterMenu, $invoke(GitCtl, xdi, offset szNeoButtonClass, $OfsCStr("?"), WS_TABSTOP, IDC_GIT_FILTERMENU, NULL, NULL)
    invoke GfTips
    mov pGitList, $invoke(GvCreate, NULL, xdi, IDC_GIT_LIST, GVK_CHANGES)
    c2m [xax].$Obj(GitView).pEmptyText, $OfsCStr("Changed files appear here."), xcx
    mov hGitMsg, $invoke(GitCtl, xdi, offset szNeoMemoClass, NULL, WS_TABSTOP or ES_MULTILINE or ES_WANTRETURN or WS_VSCROLL, IDC_GIT_MSG, xbx, $OfsCStr("What did you change? The first line is the title in the history."))
    invoke SendMessage, hGitMsg, EM_SETCUEBANNER, TRUE, $OfsCStrW("Commit message")
    mov hGitCommit, $invoke(GitCtl, xdi, offset szNeoButtonClass, NULL, WS_TABSTOP or BS_DEFPUSHBUTTON, IDC_GIT_COMMIT, xbx, $OfsCStr("Stores the chosen files as a new commit on this PC. Nothing is sent to GitHub."))
    invoke GitWaitCreate
    invoke GitColorsLoad
    invoke GitReposLoad
    invoke GitReposFill
    invoke GitTitle
    invoke GitButtons
  .endif
  ret
GitPanelCreate endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitPanelShow
; Purpose:    The GitHub tab is shown: choose a repository and read its state.
; Arguments:  None.
; Return:     Nothing.

GitPanelShow proc
  .if cGitRoot[0] == 0
    invoke GitFindRepo
  .else
    invoke GitRefresh
  .endif
  ret
GitPanelShow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitActivated
; Purpose:    ADE becomes active or a file was saved: files can have changed.
; Arguments:  None.
; Return:     Nothing.

GitActivated proc
  .if hGitPanel != 0
    invoke IsWindowVisible, hGitPanel
    .if eax != FALSE || pGitDiffWnd != NULL || pGitHistWnd != NULL
      invoke GitRefresh
    .endif
  .endif
  ret
GitActivated endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitColors
; Purpose:    The theme of ADE has changed.
; Arguments:  None.
; Return:     Nothing.

GitColors proc uses xbx
  invoke GitColorsLoad
  .if pGitDiffWnd != NULL
    mov xbx, pGitDiffWnd
    mov xbx, [xbx].$Obj(GitWnd).pView
    .if xbx != NULL
      m2m [xbx].$Obj(GitView).dClrBack, $ObjTmpl(Application).AsmEditorResources.EditorBG.Color, eax
      OCall xbx::GitView.Invalidate
    .endif
  .endif
  ret
GitColors endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitCommand
; Purpose:    Execute a command of the GitHub menu or toolbar.
; Arguments:  Arg1: IDM_GIT_xxx.
; Return:     Nothing.

GitCommand proc uses xbx xdi dCommand:DWORD
  mov ebx, dCommand
  ;The commands need the panel, but it stays hidden
  invoke GitPanelCreate, $ObjTmpl(Application).SlnMgr.hWnd
  .if ebx != IDM_GIT_BLOCKED && cGitRoot[0] == 0
    invoke GitFindRepo
  .endif
  .if ebx == IDM_GIT_CHANGES
    invoke ExpSetView, EXPV_GITHUB
  .elseif ebx == IDM_GIT_HISTORY
    invoke GitHistShow, FALSE
  .elseif ebx == IDM_GIT_HISTFILE
    invoke GitHistShow, TRUE
  .elseif ebx == IDM_GIT_FETCH
    invoke GitFetch, FALSE
  .elseif ebx == IDM_GIT_PULL
    invoke GitFetch, TRUE
  .elseif ebx == IDM_GIT_PUSH
    invoke GitPushCheck
  .elseif ebx == IDM_GIT_NEWBRANCH
    invoke GitNewBranch, NULL
  .elseif ebx == IDM_GIT_SWITCH
    invoke ExpSetView, EXPV_GITHUB
    invoke SetFocus, hGitBranch
    invoke SendMessage, hGitBranch, CB_SHOWDROPDOWN, TRUE, 0
  .elseif ebx == IDM_GIT_BLOCKED
    invoke GitBlockedEdit
  .endif
  ret
GitCommand endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitPreTranslate
; Purpose:    Keys for our windows. The keys of ADE for the editor (Ctrl+C, Del...) must not reach the
;             editor while the focus is in the panel or in one of our windows.
; Arguments:  Arg1: -> MSG.
; Return:     eax = TRUE if the message is done.

GitPreTranslate proc uses xbx xdi xsi pMsg:POINTER
  local hRoot:HWND, dInField:DWORD, dEsc:DWORD

  mov xbx, pMsg
  .if [xbx].MSG.message != WM_KEYDOWN
    xor eax, eax
    ret
  .endif
  mov hRoot, 0
  .if hGitPanel != 0
    invoke IsChild, hGitPanel, [xbx].MSG.hwnd
    .if eax != FALSE
      m2m hRoot, hGitPanel, xax
    .endif
  .endif
  mov xdi, pGitDiffWnd
  .if hRoot == 0 && xdi != NULL
    invoke IsChild, [xdi].$Obj(GitWnd).hWnd, [xbx].MSG.hwnd
    .if eax != FALSE
      m2m hRoot, [xdi].$Obj(GitWnd).hWnd, xax
    .endif
  .endif
  mov xdi, pGitHistWnd
  .if hRoot == 0 && xdi != NULL
    invoke IsChild, [xdi].$Obj(GitWnd).hWnd, [xbx].MSG.hwnd
    .if eax != FALSE
      m2m hRoot, [xdi].$Obj(GitWnd).hWnd, xax
    .endif
  .endif
  .if hRoot == 0
    xor eax, eax
    ret
  .endif

  mov dInField, FALSE
  mov xax, [xbx].MSG.hwnd
  .if xax == hGitFilter
    mov dInField, TRUE
  .endif
  mov dEsc, FALSE
  mov xax, hRoot
  .if xax == hGitPanel
    mov dEsc, TRUE
  .endif
  mov xsi, [xbx].MSG.wParam
  invoke GetKeyState, VK_CONTROL
  movsx edi, ax                                         ;Negative = pressed
  .if esi == VK_TAB && SDWORD ptr edi >= 0
    invoke GetKeyState, VK_SHIFT
    xor edi, edi
    .if ax & 8000h
      inc edi
    .endif
    invoke GetNextDlgTabItem, hRoot, [xbx].MSG.hwnd, edi
    .if xax != 0
      invoke SetFocus, xax
    .endif
    mov eax, TRUE
    ret
  .elseif (esi == VK_RETURN || esi == VK_DOWN) && SDWORD ptr edi >= 0 && dInField != FALSE
    invoke GfTyped
    .if esi == VK_RETURN
      invoke GfRemember
    .else
      mov xax, pGitList
      invoke SetFocus, [xax].$Obj(GitView).hWnd
    .endif
    mov eax, TRUE
    ret
  .elseif esi == VK_ESCAPE && dEsc != FALSE
    mov xax, [xbx].MSG.hwnd
    .if xax != hGitRepo && xax != hGitBranch && xax != hGitMsg
      invoke GetWindowTextLength, hGitFilter
      .if eax != 0
        invoke GfRemember
        invoke GfSet, $OfsCStr(""), dGfRegex
        mov eax, TRUE
        ret
      .endif
    .endif
  .elseif esi == VK_F5 && SDWORD ptr edi >= 0
    invoke GitRefresh
    invoke GitHistLoad
    mov eax, TRUE
    ret
  .elseif SDWORD ptr edi < 0
    .if esi == VK_RETURN && hRoot != 0
      mov xax, hRoot
      .if xax == hGitPanel                              ;Ctrl+Enter
        invoke GitCommitFiles
        mov eax, TRUE
        ret
      .endif
    .endif
    .if esi != "A" && esi != "C" && esi != "V" && esi != "X" && esi != "Y" && esi != "Z" && \
        esi != VK_LEFT && esi != VK_RIGHT && esi != VK_HOME && esi != VK_END && esi != VK_BACK && esi != VK_DELETE && esi != VK_INSERT
      xor eax, eax                                      ;Other keys belong to ADE
      ret
    .endif
  .elseif esi >= VK_F1 && esi <= VK_F24
    xor eax, eax
    ret
  .endif
  invoke TranslateMessage, xbx
  invoke DispatchMessage, xbx
  mov eax, TRUE
  ret
GitPreTranslate endp

; --------------------------------------------------------------------------------------------------
; Procedure:  GitHubJob
; Purpose:    A job has ended: show its result.
; Arguments:  Arg1: -> GITJOB.
; Return:     Nothing.

GitHubJob proc uses xbx xdi pJob:PGITJOB
  local dKind:DWORD, dGood:DWORD, dSame:DWORD, dAgain:DWORD

  mov xbx, pJob
  invoke GitJobEnded, xbx
  invoke GitWaitUpdate                                  ;No spinner behind a question or an error message
  m2m dKind, [xbx].GITJOB.dKind, eax
  mov dGood, FALSE
  .if [xbx].GITJOB.dFailed == -1
    mov dGood, TRUE
  .endif
  mov dSame, FALSE
  invoke StrICompW, addr [xbx].GITJOB.cRoot, addr cGitRoot
  .if eax == 0
    mov dSame, TRUE
  .endif
  mov dAgain, FALSE
  mov eax, dKind

  .if eax == GJ_REFRESH
    .if dSame != FALSE && hGitPanel != 0
      .if dGood != FALSE
        invoke GitParseBranches, xbx
        invoke GitParseFiles, xbx
        invoke GitCountChecked
        ;The shown changes can be old
        mov xdi, pGitDiffWnd
        .if xdi != NULL && [xdi].$Obj(GitWnd).cHash[0] == 0 && [xdi].$Obj(GitWnd).cFile[0] != 0
          invoke GitDiffStart, xdi, TRUE
        .endif
      .else
        m2z dGitFileCount
        m2z dGitChecked
        invoke GvClear, pGitList
        invoke GvChanged, pGitList
        invoke SetWindowText, hGitHead, $OfsCStr("The repository can't be read")
      .endif
    .endif

  .elseif eax == GJ_DIFF
    .if dSame != FALSE
      invoke GitDiffDone, xbx
    .endif
  .elseif eax == GJ_COUNTS
    .if dSame != FALSE
      invoke GitCountDone, xbx
    .endif
  .elseif eax == GJ_LOG
    .if dSame != FALSE
      invoke GitHistDone, xbx
    .endif
  .elseif eax == GJ_DETAIL
    .if dSame != FALSE
      invoke GitDetailDone, xbx
    .endif

  .elseif eax == GJ_COMMIT
    mov dAgain, TRUE
    .if dGood != FALSE
      invoke SetWindowText, hGitMsg, $OfsCStr("")
    .else
      invoke GitError, xbx, $OfsCStr("Nothing was committed")
    .endif

  .elseif eax == GJ_FETCH
    mov dAgain, TRUE
    .if dGood == FALSE
      invoke GitError, xbx, $OfsCStr("GitHub could not be read")
    .elseif [xbx].GITJOB.dParam != FALSE && dSame != FALSE
      invoke GitFetched, xbx
    .endif

  .elseif eax == GJ_PULL
    mov dAgain, TRUE
    .if dGood == FALSE
      invoke GitError, xbx, $OfsCStr("The new commits were not put into your files")
    .endif
    invoke PostMessage, hGitTarget, WM_ADE_CHECKFILES, 0, 0

  .elseif eax == GJ_PUSHCHECK
    .if dGood == FALSE
      invoke GitError, xbx, $OfsCStr("The commits could not be checked, nothing was sent")
    .elseif dSame != FALSE
      invoke GitPushAsk, xbx
    .endif

  .elseif eax == GJ_PUSH
    mov dAgain, TRUE
    .if dGood == FALSE
      invoke GitError, xbx, $OfsCStr("GitHub did not take the commits")
    .endif

  .elseif eax == GJ_IGNORE
    mov dAgain, TRUE
    .if dGood == FALSE
      invoke GitIgnoreUndo, xbx
      .if eax == FALSE
        invoke StrCopy, addr [xbx].GITJOB.cPath, $OfsCStr("Git still tracks the file, but .gitignore has a new line")
      .endif
      invoke GitCmdPtr, xbx, 0
      .if [xbx].GITJOB.dFailed == 0 && [xax].GITCMD.dExit == 1  ;Not ignored
        .if [xbx].GITJOB.cFile2[0] != 0                 ;Several files
          invoke GitIgnoreMissing, xbx
        .else
          invoke StrCopy, addr cGitText, $OfsCStr("Another line in a .gitignore file takes this file back in.")
        .endif
        invoke GitBox, addr [xbx].GITJOB.cPath, addr cGitText, NULL, MB_OK or MB_ICONERROR
      .else
        invoke GitError, xbx, addr [xbx].GITJOB.cPath
      .endif
    .endif
    invoke PostMessage, hGitTarget, WM_ADE_CHECKFILES, 0, 0

  .elseif eax == GJ_ACTION
    mov dAgain, TRUE
    .if dGood == FALSE
      invoke GitError, xbx, addr [xbx].GITJOB.cPath
    .endif
    invoke PostMessage, hGitTarget, WM_ADE_CHECKFILES, 0, 0
  .endif

  invoke GitJobFree, xbx
  .if dAgain != FALSE
    invoke GitRefresh
    invoke GitHistLoad
  .endif
  invoke GitNext
  invoke GitButtons
  ret
GitHubJob endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnGit
; Purpose:    Event procedure for WM_ADE_GIT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter, -> GITJOB.
; Return:     eax = Zero.

Method Application.OnGit,, wParam:WPARAM, lParam:LPARAM
  invoke GitHubJob, lParam
  xor eax, eax
MethodEnd
