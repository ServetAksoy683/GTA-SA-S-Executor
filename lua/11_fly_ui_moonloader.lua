script_name("Fly UI")
script_author("Custom")
script_version("1.0")

local imgui = require("imgui")
local vkeys = require("vkeys")
local encoding = require("encoding")
encoding.default = "CP1254"
u8 = encoding.UTF8

-- Ayarlar ve durum değişkenleri
local ui_visible = imgui.ImBool(true)     -- UI açık/kapalı (menü penceresi)
local fly_enabled = imgui.ImBool(false)   -- Uçma aktif/pasif
local fly_speed = imgui.ImFloat(1.5)      -- Uçma hızı

function main()
    while not isSampAvailable() and not isPlayerPlaying(PLAYER_HANDLE) do
        wait(100)
    end

    -- Kısayol: F3 ile UI penceresini aç/kapat, F2 ile uçmayı aç/kapat
    while true do
        wait(0)
        imgui.Process = ui_visible.v

        if wasKeyPressed(vkeys.VK_F3) then
            ui_visible.v = not ui_visible.v
        end

        if wasKeyPressed(vkeys.VK_F2) then
            toggleFly()
        end

        if fly_enabled.v and isCharInAnyCar(PLAYER_PED) == false then
            processFlyMovement()
        end
    end
end

function toggleFly()
    fly_enabled.v = not fly_enabled.v
    if fly_enabled.v then
        setCharCoordinatesNoOffset(PLAYER_PED, getCharCoordinates(PLAYER_PED))
        printStringNow("~g~Fly: ON", 1000)
    else
        printStringNow("~r~Fly: OFF", 1000)
    end
end

function processFlyMovement()
    local x, y, z = getCharCoordinates(PLAYER_PED)
    local cam_x, cam_y, cam_z = getActiveCameraCoordinates()
    local target_x, target_y, target_z = getActiveCameraPointAt()

    -- Kamera yön vektörü
    local dir_x = target_x - cam_x
    local dir_y = target_y - cam_y
    local dir_z = target_z - cam_z

    local len = math.sqrt(dir_x * dir_x + dir_y * dir_y + dir_z * dir_z)
    if len > 0 then
        dir_x, dir_y, dir_z = dir_x / len, dir_y / len, dir_z / len
    end

    -- Yatay sağ vektör
    local right_x = -dir_y
    local right_y = dir_x
    local rlen = math.sqrt(right_x * right_x + right_y * right_y)
    if rlen > 0 then
        right_x, right_y = right_x / rlen, right_y / rlen
    end

    local move_x, move_y, move_z = 0, 0, 0
    local spd = fly_speed.v

    -- W / S: İleri / Geri
    if isKeyDown(vkeys.VK_W) then
        move_x = move_x + dir_x * spd
        move_y = move_y + dir_y * spd
        move_z = move_z + dir_z * spd
    end
    if isKeyDown(vkeys.VK_S) then
        move_x = move_x - dir_x * spd
        move_y = move_y - dir_y * spd
        move_z = move_z - dir_z * spd
    end

    -- A / D: Sol / Sağ
    if isKeyDown(vkeys.VK_A) then
        move_x = move_x - right_x * spd
        move_y = move_y - right_y * spd
    end
    if isKeyDown(vkeys.VK_D) then
        move_x = move_x + right_x * spd
        move_y = move_y + right_y * spd
    end

    -- Space / Shift: Yukarı / Aşağı
    if isKeyDown(vkeys.VK_SPACE) then
        move_z = move_z + spd
    end
    if isKeyDown(vkeys.VK_LSHIFT) then
        move_z = move_z - spd
    end

    -- Karakter açısını kameraya hizala ve yerçekimini/düşmeyi bastır
    local heading = math.deg(math.atan2(-dir_x, dir_y))
    setCharHeading(PLAYER_PED, heading)
    setCharCoordinatesNoOffset(PLAYER_PED, x + move_x, y + move_y, z + move_z)
end

function imgui.OnDrawFrame()
    if not ui_visible.v then return end

    imgui.SetNextWindowSize(imgui.ImVec2(270, 175), imgui.Cond.FirstUseEver)
    imgui.Begin(u8"GTA Fly Kontrol", ui_visible)

    if imgui.Checkbox(u8"Uçmayı Aç / Kapat (F2)", fly_enabled) then
        if fly_enabled.v then
            printStringNow("~g~Fly: ON", 1000)
        else
            printStringNow("~r~Fly: OFF", 1000)
        end
    end

    imgui.SliderFloat(u8"Uçma Hızı", fly_speed, 0.2, 8.0, "%.1f")

    imgui.Separator()
    imgui.Text(u8"Hareket: W A S D + Space / Shift")
    imgui.Text(u8"Menüyü Gizle/Aç: F3")

    if imgui.Button(u8"Menüyü Kapat", imgui.ImVec2(-1, 26)) then
        ui_visible.v = false
    end

    imgui.End()
end
