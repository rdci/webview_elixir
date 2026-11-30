
set _cmd=C:\msys64\msys2_shell.cmd -defterm -no-start -ucrt64 -here -c

if "%ROOT_DIR%" == "" (
	for /f "delims=" %%A in ('elixir.bat -e "IO.puts Path.join([:code.root_dir(), \"usr\", \"include\"])"') do set ROOT_DIR=%%A
)

if "%1" == "" (
	echo "usage: compile.bat [build | clean]"

) else if "%1" == "build" (

%_cmd% 'g++ 2>&1 -O3 -shared -static c_src/include/webview.cc -DWEBVIEW_BUILD_SHARED -Ic_src/include -ladvapi32 -lole32 -lshell32 -lshlwapi -luser32 -lversion -o priv/webview.dll'
%_cmd% 'gcc 2>&1 -O3 -shared c_src/webview_nif.c -Ic_src/include -I"%ROOT_DIR%" -Ic_src/include/* -L./priv -lwebview -o priv/webview_nif.dll'

) else if "%1" == "clean" (
	del priv\webview*.dll
)

