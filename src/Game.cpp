#include "game.h"

#include "debug.h"

#include <QMutexLocker>
#include <QString>
#include <QVariantMap>

#include <algorithm>
#include <random>

namespace
{
std::mt19937& globalRng()
{
	static std::mt19937 rng{std::random_device{}()};
	return rng;
}

int randomInt(int minValue, int maxValue)
{
	std::uniform_int_distribution<int> dist(minValue, maxValue);
	return dist(globalRng());
}
}

Game::Game(QObject* parent)
	:QObject(parent)
	,opts_(std::make_shared<Options>())
	,running_(false)
	,showStats_(false)
	,fliesDirty_(false)
{
	flies_.options(opts_);
	uiTimer_.setInterval(33);
	uiTimer_.setSingleShot(true);
	connect(&uiTimer_, &QTimer::timeout, this, &Game::flushFliesChanged);
	connect(&flies_, &Flies::flyChanged, this, &Game::scheduleFliesChanged);
	rebuildMap();
}

void Game::scheduleFliesChanged()
{
	fliesDirty_ = true;
	if (!uiTimer_.isActive())
		uiTimer_.start();
}

void Game::flushFliesChanged()
{
	if (!fliesDirty_)
		return;
	fliesDirty_ = false;
	emit fliesChanged();
}

int Game::sideOfSquare() const
{
	return static_cast<int>(opts_->sideOfSquare());
}

void Game::setSideOfSquare(int n)
{
	if (running_ || n < 1)
		return;
	opts_->sideOfSquare(static_cast<unsigned int>(n));
	applyOptionsToMap();
	emit optionsChanged();
	emit fliesChanged();
}

int Game::flyCapacity() const
{
	return static_cast<int>(opts_->flyCapacity());
}

void Game::setFlyCapacity(int n)
{
	if (n < 1)
		return;
	opts_->flyCapacity(static_cast<unsigned int>(n));
	if (!running_)
		applyOptionsToMap();
	emit optionsChanged();
	emit fliesChanged();
}

int Game::flyStupidity() const
{
	return static_cast<int>(opts_->flyStupidity());
}

void Game::setFlyStupidity(int n)
{
	if (running_ || n < 1)
		return;
	opts_->flyStupidity(static_cast<unsigned int>(n));
	emit optionsChanged();
}

int Game::flyCount() const
{
	return static_cast<int>(opts_->flyCount());
}

void Game::setFlyCount(int n)
{
	if (running_ || n < 1)
		return;
	opts_->flyCount(static_cast<unsigned int>(n));
	emit optionsChanged();
}

bool Game::running() const
{
	return running_;
}

bool Game::showStats() const
{
	return showStats_;
}

QVariantList Game::flies() const
{
	QVariantList list;
	if (running_ || flies_.count() > 0)
	{
		for (Fly* fly : flies_.items())
			list.push_back(flySnapshot(fly));
		return list;
	}

	int id = 1;
	for (const Point& point : placements_)
	{
		QVariantMap item;
		item.insert("id", id);
		item.insert("x", point.first);
		item.insert("y", point.second);
		item.insert("alive", true);
		item.insert("stupidity", flyStupidity());
		item.insert("icon", (id - 1) % 4);
		item.insert("age", 0);
		item.insert("track", 0.0);
		item.insert("speed", 0.0);
		list.push_back(item);
		++id;
	}
	return list;
}

QVariantList Game::stats() const
{
	return stats_;
}

int Game::aliveCount() const
{
	int count = 0;
	if (flies_.count() == 0)
		return placements_.size();
	for (Fly* fly : flies_.items())
	{
		if (fly->isAlive())
			++count;
	}
	return count;
}

int Game::deadCount() const
{
	int count = 0;
	for (Fly* fly : flies_.items())
	{
		if (!fly->isAlive())
			++count;
	}
	return count;
}

void Game::start()
{
	if (running_)
		return;

	hideStats();
	flies_.clear();
	rebuildMap();

	QVector<Point> points = placements_;
	if (points.isEmpty())
		points = collectSpawnPoints(flyCount());
	else
		placements_.clear();

	if (points.isEmpty())
	{
		LOGWARNING << "No flies to start";
		emit fliesChanged();
		return;
	}

	spawnFlies(points);
	flies_.startFlying();
	running_ = true;
	LOGINFO << "Start with " << points.size() << " flies";
	emit runningChanged();
	fliesDirty_ = false;
	uiTimer_.stop();
	emit fliesChanged();
}

void Game::stop()
{
	if (!running_ && flies_.count() == 0)
		return;

	flies_.stopThreads();
	running_ = false;
	refreshStats();
	showStats_ = true;
	LOGINFO << "Stop";
	emit runningChanged();
	fliesDirty_ = false;
	uiTimer_.stop();
	emit fliesChanged();
	emit statsChanged();
	emit showStatsChanged();
}

void Game::reset()
{
	flies_.clear();
	placements_.clear();
	rebuildMap();
	running_ = false;
	hideStats();
	emit runningChanged();
	emit fliesChanged();
}

bool Game::placeFly(int x, int y)
{
	if (running_ || !inBounds(x, y))
		return false;

	int occupancy = 0;
	for (const Point& point : placements_)
	{
		if (point.first == x && point.second == y)
			++occupancy;
	}
	if (occupancy >= flyCapacity())
		return false;

	placements_.push_back(Point(x, y));
	emit fliesChanged();
	return true;
}

bool Game::removeFly(int x, int y)
{
	if (running_)
		return false;

	for (int i = placements_.size() - 1; i >= 0; --i)
	{
		if (placements_[i].first == x && placements_[i].second == y)
		{
			placements_.removeAt(i);
			emit fliesChanged();
			return true;
		}
	}
	return false;
}

void Game::clearPlacement()
{
	if (running_)
		return;
	placements_.clear();
	flies_.clear();
	rebuildMap();
	hideStats();
	emit fliesChanged();
}

void Game::randomizePlacement()
{
	if (running_)
		return;
	flies_.clear();
	rebuildMap();
	placements_ = collectSpawnPoints(flyCount());
	hideStats();
	emit fliesChanged();
}

int Game::cellOccupancy(int x, int y) const
{
	if (!inBounds(x, y))
		return 0;

	if (flies_.count() > 0)
	{
		int count = 0;
		for (Fly* fly : flies_.items())
		{
			const Point pos = fly->position();
			if (pos.first == x && pos.second == y)
				++count;
		}
		return count;
	}

	int count = 0;
	for (const Point& point : placements_)
	{
		if (point.first == x && point.second == y)
			++count;
	}
	return count;
}

void Game::hideStats()
{
	if (!showStats_)
		return;
	showStats_ = false;
	emit showStatsChanged();
}

bool Game::tryMove(Fly* fly, const Point& target)
{
	if (!fly || !fly->isAlive())
		return false;

	QMutexLocker locker(&mapMutex_);
	const Point current = fly->position();
	if (!inBounds(current.first, current.second) || !inBounds(target.first, target.second))
		return false;
	if (current == target)
		return false;
	if (!canAccept(target.first, target.second))
		return false;

	if (map_[current.second][current.first] > 0)
		--map_[current.second][current.first];
	++map_[target.second][target.first];
	fly->position(target);
	return true;
}

unsigned int Game::maxAge() const
{
	return opts_->flyStupidity() * opts_->sideOfSquare();
}

void Game::rebuildMap()
{
	QMutexLocker locker(&mapMutex_);
	const int side = sideOfSquare();
	map_.assign(static_cast<size_t>(side), MapRow(static_cast<size_t>(side), 0));
}

void Game::applyOptionsToMap()
{
	rebuildMap();

	QVector<Point> kept;
	for (const Point& point : placements_)
	{
		if (!inBounds(point.first, point.second))
			continue;
		int occupancy = 0;
		for (const Point& existing : kept)
		{
			if (existing == point)
				++occupancy;
		}
		if (occupancy < flyCapacity())
			kept.push_back(point);
	}
	placements_ = kept;
}

bool Game::inBounds(int x, int y) const
{
	const int side = sideOfSquare();
	return x >= 0 && y >= 0 && x < side && y < side;
}

bool Game::canAccept(int x, int y) const
{
	return map_[y][x] < opts_->flyCapacity();
}

QVector<Point> Game::collectSpawnPoints(int count) const
{
	QVector<Point> points;
	const int side = sideOfSquare();
	const int capacity = flyCapacity();
	if (side < 1 || capacity < 1 || count < 1)
		return points;

	std::vector<int> occupancy(static_cast<size_t>(side * side), 0);
	int placed = 0;
	int guard = 0;
	const int maxGuard = count * side * side * 4;
	while (placed < count && guard < maxGuard)
	{
		++guard;
		const int x = randomInt(0, side - 1);
		const int y = randomInt(0, side - 1);
		int& cell = occupancy[static_cast<size_t>(y * side + x)];
		if (cell >= capacity)
			continue;
		++cell;
		points.push_back(Point(x, y));
		++placed;
	}
	return points;
}

void Game::spawnFlies(const QVector<Point>& points)
{
	rebuildMap();
	{
		QMutexLocker locker(&mapMutex_);
		for (const Point& point : points)
		{
			if (inBounds(point.first, point.second))
				++map_[point.second][point.first];
		}
	}

	unsigned int id = 1;
	for (const Point& point : points)
	{
		const unsigned int stupidity = static_cast<unsigned int>(randomInt(1, flyStupidity()));
		flies_.addThread(id, point, stupidity, (id - 1) % 4, this);
		++id;
	}
}

QVariantMap Game::flySnapshot(const Fly* fly) const
{
	QVariantMap item;
	const Point pos = fly->position();
	item.insert("id", fly->num());
	item.insert("x", pos.first);
	item.insert("y", pos.second);
	item.insert("alive", fly->isAlive());
	item.insert("stupidity", fly->stupidity());
	item.insert("icon", fly->iconIndex());
	item.insert("age", fly->age());
	item.insert("track", fly->track());
	item.insert("speed", fly->averageSpeed());
	return item;
}

void Game::refreshStats()
{
	stats_.clear();
	for (Fly* fly : flies_.items())
	{
		QVariantMap item;
		item.insert("id", fly->num());
		item.insert("averageSpeed", fly->averageSpeed());
		item.insert("track", fly->track());
		item.insert("age", fly->age());
		item.insert("alive", fly->isAlive());
		item.insert("status", fly->isAlive() ? QStringLiteral("alive") : QStringLiteral("dead"));
		stats_.push_back(item);
	}
}
