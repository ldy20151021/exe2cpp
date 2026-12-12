/*
 * exe2cpp - generated launcher
 * ---------------------------------------------------------------
 * Source EXE : @@SOURCE_FILE@@
 * Size       : @@SOURCE_SIZE@@ bytes
 * SHA256     : @@SOURCE_SHA256@@
 * Generated  : @@GENERATED_AT@@
 *
 * This launcher embeds the original EXE as a byte array. On run it
 * writes the bytes back to a file and starts that program.
 * Compatible with old compilers shipped with Dev-C++ (C++98 / Win32 API).
 */

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* ---------------- pack options (written by exe2cpp) ---------------- */
#define PAYLOAD_SIZE    @@PAYLOAD_SIZE@@
#define TARGET_NAME     "@@TARGET_NAME@@"
#define WAIT_CHILD      @@WAIT_CHILD@@    /* 1 = wait for packed program to exit */
#define KEEP_TEMP       @@KEEP_TEMP@@     /* 1 = keep released file on disk      */
#define WORKDIR_MODE    @@WORKDIR_MODE@@  /* 0 = TEMP dir, 1 = next to launcher  */
#define EXTRA_ARGS      "@@EXTRA_ARGS@@"

static const unsigned char g_payload[PAYLOAD_SIZE] = {
@@PAYLOAD_BYTES@@
};

/* Resolve the directory where the payload is released. */
static void get_release_dir(char *buf, size_t cap)
{
#if WORKDIR_MODE == 1
    char exePath[MAX_PATH];
    GetModuleFileNameA(NULL, exePath, MAX_PATH);
    char *slash = strrchr(exePath, '\\');
    if (slash) {
        *slash = '\0';
    }
    strncpy(buf, exePath, cap - 1);
    buf[cap - 1] = '\0';
#else
    GetTempPathA((DWORD)cap, buf);
#endif
}

/* Write the embedded bytes to `path`. Returns TRUE on success. */
static BOOL write_payload(const char *path)
{
    HANDLE h = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        return FALSE;
    }
    DWORD written = 0;
    BOOL ok = WriteFile(h, g_payload, PAYLOAD_SIZE, &written, NULL)
              && written == PAYLOAD_SIZE;
    CloseHandle(h);
    return ok;
}

/* Return pointer to the tail of the command line (after argv[0]). */
static const char *skip_argv0(const char *cmd)
{
    if (*cmd == '"') {
        const char *q = strchr(cmd + 1, '"');
        if (q) {
            return q + 1;
        }
    }
    const char *sp = strchr(cmd, ' ');
    return sp ? sp + 1 : cmd + strlen(cmd);
}

int main(void)
{
    char dir[MAX_PATH];
    char target[MAX_PATH];
    char workdir[MAX_PATH];
    char cmdline[32768];

    get_release_dir(dir, sizeof(dir));
    sprintf(target, "%s\\%s", dir, TARGET_NAME);

    if (!write_payload(target)) {
        MessageBoxA(NULL, "Failed to release the packed program.", "exe2cpp", MB_ICONERROR);
        return 1;
    }

    /* Build command line: target + extra arguments + forwarded arguments. */
    {
        const char *tail = skip_argv0(GetCommandLineA());
        sprintf(cmdline, "\"%s\" %s %s", target, EXTRA_ARGS, tail);
    }

    strncpy(workdir, dir, sizeof(workdir) - 1);
    workdir[sizeof(workdir) - 1] = '\0';

    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    ZeroMemory(&pi, sizeof(pi));

    if (!CreateProcessA(target, cmdline, NULL, NULL, FALSE, 0,
                        NULL, workdir, &si, &pi)) {
        MessageBoxA(NULL, "Failed to start the packed program.", "exe2cpp", MB_ICONERROR);
        if (!KEEP_TEMP) {
            DeleteFileA(target);
        }
        return 1;
    }

    DWORD code = 0;
#if WAIT_CHILD
    WaitForSingleObject(pi.hProcess, INFINITE);
    GetExitCodeProcess(pi.hProcess, &code);
#endif

    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);

    if (!KEEP_TEMP) {
        DeleteFileA(target);
    }
    return (int)code;
}
