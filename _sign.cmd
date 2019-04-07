"C:\Program Files (x86)\Windows Kits\8.1\bin\x64\signtool.exe" verify /pa /ds 0 /tw %1

if %errorlevel% neq 0 goto signIt

"C:\Program Files (x86)\Windows Kits\8.1\bin\x64\signtool.exe" verify /pa /ds 1 /tw %1

if %errorlevel% equ 0 goto alreadySigned

:signIt

"C:\Program Files (x86)\Windows Kits\8.1\bin\x64\signtool.exe" sign /a /s MY /n "CEZEO" /fd sha1 /t http://timestamp.verisign.com/scripts/timstamp.dll /v %1
"C:\Program Files (x86)\Windows Kits\8.1\bin\x64\signtool.exe" verify /pa /ds 0 /tw %1

if %errorlevel% neq 0 goto signIt

:signItSha256

"C:\Program Files (x86)\Windows Kits\8.1\bin\x64\signtool.exe" sign /as /a /s MY /n "CEZEO" /fd sha256 /tr http://sha256timestamp.ws.symantec.com/sha256/timestamp /v %1
"C:\Program Files (x86)\Windows Kits\8.1\bin\x64\signtool.exe" verify /pa /ds 1 /tw %1

if %errorlevel% neq 0 goto signItSha256

echo signed
exit /b

:signError
echo sign error
exit /b

:alreadySigned
echo already signed
exit /b 0
