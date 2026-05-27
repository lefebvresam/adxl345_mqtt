# 06 — Start and enable services (bring the AP online)

At this point you should have:
- `hostapd` configured for SSID/password
- `wlan0` set to `192.168.50.1/24`
- `dnsmasq` serving DHCP on `wlan0`
- IP forwarding + NAT configured

## 1) Unblock Wi‑Fi (if rfkill is enabled)

```bash
sudo rfkill list
sudo rfkill unblock wifi || true
```

## 2) Start services

```bash
sudo systemctl enable --now ap-wlan-setup
sudo systemctl unmask hostapd 2>/dev/null || true
sudo systemctl enable --now hostapd
sudo systemctl enable --now dnsmasq
sudo systemctl enable --now nftables
```

## 3) Check status and logs

```bash
sudo systemctl status hostapd --no-pager -l
sudo systemctl status dnsmasq --no-pager -l
```

If `hostapd` fails, see logs:

```bash
sudo journalctl -u hostapd -n 200 --no-pager
```

## 4) Confirm Pi is advertising the SSID

From another device (phone/laptop), scan for Wi‑Fi networks and confirm `<SSID>` is visible.

If you don’t see it, on the Pi run:

```bash
sudo iw dev wlan0 info
sudo iw dev wlan0 station dump || true
```

