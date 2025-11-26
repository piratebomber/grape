import Foundation
import Combine

class GrapeManager: ObservableObject {
    @Published var selectedFile: URL?
    @Published var isExecuting = false
    @Published var consoleOutput = "Ready to load Windows executable...\n"
    @Published var errorMessage: String?
    
    private var executionTimer: Timer?
    private let sandboxService = SandboxService()
    
    func selectFile(_ url: URL) {
        selectedFile = url
        consoleOutput += "Selected: \(url.lastPathComponent)\n"
    }
    
    private var securityMonitor: SecurityMonitor?
    
    func setSecurityMonitor(_ monitor: SecurityMonitor) {
        self.securityMonitor = monitor
    }
    
    func loadAndExecute() {
        guard let file = selectedFile else {
            setError("No file selected")
            return
        }
        
        guard file.startAccessingSecurityScopedResource() else {
            setError("Cannot access file")
            return
        }
        
        defer { file.stopAccessingSecurityScopedResource() }
        
        isExecuting = true
        securityMonitor?.startMonitoring()
        consoleOutput += "Loading \(file.lastPathComponent)...\n"
        
        Task {
            do {
                let result = try await sandboxService.loadExecutable(at: file)
                
                await MainActor.run {
                    if result.success {
                        consoleOutput += "Successfully loaded and translated executable\n"
                        executeProgram(result.translatedCode)
                    } else {
                        consoleOutput += "Error: \(result.errorMessage ?? "Unknown error")\n"
                        isExecuting = false
                    }
                }
            } catch {
                await MainActor.run {
                    setError("Failed to load executable: \(error.localizedDescription)")
                    isExecuting = false
                }
            }
        }
    }
    
    private func executeProgram(_ translatedCode: String?) {
        consoleOutput += "Starting execution in sandbox...\n"
        
        Task {
            do {
                let result = try await sandboxService.executeProgram(translatedCode)
                
                await MainActor.run {
                    if result.success {
                        consoleOutput += "Execution started successfully\n"
                        startConsoleMonitoring()
                    } else {
                        consoleOutput += "Execution failed: \(result.errorMessage ?? "Unknown error")\n"
                        isExecuting = false
                    }
                }
            } catch {
                await MainActor.run {
                    setError("Execution error: \(error.localizedDescription)")
                    isExecuting = false
                }
            }
        }
    }
    
    private func startConsoleMonitoring() {
        executionTimer = Timer.scheduledTimer(withTimeInterval: 0.5, repeats: true) { _ in
            Task {
                let output = await self.sandboxService.getConsoleOutput()
                let isRunning = await self.sandboxService.isRunning()
                
                await MainActor.run {
                    if !output.isEmpty && !self.consoleOutput.contains(output) {
                        self.consoleOutput += output
                    }
                    
                    if !isRunning && self.isExecuting {
                        self.consoleOutput += "\nProgram execution completed.\n"
                        self.stopExecution()
                    }
                }
            }
        }
    }
    
    func stopExecution() {
        isExecuting = false
        executionTimer?.invalidate()
        executionTimer = nil
        
        Task {
            await sandboxService.stopExecution()
            await MainActor.run {
                consoleOutput += "Execution stopped.\n"
            }
        }
    }
    
    private func setError(_ message: String) {
        errorMessage = message
        consoleOutput += "Error: \(message)\n"
    }
    
    func clearError() {
        errorMessage = nil
    }
}