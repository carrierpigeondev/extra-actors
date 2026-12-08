// uses Windows library and therefore needs an appropriate compiler
//
// I am using mingw64-gcc for my Fedora Linux development (see the
// buildall.bash file in the parent directory of this project).

#include <windows.h>
#include <shellapi.h>
#include <shobjidl.h>

#include <cstdio>
#include <cwchar>
#include <fcntl.h>
#include <io.h>

/// according to API spec:
///   - argv[0] : program name
///   - argv[1] : "link"
///   - argv[2] : Output Scrypt Path
///   - argv[3] : Output Symlink Path
int main()
{
    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);

    if (argv == nullptr)
        return 1;

    if (argc == 2 && wcscmp(argv[1], L"broadcast") == 0)
    {
        _setmode(_fileno(stdout), _O_BINARY);

        printf("link\n");
        LocalFree(argv);
        return 0;
    }

    if (argc != 4 || wcscmp(argv[1], L"link") != 0)
    {
        fprintf(stderr, "Invalid role or arguments.\n");
        LocalFree(argv);
        return 1;
    }

    HRESULT hr = CoInitialize(nullptr);

    if (FAILED(hr))
    {
        fprintf(stderr, "COM initialization failed.\n");
        LocalFree(argv);
        return 1;
    }

    IShellLinkW* link = nullptr;
    IPersistFile* file = nullptr;

    hr = CoCreateInstance(
        CLSID_ShellLink,
        nullptr,
        CLSCTX_INPROC_SERVER,
        IID_PPV_ARGS(&link)
    );

    if (SUCCEEDED(hr))
        hr = link->SetPath(argv[2]);

    if (SUCCEEDED(hr))
        hr = link->QueryInterface(IID_PPV_ARGS(&file));

    if (SUCCEEDED(hr))
        hr = file->Save(argv[3], TRUE);

    if (file != nullptr)
        file->Release();

    if (link != nullptr)
        link->Release();

    CoUninitialize();
    LocalFree(argv);

    if (FAILED(hr))
    {
        fprintf(
            stderr,
            "Shortcut creation failed: HRESULT 0x%08lX\n",
            static_cast<unsigned long>(hr)
        );

        return 1;
    }

    return 0;
}
