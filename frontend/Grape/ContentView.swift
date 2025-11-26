import SwiftUI

struct ContentView: View {
    @StateObject private var grapeManager = GrapeManager()
    @StateObject private var securityMonitor = SecurityMonitor()
    @State private var showingFilePicker = false
    
    var body: some View {
        NavigationView {
            VStack(spacing: 20) {
                // Header
                VStack {
                    Image(systemName: "cpu")
                        .font(.system(size: 60))
                        .foregroundColor(.purple)
                    Text("Grape")
                        .font(.largeTitle)
                        .fontWeight(.bold)
                    Text("Windows EXE Sandbox")
                        .font(.subheadline)
                        .foregroundColor(.secondary)
                }
                .padding()
                
                // File Selection
                VStack(alignment: .leading, spacing: 10) {
                    Text("Select Windows Executable")
                        .font(.headline)
                    
                    Button(action: {
                        showingFilePicker = true
                    }) {
                        HStack {
                            Image(systemName: "folder")
                            Text(grapeManager.selectedFile?.lastPathComponent ?? "Choose .exe file")
                            Spacer()
                            Image(systemName: "chevron.right")
                        }
                        .padding()
                        .background(Color(.systemGray6))
                        .cornerRadius(10)
                    }
                    .foregroundColor(.primary)
                }
                .padding(.horizontal)
                
                // Control Buttons
                HStack(spacing: 15) {
                    Button(action: {
                        grapeManager.loadAndExecute()
                    }) {
                        HStack {
                            Image(systemName: "play.fill")
                            Text("Run")
                        }
                        .frame(maxWidth: .infinity)
                        .padding()
                        .background(grapeManager.isExecuting ? Color.gray : Color.green)
                        .foregroundColor(.white)
                        .cornerRadius(10)
                    }
                    .disabled(grapeManager.selectedFile == nil || grapeManager.isExecuting)
                    
                    Button(action: {
                        grapeManager.stopExecution()
                    }) {
                        HStack {
                            Image(systemName: "stop.fill")
                            Text("Stop")
                        }
                        .frame(maxWidth: .infinity)
                        .padding()
                        .background(grapeManager.isExecuting ? Color.red : Color.gray)
                        .foregroundColor(.white)
                        .cornerRadius(10)
                    }
                    .disabled(!grapeManager.isExecuting)
                }
                .padding(.horizontal)
                
                // Tabbed Interface
                TabView {
                    VStack {
                        SecurityView(securityMonitor: securityMonitor)
                        ConsoleView(grapeManager: grapeManager)
                    }
                    .tabItem {
                        Image(systemName: "shield")
                        Text("Security")
                    }
                    
                    DebuggerView(grapeManager: grapeManager)
                        .tabItem {
                            Image(systemName: "ladybug")
                            Text("Debug")
                        }
                    
                    VisualizationView(grapeManager: grapeManager)
                        .tabItem {
                            Image(systemName: "chart.line.uptrend.xyaxis")
                            Text("Visualize")
                        }
                    
                    CloudView(grapeManager: grapeManager)
                        .tabItem {
                            Image(systemName: "cloud")
                            Text("Cloud")
                        }
                    
                    SnapshotView(grapeManager: grapeManager)
                        .tabItem {
                            Image(systemName: "camera")
                            Text("Snapshots")
                        }
                }
                .frame(height: 450)
                
                Spacer()
                
                // Status
                HStack {
                    Circle()
                        .fill(grapeManager.isExecuting ? Color.green : Color.gray)
                        .frame(width: 10, height: 10)
                    Text(grapeManager.isExecuting ? "Running" : "Stopped")
                        .font(.caption)
                        .foregroundColor(.secondary)
                }
            }
            .navigationTitle("Grape Sandbox")
            .navigationBarTitleDisplayMode(.inline)
        }
        .fileImporter(
            isPresented: $showingFilePicker,
            allowedContentTypes: [.item],
            allowsMultipleSelection: false
        ) { result in
            switch result {
            case .success(let files):
                if let file = files.first {
                    grapeManager.selectFile(file)
                }
            case .failure(let error):
                print("File selection error: \(error)")
            }
        }
        .onAppear {
            grapeManager.setSecurityMonitor(securityMonitor)
        }
        .alert("Error", isPresented: .constant(grapeManager.errorMessage != nil)) {
            Button("OK") {
                grapeManager.clearError()
            }
        } message: {
            Text(grapeManager.errorMessage ?? "")
        }
    }
}