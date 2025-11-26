import SwiftUI

struct ConsoleView: View {
    @ObservedObject var grapeManager: GrapeManager
    @State private var autoScroll = true
    
    var body: some View {
        VStack(alignment: .leading, spacing: 10) {
            // Console Header
            HStack {
                Text("Console Output")
                    .font(.headline)
                
                Spacer()
                
                Button(action: {
                    clearConsole()
                }) {
                    Image(systemName: "trash")
                        .foregroundColor(.red)
                }
                
                Button(action: {
                    autoScroll.toggle()
                }) {
                    Image(systemName: autoScroll ? "arrow.down.circle.fill" : "arrow.down.circle")
                        .foregroundColor(autoScroll ? .blue : .gray)
                }
            }
            
            // Console Content
            ScrollView {
                ScrollViewReader { proxy in
                    VStack(alignment: .leading, spacing: 2) {
                        ForEach(consoleLines, id: \.self) { line in
                            HStack {
                                Text(line)
                                    .font(.system(.caption, design: .monospaced))
                                    .foregroundColor(lineColor(for: line))
                                Spacer()
                            }
                        }
                    }
                    .padding(8)
                    .frame(maxWidth: .infinity, alignment: .leading)
                    .id("console-bottom")
                    .onChange(of: grapeManager.consoleOutput) { _ in
                        if autoScroll {
                            withAnimation(.easeOut(duration: 0.3)) {
                                proxy.scrollTo("console-bottom", anchor: .bottom)
                            }
                        }
                    }
                }
            }
            .frame(height: 250)
            .background(Color.black.opacity(0.9))
            .cornerRadius(8)
            .overlay(
                RoundedRectangle(cornerRadius: 8)
                    .stroke(Color.gray.opacity(0.3), lineWidth: 1)
            )
        }
    }
    
    private var consoleLines: [String] {
        grapeManager.consoleOutput.components(separatedBy: .newlines)
    }
    
    private func lineColor(for line: String) -> Color {
        if line.lowercased().contains("error") {
            return .red
        } else if line.lowercased().contains("warning") {
            return .orange
        } else if line.lowercased().contains("success") {
            return .green
        } else {
            return .white
        }
    }
    
    private func clearConsole() {
        grapeManager.consoleOutput = "Console cleared.\n"
    }
}