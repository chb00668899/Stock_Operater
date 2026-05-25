import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: root
    title: "交易统计"
    width: 600; height: 420
    background: Rectangle { color: "#22222e"; radius: 6 }
    property string mode: "account"

    function refresh() {
        var s = appController.getStats(appController.activeAccountId);
        totalReturn.text = Number(s.totalReturn || 0).toFixed(2) + "%";
        maxDrawdown.text = Number(s.maxDrawdown || 0).toFixed(2) + "%";
        sharpeRatio.text = Number(s.sharpeRatio || 0).toFixed(3);
        winRate.text = (Number(s.winRate || 0) * 100).toFixed(1) + "%";
        profitLossRatio.text = Number(s.profitLossRatio || 0).toFixed(3);
        tradeCount.text = s.totalTradeCount || 0;
    }

    onOpened: refresh()

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12

        GridLayout {
            columns: 2; columnSpacing: 30; rowSpacing: 10
            Label { text: "累计收益率"; color: "#aaa"; font.pixelSize: 14 }
            Label { id: totalReturn; text: "--"; color: "#fff"; font.pixelSize: 14; font.bold: true }
            Label { text: "最大回撤"; color: "#aaa"; font.pixelSize: 14 }
            Label { id: maxDrawdown; text: "--"; color: "#ffaa00"; font.pixelSize: 14; font.bold: true }
            Label { text: "夏普比率"; color: "#aaa"; font.pixelSize: 14 }
            Label { id: sharpeRatio; text: "--"; color: "#fff"; font.pixelSize: 14; font.bold: true }
            Label { text: "胜率"; color: "#aaa"; font.pixelSize: 14 }
            Label { id: winRate; text: "--"; color: "#fff"; font.pixelSize: 14; font.bold: true }
            Label { text: "盈亏比"; color: "#aaa"; font.pixelSize: 14 }
            Label { id: profitLossRatio; text: "--"; color: "#fff"; font.pixelSize: 14; font.bold: true }
            Label { text: "总交易次数"; color: "#aaa"; font.pixelSize: 14 }
            Label { id: tradeCount; text: "--"; color: "#fff"; font.pixelSize: 14; font.bold: true }
        }

        Item { Layout.fillHeight: true }
        Button { text: "关闭"; Layout.alignment: Qt.AlignRight; onClicked: root.close() }
    }
}
