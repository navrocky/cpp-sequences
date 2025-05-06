FROM rnds.harbor.rnds.pro/rnds/astra_linux_se_smolensk:1.7.5-slim

RUN set -ex && \
    apt-get update && \
    apt-get install -y locales libxml2 libqt5core5a libqt5concurrent5 libqt5network5 libqt5sql5 \
        libqt5sql5-psql libqt5sql5-sqlite libhiredis0.14 libgost-astra && \
    sed -i 's/^# *\(ru_RU.UTF-8\)/\1/' /etc/locale.gen && locale-gen && \
    rm -rf /var/cache/apt /var/lib/apt/lists/*

ENV LC_ALL=ru_RU.UTF-8
ENV LANG=ru_RU.UTF-8
ENV LANGUAGE=ru_RU.UTF-8

COPY ./test/resources/keys /opt/signer/keys/
COPY ./signer /usr/local/bin/signer

EXPOSE 8505

ENTRYPOINT ["/usr/local/bin/signer"]
