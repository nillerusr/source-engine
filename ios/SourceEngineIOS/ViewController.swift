import UIKit
import MetalKit

final class ViewController: UIViewController {
    private let statusLabel = UILabel()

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

        statusLabel.text = "SOURCE ENGINE iOS\nARM64 launcher scaffold"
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
        movementPad.center = CGPoint(
            x: 95,
            y: view.bounds.height - view.safeAreaInsets.bottom - 105
        )
        movementPad.autoresizingMask = [.flexibleRightMargin, .flexibleTopMargin]
        view.addSubview(movementPad)

        let actionStack = UIStackView()
        actionStack.axis = .vertical
        actionStack.spacing = 12
        actionStack.translatesAutoresizingMaskIntoConstraints = false
        ["JUMP", "CROUCH", "USE", "FIRE"].forEach { title in
            let button = makeButton(title: title)
            actionStack.addArrangedSubview(button)
        }
        view.addSubview(actionStack)

        NSLayoutConstraint.activate([
            actionStack.trailingAnchor.constraint(equalTo: view.safeAreaLayoutGuide.trailingAnchor, constant: -12),
            actionStack.bottomAnchor.constraint(
                equalTo: view.safeAreaLayoutGuide.bottomAnchor,
                constant: -18
            )
        ])
    }

    private func makeControl(title: String, width: CGFloat) -> UIView {
        let control = UIView(frame: CGRect(x: 0, y: 0, width: width, height: width))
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

    private func makeButton(title: String) -> UIButton {
        var configuration = UIButton.Configuration.tinted()
        configuration.title = title
        configuration.baseForegroundColor = .white
        configuration.contentInsets = NSDirectionalEdgeInsets(top: 12, leading: 12, bottom: 12, trailing: 12)

        let button = UIButton(configuration: configuration)
        button.backgroundColor = UIColor.white.withAlphaComponent(0.12)
        button.layer.cornerRadius = 10
        button.titleLabel?.font = .monospacedSystemFont(ofSize: 13, weight: .bold)
        button.isEnabled = false
        return button
    }
}
