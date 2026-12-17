#include <Windows.h>
#include <winhttp.h>
#include <string>
#pragma comment(lib, "winhttp.lib")
extern "C" __declspec(dllexport) const char* Tracker_Request(
    const wchar_t* url, const wchar_t* method,
    const char* body, int bodyLen, const wchar_t* headers, int* outStatus)
{
    static std::string resp; resp.clear();
    URL_COMPONENTS uc{ sizeof(uc) };
    wchar_t host[256]{}, path[2048]{};
    uc.lpszHostName = host; uc.dwHostNameLength = 256;
    uc.lpszUrlPath = path;  uc.dwUrlPathLength = 2048;
    if (!WinHttpCrackUrl(url, 0, 0, &uc)) return nullptr;
    HINTERNET hs = WinHttpOpen(L"TrackerMethod/1.0", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
        WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    HINTERNET hc = WinHttpConnect(hs, host, uc.nPort, 0);
    HINTERNET hr = WinHttpOpenRequest(hc, method, path, nullptr, WINHTTP_NO_REFERER,
        WINHTTP_DEFAULT_ACCEPT_TYPES, uc.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0);
    WinHttpSendRequest(hr, headers, (DWORD)wcslen(headers), (LPVOID)body, bodyLen, bodyLen, 0);
    WinHttpReceiveResponse(hr, nullptr);
    DWORD st = 0, sz = sizeof(st);
    WinHttpQueryHeaders(hr, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
        nullptr, &st, &sz, nullptr);
    if (outStatus) *outStatus = (int)st;
    DWORD avail = 0;
    while (WinHttpQueryDataAvailable(hr, &avail) && avail) {
        std::string c(avail, '\0'); DWORD rd = 0;
        WinHttpReadData(hr, c.data(), avail, &rd);
        resp.append(c.data(), rd);
    }
    WinHttpCloseHandle(hr); WinHttpCloseHandle(hc); WinHttpCloseHandle(hs);
    return resp.data();
}
