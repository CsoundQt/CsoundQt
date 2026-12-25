import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

Item {
    id: controls
    Layout.minimumHeight: channelSpinBox.height

    property int initialChannel: 1
    property int initialVelocity: 64
    property int initialOctave: 5
    property bool initialClickPositionVelocity: false
    property bool darkMode: false

    signal pitchBend(int channel, int value)

    property int channel: channelSpinBox.value
    property int velocity: velocitySpinBox.value
    property int octave: octaveSpinBox.value
    property bool clickPositionVelocity: clickPositionVelocityCheckBox.checked


    RowLayout {
        spacing: 12
        anchors.fill: parent

        // Each label stays attached to its spin box; the outer spacing only
        // separates the groups.
        RowLayout {
            spacing: 4
            Label {
                text: qsTr("Chan")
            }
            SpinBox {
                id: channelSpinBox
                Layout.preferredWidth: 50
                Layout.maximumWidth: 50
                from: 1
                to: 16
                value: initialChannel
                editable: true
                Keys.forwardTo: controls // to forward them further to keyboard to be able to play wrom computer keys
            }
        }

        RowLayout {
            spacing: 4
            Label {
                text: qsTr("Vel")
            }
            SpinBox {
                id: velocitySpinBox
                Layout.preferredWidth: 50
                Layout.maximumWidth: 50
                editable: true
                from: 1
                to: 127
                value: initialVelocity
                Keys.forwardTo: controls
            }
        }

        RowLayout {
            spacing: 4
            Label {
                text: qsTr("Octave")
            }
            SpinBox {
                id: octaveSpinBox
                Layout.preferredWidth: 50
                Layout.maximumWidth: 50
                editable: true
                from: 0
                to: 12
                value: initialOctave
                Keys.forwardTo: controls
            }
        }

        // Keep the controls left-aligned when the window is widened.
        Item { Layout.fillWidth: true }

        RowLayout {
            spacing: 4
            Label {
                text: qsTr("Bend")
            }
            Slider {
                id: pitchBendSlider
                Layout.preferredWidth: 140
                Layout.maximumWidth: 140
                Layout.preferredHeight: 28
                from: -8192
                to: 8191
                value: 0
                stepSize: 1
                snapMode: Slider.SnapAlways
                live: true
                Keys.forwardTo: controls
                onValueChanged: controls.pitchBend(controls.channel,
                                                    Math.round(value))
                onPressedChanged: {
                    if (pressed) {
                        returnToCenter.stop()
                    } else {
                        returnToCenter.restart()
                    }
                }
                background: Rectangle {
                    x: pitchBendSlider.leftPadding
                    y: pitchBendSlider.topPadding
                       + pitchBendSlider.availableHeight / 2 - height / 2
                    width: pitchBendSlider.availableWidth
                    height: 4
                    radius: 2
                    color: controls.darkMode ? "#43484d" : "#c7c7c7"
                    Rectangle {
                        anchors.centerIn: parent
                        width: 2
                        height: 12
                        radius: 1
                        color: controls.darkMode ? "#8a9096" : "#777777"
                    }
                }
                handle: Rectangle {
                    x: pitchBendSlider.leftPadding
                       + pitchBendSlider.visualPosition
                         * (pitchBendSlider.availableWidth - width)
                    y: pitchBendSlider.topPadding
                       + pitchBendSlider.availableHeight / 2 - height / 2
                    width: 14
                    height: 14
                    radius: 7
                    color: pitchBendSlider.pressed ? "#ff9a2e" : "#f57c00"
                    border.width: 1
                    border.color: controls.darkMode ? "#181a1c" : "#5a2c00"
                }
                NumberAnimation {
                    id: returnToCenter
                    target: pitchBendSlider
                    property: "value"
                    to: 0
                    duration: 120
                    easing.type: Easing.OutCubic
                }
            }
        }

        CheckBox {
            id: clickPositionVelocityCheckBox
            text: qsTr("Click→Velocity")
            ToolTip.text: qsTr("The vertical position of the mouse click determines the velocity of the key")
            ToolTip.visible: hovered
            ToolTip.delay: 500
            checked: controls.initialClickPositionVelocity
            Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
            Keys.forwardTo: controls
        }
    }
}
