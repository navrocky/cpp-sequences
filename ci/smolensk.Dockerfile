FROM harbor.rnds.pro/rnds/astra_linux_se_smolensk:1.6 AS BUILDER

RUN apt-get update && apt-get install -y g++ cmake ninja-build libxml2-dev qtbase5-dev qttools5-dev zlib1g-dev

COPY . /app/

WORKDIR /app/

RUN mkdir -p build && cd build && cmake -G Ninja -DCMAKE_BUILD_TYPE=Release .. && ninja signer

FROM harbor.rnds.pro/rnds/astra_linux_se_smolensk:1.6 AS RESULT

RUN apt-get update && apt-get install -y libxml2 libqt5core5a libqt5concurrent5 libqt5network5 && rm -rf /var/cache/apt

COPY --from=BUILDER /app/build/app/signer /usr/local/bin/signer

EXPOSE 8505

ENTRYPOINT ["/usr/local/bin/signer"]
