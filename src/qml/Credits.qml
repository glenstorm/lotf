import QtQuick 2.7
import QtQuick.Controls 2.2

Component {
	Rectangle {
		color: "#ffdfba"

		Column {
			anchors.horizontalCenter: parent.horizontalCenter
			anchors.verticalCenter: parent.verticalCenter
			spacing: 16

			Text {
				anchors.horizontalCenter: parent.horizontalCenter
				text: qsTr("Lotf — life of flies")
				font.pixelSize: 28
			}

			Text {
				anchors.horizontalCenter: parent.horizontalCenter
				horizontalAlignment: Text.AlignHCenter
				text: qsTr("Each fly lives in its own thread,\nthinks for up to T ms, and dies after age T*M.")
				font.pixelSize: 16
			}

			MenuIntButton {
				anchors.horizontalCenter: parent.horizontalCenter
				text: qsTr("Back")
				onClicked: mainStack.pop()
			}
		}
	}
}
