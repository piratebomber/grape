# Grape - Windows EXE Sandbox for iOS

Grape is an experimental iOS app that allows users to load Windows .exe binaries from their device, translating them into an intermediate C representation, which is then executed entirely inside a sandboxed virtual environment built in Swift.

## Features

- **PE Binary Parser**: Reads and validates Windows executable files
- **Binary Translation**: Converts x86 assembly to intermediate C representation
- **Sandboxed Execution**: Runs translated code in isolated virtual machine
- **Windows API Emulation**: Subset of Windows APIs for basic functionality
- **SwiftUI Interface**: Modern iOS interface for file management and execution control
- **Real-time Console**: Live output monitoring and program interaction

## Architecture

### Backend (C)
- `pe_parser.c/h`: Windows PE file format parsing
- `translator.c/h`: x86 to intermediate code translation
- `sandbox.c/h`: Virtual machine and Windows API emulation
- `grape_bridge.c/h`: Swift integration layer

### Frontend (Swift/SwiftUI)
- `GrapeApp.swift`: Main application entry point
- `ContentView.swift`: Primary user interface
- `GrapeManager.swift`: Application state management
- `SandboxService.swift`: Async backend communication
- `GrapeBridge.swift`: C function bindings

## Building

### Backend
```bash
cd backend
make clean && make
```

### iOS App
1. Open `frontend/Grape.xcodeproj` in Xcode
2. Build and run on iOS device or simulator

## Usage

1. Launch the Grape app on iOS
2. Tap "Choose .exe file" to select a Windows executable
3. Tap "Run" to load, translate, and execute the program
4. Monitor output in the console view
5. Use "Stop" to halt execution

## Security

- Complete sandboxing prevents access to iOS system
- Virtual file system isolates program data
- Emulated APIs provide controlled functionality
- No native code execution on iOS

## Limitations

- Basic x86 instruction set support
- Limited Windows API coverage
- Simple GUI emulation
- Educational/research purposes only

## License

MIT License - See LICENSE file for details