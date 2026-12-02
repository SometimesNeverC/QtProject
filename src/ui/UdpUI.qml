/**
 * @file    UdpUI.qml
 * @brief   UDP 模块配置界面 — QML 实现
 *
 * ==================== 新员工必读 ====================
 *
 * 【QML vs QWidget — 两种 UI 技术的对比】
 *
 *   特性          QWidget (.ui)           QML
 *   ─────────     ─────────────           ───
 *   语言          C++ / XML (.ui)         JavaScript / QML
 *   布局          代码或 UI 设计器         ColumnLayout/RowLayout
 *   数据绑定      信号槽 connect()         属性绑定 (property: value)
 *   主题          手动 setStyleSheet      属性绑定 + 状态切换
 *   学习曲线      平缓（接近传统 GUI）     需要理解声明式编程
 *   适合场景      桌面工具类软件            现代/流畅/动画 UI
 *
 * 【本文件的 C++ 绑定】
 *   root.backend → UdpBackend*   (C++ 侧设置)
 *   root.module  → UdpModule*    (C++ 侧设置)
 *
 *   QML 读取 backend.isBound → 更新 UI 状态
 *   QML 调用 module.open()/close() → 触发 C++ 逻辑
 */

import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

Rectangle {
    id: root
    color: nightMode ? "#1a1a2e" : "#f0f2f5"

    property QtObject backend: null   ///< UdpBackend* — Network 层后端
    property QtObject module: null    ///< UdpModule*  — UI 层模块
    property bool nightMode: false
    property bool isBound: backend ? backend.isBound : false

    function cardC() { return nightMode ? "#252536" : "white" }
    function borderC() { return nightMode ? "#3a3a4a" : "#e0e0e0" }
    function subC() { return nightMode ? "#888" : "#666" }
    function acC() { return nightMode ? "#60a5fa" : "#0078D4" }

    // 监听后端状态变化
    Connections {
        target: root.backend
        function onStatusChanged(bound) { root.isBound = bound }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 6
        spacing: 8

        // ── 标题行 ──
        RowLayout {
            Layout.fillWidth: true
            Rectangle { width: 3; height: 18; color: acC(); radius: 1.5 }
            Text {
                text: qsTr("UDP 配置"); font.pixelSize: 15; font.bold: true
                color: nightMode ? "#ddd" : "#1a1a2e"
            }
            Item { Layout.fillWidth: true }

            // 状态指示灯（QML 实现 — 对比 C++ 的 LedIndicator）
            Rectangle {
                width: 10; height: 10; radius: 5
                color: isBound ? "#22c55e" : "#999"
            }
            Text {
                text: isBound ? qsTr("● 已绑定") : qsTr("● 未绑定")
                font.pixelSize: 11; font.bold: true
                color: isBound ? "#22c55e" : subC()
            }
        }

        // ── 配置卡片 ──
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: grid.implicitHeight + 16
            color: cardC(); radius: 6; border.color: borderC()

            GridLayout {
                id: grid
                anchors.left: parent.left; anchors.right: parent.right
                anchors.top: parent.top; anchors.margins: 8
                columns: 2; rowSpacing: 6; columnSpacing: 8

                // 本地端口
                Text { text: qsTr("本地端口:"); color: subC(); font.pixelSize: 12 }
                SpinBox {
                    id: localPortSpin; from: 1; to: 65535; value: 5000
                    font.pixelSize: 12; Layout.fillWidth: true
                }

                // 目标 IP
                Text { text: qsTr("目标 IP:"); color: subC(); font.pixelSize: 12 }
                TextField {
                    id: targetIpField; text: "127.0.0.1"; font.pixelSize: 12
                    Layout.fillWidth: true; placeholderText: "127.0.0.1"
                }

                // 目标端口
                Text { text: qsTr("目标端口:"); color: subC(); font.pixelSize: 12 }
                SpinBox {
                    id: targetPortSpin; from: 1; to: 65535; value: 5001
                    font.pixelSize: 12; Layout.fillWidth: true
                }

                // 广播开关
                CheckBox {
                    id: broadcastChk; text: qsTr("广播"); checked: false
                    Layout.columnSpan: 2
                }

                // 本机 IP 显示
                Text { text: qsTr("本机 IP:"); color: subC(); font.pixelSize: 12 }
                Text {
                    id: localAddrText
                    text: qsTr("—"); font.pixelSize: 11; color: subC()
                    Layout.fillWidth: true
                }
            }
        }

        // ── 操作按钮 ──
        RowLayout {
            Layout.fillWidth: true; spacing: 6

            // 绑定/解绑按钮
            Button {
                id: openBtn
                text: isBound ? qsTr("解绑") : qsTr("绑定")
                implicitHeight: 32; font.pixelSize: 12; font.bold: true
                enabled: module !== null
                contentItem: Text {
                    text: openBtn.text; color: "white"; font: openBtn.font
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle { radius: 4
                    color: isBound ? "#D13438"
                           : openBtn.enabled ? "#0078D4" : "#c0c0c0"
                }
                onClicked: {
                    if (isBound) {
                        module.close()
                        root.isBound = false
                    } else {
                        module.openWithParams(
                            localPortSpin.value,
                            targetIpField.text,
                            targetPortSpin.value,
                            broadcastChk.checked
                        )
                    }
                }
            }

            // 保存配置按钮
            Button {
                text: qsTr("保存配置"); implicitHeight: 32; font.pixelSize: 12
                onClicked: {
                    if (module) module.saveConfig(
                        localPortSpin.value,
                        targetIpField.text,
                        targetPortSpin.value
                    )
                }
            }

            // 加载配置按钮
            Button {
                text: qsTr("加载配置"); implicitHeight: 32; font.pixelSize: 12
                onClicked: {
                    if (module) module.loadConfig()
                }
            }

            Item { Layout.fillWidth: true }
        }
    }

    // 组件加载完成后获取本机 IP
    Component.onCompleted: {
        if (module) {
            localAddrText.text = module.localAddresses()
        }
    }
}
