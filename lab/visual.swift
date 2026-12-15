import AppKit
import CryptoKit

let pkgName = "EP0001-PPSA34056_00-GAME000000000000.pkg"
let app = Bundle.main.bundleURL
let root = app.deletingLastPathComponent()
let package = root.appendingPathComponent(pkgName)
let helper = app.appendingPathComponent("Contents/MacOS/demo-inicio")
let preview = CommandLine.arguments.contains("--preview")
let gold = NSColor(srgbRed:1,green:0.81,blue:0.28,alpha:1)
let night = NSColor(srgbRed:0.042,green:0.042,blue:0.135,alpha:1)
let art: [(UInt64,Int,String)] = [
 (23145596368,11645513,"41c84bbc7cf861d7e1f586524603b43b829bcc1527eedf916481502de36fab0d"),
 (23194662592,3272837,"be43674a295cd57b4f4066bf007a16532d711674526a9600e16cd02f9b511d3d"),
 (23158305872,11644568,"a6aa73561454b9780faba8239027baf8c6a717d8ab0ae2a8d5fbb87ff26d7853"),
 (23157779424,526435,"37f4f8cda163ea93b1976ab5bb8574e2d8342ea8cca103a4c42fe2884ad74b64")]
func artwork() throws -> [NSImage] {
    let f=try FileHandle(forReadingFrom:package)
    defer {try? f.close()}
    return try art.map { offset,count,hash in
        try f.seek(toOffset:offset)
        guard let data=try f.read(upToCount:count), data.count==count,
              SHA256.hash(data:data).map({String(format:"%02x",$0)}).joined()==hash,
              let img=NSImage(data:data) else {throw CocoaError(.fileReadCorruptFile)}
        return img
    }
}
func paintPanel(_ r:NSRect,_ color:NSColor,_ radius:CGFloat) {
    color.setFill()
    NSBezierPath(roundedRect:r,xRadius:radius,yRadius:radius).fill()
}
func label(_ text:String,_ x:CGFloat,_ y:CGFloat,_ size:CGFloat,_ color:NSColor = .white,_ weight:NSFont.Weight = .medium,_ center:Bool = true) {
    let attrs:[NSAttributedString.Key:Any] = [.font:NSFont.systemFont(ofSize:size,weight:weight),.foregroundColor:color]
    let s=text as NSString
    s.draw(at:NSPoint(x:x-(center ? s.size(withAttributes:attrs).width/2:0),y:y),withAttributes:attrs)
}
let button=NSRect(x:460,y:57,width:360,height:65)
let info=NSRect(x:1040,y:20,width:210,height:40)
let phases=["Imagem ELF","Relocações","Entrada","Biblioteca C simulada","Semáforos virtuais","Relógio simulado","Calibração","Memória"]
final class Screen:NSView {
    var images:[NSImage]=[]
    var showDetails=false
    var state=0 // 0 pronto, 1 em execução, 2 concluído, 3 falha
    var lines:[String]=[]
    var hover=false
    var hoveredInfo=false
    var scale:CGFloat {min(bounds.width/1280,bounds.height/720)}
    override var acceptsFirstResponder:Bool {true}
    override func draw(_ dirtyRect:NSRect) {
        night.setFill(); bounds.fill()
        let t=NSAffineTransform()
        t.translateX(by:(bounds.width-1280*scale)/2,yBy:(bounds.height-720*scale)/2)
        t.scale(by:scale); t.concat()
        let r=NSRect(x:0,y:0,width:1280,height:720)
        r.clip()
        NSGraphicsContext.current?.imageInterpolation = .high
        if images.isEmpty {
            label("Não foi possível ler a arte do jogo",640,386,32,gold,.bold)
            label("Mantenha o aplicativo ao lado do PKG original de Rayman Legends Retold.",640,334,21)
            return
        }
        images[state==2 ? 2:0].draw(in:r)
        if state != 2 {images[1].draw(in:r)}
        NSGradient(starting:night.withAlphaComponent(0.97),ending:night.withAlphaComponent(0))?.draw(in:NSRect(x:0,y:0,width:1280,height:235),angle:90)
        paintPanel(NSRect(x:28,y:655,width:248,height:38),night.withAlphaComponent(0.84),19)
        label("DEMO  /  INICIALIZAÇÃO PARCIAL",152,666,13,.white,.bold)
        if state==2 {
            paintPanel(NSRect(x:320,y:130,width:640,height:58),night.withAlphaComponent(0.9),16)
            label("Etapa 8 de 8 concluída   •   Pausa em 0x205DAC0",640,147,21,.white,.bold)
        }
        if state==3 {label("Falha na execução. Consulte o diagnóstico.",640,150,21,gold,.bold)}
        if state==1 {
            paintPanel(button,night.withAlphaComponent(0.9),32)
            label(lines.last ?? "Carregando o pacote…",640,80,17)
        } else {
            let b=hover ? button.insetBy(dx:-5,dy:-2):button
            paintPanel(b.offsetBy(dx:0,dy:-5),NSColor(srgbRed:0.75,green:0.32,blue:0.02,alpha:1),34)
            paintPanel(b,hover ? .white:gold,34)
            label(state==0 ? "Iniciar demonstração":"Executar novamente",640,75,24,night,.heavy)
        }
        label("Enter para iniciar   ·   F para tela cheia",640,17,16,.white,.semibold)
        label("Arte do PKG  •  Sistema simulado",166,30,15,.white,.semibold)
        paintPanel(info,hoveredInfo ? gold:night.withAlphaComponent(0.86),20)
        label(showDetails ? "D    Fechar painel":"D    Diagnóstico",1145,30,16,hoveredInfo ? night:.white,.bold)
        if showDetails {
            paintPanel(NSRect(x:558,y:206,width:692,height:423),night.withAlphaComponent(0.96),24)
            label("Inicialização experimental",590,568,27,gold,.bold,false)
            label("Interpretação e recompilação no Mac",590,535,17,.white,.medium,false)
            for i in phases.indices {
                let done=i<lines.count
                label(done ? lines[i] : "0"+String(i+1)+"   "+phases[i],590,487-CGFloat(i)*31,17,done ? .white:.lightGray,.medium,false)
            }
            label(state==3 ? "Execução interrompida. Consulte o relatório na pasta lab." : "Sem renderização 3D, áudio ou controles de jogo.",590,227,16,gold,.medium,false)
        }
    }
    func local(_ event:NSEvent)->NSPoint {
        let p=convert(event.locationInWindow,from:nil)
        return NSPoint(x:(p.x-bounds.midX)/scale+640,y:(p.y-bounds.midY)/scale+360)
    }
    override func mouseMoved(with e:NSEvent) {
        hover=button.contains(local(e)); hoveredInfo=info.contains(local(e))
        if hover || hoveredInfo {NSCursor.pointingHand.set()} else {NSCursor.arrow.set()}
        needsDisplay=true
    }
    override func mouseDown(with e:NSEvent) {
        if info.contains(local(e)) {showDetails.toggle();needsDisplay=true}
        else if button.contains(local(e)) {runBoot()}
    }
    override func keyDown(with e:NSEvent) {
        if e.isARepeat {return}
        switch e.keyCode {
        case 36,49,76:runBoot()
        case 2: showDetails.toggle(); needsDisplay=true
        case 3:window?.toggleFullScreen(nil)
        case 53:
            if showDetails {showDetails=false;needsDisplay=true}
            else if window?.styleMask.contains(.fullScreen)==true {window?.toggleFullScreen(nil)}
            else {window?.performClose(nil)}
        default:super.keyDown(with:e)
        }
    }
    func runBoot() {
        guard !images.isEmpty && state != 1 else {return}
        state=1;lines=[];needsDisplay=true
        DispatchQueue.global(qos:.userInitiated).async {
            let job=Process(),pipe=Pipe()
            job.executableURL=helper;job.arguments=[package.path]
            job.standardOutput=pipe;job.standardError=pipe
            var log="",progress:[String]=[],ok=false
            do {
                try job.run()
                while true {
                    let piece=pipe.fileHandleForReading.availableData
                    if piece.isEmpty {break}
                    log+=String(decoding:piece,as:UTF8.self)
                    progress=log.components(separatedBy:"\n").dropLast().filter{$0.hasPrefix("  0")}.map{$0.trimmingCharacters(in:.whitespaces)}
                    let snapshot=progress
                    DispatchQueue.main.async {self.lines=snapshot; self.needsDisplay=true}
                }
                job.waitUntilExit()
                ok=job.terminationStatus==0 && progress.count==phases.count && log.contains("0x205DAC0")
            } catch {log+=error.localizedDescription}
            let file=root.appendingPathComponent("lab/demo-visual-"+String(Int(Date().timeIntervalSince1970))+".txt")
            try? log.write(to:file,atomically:true,encoding:.utf8)
            let success=ok
            DispatchQueue.main.async {
                self.state=success ? 2:3
                self.showDetails=true;self.needsDisplay=true
                if preview { capture(self,"fim");exit(success ? 0:1) }
            }
        }
    }
}
func capture(_ view:Screen,_ name:String) {
    let rep=NSBitmapImageRep(bitmapDataPlanes:nil,pixelsWide:1280,pixelsHigh:720,bitsPerSample:8,samplesPerPixel:4,hasAlpha:true,isPlanar:false,colorSpaceName:.deviceRGB,bytesPerRow:0,bitsPerPixel:0)!
    NSGraphicsContext.saveGraphicsState()
    NSGraphicsContext.current=NSGraphicsContext(bitmapImageRep:rep)
    view.draw(view.bounds)
    NSGraphicsContext.restoreGraphicsState()
    try! rep.representation(using:.png,properties:[:])!.write(to:root.appendingPathComponent("lab/visual-"+name+".png"))
}
final class Controller:NSObject,NSApplicationDelegate {
    var window:NSWindow!
    func applicationDidFinishLaunching(_ note:Notification) {
        let rect=NSRect(x:0,y:0,width:1280,height:720)
        let view=Screen(frame:rect)
        do {view.images=try artwork();NSApp.applicationIconImage=view.images[3]}
        catch {if preview {print(error);exit(1)}}
        if preview {capture(view,"inicio");view.runBoot();return}
        window=NSWindow(contentRect:rect,styleMask:[.titled,.closable,.miniaturizable,.resizable],backing:.buffered,defer:false)
        window.title="Rayman Legends Retold  •  Demonstração de inicialização"
        window.contentView=view;window.acceptsMouseMovedEvents=true
        window.contentMinSize=NSSize(width:768,height:432)
        window.contentAspectRatio=rect.size
        window.setContentSize(NSSize(width:1024,height:576))
        window.center();window.makeKeyAndOrderFront(nil);window.makeFirstResponder(view)
        NSApp.activate(ignoringOtherApps:true)
    }
    func applicationShouldTerminateAfterLastWindowClosed(_ sender:NSApplication)->Bool {true}
}
let application=NSApplication.shared
let controller=Controller()
application.setActivationPolicy(preview ? .accessory:.regular)
application.delegate=controller
let menu=NSMenu(),item=NSMenuItem(),sub=NSMenu()
menu.addItem(item);item.submenu=sub
sub.addItem(withTitle:"Sair",action:#selector(NSApplication.terminate(_:)),keyEquivalent:"q")
application.mainMenu=menu
application.run()
