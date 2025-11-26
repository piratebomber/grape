import SwiftUI

struct SecurityView: View {
    @ObservedObject var securityMonitor: SecurityMonitor
    @State private var selectedTab = 0
    
    var body: some View {
        VStack(alignment: .leading, spacing: 15) {
            // Security Status Header
            HStack {
                VStack(alignment: .leading) {
                    Text("Security Status")
                        .font(.headline)
                    Text(securityMonitor.getThreatSummary())
                        .font(.caption)
                        .foregroundColor(.secondary)
                }
                
                Spacer()
                
                // Threat Level Indicator
                HStack {
                    Circle()
                        .fill(securityMonitor.threatLevel.color)
                        .frame(width: 12, height: 12)
                    Text(securityMonitor.threatLevel.rawValue)
                        .font(.caption)
                        .fontWeight(.semibold)
                }
                .padding(.horizontal, 12)
                .padding(.vertical, 6)
                .background(securityMonitor.threatLevel.color.opacity(0.1))
                .cornerRadius(15)
            }
            
            // Tab Selection
            Picker("Operations", selection: $selectedTab) {
                Text("Blocked (\(securityMonitor.blockedOperations.count))").tag(0)
                Text("Allowed (\(securityMonitor.allowedOperations.count))").tag(1)
            }
            .pickerStyle(SegmentedPickerStyle())
            
            // Operations List
            ScrollView {
                LazyVStack(spacing: 8) {
                    if selectedTab == 0 {
                        ForEach(securityMonitor.blockedOperations.reversed()) { operation in
                            BlockedOperationRow(operation: operation)
                        }
                    } else {
                        ForEach(securityMonitor.allowedOperations.reversed()) { operation in
                            AllowedOperationRow(operation: operation)
                        }
                    }
                }
            }
            .frame(height: 200)
        }
        .padding()
        .background(Color(.systemGray6))
        .cornerRadius(12)
    }
}

struct BlockedOperationRow: View {
    let operation: SecurityMonitor.BlockedOperation
    
    var body: some View {
        HStack {
            VStack(alignment: .leading, spacing: 2) {
                Text(operation.operation)
                    .font(.caption)
                    .fontWeight(.medium)
                Text(operation.reason)
                    .font(.caption2)
                    .foregroundColor(.secondary)
                Text(operation.timestamp.formatted(.dateTime.hour().minute().second()))
                    .font(.caption2)
                    .foregroundColor(.secondary)
            }
            
            Spacer()
            
            HStack {
                Image(systemName: "xmark.circle.fill")
                    .foregroundColor(.red)
                    .font(.caption)
                Text(operation.threatLevel.rawValue)
                    .font(.caption2)
                    .foregroundColor(operation.threatLevel.color)
            }
        }
        .padding(.horizontal, 8)
        .padding(.vertical, 4)
        .background(Color.red.opacity(0.05))
        .cornerRadius(6)
    }
}

struct AllowedOperationRow: View {
    let operation: SecurityMonitor.AllowedOperation
    
    var body: some View {
        HStack {
            VStack(alignment: .leading, spacing: 2) {
                Text(operation.operation)
                    .font(.caption)
                    .fontWeight(.medium)
                Text("→ \(operation.iosEquivalent)")
                    .font(.caption2)
                    .foregroundColor(.blue)
                Text(operation.timestamp.formatted(.dateTime.hour().minute().second()))
                    .font(.caption2)
                    .foregroundColor(.secondary)
            }
            
            Spacer()
            
            Image(systemName: "checkmark.circle.fill")
                .foregroundColor(.green)
                .font(.caption)
        }
        .padding(.horizontal, 8)
        .padding(.vertical, 4)
        .background(Color.green.opacity(0.05))
        .cornerRadius(6)
    }
}