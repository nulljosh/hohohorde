// Ho Ho Horde on the wrist: the same core as every other shell. Touch to walk, tap to choose.
import SwiftUI
import WatchKit

@main
struct HoHoHordeWatch: App {
    var body: some Scene { WindowGroup { GameView() } }
}

final class Night: ObservableObject {
    @Published var picture: CGImage?
    private var w: Int32 = 0, h: Int32 = 0, hp: Int32 = 0
    private(set) var scale: CGFloat = 2

    init() {
        hh_boot(UInt32(truncatingIfNeeded: Int(Date().timeIntervalSince1970)))
        if let kept = UserDefaults.standard.data(forKey: "kept") {
            kept.withUnsafeBytes { hh_load($0.bindMemory(to: UInt8.self).baseAddress, Int32(kept.count)) }
        }
        if ProcessInfo.processInfo.arguments.contains("--bot") { hh_bot(1) }
    }

    /// About 200 art pixels across, whatever the watch.
    func fit(_ size: CGSize) {
        let k = WKInterfaceDevice.current().screenScale
        scale = max(1, (size.width * k / 200).rounded())
        w = Int32((size.width * k / scale).rounded(.up))
        h = Int32((size.height * k / scale).rounded(.up))
        hh_size(w, h)
        hh_safe(30, 6, 6, 6) // the clock and the round corners
    }

    func step() {
        guard w > 0 else { return }
        hh_tick(); hh_tick() // the core runs at 60, the watch draws at 30
        guard let frame = hh_frame() else { return }
        let bytes = Data(bytes: frame, count: Int(w * h) * 4)
        picture = CGDataProvider(data: bytes as CFData).flatMap {
            CGImage(width: Int(w), height: Int(h), bitsPerComponent: 8, bitsPerPixel: 32, bytesPerRow: Int(w) * 4,
                    space: CGColorSpaceCreateDeviceRGB(), bitmapInfo: CGBitmapInfo(rawValue: CGImageAlphaInfo.noneSkipLast.rawValue),
                    provider: $0, decode: nil, shouldInterpolate: false, intent: .defaultIntent)
        }
        let now = hh_look(Int32(HH_HP))
        if now < hp { WKInterfaceDevice.current().play(.click) }
        hp = now
    }

    func touch(_ p: CGPoint?) {
        guard let p else { hh_touch(-99, -99, 0); return }
        let k = WKInterfaceDevice.current().screenScale
        hh_touch(Int32(p.x * k / scale), Int32(p.y * k / scale), 1)
    }

    /// Wrist down: the night waits.
    func rest() {
        touch(nil); hh_keys(0); hh_tick()
        if hh_look(Int32(HH_SCENE)) == Int32(HH_PLAY) { hh_keys(UInt32(HH_B)); hh_tick(); hh_keys(0) }
        if hh_look(Int32(HH_SAVE_DIRTY)) != 0 {
            var bytes = [UInt8](repeating: 0, count: 64)
            let n = Int(hh_save(&bytes))
            UserDefaults.standard.set(Data(bytes.prefix(n)), forKey: "kept")
        }
    }
}

struct GameView: View {
    @StateObject private var night = Night()
    @Environment(\.scenePhase) private var phase
    private let clock = Timer.publish(every: 1.0 / 30, on: .main, in: .common).autoconnect()

    var body: some View {
        GeometryReader { g in
            ZStack(alignment: .topLeading) {
                Color.black
                if let picture = night.picture {
                    Image(decorative: picture, scale: WKInterfaceDevice.current().screenScale / night.scale)
                        .interpolation(.none)
                }
            }
            .frame(width: g.size.width, height: g.size.height)
            .clipped()
            .contentShape(Rectangle())
            .gesture(DragGesture(minimumDistance: 0)
                .onChanged { night.touch($0.location) }
                .onEnded { _ in night.touch(nil) })
            .onAppear { night.fit(g.size) }
        }
        .ignoresSafeArea()
        .accessibilityLabel("Ho Ho Horde")
        .onReceive(clock) { _ in if phase == .active { night.step() } }
        .onChange(of: phase) { _, now in if now != .active { night.rest() } }
    }
}
