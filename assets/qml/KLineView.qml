import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import StockTrainer 1.0

Item {
    id: root

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // MA period checkboxes
        Row {
            Layout.fillWidth: true
            spacing: 6
            padding: 4
            Repeater {
                model: [5, 10, 20, 30, 60, 120, 250]
                CheckBox {
                    text: "MA" + modelData
                    checked: [5, 10, 20, 60, 250].indexOf(modelData) >= 0
                    onClicked: appController.toggleMAPeriod(modelData)
                }
            }
        }

        // K-line renderer
        KLinePainter {
            id: klinePainter
            Layout.fillWidth: true
            Layout.fillHeight: true
            Component.onCompleted: appController.bindPainter(klinePainter)
        }

        // Indicator selector
        Row {
            Layout.fillWidth: true
            spacing: 4
            padding: 4
            ButtonGroup { id: indicatorGroup }
            Repeater {
                model: ["MACD", "KDJ", "RSI", "WR", "BOLL"]
                Button {
                    text: modelData
                    checkable: true
                    checked: index === 0
                    ButtonGroup.group: indicatorGroup
                    onClicked: appController.selectIndicator(modelData)
                }
            }
        }
    }
}
