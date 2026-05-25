import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: root
    title: "帐户管理"
    width: 600; height: 450

    ColumnLayout {
        anchors.fill: parent
        spacing: 10

        // New account creation
        GroupBox { title: "新建帐户"
            Layout.fillWidth: true
            RowLayout {
                TextField { id: newAccountName; placeholderText: "帐户名称";
                    Layout.fillWidth: true }
                TextField { id: newAccountDesc; placeholderText: "策略描述";
                    Layout.fillWidth: true }
                Button { text: "创建"; onClicked: {
                    appController.createAccount(newAccountName.text, newAccountDesc.text);
                    newAccountName.text = ""; newAccountDesc.text = "";
                }}
            }
        }

        // Account list
        GroupBox { title: "帐户列表"
            Layout.fillWidth: true
            Layout.fillHeight: true
            ListView {
                anchors.fill: parent
                clip: true
                model: appController.accountList
                delegate: RowLayout {
                    width: parent.width - 20
                    Column {
                        Layout.fillWidth: true
                        Text { text: modelData.name; font.bold: true; color: "#fff" }
                        Text { text: modelData.description; color: "#888";
                            visible: modelData.description !== "" }
                        Text {
                            text: "收益: " + Number(modelData.totalReturn).toFixed(2) + "%"
                            color: modelData.totalReturn >= 0 ? "#ff4444" : "#44ff44"
                        }
                    }
                    Button {
                        text: "选择"
                        onClicked: appController.selectAccount(modelData.id)
                    }
                    Button {
                        text: "删除"
                        palette.button: "#aa3333"
                        onClicked: appController.deleteAccount(modelData.id)
                    }
                }
            }
        }
    }
}
