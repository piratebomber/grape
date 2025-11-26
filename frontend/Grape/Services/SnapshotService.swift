import Foundation

class SnapshotService: ObservableObject {
    @Published var snapshots: [SnapshotInfo] = []
    @Published var isRecording = false
    @Published var currentReplaySession: ReplaySession?
    
    private let documentsPath: URL
    private let snapshotsPath: URL
    
    init() {
        documentsPath = FileManager.default.urls(for: .documentDirectory, in: .userDomainMask).first!
        snapshotsPath = documentsPath.appendingPathComponent("Snapshots")
        
        createSnapshotsDirectory()
        loadSnapshots()
    }
    
    private func createSnapshotsDirectory() {
        try? FileManager.default.createDirectory(at: snapshotsPath, withIntermediateDirectories: true)
    }
    
    func createSnapshot(name: String, vmState: VMStateData, consoleOutput: String, programState: ProgramState) -> String {
        let snapshotID = "snap_\(Date().timeIntervalSince1970)_\(Int.random(in: 1000...9999))"
        
        let snapshot = SnapshotData(
            id: snapshotID,
            name: name,
            timestamp: Date(),
            vmState: vmState,
            consoleOutput: consoleOutput,
            programState: programState
        )
        
        if saveSnapshot(snapshot) {
            let info = SnapshotInfo(
                id: snapshotID,
                name: name,
                timestamp: Date(),
                size: calculateSnapshotSize(snapshot)
            )
            
            snapshots.append(info)
            snapshots.sort { $0.timestamp > $1.timestamp }
            
            print("[SNAPSHOT] Created: \(name) (\(snapshotID))")
            return snapshotID
        }
        
        return ""
    }
    
    func loadSnapshot(_ snapshotID: String) -> SnapshotData? {
        let snapshotURL = snapshotsPath.appendingPathComponent("\(snapshotID).json")
        
        do {
            let data = try Data(contentsOf: snapshotURL)
            let snapshot = try JSONDecoder().decode(SnapshotData.self, from: data)
            
            print("[SNAPSHOT] Loaded: \(snapshot.name)")
            return snapshot
            
        } catch {
            print("[SNAPSHOT] Load error: \(error)")
            return nil
        }
    }
    
    func deleteSnapshot(_ snapshotID: String) {
        let snapshotURL = snapshotsPath.appendingPathComponent("\(snapshotID).json")
        
        do {
            try FileManager.default.removeItem(at: snapshotURL)
            snapshots.removeAll { $0.id == snapshotID }
            
            print("[SNAPSHOT] Deleted: \(snapshotID)")
            
        } catch {
            print("[SNAPSHOT] Delete error: \(error)")
        }
    }
    
    func startReplaySession(from snapshotID: String) -> Bool {
        guard let snapshot = loadSnapshot(snapshotID) else {
            return false
        }
        
        currentReplaySession = ReplaySession(
            baseSnapshot: snapshot,
            currentPosition: 0,
            isPlaying: false
        )
        
        print("[REPLAY] Session started from: \(snapshot.name)")
        return true
    }
    
    func stopReplaySession() {
        currentReplaySession = nil
        print("[REPLAY] Session stopped")
    }
    
    func replayStep() -> ReplayStepResult? {
        guard let session = currentReplaySession else { return nil }
        
        let instructions = session.baseSnapshot.programState.instructions
        guard session.currentPosition < instructions.count else {
            return ReplayStepResult(
                instruction: nil,
                position: session.currentPosition,
                completed: true,
                vmState: session.baseSnapshot.vmState
            )
        }
        
        let instruction = instructions[session.currentPosition]
        currentReplaySession?.currentPosition += 1
        
        // Simulate VM state changes
        var updatedVMState = session.baseSnapshot.vmState
        updatedVMState.instructionPointer = UInt32(session.currentPosition * 4)
        
        return ReplayStepResult(
            instruction: instruction,
            position: session.currentPosition,
            completed: false,
            vmState: updatedVMState
        )
    }
    
    func replayToPosition(_ position: Int) -> VMStateData? {
        guard let session = currentReplaySession else { return nil }
        
        // Reset to base state
        var vmState = session.baseSnapshot.vmState
        
        // Replay instructions up to position
        let instructions = session.baseSnapshot.programState.instructions
        let targetPosition = min(position, instructions.count)
        
        for i in 0..<targetPosition {
            // Simulate instruction execution
            vmState.instructionPointer = UInt32(i * 4)
        }
        
        currentReplaySession?.currentPosition = targetPosition
        
        print("[REPLAY] Replayed to position \(targetPosition)")
        return vmState
    }
    
    private func saveSnapshot(_ snapshot: SnapshotData) -> Bool {
        let snapshotURL = snapshotsPath.appendingPathComponent("\(snapshot.id).json")
        
        do {
            let data = try JSONEncoder().encode(snapshot)
            try data.write(to: snapshotURL)
            return true
            
        } catch {
            print("[SNAPSHOT] Save error: \(error)")
            return false
        }
    }
    
    private func loadSnapshots() {
        do {
            let files = try FileManager.default.contentsOfDirectory(at: snapshotsPath, includingPropertiesForKeys: nil)
            
            for file in files where file.pathExtension == "json" {
                if let data = try? Data(contentsOf: file),
                   let snapshot = try? JSONDecoder().decode(SnapshotData.self, from: data) {
                    
                    let info = SnapshotInfo(
                        id: snapshot.id,
                        name: snapshot.name,
                        timestamp: snapshot.timestamp,
                        size: calculateSnapshotSize(snapshot)
                    )
                    
                    snapshots.append(info)
                }
            }
            
            snapshots.sort { $0.timestamp > $1.timestamp }
            
        } catch {
            print("[SNAPSHOT] Load snapshots error: \(error)")
        }
    }
    
    private func calculateSnapshotSize(_ snapshot: SnapshotData) -> Int {
        do {
            let data = try JSONEncoder().encode(snapshot)
            return data.count
        } catch {
            return 0
        }
    }
}

// MARK: - Data Models

struct SnapshotInfo: Identifiable {
    let id: String
    let name: String
    let timestamp: Date
    let size: Int
}

struct SnapshotData: Codable {
    let id: String
    let name: String
    let timestamp: Date
    let vmState: VMStateData
    let consoleOutput: String
    let programState: ProgramState
}

struct ProgramState: Codable {
    let instructions: [InstructionData]
    let currentInstruction: Int
    let totalInstructions: Int
}

struct InstructionData: Codable {
    let opcode: Int
    let arg1: UInt32
    let arg2: UInt32
    let result: UInt32
    let address: UInt32
}

struct ReplaySession {
    let baseSnapshot: SnapshotData
    var currentPosition: Int
    var isPlaying: Bool
}

struct ReplayStepResult {
    let instruction: InstructionData?
    let position: Int
    let completed: Bool
    let vmState: VMStateData
}