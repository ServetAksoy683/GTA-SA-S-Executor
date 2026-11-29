#pragma once
#include <string>
namespace slog {
void setFile(const std::string& path);
std::string tail();        // son satirlar (konsol sayfasi icin)
void clearTail();
void write(int prio, const char* fmt, ...) __attribute__((format(printf, 2, 3)));
}
#define LOGI(...) slog::write(4, __VA_ARGS__)
#define LOGE(...) slog::write(6, __VA_ARGS__)
