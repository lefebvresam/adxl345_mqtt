# 01 — Preflight checks (confirm interfaces, OS, capabilities)

Do these checks first so the later configuration matches your Pi and OS.

## 1) SSH into the Pi

From your PC:

```bash
ssh sam@192.168.10.10
```

## 2) Confirm OS and init system

Run:

```bash
cat /etc/os-release
uname -a
```

Notes:
- Raspberry Pi OS **Bullseye (Debian 11)** and **Bookworm (Debian 12)** are both fine, but default networking tooling differs.

## 3) Confirm network interfaces and current connectivity

Run:

```bash
ip -br link
ip -br addr
ip route
```

You want to identify:
- `eth0`: has an IP and a default route to the internet
- `wlan0`: is present (it will become the AP)

## 4) Confirm the Wi‑Fi chipset supports Access Point mode

Run:

```bash
iw dev
iw list | sed -n '/Supported interface modes:/,/Band /p'
```

You must see `AP` listed under “Supported interface modes”.

If `AP` is missing:
- You likely need a different Wi‑Fi adapter (many USB adapters work well), or a different approach.

## 5) Decide SSID + password now

Pick:
- SSID: `<SSID>`
- WPA2 password: `<WPA2_PASSWORD>`

You’ll paste them into `hostapd.conf` later.

