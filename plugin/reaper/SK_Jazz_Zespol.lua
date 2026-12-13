-- Sekcja Krzemowa Jazz: buduje zespół w otwartym projekcie (jedno cofnięcie Ctrl+Z).
-- Bębny MIDI -> ścieżka SK JAZZ (plugin = pianista-mózg) -> wysyłki MIDI po kanałach:
--   kanał 1 -> SK PIANISTA (Stage-73 V2, Rhodes)      kanał 2 -> SK BAS (EZbass skopiowany z AI BAS)
--   kanał 3 -> SK SAKS (szablon K DETE SESION HORN)    kanał 4 -> SK FORTEPIAN (Piano V2)
--   kanał 5 -> SK GITARA (Kontakt z Electric Neon skopiowany z AI GTR)
-- Stare ścieżki AI PIANO / AI BAS / AI GTR zostają nietknięte.

local R = reaper
local PLUGIN = "Sekcja Krzemowa Jazz"
local SAX_TEMPLATE = R.GetResourcePath() .. "/TrackTemplates/KONTAKT /K DETE SESION HORN.RTrackTemplate"

local function findTrack(name)
  for i = 0, R.CountTracks(0) - 1 do
    local t = R.GetTrack(0, i); local _, n = R.GetTrackName(t)
    if n == name then return t end
  end
end
local function fxIndexContaining(tr, part)
  for i = 0, R.TrackFX_GetCount(tr) - 1 do
    local _, n = R.TrackFX_GetFXName(tr, i, "")
    if n:lower():find(part:lower(), 1, true) then return i end
  end
  return -1
end
local function newTrackAtEnd(name)
  local idx = R.CountTracks(0); R.InsertTrackAtIndex(idx, true)
  local t = R.GetTrack(0, idx); R.GetSetMediaTrackInfo_String(t, "P_NAME", name, true); return t
end
local function midiSend(src, dst, ch)   -- tylko MIDI: kanał ch -> kanał 1 instrumentu
  local s = R.CreateTrackSend(src, dst)
  R.SetTrackSendInfo_Value(src, 0, s, "I_SRCCHAN", -1)
  R.SetTrackSendInfo_Value(src, 0, s, "I_MIDIFLAGS", ch + (1 << 5))
end

if findTrack("SK JAZZ") then
  R.MB("Zespół SK JAZZ już jest w projekcie. Usuń go albo zmień nazwę, jeśli chcesz zbudować od nowa.", "Sekcja Krzemowa Jazz", 0); return
end

R.Undo_BeginBlock(); R.PreventUIRefresh(1)
local log = {}

-- 1. mózg zespołu
local brain = newTrackAtEnd("SK JAZZ")
if R.TrackFX_AddByName(brain, PLUGIN, false, -1) < 0 then
  R.PreventUIRefresh(-1); R.Undo_EndBlock("SK Jazz (przerwane)", -1)
  R.DeleteTrack(brain)
  R.MB("REAPER nie widzi jeszcze wtyczki „" .. PLUGIN .. "”.\n\nPreferences → Plug-ins → VST → Re-scan (albo Clear cache/re-scan), potem uruchom ten skrypt jeszcze raz.", "Sekcja Krzemowa Jazz", 0)
  return
end
R.SetMediaTrackInfo_Value(brain, "I_FOLDERDEPTH", 1)
R.SetMediaTrackInfo_Value(brain, "I_RECMON", 1)

-- bębny MIDI: najpierw DRUM TO MIDI, potem MIDI IN
local drums = findTrack("DRUM TO MIDI") or findTrack("MIDI IN")
if drums then
  local s = R.CreateTrackSend(drums, brain)
  R.SetTrackSendInfo_Value(drums, 0, s, "I_SRCCHAN", 0)      -- audio 1/2: wtyczka (od 0.3.0) słyszy bębny z audio
  R.SetTrackSendInfo_Value(drums, 0, s, "I_MIDIFLAGS", 0)    -- i MIDI, jeśli jest
  local _, dn = R.GetTrackName(drums); log[#log + 1] = "bębny MIDI z: " .. dn
else
  log[#log + 1] = "brak ścieżki z bębnami MIDI: wstaw item MIDI z perkusją na SK JAZZ"
end

-- 2. muzycy
local members = {}
local function member(name, ch, build)
  local t = newTrackAtEnd(name); build(t); midiSend(brain, t, ch); members[#members + 1] = t
  log[#log + 1] = ("kanał %d -> %s (%s)"):format(ch, name, R.TrackFX_GetCount(t) > 0 and select(2, R.TrackFX_GetFXName(t, 0, "")) or "BRAK INSTRUMENTU")
end
member("SK PIANISTA (Rhodes)", 1, function(t) R.TrackFX_AddByName(t, "Stage-73 V2", false, -1) end)
member("SK BAS", 2, function(t)
  local src = findTrack("AI BAS"); local i = src and fxIndexContaining(src, "EZbass") or -1
  if i >= 0 then R.TrackFX_CopyToTrack(src, i, t, 0, false) else R.TrackFX_AddByName(t, "EZbass", false, -1) end
end)
member("SK SAKS", 3, function(t)
  -- szablon wstawia nową ścieżkę; przenosimy jej FX na SK SAKS i kasujemy resztę
  if R.file_exists(SAX_TEMPLATE) then
    local old = {}; for i = 0, R.CountTracks(0) - 1 do old[R.GetTrack(0, i)] = true end
    R.SetOnlyTrackSelected(t); R.Main_openProject(SAX_TEMPLATE)
    local fresh = {}; for i = 0, R.CountTracks(0) - 1 do local x = R.GetTrack(0, i); if not old[x] then fresh[#fresh + 1] = x end end
    for _, x in ipairs(fresh) do
      if R.TrackFX_GetCount(t) == 0 then for f = 0, R.TrackFX_GetCount(x) - 1 do R.TrackFX_CopyToTrack(x, f, t, f, false) end end
    end
    for _, x in ipairs(fresh) do R.DeleteTrack(x) end
  end
end)
member("SK FORTEPIAN", 4, function(t) R.TrackFX_AddByName(t, "Piano V2", false, -1) end)
member("SK GITARA (Kontakt Neon)", 5, function(t)
  local src = findTrack("AI GTR"); local i = src and fxIndexContaining(src, "Kontakt") or -1
  if i >= 0 then R.TrackFX_CopyToTrack(src, i, t, 0, false) else R.TrackFX_AddByName(t, "Kontakt 8", false, -1) end
end)
-- zamknij folder na ostatnim muzyku
R.SetMediaTrackInfo_Value(members[#members], "I_FOLDERDEPTH", -1)
-- kolory: pianista teal, bas fiolet, saks bursztyn, fortepian niebieski, gitara róż
local cols = {{85,230,214},{169,155,255},{255,190,115},{76,157,255},{255,111,174}}
R.SetTrackColor(brain, R.ColorToNative(30, 39, 56) | 0x1000000)
for i, t in ipairs(members) do local c = cols[i]; R.SetTrackColor(t, R.ColorToNative(c[1], c[2], c[3]) | 0x1000000) end

R.PreventUIRefresh(-1); R.TrackList_AdjustWindows(false); R.UpdateArrange()
R.Undo_EndBlock("Sekcja Krzemowa Jazz: zespół", -1)
R.TrackFX_Show(brain, 0, 3)
R.MB("Gotowe.\n\n" .. table.concat(log, "\n") ..
  "\n\nW Kontakcie (SK GITARA): Pitch bend ±2, wyłącz Humanize/Doubling, jeśli gra pływa. Na SK SAKS sprawdź, czy Session Horns gra solowy tenor (jeśli nie, wstaw swój saks).",
  "Sekcja Krzemowa Jazz", 0)
