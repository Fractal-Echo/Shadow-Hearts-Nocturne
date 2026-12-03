# NFG TurnSync (Shadow Hearts: Nocturne Co-op Signaling & UDP Relay)

Zero-dependency UDP signaling, STUN reflection, simultaneous hole-punching, and relay-fallback server for Nocturne's 6-character Room Codes.

> **Honest Beta Status:**
> - ***Koudelka* (PS1):** Supports up to 3 players in code. **Live-tested with 2 players** (playable for real sessions with occasional beta rough edges). **3-player mode has NOT been live-tested yet.**
> - ***Shadow Hearts 1, Covenant, From the New World* (PS2):** Supports up to 4 players in code, **NOT live-tested yet.** Expect bugs on PS2 and press `F10` in-game to capture live telemetry if you try it.

## Local Run
```bash
python3 tools/nfg_coop_relay/coop_relay.py --host 0.0.0.0 --port 47191
```

## 1-Click Cloud Deploy (Fly.io / Docker)
```bash
cd tools/nfg_coop_relay
fly launch --copy-config
fly deploy
```

Then enter your server's `hostname:47191` in the Gothic Launcher **Co-op Lobby -> Relay Server** field.
For LAN or VPN play (Tailscale / ZeroTier / Radmin), no relay server is needed: use **LAN Auto-Discovery** or **Direct IP**.
