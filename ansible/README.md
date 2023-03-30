# Скрипты деплоя приложения при помощи Ansible

Задеплоить в кластер:

```sh
ansible-playbook playbook/signer-nomad.yml -u root -i inventory/dev.yml \
  -e docker_hub_password=<HARBOR_PASSWORD> -D
```
