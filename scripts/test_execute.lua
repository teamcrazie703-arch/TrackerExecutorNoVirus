-- Test script per Tracker Method
print("Tracker Method online")

if writefile then
    writefile("test.txt", "hello from tracker")
    print("readfile:", readfile("test.txt"))
end

if request then
    local r = request({ Url = "https://httpbin.org/get", Method = "GET" })
    print("request status:", r.StatusCode)
end
