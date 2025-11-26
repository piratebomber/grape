import Foundation

class GrapeBridge {
    
    static func loadExecutable(at path: String) -> ExecutionResult {
        let cResult = grape_load_exe(path)
        defer { grape_cleanup_result(cResult) }
        
        guard let result = cResult?.pointee else {
            return ExecutionResult(success: false, translatedCode: nil, errorMessage: "Failed to get result")
        }
        
        let success = result.success != 0
        let translatedCode = result.output != nil ? String(cString: result.output) : nil
        let errorMessage = result.error_message != nil ? String(cString: result.error_message) : nil
        
        return ExecutionResult(success: success, translatedCode: translatedCode, errorMessage: errorMessage)
    }
    
    static func executeProgram(_ translatedCode: String?) -> ExecutionResult {
        let cResult = grape_execute_program(translatedCode)
        defer { grape_cleanup_result(cResult) }
        
        guard let result = cResult?.pointee else {
            return ExecutionResult(success: false, translatedCode: nil, errorMessage: "Failed to execute")
        }
        
        let success = result.success != 0
        let output = result.output != nil ? String(cString: result.output) : nil
        let errorMessage = result.error_message != nil ? String(cString: result.error_message) : nil
        
        return ExecutionResult(success: success, translatedCode: output, errorMessage: errorMessage)
    }
    
    static func getConsoleOutput() -> String {
        let cResult = grape_get_console_output()
        defer { grape_cleanup_result(cResult) }
        
        guard let result = cResult?.pointee,
              let output = result.output else {
            return ""
        }
        
        return String(cString: output)
    }
    
    static func stopExecution() {
        grape_stop_execution()
    }
    
    static func isRunning() -> Bool {
        return grape_is_running() != 0
    }
}

// C function declarations
@_silgen_name("grape_load_exe")
func grape_load_exe(_ path: UnsafePointer<CChar>?) -> UnsafeMutablePointer<grape_result_t>?

@_silgen_name("grape_execute_program")
func grape_execute_program(_ code: UnsafePointer<CChar>?) -> UnsafeMutablePointer<grape_result_t>?

@_silgen_name("grape_get_console_output")
func grape_get_console_output() -> UnsafeMutablePointer<grape_result_t>?

@_silgen_name("grape_cleanup_result")
func grape_cleanup_result(_ result: UnsafeMutablePointer<grape_result_t>?)

@_silgen_name("grape_stop_execution")
func grape_stop_execution()

@_silgen_name("grape_is_running")
func grape_is_running() -> Int32

// C struct definition
struct grape_result_t {
    var output: UnsafeMutablePointer<CChar>?
    var success: Int32
    var error_message: UnsafeMutablePointer<CChar>?
}