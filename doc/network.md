# Network games

The easiest way is the game itself: "Network" on the starting grid ("Race" in the main menu) starts a server or finds one, in the local network or online.
All players should have the same version. Tracks, tiles and cars that a player doesn't have come from the server.

## The server program

`ustuntsserver` is a server without graphics. With the AppImage: `--server`. It needs the UDP port 4301,
which has to be open in the firewall and forwarded in the router for games over the internet.

```bash
ustuntsserver port=4301 serverName="My server" minPlayers=2 track=tracks/small.track
```

Then it waits for commands:

| Command | |
|---|---|
| `help` | all commands |
| `show` | settings, players, state of the game |
| `set NAME=VALUE` | change a setting |
| `addai NAME, cars/diablo.conf` | add a computer player |
| `clearai` | remove the computer players |
| `write TEXT` | a message to all players |
| `online`, `offline` | add the server to the public list, or remove it |
| `start`, `stop` | the game. It begins when there are enough players |
| `exit` | |

| Setting | |
|---|---|
| `track` | the file of the track |
| `port`, `serverName` | |
| `minPlayers` | the number of players from other computers that the server waits for |
| `readyTimeout` | seconds that a race waits for somebody who doesn't answer, 30 by default |
| `saveHiscore` | `true`: save the best times on the server |

## The list of online servers

The game gets the list from the address in `[files]` in `ultimatestunts.conf` (`metaserver_hostname`,
`metaserver_port`, `metaserver_filename`), without encryption. `metaserver.php` in the source code is such a
list, for a web server with PHP 7 or newer.
