# 07 — Verify connectivity and troubleshoot

## Verification checklist (most important)

### 1) AP interface has the right static IP

On the Pi:

```bash
ip -br addr show wlan0
systemctl is-active ap-wlan-setup hostapd dnsmasq nftables
```

Expected to include:
- `192.168.50.1/24`

### 2) DHCP works for clients

Join the Wi‑Fi from an IoT device (or your phone) and confirm it gets:
- IP in `192.168.50.50`–`192.168.50.200`
- Gateway `192.168.50.1`
- DNS `192.168.50.1` (per this guide)

On the Pi, watch DHCP logs:

```bash
sudo journalctl -u dnsmasq -f
```

### 3) Client → Pi reachability

From the client, ping:
- `192.168.50.1`

### 4) Client → Internet reachability

From the client, try:
- Ping an IP (tests routing/NAT): `1.1.1.1`
- Resolve DNS (tests DNS): `example.com`

If ping by IP works but DNS fails:
- The NAT is working, but DNS forwarding is not.
- Check `dnsmasq` status and that it can reach upstream DNS servers.

## Common failures and fixes

### `hostapd` won’t start (driver/AP mode issues)

Check:

```bash
sudo journalctl -u hostapd -n 200 --no-pager
iw list | sed -n '/Supported interface modes:/,/Band /p'
```

Fixes:
- Ensure `AP` mode exists.
- Try a different `channel` (1/6/11).
- Ensure `country_code` is correct.

### SSID appears but clients can’t connect

Often password/cipher mismatch.

Confirm `hostapd.conf` uses:
- `wpa=2`
- `wpa_key_mgmt=WPA-PSK`
- `rsn_pairwise=CCMP`

### Clients connect but no DHCP lease

Check `dnsmasq` is bound to `wlan0`:

```bash
sudo systemctl status dnsmasq --no-pager -l
sudo ss -ulpn | grep dnsmasq || true
```

Also ensure no other DHCP server is running on `wlan0`.

### Clients get DHCP but no internet

On the Pi:

```bash
ip route
sudo /sbin/sysctl net.ipv4.ip_forward
```

NAT checks:
- If using nftables:

```bash
sudo nft list ruleset
```

- If using iptables:

```bash
sudo iptables -t nat -S
sudo iptables -S FORWARD
```

### Power-save drops IoT clients

Temporarily disable:

```bash
sudo iw dev wlan0 set power_save off
```

If this fixes it, persist power-save off via your network manager configuration (varies by OS).

