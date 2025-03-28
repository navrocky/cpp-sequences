ARG IMAGE

FROM ${IMAGE} as BUILDER

RUN set -ex && \
    dpkg -r lsb-cprocsp-devel && \
    rm -rf /var/opt/cprocsp/keys/root/*

FROM rnds.harbor.rnds.pro/rnds/astra_linux_se_smolensk:1.7.5-slim

RUN set -ex && \
    apt-get update && \
    apt-get install -y --no-install-recommends locales libxml2 libqt5core5a libqt5concurrent5 libqt5network5 \
        libqt5sql5 libqt5sql5-psql libqt5sql5-sqlite curl psmisc libgost-astra pcscd opensc libhiredis0.14 \
        lldb valgrind && \
    sed -i 's/^# *\(ru_RU.UTF-8\)/\1/' /etc/locale.gen && locale-gen && \
    rm -rf /var/cache/apt /var/lib/apt/lists/* && \
    curl -O https://library.rnds.pro/repository/public-blob/rutoken/librtpkcs11ecp_2.17.2.0-1_amd64.deb && \
    dpkg -i librtpkcs11ecp_2.17.2.0-1_amd64.deb && \
    rm librtpkcs11ecp_2.17.2.0-1_amd64.deb

ENV LC_ALL=ru_RU.UTF-8
ENV LANG=ru_RU.UTF-8
ENV LANGUAGE=ru_RU.UTF-8
ENV PATH="${PATH}:/opt/cprocsp/sbin/amd64/:/opt/cprocsp/bin/amd64/"

COPY --from=BUILDER /opt/cprocsp /opt/cprocsp/
COPY --from=BUILDER /var/opt/cprocsp /var/opt/cprocsp/
COPY --from=BUILDER /etc/opt/cprocsp /etc/opt/cprocsp/

RUN echo "/opt/cprocsp/lib/amd64" > /etc/ld.so.conf.d/cprocsp.conf && ldconfig

COPY ./test/resources/keys /opt/signer/keys/
COPY ./signer /usr/local/bin/signer
COPY ./ci/entrypoint.sh /entrypoint.sh

RUN sed -i 's/#AllowWorkWithoutCarrier=0/AllowWorkWithoutCarrier=1/' /etc/opt/cprocsp/config64.ini

EXPOSE 8505

ENTRYPOINT ["/entrypoint.sh"]
