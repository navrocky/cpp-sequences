FROM alpine:3.17.2 AS BUILDER

RUN apk add --no-cache g++ cmake ninja libxml2-dev qt5-qtbase-dev qt5-qttools-dev git

COPY . /app/

WORKDIR /app/

RUN mkdir -p build && cd build && cmake -G Ninja -DCMAKE_BUILD_TYPE=Release .. && ninja signer

FROM alpine:3.17.2 AS RESULT

RUN apk add --no-cache libxml2 qt5-qtbase

COPY --from=BUILDER /app/build/app/signer /usr/local/bin/signer

EXPOSE 8505

ENTRYPOINT ["/usr/local/bin/signer"]
