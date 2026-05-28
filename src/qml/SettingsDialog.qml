import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: root
    title: "偏好设置"
    width: 420; height: 360
    background: Rectangle { color: "#22222e"; radius: 6 }

    property var config: ({})

    Component.onCompleted: {
        var cfg = appController.getConfig()
        if (cfg) {
            config = cfg
            tdxPathInput.text = cfg.tdxDataPath || "F:/new_tdx"
            trainingDaysSpin.value = cfg.trainingDays || 60
            excludeST.checked = cfg.excludeST !== false
            excludeBJ.checked = cfg.excludeBJ !== false
            excludeFunds.checked = cfg.excludeFunds !== false
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 8

        Label { text: "TDX数据路径"; color: "#ccc"; font.pixelSize: 12 }
        TextField { id: tdxPathInput; Layout.fillWidth: true; text: "F:/new_tdx"; font.pixelSize: 12 }

        Label { text: "默认训练天数"; color: "#ccc"; font.pixelSize: 12 }
        SpinBox { id: trainingDaysSpin; from: 1; to: 1000; value: 60; editable: true }

        Label { text: "股票筛选"; color: "#ccc"; font.pixelSize: 12 }
        RowLayout {
            CheckBox { id: excludeST; text: "排除ST"; checked: true }
            CheckBox { id: excludeBJ; text: "排除北交所"; checked: true }
            CheckBox { id: excludeFunds; text: "排除基金"; checked: true }
        }

        Item { Layout.fillHeight: true }

        RowLayout {
            spacing: 8
            Layout.alignment: Qt.AlignRight
            Button {
                text: "保存"
                onClicked: {
                    appController.saveConfigValues(
                        tdxPathInput.text,
                        trainingDaysSpin.value,
                        excludeST.checked,
                        excludeBJ.checked,
                        excludeFunds.checked
                    )
                    root.close()
                }
            }
            Button {
                text: "取消"
                onClicked: root.close()
            }
        }
    }
}
