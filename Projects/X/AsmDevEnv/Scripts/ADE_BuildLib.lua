-- Title: ADE_BuildLib.lua
-- Purpose: Build steps of the ObjAsm build chain (%OBJASM_PATH%\Build) for ADE scripts.
--          Loaded with: local Bld = require("ADE_BuildLib")   (same folder as the scripts)
--
--          Steps (Bld.Run(sStep)):
--            "all"   Make.cmd NOPAUSE           resources, assemble, link (Make.log)
--            "run"   "all", then start the executable
--            "debug" "all", then open the executable in the Visual Studio debugger (devenv.exe
--                    /debugexe, found by OA_SET.cmd). Symbols (PDB)
--                    are only created in DEBUG mode: SysSetup ..., DEBUG(...) in the .asm file.
--            "ade"   "all", then debug the executable in ADE (Application.DebugStart). Symbols as
--                    for "debug".
--            "asm"   OA_ASM.cmd                 assemble only (.obj)
--            "rc"    OA_PRE, OA_MIDL, OA_RES    resources only (deletes the previous build files)
--            "link"  OA_LINK.cmd                link only (needs the .obj)
--            OA_TARGET.cmd, OA_SET.cmd and the BUILD_PRE.cmd of the project (if any) run before the
--            scripts of these three steps, as in OA_BUILD.cmd.
--          Bld.Menu(): choose a step of an EXE project, Bld.MenuDLL(): of a DLL project (without
--            "run" and "debug").
--          Bld.Start(): start the executable of the project without building it.
--          Bld.SolutionMenu() / Bld.RunSolution(sStep): run "all", "asm", "rc" or "link" for all
--            projects of the solution, one after the other, with one output (see RunSolution).
--
--          - Project: the folder of the active file (or a parent folder) with a Make.cmd or a main
--            .asm file of the solution.
--          - Executable: <Name><TARGET_SUFFIX_STR>.exe. The suffix comes from SysSetup (SUFFIX) or
--            from BUILD_PRE.cmd, e.g. App64.exe, Tests_64W_RLS.exe. The newest one is used, i.e.
--            the one of the last build (see FindExecutable).
--          - Changed files are saved first. The step runs behind the busy curtain, Esc aborts it.
--          - Program arguments: first line that is not empty of the file <Name>.args in the project
--            folder (text file, UTF-8), e.g. Paping.args with the line: -p 80 192.168.1.40
--            %Name% is replaced with the environment variable. They are used by all steps that start
--            or debug the executable. Without the file it is started without arguments.
--          - Console programs (subsystem in the EXE header) are started in a window of Windows
--            Terminal, if it is installed, otherwise in a normal console window. It stays open until
--            a key is pressed.
--          - An executable that is running (e.g. ADE.exe built from ADE: self-build) can not be
--            overwritten by the linker. It is renamed to <Name>_old.exe first (Windows allows to
--            rename a running executable), so the new one can be written.
--          - Output pane (content type OUT, ADE.ini [OUT ...] sections): error and warning lines are
--            colored by the line marks, the build steps can be folded. After a failed step the
--            first error line is selected: a double click on a "File(Line) : ..." line opens the
--            file at that line (relative names refer to the [folder] of the "# " title line).
--            USE_ISSUE_LIST = true additionally shows the errors and warnings in a list.
--          - The output goes to the file of the output pane (<Project>.adeout next to the .adeprj,
--            see OutputLocation in ADE.ini), so the last build output is still there after a
--            restart of ADE and the Output toolbar and View > Output pane show the same file.
--          - The frame of the output pane shows the result (Application.OutputState): error theme
--            after a failure or an abort, warning theme if there are warnings, otherwise normal.
--
--          Output format (prepared for an own content type of the Output pane, e.g. OUT):
--            "# "  title line (step, project, folder)
--            "> "  start of a build step (Compiling, Assembling, Linking, ...) => folding
--            "! "  note of the script (renamed executable, started program, LNK1104 hint)
--            "= "  result line (succeeded, FAILED, ABORTED)
--            Error and warning lines are kept as the tools write them (keyword "Error",
--            "Warning", "error", "warning"), so line marks can be based on them.
-- Author: G. Friedrich
-- Version 2.9, December 2026

local M = {}

M.STEPS = {
  { id = "run",  name = "Build and run",     info = "Build all, then start the executable" },
  { id = "ade",  name = "Build and debug in ADE", info = "Build all, then debug the executable in ADE" },
  { id = "debug", name = "Build and debug",  info = "Build all, then debug the executable in Visual Studio" },
  { id = "all",  name = "Build all",         info = "Make.cmd: resources, assemble, link" },
  { id = "asm",  name = "Assemble",          info = "OA_ASM.cmd: .asm => .obj" },
  { id = "rc",   name = "Compile resources", info = "OA_RES.cmd: .rc => .res (deletes previous build files)" },
  { id = "link", name = "Link",              info = "OA_LINK.cmd: .obj + .res => executable" },
}

-- Scripts of the single steps (%OBJASM_PATH%\Build), in the order of OA_BUILD.cmd
local STEP_SCRIPTS = {
  asm  = { "OA_ASM.cmd" },
  rc   = { "OA_PRE.cmd", "OA_MIDL.cmd", "OA_RES.cmd" },
  link = { "OA_LINK.cmd" },
}

local STEP_LINES = { "^Building ", "^BuildInfo ", "^Inc2RC ", "^Compiling ", "^Assembling ",
                     "^Linking ", "^Converting " }

-- Steps that run the whole build (Make.cmd)
local FULL_BUILD = { all = true, run = true, debug = true, ade = true }

local USE_ISSUE_LIST = false                           -- true: list of errors/warnings after a failure

local COLOR_ERROR   = 0xC00000
local COLOR_WARNING = 0xB06000

-- ---------------------------------------------------------------------------------------------------
-- Files

function M.FileExists(sPath)
  local h = io.open(sPath, "rb")
  if h then h:close() return true end
  return false
end

function M.ReadFile(sPath)
  local h = io.open(sPath, "rb")
  if not h then return nil end
  local s = h:read("a")
  h:close()
  return s
end

function M.DirOf(sPath)
  return sPath:match("^(.*)[\\/][^\\/]*$")
end

function M.NameOf(sPath)
  return sPath:match("([^\\/]+)$") or sPath
end

local function IsAbsolute(sPath)
  return sPath:match("^%a:[\\/]") or sPath:match("^[\\/][\\/]")
end

-- The ObjAsm folder (OBJASM_PATH) in a text is replaced with $(ObjAsmDir), as ADE stores paths,
--   so that the output file (.adeout) holds no absolute paths of this PC. The output pane expands
--   it again (double click on a "File(Line) :" line).
local OBJASM_PAT
do
  local sRoot = (os.getenv("OBJASM_PATH") or ""):gsub("[\\/]+$", "")
  if #sRoot > 3 then
    OBJASM_PAT = sRoot:gsub("%W", "%%%0"):gsub("%a", function(c) return "[" .. c:lower() .. c:upper() .. "]" end)
  end
end

function M.ToVars(s)
  if not OBJASM_PAT or not s then return s end
  s = s:gsub(OBJASM_PAT .. "([\\/\"%s%]])", "$(ObjAsmDir)%1")
  return (s:gsub(OBJASM_PAT .. "$", "$(ObjAsmDir)"))
end

-- Folder of ADE.exe: this file is in its Scripts folder
local function AdeDir()
  local sSrc = debug.getinfo(1, "S").source:gsub("^@", "")
  local sScripts = M.DirOf(sSrc)
  return sScripts and M.DirOf(sScripts) or nil
end

-- true: the executable sName (without extension, e.g. "ADE", "ADE64") in sDir is ADE itself
local function IsAde(sDir, sName)
  local sAde = AdeDir()
  return sAde ~= nil and sName:lower():find("^ade") ~= nil and
         sDir:gsub("/", "\\"):lower() == sAde:gsub("/", "\\"):lower()
end

-- ---------------------------------------------------------------------------------------------------
-- Text

-- OEM code page 850 (cmd.exe, tools) => UTF-8, used when a text is not valid UTF-8
local CP850 = {
  0x00C7, 0x00FC, 0x00E9, 0x00E2, 0x00E4, 0x00E0, 0x00E5, 0x00E7, 0x00EA, 0x00EB, 0x00E8, 0x00EF, 0x00EE, 0x00EC, 0x00C4, 0x00C5,
  0x00C9, 0x00E6, 0x00C6, 0x00F4, 0x00F6, 0x00F2, 0x00FB, 0x00F9, 0x00FF, 0x00D6, 0x00DC, 0x00F8, 0x00A3, 0x00D8, 0x00D7, 0x0192,
  0x00E1, 0x00ED, 0x00F3, 0x00FA, 0x00F1, 0x00D1, 0x00AA, 0x00BA, 0x00BF, 0x00AE, 0x00AC, 0x00BD, 0x00BC, 0x00A1, 0x00AB, 0x00BB,
  0x2591, 0x2592, 0x2593, 0x2502, 0x2524, 0x00C1, 0x00C2, 0x00C0, 0x00A9, 0x2563, 0x2551, 0x2557, 0x255D, 0x00A2, 0x00A5, 0x2510,
  0x2514, 0x2534, 0x252C, 0x251C, 0x2500, 0x253C, 0x00E3, 0x00C3, 0x255A, 0x2554, 0x2569, 0x2566, 0x2560, 0x2550, 0x256C, 0x00A4,
  0x00F0, 0x00D0, 0x00CA, 0x00CB, 0x00C8, 0x0131, 0x00CD, 0x00CE, 0x00CF, 0x2518, 0x250C, 0x2588, 0x2584, 0x00A6, 0x00CC, 0x2580,
  0x00D3, 0x00DF, 0x00D4, 0x00D2, 0x00F5, 0x00D5, 0x00B5, 0x00FE, 0x00DE, 0x00DA, 0x00DB, 0x00D9, 0x00FD, 0x00DD, 0x00AF, 0x00B4,
  0x00AD, 0x00B1, 0x2017, 0x00BE, 0x00B6, 0x00A7, 0x00F7, 0x00B8, 0x00B0, 0x00A8, 0x00B7, 0x00B9, 0x00B3, 0x00B2, 0x25A0, 0x00A0 }

local function OemToUtf8(s)
  if utf8.len(s) then return s end                      -- Already valid UTF-8 (or plain ASCII)
  return (s:gsub("[\128-\255]", function(c) return utf8.char(CP850[c:byte() - 127]) end))
end

-- Remove ANSI color codes, unify line ends, convert OEM text, drop trailing empty lines
function M.Clean(s)
  s = (s or ""):gsub("\27%[[%d;]*[A-Za-z]", "")
  s = s:gsub("\r+\n", "\n"):gsub("\r", "\n"):gsub("\n+$", "")
  return OemToUtf8(s)
end

local function IsStepLine(sLine)
  for _, sPat in ipairs(STEP_LINES) do
    if sLine:find(sPat) then return true end
  end
  return false
end

-- Classify a line: "error", "warning" or nil
local function LineKind(sLine)
  local sLow = sLine:lower()
  if sLow:find("%f[%a]error%f[%A] *%a+%d+") or sLow:find(": *fatal error") or sLow:find(": *error") then
    return "error"
  elseif sLow:find("%f[%a]warning%f[%A] *%a+%d+") or sLow:find(": *warning") then
    return "warning"
  end
end

-- Location of an error or warning line: "File(123) : Error A2210: Text" => file, line, text
local function LineLocation(sLine, sDir)
  local sFile, sNum, sRest = sLine:match("^%s*(.-)%((%d+)%)%s*:%s*(.*)$")
  if not sFile or sFile == "" then return nil end
  if not IsAbsolute(sFile) then sFile = sDir .. "\\" .. sFile end
  return sFile, tonumber(sNum), sRest
end

-- ---------------------------------------------------------------------------------------------------
-- Project

-- Project folder and name. The project folder is the folder of the active project (.adeprj) if it
--   holds a Make.cmd or a main .asm file of the solution; otherwise the first folder, starting at
--   the folder of the active file and going up, that holds one of them; otherwise the folder of
--   the first .asm file of the solution.
-- Return: sDir, sName (without extension) or nil, sMessage
-- Folders of the .asm files of the solution: tAsmDir (lower case folder => name of its first .asm
--   file without extension), sFirstDir (folder of the first .asm file)
local function AsmDirs()
  local tAsmDir = {}
  local sFirstDir
  for _, sFile in ipairs(Application.GetSolutionFiles() or {}) do
    if sFile:lower():match("%.asm$") then
      local sDir = M.DirOf(sFile)
      if sDir and not tAsmDir[sDir:lower()] then
        tAsmDir[sDir:lower()] = (M.NameOf(sFile):gsub("%.[^.]*$", ""))
        sFirstDir = sFirstDir or sDir
      end
    end
  end
  return tAsmDir, sFirstDir
end

-- Name of the project in a folder: the .asm file of the solution in that folder, otherwise the
--   one the build chain uses (OA_BUILD.cmd: the last *.asm file of the folder).
-- Return: sName or nil
local function ProjectName(sProjDir, tAsmDir)
  local sName = tAsmDir[sProjDir:lower()]
  if not sName then
    local _, sList = Application.RunCommand("dir /b /a-d *.asm", sProjDir)
    for sLine in (sList or ""):gmatch("[^\r\n]+") do
      sName = (sLine:gsub("%.[^.]*$", ""))
    end
  end
  if sName == "" then sName = nil end
  return sName
end

function M.FindProject()
  local tAsmDir, sFirstDir = AsmDirs()

  local sProjDir
  -- The active project of the Solution Manager (focused Editor or last run command/script):
  --   the folder of its .adeprj, if it holds a Make.cmd or a main .asm file of the solution
  local _, sPrjFile = Application.GetSolution()
  if sPrjFile and sPrjFile ~= "" then
    local sDir = M.DirOf(sPrjFile)
    if sDir and (tAsmDir[sDir:lower()] or M.FileExists(sDir .. "\\Make.cmd")) then sProjDir = sDir end
  end
  local hEdit = (not sProjDir) and Application.GetActiveEditor() or nil
  if hEdit then
    local sFile = Editor.GetFileName(hEdit)
    local sDir = (sFile ~= "") and M.DirOf(sFile) or nil
    for _ = 0, 3 do
      if not sDir or sDir == "" then break end
      if tAsmDir[sDir:lower()] or M.FileExists(sDir .. "\\Make.cmd") then sProjDir = sDir break end
      sDir = M.DirOf(sDir)
    end
  end
  sProjDir = sProjDir or sFirstDir
  if not sProjDir then
    return nil, "No ObjAsm project found for the active file or in the solution."
  end

  local sName = ProjectName(sProjDir, tAsmDir)
  if not sName then
    return nil, "No .asm file found in " .. sProjDir
  end
  return sProjDir, sName
end

-- Save all changed Editors that have a file name
function M.SaveAll()
  if Application.SaveAll then                           -- Files, projects and solution, no questions
    return Application.SaveAll()
  end
  for _, hEdit in ipairs(Application.GetEditors() or {}) do
    if Editor.IsDirty(hEdit) and Editor.GetFileName(hEdit) ~= "" then
      Editor.Save(hEdit)
    end
  end
end

-- Executable of the project: <Name><TARGET_SUFFIX_STR>.exe (OA_LINK.cmd). The suffix is known only
--   to the build chain (SysSetup SUFFIX, BUILD_PRE.cmd, arguments of Make.cmd), so the newest file
--   with a valid name is taken. Valid suffixes: none, or 32/64 with an optional "_" in front and
--   any further text that does not start with a digit (64, _32, _64W, _64_SSE2_DBG). Renamed
--   copies (_old, see FreeExecutable) are skipped.
-- Return: file name without extension or nil
function M.FindExecutable(sDir, sName)
  local _, sList = Application.RunCommand('dir /b /a-d /o-d /t:w "' .. sName .. '*.exe"', sDir)
  for sLine in (sList or ""):gmatch("[^\r\n]+") do       -- Newest first
    local sBase = sLine:match("^(.*)%.[eE][xX][eE]%s*$")
    if sBase and sBase:sub(1, #sName):lower() == sName:lower() then
      local sSuffix = sBase:sub(#sName + 1):lower()
      local bOld = sSuffix:find("_old$") or sSuffix:find("_old_%d+$")
      if not bOld and (sSuffix == "" or sSuffix:find("^_?32%f[%D]") or sSuffix:find("^_?64%f[%D]")) then
        return sBase
      end
    end
  end
  return nil
end

-- ---------------------------------------------------------------------------------------------------
-- Start of the executable

-- Arguments of the program: first line that is not empty of <sName>.args, "" if there is none
-- sName: name of the project (main .asm file) without extension
function M.ProgramArgs(sDir, sName)
  local s = M.ReadFile(sDir .. "\\" .. sName .. ".args")
  if not s then return "" end
  s = s:gsub("^\xEF\xBB\xBF", ""):gsub("\0.*$", "")      -- UTF-8 BOM
  for sLine in s:gmatch("[^\r\n]+") do
    local sArgs = sLine:gsub("^%s+", ""):gsub("%s+$", "")
    if sArgs ~= "" then
      if select(2, sArgs:gsub('"', "")) % 2 ~= 0 then sArgs = sArgs .. '"' end    -- Missing quote
      return (sArgs:gsub("%%([^%%]+)%%", function(sVar) return os.getenv(sVar) end))
    end
  end
  return ""
end

-- true: the executable is a console program (IMAGE_OPTIONAL_HEADER.Subsystem)
function M.IsConsoleExe(sExe)
  local h = io.open(sExe, "rb")
  if not h then return false end
  local s = h:read(4096) or ""
  h:close()
  if #s < 64 or s:sub(1, 2) ~= "MZ" then return false end
  local dPE = string.unpack("<I4", s, 0x3C + 1)
  if dPE + 0x5E > #s or s:sub(dPE + 1, dPE + 4) ~= "PE\0\0" then return false end
  return string.unpack("<I2", s, dPE + 0x5C + 1) == 3   -- IMAGE_SUBSYSTEM_WINDOWS_CUI
end

-- Text for cmd.exe: its special characters outside of quotes are escaped
local function CmdText(s)
  local bQuoted = false
  return (s:gsub('["&|<>^()]', function(c)
    if c == '"' then bQuoted = not bQuoted return c end
    return bQuoted and c or "^" .. c
  end))
end

-- Command line that shows a console program in its own window: Windows Terminal if it is installed,
--   otherwise a normal console window
-- sInner: command line for the cmd.exe in that window
local function ConsoleCmd(sInner, sTitle, sDir)
  local sCmd
  if Application.RunCommand("where /q wt.exe", sDir) == 0 then
    -- wt.exe splits its command line like a C program (\" = quote) and puts the parts together again
    --   for cmd.exe. A semicolon separates commands of wt.exe, \; is a plain one.
    sInner = sInner:gsub('(\\*)"', '%1%1\\"'):gsub(";", "\\;")
    sCmd = 'start "" wt.exe -w new -d . --title "' .. sTitle .. '" cmd /d /s /c "' .. sInner .. '"'
  else
    sCmd = 'start "' .. sTitle .. '" cmd /d /s /c "' .. sInner .. '"'
  end
  return (sCmd:gsub('["&|<>^()]', "^%0"))               -- Nothing is special for the first cmd.exe
end

-- Start a program on its own, ADE does not wait for it. sArgs: see ProgramArgs
function M.StartProgram(sExe, sArgs, sDir)
  local sCmd = '"' .. sExe .. '"' .. (sArgs ~= "" and " " .. CmdText(sArgs) or "")
  if M.IsConsoleExe(sExe) then
    -- %^errorlevel% + call: the value after the program has ended, not the one of the line start
    sCmd = ConsoleCmd(sCmd .. " & echo( & call echo Exit code: %^errorlevel% & pause",
                      M.NameOf(sExe), sDir)
  else
    sCmd = 'start "" ' .. sCmd
  end
  Application.RunCommand(sCmd, sDir)
end

-- Debug a program in ADE. A console program uses a Windows Terminal window, if it is installed.
--   The window is held open by waitfor.exe: ADE starts the program in the console of that process
--   and ends it after the debug session, then the window waits for a key. Without Windows Terminal
--   the program gets a normal console window, which is closed when the program ends.
local function WaitForPIDs(sDir)
  local t = {}
  local _, s = Application.RunCommand('tasklist /fi "imagename eq waitfor.exe" /fo csv /nh', sDir)
  for sPID in (s or ""):gmatch('"waitfor%.exe","(%d+)"') do t[sPID] = true end
  return t
end

function M.DebugProgram(sExe, sArgs, sDir)
  local dPID = 0
  if M.IsConsoleExe(sExe) and
     Application.RunCommand("where /q wt.exe && where /q waitfor.exe", sDir) == 0 then
    local tOld = WaitForPIDs(sDir)
    Application.RunCommand(ConsoleCmd("waitfor /t 99999 ADEDebug" .. os.time() .. " >nul 2>&1 & echo( & pause",
                                      M.NameOf(sExe), sDir), sDir)
    local dEnd = os.time() + 6
    while dPID == 0 and os.time() < dEnd do
      for sPID in pairs(WaitForPIDs(sDir)) do
        if not tOld[sPID] then dPID = math.tointeger(tonumber(sPID)) end
      end
    end
  end
  if not Application.DebugStart(sExe, sArgs, dPID) and dPID ~= 0 then
    Application.RunCommand("taskkill /f /pid " .. dPID, sDir)
  end
end

-- A running executable can not be overwritten, but renamed.
-- sName: name of the executable without extension
-- Return: note for the output or nil, path of the renamed file or nil
local function FreeExecutable(sDir, sName)
  local sExe = sDir .. "\\" .. sName .. ".exe"
  if not M.FileExists(sExe) then return nil end
  local h = io.open(sExe, "r+b")                        -- Fails if the program is running
  if h then h:close() return nil end
  local sOld = sDir .. "\\" .. sName .. "_old.exe"
  os.remove(sOld)                                       -- Fails if an older copy still runs
  if not os.rename(sExe, sOld) then
    sOld = sDir .. "\\" .. sName .. "_old_" .. os.time() .. ".exe"
    if not os.rename(sExe, sOld) then
      return sName .. ".exe is in use and could not be renamed: linking will fail."
    end
  end
  return sName .. ".exe is running: renamed to " .. M.NameOf(sOld) .. ", the new " ..
         sName .. ".exe is used at the next start.", sOld
end

-- ---------------------------------------------------------------------------------------------------
-- Output and error list

-- Format the output of one step (see header).
-- Return: tOut (lines), tIssues (errors first, then warnings), dErrors, dWarnings, dFirstIssue
--   (index in tOut of the first located error)
local function Format(sTitle, sText, sDir, tResult, tNotes)
  local dErrors, dWarnings = 0, 0
  local tErrors, tWarnings = {}, {}
  local dFirstIssue                                     -- Output line of the first located error
  local tOut = { "# " .. sTitle .. "   [" .. M.ToVars(sDir) .. "]" }
  for _, sNote in ipairs(tNotes) do tOut[#tOut + 1] = "! " .. sNote end

  for sLine in (sText .. "\n"):gmatch("(.-)\n") do
    if IsStepLine(sLine) then
      tOut[#tOut + 1] = "> " .. M.ToVars(sLine)
    else
      tOut[#tOut + 1] = M.ToVars(sLine)                 -- The issues below keep the full paths
    end
    local sKind = LineKind(sLine)
    if sKind == "error" then dErrors = dErrors + 1 elseif sKind == "warning" then dWarnings = dWarnings + 1 end
    if sKind then
      local sFile, dLine, sMsg = LineLocation(sLine, sDir)
      if sFile then
        local tIssue = { kind = sKind, file = sFile, line = dLine, text = sMsg }
        table.insert(sKind == "error" and tErrors or tWarnings, tIssue)
        if sKind == "error" and not dFirstIssue then dFirstIssue = #tOut end
      end
    end
  end

  local sWhat = tResult.what
  if tResult.aborted then
    tOut[#tOut + 1] = string.format("= %s ABORTED (Esc)   Time: %d s", sWhat:upper(), tResult.seconds)
  elseif tResult.exit == -1 then
    tOut[#tOut + 1] = "= The command could not be started or was stopped."
  elseif tResult.failed or dErrors > 0 then
    tResult.failed = true
    tOut[#tOut + 1] = string.format("= %s FAILED   Errors: %d   Warnings: %d   Time: %d s",
                                    sWhat:upper(), math.max(dErrors, 1), dWarnings, tResult.seconds)
  else
    tOut[#tOut + 1] = string.format("= %s succeeded   Warnings: %d   Time: %d s",
                                    sWhat, dWarnings, tResult.seconds)
  end
  if sText:find("LNK1104") then
    tOut[#tOut + 1] = "! The executable is in use (LNK1104). Close it and build again."
  end
  if #tErrors + #tWarnings > 0 then
    tOut[#tOut + 1] = "! Double click a line with File(Line) to open the file at that line."
  end

  local tIssues = tErrors
  for _, t in ipairs(tWarnings) do tIssues[#tIssues + 1] = t end
  return tOut, tIssues, dErrors, dWarnings, dFirstIssue
end

-- Write the lines to the Output pane with one call and set its frame: "error", "warning" or "ok"
local function WriteOutput(tOut, sState)
  -- The output goes to the file of the output pane (ADE.ini [Application] OutputLocation, e.g.
  --   <Project>.adeout next to the .adeprj), the same file the View menu and the Output toolbar use.
  Application.OutputClear()
  Application.Output(table.concat(tOut, "\r\n") .. "\r\n")
  if Application.OutputState then                       -- Frame of the output pane
    Application.OutputState(sState)
  end
end

-- Format the output of one step and write it to the Output pane.
-- Return: tIssues, dErrors, dWarnings, dFirstIssue
local function Report(sTitle, sText, sDir, tResult, tNotes)
  local tOut, tIssues, dErrors, dWarnings, dFirstIssue = Format(sTitle, sText, sDir, tResult, tNotes)
  local sState = "ok"
  if tResult.aborted or tResult.failed or tResult.exit == -1 then
    sState = "error"
  elseif dWarnings > 0 then
    sState = "warning"
  end
  WriteOutput(tOut, sState)
  return tIssues, dErrors, dWarnings, dFirstIssue
end

-- Editor of the output pane (ADE_Output.adeout) or nil
function M.OutputEditor()
  for _, hEdit in ipairs(Application.GetEditors() or {}) do
    local sFile = Editor.GetFileName(hEdit):lower()
    if sFile:sub(-17) == "ade_output.adeout" then return hEdit end
  end
end

-- Select a line of the output pane (1 based)
function M.GotoOutputLine(dLine)
  local hOut = M.OutputEditor()
  if hOut and dLine then Editor.GotoLine(hOut, dLine) end
end

-- List of errors and warnings with a source location: the chosen one is opened at its line
function M.ShowIssues(tIssues, sDir)
  if #tIssues == 0 then return end
  local tRows, tColors = {}, {}
  for i, t in ipairs(tIssues) do
    local sFile = t.file
    if sFile:lower():sub(1, #sDir + 1) == (sDir .. "\\"):lower() then
      sFile = sFile:sub(#sDir + 2)                      -- Relative to the project
    end
    tRows[i] = { t.kind == "error" and "Error" or "Warning", sFile, tostring(t.line), t.text }
    tColors[i] = (t.kind == "error") and COLOR_ERROR or COLOR_WARNING
  end
  local n = Application.ListBox("Errors and warnings - double click opens the line",
                                { "Kind", "File", "Line", "Message" }, tRows, tColors)
  if n then
    local t = tIssues[n]
    if not Application.OpenFile(t.file, t.line) then
      Application.MsgBox("The file can not be opened:\r\n" .. t.file, "Build", 48)
    end
  end
end

-- ---------------------------------------------------------------------------------------------------
-- Steps

local function StepById(sId)
  for _, t in ipairs(M.STEPS) do
    if t.id == sId then return t end
  end
end

-- Path of devenv.exe as the build chain finds it (OA_SET.cmd: vswhere => %Debugger%), or nil
function M.FindDebugger(sDir)
  -- "call echo %Debugger%" expands the variable after OA_SET.cmd has set it
  local _, sOut = Application.RunCommand(
    'call "%OBJASM_PATH%\\Build\\OA_SET.cmd" >nul 2>&1 & call echo %Debugger%', sDir)
  local sPath
  for sRaw in (sOut or ""):gmatch("[^\r\n]+") do
    local sLine = sRaw:gsub('"', ""):gsub("^%s+", ""):gsub("%s+$", "")
    if sLine:lower():match("devenv%.exe$") then sPath = sLine end
  end
  if sPath and M.FileExists(sPath) then return sPath end
  return nil
end

-- File a step needs in the project folder
local function NeededFile(sStep, sName)
  local sNeed
  if FULL_BUILD[sStep] then
    sNeed = "Make.cmd"
  elseif sStep == "asm" then
    sNeed = sName .. ".asm"
  elseif sStep == "rc" then
    sNeed = sName .. ".rc"
  elseif sStep == "link" then
    sNeed = sName .. ".obj"
  end
  return sNeed
end

-- Run the command of a step in a project folder behind the busy curtain (BusyStart, the caller
--   calls BusyStop). sBusy: text of the curtain or nil for the default text.
-- Return: sText (tool output), tResult, tNotes, bSelf (self-build: ADE.exe itself was renamed)
--   tResult.exe: name of the linked executable without extension, nil if there is none
local function Execute(tStep, sStep, sDir, sName, sBusyText)
  -- Steps that write the executable: free it if it is running (self-build)
  local tNotes = {}
  local sFreed, sOld                                    -- Renamed executable: old name, new path
  if FULL_BUILD[sStep] or sStep == "link" or sStep == "rc" then
    -- "rc" (OA_PRE.cmd) only deletes the executable without suffix
    sFreed = (sStep ~= "rc") and M.FindExecutable(sDir, sName) or sName
    local sNote
    sNote, sOld = FreeExecutable(sDir, sFreed)
    if sNote then tNotes[#tNotes + 1] = sNote end
  end

  -- Command
  local sCmd, sBusy
  local sLogFile = sDir .. "\\Make.log"
  if FULL_BUILD[sStep] then
    os.remove(sLogFile)                                 -- Never show the log of an earlier build
    sCmd = "Make.cmd NOPAUSE"
    sBusy = "Building " .. sName .. " ..."
  else
    -- The OA_*.cmd scripts are parts of OA_BUILD.cmd: they need ProjectName, no LogFile (output to
    --   the console), echo off (/q) and delayed expansion (/v:on). The first failure ends the step.
    local function OaCall(sBat)
      return 'call "%OBJASM_PATH%\\Build\\' .. sBat .. '" NOPAUSE'
    end
    local tBat = { OaCall("OA_TARGET.cmd"), OaCall("OA_SET.cmd") }
    if M.FileExists(sDir .. "\\BUILD_PRE.cmd") then
      -- It may change the targets (TARGET_BITNESS, TARGET_SUFFIX_STR, ...). It may also write to
      --   !LogFile!, which must not be empty then.
      tBat[#tBat + 1] = 'set "LogFile=nul"'
      tBat[#tBat + 1] = 'call .\\BUILD_PRE.cmd NOPAUSE'
      tBat[#tBat + 1] = 'set "LogFile="'
    end
    for _, sBat in ipairs(STEP_SCRIPTS[sStep]) do tBat[#tBat + 1] = OaCall(sBat) end
    sCmd = 'set "ProjectName=' .. sName .. '"& set "LogFile="& cmd /d /q /v:on /s /c "' ..
           table.concat(tBat, " && ") .. '"'
    sBusy = tStep.name .. " " .. sName .. " ..."
  end

  if sBusyText then sBusy = sBusyText end
  local dStart = os.time()
  Application.BusyStart(sBusy .. "   (Esc = abort)")
  local dExit, sOut, bAborted = Application.RunCommand(sCmd .. " <nul", sDir)
  local tResult = { what = tStep.name, exit = dExit, aborted = bAborted, seconds = os.time() - dStart,
                    project = sName }
  local sConsole = M.Clean(sOut)

  -- Make.log holds the complete tool output of Make.cmd. Messages that only went to the console
  --   are added.
  local sText = sConsole
  if FULL_BUILD[sStep] then
    local sLog = M.ReadFile(sLogFile)
    if sLog and #sLog > 0 then
      sText = M.Clean(sLog)
      for sRaw in sConsole:gmatch("[^\n]+") do
        local sLine = sRaw:gsub("^%s+", ""):gsub("%s+$", "")
        if (sLine:find("ERROR") or sLine:find("not found")) and not sText:find(sLine, 1, true) then
          sText = sText .. "\n" .. sLine
        end
      end
    end
  end
  tResult.failed = (dExit ~= 0) or sText:find("%*%*%*%* ERROR %*%*%*%*") ~= nil

  -- OA_LINK.cmd: "Linking object modules to EXE-file ...". Without it (DLL, LIB) an executable in
  --   the folder is not a result of this build.
  if not tResult.failed and not bAborted and sText:find("to EXE-file", 1, true) then
    tResult.exe = M.FindExecutable(sDir, sName)
  end

  -- The renamed executable was not written again (other suffix, failed build): undo the renaming
  if sOld and not M.FileExists(sDir .. "\\" .. sFreed .. ".exe") and
     os.rename(sOld, sDir .. "\\" .. sFreed .. ".exe") then
    tNotes[#tNotes] = nil
    sOld = nil
  end
  -- Any other program that is still running (e.g. in the debugger) does not matter: the new one is
  --   started as a second instance
  local bSelf = (sOld ~= nil) and tResult.exe ~= nil and tResult.exe:lower() == sFreed:lower() and
                IsAde(sDir, sFreed)
  return sText, tResult, tNotes, bSelf
end

-- Run a build step ("all", "run", "debug", "asm", "rc", "link", see header)
function M.Run(sStep)
  local tStep = StepById(sStep)
  if not tStep then error("ADE_BuildLib: unknown step " .. tostring(sStep)) end

  local sDir, sName = M.FindProject()
  if not sDir then
    Application.MsgBox(sName, tStep.name, 48)
    return
  end

  local sNeed = NeededFile(sStep, sName)
  if not M.FileExists(sDir .. "\\" .. sNeed) then
    Application.MsgBox(sNeed .. " not found in\r\n" .. sDir, tStep.name, 48)
    return
  end

  M.SaveAll()

  local sText, tResult, tNotes, bSelf = Execute(tStep, sStep, sDir, sName)
  Application.BusyStop()
  local bAborted = tResult.aborted

  -- Start the executable ("run")
  local sExeName = tResult.exe                          -- With suffix, nil: no executable built
  local sArgs = M.ProgramArgs(sDir, sName)
  if sStep == "run" and not tResult.failed and not bAborted then
    if not sExeName then
      tNotes[#tNotes + 1] = "No " .. sName .. ".exe to start (DLL or LIB project?)."
    elseif bSelf then
      tNotes[#tNotes + 1] = sExeName .. ".exe is this program: restart it to use the new build."
    else
      M.StartProgram(sDir .. "\\" .. sExeName .. ".exe", sArgs, sDir)
      tNotes[#tNotes + 1] = "Started " .. sExeName .. ".exe" .. (sArgs ~= "" and " " .. sArgs or "")
    end
  end

  -- Open the executable in the Visual Studio debugger ("debug")
  if sStep == "debug" and not tResult.failed and not bAborted then
    if not sExeName then
      tNotes[#tNotes + 1] = "No " .. sName .. ".exe to debug (DLL or LIB project?)."
    else
      local sExe = sDir .. "\\" .. sExeName .. ".exe"
      local sDevenv = M.FindDebugger(sDir)
      if not sDevenv then
        tNotes[#tNotes + 1] = "Visual Studio (devenv.exe) was not found (OA_SET.cmd, vswhere)."
      else
        -- start: the debugger runs on its own, ADE does not wait for it
        Application.RunCommand('start "" "' .. sDevenv .. '" /debugexe "' .. sExe .. '"' ..
                               (sArgs ~= "" and " " .. CmdText(sArgs) or ""), sDir)
        tNotes[#tNotes + 1] = sExeName .. ".exe opened in the Visual Studio debugger (F5 starts it)."
        if bSelf then
          tNotes[#tNotes + 1] = "The new " .. sExeName .. ".exe runs as a second instance."
        end
      end
    end
  end

  -- Debug the executable in ADE ("ade"). It is started after the report: its output follows it.
  local sDebugExe
  if sStep == "ade" and not tResult.failed and not bAborted then
    if not Application.DebugStart then
      tNotes[#tNotes + 1] = "This ADE has no debugger (Application.DebugStart)."
    elseif not sExeName then
      tNotes[#tNotes + 1] = "No " .. sName .. ".exe to debug (DLL or LIB project?)."
    else
      sDebugExe = sDir .. "\\" .. sExeName .. ".exe"
      if not M.FileExists(sDir .. "\\" .. sExeName .. ".pdb") and
         not M.FileExists(sDir .. "\\" .. sName .. ".pdb") then
        tNotes[#tNotes + 1] = "No PDB found: breakpoints need DEBUG(...) in SysSetup."
      end
    end
  end

  local tIssues, _, _, dFirstIssue = Report(tStep.name .. " " .. sName, sText, sDir, tResult, tNotes)

  if bAborted then
    Application.MsgBox(tStep.name .. " was aborted (Esc).\r\n\r\n" ..
                       "Files of the interrupted step may be incomplete.", tStep.name, 48)
  elseif tResult.failed then
    M.GotoOutputLine(dFirstIssue)                       -- First error: double click opens it
    if USE_ISSUE_LIST then M.ShowIssues(tIssues, sDir) end
  elseif sDebugExe then
    M.DebugProgram(sDebugExe, sArgs, sDir)
  end
end

-- Start the executable of the project (no build): the one of the last build, if there are several
--   (32/64 bit, ...). The project is found like for a build step.
function M.Start()
  local sDir, sName = M.FindProject()
  if not sDir then
    Application.MsgBox(sName, "Run", 48)
    return
  end
  local sExeName = M.FindExecutable(sDir, sName)
  if not sExeName then
    Application.MsgBox("No " .. sName .. ".exe found in\r\n" .. sDir .. "\r\n\r\n" ..
                       "Build the project first (DLL or LIB project?).", "Run", 48)
    return
  end
  M.StartProgram(sDir .. "\\" .. sExeName .. ".exe", M.ProgramArgs(sDir, sName), sDir)
end

-- Choose a step from a list and run it. tSteps: steps to show (see M.STEPS)
local function StepMenu(tSteps)
  local tRows = {}
  for i, t in ipairs(tSteps) do tRows[i] = { t.name, t.info } end
  local sDir, sName = M.FindProject()                  -- Caption with the project name
  local sCaption = sDir and ("Build - " .. sName) or "Build"
  local n = Application.ListBox(sCaption, { "Step", "Description" }, tRows)
  if not n then return end                              -- Cancel: nothing is saved or built
  M.SaveAll()                                           -- All changes, right after the selection
  M.Run(tSteps[n].id)
end

-- EXE project: all steps
function M.Menu()
  StepMenu(M.STEPS)
end

-- DLL project: a DLL can not be started, so there is no "run" and no "debug"
M.DLL_STEPS = {
  { id = "all",  name = "Build all",         info = "Make.cmd: resources, assemble, link" },
  { id = "asm",  name = "Assemble",          info = "OA_ASM.cmd: .asm => .obj" },
  { id = "rc",   name = "Compile resources", info = "OA_RES.cmd: .rc => .res (deletes previous build files)" },
  { id = "link", name = "Link",              info = "OA_LINK.cmd: .obj + .res + .def => .dll + .lib" },
}

function M.MenuDLL()
  StepMenu(M.DLL_STEPS)
end

-- ---------------------------------------------------------------------------------------------------
-- Solution

M.SOLUTION_STEPS = { "all", "asm", "rc", "link" }

-- Expand a path of a solution file: $(ObjAsmDir), $(AdeDir), %EnvVar%; relative to sBase
local function ExpandPath(sPath, sBase)
  local s = sPath:gsub('^"', ""):gsub('"$', "")
  s = s:gsub("%$%((%w+)%)", function(sVar)
    local sLow = sVar:lower()
    local sVal
    if sLow == "objasmdir" then sVal = os.getenv("OBJASM_PATH")
    elseif sLow == "adedir" then sVal = AdeDir() end
    return sVal and (sVal:gsub("[\\/]+$", "")) or nil
  end)
  s = s:gsub("%%([^%%]+)%%", function(sVar) return os.getenv(sVar) end)
  if not IsAbsolute(s) then
    s = sBase .. "\\" .. s:gsub("^%.[\\/]", "")
  end
  return s
end

-- Projects of the solution file (as saved): table of { file = <.adeprj>, dir = <folder> }, name
--   of the solution. Return nil, sMessage if there is no saved solution.
function M.SolutionProjects()
  local sSln = Application.GetSolution()
  if not sSln or sSln == "" then
    return nil, "The solution has no file yet. Save it first."
  end
  local sJson = M.ReadFile(sSln)
  if not sJson then return nil, "The solution file can not be read:\r\n" .. sSln end
  local bOk, tSln = pcall(require("json").decode, sJson)
  if not bOk or type(tSln) ~= "table" then
    return nil, "The solution file is not valid:\r\n" .. sSln
  end
  local sBase = M.DirOf(sSln)
  local tPrj = {}
  for _, t in ipairs(tSln.Projects or {}) do
    if type(t.FileName) == "string" and t.FileName ~= "" then
      local sFile = ExpandPath(t.FileName, sBase)
      tPrj[#tPrj + 1] = { file = sFile, dir = M.DirOf(sFile) }
    end
  end
  local sName = (type(tSln.Solution) == "table" and tSln.Solution.Name) or M.NameOf(sSln)
  if #tPrj == 0 then return nil, "The solution has no projects." end
  return tPrj, sName
end

-- Run a step ("all", "asm", "rc" or "link") for all projects of the solution, in their order in
--   the solution file. Changed files, projects and the solution are saved first. All results go
--   to the output pane: one block per project ("# " title line ... "= " result line), then a
--   summary. A project without the needed file (Make.cmd, .asm, .rc, .obj) is skipped. Esc aborts
--   the running step and the remaining projects. After a failure the first error is selected.
function M.RunSolution(sStep)
  local tStep = StepById(sStep)
  if not tStep or sStep == "run" or sStep == "debug" or sStep == "ade" then
    error("ADE_BuildLib: step " .. tostring(sStep) .. " can not be run for a solution")
  end
  local sCaption = tStep.name .. " - solution"

  M.SaveAll()                                           -- The solution file must be up to date
  local tPrj, sSlnName = M.SolutionProjects()
  if not tPrj then
    Application.MsgBox(sSlnName, sCaption, 48)
    return
  end

  local tAsmDir = AsmDirs()
  local tAll = {}
  local dOk, dFailed, dSkipped, dWarnTotal = 0, 0, 0, 0
  local dFirstIssue
  local bAborted = false
  local dStart = os.time()

  for i, t in ipairs(tPrj) do
    local sName = t.dir and ProjectName(t.dir, tAsmDir)
    local sNeed = sName and NeededFile(sStep, sName)
    if not sName or not M.FileExists(t.dir .. "\\" .. sNeed) then
      dSkipped = dSkipped + 1
      tAll[#tAll + 1] = "# " .. tStep.name .. " " .. (M.NameOf(t.file):gsub("%.[^.]*$", "")) ..
                        "   [" .. M.ToVars(t.dir or "") .. "]"
      tAll[#tAll + 1] = "! Skipped: " .. (sName and (sNeed .. " not found.") or "no .asm file found.")
    else
      local sBusy = string.format("%s %s (%d/%d) ...", tStep.name, sName, i, #tPrj)
      local sText, tResult, tNotes = Execute(tStep, sStep, t.dir, sName, sBusy)
      local tOut, _, _, dWarnings, dFirst = Format(tStep.name .. " " .. sName, sText, t.dir,
                                                   tResult, tNotes)
      if dFirst and not dFirstIssue then dFirstIssue = #tAll + dFirst end
      for _, s in ipairs(tOut) do tAll[#tAll + 1] = s end
      dWarnTotal = dWarnTotal + dWarnings
      if tResult.aborted then
        bAborted = true
        dFailed = dFailed + 1
        break
      elseif tResult.failed or tResult.exit == -1 then
        dFailed = dFailed + 1
      else
        dOk = dOk + 1
      end
    end
  end
  Application.BusyStop()

  local dNotRun = #tPrj - dOk - dFailed - dSkipped
  local sSummary = string.format("%s, solution %s: %d succeeded, %d failed, %d skipped",
                                 tStep.name, sSlnName, dOk, dFailed, dSkipped)
  if dNotRun > 0 then sSummary = sSummary .. string.format(", %d not run", dNotRun) end
  sSummary = sSummary .. string.format("   Warnings: %d   Time: %d s", dWarnTotal, os.time() - dStart)
  if bAborted then sSummary = sSummary .. "   ABORTED (Esc)" end
  tAll[#tAll + 1] = "= " .. sSummary

  local sState = "ok"
  if bAborted or dFailed > 0 then
    sState = "error"
  elseif dWarnTotal > 0 or dSkipped > 0 then
    sState = "warning"
  end
  WriteOutput(tAll, sState)

  if bAborted then
    Application.MsgBox(tStep.name .. " was aborted (Esc).\r\n\r\n" ..
                       "Files of the interrupted step may be incomplete.", sCaption, 48)
  elseif dFailed > 0 then
    M.GotoOutputLine(dFirstIssue)                       -- First error: double click opens it
  end
end

-- Choose a step from a list and run it for all projects of the solution
function M.SolutionMenu()
  local tRows, tIds = {}, {}
  for _, sId in ipairs(M.SOLUTION_STEPS) do
    local t = StepById(sId)
    tRows[#tRows + 1] = { t.name, t.info }
    tIds[#tIds + 1] = sId
  end
  local tPrj, sSlnName = M.SolutionProjects()
  local sCaption = "Build solution"
  if tPrj then sCaption = string.format("Build solution - %s (%d projects)", sSlnName, #tPrj) end
  local n = Application.ListBox(sCaption, { "Step", "Description" }, tRows)
  if not n then return end                              -- Cancel: nothing is saved or built
  M.RunSolution(tIds[n])
end

return M
