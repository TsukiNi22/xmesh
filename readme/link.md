# Compute on another machine
The machine that builds shows its link and pairing code. Scans go nowhere else.

```bash
xmesh serve                             # on the machine that builds
xmesh send cube node --code K7F-29Q-XM4 # on yours: upload, follow, fetch cube.glb and its log
xmesh jobs node                         # later: list, get, cancel or remove the jobs
xmesh devices                           # paired devices, known machines
```

| Setting | Default |
| ------- | ------- |
| port (`--port`, `XMESH_PORT`) | `47290` |
| listened address (`--address`) | every interface |

`xmesh devices revoke <id>` removes a paired device.
