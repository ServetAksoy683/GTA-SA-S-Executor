-- Lua 5.4 arayüz denemesi: çalıştırınca ekranda pencere açılır.
-- Pencere sürüklenir, küçültülür (-) ve X ile kapatılır.
-- on_frame() her karede çağrılır; ui_* fonksiyonları o karenin arayüzünü çizer.

local UiDemo = {
    isOpen = true,
    flyEnabled = false,
    speed = 1.5,
    title = "Lua 5.4 Deneme UI",
}

function UiDemo.open()
    UiDemo.isOpen = true
end

function UiDemo.close()
    UiDemo.isOpen = false
end

function UiDemo.toggle()
    UiDemo.isOpen = not UiDemo.isOpen
end

-- Uçuş: yönüne doğru ilerler, yükselmez ve düşmez (havada asılı kalır).
function UiDemo.updateFly()
    if not UiDemo.flyEnabled or not isReady() then return end
    local heading = getHeading()
    local velocity = UiDemo.speed * 0.1
    setSpeed(-math.sin(heading) * velocity, math.cos(heading) * velocity, 0.0)
end

function UiDemo.draw()
    if not UiDemo.isOpen then return end

    if ui_begin_window(UiDemo.title) then
        ui_text("Lua 5.4 arayüz aktif")
        UiDemo.flyEnabled = ui_checkbox("Uçma (Test)", UiDemo.flyEnabled)
        UiDemo.speed = ui_slider(string.format("Hız: %.1f", UiDemo.speed), UiDemo.speed, 0.5, 5.0)
        if ui_button("Aranmayı sıfırla") then setWanted(0) end
        if ui_button("Kapat") then UiDemo.close() end
        ui_end_window()
    elseif ui_window_closed(UiDemo.title) then
        -- Pencere başlıktaki X ile kapatıldı
        UiDemo.close()
    end
end

function on_frame()
    UiDemo.draw()
    UiDemo.updateFly()
end
