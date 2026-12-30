
import QtQuick 2.7
import QtQuick.Controls 2.2
import QtQuick.Window 2.2

Window {
	id: mainWindow
	visible: true

	Rectangle {
		id: mainArea
		anchors.fill: parent

		StackView {
			id: mainStack
			objectName: "mainStack"
			initialItem: mainMenu
			anchors.fill: parent
		}

		MainMenu {
			id: mainMenu
			objectName: "mainMenu"
		}
	}

	width: 1280
	height: 800
	minimumWidth: 960
	minimumHeight: 640

	Component.onCompleted: {
		mainWindow.showFullScreen();
	}

	Shortcut {
		sequence: StandardKey.Quit
		context: Qt.ApplicationShortcut
		onActivated: Qt.quit()
	}
}
