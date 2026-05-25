import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window

ApplicationWindow {
    id: mainWindow
    visible: true
    width: 1400
    height: 900
    title: "股票操盘手训练"
    color: "#121216"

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

    // Error dialog
    Dialog {
        id: errorDialog
        title: "错误"
        property alias text: errorLabel.text
        Label { id: errorLabel; text: ""; wrapMode: Text.WordWrap; width: 300 }
        standardButtons: Dialog.Ok
    }

    menuBar: MenuBar {
        Menu {
            title: "帐户"
            Action { text: "管理帐户"; onTriggered: accountDialog.open() }
        }
        Menu {
            title: "训练"
            Action { text: "开始新训练"; onTriggered: trainingSetupDialog.open() }
            Action { text: "结束当前训练"; onTriggered: appController.stopTraining() }
        }
        Menu {
            title: "设置"
            Action { text: "偏好设置"; onTriggered: settingsDialog.open() }
        }
        Menu {
            title: "帮助"
            Action { text: "关于"; onTriggered: aboutDialog.open() }
        }
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        KLineView {
            id: klineView
            Layout.fillWidth: true
            Layout.preferredWidth: parent.width * 0.7
            Layout.fillHeight: true
        }

        TradePanel {
            id: tradePanel
            Layout.preferredWidth: 320
            Layout.fillHeight: true
        }
    }

    footer: ToolBar {
        background: Rectangle { color: "#1a1a28" }
        RowLayout {
            anchors.fill: parent
            Label {
                text: appController.blindMode
                    ? "训练第 " + appController.elapsedDays + "/"
                      + appController.totalDays + " 天 | 股票已隐藏 | 时间已隐藏"
                    : "揭晓: " + appController.revealInfo
                color: "#aaa"
                leftPadding: 8
            }
            Item { Layout.fillWidth: true }
            Row {
                spacing: 3
                Button { text: "周线"; onClicked: appController.switchPeriod("WEEKLY") }
                Button { text: "日线"; onClicked: appController.switchPeriod("DAILY") }
                Button { text: "60分"; onClicked: appController.switchPeriod("MIN60") }
                Button { text: "30分"; onClicked: appController.switchPeriod("MIN30") }
                Button { text: "15分"; onClicked: appController.switchPeriod("MIN15") }
                Button { text: "5分";  onClicked: appController.switchPeriod("MIN5") }
            }
            Item { Layout.fillWidth: true }
            Button {
                text: "▶ 下一根"
                highlighted: true
                enabled: appController.blindMode
                onClicked: appController.advance()
                Shortcut { sequence: "Space"; onActivated: appController.advance() }
            }
        }
    }

    // Training setup dialog
    Dialog {
        id: trainingSetupDialog
        title: "开始新训练"
        width: 350; height: 200
        ColumnLayout {
            anchors.fill: parent
            spacing: 12
            Label { text: "训练天数:" }
            SpinBox {
                id: trainingDaysInput
                from: 1; to: 1000
                value: 60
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

    // Account management dialog (placeholder - fully defined in AccountManager.qml)
    AccountManager { id: accountDialog_inner }

    // Settings dialog
    SettingsDialog { id: settingsDialog }

    // Statistics dialog
    StatisticsView { id: statsDialog_inner }

    // About dialog
    Dialog {
        id: aboutDialog
        title: "关于"
        width: 300; height: 200
        ColumnLayout {
            anchors.centerIn: parent
            Label { text: "股票操盘手训练软件"; font.bold: true }
            Label { text: "基于通达信本地K线数据" }
            Label { text: "盲训练模式 | A股实战仿真" }
        }
    }
}
