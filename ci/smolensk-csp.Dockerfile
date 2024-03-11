ARG IMAGE

FROM ${IMAGE} as BUILDER

RUN set -ex && \
    dpkg -r lsb-cprocsp-devel && \
    rm -rf /var/opt/cprocsp/keys/root/*

FROM rnds.harbor.rnds.pro/rnds/astra_linux_se_smolensk:1.7.5-slim

RUN set -ex && \
    apt-get update && \
    apt-get install -y locales libxml2 libqt5core5a libqt5concurrent5 libqt5network5 libgost-astra && \
    sed -i 's/^# *\(ru_RU.UTF-8\)/\1/' /etc/locale.gen && locale-gen && \
    rm -rf /var/cache/apt /var/lib/apt/lists/*

# configure OpenSSL with Gost
RUN set -ex && sed -i '5aopenssl_conf = openssl_def\n\
[openssl_def]\n\
engines = engine_section\n\
\n\
[engine_section]\n\
gost = gost_section\n\
\n\
[gost_section]\n\
engine_id = gost\n\
dynamic_path = /usr/lib/x86_64-linux-gnu/engines-1.1/gost-astra.so\n\
default_algorithms = ALL\n\
CRYPT_PARAMS = id-Gost28147-89-CryptoPro-A-ParamSet\n' /etc/ssl/openssl.cnf

ENV LC_ALL=ru_RU.UTF-8
ENV LANG=ru_RU.UTF-8
ENV LANGUAGE=ru_RU.UTF-8

COPY --from=BUILDER /opt/cprocsp /opt/cprocsp/
COPY --from=BUILDER /var/opt/cprocsp /var/opt/cprocsp/
COPY --from=BUILDER /etc/opt/cprocsp /etc/opt/cprocsp/

RUN echo "/opt/cprocsp/lib/amd64" > /etc/ld.so.conf.d/cprocsp.conf && ldconfig

COPY ./test/resources/keys /opt/signer/keys/
COPY ./signer /usr/local/bin/signer

EXPOSE 8505

ENTRYPOINT ["/usr/local/bin/signer"]
