import Foundation

struct ExecutionResult {
    let success: Bool
    let translatedCode: String?
    let errorMessage: String?
}

actor SandboxService {
    private var isCurrentlyRunning = false
    
    func loadExecutable(at url: URL) async throws -> ExecutionResult {
        return try await withCheckedThrowingContinuation { continuation in
            DispatchQueue.global(qos: .userInitiated).async {
                let result = GrapeBridge.loadExecutable(at: url.path)
                continuation.resume(returning: result)
            }
        }
    }
    
    func executeProgram(_ translatedCode: String?) async throws -> ExecutionResult {
        isCurrentlyRunning = true
        
        return try await withCheckedThrowingContinuation { continuation in
            DispatchQueue.global(qos: .userInitiated).async {
                let result = GrapeBridge.executeProgram(translatedCode)
                continuation.resume(returning: result)
            }
        }
    }
    
    func getConsoleOutput() async -> String {
        return await withCheckedContinuation { continuation in
            DispatchQueue.global(qos: .utility).async {
                let output = GrapeBridge.getConsoleOutput()
                continuation.resume(returning: output)
            }
        }
    }
    
    func stopExecution() async {
        isCurrentlyRunning = false
        await withCheckedContinuation { continuation in
            DispatchQueue.global(qos: .utility).async {
                GrapeBridge.stopExecution()
                continuation.resume(returning: ())
            }
        }
    }
    
    func isRunning() async -> Bool {
        return await withCheckedContinuation { continuation in
            DispatchQueue.global(qos: .utility).async {
                let running = GrapeBridge.isRunning() && self.isCurrentlyRunning
                continuation.resume(returning: running)
            }
        }
    }
}