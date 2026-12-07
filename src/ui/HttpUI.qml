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



    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 6

        // 请求行区域：方法 + URL
        RowLayout {
            Layout.fillWidth: true
            spacing: 4
            ComboBox {
                id: methodBox
                model: ["GET", "POST", "PUT", "DELETE"]
                currentIndex: 0
            }
            TextField {
                id: urlEdit
                Layout.fillWidth: true
                text: "http://httpbin.org/get"
            }
        }

        // 请求头输入
        GroupBox {
            title: "请求头(每行 key:value)"
            Layout.fillWidth: true
            height: 100
            TextEdit {
                anchors.fill: parent
                id: headerEdit
                text: "Content-Type: application/json"
            }
        }

        // 请求Body输入
        GroupBox {
            title: "请求Body"
            Layout.fillWidth: true
            height:120
            TextEdit {
                anchors.fill: parent
                id: bodyEdit
            }
        }

        // 操作按钮
        RowLayout {
            Button {
                text: "发送请求"
                enabled: httpBackend !== null && !httpBackend.isBusy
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
                onClicked: {
                    if (httpBackend) httpBackend.cancelRequest()
                }
            }
            Label {
                text: "状态码：" + (httpBackend ? httpBackend.statusCode : 0)
            }
        }

        //响应头
        // GroupBox {
        //     title: "响应头"
        //     Layout.fillWidth: true
        //     height: 100
        //     TextEdit {
        //         anchors.fill: parent
        //         readOnly: true
        //         text: httpBackend ? httpBackend.responseHeaders : ""
        //     }
        // }

        // // 响应体
        // GroupBox {
        //     title: "响应Body(自动美化JSON)"
        //     Layout.fillWidth: true
        //     Layout.fillHeight: true
        //     TextEdit {
        //         anchors.fill: parent
        //         readOnly: true
        //         text: httpBackend ? httpBackend.responseBody : ""
        //     }
        // }

        // // 日志输出
        // GroupBox {
        //     title:"运行日志"
        //     height:120
        //     Layout.fillWidth:true
        //     TextEdit {
        //         id: logView
        //         anchors.fill:parent
        //         readOnly:true
        //     }
        // }
    }

    // Connections {
    //     target: httpBackend
    //     function onLogMessage(msg){
    //         logView.append(msg)
    //     }
    // }
}
