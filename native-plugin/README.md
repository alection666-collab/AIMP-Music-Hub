# Native AIMP plugin — planned integration point

The native x64 plugin is intentionally not compiled or represented as complete yet.

Required next steps:
1. Download the official AIMP SDK 5.40.
2. Inspect the exact SDK headers and sample plugins.
3. Create a Visual Studio x64 DLL project using those interfaces.
4. Implement plugin registration, UI integration, and IPC to http://127.0.0.1:8765.
5. Test against a copy of the user's Portable AIMP directory.

Do not copy an arbitrary DLL into AIMP's Plugins directory. The plugin must be built against the exact SDK version and architecture.
