FROM harbor.rnds.pro/quay/keycloak/keycloak:25.0.4
ENV KEYCLOAK_ADMIN=admin
ENV KEYCLOAK_ADMIN_PASSWORD=admin
COPY realms/signer-realm.json /opt/keycloak/data/import/
CMD ["start-dev", "--import-realm"]
