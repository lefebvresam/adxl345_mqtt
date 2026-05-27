# 04 — Configure static IP on `wlan0` + `dnsmasq` DHCP

Your IoT clients will live on `192.168.50.0/24`. The Pi’s AP interface (`wlan0`) must have a static IP (`192.168.50.1`).

## 1) Determine which network manager you’re using

Run:

```bash
systemctl is-active dhcpcd || true
systemctl is-active NetworkManager || true
command -v nmcli && nmcli -t -f RUNNING general
```

Use **one** of the sections below:
- If `dhcpcd` is active → use **Option A**
- If NetworkManager is active and you use `nmcli` → use **Option B**
- If NetworkManager is active but `hostapd` manages `wlan0` directly → use **Option C** (this is what was applied on the target Pi)

## Option A — Static IP using `dhcpcd` (common on Raspberry Pi OS)

Edit `/etc/dhcpcd.conf`:

```bash
sudo nano /etc/dhcpcd.conf
```

Add to the end:

```text
interface wlan0
    static ip_address=192.168.50.1/24
    nohook wpa_supplicant
```

Apply:

```bash
sudo systemctl restart dhcpcd
```

## Option B — Static IP using NetworkManager (`nmcli`)

List connections:

```bash
nmcli connection show
```

Identify the connection that corresponds to `wlan0` (often named something like `Wired connection 1` for eth and a Wi‑Fi one for wlan).

Set a static IP on the AP interface connection (replace `<CONN>` with the connection name for `wlan0`):

```bash
sudo nmcli connection modify "<CONN>" ipv4.method manual ipv4.addresses 192.168.50.1/24 ipv4.gateway "" ipv4.dns ""
sudo nmcli connection up "<CONN>"
```

If you haven’t created an AP connection yet, you can still proceed; `hostapd` will manage the radio, while the IP on `wlan0` must remain `192.168.50.1/24`.

## Option C — NetworkManager active, but `wlan0` handled by `hostapd` (applied setup)

1) Mark `wlan0` unmanaged in NetworkManager:

```bash
sudo tee /etc/NetworkManager/conf.d/99-unmanaged-wlan0.conf > /dev/null <<'EOF'
[keyfile]
unmanaged-devices=interface-name:wlan0
EOF
sudo systemctl restart NetworkManager
```

2) Create a small one-shot service that always sets AP IP on boot:

```bash
sudo tee /usr/local/sbin/ap-wlan-setup.sh > /dev/null <<'EOF'
#!/bin/sh
set -eu
ip link set wlan0 up
ip addr flush dev wlan0
ip addr add 192.168.50.1/24 dev wlan0
EOF
sudo chmod +x /usr/local/sbin/ap-wlan-setup.sh
```

```bash
sudo tee /etc/systemd/system/ap-wlan-setup.service > /dev/null <<'EOF'
[Unit]
Description=Configure wlan0 IP for AP mode
After=network-pre.target
Before=hostapd.service dnsmasq.service
Wants=network-pre.target

[Service]
Type=oneshot
ExecStart=/usr/local/sbin/ap-wlan-setup.sh
RemainAfterExit=yes

[Install]
WantedBy=multi-user.target
EOF
sudo systemctl daemon-reload
sudo systemctl enable --now ap-wlan-setup
```

## 2) Configure `dnsmasq`

Back up the original config:

```bash
sudo cp /etc/dnsmasq.conf /etc/dnsmasq.conf.bak.$(date +%F-%H%M%S)
```

Create a minimal `dnsmasq` config for the AP:

```bash
sudo tee /etc/dnsmasq.d/iot-ap.conf > /dev/null <<'EOF'
interface=wlan0
bind-interfaces

# DHCP range for IoT devices
dhcp-range=192.168.50.50,192.168.50.200,255.255.255.0,24h

# Provide the Pi as default gateway and DNS
dhcp-option=option:router,192.168.50.1
dhcp-option=option:dns-server,192.168.50.1

# Optional: upstream resolvers (dnsmasq will forward)
server=1.1.1.1
server=8.8.8.8

# Helpful for debugging
log-dhcp
EOF
```

Restart `dnsmasq`:

```bash
sudo systemctl restart dnsmasq
```

Quick check:

```bash
sudo systemctl status dnsmasq --no-pager -l
```

