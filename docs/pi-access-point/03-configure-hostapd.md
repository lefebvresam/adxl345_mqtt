# 03 — Configure `hostapd` (Wi‑Fi Access Point)

## 1) Create the AP config file

Create `/etc/hostapd/hostapd.conf`:

```bash
sudo tee /etc/hostapd/hostapd.conf > /dev/null <<'EOF'
interface=wlan0
driver=nl80211

# Wi‑Fi identity
ssid=<SSID>
country_code=US

# 2.4 GHz (best for IoT range/compat)
hw_mode=g
channel=6
ieee80211n=1
wmm_enabled=1

# WPA2-PSK
auth_algs=1
wpa=2
wpa_key_mgmt=WPA-PSK
rsn_pairwise=CCMP
wpa_passphrase=<WPA2_PASSWORD>
EOF
```

Important:
- Set `country_code` to your real country (e.g. `DE`, `US`, `GB`). Regulatory rules affect allowed channels and power.
- Avoid SSIDs or passwords with unusual characters until everything works.

## 2) Point `hostapd` to that config

Edit `/etc/default/hostapd` and set:

```text
DAEMON_CONF="/etc/hostapd/hostapd.conf"
```

Command to do it interactively:

```bash
sudo nano /etc/default/hostapd
```

## 3) Choose a channel

If your environment is crowded, you can pick 1, 6, or 11 (2.4 GHz non-overlapping).

To scan:

```bash
sudo iwlist wlan0 scan | egrep -i 'Channel:|Quality=|ESSID:' | head -n 50
```

Then update `channel=`.

