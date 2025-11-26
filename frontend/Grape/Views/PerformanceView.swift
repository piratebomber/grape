import SwiftUI
import Charts

struct PerformanceView: View {
    @ObservedObject var executionEngine: ExecutionEngine
    @State private var memoryHistory: [MemoryDataPoint] = []
    @State private var updateTimer: Timer?
    
    var body: some View {
        VStack(alignment: .leading, spacing: 20) {
            Text("Performance Monitor")
                .font(.title2)
                .fontWeight(.bold)
            
            // Real-time metrics
            HStack(spacing: 30) {
                MetricCard(
                    title: "Instructions",
                    value: "\(executionEngine.instructionCount)",
                    color: .blue
                )
                
                MetricCard(
                    title: "Memory",
                    value: String(format: "%.1f%%", executionEngine.getMemoryUsagePercentage()),
                    color: .orange
                )
                
                MetricCard(
                    title: "Speed",
                    value: String(format: "%.1fx", executionEngine.executionSpeed),
                    color: .green
                )
            }
            
            // Current instruction
            VStack(alignment: .leading, spacing: 8) {
                Text("Current Instruction")
                    .font(.headline)
                
                Text(executionEngine.currentInstruction)
                    .font(.system(.body, design: .monospaced))
                    .padding()
                    .frame(maxWidth: .infinity, alignment: .leading)
                    .background(Color(.systemGray6))
                    .cornerRadius(8)
            }
            
            // Memory usage chart
            VStack(alignment: .leading, spacing: 8) {
                Text("Memory Usage Over Time")
                    .font(.headline)
                
                if #available(iOS 16.0, *) {
                    Chart(memoryHistory) { dataPoint in
                        LineMark(
                            x: .value("Time", dataPoint.timestamp),
                            y: .value("Memory %", dataPoint.percentage)
                        )
                        .foregroundStyle(.orange)
                    }
                    .frame(height: 150)
                    .chartYScale(domain: 0...100)
                } else {
                    Rectangle()
                        .fill(Color(.systemGray5))
                        .frame(height: 150)
                        .overlay(
                            Text("Chart requires iOS 16+")
                                .foregroundColor(.secondary)
                        )
                }
            }
            
            // Execution speed control
            VStack(alignment: .leading, spacing: 8) {
                Text("Execution Speed")
                    .font(.headline)
                
                HStack {
                    Text("0.1x")
                        .font(.caption)
                    
                    Slider(
                        value: Binding(
                            get: { executionEngine.executionSpeed },
                            set: { executionEngine.setExecutionSpeed($0) }
                        ),
                        in: 0.1...10.0,
                        step: 0.1
                    )
                    
                    Text("10x")
                        .font(.caption)
                }
            }
        }
        .padding()
        .onAppear {
            startMonitoring()
        }
        .onDisappear {
            stopMonitoring()
        }
    }
    
    private func startMonitoring() {
        updateTimer = Timer.scheduledTimer(withTimeInterval: 0.5, repeats: true) { _ in
            updateMemoryHistory()
        }
    }
    
    private func stopMonitoring() {
        updateTimer?.invalidate()
        updateTimer = nil
    }
    
    private func updateMemoryHistory() {
        let dataPoint = MemoryDataPoint(
            timestamp: Date(),
            percentage: executionEngine.getMemoryUsagePercentage()
        )
        
        memoryHistory.append(dataPoint)
        
        // Keep only last 50 data points
        if memoryHistory.count > 50 {
            memoryHistory.removeFirst()
        }
    }
}

struct MetricCard: View {
    let title: String
    let value: String
    let color: Color
    
    var body: some View {
        VStack(alignment: .leading, spacing: 4) {
            Text(title)
                .font(.caption)
                .foregroundColor(.secondary)
            
            Text(value)
                .font(.title3)
                .fontWeight(.semibold)
                .foregroundColor(color)
        }
        .padding()
        .background(Color(.systemGray6))
        .cornerRadius(10)
    }
}

struct MemoryDataPoint: Identifiable {
    let id = UUID()
    let timestamp: Date
    let percentage: Double
}