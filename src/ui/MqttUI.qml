import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12

Rectangle {
    id:mainLayout
    color: nightMode ? "#1a1a2e" : "#f0f2f5"

    property QtObject mqttBackend: null   ///< MqttBackend* — Network 层后端
    property QtObject module: null    ///< MqttModule*  — UI 层模块
    property bool nightMode: false
    property bool isBound: module ? module.isBound : false
    property bool isSub: module ? module.isSubscribe : false

    function cardC() { return nightMode ? "#252536" : "white" }
    function borderC() { return nightMode ? "#3a3a4a" : "#e0e0e0" }
    function subC() { return nightMode ? "#fff" : "black" }
    function acC() { return nightMode ? "#60a5fa" : "#0078D4" }

    Connections{
        target: module

        function onLogMsg(msg) {
            // console.log(msg)
            recvText.text += msg
            recvText.cursorPosition = recvText.length
        }

        function onMessageRecived(topic, payload) {

            recvText.append("[" + new Date().toLocaleString() + "] topic:" + topic + "\n" + payload + "\n\n")
            recvText.cursorPosition = recvText.length
        }
    }

    ColumnLayout{
        anchors.fill:mainLayout
        anchors.margins: 8
        spacing: 6
        //标题行
        RowLayout{
            Layout.fillWidth: true
            Rectangle { width: 3; height: 18; color: acC(); radius: 1.5 }
            Text {
                text: qsTr("MQTT 配置"); font.pixelSize: 15; font.bold: true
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

                //name
                Text{ text: qsTr("Name"); color: subC()}
                TextField {
                    id: nameEdit
                    text:  module? module.lastName :""
                    Layout.fillWidth: true
                }

                //Client ID
                Text{text: qsTr("Client ID");color:subC() }
                TextField{
                    id: idEdit
                    Layout.fillWidth: true
                    text: module? module.clientId : ""
                }

                //Host
                Text{text: qsTr("Host");color:subC() }
                RowLayout{
                    ComboBox{
                        id: methodBox
                        model: ["mqtt://", "mqtts://", "ws://", "wss://"]
                        currentIndex: 0
                    }
                    TextField{
                        id: hostEdit
                        Layout.fillWidth: true
                        text: module? module.lastHost:"127.0.0.1"
                    }
                }

                //Port
                Text{text: qsTr("Port");color:subC() }
                SpinBox{
                    id: portBox
                    Layout.fillWidth: true
                    to: 65535
                    value: module? module.lastPort: 1883
                    editable: true

                }

                Text{text: qsTr("UserName");color:subC() }
                TextField{
                    id: userNameEdit
                    Layout.fillWidth: true
                    placeholderText: "tom"
                }

                Text{text: qsTr("Password");color:subC() }
                TextField{
                    id: passWordEdit
                    Layout.fillWidth: true
                    placeholderText: "123456"
                }
            }

        }

        //操作按钮
        RowLayout{

            //connect or disconnect
            Button{
                id:openBtn
                text:isBound? qsTr("disconnect"):qsTr("connect")
                enabled: module != null
                contentItem: Text {
                    text: openBtn.text; color: "white"; font: openBtn.font
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle{
                    radius:6
                    color: isBound ? "#D13438"
                           : openBtn.enabled ? "#0078D4" : "#c0c0c0"
                }
                onClicked: {
                    if(isBound){
                        module.close()
                    }else{
                        module.openwithParams(
                            nameEdit.text,
                            idEdit.text,
                            methodBox.currentText,
                            hostEdit.text,
                            portBox.value,
                            userNameEdit.text,
                            passWordEdit.text
                        )
                    }
                }
            }

            // 保存配置按钮
            Button {
                text: qsTr("保存配置"); implicitHeight: 32;
                onClicked: {
                    if (module) module.saveConfig(
                        hostEdit.text,
                        portBox.value
                    )
                }
            }

            // 加载配置按钮
            Button {
                text: qsTr("加载配置"); implicitHeight: 32;
                onClicked: {
                    if (module) module.loadConfig()
                }
            }

            Item { Layout.fillWidth: true }
        }

        RowLayout{
            spacing: 8
            ColumnLayout{
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignTop
                // 订阅主题区
                Rectangle{
                    Layout.fillWidth: true
                    implicitHeight: subGrid.implicitHeight + 16
                    color: cardC(); radius: 6; border.color: borderC()
                    GridLayout{
                        id: subGrid
                        anchors.left: parent.left; anchors.right: parent.right
                        anchors.top: parent.top; anchors.margins: 8
                        columns: 2; rowSpacing: 8; columnSpacing: 8

                        Text{ text: qsTr("订阅主题"); color: subC() }
                        TextField{
                            id: subTopicEdit
                            Layout.fillWidth: true
                            placeholderText: "topic/#"
                        }

                        Text{ text: qsTr("QOS"); color: subC() }
                        RowLayout{
                            ComboBox{
                                id: subQosBox
                                model: ["0","1","2"]
                                currentIndex: 0
                            }
                            Button{
                                id:subBtn
                                text: isSub ?qsTr("取消订阅"):qsTr("订阅")
                                enabled: module != null
                                contentItem: Text {
                                    text: subBtn.text; color: "white"; font: subBtn.font
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                }
                                background: Rectangle{
                                    radius:6
                                    color: isSub ? "#D13438"
                                           : subBtn.enabled ? "#0078D4" : "#c0c0c0"
                                }
                                onClicked: {
                                    if(isSub){
                                        module.unsubscribeTopic(subTopicEdit.text)
                                    }else{
                                        module.subscribeTopic(
                                            subTopicEdit.text,
                                            parseInt(subQosBox.currentText)
                                        )
                                    }
                                }
                            }
                        }
                    }
                }

                //发布主题消息区
                Rectangle{
                    Layout.fillWidth: true
                    implicitHeight: pubGrid.implicitHeight + 16
                    color: cardC(); radius: 6; border.color: borderC()
                    GridLayout{
                        id: pubGrid
                        anchors.left: parent.left; anchors.right: parent.right
                        anchors.top: parent.top; anchors.margins: 8
                        columns: 2; rowSpacing: 8; columnSpacing: 8

                        Text{ text: qsTr("发布主题"); color: subC() }
                        TextField{
                            id: pubTopicEdit
                            Layout.fillWidth: true
                            text:"qt/mqtt/demo/pub"
                        }

                        Text{ text: qsTr("QOS"); color: subC() }
                        ComboBox{
                            id: pubQosBox
                            model: ["0","1","2"]
                            currentIndex: 0
                        }

                        Text{ text: qsTr("消息载荷"); color: subC() }
                        RowLayout{
                            Layout.fillWidth: true
                            spacing: 6
                            TextField{
                                id: pubPayloadEdit
                                Layout.fillWidth: true
                                // color: subC()
                                font.family: "Consolas"
                                font.pointSize: 10
                                wrapMode: TextEdit.WrapAnywhere
                                text:"hello mqtt"
                                height: Math.max(60, contentHeight)
                            }
                            Button{
                                contentItem: Text {
                                    text: qsTr("发布"); color: "white"; font: subBtn.font
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                }
                                background: Rectangle{ radius:6; color: "#0078D4" }
                                onClicked: {
                                    if(module){
                                        module.publishMsg(pubTopicEdit.text, pubPayloadEdit.text, parseInt(pubQosBox.currentText))
                                    }
                                }
                            }
                        }
                    }
                }
            }
            // 接收消息展示区
            Rectangle{
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: cardC(); radius: 6; border.color: borderC()
                ColumnLayout{
                    anchors.fill: parent
                    anchors.margins: 8
                    spacing:4
                    RowLayout{
                        Layout.fillWidth:true
                        Text{ text: qsTr("接收消息"); color: subC(); font.bold:true }
                        Item{ Layout.fillWidth:true }
                        Button{
                            contentItem: Text {
                                text: qsTr("清空"); color: "white"; font: subBtn.font
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }

                            background: Rectangle{ radius:4; color:"#666" }
                            onClicked: recvText.text = ""
                        }
                    }
                    ScrollView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        TextEdit{
                            id: recvText
                            width: parent.width
                            height:Math.max(120,contentHeight)
                            readOnly: true
                            color: subC()
                            textFormat: TextEdit.RichText
                            font.family: "Consolas"
                            font.pointSize: 10
                            wrapMode: TextEdit.WrapAnywhere   // 自动折行
                        }
                    }
                }
            }
        }
    }
}
