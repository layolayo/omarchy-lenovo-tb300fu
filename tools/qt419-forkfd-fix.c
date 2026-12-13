/*
 * qt419-forkfd-fix.c - Complete Qt 6.12 forkfd SIGCHLD reaper for Linux 4.19
 */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <sched.h>
#include <signal.h>
#include <stdarg.h>
#include <stdint.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

struct qt_forkfd_info {
    int32_t code;
    int32_t status;
    struct rusage rusage;
};

_Static_assert(sizeof(struct qt_forkfd_info) == 152, "forkfd_info must be 152 bytes on aarch64");

#define MAX_CHILDREN 256

struct child_entry {
    volatile pid_t pid;
    volatile int write_fd;
};

static struct child_entry g_children[MAX_CHILDREN];
static __thread int t_last_pipe_w = -1;

static void sigchld_handler(int sig) {
    (void)sig;
    int saved_errno = errno;
    for (;;) {
        int wstatus = 0;
        struct rusage ru;
        memset(&ru, 0, sizeof(ru));
        pid_t pid = wait4(-1, &wstatus, WNOHANG, &ru);
        if (pid <= 0) break;

        for (int i = 0; i < MAX_CHILDREN; i++) {
            if (g_children[i].pid == pid) {
                int wfd = g_children[i].write_fd;
                g_children[i].pid = 0;
                g_children[i].write_fd = -1;
                if (wfd >= 0) {
                    struct qt_forkfd_info info;
                    memset(&info, 0, sizeof(info));
                    if (WIFEXITED(wstatus)) {
                        info.code = CLD_EXITED;
                        info.status = WEXITSTATUS(wstatus);
                    } else if (WIFSIGNALED(wstatus)) {
                        info.code = WCOREDUMP(wstatus) ? CLD_DUMPED : CLD_KILLED;
                        info.status = WTERMSIG(wstatus);
                    }
                    info.rusage = ru;
                    ssize_t r = write(wfd, &info, sizeof(info));
                    (void)r;
                }
                break;
            }
        }
    }
    errno = saved_errno;
}

__attribute__((constructor))
static void init_sigchld(void) {
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = sigchld_handler;
    sa.sa_flags = SA_RESTART | SA_NOCLDSTOP;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGCHLD, &sa, NULL);
}

static void register_child(pid_t pid, int wfd) {
    if (pid <= 0 || wfd < 0) return;
    for (int i = 0; i < MAX_CHILDREN; i++) {
        if (g_children[i].pid == 0) {
            g_children[i].write_fd = wfd;
            g_children[i].pid = pid;
            break;
        }
    }
}

int pipe2(int pipefd[2], int flags) {
    static int (*real_pipe2)(int[2], int) = NULL;
    if (!real_pipe2) real_pipe2 = dlsym(RTLD_NEXT, "pipe2");
    int r = real_pipe2(pipefd, flags);
    if (r == 0) {
        t_last_pipe_w = pipefd[1];
    }
    return r;
}

static pid_t do_fork_hook(pid_t (*fn)(void)) {
    init_sigchld();
    int wfd = t_last_pipe_w;
    t_last_pipe_w = -1;

    sigset_t mask, oldmask;
    sigemptyset(&mask);
    sigaddset(&mask, SIGCHLD);
    sigprocmask(SIG_BLOCK, &mask, &oldmask);

    pid_t pid = fn();
    if (pid > 0) register_child(pid, wfd);

    sigprocmask(SIG_SETMASK, &oldmask, NULL);
    return pid;
}

pid_t fork(void) {
    static pid_t (*real_fork)(void) = NULL;
    if (!real_fork) real_fork = dlsym(RTLD_NEXT, "fork");
    return do_fork_hook(real_fork);
}

pid_t __fork(void) {
    static pid_t (*real_fork)(void) = NULL;
    if (!real_fork) real_fork = dlsym(RTLD_NEXT, "__fork");
    return do_fork_hook(real_fork);
}

long syscall(long number, ...) {
    static long (*real_syscall)(long, ...) = NULL;
    if (!real_syscall) real_syscall = dlsym(RTLD_NEXT, "syscall");

    va_list ap;
    va_start(ap, number);
    long a1 = va_arg(ap, long);
    long a2 = va_arg(ap, long);
    long a3 = va_arg(ap, long);
    long a4 = va_arg(ap, long);
    long a5 = va_arg(ap, long);
    long a6 = va_arg(ap, long);
    va_end(ap);

    if (number == SYS_clone && !(a1 & CLONE_THREAD)) {
        init_sigchld();
        int wfd = t_last_pipe_w;
        t_last_pipe_w = -1;

        sigset_t mask, oldmask;
        sigemptyset(&mask);
        sigaddset(&mask, SIGCHLD);
        sigprocmask(SIG_BLOCK, &mask, &oldmask);

        long pid = real_syscall(number, a1, a2, a3, a4, a5, a6);
        if (pid > 0) register_child((pid_t)pid, wfd);

        sigprocmask(SIG_SETMASK, &oldmask, NULL);
        return pid;
    }

    return real_syscall(number, a1, a2, a3, a4, a5, a6);
}
