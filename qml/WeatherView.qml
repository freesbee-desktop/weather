pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Freesbee.UI
import Freesbee.Weather

Item {
    id: root

    required property WeatherController controller

    signal closeRequested()

    readonly property var menus: [
        {
            label: qsTr("File"),
            items: [
                { label: qsTr("Search City"), shortcut: "Ctrl+F", action: function() { sidebar.focusSearch() } },
                { label: qsTr("Refresh"), shortcut: "Ctrl+R", action: function() { root.controller.refreshSelected() } },
                { separator: true },
                { label: qsTr("Close Window"), shortcut: "Ctrl+W", action: function() { root.closeRequested() } }
            ]
        },
        {
            label: qsTr("View"),
            items: [
                {
                    label: qsTr("Celsius (°C)"),
                    action: function() { root.controller.useFahrenheit = false }
                },
                {
                    label: qsTr("Fahrenheit (°F)"),
                    action: function() { root.controller.useFahrenheit = true }
                },
                { separator: true },
                {
                    label: Theme.dark ? qsTr("Light Mode") : qsTr("Dark Mode"),
                    action: function() { Theme.dark = !Theme.dark }
                }
            ]
        },
        {
            label: qsTr("Help"),
            items: [
                { label: qsTr("About Weather"), action: function() { aboutDialog.open() } }
            ]
        }
    ]

    Shortcut {
        sequence: "Ctrl+F"
        onActivated: sidebar.focusSearch()
    }

    Shortcut {
        sequence: "Ctrl+R"
        onActivated: root.controller.refreshSelected()
    }

    Shortcut {
        sequence: "F5"
        onActivated: root.controller.refreshSelected()
    }

    Shortcut {
        sequence: "Ctrl+W"
        onActivated: root.closeRequested()
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        CitySidebar {
            id: sidebar
            Layout.preferredWidth: 238
            Layout.fillHeight: true
            controller: root.controller
            onAboutRequested: aboutDialog.open()
        }

        // Right-hand detail area
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            EmptyCitiesView {
                anchors.fill: parent
                visible: root.controller.cities.length === 0
                onSearchRequested: sidebar.focusSearch()
            }

            WeatherDetail {
                anchors.fill: parent
                visible: root.controller.cities.length > 0
                weather: root.controller.selectedWeather
                loading: root.controller.loading
                errorMessage: root.controller.errorMessage
                onRefreshRequested: root.controller.refreshSelected()
            }
        }
    }

    AboutDialog {
        id: aboutDialog
        appVersion: root.controller.appVersion
        onOpenUrlRequested: url => root.controller.openUrl(url)
    }
}
