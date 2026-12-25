#!/bin/bash
# run.sh — управление сервером БД CryptoMath Educator
# Использование: ./run.sh up | down | status | backup | restore <файл.sql> | logs
set -e

DIR="$(cd "$(dirname "$0")" && pwd)"
cd "$DIR"

DB_USER="cryptomath_owner"
DB_NAME="cryptomath_educator"

# Если текущий пользователь не в группе docker — работаем через sudo
if docker info >/dev/null 2>&1; then
  D="docker"
else
  D="sudo docker"
fi

need_docker() {
  command -v docker >/dev/null 2>&1 || {
    echo "Ошибка: Docker не установлен."
    echo "Установите его: https://docs.docker.com/engine/install/"
    exit 1
  }
}

need_env() {
  if [ ! -f .env ]; then
    echo "Файл .env не найден."
    if [ -f .env.example ]; then
      cp .env.example .env
      echo "Я создал .env из .env.example — ЗАДАЙТЕ В НЁМ ПАРОЛИ и запустите снова."
    fi
    exit 1
  fi
}

wait_db() {
  echo "Ждём готовности базы данных..."
  for i in $(seq 1 30); do
    if $D compose exec -T db pg_isready -U "$DB_USER" -d "$DB_NAME" >/dev/null 2>&1; then
      return 0
    fi
    sleep 1
  done
  echo "База не ответила за 30 секунд. Посмотрите журнал: ./run.sh logs"
  exit 1
}

case "$1" in
  up)
    need_docker
    need_env
    $D compose up -d
    wait_db
    # Если таблиц нет (том был создан без схемы) — применяем schema.sql
    if ! $D compose exec -T db psql -U "$DB_USER" -d "$DB_NAME" -c "\dt" 2>/dev/null | grep -q app_user; then
      if [ -f schema.sql ]; then
        echo "Таблицы не найдены — применяю schema.sql..."
        $D compose cp schema.sql db:/tmp/schema.sql
        $D compose exec -T db psql -U "$DB_USER" -d "$DB_NAME" -f /tmp/schema.sql
      else
        echo "ВНИМАНИЕ: schema.sql не найден рядом — база запущена без таблиц!"
      fi
    fi
    echo "Готово: база данных запущена и доступна на порту 5432."
    echo "Не забудьте: первым зарегистрируйте аккаунт преподавателя."
    ;;

  down)
    $D compose down
    echo "База остановлена. Данные сохранены."
    ;;

  status)
    $D compose ps
    $D compose exec -T db psql -U "$DB_USER" -d "$DB_NAME" -c "\dt"
    ;;

  backup)
    need_docker
    F="backup-$(date +%F-%H%M).sql"
    $D compose exec -T db pg_dump -U "$DB_USER" "$DB_NAME" > "$F"
    echo "Резервная копия сохранена: $F"
    ;;

  restore)
    need_docker
    [ -n "$2" ] || { echo "Укажите файл: ./run.sh restore backup-ГГГГ-ММ-ДД-ЧЧММ.sql"; exit 1; }
    [ -f "$2" ] || { echo "Файл $2 не найден"; exit 1; }
    $D compose exec -T db psql -U "$DB_USER" -d "$DB_NAME" < "$2"
    echo "Восстановление из $2 выполнено."
    ;;

  logs)
    $D compose logs db --tail 50
    ;;

  *)
    echo "Использование: ./run.sh up | down | status | backup | restore <файл.sql> | logs"
    ;;
esac
