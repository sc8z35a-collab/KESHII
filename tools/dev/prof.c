// LD_PRELOAD=prof.so PROF=<out>: where the time goes. Samples the stack every ms of processor time.
#define _GNU_SOURCE
#include <execinfo.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#include <link.h>
static void* buf[400000][24]; static int cnt[400000]; static volatile int n; static unsigned long base;
static void on(int s) { int i = n; if (i >= 400000) return; n = i + 1; cnt[i] = backtrace(buf[i], 24); }
static int first(struct dl_phdr_info* i, size_t z, void* d) { base = i->dlpi_addr; return 1; }
static void out(void) { struct itimerval z = {{0,0},{0,0}}; setitimer(ITIMER_PROF, &z, 0); FILE* f = fopen(getenv("PROF"), "w"); for (int i = 0; i < n; i++) { for (int k = 2; k < cnt[i]; k++) fprintf(f, "%lx ", (unsigned long)buf[i][k] - base - (k > 2)); fprintf(f, "\n"); } fclose(f); }
__attribute__((constructor)) static void go(void) { if (!getenv("PROF")) return; void* w[2]; backtrace(w, 2); dl_iterate_phdr(first, 0); struct sigaction a = {0}; a.sa_handler = on; a.sa_flags = SA_RESTART; sigaction(SIGPROF, &a, 0); struct itimerval t = {{0, 2000}, {0, 2000}}; setitimer(ITIMER_PROF, &t, 0); atexit(out); }
