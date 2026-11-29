package com.sexecutor;

/** libsexecutor.so tarafindaki fonksiyonlar (RegisterNatives ile baglanir). */
final class Native {
    static native void run(String name, String code);
    static native void runFile(String path);
    static native String baseDir();
    static native void log(String msg);
    static native String pollUi();
    static native void uiEvent(String kind, String id, String value);
    static native String getLog();
    static native void clearLog();
    static native String stats();
    static native void runBuiltin(String name);
    static native void carSet(int model, String dff, String txd);
    static native void carClear(int model);
    static native String carList();
}
