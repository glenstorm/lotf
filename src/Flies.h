#ifndef _FLIES_H_GUARD_
#define _FLIES_H_GUARD_

#include "Fly.h"
#include "Options.h"

#include <QObject>
#include <QVector>

class QThread;
class Game;

class Flies : public QObject
{
	Q_OBJECT
public:
	explicit Flies(QObject* parent = nullptr);
	~Flies() override;

	void options(const Options::Ptr& o);
	void addThread(unsigned int num, const Point& start_point, unsigned int stupidity, unsigned int iconIndex, Game* game);
	void stopThreads();
	void startFlying();
	void clear();

	QVector<Fly*> items() const;
	int count() const;

signals:
	void flyChanged();

private:
	Options::Ptr opts_;
	QVector<Fly*> flies_;
	QVector<QThread*> threads_;
};

#endif
	// _FLIES_H_GUARD_
