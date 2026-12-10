# AIMP Music Hub — native menu plugin (x64)

This is the first native AIMP integration layer for AIMP 5.40 x64. It adds an entry under AIMP's **Common Utilities** menu. Selecting it opens the local companion UI at `http://127.0.0.1:8765`.

The plugin does not contain the Yandex token and does not make network requests. Authentication and Yandex Music API calls remain in the local FastAPI service.

## Build requirements

- Windows 10/11 x64
- Visual Studio 2022 with **Desktop development with C++**
- CMake 3.20+
- Official AIMP SDK **v5.40** (headers are not included in this repository)

Download the SDK from the [official AIMP SDK page](https://aimp.ru/?cat=sdk&do=download&os=windows). Extract it and locate the `Sources/Cpp` folder containing `apiPlugin.h`.

## Build

Open PowerShell in the repository root and replace the SDK path below with the real extracted path:

```powershell
cmake -S native-plugin -B native-plugin/build -A x64 -DAIMP_SDK_DIR="C:/SDK/AIMP/Sources/Cpp"
cmake --build native-plugin/build --config Release
```

The output DLL is:

```
native-plugin/build/Release/AIMP-Music-Hub.dll
```

## Install

1. Close AIMP.
2. Create a folder in the AIMP plugins directory, for example `C:\Program Files\AIMP\Plugins\AIMP-Music-Hub\`.
3. Copy `AIMP-Music-Hub.dll` into that folder.
4. Start AIMP and enable **AIMP Music Hub** in its plugin manager if it is not enabled automatically.
5. Start the AIMP Music Hub local service, then use **Common Utilities → AIMP Music Hub — открыть**.

Do not copy the DLL into the AIMP folder until it has been built successfully for x64.

## Scope and status

This is a native menu integration, not yet a fully embedded browser panel. AIMP 5.40 exposes its plugin UI through the SDK; a dockable embedded panel requires a separate UI-frame implementation and must be validated against the exact SDK and installed AIMP build. This source is a first native integration target, not a precompiled or tested DLL.
