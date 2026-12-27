pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Freesbee.UI

Item {
    id: root

    signal searchRequested()

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(parent.width - 64, 340)
        spacing: 12

        Image {
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: 64
            Layout.preferredHeight: 64
            source: "qrc:/qt/qml/Freesbee/Weather/assets/icons/freesbee-weather.svg"
            sourceSize.width: 64
            sourceSize.height: 64
            smooth: true
        }

        Text {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("Add a city to get started")
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textLg
            font.weight: Font.DemiBold
            color: Theme.textPrimary
        }

        Text {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            text: qsTr("Search for any city in the sidebar to view current conditions, hourly updates, and a 7-day forecast.")
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textSm
            color: Theme.textSecondary
        }

        Button {
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: 6
            text: qsTr("Search City")
            iconName: Icons.magnifyingGlass
            variant: Button.Variant.Filled
            radius: Theme.radiusMd
            onClicked: root.searchRequested()
        }
    }
}
