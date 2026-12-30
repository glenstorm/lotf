#include "Flies.h"

#include "debug.h"

#include <QThread>

Flies::Flies(QObject* parent)
	:QObject(parent)
{
}

Flies::~Flies()
{
	stopThreads();
	clear();
}

void Flies::options(const Options::Ptr& o)
{
	opts_ = o;
}

void Flies::addThread(unsigned int num, const Point& start_point, unsigned int stupidity, unsigned int iconIndex, Game* game)
{
	Fly* fly = new Fly(num, start_point, stupidity, iconIndex, game);
	QThread* thread = new QThread;
	fly->moveToThread(thread);

	connect(thread, &QThread::started, fly, &Fly::process);
	connect(fly, &Fly::finished, thread, &QThread::quit);
	connect(fly, &Fly::changePos, this, &Flies::flyChanged);

	flies_.push_back(fly);
	threads_.push_back(thread);
}

void Flies::stopThreads()
{
	for (Fly* fly : flies_)
		fly->stop();

	for (QThread* thread : threads_)
	{
		thread->quit();
		thread->wait();
	}
}

void Flies::startFlying()
{
	for (QThread* thread : threads_)
	{
		if (!thread->isRunning())
			thread->start();
	}
}

void Flies::clear()
{
	stopThreads();

	for (Fly* fly : flies_)
		delete fly;
	for (QThread* thread : threads_)
		delete thread;

	flies_.clear();
	threads_.clear();
}

QVector<Fly*> Flies::items() const
{
	return flies_;
}

int Flies::count() const
{
	return flies_.size();
}
