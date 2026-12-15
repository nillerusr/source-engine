import UIKit
import MetalKit

final class ViewController: UIViewController {
    private let statusLabel = UILabel()
    private var touchIdentifiers: [ObjectIdentifier: Int32] = [:]

    override func viewDidLoad() {
        super.viewDidLoad()
        view.backgroundColor = .black
        view.isMultipleTouchEnabled = true

        let metalView: UIView
        if MTLCreateSystemDefaultDevice() != nil {
            metalView = MetalView(frame: view.bounds)
        } else {
            let fallback = UIView(frame: view.bounds)
            fallback.backgroundColor = UIColor(red: 0.04, green: 0.07, blue: 0.10, alpha: 1)
            metalView = fallback
        }
        metalView.frame = view.bounds
        metalView.autoresizingMask = [.flexibleWidth, .flexibleHeight]
        view.addSubview(metalView)

        statusLabel.text = "SOURCE ENGINE iOS\nSDL event queue \(SourceEngineIOSHasSDLEventQueue() != 0 ? "ready" : "waiting for engine")"
        statusLabel.numberOfLines = 0
        statusLabel.textAlignment = .center
        statusLabel.textColor = .white
        statusLabel.font = .monospacedSystemFont(ofSize: 16, weight: .semibold)
        statusLabel.translatesAutoresizingMaskIntoConstraints = false
        view.addSubview(statusLabel)

        NSLayoutConstraint.activate([
            statusLabel.centerXAnchor.constraint(equalTo: view.centerXAnchor),
            statusLabel.topAnchor.constraint(equalTo: view.safeAreaLayoutGuide.topAnchor, constant: 20)
        ])

        addTouchControls()
    }

    private func addTouchControls() {
        let movementPad = makeControl(title: "MOVE", width: 150)
        movementPad.onTouch = { [weak self] control, touch, action, location, previousLocation in
            self?.handleTouch(
                control: control,
                touch: touch,
                action: action,
                location: location,
                previousLocation: previousLocation
            )
        }
        movementPad.center = CGPoint(
            x: 95,
            y: view.bounds.height - view.safeAreaInsets.bottom - 105
        )
        movementPad.autoresizingMask = [.flexibleRightMargin, .flexibleTopMargin]
        view.addSubview(movementPad)

        let actions: [(title: String, x: CGFloat, y: CGFloat)] = [
            ("USE", 0.94, 0.32),
            ("JUMP", 0.94, 0.57),
            ("CROUCH", 0.94, 0.85),
            ("FIRE", 0.82, 0.69)
        ]
        actions.forEach { action in
            let button = makeButton(title: action.title)
            button.onTouch = { [weak self] control, touch, action, location, previousLocation in
                self?.handleTouch(
                    control: control,
                    touch: touch,
                    action: action,
                    location: location,
                    previousLocation: previousLocation
                )
            }
            button.translatesAutoresizingMaskIntoConstraints = false
            view.addSubview(button)
            NSLayoutConstraint.activate([
                button.centerXAnchor.constraint(
                    equalTo: view.leadingAnchor,
                    constant: view.bounds.width * action.x
                ),
                button.centerYAnchor.constraint(
                    equalTo: view.topAnchor,
                    constant: view.bounds.height * action.y
                ),
                button.widthAnchor.constraint(equalToConstant: view.bounds.width * 0.12),
                button.heightAnchor.constraint(equalToConstant: view.bounds.height * 0.213333)
            ])
        }
    }

    private func makeControl(title: String, width: CGFloat) -> TouchInputView {
        let control = TouchInputView(frame: CGRect(x: 0, y: 0, width: width, height: width))
        control.backgroundColor = UIColor.white.withAlphaComponent(0.12)
        control.layer.borderColor = UIColor.white.withAlphaComponent(0.30).cgColor
        control.layer.borderWidth = 2
        control.layer.cornerRadius = width / 2

        let label = UILabel()
        label.text = title
        label.textColor = UIColor.white.withAlphaComponent(0.8)
        label.font = .monospacedSystemFont(ofSize: 14, weight: .bold)
        label.textAlignment = .center
        label.translatesAutoresizingMaskIntoConstraints = false
        control.addSubview(label)
        NSLayoutConstraint.activate([
            label.centerXAnchor.constraint(equalTo: control.centerXAnchor),
            label.centerYAnchor.constraint(equalTo: control.centerYAnchor)
        ])
        return control
    }

    private func makeButton(title: String) -> TouchInputView {
        let button = TouchInputView(frame: .zero)
        button.backgroundColor = UIColor.white.withAlphaComponent(0.12)
        button.layer.cornerRadius = 10
        let label = UILabel()
        label.text = title
        label.textColor = .white
        label.font = .monospacedSystemFont(ofSize: 13, weight: .bold)
        label.textAlignment = .center
        label.translatesAutoresizingMaskIntoConstraints = false
        button.addSubview(label)
        NSLayoutConstraint.activate([
            label.leadingAnchor.constraint(equalTo: button.leadingAnchor, constant: 12),
            label.trailingAnchor.constraint(equalTo: button.trailingAnchor, constant: -12),
            label.topAnchor.constraint(equalTo: button.topAnchor, constant: 12),
            label.bottomAnchor.constraint(equalTo: button.bottomAnchor, constant: -12)
        ])
        return button
    }

    private func handleTouch(
        control: TouchInputView,
        touch: UITouch,
        action: Int32,
        location: CGPoint,
        previousLocation: CGPoint
    ) {
        let key = ObjectIdentifier(touch)
        let fingerID: Int32

        if action == SOURCE_ENGINE_IOS_TOUCH_DOWN {
            guard let availableID = (0..<SOURCE_ENGINE_IOS_MAX_TOUCHES).first(where: { candidate in
                !touchIdentifiers.values.contains(candidate)
            }) else {
                return
            }
            fingerID = availableID
            touchIdentifiers[key] = availableID
        } else {
            guard let existingID = touchIdentifiers[key] else {
                return
            }
            fingerID = existingID
        }

        let point = control.convert(location, to: view)
        let previousPoint = control.convert(previousLocation, to: view)
        let width = max(view.bounds.width, 1)
        let height = max(view.bounds.height, 1)
        let dx = action == SOURCE_ENGINE_IOS_TOUCH_MOTION ? (point.x - previousPoint.x) / width : 0
        let dy = action == SOURCE_ENGINE_IOS_TOUCH_MOTION ? (point.y - previousPoint.y) / height : 0

        let eventAccepted = SourceEngineIOSPostTouchEvent(
            action,
            fingerID,
            Float(point.x / width),
            Float(point.y / height),
            Float(dx),
            Float(dy)
        )

        if action == SOURCE_ENGINE_IOS_TOUCH_UP {
            touchIdentifiers.removeValue(forKey: key)
        }

        if eventAccepted != 0 {
            statusLabel.text = "SOURCE ENGINE iOS\nSDL touch events queued"
        } else if SourceEngineIOSHasSDLEventQueue() != 0 {
            statusLabel.text = "SOURCE ENGINE iOS\nSDL touch event rejected"
        }
    }
}

private final class TouchInputView: UIView {
    typealias TouchHandler = (TouchInputView, UITouch, Int32, CGPoint, CGPoint) -> Void

    var onTouch: TouchHandler?
    private var previousLocations: [ObjectIdentifier: CGPoint] = [:]

    override init(frame: CGRect) {
        super.init(frame: frame)
        isMultipleTouchEnabled = true
    }

    required init?(coder: NSCoder) {
        super.init(coder: coder)
        isMultipleTouchEnabled = true
    }

    override func touchesBegan(_ touches: Set<UITouch>, with event: UIEvent?) {
        super.touchesBegan(touches, with: event)
        for touch in touches {
            send(touch, action: SOURCE_ENGINE_IOS_TOUCH_DOWN)
        }
    }

    override func touchesMoved(_ touches: Set<UITouch>, with event: UIEvent?) {
        super.touchesMoved(touches, with: event)
        for touch in touches {
            send(touch, action: SOURCE_ENGINE_IOS_TOUCH_MOTION)
        }
    }

    override func touchesEnded(_ touches: Set<UITouch>, with event: UIEvent?) {
        super.touchesEnded(touches, with: event)
        for touch in touches {
            send(touch, action: SOURCE_ENGINE_IOS_TOUCH_UP)
        }
    }

    override func touchesCancelled(_ touches: Set<UITouch>, with event: UIEvent?) {
        super.touchesCancelled(touches, with: event)
        for touch in touches {
            send(touch, action: SOURCE_ENGINE_IOS_TOUCH_UP)
        }
    }

    private func send(_ touch: UITouch, action: Int32) {
        let key = ObjectIdentifier(touch)
        let location = touch.location(in: self)
        let previous = previousLocations[key] ?? location
        onTouch?(self, touch, action, location, previous)

        if action == SOURCE_ENGINE_IOS_TOUCH_UP {
            previousLocations.removeValue(forKey: key)
        } else {
            previousLocations[key] = location
        }
    }
}
