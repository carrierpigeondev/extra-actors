// uses Windows library and therefore needs an appropriate compiler
//
// I am using mingw64-gcc for my Fedora Linux development (see the
// buildall.bash file in the parent directory of this project).

#define _WIN32_WINNT 0x0600

#include <windows.h>
#include <shellapi.h>

#include <cstdio>
#include <cwchar>
#include <fcntl.h>
#include <io.h>
#include <vector>

#ifndef SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE
#define SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE 0x2
#endif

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

    // Determine the required absolute path buffer size.
    DWORD required = GetFullPathNameW(
        argv[2],
        0,
        nullptr,
        nullptr
    );

    if (required == 0)
    {
        fprintf(
            stderr,
            "Path resolution failed: Windows error %lu\n",
            GetLastError()
        );

        LocalFree(argv);
        return 1;
    }

    std::vector<wchar_t> target(required);

    DWORD written = GetFullPathNameW(
        argv[2],
        required,
        target.data(),
        nullptr
    );

    if (written == 0 || written >= required)
    {
        fprintf(stderr, "Path resolution failed.\n");
        LocalFree(argv);
        return 1;
    }

    // Attempt to create a symbolic link without elevation.
    BOOL success = CreateSymbolicLinkW(
        argv[3],
        target.data(),
        SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE
    );

    // Retry without the flag for older Windows versions.
    if (!success && GetLastError() == ERROR_INVALID_PARAMETER)
    {
        success = CreateSymbolicLinkW(
            argv[3],
            target.data(),
            0
        );
    }

    if (success)
    {
        LocalFree(argv);
        return 0;
    }

    DWORD symlink_error = GetLastError();

    // Fall back to a hard link if privileges are unavailable.
    if (symlink_error == ERROR_PRIVILEGE_NOT_HELD ||
        symlink_error == ERROR_ACCESS_DENIED)
    {
        success = CreateHardLinkW(
            argv[3],
            target.data(),
            nullptr
        );

        if (success)
        {
            LocalFree(argv);
            return 0;
        }

        fprintf(
            stderr,
            "Hard link creation failed: Windows error %lu\n",
            GetLastError()
        );
    }

    fprintf(
        stderr,
        "Symbolic link creation failed: Windows error %lu\n",
        symlink_error
    );

    LocalFree(argv);
    return 1;
}
