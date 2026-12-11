# AIMP Music Hub — embedded options frame (x64)

This branch adds an AIMP Music Hub page to AIMP's Options dialog using IAIMPOptionsDialogFrame. The page hosts the local web UI in Microsoft Edge WebView2 at http://127.0.0.1:8765.

The Common Utilities menu entry is retained. It first asks AIMP to show the embedded page; if that is unavailable, it opens the default browser as a fallback.

## Automatic local server startup

The plugin can start the existing FastAPI service silently when AIMP loads. It uses the project's existing virtual environment and does not read or modify the `.env` file.

Create `%LOCALAPPDATA%\\AIMP-Music-Hub\\server.ini` with the actual paths on the PC:

```ini
[Server]
ProjectPath=C:\\path\\to\\AIMP-Music-Hub
PythonExe=C:\\path\\to\\AIMP-Music-Hub\\.venv\\Scripts\\python.exe
```

The plugin checks `http://127.0.0.1:8765/api/health` first. If the service is already responding, it does not start another copy. If the plugin starts the process, it stops that process when AIMP unloads the plugin. A server started manually is left running.

## Requirements
- Windows 10/11 x64 and AIMP 5.40 x64
- Visual Studio 2022 with Desktop development with C++
- CMake 3.20+
- AIMP SDK v5.40, Sources/Cpp
- Microsoft Edge WebView2 Runtime
- Microsoft.Web.WebView2 NuGet package (native C++ SDK files)

## Download WebView2 SDK package

Download the stable package from https://www.nuget.org/packages/Microsoft.Web.WebView2/. This branch was prepared against version 1.0.4370.26.

From the repository root, run in PowerShell:

    $PackageVersion = '1.0.4370.26'
    $PackageRoot = Join-Path $PWD 'native-plugin\packages'
    $PackageDir = Join-Path $PackageRoot "Microsoft.Web.WebView2.$PackageVersion"
    $Nupkg = Join-Path $PackageRoot "Microsoft.Web.WebView2.$PackageVersion.nupkg"
    New-Item -ItemType Directory -Force -Path $PackageRoot | Out-Null
    Invoke-WebRequest -Uri "https://api.nuget.org/v3-flatcontainer/microsoft.web.webview2/$PackageVersion/microsoft.web.webview2.$PackageVersion.nupkg" -OutFile $Nupkg
    New-Item -ItemType Directory -Force -Path $PackageDir | Out-Null
    Expand-Archive -LiteralPath $Nupkg -DestinationPath $PackageDir -Force
    Test-Path (Join-Path $PackageDir 'build\native\include\WebView2.h')
    Test-Path (Join-Path $PackageDir 'build\native\x64\WebView2LoaderStatic.lib')

Both Test-Path commands should return True.

## Configure and build

Use the actual AIMP SDK path on this PC. From the repository root:

    $WebView2 = (Resolve-Path 'native-plugin/packages/Microsoft.Web.WebView2.1.0.4370.26').Path
    cmake -S native-plugin -B native-plugin/build-vs2022 -G 'Visual Studio 17 2022' -A x64 -DAIMP_SDK_DIR='C:/path/to/aimp_sdk_540/Sources/Cpp' -DWEBVIEW2_SDK_DIR="$($WebView2 -replace '\\','/')"
    cmake --build native-plugin/build-vs2022 --config Release

Output: native-plugin\build-vs2022\Release\AIMP-Music-Hub.dll

## Install and test
1. Close AIMP.
2. Back up the currently working AIMP-Music-Hub.dll.
3. Copy the newly built DLL into C:\Program Files\AIMP\Plugins\AIMP-Music-Hub\.
4. Start AIMP and confirm the plugin is enabled.
5. Start the local FastAPI service at http://127.0.0.1:8765.
6. Use Common Utilities → AIMP Music Hub — открыть. The plugin requests AIMP to show its embedded options page; if that fails, it opens the browser fallback.
7. The page is also available as AIMP Music Hub in AIMP's Options dialog.

Log file: %TEMP%\AIMP-Music-Hub-plugin.log

## Scope and validation

This is an embedded page in AIMP's Options dialog, not a persistent dockable panel in the main player window. The source has been committed for local compilation and validation; it has not yet been compiled or tested on the target PC. Keep the existing DLL backup until the new build is verified.
