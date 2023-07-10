FROM harbor.rnds.pro/rnds/astra_linux_se_smolensk:1.6

RUN apt-get update && apt-get install -y g++ ninja-build libxml2-dev qtbase5-dev qttools5-dev gdb python3.5 mc wget git \
    libssl-dev libgost-astra sudo zlib1g-dev
RUN update-alternatives --install /usr/bin/python python /usr/bin/python3.5 1
RUN echo '%sudo ALL=(ALL) NOPASSWD:ALL' >> /etc/sudoers

ENV QT_SELECT=qt5

# minimum supported version cmake for qtcreator with docker and opentelemetry
ENV CMAKE_VERSION=3.14.5

RUN set -ex && \
    mkdir -p /tmp/cmake && cd /tmp/cmake && \
    wget https://github.com/Kitware/CMake/releases/download/v${CMAKE_VERSION}/cmake-${CMAKE_VERSION}-linux-x86_64.tar.gz && \
    tar xzf cmake-*.tar.gz && ls && \
    cd cmake-*-Linux-x86_64 && \
    cp bin/cmake /usr/bin/cmake && \
    cp -R share /usr/ && \
    rm -rf /tmp/cmake

# install CryptoPro
ENV LINUX_AMD64_DEB_FILE=linux-amd64_deb.tgz

COPY ${LINUX_AMD64_DEB_FILE} /home/distr/

ENV PATH="${PATH}:/opt/cprocsp/sbin/amd64/:/opt/cprocsp/bin/amd64/"
RUN echo 'export PATH="${PATH}:/opt/cprocsp/sbin/amd64/:/opt/cprocsp/bin/amd64/"' > /etc/profile.d/cprocsp_path.sh && \
    chmod +x /etc/profile.d/cprocsp_path.sh

# install CryptoPro CSP
RUN set -ex && \
    cd /home/distr/ && \
    tar xf linux-amd64_deb.tgz -C . && \
    rm linux-amd64_deb.tgz && \
    cd /home/distr/linux-amd64_deb && \
    ./install.sh && \
    dpkg -i lsb-cprocsp-devel_*.deb && \
    rm -rf /home/distr

COPY keys/ /var/opt/cprocsp/keys/user/

RUN set -ex && useradd -m -d /home/user -s /bin/bash user && adduser user sudo && \
    echo '%sudo ALL=(ALL) NOPASSWD:ALL' >> /etc/sudoers && \
    chown -R user /var/opt/cprocsp/keys/user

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

USER user
