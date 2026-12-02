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


## Arayuz (Faz 2b)
Oyunda kayan **S** butonu (surukle, dokun = panel ac/kapat). Panel sagdan acilir, oyun durmaz.
Sag cubuktaki cizilmis ikonlar: Ana Sayfa, Editor, S-Menu, Konsol, Ayarlar, Cikis.
- **Ana Sayfa:** arama cubugu + UPLOAD (script adi + kod + KAYDET), liste: DELETE (iki dokunus) / EXECUTE
- **Editor:** ustte sekmeler (+ ile yeni, x ile kapat, ⋮ menu), EXECUTE / CLEAR / EXECUTE CLIPBOARD.
  Sol kartta durum (FPS, gorev) ve **S-Mod** karti: dokununca Lua arayuz penceresi acilir.
  Sekmeler oyundan cikinca silinir, kaydedilmez ("Scripts'e kaydet" haric).
- **S-Menu:** hazir scriptler. **Konsol:** print ve hata ciktilari. **Ayarlar:** tema rengi.

## Lua arayuz API (anlik / immediate-mode)
Script `on_frame()` tanimlar (veya `register_frame("ad", fn)`), her karede cagrilir:

    ui_begin_window(baslik) -> bool   (kapatildiysa false)
    ui_text(s)  ui_header(s)  ui_separator()
    ui_checkbox(etiket, deger) -> yeni_deger
    ui_button(etiket) -> bool         (o karede basildiysa true)
    ui_slider(etiket, deger, min, max) -> yeni_deger
    ui_end_window()
    ui_window_closed(baslik) -> bool  (X ile kapatildi mi)

Ornek: `lua/08_ui_demo.lua`. Pencereler suruklenir, kucultulur, X ile kapatilir.

Ek oyun API: `getSpeed()`, `setSpeed(x,y,z)`, `getPos()`, `getHeading()` (ucus / hiz icin).
Java arayuz `java/com/sexecutor`, CI'da `scripts/build_ui.sh` ile derlenip .so icine gomulur.

## Arabalarim (arac degistirme)
Ayarlar > "Kendi arabani ekle" > ZIP SEC (ya da Arabalarim sayfasinda + ARABA EKLE). Zip'teki .dff/.txd dosyalari
`/sdcard/S-Executor/cars/<ad>/` altina cikarilir; dosya adindan hedef model otomatik bulunur (infernus.dff -> 411),
bulunamazsa HEDEF ile secilir. AKTIF ET: `CVehicleModelInfo::SetClump` kancasi model yuklenirken oyunun DFF'si yerine
secilen DFF'yi, TXD'deki dokulari da modelin doku sozlugune ekleyerek kullanir. Aktif liste `cars/active.cfg`'de saklanir.
Guvenlik: degisim sirasinda oyun kapanirsa (`cars/.applying` kalmissa) sonraki acilista tum arabalar pasife alinir.

Lua: `replaceCar(model, dff, txd)`, `restoreCar(model)`.

## Lua uyumluluk
`main()` otomatik baslar; `require("imgui")` ve `require("encoding")` calisir; `getCharCoordinates`, `getCharHeading`,
`isCharInAnyCar`, `isPlayerPlaying` gibi MoonLoader fonksiyonlari tanimli. Dokunmatik icin `ui_hold(etiket)` (basili tutma)
ve `ui_same_line()` eklendi. Ornekler: `lua/09_fly_gui.lua`, `lua/10_imgui_uyumlu_ornek.lua`.

## Cokme raporu (Faz 3c)
Oyun ya da eklenti icinde bir cokme olursa `/sdcard/S-Executor/crash.txt` dosyasina rapor yazilir: sinyal, hata adresi,
pc/lr adreslerinin fonksiyon adlari, yigin taramasi ve "son islem" izi. Ek olarak `log.txt` her satiri aninda diske yazar
(`cars:` ve `[lua]` satirlari). Bir sey oyunu atarsa bu iki dosyayi gonder.

## MoonLoader uyumlulugu
`vkeys`, `encoding`, `imgui` modulleri; `main()`; `isKeyDown/wasKeyPressed` (ekranda "Sanal Tuslar" penceresi);
`setCharCoordinates`, `getCharCoordinates`, `getActiveCameraCoordinates` (yaklasik), `printStringNow`, `lua_thread`, `bit`.
Desteklenmeyenler: `ffi`, `lib.samp.*`, imgui metin girisi, gercek kamera matrisi, `setCharHeading`.
Ornek: `lua/11_fly_ui_moonloader.lua`.

## Dosya kaydedici (files.txt)
Oyun icinde libGTASA'nin acmaya calistigi dosya yollari (fopen/open/stat/opendir/asset) tekrarsiz olarak
`/sdcard/S-Executor/files.txt`'ye yazilir; "OK" acildi, "YOK" bulunamadi. Oyunun Android/data/.../files/texdb
gibi yerlerden dosya arayip aramadigini gormek icin. Sadece kayit tutar.
