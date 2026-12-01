# Temiz APK (CLEO ve fastman92 yok) icin gecis

## Neden dikkat gerekiyor
Mevcut libGTASA.so, fastman92 icin YAMALI: `libFastman92pluginLoader_ANDROID_ARM32.so` ona DT_NEEDED olarak
bagli ve `.fastman92.*` bolumleri var. Bu yuzden o libGTASA.so ile fastman dosyalarini silersen oyun acilmaz.
Temiz gecis icin APK'daki libGTASA.so da yamasiz (orijinal 2.00) olmali.

## APK'dan silinecekler (yamasiz libGTASA.so ile)
lib/armeabi-v7a/ icinden:
- libFastman92pluginLoader_ANDROID_ARM32.so
- libplugin_fastman92limitAdjuster_ANDROID_ARM32.so
- libcleo.so
- libplugin_sexecutor.so (eski adli kopya varsa)
Kalacaklar: libGTASA.so (yamasiz), libImmEmulatorJ.so, libSCAnd.so, libTouchSenseSDK.so ve digerleri.

## S-Executor'i ekle
1. Actions ciktisi libsexecutor.so'yu lib/armeabi-v7a/ icine ADI DEGISMEDEN kopyala (artik libplugin_ onekine gerek yok).
2. classes.dex -> DEX duzenleyici -> `ImmEmulatorJ` ara. Su iki satirin altina AYNI register ile yaz:
       const-string v0, "sexecutor"
       invoke-static {v0}, Ljava/lang/System;->loadLibrary(Ljava/lang/String;)V
   (v0 yerine o satirlarda hangi register varsa onu kullan.)
3. Imzala, kur, OBB'yi Android/obb/com.rockstargames.gtasa/ icine koy.

## Dogrulama
Oyun acilinca /sdcard/S-Executor/log.txt icinde "CGame::Process hook: OK" ve "UI baslatma: OK" gorunmeli.
"ilk baytlar beklenenle uyusmuyor" yazarsa libGTASA surumu farklidir; log'daki baytlari gonder.
