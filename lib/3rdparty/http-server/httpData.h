#ifndef HTTP_SERVER_HTTP_DATA_H
#define HTTP_SERVER_HTTP_DATA_H

#include "util.h"
#include "forward.h"

#include <unordered_map>
#include <QString>
#include <QVariant>


struct HTTPSERVER_EXPORT HttpData
{
    QString requestId;
    HttpRequestPtr request;
    HttpResponsePtr response;
    std::unordered_map<QString, QVariant> state;
    bool finished;

    HttpData(HttpRequestPtr request, HttpResponsePtr response);

    void checkFinished();
};

#endif // HTTP_SERVER_HTTP_DATA_H
