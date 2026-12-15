import MetalKit

final class MetalView: MTKView {
    override init(frame frameRect: CGRect, device: MTLDevice?) {
        super.init(frame: frameRect, device: device ?? MTLCreateSystemDefaultDevice())
        preferredFramesPerSecond = 60
        clearColor = MTLClearColor(red: 0.04, green: 0.07, blue: 0.10, alpha: 1)
        isPaused = false
        enableSetNeedsDisplay = false
    }

    required init(coder: NSCoder) {
        super.init(coder: coder)
    }

    override func draw(_ rect: CGRect) {
        guard let drawable = currentDrawable,
              let renderPassDescriptor = currentRenderPassDescriptor,
              let commandBuffer = (device.flatMap { $0.makeCommandQueue()?.makeCommandBuffer() })
        else { return }

        if let encoder = commandBuffer.makeRenderCommandEncoder(descriptor: renderPassDescriptor) {
            encoder.endEncoding()
        }
        commandBuffer.present(drawable)
        commandBuffer.commit()
    }
}
