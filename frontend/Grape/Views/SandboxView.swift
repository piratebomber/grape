import SwiftUI

struct SandboxView: View {
    @ObservedObject var grapeManager: GrapeManager
    @State private var showingDetails = false
    
    var body: some View {
        VStack(alignment: .leading, spacing: 15) {
            // Sandbox Status
            HStack {
                Text("Sandbox Status")
                    .font(.headline)
                Spacer()
                Button(action: {
                    showingDetails.toggle()
                }) {
                    Image(systemName: showingDetails ? "chevron.up" : "chevron.down")
                }
            }
            
            // Status Indicators
            VStack(alignment: .leading, spacing: 8) {
                StatusRow(title: "Virtual Machine", status: grapeManager.isExecuting ? "Running" : "Stopped", color: grapeManager.isExecuting ? .green : .gray)
                StatusRow(title: "Memory Usage", status: "1MB Allocated", color: .blue)
                StatusRow(title: "Security Level", status: "Sandboxed", color: .green)
            }
            
            if showingDetails {
                // Detailed Information
                VStack(alignment: .leading, spacing: 10) {
                    Divider()
                    
                    Text("Sandbox Details")
                        .font(.subheadline)
                        .fontWeight(.semibold)
                    
                    DetailRow(title: "Isolation Level", value: "Full Sandbox")
                    DetailRow(title: "File System Access", value: "Virtual Only")
                    DetailRow(title: "Network Access", value: "Disabled")
                    DetailRow(title: "Registry Access", value: "Emulated")
                    DetailRow(title: "Windows API", value: "Subset Emulated")
                }
                .transition(.opacity)
            }
        }
        .padding()
        .background(Color(.systemGray6))
        .cornerRadius(12)
        .animation(.easeInOut, value: showingDetails)
    }
}

struct StatusRow: View {
    let title: String
    let status: String
    let color: Color
    
    var body: some View {
        HStack {
            Circle()
                .fill(color)
                .frame(width: 8, height: 8)
            Text(title)
                .font(.caption)
            Spacer()
            Text(status)
                .font(.caption)
                .foregroundColor(.secondary)
        }
    }
}

struct DetailRow: View {
    let title: String
    let value: String
    
    var body: some View {
        HStack {
            Text(title)
                .font(.caption2)
                .foregroundColor(.secondary)
            Spacer()
            Text(value)
                .font(.caption2)
                .fontWeight(.medium)
        }
    }
}