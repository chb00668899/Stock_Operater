import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: root
    title: "偏好设置"
    width: 500; height: 380

    ColumnLayout {
        anchors.fill: parent
        spacing: 10

        GroupBox { title: "TDX数据路径"
            Layout.fillWidth: true
            RowLayout {
                TextField {
                    id: tdxPathInput; Layout.fillWidth: true
                    text: typeof config !== 'undefined' ? config.tdxDataPath : "F:/new_tdx"
                }
            }
        }

        GroupBox { title: "默认训练天数"
            Layout.fillWidth: true
            SpinBox { id: trainingDaysSpin; from: 1; to: 1000;
                value: typeof config !== 'undefined' ? config.trainingDays : 60 }
        }

        GroupBox { title: "股票筛选"
            Layout.fillWidth: true
            ColumnLayout {
                CheckBox { id: excludeST; text: "排除ST/*ST"; checked: true }
                CheckBox { id: excludeBJ; text: "排除北交所"; checked: true }
                CheckBox { id: excludeFunds; text: "排除基金/债券"; checked: true }
            }
        }

        GroupBox { title: "交易费率"
            Layout.fillWidth: true
            GridLayout { columns: 2
                Label { text: "佣金费率:"; color: "#aaa" }
                TextField { id: commissionRate; text: "0.00025" }
                Label { text: "印花税率:"; color: "#aaa" }
                TextField { id: stampTaxRate; text: "0.001" }
            }
        }

        RowLayout {
            Button { text: "保存"; onClicked: {
                // Save logic handled by AppController
                root.close();
            }}
            Button { text: "取消"; onClicked: root.close() }
        }
    }
}
