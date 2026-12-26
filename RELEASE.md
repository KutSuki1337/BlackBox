## BlackBox 1.0.0 for Windows

BlackBox keeps a rolling 30-minute history so you can inspect what happened before a slowdown, hang or crash.

### Highlights

- Track CPU, RAM, disk, network, GPU load, dedicated video memory, temperature and clock speeds.
- Search running processes and compare CPU, memory, I/O, threads and handles.
- Inspect interrupt load, disk latency and DXGI Present timings from live ETW or saved ETL files.
- Review sustained load and temperature incidents alongside Windows application crashes and hangs.
- Analyze FPS, p99 frame times and slow frames per swap chain, including imported PresentMon CSV data.
- Save custom thresholds, export CSV ranges and generate self-contained HTML reports.
- Record aggregate metrics while signed out using the optional Windows service.

### Getting started

Choose **BlackBox-x64.zip** for 64-bit Windows 10 or 11, or **BlackBox-x86.zip** for 32-bit Windows 10. Extract the archive and run **BlackBox.exe**. Recording starts automatically. The included README explains service setup and removal.

These builds are unsigned. Compare Get-FileHash output with SHA256SUMS.txt to check your download.

### Measurement limits

GPU sensors depend on the driver. Live ETW requires tracing privileges. Frame statistics reflect Present intervals and may differ from displayed FPS. Windows event timestamps can lag a failure, so nearby measurements alone cannot establish its cause.
