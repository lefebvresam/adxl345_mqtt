# 02 — Install required packages

This setup uses `hostapd` (AP) + `dnsmasq` (DHCP/DNS).

## 1) Update package lists

```bash
sudo apt update
```

Optional but recommended:

```bash
sudo apt -y upgrade
sudo reboot
```

Re-SSH after reboot if you rebooted.

## 2) Install packages

```bash
sudo apt install -y hostapd dnsmasq
```

## 3) Stop services for now (we’ll configure first)

```bash
sudo systemctl stop hostapd || true
sudo systemctl stop dnsmasq || true
```

## 4) Ensure Wi‑Fi power management won’t break the AP

Check current status:

```bash
iw dev wlan0 get power_save
```

If it says `on`, turn it off:

```bash
sudo iw dev wlan0 set power_save off
```

Persisting power-save settings varies by OS/network manager; if the AP later drops clients, see `07-verify-and-troubleshoot.md`.

