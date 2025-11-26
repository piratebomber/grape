import Foundation

class CloudService: ObservableObject {
    @Published var isConnected = false
    @Published var isProcessing = false
    @Published var connectionStatus = "Disconnected"
    @Published var processingProgress: Double = 0.0
    
    private let serverURL = "http://localhost:8080"
    private var sessionID: String?
    private var urlSession: URLSession
    
    init() {
        let config = URLSessionConfiguration.default
        config.timeoutIntervalForRequest = 30.0
        config.timeoutIntervalForResource = 300.0
        self.urlSession = URLSession(configuration: config)
    }
    
    func connect() async -> Bool {
        connectionStatus = "Connecting..."
        
        do {
            let connectRequest = CloudConnectRequest(deviceID: UIDevice.current.identifierForVendor?.uuidString ?? "unknown")
            let response: CloudConnectResponse = try await performRequest("/connect", body: connectRequest)
            
            sessionID = response.sessionID
            isConnected = true
            connectionStatus = "Connected"
            
            print("[CLOUD] Connected with session: \(response.sessionID)")
            return true
            
        } catch {
            connectionStatus = "Connection failed: \(error.localizedDescription)"
            isConnected = false
            return false
        }
    }
    
    func disconnect() async {
        guard let sessionID = sessionID else { return }
        
        do {
            let disconnectRequest = CloudDisconnectRequest(sessionID: sessionID)
            let _: CloudResponse = try await performRequest("/disconnect", body: disconnectRequest)
            
            self.sessionID = nil
            isConnected = false
            connectionStatus = "Disconnected"
            
        } catch {
            print("[CLOUD] Disconnect error: \(error)")
        }
    }
    
    func translatePE(_ peData: Data) async throws -> CloudTranslationResult {
        guard let sessionID = sessionID, isConnected else {
            throw CloudError.notConnected
        }
        
        isProcessing = true
        processingProgress = 0.0
        
        defer {
            isProcessing = false
            processingProgress = 0.0
        }
        
        do {
            let request = CloudTranslationRequest(
                sessionID: sessionID,
                peData: peData.base64EncodedString(),
                options: CloudTranslationOptions(
                    optimizationLevel: 2,
                    enableDebugging: true,
                    targetArchitecture: "arm64"
                )
            )
            
            // Start translation
            let startResponse: CloudTranslationStartResponse = try await performRequest("/translate/start", body: request)
            let taskID = startResponse.taskID
            
            // Poll for progress
            var completed = false
            while !completed {
                try await Task.sleep(nanoseconds: 1_000_000_000) // 1 second
                
                let progressRequest = CloudProgressRequest(sessionID: sessionID, taskID: taskID)
                let progressResponse: CloudProgressResponse = try await performRequest("/translate/progress", body: progressRequest)
                
                await MainActor.run {
                    processingProgress = progressResponse.progress
                }
                
                completed = progressResponse.completed
                
                if progressResponse.error != nil {
                    throw CloudError.translationFailed(progressResponse.error!)
                }
            }
            
            // Get final result
            let resultRequest = CloudResultRequest(sessionID: sessionID, taskID: taskID)
            let result: CloudTranslationResult = try await performRequest("/translate/result", body: resultRequest)
            
            return result
            
        } catch {
            throw CloudError.translationFailed(error.localizedDescription)
        }
    }
    
    func executeProgram(_ translatedCode: String, vmState: VMStateData) async throws -> CloudExecutionResult {
        guard let sessionID = sessionID, isConnected else {
            throw CloudError.notConnected
        }
        
        isProcessing = true
        
        defer {
            isProcessing = false
        }
        
        let request = CloudExecutionRequest(
            sessionID: sessionID,
            translatedCode: translatedCode,
            vmState: vmState
        )
        
        let result: CloudExecutionResult = try await performRequest("/execute", body: request)
        return result
    }
    
    func uploadVMState(_ vmState: VMStateData) async throws -> Bool {
        guard let sessionID = sessionID, isConnected else {
            throw CloudError.notConnected
        }
        
        let request = CloudVMStateRequest(sessionID: sessionID, vmState: vmState)
        let _: CloudResponse = try await performRequest("/vm/upload", body: request)
        
        return true
    }
    
    func downloadVMState() async throws -> VMStateData {
        guard let sessionID = sessionID, isConnected else {
            throw CloudError.notConnected
        }
        
        let request = CloudSessionRequest(sessionID: sessionID)
        let response: CloudVMStateResponse = try await performRequest("/vm/download", body: request)
        
        return response.vmState
    }
    
    private func performRequest<T: Codable, R: Codable>(_ endpoint: String, body: T) async throws -> R {
        guard let url = URL(string: serverURL + endpoint) else {
            throw CloudError.invalidURL
        }
        
        var request = URLRequest(url: url)
        request.httpMethod = "POST"
        request.setValue("application/json", forHTTPHeaderField: "Content-Type")
        request.setValue("GrapeClient/1.0", forHTTPHeaderField: "User-Agent")
        
        let jsonData = try JSONEncoder().encode(body)
        request.httpBody = jsonData
        
        let (data, response) = try await urlSession.data(for: request)
        
        guard let httpResponse = response as? HTTPURLResponse else {
            throw CloudError.invalidResponse
        }
        
        guard httpResponse.statusCode == 200 else {
            throw CloudError.serverError(httpResponse.statusCode)
        }
        
        let result = try JSONDecoder().decode(R.self, from: data)
        return result
    }
}

// MARK: - Data Models

struct CloudConnectRequest: Codable {
    let deviceID: String
}

struct CloudConnectResponse: Codable {
    let sessionID: String
    let serverVersion: String
}

struct CloudDisconnectRequest: Codable {
    let sessionID: String
}

struct CloudTranslationRequest: Codable {
    let sessionID: String
    let peData: String
    let options: CloudTranslationOptions
}

struct CloudTranslationOptions: Codable {
    let optimizationLevel: Int
    let enableDebugging: Bool
    let targetArchitecture: String
}

struct CloudTranslationStartResponse: Codable {
    let taskID: String
    let estimatedTime: Int
}

struct CloudProgressRequest: Codable {
    let sessionID: String
    let taskID: String
}

struct CloudProgressResponse: Codable {
    let progress: Double
    let completed: Bool
    let error: String?
}

struct CloudResultRequest: Codable {
    let sessionID: String
    let taskID: String
}

struct CloudTranslationResult: Codable {
    let success: Bool
    let translatedCode: String?
    let errorMessage: String?
    let executionTimeMs: Int
    let optimizations: [String]
}

struct CloudExecutionRequest: Codable {
    let sessionID: String
    let translatedCode: String
    let vmState: VMStateData
}

struct CloudExecutionResult: Codable {
    let success: Bool
    let consoleOutput: String
    let finalVMState: VMStateData
    let executionTimeMs: Int
}

struct VMStateData: Codable {
    let registers: [String: UInt32]
    let memoryData: String // Base64 encoded
    let stackPointer: UInt32
    let instructionPointer: UInt32
    let memorySize: Int
}

struct CloudVMStateRequest: Codable {
    let sessionID: String
    let vmState: VMStateData
}

struct CloudVMStateResponse: Codable {
    let vmState: VMStateData
}

struct CloudSessionRequest: Codable {
    let sessionID: String
}

struct CloudResponse: Codable {
    let success: Bool
    let message: String?
}

enum CloudError: Error, LocalizedError {
    case notConnected
    case invalidURL
    case invalidResponse
    case serverError(Int)
    case translationFailed(String)
    
    var errorDescription: String? {
        switch self {
        case .notConnected:
            return "Not connected to cloud service"
        case .invalidURL:
            return "Invalid server URL"
        case .invalidResponse:
            return "Invalid server response"
        case .serverError(let code):
            return "Server error: \(code)"
        case .translationFailed(let message):
            return "Translation failed: \(message)"
        }
    }
}