#pragma once
static const char* kBootstrapLua = R"BOOT(
local ipc = rawget(getfenv(), "ipc") or function() return nil end
function readfile(p) local r=ipc("readfile",p); if not r then error("readfile failed") end return r end
function writefile(p,d) return ipc("writefile",p,tostring(d)) end
function appendfile(p,d) return ipc("appendfile",p,tostring(d)) end
function isfile(p) return ipc("isfile",p) end
function isfolder(p) return ipc("isfolder",p) end
function delfile(p) return ipc("delfile",p) end
function delfolder(p) return ipc("delfolder",p) end
function makefolder(p) return ipc("makefolder",p) end
function listfiles(p) local r=ipc("listfiles",p) or ""; local t={}; for l in r:gmatch("[^\n]+") do t[#t+1]=l end; return t end
function loadfile(p) return loadstring(readfile(p),p) end
local b64="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"
function base64encode(s) return ((s:gsub('.',function(x)local r,b='',x:byte();for i=8,1,-1 do r=r..(b%2^i-b%2^(i-1)>0 and '1' or '0')end;return r end)..'0000'):gsub('%d%d%d?%d?%d?%d?',function(x)if #x<6 then return '' end;local c=0;for i=1,6 do c=c+(x:sub(i,i)=='1' and 2^(6-i) or 0)end;return b64:sub(c+1,c+1)end)..({'','==','='})[#s%3+1]) end
function base64decode(s) s=s:gsub('[^'..b64..'=]','');return (s:gsub('.',function(x)if x=='=' then return '' end;local r,f='',(b64:find(x)-1);for i=6,1,-1 do r=r..(f%2^i-f%2^(i-1)>0 and '1' or '0')end;return r end):gsub('%d%d%d?%d?%d?%d?%d?%d?',function(x)if #x~=8 then return '' end;local c=0;for i=1,8 do c=c+(x:sub(i,i)=='1' and 2^(8-i) or 0)end;return string.char(c)end)) end
function identifyexecutor() return "Tracker Method","1.0.0" end
function request(o) local r=ipc("request",o.Url,o.Method or "GET") or "0\n";local st,b=r:match("^(%d+)\n(.*)$");return{Success=tonumber(st) and tonumber(st)<400,StatusCode=tonumber(st),Body=b or ""}end
function getgenv() return ipc("getgenv") end
function getrenv() return ipc("getrenv") end
function getreg()  return ipc("getreg") end
function getgc(t) return {} end
function filtergc(...) return {} end
function hookfunction(t,h) return ipc("hookfunction",t,h) end
function restorefunction(f) return ipc("restorefunction",f) end
function iscclosure(f) return ipc("iscclosure",f) end
function islclosure(f) return ipc("islclosure",f) end
function isexecutorclosure(f) return ipc("isexecutorclosure",f) end
function checkcaller() return ipc("checkcaller") end
function clonefunction(f) return ipc("clonefunction",f) end
function newcclosure(f) return f end
function getfunctionhash(f) return ipc("getfunctionhash",f) end
function getcallingscript() return nil end
function getrawmetatable(o) return ipc("getrawmetatable",o) end
function setrawmetatable(o,m) return ipc("setrawmetatable",o,m) end
function setreadonly(t,s) return ipc("setreadonly",t,s) end
function isreadonly(t) return ipc("isreadonly",t) end
function getnamecallmethod() return ipc("getnamecallmethod") end
function hookmetamethod(o,mm,h) return ipc("hookmetamethod",o,mm,h) end
function getscripts() return ipc("getscripts") end
function getrunningscripts() return ipc("getrunningscripts") end
function getloadedmodules() return ipc("getloadedmodules") end
function getscriptbytecode(s) return nil end
function getscriptclosure(s) return nil end
function getsenv(s) return nil end
function getscripthash(s) return nil end
function getthreadidentity() return ipc("getthreadidentity") end
function setthreadidentity(i) return ipc("setthreadidentity",i) end
function gethui() return ipc("gethui") end
function getinstances() return {} end
function getnilinstances() return {} end
function compareinstances(a,b) return ipc("compareinstances",a,b) end
function cloneref(o) return ipc("cloneref",o) end
function fireclickdetector(d, ...) return ipc("fireclickdetector",d) end
function fireproximityprompt(p, ...) return ipc("fireproximityprompt",p) end
function debug_getconstants(f) return ipc("debug_getconstants",f) end
function debug_getconstant(f,i) return ipc("debug_getconstant",f,i) end
function debug_setconstant(f,i,v) return ipc("debug_setconstant",f,i,v) end
function debug_getupvalues(f) return nil end
function debug_getupvalue(f,i) return nil end
function debug_setupvalue(f,i,v) return nil end
function debug_getprotos(f) return nil end
function debug_getproto(f,i) return nil end
function debug_getstack(l,i) return ipc("debug_getstack",l,i) end
function debug_setstack(l,i,v) return nil end
function debug_getinfo(...) return nil end
debug = debug or {}
debug.getconstants=debug_getconstants; debug.getconstant=debug_getconstant
debug.setconstant=debug_setconstant; debug.getupvalues=debug_getupvalues
debug.getupvalue=debug_getupvalue; debug.setupvalue=debug_setupvalue
debug.getprotos=debug_getprotos; debug.getproto=debug_getproto
debug.getstack=debug_getstack; debug.setstack=debug_setstack
debug.getinfo=debug_getinfo
)BOOT";
