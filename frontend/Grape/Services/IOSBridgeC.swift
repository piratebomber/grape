import Foundation

// C function exports for the bridge
@_cdecl("IOSBridge_storeUserPreference")
func IOSBridge_storeUserPreference(_ key: UnsafePointer<CChar>, _ value: UnsafePointer<CChar>) {
    let keyString = String(cString: key)
    let valueString = String(cString: value)
    IOSBridge.storeUserPreference(keyString, value: valueString)
}

@_cdecl("IOSBridge_showAlert")
func IOSBridge_showAlert(_ title: UnsafePointer<CChar>, _ message: UnsafePointer<CChar>) {
    let titleString = String(cString: title)
    let messageString = String(cString: message)
    IOSBridge.showAlert(titleString, message: messageString)
}

@_cdecl("IOSBridge_writeToDocuments")
func IOSBridge_writeToDocuments(_ filename: UnsafePointer<CChar>, _ data: UnsafeRawPointer, _ size: Int32) -> Int32 {
    let filenameString = String(cString: filename)
    let dataObj = Data(bytes: data, count: Int(size))
    return IOSBridge.writeToDocuments(filenameString, data: dataObj) ? 1 : 0
}