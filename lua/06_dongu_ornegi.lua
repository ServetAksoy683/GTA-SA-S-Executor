-- Roblox tarzi: wait() ile durup devam eder, spawn() ile ayri gorev baslar
spawn(function()
  while true do
    wait(30)
    setWanted(0)
    print("30 sn doldu, aranma sifirlandi")
  end
end)
print("dongu baslatildi")
