#include "httpData.h"

HttpData::HttpData(HttpRequestPtr request, HttpResponsePtr response) : request(request), response(response), state(), finished(false)
{
}

void HttpData::checkFinished()
{
    if (finished)
        throw HttpException(HttpStatus::None);
}
