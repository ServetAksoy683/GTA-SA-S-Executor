package com.sexecutor;

/** S-Menu: hazir Lua scriptleri. {baslik, aciklama, kod} */
final class SMenu {
    static final String[][] ITEMS = {
        {"Aranma seviyesini sıfırla", "Tüm yıldızları siler", "setWanted(0)"},
        {"Aranma seviyesi 6", "Tam arama", "setWanted(6)"},
        {"Silah paketi", "Desert Eagle, AK-47, M4, roketatar",
            "giveWeapon(24,500) giveWeapon(30,600) giveWeapon(31,600) giveWeapon(35,20)"},
        {"Para +1.000.000", "250.000'lik adımlarla, can ve zırh da dolar", "addMoney(1000000)"},
        {"Can ve zırh doldur", "Hile: para + can + zırh", "cheat('moneyArmourHealth')"},
        {"Ölümsüzlük aç/kapat", "Oyunun kendi hilesi", "cheat('godToggle')"},
        {"Uçuş penceresi", "Dokunmatik uçuş kumandası (Fly GUI)", "runBuiltin('fly')"},
        {"Jetpack", "Oyunun kendi hilesi", "cheat('jetpack')"},
        {"Paraşüt", "", "cheat('parachute')"},
        {"Araç: Infernus", "Oyuncunun yanında çıkar", "spawnCar(411)"},
        {"Araç: Banshee", "", "spawnCar(429)"},
        {"Araç: Sultan", "", "spawnCar(560)"},
        {"Araç: Bullet", "", "spawnCar(541)"},
        {"Araç: Turismo", "", "spawnCar(451)"},
        {"Araç: NRG-500", "Motosiklet", "spawnCar(522)"},
        {"Araç: Rhino", "Tank", "spawnCar(432)"},
        {"Hava: güneşli", "", "cheat('sunny')"},
        {"Hava: yağmurlu", "", "cheat('rainy')"},
        {"Hava: fırtına", "", "cheat('storm')"},
        {"Hava: sisli", "", "cheat('foggy')"},
        {"Gece yarısı", "", "cheat('midnight')"},
    };

    /** {baslik, aciklama, acKodu, kapatKodu} */
    static final String[][] TOGGLES = {
        {"Polis umursamasın", "Aranma sürekli 0'da tutulur", "copsIgnore(true)", "copsIgnore(false)"},
        {"Sınırsız mermi", "Verilen silahlar için (Silah paketi gibi)", "infiniteAmmo(true)", "infiniteAmmo(false)"},
    };
}
