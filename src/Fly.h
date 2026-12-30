#ifndef _FLY_H_GUARD_
#define _FLY_H_GUARD_

#include <QMutex>
#include <QObject>

#include <atomic>

typedef std::pair<int, int> Point;

class Game;

class Fly : public QObject
{
	Q_OBJECT
private:
	unsigned int num_;
	unsigned int age_;
	bool isAlive_;
	double speed_;
	double track_;
	Point position_;
	unsigned int stupidity_;
	unsigned int iconIndex_;
	Game* game_;
	std::atomic<bool> running_;
	mutable QMutex mutex_;
	qint64 startedAtMs_;
	qint64 lifetimeMs_;

public:
	Fly();
	Fly(unsigned int num, const Point& start_point, unsigned int stupidity, unsigned int iconIndex, Game* game);

	unsigned int num() const;
	unsigned int age() const;
	void age(unsigned int);

	bool isAlive() const;
	void isAlive(bool);

	double speed() const;
	void speed(const double&);

	double track() const;
	void track(const double&);

	Point position() const;
	void position(const Point&);

	unsigned int stupidity() const;
	unsigned int iconIndex() const;
	double averageSpeed() const;
	qint64 lifetimeMs() const;

public slots:
	void process();
	void stop();

signals:
	void changePos();
	void stateChanged();
	void finished();
};

#endif
	// _FLY_H_GUARD_
