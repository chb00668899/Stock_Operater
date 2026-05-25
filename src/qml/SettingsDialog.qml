import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: root
    title: "偏好设置"
    width: 420; height: 330
    background: Rectangle { color: "#22222e"; radius: 6 }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 8

        Label { text: "TDX数据路径"; color: "#ccc"; font.pixelSize: 12 }
        TextField { id: tdxPathInput; Layout.fillWidth: true; text: "F:/new_tdx"; font.pixelSize: 12 }

        Label { text: "默认训练天数"; color: "#ccc"; font.pixelSize: 12 }
        SpinBox { id: trainingDaysSpin; from: 1; to: 1000; value: 60 }

        Label { text: "股票筛选"; color: "#ccc"; font.pixelSize: 12 }
        RowLayout {
            CheckBox { id: excludeST; text: "排除ST"; checked: true }
            CheckBox { id: excludeBJ; text: "排除北交所"; checked: true }
            CheckBox { id: excludeFunds; text: "排除基金"; checked: true }
        }

        Item { Layout.fillHeight: true }
        Button { text: "关闭"; Layout.alignment: Qt.AlignRight; onClicked: root.close() }
    }
}
