import UIKit
import SwiftUI

@objc class IOSGUIBridge: NSObject {
    static var windowViews: [Int: UIView] = [:]
    static var rootViewController: UIViewController?
    
    @objc static func createView(_ title: String?, x: Int32, y: Int32, width: Int32, height: Int32) {
        DispatchQueue.main.async {
            let view = UIView(frame: CGRect(x: CGFloat(x), y: CGFloat(y), width: CGFloat(width), height: CGFloat(height)))
            view.backgroundColor = .systemBackground
            view.layer.borderWidth = 1
            view.layer.borderColor = UIColor.systemGray.cgColor
            
            if let title = title {
                let label = UILabel(frame: CGRect(x: 5, y: 5, width: CGFloat(width-10), height: 30))
                label.text = title
                label.font = UIFont.systemFont(ofSize: 16, weight: .medium)
                view.addSubview(label)
            }
            
            let viewId = Int(arc4random())
            windowViews[viewId] = view
            
            if let rootVC = getRootViewController() {
                rootVC.view.addSubview(view)
            }
        }
    }
    
    @objc static func showView(_ viewId: Int32, show: Int32) {
        DispatchQueue.main.async {
            if let view = windowViews[Int(viewId)] {
                view.isHidden = show == 0
            }
        }
    }
    
    @objc static func updateView(_ viewId: Int32) {
        DispatchQueue.main.async {
            if let view = windowViews[Int(viewId)] {
                view.setNeedsDisplay()
            }
        }
    }
    
    @objc static func fillRect(_ x: Int32, y: Int32, width: Int32, height: Int32, color: Int32) {
        DispatchQueue.main.async {
            let rect = CGRect(x: CGFloat(x), y: CGFloat(y), width: CGFloat(width), height: CGFloat(height))
            let colorView = UIView(frame: rect)
            
            let r = CGFloat((color >> 16) & 0xFF) / 255.0
            let g = CGFloat((color >> 8) & 0xFF) / 255.0
            let b = CGFloat(color & 0xFF) / 255.0
            colorView.backgroundColor = UIColor(red: r, green: g, blue: b, alpha: 1.0)
            
            if let rootVC = getRootViewController() {
                rootVC.view.addSubview(colorView)
            }
        }
    }
    
    @objc static func drawText(_ text: String?, x: Int32, y: Int32, width: Int32, height: Int32) {
        DispatchQueue.main.async {
            guard let text = text else { return }
            
            let label = UILabel(frame: CGRect(x: CGFloat(x), y: CGFloat(y), width: CGFloat(width), height: CGFloat(height)))
            label.text = text
            label.font = UIFont.systemFont(ofSize: 14)
            label.numberOfLines = 0
            
            if let rootVC = getRootViewController() {
                rootVC.view.addSubview(label)
            }
        }
    }
    
    @objc static func processEvents() {
        DispatchQueue.main.async {
            // Process UI events
            RunLoop.current.run(until: Date(timeIntervalSinceNow: 0.01))
        }
    }
    
    private static func getRootViewController() -> UIViewController? {
        if let windowScene = UIApplication.shared.connectedScenes.first as? UIWindowScene,
           let window = windowScene.windows.first {
            return window.rootViewController
        }
        return nil
    }
}

// C function exports
@_cdecl("ios_create_view")
func ios_create_view(_ title: UnsafePointer<CChar>?, _ x: Int32, _ y: Int32, _ width: Int32, _ height: Int32) {
    let titleString = title != nil ? String(cString: title!) : nil
    IOSGUIBridge.createView(titleString, x: x, y: y, width: width, height: height)
}

@_cdecl("ios_show_view")
func ios_show_view(_ viewId: Int32, _ show: Int32) {
    IOSGUIBridge.showView(viewId, show: show)
}

@_cdecl("ios_update_view")
func ios_update_view(_ viewId: Int32) {
    IOSGUIBridge.updateView(viewId)
}

@_cdecl("ios_fill_rect")
func ios_fill_rect(_ x: Int32, _ y: Int32, _ width: Int32, _ height: Int32, _ color: Int32) {
    IOSGUIBridge.fillRect(x, y: y, width: width, height: height, color: color)
}

@_cdecl("ios_draw_text")
func ios_draw_text(_ text: UnsafePointer<CChar>?, _ x: Int32, _ y: Int32, _ width: Int32, _ height: Int32) {
    let textString = text != nil ? String(cString: text!) : nil
    IOSGUIBridge.drawText(textString, x: x, y: y, width: width, height: height)
}

@_cdecl("ios_process_events")
func ios_process_events() {
    IOSGUIBridge.processEvents()
}