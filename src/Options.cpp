#include "Options.h"

Options::Options():
	flyCapacity_(2),
	flyStupidity_(350),
	sideOfSquare_(16),
	flyCount_(10)
{}

void Options::flyCapacity(unsigned int i)
{
	flyCapacity_ = i;
}

unsigned int Options::flyCapacity() const
{
	return flyCapacity_;
}

void Options::flyStupidity(unsigned int i)
{
	flyStupidity_ = i;
}

unsigned int Options::flyStupidity() const
{
	return flyStupidity_;
}

void Options::sideOfSquare(unsigned int i)
{
	sideOfSquare_ = i;
}

unsigned int Options::sideOfSquare() const
{
	return sideOfSquare_;
}

void Options::flyCount(unsigned int i)
{
	flyCount_ = i;
}

unsigned int Options::flyCount() const
{
	return flyCount_;
}
