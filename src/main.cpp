/*
 *      main.cpp
 *
 *
 * Copyright (C) 2017 Max V. Stotsky <maxstotsky@gmail.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published
 * by the Free Software Foundation; version 3 or later.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 */

#include "game.h"

#include <QApplication>
#include <QElapsedTimer>
#include <QFile>
#include <QMetaObject>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQmlError>
#include <QVariant>
#include <QTextStream>
#include <QThread>
#include <QVariantMap>

#include <algorithm>

namespace
{
int runSelfTest()
{
	QFile logFile("lotf-self-test.log");
	logFile.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text);
	QTextStream log(&logFile);

	Game game;
	QQmlApplicationEngine engine;
	QObject::connect(&engine, &QQmlApplicationEngine::warnings, [&log](const QList<QQmlError>& errors) {
		for (const QQmlError& error : errors)
			log << "QML: " << error.toString() << "\n";
	});
	engine.rootContext()->setContextProperty("game", &game);
	engine.load(QUrl("qrc:/main.qml"));
	if (engine.rootObjects().isEmpty())
	{
		log << "FAIL: QML root object was not created\n";
		return 1;
	}

	game.setSideOfSquare(8);
	game.setFlyCapacity(1);
	game.setFlyStupidity(40);
	game.setFlyCount(6);

	if (!game.placeFly(1, 1) || game.placeFly(1, 1) || game.cellOccupancy(1, 1) != 1)
	{
		log << "FAIL: manual placement / capacity check\n";
		return 1;
	}
	game.clearPlacement();

	game.start();
	if (!game.running() || game.flies().size() != 6)
	{
		log << "FAIL: start did not spawn flies\n";
		return 1;
	}

	QElapsedTimer timer;
	timer.start();
	while (timer.elapsed() < 1500)
	{
		QCoreApplication::processEvents();
		QThread::msleep(20);
	}

	int movedOrAged = 0;
	const QVariantList liveFlies = game.flies();
	for (const QVariant& item : liveFlies)
	{
		const QVariantMap fly = item.toMap();
		if (fly.value("age").toInt() > 0)
			++movedOrAged;
	}
	if (movedOrAged == 0)
	{
		log << "FAIL: flies did not age while running\n";
		game.stop();
		return 1;
	}

	game.stop();
	if (game.running() || !game.showStats() || game.stats().size() != 6)
	{
		log << "FAIL: stop statistics were not produced\n";
		return 1;
	}

	game.hideStats();
	game.reset();

	QObject* root = engine.rootObjects().first();
	QObject* stack = root->findChild<QObject*>("mainStack");
	if (!stack)
	{
		log << "FAIL: could not find stack for field-size test\n";
		return 1;
	}

	QElapsedTimer showTimer;
	showTimer.start();
	QObject* menuItem = nullptr;
	while (showTimer.elapsed() < 1500 && !menuItem)
	{
		QCoreApplication::processEvents();
		menuItem = stack->property("currentItem").value<QObject*>();
	}
	if (!menuItem)
	{
		log << "FAIL: menu page was not created\n";
		return 1;
	}

	const bool pushed = QMetaObject::invokeMethod(menuItem, "openNewGame");
	QObject* gamePage = nullptr;
	showTimer.restart();
	while (showTimer.elapsed() < 1500 && (!gamePage || gamePage->property("width").toInt() < 100))
	{
		QCoreApplication::processEvents();
		gamePage = stack->property("currentItem").value<QObject*>();
	}
	log << "Pushed game page: " << pushed
		<< " size " << (gamePage ? gamePage->property("width").toInt() : 0)
		<< "x" << (gamePage ? gamePage->property("height").toInt() : 0) << "\n";
	if (!pushed || !gamePage || gamePage->property("width").toInt() < 100)
	{
		log << "FAIL: game page was not shown\n";
		return 1;
	}

	QElapsedTimer resizeSlice;
	resizeSlice.start();
	game.setSideOfSquare(40);
	qint64 resizeMaxSliceMs = 0;
	while (resizeSlice.elapsed() < 400)
	{
		QElapsedTimer slice;
		slice.start();
		QCoreApplication::processEvents();
		resizeMaxSliceMs = std::max(resizeMaxSliceMs, slice.elapsed());
		QThread::msleep(10);
	}
	const qint64 resizeMs = resizeSlice.elapsed();
	if (resizeMaxSliceMs > 250)
	{
		log << "FAIL: setting field size 40 froze the UI for " << resizeMaxSliceMs << " ms\n";
		return 1;
	}

	game.setFlyCapacity(2);
	game.setFlyStupidity(80);
	game.setFlyCount(10);
	game.start();

	QElapsedTimer fieldTimer;
	fieldTimer.start();
	qint64 maxSliceMs = 0;
	while (fieldTimer.elapsed() < 2000)
	{
		QElapsedTimer slice;
		slice.start();
		QCoreApplication::processEvents();
		maxSliceMs = std::max(maxSliceMs, slice.elapsed());
		QThread::msleep(10);
	}
	if (!game.running() || maxSliceMs > 250)
	{
		log << "FAIL: field size 40 froze the UI, max event slice " << maxSliceMs << " ms\n";
		game.stop();
		return 1;
	}
	game.stop();
	log << "Field 40 resize " << resizeMs << " ms, resize max slice " << resizeMaxSliceMs
		<< " ms, UI max slice " << maxSliceMs << " ms\n";

	game.hideStats();
	game.reset();
	game.setSideOfSquare(40);
	game.setFlyCapacity(2);
	game.setFlyStupidity(40);
	game.setFlyCount(60);
	game.start();

	QElapsedTimer stressTimer;
	stressTimer.start();
	qint64 stressMaxSliceMs = 0;
	int startX = -1;
	int moved = 0;
	while (stressTimer.elapsed() < 4000)
	{
		QElapsedTimer slice;
		slice.start();
		QCoreApplication::processEvents();
		stressMaxSliceMs = std::max(stressMaxSliceMs, slice.elapsed());
		const QVariantList snapshot = game.flies();
		if (!snapshot.isEmpty())
		{
			const int x = snapshot.first().toMap().value("x").toInt();
			if (startX < 0)
				startX = x;
			else if (x != startX)
				++moved;
		}
		QThread::msleep(10);
	}
	if (!game.running() || stressMaxSliceMs > 250)
	{
		log << "FAIL: field 40 with 60 flies froze the UI, max event slice " << stressMaxSliceMs << " ms\n";
		game.stop();
		return 1;
	}
	game.stop();
	log << "Field 40 stress max slice " << stressMaxSliceMs << " ms, first-fly moves " << moved << "\n";

	for (const QVariant& item : game.stats())
	{
		const QVariantMap row = item.toMap();
		if (!row.contains("averageSpeed") || !row.contains("track") || !row.contains("alive"))
		{
			log << "FAIL: incomplete statistics row\n";
			return 1;
		}
	}

	log << "PASS: qml loaded, placement works, field 40 stayed responsive\n";
	return 0;
}
}

int main(int argc, char** argv)
{
	QGuiApplication app(argc, argv);

	app.setOrganizationName("lotf");
	app.setOrganizationDomain("lotf.com");
	app.setApplicationName("Lotf");

	if (argc > 1 && QString::fromLocal8Bit(argv[1]) == "--self-test")
		return runSelfTest();

	Game game;

	QQmlApplicationEngine engine;
	engine.rootContext()->setContextProperty("game", &game);
	engine.load(QUrl("qrc:/main.qml"));
	return app.exec();
}
