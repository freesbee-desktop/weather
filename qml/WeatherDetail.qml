pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Freesbee.UI

Flickable {
    id: root

    property var weather: ({})
    property bool loading: false
    property string errorMessage: ""

    signal refreshRequested()

    readonly property bool hasData: Boolean(weather.hasData)

    contentWidth: width
    contentHeight: mainCol.implicitHeight + 40
    clip: true
    boundsBehavior: Flickable.StopAtBounds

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

    ColumnLayout {
        id: mainCol
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 20
        spacing: 14

        // Non-blocking error banner (cached data stays visible underneath)
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: errRow.implicitHeight + 16
            visible: root.errorMessage !== ""
            radius: Theme.radiusMd
            color: Theme.errorSubtle

            RowLayout {
                id: errRow
                anchors.fill: parent
                anchors.margins: 8
                spacing: 8

                Text {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    textFormat: Text.PlainText
                    text: root.errorMessage
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textXs
                    color: Theme.error
                }

                Button {
                    text: qsTr("Retry")
                    size: Button.Size.Sm
                    variant: Button.Variant.Ghost
                    onClicked: root.refreshRequested()
                }
            }
        }

        // 1. Hero card
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 116
            radius: Theme.radiusLg
            color: Theme.surface
            border.color: Theme.border
            border.width: 1

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 22
                anchors.rightMargin: 22
                anchors.topMargin: 16
                anchors.bottomMargin: 16
                spacing: 16

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 4

                    Text {
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                        textFormat: Text.PlainText
                        text: String(root.weather.cityName ?? "")
                        font.family: Theme.fontFamily
                        font.pixelSize: 24
                        font.weight: Font.Bold
                        color: Theme.textPrimary
                    }

                    Text {
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                        textFormat: Text.PlainText
                        text: {
                            const loc = String(root.weather.location ?? "")
                            const upd = String(root.weather.updatedText ?? "")
                            if (loc !== "" && upd !== "") return loc + "  ·  " + upd
                            return loc !== "" ? loc : upd
                        }
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textXs
                        color: Theme.textSecondary
                    }

                    Item { Layout.fillHeight: true }

                    Text {
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                        textFormat: Text.PlainText
                        visible: root.hasData
                        text: qsTr("%1  ·  Feels like %2  ·  H: %3  L: %4")
                                  .arg(String(root.weather.condition ?? ""))
                                  .arg(String(root.weather.feelsLikeText ?? "--"))
                                  .arg(String(root.weather.highText ?? "--"))
                                  .arg(String(root.weather.lowText ?? "--"))
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textSm
                        font.weight: Font.Medium
                        color: Theme.textPrimary
                    }

                    Text {
                        visible: !root.hasData
                        text: root.loading ? qsTr("Loading forecast…") : qsTr("No forecast loaded yet.")
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textSm
                        color: Theme.textSecondary
                    }
                }

                Row {
                    visible: root.hasData
                    spacing: 14
                    Layout.alignment: Qt.AlignVCenter

                    Icon {
                        anchors.verticalCenter: parent.verticalCenter
                        name: root.weatherGlyph(String(root.weather.iconKey ?? "cloud"))
                        size: 46
                        color: Boolean(root.weather.isWarm) ? FreesbeeTheme.honey : Theme.info
                    }

                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: String(root.weather.tempText ?? "--")
                        font.family: Theme.fontFamily
                        font.pixelSize: 48
                        font.weight: Font.Bold
                        color: Theme.textPrimary
                    }
                }
            }
        }

        // 2. Hourly forecast strip (next 24 hours)
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 124
            visible: root.hasData
            radius: Theme.radiusLg
            color: Theme.surface
            border.color: Theme.border
            border.width: 1

            ColumnLayout {
                anchors.fill: parent
                anchors.leftMargin: 18
                anchors.rightMargin: 18
                anchors.topMargin: 12
                anchors.bottomMargin: 10
                spacing: 8

                Text {
                    text: qsTr("HOURLY FORECAST")
                    font.family: Theme.fontFamily
                    font.pixelSize: 10
                    font.weight: Font.DemiBold
                    color: Theme.textSecondary
                }

                Divider { Layout.fillWidth: true }

                Flickable {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    contentWidth: hourlyRow.implicitWidth
                    contentHeight: height
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds

                    Row {
                        id: hourlyRow
                        height: parent.height
                        spacing: 6

                        Repeater {
                            model: root.weather.hourly ?? []

                            delegate: Rectangle {
                                id: hourTile

                                required property var modelData

                                readonly property bool isNow: Boolean(modelData.isNow)
                                readonly property string precip: String(modelData.precipText ?? "")

                                width: 68
                                height: parent.height
                                radius: Theme.radiusMd
                                color: isNow ? Theme.surfaceVariant : "transparent"

                                Column {
                                    anchors.centerIn: parent
                                    spacing: 4

                                    Text {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        text: String(hourTile.modelData.timeLabel ?? "")
                                        font.family: Theme.fontFamily
                                        font.pixelSize: Theme.textXs
                                        font.weight: hourTile.isNow ? Font.DemiBold : Font.Normal
                                        color: hourTile.isNow ? Theme.textPrimary : Theme.textSecondary
                                    }

                                    Icon {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        name: root.weatherGlyph(String(hourTile.modelData.iconKey ?? "cloud"))
                                        size: 19
                                        color: Boolean(hourTile.modelData.isWarm) ? FreesbeeTheme.honey : Theme.info
                                    }

                                    Text {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        text: String(hourTile.modelData.tempText ?? "--")
                                        font.family: Theme.fontFamily
                                        font.pixelSize: Theme.textSm
                                        font.weight: Font.DemiBold
                                        color: Theme.textPrimary
                                    }

                                    Item {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        width: 48
                                        height: 13

                                        Text {
                                            anchors.centerIn: parent
                                            text: hourTile.precip
                                            font.family: Theme.fontFamily
                                            font.pixelSize: 10
                                            font.weight: Font.DemiBold
                                            color: Theme.info
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }

        // 3. Bottom two-column section: 7-Day Forecast + 2x2 Metrics
        RowLayout {
            Layout.fillWidth: true
            visible: root.hasData
            spacing: 14

            // 7-Day Forecast card
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredWidth: 57
                Layout.preferredHeight: 288
                radius: Theme.radiusLg
                color: Theme.surface
                border.color: Theme.border
                border.width: 1

                ColumnLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 18
                    anchors.rightMargin: 18
                    anchors.topMargin: 12
                    anchors.bottomMargin: 12
                    spacing: 6

                    Text {
                        text: qsTr("7-DAY FORECAST")
                        font.family: Theme.fontFamily
                        font.pixelSize: 10
                        font.weight: Font.DemiBold
                        color: Theme.textSecondary
                    }

                    Divider { Layout.fillWidth: true }

                    Repeater {
                        model: root.weather.daily ?? []

                        delegate: ColumnLayout {
                            id: dayRow

                            required property var modelData
                            required property int index

                            readonly property real loFrac: Number(modelData.loFrac ?? 0)
                            readonly property real hiFrac: Number(modelData.hiFrac ?? 1)

                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            spacing: 0

                            Divider {
                                Layout.fillWidth: true
                                visible: dayRow.index > 0
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                spacing: 8

                                Text {
                                    Layout.preferredWidth: 46
                                    text: String(dayRow.modelData.dayLabel ?? "")
                                    font.family: Theme.fontFamily
                                    font.pixelSize: Theme.textSm
                                    font.weight: Boolean(dayRow.modelData.isToday) ? Font.DemiBold : Font.Normal
                                    color: Theme.textPrimary
                                }

                                Icon {
                                    Layout.preferredWidth: 20
                                    name: root.weatherGlyph(String(dayRow.modelData.iconKey ?? "cloud"))
                                    size: 17
                                    color: Boolean(dayRow.modelData.isWarm) ? FreesbeeTheme.honey : Theme.info
                                }

                                Text {
                                    Layout.preferredWidth: 30
                                    horizontalAlignment: Text.AlignRight
                                    text: String(dayRow.modelData.precipText ?? "")
                                    font.family: Theme.fontFamily
                                    font.pixelSize: 10
                                    font.weight: Font.DemiBold
                                    color: Theme.info
                                }

                                Text {
                                    Layout.preferredWidth: 28
                                    horizontalAlignment: Text.AlignRight
                                    text: String(dayRow.modelData.lowText ?? "")
                                    font.family: Theme.fontFamily
                                    font.pixelSize: Theme.textXs
                                    color: Theme.textSecondary
                                }

                                // Relative temperature range bar (cool -> warm)
                                Rectangle {
                                    id: rangeTrack
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 6
                                    radius: 3
                                    color: Theme.surfaceVariant
                                    clip: true

                                    Rectangle {
                                        x: dayRow.loFrac * rangeTrack.width
                                        width: Math.max(8, (dayRow.hiFrac - dayRow.loFrac) * rangeTrack.width)
                                        height: parent.height
                                        radius: 3
                                        gradient: Gradient {
                                            orientation: Gradient.Horizontal
                                            GradientStop { position: 0.0; color: Theme.info }
                                            GradientStop { position: 1.0; color: FreesbeeTheme.honey }
                                        }
                                    }
                                }

                                Text {
                                    Layout.preferredWidth: 28
                                    horizontalAlignment: Text.AlignRight
                                    text: String(dayRow.modelData.highText ?? "")
                                    font.family: Theme.fontFamily
                                    font.pixelSize: Theme.textXs
                                    font.weight: Font.DemiBold
                                    color: Theme.textPrimary
                                }
                            }
                        }
                    }
                }
            }

            // 2x2 Essential Metrics grid
            GridLayout {
                Layout.fillWidth: true
                Layout.preferredWidth: 43
                Layout.preferredHeight: 288
                columns: 2
                rowSpacing: 12
                columnSpacing: 12

                // Humidity
                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: Theme.radiusLg
                    color: Theme.surface
                    border.color: Theme.border
                    border.width: 1

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 4

                        Row {
                            spacing: 6
                            Icon {
                                anchors.verticalCenter: parent.verticalCenter
                                name: Icons.drop
                                size: 14
                                color: Theme.info
                            }
                            Text {
                                anchors.verticalCenter: parent.verticalCenter
                                text: qsTr("HUMIDITY")
                                font.family: Theme.fontFamily
                                font.pixelSize: 10
                                font.weight: Font.DemiBold
                                color: Theme.textSecondary
                            }
                        }

                        Item { Layout.fillHeight: true }

                        Text {
                            text: String(root.weather.humidityText ?? "--")
                            font.family: Theme.fontFamily
                            font.pixelSize: 24
                            font.weight: Font.Bold
                            color: Theme.textPrimary
                        }

                        Item { Layout.fillHeight: true }

                        Text {
                            Layout.fillWidth: true
                            elide: Text.ElideRight
                            text: String(root.weather.dewPointText ?? "")
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.textXs
                            color: Theme.textSecondary
                        }
                    }
                }

                // Wind
                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: Theme.radiusLg
                    color: Theme.surface
                    border.color: Theme.border
                    border.width: 1

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 4

                        Row {
                            spacing: 6
                            Icon {
                                anchors.verticalCenter: parent.verticalCenter
                                name: Icons.wind
                                size: 14
                                color: Theme.textSecondary
                            }
                            Text {
                                anchors.verticalCenter: parent.verticalCenter
                                text: qsTr("WIND")
                                font.family: Theme.fontFamily
                                font.pixelSize: 10
                                font.weight: Font.DemiBold
                                color: Theme.textSecondary
                            }
                        }

                        Item { Layout.fillHeight: true }

                        Text {
                            text: String(root.weather.windText ?? "--")
                            font.family: Theme.fontFamily
                            font.pixelSize: 22
                            font.weight: Font.Bold
                            color: Theme.textPrimary
                        }

                        Item { Layout.fillHeight: true }

                        Text {
                            Layout.fillWidth: true
                            elide: Text.ElideRight
                            text: String(root.weather.windDetail ?? "")
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.textXs
                            color: Theme.textSecondary
                        }
                    }
                }

                // UV Index
                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: Theme.radiusLg
                    color: Theme.surface
                    border.color: Theme.border
                    border.width: 1

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 4

                        Row {
                            spacing: 6
                            Icon {
                                anchors.verticalCenter: parent.verticalCenter
                                name: Icons.sun
                                size: 14
                                color: FreesbeeTheme.honey
                            }
                            Text {
                                anchors.verticalCenter: parent.verticalCenter
                                text: qsTr("UV INDEX")
                                font.family: Theme.fontFamily
                                font.pixelSize: 10
                                font.weight: Font.DemiBold
                                color: Theme.textSecondary
                            }
                        }

                        Item { Layout.fillHeight: true }

                        Text {
                            text: String(root.weather.uvValue ?? "--")
                            font.family: Theme.fontFamily
                            font.pixelSize: 24
                            font.weight: Font.Bold
                            color: Theme.textPrimary
                        }

                        Item { Layout.fillHeight: true }

                        Text {
                            Layout.fillWidth: true
                            elide: Text.ElideRight
                            text: String(root.weather.uvLabel ?? "")
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.textXs
                            color: Theme.textSecondary
                        }
                    }
                }

                // Sunrise / Sunset
                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: Theme.radiusLg
                    color: Theme.surface
                    border.color: Theme.border
                    border.width: 1

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 4

                        Row {
                            spacing: 6
                            Icon {
                                anchors.verticalCenter: parent.verticalCenter
                                name: Icons.sunHorizon
                                size: 14
                                color: FreesbeeTheme.honey
                            }
                            Text {
                                anchors.verticalCenter: parent.verticalCenter
                                text: qsTr("SUNRISE")
                                font.family: Theme.fontFamily
                                font.pixelSize: 10
                                font.weight: Font.DemiBold
                                color: Theme.textSecondary
                            }
                        }

                        Item { Layout.fillHeight: true }

                        Text {
                            text: String(root.weather.sunrise ?? "--:--")
                            font.family: Theme.fontFamily
                            font.pixelSize: 24
                            font.weight: Font.Bold
                            color: Theme.textPrimary
                        }

                        Item { Layout.fillHeight: true }

                        Text {
                            Layout.fillWidth: true
                            elide: Text.ElideRight
                            text: String(root.weather.sunset ?? "")
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.textXs
                            color: Theme.textSecondary
                        }
                    }
                }
            }
        }
    }
}
