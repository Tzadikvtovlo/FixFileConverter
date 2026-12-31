// File Converter - Windows 11 context menu (native IExplorerCommand handler).
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shlwapi.h>
#include <shobjidl.h>
#include <shlobj.h>
#include <xmllite.h>
#include <string>
#include <vector>
#include <set>
#include <new>

// {6B7C3E52-9D0A-4C1F-9E57-2A8F4D1B7C90}
static const CLSID CLSID_Menu = {0x6B7C3E52,0x9D0A,0x4C1F,{0x9E,0x57,0x2A,0x8F,0x4D,0x1B,0x7C,0x90}};
static LONG g_refs = 0;

struct Preset { std::wstring name; std::set<std::wstring> types; };

static std::wstring Lower(std::wstring s) { if (!s.empty()) CharLowerBuffW(&s[0], (DWORD)s.size()); return s; }

static std::wstring AppPath() {
    wchar_t buf[1024]; DWORD size = sizeof(buf);
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\FileConverter", L"Path", RRF_RT_REG_SZ, nullptr, buf, &size) != ERROR_SUCCESS) return L"";
    return PathFileExistsW(buf) ? buf : L"";
}

static std::wstring SettingsPath() {
    wchar_t local[MAX_PATH];
    DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", local, MAX_PATH);
    if (n > 0 && n < MAX_PATH) {
        std::wstring user = std::wstring(local) + L"\\FileConverter\\Settings.user.xml";
        if (PathFileExistsW(user.c_str())) return user;
    }
    std::wstring app = AppPath();
    size_t slash = app.find_last_of(L'\\');
    return slash == std::wstring::npos ? L"" : app.substr(0, slash + 1) + L"Settings.default.xml";
}

static std::vector<Preset> LoadPresets() {
    std::vector<Preset> out;
    IStream* stream = nullptr; IXmlReader* reader = nullptr;
    std::wstring path = SettingsPath();
    if (FAILED(SHCreateStreamOnFileEx(path.c_str(), STGM_READ | STGM_SHARE_DENY_NONE, 0, FALSE, nullptr, &stream))) return out;
    if (SUCCEEDED(CreateXmlReader(__uuidof(IXmlReader), (void**)&reader, nullptr)) && SUCCEEDED(reader->SetInput(stream))) {
        XmlNodeType type; bool inPreset = false, inType = false;
        while (reader->Read(&type) == S_OK) {
            LPCWSTR text = L"";
            if (type == XmlNodeType_Element) {
                reader->GetLocalName(&text, nullptr);
                bool empty = reader->IsEmptyElement();
                if (!wcscmp(text, L"ConversionPreset")) {
                    Preset p;
                    if (reader->MoveToAttributeByName(L"Name", nullptr) == S_OK) { LPCWSTR v = L""; reader->GetValue(&v, nullptr); p.name = v; }
                    inPreset = !p.name.empty() && !empty;
                    if (inPreset) out.push_back(p);
                } else inType = inPreset && !empty && !wcscmp(text, L"InputTypes");
            } else if (type == XmlNodeType_Text && inType) {
                reader->GetValue(&text, nullptr);
                out.back().types.insert(Lower(text));
            } else if (type == XmlNodeType_EndElement) {
                reader->GetLocalName(&text, nullptr);
                if (!wcscmp(text, L"ConversionPreset")) inPreset = false;
                inType = false;
            }
        }
    }
    if (reader) reader->Release();
    stream->Release();
    return out;
}

static std::vector<std::wstring> Paths(IShellItemArray* items) {
    std::vector<std::wstring> out;
    DWORD count = 0;
    if (!items || FAILED(items->GetCount(&count))) return out;
    for (DWORD i = 0; i < count; i++) {
        IShellItem* item = nullptr; PWSTR path = nullptr;
        if (FAILED(items->GetItemAt(i, &item))) continue;
        if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))) { out.push_back(path); CoTaskMemFree(path); }
        item->Release();
    }
    return out;
}

static std::set<std::wstring> Extensions(IShellItemArray* items) {
    std::set<std::wstring> out;
    for (auto& p : Paths(items)) {
        LPCWSTR ext = PathFindExtensionW(p.c_str());
        out.insert(*ext ? Lower(ext + 1) : L"");
    }
    return out;
}

static bool Fits(const Preset& p, const std::set<std::wstring>& exts) {
    for (auto& e : exts) if (!p.types.count(e)) return false;
    return !exts.empty();
}

static void Run(const std::wstring& args) {
    std::wstring app = AppPath();
    if (app.empty()) { MessageBoxW(nullptr, L"File Converter לא נמצא", L"File Converter", MB_ICONWARNING); return; }
    std::wstring cmd = L"\"" + app + L"\" " + args;
    std::vector<wchar_t> buf(cmd.begin(), cmd.end()); buf.push_back(0);
    STARTUPINFOW si = { sizeof(si) }; PROCESS_INFORMATION pi = {};
    if (CreateProcessW(app.c_str(), buf.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
        AllowSetForegroundWindow(pi.dwProcessId);
        CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
    }
}

// Long selections go through a list file, the same way File Converter's own extension does it.
static void Convert(const std::wstring& preset, const std::vector<std::wstring>& files) {
    std::wstring head = L"--conversion-preset \"" + preset + L"\"", args = head;
    for (auto& f : files) args += L" \"" + f + L"\"";
    if (args.size() >= 8000) {
        wchar_t dir[MAX_PATH], list[MAX_PATH];
        if (!GetTempPathW(MAX_PATH, dir) || !GetTempFileNameW(dir, L"fcm", 0, list)) return;
        std::string utf8;
        for (auto& f : files) {
            int n = WideCharToMultiByte(CP_UTF8, 0, f.c_str(), (int)f.size(), nullptr, 0, nullptr, nullptr);
            std::string line(n, 0);
            WideCharToMultiByte(CP_UTF8, 0, f.c_str(), (int)f.size(), &line[0], n, nullptr, nullptr);
            utf8 += line + "\r\n";
        }
        HANDLE h = CreateFileW(list, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (h == INVALID_HANDLE_VALUE) return;
        DWORD written; WriteFile(h, utf8.data(), (DWORD)utf8.size(), &written, nullptr); CloseHandle(h);
        args = head + L" --input-files \"" + list + L"\"";
    }
    Run(args);
}

// One object serves as the root entry, and as each entry in its submenu.
class Command : public IExplorerCommand {
    LONG ref = 1;
    bool root, settings;
    Preset preset;
    std::set<std::wstring> selection;
public:
    Command(bool isRoot, bool isSettings, const Preset& p = Preset(), const std::set<std::wstring>& sel = std::set<std::wstring>())
        : root(isRoot), settings(isSettings), preset(p), selection(sel) { InterlockedIncrement(&g_refs); }
    virtual ~Command() { InterlockedDecrement(&g_refs); }

    IFACEMETHODIMP QueryInterface(REFIID riid, void** ppv) {
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IExplorerCommand)) { *ppv = static_cast<IExplorerCommand*>(this); AddRef(); return S_OK; }
        *ppv = nullptr; return E_NOINTERFACE;
    }
    IFACEMETHODIMP_(ULONG) AddRef() { return InterlockedIncrement(&ref); }
    IFACEMETHODIMP_(ULONG) Release() { LONG n = InterlockedDecrement(&ref); if (!n) delete this; return n; }

    IFACEMETHODIMP GetTitle(IShellItemArray*, LPWSTR* title) {
        std::wstring t = root ? L"File Converter" : settings ? L"הגדרות..." : preset.name;
        if (!root) for (size_t i = 0; (i = t.find(L'/', i)) != std::wstring::npos; i += 3) t.replace(i, 1, L" - ");
        return SHStrDupW(t.c_str(), title);
    }
    IFACEMETHODIMP GetIcon(IShellItemArray*, LPWSTR* icon) {
        std::wstring app = AppPath();
        if (!root || app.empty()) { *icon = nullptr; return E_NOTIMPL; }
        return SHStrDupW((app + L",0").c_str(), icon);
    }
    IFACEMETHODIMP GetToolTip(IShellItemArray*, LPWSTR* tip) { *tip = nullptr; return E_NOTIMPL; }
    IFACEMETHODIMP GetCanonicalName(GUID* guid) { *guid = GUID_NULL; return S_OK; }
    IFACEMETHODIMP GetState(IShellItemArray* items, BOOL, EXPCMDSTATE* state) {
        *state = ECS_ENABLED;
        if (settings || !items) return S_OK;
        std::set<std::wstring> exts = Extensions(items);
        if (root) {
            selection = exts;
            *state = ECS_HIDDEN;
            for (auto& p : LoadPresets()) if (Fits(p, exts)) { *state = ECS_ENABLED; break; }
        } else if (!Fits(preset, exts)) *state = ECS_HIDDEN;
        return S_OK;
    }
    IFACEMETHODIMP Invoke(IShellItemArray* items, IBindCtx*) {
        if (settings) Run(L"--settings");
        else if (!root) { auto files = Paths(items); if (!files.empty()) Convert(preset.name, files); }
        return S_OK;
    }
    IFACEMETHODIMP GetFlags(EXPCMDFLAGS* flags) {
        *flags = root ? ECF_HASSUBCOMMANDS : settings ? ECF_SEPARATORBEFORE : ECF_DEFAULT;
        return S_OK;
    }
    IFACEMETHODIMP EnumSubCommands(IEnumExplorerCommand** out);
};

class Enum : public IEnumExplorerCommand {
    LONG ref = 1;
    std::vector<IExplorerCommand*> items;
    size_t pos = 0;
public:
    Enum(const std::vector<IExplorerCommand*>& v) : items(v) { for (auto c : items) c->AddRef(); InterlockedIncrement(&g_refs); }
    virtual ~Enum() { for (auto c : items) c->Release(); InterlockedDecrement(&g_refs); }
    IFACEMETHODIMP QueryInterface(REFIID riid, void** ppv) {
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IEnumExplorerCommand)) { *ppv = static_cast<IEnumExplorerCommand*>(this); AddRef(); return S_OK; }
        *ppv = nullptr; return E_NOINTERFACE;
    }
    IFACEMETHODIMP_(ULONG) AddRef() { return InterlockedIncrement(&ref); }
    IFACEMETHODIMP_(ULONG) Release() { LONG n = InterlockedDecrement(&ref); if (!n) delete this; return n; }
    IFACEMETHODIMP Next(ULONG n, IExplorerCommand** out, ULONG* fetched) {
        ULONG i = 0;
        for (; i < n && pos < items.size(); i++, pos++) { out[i] = items[pos]; out[i]->AddRef(); }
        if (fetched) *fetched = i;
        return i == n ? S_OK : S_FALSE;
    }
    IFACEMETHODIMP Skip(ULONG n) { pos += n; return pos <= items.size() ? S_OK : S_FALSE; }
    IFACEMETHODIMP Reset() { pos = 0; return S_OK; }
    IFACEMETHODIMP Clone(IEnumExplorerCommand** out) { *out = nullptr; return E_NOTIMPL; }
};

IFACEMETHODIMP Command::EnumSubCommands(IEnumExplorerCommand** out) {
    *out = nullptr;
    if (!root) return E_NOTIMPL;
    std::vector<IExplorerCommand*> list;
    for (auto& p : LoadPresets()) if (selection.empty() || Fits(p, selection)) list.push_back(new Command(false, false, p));
    list.push_back(new Command(false, true));
    *out = new Enum(list);
    for (auto c : list) c->Release();
    return S_OK;
}

class Factory : public IClassFactory {
public:
    IFACEMETHODIMP QueryInterface(REFIID riid, void** ppv) {
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IClassFactory)) { *ppv = static_cast<IClassFactory*>(this); return S_OK; }
        *ppv = nullptr; return E_NOINTERFACE;
    }
    IFACEMETHODIMP_(ULONG) AddRef() { return 2; }
    IFACEMETHODIMP_(ULONG) Release() { return 1; }
    IFACEMETHODIMP CreateInstance(IUnknown* outer, REFIID riid, void** ppv) {
        if (outer) return CLASS_E_NOAGGREGATION;
        Command* c = new (std::nothrow) Command(true, false);
        if (!c) return E_OUTOFMEMORY;
        HRESULT hr = c->QueryInterface(riid, ppv); c->Release(); return hr;
    }
    IFACEMETHODIMP LockServer(BOOL lock) { lock ? InterlockedIncrement(&g_refs) : InterlockedDecrement(&g_refs); return S_OK; }
};

extern "C" HRESULT WINAPI DllGetClassObject(REFCLSID clsid, REFIID riid, void** ppv) {
    static Factory factory;
    if (clsid != CLSID_Menu) return CLASS_E_CLASSNOTAVAILABLE;
    return factory.QueryInterface(riid, ppv);
}
extern "C" HRESULT WINAPI DllCanUnloadNow() { return g_refs ? S_FALSE : S_OK; }
