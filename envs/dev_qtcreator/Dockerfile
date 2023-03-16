FROM harbor.rnds.pro/rnds/astra_linux_se_smolensk:1.6

RUN apt-get update && apt-get install -y g++ ninja-build libxml2-dev qtbase5-dev qttools5-dev gdb python3.5 mc wget
RUN update-alternatives --install /usr/bin/python python /usr/bin/python3.5 1

ENV QT_SELECT=qt5

# minimum supported version cmake for qtcreator with docker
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

ARG LINUX_AMD64_DEB_FILE

COPY ${LINUX_AMD64_DEB_FILE} /home/distr/

ENV PATH="${PATH}:/opt/cprocsp/sbin/amd64/:/opt/cprocsp/bin/amd64/"
RUN echo 'export PATH="${PATH}:/opt/cprocsp/sbin/amd64/:/opt/cprocsp/bin/amd64/"' > /etc/profile.d/cprocsp_path.sh && \
    chmod +x /etc/profile.d/cprocsp_path.sh

# install CryptoPro CSP
RUN sed -ex && \
    cd /home/distr/ && \
    tar xf linux-amd64_deb.tgz -C . && \
    rm linux-amd64_deb.tgz && \
    cd /home/distr/linux-amd64_deb && \
    ./install.sh && \
    dpkg -i lsb-cprocsp-devel_*.deb && \
    rm -rf /home/distr

COPY keys/* /var/opt/cprocsp/keys/root/
