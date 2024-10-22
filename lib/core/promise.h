#pragma once

#include <lib/3rdparty/qtpromise/src/qtpromise/qpromise.h>

template <typename T>
using Promise = QtPromise::QPromise<T>;
