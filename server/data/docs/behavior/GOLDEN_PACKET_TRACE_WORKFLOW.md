# Golden Packet Trace Workflow

Purpose: capture original-vs-rebuilt DB server packet bytes without hooks or code injection.

## Tools

- `tools/traces/dbpacket_proxy.py`
  - Listens on the client-facing DB port.
  - Forwards bytes unchanged to a backend DB server port.
  - Records every complete `DBPACKET` frame as JSONL.
- `tools/traces/compare_dbpacket_trace.py`
  - Extracts matching frames by direction/opcode.
  - Compares the selected original and rebuilt frames byte-for-byte.

## Opcode 1 / D2S LoadPlayer Capture

Evidence target:

- C2S dispatch opcode `1`: `CSocket::Process(DBPACKET*)` at `0x410fa3`, `ReadPacket("ddddb")`.
- D2S response opcode `4`: `CSocket::LoadPlayer` at `0x412b80`.

Recommended port layout:

- Main.exe keeps connecting to `127.0.0.1:40001`.
- The proxy listens on `127.0.0.1:40001`.
- The DB server under test listens on `127.0.0.1:41001`.

Before each run, set `DBConfig.txt` beside the tested DB server executable to:

```text
Port = 41001
```

Then start the proxy from the repo:

```powershell
python tools\traces\dbpacket_proxy.py --listen-port 40001 --backend-port 41001 --out-dir traces\golden\loadplayer-original --tag original
```

Start the original server from the repack folder:

```powershell
& "<path-to-server-files>\DBServer - 2.exe"
```

Open `Main.exe`, login, select the same character, wait until the character fully enters the world, then close the client and stop the original server/proxy.

Repeat with the rebuilt server:

```powershell
python tools\traces\dbpacket_proxy.py --listen-port 40001 --backend-port 41001 --out-dir traces\golden\loadplayer-rebuilt --tag rebuilt
& "<path-to-server-files>\DBSvrT.exe"
```

Compare the first server-to-client LoadPlayer response:

```powershell
python tools\traces\compare_dbpacket_trace.py `
  --original traces\golden\loadplayer-original\original.jsonl `
  --rebuilt traces\golden\loadplayer-rebuilt\rebuilt.jsonl `
  --direction s2c `
  --opcode 4 `
  --dump-dir traces\golden\loadplayer-compare
```

Expected pass condition:

- Both captures contain the same count of `s2c` opcode `4` frames for the tested character load.
- The selected opcode `4` frame is byte-identical.

If the comparator reports a mismatch, use the offset and dumped `original.bin` / `rebuilt.bin` files to map the byte back to the documented `CSocket::LoadPlayer` sections in `docs/behavior/OPCODE_01_LOADPLAYER.md`.

After capture, restore `DBConfig.txt` to the normal client-facing port:

```text
Port = 40001
```
