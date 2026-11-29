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
