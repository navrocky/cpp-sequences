FROM rnds.harbor.rnds.pro/rnds/astra_linux_se_smolensk:1.6

RUN apt-get update && apt-get install -y git g++ cmake ninja-build libxml2-dev qtbase5-dev qttools5-dev zlib1g-dev curl 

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
