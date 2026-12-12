// [z] — prova di fattibilità di [z]t, il task manager (prompt 063): che cosa si legge dei processi
// senza i diritti di amministratore, e quanto costa. Ogni sezione stampa i numeri di
// docs/z-t/ARCHITETTURA.md, "Cosa si legge dei processi"; il programma non chiude né cambia niente:
// apre processi, servizi e chiavi del registro solo per sapere se l'accesso c'è, e li richiude.
//
// Uso: build.bat prova prove\processi-prova.cpp advapi32.lib user32.lib shell32.lib ole32.lib iphlpapi.lib rstrtmgr.lib
//      build\processi-prova.exe [sezione] [file]
// Sezioni: elenco, cpu, memoria, percorsi, icone, accesso, io, sistema, aperti, servizi, avvio
// (senza sezione: tutte). "aperti" accetta un file in più da cercare con il Restart Manager.
#include <winsock2.h>  // prima di windows.h: AF_INET6 e le tabelle TCP di IPv6
#include <ws2ipdef.h>
#include <windows.h>
#include <winternl.h>
#include <tlhelp32.h>
#include <psapi.h>
#include <shellapi.h>
#include <shlobj.h>
#include <iphlpapi.h>
#include <netioapi.h>
#include <restartmanager.h>
#include <evntrace.h>
#include <winioctl.h>
#include <stdio.h>
#include <algorithm>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

// --- NtQuerySystemInformation: le strutture come le descrive phnt (non tutte sono in winternl.h)

struct ZSPI {  // SYSTEM_PROCESS_INFORMATION
    ULONG NextEntryOffset, NumberOfThreads;
    LARGE_INTEGER WorkingSetPrivateSize;
    ULONG HardFaultCount, NumberOfThreadsHighWatermark;
    ULONGLONG CycleTime;
    LARGE_INTEGER CreateTime, UserTime, KernelTime;
    UNICODE_STRING ImageName;
    LONG BasePriority;
    HANDLE UniqueProcessId, InheritedFromUniqueProcessId;
    ULONG HandleCount, SessionId;
    ULONG_PTR UniqueProcessKey;
    SIZE_T PeakVirtualSize, VirtualSize;
    ULONG PageFaultCount;
    SIZE_T PeakWorkingSetSize, WorkingSetSize, QuotaPeakPagedPoolUsage, QuotaPagedPoolUsage,
        QuotaPeakNonPagedPoolUsage, QuotaNonPagedPoolUsage, PagefileUsage, PeakPagefileUsage,
        PrivatePageCount;
    LARGE_INTEGER ReadOperationCount, WriteOperationCount, OtherOperationCount, ReadTransferCount,
        WriteTransferCount, OtherTransferCount;
};
struct ZSPIDI {  // SYSTEM_PROCESS_ID_INFORMATION
    HANDLE ProcessId;
    UNICODE_STRING ImageName;
};
struct ZHANDLE {  // SYSTEM_HANDLE_TABLE_ENTRY_INFO_EX
    PVOID Object;
    ULONG_PTR UniqueProcessId, HandleValue;
    ULONG GrantedAccess;
    USHORT CreatorBackTraceIndex, ObjectTypeIndex;
    ULONG HandleAttributes, Reserved;
};
struct ZHANDLES {
    ULONG_PTR NumberOfHandles, Reserved;
    ZHANDLE Handles[1];
};
static const int SysProcessInformation = 5, SysExtendedHandleInformation = 64, SysProcessIdInformation = 88;
static const int ProcCommandLineInformation = 60;
static const NTSTATUS ST_LENGTH_MISMATCH = (NTSTATUS)0xC0000004L;

typedef NTSTATUS(NTAPI* PFN_NtQSI)(ULONG, PVOID, ULONG, PULONG);
typedef NTSTATUS(NTAPI* PFN_NtQIP)(HANDLE, ULONG, PVOID, ULONG, PULONG);
static PFN_NtQSI NtQSI;
static PFN_NtQIP NtQIP;

// --- tempi

static double qpcMs() {
    static LARGE_INTEGER f = {};
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart * 1000.0 / (double)f.QuadPart;
}
struct Stat {
    std::vector<double> v;
    void add(double x) { v.push_back(x); }
    double pct(double p) {
        if (v.empty()) return 0;
        std::vector<double> s = v;
        std::sort(s.begin(), s.end());
        size_t i = (size_t)(p * (double)(s.size() - 1) + 0.5);
        return s[i];
    }
    void print(const char* what) {
        printf("  %-46s mediana %8.3f ms · min %8.3f · 90%% %8.3f  (%zu volte)\n", what, pct(0.5), pct(0), pct(0.9), v.size());
    }
};

// --- una lettura dei processi con NtQuerySystemInformation, nel buffer che cresce

static std::vector<BYTE> g_buf(1 << 20);
static bool snapNt(ULONG* count) {
    for (;;) {
        ULONG need = 0;
        NTSTATUS s = NtQSI(SysProcessInformation, g_buf.data(), (ULONG)g_buf.size(), &need);
        if (s == ST_LENGTH_MISMATCH) {
            g_buf.resize(need + (64 << 10));
            continue;
        }
        if (s < 0) return false;
        ULONG n = 0;
        for (BYTE* p = g_buf.data();;) {
            n++;
            ZSPI* e = (ZSPI*)p;
            if (!e->NextEntryOffset) break;
            p += e->NextEntryOffset;
        }
        *count = n;
        return true;
    }
}
template <class F> static void forEachProc(F f) {
    for (BYTE* p = g_buf.data();;) {
        ZSPI* e = (ZSPI*)p;
        f(*e);
        if (!e->NextEntryOffset) break;
        p += e->NextEntryOffset;
    }
}
static std::wstring nameOf(const ZSPI& e) {
    if (!e.ImageName.Buffer) return (ULONG_PTR)e.UniqueProcessId == 0 ? L"[inattivo]" : L"?";
    return std::wstring(e.ImageName.Buffer, e.ImageName.Length / 2);
}

// Una riga come la terrebbe [z]t: l'aggiornamento al secondo copia questi campi e calcola le differenze
struct Row {
    DWORD pid, ppid, session, threads, handles;
    ULONGLONG createTime, cpuTime, ioRead, ioWrite, ioOther;
    SIZE_T privWs, commit;
    std::wstring name;
    double cpuPct;
};
static ULONGLONG keyOf(DWORD pid, ULONGLONG create) { return ((ULONGLONG)pid << 32) ^ create; }
static void rowsFromSnap(std::vector<Row>& rows) {
    rows.clear();
    forEachProc([&](const ZSPI& e) {
        Row r;
        r.pid = (DWORD)(ULONG_PTR)e.UniqueProcessId;
        r.ppid = (DWORD)(ULONG_PTR)e.InheritedFromUniqueProcessId;
        r.session = e.SessionId;
        r.threads = e.NumberOfThreads;
        r.handles = e.HandleCount;
        r.createTime = (ULONGLONG)e.CreateTime.QuadPart;
        r.cpuTime = (ULONGLONG)(e.UserTime.QuadPart + e.KernelTime.QuadPart);
        r.ioRead = (ULONGLONG)e.ReadTransferCount.QuadPart;
        r.ioWrite = (ULONGLONG)e.WriteTransferCount.QuadPart;
        r.ioOther = (ULONGLONG)e.OtherTransferCount.QuadPart;
        r.privWs = (SIZE_T)e.WorkingSetPrivateSize.QuadPart;
        r.commit = e.PrivatePageCount;
        r.name = nameOf(e);
        r.cpuPct = 0;
        rows.push_back(std::move(r));
    });
}

static int g_cpus = 1;

// ---------------------------------------------------------------------------------------- elenco

static void secElenco() {
    printf("\n== elenco: NtQuerySystemInformation contro Toolhelp32 ==\n");
    ULONG n = 0;
    Stat nt, th, full;
    for (int i = 0; i < 60; i++) {
        double t = qpcMs();
        snapNt(&n);
        nt.add(qpcMs() - t);
    }
    std::vector<Row> rows;
    for (int i = 0; i < 60; i++) {
        double t = qpcMs();
        snapNt(&n);
        rowsFromSnap(rows);
        full.add(qpcMs() - t);
    }
    int thCount = 0;
    for (int i = 0; i < 60; i++) {
        double t = qpcMs();
        HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        PROCESSENTRY32W pe = {sizeof(pe)};
        int c = 0;
        if (Process32FirstW(s, &pe)) do c++; while (Process32NextW(s, &pe));
        CloseHandle(s);
        th.add(qpcMs() - t);
        thCount = c;
    }
    printf("  processi: %lu (NtQSI), %d (Toolhelp32); buffer %zu KB\n", n, thCount, g_buf.size() >> 10);
    nt.print("NtQuerySystemInformation");
    full.print("NtQSI + righe copiate (nome, CPU, memoria, I/O)");
    th.print("Toolhelp32 (solo nome, PID, padre, thread)");
    printf("  Toolhelp32 non dà CPU, memoria né I/O: per averli serve un OpenProcess per processo.\n");
}

// ------------------------------------------------------------------------------------------- cpu

static void secCpu() {
    printf("\n== cpu: due letture a 1 s, la differenza ==\n");
    ULONG n;
    std::vector<Row> a, b;
    FILETIME i0, k0, u0, i1, k1, u1;
    snapNt(&n);
    rowsFromSnap(a);
    GetSystemTimes(&i0, &k0, &u0);
    double t0 = qpcMs();
    Sleep(1000);
    snapNt(&n);
    rowsFromSnap(b);
    GetSystemTimes(&i1, &k1, &u1);
    double elapsed = qpcMs() - t0;
    Stat diff;
    for (int rep = 0; rep < 60; rep++) {
        double t = qpcMs();
        std::unordered_map<ULONGLONG, ULONGLONG> prev;
        prev.reserve(a.size() * 2);
        for (auto& r : a) prev[keyOf(r.pid, r.createTime)] = r.cpuTime;
        for (auto& r : b) {
            auto it = prev.find(keyOf(r.pid, r.createTime));
            ULONGLONG d = it == prev.end() ? 0 : r.cpuTime - it->second;
            // 100 ns per unità; il 100% è tutti i processori per il tempo trascorso
            r.cpuPct = (double)d / 10000.0 / elapsed / g_cpus * 100.0;
        }
        diff.add(qpcMs() - t);
    }
    diff.print("differenza con la lettura prima (mappa per PID)");
    auto ft = [](FILETIME f) { return ((ULONGLONG)f.dwHighDateTime << 32) | f.dwLowDateTime; };
    ULONGLONG idle = ft(i1) - ft(i0), tot = (ft(k1) - ft(k0)) + (ft(u1) - ft(u0));  // kernel include idle
    double sysPct = tot ? 100.0 * (double)(tot - idle) / (double)tot : 0;
    double sum = 0;
    for (auto& r : b)
        if (r.pid != 0) sum += r.cpuPct;
    printf("  CPU di sistema (GetSystemTimes): %.1f%% · somma dei processi tranne l'inattivo: %.1f%%\n", sysPct, sum);
    std::sort(b.begin(), b.end(), [](const Row& x, const Row& y) { return x.cpuPct > y.cpuPct; });
    for (int i = 0; i < 6 && i < (int)b.size(); i++) printf("    %6.2f%%  %5lu  %ls\n", b[i].cpuPct, b[i].pid, b[i].name.c_str());
}

// --------------------------------------------------------------------------------------- memoria

static void secMemoria() {
    printf("\n== memoria: working set privato (la colonna Memoria di Windows) senza aprire i processi ==\n");
    ULONG n;
    std::vector<Row> rows;
    snapNt(&n);
    rowsFromSnap(rows);
    int zero = 0, cmp = 0, cmpOk = 0;
    for (auto& r : rows) {
        if (!r.privWs && r.pid > 4) zero++;
        HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, r.pid);
        if (!h) continue;
        PROCESS_MEMORY_COUNTERS_EX pmc = {sizeof(pmc)};
        if (GetProcessMemoryInfo(h, (PROCESS_MEMORY_COUNTERS*)&pmc, sizeof(pmc))) {
            cmp++;
            // PrivateUsage è il commit privato: deve coincidere con PrivatePageCount (entro i cambi tra le due letture)
            double rel = pmc.PrivateUsage ? (double)r.commit / (double)pmc.PrivateUsage : 0;
            if (rel > 0.95 && rel < 1.05) cmpOk++;
        }
        CloseHandle(h);
    }
    printf("  processi con working set privato 0 (oltre a inattivo e System): %d\n", zero);
    printf("  commit privato uguale a GetProcessMemoryInfo entro il 5%%: %d su %d\n", cmpOk, cmp);
    std::sort(rows.begin(), rows.end(), [](const Row& x, const Row& y) { return x.privWs > y.privWs; });
    for (int i = 0; i < 6 && i < (int)rows.size(); i++)
        printf("    %8.1f MB  %5lu  %ls\n", (double)rows[i].privWs / 1048576.0, rows[i].pid, rows[i].name.c_str());
}

// -------------------------------------------------------------------------------------- percorsi

// \Device\HarddiskVolume3\... → C:\...
static std::vector<std::pair<std::wstring, std::wstring>> g_devs;
static std::wstring dosPath(const std::wstring& nt) {
    if (g_devs.empty()) {
        wchar_t drv[] = L"A:";
        for (wchar_t c = L'A'; c <= L'Z'; c++) {
            drv[0] = c;
            wchar_t dev[512];
            if (QueryDosDeviceW(drv, dev, 512)) g_devs.push_back({dev, drv});
        }
    }
    for (auto& d : g_devs)
        if (nt.size() > d.first.size() && !_wcsnicmp(nt.c_str(), d.first.c_str(), d.first.size()) && nt[d.first.size()] == L'\\')
            return d.second + nt.substr(d.first.size());
    return nt;
}
static bool pathById(DWORD pid, std::wstring& out) {
    wchar_t buf[1024];
    ZSPIDI info = {};
    info.ProcessId = (HANDLE)(ULONG_PTR)pid;
    info.ImageName.Buffer = buf;
    info.ImageName.MaximumLength = sizeof(buf);
    if (NtQSI(SysProcessIdInformation, &info, sizeof(info), nullptr) < 0 || !info.ImageName.Length) return false;
    out.assign(buf, info.ImageName.Length / 2);
    return true;
}
static std::vector<std::wstring> g_paths;  // percorsi DOS degli exe, uno per processo che lo dà
static void secPercorsi() {
    printf("\n== percorsi degli exe: SystemProcessIdInformation contro OpenProcess ==\n");
    ULONG n;
    std::vector<Row> rows;
    snapNt(&n);
    rowsFromSnap(rows);
    int okId = 0, okOpen = 0, tot = 0;
    double tId = 0, tOpen = 0;
    g_paths.clear();
    for (auto& r : rows) {
        if (r.pid == 0) continue;
        tot++;
        std::wstring p;
        double t = qpcMs();
        bool ok = pathById(r.pid, p);
        tId += qpcMs() - t;
        if (ok) {
            okId++;
            g_paths.push_back(dosPath(p));
        }
        t = qpcMs();
        HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, r.pid);
        if (h) {
            wchar_t b[1024];
            DWORD len = 1024;
            if (QueryFullProcessImageNameW(h, 0, b, &len)) okOpen++;
            CloseHandle(h);
        }
        tOpen += qpcMs() - t;
    }
    printf("  processi: %d\n", tot);
    printf("  SystemProcessIdInformation: percorso per %d (%.2f ms in tutto)\n", okId, tId);
    printf("  OpenProcess + QueryFullProcessImageName: percorso per %d (%.2f ms in tutto)\n", okOpen, tOpen);
    std::unordered_set<std::wstring> uniq;
    for (auto& p : g_paths) {
        std::wstring k = p;
        CharLowerBuffW(&k[0], (DWORD)k.size());
        uniq.insert(k);
    }
    printf("  exe diversi: %zu; esempio: %ls\n", uniq.size(), g_paths.empty() ? L"-" : g_paths.back().c_str());
    int noDrive = 0;
    for (auto& p : g_paths)
        if (p.size() < 2 || p[1] != L':') noDrive++;
    printf("  percorsi senza lettera di unità (restano \\Device\\…): %d\n", noDrive);
}

// ----------------------------------------------------------------------------------------- icone

static void secIcone() {
    printf("\n== icone degli exe: SHGetFileInfo, come icons.cpp ==\n");
    if (g_paths.empty()) secPercorsi();
    std::vector<std::wstring> uniq;
    {
        std::unordered_set<std::wstring> seen;
        for (auto& p : g_paths) {
            std::wstring k = p;
            CharLowerBuffW(&k[0], (DWORD)k.size());
            if (seen.insert(k).second && p.size() > 1 && p[1] == L':') uniq.push_back(p);
        }
    }
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    double t = qpcMs();
    SHFILEINFOW fi = {};
    SHGetFileInfoW(L"file", FILE_ATTRIBUTE_NORMAL, &fi, sizeof(fi), SHGFI_SYSICONINDEX | SHGFI_SMALLICON | SHGFI_USEFILEATTRIBUTES);
    printf("  prima chiamata (prepara le icone di sistema): %.2f ms\n", qpcMs() - t);
    Stat one;
    int ok = 0;
    double all = qpcMs();
    for (auto& p : uniq) {
        double t1 = qpcMs();
        SHFILEINFOW f = {};
        if (SHGetFileInfoW(p.c_str(), 0, &f, sizeof(f), SHGFI_ICON | SHGFI_SMALLICON) && f.hIcon) {
            ok++;
            DestroyIcon(f.hIcon);
        }
        one.add(qpcMs() - t1);
    }
    all = qpcMs() - all;
    printf("  exe diversi con lettera di unità: %zu, icona per %d, %.1f ms in tutto\n", uniq.size(), ok, all);
    one.print("un'icona");
    printf("  (la seconda volta gli exe sono nella cache dei file: questa è la lettura calda)\n");
    CoUninitialize();
}

// --------------------------------------------------------------------------------------- accesso

static void secAccesso() {
    printf("\n== accesso senza diritti di amministratore ==\n");
    ULONG n;
    std::vector<Row> rows;
    snapNt(&n);
    rowsFromSnap(rows);
    DWORD mySession = 0;
    ProcessIdToSessionId(GetCurrentProcessId(), &mySession);
    struct Cnt { int tot, limited, full, vmread, terminate, token, cmdline; };
    Cnt mine = {}, sess0 = {}, elevated = {};
    int elevatedSeen = 0;
    double t = qpcMs();
    for (auto& r : rows) {
        if (r.pid == 0) continue;
        Cnt& c = r.session == mySession ? mine : sess0;
        c.tot++;
        HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, r.pid);
        bool isElev = false;
        if (h) {
            c.limited++;
            HANDLE tok;
            if (OpenProcessToken(h, TOKEN_QUERY, &tok)) {
                c.token++;
                TOKEN_ELEVATION te = {};
                DWORD len;
                if (GetTokenInformation(tok, TokenElevation, &te, sizeof(te), &len) && te.TokenIsElevated) isElev = true;
                CloseHandle(tok);
            }
            BYTE buf[8192];
            ULONG len = 0;
            if (NtQIP(h, ProcCommandLineInformation, buf, sizeof(buf), &len) >= 0) c.cmdline++;
            CloseHandle(h);
        }
        if ((h = OpenProcess(PROCESS_QUERY_INFORMATION, FALSE, r.pid))) { c.full++; CloseHandle(h); }
        if ((h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ, FALSE, r.pid))) { c.vmread++; CloseHandle(h); }
        // Solo il diritto: il processo non si chiude
        if ((h = OpenProcess(PROCESS_TERMINATE, FALSE, r.pid))) { c.terminate++; CloseHandle(h); }
        if (isElev && r.session == mySession) {
            elevatedSeen++;
            elevated.tot++;
            bool term = false;
            if ((h = OpenProcess(PROCESS_TERMINATE, FALSE, r.pid))) { elevated.terminate++; term = true; CloseHandle(h); }
            printf("    elevato: %5lu %ls%s\n", r.pid, r.name.c_str(), term ? " (chiudibile)" : "");
        }
        if (r.session == mySession && !(h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, r.pid)))
            printf("    non apribile nella sessione dell'utente: %5lu %ls (errore %lu)\n", r.pid, r.name.c_str(), GetLastError());
        else if (h && r.session == mySession)
            CloseHandle(h);
    }
    t = qpcMs() - t;
    auto pr = [](const char* w, const Cnt& c) {
        printf("  %-28s %4d processi · limitato %4d · completo %4d · lettura memoria %4d · chiusura %4d · token %4d · riga di comando %4d\n",
               w, c.tot, c.limited, c.full, c.vmread, c.terminate, c.token, c.cmdline);
    };
    pr("sessione dell'utente", mine);
    pr("altre sessioni (servizi)", sess0);
    printf("  elevati nella sessione dell'utente (visti dal token): %d, chiudibili %d\n", elevatedSeen, elevated.terminate);
    printf("  tutte le aperture per tutti i processi: %.1f ms\n", t);
}

// -------------------------------------------------------------------------------------------- io

static void secIo() {
    printf("\n== disco e rete per processo ==\n");
    ULONG n;
    std::vector<Row> a, b;
    snapNt(&n);
    rowsFromSnap(a);
    Sleep(1000);
    snapNt(&n);
    rowsFromSnap(b);
    std::unordered_map<ULONGLONG, const Row*> prev;
    for (auto& r : a) prev[keyOf(r.pid, r.createTime)] = &r;
    struct D { double rw, other; const Row* r; };
    std::vector<D> d;
    int moving = 0;
    for (auto& r : b) {
        auto it = prev.find(keyOf(r.pid, r.createTime));
        if (it == prev.end()) continue;
        double rw = (double)((r.ioRead - it->second->ioRead) + (r.ioWrite - it->second->ioWrite));
        double ot = (double)(r.ioOther - it->second->ioOther);
        if (rw > 0) moving++;
        d.push_back({rw, ot, &r});
    }
    std::sort(d.begin(), d.end(), [](const D& x, const D& y) { return x.rw > y.rw; });
    printf("  contatori di I/O da NtQSI (file, rete via SMB e dispositivi insieme, anche dalla cache): %d processi con letture o scritture in 1 s\n", moving);
    for (int i = 0; i < 5 && i < (int)d.size(); i++)
        printf("    %9.1f KB/s lett.+scritt. · %9.1f KB/s altro  %5lu  %ls\n", d[i].rw / 1024, d[i].other / 1024, d[i].r->pid, d[i].r->name.c_str());

    // Connessioni TCP per processo: chi ha connessioni, non quanti byte
    double t = qpcMs();
    std::unordered_map<DWORD, int> conn;
    for (ULONG af : {(ULONG)AF_INET, (ULONG)AF_INET6}) {
        DWORD size = 0;
        GetExtendedTcpTable(nullptr, &size, FALSE, af, TCP_TABLE_OWNER_PID_ALL, 0);
        std::vector<BYTE> buf(size + 4096);
        size = (DWORD)buf.size();
        if (GetExtendedTcpTable(buf.data(), &size, FALSE, af, TCP_TABLE_OWNER_PID_ALL, 0) != NO_ERROR) continue;
        if (af == AF_INET) {
            auto* tb = (MIB_TCPTABLE_OWNER_PID*)buf.data();
            for (DWORD i = 0; i < tb->dwNumEntries; i++) conn[tb->table[i].dwOwningPid]++;
        } else {
            auto* tb = (MIB_TCP6TABLE_OWNER_PID*)buf.data();
            for (DWORD i = 0; i < tb->dwNumEntries; i++) conn[tb->table[i].dwOwningPid]++;
        }
    }
    int total = 0;
    for (auto& c : conn) total += c.second;
    printf("  GetExtendedTcpTable (IPv4 e IPv6): %d connessioni di %zu processi, %.2f ms\n", total, conn.size(), qpcMs() - t);

    // Byte di rete per processo: servono gli eventi del kernel (ETW). Si prova ad avviare una
    // sessione; se parte (con i diritti) la si ferma subito.
    auto tryEtw = [](const wchar_t* name, bool systemLogger) {
        size_t sz = sizeof(EVENT_TRACE_PROPERTIES) + 2 * 1024;
        std::vector<BYTE> mem(sz);
        auto* p = (EVENT_TRACE_PROPERTIES*)mem.data();
        p->Wnode.BufferSize = (ULONG)sz;
        p->Wnode.Flags = WNODE_FLAG_TRACED_GUID;
        p->Wnode.ClientContext = 1;
        // SystemTraceControlGuid (evntrace.h), scritto qui per non dover definire INITGUID
        static const GUID kSystemTrace = {0x9e814aad, 0x3204, 0x11d2, {0x9a, 0x82, 0x00, 0x60, 0x08, 0xa8, 0x69, 0x39}};
        if (!systemLogger) p->Wnode.Guid = kSystemTrace;
        p->EnableFlags = EVENT_TRACE_FLAG_NETWORK_TCPIP | EVENT_TRACE_FLAG_DISK_IO;
        p->LogFileMode = EVENT_TRACE_REAL_TIME_MODE | (systemLogger ? EVENT_TRACE_SYSTEM_LOGGER_MODE : 0);
        p->LoggerNameOffset = sizeof(EVENT_TRACE_PROPERTIES);
        TRACEHANDLE th = 0;
        ULONG e = StartTraceW(&th, name, p);
        if (e == ERROR_SUCCESS) ControlTraceW(th, name, p, EVENT_TRACE_CONTROL_STOP);
        return e;
    };
    ULONG e1 = tryEtw(KERNEL_LOGGER_NAMEW, false);
    ULONG e2 = tryEtw(L"z-t prova", true);
    auto txt = [](ULONG e) {
        return e == ERROR_SUCCESS ? "partita (e fermata)" : e == ERROR_ACCESS_DENIED ? "accesso negato" : e == ERROR_ALREADY_EXISTS ? "già in uso da un altro" : "errore";
    };
    printf("  ETW, NT Kernel Logger con rete e disco: %lu (%s)\n", e1, txt(e1));
    printf("  ETW, sessione privata con il logger di sistema: %lu (%s)\n", e2, txt(e2));
}

// --------------------------------------------------------------------------------------- sistema

static void secSistema() {
    printf("\n== totali di sistema (per Prestazioni) ==\n");
    double t = qpcMs();
    MEMORYSTATUSEX ms = {sizeof(ms)};
    GlobalMemoryStatusEx(&ms);
    printf("  GlobalMemoryStatusEx: %.1f/%.1f GB in uso, %.3f ms\n", (double)(ms.ullTotalPhys - ms.ullAvailPhys) / 1073741824.0,
           (double)ms.ullTotalPhys / 1073741824.0, qpcMs() - t);
    t = qpcMs();
    PMIB_IF_TABLE2 it = nullptr;
    ULONG64 in = 0, out = 0;
    int nIf = 0;
    if (GetIfTable2(&it) == NO_ERROR) {
        for (ULONG i = 0; i < it->NumEntries; i++) {
            auto& r = it->Table[i];
            if (r.InterfaceAndOperStatusFlags.HardwareInterface && r.OperStatus == IfOperStatusUp) {
                nIf++;
                in += r.InOctets;
                out += r.OutOctets;
            }
        }
        FreeMibTable(it);
    }
    printf("  GetIfTable2: %d schede fisiche attive, %.1f GB ricevuti, %.1f inviati dall'avvio, %.2f ms\n", nIf,
           (double)in / 1073741824.0, (double)out / 1073741824.0, qpcMs() - t);
    for (int d = 0; d < 4; d++) {
        wchar_t name[64];
        swprintf(name, 64, L"\\\\.\\PhysicalDrive%d", d);
        t = qpcMs();
        HANDLE h = CreateFileW(name, 0, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
        if (h == INVALID_HANDLE_VALUE) continue;
        DISK_PERFORMANCE dp = {};
        DWORD ret;
        BOOL ok = DeviceIoControl(h, IOCTL_DISK_PERFORMANCE, nullptr, 0, &dp, sizeof(dp), &ret, nullptr);
        DWORD err = ok ? 0 : GetLastError();
        CloseHandle(h);
        printf("  disco %d, IOCTL_DISK_PERFORMANCE senza diritti: %s (%lu), letti %.1f GB, %.3f ms\n", d, ok ? "sì" : "no", err,
               (double)dp.BytesRead.QuadPart / 1073741824.0, qpcMs() - t);
    }
    printf("  GPU per processo e totale: non misurata qui (D3DKMT o contatori PDH \"GPU Engine\"): da verificare in una fase dopo.\n");
}

// ---------------------------------------------------------------------------------------- aperti

static void rmWho(const wchar_t* path) {
    double t = qpcMs();
    DWORD sess;
    WCHAR key[CCH_RM_SESSION_KEY + 1] = {};
    if (RmStartSession(&sess, 0, key) != ERROR_SUCCESS) {
        printf("  RmStartSession non riuscita\n");
        return;
    }
    LPCWSTR files[] = {path};
    DWORD e = RmRegisterResources(sess, 1, files, 0, nullptr, 0, nullptr);
    UINT need = 0, have = 0;
    DWORD reasons = 0;
    std::vector<RM_PROCESS_INFO> info;
    if (e == ERROR_SUCCESS) {
        e = RmGetList(sess, &need, &have, nullptr, &reasons);
        if (e == ERROR_MORE_DATA) {
            info.resize(need);
            have = need;
            e = RmGetList(sess, &need, &have, info.data(), &reasons);
        }
    }
    RmEndSession(sess);
    printf("  Restart Manager su %ls: %u processi, esito %lu, %.1f ms\n", path, have, e, qpcMs() - t);
    for (UINT i = 0; i < have && i < 4; i++) printf("    %5lu  %ls\n", info[i].Process.dwProcessId, info[i].strAppName);
}

static void secAperti(const wchar_t* extra) {
    printf("\n== file aperti ==\n");
    // Chi tiene aperto un file: un file nostro tenuto aperto, una DLL che usano tutti, uno dato
    wchar_t tmp[MAX_PATH], file[MAX_PATH];
    GetTempPathW(MAX_PATH, tmp);
    GetTempFileNameW(tmp, L"zt", 0, file);
    HANDLE mine = CreateFileW(file, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_FLAG_DELETE_ON_CLOSE, nullptr);
    rmWho(file);
    rmWho(file);  // la seconda volta: il servizio del Restart Manager è già sveglio
    wchar_t k32[MAX_PATH];
    GetSystemDirectoryW(k32, MAX_PATH);
    wcscat_s(k32, L"\\kernel32.dll");
    rmWho(k32);
    if (extra) rmWho(extra);

    // I file aperti da un processo: l'elenco di tutti gli handle del sistema, poi per i processi
    // che si possono aprire con PROCESS_DUP_HANDLE una copia di ogni handle di tipo File
    double t = qpcMs();
    std::vector<BYTE> buf(8 << 20);
    NTSTATUS s;
    ULONG need = 0;
    while ((s = NtQSI(SysExtendedHandleInformation, buf.data(), (ULONG)buf.size(), &need)) == ST_LENGTH_MISMATCH)
        buf.resize(std::max<size_t>(need, buf.size() * 2));
    double tList = qpcMs() - t;
    if (s < 0) {
        printf("  SystemExtendedHandleInformation: errore 0x%08lX (%.1f ms)\n", (unsigned long)s, tList);
        if (mine != INVALID_HANDLE_VALUE) CloseHandle(mine);
        return;
    }
    auto* hi = (ZHANDLES*)buf.data();
    USHORT fileType = 0xFFFF;
    DWORD me = GetCurrentProcessId();
    for (ULONG_PTR i = 0; i < hi->NumberOfHandles; i++)
        if (hi->Handles[i].UniqueProcessId == me && hi->Handles[i].HandleValue == (ULONG_PTR)mine) fileType = hi->Handles[i].ObjectTypeIndex;
    int kernelAddr = 0;
    for (ULONG_PTR i = 0; i < hi->NumberOfHandles && i < 1000; i++)
        if (hi->Handles[i].Object) kernelAddr++;
    printf("  SystemExtendedHandleInformation: %zu handle in %.1f ms (buffer %zu MB); tipo File = %u; indirizzi del kernel visibili: %s\n",
           (size_t)hi->NumberOfHandles, tList, buf.size() >> 20, fileType, kernelAddr ? "sì" : "no");
    if (fileType == 0xFFFF) {
        if (mine != INVALID_HANDLE_VALUE) CloseHandle(mine);
        return;
    }
    t = qpcMs();
    std::unordered_map<ULONG_PTR, HANDLE> procs;
    int fileHandles = 0, dupOk = 0, disk = 0, named = 0, procOpen = 0, procDenied = 0;
    for (ULONG_PTR i = 0; i < hi->NumberOfHandles; i++) {
        ZHANDLE& h = hi->Handles[i];
        if (h.ObjectTypeIndex != fileType) continue;
        fileHandles++;
        auto it = procs.find(h.UniqueProcessId);
        if (it == procs.end()) {
            HANDLE p = OpenProcess(PROCESS_DUP_HANDLE, FALSE, (DWORD)h.UniqueProcessId);
            p ? procOpen++ : procDenied++;
            it = procs.emplace(h.UniqueProcessId, p).first;
        }
        if (!it->second) continue;
        HANDLE dup;
        if (!DuplicateHandle(it->second, (HANDLE)h.HandleValue, GetCurrentProcess(), &dup, 0, FALSE, DUPLICATE_SAME_ACCESS)) continue;
        dupOk++;
        // Solo i file su disco: GetFinalPathNameByHandle su una pipe può bloccarsi
        if (GetFileType(dup) == FILE_TYPE_DISK) {
            disk++;
            wchar_t p[1024];
            if (GetFinalPathNameByHandleW(dup, p, 1024, FILE_NAME_NORMALIZED)) named++;
        }
        CloseHandle(dup);
    }
    for (auto& p : procs)
        if (p.second) CloseHandle(p.second);
    printf("  handle di tipo File: %d; processi apribili per copiarli %d, negati %d\n", fileHandles, procOpen, procDenied);
    printf("  copiati %d, su disco %d, con il percorso %d, in %.1f ms\n", dupOk, disk, named, qpcMs() - t);
    if (mine != INVALID_HANDLE_VALUE) CloseHandle(mine);
}

// -------------------------------------------------------------------------------------- servizi

static void secServizi() {
    printf("\n== servizi ==\n");
    double t = qpcMs();
    SC_HANDLE scm = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_ENUMERATE_SERVICE);
    if (!scm) {
        printf("  OpenSCManager: errore %lu\n", GetLastError());
        return;
    }
    DWORD need = 0, count = 0, resume = 0;
    EnumServicesStatusExW(scm, SC_ENUM_PROCESS_INFO, SERVICE_WIN32, SERVICE_STATE_ALL, nullptr, 0, &need, &count, &resume, nullptr);
    std::vector<BYTE> buf(need + 4096);
    resume = 0;
    BOOL ok = EnumServicesStatusExW(scm, SC_ENUM_PROCESS_INFO, SERVICE_WIN32, SERVICE_STATE_ALL, buf.data(), (DWORD)buf.size(), &need,
                                    &count, &resume, nullptr);
    double tEnum = qpcMs() - t;
    auto* s = (ENUM_SERVICE_STATUS_PROCESSW*)buf.data();
    int running = 0;
    std::unordered_set<DWORD> hosts;
    for (DWORD i = 0; ok && i < count; i++)
        if (s[i].ServiceStatusProcess.dwCurrentState == SERVICE_RUNNING) {
            running++;
            hosts.insert(s[i].ServiceStatusProcess.dwProcessId);
        }
    printf("  EnumServicesStatusEx: %lu servizi, %d avviati in %zu processi, %.2f ms\n", count, running, hosts.size(), tEnum);
    // Solo il diritto di avviare e fermare: il servizio non si tocca
    SC_HANDLE sv = OpenServiceW(scm, L"Spooler", SERVICE_START | SERVICE_STOP);
    printf("  OpenService(Spooler, avvia e ferma) senza diritti: %s (%lu)\n", sv ? "sì" : "no", sv ? 0 : GetLastError());
    if (sv) CloseServiceHandle(sv);
    sv = OpenServiceW(scm, L"Spooler", SERVICE_QUERY_CONFIG | SERVICE_QUERY_STATUS);
    printf("  OpenService(Spooler, lettura): %s\n", sv ? "sì" : "no");
    if (sv) CloseServiceHandle(sv);
    CloseServiceHandle(scm);
}

// ----------------------------------------------------------------------------------------- avvio

static void secAvvio() {
    printf("\n== app di avvio (solo lettura) ==\n");
    struct K { HKEY root; const wchar_t* path; const char* name; };
    K keys[] = {
        {HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", "HKCU Run"},
        {HKEY_LOCAL_MACHINE, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", "HKLM Run"},
        {HKEY_LOCAL_MACHINE, L"Software\\WOW6432Node\\Microsoft\\Windows\\CurrentVersion\\Run", "HKLM Run (32 bit)"},
        {HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\StartupApproved\\Run", "HKCU StartupApproved"},
        {HKEY_LOCAL_MACHINE, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\StartupApproved\\Run", "HKLM StartupApproved"},
    };
    double t = qpcMs();
    for (auto& k : keys) {
        HKEY h;
        DWORD n = 0;
        if (RegOpenKeyExW(k.root, k.path, 0, KEY_READ, &h) == ERROR_SUCCESS) {
            RegQueryInfoKeyW(h, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &n, nullptr, nullptr, nullptr, nullptr);
            RegCloseKey(h);
        }
        // Aprire con il diritto di scrittura dice solo se si potrebbe: non si scrive niente
        LONG w = RegOpenKeyExW(k.root, k.path, 0, KEY_SET_VALUE, &h);
        if (w == ERROR_SUCCESS) RegCloseKey(h);
        printf("  %-22s %2lu voci · scrivibile senza diritti: %s\n", k.name, n, w == ERROR_SUCCESS ? "sì" : "no");
    }
    for (auto id : {FOLDERID_Startup, FOLDERID_CommonStartup}) {
        PWSTR p = nullptr;
        if (SHGetKnownFolderPath(id, 0, nullptr, &p) == S_OK) {
            std::wstring pat = std::wstring(p) + L"\\*";
            WIN32_FIND_DATAW fd;
            int n = 0;
            HANDLE f = FindFirstFileW(pat.c_str(), &fd);
            if (f != INVALID_HANDLE_VALUE) {
                do
                    if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && _wcsicmp(fd.cFileName, L"desktop.ini")) n++;
                while (FindNextFileW(f, &fd));
                FindClose(f);
            }
            printf("  cartella Esecuzione automatica %s: %d voci\n", id == FOLDERID_Startup ? "dell'utente" : "comune", n);
            CoTaskMemFree(p);
        }
    }
    printf("  tutto: %.2f ms\n", qpcMs() - t);
}

int wmain(int argc, wchar_t** argv) {
    HMODULE nt = GetModuleHandleW(L"ntdll.dll");
    NtQSI = (PFN_NtQSI)(void*)GetProcAddress(nt, "NtQuerySystemInformation");
    NtQIP = (PFN_NtQIP)(void*)GetProcAddress(nt, "NtQueryInformationProcess");
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    g_cpus = (int)GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);
    HANDLE tok;
    TOKEN_ELEVATION te = {};
    DWORD len;
    if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &tok)) {
        GetTokenInformation(tok, TokenElevation, &te, sizeof(te), &len);
        CloseHandle(tok);
    }
    printf("[z]t, fattibilità · processori logici %d · questo processo %s\n", g_cpus, te.TokenIsElevated ? "ELEVATO" : "senza diritti di amministratore");
    const wchar_t* sec = argc > 1 ? argv[1] : L"";
    const wchar_t* extra = argc > 2 ? argv[2] : nullptr;
    auto want = [&](const wchar_t* s) { return !*sec || !_wcsicmp(sec, s); };
    if (want(L"elenco")) secElenco();
    if (want(L"cpu")) secCpu();
    if (want(L"memoria")) secMemoria();
    if (want(L"percorsi")) secPercorsi();
    if (want(L"icone")) secIcone();
    if (want(L"accesso")) secAccesso();
    if (want(L"io")) secIo();
    if (want(L"sistema")) secSistema();
    if (want(L"aperti")) secAperti(extra);
    if (want(L"servizi")) secServizi();
    if (want(L"avvio")) secAvvio();
    return 0;
}
