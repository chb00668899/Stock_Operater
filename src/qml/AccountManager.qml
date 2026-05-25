import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: root
    title: "帐户管理"
    width: 550; height: 420
    background: Rectangle { color: "#22222e"; radius: 6 }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 8

        Label { text: "新建帐户"; color: "#ccc"; font.pixelSize: 13 }
        RowLayout {
            TextField { id: newAccountName; placeholderText: "帐户名称"; Layout.fillWidth: true; font.pixelSize: 12 }
            TextField { id: newAccountDesc; placeholderText: "策略描述"; Layout.fillWidth: true; font.pixelSize: 12 }
            Button { text: "创建"; onClicked: {
                appController.createAccount(newAccountName.text, newAccountDesc.text);
                newAccountName.text = ""; newAccountDesc.text = "";
            }}
        }

        Rectangle { Layout.fillHeight: true; Layout.fillWidth: true; color: "#2a2a38"; radius: 4
            ListView {
                anchors.fill: parent; anchors.margins: 4; clip: true
                model: appController.accountList
                delegate: Rectangle {
                    width: parent.width - 8; height: 50; color: "#1e1e2a"; radius: 3
                    anchors.margins: 4
                    RowLayout {
                        anchors.fill: parent; anchors.margins: 6
                        Column {
                            Layout.fillWidth: true
                            Label { text: modelData.name; color: "#eee"; font.pixelSize: 13; font.bold: true }
                            Label { text: modelData.description || ""; color: "#777"; font.pixelSize: 11
                                visible: (modelData.description || "") !== "" }
                        }
                        Label {
                            text: Number(modelData.totalReturn || 0).toFixed(1) + "%"
                            color: (modelData.totalReturn || 0) >= 0 ? "#ff5555" : "#55ff55"
                            font.pixelSize: 12
                        }
                        Button { text: "选"; implicitWidth: 36; implicitHeight: 28; font.pixelSize: 11
                            onClicked: appController.selectAccount(modelData.id) }
                        Button { text: "删"; implicitWidth: 36; implicitHeight: 28; font.pixelSize: 11
                            palette.button: "#883333"
                            onClicked: appController.deleteAccount(modelData.id) }
                    }
                }
            }
        }
    }
}
