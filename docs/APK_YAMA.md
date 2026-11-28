# APK'ya ekleme (MT Manager)

Paket: com.rockstargames.gtasa, surum 2.00, ARM32 (armeabi-v7a)

## 1) Kutuphaneyi ekle
APK'yi MT Manager'da ac -> `lib/armeabi-v7a/` klasorune `libsexecutor.so` dosyasini kopyala.
(GitHub Actions ciktisi: Actions -> son calisma -> Artifacts -> libsexecutor)

## 2) Yukleme yolu sec (A veya B)

### A) smali satiri (onerilen)
1. MT Manager'da `classes.dex` -> "DEX duzenleyici++" -> metin ara: `ImmEmulatorJ`
2. Bulunan yerde su iki satir vardir (register adi farkli olabilir):
       const-string v0, "ImmEmulatorJ"
       invoke-static {v0}, Ljava/lang/System;->loadLibrary(Ljava/lang/String;)V
3. Hemen altina AYNI register ile kopyala, sadece ismi degistir:
       const-string v0, "sexecutor"
       invoke-static {v0}, Ljava/lang/System;->loadLibrary(Ljava/lang/String;)V
4. Kaydet, dex'i APK'ya geri yaz.

### B) dex'e dokunmadan
MT Manager'da `lib/armeabi-v7a/libImmEmulatorJ.so` dosyasini ac -> ELF/bagimlilik (NEEDED)
duzenleyicisinde `libsexecutor.so` bagimliligini ekle. (Kutuphane yuklenince constructor calisir.)

## 3) Imzala ve kur
MT Manager -> APK'ya uzun bas -> "Imzala" (V1+V2). Orijinal oyun kuruluysa imza farkli
oldugu icin once kaldirman gerekir. OBB'ler: `Android/obb/com.rockstargames.gtasa/`
(main.8.com.rockstargames.gtasa.obb ve patch.8.com.rockstargames.gtasa.obb)
