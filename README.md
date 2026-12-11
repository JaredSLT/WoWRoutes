# WoWRoutes

Export `mysqldump --tab` output and extracted Zygor guides into one directory, then point `WOWROUTES_DATA` at it. Do not commit those dumps or guides.

```sh
export WOWROUTES_DATA=/path/to/data
./build/wowroutes --ruleset vanilla --race Human --class Warrior --level 2
```

Each ruleset is a subdirectory of `WOWROUTES_DATA` (a tab-separated `--tab` export, plus extracted Zygor guides). `--data` names that directory and overrides `WOWROUTES_DATA`.

`./build/wowroutes --help` lists `WOWROUTES_DATA` and the flags `--ruleset`, `--race`, `--class`, `--level`, `--rep`, `--zone`, `--mount`, `--profession`, `--completionist`, and `--guide`. The run writes one greedy step to `route.txt`. `--completionist` plans extra characters when a reputation, profession, or mount needs another race or class. That step is not a full route. `--guide PATH` prints the Zygor clock and that step's clock as hours, minutes, and seconds.
