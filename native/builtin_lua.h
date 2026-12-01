#pragma once
// Gomulu Lua scriptleri (arayuzden "S-Mod" karti ile calistirilir).

static const char* kBuiltinSMod = R"LUA(
-- S-Mod | S-Executor oyun ici arayuzu (Lua 5.4)
-- Anlik (immediate-mode) arayuz: register_frame() ile kaydedilen fonksiyon her karede cizilir.
-- Pencere surukle / kucult / kapat ozellikleri arayuz tarafindan saglanir.

local SMod = {
    title = "S-Mod",
    open = true,
    state = {
        god = false,
        copsIgnore = false,
        infiniteAmmo = false,
        fly = false,
        flyRise = 0.0,
        flyForward = 0.0,
        boost = false,
        boostFactor = 1.5,
        jumpPower = 0.40,
    },
}

local CARS = {
    { "Infernus", 411 }, { "Banshee", 429 }, { "Sultan", 560 },
    { "Bullet", 541 }, { "NRG-500", 522 }, { "Rhino", 432 },
}

local WEAPON_PACK = { { 24, 500 }, { 30, 600 }, { 31, 600 }, { 35, 20 } }

-- Arayuzden gelen degeri uygular; sadece deger degistiginde calisir.
local function sync(key, value, apply)
    local state = SMod.state
    if value ~= state[key] then
        state[key] = value
        apply(value)
    end
end

local function updateFly()
    local state = SMod.state
    if not state.fly or not isReady() then return end
    local sx, sy = getSpeed()
    local heading = getHeading()
    if state.flyForward ~= 0 then
        sx = -math.sin(heading) * state.flyForward
        sy = math.cos(heading) * state.flyForward
    end
    setSpeed(sx, sy, state.flyRise)
end

local function updateBoost()
    local state = SMod.state
    if not state.boost or not isReady() then return end
    local sx, sy, sz = getSpeed()
    local magnitude = math.sqrt(sx * sx + sy * sy)
    if magnitude > 0.03 and magnitude < 0.8 then
        local k = 1.0 + (state.boostFactor - 1.0) * 0.05
        setSpeed(sx * k, sy * k, sz)
    end
end

function SMod.draw()
    if not SMod.open then return end

    if not ui_begin_window(SMod.title) then
        -- Pencere X ile kapatildi
        if ui_window_closed(SMod.title) then SMod.open = false end
        return
    end

    local state = SMod.state

    ui_header("Oyuncu")
    sync("god", ui_checkbox("Ölümsüzlük", state.god), function() cheat("godToggle") end)
    sync("copsIgnore", ui_checkbox("Polis umursamasın", state.copsIgnore), copsIgnore)
    if ui_button("Aranma seviyesini sıfırla") then setWanted(0) end
    if ui_button("Can + zırh + 250.000$") then cheat("moneyArmourHealth") end
    if ui_button("Para +1.000.000$") then addMoney(1000000) end

    ui_header("Silah")
    if ui_button("Silah paketi (Deagle, AK-47, M4, RPG)") then
        for _, weapon in ipairs(WEAPON_PACK) do giveWeapon(weapon[1], weapon[2]) end
    end
    sync("infiniteAmmo", ui_checkbox("Sınırsız mermi", state.infiniteAmmo), infiniteAmmo)

    ui_header("Hareket")
    state.fly = ui_checkbox("Uçuş modu", state.fly)
    state.flyRise = ui_slider(string.format("Yükselme: %.2f", state.flyRise), state.flyRise, -0.30, 0.30)
    state.flyForward = ui_slider(string.format("İleri hız: %.2f", state.flyForward), state.flyForward, 0.0, 0.60)
    state.boost = ui_checkbox("Hız artışı", state.boost)
    state.boostFactor = ui_slider(string.format("Hız çarpanı: %.1f", state.boostFactor), state.boostFactor, 1.0, 3.0)
    state.jumpPower = ui_slider(string.format("Zıplama gücü: %.2f", state.jumpPower), state.jumpPower, 0.10, 1.00)
    if ui_button("Zıpla") then
        local sx, sy = getSpeed()
        setSpeed(sx or 0, sy or 0, state.jumpPower)
    end
    if ui_button("Jetpack") then cheat("jetpack") end
    if ui_button("Paraşüt") then cheat("parachute") end

    ui_header("Araç")
    for _, car in ipairs(CARS) do
        if ui_button("Araç: " .. car[1]) then spawnCar(car[2]) end
    end

    ui_header("Dünya")
    if ui_button("Güneşli hava") then cheat("sunny") end
    if ui_button("Yağmurlu hava") then cheat("rainy") end
    if ui_button("Fırtına") then cheat("storm") end
    if ui_button("Gece yarısı") then cheat("midnight") end

    ui_separator()
    ui_text("S-Executor " .. S_VERSION)
    ui_end_window()
end

register_frame("S-Mod", function()
    SMod.draw()
    updateFly()
    updateBoost()
end)
print("S-Mod hazır")
)LUA";

// MoonLoader / CLEO tarzi scriptler icin uyumluluk katmani (her acilista yuklenir)
static const char* kPrelude = R"LUA(
PLAYER_PED = 0
PLAYER_HANDLE = 0

-- ------------------------------------------------------------------ LuaJIT / eski Lua uyumu
unpack = unpack or table.unpack
loadstring = loadstring or load
math.atan2 = math.atan2 or function(y, x) return math.atan(y, x) end
math.pow = math.pow or function(a, b) return a ^ b end
math.mod = math.mod or math.fmod
table.getn = table.getn or function(t) return #t end
bit = bit or {
    band = function(a, b) return a & b end,
    bor = function(a, b) return a | b end,
    bxor = function(a, b) return a ~ b end,
    bnot = function(a) return ~a end,
    lshift = function(a, n) return a << n end,
    rshift = function(a, n) return a >> n end,
    tobit = function(a) return a end,
}

-- ------------------------------------------------------------------ script bilgisi
function script_name() end
function script_author() end
function script_version() end
function script_version_number() end
function script_description() end
function script_dependencies() end
function script_properties() end
function thisScript()
    return { name = "S-Executor", authors = {}, version = "1", unload = function() end }
end

lua_thread = {
    create = function(fn, ...) local args = { ... }; spawn(function() fn(unpack(args)) end) end,
    create_suspended = function(fn) return { run = function(_, ...) local args = { ... }; spawn(function() fn(unpack(args)) end) end } end,
}

-- ------------------------------------------------------------------ oyuncu / karakter
function isPlayerPlaying() return isReady() end
function isSampAvailable() return false end
function doesCharExist() return isReady() end
function isCharInAnyCar() return inCar() end
function getCharCoordinates() return getPos() end
function getCharHeading() return math.deg(getHeading()) end
function setCharCoordinates(_, x, y, z) return setPos(x, y, z) end
function setCharCoordinatesNoOffset(_, x, y, z) return setPos(x, y, z) end
function setCharHeading() end                       -- desteklenmiyor (oyun ayarlayici sunmuyor)
function giveWeaponToChar(_, weapon, ammo) return giveWeapon(weapon, ammo) end
function addScore(_, amount) return addMoney(amount) end
function alterWantedLevel(_, level) return setWanted(level) end
function clearWantedLevel() return setWanted(0) end
function getGameTimer() return math.floor(os.clock() * 1000) end

-- Kamera: gercek kamera matrisi okunmuyor, oyuncunun bakis yonunden yaklasik hesaplanir.
local function lookDir()
    local h = getHeading()
    return -math.sin(h), math.cos(h)
end
function getActiveCameraCoordinates()
    local x, y, z = getPos()
    local dx, dy = lookDir()
    return x - dx * 6, y - dy * 6, z + 2
end
function getActiveCameraPointAt()
    local x, y, z = getPos()
    local dx, dy = lookDir()
    return x + dx * 10, y + dy * 10, z + 1
end

-- ------------------------------------------------------------------ ekran mesaji
local Msg = { text = nil, untilTime = 0 }
function printStringNow(text, ms)
    Msg.text = (tostring(text):gsub("~.-~", ""))
    Msg.untilTime = os.clock() + (ms or 1000) / 1000
end
printString = printStringNow
register_frame("__mesaj", function()
    if Msg.text and os.clock() < Msg.untilTime then
        if ui_begin_window("Mesaj") then ui_text(Msg.text) end
        ui_end_window()
    end
end)

-- ------------------------------------------------------------------ vkeys
package.preload["vkeys"] = function()
    local vk = {
        VK_LBUTTON = 1, VK_RBUTTON = 2, VK_CANCEL = 3, VK_MBUTTON = 4, VK_BACK = 8, VK_TAB = 9,
        VK_RETURN = 13, VK_SHIFT = 16, VK_CONTROL = 17, VK_MENU = 18, VK_PAUSE = 19, VK_CAPITAL = 20,
        VK_ESCAPE = 27, VK_SPACE = 32, VK_PRIOR = 33, VK_NEXT = 34, VK_END = 35, VK_HOME = 36,
        VK_LEFT = 37, VK_UP = 38, VK_RIGHT = 39, VK_DOWN = 40, VK_INSERT = 45, VK_DELETE = 46,
        VK_LSHIFT = 160, VK_RSHIFT = 161, VK_LCONTROL = 162, VK_RCONTROL = 163, VK_LMENU = 164, VK_RMENU = 165,
        VK_MULTIPLY = 106, VK_ADD = 107, VK_SUBTRACT = 109, VK_DIVIDE = 111,
    }
    for i = 0, 9 do vk["VK_" .. i] = 48 + i; vk["VK_NUMPAD" .. i] = 96 + i end
    for i = 0, 25 do vk["VK_" .. string.char(65 + i)] = 65 + i end
    for i = 1, 12 do vk["VK_F" .. i] = 111 + i end
    local names = {}
    for name, id in pairs(vk) do names[id] = names[id] or name:gsub("^VK_", "") end
    vk.id_to_name = function(id) return names[id] or tostring(id) end
    vk.key_names = names
    return vk
end

-- ------------------------------------------------------------------ sanal tuslar
-- Dokunmatik ekranda klavye yok: script isKeyDown/wasKeyPressed ile hangi tuslari soruyorsa
-- ekranda "Sanal Tuşlar" penceresi cikar; basili tutunca o tus basili sayilir.
local Keys = { used = false, queried = {}, held = {}, prev = {}, latch = {} }
local keyNames

local function keyLabel(vk)
    if not keyNames then keyNames = require("vkeys").key_names end
    return keyNames[vk] or tostring(vk)
end

function isKeyDown(vk)
    Keys.used = true
    Keys.queried[vk] = true
    return Keys.held[vk] == true
end

function wasKeyPressed(vk)
    Keys.used = true
    Keys.queried[vk] = true
    if Keys.latch[vk] then Keys.latch[vk] = nil; return true end
    return false
end
isKeyJustPressed = wasKeyPressed
function wasKeyReleased() return false end

register_frame("__sanal_tuslar", function()
    if not Keys.used then return end
    local list = {}
    for vk in pairs(Keys.queried) do list[#list + 1] = vk end
    if #list == 0 then return end
    table.sort(list)
    if ui_begin_window("Sanal Tuşlar") then
        ui_text("Script bu tuşları kullanıyor:")
        for i, vk in ipairs(list) do
            local down = ui_hold(keyLabel(vk))
            Keys.held[vk] = down
            if down and not Keys.prev[vk] then Keys.latch[vk] = true end
            Keys.prev[vk] = down
            if i % 3 ~= 0 and i < #list then ui_same_line() end
        end
        ui_end_window()
    else
        for vk in pairs(Keys.held) do Keys.held[vk] = false end
    end
end)

-- ------------------------------------------------------------------ encoding
package.preload["encoding"] = function()
    local utf8 = setmetatable({}, { __call = function(_, s) return s end })
    function utf8:encode(s) return s end
    function utf8:decode(s) return s end
    return { default = "UTF-8", UTF8 = utf8, CP1254 = utf8, CP1251 = utf8 }
end

-- ------------------------------------------------------------------ imgui
-- Begin/Text/Button/Checkbox/SliderFloat... S-Executor penceresine cizilir.
package.preload["imgui"] = function()
    local imgui = {
        Process = true,
        Cond = setmetatable({}, { __index = function() return 0 end }),
        WindowFlags = setmetatable({}, { __index = function() return 0 end }),
        Col = setmetatable({}, { __index = function() return 0 end }),
        StyleVar = setmetatable({}, { __index = function() return 0 end }),
        new = {},
    }

    local function getv(ref)
        if type(ref) ~= "table" then return ref end
        if ref.v ~= nil then return ref.v end
        return ref[0]
    end
    local function setv(ref, value)
        if type(ref) ~= "table" then return end
        if ref.v ~= nil then ref.v = value else ref[0] = value end
    end

    function imgui.ImVec2(x, y) return { x = x or 0, y = y or 0 } end
    function imgui.ImVec4(r, g, b, a) return { x = r, y = g, z = b, w = a } end
    function imgui.ImColor(r, g, b, a) return { r = r, g = g, b = b, a = a } end
    function imgui.ImBool(value) return { v = value and true or false } end
    function imgui.ImFloat(value) return { v = value or 0 } end
    function imgui.ImInt(value) return { v = value or 0 } end
    function imgui.ImBuffer(text) return { v = text or "" } end
    function imgui.new.bool(value) return { [0] = value and true or false } end
    function imgui.new.float(value) return { [0] = value or 0 } end
    function imgui.new.int(value) return { [0] = value or 0 } end

    local userClosed = {}
    function imgui.Begin(title, open)
        local tracked = type(open) == "table"
        if tracked and getv(open) == false then return false end
        if userClosed[title] then
            userClosed[title] = nil
            ui_reopen_window(title)
        end
        local visible = ui_begin_window(title)
        if not visible and tracked and ui_window_closed(title) then
            userClosed[title] = true
            setv(open, false)
        end
        return visible
    end
    function imgui.End() ui_end_window() end

    function imgui.Text(text) ui_text(tostring(text)) end
    imgui.TextWrapped = imgui.Text
    imgui.TextDisabled = imgui.Text
    function imgui.TextColored(_, text) ui_text(tostring(text)) end
    function imgui.LabelText(label, text) ui_text(label .. ": " .. tostring(text)) end
    function imgui.Separator() ui_separator() end
    function imgui.SameLine() ui_same_line() end
    function imgui.Button(label) return ui_button(label) end
    function imgui.SmallButton(label) return ui_button(label) end

    function imgui.Checkbox(label, ref)
        local old = getv(ref) and true or false
        local new = ui_checkbox(label, old)
        if new ~= old then setv(ref, new) end
        return new ~= old
    end

    function imgui.SliderFloat(label, ref, min, max)
        local old = getv(ref) or min
        local new = ui_slider(string.format("%s: %.2f", label, old), old, min, max)
        if new ~= old then setv(ref, new) end
        return new ~= old
    end
    imgui.DragFloat = imgui.SliderFloat
    function imgui.SliderInt(label, ref, min, max)
        local old = getv(ref) or min
        local new = math.floor(ui_slider(string.format("%s: %d", label, old), old, min, max) + 0.5)
        if new ~= old then setv(ref, new) end
        return new ~= old
    end
    imgui.DragInt = imgui.SliderInt

    function imgui.RadioButton(label, ref, value)
        local selected = getv(ref) == value
        if ui_button((selected and "(o) " or "( ) ") .. label) then
            setv(ref, value)
            return true
        end
        return false
    end

    function imgui.CollapsingHeader(label) ui_header(label); return true end
    function imgui.BeginChild() return true end
    function imgui.EndChild() end
    function imgui.TreeNode(label) ui_header(label); return true end
    function imgui.TreePop() end
    function imgui.InputText() return false end      -- metin girisi desteklenmiyor
    function imgui.Combo() return false end

    -- bicimlendirme cagrilari: etkisiz
    for _, name in ipairs({
        "SetNextWindowPos", "SetNextWindowSize", "SetNextWindowFocus", "SetWindowSize", "SetWindowPos",
        "Spacing", "NewLine", "Indent", "Unindent", "PushItemWidth", "PopItemWidth", "PushID", "PopID",
        "PushStyleColor", "PopStyleColor", "PushStyleVar", "PopStyleVar", "SetCursorPos", "SetCursorPosX",
        "SetCursorPosY", "SetTooltip", "SetItemDefaultFocus", "ShowCursor",
    }) do
        imgui[name] = function() end
    end
    function imgui.IsItemHovered() return false end
    function imgui.GetWindowWidth() return 300 end
    function imgui.GetWindowHeight() return 300 end
    function imgui.CalcItemWidth() return 200 end
    function imgui.GetCursorPos() return imgui.ImVec2(0, 0) end
    function imgui.GetIO() return { DisplaySize = imgui.ImVec2(1920, 1080), Fonts = {} } end

    register_frame("imgui", function()
        if imgui.Process ~= false and imgui.OnDrawFrame then imgui.OnDrawFrame() end
    end)
    return imgui
end
)LUA";

static const char* kBuiltinFly = R"LUA(
-- Fly GUI | S-Executor: dokunmatik uçuş kumandası (Lua 5.4)
-- Tuşlar basılı tutulur (ui_hold). Uçuş modu açıkken karakter havada asılı kalır.

local Fly = {
    title = "Fly GUI",
    open = true,
    enabled = false,
    speed = 0.30,
    climb = 0.25,
    heading = nil,
    input = {},
}

local TURN_RATE = math.rad(2.5)   -- kare başına dönüş

function Fly.draw()
    if not Fly.open then return end

    if not ui_begin_window(Fly.title) then
        if ui_window_closed(Fly.title) then
            Fly.open = false
            Fly.enabled = false
        end
        return
    end

    local input = Fly.input
    Fly.enabled = ui_checkbox("Uçuş modunu aç", Fly.enabled)
    Fly.speed = ui_slider(string.format("Hız: %.2f", Fly.speed), Fly.speed, 0.05, 1.0)
    Fly.climb = ui_slider(string.format("Dikey hız: %.2f", Fly.climb), Fly.climb, 0.05, 0.8)

    ui_header("Kumanda")
    input.up = ui_hold("YÜKSEL")
    ui_same_line()
    input.down = ui_hold("ALÇAL")
    input.fwd = ui_hold("İLERİ")
    ui_same_line()
    input.back = ui_hold("GERİ")
    input.left = ui_hold("SOL")
    ui_same_line()
    input.right = ui_hold("SAĞ")

    ui_separator()
    ui_text("Açıkken tuş basmazsan havada asılı kalırsın.")
    ui_end_window()
end

function Fly.update()
    if not Fly.enabled then
        Fly.heading = nil
        return
    end
    if not isReady() then return end

    local input = Fly.input
    if not Fly.heading then Fly.heading = getHeading() end
    if input.left then Fly.heading = Fly.heading + TURN_RATE end
    if input.right then Fly.heading = Fly.heading - TURN_RATE end

    local vx, vy, vz = 0.0, 0.0, 0.0
    local direction = (input.fwd and 1 or 0) - (input.back and 1 or 0)
    if direction ~= 0 then
        vx = -math.sin(Fly.heading) * Fly.speed * direction
        vy = math.cos(Fly.heading) * Fly.speed * direction
    end
    if input.up then vz = Fly.climb elseif input.down then vz = -Fly.climb end
    setSpeed(vx, vy, vz)
end

register_frame("Fly GUI", function()
    Fly.draw()
    Fly.update()
end)
print("Fly GUI hazır")
)LUA";
