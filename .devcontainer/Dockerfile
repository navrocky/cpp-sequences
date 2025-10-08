FROM rnds.harbor.rnds.pro/rnds/astra_linux_se_smolensk:1.7.7-ubi

RUN apt-get update && apt-get install --no-install-recommends -y git clang-16 ninja-build libxml2-dev \
    qtbase5-dev qttools5-dev libqt5sql5 libqt5sql5-psql libqt5sql5-sqlite zlib1g-dev curl libhiredis-dev \
    libcurl4-openssl-dev libssl-dev libgost-astra pcscd bsign

RUN update-alternatives --install /usr/bin/cc cc /usr/bin/clang-16 100 && \
   update-alternatives --install /usr/bin/c++ c++ /usr/bin/clang++-16 100

# minimum supported version cmake for qtcreator with docker and opentelemetry
ENV CMAKE_VERSION=3.26.1

RUN set -ex && \
    mkdir -p /tmp/cmake && cd /tmp/cmake && \
    curl -O https://qlibrary.rnds.pro/repository/public-blob/cmake/cmake-${CMAKE_VERSION}-linux-x86_64.tar.gz && \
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

ENV PATH="${PATH}:/opt/cprocsp/sbin/amd64/:/opt/cprocsp/bin/amd64/"
RUN echo 'export PATH="${PATH}:/opt/cprocsp/sbin/amd64/:/opt/cprocsp/bin/amd64/"' > /etc/profile.d/cprocsp_path.sh && \
    chmod +x /etc/profile.d/cprocsp_path.sh

# install CryptoPro CSP

ENV CRYPTOPRO_CSP_VERSION=5.0.13000

RUN set -ex && \
    cd /tmp && \
    curl -O https://qlibrary.rnds.pro/repository/public-blob/cryptopro/linux-amd64_deb-${CRYPTOPRO_CSP_VERSION}.tgz && \
    tar xf linux-amd64_deb-${CRYPTOPRO_CSP_VERSION}.tgz -C . && \
    rm *.tgz && \
    cd linux-amd64_deb && \
    ./install.sh cprocsp-rdr-pcsc cprocsp-rdr-rutoken cprocsp-rdr-cryptoki cprocsp-rdr-jacarta && \
    dpkg -i lsb-cprocsp-devel_*.deb && \
    rm -rf /tmp/*

COPY keys/ /var/opt/cprocsp/keys/user/

RUN set -ex && useradd -m -d /home/user -s /bin/bash user && adduser user sudo && \
    chown -R user /var/opt/cprocsp/keys/user

ENV OPENTELEMETRY_CPP_VERSION=1.8.3

RUN set -ex && cd /tmp && \
    curl -O https://qlibrary.rnds.pro/repository/public-blob/opentelemetry-cpp/opentelemetry-cpp-${OPENTELEMETRY_CPP_VERSION}.tar.gz && \
    tar xzf opentelemetry-cpp-${OPENTELEMETRY_CPP_VERSION}.tar.gz && \
    rm opentelemetry-cpp-${OPENTELEMETRY_CPP_VERSION}.tar.gz && \
    cd /tmp/opentelemetry-cpp-${OPENTELEMETRY_CPP_VERSION} && \
    mkdir -p build && cd build && \
    cmake -G Ninja -DCMAKE_INSTALL_PREFIX=/usr -DOPENTELEMETRY_INSTALL=ON -DCMAKE_BUILD_TYPE=Release \
            -DWITH_PROMETHEUS=ON -DBUILD_TESTING=OFF -DWITH_BENCHMARK=OFF -DWITH_EXAMPLES=OFF .. && \
    ninja install && \
    rm -rf /tmp/opentelemetry-cpp-${OPENTELEMETRY_CPP_VERSION}

# dev helpers
RUN apt-get install --no-install-recommends -y mc wget sudo clang-format gdb
RUN update-alternatives --install /usr/bin/python python /usr/bin/python3.7 1
RUN echo '%sudo ALL=(ALL) NOPASSWD:ALL' >> /etc/sudoers
ENV QT_SELECT=qt5

USER user

# install gost cert in cert storage
COPY test_gost12_256.der /tmp/test_gost12_256.der
RUN /opt/cprocsp/bin/amd64/certmgr -install -store uMy -file /tmp/test_gost12_256.der
