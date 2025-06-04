#!/usr/bin/env bash

# Creates several databases specified by environment variables like this:
#   
#  POSTGRES_DB_XXX_USER - database username
#  POSTGRES_DB_XXX_PASSWORD - database password
#  
#  Where XXX is a database name.

set -e
set -x

echo "Parameters: $@"

initDatabases() {
    echo "Initialize databases"

    export PGUSER=postgres

    until psql -l &>/dev/null
    do
        echo "Waiting for postgres start ... "
        sleep 1
    done

    for PREFIX in $(env | grep -oE '^POSTGRES_DB_[A-Z]+' | sort | uniq); do
        DB_NAME_VAR=${PREFIX}_NAME
        DB_NAME=${!DB_NAME_VAR:-$(echo -n $PREFIX | sed 's/POSTGRES_DB_//' | tr '[:upper:]' '[:lower:]')}
        USER_VAR=${PREFIX}_USER
        PASSWORD_VAR=${PREFIX}_PASSWORD
        USER_NAME=${!USER_VAR:-${DB_NAME}}
        PASSWORD=${!PASSWORD_VAR}

        echo "Check database '${DB_NAME}' with user '${USER_NAME}'"

        # Create user if not exists
        CURRENT_USER=$(echo -n "SELECT rolname FROM pg_roles WHERE rolname='${USER_NAME}'" | psql -U postgres -t)
        if [ -z "${CURRENT_USER}" ]; then
            echo "Create user: ${USER_NAME}"
            if [ -z "${PASSWORD}" ]; then
                echo "CREATE USER ${USER_NAME};" | psql
            else
                echo "CREATE USER ${USER_NAME} WITH PASSWORD '${PASSWORD}';" | psql
            fi
        fi

        # Create database if not exists
        CURRENT_DB=$(echo -n "SELECT datname FROM pg_database WHERE datname='${DB_NAME}'" | psql -U postgres -t)
        if [ -z "${CURRENT_DB}" ]; then
            echo "Create database: ${DB_NAME}"
            psql <<- EOSQL
CREATE DATABASE ${DB_NAME};
ALTER DATABASE ${DB_NAME} OWNER TO ${USER_NAME};
GRANT ALL PRIVILEGES ON DATABASE ${DB_NAME} TO ${USER_NAME};
EOSQL
        fi
    done
}

initDatabases &

# generate random password for superuser
export POSTGRES_PASSWORD=$(tr -dc A-Za-z0-9 </dev/urandom | head -c 20)

exec docker-entrypoint.sh "$@"
