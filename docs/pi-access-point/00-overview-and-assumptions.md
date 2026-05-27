# Raspberry Pi Wi‑Fi Access Point (AP) + Internet (NAT) — Overview

## Goal
Turn a Raspberry Pi into a Wi‑Fi **access point** that IoT devices can join, while still giving those devices **internet access** via the Pi.

This guide is written for:

- **Uplink (internet on the Pi)**: `eth0` connected to your existing router/switch
- **AP interface**: `wlan0` provides the new Wi‑Fi network for IoT devices
- **Mode**: **NAT/router mode** (IoT devices are on their own subnet behind the Pi)
- **Security**: **WPA2-PSK**
- **Applied on this Pi**: Debian 12 (Bookworm), NetworkManager active
- **IoT subnet**: `192.168.50.0/24`
  - Pi AP IP: `192.168.50.1`
  - DHCP range: `192.168.50.50` – `192.168.50.200`

## What you will configure
- `hostapd`: creates the Wi‑Fi access point (SSID + WPA2 password)
- `dnsmasq`: provides DHCP (and optionally DNS) to IoT clients
- IP forwarding + NAT (via `nftables` or `iptables`): lets IoT clients reach the internet through `eth0`

## What you need before starting
- SSH access to the Pi (you mentioned `sam@192.168.10.10`)
- The Pi has **Ethernet** connected to a network with internet access
- A supported Wi‑Fi chipset that can do AP mode (`iw list` will show it)
- A chosen SSID and WPA2 password (you’ll fill in placeholders below)

## Files in this doc set (follow in order)
- `01-preflight-checks.md`
- `02-install-packages.md`
- `03-configure-hostapd.md`
- `04-configure-dnsmasq-and-static-ip.md`
- `05-enable-forwarding-and-nat.md`
- `06-start-enable-services.md`
- `07-verify-and-troubleshoot.md`
- `08-rollback.md`
- `09-applied-steps-on-pi.md`

## Placeholders used in commands
- `<SSID>`: your AP Wi‑Fi name (e.g. `iot-ap`)
- `<WPA2_PASSWORD>`: WPA2 passphrase (8+ chars; use 12–63)

## Values applied in this run
- SSID: `PiVives`
- WPA2 password: `[REDACTED]`
- Country code: `BE`

