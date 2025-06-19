# Метка для пометки временных docker-образов (кэш). Такие образы можно периодически чистить в хранилище.
DISPOSABLE_LABEL_NAME=pro.rnds.disposable

to_bool() {
  if [ "$1" = "true" ] || [ "$1" = "yes" ] || [ "$1" = "1" ]; then
    return 0;
  else
    return 1;
  fi
}

log() {
  echo
  echo "==== $@"
  echo
}

require_var() {
  VAR_NAME=$1
  VAR_VALUE=$(eval echo \$${VAR_NAME})
  if [ -z "${VAR_VALUE}" ]; then
    echo "Variable ${VAR_NAME} required"
    exit 1
  fi
}

retag_and_push_image() {
  SRC_TAG=$1
  DST_TAG=$2
  if [ "${SRC_TAG}" != "${DST_TAG}" ]; then
    docker tag ${SRC_TAG} ${DST_TAG}
  fi
  if to_bool ${PUSH_IMAGE}; then
    docker push ${DST_TAG}
  fi
}

# Сборка сборочного образа
build_assembly_image() {
  require_var SOURCES_DIR # корневая папка исходников
  require_var TMP_DIR # папка для временных файлов
  require_var IMAGE # имя целевого образа
  require_var CI_COMMIT_SHORT_SHA # короткий тэг коммита
  require_var CI_COMMIT_REF_SLUG # slug ветки
  require_var BRANCH_TYPE # тип ветки: master, branch, version_tag
  require_var BUILD_VARIANT # тип образа

  COMMIT_TAG=${CI_COMMIT_SHORT_SHA}-${BUILD_VARIANT}
  BRANCH_TAG=${CI_COMMIT_REF_SLUG}-${BUILD_VARIANT}
  LATEST_TAG=${BUILD_VARIANT}
  DOCKER_FILE=${BUILD_VARIANT}-build.Dockerfile

  if ! to_bool $DISABLE_BUILD_CACHE; then
    BUILD_ARGS=" \
      ${BUILD_ARGS}
      --build-arg BUILDKIT_INLINE_CACHE=1 \
      --cache-from ${IMAGE}:${COMMIT_TAG} \
      --cache-from ${IMAGE}:${BRANCH_TAG} \
      --cache-from ${IMAGE}:${LATEST_TAG}"
  fi

  cd ${SOURCES_DIR}

  mkdir -p ${TMP_DIR}
  ./scripts/muenvsubst -d ci -i ci/${DOCKER_FILE}.j2 -o ${TMP_DIR}/${DOCKER_FILE}.Dockerfile
  docker build \
    ${BUILD_ARGS} \
    --label ${DISPOSABLE_LABEL_NAME}=true \
    --tag ${IMAGE}:${COMMIT_TAG} \
    -f ${TMP_DIR}/${DOCKER_FILE}.Dockerfile .

  retag_and_push_image ${IMAGE}:${COMMIT_TAG} ${IMAGE}:${COMMIT_TAG}
  if [ "${BRANCH_TYPE}" = "master" ]; then
    retag_and_push_image ${IMAGE}:${COMMIT_TAG} ${IMAGE}:${BRANCH_TAG}
    retag_and_push_image ${IMAGE}:${COMMIT_TAG} ${IMAGE}:${LATEST_TAG}
  elif [ "${BRANCH_TYPE}" = "branch" ] || [ "${BRANCH_TYPE}" = "version_tag" ]; then
    retag_and_push_image ${IMAGE}:${COMMIT_TAG} ${IMAGE}:${BRANCH_TAG}
  else
    echo "Unsupported BRANCH_TYPE: ${BRANCH_TYPE}"
    exit 1
  fi

  cd -
}

# Компиляция DSS slave
compile_dss_slave() {
  require_var SOURCES_DIR # корневая папка исходников
  require_var BUILD_DIR # папка сборки

  mkdir -p ${BUILD_DIR}
  cd ${SOURCES_DIR}/dss_slave
  ./gradlew distTar --no-daemon -PbuildDir=${BUILD_DIR}
  cd -
}

# Компиляция Signer
compile_signer() {
    require_var SOURCES_DIR # корневая папка исходников
    require_var BUILD_DIR # папка сборки

    cd ${SOURCES_DIR}
    VERSION=$(git describe --tags)
    cd -

    mkdir -p ${BUILD_DIR}
    cd ${BUILD_DIR}

    if to_bool ${USE_BSIGN}; then
      echo -n "${GPG_SIGNING_PRIVKEY}" | base64 -d > privkey.gpg
      echo "${GPG_SIGNING_PRIVKEY_PASSWORD}" > privkey_password.txt
      gpg --batch --pinentry-mode=loopback --passphrase-file=privkey_password.txt --import privkey.gpg 2>&1 | tee gpg_out.txt
      KEY_SHORT_ID=$(grep -Po -m 1 "[0-9A-F]{16}" gpg_out.txt)
      KEY_ID=$(gpg --list-secret-keys | grep "${KEY_SHORT_ID}" | xargs)
      BSIGN_OPTION="-DUSE_BSIGN=yes"
    fi

    cmake -G Ninja \
      -DBUILD_VARIANT=${BUILD_VARIANT} \
      -DUSE_OPENTELEMETRY=yes \
      -DUSE_OPENSSL=yes \
      -DUSE_SQL_STORAGE=yes \
      ${BSIGN_OPTION} \
      ${ADDITIONAL_DEFINITIONS} \
      ${SOURCES_DIR}

    cmake --build . -t signer

    cpack -D "BSIGN_KEY_ID=${KEY_ID}" -D "BSIGN_KEY_PASSWORD=${GPG_SIGNING_PRIVKEY_PASSWORD}"
    cd -

    cd ${BUILD_DIR}/packages
    gost12sum signer-${VERSION}-${BUILD_VARIANT}.deb > signer-${VERSION}-${BUILD_VARIANT}.gost12sum
    cd -
}

# Определение типа ветки исходников
detect_branch_type() {
  [ which git ] && CURRENT_TAG_FROM_GIT=$(git --no-pager tag --contains)
  CI_DEFAULT_BRANCH=${CI_DEFAULT_BRANCH:-master}
  CURRENT_TAG=${CI_COMMIT_TAG:-${CURRENT_TAG_FROM_GIT}}
  CURRENT_BRANCH=${CI_COMMIT_REF_NAME:-$(git branch --show-current)}
  if [ ! -z "${CURRENT_TAG}" ]; then
    echo version_tag
  elif [ "${CURRENT_BRANCH}" != "${CI_DEFAULT_BRANCH}" ]; then
    echo branch
  else
    echo master
  fi
}

# Сборка образа
build_app_image() {
  require_var SOURCES_DIR # корневая папка исходников
  require_var TMP_DIR # папка для временных файлов
  require_var BUILD_DIR # папка с собранными бинарниками
  require_var IMAGE # имя результирующего образа
  require_var BUILD_IMAGE_WITH_TAG # сборочный образ
  require_var APP_VERSION # версия приложения
  require_var BUILD_VARIANT # вариант сборки
  require_var BASE_BRANCH_TAG # ветка исходников
  require_var BRANCH_TYPE # тип ветки: master, branch, version_tag
  require_var CI_COMMIT_SHORT_SHA
  require_var CI_JOB_STARTED_AT

  COMMIT_TAG=${CI_COMMIT_SHORT_SHA}-${BUILD_VARIANT}
  BRANCH_TAG=${BASE_BRANCH_TAG}-${BUILD_VARIANT}
  LATEST_TAG=${BUILD_VARIANT}
  VERSION_TAG=${APP_VERSION}-${BUILD_VARIANT}
  DOCKER_FILE=${BUILD_VARIANT}.Dockerfile

  cd ${SOURCES_DIR}

  mkdir -p ${TMP_DIR}
  ./scripts/muenvsubst -d ci -i ci/${BUILD_VARIANT}.Dockerfile.j2 -o ${TMP_DIR}/${BUILD_VARIANT}.Dockerfile

  if [[ "${BRANCH_TYPE}" != "version_tag" ]]; then
    ADDITIONAL_ARGS="${ADDITIONAL_ARGS} --label ${DISPOSABLE_LABEL_NAME}=true"
  fi

  if ! to_bool ${DISABLE_BUILD_CACHE}; then
    ADDITIONAL_ARGS=" \
      ${ADDITIONAL_ARGS} \
      --build-arg BUILDKIT_INLINE_CACHE=1 \
      --cache-from ${IMAGE}:${COMMIT_TAG} \
      --cache-from ${IMAGE}:${BRANCH_TAG} \
      --cache-from ${IMAGE}:${LATEST_TAG} \
    "
  fi

  docker build \
    ${ADDITIONAL_ARGS} \
    --build-arg IMAGE=${BUILD_IMAGE_WITH_TAG} \
    --label org.opencontainers.image.created="${CI_JOB_STARTED_AT}" \
    --label org.opencontainers.image.title="signer" \
    --label org.opencontainers.image.description="Cryptographic service (DSS)" \
    --label org.opencontainers.image.vendor="RND Soft LLC" \
    --label org.opencontainers.image.revision-ref=${CI_COMMIT_SHORT_SHA} \
    --label org.opencontainers.image.source="https://br.rnds.pro/klyuchnik/signer-cpp" \
    --label org.opencontainers.image.version="${VERSION_TAG}" \
    --tag ${IMAGE}:${COMMIT_TAG} \
    -f ${TMP_DIR}/${DOCKER_FILE} .

  retag_and_push_image ${IMAGE}:${COMMIT_TAG} ${IMAGE}:${COMMIT_TAG}

  if [ "${BRANCH_TYPE}" = "master" ]; then
    # master branch
    retag_and_push_image ${IMAGE}:${COMMIT_TAG} ${IMAGE}:${LATEST_TAG}
    retag_and_push_image ${IMAGE}:${COMMIT_TAG} ${IMAGE}:${VERSION_TAG}
  elif [ "${BRANCH_TYPE}" = "branch" ]; then
    # other branches
    retag_and_push_image ${IMAGE}:${COMMIT_TAG} ${IMAGE}:${BRANCH_TAG}
  elif [ "${BRANCH_TYPE}" = "version_tag" ]; then
    # version tag
    retag_and_push_image ${IMAGE}:${COMMIT_TAG} ${IMAGE}:${VERSION_TAG}
  else
    echo "Unsupported BRANCH_TYPE: ${BRANCH_TYPE}"
    exit 1
  fi
  cd -
}
