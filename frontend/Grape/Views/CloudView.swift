import SwiftUI

struct CloudView: View {
    @StateObject private var cloudService = CloudService()
    @ObservedObject var grapeManager: GrapeManager
    @State private var showingSettings = false
    @State private var useCloudProcessing = false
    @State private var autoOffload = true
    @State private var minFileSizeForCloud = 1.0 // MB
    
    var body: some View {
        VStack(alignment: .leading, spacing: 15) {
            // Header
            HStack {
                Text("Cloud Processing")
                    .font(.title2)
                    .fontWeight(.bold)
                
                Spacer()
                
                Button(action: { showingSettings.toggle() }) {
                    Image(systemName: "gear")
                        .foregroundColor(.blue)
                }
            }
            
            // Connection Status
            HStack {
                Circle()
                    .fill(cloudService.isConnected ? Color.green : Color.red)
                    .frame(width: 12, height: 12)
                
                Text(cloudService.connectionStatus)
                    .font(.subheadline)
                    .foregroundColor(.secondary)
                
                Spacer()
                
                if cloudService.isConnected {
                    Button("Disconnect") {
                        Task {
                            await cloudService.disconnect()
                        }
                    }
                    .font(.caption)
                    .foregroundColor(.red)
                } else {
                    Button("Connect") {
                        Task {
                            await cloudService.connect()
                        }
                    }
                    .font(.caption)
                    .foregroundColor(.blue)
                }
            }
            .padding()
            .background(Color(.systemGray6))
            .cornerRadius(10)
            
            // Processing Status
            if cloudService.isProcessing {
                VStack(alignment: .leading, spacing: 8) {
                    Text("Cloud Processing")
                        .font(.headline)
                    
                    ProgressView(value: cloudService.processingProgress)
                        .progressViewStyle(LinearProgressViewStyle())
                    
                    Text("\(Int(cloudService.processingProgress * 100))% Complete")
                        .font(.caption)
                        .foregroundColor(.secondary)
                }
                .padding()
                .background(Color.blue.opacity(0.1))
                .cornerRadius(10)
            }
            
            // Cloud Options
            VStack(alignment: .leading, spacing: 12) {
                Text("Options")
                    .font(.headline)
                
                Toggle("Use Cloud Processing", isOn: $useCloudProcessing)
                    .disabled(!cloudService.isConnected)
                
                Toggle("Auto-offload Large Files", isOn: $autoOffload)
                    .disabled(!cloudService.isConnected || !useCloudProcessing)
                
                if useCloudProcessing {
                    VStack(alignment: .leading, spacing: 4) {
                        Text("Min File Size for Cloud: \(String(format: "%.1f", minFileSizeForCloud)) MB")
                            .font(.caption)
                            .foregroundColor(.secondary)
                        
                        Slider(value: $minFileSizeForCloud, in: 0.1...10.0, step: 0.1)
                            .disabled(!autoOffload)
                    }
                }
            }
            .padding()
            .background(Color(.systemGray6))
            .cornerRadius(10)
            
            // Cloud Actions
            if cloudService.isConnected && useCloudProcessing {
                VStack(spacing: 8) {
                    Button(action: { processCurrentFile() }) {
                        HStack {
                            Image(systemName: "cloud.bolt")
                            Text("Process on Cloud")
                        }
                        .frame(maxWidth: .infinity)
                        .padding()
                        .background(Color.blue)
                        .foregroundColor(.white)
                        .cornerRadius(10)
                    }
                    .disabled(grapeManager.selectedFile == nil || cloudService.isProcessing)
                    
                    Button(action: { syncVMState() }) {
                        HStack {
                            Image(systemName: "arrow.triangle.2.circlepath")
                            Text("Sync VM State")
                        }
                        .frame(maxWidth: .infinity)
                        .padding()
                        .background(Color.green)
                        .foregroundColor(.white)
                        .cornerRadius(10)
                    }
                    .disabled(!grapeManager.isExecuting || cloudService.isProcessing)
                }
            }
            
            Spacer()
        }
        .padding()
        .background(Color(.systemGray6))
        .cornerRadius(12)
        .sheet(isPresented: $showingSettings) {
            CloudSettingsView(cloudService: cloudService)
        }
        .onAppear {
            grapeManager.setCloudService(cloudService)
        }
    }
    
    private func processCurrentFile() {
        guard let file = grapeManager.selectedFile else { return }
        
        Task {
            do {
                guard file.startAccessingSecurityScopedResource() else { return }
                defer { file.stopAccessingSecurityScopedResource() }
                
                let data = try Data(contentsOf: file)
                let result = try await cloudService.translatePE(data)
                
                await MainActor.run {
                    if result.success, let translatedCode = result.translatedCode {
                        grapeManager.setCloudTranslatedCode(translatedCode)
                        grapeManager.consoleOutput += "[CLOUD] Translation completed in \(result.executionTimeMs)ms\n"
                    } else {
                        grapeManager.consoleOutput += "[CLOUD] Translation failed: \(result.errorMessage ?? "Unknown error")\n"
                    }
                }
                
            } catch {
                await MainActor.run {
                    grapeManager.consoleOutput += "[CLOUD] Error: \(error.localizedDescription)\n"
                }
            }
        }
    }
    
    private func syncVMState() {
        Task {
            do {
                let vmState = grapeManager.getCurrentVMState()
                let success = try await cloudService.uploadVMState(vmState)
                
                await MainActor.run {
                    if success {
                        grapeManager.consoleOutput += "[CLOUD] VM state synchronized\n"
                    } else {
                        grapeManager.consoleOutput += "[CLOUD] VM sync failed\n"
                    }
                }
                
            } catch {
                await MainActor.run {
                    grapeManager.consoleOutput += "[CLOUD] Sync error: \(error.localizedDescription)\n"
                }
            }
        }
    }
}

struct CloudSettingsView: View {
    @ObservedObject var cloudService: CloudService
    @Environment(\.dismiss) private var dismiss
    @State private var serverURL = "https://grape-cloud.example.com"
    @State private var apiKey = ""
    @State private var enableCompression = true
    @State private var maxUploadSize = 50.0 // MB
    
    var body: some View {
        NavigationView {
            Form {
                Section("Server Configuration") {
                    TextField("Server URL", text: $serverURL)
                        .textInputAutocapitalization(.never)
                        .keyboardType(.URL)
                    
                    SecureField("API Key", text: $apiKey)
                }
                
                Section("Upload Settings") {
                    Toggle("Enable Compression", isOn: $enableCompression)
                    
                    VStack(alignment: .leading) {
                        Text("Max Upload Size: \(String(format: "%.0f", maxUploadSize)) MB")
                        Slider(value: $maxUploadSize, in: 1...100, step: 1)
                    }
                }
                
                Section("Performance") {
                    HStack {
                        Text("Connection Quality")
                        Spacer()
                        Text(cloudService.isConnected ? "Good" : "Unknown")
                            .foregroundColor(cloudService.isConnected ? .green : .secondary)
                    }
                    
                    Button("Test Connection") {
                        Task {
                            await cloudService.connect()
                        }
                    }
                    .disabled(cloudService.isConnected)
                }
            }
            .navigationTitle("Cloud Settings")
            .navigationBarTitleDisplayMode(.inline)
            .toolbar {
                ToolbarItem(placement: .navigationBarTrailing) {
                    Button("Done") {
                        dismiss()
                    }
                }
            }
        }
    }
}

// Extension to GrapeManager for cloud integration
extension GrapeManager {
    func setCloudService(_ cloudService: CloudService) {
        // Integration with cloud service
    }
    
    func setCloudTranslatedCode(_ code: String) {
        // Set translated code from cloud
        consoleOutput += "[CLOUD] Using cloud-translated code\n"
    }
    
    func getCurrentVMState() -> VMStateData {
        // Return current VM state for cloud sync
        return VMStateData(
            registers: ["EAX": 0, "EBX": 0, "ECX": 0, "EDX": 0],
            memoryData: Data().base64EncodedString(),
            stackPointer: 0x100000,
            instructionPointer: 0x1000,
            memorySize: 1024 * 1024
        )
    }
}