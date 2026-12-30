#ifndef GAME_H
#define GAME_H

#include "Flies.h"
#include "Options.h"

#include <QMutex>
#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <QVector>

class Game : public QObject
{
	Q_OBJECT
	Q_PROPERTY(int sideOfSquare READ sideOfSquare WRITE setSideOfSquare NOTIFY optionsChanged)
	Q_PROPERTY(int flyCapacity READ flyCapacity WRITE setFlyCapacity NOTIFY optionsChanged)
	Q_PROPERTY(int flyStupidity READ flyStupidity WRITE setFlyStupidity NOTIFY optionsChanged)
	Q_PROPERTY(int flyCount READ flyCount WRITE setFlyCount NOTIFY optionsChanged)
	Q_PROPERTY(bool running READ running NOTIFY runningChanged)
	Q_PROPERTY(bool showStats READ showStats NOTIFY showStatsChanged)
	Q_PROPERTY(QVariantList flies READ flies NOTIFY fliesChanged)
	Q_PROPERTY(QVariantList stats READ stats NOTIFY statsChanged)
	Q_PROPERTY(int aliveCount READ aliveCount NOTIFY fliesChanged)
	Q_PROPERTY(int deadCount READ deadCount NOTIFY fliesChanged)

public:
	typedef std::vector<unsigned int> MapRow;
	typedef std::vector<MapRow> MapCont;

	explicit Game(QObject* parent = nullptr);

	int sideOfSquare() const;
	void setSideOfSquare(int n);

	int flyCapacity() const;
	void setFlyCapacity(int n);

	int flyStupidity() const;
	void setFlyStupidity(int n);

	int flyCount() const;
	void setFlyCount(int n);

	bool running() const;
	bool showStats() const;
	QVariantList flies() const;
	QVariantList stats() const;
	int aliveCount() const;
	int deadCount() const;

	Q_INVOKABLE void start();
	Q_INVOKABLE void stop();
	Q_INVOKABLE void reset();
	Q_INVOKABLE bool placeFly(int x, int y);
	Q_INVOKABLE bool removeFly(int x, int y);
	Q_INVOKABLE void clearPlacement();
	Q_INVOKABLE void randomizePlacement();
	Q_INVOKABLE int cellOccupancy(int x, int y) const;
	Q_INVOKABLE void hideStats();

	bool tryMove(Fly* fly, const Point& target);
	unsigned int maxAge() const;

signals:
	void optionsChanged();
	void runningChanged();
	void fliesChanged();
	void statsChanged();
	void showStatsChanged();

private:
	void rebuildMap();
	void applyOptionsToMap();
	bool inBounds(int x, int y) const;
	bool canAccept(int x, int y) const;
	QVector<Point> collectSpawnPoints(int count) const;
	void spawnFlies(const QVector<Point>& points);
	QVariantMap flySnapshot(const Fly* fly) const;
	void refreshStats();
	void scheduleFliesChanged();
	void flushFliesChanged();

	MapCont map_;
	Flies flies_;
	Options::Ptr opts_;
	QVector<Point> placements_;
	mutable QMutex mapMutex_;
	bool running_;
	bool showStats_;
	bool fliesDirty_;
	QVariantList stats_;
	QTimer uiTimer_;
};

#endif /* GAME_H */
