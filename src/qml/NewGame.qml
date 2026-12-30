import QtQuick 2.7
import QtQuick.Controls 2.2
import QtGraphicalEffects 1.0

Component {
	Item {
		id: gamePage
		objectName: "gamePage"

		readonly property var iconSources: [
			"qrc:/icons/fly1.svg",
			"qrc:/icons/fly2.svg",
			"qrc:/icons/fly3.svg",
			"qrc:/icons/fly4.svg"
		]

		ListModel {
			id: flyModel
		}

		property int stackTick: 0

		function stupidityColor(stupidity) {
			var t = Math.max(1, game.flyStupidity)
			var ratio = Math.min(1, stupidity / t)
			return Qt.rgba(0.2 + 0.8 * ratio, 0.85 - 0.7 * ratio, 0.25, 0.85)
		}

		function stackOffset(seen, cellSize) {
			var col = seen % 2
			var row = Math.floor(seen / 2)
			return {
				x: (col - 0.5) * cellSize * 0.18,
				y: (row - 0.5) * cellSize * 0.18
			}
		}

		function applyStackOffsets() {
			var seen = ({})
			for (var i = 0; i < flyModel.count; ++i) {
				var item = flyModel.get(i)
				var key = item.cellX + ":" + item.cellY
				var count = seen[key] || 0
				var offset = stackOffset(count, boardHost.cellSize)
				flyModel.setProperty(i, "offsetX", offset.x)
				flyModel.setProperty(i, "offsetY", offset.y)
				seen[key] = count + 1
			}
		}

		function syncFlies() {
			var src = game.flies
			var rebuild = flyModel.count !== src.length
			if (!rebuild) {
				for (var i = 0; i < src.length; ++i) {
					if (flyModel.get(i).flyId !== src[i].id) {
						rebuild = true
						break
					}
				}
			}

			if (rebuild) {
				flyModel.clear()
				for (var n = 0; n < src.length; ++n) {
					flyModel.append({
						flyId: src[n].id,
						cellX: src[n].x,
						cellY: src[n].y,
						alive: src[n].alive,
						stupidity: src[n].stupidity,
						icon: src[n].icon,
						offsetX: 0,
						offsetY: 0
					})
				}
			} else {
				for (var k = 0; k < src.length; ++k) {
					flyModel.setProperty(k, "cellX", src[k].x)
					flyModel.setProperty(k, "cellY", src[k].y)
					flyModel.setProperty(k, "alive", src[k].alive)
					flyModel.setProperty(k, "stupidity", src[k].stupidity)
					flyModel.setProperty(k, "icon", src[k].icon)
				}
			}
			applyStackOffsets()
			stackTick++
		}

		Rectangle {
			anchors.fill: parent
			color: "#f4f7fb"
		}

		Rectangle {
			id: boardHost
			anchors.left: parent.left
			anchors.top: parent.top
			anchors.bottom: parent.bottom
			anchors.right: sideSetsId.left
			anchors.margins: 12
			color: "#ffffff"
			border.color: "#c5d0dc"

			readonly property real cellSize: Math.max(8, Math.floor(Math.min(width, height) / Math.max(1, game.sideOfSquare)))
			readonly property real boardSize: cellSize * game.sideOfSquare

			Flickable {
				id: boardFlick
				anchors.fill: parent
				contentWidth: Math.max(width, board.boardSize)
				contentHeight: Math.max(height, board.boardSize)
				clip: true

				Item {
					id: board
					width: boardHost.boardSize
					height: boardHost.boardSize
					readonly property real boardSize: boardHost.boardSize
					x: Math.max(0, (boardFlick.width - width) / 2)
					y: Math.max(0, (boardFlick.height - height) / 2)

					Canvas {
						id: drawingCanvas
						anchors.fill: parent
						onPaint: {
							var ctx = getContext("2d")
							ctx.reset()
							ctx.fillStyle = "#ffffff"
							ctx.fillRect(0, 0, width, height)
							var cells = game.sideOfSquare
							var step = boardHost.cellSize
							ctx.strokeStyle = "#9aa8b5"
							ctx.lineWidth = 1
							ctx.beginPath()
							for (var i = 0; i <= cells; ++i) {
								ctx.moveTo(0, i * step)
								ctx.lineTo(cells * step, i * step)
								ctx.moveTo(i * step, 0)
								ctx.lineTo(i * step, cells * step)
							}
							ctx.stroke()
							ctx.strokeStyle = "#2b5d8a"
							ctx.lineWidth = 2
							ctx.strokeRect(1, 1, cells * step - 2, cells * step - 2)
						}
					}

					Repeater {
						model: flyModel
						delegate: Item {
							id: flyIcon
							width: boardHost.cellSize
							height: boardHost.cellSize
							property int flyCellX: cellX
							property int flyCellY: cellY
							property int lastCellX: cellX
							property int lastCellY: cellY
							property real hop: 0
							property real facing: 0
							property real flap: 1
							property bool flightReady: false

							x: cellX * boardHost.cellSize + offsetX
							y: cellY * boardHost.cellSize + offsetY
							opacity: alive ? 1.0 : 0.45
							z: alive ? 2 : 1

							Behavior on x {
								NumberAnimation {
									duration: flyIcon.alive ? 220 : 0
									easing.type: Easing.InOutQuad
								}
							}
							Behavior on y {
								NumberAnimation {
									duration: flyIcon.alive ? 220 : 0
									easing.type: Easing.InOutQuad
								}
							}

							onFlyCellXChanged: flyIcon.startFlight()
							onFlyCellYChanged: flyIcon.startFlight()

							Component.onCompleted: flightReady = true

							function startFlight() {
								if (!flightReady || !alive)
									return
								var dx = cellX - lastCellX
								var dy = cellY - lastCellY
								lastCellX = cellX
								lastCellY = cellY
								if (dx === 0 && dy === 0)
									return
								facing = Math.atan2(dy, dx) * 180 / Math.PI + 90
								hopAnim.restart()
								flapAnim.restart()
							}

							SequentialAnimation {
								id: hopAnim
								NumberAnimation { target: flyIcon; property: "hop"; to: -Math.max(4, boardHost.cellSize * 0.28); duration: 110; easing.type: Easing.OutQuad }
								NumberAnimation { target: flyIcon; property: "hop"; to: 0; duration: 110; easing.type: Easing.InQuad }
							}

							SequentialAnimation {
								id: flapAnim
								NumberAnimation { target: flyIcon; property: "flap"; to: 0.72; duration: 70 }
								NumberAnimation { target: flyIcon; property: "flap"; to: 1.08; duration: 70 }
								NumberAnimation { target: flyIcon; property: "flap"; to: 1.0; duration: 80 }
							}

							Item {
								anchors.fill: parent
								transform: [
									Translate { y: flyIcon.hop },
									Rotation {
										origin.x: flyIcon.width / 2
										origin.y: flyIcon.height / 2
										angle: flyIcon.facing
									},
									Scale {
										origin.x: flyIcon.width / 2
										origin.y: flyIcon.height / 2
										xScale: flyIcon.flap
										yScale: 1.0
									}
								]

								Image {
									id: flyImage
									anchors.fill: parent
									anchors.margins: Math.max(1, boardHost.cellSize * 0.08)
									source: gamePage.iconSources[icon]
									fillMode: Image.PreserveAspectFit
									visible: false
								}

								ColorOverlay {
									anchors.fill: flyImage
									source: flyImage
									color: alive ? gamePage.stupidityColor(stupidity) : "#6b6b6b"
								}

								Text {
									anchors.centerIn: parent
									visible: !alive
									text: "X"
									color: "#8b1e1e"
									font.bold: true
									font.pixelSize: Math.max(10, boardHost.cellSize * 0.55)
								}
							}
						}
					}

					MouseArea {
						anchors.fill: parent
						acceptedButtons: Qt.LeftButton | Qt.RightButton
						enabled: !game.running
						onClicked: {
							var cellX = Math.floor(mouse.x / boardHost.cellSize)
							var cellY = Math.floor(mouse.y / boardHost.cellSize)
							if (mouse.button === Qt.RightButton)
								game.removeFly(cellX, cellY)
							else
								game.placeFly(cellX, cellY)
						}
					}
				}
			}
		}

		Rectangle {
			id: sideSetsId
			anchors.right: parent.right
			anchors.top: parent.top
			anchors.bottom: parent.bottom
			width: 280
			color: "#e8eef5"

			Flickable {
				anchors.fill: parent
				anchors.margins: 12
				contentHeight: controls.implicitHeight
				clip: true

				Column {
					id: controls
					width: parent.width
					spacing: 8

					Text {
						text: qsTr("Field settings")
						font.pixelSize: 20
						font.bold: true
					}

					Label { text: qsTr("M — field size") }
					TextField {
						id: sideOfSquare
						width: parent.width
						text: game.sideOfSquare
						enabled: !game.running
						validator: IntValidator { bottom: 1; top: 80 }
						onEditingFinished: game.sideOfSquare = parseInt(text)
					}

					Label { text: qsTr("N — flies per cell") }
					TextField {
						id: flyCapacity
						width: parent.width
						text: game.flyCapacity
						validator: IntValidator { bottom: 1; top: 50 }
						onEditingFinished: game.flyCapacity = parseInt(text)
					}

					Label { text: qsTr("T — stupidity, ms") }
					TextField {
						id: flyStupidity
						width: parent.width
						text: game.flyStupidity
						enabled: !game.running
						validator: IntValidator { bottom: 1; top: 5000 }
						onEditingFinished: game.flyStupidity = parseInt(text)
					}

					Label { text: qsTr("Flies to spawn") }
					TextField {
						id: flyCount
						width: parent.width
						text: game.flyCount
						enabled: !game.running
						validator: IntValidator { bottom: 1; top: 200 }
						onEditingFinished: game.flyCount = parseInt(text)
					}

					Text {
						width: parent.width
						wrapMode: Text.WordWrap
						text: qsTr("Left click places a fly, right click removes one. Empty field spawns flies at random.")
						font.pixelSize: 12
						color: "#334"
					}

					Text {
						text: qsTr("Alive: %1   Dead: %2").arg(game.aliveCount).arg(game.deadCount)
					}

					MenuIntButton {
						width: parent.width
						text: qsTr("Randomize")
						active: !game.running
						onClicked: game.randomizePlacement()
					}

					MenuIntButton {
						width: parent.width
						text: qsTr("Clear field")
						active: !game.running
						onClicked: game.clearPlacement()
					}

					MenuIntButton {
						width: parent.width
						text: qsTr("Start")
						active: !game.running
						onClicked: {
							game.sideOfSquare = parseInt(sideOfSquare.text)
							game.flyCapacity = parseInt(flyCapacity.text)
							game.flyStupidity = parseInt(flyStupidity.text)
							game.flyCount = parseInt(flyCount.text)
							game.start()
						}
					}

					MenuIntButton {
						width: parent.width
						text: qsTr("Stop")
						active: game.running
						onClicked: game.stop()
					}

					MenuIntButton {
						width: parent.width
						text: qsTr("Reset")
						onClicked: game.reset()
					}

					MenuIntButton {
						width: parent.width
						text: qsTr("Back")
						onClicked: {
							if (game.running)
								game.stop()
							mainStack.pop()
						}
					}
				}
			}
		}

		Rectangle {
			anchors.fill: parent
			visible: game.showStats
			color: Qt.rgba(0, 0, 0, 0.45)

			Rectangle {
				id: statsDialog
				anchors.centerIn: parent
				width: Math.min(parent.width - 80, 640)
				height: Math.min(parent.height - 80, 520)
				color: "#fffaf0"
				border.color: "#c9b48a"
				radius: 8

				Text {
					id: statsTitle
					anchors.top: parent.top
					anchors.left: parent.left
					anchors.right: parent.right
					anchors.margins: 16
					text: qsTr("Flight statistics")
					font.pixelSize: 22
					font.bold: true
				}

				Row {
					id: statsHeader
					anchors.top: statsTitle.bottom
					anchors.topMargin: 10
					anchors.left: parent.left
					anchors.right: parent.right
					anchors.leftMargin: 16
					anchors.rightMargin: 16
					Text { width: parent.width * 0.15; text: qsTr("Fly"); font.bold: true }
					Text { width: parent.width * 0.30; text: qsTr("Avg speed"); font.bold: true }
					Text { width: parent.width * 0.25; text: qsTr("Track"); font.bold: true }
					Text { width: parent.width * 0.30; text: qsTr("Status"); font.bold: true }
				}

				MenuIntButton {
					id: closeStatsButton
					anchors.left: parent.left
					anchors.right: parent.right
					anchors.bottom: parent.bottom
					anchors.margins: 16
					height: 42
					radius: 6
					color: "#ead9b4"
					border.color: "#b89a62"
					border.width: 1
					text: qsTr("Close")
					onClicked: game.hideStats()
				}

				ListView {
					id: statsList
					anchors.top: statsHeader.bottom
					anchors.topMargin: 8
					anchors.bottom: closeStatsButton.top
					anchors.bottomMargin: 12
					anchors.left: parent.left
					anchors.right: parent.right
					anchors.leftMargin: 16
					anchors.rightMargin: 16
					clip: true
					model: game.stats
					delegate: Row {
						width: statsList.width
						Text { width: parent.width * 0.15; text: modelData.id }
						Text { width: parent.width * 0.30; text: Number(modelData.averageSpeed).toFixed(2) }
						Text { width: parent.width * 0.25; text: Number(modelData.track).toFixed(0) }
						Text {
							width: parent.width * 0.30
							text: modelData.alive ? qsTr("alive") : qsTr("dead")
							color: modelData.alive ? "#1d6b2f" : "#8b1e1e"
						}
					}
				}
			}
		}

		Connections {
			target: game
			function onOptionsChanged() { drawingCanvas.requestPaint() }
			function onFliesChanged() { gamePage.syncFlies() }
		}

		Component.onCompleted: gamePage.syncFlies()

		onVisibleChanged: {
			if (visible) {
				drawingCanvas.requestPaint()
				gamePage.syncFlies()
			}
		}
	}
}
