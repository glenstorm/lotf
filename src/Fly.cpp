#include "Fly.h"

#include "debug.h"
#include "game.h"

#include <QDateTime>
#include <QMutexLocker>
#include <QThread>

#include <algorithm>
#include <chrono>
#include <random>

namespace
{
thread_local std::mt19937 rng{std::random_device{}()};

int randomInt(int minValue, int maxValue)
{
	std::uniform_int_distribution<int> dist(minValue, maxValue);
	return dist(rng);
}
}

Fly::Fly()
	:num_(0)
	,age_(0)
	,isAlive_(true)
	,speed_(0.0)
	,track_(0.0)
	,position_(0, 0)
	,stupidity_(1)
	,iconIndex_(0)
	,game_(nullptr)
	,running_(false)
	,startedAtMs_(0)
	,lifetimeMs_(0)
{}

Fly::Fly(unsigned int num, const Point& start_point, unsigned int stupidity, unsigned int iconIndex, Game* game)
	:num_(num)
	,age_(0)
	,isAlive_(true)
	,speed_(0.0)
	,track_(0.0)
	,position_(start_point)
	,stupidity_(std::max(1u, stupidity))
	,iconIndex_(iconIndex)
	,game_(game)
	,running_(false)
	,startedAtMs_(0)
	,lifetimeMs_(0)
{}

void
Fly::process()
{
	running_ = true;
	startedAtMs_ = QDateTime::currentMSecsSinceEpoch();
	LOGINFO << "Fly #" << num_ << " started at (" << position_.first << "," << position_.second << ")";

	while (running_ && isAlive())
	{
		const int thinkMs = randomInt(1, static_cast<int>(stupidity_));
		int slept = 0;
		while (running_ && slept < thinkMs)
		{
			const int slice = std::min(20, thinkMs - slept);
			QThread::msleep(static_cast<unsigned long>(slice));
			slept += slice;
		}

		if (!running_)
			break;

		{
			QMutexLocker locker(&mutex_);
			age_ += static_cast<unsigned int>(thinkMs);
			lifetimeMs_ = QDateTime::currentMSecsSinceEpoch() - startedAtMs_;
			if (game_ && age_ > game_->maxAge())
			{
				isAlive_ = false;
				speed_ = 0.0;
			}
		}

		if (!isAlive())
		{
			LOGINFO << "Fly #" << num_ << " died at age " << age();
			emit stateChanged();
			emit changePos();
			break;
		}

		static const int deltas[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
		const int dir = randomInt(0, 3);
		const Point current = position();
		const Point target(current.first + deltas[dir][0], current.second + deltas[dir][1]);

		const auto moveStarted = std::chrono::steady_clock::now();
		const bool moved = game_ && game_->tryMove(this, target);
		const auto moveFinished = std::chrono::steady_clock::now();

		if (moved)
		{
			const double seconds = std::max(0.001, std::chrono::duration<double>(moveFinished - moveStarted).count()
				+ thinkMs / 1000.0);
			QMutexLocker locker(&mutex_);
			track_ += 1.0;
			speed_ = 1.0 / seconds;
			position_ = target;
		}

		emit stateChanged();
		if (moved)
			emit changePos();
	}

	{
		QMutexLocker locker(&mutex_);
		if (startedAtMs_ > 0)
			lifetimeMs_ = QDateTime::currentMSecsSinceEpoch() - startedAtMs_;
		running_ = false;
	}

	emit finished();
}

void
Fly::stop()
{
	running_ = false;
}

unsigned int
Fly::num() const
{
	return num_;
}

unsigned int
Fly::age() const
{
	QMutexLocker locker(&mutex_);
	return age_;
}

void
Fly::age(unsigned int i)
{
	QMutexLocker locker(&mutex_);
	age_ = i;
}

bool
Fly::isAlive() const
{
	QMutexLocker locker(&mutex_);
	return isAlive_;
}

void
Fly::isAlive(bool i)
{
	QMutexLocker locker(&mutex_);
	isAlive_ = i;
}

double
Fly::speed() const
{
	QMutexLocker locker(&mutex_);
	return speed_;
}

void
Fly::speed(const double& i)
{
	QMutexLocker locker(&mutex_);
	speed_ = i;
}

double
Fly::track() const
{
	QMutexLocker locker(&mutex_);
	return track_;
}

void
Fly::track(const double& i)
{
	QMutexLocker locker(&mutex_);
	track_ = i;
}

Point
Fly::position() const
{
	QMutexLocker locker(&mutex_);
	return position_;
}

void
Fly::position(const Point& i)
{
	QMutexLocker locker(&mutex_);
	position_ = i;
}

unsigned int
Fly::stupidity() const
{
	return stupidity_;
}

unsigned int
Fly::iconIndex() const
{
	return iconIndex_;
}

double
Fly::averageSpeed() const
{
	QMutexLocker locker(&mutex_);
	const double seconds = std::max(0.001, lifetimeMs_ / 1000.0);
	return track_ / seconds;
}

qint64
Fly::lifetimeMs() const
{
	QMutexLocker locker(&mutex_);
	return lifetimeMs_;
}
