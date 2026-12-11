/*
 * SPDX-License-Identifier: Apache-2.0
 * SPDX-FileCopyrightText: 2026 Jerome Quevremont
 *
 * Copyright 2026 Jerome Quevremont
 * Code genere par Claude Opus 5.5 (Anthropic) a partir des instructions
 * et des tests de Jerome Quevremont.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

/*
 * QTime2038 v5 - correctif des dates pour Quicken 2000 (QW.EXE 8.1.77.1)
 *
 * v4 : an 2038 (time_t) + rapports et graphiques au-dela de 2027
 *      (dates compactees 16 bits et annees a deux chiffres, voir plus bas).
 * v5 : previsions au-dela de 2026 (FRCAST.dll) et raccourcis clavier des
 *      champs de date de QW.EXE, bloques par Intuit a l'annee 2026.
 *
 * Principe : cette DLL remplace QVERSION.dll (l'original est renomme
 * QVERSION_ORIG.dll et reste appele pour ses deux fonctions).
 * Au chargement, elle redirige, dans tous les modules du processus Quicken,
 * les appels a time, localtime, gmtime, mktime, _stat et _utime de MSVCRT.dll
 * vers des versions qui lisent time_t comme un entier 32 bits NON signe.
 *
 *  - De 1970 au 19/01/2038 : resultat strictement identique a l'original.
 *  - Du 19/01/2038 au 07/02/2106 : dates correctes au lieu d'une erreur.
 *  - Les dates d'avant 1970 n'ont jamais fonctionne via time_t dans le CRT
 *    de 2000 (localtime renvoyait NULL) : rien n'est perdu.
 *  - La valeur -1 (0xFFFFFFFF) reste une erreur, comme a l'origine.
 *
 * Aucun fichier de Quicken n'est modifie (hors renommage de QVERSION.dll).
 *
 * Compilation (Build Tools VS 2026 + MSVC v143 14.44, invite cmd) :
 *   "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvarsall.bat" x86 -vcvars_ver=14.44
 *   cl /nologo /O1 /MT /LD qtime2038_v5.c user32.lib /Fe:QVERSION.dll
 * La DLL DOIT etre compilee en 32 bits (x86), y compris pour Windows 64 bits.
 * Systemes : Windows 7, 8, 10, 11 (32 ou 64 bits).
 */

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stddef.h>
#include <intrin.h>

#pragma intrinsic(_ReturnAddress)

/* Exports de QVERSION.dll (stdcall, verifies par desassemblage) */
#pragma comment(linker, "/EXPORT:bIfVersion=_Hook_bIfVersion@4")
#pragma comment(linker, "/EXPORT:bGetComponent=_Hook_bGetComponent@12")
#pragma comment(linker, "/EXPORT:DllEntryPoint=QVERSION_ORIG.DllEntryPoint")

typedef unsigned int  u32;
typedef int           i32;
typedef long long     i64;

/* Structures du CRT, disposition memoire de MSVCRT.dll en 32 bits */
struct tm32 { int tm_sec, tm_min, tm_hour, tm_mday, tm_mon, tm_year, tm_wday, tm_yday, tm_isdst; };

struct stat32 {                 /* struct _stat (36 octets) */
    unsigned int   st_dev;
    unsigned short st_ino;
    unsigned short st_mode;
    short          st_nlink;
    short          st_uid;
    short          st_gid;
    unsigned int   st_rdev;
    i32            st_size;
    i32            st_atime_, st_mtime_, st_ctime_;
};
struct stat64 {                 /* struct __stat64 (56 octets) */
    unsigned int   st_dev;
    unsigned short st_ino;
    unsigned short st_mode;
    short          st_nlink;
    short          st_uid;
    short          st_gid;
    unsigned int   st_rdev;
    i64            st_size;
    i64            st_atime_, st_mtime_, st_ctime_;
};
struct utimbuf32 { i32 actime, modtime; };
struct utimbuf64 { i64 actime, modtime; };

typedef char chk1[(sizeof(struct stat32) == 36) ? 1 : -1];
typedef char chk2[(offsetof(struct stat32, st_atime_) == 24) ? 1 : -1];
typedef char chk3[(sizeof(struct stat64) == 56) ? 1 : -1];
typedef char chk4[(offsetof(struct stat64, st_size) == 24) ? 1 : -1];

/* Fonctions 64 bits de MSVCRT.dll */
static i64          (__cdecl *p_time64)(i64 *);
static struct tm32 *(__cdecl *p_localtime64)(const i64 *);
static struct tm32 *(__cdecl *p_gmtime64)(const i64 *);
static i64          (__cdecl *p_mktime64)(struct tm32 *);
static int          (__cdecl *p_stat64)(const char *, struct stat64 *);
static int          (__cdecl *p_utime64)(const char *, struct utimbuf64 *);

/* ------------------------------------------------------------------ */
/* Conversions                                                         */

static u32 enc(i64 t)          /* time_t 64 -> 32 bits non signe */
{
    return (t < 0 || t > 0xFFFFFFFELL) ? 0xFFFFFFFFu : (u32)t;
}

/* Deux endroits de QW.EXE calculent un nombre pseudo-aleatoire avec
   time() % N en division SIGNEE : on leur rend une valeur positive. */
static BOOL  g_qwKnown;
static BYTE *g_qwBase;
static int is_signed_mod_caller(void *ret)
{
    /* adresses relatives a QW.EXE : valables meme si Windows le deplace */
    DWORD_PTR rva;
    if (!g_qwKnown) return 0;
    rva = (DWORD_PTR)((BYTE *)ret - g_qwBase);
    return rva == 0x0067D7F6 || rva == 0x0067D9F9;
}

/* ------------------------------------------------------------------ */
/* Remplacants                                                         */

static u32 __cdecl my_time(u32 *p)
{
    u32 r = enc(p_time64(NULL));
    if (r != 0xFFFFFFFFu && is_signed_mod_caller(_ReturnAddress()))
        r &= 0x7FFFFFFFu;
    if (p) *p = r;
    return r;
}

static struct tm32 *__cdecl my_localtime(const u32 *p)
{
    i64 t;
    if (!p || *p == 0xFFFFFFFFu) return NULL;
    t = (i64)*p;
    return p_localtime64(&t);
}

static struct tm32 *__cdecl my_gmtime(const u32 *p)
{
    i64 t;
    if (!p || *p == 0xFFFFFFFFu) return NULL;
    t = (i64)*p;
    return p_gmtime64(&t);
}

static u32 __cdecl my_mktime(struct tm32 *tm)
{
    return enc(p_mktime64(tm));
}

static int __cdecl my_stat(const char *path, struct stat32 *st)
{
    struct stat64 s;
    int r = p_stat64(path, &s);
    if (r != 0) return r;
    st->st_dev   = s.st_dev;
    st->st_ino   = s.st_ino;
    st->st_mode  = s.st_mode;
    st->st_nlink = s.st_nlink;
    st->st_uid   = s.st_uid;
    st->st_gid   = s.st_gid;
    st->st_rdev  = s.st_rdev;
    st->st_size  = (i32)s.st_size;
    st->st_atime_ = (i32)enc(s.st_atime_);
    st->st_mtime_ = (i32)enc(s.st_mtime_);
    st->st_ctime_ = (i32)enc(s.st_ctime_);
    return 0;
}

static int __cdecl my_utime(const char *path, struct utimbuf32 *t)
{
    struct utimbuf64 u;
    if (!t) return p_utime64(path, NULL);
    u.actime  = (i64)(u32)t->actime;
    u.modtime = (i64)(u32)t->modtime;
    return p_utime64(path, &u);
}

/* LoadLibrary : on repasse sur les modules apres chaque chargement */
static void PatchAll(void);
static HMODULE (WINAPI *o_LoadLibraryA)(LPCSTR);
static HMODULE (WINAPI *o_LoadLibraryW)(LPCWSTR);
static HMODULE (WINAPI *o_LoadLibraryExA)(LPCSTR, HANDLE, DWORD);
static HMODULE (WINAPI *o_LoadLibraryExW)(LPCWSTR, HANDLE, DWORD);

static HMODULE WINAPI my_LoadLibraryA(LPCSTR n)  { HMODULE h = o_LoadLibraryA(n); if (h) PatchAll(); return h; }
static HMODULE WINAPI my_LoadLibraryW(LPCWSTR n) { HMODULE h = o_LoadLibraryW(n); if (h) PatchAll(); return h; }
static HMODULE WINAPI my_LoadLibraryExA(LPCSTR n, HANDLE f, DWORD fl)  { HMODULE h = o_LoadLibraryExA(n, f, fl); if (h) PatchAll(); return h; }
static HMODULE WINAPI my_LoadLibraryExW(LPCWSTR n, HANDLE f, DWORD fl) { HMODULE h = o_LoadLibraryExW(n, f, fl); if (h) PatchAll(); return h; }

/* ------------------------------------------------------------------ */
/* Redirection dans les tables d'import                                */

typedef struct { void *orig; void *repl; } HOOK;
static HOOK g_hooks[16];
static int  g_nhooks;
static HMODULE g_self, g_msvcrt;
static LONG g_patchedTotal;

static void add_hook(HMODULE m, const char *name, void *repl)
{
    void *o = m ? (void *)GetProcAddress(m, name) : NULL;
    if (o && g_nhooks < 16) { g_hooks[g_nhooks].orig = o; g_hooks[g_nhooks].repl = repl; g_nhooks++; }
}

static void PatchModule(HMODULE m)
{
    BYTE *b = (BYTE *)m;
    IMAGE_DOS_HEADER *dos = (IMAGE_DOS_HEADER *)b;
    IMAGE_NT_HEADERS32 *nt;
    IMAGE_DATA_DIRECTORY dir;
    IMAGE_IMPORT_DESCRIPTOR *imp;

    if (!m || m == g_self || m == g_msvcrt) return;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return;
    nt = (IMAGE_NT_HEADERS32 *)(b + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE || nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR32_MAGIC) return;
    dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dir.VirtualAddress || !dir.Size) return;

    for (imp = (IMAGE_IMPORT_DESCRIPTOR *)(b + dir.VirtualAddress); imp->Name; imp++) {
        void **iat = (void **)(b + imp->FirstThunk);
        for (; *iat; iat++) {
            int k;
            for (k = 0; k < g_nhooks; k++) {
                if (*iat == g_hooks[k].orig) {
                    DWORD old;
                    if (VirtualProtect(iat, sizeof(void *), PAGE_READWRITE, &old)) {
                        *iat = g_hooks[k].repl;
                        VirtualProtect(iat, sizeof(void *), old, &old);
                        InterlockedIncrement(&g_patchedTotal);
                    }
                    break;
                }
            }
        }
    }
}

/* Q_encutl.dll (1996) contient sa PROPRE copie de time() et localtime()
   (bibliotheque C liee statiquement). On remplace le debut de ces deux
   fonctions par un saut vers nos versions, apres verification stricte
   de la version du fichier et des octets d'origine. */
static LONG g_encutlDone;

static int write_jmp(BYTE *at, void *to, const BYTE *expect, int n)
{
    DWORD old;
    int i;
    for (i = 0; i < n; i++) if (at[i] != expect[i]) return 0;
    if (!VirtualProtect(at, 5, PAGE_EXECUTE_READWRITE, &old)) return 0;
    at[0] = 0xE9;
    *(DWORD *)(at + 1) = (DWORD)((BYTE *)to - (at + 5));
    VirtualProtect(at, 5, old, &old);
    FlushInstructionCache(GetCurrentProcess(), at, 5);
    return 1;
}

static void PatchEncutl(void)
{
    static const BYTE sig_time[]      = { 0x81, 0xEC, 0xCC, 0x00, 0x00, 0x00, 0x8D, 0x44, 0x24, 0x10 };
    static const BYTE sig_localtime[] = { 0x83, 0xEC, 0x04, 0x56, 0x57, 0x8B, 0x74, 0x24, 0x10, 0x83 };
    BYTE *b;
    IMAGE_NT_HEADERS32 *nt;
    int ok = 0;

    if (g_encutlDone || !p_time64 || !p_localtime64) return;
    b = (BYTE *)GetModuleHandleA("q_encutl.dll");
    if (!b) return;
    nt = (IMAGE_NT_HEADERS32 *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew);
    if (nt->FileHeader.TimeDateStamp != 0x32ADDFA3) { g_encutlDone = -1; return; }

    ok += write_jmp(b + 0x1590, (void *)my_time,      sig_time,      sizeof(sig_time));
    ok += write_jmp(b + 0x13C0, (void *)my_localtime, sig_localtime, sizeof(sig_localtime));
    g_encutlDone = ok ? ok : -1;
}

/* ------------------------------------------------------------------ */
/* v4 - dates "compactees" sur 16 bits de qwutil7.dll                  */
/* Format : jour (5 bits) | mois (4 bits) | annee depuis 1900 (7 bits).
   7 bits => 0..127 => 1900..2027. Au-dela, l'annee "repart" a 1900.
   Le compactage (ordinal 2830) garde naturellement l'annee modulo 128 :
   on ne le touche pas. Le decompactage (ordinal 2831, RVA 0x4FB05) est
   remplace par une version a "fenetre glissante" :
     annee7 <  PIVOT  ->  1900 + annee7 + 128   (2028 .. 1900+PIVOT+127)
     annee7 >= PIVOT  ->  1900 + annee7          (1900+PIVOT .. 2027)
   Avec PIVOT = 70 : plage 1970 .. 2097.                                 */
#define DATE16_PIVOT 70     /* plage 1970 .. 2097 */
static LONG g_date16Done;

/* Fenetre des annees a deux chiffres dans qwutil7.dll : "aa < 50 -> 20aa".
   QW.EXE utilise "aa < 70". On aligne qwutil7 sur QW.EXE (1970..2069),
   sinon une periode de rapport en 2050 ou apres est relue comme 1950. */
static int write_byte(BYTE *at, BYTE expect, BYTE val)
{
    DWORD old;
    if (*at != expect) return 0;
    if (!VirtualProtect(at, 1, PAGE_EXECUTE_READWRITE, &old)) return 0;
    *at = val;
    VirtualProtect(at, 1, old, &old);
    FlushInstructionCache(GetCurrentProcess(), at, 1);
    return 1;
}

static DWORD __stdcall my_unpackdate16(DWORD w)
{
    DWORD p = w & 0xFFFF;
    DWORD day = p & 0x1F, mon = (p >> 5) & 0x0F, yr = (p >> 9) & 0x7F;
    if (yr < DATE16_PIVOT) yr += 128;
    return day | (mon << 8) | (yr << 16);
}

static void PatchDate16(void)
{
    static const BYTE sig[] = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x04, 0x53, 0x56, 0x57, 0x66, 0x8B, 0x45, 0x08, 0x24, 0x1F };
    BYTE *b;
    IMAGE_NT_HEADERS32 *nt;
    if (g_date16Done) return;
    b = (BYTE *)GetModuleHandleA("qwutil7.dll");
    if (!b) return;
    nt = (IMAGE_NT_HEADERS32 *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew);
    if (nt->FileHeader.TimeDateStamp != 0x39CF30E6) { g_date16Done = -1; return; }
    {
        /* instructions completes verifiees avant de changer l'octet 0x32 -> 0x46 */
        static const BYTE w1[] = { 0x83, 0x7C, 0x85, 0xBC, 0x32 };   /* RVA 0x5115B */
        static const BYTE w2[] = { 0x83, 0x7D, 0xF8, 0x32 };         /* RVA 0x51484 */
        int ok = 1, i;
        for (i = 0; i < 5; i++) if (b[0x5115B + i] != w1[i]) ok = 0;
        for (i = 0; i < 4; i++) if (b[0x51484 + i] != w2[i]) ok = 0;
        if (!ok) { g_date16Done = -1; return; }
        if (!write_jmp(b + 0x4FB05, (void *)my_unpackdate16, sig, sizeof(sig))) { g_date16Done = -1; return; }
        /* Affichage : les annees hors 1950..2049 (depuis 1900 : < 50 ou > 149)
           sont ecrites avec une apostrophe (01/01'50) au lieu de "/".
           On aligne cette plage sur 1970..2069 (< 70 ou > 169). */
        if (b[0x507A8] != 0x83 || b[0x507A9] != 0xF8 || b[0x507B5] != 0x3D) { g_date16Done = -1; return; }
        ok  = write_byte(b + 0x5115F, 0x32, 0x46);
        ok &= write_byte(b + 0x51487, 0x32, 0x46);
        ok &= write_byte(b + 0x507AA, 0x32, 0x46);
        ok &= write_byte(b + 0x507B6, 0x95, 0xA9);
        g_date16Done = ok ? 1 : -1;
    }
}

/* ------------------------------------------------------------------ */
/* v5 - limite "annee 2026" codee en dur par Intuit                    */
/* Intuit a borne certaines fonctions a l'annee 126 depuis 1900 (2026),
   sans doute pour rester dans les dates compactees (max 2027).
   La v4 etendant ces dates jusqu'en 2097, on repousse ces bornes a
   l'annee 197 (2097). Chaque modification remplace une comparaison
   "cmp ...,0x7E + saut long" (9 ou 10 octets) par "cmp ...,0xC5 (sur
   32 bits) + saut court" de meme longueur, apres verification stricte
   des octets d'origine.                                                */
#define YEAR_LIMIT_V5 0xC5      /* 197 depuis 1900 = 2097 */
static LONG g_frcastDone, g_qwKeysDone;

static int write_bytes(BYTE *at, const BYTE *expect, const BYTE *val, int n)
{
    DWORD old;
    int i;
    for (i = 0; i < n; i++) if (at[i] != expect[i]) return 0;
    if (!VirtualProtect(at, n, PAGE_EXECUTE_READWRITE, &old)) return 0;
    for (i = 0; i < n; i++) at[i] = val[i];
    VirtualProtect(at, n, old, &old);
    FlushInstructionCache(GetCurrentProcess(), at, n);
    return 1;
}

/* FRCAST.dll (previsions), RVA 0x225D :
     cmp dword [ebp-0x14],0x7E ; jg +0x0A   (annee de fin > 2026 -> bip, echec)
   devient
     cmp dword [ebp-0x14],0xC5 ; jg +0x0B ; nop                              */
static void PatchForecast(void)
{
    static const BYTE o[] = { 0x83, 0x7D, 0xEC, 0x7E, 0x0F, 0x8F, 0x0A, 0x00, 0x00, 0x00 };
    static const BYTE n[] = { 0x81, 0x7D, 0xEC, YEAR_LIMIT_V5, 0x00, 0x00, 0x00, 0x7F, 0x0B, 0x90 };
    BYTE *b;
    IMAGE_NT_HEADERS32 *nt;
    if (g_frcastDone) return;
    b = (BYTE *)GetModuleHandleA("frcast.dll");
    if (!b) return;                       /* charge plus tard : on reessaiera */
    nt = (IMAGE_NT_HEADERS32 *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew);
    if (nt->FileHeader.TimeDateStamp != 0x39CF39B4) { g_frcastDone = -1; return; }
    g_frcastDone = write_bytes(b + 0x225D, o, n, sizeof(o)) ? 1 : -1;
}

/* QW.EXE, raccourcis clavier des champs de date (annee suivante, jour
   suivant) bornes a 2026 :
     RVA 0x1685C9 et 0x1B74DD : cmp eax,0x7E ; jge long  (annee < 2026 -> +1 an)
     RVA 0x168D7F             : cmp eax,0x7E ; jg long   (annee > 2026 -> bip)
     RVA 0x168D8F             : cmp eax,0x7E ; jne long  (annee = 2026 et decembre -> bip)
   devient : cmp eax,0xC5 (32 bits) ; saut court equivalent ; nop ; nop     */
static void PatchQWDateKeys(void)
{
    static const BYTE o1[] = { 0x83, 0xF8, 0x7E, 0x0F, 0x8D, 0x0C, 0x00, 0x00, 0x00 };
    static const BYTE n1[] = { 0x3D, YEAR_LIMIT_V5, 0x00, 0x00, 0x00, 0x7D, 0x0E, 0x90, 0x90 };
    static const BYTE o2[] = { 0x83, 0xF8, 0x7E, 0x0F, 0x8D, 0x0E, 0x00, 0x00, 0x00 };
    static const BYTE n2[] = { 0x3D, YEAR_LIMIT_V5, 0x00, 0x00, 0x00, 0x7D, 0x10, 0x90, 0x90 };
    static const BYTE o3[] = { 0x83, 0xF8, 0x7E, 0x0F, 0x8F, 0x20, 0x00, 0x00, 0x00 };
    static const BYTE n3[] = { 0x3D, YEAR_LIMIT_V5, 0x00, 0x00, 0x00, 0x7F, 0x22, 0x90, 0x90 };
    static const BYTE o4[] = { 0x83, 0xF8, 0x7E, 0x0F, 0x85, 0x1D, 0x00, 0x00, 0x00 };
    static const BYTE n4[] = { 0x3D, YEAR_LIMIT_V5, 0x00, 0x00, 0x00, 0x75, 0x1F, 0x90, 0x90 };
    BYTE *b = g_qwBase;
    int ok, i;
    if (g_qwKeysDone || !g_qwKnown) return;
    /* tout verifier avant de modifier quoi que ce soit */
    for (i = 0; i < 9; i++)
        if (b[0x1685C9 + i] != o1[i] || b[0x1B74DD + i] != o2[i] ||
            b[0x168D7F + i] != o3[i] || b[0x168D8F + i] != o4[i]) { g_qwKeysDone = -1; return; }
    ok  = write_bytes(b + 0x1685C9, o1, n1, 9);
    ok &= write_bytes(b + 0x1B74DD, o2, n2, 9);
    ok &= write_bytes(b + 0x168D7F, o3, n3, 9);
    ok &= write_bytes(b + 0x168D8F, o4, n4, 9);
    g_qwKeysDone = ok ? 1 : -1;
}

static void WriteLogLine(const char *msg);

static void PatchAll(void)
{
    typedef BOOL (WINAPI *PENUM)(HANDLE, HMODULE *, DWORD, LPDWORD);
    static PENUM pEnum;
    HMODULE mods[512];
    DWORD need = 0, i, n;

    PatchEncutl();
    PatchDate16();
    PatchQWDateKeys();
    if (!g_frcastDone) {
        PatchForecast();
        if (g_frcastDone) WriteLogLine(g_frcastDone == 1 ? "previsions (FRCAST.dll) corrigees : oui" : "previsions (FRCAST.dll) corrigees : NON");
    }

    /* Windows 7 et suivants : K32EnumProcessModules (kernel32) */
    if (!pEnum) pEnum = (PENUM)GetProcAddress(GetModuleHandleA("kernel32.dll"), "K32EnumProcessModules");
    if (!pEnum || !pEnum(GetCurrentProcess(), mods, sizeof(mods), &need)) {
        /* Windows XP / Vista : parcours de la liste des modules du chargeur
           (PEB->Ldr->InLoadOrderModuleList, disposition 32 bits stable) */
        BYTE *peb = (BYTE *)__readfsdword(0x30);
        BYTE *ldr = *(BYTE **)(peb + 0x0C);
        LIST_ENTRY *head = (LIST_ENTRY *)(ldr + 0x0C), *e;
        for (e = head->Flink, i = 0; e != head && i < 512; e = e->Flink, i++)
            PatchModule(*(HMODULE *)((BYTE *)e + 0x18));   /* DllBase */
        return;
    }
    n = need / sizeof(HMODULE);
    if (n > 512) n = 512;
    for (i = 0; i < n; i++) PatchModule(mods[i]);
}

static void WriteLog(void)
{
    char path[MAX_PATH + 32], line[256];
    DWORD len = GetTempPathA(MAX_PATH, path), w;
    HANDLE h;
    SYSTEMTIME st;
    if (!len || len > MAX_PATH) return;
    lstrcatA(path, "QTime2038.log");
    h = CreateFileA(path, FILE_APPEND_DATA, FILE_SHARE_READ, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return;
    GetLocalTime(&st);
    wsprintfA(line, "%04u-%02u-%02u %02u:%02u:%02u  QTime2038 actif : %d fonctions redirigees, %ld entrees modifiees, QW.EXE reconnu : %s, Q_encutl corrige : %s, dates 16 bits : %s, raccourcis 2026 : %s\r\n",
              st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond,
              g_nhooks, g_patchedTotal, g_qwKnown ? "oui" : "non",
              g_encutlDone == 2 ? "oui" : (g_encutlDone == 0 ? "non charge" : "NON"),
              g_date16Done == 1 ? "oui" : (g_date16Done == 0 ? "non charge" : "NON"),
              g_qwKeysDone == 1 ? "oui" : "NON");
    WriteFile(h, line, lstrlenA(line), &w, NULL);
    CloseHandle(h);
}

static void WriteLogLine(const char *msg)
{
    char path[MAX_PATH + 32], line[256];
    DWORD len = GetTempPathA(MAX_PATH, path), w;
    HANDLE h;
    SYSTEMTIME st;
    if (!len || len > MAX_PATH) return;
    lstrcatA(path, "QTime2038.log");
    h = CreateFileA(path, FILE_APPEND_DATA, FILE_SHARE_READ, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return;
    GetLocalTime(&st);
    wsprintfA(line, "%04u-%02u-%02u %02u:%02u:%02u  QTime2038 : %s\r\n",
              st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, msg);
    WriteFile(h, line, lstrlenA(line), &w, NULL);
    CloseHandle(h);
}

static void Init(void)
{
    HMODULE k32 = GetModuleHandleA("kernel32.dll");
    BYTE *exe = (BYTE *)GetModuleHandleA(NULL);
    IMAGE_NT_HEADERS32 *nt = (IMAGE_NT_HEADERS32 *)(exe + ((IMAGE_DOS_HEADER *)exe)->e_lfanew);

    /* QW.EXE 8.1.77.1 : horodatage 0x39D02E65 */
    g_qwBase  = exe;
    g_qwKnown = (nt->FileHeader.TimeDateStamp == 0x39D02E65);

    g_msvcrt = GetModuleHandleA("msvcrt.dll");
    if (!g_msvcrt) g_msvcrt = LoadLibraryA("msvcrt.dll");
    if (!g_msvcrt) return;

    p_time64      = (void *)GetProcAddress(g_msvcrt, "_time64");
    p_localtime64 = (void *)GetProcAddress(g_msvcrt, "_localtime64");
    p_gmtime64    = (void *)GetProcAddress(g_msvcrt, "_gmtime64");
    p_mktime64    = (void *)GetProcAddress(g_msvcrt, "_mktime64");
    p_stat64      = (void *)GetProcAddress(g_msvcrt, "_stat64");
    p_utime64     = (void *)GetProcAddress(g_msvcrt, "_utime64");

    if (p_time64)      add_hook(g_msvcrt, "time",      (void *)my_time);
    if (p_localtime64) add_hook(g_msvcrt, "localtime", (void *)my_localtime);
    if (p_gmtime64)    add_hook(g_msvcrt, "gmtime",    (void *)my_gmtime);
    if (p_mktime64)    add_hook(g_msvcrt, "mktime",    (void *)my_mktime);
    if (p_stat64)      add_hook(g_msvcrt, "_stat",     (void *)my_stat);
    if (p_utime64)     add_hook(g_msvcrt, "_utime",    (void *)my_utime);

    o_LoadLibraryA   = (void *)GetProcAddress(k32, "LoadLibraryA");
    o_LoadLibraryW   = (void *)GetProcAddress(k32, "LoadLibraryW");
    o_LoadLibraryExA = (void *)GetProcAddress(k32, "LoadLibraryExA");
    o_LoadLibraryExW = (void *)GetProcAddress(k32, "LoadLibraryExW");
    add_hook(k32, "LoadLibraryA",   (void *)my_LoadLibraryA);
    add_hook(k32, "LoadLibraryW",   (void *)my_LoadLibraryW);
    add_hook(k32, "LoadLibraryExA", (void *)my_LoadLibraryExA);
    add_hook(k32, "LoadLibraryExW", (void *)my_LoadLibraryExW);

    PatchAll();
}

/* ------------------------------------------------------------------ */
/* Fonctions de l'original QVERSION.dll                                */

static HMODULE g_orig;
static DWORD (WINAPI *o_bIfVersion)(DWORD);
static DWORD (WINAPI *o_bGetComponent)(DWORD, DWORD, DWORD);
static LONG g_logged;

static void LoadOrig(void)
{
    char path[MAX_PATH], *s;
    if (g_orig) return;
    if (!GetModuleFileNameA(g_self, path, MAX_PATH)) return;
    s = path + lstrlenA(path);
    while (s > path && s[-1] != '\\') s--;
    *s = 0;
    lstrcatA(path, "QVERSION_ORIG.dll");
    g_orig = o_LoadLibraryA ? o_LoadLibraryA(path) : LoadLibraryA(path);
    if (g_orig) {
        o_bIfVersion    = (void *)GetProcAddress(g_orig, "bIfVersion");
        o_bGetComponent = (void *)GetProcAddress(g_orig, "bGetComponent");
    }
}

static void FirstCall(void)
{
    LoadOrig();
    if (InterlockedExchange(&g_logged, 1) == 0) {
        PatchAll();          /* filet de securite apres l'initialisation */
        WriteLog();
    }
}

DWORD WINAPI Hook_bIfVersion(DWORD a)
{
    FirstCall();
    return o_bIfVersion ? o_bIfVersion(a) : 0;
}

DWORD WINAPI Hook_bGetComponent(DWORD a, DWORD b, DWORD c)
{
    FirstCall();
    return o_bGetComponent ? o_bGetComponent(a, b, c) : 0;
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID r)
{
    (void)r;
    if (reason == DLL_PROCESS_ATTACH) {
        g_self = h;
        DisableThreadLibraryCalls(h);
        Init();
    }
    return TRUE;
}
