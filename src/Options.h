#ifndef OPTIONS_H_GUARD_
#define OPTIONS_H_GUARD_

#include <memory>

class Options
{
private:
	unsigned int flyCapacity_;
	unsigned int flyStupidity_;
	unsigned int sideOfSquare_;
	unsigned int flyCount_;
public:
	typedef std::shared_ptr<Options> Ptr;

	Options();

	void flyCapacity(unsigned int);
	unsigned int flyCapacity() const;

	void flyStupidity(unsigned int);
	unsigned int flyStupidity() const;

	void sideOfSquare(unsigned int);
	unsigned int sideOfSquare() const;

	void flyCount(unsigned int);
	unsigned int flyCount() const;
};

#endif
	// OPTIONS_H_GUARD_
