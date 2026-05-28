import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window

ApplicationWindow {
    id: mainWindow
    visible: true
    width: 1400
    height: 920
    title: "股票操盘手训练"
    color: "#1a1a22"

    property alias statsDialog: statsDialog_inner
    property alias accountDialog: accountDialog_inner

    Component.onCompleted: {
        x = (Screen.width - width) / 2
        y = (Screen.height - height) / 2
    }

    Connections {
        target: appController
        function onErrorOccurred(message) {
            errorDialog.text = message
            errorDialog.open()
        }
    }

    Dialog {
        id: errorDialog
        title: "错误"
        parent: Overlay.overlay
        x: (mainWindow.width - width) / 2
        y: (mainWindow.height - height) / 2
        property alias text: errorLabel.text
        Label { id: errorLabel; text: ""; wrapMode: Text.WordWrap; width: 300; color: "#ddd" }
        standardButtons: Dialog.Ok
    }

    // ===== Menu =====
    menuBar: MenuBar {
        font.pixelSize: 13
        Menu {
            title: "帐户"
            width: 160
            Action { text: "管理帐户"; onTriggered: accountDialog.open() }
            MenuSeparator { }
            Action { text: "帐户统计"; onTriggered: { statsDialog.mode = "account"; statsDialog.open() } }
            Action { text: "个股统计"; onTriggered: { statsDialog.mode = "stock"; statsDialog.open() } }
        }
        Menu {
            title: "训练"
            width: 160
            Action { text: "开始新训练"; onTriggered: trainingSetupDialog.open(); enabled: !appController.trainingActive }
            Action { text: "结束当前训练"; onTriggered: appController.liquidateAndStop(); enabled: appController.trainingActive }
        }
        Menu {
            title: "设置"
            width: 130
            Action { text: "偏好设置"; onTriggered: settingsDialog.open() }
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 4
        spacing: 4

        // Left: K-line view
        KLineView {
            id: klineView
            Layout.fillWidth: true
            Layout.preferredWidth: parent.width * 0.72
            Layout.fillHeight: true
        }

        // Right: Trade panel
        TradePanel {
            id: tradePanel
            Layout.preferredWidth: 300
            Layout.fillHeight: true
        }
    }

    // Bottom status bar
    footer: Rectangle {
        height: 28
        color: "#1e1e2a"
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 8
            Label {
                text: appController.blindMode
                    ? "训练第 " + appController.elapsedDays + "/" + appController.totalDays + " 天 | 级别: " + appController.currentPeriodLabel + " | 股票已隐藏"
                    : "揭晓: " + appController.revealInfo
                color: "#999"
                font.pixelSize: 12
            }
        }
    }

    // ===== Training setup dialog =====
    Dialog {
        id: trainingSetupDialog
        title: "开始新训练"
        width: 300; height: 180
        background: Rectangle { color: "#22222e"; radius: 6 }
        ColumnLayout {
            anchors.fill: parent
            spacing: 12
            Label { text: "训练天数:"; color: "#ccc"; font.pixelSize: 13 }
            SpinBox {
                id: trainingDaysInput
                from: 1; to: 1000
                value: 60
                editable: true
                Layout.fillWidth: true
            }
            RowLayout {
                Button {
                    text: "开始训练"
                    onClicked: {
                        appController.startTraining(trainingDaysInput.value);
                        trainingSetupDialog.close();
                    }
                }
                Button { text: "取消"; onClicked: trainingSetupDialog.close() }
            }
        }
    }

    // Declare dialogs
    AccountManager { id: accountDialog_inner }
    SettingsDialog { id: settingsDialog }
    StatisticsView { id: statsDialog_inner; property string mode: "account" }
}
