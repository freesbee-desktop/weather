pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Freesbee.UI

Dialog {
    id: root

    property string appVersion: "0.45.0"

    signal openUrlRequested(string url)

    title: qsTr("About Weather")
    preferredWidth: 360

    ColumnLayout {
        width: parent.width
        spacing: 14

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 8

            Image {
                Layout.alignment: Qt.AlignHCenter
                Layout.preferredWidth: 64
                Layout.preferredHeight: 64
                source: "qrc:/qt/qml/Freesbee/Weather/assets/icons/freesbee-weather.svg"
                sourceSize.width: 64
                sourceSize.height: 64
                smooth: true
            }

            Row {
                Layout.alignment: Qt.AlignHCenter
                spacing: 8

                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: qsTr("Weather")
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textXl
                    font.weight: Font.Bold
                    color: Theme.textPrimary
                }

                Badge {
                    anchors.verticalCenter: parent.verticalCenter
                    pill: true
                    text: "v" + root.appVersion
                    colorScheme: Badge.Color.Primary
                }
            }

            Text {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                text: qsTr("Weather forecasts for the Freesbee desktop, powered by Open-Meteo.")
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textSm
                color: Theme.textSecondary
            }
        }

        Divider { Layout.fillWidth: true }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 8

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                Text {
                    text: qsTr("Copyright")
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textXs
                    font.weight: Font.DemiBold
                    color: Theme.textSecondary
                }

                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignRight
                    elide: Text.ElideRight
                    text: qsTr("© 2026 Adjamilton Junior")
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textXs
                    color: Theme.textPrimary
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                Text {
                    text: qsTr("License")
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textXs
                    font.weight: Font.DemiBold
                    color: Theme.textSecondary
                }

                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignRight
                    text: qsTr("BSD-2-Clause")
                    font.family: Theme.fontFamilyMono
                    font.pixelSize: Theme.textXs
                    color: Theme.textPrimary
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                Text {
                    text: qsTr("Forecast data")
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textXs
                    font.weight: Font.DemiBold
                    color: Theme.textSecondary
                }

                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignRight
                    text: "Open-Meteo"
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textXs
                    color: Theme.textPrimary
                }
            }
        }
    }

    footer: Row {
        spacing: Theme.sp2

        Button {
            text: qsTr("GitHub")
            iconName: Icons.githubLogo
            variant: Button.Variant.Ghost
            size: Button.Size.Sm
            onClicked: root.openUrlRequested("https://github.com/freesbee-desktop/weather")
        }

        Button {
            text: qsTr("Close")
            variant: Button.Variant.Filled
            size: Button.Size.Sm
            onClicked: root.close()
        }
    }
}
