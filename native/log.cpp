#include "log.h"
#include <android/log.h>
#include <cstdarg>
#include <cstdio>
#include <ctime>
#include <mutex>
#include <string>
#include <vector>

namespace {
std::mutex g_mu;
FILE* g_fp = nullptr;
std::vector<std::string> g_pre;   // dosya acilmadan once gelen satirlar
}

void slog::setFile(const std::string& path) {
  std::lock_guard<std::mutex> l(g_mu);
  if (g_fp) { fclose(g_fp); g_fp = nullptr; }
  g_fp = fopen(path.c_str(), "w");   // her oturumda sifirdan
  if (g_fp) {
    for (auto& l : g_pre) fprintf(g_fp, "%s\n", l.c_str());
    fflush(g_fp);
    g_pre.clear();
  }
}

void slog::write(int prio, const char* fmt, ...) {
  char buf[1024];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(buf, sizeof buf, fmt, ap);
  va_end(ap);
  __android_log_write(prio, "S-Executor", buf);
  std::lock_guard<std::mutex> l(g_mu);
  if (!g_fp) {
    if (g_pre.size() < 200) g_pre.push_back(buf);
    return;
  }
  if (g_fp) {
    time_t t = time(nullptr);
    struct tm tmv;
    localtime_r(&t, &tmv);
    char ts[16];
    strftime(ts, sizeof ts, "%H:%M:%S", &tmv);
    fprintf(g_fp, "[%s] %s\n", ts, buf);
    fflush(g_fp);
  }
}
