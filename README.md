# BlackBox

[![Windows CI](https://github.com/KutSuki1337/BlackBox/actions/workflows/windows.yml/badge.svg)](https://github.com/KutSuki1337/BlackBox/actions/workflows/windows.yml)
[Download](https://github.com/KutSuki1337/BlackBox/releases/latest) | [Report an issue](https://github.com/KutSuki1337/BlackBox/issues/new/choose) | [Contribute](CONTRIBUTING.md)

BlackBox records the last 30 minutes of Windows performance data locally. Use it to compare a freeze or slow frame with changes in resource use.

## First recording

Extract the x64 archive on 64-bit Windows 10 or 11, or x86 on 32-bit Windows 10. Run BlackBox.exe. Leave it running while reproducing a slowdown. Allow two samples for rate counters to warm up.

1. Pause the personal recording. Use Overview to inspect CPU, memory, disk and network activity around the slowdown.
2. Check Hardware for the busiest GPU engine, dedicated video memory, GPU temperature and CPU, GPU and memory clocks. Driver support varies. Missing readings appear as dashes.
3. Review Incidents for sustained threshold crossings. Adjust the limits in Settings and save them for future sessions.
4. In Failures, hover over a timestamp to compare a Windows crash or hang event with nearby samples. The log covers up to 200 events in seven days. Event times may lag the actual failure.
5. Export the selected time window as CSV or save a standalone HTML report of the loaded history with trends and incidents.

## Live diagnostics

Processes shows the latest CPU, working set, I/O, thread and handle counts. Filter by name and sort by column. Access to some processes is limited by Windows.

Latency tracks DPC and interrupt load and disk transfer latency. Start a live DXGI ETW session with tracing privileges or open an ETL containing DXGI Present events. Paired events measure time spent in Present. DPC and interrupt percentages measure CPU time.

Gaming analyzes Present intervals by process and swap chain. Select a stream to inspect FPS, p99 frame time and slow frames. You can also import PresentMon CSV with MsBetweenPresents or FrameTime (up to 32 MiB). Analysis retains up to 1,800 intervals per stream for up to 64 streams. Presentation cadence can differ from on-screen refresh.

## Storage and optional background recording

Personal history uses %LOCALAPPDATA%\BlackBox\history.sqlite3. The recorder samples aggregate metrics roughly once a second. Process lists and frame traces stay out of the history database.

For recording across sign-outs, open elevated PowerShell in the extracted directory and run `.\Service.ps1 Install`. The automatic BlackBoxRecorder service runs as LocalService and stores aggregate samples in %ProgramData%\BlackBoxRecorder\system.sqlite3. Select Service snapshot to load a read-only copy of recent readings. Pausing the desktop recorder leaves the service running.

Run `.\Service.ps1 Remove` from elevated PowerShell to unregister the service. Existing history is retained.

## Build and test

Use Visual Studio 2022 with Desktop development with C++, a recent Windows SDK, Git and CMake 3.24 or newer. CMake fetches a pinned Dear ImGui revision.

~~~powershell
cmake -S . -B build64 -A x64
cmake --build build64 --config Release --parallel
ctest --test-dir build64 -C Release --output-on-failure
~~~

For x86 use a separate directory and -A Win32. Windows CI builds both targets. Push builds also exercise ETW session startup and service installation on hosted runners. A matching version tag or an explicit release commit on main publishes both archives with SHA256SUMS.txt after tests pass.

## License

MIT. Win32 and Direct3D 11 integration adapted from the [Dear ImGui](https://github.com/ocornut/imgui) example under [its MIT license](IMGUI-LICENSE.txt).
