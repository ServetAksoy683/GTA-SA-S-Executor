-- MoonLoader tarzı imgui kullanımı: require("imgui") S-Executor penceresine çizilir.
-- main() otomatik başlar, wait() ile durur.
local imgui = require("imgui")
local encoding = require("encoding")
local u8 = encoding.UTF8

local state = {
    god = imgui.ImBool(false),
    speed = imgui.ImFloat(0.3),
}

function imgui.OnDrawFrame()
    if imgui.Begin(u8"imgui uyumluluk testi") then
        imgui.Text(u8"Bu pencere imgui API'si ile çizildi")
        if imgui.Checkbox(u8"Örnek seçenek", state.god) then
            print("seçenek:", state.god.v)
        end
        imgui.SliderFloat(u8"Hız", state.speed, 0.05, 1.0)
        if imgui.Button(u8"Aranmayı sıfırla") then setWanted(0) end
        imgui.SameLine()
        if imgui.Button(u8"Para +1M") then addMoney(1000000) end
        imgui.End()
    end
end

function main()
    while true do
        wait(1000)
        -- arka plan işleri burada çalışır
    end
end
