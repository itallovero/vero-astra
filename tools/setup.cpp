// Per-user installer. Resources are produced from the same release directory as the ZIP.
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <filesystem>
#include <fstream>
#include <string>
#include "resources.inc"
namespace fs = std::filesystem;
bool shortcut(fs::path path, fs::path link) {
    IShellLinkW *shell = nullptr;
    IPersistFile *file = nullptr;
    if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_IShellLinkW,
                                (void **)&shell)))
        return false;
    shell->SetPath(path.c_str());
    shell->SetWorkingDirectory(path.parent_path().c_str());
    bool ok = false;
    if (SUCCEEDED(shell->QueryInterface(IID_IPersistFile, (void **)&file))) {
        ok = SUCCEEDED(file->Save(link.c_str(), TRUE));
        file->Release();
    }
    shell->Release();
    return ok;
}
int WINAPI WinMain(HINSTANCE module, HINSTANCE, LPSTR args, int) {
    wchar_t home[MAX_PATH], menu[MAX_PATH];
    bool silent = std::string(args) == "/S";
    if (FAILED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, home)) ||
        FAILED(SHGetFolderPathW(nullptr, CSIDL_PROGRAMS, nullptr, 0, menu)))
        return 2;
    auto dir = fs::path(home) / L"Programs" / L"VERO CITY";
    if (!silent && MessageBoxW(nullptr,
                               (std::wstring(L"Instalar VERO CITY 1.2.0 em\n") + dir.wstring() +
                                L"\ne criar um atalho no menu Iniciar?")
                                   .c_str(),
                               L"VERO CITY   /   Windows x64", MB_YESNO | MB_ICONQUESTION) != IDYES)
        return 0;
    try {
        fs::create_directories(dir / L"licenses");
        for (auto &entry : files) {
            auto res = FindResourceW(module, MAKEINTRESOURCEW(entry.id), RT_RCDATA);
            if (!res)
                throw 1;
            auto bytes = (const char *)LockResource(LoadResource(module, res));
            if (!bytes)
                throw 1;
            std::ofstream target(dir / entry.path, std::ios::binary);
            target.write(bytes, SizeofResource(module, res));
            target.close();
            if (!target)
                throw 1;
        }
        CoInitialize(nullptr);
        bool linked = shortcut(dir / L"VERO-CITY.exe", fs::path(menu) / L"VERO CITY.lnk");
        CoUninitialize();
        if (!silent)
            MessageBoxW(nullptr,
                        (std::wstring(linked ? L"Jogo instalado. Abra pelo menu Iniciar ou em\n"
                                             : L"Jogo instalado. Abra em\n") +
                         dir.wstring())
                            .c_str(),
                        L"VERO CITY", MB_OK | MB_ICONINFORMATION);
        return 0;
    } catch (...) {
        if (!silent)
            MessageBoxW(nullptr, L"Falha de instalação. Feche o jogo e confira o espaço e o acesso à pasta.",
                        L"VERO CITY", MB_OK | MB_ICONERROR);
        return 1;
    }
}
