#include "crash.h"
#include <android/log.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/ucontext.h>
#include <unistd.h>
#include <cstdio>
#include <cstring>
#include <ctime>

namespace {

int g_fd = -1;
char g_step[160] = "-";
struct sigaction g_old[32];
bool g_installed = false;
volatile sig_atomic_t g_inHandler = 0;
const int kSigs[] = {SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT};

void out(const char* s) {
  __android_log_write(ANDROID_LOG_FATAL, "S-Executor", s);
  if (g_fd >= 0) {
    ssize_t r = write(g_fd, s, strlen(s));
    r = write(g_fd, "\n", 1);
    (void)r;
  }
}

bool ours(const char* fname) {
  return fname && (strstr(fname, "libGTASA") || strstr(fname, "sexecutor"));
}

void describe(const char* label, uintptr_t addr) {
  char b[400];
  Dl_info di;
  if (addr && dladdr((void*)addr, &di) && di.dli_fname) {
    const char* base = strrchr(di.dli_fname, '/');
    base = base ? base + 1 : di.dli_fname;
    unsigned long off = (unsigned long)(addr - (uintptr_t)di.dli_fbase);
    if (di.dli_sname) snprintf(b, sizeof b, "%s 0x%08lx %s+0x%lx (%s)", label, (unsigned long)addr, base, off, di.dli_sname);
    else snprintf(b, sizeof b, "%s 0x%08lx %s+0x%lx", label, (unsigned long)addr, base, off);
  } else {
    snprintf(b, sizeof b, "%s 0x%08lx", label, (unsigned long)addr);
  }
  out(b);
}

void handler(int sig, siginfo_t* si, void* ctx) {
  ucontext_t* uc = (ucontext_t*)ctx;
  uintptr_t pc = uc->uc_mcontext.arm_pc;
  uintptr_t lr = uc->uc_mcontext.arm_lr;
  uintptr_t sp = uc->uc_mcontext.arm_sp;

  Dl_info d1, d2;
  bool mine = false;
  if (dladdr((void*)pc, &d1) && ours(d1.dli_fname)) mine = true;
  if (dladdr((void*)lr, &d2) && ours(d2.dli_fname)) mine = true;

  if (mine && !g_inHandler) {
    g_inHandler = 1;
    char b[400];
    snprintf(b, sizeof b, "=== COKME sinyal=%d kod=%d hata_adresi=0x%08lx ===", sig, si ? si->si_code : 0,
             si ? (unsigned long)si->si_addr : 0UL);
    out(b);
    snprintf(b, sizeof b, "son islem: %s", g_step);
    out(b);
    describe("pc", pc);
    describe("lr", lr);
    snprintf(b, sizeof b, "sp=0x%08lx r0=0x%08lx r1=0x%08lx r2=0x%08lx r3=0x%08lx", (unsigned long)sp,
             (unsigned long)uc->uc_mcontext.arm_r0, (unsigned long)uc->uc_mcontext.arm_r1,
             (unsigned long)uc->uc_mcontext.arm_r2, (unsigned long)uc->uc_mcontext.arm_r3);
    out(b);
    snprintf(b, sizeof b, "r4=0x%08lx r5=0x%08lx r6=0x%08lx r7=0x%08lx r8=0x%08lx", (unsigned long)uc->uc_mcontext.arm_r4,
             (unsigned long)uc->uc_mcontext.arm_r5, (unsigned long)uc->uc_mcontext.arm_r6,
             (unsigned long)uc->uc_mcontext.arm_r7, (unsigned long)uc->uc_mcontext.arm_r8);
    out(b);
    out("yigin taramasi (oyun/eklenti adresleri):");
    uintptr_t* stack = (uintptr_t*)sp;
    int shown = 0;
    for (int i = 0; i < 160 && shown < 14; ++i) {
      uintptr_t v = stack[i];
      Dl_info di;
      if (v > 0x10000 && dladdr((void*)v, &di) && ours(di.dli_fname)) {
        describe("  *", v);
        ++shown;
      }
    }
    out("=== rapor sonu ===");
  }

  // Eski isleyiciyi (ART: null-check, yigin tasmasi vb.) calistir
  struct sigaction& o = g_old[sig];
  if (o.sa_flags & SA_SIGINFO) {
    if (o.sa_sigaction) { o.sa_sigaction(sig, si, ctx); return; }
  } else if (o.sa_handler != SIG_DFL && o.sa_handler != SIG_IGN) {
    o.sa_handler(sig);
    return;
  }
  signal(sig, SIG_DFL);   // varsayilan: ayni hata tekrar olur ve sistem cokmeyi sonlandirir
}

}  // namespace

namespace crash {

void install() {
  if (g_installed) return;
  g_installed = true;
  for (int sig : kSigs) {
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_sigaction = handler;
    sa.sa_flags = SA_SIGINFO | SA_ONSTACK;
    sigemptyset(&sa.sa_mask);
    sigaction(sig, &sa, &g_old[sig]);
  }
}

void setFile(const std::string& path) {
  if (g_fd >= 0) return;
  g_fd = open(path.c_str(), O_WRONLY | O_CREAT | O_APPEND, 0666);
  if (g_fd >= 0) {
    char b[96];
    time_t t = time(nullptr);
    snprintf(b, sizeof b, "--- oturum basladi (%ld) ---\n", (long)t);
    ssize_t r = write(g_fd, b, strlen(b));
    (void)r;
  }
}

void step(const char* what) {
  strncpy(g_step, what, sizeof g_step - 1);
  g_step[sizeof g_step - 1] = 0;
}

}  // namespace crash
