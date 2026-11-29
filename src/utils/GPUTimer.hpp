#pragma once

#include <common.hpp>
#include <profiler.hpp>

class GPUTimer {
public:
    inline GPUTimer(const char* name)
        : name(name)
    {
        #if !defined(__ANDROID__)
        glGenQueries(1, &queryObject);
        #endif
        profiler::addTimer(this);
    }

    inline ~GPUTimer() {
        #if !defined(__ANDROID__)
        glDeleteQueries(1, &queryObject);
        #endif
        profiler::removeTimer(this);
    }

    inline void start() {
        #if !defined(__ANDROID__)
        if (profiler::isTakingGPUTime)
            glBeginQuery(GL_TIME_ELAPSED, queryObject);
        #endif
    }

    inline void stop() {
        #if !defined(__ANDROID__)
        if (profiler::isTakingGPUTime) {
            glEndQuery(GL_TIME_ELAPSED);
            glGetQueryObjecti64v(queryObject, GL_QUERY_RESULT, &time);
        }
        #endif
    }

    inline const char* getName() const { return name; }
    inline i64 getTime() const { return time; }

private:
    i64 time = 0;
    const char* name;
    u32 queryObject = 0;
};