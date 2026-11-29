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
