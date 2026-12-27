pragma ComponentBehavior: Bound
import QtQuick
import Freesbee.UI
import Freesbee.Weather

FreesbeeWindow {
    id: window

    required property WeatherController controller

    width: 880
    height: 610
    minimumWidth: 700
    minimumHeight: 480
    visible: true
    title: qsTr("Weather")
    appName: qsTr("Weather")
    helpPage: "weather"
    menus: view.menus

    Component.onCompleted: {
        if (window.controller.startDark)
            Theme.dark = true
    }

    WeatherView {
        id: view
        anchors.fill: parent
        controller: window.controller
        onCloseRequested: window.close()
    }
}
