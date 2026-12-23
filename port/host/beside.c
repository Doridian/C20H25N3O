/* C20H25N3O: the other versions' programs beside this one.  A build
   plays one version of the disc; a package (docs/PORT.md, "Packages") has
   both, `c20h25n3o` (us) and `c20h25n3o-eu`, in one directory, and the one started hands over to the disc's.  A build
   alone in its directory refuses the other versions' discs. */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <unistd.h>
#endif
#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif

#include "host.h"

/* set for the program started: it hands over to none itself */
#define HANDED "C20H25N3O_HANDED_OVER"

/* this program's file; 0 where the system doesn't say */
static int program(char *path, size_t size) {
#if defined(_WIN32)
    DWORD n = GetModuleFileNameA(NULL, path, (DWORD) size);

    return n > 0 && n < size;
#elif defined(__APPLE__)
    uint32_t n = (uint32_t) size;

    return _NSGetExecutablePath(path, &n) == 0;
#elif defined(__linux__)
    ssize_t n = readlink("/proc/self/exe", path, size - 1);

    path[n > 0 ? n : 0] = '\0';
    return n > 0;
#else
    (void) path;
    (void) size;
    return 0;
#endif
}

/* the program for `version`, beside this one, malloc'd; NULL: none */
static char *beside(const char *version) {
    char path[4096];
    char *slash;
    FILE *f;

    if (getenv(HANDED) || !program(path, sizeof(path))) {
        return NULL;
    }
    slash = strrchr(path, '/');
#ifdef _WIN32
    if (strrchr(path, '\\') > slash) {
        slash = strrchr(path, '\\');
    }
#endif
    if (!slash) {
        return NULL;
    }
    snprintf(slash + 1, sizeof(path) - (size_t) (slash + 1 - path), "c20h25n3o%s%s%s",
             strcmp(version, "us") ? "-" : "", strcmp(version, "us") ? version : "",
#ifdef _WIN32
             ".exe");
#else
             "");
#endif
    f = fopen(path, "rb");
    if (!f) {
        return NULL;
    }
    fclose(f);
    return strdup(path);
}

int host_plays(const char *version) {
    char *exe;

    if (strcmp(version, PORT_VERSION_NAME) == 0) {
        return 1;
    }
    exe = beside(version);
    free(exe);
    return exe != NULL;
}

/* started again as `version`'s program, with this one's arguments, and the
   disc's path after them if they don't have it (else NULL) */
void host_hand_over(const char *version, const char *disc) {
    char *exe = beside(version);

    if (!exe) {
        port_fatal("the program for this disc (%s) is gone\n", version);
    }
    port_log("the disc is %s's: %s\n", version, exe);
#ifdef _WIN32
    {
        /* (_execv would let the shell go on before the game ends) */
        const char *mine = GetCommandLineA();
        size_t size = strlen(mine) + (disc ? strlen(disc) : 0) + 8;
        char *line = malloc(size);
        STARTUPINFOA si;
        PROCESS_INFORMATION pi;
        DWORD code = 1;

        if (!line) {
            port_fatal("out of memory\n");
        }
        snprintf(line, size, disc ? "%s \"%s\"" : "%s", mine, disc);
        SetEnvironmentVariableA(HANDED, "1");
        memset(&si, 0, sizeof(si));
        si.cb = sizeof(si);
        si.dwFlags = STARTF_USESTDHANDLES;
        si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
        si.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
        si.hStdError = GetStdHandle(STD_ERROR_HANDLE);
        /* (no console here: none for it either) */
        if (!CreateProcessA(exe, line, NULL, NULL, TRUE, GetConsoleWindow() ? 0 : DETACHED_PROCESS, NULL, NULL, &si,
                            &pi)) {
            port_fatal("can't start %s (error %lu)\n", exe, (unsigned long) GetLastError());
        }
        WaitForSingleObject(pi.hProcess, INFINITE);
        GetExitCodeProcess(pi.hProcess, &code);
        exit((int) code);
    }
#else
    {
        char **args = calloc((size_t) host_argc + 2, sizeof(*args));

        if (!args) {
            port_fatal("out of memory\n");
        }
        memcpy(args, host_argv, (size_t) host_argc * sizeof(*args));
        args[0] = exe;
        args[host_argc] = (char *) disc; /* (NULL ends them) */
        setenv(HANDED, "1", 1);
        fflush(NULL);
        execv(exe, args);
        port_fatal("can't start %s: %s\n", exe, strerror(errno));
    }
#endif
}

#ifdef _WIN32
/* The .exe is a console program, so that --help, the log and --hash reach a
   terminal.  Started from Explorer it has a console of its own, which is let
   go; one shared with the shell that started it stays. */
void host_win32_console(void) {
    DWORD pids[2];

    if (GetConsoleProcessList(pids, 2) == 1) {
        FreeConsole();
    }
}
#endif
