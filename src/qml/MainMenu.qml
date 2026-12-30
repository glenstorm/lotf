import QtQuick 2.7
import QtQuick.Controls 2.2

Component {
	Rectangle {
		color: "#bae1ff"

		function openNewGame() {
			mainStack.push(newGame)
		}

		Column {
			anchors.horizontalCenter: parent.horizontalCenter
			anchors.verticalCenter: parent.verticalCenter

			spacing: 10

			MenuButton {
				text: qsTr("New Game")
				onClicked: mainStack.push(newGame)
			}

			MenuButton {
				text: qsTr("Credits")
				onClicked: mainStack.push(credits)
			}

			MenuButton {
				text: qsTr("Quit to OS")
				onClicked: Qt.quit()
			}
		}

		NewGame {
			id: newGame
			objectName: "newGame"
		}

		Credits {
			id: credits
		}
	}
}
