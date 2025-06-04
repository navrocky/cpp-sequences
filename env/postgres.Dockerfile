FROM harbor.rnds.pro/dockerhub/library/postgres:15-alpine

COPY postgres_entrypoint.sh /entrypoint.sh

ENTRYPOINT [ "/entrypoint.sh" ]
CMD [ "postgres" ]
