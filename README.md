# BlackBox

[![Windows CI](https://github.com/KutSuki1337/BlackBox/actions/workflows/windows.yml/badge.svg)](https://github.com/KutSuki1337/BlackBox/actions/workflows/windows.yml)
[Builds](https://github.com/KutSuki1337/BlackBox/actions/workflows/windows.yml) · [Report a problem](https://github.com/KutSuki1337/BlackBox/issues/new/choose) · [Contribute](CONTRIBUTING.md)

A local Windows performance recorder. Look back at the last 30 minutes of system activity, compare four counters at a specific instant, and export a time window for analysis.

## Quick start

Download a Windows build from a completed Actions run. Extract the archive and launch BlackBox.exe on Windows 10 or 11. The x86 build targets 32-bit Windows. Prefer x64 on 64-bit systems. No service, driver, administrator privileges or account required by the app.

1. Recording starts at launch. Allow two samples for rate counters to warm up.
2. Select a metric card, then choose **1 min**, **5 min** or **30 min**. Hover over the chart to see all readings together.
3. Choose **Pause** to freeze the window or **Resume** to continue. Minimized windows keep collecting. Closing BlackBox stops collection.
4. **Export CSV** saves all four metrics from the displayed interval. The first column is Unix time in milliseconds. Empty values mean no valid reading. Graph labels use local time.

## What is measured

| Card | Unit | Source and interpretation |
| --- | --- | --- |
| CPU | % | Busy fraction from deltas of GetSystemTimes. On machines with more than 64 logical CPUs this can reflect a single processor group. |
| Memory | % | Physical memory in use from GlobalMemoryStatusEx. |
| Disk I/O | MiB/s | PhysicalDisk total bytes per second across reads and writes. |
| Network | MiB/s | Sum of Network Interface bytes per second in both directions. Virtual adapters can count the same traffic twice. |

Samples are taken roughly once a second on a separate thread. Very short spikes can be missed. Windows performance counter availability varies. Missing data is excluded from statistics and displayed as gaps. These counters describe system activity and do not identify a process or prove the cause of a slowdown.

## Local history

BlackBox stores timestamps and four aggregate values in %LOCALAPPDATA%\BlackBox\history.sqlite3 using the Windows SQLite library. It does not record screen contents, filenames, packet contents or keystrokes. There is no remote upload. The two builds share the same history. Run one instance at a time.

The application prunes rows older than 30 minutes during recording. While closed, existing files stay on disk. For a fresh start, close BlackBox and remove its history.sqlite3 file and any matching -wal and -shm sidecars. If the database cannot be opened, the footer indicates memory-only recording.

## Build and test

Install Git, CMake 3.24+, Visual Studio 2022 or newer with Desktop development with C++ and a Windows SDK containing WinSQLite3. CMake downloads a pinned Dear ImGui revision on the first configure.

~~~powershell
cmake -S . -B build64 -A x64
cmake --build build64 --config Release --parallel
ctest --test-dir build64 -C Release --output-on-failure
.\build64\Release\BlackBox.exe
~~~

For x86, use a separate build directory and -A Win32. Tests check the first rendered frame, counter calculations and live sampling, database retention, pausing and CSV encoding. Tests use an in-memory database.

## Project status

The first preview focuses on system-wide history. Per-process attribution, GPU metrics, ETW traces, crash dumps and a background service are outside this build.

Pull requests and application changes on main run the Windows build matrix. A matching version tag such as v0.1.0 publishes both tested archives with RELEASE.md and SHA256SUMS.txt. Manual runs only build and test branches.

## License

MIT. Win32 and Direct3D 11 integration adapted from the [Dear ImGui](https://github.com/ocornut/imgui) example under [its MIT license](IMGUI-LICENSE.txt).
