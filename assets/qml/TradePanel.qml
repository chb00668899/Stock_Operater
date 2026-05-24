import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root
    color: "#1a1a24"
    border.color: "#2a2a3a"

    property double currentLots: 0

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 8

        // Account selector
        ComboBox {
            id: accountCombo
            Layout.fillWidth: true
            model: appController.accountList
            onCurrentIndexChanged: appController.selectAccount(currentIndex)
        }

        // Holdings info
        GroupBox {
            title: "持仓信息"
            Layout.fillWidth: true
            GridLayout {
                columns: 2
                columnSpacing: 8
                Label { text: "持仓:"; color: "#aaa" }
                Label { text: appController.holdings + "股"; color: "#fff" }
                Label { text: "可用资金:"; color: "#aaa" }
                Label { text: "¥" + Number(appController.availableCash).toLocaleString(Qt.locale(), 'f', 2); color: "#fff" }
                Label { text: "成本:"; color: "#aaa" }
                Label { text: "¥" + Number(appController.costBasis).toLocaleString(Qt.locale(), 'f', 2); color: "#fff" }
                Label { text: "浮动盈亏:"; color: "#aaa" }
                Label {
                    text: Number(appController.floatingPnL).toFixed(2) + "%"
                    color: appController.floatingPnL >= 0 ? "#ff4444" : "#44ff44"
                }
            }
        }

        // Trading operations
        GroupBox {
            title: "交易操作"
            Layout.fillWidth: true
            ColumnLayout {
                spacing: 6
                RowLayout {
                    Label { text: "手数:"; color: "#aaa" }
                    TextField {
                        id: lotInput
                        Layout.fillWidth: true
                        validator: IntValidator { bottom: 1 }
                        placeholderText: "手动输入"
                    }
                }
                Label { text: "仓位比例:"; color: "#aaa" }
                RowLayout {
                    spacing: 4
                    Button { text: "1/5";  onClicked: { appController.calcFraction(0.2); lotInput.text = appController.pendingLots } }
                    Button { text: "1/4";  onClicked: { appController.calcFraction(0.25); lotInput.text = appController.pendingLots } }
                    Button { text: "1/3";  onClicked: { appController.calcFraction(0.333); lotInput.text = appController.pendingLots } }
                    Button { text: "1/2";  onClicked: { appController.calcFraction(0.5); lotInput.text = appController.pendingLots } }
                    Button { text: "全仓"; onClicked: { appController.calcFraction(1.0); lotInput.text = appController.pendingLots } }
                }
                RowLayout {
                    Button {
                        text: "买入"
                        Layout.fillWidth: true
                        enabled: appController.canBuy
                        palette.button: "#cc3333"
                        onClicked: appController.executeTrade("BUY", parseInt(lotInput.text) || 0)
                    }
                    Button {
                        text: "卖出"
                        Layout.fillWidth: true
                        enabled: appController.canSell
                        palette.button: "#33aa33"
                        onClicked: appController.executeTrade("SELL", parseInt(lotInput.text) || 0)
                    }
                }
            }
        }

        // Recent trades
        GroupBox {
            title: "最近交易"
            Layout.fillWidth: true
            Layout.fillHeight: true
            ListView {
                anchors.fill: parent
                clip: true
                model: appController.recentTrades
                delegate: RowLayout {
                    width: parent.width
                    Label {
                        text: modelData.dir === "BUY" ? "B" : "S"
                        color: modelData.dir === "BUY" ? "#ff4444" : "#44ff44"
                        font.bold: true
                    }
                    Label { text: modelData.volume + "股"; color: "#aaa" }
                    Label { text: "@" + modelData.price; color: "#fff" }
                    Item { Layout.fillWidth: true }
                    Label {
                        visible: modelData.dir === "SELL"
                        text: modelData.pnl >= 0 ? "+¥" + modelData.pnl : "-¥" + Math.abs(modelData.pnl)
                        color: modelData.pnl >= 0 ? "#ff4444" : "#44ff44"
                    }
                }
            }
        }

        // Stats button
        Button {
            text: "查看统计"
            Layout.fillWidth: true
            onClicked: statsDialog.open()
        }
    }
}
