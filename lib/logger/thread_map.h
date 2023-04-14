#pragma once

#include <map>

#include <QThread>

namespace Log {

class ThreadMap {
public:
    using ThreadNumber = uint64_t;

    ThreadMap();

    ThreadNumber getNumberByHandle(Qt::HANDLE threadHandle);

private:
    std::map<Qt::HANDLE, ThreadNumber> threads;
    ThreadNumber currentNumber;
    std::mutex mutex;
};

}
