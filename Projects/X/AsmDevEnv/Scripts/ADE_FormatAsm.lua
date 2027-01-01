-- Title: ADE_FormatAsm.lua
-- Purpose: Format the assembler source of the active editor (selected lines or the whole file).
--          - Indents procedures, methods, macros, objects, structures, runtime blocks (.if, .while,
--            ...) and conditional assembly (if, ifdef, ...) with 2 spaces per level.
--          - Keeps the column of the comments at the end of a line, if there is room.
--          - Moves continuation lines together with the line they belong to.
--          - Replaces TABs with spaces and removes blanks at the line end.
--          Only blanks at the begin of a line, before a comment and at the line end change. Lines
--          outside of any block (equ tables, data, ...) keep their indentation.
--          A block whose begin and end don't match is not touched and is reported.
--          All changes are undone with a single Undo.
-- Author: G. Friedrich
-- Version 1.0, January 2027

local IndentWidth   = 2             -- spaces per level
local TabWidth      = 2             -- must match TabWidth in ADE.ini
local CommentColumn = 56            -- 0-based column of the comments at the line end

local function Set(s)
  local t = {}
  for w in s:gmatch("%S+") do t[w] = true end
  return t
end

-- Conditional assembly
local CondBegin = Set("if ife if1 if2 ifb ifnb ifdef ifndef ifdif ifdifi ifidn ifidni")
local CondElse  = Set("else elseif elseife elseif1 elseif2 elseifb elseifnb elseifdef elseifndef " ..
                      "elseifdif elseifdifi elseifidn elseifidni")
-- Assembly time loops, closed by endm
local LoopBegin = Set("for forc irp irpc repeat rept while")
-- Runtime blocks: first word => block type
local RunBegin  = { [".while"] = "while", [".repeat"] = "repeat", [".for"] = "for",
                    [".switch"] = "switch", [".try"] = "try" }
local RunEnd    = { [".endif"] = "if", [".endw"] = "while", [".until"] = "repeat",
                    [".untilcxz"] = "repeat", [".endfor"] = "for", [".endf"] = "for",
                    [".endsw"] = "switch", [".endswitch"] = "switch" }
-- Words that stand one level to the left inside of their block
local RunMiddle = { [".catch"] = "try", [".finally"] = "try" }
-- Own macros that begin or end a runtime block. Macros defined in the same file are found
-- automatically, the others can be added here (lower case).
local UserBegin = { ifless = "if", ifnotless = "if" }
local UserEnd   = {}
-- Data without a name: may be aligned below the data of the previous line
local DataTypes = Set("db dw dd dq dt df byte sbyte word sword dword sdword qword sqword real4 " ..
                      "real8 real10 oword xmmword ymmword xword pointer chr chra chrw")
-- Segment directives. The variables can be indented below the first ones.
local Sections  = Set(".data .data? .const .segdata .segconst")
local SectEnds  = Set(".code .segcode .segtext .segrestore")
-- Second word of a definition => block type
local NameBegin = { proc = "proc", macro = "macro", struct = "struct", struc = "struct",
                    union = "struct", segment = "segment" }

-- Replace TABs with spaces. TABs in strings are content and stay.
local function Detab(s)
  if not s:find("\t", 1, true) then return s end
  local out, col, quote, text = {}, 0, nil, false
  for i = 1, #s do
    local ch = s:sub(i, i)
    if ch == "\t" then
      local n = TabWidth - col % TabWidth
      if quote or text then out[#out + 1] = ch else out[#out + 1] = string.rep(" ", n) end
      col = col + n
    else
      if quote then
        if ch == quote then quote = nil end
      elseif ch == '"' or ch == "'" then
        quote = ch
      elseif ch == "<" then
        text = true                                     -- may be a text item: rest stays
      end
      out[#out + 1] = ch
      col = col + 1
    end
  end
  return table.concat(out)
end

-- Position of the comment (1-based) or nil
local function FindComment(s)
  local i, n, quote = 1, #s, nil
  while i <= n do
    local ch = s:sub(i, i)
    if quote then
      if ch == quote then quote = nil end
    elseif ch == '"' or ch == "'" then
      quote = ch
    elseif ch == "!" then
      i = i + 1                                         -- literal character
    elseif ch == ";" then
      return i
    end
    i = i + 1
  end
  return nil
end

-- Display width of an UTF-8 string
local function Width(s) return (select(2, s:gsub("[^\128-\191]", ""))) end

local function SplitLine(s)
  local t = {}
  t.src = s
  s = Detab(s):gsub("%s+$", "")
  t.ind = #s:match("^%s*")
  local pos = FindComment(s)
  t.code = pos and s:sub(1, pos - 1) or s
  t.comment = pos and s:sub(pos) or nil
  t.code = t.code:gsub("%s+$", "")
  if t.comment then
    t.comcol = Width(s:sub(1, pos - 1))
    -- "<...;...>": the semicolon may belong to a text item, so the gap before it stays as it is
    local _, lt = t.code:gsub("<", "")
    local _, gt = t.code:gsub(">", "")
    t.fixgap = lt > gt and t.comment:find(">", 1, true) ~= nil
    t.gap = #s:sub(1, pos - 1) - #t.code
  end
  t.code = t.code:sub(t.ind + 1)
  t.low = t.code:lower()
  return t
end

-- Words of a line that control the structure
local function Classify(t, intype, User)
  local low = t.low:gsub("^%%%s*", "")                  -- expansion operator
  local w1, rest = low:match("^([^%s,<>=()]+)%s*(.*)$")
  if not w1 then return "code" end
  local w2, sep = rest:match("^(%.?[%a_][%w_]*)%s*(.?)")
  if w2 and NameBegin[w2] and not sep:find("[:=,]") and w1 ~= "option" and
     not CondBegin[w1] and not w1:find("['\"]") then
    return "begin", NameBegin[w2]
  end
  if w2 == "equ" or w2 == "textequ" then return "code" end
  if w2 == "endp" or w1 == "endp" then return "end", "proc" end
  if w2 == "ends" or w1 == "ends" then return "end", "struct" end
  if User then
    if User.Begin[w1] then return "begin", User.Begin[w1] end
    if User.End[w1] then return "end", User.End[w1] end
  end
  if CondBegin[w1] and rest ~= "" then return "cond" end
  if CondElse[w1] then return "else" end
  if w1 == "endif" then return "endif" end
  if w1 == "endm" then return "end", "macro" end
  local NoName = rest:find("^[?{<]") ~= nil             -- only a type and a value
  if w1 == "private" and rest == "" then return "begin", "private" end
  if w1 == "privateend" then return "end", "private" end
  if intype == "struct" then
    if w1 == "struct" or w1 == "struc" or w1 == "union" then return "begin", "struct" end
    if NoName then return "data" end
    return "code"                                       -- a member can have any name
  end
  if w1 == "struct" or w1 == "struc" or w1 == "union" then return "begin", "struct" end
  if LoopBegin[w1] and rest ~= "" and not rest:find("^[=:]") then return "begin", "loop" end
  if w1 == "comment" and rest ~= "" then return "comment", rest:sub(1, 1) end
  if w1 == "method" then return "begin", "method" end
  if w1 == "methodend" then return "end", "method" end
  if w1 == "object" and rest ~= "" then return "begin", "object" end
  if w1 == "objectend" then return "end", "object" end
  if w1:sub(1, 1) == "." then
    if RunBegin[w1] then return "begin", RunBegin[w1] end
    if RunEnd[w1] then return "end", RunEnd[w1] end
    if RunMiddle[w1] then return "middle", RunMiddle[w1] end
    if w1:find("^%.endcatch") or w1:find("^%.endfinally") or w1 == ".endtry" then
      return "endtry"
    end
    if w1:find("^%.else") then return "middle", "if" end
    if w1:find("^%.if") then return "begin", "if" end
    if w1 == ".case" or w1 == ".default" then return "case" end
    if w1:find("^%.%w+_?foreach") then return "begin", "each" end
    if w1:find("^%.%w+_?next$") or w1:find("^%.%w+_?prev$") then return "end", "each" end
  end
  if low:find("^:[%a_]") then return "label" end        -- target of goto in a macro
  if w1 == "subroutine" or w1 == "exitsub" then return "label" end
  if Sections[w1] or SectEnds[w1] then return "section", Sections[w1] and "begin" or "end" end
  if low:find("^[%w_@$?&]+::?$") or low:find("^[%w_@$?&]+::?%s") then return "label" end
  if DataTypes[w1] or NoName then return "data" end
  return "code"
end

-- Top level blocks: an error inside of them doesn't affect the rest of the source
local Outer = Set("proc method macro object")

-- Find the macros of the source that only begin or only end a runtime block
local function FindUserMacros(L)
  local User = { Begin = {}, End = {} }
  for k, v in pairs(UserBegin) do User.Begin[k] = v end
  for k, v in pairs(UserEnd) do User.End[k] = v end
  local name, open, close, simple
  for _, t in ipairs(L) do
    if t.code ~= "" then
      local class, kind = Classify(t, nil)
      if class == "begin" and kind == "macro" then
        name, open, close, simple = t.low:match("^([^%s%%]+)"), {}, {}, true
      elseif name and class == "end" and kind == "macro" then
        if simple and name:sub(1, 1) ~= "." then
          if #open == 1 and #close == 0 then User.Begin[name] = open[1] end
          if #open == 0 and #close == 1 then User.End[name] = close[1] end
        end
        name = nil
      elseif name then
        if class == "begin" then
          if Outer[kind] or kind == "struct" or kind == "loop" then simple = false end
          open[#open + 1] = kind
        elseif class == "end" then
          if open[#open] == kind then open[#open] = nil else close[#close + 1] = kind end
        elseif class ~= "code" and class ~= "label" then
          simple = false
        end
      end
    end
  end
  return User
end

-- Format the lines. Returns the new lines and a list of the blocks that were not touched.
local function Format(lines)
  local n = #lines
  local L, new, skipped = {}, {}, {}
  for i = 1, n do L[i] = SplitLine(lines[i]) end
  local User = FindUserMacros(L)

  local stack = {}                                      -- open blocks: kind, inc, line
  local region, failed = nil, nil                       -- outermost block and first error in it
  local cont, delta, verbatim = false, 0, nil
  local headind, headdelta = 0, 0                       -- last line that is no data without a name
  local section = nil                                   -- .data, .const inside of a block
  local pending = {}                                    -- full line comments wait for the next code

  local function Level()
    local k = 0
    for _, e in ipairs(stack) do k = k + e.inc end
    return k
  end
  local function InType()
    for k = #stack, 1, -1 do
      if stack[k].kind ~= "cond" then return stack[k].kind end
    end
  end
  local function Inside()                               -- in a block that determines the indentation
    for _, e in ipairs(stack) do
      if e.kind ~= "cond" and e.kind ~= "segment" then return true end
    end
    return false
  end
  local function InMacro()
    for k = #stack, 1, -1 do
      if stack[k].kind == "macro" or stack[k].kind == "loop" then return true end
    end
  end
  local function Fail(i, why) if region and not failed then failed = { line = i, why = why } end end
  local function Find(kinds)                            -- innermost open block that is no cond
    for k = #stack, 1, -1 do
      if stack[k].kind ~= "cond" then
        if kinds[stack[k].kind] then return k end
        return nil
      end
    end
  end
  local function Copy()
    local t = {}
    for k, e in ipairs(stack) do t[k] = e end
    return t
  end
  local function HasProc(i)                             -- macro that contains unindented procs
    for k = i + 1, n do
      if L[k].code ~= "" then
        local class, kind = Classify(L[k], nil)
        if class == "end" and kind == "macro" then return false end
        if class == "begin" and kind ~= "macro" and Outer[kind] and L[k].ind == 0 then return true end
      end
    end
  end
  local function NextCode(i)                            -- next line with code
    for k = i + 1, n do
      if L[k].code ~= "" then return L[k] end
    end
  end
  local function Continues(i)
    local code = L[i].code
    if code:sub(-1) == "\\" then return true end
    if code:sub(-1) ~= "," then return false end
    local nx = NextCode(i)                              -- a comma at the line end can be an error
    local class = nx and Classify(nx, InType(), User)
    return class == "code" or class == "data"
  end
  local function CloseRegion(i)
    if region and failed then
      for k = region.line, i do new[k] = nil end        -- nil = not touched
      skipped[#skipped + 1] = { first = region.line, last = i, name = region.name,
                                line = failed.line, why = failed.why }
    end
    region, failed = nil, nil
  end
  local function Put(i, ind)                            -- new text of line i
    local t = L[i]
    if t.code == "" and not t.comment then new[i] = "" return end
    if ind < 0 then ind = 0 end
    if t.code == "" then new[i] = string.rep(" ", ind) .. t.comment return end
    local s
    if t.percent then
      ind = math.max(ind, 2)
      s = "%" .. string.rep(" ", ind - 1) .. t.code
    else
      s = string.rep(" ", ind) .. t.code
    end
    if t.comment then
      if t.fixgap or ind == t.ind then
        s = s .. string.rep(" ", t.gap) .. t.comment
      else
        local w, col = Width(s), t.comcol
        if t.gap <= 1 and col < CommentColumn then
          col = w + t.gap                               -- comment follows the code
        elseif col > CommentColumn and t.gap <= 2 then
          col = math.max(CommentColumn, w + 1)          -- was pushed to the right by the code
        elseif col < w + 1 then
          col = w + 1
        end
        s = s .. string.rep(" ", col - w) .. t.comment
      end
    end
    new[i] = s
  end
  local function FlushComments(ind, oldind, body)       -- ind, oldind: of the next line with code
    for _, k in ipairs(pending) do
      local t = L[k]
      if t.ind < IndentWidth and oldind > 0 then
        Put(k, t.ind)                                   -- disabled code, kept at the line begin
      elseif t.ind == oldind then
        Put(k, ind)
      elseif t.ind > 30 then
        Put(k, t.ind)                                   -- continues the comment of the line above
      else
        Put(k, math.max(body, ind))
      end
    end
    pending = {}
  end

  for i = 1, n do
    local t = L[i]
    if verbatim then                                    -- inside of a comment block
      new[i] = t.src
      if t.src:find(verbatim, 1, true) then verbatim = nil end

    elseif t.code == "" then
      if not t.comment then
        new[i] = ""
      elseif cont then
        Put(i, t.ind + delta)
      elseif Inside() then
        pending[#pending + 1] = i
      else
        Put(i, t.ind)
      end

    elseif cont then
      Put(i, t.ind + delta)
      cont = Continues(i)

    else
      if Inside() and t.ind == 0 then                   -- "%   code": the code counts, not the %
        local gap = t.code:match("^%%(%s+)%S")
        if gap then
          t.code = t.code:sub(#gap + 2)
          t.low = t.code:lower()
          t.ind, t.percent = #gap + 1, true
        end
      end
      local class, kind = Classify(t, InType(), User)
      local ind, level = nil, Level()
      local body = level
      if section and t.ind > section.old and class ~= "section" then
        -- variables below .data, .const
        body = section.new + math.max(IndentWidth, t.ind - section.old)
      end
      for k = #stack, 1, -1 do
        if stack[k].kind ~= "cond" then
          if stack[k].free then body = math.min(body, t.ind) end
          break
        end
      end

      if class == "comment" then
        FlushComments(t.ind, t.ind, body)
        new[i] = t.src
        -- the block ends with the line that contains the delimiter again
        local p = t.src:lower():find("comment", 1, true) + 7
        p = t.src:find("%S", p)
        local delim = t.src:sub(p, p)
        if not t.src:find(delim, p + 1, true) then verbatim = delim end
        goto continue
      end

      if class == "begin" and Outer[kind] and kind ~= "macro" and region and not InMacro() then
        -- a new procedure begins, but the previous one is still open
        Fail(i, "the end of the block is missing")
        local keep = {}
        for k = 1, region.depth do keep[k] = stack[k] end
        for _, k in ipairs(pending) do Put(k, L[k].ind) end
        pending = {}
        CloseRegion(i - 1)
        stack = keep
        level, body, section = Level(), Level(), nil
      end

      if class == "begin" then
        if kind == "proc" or kind == "method" or kind == "object" then
          ind = Inside() and math.min(t.ind, body) or #stack == 0 and 0 or math.min(t.ind, body)
        elseif Inside() then
          ind = body
        elseif kind == "loop" then
          ind = t.ind                                   -- top level: layout of the author
        elseif kind == "segment" or #stack == 0 and kind ~= "struct" and not region and Outer[kind] then
          ind = kind == "segment" and t.ind or 0
        else
          ind = math.min(t.ind, body)                   -- in conditional assembly at the top level
        end
        if not region and kind ~= "segment" then
          region = { line = i, name = t.code:match("^[^;\\]*"):gsub("%s+$", ""), depth = #stack }
        end
        local inc = ind + IndentWidth - level
        if kind == "private" or kind == "segment" then  -- layout of the author
          local nx = NextCode(i)
          if not nx or nx.ind <= t.ind then inc = ind - level end
        end
        -- inc is relative to the level of the surrounding blocks
        stack[#stack + 1] = { kind = kind, line = i, ind = ind,
                              inc = inc, incbody = inc,
                              free = (kind == "macro" or kind == "loop") and HasProc(i) }
        if kind == "macro" or kind == "proc" or kind == "method" then section = nil end

      elseif class == "end" then
        local k
        if kind == "object" and InType() == "private" then
          table.remove(stack, (Find({ private = true })))  -- PrivateEnd is optional
        end
        if kind == "macro" then
          -- A macro can open a runtime block that another macro closes (.ForEach / .Next)
          for j = #stack, 1, -1 do
            local x = stack[j].kind
            if x == "macro" or x == "loop" then k = j break end
            if x == "cond" then break end
          end
          if k then
            for j = #stack, k + 1, -1 do table.remove(stack, j) end
          end
        elseif kind == "struct" then
          k = Find({ struct = true, segment = true })
        else
          k = Find({ [kind] = true })
        end
        if k then
          ind = stack[k].ind
          if stack[k].kind == "segment" then ind = t.ind end
          table.remove(stack, k)
        elseif InMacro() and kind ~= "macro" then
          ind = body                                    -- closes a block of another macro
        elseif region then
          Fail(i, "no matching begin for " .. t.code:match("^%S+%s*%S*"))
          ind = body
          -- a closed outer block ends the region in any case
          local outer = kind == "struct" and "struct" or kind
          for j = region.depth + 1, #stack do
            if stack[j].kind == outer then
              for m = #stack, j, -1 do table.remove(stack, m) end
              break
            end
          end
        else
          ind = t.ind
        end

      elseif class == "middle" or class == "endtry" then
        local k = Find({ [kind or "try"] = true })
        if k then
          ind = stack[k].ind
          if class == "endtry" then
            -- .endcatch can be followed by .finally, which continues the block
            local nx = NextCode(i)
            if not (nx and nx.low:find("^%.finally")) then table.remove(stack, k) end
          end
        elseif InMacro() then
          ind = body
        elseif region then
          Fail(i, "no matching begin for " .. t.code:match("^%S+"))
          ind = body
        else
          ind = t.ind
        end

      elseif class == "case" then
        local k = Find({ switch = true })
        if k then
          ind = stack[k].ind + IndentWidth
          stack[k].inc = stack[k].incbody + IndentWidth
        else
          ind = body
        end

      elseif class == "cond" then
        local nx, inc = NextCode(i), IndentWidth
        if not Inside() then
          ind = t.ind                                   -- top level: layout of the author
          inc = (nx and nx.ind > t.ind) and math.max(0, t.ind + IndentWidth - level) or 0
        elseif nx and t.ind < body and t.ind < nx.ind and
               (t.ind == 0 or headdelta == 0 and nx.ind == body) then
          ind, inc = t.ind, 0                           -- deliberately placed further to the left
        else
          ind = body
          inc = body + IndentWidth - level
        end
        stack[#stack + 1] = { kind = "cond", line = i, ind = ind, inc = inc }
        stack[#stack].before = Copy()

      elseif class == "else" or class == "endif" then
        local k
        for j = #stack, 1, -1 do
          if stack[j].kind == "cond" then k = j break end
        end
        if k then
          local e = stack[k]
          ind = e.ind
          if not Inside() then ind = t.ind end
          -- The branches can open or close blocks. The first one counts.
          e.first = e.first or Copy()
          if class == "else" then
            stack = {}
            for j, x in ipairs(e.before) do stack[j] = x end
          else
            stack = e.first
            for j = #stack, 1, -1 do
              if stack[j] == e then table.remove(stack, j) end
            end
          end
        elseif region then
          Fail(i, "no matching if for " .. t.code:match("^%S+"))
          ind = body
        else
          ind = t.ind
        end

      elseif not Inside() then
        ind = t.ind                                     -- top level: layout of the author

      elseif class == "section" then
        ind = math.min(t.ind, body)                     -- often placed further to the left

      elseif class == "label" then
        ind = math.min(t.ind, body)                     -- can be further to the left

      elseif class == "data" and t.ind > headind then
        ind = t.ind + headdelta                         -- aligned below the previous data

      else
        ind = body
      end

      delta = ind - t.ind
      if class == "section" then
        section = kind == "begin" and { old = t.ind, new = ind } or nil
      elseif section and t.ind <= section.old then
        section = nil
      end
      if class ~= "data" then headind, headdelta = t.ind, delta end

      FlushComments(ind, t.ind, (class == "end" or class == "middle" or class == "else" or
                                 class == "endif" or class == "endtry") and body or ind)
      Put(i, ind)
      cont = Continues(i)

      if region and not Inside() then CloseRegion(i) end
    end
    ::continue::
  end

  for _, k in ipairs(pending) do Put(k, L[k].ind) end
  if region then
    Fail(region.line, "the end of the block is missing")
    CloseRegion(n)
  end
  for i = 1, n do
    if new[i] == nil then new[i] = lines[i] end
  end
  return new, skipped
end

-- Safety check: code and comment must be identical, only the blanks around them can differ
local function SameContent(old, new)
  if old:gsub("%s+", "") ~= new:gsub("%s+", "") then return false end
  local a, b = SplitLine(old), SplitLine(new)
  return a.code:gsub("^%%%s+", "%%") == b.code:gsub("^%%%s+", "%%") and a.comment == b.comment
end

if Application == nil then                              -- loaded by a test outside of ADE
  return { Format = Format, SameContent = SameContent }
end

local MB_ICONERROR, MB_ICONWARNING, MB_ICONINFORMATION = 16, 48, 64
local Title = "Format source"

local function Run(hEdit)
  local count = Editor.GetLineCount(hEdit)
  local first, last = Editor.GetSelLineRange(hEdit)
  local selected = first ~= 0
  if not selected then first, last = 1, count end       -- No selection => whole file
  if first > last then first, last = last, first end

  -- The structure is always determined from the whole file
  local lines = {}
  for i = 1, count do lines[i] = Editor.GetLineText(hEdit, i) end
  local new, skipped = Format(lines)

  -- Check everything before the first change
  for i = first, last do
    if not SameContent(lines[i], new[i]) then
      return "Internal error: line " .. i .. " would lose text. Nothing was changed.", MB_ICONERROR
    end
  end

  local char, line = Editor.GetCaretPos(hEdit)
  local changed = 0
  Editor.BeginUndo(hEdit)
  for i = first, last do
    if new[i] ~= lines[i] then
      if changed == 0 and selected then Editor.SelReset(hEdit) end
      Editor.SetLineText(hEdit, i, new[i])
      changed = changed + 1
    end
  end
  Editor.EndUndo(hEdit)

  if changed > 0 then
    if line and new[line] ~= lines[line] and line >= first and line <= last then
      -- the caret stays at the same character
      local shift = #new[line]:match("^%s*") - #lines[line]:match("^%s*")
      local len = Width(new[line])
      Editor.SetCaretPos(hEdit, math.max(0, math.min(char + shift, len)), line)
    end
    if selected then Editor.SelSet(hEdit, 0, first, -1, last) end
  end

  local list = {}
  for _, s in ipairs(skipped) do
    if s.first <= last and s.last >= first then
      if #list < 10 then
        list[#list + 1] = "Line " .. s.line .. ": " .. s.why .. "  (" .. s.name:sub(1, 60) .. ")"
      elseif #list == 10 then
        list[#list + 1] = "..."
      end
    end
  end
  if #list > 0 then
    return changed .. " line(s) changed. These blocks were not touched:\n\n" ..
           table.concat(list, "\n"), MB_ICONWARNING
  end
  if changed == 0 then return "The source is already formatted.", MB_ICONINFORMATION end
end

local hEdit = Application.GetActiveEditor()
if hEdit == nil then
  Application.MsgBox("There is no active window", "Error", MB_ICONERROR)
elseif Editor.GetContentType(hEdit) ~= "ASM" then
  Application.MsgBox("The active window doesn't contain an assembler source.", Title, MB_ICONERROR)
else
  Application.FreezeUI()
  local ok, msg, icon = pcall(Run, hEdit)
  Application.UnfreezeUI()
  if not ok then
    Application.MsgBox(tostring(msg), Title, MB_ICONERROR)
  elseif msg then
    Application.MsgBox(msg, Title, icon)
  end
end
