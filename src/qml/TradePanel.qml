import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root
    color: "#1e1e28"
    border.color: "#2a2a3a"

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 6

        // Account selector
        ComboBox {
            id: accountCombo
            Layout.fillWidth: true
            model: appController.accountList
            textRole: "name"
            onCurrentIndexChanged: appController.selectAccount(currentIndex)
        }

        // === Current price ===
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 44
            color: "#262636"
            radius: 4
            RowLayout {
                anchors.centerIn: parent
                spacing: 16
                Label {
                    text: appController.currentPrice
                    color: appController.priceChange >= 0 ? "#ff5555" : "#55ff55"
                    font.pixelSize: 22; font.bold: true
                }
                Label {
                    text: (appController.priceChange >= 0 ? "+" : "") + appController.priceChange.toFixed(2) + "%"
                    color: appController.priceChange >= 0 ? "#ff5555" : "#55ff55"
                    font.pixelSize: 14
                }
                Label {
                    text: appController.currentPeriodLabel
                    color: "#888"
                    font.pixelSize: 11
                }
            }
        }

        // === Trading ===
        GroupBox {
            title: "交易操作"
            Layout.fillWidth: true
            label: Label { text: "交易操作"; color: "#aaa"; font.pixelSize: 12 }

            background: Rectangle { color: "transparent"; border.color: "#333344"; radius: 4 }

            ColumnLayout {
                anchors.fill: parent
                spacing: 5

                // Lot input
                RowLayout {
                    Label { text: "股数:"; color: "#aaa"; font.pixelSize: 12 }
                    TextField {
                        id: lotInput
                        Layout.fillWidth: true
                        Layout.preferredHeight: 28
                        font.pixelSize: 13
                        validator: IntValidator { bottom: 100 }
                        placeholderText: "股数"
                    }
                }

                // Fraction buttons
                RowLayout {
                    spacing: 3
                    Button { text: "1/5"; implicitWidth: 42; implicitHeight: 28; font.pixelSize: 11
                        onClicked: { appController.calcFraction(0.2); lotInput.text = appController.pendingLots * 100 } }
                    Button { text: "1/4"; implicitWidth: 42; implicitHeight: 28; font.pixelSize: 11
                        onClicked: { appController.calcFraction(0.25); lotInput.text = appController.pendingLots * 100 } }
                    Button { text: "1/3"; implicitWidth: 42; implicitHeight: 28; font.pixelSize: 11
                        onClicked: { appController.calcFraction(0.333); lotInput.text = appController.pendingLots * 100 } }
                    Button { text: "1/2"; implicitWidth: 42; implicitHeight: 28; font.pixelSize: 11
                        onClicked: { appController.calcFraction(0.5); lotInput.text = appController.pendingLots * 100 } }
                    Button { text: "全仓"; implicitWidth: 42; implicitHeight: 28; font.pixelSize: 11
                        onClicked: { appController.calcFraction(1.0); lotInput.text = appController.pendingLots * 100 } }
                }

                // Next bar + Buy + Sell in one row
                RowLayout {
                    spacing: 4
                    Button {
                        text: "▶ 下一根"
                        Layout.fillWidth: true
                        implicitHeight: 36
                        font.pixelSize: 13; font.bold: true
                        enabled: appController.blindMode
                        onClicked: appController.advance()
                    }
                    Button {
                        text: "买入"
                        Layout.fillWidth: true
                        implicitHeight: 36
                        font.pixelSize: 13; font.bold: true
                        enabled: appController.canBuy
                        palette.button: "#cc3333"
                        onClicked: appController.executeTrade("BUY", Math.floor(parseInt(lotInput.text || 0) / 100))
                    }
                    Button {
                        text: "卖出"
                        Layout.fillWidth: true
                        implicitHeight: 36
                        font.pixelSize: 13; font.bold: true
                        enabled: appController.canSell
                        palette.button: "#33aa33"
                        onClicked: appController.executeTrade("SELL", Math.floor(parseInt(lotInput.text || 0) / 100))
                    }
                }
            }
        }

        // === Start / End training ===
        RowLayout {
            spacing: 4
            Button {
                text: "开始训练"
                Layout.fillWidth: true
                implicitHeight: 30
                font.pixelSize: 12
                enabled: !appController.trainingActive
                onClicked: trainingSetupDialog.open()
            }
            Button {
                text: "结束训练"
                Layout.fillWidth: true
                implicitHeight: 30
                font.pixelSize: 12
                enabled: appController.trainingActive
                onClicked: appController.liquidateAndStop()
            }
        }

        // === Holdings ===
        GroupBox {
            title: "持仓信息"
            Layout.fillWidth: true
            label: Label { text: "持仓信息"; color: "#aaa"; font.pixelSize: 12 }
            background: Rectangle { color: "transparent"; border.color: "#333344"; radius: 4 }
            GridLayout {
                columns: 2; columnSpacing: 4; rowSpacing: 2
                Label { text: "持仓:"; color: "#888"; font.pixelSize: 12 }
                Label { text: appController.holdings + "股"; color: "#eee"; font.pixelSize: 12 }
                Label { text: "可用:"; color: "#888"; font.pixelSize: 12 }
                Label { text: "¥" + Number(appController.availableCash).toFixed(0); color: "#eee"; font.pixelSize: 12 }
                Label { text: "成本:"; color: "#888"; font.pixelSize: 12 }
                Label { text: "¥" + Number(appController.costBasis).toFixed(2); color: "#eee"; font.pixelSize: 12 }
                Label { text: "浮盈:"; color: "#888"; font.pixelSize: 12 }
                Label {
                    text: Number(appController.floatingPnL).toFixed(2) + "%"
                    color: appController.floatingPnL >= 0 ? "#ff5555" : "#55ff55"
                    font.pixelSize: 12
                }
            }
        }

        // === Recent trades ===
        GroupBox {
            title: "最近交易"
            Layout.fillWidth: true
            Layout.fillHeight: true
            label: Label { text: "最近交易"; color: "#aaa"; font.pixelSize: 12 }
            background: Rectangle { color: "transparent"; border.color: "#333344"; radius: 4 }
            ListView {
                id: recentList
                anchors.fill: parent
                clip: true
                model: appController.recentTrades
                delegate: RowLayout {
                    width: recentList.width - 8
                    Label {
                        text: modelData.dir === "BUY" ? "B" : "S"
                        color: modelData.dir === "BUY" ? "#ff5555" : "#55ff55"
                        font.pixelSize: 12; font.bold: true
                    }
                    Label { text: modelData.volume + "股"; color: "#aaa"; font.pixelSize: 12 }
                    Label { text: "@" + modelData.price; color: "#ddd"; font.pixelSize: 12 }
                }
            }
        }
    }
}
