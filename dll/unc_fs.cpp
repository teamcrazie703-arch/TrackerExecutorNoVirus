#include <Windows.h>
#include <filesystem>
#include <fstream>
#include <string>
#include <shlobj.h>
namespace fs = std::filesystem;
static std::wstring Root() {
    wchar_t b[MAX_PATH];
    SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, b);
    std::wstring r = std::wstring(b) + L"\\TrackerMethod\\workspace";
    fs::create_directories(r);
    return r;
}
static bool SafePath(const std::wstring& rel, std::wstring& out) {
    std::wstring r = rel;
    while (!r.empty() && (r[0] == L'/' || r[0] == L'\\')) r.erase(0, 1);
    if (r.rfind(L"workspace/", 0) == 0) r = r.substr(10);
    std::error_code ec;
    auto full = fs::weakly_canonical(fs::path(Root()) / r, ec);
    auto root = fs::weakly_canonical(fs::path(Root()), ec);
    if (ec) return false;
    if (full.wstring().rfind(root.wstring(), 0) != 0) return false;
    out = full.wstring(); return true;
}
extern "C" {
__declspec(dllexport) const char* Tracker_ReadFile(const char* path, int* outLen) {
    static std::string buf;
    std::wstring full;
    if (!SafePath(std::wstring(path, path + strlen(path)), full)) return nullptr;
    std::ifstream f(full, std::ios::binary);
    if (!f) return nullptr;
    buf.assign((std::istreambuf_iterator<char>(f)), {});
    if (outLen) *outLen = (int)buf.size();
    return buf.data();
}
__declspec(dllexport) bool Tracker_WriteFile(const char* path, const char* data, int len) {
    std::wstring full;
    if (!SafePath(std::wstring(path, path + strlen(path)), full)) return false;
    std::ofstream f(full, std::ios::binary);
    if (!f) return false; f.write(data, len); return f.good();
}
__declspec(dllexport) bool Tracker_AppendFile(const char* path, const char* data, int len) {
    std::wstring full;
    if (!SafePath(std::wstring(path, path + strlen(path)), full)) return false;
    std::ofstream f(full, std::ios::binary | std::ios::app);
    if (!f) return false; f.write(data, len); return f.good();
}
__declspec(dllexport) bool Tracker_IsFile(const char* path) {
    std::wstring full;
    return SafePath(std::wstring(path, path + strlen(path)), full) && fs::is_regular_file(full);
}
__declspec(dllexport) bool Tracker_IsFolder(const char* path) {
    std::wstring full;
    return SafePath(std::wstring(path, path + strlen(path)), full) && fs::is_directory(full);
}
__declspec(dllexport) bool Tracker_MakeFolder(const char* path) {
    std::wstring full;
    if (!SafePath(std::wstring(path, path + strlen(path)), full)) return false;
    std::error_code ec; fs::create_directories(full, ec); return !ec;
}
__declspec(dllexport) bool Tracker_DelFile(const char* path) {
    std::wstring full;
    if (!SafePath(std::wstring(path, path + strlen(path)), full)) return false;
    std::error_code ec; return fs::remove(full, ec);
}
__declspec(dllexport) bool Tracker_DelFolder(const char* path) {
    std::wstring full;
    if (!SafePath(std::wstring(path, path + strlen(path)), full)) return false;
    std::error_code ec; return fs::remove_all(full, ec) > 0;
}
__declspec(dllexport) const char* Tracker_ListFiles(const char* path) {
    static std::string out; out.clear();
    std::wstring full;
    if (!SafePath(std::wstring(path, path + strlen(path)), full)) return out.c_str();
    std::error_code ec;
    for (auto& e : fs::directory_iterator(full, ec))
        out += e.path().filename().string() + "\n";
    return out.c_str();
}
}
