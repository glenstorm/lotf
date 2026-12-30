#ifndef DEBUG_H
#define DEBUG_H

#include <boost/log/trivial.hpp>
#include <boost/filesystem.hpp>

#ifdef _WIN32
#define LOTF_LOG_RESET ""
#define LOTF_LOG_TRACE_COLOR ""
#define LOTF_LOG_DEBUG_COLOR ""
#define LOTF_LOG_INFO_COLOR ""
#define LOTF_LOG_WARNING_COLOR ""
#define LOTF_LOG_ERROR_COLOR ""
#define LOTF_LOG_FATAL_COLOR ""
#else
#define LOTF_LOG_RESET "\033[0m"
#define LOTF_LOG_TRACE_COLOR "\033[1;30m"
#define LOTF_LOG_DEBUG_COLOR "\033[1;37m"
#define LOTF_LOG_INFO_COLOR "\033[32m"
#define LOTF_LOG_WARNING_COLOR "\033[33m"
#define LOTF_LOG_ERROR_COLOR "\033[31m"
#define LOTF_LOG_FATAL_COLOR "\033[41m"
#endif

#define LOGOUTPUT(x, c)                                                        \
	BOOST_LOG_TRIVIAL(x)                                                       \
	    << c << boost::filesystem::path(__FILE__).filename().string() << ":"   \
	    << __LINE__ << ": " << LOTF_LOG_RESET

#define LOGTRACE LOGOUTPUT(trace, LOTF_LOG_TRACE_COLOR)
#define LOGDEBUG LOGOUTPUT(debug, LOTF_LOG_DEBUG_COLOR)
#define LOGINFO LOGOUTPUT(info, LOTF_LOG_INFO_COLOR)
#define LOGWARNING LOGOUTPUT(warning, LOTF_LOG_WARNING_COLOR)
#define LOGERROR LOGOUTPUT(error, LOTF_LOG_ERROR_COLOR)
#define LOGFATAL LOGOUTPUT(fatal, LOTF_LOG_FATAL_COLOR)

#endif /* DEBUG_H */
