import Foundation
import UIKit

@objc class IOSBridge: NSObject {
    
    @objc static func storeUserPreference(_ key: String, value: String) {
        UserDefaults.standard.set(value, forKey: key)
        UserDefaults.standard.synchronize()
    }
    
    @objc static func getUserPreference(_ key: String) -> String? {
        return UserDefaults.standard.string(forKey: key)
    }
    
    @objc static func showAlert(_ title: String, message: String) {
        DispatchQueue.main.async {
            guard let windowScene = UIApplication.shared.connectedScenes.first as? UIWindowScene,
                  let window = windowScene.windows.first,
                  let rootViewController = window.rootViewController else {
                return
            }
            
            let alert = UIAlertController(title: title, message: message, preferredStyle: .alert)
            alert.addAction(UIAlertAction(title: "OK", style: .default))
            
            var presentingVC = rootViewController
            while let presented = presentingVC.presentedViewController {
                presentingVC = presented
            }
            
            presentingVC.present(alert, animated: true)
        }
    }
    
    @objc static func writeToDocuments(_ filename: String, data: Data) -> Bool {
        guard let documentsPath = FileManager.default.urls(for: .documentDirectory, in: .userDomainMask).first else {
            return false
        }
        
        let fileURL = documentsPath.appendingPathComponent(filename)
        
        do {
            try data.write(to: fileURL)
            return true
        } catch {
            print("Failed to write file: \(error)")
            return false
        }
    }
    
    @objc static func readFromDocuments(_ filename: String) -> Data? {
        guard let documentsPath = FileManager.default.urls(for: .documentDirectory, in: .userDomainMask).first else {
            return nil
        }
        
        let fileURL = documentsPath.appendingPathComponent(filename)
        
        do {
            return try Data(contentsOf: fileURL)
        } catch {
            print("Failed to read file: \(error)")
            return nil
        }
    }
}