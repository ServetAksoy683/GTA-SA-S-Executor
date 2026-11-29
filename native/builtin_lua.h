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

function script_name() end
function script_author() end
function script_version() end
function script_description() end
function script_dependencies() end
function isPlayerPlaying() return isReady() end
function isSampAvailable() return false end
function isKeyDown() return false end        -- dokunmatik cihazda klavye yok
function isKeyJustPressed() return false end
function getCharCoordinates() return getPos() end
function getCharHeading() return math.deg(getHeading()) end
function isCharInAnyCar() return inCar() end
function printString(text) print(text) end
function printStringNow(text) print(text) end

package.preload["encoding"] = function()
    local utf8 = setmetatable({}, { __call = function(_, s) return s end })
    function utf8:encode(s) return s end
    function utf8:decode(s) return s end
    return { default = "UTF-8", UTF8 = utf8, CP1254 = utf8 }
end

-- imgui uyumlulugu: Begin/Text/Button/Checkbox/SliderFloat S-Executor penceresine cizilir
package.preload["imgui"] = function()
    local imgui = {
        Process = true,
        Cond = setmetatable({}, { __index = function() return 0 end }),
        WindowFlags = setmetatable({}, { __index = function() return 0 end }),
        new = {},
    }

    local function getv(ref)
        if ref.v ~= nil then return ref.v end
        return ref[0]
    end
    local function setv(ref, value)
        if ref.v ~= nil then ref.v = value else ref[0] = value end
    end

    function imgui.ImVec2(x, y) return { x = x or 0, y = y or 0 } end
    function imgui.ImVec4(r, g, b, a) return { x = r, y = g, z = b, w = a } end
    function imgui.ImBool(value) return { v = value and true or false } end
    function imgui.ImFloat(value) return { v = value or 0 } end
    function imgui.new.bool(value) return { [0] = value and true or false } end
    function imgui.new.float(value) return { [0] = value or 0 } end

    function imgui.SetNextWindowPos() end
    function imgui.SetNextWindowSize() end
    function imgui.Spacing() end
    function imgui.Begin(title) return ui_begin_window(title) end
    function imgui.End() ui_end_window() end
    function imgui.Text(text) ui_text(text) end
    function imgui.TextWrapped(text) ui_text(text) end
    function imgui.TextColored(_, text) ui_text(text) end
    function imgui.Separator() ui_separator() end
    function imgui.SameLine() ui_same_line() end
    function imgui.Button(label) return ui_button(label) end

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
    imgui.SliderInt = imgui.SliderFloat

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
