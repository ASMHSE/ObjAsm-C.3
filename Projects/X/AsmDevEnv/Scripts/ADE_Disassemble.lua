-- Title:   ADE_Disassemble.lua
-- Purpose: Show the machine code of the procedure / Method at the caret, mixed with its source lines.
--          This is the code that the assembler really generates for macros, invoke, OCall, .if, etc.
--
--          1. Changed files are saved. The project of the active file is assembled with the build
--             chain settings (SysSetup, BUILD_PRE.cmd, OPT_ASM_*.txt) plus line numbers (-Zd -Zi8)
--             into a temporary OBJ. The files of the project folder are not touched.
--          2. The OBJ is disassembled with the Visual Studio disassembler (link.exe /DUMP /DISASM,
--             the same as dumpbin.exe /DISASM). link.exe is found by OA_SET.cmd.
--          3. The code of the procedure at the caret is shown in an Editor and the caret is placed
--             on the code of the source line. If the caret is not inside a procedure, the procedures
--             of the active file are listed. The first list entry shows all of them.
--
--          Listing:
--            ;   123: source line
--                mnemonic operands                   ; address  instruction bytes
--            Addresses are offsets in the code section of the OBJ (not linked yet).
--            L_xxxx: jump targets inside of the procedure, named by their address.
--          Only code of this assembly is found: objects linked from precompiled libraries
--          (LoadObjects) and procedures that are excluded by conditional assembly have no code here.
--
-- Files:   %TEMP%\ADE_Disasm.asm (listing, replaced each time), .obj and .txt (deleted afterwards)
-- Author:  G. Friedrich
-- Version: 1.0, December 2026

local Bld = require("ADE_BuildLib")

local TITLE       = "Disassemble"
local SHOW_BYTES  = true              -- false: only the address in the comment
local COL_COMMENT = 60                -- Column of the address comment
local MAX_GAP     = 40                -- Source lines without code are shown up to this number

local TMP     = (os.getenv("TEMP") or "."):gsub("[\\/]+$", "") .. "\\ADE_Disasm"
local OBJFILE = TMP .. ".obj"
local TXTFILE = TMP .. ".txt"
local LSTFILE = TMP .. ".asm"

-- ------------------------------------------------------------------------------------------------
-- Helpers

local function Warn(sText)
  Application.MsgBox(sText, TITLE, 48)
end

-- Text of tools and OBJ files is ANSI, ADE expects UTF-8
local function ToUtf8(s)
  if utf8.len(s) then return s end
  return (s:gsub("[\128-\255]", function(c) return utf8.char(c:byte()) end))
end

-- Comparable form of a path: lower case, single "\", "." and ".." resolved
local function PathKey(sPath)
  local tOut = {}
  for sPart in ToUtf8(sPath):gsub("/", "\\"):gmatch("[^\\]+") do
    if sPart == ".." and #tOut > 1 then
      tOut[#tOut] = nil
    elseif sPart ~= "." then
      tOut[#tOut + 1] = sPart
    end
  end
  return table.concat(tOut, "\\"):lower()
end

-- Last index i of the sorted table t with t[i].addr <= dAddr, or 0
local function FindLast(t, dAddr)
  local dLo, dHi = 1, #t
  while dLo <= dHi do
    local dMid = (dLo + dHi) // 2
    if t[dMid].addr <= dAddr then dLo = dMid + 1 else dHi = dMid - 1 end
  end
  return dHi
end

-- ------------------------------------------------------------------------------------------------
-- OBJ file (COFF with CodeView 8 line numbers). sDir: folder in which it was assembled
-- Return: { code = {section numbers}, procs = {addr, size, name, sect}, lines = {addr, line, file,
--   key, sect} }, the last two sorted by section and address. nil, sMessage on failure.

local function ReadObj(sFile, sDir)
  local s = Bld.ReadFile(sFile)
  if not s or #s < 20 then return nil, "The object file could not be read." end
  local unpack = string.unpack
  local dMachine, dSections, _, dSymPos, dSymCount, dOptSize = unpack("<I2I2I4I4I4I2", s)
  if dMachine ~= 0x8664 and dMachine ~= 0x14C then return nil, "Unknown object file format." end

  -- Symbols
  local dStrPos = dSymPos + dSymCount * 18
  local tSym, tFunc = {}, {}
  local i = 0
  while i < dSymCount do
    local dPos = dSymPos + i * 18 + 1
    local dZero, dOff = unpack("<I4I4", s, dPos)
    local sName
    if dZero == 0 then
      sName = unpack("z", s, dStrPos + dOff + 1)
    else
      sName = s:sub(dPos, dPos + 7):gsub("%z.*", "")
    end
    local dValue, dSect, dType, _, dAux = unpack("<I4i2I2BB", s, dPos + 8)
    tSym[i] = { value = dValue, sect = dSect }
    if dType == 0x20 and dSect > 0 then
      tFunc[#tFunc + 1] = { addr = dValue, name = sName, sect = dSect }
    end
    i = i + 1 + dAux
  end

  -- Sections
  local tCode, tIsCode, tDebug = {}, {}, {}
  for n = 1, dSections do
    local dPos = 20 + dOptSize + (n - 1) * 40 + 1
    local sName = s:sub(dPos, dPos + 7):gsub("%z.*", "")
    local dSize, dRaw, dRel, _, dRelCount = unpack("<I4I4I4I4I2", s, dPos + 16)
    local dFlags = unpack("<I4", s, dPos + 36)
    if dFlags & 0x20 ~= 0 and dSize > 0 then            -- IMAGE_SCN_CNT_CODE
      tCode[#tCode + 1] = n
      tIsCode[n] = dSize
    elseif sName == ".debug$S" and dSize > 4 then
      if dFlags & 0x01000000 ~= 0 then                  -- IMAGE_SCN_LNK_NRELOC_OVFL
        dRelCount = unpack("<I4", s, dRel + 1)
      end
      tDebug[#tDebug + 1] = { raw = dRaw, size = dSize, rel = dRel, count = dRelCount }
    end
  end
  if #tCode == 0 then return nil, "The object file contains no code." end

  local tLines, tProcs, tKnown = {}, {}, {}
  local function AddProc(dSect, dAddr, dSize, sName)
    local sKey = dSect .. ":" .. dAddr
    if tIsCode[dSect] and not tKnown[sKey] then
      tKnown[sKey] = true
      tProcs[#tProcs + 1] = { addr = dAddr, size = dSize, name = sName, sect = dSect }
    end
  end

  for _, tD in ipairs(tDebug) do
    -- Relocations: position => symbol
    local tRel = {}
    for n = 0, tD.count - 1 do
      local dVA, dSymIdx = unpack("<I4I4", s, tD.rel + n * 10 + 1)
      tRel[dVA] = tSym[dSymIdx]
    end
    -- Address field (offset, section) at a position of the debug section
    local function Address(dPos)
      local t = tRel[dPos]
      return unpack("<I4", s, tD.raw + dPos + 1) + (t and t.value or 0),
             (t and t.sect > 0) and t.sect or tCode[1]
    end

    -- Subsections
    local tSub = {}
    local dPos = 4
    while dPos + 8 <= tD.size do
      local dKind, dLen = unpack("<I4I4", s, tD.raw + dPos + 1)
      tSub[#tSub + 1] = { kind = dKind, pos = dPos + 8, len = dLen }
      dPos = dPos + 8 + ((dLen + 3) & ~3)
    end
    local dStrTab, dChkSum
    for _, t in ipairs(tSub) do
      if t.kind == 0xF3 then dStrTab = t.pos elseif t.kind == 0xF4 then dChkSum = t.pos end
    end

    local tFiles = {}                                   -- File ID => { name, key }
    local function FileOf(dID)
      local t = tFiles[dID]
      if not t then
        local dName = unpack("<I4", s, tD.raw + dChkSum + dID + 1)
        local sName = unpack("z", s, tD.raw + dStrTab + dName + 1)
        if sName:match("^%.") then                      -- UASM: ".\\x.inc", "..\\x.inc" as written
          sName = sDir .. "\\" .. sName
        elseif sName:match("^\\[^\\]") then            -- "\\Folder\\x.inc": the drive is missing
          sName = (sDir:match("^%a:") or "") .. sName
        end
        t = { name = sName, key = PathKey(sName) }
        tFiles[dID] = t
      end
      return t
    end

    for _, t in ipairs(tSub) do
      if t.kind == 0xF2 and dStrTab and dChkSum then    -- Line numbers
        local dBase, dSect = Address(t.pos)
        local dFlags = unpack("<I2", s, tD.raw + t.pos + 6 + 1)
        local p, dEnd = t.pos + 12, t.pos + t.len
        while p + 12 <= dEnd do
          local dID, dCount, dBlock = unpack("<I4I4I4", s, tD.raw + p + 1)
          local tFile = FileOf(dID)
          for n = 0, dCount - 1 do
            local dOff, dLine = unpack("<I4I4", s, tD.raw + p + 12 + n * 8 + 1)
            dLine = dLine & 0xFFFFFF
            if dLine > 0 and dLine < 0xF00000 then
              tLines[#tLines + 1] = { addr = dBase + dOff, line = dLine, file = tFile.name,
                                      key = tFile.key, sect = dSect, idx = #tLines }
            end
          end
          p = p + math.max(dBlock, 12 + dCount * ((dFlags & 1 ~= 0) and 12 or 8))
        end
      elseif t.kind == 0xF1 then                        -- Symbols: procedures with their size
        local p, dEnd = t.pos, t.pos + t.len
        while p + 4 <= dEnd do
          local dLen, dKind = unpack("<I2I2", s, tD.raw + p + 1)
          if dLen < 2 then break end
          if dKind == 0x1110 or dKind == 0x110F or dKind == 0x1147 or dKind == 0x1146 then
            local dSize = unpack("<I4", s, tD.raw + p + 16 + 1)
            local dAddr, dSect = Address(p + 32)
            AddProc(dSect, dAddr, dSize, (unpack("z", s, tD.raw + p + 39 + 1)))
          end
          p = p + 2 + dLen
        end
      end
    end
  end
  for _, t in ipairs(tFunc) do AddProc(t.sect, t.addr, 0, t.name) end   -- Without debug symbols

  local function Order(a, b)
    if a.sect ~= b.sect then return a.sect < b.sect end
    if a.addr ~= b.addr then return a.addr < b.addr end
    return (a.idx or 0) < (b.idx or 0)
  end
  table.sort(tLines, Order)
  table.sort(tProcs, Order)
  for n, t in ipairs(tProcs) do                         -- Missing or too large sizes
    local tNext = tProcs[n + 1]
    local dEnd = (tNext and tNext.sect == t.sect) and tNext.addr or tIsCode[t.sect]
    if t.size == 0 or t.addr + t.size > dEnd then t.size = dEnd - t.addr end
  end
  return { code = tCode, procs = tProcs, lines = tLines }
end

-- Assign the line entries to their procedures: tProc.lines, .key/.file (file of the first line),
--   .first/.last (range of the source lines in that file)
local function MapLines(tObj)
  local dLine = 1
  local tLines = tObj.lines
  for _, tProc in ipairs(tObj.procs) do
    local tOwn = {}
    while tLines[dLine] and (tLines[dLine].sect < tProc.sect or
          (tLines[dLine].sect == tProc.sect and tLines[dLine].addr < tProc.addr)) do
      dLine = dLine + 1
    end
    while tLines[dLine] and tLines[dLine].sect == tProc.sect and
          tLines[dLine].addr < tProc.addr + tProc.size do
      tOwn[#tOwn + 1] = tLines[dLine]
      dLine = dLine + 1
    end
    tProc.lines = tOwn
    if tOwn[1] then
      tProc.key, tProc.file = tOwn[1].key, tOwn[1].file
      tProc.first, tProc.last = tOwn[1].line, tOwn[1].line
      for _, t in ipairs(tOwn) do
        if t.key == tProc.key then
          tProc.first = math.min(tProc.first, t.line)
          tProc.last = math.max(tProc.last, t.line)
        end
      end
    end
  end
end

-- ------------------------------------------------------------------------------------------------
-- Output of link.exe /DUMP /DISASM
--   "  0000000000000028: C7 45 00 03 00 00  mov         dword ptr [rbp],3"
--   "                    00"                                                 (more bytes)
--   "Symbol:"

-- Collect the instructions of the procedures: tProc.code = { addr, bytes, text, label }
local function ReadDisasm(sFile, tObj, tProcs)
  local h = io.open(sFile, "rb")
  if not h then return false end
  for _, t in ipairs(tProcs) do t.code = {} end

  local dSectIdx, dPrev = 1, -1
  local dCur = 1                                        -- Index in tProcs (sorted)
  local tLast, sLabel
  for sRaw in h:lines() do
    local sLine = sRaw:gsub("%s+$", "")
    local sAddr, sRest = sLine:match("^%s+(%x+): (.*)$")
    if sAddr then
      local dAddr = tonumber(sAddr, 16)
      if dAddr < dPrev then dSectIdx = dSectIdx + 1 end -- The next code section starts
      dPrev = dAddr
      local dSect = tObj.code[dSectIdx] or 0
      tLast = nil
      local tProc = tProcs[dCur]
      while tProc and (tProc.sect < dSect or
            (tProc.sect == dSect and tProc.addr + tProc.size <= dAddr)) do
        dCur = dCur + 1
        tProc = tProcs[dCur]
      end
      if not tProc then break end
      if tProc.sect == dSect and dAddr >= tProc.addr then
        local sBytes = ""
        local p = 1
        while true do                                   -- Bytes are upper case, mnemonics lower case
          local sByte = sRest:match("^([%dA-F][%dA-F]) ", p) or sRest:match("^([%dA-F][%dA-F])$", p)
          if not sByte then break end
          sBytes = sBytes .. sByte .. " "
          p = p + 3
        end
        tLast = { addr = dAddr, bytes = sBytes, text = sRest:sub(p):gsub("^%s+", ""), label = sLabel }
        tProc.code[#tProc.code + 1] = tLast
      end
      sLabel = nil
    elseif tLast and sLine:match("^%s+[%dA-F][%dA-F][%dA-F ]*$") then
      tLast.bytes = tLast.bytes .. sLine:gsub("^%s+", "") .. " "
    else
      tLast = nil
      sLabel = sLine:match("^(%S.*):$") or sLabel
    end
  end
  h:close()
  return true
end

-- ------------------------------------------------------------------------------------------------
-- Listing

local tSources = {}                                     -- Path key => lines of the file or false
local function SourceLine(tEntry, dLine)
  local t = tSources[tEntry.key]
  if t == nil then
    local s = Bld.ReadFile(tEntry.file)
    t = false
    if s then
      t = {}
      for sLine in (s:gsub("\r\n", "\n") .. "\n"):gmatch("(.-)\n") do t[#t + 1] = sLine end
    end
    tSources[tEntry.key] = t
  end
  return t and t[dLine] or nil
end

-- Append the listing of a procedure to tOut.
-- sKey, dCaret: source position to look for. Return: its line in tOut or nil
local function ListProc(tOut, tProc, tNames, sKey, dCaret)
  local dFound, dBest
  local function Add(s) tOut[#tOut + 1] = s end

  local sWhere = tProc.file and string.format("   %s(%d)", Bld.NameOf(tProc.file), tProc.first) or ""
  Add("; " .. string.rep("-", 98))
  Add(string.format("; %s   %d bytes, %d instructions%s", tProc.name, tProc.size, #tProc.code, sWhere))
  Add("")

  -- Jump targets inside of the procedure
  local dEnd = tProc.addr + tProc.size
  local tIsInstr, tTarget = {}, {}
  for _, t in ipairs(tProc.code) do tIsInstr[t.addr] = true end
  for _, t in ipairs(tProc.code) do
    local sOp, sHex = t.text:match("^(%a+)%s+(%x+)$")
    if sOp and (#sHex == 8 or #sHex == 16) and
       (sOp:match("^j") or sOp:match("^loop") or sOp == "call") then
      local dTo = tonumber(sHex, 16)
      if dTo > tProc.addr and dTo < dEnd and tIsInstr[dTo] then
        tTarget[dTo] = string.format("L_%04X", dTo)
        t.text = string.format("%-11s %s", sOp, tTarget[dTo])
      elseif tNames[tProc.sect .. ":" .. dTo] then
        t.text = string.format("%-11s %s", sOp, tNames[tProc.sect .. ":" .. dTo])
      end
    end
  end

  local dNext = 1                                       -- Next line entry
  local tPrev                                           -- Previous line entry
  for _, t in ipairs(tProc.code) do
    -- Source lines
    while tProc.lines[dNext] and tProc.lines[dNext].addr <= t.addr do
      local tL = tProc.lines[dNext]
      dNext = dNext + 1
      local dFrom = tL.line
      if tPrev and tPrev.key == tL.key and tL.line > tPrev.line and tL.line - tPrev.line <= MAX_GAP then
        dFrom = tPrev.line + 1                          -- Also the lines without code
      end
      if not (tPrev and tPrev.key == tL.key and tPrev.line == tL.line) then
        if tPrev then Add("") end
        if (tPrev and tPrev.key or tProc.key) ~= tL.key then
          Add("; " .. Bld.NameOf(tL.file) .. ":")
        end
        for n = dFrom, tL.line do
          Add((string.format("; %5d: %s", n, SourceLine(tL, n) or ""):gsub("%s+$", "")))
        end
      end
      if dCaret and tL.key == sKey and tL.line <= dCaret and (not dBest or tL.line > dBest) then
        dBest, dFound = tL.line, #tOut + 1
      end
      tPrev = tL
    end
    -- Labels and instruction
    if t.label and t.addr ~= tProc.addr and not t.label:find("$$", 1, true) then
      Add(t.label .. ":")
    end
    if tTarget[t.addr] then Add(tTarget[t.addr] .. ":") end
    local sText = "    " .. t.text
    local sInfo = string.format("; %08X", t.addr)
    if SHOW_BYTES then sInfo = sInfo .. "  " .. t.bytes:gsub("%s+$", "") end
    Add(sText .. string.rep(" ", math.max(COL_COMMENT - #sText, 1)) .. sInfo)
  end
  Add("")
  return dFound
end

-- Write the listing and show it. An Editor with the previous listing is closed first.
local function ShowListing(tOut, dLine)
  for _, hEdit in ipairs(Application.GetEditors() or {}) do
    if PathKey(Editor.GetFileName(hEdit) or "") == PathKey(LSTFILE) then
      Editor.Close(hEdit)                               -- Asks if the user has changed it
      break
    end
  end
  local h = io.open(LSTFILE, "wb")
  if not h then Warn("The listing can not be written:\r\n" .. LSTFILE) return end
  h:write(table.concat(tOut, "\r\n"), "\r\n")
  h:close()
  if not Application.OpenFile(LSTFILE, dLine or 1) then
    Warn("The listing can not be opened:\r\n" .. LSTFILE)
  end
end

-- ------------------------------------------------------------------------------------------------
-- Assemble and disassemble

local function RunTools(sDir, sName)
  local function OaCall(sBat)
    return 'call "%OBJASM_PATH%\\Build\\' .. sBat .. '" NOPAUSE'
  end
  -- As in ADE_BuildLib.lua (single steps)
  local tCmd = { OaCall("OA_TARGET.cmd"), OaCall("OA_SET.cmd") }
  if Bld.FileExists(sDir .. "\\BUILD_PRE.cmd") then
    tCmd[#tCmd + 1] = 'set "LogFile=nul"'
    tCmd[#tCmd + 1] = 'call .\\BUILD_PRE.cmd NOPAUSE'
    tCmd[#tCmd + 1] = 'set "LogFile="'
  end
  tCmd[#tCmd + 1] = '!Assembler! @"%OBJASM_PATH%\\Build\\Options\\OPT_ASM_!TARGET_MODE!_!TARGET_BITNESS!.txt"' ..
                    ' -Zd -Zi8 -Fo"' .. OBJFILE .. '" !ProjectName!.asm'
  -- The 64 bit link.exe handles 32 and 64 bit objects
  tCmd[#tCmd + 1] = '!Linker64! /DUMP /NOLOGO /DISASM /OUT:"' .. TXTFILE .. '" "' .. OBJFILE .. '"'

  os.remove(OBJFILE)                                    -- Never use the files of an earlier run
  os.remove(TXTFILE)
  return Application.RunCommand('set "ProjectName=' .. sName .. '"& set "LogFile="& ' ..
    'cmd /d /q /v:on /s /c "' .. table.concat(tCmd, " && ") .. '" <nul', sDir)
end

local function ShowFailure(sDir, sName, sOut)
  local tOut = { "# " .. TITLE .. " " .. sName .. "   [" .. Bld.ToVars(sDir) .. "]" }
  for sLine in (Bld.Clean(sOut) .. "\n"):gmatch("(.-)\n") do tOut[#tOut + 1] = Bld.ToVars(sLine) end
  if not Bld.FileExists(OBJFILE) then
    tOut[#tOut + 1] = "= " .. TITLE:upper() .. " FAILED   The project could not be assembled."
  else
    tOut[#tOut + 1] = "= " .. TITLE:upper() .. " FAILED   link.exe /DUMP /DISASM reported an error."
  end
  Application.OutputClear()
  Application.Output(table.concat(tOut, "\r\n") .. "\r\n")
  if Application.OutputState then Application.OutputState("error") end
end

-- Procedure at the caret, otherwise chosen from a list.
-- Return: table of procedures (sorted), bAtCaret; nil = canceled or nothing found
local function SelectProcs(tObj, sFile, dCaret)
  local sKey = PathKey(sFile)
  local tOwn = {}
  for _, t in ipairs(tObj.procs) do
    if t.key == sKey then
      if dCaret >= t.first and dCaret <= t.last + 1 then return { t }, true end   -- + 1: endp
      tOwn[#tOwn + 1] = t
    end
  end
  if #tOwn == 0 then
    Warn("This assembly contains no code of\r\n" .. sFile .. "\r\n\r\n" ..
         "Is the file part of the active project? Objects from precompiled libraries " ..
         "(LoadObjects) are not included.")
    return nil
  end
  local tSorted = table.move(tOwn, 1, #tOwn, 1, {})
  table.sort(tSorted, function(a, b)
    if a.first ~= b.first then return a.first < b.first end
    return a.addr < b.addr
  end)
  local tRows = { { "(all procedures of this file)", "", "" } }
  for _, t in ipairs(tSorted) do tRows[#tRows + 1] = { t.name, tostring(t.first), tostring(t.size) } end
  local n = Application.ListBox(TITLE .. " - " .. Bld.NameOf(sFile), { "Procedure", "Line", "Bytes" }, tRows)
  if not n then return nil end
  if n == 1 then return tOwn, false end
  return { tSorted[n - 1] }, false
end

local function Main()
  local hEdit = Application.GetActiveEditor()
  local sFile = hEdit and Editor.GetFileName(hEdit) or ""
  if not sFile:lower():match("%.asm$") and not sFile:lower():match("%.inc$") then
    Warn("Activate an Editor with an .asm or .inc file of the project.")
    return
  end
  if PathKey(sFile) == PathKey(LSTFILE) then
    Warn("This is the listing. Activate the source file.")
    return
  end
  local _, dCaret = Editor.GetCaretPos(hEdit)
  dCaret = dCaret or 1

  local sDir, sName = Bld.FindProject()
  if not sDir then Warn(sName) return end
  if not Bld.FileExists(sDir .. "\\" .. sName .. ".asm") then
    Warn(sName .. ".asm not found in\r\n" .. sDir)
    return
  end

  Bld.SaveAll()                                         -- The line numbers must match
  Application.BusyStart("Disassembling " .. sName .. " ...   (Esc = abort)")
  local bOk, dExit, sOut, bAborted = pcall(RunTools, sDir, sName)
  local tObj, sError
  if bOk and dExit == 0 then
    tObj, sError = ReadObj(OBJFILE, sDir)
    if tObj then MapLines(tObj) end
  end
  Application.BusyStop()
  if not bOk then error(dExit, 0) end
  if bAborted then return end
  if dExit ~= 0 then ShowFailure(sDir, sName, sOut) return end
  if not tObj then Warn(sError) return end

  local tProcs, bAtCaret = SelectProcs(tObj, sFile, dCaret)
  if not tProcs then return end
  if not ReadDisasm(TXTFILE, tObj, tProcs) then
    Warn("The output of link.exe /DUMP /DISASM could not be read.")
    return
  end

  local tNames = {}
  for _, t in ipairs(tObj.procs) do tNames[t.sect .. ":" .. t.addr] = t.name end
  local tOut = { "; Disassembly of " .. sName .. ".asm, " .. os.date("%d.%m.%Y %H:%M:%S") }
  local dGoto
  local dInstr = 0
  for _, t in ipairs(tProcs) do
    dInstr = dInstr + #t.code
    local dLine = ListProc(tOut, t, tNames, bAtCaret and t.key or nil, bAtCaret and dCaret or nil)
    dGoto = dGoto or dLine
  end
  if dInstr == 0 then
    Warn("No instructions found in the output of link.exe /DUMP /DISASM.")
    return
  end
  ShowListing(tOut, dGoto)
end

local bOk, sError = xpcall(Main, function(s) return s end)
os.remove(OBJFILE)
os.remove(TXTFILE)
if not bOk then error(sError, 0) end
