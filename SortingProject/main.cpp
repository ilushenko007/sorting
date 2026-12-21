#include "MainWindow.h"

#include <FL/Fl.H>

#include <windows.h>

#include <filesystem>
#include <string>

using namespace std;

// Ищем материалы рядом с исполняемым файлом, независимо от папки запуска.
filesystem::path executableFolder()
{
    wstring path(32768, L'\0');
    const DWORD length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
    if (length == 0 || length == path.size()) {
        return filesystem::current_path();
    }
    path.resize(length);
    return filesystem::path(path).parent_path();
}

filesystem::path quizResultsPath()
{
    wstring folder(32768, L'\0');
    const DWORD length = GetEnvironmentVariableW(L"LOCALAPPDATA", folder.data(), static_cast<DWORD>(folder.size()));
    if (length == 0 || length >= folder.size()) {
        return {};
    }
    folder.resize(length);
    return filesystem::path(folder) / "SortingProject" / "results.tsv";
}

int main(int argc, char** argv)
{
    MainWindow window(executableFolder() / "theory", quizResultsPath());
    window.show(argc, argv);
    window.showWelcome();
    return Fl::run();
}
