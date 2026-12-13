# BackUpTime

BackUpTime is a native Windows desktop application for automating file backups and folder synchronization. A schedule combines one or more triggers with a sequence of actions. Use it to copy files to another folder or drive, mirror folders, or create `.7z` archives.

## Using BackUpTime

1. Run `BackUp.exe` and create a schedule on the **Schedules** tab.
2. Add a trigger, such as a time or the arrival of a removable drive.
3. Add actions in the order you want them to run. For a backup, choose **Copy** or a **7-Zip** archive action and configure the source, destination, and filters. Other actions can synchronize or delete files, launch programs, show messages, play sounds, pause, or perform power operations.
4. Enable the schedule. Use **Run Now** to test it, **Active Jobs** to see the current action or stop a run, and **Messages** to check the outcome.

Use a test destination when setting up synchronization. The optional deletion of items found only in the target makes the target a mirror; leave it off if you want to keep those files. Copy, sync, and archive actions can optionally respect the source folder’s `.gitignore` rules.

BackUpTime runs as a desktop application. Leave it running, optionally minimized to the system tray, for triggers to be processed. Stopping an active job prevents later actions from starting; an operation already underway may need to reach a safe stopping point first.

## Building from source

Install **Visual Studio 2022** with **Desktop development with C++**, the **MSVC v143 x64/x86 build tools**, **C++ MFC for v143 x64/x86**, and a **Windows SDK**. Install **Test Adapter for Google Test** if you plan to build the entire solution or run the tests.

Open [`BackUp.sln`](BackUp.sln), select **Release | x64** (or **Debug | x64**), and build the `BackUp` project. From a Visual Studio Developer PowerShell, the equivalent command is:

```powershell
msbuild .\BackUp.vcxproj /m /p:Configuration=Release /p:Platform=x64
```

Run `.\x64\Release\BackUp.exe`. The build copies the bundled `7z.dll`, the `Languages` directory, and third-party notices into the output directory. Keep them with the executable when moving the build. A separate 7-Zip installation is not required. If the bundled runtime is missing, [`scripts/restore-7zip.ps1`](scripts/restore-7zip.ps1) restores it from the pinned official release.

## Tests and translations

From the repository root, build and run the test suite:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\run_tests.ps1 -Configuration Release
```

English and Russian translations live in [`languages/`](languages/). Edit the source files there and preserve UTF-16 LE encoding with a BOM and CRLF line endings.

## License

BackUpTime is licensed under the [MIT License](LICENSE). Bundled 7-Zip components retain the terms documented in the [7-Zip notices](7zip/NOTICE.txt).
