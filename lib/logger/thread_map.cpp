#include "thread_map.h"

namespace Log {

ThreadMap::ThreadMap()
    : currentNumber(0)
{
}

ThreadMap::ThreadNumber ThreadMap::getNumberByHandle(Qt::HANDLE threadHandle)
{
    std::lock_guard<std::mutex> lock(mutex);

    auto it = threads.find(threadHandle);
    if (it != threads.end())
        return it->second;

    auto number = ++currentNumber;
    threads[threadHandle] = number;

    return number;
}

}
