import SwiftUI
import Charts

struct VisualizationView: View {
    @ObservedObject var grapeManager: GrapeManager
    @State private var executionTrace: [ExecutionPoint] = []
    @State private var memoryMap: [MemoryRegion] = []
    @State private var apiCalls: [APICall] = []
    @State private var selectedTab = 0
    
    var body: some View {
        VStack(alignment: .leading, spacing: 15) {
            Text("Execution Visualization")
                .font(.title2)
                .fontWeight(.bold)
            
            Picker("View", selection: $selectedTab) {
                Text("Trace").tag(0)
                Text("Memory").tag(1)
                Text("API Calls").tag(2)
            }
            .pickerStyle(SegmentedPickerStyle())
            
            switch selectedTab {
            case 0:
                ExecutionTraceView(trace: executionTrace)
            case 1:
                MemoryMapView(memoryMap: memoryMap)
            case 2:
                APICallsView(apiCalls: apiCalls)
            default:
                EmptyView()
            }
        }
        .padding()
        .background(Color(.systemGray6))
        .cornerRadius(12)
        .onAppear {
            loadVisualizationData()
        }
    }
    
    private func loadVisualizationData() {
        // Simulate loading visualization data
        executionTrace = [
            ExecutionPoint(address: 0x1000, instruction: "MOV EAX, 10", timestamp: Date()),
            ExecutionPoint(address: 0x1004, instruction: "ADD EAX, EBX", timestamp: Date().addingTimeInterval(1)),
            ExecutionPoint(address: 0x1008, instruction: "PUSH EAX", timestamp: Date().addingTimeInterval(2)),
            ExecutionPoint(address: 0x100C, instruction: "CALL 0x2000", timestamp: Date().addingTimeInterval(3))
        ]
        
        memoryMap = [
            MemoryRegion(address: 0x1000, size: 4096, type: "Code", accessCount: 15),
            MemoryRegion(address: 0x2000, size: 2048, type: "Data", accessCount: 8),
            MemoryRegion(address: 0x3000, size: 1024, type: "Stack", accessCount: 25)
        ]
        
        apiCalls = [
            APICall(name: "CreateFileA", timestamp: Date(), result: "Success"),
            APICall(name: "WriteFile", timestamp: Date().addingTimeInterval(1), result: "Success"),
            APICall(name: "MessageBoxA", timestamp: Date().addingTimeInterval(2), result: "Blocked")
        ]
    }
}

struct ExecutionTraceView: View {
    let trace: [ExecutionPoint]
    
    var body: some View {
        VStack(alignment: .leading, spacing: 8) {
            Text("Execution Flow")
                .font(.headline)
            
            if #available(iOS 16.0, *) {
                Chart(trace) { point in
                    LineMark(
                        x: .value("Time", point.timestamp),
                        y: .value("Address", point.address)
                    )
                    .foregroundStyle(.blue)
                }
                .frame(height: 150)
            } else {
                Rectangle()
                    .fill(Color(.systemGray5))
                    .frame(height: 150)
                    .overlay(Text("Chart requires iOS 16+"))
            }
            
            ScrollView {
                LazyVStack(alignment: .leading, spacing: 4) {
                    ForEach(trace) { point in
                        HStack {
                            Text(String(format: "0x%08X", point.address))
                                .font(.system(.caption, design: .monospaced))
                                .foregroundColor(.blue)
                            Text(point.instruction)
                                .font(.system(.caption, design: .monospaced))
                            Spacer()
                            Text(point.timestamp.formatted(.dateTime.hour().minute().second()))
                                .font(.caption2)
                                .foregroundColor(.secondary)
                        }
                        .padding(.horizontal, 8)
                        .padding(.vertical, 2)
                        .background(Color(.systemGray5))
                        .cornerRadius(4)
                    }
                }
            }
            .frame(height: 120)
        }
    }
}

struct MemoryMapView: View {
    let memoryMap: [MemoryRegion]
    
    var body: some View {
        VStack(alignment: .leading, spacing: 8) {
            Text("Memory Layout")
                .font(.headline)
            
            ScrollView {
                LazyVStack(spacing: 8) {
                    ForEach(memoryMap) { region in
                        VStack(alignment: .leading, spacing: 4) {
                            HStack {
                                Text(String(format: "0x%08X", region.address))
                                    .font(.system(.caption, design: .monospaced))
                                    .fontWeight(.medium)
                                Spacer()
                                Text(region.type)
                                    .font(.caption)
                                    .padding(.horizontal, 8)
                                    .padding(.vertical, 2)
                                    .background(region.typeColor)
                                    .foregroundColor(.white)
                                    .cornerRadius(4)
                            }
                            
                            HStack {
                                Text("Size: \(region.size) bytes")
                                    .font(.caption2)
                                    .foregroundColor(.secondary)
                                Spacer()
                                Text("Accesses: \(region.accessCount)")
                                    .font(.caption2)
                                    .foregroundColor(.secondary)
                            }
                            
                            ProgressView(value: Double(region.accessCount), total: 30.0)
                                .progressViewStyle(LinearProgressViewStyle(tint: region.typeColor))
                        }
                        .padding()
                        .background(Color(.systemGray5))
                        .cornerRadius(8)
                    }
                }
            }
            .frame(height: 200)
        }
    }
}

struct APICallsView: View {
    let apiCalls: [APICall]
    
    var body: some View {
        VStack(alignment: .leading, spacing: 8) {
            Text("API Call Timeline")
                .font(.headline)
            
            ScrollView {
                LazyVStack(alignment: .leading, spacing: 4) {
                    ForEach(apiCalls) { call in
                        HStack {
                            VStack(alignment: .leading, spacing: 2) {
                                Text(call.name)
                                    .font(.system(.caption, design: .monospaced))
                                    .fontWeight(.medium)
                                Text(call.timestamp.formatted(.dateTime.hour().minute().second()))
                                    .font(.caption2)
                                    .foregroundColor(.secondary)
                            }
                            
                            Spacer()
                            
                            Text(call.result)
                                .font(.caption)
                                .padding(.horizontal, 8)
                                .padding(.vertical, 2)
                                .background(call.result == "Success" ? Color.green : Color.red)
                                .foregroundColor(.white)
                                .cornerRadius(4)
                        }
                        .padding(.horizontal, 8)
                        .padding(.vertical, 4)
                        .background(Color(.systemGray5))
                        .cornerRadius(6)
                    }
                }
            }
            .frame(height: 200)
        }
    }
}

struct ExecutionPoint: Identifiable {
    let id = UUID()
    let address: UInt32
    let instruction: String
    let timestamp: Date
}

struct MemoryRegion: Identifiable {
    let id = UUID()
    let address: UInt32
    let size: Int
    let type: String
    let accessCount: Int
    
    var typeColor: Color {
        switch type {
        case "Code": return .blue
        case "Data": return .green
        case "Stack": return .orange
        default: return .gray
        }
    }
}

struct APICall: Identifiable {
    let id = UUID()
    let name: String
    let timestamp: Date
    let result: String
}