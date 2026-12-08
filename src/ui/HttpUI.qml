import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12


Rectangle {
    id: root
    color: nightMode ? "#1a1a2e" : "#f0f2f5"

    onHttpBackendChanged: {
        console.log("httpBackend 被更新为：", httpBackend)
    }

    Component.onCompleted: {
        console.log("onCompleted: httpBackend = ", httpBackend)
    }
    property QtObject httpBackend: null   ///< HttpBackend* — Network 层后端
    property QtObject module: null    ///< HttpModule*  — UI 层模块
    property bool nightMode: false

    function cardC() { return nightMode ? "#252536" : "white" }
    function borderC() { return nightMode ? "#3a3a4a" : "#e0e0e0" }
    function subC() { return nightMode ? "#fff" : "black" }
    function acC() { return nightMode ? "#60a5fa" : "#0078D4" }
    function setEdit(){

    }


    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 6
        spacing: 8

        //标题行
        RowLayout{
            Layout.fillWidth: true
            Rectangle { width: 3; height: 18; color: acC(); radius: 1.5 }
            Text {
                text: qsTr("HTTP 配置"); font.pixelSize: 15; font.bold: true
                color: nightMode ? "#ddd" : "#1a1a2e"
            }
        }

        //配置卡片
        Rectangle{
            Layout.fillWidth: true
            implicitHeight: grid.implicitHeight + 16
            color: cardC(); radius: 6; border.color: borderC()

            GridLayout{
                id: grid
                anchors.left: parent.left; anchors.right: parent.right
                anchors.top: parent.top; anchors.margins: 8
                columns: 2; rowSpacing: 8; columnSpacing: 8

                // 请求行区域：方法 + URL
                ComboBox {
                    id: methodBox
                    model: ["GET", "POST", "PUT", "DELETE"]
                    currentIndex: 0
                }
                TextField {
                    id: urlEdit
                    Layout.fillWidth: true
                    text: httpBackend? httpBackend.lastUrl : "http://httpbin.org/get"
                }

                // 请求头输入
                Text{ text: qsTr("请求头(每行 key:value)"); color: subC()}
                TextField {
                    id: headerEdit
                    text:  httpBackend? httpBackend.lastHeader :"Content-Type: application/json"
                    Layout.fillWidth: true
                }

                // 请求Body输入
                Text{ text: qsTr("请求Body"); color: subC()}
                TextField {
                    id: bodyEdit
                    placeholderText: "除GET和DELETE请求外需要合法JSON，即需要双引号"
                    Layout.fillWidth: true
                }
            }

        }

        // 操作按钮
        RowLayout {
            Button {

                contentItem: Text {
                    text: "发送请求"
                    color: "white"
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                enabled: httpBackend !== null && !httpBackend.isBusy
                background: Rectangle { radius: 4
                    color: httpBackend !== null && !httpBackend.isBusy ? "#0078D4" : "#c0c0c0"
                }
                onClicked: {
                    if (httpBackend) {
                                httpBackend.sendRequest(
                                    methodBox.currentText,
                                    urlEdit.text,
                                    bodyEdit.text,
                                    headerEdit.text
                                )
                            }
                }
            }
            Button {
                text: "取消请求"
                background: Rectangle{
                    radius:4
                }
                onClicked: {
                    if (httpBackend) httpBackend.cancelRequest()
                }
            }
            Button {
                text: "保存配置"
                background: Rectangle{
                    radius:4
                }
                onClicked: {
                    if (httpBackend) {
                        httpBackend.onSaveConfigClicked(
                                    urlEdit.text,
                                    headerEdit.text
                                    )
                    }
                }
            }
            Button {
                text: "加载配置"
                background: Rectangle{
                    radius:4
                }
                onClicked: {
                    if (httpBackend){
                        httpBackend.onLoadConfigClicked()
                    }
                }
            }
            Label {
                text: "状态码：" + (httpBackend ? httpBackend.statusCode : 0)
                color: subC()
            }
        }
    }
}
