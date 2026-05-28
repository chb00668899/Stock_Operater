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

        // === Three action buttons ===
        RowLayout {
            spacing: 4
            Button {
                text: "▶ 下一根"  // ▶ 下一根
                Layout.fillWidth: true
                implicitHeight: 38
                font.pixelSize: 13; font.bold: true
                enabled: appController.blindMode
                onClicked: appController.advance()
            }
            Button {
                text: "买入"  // 买入
                Layout.fillWidth: true
                implicitHeight: 38
                font.pixelSize: 13; font.bold: true
                enabled: appController.canBuy
                palette.button: "#cc3333"
                onClicked: { tradeDialog.isBuy = true; tradeDialog.open() }
            }
            Button {
                text: "卖出"  // 卖出
                Layout.fillWidth: true
                implicitHeight: 38
                font.pixelSize: 13; font.bold: true
                enabled: appController.canSell
                palette.button: "#33aa33"
                onClicked: { tradeDialog.isBuy = false; tradeDialog.open() }
            }
        }

        // === Start / End training (core buttons) ===
        RowLayout {
            spacing: 6
            Button {
                text: "开始训练"
                Layout.fillWidth: true
                Layout.preferredHeight: 48
                font.pixelSize: 16
                font.bold: true
                enabled: !appController.trainingActive
                onClicked: trainingSetupDialog.open()
                background: Rectangle {
                    color: parent.enabled ? "#2a8a3a" : "#3a3a4a"
                    radius: 6
                }
            }
            Button {
                text: "结束训练"
                Layout.fillWidth: true
                Layout.preferredHeight: 48
                font.pixelSize: 16
                font.bold: true
                enabled: appController.trainingActive
                onClicked: appController.liquidateAndStop()
                background: Rectangle {
                    color: parent.enabled ? "#aa3333" : "#3a3a4a"
                    radius: 6
                }
            }
        }

        // === Trade dialog ===
        Dialog {
            id: tradeDialog
            property bool isBuy: true
            title: isBuy ? "买入" : "卖出"
            width: 280; height: 220
            parent: Overlay.overlay
            x: (mainWindow.width - width) / 2
            y: (mainWindow.height - height) / 2
            background: Rectangle { color: "#22222e"; radius: 6 }

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 8
                Label {
                    text: tradeDialog.isBuy ? "买入" : "卖出"
                    color: "#eee"; font.pixelSize: 16; font.bold: true
                }

                Label { text: "股数 (100的倍数):"; color: "#aaa"; font.pixelSize: 12 }
                TextField {
                    id: shareInput
                    Layout.fillWidth: true; font.pixelSize: 14
                    validator: IntValidator { bottom: 100 }
                    placeholderText: "输入股数"
                }

                Label { text: "仓位比例:"; color: "#aaa"; font.pixelSize: 12 }
                RowLayout {
                    spacing: 3
                    Button { text: "1/5"; implicitWidth: 42; implicitHeight: 26; font.pixelSize: 11
                        onClicked: { appController.calcFraction(0.2, tradeDialog.isBuy); shareInput.text = appController.pendingLots * 100 } }
                    Button { text: "1/4"; implicitWidth: 42; implicitHeight: 26; font.pixelSize: 11
                        onClicked: { appController.calcFraction(0.25, tradeDialog.isBuy); shareInput.text = appController.pendingLots * 100 } }
                    Button { text: "1/3"; implicitWidth: 42; implicitHeight: 26; font.pixelSize: 11
                        onClicked: { appController.calcFraction(0.333, tradeDialog.isBuy); shareInput.text = appController.pendingLots * 100 } }
                    Button { text: "1/2"; implicitWidth: 42; implicitHeight: 26; font.pixelSize: 11
                        onClicked: { appController.calcFraction(0.5, tradeDialog.isBuy); shareInput.text = appController.pendingLots * 100 } }
                    Button { text: "全仓"; implicitWidth: 42; implicitHeight: 26; font.pixelSize: 11
                        onClicked: { appController.calcFraction(1.0, tradeDialog.isBuy); shareInput.text = appController.pendingLots * 100 } }
                }

                RowLayout {
                    Button {
                        text: "确认"; Layout.fillWidth: true  // 确认
                        onClicked: {
                            var lots = Math.floor(parseInt(shareInput.text || 0) / 100);
                            if (lots > 0) {
                                appController.executeTrade(tradeDialog.isBuy ? "BUY" : "SELL", lots);
                                tradeDialog.close();
                            }
                        }
                    }
                    Button { text: "取消"; Layout.fillWidth: true; onClicked: tradeDialog.close() }
                }
            }
        }

        // === Holdings ===
        GroupBox {
            title: "持仓信息"
            Layout.fillWidth: true
            label: Label { text: "持仓信息"; color: "#aaa"; font.pixelSize: 12 }
            background: Rectangle { color: "transparent"; border.color: "#333344"; radius: 4 }
            GridLayout {
                columns: 2; columnSpacing: 4; rowSpacing: 3
                Label { text: "持仓:"; color: "#888"; font.pixelSize: 11 }
                Label { text: appController.holdings + "股"; color: "#eee"; font.pixelSize: 11 }
                Label { text: "可用:"; color: "#888"; font.pixelSize: 11 }
                Label { text: "¥" + Number(appController.availableCash).toFixed(0); color: "#eee"; font.pixelSize: 11 }
                Label { text: "成本:"; color: "#888"; font.pixelSize: 11 }
                Label { text: "¥" + Number(appController.costBasis).toFixed(2); color: "#eee"; font.pixelSize: 11 }
                Label { text: "浮盈:"; color: "#888"; font.pixelSize: 11 }
                Label {
                    text: "¥" + Number(appController.floatingPnLAmount).toFixed(0)
                        + " (" + Number(appController.floatingPnL).toFixed(2) + "%)"
                    color: appController.floatingPnL >= 0 ? "#ff5555" : "#55ff55"; font.pixelSize: 11
                }
                Label { text: "累计盈亏:"; color: "#888"; font.pixelSize: 11 }
                Label {
                    text: "¥" + Number(appController.sessionPnL).toFixed(0)
                        + " (" + Number(appController.sessionPnLPct).toFixed(2) + "%)"
                    color: appController.sessionPnL >= 0 ? "#ff5555" : "#55ff55"; font.pixelSize: 11
                }
            }
        }

        // === Stock info (hidden during training) ===
        GroupBox {
            title: "股票信息"
            Layout.fillWidth: true
            visible: !appController.blindMode && appController.stockCode !== ""
            label: Label { text: "股票信息"; color: "#aaa"; font.pixelSize: 12 }
            background: Rectangle { color: "transparent"; border.color: "#333344"; radius: 4 }
            GridLayout {
                columns: 2; columnSpacing: 4; rowSpacing: 3
                Label { text: "代码:"; color: "#888"; font.pixelSize: 11 }
                Label { text: appController.stockCode; color: "#ffcc00"; font.pixelSize: 12; font.bold: true }
                Label { text: "名称:"; color: "#888"; font.pixelSize: 11 }
                Label { text: appController.stockName; color: "#ffcc00"; font.pixelSize: 12; font.bold: true }
                Label { text: "K线日期:"; color: "#888"; font.pixelSize: 11 }
                Label { text: appController.latestBarDate; color: "#eee"; font.pixelSize: 11 }
            }
        }

        // === Recent trades ===
        GroupBox {
            title: "最近交易"  // 最近交易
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
                        font.pixelSize: 11; font.bold: true
                    }
                    Label { text: modelData.volume + "股"; color: "#aaa"; font.pixelSize: 11 }
                    Label { text: "@" + modelData.price; color: "#ddd"; font.pixelSize: 11 }
                }
            }
        }
    }
}
