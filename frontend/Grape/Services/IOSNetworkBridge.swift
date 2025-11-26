import Foundation
import Network

@objc class IOSNetworkBridge: NSObject {
    static var connections: [Int32: NWConnection] = [:]
    static var listeners: [Int32: NWListener] = [:]
    
    @objc static func networkInit() -> Int32 {
        print("[iOS Network] Initialized")
        return 0
    }
    
    @objc static func networkCleanup() -> Int32 {
        connections.removeAll()
        listeners.removeAll()
        print("[iOS Network] Cleanup")
        return 0
    }
    
    @objc static func createSocket(_ sockId: Int32, family: Int32, type: Int32, protocol: Int32) {
        print("[iOS Network] Socket created: \(sockId)")
        // Socket creation is deferred until connect/bind
    }
    
    @objc static func connectSocket(_ socket: Int32, address: String, port: Int32) -> Int32 {
        let host = NWEndpoint.Host(address)
        let portEndpoint = NWEndpoint.Port(rawValue: UInt16(port)) ?? NWEndpoint.Port(80)
        
        let connection = NWConnection(host: host, port: portEndpoint, using: .tcp)
        connections[socket] = connection
        
        let semaphore = DispatchSemaphore(value: 0)
        var result: Int32 = -1
        
        connection.stateUpdateHandler = { state in
            switch state {
            case .ready:
                print("[iOS Network] Connected to \(address):\(port)")
                result = 0
                semaphore.signal()
            case .failed(let error):
                print("[iOS Network] Connection failed: \(error)")
                result = -1
                semaphore.signal()
            default:
                break
            }
        }
        
        connection.start(queue: .global())
        semaphore.wait()
        
        return result
    }
    
    @objc static func sendData(_ socket: Int32, data: Data) -> Int32 {
        guard let connection = connections[socket] else { return -1 }
        
        let semaphore = DispatchSemaphore(value: 0)
        var result: Int32 = -1
        
        connection.send(content: data, completion: .contentProcessed { error in
            if error == nil {
                result = Int32(data.count)
                print("[iOS Network] Sent \(data.count) bytes")
            } else {
                print("[iOS Network] Send failed: \(error!)")
                result = -1
            }
            semaphore.signal()
        })
        
        semaphore.wait()
        return result
    }
    
    @objc static func recvData(_ socket: Int32, buffer: UnsafeMutableRawPointer, length: Int32) -> Int32 {
        guard let connection = connections[socket] else { return -1 }
        
        let semaphore = DispatchSemaphore(value: 0)
        var result: Int32 = -1
        
        connection.receive(minimumIncompleteLength: 1, maximumLength: Int(length)) { data, _, isComplete, error in
            if let data = data, !data.isEmpty {
                let copyLength = min(data.count, Int(length))
                data.copyBytes(to: buffer.assumingMemoryBound(to: UInt8.self), count: copyLength)
                result = Int32(copyLength)
                print("[iOS Network] Received \(copyLength) bytes")
            } else if let error = error {
                print("[iOS Network] Receive failed: \(error)")
                result = -1
            }
            semaphore.signal()
        }
        
        semaphore.wait()
        return result
    }
    
    @objc static func bindSocket(_ socket: Int32, port: Int32) -> Int32 {
        let portEndpoint = NWEndpoint.Port(rawValue: UInt16(port)) ?? NWEndpoint.Port(8080)
        
        do {
            let listener = try NWListener(using: .tcp, on: portEndpoint)
            listeners[socket] = listener
            print("[iOS Network] Bound to port \(port)")
            return 0
        } catch {
            print("[iOS Network] Bind failed: \(error)")
            return -1
        }
    }
    
    @objc static func listenSocket(_ socket: Int32, backlog: Int32) -> Int32 {
        guard let listener = listeners[socket] else { return -1 }
        
        listener.newConnectionHandler = { connection in
            print("[iOS Network] New connection accepted")
            let newSocket = Int32(arc4random())
            connections[newSocket] = connection
            connection.start(queue: .global())
        }
        
        listener.start(queue: .global())
        print("[iOS Network] Listening with backlog \(backlog)")
        return 0
    }
    
    @objc static func closeSocket(_ socket: Int32) -> Int32 {
        if let connection = connections[socket] {
            connection.cancel()
            connections.removeValue(forKey: socket)
        }
        
        if let listener = listeners[socket] {
            listener.cancel()
            listeners.removeValue(forKey: socket)
        }
        
        print("[iOS Network] Socket closed: \(socket)")
        return 0
    }
}

// C function exports
@_cdecl("ios_network_init")
func ios_network_init() -> Int32 {
    return IOSNetworkBridge.networkInit()
}

@_cdecl("ios_network_cleanup")
func ios_network_cleanup() -> Int32 {
    return IOSNetworkBridge.networkCleanup()
}

@_cdecl("ios_create_socket")
func ios_create_socket(_ sockId: Int32, _ family: Int32, _ type: Int32, _ protocol: Int32) {
    IOSNetworkBridge.createSocket(sockId, family: family, type: type, protocol: protocol)
}

@_cdecl("ios_connect_socket")
func ios_connect_socket(_ socket: Int32, _ address: UnsafePointer<CChar>, _ port: Int32) -> Int32 {
    let addressString = String(cString: address)
    return IOSNetworkBridge.connectSocket(socket, address: addressString, port: port)
}

@_cdecl("ios_send_data")
func ios_send_data(_ socket: Int32, _ data: UnsafeRawPointer, _ length: Int32) -> Int32 {
    let dataObj = Data(bytes: data, count: Int(length))
    return IOSNetworkBridge.sendData(socket, data: dataObj)
}

@_cdecl("ios_recv_data")
func ios_recv_data(_ socket: Int32, _ buffer: UnsafeMutableRawPointer, _ length: Int32) -> Int32 {
    return IOSNetworkBridge.recvData(socket, buffer: buffer, length: length)
}

@_cdecl("ios_bind_socket")
func ios_bind_socket(_ socket: Int32, _ port: Int32) -> Int32 {
    return IOSNetworkBridge.bindSocket(socket, port: port)
}

@_cdecl("ios_listen_socket")
func ios_listen_socket(_ socket: Int32, _ backlog: Int32) -> Int32 {
    return IOSNetworkBridge.listenSocket(socket, backlog: backlog)
}

@_cdecl("ios_close_socket")
func ios_close_socket(_ socket: Int32) -> Int32 {
    return IOSNetworkBridge.closeSocket(socket)
}