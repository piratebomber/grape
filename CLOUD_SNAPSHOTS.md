# Cloud Integration & Snapshot System

## Cloud Processing Features

### Automatic Offloading
- **Size-based**: Files >1MB automatically use cloud processing
- **Complexity Detection**: Complex executables offloaded for better performance
- **Fallback System**: Automatic local processing if cloud fails
- **Progress Monitoring**: Real-time progress updates during cloud processing

### Cloud Translation
```c
// Large PE files processed on remote servers
cloud_result_t* result = cloud_translate_pe(session, pe_data, pe_size);
if (result->success) {
    // Use cloud-translated code
    execute_translated_code(result->translated_code);
}
```

### State Synchronization
- **VM State Upload**: Complete register and memory state sync
- **Console Output Sync**: Real-time console output synchronization
- **Bidirectional Sync**: Download updated state after cloud execution
- **Session Management**: Persistent cloud sessions with unique IDs

## Snapshot System Features

### Complete State Capture
```c
snapshot_t* snapshot = create_snapshot(vm, console, program, current_instruction);
// Captures:
// - All CPU registers
// - Complete memory state
// - Console output history
// - Program instruction state
// - Current execution position
```

### Automatic Snapshotting
- **Initial Snapshot**: Created at program start
- **Periodic Snapshots**: Every 100 instructions during execution
- **Final Snapshot**: Created at program completion
- **Manual Snapshots**: User-triggered via iOS interface

### Replay Functionality
```c
replay_session_t* session = create_replay_session(base_snapshot);

// Step-by-step replay
replay_step(session, vm, console);

// Jump to specific position
replay_to_position(session, target_position, vm, console);
```

## iOS Integration

### Cloud Service
```swift
class CloudService: ObservableObject {
    func translatePE(_ peData: Data) async throws -> CloudTranslationResult
    func executeProgram(_ code: String, vmState: VMStateData) async throws -> CloudExecutionResult
    func uploadVMState(_ vmState: VMStateData) async throws -> Bool
    func downloadVMState() async throws -> VMStateData
}
```

### Snapshot Service
```swift
class SnapshotService: ObservableObject {
    func createSnapshot(name: String, vmState: VMStateData, consoleOutput: String, programState: ProgramState) -> String
    func loadSnapshot(_ snapshotID: String) -> SnapshotData?
    func startReplaySession(from snapshotID: String) -> Bool
    func replayStep() -> ReplayStepResult?
    func replayToPosition(_ position: Int) -> VMStateData?
}
```

## User Interface Features

### Cloud View
- **Connection Status**: Real-time cloud connection monitoring
- **Processing Progress**: Visual progress bars for cloud operations
- **Auto-offload Settings**: Configurable file size thresholds
- **Manual Processing**: Force cloud processing for any file
- **State Synchronization**: Manual VM state sync controls

### Snapshot View
- **Snapshot List**: All saved snapshots with timestamps and sizes
- **Create Snapshots**: Manual snapshot creation during execution
- **Replay Controls**: Play, pause, step, speed control for replay
- **State Restoration**: One-click restoration to any snapshot
- **Snapshot Management**: Delete, rename, export snapshots

## Performance Benefits

### Cloud Processing
- **Faster Translation**: Server-grade hardware for complex PE files
- **Parallel Processing**: Multiple cloud instances for large programs
- **Optimized Code**: Cloud-generated optimizations for better performance
- **Resource Offloading**: Reduces iOS device CPU and memory usage

### Snapshot System
- **Instant State Restoration**: Jump to any execution point immediately
- **Debugging Aid**: Step through execution with full state visibility
- **Analysis Tool**: Compare different execution paths and states
- **Error Recovery**: Restore to known good state after crashes

## Implementation Details

### Cloud Protocol
```json
{
  "sessionID": "grape_1234567890_5678",
  "peData": "base64_encoded_pe_file",
  "options": {
    "optimizationLevel": 2,
    "enableDebugging": true,
    "targetArchitecture": "arm64"
  }
}
```

### Snapshot Format
```json
{
  "id": "snap_1234567890_1234",
  "name": "User Snapshot",
  "timestamp": "2024-01-01T12:00:00Z",
  "vmState": {
    "registers": {"EAX": 42, "EBX": 0, ...},
    "memoryData": "base64_encoded_memory",
    "stackPointer": 1048576,
    "instructionPointer": 4096
  },
  "programState": {
    "instructions": [...],
    "currentInstruction": 150,
    "totalInstructions": 1000
  }
}
```

## Security Considerations

### Cloud Security
- **Encrypted Communication**: All data encrypted in transit
- **Session Isolation**: Each session completely isolated
- **No Data Persistence**: Cloud servers don't store user data
- **Sandboxed Execution**: Cloud execution in isolated containers

### Snapshot Security
- **Local Storage**: All snapshots stored locally on device
- **Encrypted Storage**: Snapshot data encrypted at rest
- **Access Control**: Only app can access snapshot data
- **Privacy Protection**: No sensitive data exposed in snapshots

## Usage Examples

### Automatic Cloud Processing
```swift
// Large file automatically uses cloud
let result = try await cloudService.translatePE(largeExecutable)
if result.success {
    grapeManager.executeCloudCode(result.translatedCode)
}
```

### Manual Snapshot Creation
```swift
// Create snapshot during execution
let snapshotID = snapshotService.createSnapshot(
    name: "Before API Call",
    vmState: currentVMState,
    consoleOutput: currentOutput,
    programState: currentProgram
)
```

### Replay Analysis
```swift
// Start replay from snapshot
snapshotService.startReplaySession(from: snapshotID)

// Step through execution
while let result = snapshotService.replayStep() {
    updateUI(with: result.vmState)
    if result.completed { break }
}
```

The cloud integration and snapshot system provide powerful capabilities for handling large Windows executables and detailed execution analysis while maintaining complete security and privacy.