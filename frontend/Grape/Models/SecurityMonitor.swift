import Foundation

class SecurityMonitor: ObservableObject {
    @Published var threatLevel: ThreatLevel = .none
    @Published var blockedOperations: [BlockedOperation] = []
    @Published var allowedOperations: [AllowedOperation] = []
    @Published var isMonitoring = false
    
    enum ThreatLevel: String, CaseIterable {
        case none = "None"
        case low = "Low"
        case medium = "Medium"
        case high = "High"
        case critical = "Critical"
        
        var color: Color {
            switch self {
            case .none: return .green
            case .low: return .yellow
            case .medium: return .orange
            case .high: return .red
            case .critical: return .purple
            }
        }
    }
    
    struct BlockedOperation: Identifiable {
        let id = UUID()
        let timestamp: Date
        let operation: String
        let reason: String
        let threatLevel: ThreatLevel
    }
    
    struct AllowedOperation: Identifiable {
        let id = UUID()
        let timestamp: Date
        let operation: String
        let iosEquivalent: String
    }
    
    func startMonitoring() {
        isMonitoring = true
        threatLevel = .none
        blockedOperations.removeAll()
        allowedOperations.removeAll()
    }
    
    func stopMonitoring() {
        isMonitoring = false
    }
    
    func reportBlockedOperation(_ operation: String, reason: String, threat: ThreatLevel) {
        let blocked = BlockedOperation(
            timestamp: Date(),
            operation: operation,
            reason: reason,
            threatLevel: threat
        )
        
        blockedOperations.append(blocked)
        
        if threat.rawValue > threatLevel.rawValue {
            threatLevel = threat
        }
        
        // Keep only last 100 operations
        if blockedOperations.count > 100 {
            blockedOperations.removeFirst()
        }
    }
    
    func reportAllowedOperation(_ operation: String, iosEquivalent: String) {
        let allowed = AllowedOperation(
            timestamp: Date(),
            operation: operation,
            iosEquivalent: iosEquivalent
        )
        
        allowedOperations.append(allowed)
        
        // Keep only last 100 operations
        if allowedOperations.count > 100 {
            allowedOperations.removeFirst()
        }
    }
    
    func getThreatSummary() -> String {
        let blocked = blockedOperations.count
        let allowed = allowedOperations.count
        let total = blocked + allowed
        
        if total == 0 {
            return "No operations detected"
        }
        
        let blockedPercent = Double(blocked) / Double(total) * 100
        return String(format: "%.1f%% operations blocked (%d/%d)", blockedPercent, blocked, total)
    }
    
    func reset() {
        threatLevel = .none
        blockedOperations.removeAll()
        allowedOperations.removeAll()
    }
}