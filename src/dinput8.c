// Mega Man 11 - Boss Rush unlocker
//
// Drop-in proxy for dinput8.dll. The game imports DirectInput8Create from
// dinput8.dll, so Windows loads this file from the game folder first. We pass
// DirectInput8Create straight through to the real system DLL and, once Steam's
// DRM stub has decrypted the game code in memory, flip two checks so the
// Challenges menu treats Boss Rush (and both of its entries) as unlocked.
//
// Nothing on disk is modified and the save file is not touched: delete this
// DLL and the game is exactly as it was.
//
// Built without a C runtime; only kernel32 is used.

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

typedef HRESULT(WINAPI *DirectInput8Create_t)(HINSTANCE, DWORD, const void *, void **, void *);

static DirectInput8Create_t g_real;

static DirectInput8Create_t load_real(void) {
    if (!g_real) {
        wchar_t path[MAX_PATH + 16];
        UINT n = GetSystemDirectoryW(path, MAX_PATH);
        if (n && n < MAX_PATH) {
            static const wchar_t tail[] = L"\\dinput8.dll";
            for (int i = 0; i < (int)(sizeof(tail) / sizeof(tail[0])); i++) path[n + i] = tail[i];
            HMODULE m = LoadLibraryW(path);
            if (m) g_real = (DirectInput8Create_t)(void *)GetProcAddress(m, "DirectInput8Create");
        }
    }
    return g_real;
}

HRESULT WINAPI DirectInput8Create(HINSTANCE inst, DWORD ver, const void *riid, void **out, void *outer) {
    DirectInput8Create_t f = load_real();
    if (!f) return (HRESULT)0x80004005L; // E_FAIL
    return f(inst, ver, riid, out, outer);
}

// ---------------------------------------------------------------------------

typedef struct {
    DWORD rva;
    BYTE len;
    BYTE orig[12];
    BYTE repl[12];
} Patch;

// Offsets are for the Steam build whose executable reports
// "MasterRelease x64 DX11 Aug 22 2025". Every patch is only applied when the
// original bytes match exactly, so a different game version is left alone.
static const Patch g_patches[] = {
    // "Is this Challenges category unlocked?", Boss Rush case:
    //   mov rax,[save]; test dword [rax+0x1868],0x1800; setne al; ret
    // -> mov al,1; ret
    {0x9CEFE, 3, {0x48, 0x8B, 0x05}, {0xB0, 0x01, 0xC3}},
    // Boss Rush entry list, per-entry unlocked flag:
    //   test [rax+rdx*4+0x1868], r8d; setne cl
    // -> mov cl,1; nop...
    {0x9C7C8, 11,
     {0x44, 0x85, 0x84, 0x90, 0x68, 0x18, 0x00, 0x00, 0x0F, 0x95, 0xC1},
     {0xB1, 0x01, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90}},
};
#define NPATCH ((int)(sizeof(g_patches) / sizeof(g_patches[0])))

static int bytes_equal(const BYTE *a, const BYTE *b, int n) {
    for (int i = 0; i < n; i++)
        if (a[i] != b[i]) return 0;
    return 1;
}

// Extra context checked once, so the 3-byte patch cannot match by accident.
static int context_ok(const BYTE *base) {
    static const BYTE ctx[] = {0xF7, 0x80, 0x68, 0x18, 0x00, 0x00, 0x00, 0x18, 0x00, 0x00, 0x0F, 0x95, 0xC0, 0xC3};
    return bytes_equal(base + 0x9CEFE + 7, ctx, sizeof(ctx));
}

static int all_match(const BYTE *base, int want_repl) {
    for (int i = 0; i < NPATCH; i++) {
        const Patch *p = &g_patches[i];
        if (!bytes_equal(base + p->rva, want_repl ? p->repl : p->orig, p->len)) return 0;
    }
    return 1;
}

static void log_line(const char *msg) {
    wchar_t path[MAX_PATH + 32];
    DWORD n = GetModuleFileNameW(NULL, path, MAX_PATH);
    while (n && path[n - 1] != L'\\') n--;
    static const wchar_t name[] = L"bossrush_mod.log";
    for (int i = 0; i < (int)(sizeof(name) / sizeof(name[0])); i++) path[n + i] = name[i];
    HANDLE h = CreateFileW(path, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return;
    DWORD len = 0, wrote;
    while (msg[len]) len++;
    WriteFile(h, msg, len, &wrote, NULL);
    CloseHandle(h);
}

static DWORD WINAPI patch_thread(LPVOID unused) {
    (void)unused;
    BYTE *base = (BYTE *)GetModuleHandleW(NULL);
    IMAGE_DOS_HEADER *dos = (IMAGE_DOS_HEADER *)base;
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(base + dos->e_lfanew);
    if (nt->OptionalHeader.SizeOfImage < 0xA0000) {
        log_line("Boss Rush mod: not applied (unexpected executable).\r\n");
        return 0;
    }

    // The code section is encrypted on disk; wait for the DRM stub to decrypt it.
    for (int tries = 0; tries < 60000; tries++) { // up to ~2 minutes
        if (all_match(base, 0) && context_ok(base)) {
            Sleep(20); // let the decryption pass finish, then re-check
            if (!(all_match(base, 0) && context_ok(base))) continue;
            for (int i = 0; i < NPATCH; i++) {
                const Patch *p = &g_patches[i];
                DWORD old;
                if (!VirtualProtect(base + p->rva, p->len, PAGE_EXECUTE_READWRITE, &old)) {
                    log_line("Boss Rush mod: not applied (could not change memory protection).\r\n");
                    return 0;
                }
                for (int k = 0; k < p->len; k++) base[p->rva + k] = p->repl[k];
                VirtualProtect(base + p->rva, p->len, old, &old);
                FlushInstructionCache(GetCurrentProcess(), base + p->rva, p->len);
            }
            log_line("Boss Rush mod: applied. Boss Rush is unlocked in Challenges.\r\n");
            return 0;
        }
        Sleep(2);
    }
    log_line("Boss Rush mod: not applied (game version not recognised).\r\n");
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(inst);
        HANDLE t = CreateThread(NULL, 0, patch_thread, NULL, 0, NULL);
        if (t) CloseHandle(t);
    }
    return TRUE;
}
