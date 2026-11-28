package com.sexecutor;

/** libsexecutor.so tarafindaki fonksiyonlar (RegisterNatives ile baglanir). */
final class Native {
    static native void run(String name, String code);
    static native void runFile(String path);
    static native String baseDir();
    static native void log(String msg);
}
