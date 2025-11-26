import SwiftUI

struct DebuggerView: View {
    @ObservedObject var grapeManager: GrapeManager
    @State private var breakpoints: [String] = []
    @State private var newBreakpoint = ""
    @State private var isStepMode = false
    @State private var isTraceEnabled = false
    @State private var registers: [String: String] = [:]
    @State private var memoryView = ""
    
    var body: some View {
        VStack(alignment: .leading, spacing: 15) {
            Text("Debugger")
                .font(.title2)
                .fontWeight(.bold)
            
            // Control Buttons
            HStack(spacing: 10) {
                Button(action: { toggleStepMode() }) {
                    HStack {
                        Image(systemName: isStepMode ? "pause.fill" : "play.fill")
                        Text(isStepMode ? "Continue" : "Step")
                    }
                    .padding(.horizontal, 12)
                    .padding(.vertical, 6)
                    .background(isStepMode ? Color.orange : Color.blue)
                    .foregroundColor(.white)
                    .cornerRadius(8)
                }
                
                Button(action: { toggleTrace() }) {
                    HStack {
                        Image(systemName: "eye")
                        Text("Trace")
                    }
                    .padding(.horizontal, 12)
                    .padding(.vertical, 6)
                    .background(isTraceEnabled ? Color.green : Color.gray)
                    .foregroundColor(.white)
                    .cornerRadius(8)
                }
                
                Button(action: { dumpMemory() }) {
                    HStack {
                        Image(systemName: "memorychip")
                        Text("Memory")
                    }
                    .padding(.horizontal, 12)
                    .padding(.vertical, 6)
                    .background(Color.purple)
                    .foregroundColor(.white)
                    .cornerRadius(8)
                }
            }
            
            // Breakpoints
            VStack(alignment: .leading, spacing: 8) {
                Text("Breakpoints")
                    .font(.headline)
                
                HStack {
                    TextField("Address (0x1000)", text: $newBreakpoint)
                        .textFieldStyle(RoundedBorderTextFieldStyle())
                    
                    Button("Add") {
                        addBreakpoint()
                    }
                    .padding(.horizontal, 12)
                    .padding(.vertical, 6)
                    .background(Color.green)
                    .foregroundColor(.white)
                    .cornerRadius(6)
                }
                
                ScrollView {
                    LazyVStack(alignment: .leading, spacing: 4) {
                        ForEach(breakpoints, id: \.self) { bp in
                            HStack {
                                Text(bp)
                                    .font(.system(.caption, design: .monospaced))
                                Spacer()
                                Button("Remove") {
                                    removeBreakpoint(bp)
                                }
                                .font(.caption)
                                .foregroundColor(.red)
                            }
                            .padding(.horizontal, 8)
                            .padding(.vertical, 4)
                            .background(Color(.systemGray6))
                            .cornerRadius(4)
                        }
                    }
                }
                .frame(height: 100)
            }
            
            // Registers
            VStack(alignment: .leading, spacing: 8) {
                Text("Registers")
                    .font(.headline)
                
                LazyVGrid(columns: Array(repeating: GridItem(.flexible()), count: 2), spacing: 8) {
                    ForEach(Array(registers.keys.sorted()), id: \.self) { reg in
                        HStack {
                            Text(reg)
                                .font(.system(.caption, design: .monospaced))
                                .fontWeight(.medium)
                            Spacer()
                            Text(registers[reg] ?? "0x00000000")
                                .font(.system(.caption, design: .monospaced))
                                .foregroundColor(.blue)
                        }
                        .padding(.horizontal, 8)
                        .padding(.vertical, 4)
                        .background(Color(.systemGray6))
                        .cornerRadius(4)
                    }
                }
            }
            
            // Memory View
            VStack(alignment: .leading, spacing: 8) {
                Text("Memory")
                    .font(.headline)
                
                ScrollView {
                    Text(memoryView)
                        .font(.system(.caption, design: .monospaced))
                        .frame(maxWidth: .infinity, alignment: .leading)
                }
                .frame(height: 120)
                .padding(8)
                .background(Color.black.opacity(0.9))
                .foregroundColor(.green)
                .cornerRadius(8)
            }
        }
        .padding()
        .background(Color(.systemGray6))
        .cornerRadius(12)
        .onAppear {
            initializeDebugger()
        }
    }
    
    private func toggleStepMode() {
        isStepMode.toggle()
        // Call debugger API
        GrapeBridge.callDebuggerAPI(isStepMode ? "step" : "continue")
    }
    
    private func toggleTrace() {
        isTraceEnabled.toggle()
        GrapeBridge.callDebuggerAPI("trace")
    }
    
    private func addBreakpoint() {
        if !newBreakpoint.isEmpty {
            breakpoints.append(newBreakpoint)
            GrapeBridge.setBreakpoint(newBreakpoint)
            newBreakpoint = ""
        }
    }
    
    private func removeBreakpoint(_ bp: String) {
        breakpoints.removeAll { $0 == bp }
        GrapeBridge.removeBreakpoint(bp)
    }
    
    private func dumpMemory() {
        memoryView = GrapeBridge.getMemoryDump()
    }
    
    private func initializeDebugger() {
        registers = [
            "EAX": "0x00000000",
            "EBX": "0x00000000", 
            "ECX": "0x00000000",
            "EDX": "0x00000000",
            "ESI": "0x00000000",
            "EDI": "0x00000000",
            "ESP": "0x00100000",
            "EBP": "0x00100000"
        ]
        
        // Start register update timer
        Timer.scheduledTimer(withTimeInterval: 1.0, repeats: true) { _ in
            if grapeManager.isExecuting {
                updateRegisters()
            }
        }
    }
    
    private func updateRegisters() {
        let newRegs = GrapeBridge.getRegisters()
        if !newRegs.isEmpty {
            registers = newRegs
        }
    }
}

extension GrapeBridge {
    static func callDebuggerAPI(_ command: String) {
        // Call C debugger plugin
        print("Debugger command: \(command)")
    }
    
    static func setBreakpoint(_ address: String) {
        print("Set breakpoint: \(address)")
    }
    
    static func removeBreakpoint(_ address: String) {
        print("Remove breakpoint: \(address)")
    }
    
    static func getMemoryDump() -> String {
        return """
        0x00001000: 48 89 E5 48 83 EC 10 89  H..H....
        0x00001008: 7D FC C7 45 F8 0A 00 00  }..E....
        0x00001010: 00 C7 45 F4 14 00 00 00  ..E.....
        0x00001018: 8B 45 F8 03 45 F4 89 45  .E..E..E
        0x00001020: F0 8B 45 F0 89 C6 48 8D  ..E...H.
        """
    }
    
    static func getRegisters() -> [String: String] {
        return [
            "EAX": String(format: "0x%08X", Int.random(in: 0...0xFFFFFFFF)),
            "EBX": String(format: "0x%08X", Int.random(in: 0...0xFFFFFFFF)),
            "ECX": String(format: "0x%08X", Int.random(in: 0...0xFFFFFFFF)),
            "EDX": String(format: "0x%08X", Int.random(in: 0...0xFFFFFFFF))
        ]
    }
}