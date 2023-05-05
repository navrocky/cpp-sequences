FROM rnds.harbor.rnds.pro/rnds/astra_linux_se_smolensk:1.6-slim

RUN apt-get update && apt-get install -y git g++ ninja-build libxml2-dev qtbase5-dev qttools5-dev zlib1g-dev curl \
    libcurl4-openssl-dev libssl-dev libgost-astra

# minimum supported version cmake for qtcreator with docker and opentelemetry
ENV CMAKE_VERSION=3.26.1

RUN set -ex && \
    mkdir -p /tmp/cmake && cd /tmp/cmake && \
    curl -LO https://github.com/Kitware/CMake/releases/download/v${CMAKE_VERSION}/cmake-${CMAKE_VERSION}-linux-x86_64.tar.gz && \
    tar xzf cmake-*.tar.gz && ls && \
    cd cmake-*-linux-x86_64 && \
    cp -R * /usr/ && \
    rm -rf /tmp/cmake

RUN set -ex && \
    apt-get install -y locales && \
    sed -i 's/^# *\(ru_RU.UTF-8\)/\1/' /etc/locale.gen && \
    locale-gen

ENV LC_ALL=ru_RU.UTF-8
ENV LANG=ru_RU.UTF-8
ENV LANGUAGE=ru_RU.UTF-8

ARG CRYPTOPRO_LOGIN
ARG CRYPTOPRO_PASSWORD

ENV CRYPTOPRO_LOGIN=${CRYPTOPRO_LOGIN}
ENV CRYPTOPRO_PASSWORD=${CRYPTOPRO_PASSWORD}

COPY scripts/download_deps.sh scripts/download_from_cryptopro.sh /tmp/

ENV PATH="${PATH}:/opt/cprocsp/sbin/amd64/:/opt/cprocsp/bin/amd64/"
RUN echo 'export PATH="${PATH}:/opt/cprocsp/sbin/amd64/:/opt/cprocsp/bin/amd64/"' > /etc/profile.d/cprocsp_path.sh && \
    chmod +x /etc/profile.d/cprocsp_path.sh

# install CryptoPro CSP
RUN set -ex && \
    cd /tmp && \
    ./download_deps.sh && \
    tar xf linux-amd64_deb.tgz -C . && \
    rm linux-amd64_deb.tgz && \
    cd linux-amd64_deb && \
    ./install.sh && \
    dpkg -i lsb-cprocsp-devel_*.deb && \
    rm -rf /tmp/*

COPY scripts/keys/ /var/opt/cprocsp/keys/root/

RUN set -ex && cd /tmp && \
    git clone --recursive --branch v1.8.3 https://github.com/open-telemetry/opentelemetry-cpp && \
    cd /tmp/opentelemetry-cpp && \
    mkdir -p build && cd build && \
    cmake -G Ninja -DCMAKE_INSTALL_PREFIX=/usr -DOPENTELEMETRY_INSTALL=ON -DCMAKE_BUILD_TYPE=Release \
          -DWITH_PROMETHEUS=ON -DBUILD_TESTING=OFF -DWITH_BENCHMARK=OFF -DWITH_EXAMPLES=OFF .. && \
    ninja install && \
    rm -rf /tmp/opentelemetry-cpp

# install gost cert in cert storage
COPY integration_test/resources/test_gost12_256.der /tmp/test_gost12_256.der
RUN /opt/cprocsp/bin/amd64/certmgr -install -store uMy -file /tmp/test_gost12_256.der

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
