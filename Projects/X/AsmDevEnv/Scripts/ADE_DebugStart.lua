-- Title: ADE_DebugStart.lua
-- Purpose: Build the active project and debug it in ADE (Debug > Start, F6).
--          Breakpoints: F9. The project needs DEBUG(...) in SysSetup, otherwise there is no PDB.
-- Author: G. Friedrich
-- Version 1.0, December 2026

require("ADE_BuildLib").Run("ade")
