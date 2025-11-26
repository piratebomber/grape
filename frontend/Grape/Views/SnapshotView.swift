import SwiftUI

struct SnapshotView: View {
    @StateObject private var snapshotService = SnapshotService()
    @ObservedObject var grapeManager: GrapeManager
    @State private var showingCreateSnapshot = false
    @State private var newSnapshotName = ""
    @State private var selectedSnapshot: SnapshotInfo?
    @State private var showingReplayControls = false
    
    var body: some View {
        VStack(alignment: .leading, spacing: 15) {
            // Header
            HStack {
                Text("Snapshots & Replay")
                    .font(.title2)
                    .fontWeight(.bold)
                
                Spacer()
                
                Button(action: { showingCreateSnapshot.toggle() }) {
                    Image(systemName: "plus.circle.fill")
                        .foregroundColor(.blue)
                        .font(.title2)
                }
                .disabled(!grapeManager.isExecuting)
            }
            
            // Recording Status
            if snapshotService.isRecording {
                HStack {
                    Image(systemName: "record.circle")
                        .foregroundColor(.red)
                        .font(.title3)
                    
                    Text("Recording execution...")
                        .font(.subheadline)
                        .foregroundColor(.red)
                    
                    Spacer()
                    
                    Button("Stop") {
                        snapshotService.isRecording = false
                    }
                    .font(.caption)
                    .foregroundColor(.red)
                }
                .padding()
                .background(Color.red.opacity(0.1))
                .cornerRadius(10)
            }
            
            // Replay Controls
            if let replaySession = snapshotService.currentReplaySession {
                ReplayControlsView(
                    session: replaySession,
                    snapshotService: snapshotService,
                    grapeManager: grapeManager
                )
            }
            
            // Snapshots List
            VStack(alignment: .leading, spacing: 8) {
                Text("Saved Snapshots (\(snapshotService.snapshots.count))")
                    .font(.headline)
                
                if snapshotService.snapshots.isEmpty {
                    Text("No snapshots saved")
                        .font(.subheadline)
                        .foregroundColor(.secondary)
                        .frame(maxWidth: .infinity, alignment: .center)
                        .padding()
                } else {
                    ScrollView {
                        LazyVStack(spacing: 8) {
                            ForEach(snapshotService.snapshots) { snapshot in
                                SnapshotRowView(
                                    snapshot: snapshot,
                                    isSelected: selectedSnapshot?.id == snapshot.id,
                                    onSelect: { selectedSnapshot = snapshot },
                                    onReplay: { startReplay(snapshot) },
                                    onDelete: { deleteSnapshot(snapshot) }
                                )
                            }
                        }
                    }
                    .frame(height: 200)
                }
            }
            
            // Quick Actions
            if selectedSnapshot != nil {
                HStack(spacing: 12) {
                    Button(action: { startReplay(selectedSnapshot!) }) {
                        HStack {
                            Image(systemName: "play.fill")
                            Text("Replay")
                        }
                        .frame(maxWidth: .infinity)
                        .padding()
                        .background(Color.green)
                        .foregroundColor(.white)
                        .cornerRadius(8)
                    }
                    
                    Button(action: { restoreSnapshot(selectedSnapshot!) }) {
                        HStack {
                            Image(systemName: "arrow.counterclockwise")
                            Text("Restore")
                        }
                        .frame(maxWidth: .infinity)
                        .padding()
                        .background(Color.blue)
                        .foregroundColor(.white)
                        .cornerRadius(8)
                    }
                    
                    Button(action: { deleteSnapshot(selectedSnapshot!) }) {
                        HStack {
                            Image(systemName: "trash")
                            Text("Delete")
                        }
                        .frame(maxWidth: .infinity)
                        .padding()
                        .background(Color.red)
                        .foregroundColor(.white)
                        .cornerRadius(8)
                    }
                }
            }
        }
        .padding()
        .background(Color(.systemGray6))
        .cornerRadius(12)
        .sheet(isPresented: $showingCreateSnapshot) {
            CreateSnapshotView(
                snapshotName: $newSnapshotName,
                onSave: { createSnapshot() },
                onCancel: { showingCreateSnapshot = false }
            )
        }
        .onAppear {
            grapeManager.setSnapshotService(snapshotService)
        }
    }
    
    private func createSnapshot() {
        let vmState = grapeManager.getCurrentVMState()
        let programState = grapeManager.getCurrentProgramState()
        
        let snapshotID = snapshotService.createSnapshot(
            name: newSnapshotName.isEmpty ? "Snapshot \(Date().formatted(.dateTime.hour().minute()))" : newSnapshotName,
            vmState: vmState,
            consoleOutput: grapeManager.consoleOutput,
            programState: programState
        )
        
        if !snapshotID.isEmpty {
            grapeManager.consoleOutput += "[SNAPSHOT] Created: \(newSnapshotName)\n"
        }
        
        newSnapshotName = ""
        showingCreateSnapshot = false
    }
    
    private func startReplay(_ snapshot: SnapshotInfo) {
        if snapshotService.startReplaySession(from: snapshot.id) {
            grapeManager.consoleOutput += "[REPLAY] Started from: \(snapshot.name)\n"
            showingReplayControls = true
        }
    }
    
    private func restoreSnapshot(_ snapshot: SnapshotInfo) {
        if let snapshotData = snapshotService.loadSnapshot(snapshot.id) {
            grapeManager.restoreFromSnapshot(snapshotData)
            grapeManager.consoleOutput += "[SNAPSHOT] Restored: \(snapshot.name)\n"
        }
    }
    
    private func deleteSnapshot(_ snapshot: SnapshotInfo) {
        snapshotService.deleteSnapshot(snapshot.id)
        selectedSnapshot = nil
        grapeManager.consoleOutput += "[SNAPSHOT] Deleted: \(snapshot.name)\n"
    }
}

struct SnapshotRowView: View {
    let snapshot: SnapshotInfo
    let isSelected: Bool
    let onSelect: () -> Void
    let onReplay: () -> Void
    let onDelete: () -> Void
    
    var body: some View {
        HStack {
            VStack(alignment: .leading, spacing: 4) {
                Text(snapshot.name)
                    .font(.subheadline)
                    .fontWeight(.medium)
                
                Text(snapshot.timestamp.formatted(.dateTime.month().day().hour().minute()))
                    .font(.caption)
                    .foregroundColor(.secondary)
                
                Text("\(ByteCountFormatter.string(fromByteCount: Int64(snapshot.size), countStyle: .file))")
                    .font(.caption2)
                    .foregroundColor(.secondary)
            }
            
            Spacer()
            
            HStack(spacing: 8) {
                Button(action: onReplay) {
                    Image(systemName: "play.circle")
                        .foregroundColor(.green)
                }
                
                Button(action: onDelete) {
                    Image(systemName: "trash.circle")
                        .foregroundColor(.red)
                }
            }
        }
        .padding()
        .background(isSelected ? Color.blue.opacity(0.1) : Color(.systemGray5))
        .cornerRadius(8)
        .onTapGesture {
            onSelect()
        }
    }
}

struct ReplayControlsView: View {
    let session: ReplaySession
    @ObservedObject var snapshotService: SnapshotService
    @ObservedObject var grapeManager: GrapeManager
    @State private var isPlaying = false
    @State private var replaySpeed: Double = 1.0
    @State private var currentPosition = 0
    
    var body: some View {
        VStack(alignment: .leading, spacing: 12) {
            Text("Replay: \(session.baseSnapshot.name)")
                .font(.headline)
            
            // Progress
            VStack(alignment: .leading, spacing: 4) {
                HStack {
                    Text("Position: \(currentPosition)/\(session.baseSnapshot.programState.totalInstructions)")
                        .font(.caption)
                    Spacer()
                    Text("Speed: \(String(format: "%.1fx", replaySpeed))")
                        .font(.caption)
                }
                
                ProgressView(value: Double(currentPosition), total: Double(session.baseSnapshot.programState.totalInstructions))
                    .progressViewStyle(LinearProgressViewStyle())
            }
            
            // Controls
            HStack(spacing: 15) {
                Button(action: { stepBackward() }) {
                    Image(systemName: "backward.frame")
                        .font(.title2)
                }
                .disabled(currentPosition <= 0)
                
                Button(action: { togglePlayback() }) {
                    Image(systemName: isPlaying ? "pause.fill" : "play.fill")
                        .font(.title2)
                        .foregroundColor(isPlaying ? .orange : .green)
                }
                
                Button(action: { stepForward() }) {
                    Image(systemName: "forward.frame")
                        .font(.title2)
                }
                .disabled(currentPosition >= session.baseSnapshot.programState.totalInstructions)
                
                Spacer()
                
                Button("Stop") {
                    stopReplay()
                }
                .foregroundColor(.red)
            }
            
            // Speed Control
            HStack {
                Text("0.1x")
                    .font(.caption)
                Slider(value: $replaySpeed, in: 0.1...5.0, step: 0.1)
                Text("5.0x")
                    .font(.caption)
            }
        }
        .padding()
        .background(Color.green.opacity(0.1))
        .cornerRadius(10)
    }
    
    private func togglePlayback() {
        isPlaying.toggle()
        
        if isPlaying {
            startContinuousReplay()
        }
    }
    
    private func stepForward() {
        if let result = snapshotService.replayStep() {
            currentPosition = result.position
            updateGrapeManagerState(result.vmState)
            
            if result.completed {
                isPlaying = false
            }
        }
    }
    
    private func stepBackward() {
        if currentPosition > 0 {
            currentPosition -= 1
            if let vmState = snapshotService.replayToPosition(currentPosition) {
                updateGrapeManagerState(vmState)
            }
        }
    }
    
    private func startContinuousReplay() {
        Timer.scheduledTimer(withTimeInterval: 1.0 / replaySpeed, repeats: true) { timer in
            if !isPlaying {
                timer.invalidate()
                return
            }
            
            stepForward()
        }
    }
    
    private func stopReplay() {
        isPlaying = false
        snapshotService.stopReplaySession()
        grapeManager.consoleOutput += "[REPLAY] Session stopped\n"
    }
    
    private func updateGrapeManagerState(_ vmState: VMStateData) {
        grapeManager.updateVMState(vmState)
    }
}

struct CreateSnapshotView: View {
    @Binding var snapshotName: String
    let onSave: () -> Void
    let onCancel: () -> Void
    
    var body: some View {
        NavigationView {
            VStack(spacing: 20) {
                TextField("Snapshot Name", text: $snapshotName)
                    .textFieldStyle(RoundedBorderTextFieldStyle())
                    .padding()
                
                Text("This will save the current program state, memory, and registers for later replay.")
                    .font(.subheadline)
                    .foregroundColor(.secondary)
                    .multilineTextAlignment(.center)
                    .padding(.horizontal)
                
                Spacer()
            }
            .navigationTitle("Create Snapshot")
            .navigationBarTitleDisplayMode(.inline)
            .toolbar {
                ToolbarItem(placement: .navigationBarLeading) {
                    Button("Cancel", action: onCancel)
                }
                
                ToolbarItem(placement: .navigationBarTrailing) {
                    Button("Save", action: onSave)
                        .fontWeight(.semibold)
                }
            }
        }
    }
}

// Extension to GrapeManager for snapshot integration
extension GrapeManager {
    func setSnapshotService(_ snapshotService: SnapshotService) {
        // Integration with snapshot service
    }
    
    func getCurrentProgramState() -> ProgramState {
        // Return current program state for snapshotting
        return ProgramState(
            instructions: [],
            currentInstruction: 0,
            totalInstructions: 100
        )
    }
    
    func restoreFromSnapshot(_ snapshot: SnapshotData) {
        // Restore state from snapshot
        consoleOutput = snapshot.consoleOutput
    }
    
    func updateVMState(_ vmState: VMStateData) {
        // Update VM state during replay
    }
}