import Foundation

class ExecutionEngine: ObservableObject {
    @Published var isRunning = false
    @Published var executionSpeed: Double = 1.0
    @Published var memoryUsage: Int = 0
    @Published var instructionCount: Int = 0
    @Published var currentInstruction: String = ""
    
    private var executionTimer: Timer?
    private let maxMemory = 1024 * 1024 // 1MB
    
    func startExecution() {
        guard !isRunning else { return }
        
        isRunning = true
        instructionCount = 0
        memoryUsage = 0
        
        executionTimer = Timer.scheduledTimer(withTimeInterval: 1.0 / executionSpeed, repeats: true) { _ in
            self.executeStep()
        }
    }
    
    func stopExecution() {
        isRunning = false
        executionTimer?.invalidate()
        executionTimer = nil
        currentInstruction = "Execution stopped"
    }
    
    func pauseExecution() {
        executionTimer?.invalidate()
        executionTimer = nil
        currentInstruction = "Execution paused"
    }
    
    func resumeExecution() {
        guard isRunning else { return }
        
        executionTimer = Timer.scheduledTimer(withTimeInterval: 1.0 / executionSpeed, repeats: true) { _ in
            self.executeStep()
        }
    }
    
    func setExecutionSpeed(_ speed: Double) {
        executionSpeed = max(0.1, min(10.0, speed))
        
        if isRunning {
            pauseExecution()
            resumeExecution()
        }
    }
    
    private func executeStep() {
        instructionCount += 1
        memoryUsage = min(maxMemory, memoryUsage + Int.random(in: 1...100))
        
        // Simulate instruction execution
        let instructions = ["MOV", "ADD", "SUB", "JMP", "CALL", "RET", "PUSH", "POP"]
        currentInstruction = instructions.randomElement() ?? "NOP"
        
        // Simulate program completion
        if instructionCount > 1000 {
            stopExecution()
        }
    }
    
    func getMemoryUsagePercentage() -> Double {
        return Double(memoryUsage) / Double(maxMemory) * 100.0
    }
    
    func reset() {
        stopExecution()
        instructionCount = 0
        memoryUsage = 0
        currentInstruction = "Ready"
    }
}