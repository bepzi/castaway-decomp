#ifndef COMMON_BASE_E_STANDARD_TRACE_H
#define COMMON_BASE_E_STANDARD_TRACE_H

extern bool _enable_trace_log;
extern bool _sif_initialized;

void EORDbgTrace(const char* pszFormat, ...);

#endif
