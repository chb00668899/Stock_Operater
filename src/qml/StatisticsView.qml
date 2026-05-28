import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: root
    title: mode === "account" ? "帐户统计" : "个股统计"
    width: mode === "account" ? 480 : 600
    height: mode === "account" ? 400 : 480
    background: Rectangle { color: "#22222e"; radius: 6 }
    property string mode: "account"

    function refresh() {
        if (mode === "account") {
            var s = appController.getStats(appController.activeAccountId);
            totalReturn.text = Number(s.totalReturn || 0).toFixed(2) + "%";
            maxDrawdown.text = Number(s.maxDrawdown || 0).toFixed(2) + "%";
            sharpeRatio.text = Number(s.sharpeRatio || 0).toFixed(3);
            winRate.text = (Number(s.winRate || 0) * 100).toFixed(1) + "%";
            profitLossRatio.text = Number(s.profitLossRatio || 0).toFixed(3);
            tradeCount.text = s.totalTradeCount || 0;
        } else {
            var ss = appController.getStockStats(appController.activeAccountId);
            stockModel.clear();
            var stocks = ss.stocks || [];
            for (var i = 0; i < stocks.length; i++) {
                stockModel.append(stocks[i]);
            }
        }
    }

    onOpened: refresh()

    ListModel { id: stockModel }

    // Account stats view
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12
        visible: mode === "account"

        GridLayout {
            columns: 2; columnSpacing: 40; rowSpacing: 14
            Label { text: "累计收益率"; color: "#aaa"; font.pixelSize: 14 }
            Label { id: totalReturn; text: "--"; color: "#ff5555"; font.pixelSize: 16; font.bold: true }
            Label { text: "最大回撤"; color: "#aaa"; font.pixelSize: 14 }
            Label { id: maxDrawdown; text: "--"; color: "#ffaa00"; font.pixelSize: 16; font.bold: true }
            Label { text: "夏普比率"; color: "#aaa"; font.pixelSize: 14 }
            Label { id: sharpeRatio; text: "--"; color: "#fff"; font.pixelSize: 16; font.bold: true }
            Label { text: "胜率"; color: "#aaa"; font.pixelSize: 14 }
            Label { id: winRate; text: "--"; color: "#55ff55"; font.pixelSize: 16; font.bold: true }
            Label { text: "盈亏比"; color: "#aaa"; font.pixelSize: 14 }
            Label { id: profitLossRatio; text: "--"; color: "#fff"; font.pixelSize: 16; font.bold: true }
            Label { text: "总交易次数"; color: "#aaa"; font.pixelSize: 14 }
            Label { id: tradeCount; text: "--"; color: "#fff"; font.pixelSize: 16; font.bold: true }
        }

        Item { Layout.fillHeight: true }
        Button { text: "关闭"; Layout.alignment: Qt.AlignRight; onClicked: root.close() }
    }

    // Stock stats view
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 8
        visible: mode === "stock"

        RowLayout {
            spacing: 0
            Label { text: "代码"; Layout.preferredWidth: 100; color: "#aaa"; font.pixelSize: 12; font.bold: true }
            Label { text: "交易次数"; Layout.preferredWidth: 80; color: "#aaa"; font.pixelSize: 12; font.bold: true }
            Label { text: "盈亏"; Layout.preferredWidth: 120; color: "#aaa"; font.pixelSize: 12; font.bold: true }
            Label { text: "胜率"; Layout.preferredWidth: 80; color: "#aaa"; font.pixelSize: 12; font.bold: true }
        }
        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: "#444" }

        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: stockModel
            delegate: RowLayout {
                width: ListView.view.width
                spacing: 0
                Label { text: model.stockCode; Layout.preferredWidth: 100; color: "#ffcc00"; font.pixelSize: 12 }
                Label { text: model.tradeCount; Layout.preferredWidth: 80; color: "#eee"; font.pixelSize: 12 }
                Label {
                    text: "¥" + Number(model.totalPnL || 0).toFixed(0)
                    color: model.totalPnL >= 0 ? "#ff5555" : "#55ff55"
                    Layout.preferredWidth: 120
                    font.pixelSize: 12
                }
                Label {
                    text: (Number(model.winRate || 0) * 100).toFixed(0) + "%"
                    color: "#eee"
                    Layout.preferredWidth: 80
                    font.pixelSize: 12
                }
            }
        }

        Item { Layout.fillHeight: true }
        Button { text: "关闭"; Layout.alignment: Qt.AlignRight; onClicked: root.close() }
    }
}
