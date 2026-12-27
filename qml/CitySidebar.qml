pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Freesbee.UI
import Freesbee.Weather

Rectangle {
    id: root

    required property WeatherController controller

    signal aboutRequested()

    color: Theme.panel

    function focusSearch() {
        searchField.forceActiveFocus()
        searchField.selectAll()
    }

    function weatherGlyph(key: string): string {
        switch (key) {
        case "sun":            return Icons.sun
        case "moonStars":      return Icons.moonStars
        case "cloudSun":       return Icons.cloudSun
        case "cloudMoon":      return Icons.cloudMoon
        case "cloudFog":       return Icons.cloudFog
        case "cloudRain":      return Icons.cloudRain
        case "cloudSnow":      return Icons.cloudSnow
        case "cloudLightning": return Icons.cloudLightning
        default:               return Icons.cloud
        }
    }

    // Right border divider separating sidebar from main content
    Rectangle {
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.right: parent.right
        width: 1
        color: Theme.border
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 14
        anchors.rightMargin: 15
        spacing: 12

        // Search city field
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 34
            radius: Theme.radiusMd
            color: Theme.surface
            border.color: searchField.activeFocus ? Theme.primary : Theme.border
            border.width: 1

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 8
                spacing: 8

                Icon {
                    name: Icons.magnifyingGlass
                    size: 14
                    color: Theme.textDisabled
                }

                TextInput {
                    id: searchField
                    Layout.fillWidth: true
                    verticalAlignment: TextInput.AlignVCenter
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textSm
                    color: Theme.textPrimary
                    selectionColor: Theme.primarySubtle
                    selectedTextColor: Theme.textPrimary
                    clip: true

                    onTextChanged: root.controller.searchCities(text)
                    Keys.onReturnPressed: {
                        if (root.controller.searchResults.length > 0) {
                            root.controller.addCityFromSearch(0)
                            text = ""
                        }
                    }
                    Keys.onEnterPressed: {
                        if (root.controller.searchResults.length > 0) {
                            root.controller.addCityFromSearch(0)
                            text = ""
                        }
                    }
                    Keys.onEscapePressed: {
                        text = ""
                        root.controller.clearSearch()
                    }

                    Text {
                        anchors.fill: parent
                        verticalAlignment: Text.AlignVCenter
                        text: qsTr("Search city…")
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textSm
                        color: Theme.textDisabled
                        visible: searchField.text === "" && !searchField.activeFocus
                    }
                }

                Item {
                    visible: searchField.text !== ""
                    Layout.preferredWidth: 18
                    Layout.preferredHeight: 18

                    Text {
                        anchors.centerIn: parent
                        text: "×"
                        font.family: Theme.fontFamily
                        font.pixelSize: 15
                        color: Theme.textSecondary
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            searchField.text = ""
                            root.controller.clearSearch()
                        }
                    }
                }
            }
        }

        // Geocoding search results (shown while typing)
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(220, searchCol.implicitHeight + 8)
            visible: searchField.text.trim().length >= 2
            radius: Theme.radiusMd
            color: Theme.surface
            border.color: Theme.border
            border.width: 1
            clip: true

            ColumnLayout {
                id: searchCol
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.margins: 4
                spacing: 2

                Text {
                    Layout.fillWidth: true
                    Layout.margins: 8
                    visible: root.controller.searching
                    text: qsTr("Searching…")
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textXs
                    color: Theme.textSecondary
                }

                Text {
                    Layout.fillWidth: true
                    Layout.margins: 8
                    visible: !root.controller.searching && root.controller.searchResults.length === 0
                    text: qsTr("No cities found.")
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textXs
                    color: Theme.textSecondary
                }

                Repeater {
                    model: root.controller.searchResults

                    delegate: Rectangle {
                        id: srRow

                        required property var modelData
                        required property int index

                        Layout.fillWidth: true
                        Layout.preferredHeight: 42
                        radius: Theme.radiusSm
                        color: srHover.hovered ? Theme.surfaceVariant : "transparent"

                        HoverHandler { id: srHover }

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 8
                            anchors.rightMargin: 8
                            spacing: 6

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 1

                                Text {
                                    Layout.fillWidth: true
                                    elide: Text.ElideRight
                                    textFormat: Text.PlainText
                                    text: String(srRow.modelData.name ?? "")
                                    font.family: Theme.fontFamily
                                    font.pixelSize: Theme.textSm
                                    font.weight: Font.DemiBold
                                    color: Theme.textPrimary
                                }

                                Text {
                                    Layout.fillWidth: true
                                    elide: Text.ElideRight
                                    textFormat: Text.PlainText
                                    text: String(srRow.modelData.subtitle ?? "")
                                    font.family: Theme.fontFamily
                                    font.pixelSize: 10
                                    color: Theme.textSecondary
                                }
                            }

                            Icon {
                                name: Icons.plus
                                size: 14
                                color: Theme.primary
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                root.controller.addCityFromSearch(srRow.index)
                                searchField.text = ""
                            }
                        }
                    }
                }
            }
        }

        // Saved cities list
        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 10
            model: root.controller.cities

            delegate: Rectangle {
                id: cityCard

                required property var modelData
                required property int index

                readonly property bool selected: root.controller.selectedIndex === index
                readonly property string localTime: String(modelData.localTime ?? "")
                readonly property string condition: String(modelData.condition ?? "")

                width: ListView.view.width
                height: 74
                radius: Theme.radiusMd
                color: selected ? Theme.surface : (cardHover.hovered ? Theme.surfaceVariant : Theme.panel)
                border.color: selected ? Theme.primary : Theme.border
                border.width: selected ? 1.4 : 1

                HoverHandler { id: cardHover }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.controller.selectCity(cityCard.index)
                }

                ColumnLayout {
                    anchors.left: parent.left
                    anchors.right: tempCol.left
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    anchors.leftMargin: 12
                    anchors.rightMargin: 8
                    anchors.topMargin: 10
                    anchors.bottomMargin: 10
                    spacing: 2

                    Text {
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                        textFormat: Text.PlainText
                        text: String(cityCard.modelData.name ?? "")
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textBase
                        font.weight: Font.DemiBold
                        color: Theme.textPrimary
                    }

                    Text {
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                        textFormat: Text.PlainText
                        text: cityCard.localTime !== ""
                              ? cityCard.localTime + " · " + cityCard.condition
                              : cityCard.condition
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textXs
                        color: Theme.textSecondary
                    }

                    Item { Layout.fillHeight: true }

                    Text {
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                        textFormat: Text.PlainText
                        text: String(cityCard.modelData.highLowText ?? "")
                        font.family: Theme.fontFamily
                        font.pixelSize: 10
                        font.weight: Font.Medium
                        color: Theme.textDisabled
                    }
                }

                ColumnLayout {
                    id: tempCol
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    anchors.rightMargin: 12
                    anchors.topMargin: 8
                    anchors.bottomMargin: 8
                    spacing: 2

                    Text {
                        Layout.alignment: Qt.AlignRight
                        text: String(cityCard.modelData.tempText ?? "--")
                        font.family: Theme.fontFamily
                        font.pixelSize: 23
                        font.weight: Font.DemiBold
                        color: Theme.textPrimary
                    }

                    Item { Layout.fillHeight: true }

                    Icon {
                        Layout.alignment: Qt.AlignRight
                        name: root.weatherGlyph(String(cityCard.modelData.iconKey ?? "cloud"))
                        size: 15
                        color: Boolean(cityCard.modelData.isWarm) ? FreesbeeTheme.honey : Theme.info
                    }
                }

                // Subtle remove button shown on hover
                Rectangle {
                    visible: cardHover.hovered && !root.controller.demoMode
                    anchors.top: parent.top
                    anchors.right: parent.right
                    anchors.topMargin: 4
                    anchors.rightMargin: 4
                    width: 18
                    height: 18
                    radius: 9
                    color: Theme.surfaceVariant

                    Text {
                        anchors.centerIn: parent
                        text: "×"
                        font.family: Theme.fontFamily
                        font.pixelSize: 12
                        color: Theme.textSecondary
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: mouse => {
                            mouse.accepted = true
                            root.controller.removeCity(cityCard.index)
                        }
                    }
                }
            }
        }

        Divider { Layout.fillWidth: true }

        // Sidebar footer: °C / °F toggle + Refresh + About
        RowLayout {
            Layout.fillWidth: true
            spacing: 6

            SegmentedControl {
                Layout.preferredHeight: 28
                model: ["°C", "°F"]
                currentIndex: root.controller.useFahrenheit ? 1 : 0
                onSelectionChanged: index => { root.controller.useFahrenheit = (index === 1) }
            }

            Item { Layout.fillWidth: true }

            Rectangle {
                Layout.preferredWidth: 28
                Layout.preferredHeight: 28
                radius: Theme.radiusSm
                color: refreshHover.hovered ? Theme.surfaceVariant : Theme.surface
                border.color: Theme.border
                border.width: 1

                HoverHandler { id: refreshHover }

                Icon {
                    anchors.centerIn: parent
                    name: Icons.arrowsClockwise
                    size: 14
                    color: root.controller.loading ? Theme.primary : Theme.textSecondary
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.controller.refreshAll()
                }
            }

            Rectangle {
                Layout.preferredWidth: 28
                Layout.preferredHeight: 28
                radius: Theme.radiusSm
                color: aboutHover.hovered ? Theme.surfaceVariant : Theme.surface
                border.color: Theme.border
                border.width: 1

                HoverHandler { id: aboutHover }

                Icon {
                    anchors.centerIn: parent
                    name: Icons.info
                    size: 14
                    color: Theme.textSecondary
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.aboutRequested()
                }
            }
        }
    }
}
