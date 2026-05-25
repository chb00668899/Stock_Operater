import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import StockTrainer 1.0

Item {
    id: root

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // Top bar: period buttons (top-left) + indicator selector
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 32
            color: "#1e1e2a"
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 44
                spacing: 2
                // Period buttons
                Row {
                    spacing: 1
                    Button { text: "月线"; implicitWidth: 42; implicitHeight: 26; font.pixelSize: 11
                        onClicked: appController.switchPeriod("WEEKLY") }  // monthly ≈ weekly
                    Button { text: "周线"; implicitWidth: 42; implicitHeight: 26; font.pixelSize: 11
                        onClicked: appController.switchPeriod("WEEKLY") }
                    Button { text: "日线"; implicitWidth: 42; implicitHeight: 26; font.pixelSize: 11
                        onClicked: appController.switchPeriod("DAILY") }
                    Button { text: "60分"; implicitWidth: 42; implicitHeight: 26; font.pixelSize: 11
                        onClicked: appController.switchPeriod("MIN60") }
                    Button { text: "30分"; implicitWidth: 42; implicitHeight: 26; font.pixelSize: 11
                        onClicked: appController.switchPeriod("MIN30") }
                    Button { text: "15分"; implicitWidth: 42; implicitHeight: 26; font.pixelSize: 11
                        onClicked: appController.switchPeriod("MIN15") }
                    Button { text: "5分";  implicitWidth: 42; implicitHeight: 26; font.pixelSize: 11
                        onClicked: appController.switchPeriod("MIN5") }
                }
                Item { Layout.fillWidth: true }
            }
        }

        // K-line painter
        KLinePainter {
            id: klinePainter
            Layout.fillWidth: true
            Layout.fillHeight: true
            Component.onCompleted: appController.bindPainter(klinePainter)

            // Right-click MA context menu
            TapHandler {
                acceptedButtons: Qt.RightButton
                onTapped: maMenu.popup()
            }

            Keys.onEscapePressed: {
                klinePainter.crosshair = false
            }
            focus: true
            activeFocusOnTab: true
        }

        // Indicator selector row at bottom of KLineView
        Row {
            id: indicatorRow
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.leftMargin: 44
            spacing: 1
            ButtonGroup { id: indicatorGroup }
            Repeater {
                model: ["MACD", "KDJ", "RSI", "WR", "BOLL"]
                Button {
                    text: modelData
                    implicitWidth: 40; implicitHeight: 20; font.pixelSize: 10
                    checkable: true; checked: index === 0
                    ButtonGroup.group: indicatorGroup
                    onClicked: appController.selectIndicator(modelData)
                }
            }
        }
    }

    // MA context menu
    Menu {
        id: maMenu
        title: "均线设置"
        width: 140
        MenuItem {
            text: "MA5"
            checkable: true; checked: true
            onTriggered: appController.toggleMAPeriod(5)
        }
        MenuItem {
            text: "MA10"
            checkable: true; checked: true
            onTriggered: appController.toggleMAPeriod(10)
        }
        MenuItem {
            text: "MA20"
            checkable: true; checked: true
            onTriggered: appController.toggleMAPeriod(20)
        }
        MenuItem {
            text: "MA30"
            checkable: true; checked: false
            onTriggered: appController.toggleMAPeriod(30)
        }
        MenuItem {
            text: "MA60"
            checkable: true; checked: true
            onTriggered: appController.toggleMAPeriod(60)
        }
        MenuItem {
            text: "MA120"
            checkable: true; checked: false
            onTriggered: appController.toggleMAPeriod(120)
        }
        MenuItem {
            text: "MA250"
            checkable: true; checked: true
            onTriggered: appController.toggleMAPeriod(250)
        }
    }
}
