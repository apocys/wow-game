# Docker db-import troubleshooting

`ac-db-import` is a one-shot container. Seeing database pools close is not automatically a failure:

```text
Closing down DatabasePool 'acore_world'...
All connections on DatabasePool 'acore_world' closed.
```

That can be normal completion. The real discriminator is container exit code.

## Check status

```bash
docker compose ps -a
docker compose logs --tail=120 ac-db-import
```

Interpretation:

- `ac-db-import` / `Exited (0)` = DB import succeeded. Start/inspect servers:
  ```bash
  docker compose up -d ac-authserver ac-worldserver
  docker compose logs -f ac-worldserver
  ```
- `ac-db-import` / `Exited (1)` = DB import failed. Send:
  ```bash
  docker compose logs --tail=300 ac-db-import
  ```

## Known fixed issue

If logs contain:

```text
Found config value 'Updates.ExceptionShutdownDelay' from environment variable 'AC_UPDATES_EXCEPTION_SHUTDOWN_DELAY'
```

then the previous missing `Updates.ExceptionShutdownDelay` issue is fixed. That line is expected after commit `32b5720`.

## Clean retry

When debugging import failures, reset volumes to avoid partial DB state:

```bash
git pull
docker compose down -v
rm -rf env/dist/etc/dbimport.conf
docker builder prune -f
docker compose up -d --build
```
