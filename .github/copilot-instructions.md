AI Assistant Instructions — Robotic Car (ESP32 / PlatformIO)

Quick summary
- Small ESP32 robot using PlatformIO (Arduino framework). Manual and autonomous modes controlled via a web UI hosted from SPIFFS (`/data`). Use these notes to make targeted edits and add features safely.

Quick start (commands)
- Build: `pio run`
- Flash firmware: `pio run -t upload`
- Upload SPIFFS (web UI files): `pio run -t uploadfs`
- Serial monitor: `pio device monitor -b 115200`

Architecture (big picture)
- `src/main.cpp`: initializes WiFi, webserver and hardware; contains main loop and mode switching.
- `src/webserver_setup.cpp`: registers HTTP endpoints that control modes and motor commands — this is the primary integration point between UI and device logic.
- `src/modo_autonomo.cpp`: autonomous navigation algorithm; reads sensor APIs and calls motor APIs.
- `src/sensores.cpp`: sensor reading and processing (provide sensor abstractions here).
- `src/motores.cpp`: motor control (high-level move/stop APIs used by manual and autonomous modes).
- `src/servo_rele.cpp`: servo and relay control.
- `data/` directory: static web files (e.g., `control.html`) served from SPIFFS. Upload after changes.

Key conventions & patterns
- Headers live in `include/` and declare the public APIs for each module (e.g., `motores.h`, `sensores.h`). Follow existing function names and signatures.
- Global mode state is used across modules: `modoActual` with values `MODE_NONE = 0`, `MODE_MANUAL = 1`, `MODE_AUTO = 2`. Change carefully — other modules read/write this.
- Webserver routes are stateful: endpoints typically update `modoActual` or call motor APIs directly. Add new endpoints in `src/webserver_setup.cpp` and keep logic minimal there (delegate to `motores`/`sensores`/`modo_autonomo`).
- Naming: Spanish identifiers are used (`modo`, `motores`, `sensores`, etc.) — stay consistent.

Where to change behavior
- To add commands from the UI: update `data/control.html` (or add files), then update routes in `src/webserver_setup.cpp` to parse requests and call `motores` or set `modoActual`.
- To tweak autonomy: modify `src/modo_autonomo.cpp` and test by switching to `MODE_AUTO` (either from the UI or by setting `modoActual` in `main.cpp`).

Debugging & developer workflow notes
- Serial output is primary debug channel (115200). Use `pio device monitor -b 115200`.
- After changing web files, always run `pio run -t uploadfs` before testing the UI.
- Common failure modes: missing SPIFFS upload (UI shows blank), WiFi not connected (check SSID/hotspot setup in `main.cpp`), or endpoint name mismatches between `control.html` and `webserver_setup.cpp`.

Examples (how to add an endpoint)
- Add an HTTP handler in `src/webserver_setup.cpp` that sets `modoActual` or calls `motores::move()` (follow existing handler patterns). Keep parsing logic small and delegate to module APIs.

Files to inspect first
- `src/main.cpp`, `src/webserver_setup.cpp`, `src/modo_autonomo.cpp`, `src/motores.cpp`, `src/sensores.cpp`, `data/control.html`, `platformio.ini`.

Notes for AI agents
- Preserve existing APIs and naming. Minimize global variable changes (prefer adding functions to modules).
- Use PlatformIO CLI commands above for builds and SPIFFS upload.
- Do not assume tests exist; rely on serial logs and SPIFFS/HTTP checks.

If anything here is unclear or you want more examples (handler snippets, motor API signatures), tell me which file to open and I will extract concrete code examples.
# AI Assistant Instructions for Robotic Car Project

## Project Overview
This is an ESP32-based robotic car project using PlatformIO as the development framework. The car supports both manual and autonomous operation modes with a web-based control interface.

## Architecture
- **Core Components:**
  - `main.cpp`: Entry point, initializes subsystems and handles mode switching
  - `motores.cpp`: Motor control functions
  - `sensores.cpp`: Sensor reading and processing
  - `modo_autonomo.cpp`: Autonomous navigation logic
  - `webserver_setup.cpp`: Web interface and control server
  - `servo_rele.cpp`: Servo motor and relay control

- **Web Interface:**
  - Files served from `/data` directory using SPIFFS filesystem
  - `control.html`: Main control interface with modern UI
  - Control state managed through WebServer endpoints

## Development Workflow

### Environment Setup
1. Project uses PlatformIO with ESP32 Arduino framework
2. Key configurations in `platformio.ini`:
   ```ini
   platform = espressif32
   board = esp32dev
   framework = arduino
   monitor_speed = 115200
   upload_speed = 921600
   board_build.filesystem = spiffs
   ```

### Building and Flashing
- Build project using PlatformIO tools
- SPIFFS filesystem must be uploaded separately for web interface files
- Serial monitor runs at 115200 baud

## Key Patterns and Conventions

### State Management
- Global mode state (`modoActual`) determines operation:
  - `MODE_NONE = 0`
  - `MODE_MANUAL = 1`
  - `MODE_AUTO = 2`

### Hardware Integration
- Motor control abstractions in `motores.h`
- Sensor readings managed through `sensores.h`
- Servo/relay control in `servo_rele.h`

### Web Interface Communication
- Web server runs on port 80
- Interface state synced through HTTP endpoints
- Real-time control updates via polling

## Common Tasks

### Adding New Features
1. Define interfaces in appropriate header files under `/include`
2. Implement logic in corresponding source files under `/src`
3. Update web interface in `/data` if needed
4. Register new endpoints in `webserver_setup.cpp` if required

### Debugging
- Check Serial output (115200 baud) for system status
- Web server logs connection details and state changes
- LED indicators show operation mode and connection status

## Integration Points
- WiFi connectivity through hotspot (configurable in `main.cpp`)
- WebServer for remote control interface
- Sensor interfaces for autonomous navigation
- Motor control system for movement commands