# S-Executor (GTA San Andreas Android, Lua) - Faz 2

Kisisel kullanim icin Lua tabanli script calistirici. Hedef: GTA SA Android v2.00, ARM32.

## Nasil calisir
`libsexecutor.so`, `libGTASA.so` yuklenince `CGame::Process` fonksiyonuna hook atar (kendi minimal Thumb hook'umuz, ek kutuphane yok).
Her karede Lua scriptleri calisir. Oyunun kendi sembolleri `dlsym` ile bulunur
(sabit offset yok). Her script bir coroutine'dir: `wait(saniye)` ile durur, `spawn(fn)`
ile yeni gorev acilir. `wait()` olmadan sonsuz donguye giren script otomatik durdurulur.

## Faz 1 Lua API
| Fonksiyon | Aciklama |
|---|---|
| `setWanted(0..6)` | Aranma seviyesi |
| `copsIgnore(true/false)` | Aranmayi surekli sifirda tutar |
| `giveWeapon(id, mermi)` | Silah verir |
| `infiniteAmmo(true/false)` | giveWeapon ile verilen silahlarin mermisini doldurur |
| `addMoney(n)` | Para (250.000'lik adimlarla, can/zirh da dolar) |
| `spawnCar(model)` | Arac (400-611) |
| `cheat("isim")`, `cheats()` | Oyunun hile fonksiyonlari (godToggle, sunny, weapons1...) |
| `wait(s)`, `spawn(fn)`, `print`, `isReady()` | Yardimcilar |

Hiz/ziplama artisi icin oyun yapisi (struct) ofsetlerini dogrulamam gerekiyor, Faz 3'te.

## Klasor ve test
Oyun acilinca `/sdcard/S-Executor/` olusur (izin yoksa
`/sdcard/Android/data/com.rockstargames.gtasa/files/S-Executor/`).
- `log.txt`   : her oturumda sifirlanan kayit (hata burada gorunur)
- `scripts/`  : script klasoru
- `autorun/`  : oyun acilinca otomatik calisan scriptler
- `run.lua`   : icine yazdigin kod 0,5 sn icinde calisir, sonra `run.lua.done` olur
- `run.txt`   : icine script adi yaz (ornek `05_para`), scripts/ icinden calisir

Ornek scriptler `lua/` klasorunde; `/S-Executor/scripts/` icine kopyala.

## Termux'tan GitHub'a yukleme
    pkg install git unzip
    termux-setup-storage
    git config --global user.name "ServetAksoy683"
    git config --global user.email "mailin@ornek.com"
    git clone https://github.com/ServetAksoy683/GTA-SA-S-Executor
    cd GTA-SA-S-Executor
    unzip -o ~/storage/downloads/S-Executor-Faz1.zip
    git add -A && git commit -m "Faz 1" && git push
(push sirasinda sifre yerine GitHub Personal Access Token istenir.)

Derleme GitHub Actions'ta yapilir: Actions sekmesi -> build -> Artifacts -> libsexecutor.
APK'ya ekleme adimlari: `docs/APK_YAMA.md`


## Faz 2: arayuz
Oyun acilinca ekranda kayan **S** butonu cikar (surukleyebilirsin). Dokununca sagdan panel acilir,
oyun durmaz. Sag kenardaki ikonlar: Ana Sayfa, Editor (gecici, kaydedilmez), S-Menu, Ayarlar, Cikis.
- **Ana Sayfa:** scripts/ klasorundeki scriptler, "+ Script ekle" ile ad verip yapistir, Calistir, Sil (basili tut)
- **Editor:** kodu yapistir, Calistir / Panodan calistir. Oyundan cikinca silinir.
- **S-Menu:** hazir scriptler (aranma, silah, para, arac, hava...) ve acik/kapali dugmeler
- **Ayarlar:** tema rengi

Arayuz Java ile yazildi (`java/com/sexecutor`), CI'da `scripts/build_ui.sh` ile dex'e derlenir ve
`libsexecutor.so` icine gomulur. Ek dosya yok: `.so` oyunda dex'i `code_cache`'e yazip DexClassLoader ile yukler.
APK'ya yine sadece `libplugin_sexecutor.so` eklenir.
